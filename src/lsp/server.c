/*
 * server.c - the PLANC language server: one message in, zero or more messages out.
 *
 * Protocol: Language Server Protocol 3.17 over JSON-RPC 2.0. Every method and field
 * name used here was checked against the machine-readable form of the specification;
 * the list is in docs/tools/lsp-notes.md.
 *
 * What is in:
 *     initialize, initialized, shutdown, exit
 *     textDocument/didOpen, didChange (whole document), didClose
 *     textDocument/publishDiagnostics     sent after every open and change
 *     textDocument/semanticTokens/full    from the token list of the front end
 *     textDocument/hover, definition, documentSymbol
 *                                         from the symbols of the front end (planc.h:
 *                                         planc_symbol_count, _get, _at)
 *
 * POSITIONS. The protocol counts lines and characters from 0, and a character is a
 * UTF-16 code unit. PLANC source is 7-bit: every character is one byte and one UTF-16
 * unit, so this server counts bytes. (A byte with bit 7 set is a character with its
 * parity bit, still one character. A source that really holds multi-byte UTF-8 - which
 * is not PLANC - would have its columns counted in bytes after the first such
 * character on a line.)
 */
#include "lsp.h"

#include "json.h"
#include "lint.h"
#include "planc.h"

#include <stdlib.h>
#include <string.h>

#define SERVER_NAME    "planc-lsp"
#define SERVER_VERSION "0.1.0"

/* JSON-RPC and LSP error codes (LSP 3.17, ErrorCodes). */
#define ERR_PARSE            (-32700)
#define ERR_INVALID_REQUEST  (-32600)
#define ERR_METHOD_NOT_FOUND (-32601)
#define ERR_INVALID_PARAMS   (-32602)
#define ERR_INTERNAL         (-32603)
#define ERR_NOT_INITIALIZED  (-32002)

/* The semantic token types this server sends, in the order of the legend: a token is
 * sent as its index here. All seven names are standard ones (SemanticTokenTypes). */
enum { ST_KEYWORD, ST_VARIABLE, ST_NUMBER, ST_STRING, ST_COMMENT, ST_OPERATOR, ST_MACRO };
static const char legend_json[] =
    "{\"tokenTypes\":[\"keyword\",\"variable\",\"number\",\"string\",\"comment\","
    "\"operator\",\"macro\"],\"tokenModifiers\":[]}";

/* One open document. */
typedef struct {
    char  *uri;          /* as the editor wrote it; the key                              */
    char  *path;         /* the host path if the URI is a file: one, else a copy of uri  */
    int    is_file;
    char  *text;
    size_t len;
    long   version;
} document;

struct lsp_server {
    int       initialized;   /* the initialize request has been answered */
    int       shutdown;      /* the shutdown request has been answered   */
    int       exit, exit_status;
    char    **include;       /* initializationOptions.includePaths       */
    size_t    ninclude;
    document *docs;
    size_t    ndocs;
};

/* ---- small things ------------------------------------------------------------------ */

static char *copy_bytes(const char *text, size_t len)
{
    char *c = (char *)malloc(len + 1);
    if (c != NULL) {
        if (len != 0)
            memcpy(c, text, len);
        c[len] = 0;
    }
    return c;
}

void lsp_out_init(lsp_out *o)
{
    o->v = NULL;
    o->n = 0;
}

void lsp_out_free(lsp_out *o)
{
    size_t i;

    for (i = 0; i < o->n; i++)
        free(o->v[i]);
    free(o->v);
    lsp_out_init(o);
}

/* Hands the text in `b` to the list and empties `b`. If the memory has run out the
 * message is dropped: there is nothing that could still be sent in its place. */
static void out_take(lsp_out *o, sbuf *b)
{
    char  *text = sbuf_take(b, NULL);
    char **nv;

    if (text == NULL)
        return;
    nv = (char **)realloc(o->v, (o->n + 1) * sizeof *nv);
    if (nv == NULL) {
        free(text);
        return;
    }
    o->v = nv;
    o->v[o->n++] = text;
}

/* Writes the id of a request back as it came: a number with the digits it had, a
 * string as a string. NULL (no id that could be read) is written as null, which is
 * what JSON-RPC 2.0 section 5 asks for in that case. */
static void write_id(sbuf *b, const json_value *id)
{
    if (id != NULL && id->type == JSON_NUMBER)
        sbuf_add(b, id->string, id->string_len);
    else if (id != NULL && id->type == JSON_STRING)
        json_write_string(b, id->string, id->string_len);
    else
        sbuf_adds(b, "null");
}

static void reply_error(lsp_out *o, const json_value *id, int code, const char *message)
{
    sbuf b;

    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    write_id(&b, id);
    sbuf_addf(&b, ",\"error\":{\"code\":%d,\"message\":", code);
    json_write_cstring(&b, message);
    sbuf_adds(&b, "}}");
    out_take(o, &b);
}

