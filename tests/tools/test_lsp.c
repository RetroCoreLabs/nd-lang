/*
 * test_lsp.c - the language server (src/lsp/server.c).
 *
 * The server is a function from one message to the messages it sends back, so every
 * case here hands it strings and reads the answers with the JSON reader. No process
 * is started and nothing is read from standard input.
 */
#include "ttest.h"
#include "json.h"
#include "lint.h"
#include "lsp.h"

#include <stdlib.h>

/* ---- helpers ----------------------------------------------------------------------- */

/* Sends one message. The answers are in *out afterwards. */
static void send(lsp_server *s, const char *message, lsp_out *out)
{
    lsp_out_free(out);
    lsp_handle(s, message, strlen(message), out);
}

/* The n-th answer, read as JSON (to be freed), or NULL. */
static json_value *answer(const lsp_out *out, size_t n)
{
    if (n >= out->n)
        return NULL;
    return json_parse(out->v[n], strlen(out->v[n]), NULL, NULL);
}

/* The number under a key, or -999999 if there is none. */
static long num(const json_value *v, const char *key)
{
    long n = -999999;
    json_integer(json_get(v, key), &n);
    return n;
}

/* The error code of an answer, or 0 if it is not an error. */
static long error_code(const json_value *v)
{
    const json_value *e = json_get(v, "error");
    return e != NULL ? num(e, "code") : 0;
}

static const char INITIALIZE[] =
    "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\","
    "\"params\":{\"processId\":null,\"rootUri\":null,\"capabilities\":{}}}";

/* A server that has been through initialize and initialized. */
static lsp_server *started(lsp_out *out)
{
    lsp_server *s = lsp_server_new();

    lsp_out_init(out);
    CHECK(s != NULL);
    if (s == NULL)
        return NULL;
    send(s, INITIALIZE, out);
    CHECK_INT(out->n, 1);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}", out);
    CHECK_INT(out->n, 0);
    return s;
}

/* Builds a didOpen or didChange message for a text. `open` is 1 for didOpen. */
static char *document_message(int open, const char *uri, long version, const char *text)
{
    sbuf b;

    sbuf_init(&b);
    if (open) {
        sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\","
                      "\"params\":{\"textDocument\":{\"uri\":");
        json_write_cstring(&b, uri);
        sbuf_addf(&b, ",\"languageId\":\"planc\",\"version\":%ld,\"text\":", version);
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}}}");
    } else {
        sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\","
                      "\"params\":{\"textDocument\":{\"uri\":");
        json_write_cstring(&b, uri);
        sbuf_addf(&b, ",\"version\":%ld},\"contentChanges\":[{\"text\":", version);
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}]}}");
    }
    return sbuf_take(&b, NULL);
}

static void open_or_change(lsp_server *s, int open, const char *uri, long version,
                           const char *text, lsp_out *out)
{
    char *m = document_message(open, uri, version, text);

    CHECK(m != NULL);
    if (m != NULL)
        send(s, m, out);
    free(m);
}

/* Checks that the message is textDocument/publishDiagnostics for this uri and gives
 * its list of diagnostics (owned by `msg`), or NULL. */
static const json_value *diagnostics_of(const json_value *msg, const char *uri)
{
    const json_value *params = json_get(msg, "params"), *list;

    CHECK_STR(json_str(json_get(msg, "jsonrpc")), "2.0");
    CHECK_STR(json_str(json_get(msg, "method")), "textDocument/publishDiagnostics");
    CHECK(json_get(msg, "id") == NULL);             /* a notification has no id */
    CHECK_STR(json_str(json_get(params, "uri")), uri);
    list = json_get(params, "diagnostics");
    CHECK(list != NULL && list->type == JSON_ARRAY);
    return list != NULL && list->type == JSON_ARRAY ? list : NULL;
}

