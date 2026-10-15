/*
 * npl_lsp.c - the NPL language server: one message in, messages out. See npl_lsp.h.
 *
 * Every change of a document runs the whole NPL compiler over its text (the compiler takes a few milliseconds for a
 * file of the size of the SINTRAN units) and turns the records it keeps (npl_diag) into one
 * textDocument/publishDiagnostics. The compiler's output is the only source of diagnostics.
 */
#include "npl_lsp.h"

#include "json.h"
#include "npl.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define SERVER_NAME "npl"
#define SERVER_VERSION "0.1.0"

/* JSON-RPC and LSP error codes (LSP 3.17, "Error Codes"). */
#define ERR_PARSE (-32700)
#define ERR_INVALID_REQUEST (-32600)
#define ERR_METHOD_NOT_FOUND (-32601)
#define ERR_NOT_INITIALIZED (-32002)

typedef struct {
    char *uri;
    char *text;
    size_t len;
    long version;
} document;

struct npl_lsp {
    int initialized;     /* the initialize request has been answered */
    int shutdown;        /* the shutdown request has been answered */
    int exit, exit_status;
    document *docs;
    size_t ndocs;
};

/* ---- small things ------------------------------------------------------------------ */

static char *copy_bytes(const char *text, size_t len)
{
    char *c = (char *)malloc(len + 1);
    if (c != NULL) {
        if (len != 0) memcpy(c, text, len);
        c[len] = 0;
    }
    return c;
}

void npl_lsp_out_init(npl_lsp_out *o)
{
    o->v = NULL;
    o->n = 0;
}

void npl_lsp_out_free(npl_lsp_out *o)
{
    for (size_t i = 0; i < o->n; i++) free(o->v[i]);
    free(o->v);
    npl_lsp_out_init(o);
}

/* Hands the text in `b` to the list and empties `b`. If the memory has run out the message is dropped: there is nothing
 * that could still be sent in its place. */
static void out_take(npl_lsp_out *o, sbuf *b)
{
    char *text = sbuf_take(b, NULL);
    char **nv;
    if (text == NULL) return;
    nv = (char **)realloc(o->v, (o->n + 1) * sizeof *nv);
    if (nv == NULL) { free(text); return; }
    o->v = nv;
    o->v[o->n++] = text;
}

/* The id of a request, written back as it came (a number with its digits, a string as a string; null when it cannot be
 * read, as JSON-RPC 2.0 asks). */
static void write_id(sbuf *b, const json_value *id)
{
    if (id != NULL && id->type == JSON_NUMBER) sbuf_add(b, id->string, id->string_len);
    else if (id != NULL && id->type == JSON_STRING) json_write_string(b, id->string, id->string_len);
    else sbuf_adds(b, "null");
}

static void reply_error(npl_lsp_out *o, const json_value *id, int code, const char *message)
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
static void reply_result(npl_lsp_out *o, const json_value *id, const char *result)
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

/* window/logMessage of type 1 (Error): the way to tell the editor about a notification that could not be used, since a
 * notification has no answer. */
static void log_error(npl_lsp_out *o, const char *message)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"window/logMessage\",\"params\":{\"type\":1,\"message\":");
    json_write_cstring(&b, message);
    sbuf_adds(&b, "}}");
    out_take(o, &b);
}

/* ---- documents --------------------------------------------------------------------- */

static document *find_document(npl_lsp *s, const char *uri)
{
    for (size_t i = 0; i < s->ndocs; i++)
        if (strcmp(s->docs[i].uri, uri) == 0) return &s->docs[i];
    return NULL;
}

static void free_document(document *d)
{
    free(d->uri);
    free(d->text);
}

/* Opens the document, or gives it a new text if it is open already. NULL: no memory. */
static document *set_document(npl_lsp *s, const char *uri, const char *text, size_t len, long version)
{
    document *d = find_document(s, uri);
    char *t = copy_bytes(text, len);
    if (t == NULL) return NULL;
    if (d == NULL) {
        document *nd = (document *)realloc(s->docs, (s->ndocs + 1) * sizeof *nd);
        if (nd == NULL) { free(t); return NULL; }
        s->docs = nd;
        d = &s->docs[s->ndocs];
        memset(d, 0, sizeof *d);
        d->uri = copy_bytes(uri, strlen(uri));
        if (d->uri == NULL) { free(t); return NULL; }
        s->ndocs++;
    } else {
        free(d->text);
    }
    d->text = t;
    d->len = len;
    d->version = version;
    return d;
}

static void close_document(npl_lsp *s, document *d)
{
    size_t i = (size_t)(d - s->docs);
    free_document(d);
    memmove(&s->docs[i], &s->docs[i + 1], (s->ndocs - i - 1) * sizeof *d);
    s->ndocs--;
}