/* `result` is JSON text. */
static void reply_result(lsp_out *o, const json_value *id, const char *result)
{
    sbuf b;

    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    write_id(&b, id);
    sbuf_adds(&b, ",\"result\":");
    sbuf_adds(&b, result);
    sbuf_addc(&b, '}');
    out_take(o, &b);
}

/* window/logMessage with type 1 (Error): the way to tell the editor about a
 * notification that could not be used, since a notification has no answer. */
static void log_error(lsp_out *o, const char *message)
{
    sbuf b;

    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"window/logMessage\","
                  "\"params\":{\"type\":1,\"message\":");
    json_write_cstring(&b, message);
    sbuf_adds(&b, "}}");
    out_take(o, &b);
}

/* ---- documents --------------------------------------------------------------------- */

static int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/* The host path of a "file:" URI (RFC 8089), or NULL if the URI is of another kind.
 *     file:///work/x/A.PLNC          ->  /work/x/A.PLNC
 *     file:///c%3A/Source/A.PLNC     ->  c:/Source/A.PLNC     (a drive letter: the
 *                                         slash in front of it is not part of the path)
 * %XX is turned back into the byte it stands for. The host name between the second
 * and third slash, if there is one, is dropped. */
static char *uri_to_path(const char *uri)
{
    const char *p;
    char       *path;
    size_t      n = 0;

    if (strncmp(uri, "file://", 7) != 0)
        return NULL;
    p = uri + 7;
    while (*p && *p != '/')
        p++;                                    /* the host name */
    path = (char *)malloc(strlen(p) + 1);
    if (path == NULL)
        return NULL;
    while (*p) {
        if (p[0] == '%' && hex_digit(p[1]) >= 0 && hex_digit(p[2]) >= 0) {
            path[n++] = (char)(hex_digit(p[1]) * 16 + hex_digit(p[2]));
            p += 3;
        } else {
            path[n++] = *p++;
        }
    }
    path[n] = 0;
    if (n >= 3 && path[0] == '/' && path[2] == ':' &&
        ((path[1] >= 'a' && path[1] <= 'z') || (path[1] >= 'A' && path[1] <= 'Z')))
        memmove(path, path + 1, n);             /* n bytes: the rest and the NUL */
    return path;
}

static document *find_document(lsp_server *s, const char *uri)
{
    size_t i;

    for (i = 0; i < s->ndocs; i++)
        if (strcmp(s->docs[i].uri, uri) == 0)
            return &s->docs[i];
    return NULL;
}

static void free_document(document *d)
{
    free(d->uri);
    free(d->path);
    free(d->text);
}

/* Opens the document, or gives it a new text if it is open already. NULL: no memory. */
static document *set_document(lsp_server *s, const char *uri, const char *text, size_t len,
                              long version)
{
    document *d = find_document(s, uri);
    char     *t = copy_bytes(text, len);

    if (t == NULL)
        return NULL;
    if (d == NULL) {
        document *nd = (document *)realloc(s->docs, (s->ndocs + 1) * sizeof *nd);
        if (nd == NULL) {
            free(t);
            return NULL;
        }
        s->docs = nd;
        d = &s->docs[s->ndocs];
        memset(d, 0, sizeof *d);
        d->uri  = copy_bytes(uri, strlen(uri));
        d->path = uri_to_path(uri);
        d->is_file = d->path != NULL;
        if (d->path == NULL)
            d->path = copy_bytes(uri, strlen(uri));
        if (d->uri == NULL || d->path == NULL) {
            free_document(d);
            free(t);
            return NULL;
        }
        s->ndocs++;
    } else {
        free(d->text);
    }
    d->text    = t;
    d->len     = len;
    d->version = version;
    return d;
}

static void close_document(lsp_server *s, document *d)
{
    size_t i = (size_t)(d - s->docs);

    free_document(d);
    memmove(&s->docs[i], &s->docs[i + 1], (s->ndocs - i - 1) * sizeof *d);
    s->ndocs--;
}

/* ---- diagnostics ------------------------------------------------------------------- */

/* A protocol position from a 1-based line and column. */
static void write_position(sbuf *b, uint32_t line, uint32_t column)
{
    sbuf_addf(b, "{\"line\":%lu,\"character\":%lu}", (unsigned long)(line ? line - 1 : 0),
              (unsigned long)(column ? column - 1 : 0));
}