/* Checks one diagnostic: its range (0-based), severity, code and message. */
static void check_diagnostic(const json_value *d, long sl, long sc, long el, long ec,
                             long severity, const char *code, const char *message)
{
    const json_value *range = json_get(d, "range");

    CHECK_INT(num(json_get(range, "start"), "line"), sl);
    CHECK_INT(num(json_get(range, "start"), "character"), sc);
    CHECK_INT(num(json_get(range, "end"), "line"), el);
    CHECK_INT(num(json_get(range, "end"), "character"), ec);
    CHECK_INT(num(d, "severity"), severity);
    CHECK_STR(json_str(json_get(d, "code")), code);
    CHECK_STR(json_str(json_get(d, "source")), "planc");
    CHECK_STR(json_str(json_get(d, "message")), message);
}

/* A program with a store into a name that is not declared, on its sixth line. */
static const char WITH_ERROR[] =
    "MODULE t\n"
    "INTEGER ARRAY : stack(0:200)\n"
    "INTEGER : a, b\n"
    "PROGRAM : main\n"
    "INISTACK stack\n"
    "1 =: zzz\n"
    "ENDROUTINE\n"
    "ENDMODULE\n";

/* The same with the name declared. */
static const char FIXED[] =
    "MODULE t\n"
    "INTEGER ARRAY : stack(0:200)\n"
    "INTEGER : a, b\n"
    "PROGRAM : main\n"
    "INISTACK stack\n"
    "1 =: a\n"
    "ENDROUTINE\n"
    "ENDMODULE\n";

/* ---- start and end ----------------------------------------------------------------- */

static void initialize_says_what_the_server_can_do(void)
{
    lsp_server       *s = lsp_server_new();
    lsp_out           out;
    json_value       *v;
    const json_value *caps, *sync, *sem, *types;
    int               status = -1;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
        return;

    /* Before initialize a request is refused with ServerNotInitialized (-32002) and a
     * notification is dropped. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"shutdown\"}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32002);
    CHECK_INT(num(v, "id"), 7);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":{}}", &out);
    CHECK_INT(out.n, 0);

    send(s, INITIALIZE, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL);
    CHECK_STR(json_str(json_get(v, "jsonrpc")), "2.0");
    CHECK_INT(num(v, "id"), 1);
    CHECK(json_get(v, "error") == NULL);
    caps = json_get(json_get(v, "result"), "capabilities");
    CHECK(caps != NULL);
    sync = json_get(caps, "textDocumentSync");
    CHECK(json_get(sync, "openClose") != NULL && json_get(sync, "openClose")->boolean == 1);
    CHECK_INT(num(sync, "change"), 1);              /* TextDocumentSyncKind.Full */
    sem = json_get(caps, "semanticTokensProvider");
    CHECK(json_get(sem, "full") != NULL && json_get(sem, "full")->boolean == 1);
    types = json_get(json_get(sem, "legend"), "tokenTypes");
    CHECK(types != NULL && types->type == JSON_ARRAY && types->count == 7);
    if (types != NULL && types->type == JSON_ARRAY && types->count == 7) {
        CHECK_STR(json_str(types->items[0]), "keyword");
        CHECK_STR(json_str(types->items[1]), "variable");
        CHECK_STR(json_str(types->items[2]), "number");
        CHECK_STR(json_str(types->items[3]), "string");
        CHECK_STR(json_str(types->items[4]), "comment");
        CHECK_STR(json_str(types->items[5]), "operator");
        CHECK_STR(json_str(types->items[6]), "macro");
    }
    types = json_get(json_get(sem, "legend"), "tokenModifiers");
    CHECK(types != NULL && types->type == JSON_ARRAY && types->count == 0);
    /* What waits for the front end is not offered. */
    CHECK(json_get(caps, "hoverProvider") == NULL);
    CHECK(json_get(caps, "definitionProvider") == NULL);
    CHECK(json_get(caps, "documentSymbolProvider") == NULL);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "serverInfo"), "name")),
              "planc-lsp");
    json_free(v);

    /* A second initialize is an Invalid Request (-32600). */
    send(s, INITIALIZE, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);

    CHECK_INT(lsp_wants_exit(s, &status), 0);
    lsp_out_free(&out);
    lsp_server_free(s);
}