/* ---- diagnostics ------------------------------------------------------------------- */

/* The number of lines of the text (a text with no line break has one; one that ends with a line break has an empty last
 * line, as the editor counts them). */
static long count_lines(const document *d)
{
    long n = 1;
    for (size_t i = 0; i < d->len; i++)
        if (d->text[i] == '\n') n++;
    return n;
}

/* The length of line `line` (0-based), without its line break (CR LF or LF). */
static long line_length(const document *d, long line)
{
    size_t i = 0;
    long l = 0, n = 0;
    while (i < d->len && l < line) {
        if (d->text[i] == '\n') l++;
        i++;
    }
    while (i < d->len && d->text[i] != '\n' && d->text[i] != '\r') { n++; i++; }
    return n;
}

/* The protocol position of a record's 1-based line and column, kept inside the document: a line past the end goes to the
 * last line, a column past the end of its line to the end of the line. */
static void write_position(sbuf *b, const document *d, int line1, int col1)
{
    long lines = count_lines(d), line = line1 > 0 ? line1 - 1 : 0, col = col1 > 0 ? col1 - 1 : 0, len;
    if (line > lines - 1) line = lines - 1;
    len = line_length(d, line);
    if (col > len) col = len;
    sbuf_addf(b, "{\"line\":%ld,\"character\":%ld}", line, col);
}

/* The end of a record's range: end_col 0 means "to the end of the line". */
static void write_end_position(sbuf *b, const document *d, const npl_diag *g)
{
    if (g->end_col == 0) {
        long lines = count_lines(d), line = g->end_line > 0 ? g->end_line - 1 : 0;
        if (line > lines - 1) line = lines - 1;
        sbuf_addf(b, "{\"line\":%ld,\"character\":%ld}", line, line_length(d, line));
    } else {
        write_position(b, d, g->end_line, g->end_col);
    }
}

/* Runs the compiler over the document and sends textDocument/publishDiagnostics: one diagnostic for every record. */
static void publish_diagnostics(const document *d, npl_lsp_out *o)
{
    npl_result r;
    npl_options opt;
    sbuf b;

    memset(&r, 0, sizeof r);
    memset(&opt, 0, sizeof opt);
    opt.file_name = d->uri;
    npl_compile_ex(d->text, d->len, &opt, &r);

    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
    json_write_cstring(&b, d->uri);
    sbuf_addf(&b, ",\"version\":%ld,\"diagnostics\":[", d->version);
    for (size_t i = 0; i < r.ndiags; i++) {
        const npl_diag *g = &r.diags[i];
        sbuf m;
        sbuf_init(&m);
        sbuf_adds(&m, g->message);
        if (g->element[0]) sbuf_addf(&m, ": '%s'", g->element);
        sbuf_addf(&m, " (NPL-1896D: %s)", g->classic);
        if (i) sbuf_addc(&b, ',');
        sbuf_adds(&b, "{\"range\":{\"start\":");
        write_position(&b, d, g->line, g->col);
        sbuf_adds(&b, ",\"end\":");
        write_end_position(&b, d, g);
        sbuf_addf(&b, "},\"severity\":%d,\"code\":", g->severity == NPL_DIAG_ERROR ? 1 : g->severity == NPL_DIAG_WARNING ? 2 : 3);
        json_write_cstring(&b, g->code);
        sbuf_adds(&b, ",\"source\":\"" SERVER_NAME "\",\"message\":");
        json_write_cstring(&b, m.data);
        sbuf_adds(&b, ",\"data\":{\"classic\":");
        json_write_cstring(&b, g->classic);
        sbuf_adds(&b, ",\"routine\":");
        json_write_cstring(&b, g->routine);
        sbuf_adds(&b, ",\"element\":");
        json_write_cstring(&b, g->element);
        sbuf_adds(&b, "}}");
        sbuf_free(&m);
    }
    sbuf_adds(&b, "]}}");
    out_take(o, &b);
    npl_result_free(&r);
}

/* ---- the messages ------------------------------------------------------------------ */

static void do_initialize(npl_lsp *s, const json_value *id, npl_lsp_out *o)
{
    /* textDocumentSync.change = 1 is TextDocumentSyncKind.Full: every change brings the whole text.
     * MUST STAY IN STEP: what is offered here and what npl_lsp_handle answers. A capability added here without its branch
     * there makes the editor ask for something that gets MethodNotFound; do_did_change refuses a change with a range
     * because of the 1. */
    reply_result(o, id,
                 "{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,\"change\":1}},"
                 "\"serverInfo\":{\"name\":\"" SERVER_NAME "\",\"version\":\"" SERVER_VERSION "\"}}");
    s->initialized = 1;
}