/* Analyses the document and sends textDocument/publishDiagnostics for it. */
static void publish_diagnostics(lsp_server *s, const document *d, lsp_out *o)
{
    tool_files    files;
    lint_findings found;
    sbuf          b;
    size_t        i;

    /* Where $INCLUDE files are looked for: beside the document (if it is a file),
     * then the directories the editor gave in initializationOptions.includePaths. */
    tool_files_init(&files);
    if (d->is_file) {
        char dir[1024];
        tool_dir_of(d->path, dir, sizeof dir);
        tool_files_add_dir(&files, dir);
    }
    for (i = 0; i < s->ninclude; i++)
        tool_files_add_dir(&files, s->include[i]);

    lint_findings_init(&found);
    if (!lint_analyse(d->path, d->text, d->len, &files, 0, &found)) {
        log_error(o, SERVER_NAME ": out of memory while analysing a document");
        lint_findings_free(&found);
        tool_files_free(&files);
        return;
    }

    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
                  "\"params\":{\"uri\":");
    json_write_cstring(&b, d->uri);
    sbuf_addf(&b, ",\"version\":%ld,\"diagnostics\":[", d->version);
    for (i = 0; i < found.n; i++) {
        const lint_finding *f = &found.v[i];

        if (i)
            sbuf_addc(&b, ',');
        sbuf_adds(&b, "{\"range\":{\"start\":");
        write_position(&b, f->src_line, f->src_column);
        sbuf_adds(&b, ",\"end\":");
        write_position(&b, f->src_end_line, f->src_end_column);
        /* DiagnosticSeverity: 1 = Error, 2 = Warning. */
        sbuf_addf(&b, "},\"severity\":%d,\"code\":", f->severity == PLANC_SEV_ERROR ? 1 : 2);
        json_write_cstring(&b, f->id);
        sbuf_adds(&b, ",\"source\":\"planc\",\"message\":");
        if (f->in_source) {
            json_write_cstring(&b, f->text);
        } else {
            /* In an included file: shown on the $INCLUDE line, and the message says
             * where in that file it is. */
            sbuf m;
            sbuf_init(&m);
            sbuf_addf(&m, "%s:%lu:%lu: %s", f->file, (unsigned long)f->line,
                      (unsigned long)f->column, f->text);
            if (m.failed)
                b.failed = 1;
            else
                json_write_string(&b, m.data, m.len);
            sbuf_free(&m);
        }
        sbuf_addc(&b, '}');
    }
    sbuf_adds(&b, "]}}");
    if (b.failed)
        log_error(o, SERVER_NAME ": out of memory while writing diagnostics");
    out_take(o, &b);
    sbuf_free(&b);
    lint_findings_free(&found);
    tool_files_free(&files);
}

/* ---- semantic tokens --------------------------------------------------------------- */

/* The semantic token type of a token, or -1 if the token is not coloured. */
static int token_type(const planc_token *k)
{
    switch (k->kind) {
    case PLANC_TOK_KEYWORD:   return ST_KEYWORD;
    case PLANC_TOK_IDENT:     return ST_VARIABLE;
    case PLANC_TOK_INT:
    case PLANC_TOK_REAL:      return ST_NUMBER;
    case PLANC_TOK_CHAR:      /* #x is a character: coloured as the strings are */
    case PLANC_TOK_STRING:    return ST_STRING;
    case PLANC_TOK_COMMENT:   return ST_COMMENT;
    case PLANC_TOK_OP:        return ST_OPERATOR;
    case PLANC_TOK_DIRECTIVE: return ST_MACRO;
    default:                  return -1;    /* statement ends, brackets, commas, errors */
    }
}

/* Answers textDocument/semanticTokens/full: the `data` array, five numbers a token
 * (LSP 3.17, "Semantic Tokens"): the line relative to the token before, the start
 * character (relative to the token before if on the same line), the length, the index
 * of the type in the legend, and the modifier bits (none are used). */