static void shutdown_then_exit(void)
{
    lsp_out     out;
    lsp_server *s = started(&out);
    json_value *v;
    int         status = -1;

    if (s == NULL)
        return;
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":\"last\",\"method\":\"shutdown\"}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL && json_get(v, "result") != NULL &&
          json_get(v, "result")->type == JSON_NULL);
    CHECK_STR(json_str(json_get(v, "id")), "last");     /* a string id comes back as one */
    CHECK(json_get(v, "error") == NULL);
    json_free(v);
    CHECK_INT(lsp_wants_exit(s, &status), 0);

    /* After shutdown a request is an Invalid Request and a notification is dropped. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"textDocument/semanticTokens/full\","
            "\"params\":{\"textDocument\":{\"uri\":\"file:///x\"}}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);
    open_or_change(s, 1, "file:///x/T.PLNC", 1, WITH_ERROR, &out);
    CHECK_INT(out.n, 0);

    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}", &out);
    CHECK_INT(out.n, 0);
    CHECK_INT(lsp_wants_exit(s, &status), 1);
    CHECK_INT(status, 0);
    lsp_out_free(&out);
    lsp_server_free(s);
}

static void exit_without_shutdown_is_status_1(void)
{
    lsp_out     out;
    lsp_server *s = started(&out);
    int         status = -1;

    if (s == NULL)
        return;
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}", &out);
    CHECK_INT(lsp_wants_exit(s, &status), 1);
    CHECK_INT(status, 1);
    lsp_out_free(&out);
    lsp_server_free(s);

    /* Also before initialize. */
    s = lsp_server_new();
    lsp_out_init(&out);
    if (s == NULL)
        return;
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}", &out);
    CHECK_INT(lsp_wants_exit(s, &status), 1);
    CHECK_INT(status, 1);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- documents and diagnostics ----------------------------------------------------- */