static void do_did_open(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *text = json_get(td, "text");
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;

    if (uri == NULL || text == NULL || text->type != JSON_STRING) {
        log_error(o, SERVER_NAME ": textDocument/didOpen without textDocument.uri or textDocument.text was ignored");
        return;
    }
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, text->string, text->string_len, version);
    if (d == NULL) { log_error(o, SERVER_NAME ": out of memory while opening a document"); return; }
    publish_diagnostics(d, o);
}

static void do_did_change(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *changes = json_get(params, "contentChanges");
    const json_value *whole = NULL;
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;

    if (uri == NULL || changes == NULL || changes->type != JSON_ARRAY) {
        log_error(o, SERVER_NAME ": textDocument/didChange without textDocument.uri or contentChanges was ignored");
        return;
    }
    if (find_document(s, uri) == NULL) {
        log_error(o, SERVER_NAME ": textDocument/didChange for a document that is not open was ignored");
        return;
    }
    /* This server asked for whole-document changes: each entry is {"text": ...} and the last one is the document. An entry
     * with a "range" is a change to a part, which was not asked for; the document is then left as it is, and the editor is
     * told, because the text here would no longer be the text there. */
    for (size_t i = 0; i < changes->count; i++) {
        const json_value *c = changes->items[i];
        const json_value *t = json_get(c, "text");
        if (json_get(c, "range") != NULL || t == NULL || t->type != JSON_STRING) {
            log_error(o, SERVER_NAME ": textDocument/didChange with a change that is not the whole text was ignored "
                                     "(the server asks for whole-document changes)");
            return;
        }
        whole = t;
    }
    if (whole == NULL) return;                  /* an empty list: nothing changed */
    json_integer(json_get(td, "version"), &version);
    d = set_document(s, uri, whole->string, whole->string_len, version);
    if (d == NULL) { log_error(o, SERVER_NAME ": out of memory while changing a document"); return; }
    publish_diagnostics(d, o);
}

