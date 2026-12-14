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
 *     textDocument/completion             the reserved words and the names that can be
 *                                         named at the place (visible_at)
 *     textDocument/signatureHelp          the declaration of the routine of the call
 *                                         the place is in, and which argument
 *     textDocument/codeAction             quick fixes from the help lines (fix_of)
 *     textDocument/formatting             the blanks at the start and end of each line
 *                                         (do_formatting: block depth, two blanks a step)
 *     textDocument/references, rename     the names of this document bound to the
 *                                    declaration (write_uses; planc_symbol_at on each)
 *                                         from the symbols of the front end (planc.h:
 *                                         planc_symbol_count, _get, _at)
 *
 * POSITIONS. The protocol counts lines and characters from 0, and a character is a
 * UTF-16 code unit. PLANC source is 7-bit: every character is one byte and one UTF-16
 * unit, so this server counts bytes. (A byte with bit 7 set is a character with its
 * parity bit, still one character. A source that really holds multi-byte UTF-8 - which
 * is not PLANC - would have its columns counted in bytes after the first such
 * character on a line.)
 *
 * WHAT IS NOT IN (docs/tools/lsp-notes.md section 2). A request for any of these gets
 * MethodNotFound, and the capabilities do not offer them:
 *     range formatting, folding,
 *     workspace symbols              not built
 *     incremental changes            only whole-document sync (do_did_change)
 *     semantic tokens by kind        every name is "variable" (token_type)
 *     cancelling, progress, a
 *     request from server to editor  none; an answer that comes in is dropped
 *
 * RULES that hold for the whole file:
 *   - An editor sees every message. No limit on chained ILLEGAL CHARACTER errors is
 *     ever set here (planc_options.max_chained_illegal_characters stays 0), where the
 *     compiler driver gives up after four as the real PLANC-500 G does. Decided by the
 *     owner 2026-10-12; evidence in docs/measurements/lexer-2026-10-11.md.
 *   - The front end is reached through planc.h only, and the diagnostics through
 *     lint_analyse (src/planc/lint/lint.c), so that the editor shows exactly the lines
 *     planc --lint prints.
 *   - Nothing is kept between requests: every hover, definition and outline request
 *     runs the whole front end on the document again (analyse_document). Simple, and
 *     never out of date; the cost for the two big chat sources (7 000 and 8 400
 *     lines) was not measured.
 *   - The target is initializationOptions.target (100 or 500, read once at initialize;
 *     anything else is the default, the ND-500). It sets what $TARGET-MACHINE gives,
 *     as planc --lint --target does; the data sizes stay the ND-500's (planc.h,
 *     data_layout). Without it a source written for PLANC-100 gets the ND-500's
 *     messages (an imported array without bounds is an error then: probe BE34).
 *
 * NOT VERIFIED (docs/tools/lsp-notes.md sections 3 and 4): the parts of the protocol
 * that are not in the machine-readable specification were written from memory of its
 * text - the frame header, the five numbers of a semantic token, what to answer
 * before initialize and after shutdown, the exit status, multilineTokenSupport, "$/"
 * methods. Each such place below says so. The server has been run as a process once
 * from a script and never inside an editor; it was built with GCC on Linux only.
 */
#include "lsp.h"

#include "json.h"
#include "lint.h"
#include "planc.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SERVER_NAME    "planc"
#define SERVER_VERSION "0.1.0"

/* JSON-RPC and LSP error codes (LSP 3.17, ErrorCodes). The six numbers were looked up
 * in metaModel.json of the specification on 2026-10-12 (docs/tools/lsp-notes.md
 * section 3), not written from memory. */
#define ERR_PARSE            (-32700)
#define ERR_INVALID_REQUEST  (-32600)
#define ERR_METHOD_NOT_FOUND (-32601)
#define ERR_INVALID_PARAMS   (-32602)
#define ERR_INTERNAL         (-32603)
#define ERR_NOT_INITIALIZED  (-32002)

/* The semantic token types this server sends, in the order of the legend: a token is
 * sent as its index here. All seven names are standard ones (SemanticTokenTypes).
 * MUST STAY IN STEP: the enum, the order of the names in legend_json, and the table
 * of the same order in tests/tools/test_lsp.c ("Token types, in the order of the
 * legend"). An editor colours by the index, so a name moved in one of them colours
 * everything wrong with no error anywhere. */
enum
{
    ST_KEYWORD,
    ST_VARIABLE,
    ST_NUMBER,
    ST_STRING,
    ST_COMMENT,
    ST_OPERATOR,
    ST_MACRO
};
static const char legend_json[] =
    "{\"tokenTypes\":[\"keyword\",\"variable\",\"number\",\"string\",\"comment\","
    "\"operator\",\"macro\"],\"tokenModifiers\":[]}";

/* Where a diagnostic of the front end was shown, and the code it was shown with: hover on
 * that place gives the long help of the code (lint_explain, as planc --explain prints it).
 * Kept from the last publish of the document. */
typedef struct
{
    uint32_t line; /* 1-based, the src_* place of the lint_finding */
    uint32_t column;
    uint32_t end_line;
    uint32_t end_column;
    char code[12];
} diag_span;

/* One open document. */
typedef struct
{
    diag_span *spans; /* the front end diagnostics of the last publish (do_hover) */
    size_t nspans;
    char *uri; /* as the editor wrote it; the key                              */
    char *path; /* the host path if the URI is a file: one, else a copy of uri  */
    int is_file;
    char *text;
    size_t len;
    long version;
} document;

struct lsp_server
{
    int initialized; /* the initialize request has been answered */
    int shutdown;    /* the shutdown request has been answered   */
    int exit;
    int exit_status;
    char **include; /* initializationOptions.includePaths       */
    int target;     /* initializationOptions.target: 100 or 500; 0 = the default, 500 */
    planc_message_style style; /* initializationOptions.messages: "modern" (the default) or
                                  "nd", as planc --lint --messages */
    size_t ninclude;
    document *docs;
    size_t ndocs;
};

/* ---- small things ------------------------------------------------------------------ */