static void open_with_error_then_change_that_fixes_it(void)
{
    static const char uri[] = "file:///work/T.PLNC";
    lsp_out           out;
    lsp_server       *s = started(&out);
    json_value       *v;
    const json_value *list;

    if (s == NULL)
        return;

    /* Open: one publishDiagnostics with the one error. "zzz" is on the sixth line,
     * columns 6 to 8, so the 0-based range is line 5, characters 5 to 8. */
    open_or_change(s, 1, uri, 1, WITH_ERROR, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL);
    list = diagnostics_of(v, uri);
    CHECK_INT(num(json_get(v, "params"), "version"), 1);
    CHECK(list != NULL && list->count == 1);
    if (list != NULL && list->count == 1)
        check_diagnostic(list->items[0], 5, 5, 5, 8, 1, "C011",
                         "ILLEGAL OPERAND FOR STORE OPERATOR \"ZZZ\"");
    json_free(v);

    /* Change to the fixed text: an empty list. */
    open_or_change(s, 0, uri, 2, FIXED, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK_INT(num(json_get(v, "params"), "version"), 2);
    CHECK(list != NULL && list->count == 0);
    json_free(v);

    /* And back: the error is there again. */
    open_or_change(s, 0, uri, 3, WITH_ERROR, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 1);
    json_free(v);

    /* Close: the list of the document is emptied, and the document is gone. */
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didClose\","
            "\"params\":{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\"}}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 0);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"textDocument/semanticTokens/full\","
            "\"params\":{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\"}}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);               /* InvalidParams: not open */
    json_free(v);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* CR LF line ends, a warning, a lint rule, and two documents open at once. */
static void ranges_severities_and_two_documents(void)
{
    static const char crlf[] =
        "MODULE t\r\n"
        "INTEGER ARRAY : stack(0:200)\r\n"
        "INTEGER : a, b\r\n"
        "PROGRAM : main\r\n"
        "INISTACK stack\r\n"
        "  a := 1\r\n"                              /* line 5 (0-based): C007 and C002 */
        "OUTPUT(1,'A1','NO')\r\n"                   /* line 6: L002 */
        "ENDROUTINE\r\n"
        "ENDMODULE\r\n";
    lsp_out           out;
    lsp_server       *s = started(&out);
    json_value       *v;
    const json_value *list;

    if (s == NULL)
        return;
    open_or_change(s, 1, "file:///work/A.PLNC", 1, crlf, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/A.PLNC");
    CHECK(list != NULL && list->count == 3);
    if (list != NULL && list->count == 3) {
        /* The warning lies on the expression "a". */
        check_diagnostic(list->items[0], 5, 2, 5, 3, 2, "C007",
                         "EXPRESSION DOES NOT STORE A VALUE");
        check_diagnostic(list->items[1], 5, 4, 5, 6, 1, "C002", "ILLEGAL SYNTAX \":=\"");
        check_diagnostic(list->items[2], 6, 9, 6, 13, 2, "L002",
                         "the field 'A1' is 1 wide and the string after it is 2 "
                         "characters - only the first 1 are printed");
    }
    json_free(v);

    /* A second document does not disturb the first. */
    open_or_change(s, 1, "file:///work/B.PLNC", 1, FIXED, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/B.PLNC");
    CHECK(list != NULL && list->count == 0);
    json_free(v);
    open_or_change(s, 0, "file:///work/A.PLNC", 2, crlf, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/A.PLNC");
    CHECK(list != NULL && list->count == 3);
    json_free(v);

    /* An empty document and one that is a single unfinished line: no crash. */
    open_or_change(s, 1, "untitled:Untitled-1", 1, "", &out);
    CHECK_INT(out.n, 1);
    open_or_change(s, 0, "untitled:Untitled-1", 2, "MODULE", &out);
    CHECK_INT(out.n, 1);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Notifications that cannot be used are reported with window/logMessage (type 1,
 * Error) and change nothing. */
static void document_messages_that_cannot_be_used(void)
{
    static const char uri[] = "file:///work/T.PLNC";
    lsp_out           out;
    lsp_server       *s = started(&out);
    json_value       *v;
    const json_value *list;

    if (s == NULL)
        return;
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":{}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "window/logMessage");
    CHECK_INT(num(json_get(v, "params"), "type"), 1);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\"}", &out);
    CHECK_INT(out.n, 1);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":"
            "{\"textDocument\":{\"uri\":7,\"text\":[]}}}", &out);
    CHECK_INT(out.n, 1);

    /* A change for a document that is not open. */
    open_or_change(s, 0, uri, 2, FIXED, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "window/logMessage");
    json_free(v);

    /* A change to a part of the text (a "range"), which this server did not ask for:
     * reported, and the text stays as it was. */
    open_or_change(s, 1, uri, 1, WITH_ERROR, &out);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\",\"params\":"
            "{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\",\"version\":2},"
            "\"contentChanges\":[{\"range\":{\"start\":{\"line\":5,\"character\":5},"
            "\"end\":{\"line\":5,\"character\":8}},\"text\":\"a\"}]}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "window/logMessage");
    json_free(v);
    open_or_change(s, 0, uri, 3, WITH_ERROR, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 1);        /* still the text with the error */
    json_free(v);

    /* No changes at all: nothing happens. Closing what is not open: nothing either. */
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\",\"params\":"
            "{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\",\"version\":4},"
            "\"contentChanges\":[]}}", &out);
    CHECK_INT(out.n, 0);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didClose\","
            "\"params\":{\"textDocument\":{\"uri\":\"file:///nowhere\"}}}", &out);
    CHECK_INT(out.n, 0);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* $INCLUDE: the directory of the open file, then initializationOptions.includePaths. */
static void include_files_are_found(void)
{
    char              init[2400], uri[1200], inc_message[1400];
    lsp_out           out;
    lsp_server       *s;
    json_value       *v;
    const json_value *list;
    char             *text;
    size_t            len = 0;
    sbuf              b;

    /* Without includePaths: "(lib)tdefs" of INCMAIN.PLNC is not beside the file. The
     * directory is written with %61 for "a", as an editor may write any character. */
    snprintf(uri, sizeof uri, "file://%s/tools/d%%61ta/INCMAIN.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/INCMAIN.PLNC", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(inc_message, &len);
    CHECK(text != NULL);
    if (text == NULL)
        return;
    s = started(&out);
    if (s != NULL) {
        open_or_change(s, 1, uri, 1, text, &out);
        v = answer(&out, 0);
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == 2);
        if (list != NULL && list->count == 2) {
            CHECK_STR(json_str(json_get(list->items[0], "code")), "F1003");
            CHECK_INT(num(json_get(json_get(list->items[0], "range"), "start"), "line"), 1);
        }
        json_free(v);
        lsp_server_free(s);
    }
    lsp_out_free(&out);

    /* With the directory given at initialize: clean. */
    sbuf_init(&b);
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/inc", TOOLS_TEST_DATA_DIR);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
                  "{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
                  "\"initializationOptions\":{\"includePaths\":[\"no-such-dir\",17,");
    json_write_cstring(&b, inc_message);
    sbuf_adds(&b, "]}}}");
    snprintf(init, sizeof init, "%s", b.data);
    sbuf_free(&b);
    s = lsp_server_new();
    lsp_out_init(&out);
    if (s != NULL) {
        send(s, init, &out);
        CHECK_INT(out.n, 1);
        open_or_change(s, 1, uri, 1, text, &out);
        v = answer(&out, 0);
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == 0);
        json_free(v);
        lsp_server_free(s);
    }
    lsp_out_free(&out);
    free(text);

    /* An error inside an included file (BADSYM.SYMB line 2, column 11) is shown on the
     * $INCLUDE line of the open document: line 2 (0-based), characters 2 to 17. */
    snprintf(uri, sizeof uri, "file://%s/tools/data/INCBAD.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/INCBAD.PLNC", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(inc_message, &len);
    CHECK(text != NULL);
    if (text == NULL)
        return;
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/BADSYM.SYMB:2:11: ILLEGAL CHARACTER",
             TOOLS_TEST_DATA_DIR);
    s = started(&out);
    if (s != NULL) {
        open_or_change(s, 1, uri, 1, text, &out);
        v = answer(&out, 0);
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == 1);
        if (list != NULL && list->count == 1)
            check_diagnostic(list->items[0], 2, 2, 2, 17, 1, "C001", inc_message);
        json_free(v);
        lsp_server_free(s);
    }
    lsp_out_free(&out);
    free(text);
}