static void do_did_close(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    document *d;
    sbuf b;

    if (uri == NULL) {
        log_error(o, SERVER_NAME ": textDocument/didClose without textDocument.uri was ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL) return;
    /* Take the diagnostics of the closed document off the editor's list. */
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_adds(&b, ",\"diagnostics\":[]}}");
    out_take(o, &b);
    close_document(s, d);
}

/* ---- the server -------------------------------------------------------------------- */

npl_lsp *npl_lsp_new(void) { return (npl_lsp *)calloc(1, sizeof(npl_lsp)); }

void npl_lsp_free(npl_lsp *s)
{
    if (s == NULL) return;
    for (size_t i = 0; i < s->ndocs; i++) free_document(&s->docs[i]);
    free(s->docs);
    free(s);
}

int npl_lsp_wants_exit(const npl_lsp *s, int *status)
{
    if (status != NULL) *status = s->exit_status;
    return s->exit;
}

void npl_lsp_bad_frame(npl_lsp *s, const char *error, npl_lsp_out *out)
{
    sbuf m;
    (void)s;
    sbuf_init(&m);
    sbuf_addf(&m, "Parse error: %s", error);
    reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
    sbuf_free(&m);
}

void npl_lsp_handle(npl_lsp *s, const char *message, size_t len, npl_lsp_out *out)
{
    const char *why = NULL, *method;
    size_t at = 0;
    json_value *msg = json_parse(message, len, &why, &at);
    const json_value *id, *params;
    int is_request;
    sbuf m;

    sbuf_init(&m);
    if (msg == NULL) {
        sbuf_addf(&m, "Parse error: %s (at byte %lu)", why, (unsigned long)at);
        reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
        goto done;
    }
    if (msg->type != JSON_OBJECT) {
        /* An array would be a JSON-RPC batch; the Language Server Protocol has none. */
        reply_error(out, NULL, ERR_INVALID_REQUEST, "Invalid Request: a message must be a JSON object");
        goto done;
    }
    id = json_get(msg, "id");
    if (id != NULL && id->type != JSON_NUMBER && id->type != JSON_STRING) {
        reply_error(out, NULL, ERR_INVALID_REQUEST, "Invalid Request: the id must be a number or a string");
        goto done;
    }
    method = json_str(json_get(msg, "method"));
    if (method == NULL) {
        /* With "result" or "error" it is the answer to a request of ours. This server sends no requests, so there is
         * nothing to match it with: it is dropped. */
        if (json_get(msg, "result") == NULL && json_get(msg, "error") == NULL)
            reply_error(out, id, ERR_INVALID_REQUEST, "Invalid Request: the message has no method");
        goto done;
    }
    is_request = id != NULL;
    params = json_get(msg, "params");

    /* exit ends the server at any time (LSP 3.17, "Exit Notification"): status 0 if shutdown came before it, 1 if not.
     * ORDER MATTERS: this test stands before the "not initialized" and "shut down" tests below, because exit must work in
     * both of those states. */
    if (strcmp(method, "exit") == 0) {
        s->exit = 1;
        s->exit_status = s->shutdown ? 0 : 1;
        goto done;
    }
    if (!s->initialized) {
        /* Before initialize: a request gets ServerNotInitialized, a notification is dropped (LSP 3.17, "Initialize
         * Request"). */
        if (strcmp(method, "initialize") == 0 && is_request) do_initialize(s, id, out);
        else if (is_request) reply_error(out, id, ERR_NOT_INITIALIZED, "the server has not been initialized");
        goto done;
    }
    if (s->shutdown) {
        /* After shutdown: a request gets InvalidRequest, a notification is dropped (LSP 3.17, "Shutdown Request"). */
        if (is_request) reply_error(out, id, ERR_INVALID_REQUEST, "Invalid Request: the server has been shut down");
        goto done;
    }

    if (strcmp(method, "initialize") == 0) {
        if (is_request) reply_error(out, id, ERR_INVALID_REQUEST, "Invalid Request: initialize was sent before");
    } else if (strcmp(method, "shutdown") == 0) {
        if (is_request) { s->shutdown = 1; reply_result(out, id, "null"); }
    } else if (strcmp(method, "textDocument/didOpen") == 0) {
        do_did_open(s, params, out);
    } else if (strcmp(method, "textDocument/didChange") == 0) {
        do_did_change(s, params, out);
    } else if (strcmp(method, "textDocument/didClose") == 0) {
        do_did_close(s, params, out);
    } else if (is_request) {
        sbuf_addf(&m, "Method not found: %s", method);
        reply_error(out, id, ERR_METHOD_NOT_FOUND, m.failed ? "Method not found" : m.data);
    }
    /* Any other notification (initialized, $/cancelRequest, textDocument/didSave, ones this server does not know) needs no
     * answer and gets none. */

done:
    sbuf_free(&m);
    json_free(msg);
}

/* ---- The editor mode of the npl program: npl --lsp --------------------------------------------------------------
 *
 * Reads frames from standard input and writes frames to standard output until the editor says "exit" or the input
 * ends. The frame reader is frame.h (src/lsp), shared with the PLANC server; everything else is npl_lsp_handle above.
 *
 * RULE: no printf to standard output anywhere in the server or in what it calls (the compiler library included). One
 * stray line there breaks the frame count and the editor loses the connection. Messages for a person go to standard
 * error, or to the editor as window/logMessage (log_error above). */
#include "frame.h"
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static int serve_read_stdin(void *user)
{
    int c = getc((FILE *)user);
    return c == EOF ? -1 : c;
}

/* Writes each message as one frame and empties the list. Returns 0 if the output cannot be written any more (the
 * editor has gone). */
static int serve_send_all(npl_lsp_out *out)
{
    int ok = 1;
    for (size_t i = 0; i < out->n; i++) {
        size_t n = strlen(out->v[i]);
        if (fprintf(stdout, "Content-Length: %lu\r\n\r\n", (unsigned long)n) < 0 || fwrite(out->v[i], 1, n, stdout) != n) ok = 0;
    }
    if (fflush(stdout) != 0) ok = 0;
    npl_lsp_out_free(out);
    return ok;
}

int npl_lsp_serve(void)
{
    npl_lsp *server = npl_lsp_new();
    npl_lsp_out out;
    int status = 1;     /* the input ending without "exit" is not a clean end */

    if (server == NULL) {
        fputs("npl --lsp: out of memory\n", stderr);
        return 1;
    }
#ifdef _WIN32
    /* Text mode would turn LF into CR LF on the way out and stop at a Ctrl-Z on the way in; the frames are counted in
     * bytes. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    npl_lsp_out_init(&out);
    for (;;) {
        char *body = NULL;
        size_t len = 0;
        const char *error = NULL;
        int got = lsp_read_frame(serve_read_stdin, stdin, &body, &len, &error);

        if (got == LSP_FRAME_END) break;
        if (got == LSP_FRAME_BAD) npl_lsp_bad_frame(server, error, &out);
        else npl_lsp_handle(server, body, len, &out);
        free(body);
        if (!serve_send_all(&out)) break;
        if (npl_lsp_wants_exit(server, &status)) break;
    }
    npl_lsp_out_free(&out);
    npl_lsp_free(server);
    return status;
}