static char *copy_bytes(const char *text, size_t len)
{
    char *c = (char *)malloc(len + 1);
    if (c != NULL)
    {
        if (len != 0)
        {
            memcpy(c, text, len);
        }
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
    {
        free(o->v[i]);
    }
    free(o->v);
    lsp_out_init(o);
}

/* Hands the text in `b` to the list and empties `b`. If the memory has run out the
 * message is dropped: there is nothing that could still be sent in its place. */
static void out_take(lsp_out *o, sbuf *b)
{
    char *text = sbuf_take(b, NULL);
    char **nv;

    if (text == NULL)
    {
        return;
    }
    nv = (char **)realloc(o->v, (o->n + 1) * sizeof *nv);
    if (nv == NULL)
    {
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
    {
        sbuf_add(b, id->string, id->string_len);
    }
    else if (id != NULL && id->type == JSON_STRING)
    {
        json_write_string(b, id->string, id->string_len);
    }
    else
    {
        sbuf_adds(b, "null");
    }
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
    {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f')
    {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F')
    {
        return c - 'A' + 10;
    }
    return -1;
}

/* The host path of a "file:" URI (RFC 8089), or NULL if the URI is of another kind.
 *     file:///work/x/A.PLNC          ->  /work/x/A.PLNC
 *     file:///c%3A/Source/A.PLNC     ->  c:/Source/A.PLNC     (a drive letter: the
 *                                         slash in front of it is not part of the path)
 * %XX is turned back into the byte it stands for. The host name between the second
 * and third slash, if there is one, is dropped.
 * The form of such a URI was written from memory of RFC 8089, not looked up
 * (docs/tools/lsp-notes.md section 3, the list at the end).
 * LIMIT: a document whose URI is of another kind (untitled:, a remote scheme) has no
 * directory, so its $INCLUDE files are looked for in includePaths only, and its name
 * in a message is the URI itself (set_document). */
static char *uri_to_path(const char *uri)
{
    const char *p;
    char *path;
    size_t n = 0;

    if (strncmp(uri, "file://", 7) != 0)
    {
        return NULL;
    }
    p = uri + 7;
    while (*p && *p != '/')
    {
        p++; /* the host name */
    }
    path = (char *)malloc(strlen(p) + 1);
    if (path == NULL)
    {
        return NULL;
    }
    while (*p)
    {
        if (p[0] == '%' && hex_digit(p[1]) >= 0 && hex_digit(p[2]) >= 0)
        {
            path[n++] = (char)((hex_digit(p[1]) * 16) + hex_digit(p[2]));
            p += 3;
        }
        else
        {
            path[n++] = *p++;
        }
    }
    path[n] = 0;
    if (n >= 3 && path[0] == '/' && path[2] == ':' &&
        ((path[1] >= 'a' && path[1] <= 'z') || (path[1] >= 'A' && path[1] <= 'Z')))
    {
        memmove(path, path + 1, n); /* n bytes: the rest and the NUL */
    }
    return path;
}

static document *find_document(lsp_server *s, const char *uri)
{
    size_t i;

    for (i = 0; i < s->ndocs; i++)
    {
        if (strcmp(s->docs[i].uri, uri) == 0)
        {
            return &s->docs[i];
        }
    }
    return NULL;
}

static void free_document(document *d)
{
    free(d->uri);
    free(d->path);
    free(d->text);
    free(d->spans);
}

/* Opens the document, or gives it a new text if it is open already. NULL: no memory. */
static document *set_document(lsp_server *s, const char *uri, const char *text, size_t len,
                              long version)
{
    document *d = find_document(s, uri);
    char *t = copy_bytes(text, len);

    if (t == NULL)
    {
        return NULL;
    }
    if (d == NULL)
    {
        document *nd = (document *)realloc(s->docs, (s->ndocs + 1) * sizeof *nd);
        if (nd == NULL)
        {
            free(t);
            return NULL;
        }
        s->docs = nd;
        d = &s->docs[s->ndocs];
        memset(d, 0, sizeof *d);
        d->uri = copy_bytes(uri, strlen(uri));
        d->path = uri_to_path(uri);
        d->is_file = d->path != NULL;
        if (d->path == NULL)
        {
            d->path = copy_bytes(uri, strlen(uri));
        }
        if (d->uri == NULL || d->path == NULL)
        {
            free_document(d);
            free(t);
            return NULL;
        }
        s->ndocs++;
    }
    else
    {
        free(d->text);
    }
    d->text = t;
    d->len = len;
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

/* A protocol position from a 1-based line and column. The column is a count of bytes
 * and is sent as a count of UTF-16 units: the same number for 7-bit text, which is
 * all PLANC source is (the note POSITIONS at the top). A line or column of 0 - which
 * the front end does not give - is sent as 0 and not as a number below it. */
static void write_position(sbuf *b, uint32_t line, uint32_t column)
{
    sbuf_addf(b, "{\"line\":%" PRIu32 ",\"character\":%" PRIu32 "}",
              (uint32_t)(line ? line - 1 : 0), (uint32_t)(column ? column - 1 : 0));
}

/* ---- quick fixes ------------------------------------------------------------------- */

/* One edit on one line that a quick fix makes: the bytes from column `start` up to (not
 * with) column `end` of line `line` (all 1-based) are replaced by `repl`. start == end is
 * an insertion. `old` is what stands there now: the code action checks it against the
 * text of the document before it offers the edit, so a fix made for an older text is
 * never applied to a newer one. */
typedef struct
{
    uint32_t line;
    uint32_t start;
    uint32_t end;
    char title[200];
    char old[300];
    char repl[400];
} quick_fix;

/* Line `line` (1-based) of the text: its first byte and its length without the line end;
 * *eol is the line end ("\r\n", "\n" or "" at the end of the text). NULL if there is no
 * such line. */
static const char *text_line(const char *t, size_t len, uint32_t line, size_t *out_len,
                             const char **eol)
{
    size_t i = 0;
    size_t start;
    uint32_t at = 1;
    if (t == NULL || line == 0)
    {
        return NULL;
    }
    while (at < line && i < len)
    {
        if (t[i] == '\n')
        {
            at++;
        }
        i++;
    }
    if (at != line || i > len)
    {
        return NULL;
    }
    start = i;
    while (i < len && t[i] != '\n')
    {
        i++;
    }
    *eol = i < len ? "\n" : "";
    if (i > start && t[i - 1] == '\r')
    {
        i--;
        *eol = i + 1 < len ? "\r\n" : "\r";
    }
    *out_len = i - start;
    return t + start;
}

/* The text of the message ends with ILLEGAL SYNTAX "<word>": the form of both PLANC002
 * ILLEGAL SYNTAX and PLANC003 EXPECTS ... ILLEGAL SYNTAX (the message table). */
static int found_word_is(const lint_finding *f, const char *word)
{
    char tail[64];
    size_t n;
    size_t k;
    if (f->diag != PLANC_D_ILLEGAL_SYNTAX && f->diag != PLANC_D_EXPECTS)
    {
        return 0;
    }
    snprintf(tail, sizeof tail, "ILLEGAL SYNTAX \"%s\"", word);
    n = strlen(f->text);
    k = strlen(tail);
    return n >= k && strcmp(f->text + n - k, tail) == 0;
}

static int is_name_start(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static int is_name_char(char c)
{
    return is_name_start(c) || (c >= '0' && c <= '9') || c == '_';
}

/* The trimmed statement of the line is exactly "NAME := DIGITS" or "DIGITS =: NAME", NAME a
 * plain name and DIGITS a decimal number of at most 5 digits up to 32767 (an INTEGER on the
 * ND-100 and the ND-500). The name's bytes go to *name / *nlen. 0 for any other shape. */
static int integer_store_of(const char *l, size_t n, const char **name, size_t *nlen)
{
    size_t i = 0;
    size_t a;
    size_t b;
    size_t c;
    size_t e;
    long value = 0;
    int name_first;
    while (i < n && (l[i] == ' ' || l[i] == '\t'))
    {
        i++;
    }
    while (n > i && (l[n - 1] == ' ' || l[n - 1] == '\t'))
    {
        n--;
    }
    if (i >= n)
    {
        return 0;
    }
    name_first = is_name_start(l[i]);
    /* the first part */
    a = i;
    while (i < n && (name_first ? is_name_char(l[i]) : (l[i] >= '0' && l[i] <= '9')))
    {
        i++;
    }
    b = i;
    while (i < n && l[i] == ' ')
    {
        i++;
    }
    if (b == a || i + 2 > n)
    {
        return 0;
    }
    /* ":=" after a name, "=:" after the digits */
    if (name_first ?(l[i] != ':' || l[i + 1] != '=') : (l[i] != '=' || l[i + 1] != ':'))
    {
        return 0;
    }
    i += 2;
    while (i < n && l[i] == ' ')
    {
        i++;
    }
    c = i;
    if (c >= n || (name_first ? !(l[c] >= '0' && l[c] <= '9') : !is_name_start(l[c])))
    {
        return 0;
    }
    while (i < n && (name_first ? (l[i] >= '0' && l[i] <= '9') : is_name_char(l[i])))
    {
        i++;
    }
    e = i;
    if (e != n)
    {
        return 0;
    }
    {
        size_t ds = name_first ? c : a;
        size_t de = name_first ? e : b;
        size_t k;
        if (de - ds > 5)
        {
            return 0;
        }
        for (k = ds; k < de; k++)
        {
            value = value * 10 + (l[k] - '0');
        }
        if (value > 32767)
        {
            return 0;
        }
    }
    *name = name_first ? l + a : l + c;
    *nlen = name_first ? b - a : e - c;
    return 1;
}

/* The text starts with the reserved word `w` (any case), not followed by a letter, a
 * digit or '_' (so ROUTINE is not the start of ROUTINEERROR). */
static int word_at(const char *t, size_t n, const char *w)
{
    size_t k = strlen(w);
    size_t i;
    if (n < k)
    {
        return 0;
    }
    for (i = 0; i < k; i++)
    {
        if (toupper((unsigned char)t[i]) != w[i])
        {
            return 0;
        }
    }
    return n == k || !is_name_char(t[k]);
}

static int same_name_ci(const char *a, size_t n, const char *b)
{
    size_t i;
    if (strlen(b) != n)
    {
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        if (toupper((unsigned char)a[i]) != toupper((unsigned char)b[i]))
        {
            return 0;
        }
    }
    return 1;
}

static size_t error_count(const lint_findings *f)
{
    size_t i;
    size_t n = 0;
    for (i = 0; i < f->n; i++)
    {
        if (f->v[i].severity == PLANC_SEV_ERROR)
        {
            n++;
        }
    }
    return n;
}

/* The quick fix of a finding, if its edit is fully set by the source; 0 when there is
 * none. Only for a message of the front end in this document, on one line.
 *
 * The fixes (the help lines of src/planc/fe/messages.c, known_words and PLANC004):
 *   - ':='  the statement "name := value" becomes "value =: name", exactly the text of
 *           the help line (planc_message_help builds it only for a line of that shape);
 *   - '<>'  becomes '><', '=<' becomes '<=': the message's range is the operator;
 *   - PLANC004 NOT PREVIOUSLY DECLARED "NAME" on a line that is "NAME := DIGITS" or
 *           "DIGITS =: NAME": the line "INTEGER : NAME" is put in front of it, with its
 *           indentation. The value is a decimal INTEGER constant, so the type is known
 *           from the use. The fix is kept only when the front end, run again on the
 *           fixed text (`files`, `target` as for the diagnostics), gives fewer errors:
 *           a place where a declaration may not stand gets no fix.
 * Every other message gets none: its help names no single edit. */
static int fix_of(const lint_finding *f, const document *d, tool_files *files, int target,
                  size_t errors_now,
                  quick_fix *q)
{
    size_t n = 0;
    const char *eol = "";
    const char *l;
    memset(q, 0, sizeof *q);
    if (!f->from_front_end || !f->in_source || f->line != f->end_line)
    {
        return 0;
    }
    l = text_line(d->text, d->len, f->line, &n, &eol);
    if (l == NULL || f->column == 0 || f->end_column <= f->column || f->end_column - 1 > n)
    {
        return 0;
    }
    q->line = f->line;
    {
        static const struct
        {
            const char *from;
            const char *to;
        } ops[] = {{"<>", "><"}, {"=<", "<="}};
        size_t k;
        for (k = 0; k < sizeof ops / sizeof ops[0]; k++)
        {
            if (found_word_is(f, ops[k].from) && f->end_column - f->column == 2 &&
                memcmp(l + f->column - 1, ops[k].from, 2) == 0)
            {
                q->start = f->column;
                q->end = f->end_column;
                snprintf(q->old, sizeof q->old, "%s", ops[k].from);
                snprintf(q->repl, sizeof q->repl, "%s", ops[k].to);
                snprintf(q->title, sizeof q->title, "Write '%s' instead of '%s'", ops[k].to,
                         ops[k].from);
                return 1;
            }
        }
    }
    if (found_word_is(f, ":="))
    {
        char help[512];
        size_t hl;
        size_t a = 0;
        size_t b = n;
        planc_message_help(f->diag, f->text, l, n, help, sizeof help);
        hl = strlen(help);
        /* only the help made from the line ("write '1 =: B'"), not the general one */
        if (strncmp(help, "write '", 7) != 0 || hl < 9 || help[hl - 1] != '\'' ||
            strncmp(help, "write the value first", 21) == 0)
        {
            return 0;
        }
        while (a < n && (l[a] == ' ' || l[a] == '\t'))
        {
            a++;
        }
        while (b > a && (l[b - 1] == ' ' || l[b - 1] == '\t'))
        {
            b--;
        }
        if (b - a >= sizeof q->old || hl - 8 >= sizeof q->repl)
        {
            return 0;
        }
        q->start = (uint32_t)a + 1;
        q->end = (uint32_t)b + 1;
        memcpy(q->old, l + a, b - a);
        memcpy(q->repl, help + 7, hl - 8);
        snprintf(q->title, sizeof q->title, "Write '%.180s'", q->repl);
        return 1;
    }
    if (f->diag == PLANC_D_NOT_DECLARED)
    {
        const char *name = NULL;
        size_t nl = 0;
        size_t ind = 0;
        size_t ins = 0;
        char word[160];
        const char *w0 = strchr(f->text, '"');
        const char *w1 = w0 ? strchr(w0 + 1, '"') : NULL;
        if (w1 == NULL || (size_t)(w1 - w0 - 1) >= sizeof word || !integer_store_of(l, n, &name, &nl))
        {
            return 0;
        }
        memcpy(word, w0 + 1, (size_t)(w1 - w0 - 1));
        word[w1 - w0 - 1] = 0;
        if (!same_name_ci(name, nl, word) || l + f->column - 1 != name || nl >= 100)
        {
            return 0;
        }
        while (ind < n && (l[ind] == ' ' || l[ind] == '\t') && ind < 100)
        {
            ind++;
        }
        /* A declaration may not follow a statement (INTEGER : B after OUTPUT(...) gives
         * ILLEGAL SYNTAX ":", measured with planc --lint --messages nd, both targets): it
         * goes on the line after the heading of the routine the use is in - the nearest
         * line above that starts with PROGRAM or ROUTINE. ENDROUTINE or MODULE met first:
         * no fix. */
        {
            uint32_t k = f->line;
            const char *h = NULL;
            size_t hn = 0;
            const char *heol = "";
            while (--k >= 1)
            {
                size_t t0 = 0;
                h = text_line(d->text, d->len, k, &hn, &heol);
                if (h == NULL)
                {
                    return 0;
                }
                while (t0 < hn && (h[t0] == ' ' || h[t0] == '\t'))
                {
                    t0++;
                }
                if (word_at(h + t0, hn - t0, "ENDROUTINE") || word_at(h + t0, hn - t0, "MODULE"))
                {
                    return 0;
                }
                if (word_at(h + t0, hn - t0, "PROGRAM") || word_at(h + t0, hn - t0, "ROUTINE"))
                {
                    break;
                }
            }
            if (k == 0 || heol[0] == 0)
            {
                return 0;
            }
            q->line = k + 1;
            ins = (size_t)(h - d->text) + hn + strlen(heol);
        }
        q->start = 1;
        q->end = 1;
        snprintf(q->repl, sizeof q->repl, "%.*sINTEGER : %.*s%s", (int)ind, l, (int)nl, name,
                 eol[0] ? eol : "\n");
        snprintf(q->title, sizeof q->title, "Declare '%.*s' as INTEGER", (int)nl, name);
        /* the front end again, on the fixed text */
        {
            size_t at = ins;
            size_t rl = strlen(q->repl);
            char *t = (char *)malloc(d->len + rl + 1);
            lint_findings after;
            int ok = 0;
            if (t == NULL)
            {
                return 0;
            }
            memcpy(t, d->text, at);
            memcpy(t + at, q->repl, rl);
            memcpy(t + at + rl, d->text + at, d->len - at);
            lint_findings_init(&after);
            if (lint_analyse(d->path, t, d->len + rl, files, target, &after))
            {
                size_t k;
                ok = error_count(&after) < errors_now;
                for (k = 0; k < after.n; k++)
                {
                    /* no message on the declaration that was put in */
                    if (after.v[k].in_source && after.v[k].line == q->line)
                    {
                        ok = 0;
                    }
                }
            }
            lint_findings_free(&after);
            free(t);
            return ok;
        }
    }
    return 0;
}

/* Writes the data of a diagnostic: {"fix":{"title","line","start","end","old","new"}},
 * positions 0-based as the protocol counts them. The editor sends it back in the context
 * of textDocument/codeAction (do_code_action). */
static void write_fix_data(sbuf *b, const quick_fix *q)
{
    sbuf_adds(b, ",\"data\":{\"fix\":{\"title\":");
    json_write_cstring(b, q->title);
    sbuf_addf(b, ",\"line\":%" PRIu32 ",\"start\":%" PRIu32 ",\"end\":%" PRIu32 ",\"old\":",
              q->line - 1, q->start - 1, q->end - 1);
    json_write_cstring(b, q->old);
    sbuf_adds(b, ",\"new\":");
    json_write_cstring(b, q->repl);
    sbuf_adds(b, "}}");
}

/* Writes a value that was read (json_parse) as JSON again: the diagnostic of a code action
 * is sent back as the editor gave it. A number is written as it was written. */
static void write_json_value(sbuf *b, const json_value *v, int depth)
{
    size_t i;
    if (v == NULL || depth > JSON_MAX_DEPTH)
    {
        sbuf_adds(b, "null");
        return;
    }
    switch (v->type)
    {
    case JSON_BOOL:
        sbuf_adds(b, v->boolean ? "true" : "false");
        break;
    case JSON_NUMBER:
        sbuf_add(b, v->string, v->string_len);
        break;
    case JSON_STRING:
        json_write_string(b, v->string, v->string_len);
        break;
    case JSON_ARRAY:
    case JSON_OBJECT:
        sbuf_addc(b, v->type == JSON_ARRAY ? '[' : '{');
        for (i = 0; i < v->count; i++)
        {
            if (i)
            {
                sbuf_addc(b, ',');
            }
            if (v->type == JSON_OBJECT)
            {
                json_write_cstring(b, v->keys[i]);
                sbuf_addc(b, ':');
            }
            write_json_value(b, v->items[i], depth + 1);
        }
        sbuf_addc(b, v->type == JSON_ARRAY ? ']' : '}');
        break;
    default:
        sbuf_adds(b, "null");
        break;
    }
}

/* textDocument/codeAction: a quick fix for each diagnostic of the request's context that
 * carries a fix in its data (write_fix_data). The answer is a list of CodeAction of kind
 * "quickfix", each with the diagnostic and a WorkspaceEdit of one TextEdit; [] when no
 * diagnostic has one. A fix whose `old` text no longer stands at its place in the document
 * (the text changed after the diagnostics were sent) is not offered. */
static void do_code_action(lsp_server *s, const json_value *id, const json_value *params,
                           lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    const json_value *diags = json_get(json_get(params, "context"), "diagnostics");
    document *d = uri ? find_document(s, uri) : NULL;
    sbuf b;
    size_t i;
    size_t given = 0;

    if (uri == NULL)
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "Invalid params: textDocument.uri is missing");
        return;
    }
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    for (i = 0; d != NULL && diags != NULL && diags->type == JSON_ARRAY && i < diags->count; i++)
    {
        const json_value *fx = json_get(json_get(diags->items[i], "data"), "fix");
        const json_value *old = json_get(fx, "old");
        const char *title = json_str(json_get(fx, "title"));
        const char *repl = json_str(json_get(fx, "new"));
        long line = -1;
        long start = -1;
        long end = -1;
        size_t n = 0;
        const char *eol = "";
        const char *l;
        if (fx == NULL || old == NULL || old->type != JSON_STRING || title == NULL || repl == NULL ||
            !json_integer(json_get(fx, "line"), &line) || !json_integer(json_get(fx, "start"), &start) ||
            !json_integer(json_get(fx, "end"), &end) || line < 0 || start < 0 || end < start)
        {
            continue;
        }
        l = text_line(d->text, d->len, (uint32_t)line + 1, &n, &eol);
        if (l == NULL || (size_t)end > n || (size_t)(end - start) != old->string_len ||
            memcmp(l + start, old->string, old->string_len) != 0)
        {
            continue; /* the text is not what the fix was made for */
        }
        if (given++)
        {
            sbuf_addc(&b, ',');
        }
        sbuf_adds(&b, "{\"title\":");
        json_write_cstring(&b, title);
        sbuf_adds(&b, ",\"kind\":\"quickfix\",\"isPreferred\":true,\"diagnostics\":[");
        write_json_value(&b, diags->items[i], 0);
        sbuf_adds(&b, "],\"edit\":{\"changes\":{");
        json_write_cstring(&b, uri);
        sbuf_addf(&b, ":[{\"range\":{\"start\":{\"line\":%ld,\"character\":%ld},"
                      "\"end\":{\"line\":%ld,\"character\":%ld}},\"newText\":",
                  line, start, line, end);
        json_write_cstring(&b, repl);
        sbuf_adds(&b, "}]}}}");
    }
    sbuf_addc(&b, ']');
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
}

/* Analyses the document and sends textDocument/publishDiagnostics for it.
 *
 * RULE: the list is what planc --lint would print for the file, finding for finding -
 * the same function makes it (lint_analyse), with the target of initialize and with
 * no limit on chained ILLEGAL CHARACTER errors (the decision is at lint_analyse in
 * src/planc/lint/lint.c). Do not build a second analysis here.
 *
 * LIMITS:
 *   - a finding inside an included file is shown on the $INCLUDE line of THIS
 *     document (src_line and so on), because the protocol's message is about one
 *     document; its text then starts with file:line:column of the real place;
 *   - an included file is read from disk, also when it is open in the editor with
 *     changes that are not saved, and a change to an included file does not send
 *     new diagnostics for the documents that include it until they change too;
 *   - `dir` holds 1023 bytes: a longer directory is cut without a word and the files
 *     beside the document are then not found. */
static void publish_diagnostics(lsp_server *s, document *d, lsp_out *o)
{
    tool_files files;
    lint_findings found;
    sbuf b;
    size_t i;
    size_t shown = 0;
    unsigned char *drop;
    size_t errors_now;
    diag_span *spans;
    size_t nspans = 0;
    quick_fix *fixes;
    size_t nfixes = 0;

    /* Where $INCLUDE files are looked for: beside the document (if it is a file),
     * then the directories the editor gave in initializationOptions.includePaths. */
    tool_files_init(&files);
    if (d->is_file)
    {
        char dir[1024];
        tool_dir_of(d->path, dir, sizeof dir);
        tool_files_add_dir(&files, dir);
    }
    for (i = 0; i < s->ninclude; i++)
    {
        tool_files_add_dir(&files, s->include[i]);
    }

    lint_findings_init(&found);
    if (!lint_analyse(d->path, d->text, d->len, &files, s->target, &found))
    {
        log_error(o, SERVER_NAME ": out of memory while analysing a document");
        lint_findings_free(&found);
        tool_files_free(&files);
        return;
    }
    /* the modern messages: the knock-on messages are left out (planc_messages_knock_on), as
     * planc --lint leaves them out */
    drop = found.n ? (unsigned char *)calloc(found.n, 1) : NULL;
    if (s->style == PLANC_MESSAGES_MODERN && found.n > 0)
    {
        planc_msg_ref *refs = (planc_msg_ref *)malloc(found.n * sizeof *refs);
        if (refs != NULL && drop != NULL)
        {
            for (i = 0; i < found.n; i++)
            {
                refs[i].file = found.v[i].file;
                refs[i].line = found.v[i].line;
                refs[i].severity = found.v[i].severity;
                refs[i].id = found.v[i].diag;
                refs[i].text = found.v[i].text;
                refs[i].front_end = found.v[i].from_front_end;
                refs[i].seq = found.v[i].seq;
                refs[i].part = found.v[i].in_source ? lint_line_part(d->text, d->len, found.v[i].line,
                                                                     found.v[i].column)
                                                    : 0;
            }
            planc_messages_knock_on(refs, found.n, drop);
        }
        free(refs);
    }

    errors_now = error_count(&found);
    spans = found.n ? (diag_span *)calloc(found.n, sizeof *spans) : NULL;
    fixes = found.n ? (quick_fix *)calloc(found.n, sizeof *fixes) : NULL;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\","
                  "\"params\":{\"uri\":");
    json_write_cstring(&b, d->uri);
    sbuf_addf(&b, ",\"version\":%ld,\"diagnostics\":[", d->version);
    for (i = 0; i < found.n; i++)
    {
        const lint_finding *f = &found.v[i];
        char modern[1100];
        const char *text = f->text;

        if (drop != NULL && drop[i])
        {
            continue;
        }
        if (shown++)
        {
            sbuf_addc(&b, ',');
        }
        if (spans != NULL && f->from_front_end)
        {
            diag_span *p = &spans[nspans++];
            p->line = f->src_line;
            p->column = f->src_column;
            p->end_line = f->src_end_line;
            p->end_column = f->src_end_column;
            snprintf(p->code, sizeof p->code, "%s", f->id);
        }
        if (s->style == PLANC_MESSAGES_MODERN && f->from_front_end)
        {
            /* the modern text, and the help on a line of its own below it */
            char help[512];
            size_t k;
            planc_message_modern(f->diag, f->text, modern, 512);
            lint_modern_help(f->diag, f->text, f->in_source ? d->text : NULL,
                             f->in_source ? d->len : 0, f->line, help, sizeof help);
            if (help[0] != 0)
            {
                k = strlen(modern);
                snprintf(modern + k, sizeof modern - k, "\nhelp: %s", help);
            }
            text = modern;
        }
        sbuf_adds(&b, "{\"range\":{\"start\":");
        write_position(&b, f->src_line, f->src_column);
        sbuf_adds(&b, ",\"end\":");
        write_position(&b, f->src_end_line, f->src_end_column);
        /* DiagnosticSeverity: 1 = Error, 2 = Warning. */
        sbuf_addf(&b, "},\"severity\":%d,\"code\":", f->severity == PLANC_SEV_ERROR ? 1 : 2);
        /* The code: for a message of the front end its PLANCnnn code from the message
         * table (src/planc/fe/messages.c, plan C16), the same code docs/tools/message-codes.md
         * lists; for a lint rule of ours its L... id (docs/tools/lint-rules.md). The
         * message text is the front end's own, made from the same table: the server
         * writes no text of its own into a diagnostic (only file:line:column in front
         * of a finding in an included file, below). A front end id with no entry in
         * the table (messages.every_id_has_one_entry keeps that from happening) is
         * reported in the log and keeps its lint id. */
        if (f->from_front_end && s->style == PLANC_MESSAGES_MODERN)
        {
            /* the code the modern text shows (error[C004]) and planc --explain takes */
            json_write_cstring(&b, f->id);
        }
        else if (f->from_front_end)
        {
            const planc_message *e = planc_message_of(f->diag);
            if (e != NULL)
            {
                json_write_cstring(&b, e->code);
            }
            else
            {
                log_error(o, SERVER_NAME ": a front end message id has no entry in the "
                             "message table");
                json_write_cstring(&b, f->id);
            }
        }
        else
        {
            json_write_cstring(&b, f->id);
        }
        sbuf_adds(&b, ",\"source\":\"planc\",\"message\":");
        if (f->in_source)
        {
            json_write_cstring(&b, text);
        }
        else
        {
            /* In an included file: shown on the $INCLUDE line, and the message says
             * where in that file it is. */
            sbuf m;
            sbuf_init(&m);
            sbuf_addf(&m, "%s:%" PRIu32 ":%" PRIu32 ": %s", f->file, f->line, f->column, text);
            if (m.failed)
            {
                b.failed = 1;
            }
            else
            {
                json_write_string(&b, m.data, m.len);
            }
            sbuf_free(&m);
        }
        {
            /* one fix for one edit: with --messages nd the knock-on messages are shown, and
             * EXPECTS ... "<>" and ILLEGAL SYNTAX "<>" of one operator would give it twice */
            quick_fix q;
            size_t k;
            int again = 0;
            if (fixes != NULL && fix_of(f, d, &files, s->target, errors_now, &q))
            {
                for (k = 0; k < nfixes; k++)
                {
                    if (fixes[k].line == q.line && fixes[k].start == q.start &&
                        fixes[k].end == q.end && strcmp(fixes[k].repl, q.repl) == 0)
                    {
                        again = 1;
                    }
                }
                if (!again)
                {
                    fixes[nfixes++] = q;
                    write_fix_data(&b, &q);
                }
            }
        }
        sbuf_addc(&b, '}');
    }
    sbuf_adds(&b, "]}}");
    if (b.failed)
    {
        log_error(o, SERVER_NAME ": out of memory while writing diagnostics");
    }
    out_take(o, &b);
    sbuf_free(&b);
    free(d->spans);
    d->spans = spans;
    d->nspans = nspans;
    free(fixes);
    free(drop);
    lint_findings_free(&found);
    tool_files_free(&files);
}

/* ---- semantic tokens --------------------------------------------------------------- */

/* The semantic token type of a token, or -1 if the token is not coloured.
 *
 * LIMIT: every name is "variable". The lexer cannot tell a routine from a type, a
 * constant or a parameter, and it must not try: the word operators and the standard
 * routines (MOD, ABS, IN, AND, SIZE, OUTPUT) are names a program may declare again,
 * not keywords (probe LEX58, docs/measurements/lexer-2026-10-11.md, "Predeclared
 * names are not reserved"), so they are PLANC_TOK_IDENT and come out as "variable"
 * too. Telling the kinds apart needs planc_symbol_at for each name
 * (docs/tools/needed-from-front-end.md section 3, "not done").
 * A keyword is what the front end's lexer calls one. COMMON, INLINE, REFERENCE,
 * SPECIAL, STANDARD and SYSTEM are ordinary names to the real compiler (probes KW01,
 * KW02, KW21, KW27, KW29, KW30); how the lexer hands those out decides their colour
 * here, nothing in this file does. */
static int token_type(const planc_token *k)
{
    switch (k->kind)
    {
    case PLANC_TOK_KEYWORD:
        return ST_KEYWORD;
    case PLANC_TOK_IDENT:
        return ST_VARIABLE;
    case PLANC_TOK_INT:
    case PLANC_TOK_REAL:
        return ST_NUMBER;
    case PLANC_TOK_CHAR: /* #x is a character: coloured as the strings are */
    case PLANC_TOK_STRING:
        return ST_STRING;
    case PLANC_TOK_COMMENT:
        return ST_COMMENT;
    case PLANC_TOK_OP:
        return ST_OPERATOR;
    case PLANC_TOK_DIRECTIVE:
        return ST_MACRO;
    default:
        return -1; /* statement ends, brackets, commas, errors */
    }
}

/* Where semantic_tokens is in the `data` array it writes into b. */
typedef struct
{
    sbuf *b;
    /* The end of the piece sent last, 0-based; the next piece must not start before. */
    uint32_t prev_line;
    uint32_t prev_start;
    uint32_t last_line;
    uint32_t last_end;
    int any;
} token_pieces;

/* Adds the pieces of one token of the given type to the data array, one per line. */
static void add_token_pieces(const document *d, const planc_token *k, int type, token_pieces *st)
{
    uint32_t line;
    uint32_t col;
    uint32_t start_col;
    size_t pos = k->offset;
    size_t end = pos + k->length;

    if (end > d->len)
    {
        end = d->len;
    }
    line = k->line - 1;
    col = start_col = k->column - 1;

    /* A token may run over a line end (a string does, and a command takes the rest
     * of its line). An editor is only sure to take tokens that lie on one line
     * (the client capability multilineTokenSupport is off unless it says so), so
     * the token is sent as one piece per line.
     * That rule about the capability is from memory of the specification's text
     * (docs/tools/lsp-notes.md section 3). The line end is not part of any piece.
     * A string does run over a line end in PLANC: it is not ended by the end of a
     * line (probe LEX19, docs/measurements/lexer-2026-10-11.md). */
    for (;;)
    {
        int at_end = pos >= end;
        char c = at_end ? 0 : (char)(d->text[pos] & 0x7F);

        if (at_end || c == '\r' || c == '\n')
        {
            /* A piece ends here: columns start_col up to col on `line`. Pieces
             * must come in order and must not lie over each other; a piece that
             * would is not sent. The token list of the front end is in order, so
             * this leaves nothing out - the unit tests check every token. */
            if (col > start_col &&
                (!st->any || line > st->last_line ||
                 (line == st->last_line && start_col >= st->last_end)))
            {
                sbuf_addf(st->b, "%s%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%d,0",
                          st->any ? "," : "", line - st->prev_line,
                          line == st->prev_line ? start_col - st->prev_start : start_col,
                          col - start_col, type);
                st->any = 1;
                st->prev_line = line;
                st->prev_start = start_col;
                st->last_line = line;
                st->last_end = col;
            }
            if (at_end)
            {
                break;
            }
            pos++;
            if (c == '\r' && pos < end && (d->text[pos] & 0x7F) == '\n')
            {
                pos++; /* CR LF is one line end */
            }
            line++;
            col = start_col = 0;
        }
        else
        {
            pos++;
            col++;
        }
    }
}

/* Answers textDocument/semanticTokens/full: the `data` array, five numbers a token
 * (LSP 3.17, "Semantic Tokens"): the line relative to the token before, the start
 * character (relative to the token before if on the same line), the length, the index
 * of the type in the legend, and the modifier bits (none are used).
 * That coding is in the text of the specification and not in its machine-readable
 * file, so it was written from memory (docs/tools/lsp-notes.md section 3, the list at
 * the end). The unit tests undo the coding the same way, so they do not prove it.
 *
 * LIMITS, all from running the lexer alone (lexer_only):
 *   - text that $IF skips is coloured like any other text: the lexer does not know
 *     which arm is compiled;
 *   - a macro call is the colour of a name, and the text it stands for is not
 *     coloured at all (it is not in this document);
 *   - tokens of included files are left out (k->file != 0): they are not in this
 *     document either;
 *   - a token the lexer could not read (an error token) has no colour. */
static void semantic_tokens(const document *d, const json_value *id, lsp_out *o)
{
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_token *tok;
    size_t ntok = 0;
    size_t t;
    sbuf b;
    token_pieces st;

    memset(&st, 0, sizeof st);
    st.b = &b;
    memset(&opt, 0, sizeof opt);
    opt.keep_comments = 1; /* comments are coloured too */
    opt.lexer_only = 1;    /* colouring needs the tokens of this text and no more */
    src = planc_source_from_buffer(d->path, d->text, d->len);
    res = src != NULL ? planc_analyse(src, &opt) : NULL;
    if (res == NULL)
    {
        planc_source_free(src);
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    tok = planc_tokens(res, &ntok);

    sbuf_init(&b);
    sbuf_adds(&b, "{\"data\":[");
    for (t = 0; t < ntok; t++)
    {
        const planc_token *k = &tok[t];
        int type = token_type(k);

        if (type < 0 || k->file != 0 || k->line == 0 || k->column == 0)
        {
            continue;
        }
        add_token_pieces(d, k, type, &st);
    }
    sbuf_adds(&b, "]}");
    planc_free(res);
    planc_source_free(src);
    if (b.failed)
    {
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
    {
        free(s->include[i]);
    }
    free(s->include);
    s->include = NULL;
    s->ninclude = 0;
}

static void do_initialize(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    const json_value *paths = json_get(json_get(params, "initializationOptions"), "includePaths");
    const json_value *target = json_get(json_get(params, "initializationOptions"), "target");
    long t = 0;
    sbuf b;
    size_t i;

    free_include_paths(s);
    s->target = (target != NULL && json_integer(target, &t) && (t == 100 || t == 500)) ? (int)t : 0;
    s->style = PLANC_MESSAGES_MODERN;
    (void)planc_message_style_of(
        json_str(json_get(json_get(params, "initializationOptions"), "messages")), &s->style);
    if (paths != NULL && paths->type == JSON_ARRAY && paths->count > 0)
    {
        s->include = (char **)calloc(paths->count, sizeof *s->include);
        for (i = 0; s->include != NULL && i < paths->count; i++)
        {
            const char *p = json_str(paths->items[i]);
            /* Only strings that are not empty are directories. */
            if (p == NULL || p[0] == 0)
            {
                continue;
            }
            s->include[s->ninclude] = copy_bytes(p, strlen(p));
            if (s->include[s->ninclude] != NULL)
            {
                s->ninclude++;
            }
        }
    }

    sbuf_init(&b);
    /* textDocumentSync.change = 1 is TextDocumentSyncKind.Full: every change brings
     * the whole text.
     * MUST STAY IN STEP: what is offered here and what lsp_handle answers. A
     * capability added here without its branch there makes the editor ask for
     * something that gets MethodNotFound; do_did_change refuses a change with a range
     * because of the 1.
     * LIMIT: includePaths is read once, here. The server has no way to be told new
     * directories later (workspace/didChangeConfiguration is not handled), and the
     * client capabilities in `params` are not read at all - so multi-line tokens are
     * never sent, whatever the editor could take (semantic_tokens). */
    sbuf_adds(&b, "{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,\"change\":1},"
                  "\"semanticTokensProvider\":{\"legend\":");
    sbuf_adds(&b, legend_json);
    sbuf_adds(&b, ",\"full\":true},\"hoverProvider\":true,\"definitionProvider\":true,"
                  "\"documentSymbolProvider\":true,\"referencesProvider\":true,"
                  "\"renameProvider\":true,\"completionProvider\":{\"triggerCharacters\":[]},"
                  "\"signatureHelpProvider\":{\"triggerCharacters\":[\"(\",\",\"]},"
                  "\"documentFormattingProvider\":true,"
                  "\"codeActionProvider\":{\"codeActionKinds\":[\"quickfix\"]}},"
                  "\"serverInfo\":{\"name\":\"" SERVER_NAME
                  "\",\"version\":\"" SERVER_VERSION "\"}}");
    reply_result(o, id, b.data);
    sbuf_free(&b);
    s->initialized = 1;
}

static void do_did_open(lsp_server *s, const json_value *params, lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *text = json_get(td, "text");
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;

    if (uri == NULL || text == NULL || text->type != JSON_STRING)
    {
        log_error(o, SERVER_NAME ": textDocument/didOpen without textDocument.uri or "
                                 "textDocument.text was ignored");
        return;
    }
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, text->string, text->string_len, version);
    if (d == NULL)
    {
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
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;
    size_t i;

    if (uri == NULL || changes == NULL || changes->type != JSON_ARRAY)
    {
        log_error(o, SERVER_NAME ": textDocument/didChange without textDocument.uri or "
                                 "contentChanges was ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL)
    {
        log_error(o, SERVER_NAME ": textDocument/didChange for a document that is not "
                                 "open was ignored");
        return;
    }
    /* This server asked for whole-document changes: each entry is {"text": ...} and
     * the last one is the document. An entry with a "range" is a change to a part,
     * which was not asked for; the document is then left as it is, and the editor is
     * told, because the text here would no longer be the text there. */
    for (i = 0; i < changes->count; i++)
    {
        const json_value *c = changes->items[i];
        const json_value *t = json_get(c, "text");
        if (json_get(c, "range") != NULL || t == NULL || t->type != JSON_STRING)
        {
            log_error(o, SERVER_NAME ": textDocument/didChange with a change that is "
                                     "not the whole text was ignored (the server asks "
                                     "for whole-document changes)");
            return;
        }
        whole = t;
    }
    if (whole == NULL)
    {
        return; /* an empty list: nothing changed */
    }
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, whole->string, whole->string_len, version);
    if (d == NULL)
    {
        log_error(o, SERVER_NAME ": out of memory while changing a document");
        return;
    }
    publish_diagnostics(s, d, o);
}

static void do_did_close(lsp_server *s, const json_value *params, lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    document *d;
    sbuf b;

    if (uri == NULL)
    {
        log_error(o, SERVER_NAME ": textDocument/didClose without textDocument.uri was "
                                 "ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL)
    {
        return;
    }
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
typedef struct
{
    tool_files files;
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
 * chained ILLEGAL CHARACTER errors is set: an editor sees the whole source.
 *
 * WHY that matters for symbols too: with the compiler's limit of four, the front end
 * reports nothing for the rest of the source after such a chain (planc.h, at
 * max_chained_illegal_characters). Whether it still binds names there was not
 * looked at; with 0 the question does not come up.
 * MUST STAY IN STEP WITH publish_diagnostics: the same directories in the same order
 * and the same target (s->target), or hover would look in other include files than the
 * diagnostics on the screen came from. The options differ in one way only:
 * keep_comments is not set here (no lint rule runs).
 * LIMIT: nothing is kept. Each request pays for the whole front end again, included
 * files and all. */
static int analyse_document(lsp_server *s, const document *d, analysis *a)
{
    planc_options opt;
    size_t i;

    tool_files_init(&a->files);
    if (d->is_file)
    {
        char dir[1024];
        tool_dir_of(d->path, dir, sizeof dir);
        tool_files_add_dir(&a->files, dir);
    }
    for (i = 0; i < s->ninclude; i++)
    {
        tool_files_add_dir(&a->files, s->include[i]);
    }
    memset(&opt, 0, sizeof opt);
    opt.include = tool_include;
    opt.target_machine = s->target;
    opt.include_user = &a->files;
    a->src = planc_source_from_buffer(d->path, d->text, d->len);
    a->res = a->src != NULL ? planc_analyse(a->src, &opt) : NULL;
    if (a->res == NULL)
    {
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
    {
        return 0;
    }
    while (line > 0)
    {
        while (pos < d->len && (d->text[pos] & 0x7F) != '\r' && (d->text[pos] & 0x7F) != '\n')
        {
            pos++;
        }
        if (pos >= d->len)
        {
            return 0;
        }
        if ((d->text[pos] & 0x7F) == '\r' && pos + 1 < d->len && (d->text[pos + 1] & 0x7F) == '\n')
        {
            pos++;
        }
        pos++;
        line--;
    }
    while (character > 0 && pos < d->len && (d->text[pos] & 0x7F) != '\r' &&
           (d->text[pos] & 0x7F) != '\n')
    {
        pos++;
        character--;
    }
    *offset = (uint32_t)pos;
    return 1;
}

/* The protocol position of a byte offset in the text of a document. */
static void write_offset_position(sbuf *b, const document *d, uint32_t offset)
{
    uint32_t line = 0;
    uint32_t col = 0;
    size_t pos = 0;
    size_t end = offset < d->len ? offset : d->len;

    while (pos < end)
    {
        char c = (char)(d->text[pos] & 0x7F);
        pos++;
        if (c == '\r' || c == '\n')
        {
            if (c == '\r' && pos < end && (d->text[pos] & 0x7F) == '\n')
            {
                pos++;
            }
            line++;
            col = 0;
        }
        else
        {
            col++;
        }
    }
    sbuf_addf(b, "{\"line\":%" PRIu32 ",\"character\":%" PRIu32 "}", line, col);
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
    {
        sbuf_addc(&u, '/');
    }
    for (; *path; path++)
    {
        uint8_t c = (uint8_t)*path;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '.' || c == '_' || c == '~' || c == '/')
        {
            sbuf_addc(&u, (char)c);
        }
        else if (c == '\\')
        {
            sbuf_addc(&u, '/'); /* a Windows path as the tool chain gives it */
        }
        else
        {
            sbuf_addc(&u, '%');
            sbuf_addc(&u, hex[c >> 4]);
            sbuf_addc(&u, hex[c & 15]);
        }
    }
    if (u.failed)
    {
        b->failed = 1;
    }
    else
    {
        json_write_string(b, u.data, u.len);
    }
    sbuf_free(&u);
}

/* Reads params.textDocument.uri and params.position. Answers the request with an error
 * and returns NULL if something is missing or the document is not open. */
static document *position_params(lsp_server *s, const json_value *id, const json_value *params,
                                 int need_position, long *line, long *character, lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    const json_value *pos = json_get(params, "position");
    document *d;

    if (uri == NULL)
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "Invalid params: textDocument.uri is missing");
        return NULL;
    }
    d = find_document(s, uri);
    if (d == NULL)
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "Invalid params: the document is not open");
        return NULL;
    }
    if (need_position && (!json_integer(json_get(pos, "line"), line) ||
                          !json_integer(json_get(pos, "character"), character)))
    {
        reply_error(o, id, ERR_INVALID_PARAMS,
                    "Invalid params: position.line or position.character is missing");
        return NULL;
    }
    return d;
}

/* The symbol the name at a position is bound to; -1 if there is none.
 *
 * What the front end answers here, and so what hover and go to definition can and
 * cannot do (docs/tools/needed-from-front-end.md section 2a, last row):
 *   - a standard routine (OUTPUT, ADDR) gives -1: nothing to show;
 *   - a name predeclared with "?" gives the real declaration once that has come;
 *   - a name in an EXPORT list gives the declaration that follows in the module;
 *   - a component named alone inside USING gives the component.
 * The file asked for is always 0, the open document: a position is a place in it. */
static int32_t symbol_at_position(const document *d, const analysis *a, long line, long character,
                                  planc_symbol_info *info)
{
    uint32_t offset;
    int32_t index;

    if (!position_offset(d, line, character, &offset))
    {
        return -1;
    }
    index = planc_symbol_at(a->res, 0, offset);
    if (index < 0 || !planc_symbol_get(a->res, (size_t)index, info))
    {
        return -1;
    }
    return index;
}

/* The long help (lint_explain, the text of planc --explain CODE) of every diagnostic of the
 * front end that the last publish showed over the place (0-based line and character), each
 * once, into `text`. The place is on a diagnostic from its start up to and with its end. */
static void diagnostic_help_at(const document *d, long line, long character, sbuf *text)
{
    size_t i;
    size_t j;
    uint32_t l = (uint32_t)line + 1;
    uint32_t c = (uint32_t)character + 1;
    for (i = 0; i < d->nspans; i++)
    {
        const diag_span *p = &d->spans[i];
        int seen = 0;
        if (l < p->line || l > p->end_line || (l == p->line && c < p->column) ||
            (l == p->end_line && c > p->end_column))
        {
            continue;
        }
        for (j = 0; j < i; j++)
        {
            if (strcmp(d->spans[j].code, p->code) == 0 && l >= d->spans[j].line &&
                l <= d->spans[j].end_line &&
                !(l == d->spans[j].line && c < d->spans[j].column) &&
                !(l == d->spans[j].end_line && c > d->spans[j].end_column))
            {
                seen = 1;
            }
        }
        if (seen)
        {
            continue;
        }
        if (text->len != 0)
        {
            sbuf_adds(text, "\n");
        }
        if (!lint_explain(text, p->code))
        {
            continue;
        }
        /* lint_explain ends with a line end; the hover does not */
        while (text->len > 0 && text->data[text->len - 1] == '\n')
        {
            text->len--;
            text->data[text->len] = 0;
        }
    }
}

/* textDocument/hover: the declaration of the name under the cursor as one line of
 * source text, and where it is if that is not in this document. The answer is a Hover
 * with `contents` a MarkupContent of kind "plaintext", or null.
 *
 * The first line is type_text of the front end, as it stands. What that is for the
 * cases where it is not the plain declaration (docs/tools/needed-from-front-end.md
 * section 2a): a TYPE over several lines (a record) is its first line only; a
 * parameter has the heading of its routine; an enumeration value has its TYPE
 * statement. That is why the lines "parameter NAME" and "enumeration value NAME" are
 * added below - without them the hover would not say which name of the heading was
 * meant.
 * LIMIT: the type of a name as data is not handed out by the front end, so the hover
 * cannot show a size, an offset or the value of a constant. The optional `range` of
 * a Hover is not sent.
 *
 * On the range of a diagnostic of the front end the hover starts with the long help of
 * its code, as planc --explain prints it (diagnostic_help_at); the declaration follows
 * after a blank line when the place is also a name. */
static void do_hover(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    analysis a;
    planc_symbol_info y;
    int has_symbol;
    sbuf b;
    sbuf text;

    if (d == NULL)
    {
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    memset(&y, 0, sizeof y);
    has_symbol = symbol_at_position(d, &a, line, character, &y) >= 0;
    sbuf_init(&text);
    diagnostic_help_at(d, line, character, &text);
    if (!has_symbol && text.len == 0)
    {
        reply_result(o, id, "null");
        sbuf_free(&text);
        analysis_free(&a);
        return;
    }
    if (!has_symbol)
    {
        y.type_text = "";
    }
    else if (text.len != 0)
    {
        sbuf_adds(&text, "\n\n");
    }
    sbuf_adds(&text, y.type_text);
    if (y.alias != NULL)
    {
        sbuf_addf(&text, "\nALIAS '%s'", y.alias);
    }
    if (y.kind == PLANC_SYM_PARAMETER)
    {
        sbuf_addf(&text, "\nparameter %s", y.name);
    }
    else if (y.kind == PLANC_SYM_ENUM_VALUE)
    {
        sbuf_addf(&text, "\nenumeration value %s", y.name);
    }
    if (y.predeclared)
    {
        sbuf_adds(&text, "\npredeclared with ?");
    }
    if (y.imported)
    {
        sbuf_adds(&text, "\nimported");
    }
    if (y.exported)
    {
        sbuf_adds(&text, "\nexported");
    }
    if (y.from_macro)
    {
        sbuf_addf(&text, "\ndeclared by the macro call at %s:%" PRIu32, y.file_name, y.name_line);
    }
    else if (y.file != 0)
    {
        sbuf_addf(&text, "\n%s:%" PRIu32, y.file_name, y.name_line);
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"contents\":{\"kind\":\"plaintext\",\"value\":");
    if (text.failed)
    {
        b.failed = 1;
    }
    else
    {
        json_write_string(&b, text.data, text.len);
    }
    sbuf_adds(&b, "}}");
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    sbuf_free(&text);
    analysis_free(&a);
}

/* textDocument/definition: where the name under the cursor was declared - a Location
 * (uri, range of the name), or null. A declaration in an included file is answered with
 * the URI of that file. One made by a macro call is answered with the place of the
 * call.
 *
 * WHY the macro case has an EMPTY range (length 0 below): such a declaration has no
 * place of its own in any source file. The front end gives the file and line of the
 * call, and offsets that are places in the text the call stands for, not in the file
 * (planc_symbol_info.from_macro; docs/tools/needed-from-front-end.md section 2a). A
 * length taken from the name would mark characters that are something else.
 * A MACRO itself has the place of its $MACRO command as the place of its name (same
 * table), so go to definition on a macro call selects the command, not the name.
 * LIMIT: the open document is told from an included file by comparing file NAMES
 * (y.file_name against d->path). That holds because lint.c and analyse_document give
 * the front end d->path as the name of the source and tool_include gives the host
 * path of each included file. The URI of an included file is built from that host
 * path; it is not checked against a document the editor has open under another
 * spelling of the same path. */
static void do_definition(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    analysis a;
    planc_symbol_info y;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    if (symbol_at_position(d, &a, line, character, &y) < 0)
    {
        reply_result(o, id, "null");
        analysis_free(&a);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"uri\":");
    if (strcmp(y.file_name, d->path) == 0)
    {
        json_write_cstring(&b, d->uri);
    }
    else
    {
        write_path_uri(&b, y.file_name);
    }
    sbuf_adds(&b, ",\"range\":");
    write_name_range(&b, y.name_line, y.name_column, y.from_macro ? 0 : y.name_length);
    sbuf_addc(&b, '}');
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    analysis_free(&a);
}

/* The SymbolKind (LSP 3.17) a declaration is shown as. The eight numbers were looked
 * up in metaModel.json (docs/tools/lsp-notes.md section 3). The protocol has no kind
 * for a label or a macro; Key and Function are the nearest that were found, a choice
 * made here and not taken from any document. A PROGRAM is shown as a routine. */
static int outline_kind(planc_symbol_kind k)
{
    switch (k)
    {
    case PLANC_SYM_MODULE:
        return 2; /* Module */
    case PLANC_SYM_ROUTINE:
    case PLANC_SYM_PROGRAM:
    case PLANC_SYM_MACRO:
        return 12; /* Function */
    case PLANC_SYM_CONSTANT:
        return 14; /* Constant */
    case PLANC_SYM_TYPE:
        return 23; /* Struct */
    case PLANC_SYM_FIELD:
        return 8; /* Field */
    case PLANC_SYM_ENUM_VALUE:
        return 22; /* EnumMember */
    case PLANC_SYM_LABEL:
        return 20; /* Key */
    default:
        return 13; /* Variable */
    }
}

/* Is this declaration a line of the outline? The declarations of this document that
 * are here: not the parameters, not a "?" predeclaration (the real declaration is
 * listed), not what IMPORT declares (it lies somewhere else), not what an included file
 * or a macro call declares.
 *
 * WHY the outline is built from the front end's symbols and not from the words
 * MODULE, ROUTINE and PROGRAM in the token list (docs/tools/needed-from-front-end.md
 * section 1) - do not "simplify" it back to tokens:
 *   - a routine can be declared through a routine type, with no word ROUTINE on its
 *     line (RM 8447-8463);
 *   - "ROUTINE ... : name?" and IMPORT (ROUTINE ...) have the word and are no routine
 *     of this file (RM 4588-4609);
 *   - text skipped by $IF is still in the token list;
 *   - a macro call can stand for a heading or an ENDROUTINE.
 * A wrong outline is worse than none. */
static int in_outline(const planc_symbol_info *y)
{
    return y->file == 0 && !y->from_macro && !y->predeclared && !y->imported &&
           y->kind != PLANC_SYM_PARAMETER;
}

/* The nearest thing around declaration `i` that is a line of the outline, or -1.
 * A component of a record type without a name has the module or routine around it as
 * its parent (docs/tools/needed-from-front-end.md section 2a), so it stands beside
 * the data-element it belongs to, not under it.
 * `guard` (64 steps) only stops a parent chain that goes round in a ring. planc.h
 * does not promise that there is none and no test makes one; 64 is a number chosen
 * here, not a limit of PLANC. A declaration nested deeper than that would be put at
 * the outer level without a message. */
static int32_t outline_parent(const planc_result *res, size_t i)
{
    planc_symbol_info y;
    int32_t up;
    int guard = 64;

    planc_symbol_get(res, i, &y);
    for (up = y.parent; up >= 0 && guard-- > 0; up = y.parent)
    {
        if (!planc_symbol_get(res, (size_t)up, &y))
        {
            return -1;
        }
        if (in_outline(&y))
        {
            return up;
        }
    }
    return -1;
}

/* Writes the DocumentSymbol objects whose parent in the outline is `parent`.
 *
 * `depth` stops at 32 levels: below that an entry is written with no children, and
 * nothing says so. 32 is a number chosen here; why 32 is written in no document (this
 * function calls itself once per level, and the reader in json.h takes 100 levels).
 * PLANC has no such limit that was measured. Each level walks every symbol and asks
 * outline_parent for each, so the
 * work grows with the square of the number of declarations - not measured on the
 * big chat sources.
 * A name the front end gives as empty is shown as "?": the protocol does not take
 * an empty name. (Written from memory of the specification's text, as is the rule
 * that selectionRange must lie inside range - docs/tools/lsp-notes.md section 3.) */
static void write_outline(sbuf *b, const document *d, const planc_result *res, int32_t parent,
                          int depth)
{
    size_t i;
    size_t n = planc_symbol_count(res);
    int any = 0;

    for (i = 0; i < n; i++)
    {
        planc_symbol_info y;
        uint32_t end;

        planc_symbol_get(res, i, &y);
        if (!in_outline(&y) || outline_parent(res, i) != parent)
        {
            continue;
        }
        if (any)
        {
            sbuf_addc(b, ',');
        }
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
        {
            end = y.name_offset + y.name_length;
        }
        write_offset_position(b, d, y.decl_offset);
        sbuf_adds(b, ",\"end\":");
        write_offset_position(b, d, end);
        sbuf_adds(b, "},\"selectionRange\":{\"start\":");
        write_offset_position(b, d, y.name_offset);
        sbuf_adds(b, ",\"end\":");
        write_offset_position(b, d, y.name_offset + y.name_length);
        sbuf_adds(b, "},\"children\":[");
        if (depth < 32)
        {
            write_outline(b, d, res, (int32_t)i, depth + 1);
        }
        sbuf_adds(b, "]}");
    }
}

/* textDocument/documentSymbol: the outline, as a tree of DocumentSymbol. */
static void do_document_symbol(lsp_server *s, const json_value *id, const json_value *params,
                               lsp_out *o)
{
    document *d = position_params(s, id, params, 0, NULL, NULL, o);
    analysis a;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    write_outline(&b, d, a.res, -1, 0);
    sbuf_addc(&b, ']');
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    analysis_free(&a);
}

/* ---- find references, rename ------------------------------------------------------- */

/* Writes, comma-separated, the range of every name of this document (file 0) that the
 * front end binds to declaration `index`: the uses, and the name in the declaration
 * itself when `with_decl`. `as_edit` writes each as a TextEdit to `new_name`.
 * Each name is asked of planc_symbol_at at its own offset - the same question hover and
 * go to definition ask - so a name is a reference exactly when hover on it shows this
 * declaration. A name the front end binds to nothing (a standard routine, text that
 * $IF leaves out, a field name after a dot it could not type) is not one.
 * LIMIT: only this document. A use in an included file, or in another module that
 * imports the name, is not found. Returns the number written. */
static size_t write_uses(sbuf *b, const document *d, const analysis *a, int32_t index,
                         int with_decl, const char *new_name)
{
    size_t ntok = 0;
    const planc_token *t = planc_tokens(a->res, &ntok);
    planc_symbol_info y;
    size_t i;
    size_t n = 0;

    if (!planc_symbol_get(a->res, (size_t)index, &y))
    {
        return 0;
    }
    for (i = 0; i < ntok; i++)
    {
        if (t[i].kind != PLANC_TOK_IDENT || t[i].file != 0 ||
            planc_symbol_at(a->res, 0, t[i].offset) != index)
        {
            continue;
        }
        if (!with_decl && y.file == 0 && !y.from_macro && t[i].offset == y.name_offset)
        {
            continue;
        }
        if (n++)
        {
            sbuf_addc(b, ',');
        }
        if (new_name != NULL)
        {
            sbuf_adds(b, "{\"range\":");
            write_name_range(b, t[i].line, t[i].column, t[i].length);
            sbuf_adds(b, ",\"newText\":");
            json_write_cstring(b, new_name);
            sbuf_addc(b, '}');
        }
        else
        {
            sbuf_adds(b, "{\"uri\":");
            json_write_cstring(b, d->uri);
            sbuf_adds(b, ",\"range\":");
            write_name_range(b, t[i].line, t[i].column, t[i].length);
            sbuf_addc(b, '}');
        }
    }
    return n;
}

/* textDocument/references: a Location for every name of this document bound to the
 * declaration under the cursor (write_uses), the declaration's own name too when the
 * request's context.includeDeclaration is true; [] when the cursor is on no name. */
static void do_references(lsp_server *s, const json_value *id, const json_value *params,
                          lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    const json_value *inc;
    analysis a;
    planc_symbol_info y;
    int32_t index;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    inc = json_get(json_get(params, "context"), "includeDeclaration");
    index = symbol_at_position(d, &a, line, character, &y);
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    if (index >= 0)
    {
        write_uses(&b, d, &a, index, inc != NULL && inc->type == JSON_BOOL && inc->boolean, NULL);
    }
    sbuf_addc(&b, ']');
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    analysis_free(&a);
}

/* Is `name` a PLANC name: a letter, then letters, digits and "_" (RM 3801)? A new name
 * that is a reserved word is not checked here; the diagnostics after the rename show it. */
static int is_planc_name(const char *name)
{
    size_t i;

    if (name == NULL || !isalpha((unsigned char)name[0]))
    {
        return 0;
    }
    for (i = 1; name[i]; i++)
    {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_')
        {
            return 0;
        }
    }
    return 1;
}

/* textDocument/rename: a WorkspaceEdit that writes newName over the declaration's name
 * and every use of it in this document (write_uses). Refused (an error answer, nothing
 * changed) when the cursor is on no name, when the declaration is not in this document
 * (an included file, a macro call, IMPORT - its other places are not found), or when
 * newName is not a PLANC name. */
static void do_rename(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    const char *new_name = json_str(json_get(params, "newName"));
    analysis a;
    planc_symbol_info y;
    int32_t index;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    if (!is_planc_name(new_name))
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "rename: the new name is not a PLANC name");
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    index = symbol_at_position(d, &a, line, character, &y);
    if (index < 0 || y.file != 0 || y.from_macro || y.imported)
    {
        reply_error(o, id, ERR_INVALID_PARAMS,
                    index < 0 ? "rename: no declared name here"
                              : "rename: the name is declared outside this document");
        analysis_free(&a);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"changes\":{");
    json_write_cstring(&b, d->uri);
    sbuf_adds(&b, ":[");
    write_uses(&b, d, &a, index, 1, new_name);
    sbuf_adds(&b, "]}}");
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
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
    {
        return;
    }
    for (i = 0; i < s->ndocs; i++)
    {
        free_document(&s->docs[i]);
    }
    free(s->docs);
    free_include_paths(s);
    free(s);
}

int lsp_wants_exit(const lsp_server *s, int *status)
{
    if (status != NULL)
    {
        *status = s->exit_status;
    }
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

/* The CompletionItemKind (LSP 3.17) of a declaration. */
static int completion_kind(planc_symbol_kind k)
{
    switch (k)
    {
    case PLANC_SYM_MODULE:
        return 9; /* Module */
    case PLANC_SYM_ROUTINE:
    case PLANC_SYM_PROGRAM:
    case PLANC_SYM_MACRO:
        return 3; /* Function */
    case PLANC_SYM_CONSTANT:
        return 21; /* Constant */
    case PLANC_SYM_TYPE:
        return 22; /* Struct */
    case PLANC_SYM_ENUM_VALUE:
        return 20; /* EnumMember */
    case PLANC_SYM_LABEL:
        return 18; /* Reference */
    case PLANC_SYM_FIELD:
        return 5; /* Field */
    default:
        return 6; /* Variable */
    }
}

/* Can the declaration `y` be named at byte `offset` of the open document?
 * RULE: it is declared in front of the place (PLANC wants a name declared before it is
 *   used; a routine used before its body is predeclared with "?", and that entry is in
 *   front), and every module, routine or program it is declared in holds the place. A
 *   component of a record (its parent is a TYPE, or it is a FIELD) is not offered: it is
 *   named behind a record and ".", not alone.
 * WHY: the scope rules of RM 8.1 (a name is known in the block it is declared in, from
 *   its declaration on).
 *   A value of an enumeration is offered: its parent is the TYPE, and the TYPE's
 *   place decides.
 * LIMIT: the offsets of an included file cannot be compared with a place of the open
 *   document, so a name declared in an included file is offered without the order
 *   check, and a parent that lies in an included file is taken to hold the place.
 *   The components named alone inside USING are added by do_completion
 *   (planc_using_components), not here. */
static int visible_at(const planc_result *res, const planc_symbol_info *y, uint32_t offset)
{
    planc_symbol_info p;
    int32_t up = y->parent;
    int guard = 64;
    if (y->kind == PLANC_SYM_FIELD)
    {
        return 0;
    }
    if (y->file == 0 && !y->from_macro && y->name_offset >= offset)
    {
        return 0;
    }
    while (up >= 0 && guard-- > 0)
    {
        if (!planc_symbol_get(res, (size_t)up, &p))
        {
            return 0;
        }
        if (p.kind == PLANC_SYM_TYPE && y->kind != PLANC_SYM_ENUM_VALUE)
        {
            return 0;
        }
        if (p.kind != PLANC_SYM_TYPE && p.file == 0 && !p.from_macro &&
            (offset < p.decl_offset ||
             (p.decl_length != 0 && offset > p.decl_offset + p.decl_length)))
        {
            return 0;
        }
        up = p.parent;
    }
    return 1;
}

/* Two names the same but for the case of the letters (PLANC does not tell them apart). */
static int same_name(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
    {
        if (toupper((unsigned char)*a) != toupper((unsigned char)*b))
        {
            return 0;
        }
    }
    return *a == *b;
}

/* A name and a piece of the text the same but for the case of the letters. */
static int same_name_n(const char *name, const char *text, size_t len)
{
    size_t k;
    for (k = 0; k < len; k++)
    {
        if (name[k] == 0 || toupper((unsigned char)name[k]) != toupper((unsigned char)text[k]))
        {
            return 0;
        }
    }
    return name[len] == 0;
}

/* A character that goes on with a name: a letter, a digit or '_' (src/planc/fe/lexer.c). */
static int name_char(int c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* The components of the record declaration `decl` is (planc_record_components), in a
 * block the caller frees; *n is their number. NULL when there are none. */
static int32_t *components_of(const planc_result *res, size_t decl, size_t *n)
{
    int32_t *ix;
    *n = planc_record_components(res, decl, NULL, 0);
    if (*n == 0)
    {
        return NULL;
    }
    ix = malloc(*n * sizeof *ix);
    if (ix == NULL)
    {
        *n = 0;
        return NULL;
    }
    planc_record_components(res, decl, ix, *n);
    return ix;
}

#define MEMBER_CHAIN 16

/* Is the place behind a record and "." (with part of a component name typed, or none)?
 * Returns 0 when it is not; 1 when it is and *decl is the declaration whose record's
 * components can be named there; -1 when it is behind a "." but what stands in front
 * cannot be worked out.
 * RULE: going back from the place over the name typed so far, a "." must come; in front
 *   of it a name, maybe with index brackets ("folk(i).", RM 5209-5223); in front of that
 *   name another "." makes a chain "a.b.c" (RM 5355, 5396). The first name is bound by
 *   the front end (planc_symbol_at); each name after it is a component of the record the
 *   one before it is, or points at (RM 5343-5349: a pointer is followed without a mark).
 * LIMIT: no blanks around the "." and inside the chain; the index brackets must close on
 *   the same line, and a bracket inside a string in them is counted. An operand that is
 *   no name (a call, IND(p)) gives -1. */
static int member_target(const planc_result *res, const char *text, uint32_t offset,
                         int32_t *decl)
{
    uint32_t p = offset;
    uint32_t start[MEMBER_CHAIN];
    uint32_t len[MEMBER_CHAIN];
    int n = 0;
    int i;
    int32_t cur;

    while (p > 0 && name_char(text[p - 1]))
    {
        p--;
    }
    if (p == 0 || text[p - 1] != '.')
    {
        return 0;
    }
    for (;;)
    {
        uint32_t end;
        p--; /* on the "." */
        if (p > 0 && text[p - 1] == ')')
        {
            int depth = 0;
            while (p > 0)
            {
                char c = text[--p];
                if (c == '\n')
                {
                    return -1;
                }
                if (c == ')')
                {
                    depth++;
                }
                else if (c == '(' && --depth == 0)
                {
                    break;
                }
            }
            if (depth != 0)
            {
                return -1;
            }
        }
        end = p;
        while (p > 0 && name_char(text[p - 1]))
        {
            p--;
        }
        if (p == end || n == MEMBER_CHAIN || isdigit((unsigned char)text[p]))
        {
            return -1;
        }
        start[n] = p;
        len[n] = end - p;
        n++;
        if (p == 0 || text[p - 1] != '.')
        {
            break;
        }
    }
    cur = planc_symbol_at(res, 0, start[n - 1]);
    for (i = n - 2; i >= 0 && cur >= 0; i--)
    {
        size_t k, nc;
        int32_t *ix = components_of(res, (size_t)cur, &nc);
        planc_symbol_info c;
        cur = -1;
        for (k = 0; k < nc; k++)
        {
            if (planc_symbol_get(res, (size_t)ix[k], &c) && c.name != NULL &&
                same_name_n(c.name, text + start[i], len[i]))
            {
                cur = ix[k];
                break;
            }
        }
        free(ix);
    }
    if (cur < 0)
    {
        return -1;
    }
    *decl = cur;
    return 1;
}

/* One completion item for a declaration. */
static void completion_item(sbuf *b, int *first, const planc_symbol_info *y)
{
    if (!*first)
    {
        sbuf_addc(b, ',');
    }
    *first = 0;
    sbuf_adds(b, "{\"label\":");
    json_write_cstring(b, y->name);
    sbuf_addf(b, ",\"kind\":%d", completion_kind(y->kind));
    if (y->type_text != NULL)
    {
        sbuf_adds(b, ",\"detail\":");
        json_write_cstring(b, y->type_text);
    }
    sbuf_addc(b, '}');
}

/* Is a name among the declarations ix[from..n)? */
static int name_among(const planc_result *res, const char *name, const int32_t *ix, size_t from,
                      size_t n)
{
    planc_symbol_info z;
    size_t k;
    for (k = from; k < n; k++)
    {
        if (planc_symbol_get(res, (size_t)ix[k], &z) && z.name != NULL && same_name(z.name, name))
        {
            return 1;
        }
    }
    return 0;
}

/* textDocument/completion. The answer is a CompletionList that is complete (isIncomplete
 * false).
 * Behind a record and "." (member_target): the components of that record and nothing
 *   else; an empty list when what stands in front of the "." cannot be worked out. A
 *   record component is a name of the record type, declared between RECORD and ENDRECORD
 *   (RM 5160-5179), named behind the record and "." (RM 5343).
 * Anywhere else: the reserved words of PLANC (RM 3389-3407, the table of the front end),
 *   the components that can be named alone because of the USING blocks around the place
 *   (planc_using_components; RM 6723-6819), and every name declared in front of the
 *   place that can be named there (visible_at). A name is offered once: of two USING
 *   items with the same component the later one (RM 6787-6815), a USING component before
 *   a declared name of the same spelling (a USING scope hides names, RM 6815), and a name
 *   declared twice ("?" and the real one) once. */
static void do_completion(lsp_server *s, const json_value *id, const json_value *params, lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    analysis a;
    planc_symbol_info y, z;
    uint32_t offset;
    sbuf b;
    size_t i, j, n, nu = 0;
    int32_t *uix = NULL;
    int32_t decl = -1;
    int member;
    int first = 1;
    int kw;

    if (d == NULL)
    {
        return;
    }
    if (!position_offset(d, line, character, &offset))
    {
        reply_result(o, id, "null");
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"isIncomplete\":false,\"items\":[");
    member = member_target(a.res, d->text, offset, &decl);
    if (member != 0)
    {
        size_t nc = 0;
        int32_t *ix = member > 0 ? components_of(a.res, (size_t)decl, &nc) : NULL;
        for (i = 0; i < nc; i++)
        {
            if (planc_symbol_get(a.res, (size_t)ix[i], &y) && y.name != NULL && y.name[0] != 0)
            {
                completion_item(&b, &first, &y);
            }
        }
        free(ix);
        goto done;
    }
    for (kw = 1; kw < (int)PLANC_KW_COUNT; kw++)
    {
        const char *w = planc_keyword_name((planc_keyword)kw);
        if (w == NULL || w[0] == 0)
        {
            continue;
        }
        if (!first)
        {
            sbuf_addc(&b, ',');
        }
        first = 0;
        sbuf_adds(&b, "{\"label\":");
        json_write_cstring(&b, w);
        sbuf_adds(&b, ",\"kind\":14}"); /* Keyword */
    }
    nu = planc_using_components(a.res, 0, offset, NULL, 0);
    uix = nu ? malloc(nu * sizeof *uix) : NULL;
    if (uix == NULL)
    {
        nu = 0;
    }
    planc_using_components(a.res, 0, offset, uix, nu);
    for (i = 0; i < nu; i++)
    {
        /* the later entry of a name is the one a plain name means */
        if (planc_symbol_get(a.res, (size_t)uix[i], &y) && y.name != NULL && y.name[0] != 0 &&
            !name_among(a.res, y.name, uix, i + 1, nu))
        {
            completion_item(&b, &first, &y);
        }
    }
    n = planc_symbol_count(a.res);
    for (i = 0; i < n; i++)
    {
        int seen = 0;
        if (!planc_symbol_get(a.res, i, &y) || y.name == NULL || y.name[0] == 0 ||
            !visible_at(a.res, &y, offset) || name_among(a.res, y.name, uix, 0, nu))
        {
            continue;
        }
        for (j = 0; j < i && !seen; j++)
        {
            if (planc_symbol_get(a.res, j, &z) && z.name != NULL && same_name(z.name, y.name) &&
                visible_at(a.res, &z, offset))
            {
                seen = 1;
            }
        }
        if (seen)
        {
            continue;
        }
        completion_item(&b, &first, &y);
    }
done:
    free(uix);
    sbuf_adds(&b, "]}");
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    analysis_free(&a);
}

/* textDocument/signatureHelp: in the brackets of a call of a routine declared in the
 * source, the declaration of that routine (type_text, as hover shows it) and which
 * argument the place is in.
 * RULE: going back from the place, the "(" that is not closed before the place, with a
 *   name right in front of it, is the call; the commas between that "(" and the place
 *   that stand in no inner bracket and no string count the argument. The name must be
 *   bound to a ROUTINE (planc_symbol_at): an array element "a(1)" and a standard routine
 *   (OUTPUT, which has no declaration in the source) give null.
 * LIMIT: the brackets are counted in the text of the line of the place and the lines in
 *   front of it, with '...' strings skipped and % comments of a line skipped; text that
 *   $IF leaves out is counted too. The parameter list is given as one label, without
 *   the ranges of the single parameters. */
static void do_signature_help(lsp_server *s, const json_value *id, const json_value *params,
                              lsp_out *o)
{
    long line = 0;
    long character = 0;
    document *d = position_params(s, id, params, 1, &line, &character, o);
    analysis a;
    planc_symbol_info y;
    uint32_t offset, p, name_end;
    int depth = 0, args = 0, found = 0;
    int32_t index;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    if (!position_offset(d, line, character, &offset))
    {
        reply_result(o, id, "null");
        return;
    }
    /* back from the place to the "(" of the call; a quote toggles a string (PLANC has
     * no other quote), so the line is read from its start to find which quotes are
     * open: simple and enough for one line, a string never goes over a line end */
    for (p = offset; p > 0 && !found;)
    {
        uint32_t ls = p, k;
        int inq = 0;
        uint32_t cut;
        while (ls > 0 && (d->text[ls - 1] & 0x7F) != '\n' && (d->text[ls - 1] & 0x7F) != '\r')
        {
            ls--;
        }
        /* a % outside a string ends the code of the line (a comment) */
        cut = p;
        for (k = ls; k < p; k++)
        {
            char c = (char)(d->text[k] & 0x7F);
            if (c == '\'')
            {
                inq = !inq;
            }
            else if (c == '%' && !inq)
            {
                cut = k;
                break;
            }
        }
        /* inq now says whether the place itself lies in a string (when no % cut the
         * line): the backward walk starts in that state */
        if (cut != p)
        {
            inq = 0;
        }
        for (k = cut; k > ls && !found; k--)
        {
            char c = (char)(d->text[k - 1] & 0x7F);
            if (c == '\'')
            {
                inq = !inq;
            }
            else if (!inq && c == ')')
            {
                depth++;
            }
            else if (!inq && c == '(')
            {
                if (depth == 0)
                {
                    found = 1;
                    p = k - 1;
                    break;
                }
                depth--;
            }
            else if (!inq && c == ',' && depth == 0)
            {
                args++;
            }
        }
        if (!found)
        {
            /* the line before: past its line end */
            if (ls == 0)
            {
                break;
            }
            p = ls - 1;
            if ((d->text[p] & 0x7F) == '\n' && p > 0 && (d->text[p - 1] & 0x7F) == '\r')
            {
                p--;
            }
        }
    }
    if (!found)
    {
        reply_result(o, id, "null");
        return;
    }
    name_end = p;
    while (name_end > 0 &&
           ((d->text[name_end - 1] & 0x7F) == ' ' || (d->text[name_end - 1] & 0x7F) == '\t'))
    {
        name_end--;
    }
    if (name_end == 0 || !(isalnum((unsigned char)(d->text[name_end - 1] & 0x7F)) ||
                           (d->text[name_end - 1] & 0x7F) == '_'))
    {
        reply_result(o, id, "null");
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    index = planc_symbol_at(a.res, 0, name_end - 1);
    if (index < 0 || !planc_symbol_get(a.res, (size_t)index, &y) || y.kind != PLANC_SYM_ROUTINE ||
        y.type_text == NULL)
    {
        reply_result(o, id, "null");
        analysis_free(&a);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"signatures\":[{\"label\":");
    json_write_cstring(&b, y.type_text);
    sbuf_addf(&b, "}],\"activeSignature\":0,\"activeParameter\":%d}", args);
    if (b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, b.data);
    }
    sbuf_free(&b);
    analysis_free(&a);
}

/* textDocument/semanticTokens/full: find the document, then send its tokens. */
static void do_semantic_tokens(lsp_server *s, const json_value *id, const json_value *params,
                               lsp_out *out)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    document *d = uri != NULL ? find_document(s, uri) : NULL;
    if (uri == NULL)
    {
        reply_error(out, id, ERR_INVALID_PARAMS, "Invalid params: textDocument.uri is missing");
    }
    else if (d == NULL)
    {
        reply_error(out, id, ERR_INVALID_PARAMS, "Invalid params: the document is not open");
    }
    else
    {
        semantic_tokens(d, id, out);
    }
}

/*
 * The state gate of lsp_handle: exit, the messages before initialize and the messages after
 * shutdown. Returns 1 if the message is dealt with, 0 if it goes on to the method table.
 */
static int gate_by_state(lsp_server *s, const char *method, const json_value *id,
                         const json_value *params, lsp_out *out)
{
    int is_request = id != NULL;

    /* exit ends the server at any time (LSP 3.17, "Exit Notification"): status 0 if
     * shutdown came before it, 1 if not.
     * ORDER MATTERS: this test stands before the "not initialized" and "shut down"
     * tests below, because exit must work in both of those states.
     * The two status numbers were written from memory of the specification's text
     * (docs/tools/lsp-notes.md section 3, the list at the end). */
    if (strcmp(method, "exit") == 0)
    {
        s->exit = 1;
        s->exit_status = s->shutdown ? 0 : 1;
        return 1;
    }

    if (!s->initialized)
    {
        /* Before initialize: a request gets ServerNotInitialized, a notification is
         * dropped (LSP 3.17, "Initialize Request"). Written from memory of that text;
         * only the number -32002 was looked up (docs/tools/lsp-notes.md section 3). */
        if (strcmp(method, "initialize") == 0 && is_request)
        {
            do_initialize(s, id, params, out);
        }
        else if (is_request)
        {
            reply_error(out, id, ERR_NOT_INITIALIZED, "the server has not been initialized");
        }
        return 1;
    }
    if (s->shutdown)
    {
        /* After shutdown: a request gets InvalidRequest, a notification is dropped
         * (LSP 3.17, "Shutdown Request"). Written from memory of that text, as above. */
        if (is_request)
        {
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: the server has been shut down");
        }
        return 1;
    }
    return 0;
}

/* ---- formatting ---------------------------------------------------------------------- */

/* The longest line formatting may make. A line of 150 characters or more is LINE IS TOO
 * LONG on PLANC-100 F and one of 256 or more on PLANC-500 G (PLANC044 in the message table;
 * lexer.c; probes LLE301, LLE450). The smaller limit is taken whatever the target, so that
 * a formatted source never gets that error on either machine. */
#define FORMAT_LINE_LIMIT 150

/* How far each step of nesting is indented: two blanks.
 * COPIED FROM the layout of the tutorial programs (tests/tutorial, 227 .PLNC files) and the
 * loop examples of the reference manual (ND-60.117.5, chapter 7, RM 7180-7244: two blanks).
 * Other examples of the manual use three or four (RM 2902, RM 3082); every one of them puts
 * a body one step in and the END word back at the level of the word that opened it, which
 * is what is copied. The editor's tabSize and insertSpaces are not read: no source says the
 * layout should follow them. */
#define FORMAT_STEP 2

/* Words that open a block: the lines after them go one step in, until the closing word.
 * IF ... ENDIF, CASE ... ENDCASE, RECORD ... ENDRECORD, and DO, which stands in
 * FOR ... DO ... ENDFOR, ON ... DO ... ENDON and DO ... ENDDO (RM chapter 7; tutorial
 * T1311, T1109, T0908 and the DO loops of chapter 10). FOR and ON are not counted: their
 * DO is. And USING ... ENDUSING (tutorial T0904, T0907, T2106: the statements between one
 * step in): USING is no reserved word, the lexer gives a name, so it counts only where a
 * statement begins (`stmt_start`), as the parser takes it (parse_statement). On PLANC-100 F
 * the words are plain names (probes FUSE01-FUSE06); counting them there moves blanks only. */
static int format_opens(const planc_token *k, int stmt_start)
{
    if (k->kind == PLANC_TOK_IDENT)
    {
        return stmt_start && k->text != NULL && strcmp(k->text, "USING") == 0;
    }
    if (k->kind != PLANC_TOK_KEYWORD)
    {
        return 0;
    }
    return k->sub == PLANC_KW_IF || k->sub == PLANC_KW_CASE || k->sub == PLANC_KW_RECORD ||
           k->sub == PLANC_KW_DO;
}

/* Words that close a block opened by format_opens. ENDROUTINE and ENDMODULE are not here:
 * routine bodies come from the declarations (format_routine_depth), and the body of the
 * module is not indented. */
static int format_closes(const planc_token *k, int stmt_start)
{
    if (k->kind == PLANC_TOK_IDENT)
    {
        return stmt_start && k->text != NULL && strcmp(k->text, "ENDUSING") == 0;
    }
    if (k->kind != PLANC_TOK_KEYWORD)
    {
        return 0;
    }
    return k->sub == PLANC_KW_ENDIF || k->sub == PLANC_KW_ENDCASE ||
           k->sub == PLANC_KW_ENDRECORD || k->sub == PLANC_KW_ENDDO || k->sub == PLANC_KW_ENDFOR ||
           k->sub == PLANC_KW_ENDON;
}

/* Words that stand one step out when they begin a line, at the level of the word that
 * opened the block: the closing words (ENDUSING too); ELSE and ELSIF of IF; INCASE and ELSE of CASE
 * (tutorial T1311, T0709 and the CASE programs of chapter 8: INCASE at the level of CASE,
 * its statements one step in); EXITFOR and EXITWHILE (the tutorial's loops with an exit:
 * the word one step out, the statements after it at the level of the body). */
static int format_steps_out(const planc_token *k)
{
    if (format_closes(k, 1))
    {
        return 1;
    }
    return k->kind == PLANC_TOK_KEYWORD &&
           (k->sub == PLANC_KW_ELSE || k->sub == PLANC_KW_ELSIF || k->sub == PLANC_KW_INCASE ||
            k->sub == PLANC_KW_EXITFOR || k->sub == PLANC_KW_EXITWHILE);
}

/* How many routine or program bodies of the open document hold the line that begins with
 * the token `first`. A body is from the heading to the end of ENDROUTINE (decl_offset and
 * decl_length of the declaration, planc.h); the heading line and the ENDROUTINE line stand
 * at the level of the routine, the lines between go one step in (tutorial: every PROGRAM
 * and ROUTINE). The body of the MODULE is not indented (tutorial: every module). A body in
 * an included file or in the text of a macro call does not count. */
static int format_routine_depth(const planc_result *res, const planc_token *first)
{
    planc_symbol_info y;
    size_t i;
    size_t n = planc_symbol_count(res);
    int depth = 0;

    for (i = 0; i < n; i++)
    {
        uint32_t end;
        if (!planc_symbol_get(res, i, &y) || y.file != 0 || y.from_macro || y.predeclared ||
            y.decl_length == 0 || (y.kind != PLANC_SYM_ROUTINE && y.kind != PLANC_SYM_PROGRAM))
        {
            continue;
        }
        end = y.decl_offset + y.decl_length;
        if (first->offset <= y.decl_offset || first->offset >= end)
        {
            continue;
        }
        if (first->kind == PLANC_TOK_KEYWORD && first->sub == PLANC_KW_ENDROUTINE &&
            first->offset + first->length == end)
        {
            continue; /* its own ENDROUTINE */
        }
        depth++;
    }
    return depth;
}

/* One edit: the bytes [from, to) of line `line` (all counted from 0) become `blanks`
 * blanks. */
static void format_edit(sbuf *b, int *first, uint32_t line, size_t from, size_t to, int blanks)
{
    int i;

    if (!*first)
    {
        sbuf_addc(b, ',');
    }
    *first = 0;
    sbuf_adds(b, "{\"range\":{\"start\":");
    write_position(b, line + 1, (uint32_t)from + 1);
    sbuf_adds(b, ",\"end\":");
    write_position(b, line + 1, (uint32_t)to + 1);
    sbuf_adds(b, "},\"newText\":\"");
    for (i = 0; i < blanks; i++)
    {
        sbuf_addc(b, ' ');
    }
    sbuf_adds(b, "\"}");
}

/* Does the line whose first character that is not a blank is at `f` keep the blanks in
 * front of it? `ft` is the token that begins at `f`, or NULL. The rules: do_formatting. A
 * label ("again : n + 1 =: n") is indented as any statement: the tutorial writes labels at
 * the level of the body (T0606, T0607, T1103, T1108, T1405, T1407), in one program at the
 * start of the line (T2004). */
static int format_keeps_start(const document *d, const planc_token *ft, size_t f)
{
    return ft == NULL || ft->kind == PLANC_TOK_DIRECTIVE || (d->text[f] & 0x7F) == '$';
}

/* textDocument/formatting: the blanks at the start of each line are set to the depth of
 * nesting (FORMAT_STEP each step), and the blanks and tabs at the end of a line are taken
 * away. Nothing else is changed: no line is joined or split (a line end ends a statement,
 * planc.h at PLANC_TOK_EOS), no blank between two tokens is touched, no letter changes
 * case.
 *
 * THE MEANING STAYS. Only blanks and tabs that belong to no token are changed, so the
 * tokens, their order and their lines stay the same; tests/tools/test_lsp.c formats every
 * tutorial program and checks that. The start of a line is LEFT AS IT IS:
 *   - when it follows a line that holds an '&': the line may be joined on to the one
 *     before, and the blanks at its start are then part of the statement or of a string
 *     (lexer.c rd_amp; probes LEX21, LEX32). Its end is left too;
 *   - when its first character begins no token of the document: text skipped by $IF that
 *     the lexer gives no token for, the middle of a string or comment;
 *   - when it begins with a compiler command ('$'): "$*" lines are handed on raw, and the
 *     tutorial writes them at the start of the line (T2004);
 *   - when a tab stands after its first character that is not a blank: the reader turns a
 *     tab into blanks up to the next tab stop, counted from the start of the line, so in a
 *     string the number of blanks would change with the indent (lexer.c tab_stop_after;
 *     probe LEX86, found by this formatter changing the program of that probe);
 *   - when it stands in the body of a $MACRO: the body is text that is put in where the
 *     macro is called (macros.inc, lex_text), and its layout is the writer's (the tutorial
 *     indents it, ch15). Its block words are not counted either;
 *   - when the new line would be longer than the old one and FORMAT_LINE_LIMIT or longer.
 * Blanks at the end of a line are left when a token covers them (a string or comment that
 * goes on).
 *
 * NOTHING IS CHANGED (the answer is an empty list) when the lexer found a token it could
 * not read, or the block words do not pair up: a closing word with no open block, a
 * step out past the left edge, or a block still open at the end. A source in that state
 * has no nesting to copy.
 *
 * LIMIT: the routine bodies come from the whole front end, the block words from the
 * lexer alone, so both arms of a $IF are counted; when that makes the block words not
 * pair up, nothing is changed. rangeFormatting is not offered. */
static void do_formatting(lsp_server *s, const json_value *id, const json_value *params,
                          lsp_out *o)
{
    long unused = 0;
    document *d = position_params(s, id, params, 0, &unused, &unused, o);
    planc_options opt;
    planc_source *src;
    planc_result *lex;
    analysis a;
    const planc_token *tok;
    size_t ntok = 0;
    int32_t *starts = NULL; /* per byte: index of the token that begins there, or -1 */
    char *covered = NULL;   /* per byte: 1 if inside a token (not its first byte) */
    size_t pos = 0;
    size_t t = 0;
    size_t i;
    uint32_t line = 0;
    int depth = 0;
    int bad = 0; /* 1: nothing is changed; -1: out of memory */
    int after_amp = 0;
    int in_macro = 0;   /* between $MACRO and $ENDMACRO */
    int stmt_start = 1; /* the next token begins a statement */
    int first = 1;
    sbuf b;

    if (d == NULL)
    {
        return;
    }
    memset(&opt, 0, sizeof opt);
    opt.keep_comments = 1; /* a comment line is indented too */
    opt.lexer_only = 1;
    src = planc_source_from_buffer(d->path, d->text, d->len);
    lex = src != NULL ? planc_analyse(src, &opt) : NULL;
    if (lex == NULL)
    {
        planc_source_free(src);
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    if (!analyse_document(s, d, &a))
    {
        planc_free(lex);
        planc_source_free(src);
        reply_error(o, id, ERR_INTERNAL, "out of memory");
        return;
    }
    tok = planc_tokens(lex, &ntok);
    starts = (int32_t *)malloc((d->len + 1) * sizeof *starts);
    covered = (char *)calloc(d->len + 1, 1);
    sbuf_init(&b);
    if (starts == NULL || covered == NULL)
    {
        bad = -1;
    }
    for (i = 0; bad == 0 && i <= d->len; i++)
    {
        starts[i] = -1;
    }
    for (i = 0; bad == 0 && i < ntok; i++)
    {
        const planc_token *k = &tok[i];
        uint32_t j;
        if (k->file != 0 || k->kind == PLANC_TOK_EOF)
        {
            continue;
        }
        if (k->kind == PLANC_TOK_ERROR)
        {
            bad = 1;
            break;
        }
        if (k->offset < d->len && starts[k->offset] < 0)
        {
            starts[k->offset] = (int32_t)i;
        }
        for (j = 1; j < k->length && k->offset + j < d->len; j++)
        {
            covered[k->offset + j] = 1;
        }
    }

    sbuf_addc(&b, '[');
    while (bad == 0 && pos < d->len)
    {
        size_t ls = pos;
        size_t le = pos;
        size_t f;
        size_t te;
        int has_amp = 0;
        int has_tab = 0; /* a tab after the first character that is not a blank */
        int line_depth = depth;
        int line_in_macro = in_macro;

        while (le < d->len && (d->text[le] & 0x7F) != '\r' && (d->text[le] & 0x7F) != '\n')
        {
            if ((d->text[le] & 0x7F) == '&')
            {
                has_amp = 1;
            }
            le++;
        }
        f = ls;
        while (f < le && (d->text[f] == ' ' || d->text[f] == '\t'))
        {
            f++;
        }
        for (te = f; te < le; te++)
        {
            if (d->text[te] == '\t')
            {
                has_tab = 1;
            }
        }
        te = le;
        while (te > ls && (d->text[te - 1] == ' ' || d->text[te - 1] == '\t') && !covered[te - 1])
        {
            te--;
        }

        /* The block words of the line, in order. */
        while (t < ntok && (tok[t].file != 0 || tok[t].offset < ls))
        {
            t++;
        }
        for (; t < ntok && tok[t].file == 0 && tok[t].offset <= le; t++)
        {
            const planc_token *k = &tok[t];
            if (k->kind == PLANC_TOK_DIRECTIVE && k->sub == PLANC_CMD_MACRO)
            {
                in_macro = 1;
            }
            else if (k->kind == PLANC_TOK_DIRECTIVE && k->sub == PLANC_CMD_ENDMACRO)
            {
                in_macro = 0;
            }
            else if (in_macro || k->kind == PLANC_TOK_COMMENT)
            {
                continue;
            }
            else if (format_opens(k, stmt_start))
            {
                depth++;
            }
            else if (format_closes(k, stmt_start) && --depth < 0)
            {
                bad = 1;
            }
            stmt_start = k->kind == PLANC_TOK_EOS;
        }

        if (f < le && !after_amp && !line_in_macro && !has_tab)
        {
            const planc_token *ft = starts[f] >= 0 ? &tok[starts[f]] : NULL;
            if (!format_keeps_start(d, ft, f))
            {
                int level = format_routine_depth(a.res, ft) + line_depth -
                            (format_steps_out(ft) ? 1 : 0);
                size_t new_len = (size_t)(level < 0 ? 0 : level) * FORMAT_STEP + (te - f);
                if (level < 0)
                {
                    bad = 1;
                }
                else if (new_len <= te - ls || new_len < FORMAT_LINE_LIMIT)
                {
                    int same = (f - ls) == (size_t)level * FORMAT_STEP;
                    size_t n;
                    for (n = ls; same && n < f; n++)
                    {
                        same = d->text[n] == ' ';
                    }
                    if (!same)
                    {
                        format_edit(&b, &first, line, 0, f - ls, level * FORMAT_STEP);
                    }
                }
            }
        }
        if (!after_amp && !line_in_macro && te < le)
        {
            /* on a line of blanks only, te == f == ls when no token covers them */
            format_edit(&b, &first, line, te - ls, le - ls, 0);
        }
        after_amp = has_amp;

        pos = le;
        if (pos < d->len)
        {
            if ((d->text[pos] & 0x7F) == '\r' && pos + 1 < d->len &&
                (d->text[pos + 1] & 0x7F) == '\n')
            {
                pos++;
            }
            pos++;
        }
        line++;
    }
    if (bad == 0 && depth != 0)
    {
        bad = 1;
    }
    sbuf_addc(&b, ']');
    if (bad < 0 || b.failed)
    {
        reply_error(o, id, ERR_INTERNAL, "out of memory");
    }
    else
    {
        reply_result(o, id, bad ? "[]" : b.data);
    }
    sbuf_free(&b);
    free(starts);
    free(covered);
    analysis_free(&a);
    planc_free(lex);
    planc_source_free(src);
}

/* The method table of lsp_handle, for a server that is initialized and not shut down. */
static void dispatch_method(lsp_server *s, const char *method, const json_value *id,
                            const json_value *params, lsp_out *out)
{
    int is_request = id != NULL;
    sbuf m;

    sbuf_init(&m);
    if (strcmp(method, "initialize") == 0)
    {
        if (is_request)
        {
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: initialize was sent before");
        }
    }
    else if (strcmp(method, "shutdown") == 0)
    {
        if (is_request)
        {
            s->shutdown = 1;
            reply_result(out, id, "null");
        }
    }
    else if (strcmp(method, "textDocument/didOpen") == 0)
    {
        do_did_open(s, params, out);
    }
    else if (strcmp(method, "textDocument/didChange") == 0)
    {
        do_did_change(s, params, out);
    }
    else if (strcmp(method, "textDocument/didClose") == 0)
    {
        do_did_close(s, params, out);
    }
    else if (strcmp(method, "textDocument/semanticTokens/full") == 0)
    {
        if (is_request)
        {
            do_semantic_tokens(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/hover") == 0)
    {
        if (is_request)
        {
            do_hover(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/definition") == 0)
    {
        if (is_request)
        {
            do_definition(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/documentSymbol") == 0)
    {
        if (is_request)
        {
            do_document_symbol(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/references") == 0)
    {
        if (is_request)
        {
            do_references(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/rename") == 0)
    {
        if (is_request)
        {
            do_rename(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/completion") == 0)
    {
        if (is_request)
        {
            do_completion(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/signatureHelp") == 0)
    {
        if (is_request)
        {
            do_signature_help(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/codeAction") == 0)
    {
        if (is_request)
        {
            do_code_action(s, id, params, out);
        }
    }
    else if (strcmp(method, "textDocument/formatting") == 0)
    {
        if (is_request)
        {
            do_formatting(s, id, params, out);
        }
    }
    else if (is_request)
    {
        /* Also for a request that starts with "$/", as the protocol asks (from memory
         * of the specification's text, not looked up: docs/tools/lsp-notes.md section
         * 3). This is where the requests of WHAT IS NOT IN at the top end up. */
        sbuf_addf(&m, "Method not found: %s", method);
        reply_error(out, id, ERR_METHOD_NOT_FOUND, m.failed ? "Method not found" : m.data);
    }
    /* Any other notification (initialized, $/cancelRequest, $/setTrace, ones this
     * server does not know) needs no answer and gets none. */
    sbuf_free(&m);
}

void lsp_handle(lsp_server *s, const char *message, size_t len, lsp_out *out)
{
    const char *why = NULL;
    const char *method;
    size_t at = 0;
    json_value *msg = json_parse(message, len, &why, &at);
    const json_value *id;
    sbuf m;

    sbuf_init(&m);
    if (msg == NULL)
    {
        sbuf_addf(&m, "Parse error: %s (at byte %" PRIu64 ")", why, (uint64_t)at);
        reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
        goto done;
    }
    if (msg->type != JSON_OBJECT)
    {
        /* An array would be a JSON-RPC batch; the Language Server Protocol has none. */
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: a message must be a JSON object");
        goto done;
    }
    id = json_get(msg, "id");
    if (id != NULL && id->type != JSON_NUMBER && id->type != JSON_STRING)
    {
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: the id must be a number or a string");
        goto done;
    }
    method = json_str(json_get(msg, "method"));
    if (method == NULL)
    {
        /* With "result" or "error" it is the answer to a request of ours. This server
         * sends no requests, so there is nothing to match it with: it is dropped. */
        if (json_get(msg, "result") == NULL && json_get(msg, "error") == NULL)
        {
            reply_error(out, id, ERR_INVALID_REQUEST, "Invalid Request: the message has no method");
        }
        goto done;
    }
    if (!gate_by_state(s, method, id, json_get(msg, "params"), out))
    {
        dispatch_method(s, method, id, json_get(msg, "params"), out);
    }

done:
    sbuf_free(&m);
    json_free(msg);
}