/* ---- semantic tokens --------------------------------------------------------------- */

typedef struct { long line, start, length, type; } want_token;

/* Token types, in the order of the legend. */
enum { KEYWORD, VARIABLE, NUMBER, STRING, COMMENT, OPERATOR, MACRO };

/* Asks for the tokens of the document, undoes the relative coding and compares every
 * token with the list (ended by a line of -1). */
static void check_tokens(lsp_server *s, const char *uri, const want_token *want)
{
    lsp_out           out;
    sbuf              b;
    json_value       *v;
    const json_value *data;
    size_t            i, n;
    long              line = 0, start = 0;

    lsp_out_init(&out);
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":42,\"method\":\"textDocument/semanticTokens/full\","
                  "\"params\":{\"textDocument\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_adds(&b, "}}}");
    send(s, b.data, &out);
    sbuf_free(&b);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(num(v, "id"), 42);
    data = json_get(json_get(v, "result"), "data");
    CHECK(data != NULL && data->type == JSON_ARRAY);
    if (data == NULL || data->type != JSON_ARRAY) {
        json_free(v);
        lsp_out_free(&out);
        return;
    }
    CHECK_INT(data->count % 5, 0);
    n = data->count / 5;
    for (i = 0; i < n; i++) {
        long f[5] = { -1, -1, -1, -1, -1 };
        int  k;

        for (k = 0; k < 5; k++)
            CHECK(json_integer(data->items[i * 5 + (size_t)k], &f[k]) && f[k] >= 0);
        /* Field 0: lines down from the token before. Field 1: the start character,
         * counted from the start of the token before if it is on the same line. */
        if (f[0] != 0)
            start = 0;
        line  += f[0];
        start += f[1];
        if (want[i].line < 0) {
            printf("    token %lu: line %ld start %ld length %ld type %ld is not wanted\n",
                   (unsigned long)i, line, start, f[2], f[3]);
            ttest_failed_checks++;
            break;
        }
        if (line != want[i].line || start != want[i].start || f[2] != want[i].length ||
            f[3] != want[i].type) {
            printf("    token %lu: line %ld start %ld length %ld type %ld, "
                   "want line %ld start %ld length %ld type %ld\n",
                   (unsigned long)i, line, start, f[2], f[3], want[i].line, want[i].start,
                   want[i].length, want[i].type);
            ttest_failed_checks++;
        }
        CHECK_INT(f[4], 0);                         /* no modifiers */
    }
    if (i == n && want[n].line >= 0) {
        printf("    %lu tokens came, more were wanted\n", (unsigned long)n);
        ttest_failed_checks++;
    }
    json_free(v);
    lsp_out_free(&out);
}