static void semantic_tokens(const document *d, const json_value *id, lsp_out *o)
{
    planc_options      opt;
    planc_source      *src;
    planc_result      *res;
    const planc_token *tok;
    size_t             ntok = 0, t;
    sbuf               b;
    /* The end of the piece sent last, 0-based; the next piece must not start before. */
    unsigned long      prev_line = 0, prev_start = 0, last_line = 0, last_end = 0;
    int                any = 0;

    memset(&opt, 0, sizeof opt);
    opt.keep_comments = 1;      /* comments are coloured too */
    opt.lexer_only    = 1;      /* colouring needs the tokens of this text and no more */
    src = planc_source_from_buffer(d->path, d->text, d->len);
    res = src != NULL ? planc_analyse(src, &opt) : NULL;
    if (res == NULL) {
        planc_source_free(src);
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    tok = planc_tokens(res, &ntok);

    sbuf_init(&b);
    sbuf_adds(&b, "{\"data\":[");
    for (t = 0; t < ntok; t++) {
        const planc_token *k = &tok[t];
        int                type = token_type(k);
        unsigned long      line, col, start_col;
        size_t             pos, end;

        if (type < 0 || k->file != 0 || k->line == 0 || k->column == 0)
            continue;
        pos = k->offset;
        end = pos + k->length;
        if (end > d->len)
            end = d->len;
        line = k->line - 1;
        col = start_col = k->column - 1;

        /* A token may run over a line end (a string does, and a command takes the rest
         * of its line). An editor is only sure to take tokens that lie on one line
         * (the client capability multilineTokenSupport is off unless it says so), so
         * the token is sent as one piece per line. */
        for (;;) {
            int  at_end = pos >= end;
            char c = at_end ? 0 : (char)(d->text[pos] & 0x7F);

            if (at_end || c == '\r' || c == '\n') {
                /* A piece ends here: columns start_col up to col on `line`. Pieces
                 * must come in order and must not lie over each other; a piece that
                 * would is not sent. The token list of the front end is in order, so
                 * this leaves nothing out - the unit tests check every token. */
                if (col > start_col &&
                    (!any || line > last_line || (line == last_line && start_col >= last_end))) {
                    sbuf_addf(&b, "%s%lu,%lu,%lu,%d,0", any ? "," : "",
                              line - prev_line,
                              line == prev_line ? start_col - prev_start : start_col,
                              col - start_col, type);
                    any        = 1;
                    prev_line  = line;
                    prev_start = start_col;
                    last_line  = line;
                    last_end   = col;
                }
                if (at_end)
                    break;
                pos++;
                if (c == '\r' && pos < end && (d->text[pos] & 0x7F) == '\n')
                    pos++;                      /* CR LF is one line end */
                line++;
                col = start_col = 0;
            } else {
                pos++;
                col++;
            }
        }
    }
    sbuf_adds(&b, "]}");
    planc_free(res);
    planc_source_free(src);
    if (b.failed) {
        sbuf_free(&b);
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    reply_result(o, id, b.data);
    sbuf_free(&b);
}

/* ---- the methods ------------------------------------------------------------------- */

static void free_include_paths(lsp_server *s)
{
    size_t i;

    for (i = 0; i < s->ninclude; i++)
        free(s->include[i]);
    free(s->include);
    s->include  = NULL;
    s->ninclude = 0;
}

static void do_initialize(lsp_server *s, const json_value *id, const json_value *params,
                          lsp_out *o)
{
    const json_value *paths = json_get(json_get(params, "initializationOptions"),
                                       "includePaths");
    sbuf   b;
    size_t i;

    free_include_paths(s);
    if (paths != NULL && paths->type == JSON_ARRAY && paths->count > 0) {
        s->include = (char **)calloc(paths->count, sizeof *s->include);
        for (i = 0; s->include != NULL && i < paths->count; i++) {
            const char *p = json_str(paths->items[i]);
            /* Only strings that are not empty are directories. */
            if (p == NULL || p[0] == 0)
                continue;
            s->include[s->ninclude] = copy_bytes(p, strlen(p));
            if (s->include[s->ninclude] != NULL)
                s->ninclude++;
        }
    }

    sbuf_init(&b);
    /* textDocumentSync.change = 1 is TextDocumentSyncKind.Full: every change brings
     * the whole text. */
    sbuf_adds(&b, "{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,\"change\":1},"
                  "\"semanticTokensProvider\":{\"legend\":");
    sbuf_adds(&b, legend_json);
    sbuf_adds(&b, ",\"full\":true},\"hoverProvider\":true,\"definitionProvider\":true,"
                  "\"documentSymbolProvider\":true},\"serverInfo\":{\"name\":\"" SERVER_NAME
                  "\",\"version\":\"" SERVER_VERSION "\"}}");
    reply_result(o, id, b.data);
    sbuf_free(&b);
    s->initialized = 1;
}

static void do_did_open(lsp_server *s, const json_value *params, lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *text = json_get(td, "text");
    const char       *uri = json_str(json_get(td, "uri"));
    long              version = 0;
    document         *d;

    if (uri == NULL || text == NULL || text->type != JSON_STRING) {
        log_error(o, SERVER_NAME ": textDocument/didOpen without textDocument.uri or "
                                 "textDocument.text was ignored");
        return;
    }
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, text->string, text->string_len, version);
    if (d == NULL) {
        log_error(o, SERVER_NAME ": out of memory while opening a document");
        return;
    }
    publish_diagnostics(s, d, o);
}

static void do_did_change(lsp_server *s, const json_value *params, lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *changes = json_get(params, "contentChanges");
    const json_value *whole = NULL;
    const char       *uri = json_str(json_get(td, "uri"));
    long              version = 0;
    document         *d;
    size_t            i;

    if (uri == NULL || changes == NULL || changes->type != JSON_ARRAY) {
        log_error(o, SERVER_NAME ": textDocument/didChange without textDocument.uri or "
                                 "contentChanges was ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL) {
        log_error(o, SERVER_NAME ": textDocument/didChange for a document that is not "
                                 "open was ignored");
        return;
    }
    /* This server asked for whole-document changes: each entry is {"text": ...} and
     * the last one is the document. An entry with a "range" is a change to a part,
     * which was not asked for; the document is then left as it is, and the editor is
     * told, because the text here would no longer be the text there. */
    for (i = 0; i < changes->count; i++) {
        const json_value *c = changes->items[i];
        const json_value *t = json_get(c, "text");
        if (json_get(c, "range") != NULL || t == NULL || t->type != JSON_STRING) {
            log_error(o, SERVER_NAME ": textDocument/didChange with a change that is "
                                     "not the whole text was ignored (the server asks "
                                     "for whole-document changes)");
            return;
        }
        whole = t;
    }
    if (whole == NULL)
        return;                                 /* an empty list: nothing changed */
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, whole->string, whole->string_len, version);
    if (d == NULL) {
        log_error(o, SERVER_NAME ": out of memory while changing a document");
        return;
    }
    publish_diagnostics(s, d, o);
}

static void do_did_close(lsp_server *s, const json_value *params, lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    document   *d;
    sbuf        b;

    if (uri == NULL) {
        log_error(o, SERVER_NAME ": textDocument/didClose without textDocument.uri was "
                                 "ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL)
        return;
    /* Take the diagnostics of the closed document off the editor's list. */
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
                  "\"params\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_adds(&b, ",\"diagnostics\":[]}}");
    out_take(o, &b);
    close_document(s, d);
}

/* ---- symbols: hover, go to definition, the outline --------------------------------- */

/* A document run through the whole front end, with the files it includes. */
typedef struct {
    tool_files    files;
    planc_source *src;
    planc_result *res;
} analysis;

static void analysis_free(analysis *a)
{
    planc_free(a->res);
    planc_source_free(a->src);
    tool_files_free(&a->files);
}

/* 0: out of memory. $INCLUDE files are looked for as for the diagnostics. No limit on
 * chained ILLEGAL CHARACTER errors is set: an editor sees the whole source. */
static int analyse_document(lsp_server *s, const document *d, analysis *a)
{
    planc_options opt;
    size_t        i;

    tool_files_init(&a->files);
    if (d->is_file) {
        char dir[1024];
        tool_dir_of(d->path, dir, sizeof dir);
        tool_files_add_dir(&a->files, dir);
    }
    for (i = 0; i < s->ninclude; i++)
        tool_files_add_dir(&a->files, s->include[i]);
    memset(&opt, 0, sizeof opt);
    opt.include      = tool_include;
    opt.include_user = &a->files;
    a->src = planc_source_from_buffer(d->path, d->text, d->len);
    a->res = a->src != NULL ? planc_analyse(a->src, &opt) : NULL;
    if (a->res == NULL) {
        planc_source_free(a->src);
        tool_files_free(&a->files);
        return 0;
    }
    return 1;
}

/* The byte offset of a protocol position (line and character from 0) in the text of a
 * document. A line end is CR LF, LF or CR. 0: the position lies outside the text; a
 * character past the end of its line is the end of that line. */
static int position_offset(const document *d, long line, long character, uint32_t *offset)
{
    size_t pos = 0;

    if (line < 0 || character < 0)
        return 0;
    while (line > 0) {
        while (pos < d->len && (d->text[pos] & 0x7F) != '\r' && (d->text[pos] & 0x7F) != '\n')
            pos++;
        if (pos >= d->len)
            return 0;
        if ((d->text[pos] & 0x7F) == '\r' && pos + 1 < d->len &&
            (d->text[pos + 1] & 0x7F) == '\n')
            pos++;
        pos++;
        line--;
    }
    while (character > 0 && pos < d->len && (d->text[pos] & 0x7F) != '\r' &&
           (d->text[pos] & 0x7F) != '\n') {
        pos++;
        character--;
    }
    *offset = (uint32_t)pos;
    return 1;
}

/* The protocol position of a byte offset in the text of a document. */
static void write_offset_position(sbuf *b, const document *d, uint32_t offset)
{
    unsigned long line = 0, col = 0;
    size_t        pos = 0, end = offset < d->len ? offset : d->len;

    while (pos < end) {
        char c = (char)(d->text[pos] & 0x7F);
        pos++;
        if (c == '\r' || c == '\n') {
            if (c == '\r' && pos < end && (d->text[pos] & 0x7F) == '\n')
                pos++;
            line++;
            col = 0;
        } else
            col++;
    }
    sbuf_addf(b, "{\"line\":%lu,\"character\":%lu}", line, col);
}

/* The range of a name that lies on one line: 1-based line and column, length in bytes. */
static void write_name_range(sbuf *b, uint32_t line, uint32_t column, uint32_t length)
{
    sbuf_adds(b, "{\"start\":");
    write_position(b, line, column);
    sbuf_adds(b, ",\"end\":");
    write_position(b, line, column + length);
    sbuf_addc(b, '}');
}

/* A host path as a "file:" URI (RFC 8089): every byte that is not a letter, a digit,
 * one of - . _ ~ or a slash is written %XX; a path that starts with a drive letter
 * gets a slash in front. The other way round is uri_to_path. */
static void write_path_uri(sbuf *b, const char *path)
{
    static const char hex[] = "0123456789ABCDEF";
    sbuf u;

    sbuf_init(&u);
    sbuf_adds(&u, "file://");
    if (path[0] != '/')
        sbuf_addc(&u, '/');
    for (; *path; path++) {
        unsigned char c = (unsigned char)*path;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_' || c == '~' || c == '/')
            sbuf_addc(&u, (char)c);
        else if (c == '\\')
            sbuf_addc(&u, '/');                 /* a Windows path as the tool chain gives it */
        else {
            sbuf_addc(&u, '%');
            sbuf_addc(&u, hex[c >> 4]);
            sbuf_addc(&u, hex[c & 15]);
        }
    }
    if (u.failed)
        b->failed = 1;
    else
        json_write_string(b, u.data, u.len);
    sbuf_free(&u);
}

/* Reads params.textDocument.uri and params.position. Answers the request with an error
 * and returns NULL if something is missing or the document is not open. */
static document *position_params(lsp_server *s, const json_value *id, const json_value *params,
                                 int need_position, long *line, long *character, lsp_out *o)
{
    const char       *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    const json_value *pos = json_get(params, "position");
    document         *d;

    if (uri == NULL) {
        reply_error(o, id, ERR_INVALID_PARAMS, "Invalid params: textDocument.uri is missing");
        return NULL;
    }
    d = find_document(s, uri);
    if (d == NULL) {
        reply_error(o, id, ERR_INVALID_PARAMS, "Invalid params: the document is not open");
        return NULL;
    }
    if (need_position &&
        (!json_integer(json_get(pos, "line"), line) ||
         !json_integer(json_get(pos, "character"), character))) {
        reply_error(o, id, ERR_INVALID_PARAMS,
                    "Invalid params: position.line or position.character is missing");
        return NULL;
    }
    return d;
}

/* The symbol the name at a position is bound to; -1 if there is none. */
static long symbol_at_position(const document *d, const analysis *a, long line, long character,
                               planc_symbol_info *info)
{
    uint32_t offset;
    long     index;

    if (!position_offset(d, line, character, &offset))
        return -1;
    index = planc_symbol_at(a->res, 0, offset);
    if (index < 0 || !planc_symbol_get(a->res, (size_t)index, info))
        return -1;
    return index;
}

/* textDocument/hover: the declaration of the name under the cursor as one line of
 * source text, and where it is if that is not in this document. The answer is a Hover
 * with `contents` a MarkupContent of kind "plaintext", or null. */
static void do_hover(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    long              line = 0, character = 0;
    document         *d = position_params(s, id, params, 1, &line, &character, o);
    analysis          a;
    planc_symbol_info y;
    sbuf              b, text;

    if (d == NULL)
        return;
    if (!analyse_document(s, d, &a)) {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    if (symbol_at_position(d, &a, line, character, &y) < 0) {
        reply_result(o, id, "null");
        analysis_free(&a);
        return;
    }
    sbuf_init(&text);
    sbuf_adds(&text, y.type_text);
    if (y.alias != NULL)
        sbuf_addf(&text, "\nALIAS '%s'", y.alias);
    if (y.kind == PLANC_SYM_PARAMETER)
        sbuf_addf(&text, "\nparameter %s", y.name);
    else if (y.kind == PLANC_SYM_ENUM_VALUE)
        sbuf_addf(&text, "\nenumeration value %s", y.name);
    if (y.predeclared)
        sbuf_adds(&text, "\npredeclared with ?");
    if (y.imported)
        sbuf_adds(&text, "\nimported");
    if (y.exported)
        sbuf_adds(&text, "\nexported");
    if (y.from_macro)
        sbuf_addf(&text, "\ndeclared by the macro call at %s:%lu", y.file_name,
                  (unsigned long)y.name_line);
    else if (y.file != 0)
        sbuf_addf(&text, "\n%s:%lu", y.file_name, (unsigned long)y.name_line);
    sbuf_init(&b);
    sbuf_adds(&b, "{\"contents\":{\"kind\":\"plaintext\",\"value\":");
    if (text.failed)
        b.failed = 1;
    else
        json_write_string(&b, text.data, text.len);
    sbuf_adds(&b, "}}");
    if (b.failed)
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    else
        reply_result(o, id, b.data);
    sbuf_free(&b);
    sbuf_free(&text);
    analysis_free(&a);
}

/* textDocument/definition: where the name under the cursor was declared - a Location
 * (uri, range of the name), or null. A declaration in an included file is answered with
 * the URI of that file. One made by a macro call is answered with the place of the
 * call. */
static void do_definition(lsp_server *s, const json_value *id, const json_value *params,
                          lsp_out *o)
{
    long              line = 0, character = 0;
    document         *d = position_params(s, id, params, 1, &line, &character, o);
    analysis          a;
    planc_symbol_info y;
    sbuf              b;

    if (d == NULL)
        return;
    if (!analyse_document(s, d, &a)) {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    if (symbol_at_position(d, &a, line, character, &y) < 0) {
        reply_result(o, id, "null");
        analysis_free(&a);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"uri\":");
    if (strcmp(y.file_name, d->path) == 0)
        json_write_cstring(&b, d->uri);
    else
        write_path_uri(&b, y.file_name);
    sbuf_adds(&b, ",\"range\":");
    write_name_range(&b, y.name_line, y.name_column, y.from_macro ? 0 : y.name_length);
    sbuf_addc(&b, '}');
    if (b.failed)
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    else
        reply_result(o, id, b.data);
    sbuf_free(&b);
    analysis_free(&a);
}

/* The SymbolKind (LSP 3.17) a declaration is shown as. */
static int outline_kind(planc_symbol_kind k)
{
    switch (k) {
    case PLANC_SYM_MODULE:     return 2;    /* Module */
    case PLANC_SYM_ROUTINE:
    case PLANC_SYM_PROGRAM:
    case PLANC_SYM_MACRO:      return 12;   /* Function */
    case PLANC_SYM_CONSTANT:   return 14;   /* Constant */
    case PLANC_SYM_TYPE:       return 23;   /* Struct */
    case PLANC_SYM_FIELD:      return 8;    /* Field */
    case PLANC_SYM_ENUM_VALUE: return 22;   /* EnumMember */
    case PLANC_SYM_LABEL:      return 20;   /* Key */
    default:                   return 13;   /* Variable */
    }
}

/* Is this declaration a line of the outline? The declarations of this document that
 * are here: not the parameters, not a "?" predeclaration (the real declaration is
 * listed), not what IMPORT declares (it lies somewhere else), not what an included file
 * or a macro call declares. */
static int in_outline(const planc_symbol_info *y)
{
    return y->file == 0 && !y->from_macro && !y->predeclared && !y->imported &&
           y->kind != PLANC_SYM_PARAMETER;
}

/* The nearest thing around declaration `i` that is a line of the outline, or -1. */
static long outline_parent(const planc_result *res, size_t i)
{
    planc_symbol_info y;
    long              up;
    int               guard = 64;

    planc_symbol_get(res, i, &y);
    for (up = y.parent; up >= 0 && guard-- > 0; up = y.parent) {
        if (!planc_symbol_get(res, (size_t)up, &y))
            return -1;
        if (in_outline(&y))
            return up;
    }
    return -1;
}

/* Writes the DocumentSymbol objects whose parent in the outline is `parent`. */
static void write_outline(sbuf *b, const document *d, const planc_result *res, long parent,
                          int depth)
{
    size_t i, n = planc_symbol_count(res);
    int    any = 0;

    for (i = 0; i < n; i++) {
        planc_symbol_info y;
        uint32_t          end;

        planc_symbol_get(res, i, &y);
        if (!in_outline(&y) || outline_parent(res, i) != parent)
            continue;
        if (any)
            sbuf_addc(b, ',');
        any = 1;
        sbuf_adds(b, "{\"name\":");
        json_write_cstring(b, y.name[0] ? y.name : "?");
        sbuf_adds(b, ",\"detail\":");
        json_write_cstring(b, y.type_text);
        sbuf_addf(b, ",\"kind\":%d,\"range\":{\"start\":", outline_kind(y.kind));
        /* The whole declaration; if its end is missing (no ENDROUTINE), up to the end of
         * the name. The range must hold the range of the name. */
        end = y.decl_offset + y.decl_length;
        if (end < y.name_offset + y.name_length)
            end = y.name_offset + y.name_length;
        write_offset_position(b, d, y.decl_offset);
        sbuf_adds(b, ",\"end\":");
        write_offset_position(b, d, end);
        sbuf_adds(b, "},\"selectionRange\":{\"start\":");
        write_offset_position(b, d, y.name_offset);
        sbuf_adds(b, ",\"end\":");
        write_offset_position(b, d, y.name_offset + y.name_length);
        sbuf_adds(b, "},\"children\":[");
        if (depth < 32)
            write_outline(b, d, res, (long)i, depth + 1);
        sbuf_adds(b, "]}");
    }
}

/* textDocument/documentSymbol: the outline, as a tree of DocumentSymbol. */
static void do_document_symbol(lsp_server *s, const json_value *id, const json_value *params,
                               lsp_out *o)
{
    document *d = position_params(s, id, params, 0, NULL, NULL, o);
    analysis  a;
    sbuf      b;

    if (d == NULL)
        return;
    if (!analyse_document(s, d, &a)) {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    write_outline(&b, d, a.res, -1, 0);
    sbuf_addc(&b, ']');
    if (b.failed)
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    else
        reply_result(o, id, b.data);
    sbuf_free(&b);
    analysis_free(&a);
}

/* ---- the server -------------------------------------------------------------------- */

lsp_server *lsp_server_new(void)
{
    return (lsp_server *)calloc(1, sizeof(lsp_server));
}

void lsp_server_free(lsp_server *s)
{
    size_t i;

    if (s == NULL)
        return;
    for (i = 0; i < s->ndocs; i++)
        free_document(&s->docs[i]);
    free(s->docs);
    free_include_paths(s);
    free(s);
}

int lsp_wants_exit(const lsp_server *s, int *status)
{
    if (status != NULL)
        *status = s->exit_status;
    return s->exit;
}

void lsp_bad_frame(lsp_server *s, const char *error, lsp_out *out)
{
    sbuf m;

    (void)s;
    sbuf_init(&m);
    sbuf_addf(&m, "Parse error: %s", error);
    reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
    sbuf_free(&m);
}

void lsp_handle(lsp_server *s, const char *message, size_t len, lsp_out *out)
{
    const char       *why = NULL, *method;
    size_t            at = 0;
    json_value       *msg = json_parse(message, len, &why, &at);
    const json_value *id, *params;
    int               is_request;
    sbuf              m;

    sbuf_init(&m);
    if (msg == NULL) {
        sbuf_addf(&m, "Parse error: %s (at byte %lu)", why, (unsigned long)at);
        reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
        goto done;
    }
    if (msg->type != JSON_OBJECT) {
        /* An array would be a JSON-RPC batch; the Language Server Protocol has none. */
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: a message must be a JSON object");
        goto done;
    }
    id = json_get(msg, "id");
    if (id != NULL && id->type != JSON_NUMBER && id->type != JSON_STRING) {
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: the id must be a number or a string");
        goto done;
    }
    method = json_str(json_get(msg, "method"));
    if (method == NULL) {
        /* With "result" or "error" it is the answer to a request of ours. This server
         * sends no requests, so there is nothing to match it with: it is dropped. */
        if (json_get(msg, "result") == NULL && json_get(msg, "error") == NULL)
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: the message has no method");
        goto done;
    }
    is_request = id != NULL;
    params     = json_get(msg, "params");

    /* exit ends the server at any time (LSP 3.17, "Exit Notification"): status 0 if
     * shutdown came before it, 1 if not. */
    if (strcmp(method, "exit") == 0) {
        s->exit        = 1;
        s->exit_status = s->shutdown ? 0 : 1;
        goto done;
    }

    if (!s->initialized) {
        /* Before initialize: a request gets ServerNotInitialized, a notification is
         * dropped (LSP 3.17, "Initialize Request"). */
        if (strcmp(method, "initialize") == 0 && is_request)
            do_initialize(s, id, params, out);
        else if (is_request)
            reply_error(out, id, ERR_NOT_INITIALIZED,
                        "the server has not been initialized");
        goto done;
    }
    if (s->shutdown) {
        /* After shutdown: a request gets InvalidRequest, a notification is dropped
         * (LSP 3.17, "Shutdown Request"). */
        if (is_request)
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: the server has been shut down");
        goto done;
    }

    if (strcmp(method, "initialize") == 0) {
        if (is_request)
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: initialize was sent before");
    } else if (strcmp(method, "shutdown") == 0) {
        if (is_request) {
            s->shutdown = 1;
            reply_result(out, id, "null");
        }
    } else if (strcmp(method, "textDocument/didOpen") == 0) {
        do_did_open(s, params, out);
    } else if (strcmp(method, "textDocument/didChange") == 0) {
        do_did_change(s, params, out);
    } else if (strcmp(method, "textDocument/didClose") == 0) {
        do_did_close(s, params, out);
    } else if (strcmp(method, "textDocument/semanticTokens/full") == 0) {
        if (is_request) {
            const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
            document   *d = uri != NULL ? find_document(s, uri) : NULL;
            if (uri == NULL)
                reply_error(out, id, ERR_INVALID_PARAMS,
                            "Invalid params: textDocument.uri is missing");
            else if (d == NULL)
                reply_error(out, id, ERR_INVALID_PARAMS,
                            "Invalid params: the document is not open");
            else
                semantic_tokens(d, id, out);
        }
    } else if (strcmp(method, "textDocument/hover") == 0) {
        if (is_request)
            do_hover(s, id, params, out);
    } else if (strcmp(method, "textDocument/definition") == 0) {
        if (is_request)
            do_definition(s, id, params, out);
    } else if (strcmp(method, "textDocument/documentSymbol") == 0) {
        if (is_request)
            do_document_symbol(s, id, params, out);
    } else if (is_request) {
        /* Also for a request that starts with "$/", as the protocol asks. */
        sbuf_addf(&m, "Method not found: %s", method);
        reply_error(out, id, ERR_METHOD_NOT_FOUND, m.failed ? "Method not found" : m.data);
    }
    /* Any other notification (initialized, $/cancelRequest, $/setTrace, ones this
     * server does not know) needs no answer and gets none. */

done:
    sbuf_free(&m);
    json_free(msg);
}