static void semantic_tokens_of_a_small_file(void)
{
    static const char text[] =
        "MODULE t % note\n"                 /* 0 */
        "INTEGER : a\n"                     /* 1 */
        "$LIST ON\n"                        /* 2 */
        "12B + 1.5 =: a\n"                  /* 3 */
        "'it''s' =: #A\n"                   /* 4 */
        "a(1) >< 'ab\n"                     /* 5: the string runs on ...          */
        "cd' ; ENDMODULE\n";                /* 6: ... to here: one piece a line   */
    static const want_token want[] = {
        { 0, 0, 6, KEYWORD }, { 0, 7, 1, VARIABLE }, { 0, 9, 6, COMMENT },
        { 1, 0, 7, KEYWORD }, { 1, 8, 1, OPERATOR }, { 1, 10, 1, VARIABLE },
        { 2, 0, 8, MACRO },
        { 3, 0, 3, NUMBER }, { 3, 4, 1, OPERATOR }, { 3, 6, 3, NUMBER },
        { 3, 10, 2, OPERATOR }, { 3, 13, 1, VARIABLE },
        { 4, 0, 7, STRING }, { 4, 8, 2, OPERATOR }, { 4, 11, 2, STRING },
        { 5, 0, 1, VARIABLE }, { 5, 2, 1, NUMBER }, { 5, 5, 2, OPERATOR },
        { 5, 8, 3, STRING },
        { 6, 0, 3, STRING }, { 6, 6, 9, KEYWORD },
        { -1, -1, -1, -1 }
    };
    static const want_token none[] = { { -1, -1, -1, -1 } };
    lsp_out     out;
    lsp_server *s = started(&out);

    if (s == NULL)
        return;
    open_or_change(s, 1, "file:///work/S.PLNC", 1, text, &out);
    check_tokens(s, "file:///work/S.PLNC", want);

    /* The tokens follow the text: after a change they are those of the new text. */
    open_or_change(s, 0, "file:///work/S.PLNC", 2, "", &out);
    check_tokens(s, "file:///work/S.PLNC", none);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* The same tokens come out of a text with CR LF line ends. */
static void semantic_tokens_with_cr_lf(void)
{
    static const char text[] =
        "MODULE t\r\n"
        "% all\r\n"
        "1 =: a\r\n";
    static const want_token want[] = {
        { 0, 0, 6, KEYWORD }, { 0, 7, 1, VARIABLE },
        { 1, 0, 5, COMMENT },
        { 2, 0, 1, NUMBER }, { 2, 2, 2, OPERATOR }, { 2, 5, 1, VARIABLE },
        { -1, -1, -1, -1 }
    };
    lsp_out     out;
    lsp_server *s = started(&out);

    if (s == NULL)
        return;
    open_or_change(s, 1, "file:///work/C.PLNC", 1, text, &out);
    check_tokens(s, "file:///work/C.PLNC", want);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- bad input --------------------------------------------------------------------- */

static void malformed_json_gets_an_error_and_the_server_goes_on(void)
{
    lsp_out     out;
    lsp_server *s = started(&out);
    json_value *v;

    if (s == NULL)
        return;
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL);
    CHECK_STR(json_str(json_get(v, "jsonrpc")), "2.0");
    CHECK_INT(error_code(v), -32700);               /* ParseError */
    CHECK(json_get(v, "id") != NULL && json_get(v, "id")->type == JSON_NULL);
    CHECK(json_str(json_get(json_get(v, "error"), "message")) != NULL);
    json_free(v);

    send(s, "", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32700);
    json_free(v);

    lsp_out_free(&out);
    lsp_handle(s, "\0\377\376", 3, &out);           /* bytes that are no text at all */
    CHECK_INT(out.n, 1);

    /* What is JSON but not a message: Invalid Request (-32600). */
    send(s, "[1,2,3]", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);
    send(s, "\"text\"", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":true,\"method\":\"shutdown\"}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":6}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    CHECK_INT(num(v, "id"), 6);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":17}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32600);
    json_free(v);
    /* An answer to a request (this server sends none) is dropped without a word. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":6,\"result\":null}", &out);
    CHECK_INT(out.n, 0);

    /* Requests with params of the wrong shape: InvalidParams, not a crash. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"textDocument/semanticTokens/full\"}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"textDocument/semanticTokens/full\","
            "\"params\":[1]}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);

    /* After all that the server still works. */
    open_or_change(s, 1, "file:///work/T.PLNC", 1, WITH_ERROR, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "textDocument/publishDiagnostics");
    json_free(v);

    lsp_out_free(&out);
    lsp_server_free(s);
}

static void unknown_methods(void)
{
    lsp_out     out;
    lsp_server *s = started(&out);
    json_value *v;

    if (s == NULL)
        return;
    /* A request: MethodNotFound (-32601), with the id it came with. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":\"q-1\",\"method\":\"textDocument/rename\",\"params\":{}}",
         &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32601);
    CHECK_STR(json_str(json_get(v, "id")), "q-1");
    CHECK_STR(json_str(json_get(json_get(v, "error"), "message")),
              "Method not found: textDocument/rename");
    json_free(v);
    /* An id with a fraction comes back with the digits it had. */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":1.50,\"method\":\"$/unknown\"}", &out);
    CHECK_INT(out.n, 1);
    CHECK(strstr(out.v[0], "\"id\":1.50,") != NULL);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32601);
    json_free(v);

    /* A notification: no answer. */
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"workspace/didChangeConfiguration\",\"params\":{}}",
         &out);
    CHECK_INT(out.n, 0);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"$/cancelRequest\",\"params\":{\"id\":1}}", &out);
    CHECK_INT(out.n, 0);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"$/setTrace\",\"params\":{\"value\":\"off\"}}", &out);
    CHECK_INT(out.n, 0);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Hover, go to definition and the outline need symbols from the front end. Until
 * planc.h hands them out, each is answered "not available". */
static void features_that_wait_for_the_front_end(void)
{
    static const char *const methods[] = {
        "textDocument/hover", "textDocument/definition", "textDocument/documentSymbol", NULL
    };
    lsp_out     out;
    lsp_server *s = started(&out);
    int         i;

    if (s == NULL)
        return;
    for (i = 0; methods[i] != NULL; i++) {
        char        message[400];
        json_value *v;
        const char *text;

        snprintf(message, sizeof message,
                 "{\"jsonrpc\":\"2.0\",\"id\":%d,\"method\":\"%s\",\"params\":{\"textDocument\":"
                 "{\"uri\":\"file:///x\"},\"position\":{\"line\":0,\"character\":0}}}",
                 100 + i, methods[i]);
        send(s, message, &out);
        CHECK_INT(out.n, 1);
        v = answer(&out, 0);
        CHECK_INT(error_code(v), -32601);
        CHECK_INT(num(v, "id"), 100 + i);
        text = json_str(json_get(json_get(v, "error"), "message"));
        CHECK(text != NULL && strstr(text, methods[i]) != NULL &&
              strstr(text, "is not available") != NULL);
        json_free(v);
    }
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Random messages built from the pieces of real ones: the server must always come
 * back, and each answer it gives must be JSON. */
static void survives_random_messages(void)
{
    static const char *const pieces[] = {
        "{", "}", "[", "]", ",", ":", "\"jsonrpc\":\"2.0\"", "\"id\":", "1", "\"x\"", "null",
        "\"method\":", "\"initialize\"", "\"shutdown\"", "\"textDocument/didOpen\"",
        "\"textDocument/didChange\"", "\"textDocument/didClose\"",
        "\"textDocument/semanticTokens/full\"", "\"params\":", "\"textDocument\":",
        "\"uri\":", "\"file:///f\"", "\"text\":", "\"MODULE m\\n'x\\n$INCLUDE q\\n\"",
        "\"contentChanges\":", "\"version\":", "\"range\":", "\"initializationOptions\":",
        "\"includePaths\":", "true", "-", "\\", "\"", " "
    };
    enum { NPIECES = sizeof pieces / sizeof pieces[0] };
    unsigned long seed = 4711;
    lsp_server   *s = lsp_server_new();
    lsp_out       out;
    int           round;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
        return;
    for (round = 0; round < 6000; round++) {
        sbuf   b;
        int    n, i;
        size_t k;

        sbuf_init(&b);
        seed = seed * 1103515245UL + 12345UL;
        n = (int)((seed >> 16) % 24);
        for (i = 0; i < n; i++) {
            seed = seed * 1103515245UL + 12345UL;
            sbuf_adds(&b, pieces[(seed >> 16) % NPIECES]);
        }
        /* Every third round is a well-formed open or semantic-token request, so that
         * the server is in different states when the noise comes. */
        if (round % 3 == 0)
            send(s, round % 2 ? INITIALIZE
                              : "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\","
                                "\"params\":{\"textDocument\":{\"uri\":\"file:///f\","
                                "\"version\":1,\"text\":\"MODULE m\\n1 =: q\\n\"}}}", &out);
        lsp_out_free(&out);
        lsp_handle(s, b.data, b.len, &out);
        for (k = 0; k < out.n; k++) {
            json_value *v = answer(&out, k);
            if (v == NULL) {
                printf("    round %d: an answer is not JSON: %s\n", round, out.v[k]);
                ttest_failed_checks++;
            }
            json_free(v);
        }
        sbuf_free(&b);
    }
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* The answer to a frame whose header could not be used. */
static void bad_frame_answer(void)
{
    lsp_server *s = lsp_server_new();
    lsp_out     out;
    json_value *v;

    lsp_out_init(&out);
    if (s == NULL)
        return;
    lsp_bad_frame(s, "the header has no Content-Length", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32700);
    CHECK_STR(json_str(json_get(json_get(v, "error"), "message")),
              "Parse error: the header has no Content-Length");
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

const ttest_case lsp_cases[] = {
    { "lsp.initialize_says_what_the_server_can_do", initialize_says_what_the_server_can_do },
    { "lsp.shutdown_then_exit", shutdown_then_exit },
    { "lsp.exit_without_shutdown_is_status_1", exit_without_shutdown_is_status_1 },
    { "lsp.open_with_error_then_change_that_fixes_it", open_with_error_then_change_that_fixes_it },
    { "lsp.ranges_severities_and_two_documents", ranges_severities_and_two_documents },
    { "lsp.document_messages_that_cannot_be_used", document_messages_that_cannot_be_used },
    { "lsp.include_files_are_found", include_files_are_found },
    { "lsp.semantic_tokens_of_a_small_file", semantic_tokens_of_a_small_file },
    { "lsp.semantic_tokens_with_cr_lf", semantic_tokens_with_cr_lf },
    { "lsp.malformed_json_gets_an_error_and_the_server_goes_on",
      malformed_json_gets_an_error_and_the_server_goes_on },
    { "lsp.unknown_methods", unknown_methods },
    { "lsp.features_that_wait_for_the_front_end", features_that_wait_for_the_front_end },
    { "lsp.survives_random_messages", survives_random_messages },
    { "lsp.bad_frame_answer", bad_frame_answer },
    { NULL, NULL }
};
