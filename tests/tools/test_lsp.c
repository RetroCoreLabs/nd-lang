/*
 * test_lsp.c - the language server (src/planc/lsp/server.c).
 *
 * The server is a function from one message to the messages it sends back, so every
 * case here hands it strings and reads the answers with the JSON reader. No process
 * is started and nothing is read from standard input.
 *
 * WHAT THESE CASES DO NOT PROVE (docs/tools/lsp-notes.md sections 3 and 4):
 *   - that an editor takes the answers. Every case reads the server's JSON with our
 *     own reader and our own idea of the protocol. The field names were looked up in
 *     the machine-readable specification; the parts written from memory (the token
 *     coding, what to answer before initialize and after shutdown, the exit status)
 *     are checked here against the same memory. The server has never run inside an
 *     editor;
 *   - that the server reports every malformed token where the compiler driver gives
 *     up after four (decided 2026-10-12; lint_analyse in src/planc/lint/lint.c). No case
 *     opens a document with five ILLEGAL CHARACTER errors in a row;
 *   - completion behind a record and "." when there are blanks around the "." or the
 *     operand in front is no name (a call, IND(p)): member_target in server.c gives an
 *     empty list for those;
 *   - that formatting keeps the meaning of sources other than the tutorial programs: the
 *     test compares tokens and messages on tests/tutorial only;
 *   - references and rename across files in a large workspace: the cases use the five
 *     files of tests/tools/data/ws only, and nothing measures the time of the walk and
 *     the index (ws_start in server.c) on a big tree;
 *   - that an editor sends workspaceFolders, didSave and didChangeWatchedFiles as the
 *     cases do: the messages here are written by hand.
 */
#include "ttest.h"
#include "json.h"
#include "lint.h"
#include "lsp.h"
#include "planc.h"

#include <dirent.h>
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
    {
        return NULL;
    }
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
    "\"params\":{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
    "\"initializationOptions\":{\"messages\":\"nd\"}}}";

/* A server that has been through initialize and initialized. */
static lsp_server *started(lsp_out *out)
{
    lsp_server *s = lsp_server_new();

    lsp_out_init(out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return NULL;
    }
    send(s, INITIALIZE, out);
    CHECK_INT(out->n, 1);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}", out);
    CHECK_INT(out->n, 0);
    return s;
}

/* Builds a didOpen or didChange message for a text. `open` is 1 for didOpen. */
static char *document_message(int open, const char *uri, int32_t version, const char *text)
{
    sbuf b;

    sbuf_init(&b);
    if (open)
    {
        sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\","
                      "\"params\":{\"textDocument\":{\"uri\":");
        json_write_cstring(&b, uri);
        sbuf_addf(&b, ",\"languageId\":\"planc\",\"version\":%" PRId32 ",\"text\":", version);
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}}}");
    }
    else
    {
        sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\","
                      "\"params\":{\"textDocument\":{\"uri\":");
        json_write_cstring(&b, uri);
        sbuf_addf(&b, ",\"version\":%" PRId32 "},\"contentChanges\":[{\"text\":", version);
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}]}}");
    }
    return sbuf_take(&b, NULL);
}

static void open_or_change(lsp_server *s, int open, const char *uri, int32_t version,
                           const char *text, lsp_out *out)
{
    char *m = document_message(open, uri, version, text);

    CHECK(m != NULL);
    if (m != NULL)
    {
        send(s, m, out);
    }
    free(m);
}

/* Checks that the message is textDocument/publishDiagnostics for this uri and gives
 * its list of diagnostics (owned by `msg`), or NULL. */
static const json_value *diagnostics_of(const json_value *msg, const char *uri)
{
    const json_value *params = json_get(msg, "params");
    const json_value *list;

    CHECK_STR(json_str(json_get(msg, "jsonrpc")), "2.0");
    CHECK_STR(json_str(json_get(msg, "method")), "textDocument/publishDiagnostics");
    CHECK(json_get(msg, "id") == NULL); /* a notification has no id */
    CHECK_STR(json_str(json_get(params, "uri")), uri);
    list = json_get(params, "diagnostics");
    CHECK(list != NULL && list->type == JSON_ARRAY);
    return list != NULL && list->type == JSON_ARRAY ? list : NULL;
}

/* Checks one diagnostic: its range (0-based), severity, code and message. */
static void check_diagnostic(const json_value *d, int32_t sl, int32_t sc, int32_t el, int32_t ec,
                             int32_t severity, const char *code, const char *message)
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
static const char WITH_ERROR[] = "MODULE t\n"
                                 "INTEGER ARRAY : stack(0:200)\n"
                                 "INTEGER : a, b\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "1 =: zzz\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";

/* The same with the name declared. */
static const char FIXED[] = "MODULE t\n"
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
    lsp_server *s = lsp_server_new();
    lsp_out out;
    json_value *v;
    const json_value *caps;
    const json_value *sync;
    const json_value *sem;
    const json_value *types;
    int status = -1;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return;
    }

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
    CHECK_INT(num(sync, "change"), 1); /* TextDocumentSyncKind.Full */
    /* quick fixes only (do_code_action) */
    CHECK_STR(json_str(json_get(json_get(caps, "codeActionProvider"), "codeActionKinds")
                           ? json_get(json_get(caps, "codeActionProvider"), "codeActionKinds")
                                 ->items[0]
                           : NULL),
              "quickfix");
    sem =json_get(caps, "semanticTokensProvider");
    CHECK(json_get(sem, "full") != NULL && json_get(sem, "full")->boolean == 1);
    types = json_get(json_get(sem, "legend"), "tokenTypes");
    CHECK(types != NULL && types->type == JSON_ARRAY && types->count == 7);
    if (types != NULL && types->type == JSON_ARRAY && types->count == 7)
    {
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
    /* Hover, go to definition and the outline are offered. */
    CHECK(json_get(caps, "hoverProvider") != NULL &&
          json_get(caps, "hoverProvider")->type == JSON_BOOL &&
          json_get(caps, "hoverProvider")->boolean == 1);
    CHECK(json_get(caps, "definitionProvider") != NULL &&
          json_get(caps, "definitionProvider")->type == JSON_BOOL &&
          json_get(caps, "definitionProvider")->boolean == 1);
    CHECK(json_get(caps, "documentSymbolProvider") != NULL &&
          json_get(caps, "documentSymbolProvider")->type == JSON_BOOL &&
          json_get(caps, "documentSymbolProvider")->boolean == 1);
    CHECK(json_get(caps, "referencesProvider") != NULL &&
          json_get(caps, "referencesProvider")->boolean == 1);
    CHECK(json_get(caps, "renameProvider") != NULL &&
          json_get(caps, "renameProvider")->boolean == 1);
    CHECK(json_get(caps, "completionProvider") != NULL &&
          json_get(caps, "completionProvider")->type == JSON_OBJECT);
    CHECK(json_get(caps, "signatureHelpProvider") != NULL &&
          json_get(caps, "signatureHelpProvider")->type == JSON_OBJECT);
    CHECK(json_get(caps, "documentFormattingProvider") != NULL &&
          json_get(caps, "documentFormattingProvider")->boolean == 1);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "serverInfo"), "name")), "planc");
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
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    int status = -1;

    if (s == NULL)
    {
        return;
    }
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":\"last\",\"method\":\"shutdown\"}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL && json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    CHECK_STR(json_str(json_get(v, "id")), "last"); /* a string id comes back as one */
    CHECK(json_get(v, "error") == NULL);
    json_free(v);
    CHECK_INT(lsp_wants_exit(s, &status), 0);

    /* After shutdown a request is an Invalid Request and a notification is dropped. */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"textDocument/semanticTokens/full\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///x\"}}}",
         &out);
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
    lsp_out out;
    lsp_server *s = started(&out);
    int status = -1;

    if (s == NULL)
    {
        return;
    }
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}", &out);
    CHECK_INT(lsp_wants_exit(s, &status), 1);
    CHECK_INT(status, 1);
    lsp_out_free(&out);
    lsp_server_free(s);

    /* Also before initialize. */
    s = lsp_server_new();
    lsp_out_init(&out);
    if (s == NULL)
    {
        return;
    }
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
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;

    if (s == NULL)
    {
        return;
    }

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
    {
        check_diagnostic(list->items[0], 5, 5, 5, 8, 1, "PLANC011",
                         "ILLEGAL OPERAND FOR STORE OPERATOR \"ZZZ\"");
    }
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
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didClose\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\"}}}",
         &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 0);
    json_free(v);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"textDocument/semanticTokens/full\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\"}}}",
         &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602); /* InvalidParams: not open */
    json_free(v);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* CR LF line ends, a warning, a lint rule, and two documents open at once. */
static void ranges_severities_and_two_documents(void)
{
    static const char crlf[] = "MODULE t\r\n"
                               "INTEGER ARRAY : stack(0:200)\r\n"
                               "INTEGER : a, b\r\n"
                               "PROGRAM : main\r\n"
                               "INISTACK stack\r\n"
                               "  a := 1\r\n" /* line 5 (0-based): PLANC007, PLANC002 */
                               "OUTPUT(1,'A1','NO')\r\n" /* line 6: L002 */
                               "ENDROUTINE\r\n"
                               "ENDMODULE\r\n";
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;

    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, "file:///work/A.PLNC", 1, crlf, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/A.PLNC");
    CHECK(list != NULL && list->count == 3);
    if (list != NULL && list->count == 3)
    {
        /* The warning lies on the expression "a". */
        check_diagnostic(list->items[0], 5, 2, 5, 3, 2, "PLANC007",
                         "EXPRESSION DOES NOT STORE A VALUE");
        check_diagnostic(list->items[1], 5, 4, 5, 6, 1, "PLANC002", "ILLEGAL SYNTAX \":=\"");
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
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;

    if (s == NULL)
    {
        return;
    }
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":{}}", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "window/logMessage");
    CHECK_INT(num(json_get(v, "params"), "type"), 1);
    json_free(v);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\"}", &out);
    CHECK_INT(out.n, 1);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\",\"params\":"
         "{\"textDocument\":{\"uri\":7,\"text\":[]}}}",
         &out);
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
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\",\"params\":"
         "{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\",\"version\":2},"
         "\"contentChanges\":[{\"range\":{\"start\":{\"line\":5,\"character\":5},"
         "\"end\":{\"line\":5,\"character\":8}},\"text\":\"a\"}]}}",
         &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_STR(json_str(json_get(v, "method")), "window/logMessage");
    json_free(v);
    open_or_change(s, 0, uri, 3, WITH_ERROR, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 1); /* still the text with the error */
    json_free(v);

    /* No changes at all: nothing happens. Closing what is not open: nothing either. */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didChange\",\"params\":"
         "{\"textDocument\":{\"uri\":\"file:///work/T.PLNC\",\"version\":4},"
         "\"contentChanges\":[]}}",
         &out);
    CHECK_INT(out.n, 0);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didClose\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///nowhere\"}}}",
         &out);
    CHECK_INT(out.n, 0);

    lsp_out_free(&out);
    lsp_server_free(s);
}

/* What a "file:" URI of TOOLS_TEST_DATA_DIR starts with (RFC 8089): "file://" and the
 * path when the path starts with a slash; "file:///" when it starts with a drive letter
 * ("file:///c:/Source/A.PLNC"), as on Windows - "file://c:/Source/A.PLNC" would make
 * "c:" the host name. */
static const char *data_uri_prefix(void)
{
    return TOOLS_TEST_DATA_DIR[0] == '/' ? "file://" : "file:///";
}

/* $INCLUDE: the directory of the open file, then initializationOptions.includePaths. */
static void include_files_are_found(void)
{
    char init[2400];
    char uri[1200];
    char inc_message[1400];
    lsp_out out;
    lsp_server *s;
    json_value *v;
    const json_value *list;
    char *text;
    size_t len = 0;
    sbuf b;

    /* Without includePaths: "(lib)tdefs" of INCMAIN.PLNC is not beside the file. The
     * directory is written with %61 for "a", as an editor may write any character. */
    snprintf(uri, sizeof uri, "%s%s/tools/d%%61ta/INCMAIN.PLNC", data_uri_prefix(),
             TOOLS_TEST_DATA_DIR);
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/INCMAIN.PLNC", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(inc_message, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    s = started(&out);
    if (s != NULL)
    {
        open_or_change(s, 1, uri, 1, text, &out);
        v = answer(&out, 0);
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == 2);
        if (list != NULL && list->count == 2)
        {
            CHECK_STR(json_str(json_get(list->items[0], "code")), "PLANC049");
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
                  "\"initializationOptions\":{\"messages\":\"nd\",\"includePaths\":[\"no-such-dir\",17,");
    json_write_cstring(&b, inc_message);
    sbuf_adds(&b, "]}}}");
    snprintf(init, sizeof init, "%s", b.data);
    sbuf_free(&b);
    s = lsp_server_new();
    lsp_out_init(&out);
    if (s != NULL)
    {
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
     * $INCLUDE line of the open document: line 2 (0-based), characters 2 to 17. Three
     * MISPLACED STATEMENT follow in the document itself (the real compiler's recovery,
     * probe tests/oracle/pre/PRE04; test_lint.c, diagnostic_in_an_included_file). */
    snprintf(uri, sizeof uri, "%s%s/tools/data/INCBAD.PLNC", data_uri_prefix(),
             TOOLS_TEST_DATA_DIR);
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/INCBAD.PLNC", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(inc_message, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    snprintf(inc_message, sizeof inc_message, "%s/tools/data/BADSYM.SYMB:2:11: ILLEGAL CHARACTER",
             TOOLS_TEST_DATA_DIR);
    s = started(&out);
    if (s != NULL)
    {
        open_or_change(s, 1, uri, 1, text, &out);
        v = answer(&out, 0);
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == 4);
        if (list != NULL && list->count == 4)
        {
            check_diagnostic(list->items[0], 2, 2, 2, 17, 1, "PLANC001", inc_message);
        }
        json_free(v);
        lsp_server_free(s);
    }
    lsp_out_free(&out);
    free(text);
}

/* ---- semantic tokens --------------------------------------------------------------- */

typedef struct
{
    int32_t line;
    int32_t start;
    int32_t length;
    int32_t type;
} want_token;

/* Token types, in the order of the legend.
 * MUST STAY IN STEP WITH the enum ST_... and legend_json in src/planc/lsp/server.c. This
 * copy is here on purpose: a test that used the server's own enum would still pass
 * after two names were swapped there. initialize_says_what_the_server_can_do checks
 * the names of the legend. */
enum
{
    KEYWORD,
    VARIABLE,
    NUMBER,
    STRING,
    COMMENT,
    OPERATOR,
    MACRO
};

/* Asks for the tokens of the document, undoes the relative coding and compares every
 * token with the list (ended by a line of -1).
 * The coding is undone the way semantic_tokens in src/planc/lsp/server.c does it, and both
 * were written from memory of the specification's text. So this proves that the two
 * agree, not that either is what an editor expects. */
static void check_tokens(lsp_server *s, const char *uri, const want_token *want)
{
    lsp_out out;
    sbuf b;
    json_value *v;
    const json_value *data;
    size_t i;
    size_t n;
    int64_t line = 0;
    int64_t start = 0;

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
    if (data == NULL || data->type != JSON_ARRAY)
    {
        json_free(v);
        lsp_out_free(&out);
        return;
    }
    CHECK_INT(data->count % 5, 0);
    n = data->count / 5;
    for (i = 0; i < n; i++)
    {
        long f[5] = {-1, -1, -1, -1, -1};
        int k;

        for (k = 0; k < 5; k++)
        {
            CHECK(json_integer(data->items[(i * 5) + (size_t)k], &f[k]) && f[k] >= 0);
        }
        /* Field 0: lines down from the token before. Field 1: the start character,
         * counted from the start of the token before if it is on the same line. */
        if (f[0] != 0)
        {
            start = 0;
        }
        line += f[0];
        start += f[1];
        if (want[i].line < 0)
        {
            printf("    token %" PRIu64 ": line %" PRId64 " start %" PRId64 " length %" PRId64
                   " type %" PRId64 " is not wanted\n",
                   (uint64_t)i, line, start, (int64_t)f[2], (int64_t)f[3]);
            ttest_failed_checks++;
            break;
        }
        if (line != want[i].line || start != want[i].start || f[2] != want[i].length ||
            f[3] != want[i].type)
        {
            printf("    token %" PRIu64 ": line %" PRId64 " start %" PRId64 " length %" PRId64
                   " type %" PRId64 ", want line %" PRId32 " start %" PRId32 " length %" PRId32
                   " type %" PRId32 "\n",
                   (uint64_t)i, line, start, (int64_t)f[2], (int64_t)f[3], want[i].line,
                   want[i].start, want[i].length, want[i].type);
            ttest_failed_checks++;
        }
        CHECK_INT(f[4], 0); /* no modifiers */
    }
    if (i == n && want[n].line >= 0)
    {
        printf("    %" PRIu64 " tokens came, more were wanted\n", (uint64_t)n);
        ttest_failed_checks++;
    }
    json_free(v);
    lsp_out_free(&out);
}

static void semantic_tokens_of_a_small_file(void)
{
    static const char text[] = "MODULE t % note\n"  /* 0 */
                               "INTEGER : a\n"      /* 1 */
                               "$LIST ON\n"         /* 2 */
                               "12B + 1.5 =: a\n"   /* 3 */
                               "'it''s' =: #A\n"    /* 4 */
                               "a(1) >< 'ab\n"      /* 5: the string runs on ...          */
                               "cd' ; ENDMODULE\n"; /* 6: ... to here: one piece a line   */
    static const want_token want[] = {
        {0, 0, 6, KEYWORD},  {0, 7, 1, VARIABLE},  {0, 9, 6, COMMENT},   {1, 0, 7, KEYWORD},
        {1, 8, 1, OPERATOR}, {1, 10, 1, VARIABLE}, {2, 0, 8, MACRO},     {3, 0, 3, NUMBER},
        {3, 4, 1, OPERATOR}, {3, 6, 3, NUMBER},    {3, 10, 2, OPERATOR}, {3, 13, 1, VARIABLE},
        {4, 0, 7, STRING},   {4, 8, 2, OPERATOR},  {4, 11, 2, STRING},   {5, 0, 1, VARIABLE},
        {5, 2, 1, NUMBER},   {5, 5, 2, OPERATOR},  {5, 8, 3, STRING},    {6, 0, 3, STRING},
        {6, 6, 9, KEYWORD},  {-1, -1, -1, -1}};
    static const want_token none[] = {{-1, -1, -1, -1}};
    lsp_out out;
    lsp_server *s = started(&out);

    if (s == NULL)
    {
        return;
    }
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
    static const char text[] = "MODULE t\r\n"
                               "% all\r\n"
                               "1 =: a\r\n";
    static const want_token want[] = {{0, 0, 6, KEYWORD}, {0, 7, 1, VARIABLE}, {1, 0, 5, COMMENT},
                                      {2, 0, 1, NUMBER},  {2, 2, 2, OPERATOR}, {2, 5, 1, VARIABLE},
                                      {-1, -1, -1, -1}};
    lsp_out out;
    lsp_server *s = started(&out);

    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, "file:///work/C.PLNC", 1, text, &out);
    check_tokens(s, "file:///work/C.PLNC", want);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- bad input --------------------------------------------------------------------- */

static void malformed_json_gets_an_error_and_the_server_goes_on(void)
{
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;

    if (s == NULL)
    {
        return;
    }
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK(v != NULL);
    CHECK_STR(json_str(json_get(v, "jsonrpc")), "2.0");
    CHECK_INT(error_code(v), -32700); /* ParseError */
    CHECK(json_get(v, "id") != NULL && json_get(v, "id")->type == JSON_NULL);
    CHECK(json_str(json_get(json_get(v, "error"), "message")) != NULL);
    json_free(v);

    send(s, "", &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32700);
    json_free(v);

    lsp_out_free(&out);
    lsp_handle(s, "\0\377\376", 3, &out); /* bytes that are no text at all */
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
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"textDocument/semanticTokens/full\","
         "\"params\":[1]}",
         &out);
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
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;

    if (s == NULL)
    {
        return;
    }
    /* A request: MethodNotFound (-32601), with the id it came with. */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":\"q-1\",\"method\":\"textDocument/rangeFormatting\","
         "\"params\":{}}",
         &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32601);
    CHECK_STR(json_str(json_get(v, "id")), "q-1");
    CHECK_STR(json_str(json_get(json_get(v, "error"), "message")),
              "Method not found: textDocument/rangeFormatting");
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

/* ---- hover, go to definition, the outline ------------------------------------------ */

static const char SYMBOLS_URI[] = "file:///work/SYM.PLNC";
static const char SYMBOLS_TEXT[] = "MODULE demo\n"                                 /* line 0 */
                                   "EXPORT bump\n"                                 /* 1 */
                                   "TYPE node = RECORD\n"                          /* 2 */
                                   "  INTEGER : num\n"                             /* 3 */
                                   "ENDRECORD\n"                                   /* 4 */
                                   "CONSTANT limit = 10\n"                         /* 5 */
                                   "INTEGER ARRAY : stack(0:200)\n"                /* 6 */
                                   "INTEGER : counter\n"                           /* 7 */
                                   "node : n1\n"                                   /* 8 */
                                   "ROUTINE VOID,INTEGER (INTEGER) : bump(step)\n" /* 9 */
                                   "  INTEGER : loc\n"                             /* 10 */
                                   "  counter + step =: loc\n"                     /* 11 */
                                   "  loc =: n1.num\n"                             /* 12 */
                                   "  loc RETURN\n"                                /* 13 */
                                   "ENDROUTINE\n"                                  /* 14 */
                                   "PROGRAM : main\n"                              /* 15 */
                                   "INISTACK stack\n"                              /* 16 */
                                   "bump(limit) =: counter\n"                      /* 17 */
                                   "ENDROUTINE\n"                                  /* 18 */
                                   "ENDMODULE\n";                                  /* 19 */

/* Sends a request with a position and gives the answer (to be freed). */
static json_value *ask_at(lsp_server *s, lsp_out *out, const char *method, const char *uri,
                          int32_t line, int32_t character)
{
    char message[600];

    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"%s\",\"params\":{\"textDocument\":"
             "{\"uri\":\"%s\"},\"position\":{\"line\":%" PRId32 ",\"character\":%" PRId32 "}}}",
             method, uri, line, character);
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

static lsp_server *started_with_symbols(lsp_out *out)
{
    lsp_server *s = started(out);
    char *m;

    if (s == NULL)
    {
        return NULL;
    }
    m = document_message(1, SYMBOLS_URI, 1, SYMBOLS_TEXT);
    send(s, m, out);
    free(m);
    return s;
}

/* The four numbers of a range. */
static void check_range(const json_value *range, int32_t l0, int32_t c0, int32_t l1, int32_t c1)
{
    CHECK_INT(num(json_get(range, "start"), "line"), l0);
    CHECK_INT(num(json_get(range, "start"), "character"), c0);
    CHECK_INT(num(json_get(range, "end"), "line"), l1);
    CHECK_INT(num(json_get(range, "end"), "character"), c1);
}

static void hover_shows_the_declaration(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;
    const json_value *contents;

    if (s == NULL)
    {
        return;
    }
    /* "counter" in "counter + step =: loc" */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 11, 4);
    CHECK_INT(error_code(v), 0);
    contents = json_get(json_get(v, "result"), "contents");
    CHECK_STR(json_str(json_get(contents, "kind")), "plaintext");
    CHECK_STR(json_str(json_get(contents, "value")), "INTEGER : counter");
    json_free(v);
    /* "step": a parameter, shown with the heading it stands in */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 11, 12);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "contents"), "value")),
              "ROUTINE VOID,INTEGER (INTEGER) : bump(step)\nparameter step");
    json_free(v);
    /* "bump" where it is called: the heading, and that it is exported */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 17, 1);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "contents"), "value")),
              "ROUTINE VOID,INTEGER (INTEGER) : bump(step)\nexported");
    json_free(v);
    /* "num" after the point: the component */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 12, 12);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "contents"), "value")),
              "INTEGER : num");
    json_free(v);
    /* a type name where it is used: its first line */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 8, 1);
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "contents"), "value")),
              "TYPE node = RECORD");
    json_free(v);
    /* a standard routine, a blank, a place outside the text: null */
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 16, 2);
    CHECK_INT(error_code(v), 0);
    CHECK(json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    json_free(v);
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 11, 9);
    CHECK(json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    json_free(v);
    v = ask_at(s, &out, "textDocument/hover", SYMBOLS_URI, 900, 0);
    CHECK(json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

static void definition_goes_to_the_name(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;

    if (s == NULL)
    {
        return;
    }
    /* "loc" in "loc =: n1.num" -> "INTEGER : loc" on line 10, columns 12 to 15 */
    v = ask_at(s, &out, "textDocument/definition", SYMBOLS_URI, 12, 3);
    CHECK_INT(error_code(v), 0);
    CHECK_STR(json_str(json_get(json_get(v, "result"), "uri")), SYMBOLS_URI);
    check_range(json_get(json_get(v, "result"), "range"), 10, 12, 10, 15);
    json_free(v);
    /* "bump" in the EXPORT list, which stands before the routine */
    v = ask_at(s, &out, "textDocument/definition", SYMBOLS_URI, 1, 8);
    check_range(json_get(json_get(v, "result"), "range"), 9, 33, 9, 37);
    json_free(v);
    /* "limit" in the call -> the CONSTANT */
    v = ask_at(s, &out, "textDocument/definition", SYMBOLS_URI, 17, 6);
    check_range(json_get(json_get(v, "result"), "range"), 5, 9, 5, 14);
    json_free(v);
    /* the name inside its own declaration is its own definition */
    v = ask_at(s, &out, "textDocument/definition", SYMBOLS_URI, 7, 11);
    check_range(json_get(json_get(v, "result"), "range"), 7, 10, 7, 17);
    json_free(v);
    /* nothing declared there */
    v = ask_at(s, &out, "textDocument/definition", SYMBOLS_URI, 16, 2);
    CHECK_INT(error_code(v), 0);
    CHECK(json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Sends textDocument/references with context.includeDeclaration. */
static json_value *ask_references(lsp_server *s, lsp_out *out, int32_t line, int32_t character,
                                  int with_decl)
{
    char message[700];

    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":8,\"method\":\"textDocument/references\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":%" PRId32
             ",\"character\":%" PRId32 "},\"context\":{\"includeDeclaration\":%s}}}",
             SYMBOLS_URI, line, character, with_decl ? "true" : "false");
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

static void references_find_every_use(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;
    const json_value *r;

    if (s == NULL)
    {
        return;
    }
    /* "counter" asked at its use in the call line: the declaration (7:10), the use in
     * bump (11:2) and the one in main (17:15), in the order of the text */
    v = ask_references(s, &out, 17, 18, 1);
    CHECK_INT(error_code(v), 0);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 3)
    {
        CHECK_STR(json_str(json_get(r->items[0], "uri")), SYMBOLS_URI);
        check_range(json_get(r->items[0], "range"), 7, 10, 7, 17);
        check_range(json_get(r->items[1], "range"), 11, 2, 11, 9);
        check_range(json_get(r->items[2], "range"), 17, 15, 17, 22);
    }
    else
    {
        CHECK_INT(r ? (int32_t)r->count : -1, 3);
    }
    json_free(v);
    /* the same without the declaration */
    v = ask_references(s, &out, 7, 11, 0);
    r = json_get(v, "result");
    CHECK_INT(r ? (int32_t)r->count : -1, 2);
    json_free(v);
    /* "bump": the EXPORT list, the heading and the call */
    v = ask_references(s, &out, 17, 1, 1);
    r = json_get(v, "result");
    if (r != NULL && r->type == JSON_ARRAY && r->count == 3)
    {
        check_range(json_get(r->items[0], "range"), 1, 7, 1, 11);
        check_range(json_get(r->items[1], "range"), 9, 33, 9, 37);
        check_range(json_get(r->items[2], "range"), 17, 0, 17, 4);
    }
    else
    {
        CHECK_INT(r ? (int32_t)r->count : -1, 3);
    }
    json_free(v);
    /* "num", the component, after the point */
    v = ask_references(s, &out, 12, 12, 1);
    r = json_get(v, "result");
    if (r != NULL && r->type == JSON_ARRAY && r->count == 2)
    {
        check_range(json_get(r->items[0], "range"), 3, 12, 3, 15);
        check_range(json_get(r->items[1], "range"), 12, 12, 12, 15);
    }
    else
    {
        CHECK_INT(r ? (int32_t)r->count : -1, 2);
    }
    json_free(v);
    /* a standard routine (INISTACK): no declaration, an empty list */
    v = ask_references(s, &out, 16, 2, 1);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 0);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

static void rename_writes_every_use(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;
    const json_value *edits;
    char message[600];

    if (s == NULL)
    {
        return;
    }
    /* "loc" -> "sum": the declaration (10:12) and the three uses */
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"textDocument/rename\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":12,\"character\":3},"
             "\"newName\":\"sum\"}}",
             SYMBOLS_URI);
    send(s, message, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), 0);
    edits = json_get(json_get(json_get(v, "result"), "changes"), SYMBOLS_URI);
    if (edits != NULL && edits->type == JSON_ARRAY && edits->count == 4)
    {
        check_range(json_get(edits->items[0], "range"), 10, 12, 10, 15);
        check_range(json_get(edits->items[1], "range"), 11, 20, 11, 23);
        check_range(json_get(edits->items[2], "range"), 12, 2, 12, 5);
        check_range(json_get(edits->items[3], "range"), 13, 2, 13, 5);
        CHECK_STR(json_str(json_get(edits->items[3], "newText")), "sum");
    }
    else
    {
        CHECK_INT(edits ? (int32_t)edits->count : -1, 4);
    }
    json_free(v);
    /* a new name that is no PLANC name, and a place with no declared name: refused */
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"textDocument/rename\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":12,\"character\":3},"
             "\"newName\":\"9x\"}}",
             SYMBOLS_URI);
    send(s, message, &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":11,\"method\":\"textDocument/rename\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":16,\"character\":2},"
             "\"newName\":\"other\"}}",
             SYMBOLS_URI);
    send(s, message, &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* A name declared in an included file: the answer names that file. INCMAIN.PLNC has
 * "$INCLUDE (lib)tdefs", found through includePaths, and stores into "fromdefs", which
 * TDEFS.SYMB declares on its first line. */
static void definition_in_an_included_file(void)
{
    static const char want[] = "/tools/data/inc/TDEFS.SYMB";
    lsp_out out;
    lsp_server *s = lsp_server_new();
    char uri[1100];
    char path[1100];
    char dir[1100];
    char *text;
    char *m;
    size_t len = 0;
    json_value *v;
    const char *got;
    sbuf b;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return;
    }
    snprintf(dir, sizeof dir, "%s/tools/data/inc", TOOLS_TEST_DATA_DIR);
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
                  "{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
                  "\"initializationOptions\":{\"messages\":\"nd\",\"includePaths\":[");
    json_write_cstring(&b, dir);
    sbuf_adds(&b, "]}}}");
    send(s, b.data, &out);
    sbuf_free(&b);
    snprintf(path, sizeof path, "%s/tools/data/INCMAIN.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(uri, sizeof uri, "%s%s/tools/data/INCMAIN.PLNC", data_uri_prefix(),
             TOOLS_TEST_DATA_DIR);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text != NULL)
    {
        m = document_message(1, uri, 1, text);
        send(s, m, &out);
        free(m);
        /* line 5 is "1 =: fromdefs" */
        v = ask_at(s, &out, "textDocument/definition", uri, 5, 6);
        CHECK_INT(error_code(v), 0);
        got = json_str(json_get(json_get(v, "result"), "uri"));
        CHECK(got != NULL && strncmp(got, "file:///", 8) == 0 && strlen(got) > strlen(want) &&
              strcmp(got + strlen(got) - strlen(want), want) == 0);
        check_range(json_get(json_get(v, "result"), "range"), 0, 10, 0, 18);
        json_free(v);
        /* and hover says where it is */
        v = ask_at(s, &out, "textDocument/hover", uri, 5, 6);
        got = json_str(json_get(json_get(json_get(v, "result"), "contents"), "value"));
        CHECK(got != NULL && strncmp(got, "INTEGER : fromdefs\n", 19) == 0 &&
              strstr(got, "TDEFS.SYMB:1") != NULL);
        json_free(v);
        free(text);
    }
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* One entry of an outline list by name, or NULL. */
static const json_value *outline_entry(const json_value *list, const char *name)
{
    size_t i;

    if (list == NULL || list->type != JSON_ARRAY)
    {
        return NULL;
    }
    for (i = 0; i < list->count; i++)
    {
        const char *n = json_str(json_get(list->items[i], "name"));
        if (n != NULL && strcmp(n, name) == 0)
        {
            return list->items[i];
        }
    }
    return NULL;
}

static void outline_is_a_tree(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;
    const json_value *top;
    const json_value *module;
    const json_value *kids;
    const json_value *bump;
    const json_value *node;
    const json_value *e;
    char message[300];

    if (s == NULL)
    {
        return;
    }
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"textDocument/documentSymbol\","
             "\"params\":{\"textDocument\":{\"uri\":\"%s\"}}}",
             SYMBOLS_URI);
    send(s, message, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), 0);
    top = json_get(v, "result");
    CHECK(top != NULL && top->type == JSON_ARRAY && top->count == 1);
    module = outline_entry(top, "demo");
    CHECK(module != NULL);
    CHECK_INT(num(module, "kind"), 2);
    CHECK_STR(json_str(json_get(module, "detail")), "MODULE demo");
    check_range(json_get(module, "range"), 0, 0, 19, 9);
    check_range(json_get(module, "selectionRange"), 0, 7, 0, 11);
    kids = json_get(module, "children");
    /* node, limit, stack, counter, n1, bump, main */
    CHECK(kids != NULL && kids->type == JSON_ARRAY && kids->count == 7);

    bump = outline_entry(kids, "bump");
    CHECK(bump != NULL);
    CHECK_INT(num(bump, "kind"), 12);
    CHECK_STR(json_str(json_get(bump, "detail")), "ROUTINE VOID,INTEGER (INTEGER) : bump(step)");
    check_range(json_get(bump, "range"), 9, 0, 14, 10);
    check_range(json_get(bump, "selectionRange"), 9, 33, 9, 37);
    /* its local is under it; its parameter is not a line of the outline */
    e = json_get(bump, "children");
    CHECK(e != NULL && e->type == JSON_ARRAY && e->count == 1);
    CHECK(outline_entry(e, "loc") != NULL && outline_entry(e, "step") == NULL);
    CHECK_INT(num(outline_entry(e, "loc"), "kind"), 13);

    node = outline_entry(kids, "node");
    CHECK(node != NULL);
    CHECK_INT(num(node, "kind"), 23);
    check_range(json_get(node, "range"), 2, 0, 4, 9);
    e = json_get(node, "children");
    CHECK(e != NULL && e->type == JSON_ARRAY && e->count == 1);
    CHECK_INT(num(outline_entry(e, "num"), "kind"), 8);

    CHECK_INT(num(outline_entry(kids, "limit"), "kind"), 14);
    CHECK_INT(num(outline_entry(kids, "main"), "kind"), 12);
    check_range(json_get(outline_entry(kids, "main"), "range"), 15, 0, 18, 10);
    check_range(json_get(outline_entry(kids, "stack"), "range"), 6, 0, 6, 28);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* A routine without its ENDROUTINE still has a line: its range ends with its name. */
static void outline_of_a_broken_source(void)
{
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *module;
    const json_value *r1;
    char *m;

    if (s == NULL)
    {
        return;
    }
    m = document_message(1, "file:///work/BRK.PLNC", 1,
                         "MODULE brk\nROUTINE VOID,VOID : r1\n  1 =: ok\n");
    send(s, m, &out);
    free(m);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"textDocument/documentSymbol\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///work/BRK.PLNC\"}}}",
         &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), 0);
    module = outline_entry(json_get(v, "result"), "brk");
    CHECK(module != NULL);
    check_range(json_get(module, "range"), 0, 0, 0, 10);
    r1 = outline_entry(json_get(module, "children"), "r1");
    CHECK(r1 != NULL);
    check_range(json_get(r1, "range"), 1, 0, 1, 22);
    check_range(json_get(r1, "selectionRange"), 1, 20, 1, 22);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* What cannot be answered: no uri, a document that is not open, no position. */
static void symbol_requests_that_cannot_be_used(void)
{
    lsp_out out;
    lsp_server *s = started_with_symbols(&out);
    json_value *v;

    if (s == NULL)
    {
        return;
    }
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"textDocument/hover\",\"params\":{}}", &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    v = ask_at(s, &out, "textDocument/definition", "file:///not/open", 0, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"textDocument/hover\",\"params\":"
         "{\"textDocument\":{\"uri\":\"file:///work/SYM.PLNC\"}}}",
         &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"textDocument/documentSymbol\","
         "\"params\":{\"textDocument\":{\"uri\":\"file:///not/open\"}}}",
         &out);
    v = answer(&out, 0);
    CHECK_INT(error_code(v), -32602);
    json_free(v);
    /* as a notification each of them is dropped */
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/hover\",\"params\":{}}", &out);
    CHECK_INT(out.n, 0);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Random messages built from the pieces of real ones: the server must always come
 * back, and each answer it gives must be JSON. */
static void survives_random_messages(void)
{
    static const char *const pieces[] = {"{",
                                         "}",
                                         "[",
                                         "]",
                                         ",",
                                         ":",
                                         "\"jsonrpc\":\"2.0\"",
                                         "\"id\":",
                                         "1",
                                         "\"x\"",
                                         "null",
                                         "\"method\":",
                                         "\"initialize\"",
                                         "\"shutdown\"",
                                         "\"textDocument/didOpen\"",
                                         "\"textDocument/didChange\"",
                                         "\"textDocument/didClose\"",
                                         "\"textDocument/semanticTokens/full\"",
                                         "\"params\":",
                                         "\"textDocument\":",
                                         "\"uri\":",
                                         "\"file:///f\"",
                                         "\"text\":",
                                         "\"MODULE m\\n'x\\n$INCLUDE q\\n\"",
                                         "\"contentChanges\":",
                                         "\"version\":",
                                         "\"range\":",
                                         "\"initializationOptions\":",
                                         "\"includePaths\":",
                                         "true",
                                         "-",
                                         "\\",
                                         "\"",
                                         " "};
    enum
    {
        NPIECES = sizeof pieces / sizeof pieces[0]
    };
    uint64_t seed = 4711;
    lsp_server *s = lsp_server_new();
    lsp_out out;
    int round;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return;
    }
    for (round = 0; round < 6000; round++)
    {
        sbuf b;
        int n;
        int i;
        size_t k;

        sbuf_init(&b);
        seed = (seed * UINT64_C(1103515245)) + UINT64_C(12345);
        n = (int)((seed >> 16) % 24);
        for (i = 0; i < n; i++)
        {
            seed = (seed * UINT64_C(1103515245)) + UINT64_C(12345);
            sbuf_adds(&b, pieces[(seed >> 16) % NPIECES]);
        }
        /* Every third round is a well-formed open or semantic-token request, so that
         * the server is in different states when the noise comes. */
        if (round % 3 == 0)
        {
            send(s,
                 round % 2 ? INITIALIZE
                           : "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didOpen\","
                             "\"params\":{\"textDocument\":{\"uri\":\"file:///f\","
                             "\"version\":1,\"text\":\"MODULE m\\n1 =: q\\n\"}}}",
                 &out);
        }
        lsp_out_free(&out);
        lsp_handle(s, b.data, b.len, &out);
        for (k = 0; k < out.n; k++)
        {
            json_value *v = answer(&out, k);
            if (v == NULL)
            {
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
    lsp_out out;
    json_value *v;

    lsp_out_init(&out);
    if (s == NULL)
    {
        return;
    }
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

/* Six lines in a row with a malformed token ("9B", an octal number with a 9), then good
 * statements: probe tests/oracle/lex/LEX65. PLANC-500 G prints four ILLEGAL CHARACTER
 * messages and then nothing more to the end of the file. The owner decided 2026-10-12
 * that the COMPILER gives up the same way (planc_options.max_chained_illegal_characters;
 * planc sets 4) and that the linter and the language server do not: they report every
 * one (PLAN.md "Decided by Ronny" item 2; docs/measurements/lexer-2026-10-11.md). */
#define CHAIN_SOURCE                                                                               \
    "MODULE lex65\nINTEGER ARRAY : stack(0:200)\nINTEGER : a, b\n"                                 \
    "PROGRAM : main\nINISTACK stack\n"                                                             \
    "9B =: b\n9B =: b\n9B =: b\n9B =: b\n9B =: b\n9B =: b\n"                                       \
    "1 =: a\n2 =: b\n3 =: a\nENDROUTINE\nENDMODULE\n"

/* BUGS.md A15 (closed 2026-10-12): the language server shows all six malformed tokens of
 * CHAIN_SOURCE, on lines 5 to 10 (0-based), not the four the compiler stops at. */
static void reports_past_four_chained_illegal_characters(void)
{
    static const char uri[] = "file:///work/CHAIN.PLNC";
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;
    size_t i;
    size_t bad = 0;

    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, uri, 1, CHAIN_SOURCE, &out);
    v = answer(&out, out.n - 1);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL);
    for (i = 0; list != NULL && i < list->count; i++)
    {
        const json_value *d = list->items[i];
        const char *text = json_str(json_get(d, "message"));
        if (text != NULL && strstr(text, "ILLEGAL CHARACTER") != NULL)
        {
            CHECK_INT(num(json_get(json_get(d, "range"), "start"), "line"), (int32_t)(5 + bad));
            bad++;
        }
    }
    CHECK_INT(bad, 6);
    json_free(v);
    lsp_server_free(s);
    lsp_out_free(&out);
}

/* The target given at initialize (initializationOptions.target) is what $TARGET-MACHINE gives,
 * as planc --lint --target does: the error inside "$IF $TARGET-MACHINE = 100" (line 5) is shown
 * with the target 100 and not without it. Measured with planc --lint on this source
 * 2026-11-02: two errors without the target, three with --target 100. */
static void target_from_initialize(void)
{
    static const char src[] = "MODULE t\nINTEGER : a\nPROGRAM : main\n$IF $TARGET-MACHINE = 100 $THEN\n"
                              "1 =: 2\n$ENDIF\nENDROUTINE\nENDMODULE\n";
    static const char *const init[2] = {
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
        "{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
        "\"initializationOptions\":{\"messages\":\"nd\"}}}",
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
        "{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
        "\"initializationOptions\":{\"messages\":\"nd\",\"target\":100}}}"};
    static const size_t expect[2] = {2, 3};
    const char *uri = "file:///target-test.PLNC";
    int k;

    for (k = 0; k < 2; k++)
    {
        lsp_out out;
        lsp_server *s = lsp_server_new();
        json_value *v;
        const json_value *list;

        lsp_out_init(&out);
        CHECK(s != NULL);
        if (s == NULL)
        {
            lsp_out_free(&out);
            return;
        }
        send(s, init[k], &out);
        CHECK_INT(out.n, 1);
        send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}", &out);
        open_or_change(s, 1, uri, 1, src, &out);
        v = answer(&out, 0); /* send() clears out, so the diagnostics are the first answer */
        list = diagnostics_of(v, uri);
        CHECK(list != NULL && list->count == expect[k]);
        if (k == 1 && list != NULL && list->count == 3)
        {
            CHECK_INT(num(json_get(json_get(list->items[0], "range"), "start"), "line"), 4);
        }
        json_free(v);
        lsp_server_free(s);
        lsp_out_free(&out);
    }
}

/* ---- formatting ---------------------------------------------------------------------- */

/* Sends textDocument/formatting for an open document and gives the answer (to be freed). */
static json_value *ask_formatting(lsp_server *s, lsp_out *out, const char *uri)
{
    char message[1600];

    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"textDocument/formatting\",\"params\":"
             "{\"textDocument\":{\"uri\":\"%s\"},\"options\":{\"tabSize\":4,"
             "\"insertSpaces\":true}}}",
             uri);
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

/* The byte offset of a line (from 0) of a text; line ends as in the server (CR LF, LF, CR).
 * The length of the text if there is no such line. */
static size_t line_start(const char *text, size_t len, long line)
{
    size_t pos = 0;

    while (line > 0 && pos < len)
    {
        if (text[pos] == '\r' && pos + 1 < len && text[pos + 1] == '\n')
        {
            pos++;
        }
        if (text[pos] == '\r' || text[pos] == '\n')
        {
            line--;
        }
        pos++;
    }
    return pos;
}

/* Applies the TextEdit list `edits` to `text` and gives the new text (to be freed), or NULL
 * if an edit is malformed, goes over a line end, or the edits are not in order or overlap
 * (the server sends them in order, each inside one line). */
static char *apply_edits(const char *text, const json_value *edits)
{
    size_t len = strlen(text);
    size_t i;
    size_t done = 0; /* bytes of `text` already copied */
    sbuf b;

    if (edits == NULL || edits->type != JSON_ARRAY)
    {
        return NULL;
    }
    sbuf_init(&b);
    for (i = 0; i < edits->count; i++)
    {
        const json_value *range = json_get(edits->items[i], "range");
        const char *nt = json_str(json_get(edits->items[i], "newText"));
        long l0 = num(json_get(range, "start"), "line");
        long c0 = num(json_get(range, "start"), "character");
        long l1 = num(json_get(range, "end"), "line");
        long c1 = num(json_get(range, "end"), "character");
        size_t ls = line_start(text, len, l0);
        size_t from = ls + (size_t)c0;
        size_t to = ls + (size_t)c1;
        size_t k;

        if (nt == NULL || l0 != l1 || c0 < 0 || c1 < c0 || to > len || from < done)
        {
            sbuf_free(&b);
            return NULL;
        }
        for (k = from; k < to; k++)
        {
            if (text[k] == '\r' || text[k] == '\n')
            {
                sbuf_free(&b);
                return NULL;
            }
        }
        sbuf_add(&b, text + done, from - done);
        sbuf_adds(&b, nt);
        done = to;
    }
    sbuf_add(&b, text + done, len - done);
    return sbuf_take(&b, NULL);
}

/* Opens `text`, asks for formatting and gives the formatted text (to be freed), or NULL. */
static char *formatted(lsp_server *s, lsp_out *out, const char *uri, const char *text)
{
    json_value *v;
    char *r;

    open_or_change(s, 1, uri, 1, text, out);
    v = ask_formatting(s, out, uri);
    CHECK_INT(error_code(v), 0);
    r = apply_edits(text, json_get(v, "result"));
    CHECK(r != NULL);
    json_free(v);
    return r;
}

/* The nesting of the tutorial's own layout, written badly, comes back as the tutorial
 * writes it: two blanks a step, the routine body one step in, ELSIF/ELSE and INCASE one
 * step out, the closing word at the level of the opening one, blanks at the end of a line
 * gone; a label is indented as a statement. Lines whose start is left: a "$*" line, a line
 * that follows a line with '&' (a statement or a string that goes on), a line with a tab in a
 * string (tab stops count from the start of the line, probe LEX86). */
static void formatting_indents_by_blocks(void)
{
    static const char before[] = "MODULE fm\n"
                                 "  TYPE pair = RECORD\n"
                                 "INTEGER : first, second   \n"
                                 "        ENDRECORD\n"
                                 "INTEGER : n, m\n"
                                 "PROGRAM : main\n"
                                 "% a comment\n"
                                 "FOR n IN 1:3 DO\n"
                                 "IF n = 1 THEN\n"
                                 "\t1 =: m\n"
                                 "        ELSIF n = 2 THEN\n"
                                 "2 =: m\n"
                                 "ELSE\n"
                                 "  3 =: m\n"
                                 "ENDIF\n"
                                 "CASE n\n"
                                 "INCASE 1\n"
                                 "4 =: m\n"
                                 "ENDCASE\n"
                                 "ENDFOR\n"
                                 "\n"
                                 "    \n"
                                 "again : 0 =: m\n"
                                 "$* W TEST m\n"
                                 "n + &\n"
                                 "     m =: n\n"
                                 "OUTPUT(1,'A','ab&\n"
                                 "   cd')\n"
                                 "OUTPUT(1,'A','x\ty')\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char after[] = "MODULE fm\n"
                                "TYPE pair = RECORD\n"
                                "  INTEGER : first, second\n"
                                "ENDRECORD\n"
                                "INTEGER : n, m\n"
                                "PROGRAM : main\n"
                                "  % a comment\n"
                                "  FOR n IN 1:3 DO\n"
                                "    IF n = 1 THEN\n"
                                "      1 =: m\n"
                                "    ELSIF n = 2 THEN\n"
                                "      2 =: m\n"
                                "    ELSE\n"
                                "      3 =: m\n"
                                "    ENDIF\n"
                                "    CASE n\n"
                                "    INCASE 1\n"
                                "      4 =: m\n"
                                "    ENDCASE\n"
                                "  ENDFOR\n"
                                "\n"
                                "\n"
                                "  again : 0 =: m\n"
                                "$* W TEST m\n"
                                "  n + &\n"
                                "     m =: n\n"
                                "  OUTPUT(1,'A','ab&\n"
                                "   cd')\n"
                                "OUTPUT(1,'A','x\ty')\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    lsp_out out;
    lsp_server *s = started(&out);
    char *r;
    char *again;

    if (s == NULL)
    {
        return;
    }
    r = formatted(s, &out, "file:///work/FM.PLNC", before);
    CHECK_STR(r, after);
    /* Formatting the result again changes nothing. */
    again = r != NULL ? formatted(s, &out, "file:///work/FM2.PLNC", r) : NULL;
    CHECK_STR(again, after);
    free(again);
    free(r);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Nothing is changed when the block words do not pair up or the lexer found a bad token. */
static void formatting_leaves_a_broken_source(void)
{
    static const char *const texts[] = {
        /* ENDIF with no IF */
        "MODULE b\nINTEGER : n\nPROGRAM : main\n      1 =: n\nENDIF\nENDROUTINE\nENDMODULE\n",
        /* FOR ... DO never closed */
        /* one text in two lines: the brackets tell clang the join is meant */
        ("MODULE b\nINTEGER : n\nPROGRAM : main\nFOR n IN 1:2 DO\n      1 =: n\nENDROUTINE\n"
         "ENDMODULE\n"),
        /* a string that is not closed */
        "MODULE b\nPROGRAM : main\n      OUTPUT(1,'A','ab)\nENDROUTINE\nENDMODULE\n"};
    lsp_out out;
    lsp_server *s = started(&out);
    size_t i;

    if (s == NULL)
    {
        return;
    }
    for (i = 0; i < sizeof texts / sizeof texts[0]; i++)
    {
        json_value *v;
        const json_value *list;
        open_or_change(s, 1, "file:///work/BROKEN.PLNC", (int32_t)i + 1, texts[i], &out);
        v = ask_formatting(s, &out, "file:///work/BROKEN.PLNC");
        list = json_get(v, "result");
        CHECK(list != NULL && list->type == JSON_ARRAY && list->count == 0);
        json_free(v);
    }
    /* A document that is not open: an error, as for the other requests. */
    {
        json_value *v = ask_formatting(s, &out, "file:///work/NOT-OPEN.PLNC");
        CHECK_INT(error_code(v), -32602);
        json_free(v);
    }
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* The front end's view of a text: every token and every message. */
static planc_result *analysed(const char *text, planc_source **src)
{
    planc_options opt;

    memset(&opt, 0, sizeof opt);
    opt.keep_comments = 1;
    *src = planc_source_from_buffer("T.PLNC", text, strlen(text));
    return *src != NULL ? planc_analyse(*src, &opt) : NULL;
}

/* 1 if two texts give the same tokens (kind, value, text, line) and the same messages
 * (which, where by line). Columns and offsets may differ: that is what formatting moves. */
static int same_meaning(const char *a, const char *b)
{
    planc_source *sa = NULL;
    planc_source *sb = NULL;
    planc_result *ra = analysed(a, &sa);
    planc_result *rb = analysed(b, &sb);
    size_t na = 0, nb = 0, i;
    int same = ra != NULL && rb != NULL;

    if (same)
    {
        const planc_token *ta = planc_tokens(ra, &na);
        const planc_token *tb = planc_tokens(rb, &nb);
        same = na == nb;
        for (i = 0; same && i < na; i++)
        {
            same = ta[i].kind == tb[i].kind && ta[i].sub == tb[i].sub &&
                   ta[i].ivalue == tb[i].ivalue && ta[i].line == tb[i].line &&
                   ta[i].file == tb[i].file && ta[i].text_len == tb[i].text_len &&
                   (ta[i].text == NULL) == (tb[i].text == NULL) &&
                   (ta[i].text == NULL || memcmp(ta[i].text, tb[i].text, ta[i].text_len) == 0);
        }
    }
    if (same)
    {
        const planc_diag *da = planc_diagnostics(ra, &na);
        const planc_diag *db = planc_diagnostics(rb, &nb);
        same = na == nb;
        for (i = 0; same && i < na; i++)
        {
            same = da[i].id == db[i].id && da[i].line == db[i].line &&
                   da[i].severity == db[i].severity;
        }
    }
    planc_free(ra);
    planc_free(rb);
    planc_source_free(sa);
    planc_source_free(sb);
    return same;
}

/* Every program of the tutorial (every .PLNC file in tests/tutorial/chNN), formatted, gives
 * the same tokens on the same lines and the same messages as before: formatting changed no meaning.
 * Formatting it a second time changes nothing more. */
static void formatting_keeps_the_meaning_of_every_tutorial_program(void)
{
    lsp_out out;
    lsp_server *s = started(&out);
    int ch;
    size_t files = 0;
    size_t changed = 0;

    if (s == NULL)
    {
        return;
    }
    for (ch = 1; ch <= 40; ch++)
    {
        char dir[1200];
        DIR *dp;
        struct dirent *e;
        snprintf(dir, sizeof dir, "%s/tutorial/ch%02d", TOOLS_TEST_DATA_DIR, ch);
        dp = opendir(dir);
        if (dp == NULL)
        {
            continue;
        }
        while ((e = readdir(dp)) != NULL)
        {
            char path[1600];
            char uri[1800];
            size_t n = strlen(e->d_name);
            size_t len = 0;
            char *text;
            char *r;
            char *again;
            if (n < 6 || strcmp(e->d_name + n - 5, ".PLNC") != 0)
            {
                continue;
            }
            snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
            snprintf(uri, sizeof uri, "%s%s", data_uri_prefix(), path);
            text = tool_read_file(path, &len);
            CHECK(text != NULL);
            if (text == NULL)
            {
                continue;
            }
            files++;
            r = formatted(s, &out, uri, text);
            if (r != NULL)
            {
                if (!same_meaning(text, r))
                {
                    printf("    meaning changed: %s\n", path);
                    CHECK(0);
                }
                if (strcmp(text, r) != 0)
                {
                    changed++;
                }
                again = formatted(s, &out, uri, r);
                if (again == NULL || strcmp(again, r) != 0)
                {
                    printf("    second formatting changed: %s\n", path);
                    CHECK(0);
                }
                free(again);
            }
            free(r);
            free(text);
        }
        closedir(dp);
    }
    /* 227 programs on 2026-12-11. */
    CHECK(files >= 227);
    printf("    tutorial programs formatted: %zu, of which changed: %zu\n", files, changed);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- completion of record components ---------------------------------------------- */

/* Opens a file of tests/ as a document; returns its text (the caller frees it) and the URI
 * in uri. */
static char *open_test_file(lsp_server *s, lsp_out *out, const char *rel, char *uri, size_t cap)
{
    char path[1200];
    size_t len = 0;
    char *text;
    char *m;

    snprintf(path, sizeof path, "%s/%s", TOOLS_TEST_DATA_DIR, rel);
    snprintf(uri, cap, "%s%s", data_uri_prefix(), path);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return NULL;
    }
    m = document_message(1, uri, 1, text);
    send(s, m, out);
    free(m);
    return text;
}

/* The labels of a completion answer, parted by blanks, in the order given; keywords
 * (kind 14) left out. *nkw is the number of keywords. */
static void completion_labels(lsp_server *s, lsp_out *out, const char *uri, int32_t line,
                              int32_t character, char *buf, size_t cap, size_t *nkw)
{
    json_value *v = ask_at(s, out, "textDocument/completion", uri, line, character);
    const json_value *items = json_get(json_get(v, "result"), "items");
    size_t i;

    buf[0] = 0;
    *nkw = 0;
    CHECK(items != NULL && items->type == JSON_ARRAY);
    for (i = 0; items != NULL && items->type == JSON_ARRAY && i < items->count; i++)
    {
        const char *l = json_str(json_get(items->items[i], "label"));
        if (num(items->items[i], "kind") == 14)
        {
            (*nkw)++;
            continue;
        }
        if (l != NULL)
        {
            if (buf[0])
            {
                strncat(buf, " ", cap - strlen(buf) - 1);
            }
            strncat(buf, l, cap - strlen(buf) - 1);
        }
    }
    json_free(v);
}

/* 1 if the blank-parted list has the word, once. */
static int has_once(const char *list, const char *word)
{
    size_t wl = strlen(word);
    const char *p = list;
    int n = 0;
    while (*p)
    {
        const char *e = strchr(p, ' ');
        size_t l = e ? (size_t)(e - p) : strlen(p);
        if (l == wl && strncmp(p, word, wl) == 0)
        {
            n++;
        }
        p += l;
        while (*p == ' ')
        {
            p++;
        }
    }
    return n == 1;
}

/* Behind a record and ".": only the components of that record (RM 5343-5355), on real
 * tutorial programs and a probe. Lines and characters count from 0. */
static void completion_behind_a_record_and_dot(void)
{
    lsp_out out;
    lsp_server *s = started(&out);
    char uri[1800];
    char got[2000];
    size_t nkw = 0;
    char *text;

    if (s == NULL)
    {
        return;
    }
    /* T1201: "  3 =: pp.px" - pp is a point POINTER, followed without a mark */
    text = open_test_file(s, &out, "tutorial/ch12/T1201.PLNC", uri, sizeof uri);
    completion_labels(s, &out, uri, 19, 10, got, sizeof got, &nkw);
    CHECK_STR(got, "px py");
    CHECK_INT((long)nkw, 0);
    /* in the middle of the name: the same list, the editor filters it */
    completion_labels(s, &out, uri, 19, 11, got, sizeof got, &nkw);
    CHECK_STR(got, "px py");
    /* "OUTPUT(1,'I4',corner.px)" - a record */
    completion_labels(s, &out, uri, 21, 23, got, sizeof got, &nkw);
    CHECK_STR(got, "px py");
    free(text);

    /* T0902: a record in a record, and an array of records */
    text = open_test_file(s, &out, "tutorial/ch09/T0902.PLNC", uri, sizeof uri);
    /* "OUTPUT(1,'I6',b1.bought.year)" */
    completion_labels(s, &out, uri, 16, 44, got, sizeof got, &nkw);
    CHECK_STR(got, "title bought pages");
    completion_labels(s, &out, uri, 16, 51, got, sizeof got, &nkw);
    CHECK_STR(got, "year month dayno");
    /* "    1986 + i =: shelf(i).bought.year" */
    completion_labels(s, &out, uri, 22, 25, got, sizeof got, &nkw);
    CHECK_STR(got, "title bought pages");
    completion_labels(s, &out, uri, 22, 32, got, sizeof got, &nkw);
    CHECK_STR(got, "year month dayno");
    free(text);

    /* FWD07: "  xa.pb.vb + 1 =: n" - pb is a pointer to a record declared after it */
    text = open_test_file(s, &out, "oracle/dcl/FWD07.PLNC", uri, sizeof uri);
    completion_labels(s, &out, uri, 16, 5, got, sizeof got, &nkw);
    CHECK_STR(got, "pb va");
    completion_labels(s, &out, uri, 16, 8, got, sizeof got, &nkw);
    CHECK_STR(got, "vb");
    /* "  41 =: xb.vb": xb is no pointer; "n" in "=: n" is no record: no list */
    completion_labels(s, &out, uri, 14, 11, got, sizeof got, &nkw);
    CHECK_STR(got, "vb");
    free(text);

    /* while typing: T1201 with line 20 cut to "  pp." - the source does not compile */
    {
        const char *src = "MODULE pointing\n"
                          "TYPE point = RECORD\n"
                          "  INTEGER : px, py\n"
                          "ENDRECORD\n"
                          "INTEGER ARRAY : stack(0:300)\n"
                          "point POINTER : pp\n"
                          "INTEGER : n\n"
                          "PROGRAM : main\n"
                          "  INISTACK stack\n"
                          "  pp.\n"
                          "  n.\n"
                          "  q.\n"
                          "ENDROUTINE\n"
                          "ENDMODULE\n";
        char *m = document_message(1, "file:///typing.PLNC", 1, src);
        send(s, m, &out);
        free(m);
        completion_labels(s, &out, "file:///typing.PLNC", 9, 5, got, sizeof got, &nkw);
        CHECK_STR(got, "px py");
        /* n is no record, q is not declared: an empty list, no reserved words */
        completion_labels(s, &out, "file:///typing.PLNC", 10, 4, got, sizeof got, &nkw);
        CHECK_STR(got, "");
        CHECK_INT((long)nkw, 0);
        completion_labels(s, &out, "file:///typing.PLNC", 11, 4, got, sizeof got, &nkw);
        CHECK_STR(got, "");
        CHECK_INT((long)nkw, 0);
    }
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Inside USING the components of each item are named alone (RM 6723-6819): probe USE02
 * (two items with a component f each, then one USING inside another) and tutorial
 * program T0904 (USING an element of an array of records). */
static void completion_inside_using(void)
{
    lsp_out out;
    lsp_server *s = started(&out);
    char uri[1800];
    char got[4000];
    size_t nkw = 0;
    char *text;

    if (s == NULL)
    {
        return;
    }
    text = open_test_file(s, &out, "oracle/exp/USE02.PLNC", uri, sizeof uri);
    /* "  5 =: f" inside USING v1, v2 */
    completion_labels(s, &out, uri, 17, 2, got, sizeof got, &nkw);
    CHECK(nkw > 0);
    CHECK(has_once(got, "f") && has_once(got, "g") && has_once(got, "h"));
    CHECK(has_once(got, "hh") && has_once(got, "v1") && has_once(got, "v2"));
    /* "OUTPUT(1,'I8',v1.f)" after ENDUSING: no component alone */
    completion_labels(s, &out, uri, 22, 0, got, sizeof got, &nkw);
    CHECK(!has_once(got, "f") && !has_once(got, "g") && !has_once(got, "h"));
    CHECK(has_once(got, "hh"));
    /* "    9 =: f" in USING v1 inside USING v2: f, g of v1 and h of v2 */
    completion_labels(s, &out, uri, 29, 4, got, sizeof got, &nkw);
    CHECK(has_once(got, "f") && has_once(got, "g") && has_once(got, "h"));
    /* "  10 =: f" in USING v2 alone: no g */
    completion_labels(s, &out, uri, 31, 2, got, sizeof got, &nkw);
    CHECK(has_once(got, "f") && has_once(got, "h") && !has_once(got, "g"));
    /* behind "v1." inside the USING: v1's components only */
    completion_labels(s, &out, uri, 20, 10, got, sizeof got, &nkw);
    CHECK_STR(got, "f g");
    free(text);

    text = open_test_file(s, &out, "tutorial/ch09/T0904.PLNC", uri, sizeof uri);
    /* "    19 =: partno" inside USING store(1) */
    completion_labels(s, &out, uri, 12, 4, got, sizeof got, &nkw);
    CHECK(has_once(got, "partname") && has_once(got, "partno") && has_once(got, "instock"));
    /* "  FOR i IN 1:2 DO" after the two USING blocks */
    completion_labels(s, &out, uri, 20, 2, got, sizeof got, &nkw);
    CHECK(!has_once(got, "partname") && !has_once(got, "partno"));
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Lint rule L006 reaches the editor: the text of probe EXS06 (tests/oracle/dcl), which
 * both real compilers take with no message, gives the one diagnostic L006 on the name in
 * the IMPORT (line 1 counted from 0, columns 15 to 21). */
static void import_differs_from_export_reaches_the_editor(void)
{
    static const char text[] = "MODULE cmd\n"
                               "IMPORT (REAL : shared)\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "OUTPUT(1,'F10.4',shared)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n"
                               "MODULE lib\n"
                               "EXPORT shared\n"
                               "INTEGER : shared := 5\n"
                               "ENDMODULE\n";
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;

    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, "file:///work/EXS06.PLNC", 1, text, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/EXS06.PLNC");
    CHECK(list != NULL && list->count == 1);
    if (list != NULL && list->count == 1)
    {
        check_diagnostic(list->items[0], 1, 15, 1, 21, 2, "L006",
                         "\"shared\" is imported as \"IMPORT (REAL : shared)\" but exported as "
                         "\"INTEGER : shared := 5\" at line 11: neither the compiler nor the "
                         "loader compares the two");
    }
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Plan C16: every diagnostic the server sends takes its code and its text from the front
 * end's message table (src/planc/fe/messages.c). A message of the front end has the PLANCnnn code
 * of its table entry and the front end's own text, unchanged; a text of the real compiler
 * starts with the words of the table's form; a lint rule keeps its L id. The source has
 * errors and warnings of the real compiler (ILLEGAL CHARACTER, EXPRESSION DOES NOT STORE A
 * VALUE, ILLEGAL SYNTAX, ILLEGAL OPERAND FOR STORE OPERATOR), one of ours with no real text
 * (the string that never ends, PLANC046) and one lint rule (L002). The case fails when the
 * server writes a code or a text of its own. */
static void diagnostics_take_code_and_text_from_the_table(void)
{
    static const char text[] = "MODULE t\n"
                               "INTEGER ARRAY : stack(0:200)\n"
                               "INTEGER : a, b\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "  a := 1\n"
                               "OUTPUT(1,'A1','NO')\n"
                               "1 =: zzz\n"
                               "a := 1 % 2\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n"
                               "'never ends\n";
    lsp_out out;
    lsp_server *s = started(&out);
    json_value *v;
    const json_value *list;
    tool_files files;
    lint_findings found;
    size_t i;
    int saw_real = 0;
    int saw_ours = 0;
    int saw_lint = 0;

    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, "file:///work/TAB.PLNC", 1, text, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, "file:///work/TAB.PLNC");

    /* What the front end and the lint rules give for the same text, as the server asks. */
    tool_files_init(&files);
    tool_files_add_dir(&files, "/work");
    lint_findings_init(&found);
    CHECK(lint_analyse("/work/TAB.PLNC", text, strlen(text), &files, 0, &found));

    CHECK(list != NULL && list->count == found.n);
    if (list != NULL && list->count == found.n)
    {
        for (i = 0; i < found.n; i++)
        {
            const lint_finding *f = &found.v[i];
            const char *code = json_str(json_get(list->items[i], "code"));
            const char *message = json_str(json_get(list->items[i], "message"));

            CHECK(code != NULL && message != NULL);
            if (code == NULL || message == NULL)
            {
                continue;
            }
            CHECK_STR(message, f->text);
            if (f->from_front_end)
            {
                const planc_message *e = planc_message_of(f->diag);
                CHECK(e != NULL);
                if (e == NULL)
                {
                    continue;
                }
                CHECK_STR(code, e->code);
                if (f->from_compiler)
                {
                    char head[128];
                    planc_message_head(f->diag, head, sizeof head);
                    CHECK(head[0] != 0);
                    CHECK(strncmp(message, head, strlen(head)) == 0);
                    saw_real++;
                }
                else
                {
                    saw_ours++;
                }
            }
            else
            {
                CHECK(code[0] == 'L');
                CHECK_STR(code, f->id);
                saw_lint++;
            }
        }
    }
    /* The source above gives all three kinds. */
    CHECK(saw_real >= 4);
    CHECK(saw_ours >= 1);
    CHECK(saw_lint >= 1);

    lint_findings_free(&found);
    tool_files_free(&files);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Without initializationOptions.messages the server sends the modern messages: the modern
 * text with its help line below it, the code the text shows (C004), and no knock-on
 * messages (the nd messages give six for this source, as the compiler does). */
static void modern_messages_by_default(void)
{
    static const char uri[] = "file:///work/M.PLNC";
    static const char text[] = "MODULE m\nPROGRAM : main\n  B := 1\nENDROUTINE\nENDMODULE\n";
    lsp_out out;
    lsp_server *s = lsp_server_new();
    json_value *v;
    const json_value *list;

    lsp_out_init(&out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return;
    }
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
         "{\"processId\":null,\"rootUri\":null,\"capabilities\":{}}}",
         &out);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}", &out);
    open_or_change(s, 1, uri, 1, text, &out);
    CHECK_INT(out.n, 1);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 3);
    if (list != NULL && list->count == 3)
    {
        check_diagnostic(list->items[0], 2, 2, 2, 3, 1, "C004",
                         "'B' is not declared\nhelp: declare it before it is used, for example "
                         "'INTEGER : B'");
        check_diagnostic(list->items[1], 2, 4, 2, 6, 1, "C003",
                         "PLANC assigns with 'value =: name', not with ':='" "\nhelp: write '1 =: B'");
        CHECK_STR(json_str(json_get(list->items[2], "code")), "C038");
    }
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);

    /* --messages nd: every message, with the real texts */
    s = started(&out);
    if (s == NULL)
    {
        return;
    }
    open_or_change(s, 1, uri, 1, text, &out);
    v = answer(&out, 0);
    list = diagnostics_of(v, uri);
    CHECK(list != NULL && list->count == 6);
    if (list != NULL && list->count == 6)
    {
        CHECK_STR(json_str(json_get(list->items[0], "message")), "NOT PREVIOUSLY DECLARED \"B\"");
        CHECK_STR(json_str(json_get(list->items[0], "code")), "PLANC004");
    }
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- quick fixes (textDocument/codeAction) ------------------------------------------ */

/* apply_edits, then every CR taken out: a test file checked out on Windows ends its lines
 * with CR LF, and the server's fixes keep the file's own line end (the inserted line gets
 * CR LF there, quick_fix_keeps_crlf). The checks below compare the line text only. */
static char *apply_edits_lf(const char *text, const json_value *edits)
{
    char *t = apply_edits(text, edits);
    size_t i;
    size_t j = 0;
    if (t == NULL)
    {
        return NULL;
    }
    for (i = 0; t[i] != 0; i++)
    {
        if (t[i] != '\r')
        {
            t[j++] = t[i];
        }
    }
    t[j] = 0;
    return t;
}

/* Opens a test file (tests/...) with the modern messages and keeps the raw text of the
 * diagnostics array of its publishDiagnostics in *diags (to be freed): the editor sends the
 * diagnostics back as it got them, data and all. Returns the text of the file (to be freed). */
static char *open_for_fixes(lsp_server *s, lsp_out *out, const char *rel, const char *text_in,
                            char *uri, size_t cap, char **diags)
{
    char *text;
    const char *at;
    size_t n;
    *diags = NULL;
    if (rel != NULL)
    {
        text = open_test_file(s, out, rel, uri, cap);
    }
    else
    {
        size_t k = strlen(text_in);
        snprintf(uri, cap, "file:///work/FIX.PLNC");
        text = (char *)malloc(k + 1);
        CHECK(text != NULL);
        if (text == NULL)
        {
            return NULL;
        }
        memcpy(text, text_in, k + 1);
        open_or_change(s, 1, uri, 1, text, out);
    }
    CHECK_INT(out->n, 1);
    if (text == NULL || out->n < 1)
    {
        return text;
    }
    /* the server writes ..."diagnostics":[...]}} */
    at = strstr(out->v[0], "\"diagnostics\":");
    CHECK(at != NULL);
    if (at == NULL)
    {
        return text;
    }
    at += strlen("\"diagnostics\":");
    n = strlen(at);
    CHECK(n >= 4);
    *diags = (char *)malloc(n);
    if (*diags != NULL)
    {
        memcpy(*diags, at, n - 2);
        (*diags)[n - 2] = 0;
    }
    return text;
}

static lsp_server *started_modern(lsp_out *out)
{
    lsp_server *s = lsp_server_new();
    lsp_out_init(out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return NULL;
    }
    send(s,
         "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
         "{\"processId\":null,\"rootUri\":null,\"capabilities\":{}}}",
         out);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"initialized\",\"params\":{}}", out);
    return s;
}

/* Asks for the code actions of all the diagnostics `diags` (a JSON array as text). */
static json_value *ask_code_actions(lsp_server *s, lsp_out *out, const char *uri,
                                    const char *diags)
{
    sbuf b;
    json_value *v;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":11,\"method\":\"textDocument/codeAction\","
                  "\"params\":{\"textDocument\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_adds(&b, "},\"range\":{\"start\":{\"line\":0,\"character\":0},"
                  "\"end\":{\"line\":0,\"character\":0}},\"context\":{\"diagnostics\":");
    sbuf_adds(&b, diags ? diags : "[]");
    sbuf_adds(&b, "}}}");
    send(s, b.data, out);
    sbuf_free(&b);
    CHECK_INT(out->n, 1);
    v = answer(out, 0);
    CHECK_INT(error_code(v), 0);
    return v;
}

/* The one TextEdit of a code action, checked to be a quickfix on `uri` for one diagnostic
 * with the code `code`. */
static const json_value *edit_of(const json_value *action, const char *uri, const char *code)
{
    const json_value *list = json_get(json_get(json_get(action, "edit"), "changes"), uri);
    const json_value *dg = json_get(action, "diagnostics");
    CHECK_STR(json_str(json_get(action, "kind")), "quickfix");
    CHECK(dg != NULL && dg->type == JSON_ARRAY && dg->count == 1);
    if (dg != NULL && dg->type == JSON_ARRAY && dg->count == 1)
    {
        CHECK_STR(json_str(json_get(dg->items[0], "code")), code);
    }
    CHECK(list != NULL && list->type == JSON_ARRAY && list->count == 1);
    return list != NULL && list->type == JSON_ARRAY && list->count == 1 ? list : NULL;
}

/* tests/tutorial/ch03/T0312.PLNC line 6 "  a := 5": the ':=' message gets the fix the help
 * line names, "5 =: a"; line 7 "  b =: 7" (ILLEGAL OPERAND FOR STORE OPERATOR, no help) and
 * the other messages get none. */
static void quick_fix_assign_operator(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    const json_value *r;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tutorial/ch03/T0312.PLNC", NULL, uri, sizeof uri, &diags);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 1);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 1 && text != NULL)
    {
        const json_value *e = edit_of(r->items[0], uri, "C002");
        char *fixed = apply_edits_lf(text, e);
        CHECK_STR(json_str(json_get(r->items[0], "title")), "Write '5 =: a'");
        CHECK(fixed != NULL);
        if (fixed != NULL)
        {
            CHECK(strstr(fixed, "  INISTACK stack\n  5 =: a\n  b =: 7\n") != NULL);
        }
        free(fixed);
    }
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* tests/tutorial/ch05/T0503.PLNC: '<>' on line 6 becomes '><', '=<' on line 7 becomes '<=';
 * "IF n THEN" (no BOOLEAN), "IF n = 5 OUTPUT" (no THEN) and the open IF at the end have
 * no fix: their help names no single edit. */
static void quick_fix_not_equal_and_less_or_equal(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    const json_value *r;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tutorial/ch05/T0503.PLNC", NULL, uri, sizeof uri, &diags);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 2);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 2 && text != NULL)
    {
        const json_value *e1 = edit_of(r->items[0], uri, "C003");
        const json_value *e2 = edit_of(r->items[1], uri, "C003");
        char *f1 = apply_edits_lf(text, e1);
        char *f2 = f1 ? apply_edits_lf(text, e2) : NULL;
        CHECK_STR(json_str(json_get(r->items[0], "title")), "Write '><' instead of '<>'");
        CHECK_STR(json_str(json_get(r->items[1], "title")), "Write '<=' instead of '=<'");
        if (e1 != NULL)
        {
            check_range(json_get(e1->items[0], "range"), 5, 7, 5, 9);
        }
        if (e2 != NULL)
        {
            check_range(json_get(e2->items[0], "range"), 6, 7, 6, 9);
        }
        CHECK(f1 != NULL && strstr(f1, "  IF n >< 5 THEN OUTPUT(1,'A','a$') ENDIF\n") != NULL);
        CHECK(f2 != NULL && strstr(f2, "  IF n <= 5 THEN OUTPUT(1,'A','b$') ENDIF\n") != NULL);
        free(f1);
        free(f2);
    }
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);

    /* --messages nd shows EXPECTS "THEN" ... "<>" and ILLEGAL SYNTAX "<>" both: still one
     * fix for each operator */
    s = started(&out);
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tutorial/ch05/T0503.PLNC", NULL, uri, sizeof uri, &diags);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 2);
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* The same file as quick_fix_declares_an_integer with CR LF line ends: the declaration the
 * fix inserts ends in CR LF, as the line it goes after. */
static void quick_fix_keeps_crlf(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    const json_value *r;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, NULL,
                          "MODULE m\r\nPROGRAM : main\r\n  B := 1\r\nENDROUTINE\r\nENDMODULE\r\n",
                          uri, sizeof uri, &diags);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 2);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 2 && text != NULL)
    {
        const json_value *e1 = edit_of(r->items[0], uri, "C004");
        if (e1 != NULL)
        {
            CHECK_STR(json_str(json_get(e1->items[0], "newText")), "  INTEGER : B\r\n");
        }
    }
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* tests/tools/data/modern/ASSIGN.PLNC "  B := 1" with B not declared: two fixes, the
 * declaration "  INTEGER : B" on the line after the PROGRAM heading (the value 1 makes the
 * type INTEGER) and "1 =: B"; both together give a statement the front end takes. */
static void quick_fix_declares_an_integer(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    const json_value *r;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tools/data/modern/ASSIGN.PLNC", NULL, uri, sizeof uri, &diags);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 2);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 2 && text != NULL)
    {
        const json_value *e1 = edit_of(r->items[0], uri, "C004");
        const json_value *e2 = edit_of(r->items[1], uri, "C003");
        CHECK_STR(json_str(json_get(r->items[0], "title")), "Declare 'B' as INTEGER");
        CHECK_STR(json_str(json_get(r->items[1], "title")), "Write '1 =: B'");
        if (e1 != NULL && e2 != NULL)
        {
            /* both edits in one list, in order: they are on the same line of the old text */
            char both[600];
            json_value *list;
            char *f1 = apply_edits_lf(text, e1);
            snprintf(both, sizeof both, "[{\"range\":{\"start\":{\"line\":2,\"character\":0},"
                                        "\"end\":{\"line\":2,\"character\":0}},\"newText\":"
                                        "\"%s\"},{\"range\":{\"start\":{\"line\":2,\"character\":"
                                        "%ld},\"end\":{\"line\":2,\"character\":%ld}},"
                                        "\"newText\":\"%s\"}]",
                     "  INTEGER : B\\n",
                     num(json_get(json_get(e2->items[0], "range"), "start"), "character"),
                     num(json_get(json_get(e2->items[0], "range"), "end"), "character"),
                     json_str(json_get(e2->items[0], "newText")));
            check_range(json_get(e1->items[0], "range"), 2, 0, 2, 0);
            CHECK(strncmp(json_str(json_get(e1->items[0], "newText")), "  INTEGER : B", 13) == 0);
            check_range(json_get(e2->items[0], "range"), 2, 2, 2, 8);
            CHECK_STR(json_str(json_get(e2->items[0], "newText")), "1 =: B");
            CHECK_STR(f1, "MODULE m\nPROGRAM : main\n  INTEGER : B\n  B := 1\nENDROUTINE\nENDMODULE\n");
            list = json_parse(both, strlen(both), NULL, NULL);
            {
                char *f2 = apply_edits_lf(text, list);
                CHECK_STR(f2, "MODULE m\nPROGRAM : main\n  INTEGER : B\n  1 =: B\nENDROUTINE\n"
                              "ENDMODULE\n");
                /* the fixed text: no message on lines 3 and 4 (only INISTACK is missing) */
                if (f2 != NULL)
                {
                    lint_findings found;
                    tool_files files;
                    size_t k;
                    tool_files_init(&files);
                    lint_findings_init(&found);
                    CHECK(lint_analyse("FIX.PLNC", f2, strlen(f2), &files, 0, &found));
                    for (k = 0; k < found.n; k++)
                    {
                        CHECK((found.v[k].line != 3 && found.v[k].line != 4) ||
                              found.v[k].diag == PLANC_D_INISTACK_MISSING);
                    }
                    lint_findings_free(&found);
                    tool_files_free(&files);
                }
                free(f2);
            }
            json_free(list);
            free(f1);
        }
    }
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* No declaration fix where the type or the place is not known: a value that is a name
 * (B := X), a number too big for an INTEGER (70000), a use outside any routine. The ':='
 * fix stays where its help is made. */
static void no_quick_fix_where_it_would_be_a_guess(void)
{
    static const struct
    {
        const char *text;
        size_t fixes; /* code actions offered */
        const char *title;
    } cases[] = {
        {"MODULE m\nINTEGER : X\nPROGRAM : main\n  B := X\nENDROUTINE\nENDMODULE\n", 1,
         "Write 'X =: B'"},
        {"MODULE m\nPROGRAM : main\n  B := 70000\nENDROUTINE\nENDMODULE\n", 1,
         "Write '70000 =: B'"},
        {"MODULE m\nB := 1\nENDMODULE\n", 1, "Write '1 =: B'"},
        {"MODULE m\nPROGRAM : main\n  B := 1; 2 =: C\nENDROUTINE\nENDMODULE\n", 0, NULL},
    };
    size_t i;
    for (i = 0; i < sizeof cases / sizeof cases[0]; i++)
    {
        lsp_out out;
        lsp_server *s = started_modern(&out);
        char uri[100];
        char *diags = NULL;
        char *text;
        json_value *v;
        const json_value *r;
        if (s == NULL)
        {
            return;
        }
        text = open_for_fixes(s, &out, NULL, cases[i].text, uri, sizeof uri, &diags);
        v = ask_code_actions(s, &out, uri, diags);
        r = json_get(v, "result");
        CHECK(r != NULL && r->type == JSON_ARRAY);
        if (r != NULL && r->type == JSON_ARRAY)
        {
            CHECK_INT(r->count, cases[i].fixes);
            if (r->count == 1 && cases[i].title != NULL)
            {
                CHECK_STR(json_str(json_get(r->items[0], "title")), cases[i].title);
            }
        }
        json_free(v);
        free(diags);
        free(text);
        lsp_out_free(&out);
        lsp_server_free(s);
    }
}

/* A fix made for an older text is not offered after the text changed under it; a request
 * without diagnostics gets []. */
static void no_quick_fix_for_a_changed_text(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    const json_value *r;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tutorial/ch03/T0312.PLNC", NULL, uri, sizeof uri, &diags);
    open_or_change(s, 0, uri, 2, "MODULE rightleft\nENDMODULE\n", &out);
    v = ask_code_actions(s, &out, uri, diags);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 0);
    json_free(v);
    v = ask_code_actions(s, &out, uri, NULL);
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 0);
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* Hover on a diagnostic gives the long help of its code, as planc --explain prints it
 * (lint_explain); on "B" of "B := 1" the line the front end read as a declaration follows,
 * on ":=" the C003 help. Off every diagnostic, nothing. */
static void hover_on_a_diagnostic_gives_the_long_help(void)
{
    lsp_out out;
    lsp_server *s = started_modern(&out);
    char uri[1300];
    char *diags = NULL;
    char *text;
    json_value *v;
    sbuf want;
    if (s == NULL)
    {
        return;
    }
    text = open_for_fixes(s, &out, "tools/data/modern/ASSIGN.PLNC", NULL, uri, sizeof uri, &diags);
    v = ask_at(s, &out, "textDocument/hover", uri, 2, 2);
    sbuf_init(&want);
    CHECK(lint_explain(&want, "C004"));
    while (want.len > 0 && want.data[want.len - 1] == '\n')
    {
        want.data[--want.len] = 0;
    }
    /* the long help first; the front end also reads "B := 1" as a declaration of B, and
     * hover gives that after a blank line, as for any name */
    CHECK_STR(json_str(json_get(json_get(json_get(v, "result"), "contents"), "value")),
              "C004 (PLANC004): '<name>' is not declared\n\nThe name is used before it is "
              "declared.\n\nhelp: declare it before it is used, for example 'INTEGER : "
              "<name>'\n\nThe real compiler (PLANC-500 G) says: NOT PREVIOUSLY DECLARED "
              "\"<name>\"\n\nB := 1");
    CHECK(strncmp(want.data, "C004 (PLANC004): ", 17) == 0);
    sbuf_free(&want);
    json_free(v);
    v = ask_at(s, &out, "textDocument/hover", uri, 2, 5);
    {
        const char *t = json_str(json_get(json_get(json_get(v, "result"), "contents"), "value"));
        CHECK(t != NULL && strncmp(t, "C003 (PLANC003): ", 17) == 0);
    }
    json_free(v);
    v = ask_at(s, &out, "textDocument/hover", uri, 0, 1);
    CHECK(json_get(v, "result") != NULL && json_get(v, "result")->type == JSON_NULL);
    json_free(v);
    free(diags);
    free(text);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* ---- the workspace: workspace/symbol, references and rename across files ------------ */

/* tests/tools/data/ws holds five real tutorial programs, copied unchanged:
 *   T1501.PLNC, T1502.PLNC  from tests/tutorial/ch15, both "$INCLUDE T15INC1"
 *   T15INC1.SYMB            from tests/tutorial/ch15: CONSTANT shelves, INTEGER boxes,
 *                           ROUTINE newline
 *   T1201.PLNC              from tests/tutorial/ch12: TYPE point, apples, pears, ...
 *   T1401.PLNC              from tests/tutorial/ch14: MODULE counter EXPORTs count, MODULE
 *                           user IMPORTs it */

/* A server started on the folder tests/tools/data/ws as its one workspace folder. The
 * URI of a file of that folder is written into `uri` by ws_uri. */
static void ws_uri(char *uri, size_t cap, const char *name)
{
    snprintf(uri, cap, "%s%s/tools/data/ws%s%s", data_uri_prefix(), TOOLS_TEST_DATA_DIR,
             name[0] ? "/" : "", name);
}

static lsp_server *ws_started(lsp_out *out)
{
    lsp_server *s = lsp_server_new();
    char folder[1100];
    sbuf b;

    lsp_out_init(out);
    CHECK(s != NULL);
    if (s == NULL)
    {
        return NULL;
    }
    ws_uri(folder, sizeof folder, "");
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":"
                  "{\"processId\":null,\"rootUri\":null,\"capabilities\":{},"
                  "\"workspaceFolders\":[{\"name\":\"ws\",\"uri\":");
    json_write_cstring(&b, folder);
    sbuf_adds(&b, "}],\"initializationOptions\":{\"messages\":\"nd\"}}}");
    send(s, b.data, out);
    sbuf_free(&b);
    CHECK_INT(out->n, 1);
    return s;
}

/* Opens a file of the folder with its text from disk. */
static void ws_open(lsp_server *s, lsp_out *out, const char *name)
{
    char path[1100];
    char uri[1100];
    size_t len = 0;
    char *text;
    char *m;

    snprintf(path, sizeof path, "%s/tools/data/ws/%s", TOOLS_TEST_DATA_DIR, name);
    ws_uri(uri, sizeof uri, name);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    m = document_message(1, uri, 1, text);
    send(s, m, out);
    free(m);
    free(text);
}

/* workspace/symbol with a query; the answer (to be freed). */
static json_value *ask_workspace_symbol(lsp_server *s, lsp_out *out, const char *query)
{
    char message[300];

    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":21,\"method\":\"workspace/symbol\",\"params\":"
             "{\"query\":\"%s\"}}",
             query);
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

/* The number of entries of a workspace/symbol list with this name whose URI ends in
 * `file`. */
static int32_t ws_entries(const json_value *list, const char *name, const char *file)
{
    int32_t n = 0;
    size_t i;

    if (list == NULL || list->type != JSON_ARRAY)
    {
        return -1;
    }
    for (i = 0; i < list->count; i++)
    {
        const char *nm = json_str(json_get(list->items[i], "name"));
        const char *u = json_str(json_get(json_get(list->items[i], "location"), "uri"));
        if (nm != NULL && u != NULL && strcmp(nm, name) == 0 && strlen(u) >= strlen(file) &&
            strcmp(u + strlen(u) - strlen(file), file) == 0)
        {
            n++;
        }
    }
    return n;
}

/* 1: the URI ends in "/" and the file name. */
static int uri_is(const char *uri, const char *file)
{
    size_t n = strlen(file);
    return uri != NULL && strlen(uri) > n && uri[strlen(uri) - n - 1] == '/' &&
           strcmp(uri + strlen(uri) - n, file) == 0;
}

static void workspace_symbol_lists_every_file(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    json_value *v;
    const json_value *r;

    if (s == NULL)
    {
        return;
    }
    v = answer(&out, 0);
    CHECK(json_get(json_get(json_get(v, "result"), "capabilities"), "workspaceSymbolProvider") !=
              NULL &&
          json_get(json_get(json_get(v, "result"), "capabilities"), "workspaceSymbolProvider")
                  ->boolean == 1);
    CHECK(json_get(json_get(json_get(json_get(v, "result"), "capabilities"), "textDocumentSync"),
                   "save") != NULL);
    json_free(v);
    /* the empty query: every file's modules, routines, types and data; none of
     * T15INC1.SYMB (no .PLNC), no component, no parameter, no local, no IMPORT */
    v = ask_workspace_symbol(s, &out, "");
    CHECK_INT(error_code(v), 0);
    r = json_get(v, "result");
    CHECK_INT(ws_entries(r, "including", "T1501.PLNC"), 1);
    CHECK_INT(ws_entries(r, "lineno", "T1502.PLNC"), 1);
    CHECK_INT(ws_entries(r, "pointing", "T1201.PLNC"), 1);
    CHECK_INT(ws_entries(r, "main", "T1501.PLNC"), 1);
    CHECK_INT(ws_entries(r, "main", "T1502.PLNC"), 1);
    CHECK_INT(ws_entries(r, "main", "T1201.PLNC"), 1);
    CHECK_INT(ws_entries(r, "main", "T1401.PLNC"), 1);
    CHECK_INT(ws_entries(r, "stack", ".PLNC"), 4);
    CHECK_INT(ws_entries(r, "point", "T1201.PLNC"), 1);
    CHECK_INT(ws_entries(r, "pp", "T1201.PLNC"), 1);
    CHECK_INT(ws_entries(r, "bump", "T1401.PLNC"), 1);  /* counter's; user's IMPORT not */
    CHECK_INT(ws_entries(r, "count", "T1401.PLNC"), 1); /* the same */
    CHECK_INT(ws_entries(r, "steps", "T1401.PLNC"), 1);
    CHECK_INT(ws_entries(r, "n", "T1401.PLNC"), 1);
    CHECK_INT(ws_entries(r, "was", "T1401.PLNC"), 0); /* a local of reset */
    CHECK_INT(ws_entries(r, "by", "T1401.PLNC"), 0);  /* a parameter */
    CHECK_INT(ws_entries(r, "px", "T1201.PLNC"), 0);  /* a component */
    CHECK_INT(ws_entries(r, "boxes", ""), 0);         /* declared in the .SYMB file */
    json_free(v);
    /* a query: a part of the name, capitals and small letters the same */
    v = ask_workspace_symbol(s, &out, "PPLE");
    r = json_get(v, "result");
    CHECK(r != NULL && r->type == JSON_ARRAY && r->count == 1);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 1)
    {
        CHECK_STR(json_str(json_get(r->items[0], "name")), "apples");
        CHECK_INT(num(r->items[0], "kind"), 13); /* Variable */
        CHECK_STR(json_str(json_get(r->items[0], "containerName")), "pointing");
        CHECK(uri_is(json_str(json_get(json_get(r->items[0], "location"), "uri")),
                     "T1201.PLNC"));
        /* line 6 is "INTEGER : apples := 5, pears := 8" */
        check_range(json_get(json_get(r->items[0], "location"), "range"), 5, 10, 5, 16);
    }
    json_free(v);
    v = ask_workspace_symbol(s, &out, "point");
    r = json_get(v, "result");
    CHECK_INT(ws_entries(r, "point", "T1201.PLNC"), 1);
    CHECK_INT(ws_entries(r, "pointing", "T1201.PLNC"), 1);
    if (r != NULL && r->type == JSON_ARRAY && r->count == 2)
    {
        CHECK_INT(num(r->items[0], "kind"), 2);  /* pointing: Module, first in the file */
        CHECK_INT(num(r->items[1], "kind"), 23); /* point: Struct */
    }
    else
    {
        CHECK_INT(r ? (int32_t)r->count : -1, 2);
    }
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* The index follows workspace/didChangeWatchedFiles (3 deleted, 1 created) and didSave. */
static void workspace_symbol_follows_file_events(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    char uri[1100];
    char message[1400];
    json_value *v;

    if (s == NULL)
    {
        return;
    }
    ws_uri(uri, sizeof uri, "T1201.PLNC");
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"method\":\"workspace/didChangeWatchedFiles\",\"params\":"
             "{\"changes\":[{\"uri\":\"%s\",\"type\":3}]}}",
             uri);
    send(s, message, &out);
    CHECK_INT(out.n, 0);
    v = ask_workspace_symbol(s, &out, "apples");
    CHECK_INT(ws_entries(json_get(v, "result"), "apples", "T1201.PLNC"), 0);
    json_free(v);
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"method\":\"workspace/didChangeWatchedFiles\",\"params\":"
             "{\"changes\":[{\"uri\":\"%s\",\"type\":1}]}}",
             uri);
    send(s, message, &out);
    v = ask_workspace_symbol(s, &out, "apples");
    CHECK_INT(ws_entries(json_get(v, "result"), "apples", "T1201.PLNC"), 1);
    json_free(v);
    /* didSave reads the open text: a document saved with "apples" renamed */
    open_or_change(s, 1, uri, 1,
                   "MODULE pointing\nINTEGER : oranges\nPROGRAM : main\nENDROUTINE\nENDMODULE\n",
                   &out);
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/didSave\",\"params\":"
             "{\"textDocument\":{\"uri\":\"%s\"}}}",
             uri);
    send(s, message, &out);
    CHECK_INT(out.n, 0);
    v = ask_workspace_symbol(s, &out, "a");
    CHECK_INT(ws_entries(json_get(v, "result"), "apples", "T1201.PLNC"), 0);
    CHECK_INT(ws_entries(json_get(v, "result"), "oranges", "T1201.PLNC"), 1);
    json_free(v);
    /* a file outside the folder, or not a PLANC file, is not taken in */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"workspace/didChangeWatchedFiles\",\"params\":"
         "{\"changes\":[{\"uri\":\"file:///elsewhere/X.PLNC\",\"type\":1}]}}",
         &out);
    v = ask_workspace_symbol(s, &out, "");
    CHECK_INT(ws_entries(json_get(v, "result"), "main", "X.PLNC"), 0);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* references with a position in a file of the folder (0-based line and character). */
static json_value *ws_references(lsp_server *s, lsp_out *out, const char *name, int32_t line,
                                 int32_t character, int with_decl)
{
    char uri[1100];
    char message[1500];

    ws_uri(uri, sizeof uri, name);
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":22,\"method\":\"textDocument/references\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":%" PRId32
             ",\"character\":%" PRId32 "},\"context\":{\"includeDeclaration\":%s}}}",
             uri, line, character, with_decl ? "true" : "false");
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

static json_value *ws_rename(lsp_server *s, lsp_out *out, const char *name, int32_t line,
                             int32_t character, const char *new_name)
{
    char uri[1100];
    char message[1500];

    ws_uri(uri, sizeof uri, name);
    snprintf(message, sizeof message,
             "{\"jsonrpc\":\"2.0\",\"id\":23,\"method\":\"textDocument/rename\",\"params\":{"
             "\"textDocument\":{\"uri\":\"%s\"},\"position\":{\"line\":%" PRId32
             ",\"character\":%" PRId32 "},\"newName\":\"%s\"}}",
             uri, line, character, new_name);
    send(s, message, out);
    CHECK_INT(out->n, 1);
    return answer(out, 0);
}

/* A Location of a list, found by file and range start; 1 if it is there. */
static int has_location(const json_value *list, const char *file, int32_t line, int32_t ch)
{
    size_t i;

    for (i = 0; list != NULL && list->type == JSON_ARRAY && i < list->count; i++)
    {
        const json_value *st = json_get(json_get(list->items[i], "range"), "start");
        if (uri_is(json_str(json_get(list->items[i], "uri")), file) && num(st, "line") == line &&
            num(st, "character") == ch)
        {
            return 1;
        }
    }
    return 0;
}

/* T1501 uses "boxes", "shelves" and "newline", which T15INC1.SYMB declares. */
static void references_reach_the_included_file(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    json_value *v;
    const json_value *r;

    if (s == NULL)
    {
        return;
    }
    ws_open(s, &out, "T1501.PLNC");
    /* line 6: "  OUTPUT(1,'I4',shelves) ; OUTPUT(1,'I4',boxes) ; OUTPUT(1,'I4',shelves *
     * boxes)": boxes at 41 and 74; the declaration on line 3 of the .SYMB file */
    v = ws_references(s, &out, "T1501.PLNC", 5, 41, 1);
    CHECK_INT(error_code(v), 0);
    r = json_get(v, "result");
    CHECK_INT(r ? (int32_t)r->count : -1, 3);
    CHECK(has_location(r, "T15INC1.SYMB", 2, 10));
    CHECK(has_location(r, "T1501.PLNC", 5, 41));
    CHECK(has_location(r, "T1501.PLNC", 5, 74));
    json_free(v);
    /* without the declaration */
    v = ws_references(s, &out, "T1501.PLNC", 5, 41, 0);
    r = json_get(v, "result");
    CHECK_INT(r ? (int32_t)r->count : -1, 2);
    CHECK(!has_location(r, "T15INC1.SYMB", 2, 10));
    json_free(v);
    /* asked from the included file itself (open, analysed alone): the uses in T1501,
     * which is in the folder and includes it, are found; T1502 includes it too and has
     * no use */
    ws_open(s, &out, "T15INC1.SYMB");
    v = ws_references(s, &out, "T15INC1.SYMB", 3, 21, 1); /* "ROUTINE VOID,VOID : newline" */
    r = json_get(v, "result");
    CHECK_INT(r ? (int32_t)r->count : -1, 2);
    CHECK(has_location(r, "T15INC1.SYMB", 3, 20));
    CHECK(has_location(r, "T1501.PLNC", 6, 2));
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* IMPORT is not linked to the EXPORT of the other module (T1401: counter EXPORTs count,
 * user IMPORTs it): the references of user's count are the IMPORT and its uses. */
static void references_do_not_link_import_to_export(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    json_value *v;
    const json_value *r;

    if (s == NULL)
    {
        return;
    }
    ws_open(s, &out, "T1401.PLNC");
    /* line 27: "  OUTPUT(1,'A','count is') ; OUTPUT(1,'I4',count)" */
    v = ws_references(s, &out, "T1401.PLNC", 26, 44, 1);
    r = json_get(v, "result");
    CHECK(has_location(r, "T1401.PLNC", 19, 18)); /* the IMPORT on line 20 */
    CHECK(has_location(r, "T1401.PLNC", 26, 43));
    CHECK(!has_location(r, "T1401.PLNC", 2, 10)); /* counter's own "INTEGER : count" */
    CHECK(!has_location(r, "T1401.PLNC", 1, 7));  /* counter's EXPORT list */
    json_free(v);
    /* and rename refuses it */
    v = ws_rename(s, &out, "T1401.PLNC", 26, 44, "total");
    CHECK_INT(error_code(v), -32602);
    CHECK(strstr(json_str(json_get(json_get(v, "error"), "message")) ?
                     json_str(json_get(json_get(v, "error"), "message")) :
                     "",
                 "IMPORT") != NULL);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* rename of "boxes" from T1501 changes T1501 and T15INC1.SYMB, after checking that T1501
 * and T1502 (which includes the changed file) compile the same. */
static void rename_across_the_included_file(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    json_value *v;
    const json_value *changes;
    size_t i;
    int in_main = 0;
    int in_symb = 0;

    if (s == NULL)
    {
        return;
    }
    ws_open(s, &out, "T1501.PLNC");
    v = ws_rename(s, &out, "T1501.PLNC", 5, 41, "crates");
    CHECK_INT(error_code(v), 0);
    changes = json_get(json_get(v, "result"), "changes");
    CHECK(changes != NULL && changes->type == JSON_OBJECT && changes->count == 2);
    for (i = 0; changes != NULL && changes->type == JSON_OBJECT && i < changes->count; i++)
    {
        const json_value *e = changes->items[i];
        const char *key = changes->keys[i];
        if (uri_is(key, "T1501.PLNC") && e->type == JSON_ARRAY && e->count == 2)
        {
            check_range(json_get(e->items[0], "range"), 5, 41, 5, 46);
            check_range(json_get(e->items[1], "range"), 5, 74, 5, 79);
            CHECK_STR(json_str(json_get(e->items[1], "newText")), "crates");
            in_main = 1;
        }
        if (uri_is(key, "T15INC1.SYMB") && e->type == JSON_ARRAY && e->count == 1)
        {
            check_range(json_get(e->items[0], "range"), 2, 10, 2, 15);
            in_symb = 1;
        }
    }
    CHECK(in_main && in_symb);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* A rename that would change what a file compiles to is refused: "boxes" to "shelves",
 * a constant of the same file, gives a message about a name declared twice. */
static void rename_refused_when_a_file_would_compile_otherwise(void)
{
    lsp_out out;
    lsp_server *s = ws_started(&out);
    json_value *v;
    const char *msg;

    if (s == NULL)
    {
        return;
    }
    ws_open(s, &out, "T1501.PLNC");
    v = ws_rename(s, &out, "T1501.PLNC", 5, 41, "shelves");
    CHECK_INT(error_code(v), -32602);
    msg = json_str(json_get(json_get(v, "error"), "message"));
    CHECK(msg != NULL && strstr(msg, "would not compile the same") != NULL);
    json_free(v);
    /* T1502's error ("nosuchname" is not declared) stays as it is with "stack" renamed:
     * accepted, one file */
    ws_open(s, &out, "T1502.PLNC");
    v = ws_rename(s, &out, "T1502.PLNC", 4, 12, "store");
    CHECK_INT(error_code(v), 0);
    CHECK_INT(json_get(json_get(v, "result"), "changes")
                  ? (int32_t)json_get(json_get(v, "result"), "changes")->count
                  : -1,
              1);
    json_free(v);
    lsp_out_free(&out);
    lsp_server_free(s);
}

/* planc_file_name (planc.h): the source, an included file by its host path, NULL for the
 * text of a macro call and for a number that is not used. */
static void file_names_of_an_analysis(void)
{
    static const char text[] = "MODULE m\n"
                               "$INCLUDE T15INC1\n"
                               "$MACRO two\n2\n$ENDMACRO\n"
                               "INTEGER : a\n"
                               "PROGRAM : main\n"
                               "two =: a\n"
                               "boxes =: a\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    char dir[1100];
    tool_files tf;
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_token *t;
    size_t n = 0;
    size_t i;
    int seen_include = 0;
    int seen_macro = 0;

    snprintf(dir, sizeof dir, "%s/tools/data/ws", TOOLS_TEST_DATA_DIR);
    tool_files_init(&tf);
    tool_files_add_dir(&tf, dir);
    memset(&opt, 0, sizeof opt);
    opt.include = tool_include;
    opt.include_user = &tf;
    src = planc_source_from_buffer("MAIN.PLNC", text, sizeof text - 1);
    res = planc_analyse(src, &opt);
    CHECK_STR(planc_file_name(res, 0), "MAIN.PLNC");
    CHECK(planc_file_name(res, 999) == NULL);
    t = planc_tokens(res, &n);
    for (i = 0; i < n; i++)
    {
        if (t[i].file == 0)
        {
            continue;
        }
        if (t[i].kind == PLANC_TOK_IDENT && strcmp(t[i].text, "BOXES") == 0)
        {
            const char *f = planc_file_name(res, t[i].file);
            CHECK(f != NULL && strlen(f) > 12 && strcmp(f + strlen(f) - 12, "T15INC1.SYMB") == 0);
            seen_include = 1;
        }
        else if (t[i].kind != PLANC_TOK_IDENT && t[i].ivalue == 2 &&
                 planc_file_name(res, t[i].file) == NULL)
        {
            seen_macro = 1; /* the "2" of macro two */
        }
    }
    CHECK(seen_include);
    CHECK(seen_macro);
    planc_free(res);
    planc_source_free(src);
    tool_files_free(&tf);
}

const ttest_case lsp_cases[] = {
    {"lsp.quick_fix_assign_operator", quick_fix_assign_operator},
    {"lsp.quick_fix_not_equal_and_less_or_equal", quick_fix_not_equal_and_less_or_equal},
    {"lsp.quick_fix_declares_an_integer", quick_fix_declares_an_integer},
    {"lsp.quick_fix_keeps_crlf", quick_fix_keeps_crlf},
    {"lsp.no_quick_fix_where_it_would_be_a_guess", no_quick_fix_where_it_would_be_a_guess},
    {"lsp.no_quick_fix_for_a_changed_text", no_quick_fix_for_a_changed_text},
    {"lsp.hover_on_a_diagnostic_gives_the_long_help", hover_on_a_diagnostic_gives_the_long_help},
    {"lsp.modern_messages_by_default", modern_messages_by_default},
    {"lsp.diagnostics_take_code_and_text_from_the_table",
     diagnostics_take_code_and_text_from_the_table},
    {"lsp.import_differs_from_export_reaches_the_editor",
     import_differs_from_export_reaches_the_editor},
    {"lsp.target_from_initialize", target_from_initialize},
    {"lsp.reports_past_four_chained_illegal_characters",
     reports_past_four_chained_illegal_characters},
    {"lsp.initialize_says_what_the_server_can_do", initialize_says_what_the_server_can_do},
    {"lsp.shutdown_then_exit", shutdown_then_exit},
    {"lsp.exit_without_shutdown_is_status_1", exit_without_shutdown_is_status_1},
    {"lsp.open_with_error_then_change_that_fixes_it", open_with_error_then_change_that_fixes_it},
    {"lsp.ranges_severities_and_two_documents", ranges_severities_and_two_documents},
    {"lsp.document_messages_that_cannot_be_used", document_messages_that_cannot_be_used},
    {"lsp.include_files_are_found", include_files_are_found},
    {"lsp.semantic_tokens_of_a_small_file", semantic_tokens_of_a_small_file},
    {"lsp.semantic_tokens_with_cr_lf", semantic_tokens_with_cr_lf},
    {"lsp.malformed_json_gets_an_error_and_the_server_goes_on",
     malformed_json_gets_an_error_and_the_server_goes_on},
    {"lsp.unknown_methods", unknown_methods},
    {"lsp.hover_shows_the_declaration", hover_shows_the_declaration},
    {"lsp.definition_goes_to_the_name", definition_goes_to_the_name},
    {"lsp.definition_in_an_included_file", definition_in_an_included_file},
    {"lsp.references_find_every_use", references_find_every_use},
    {"lsp.rename_writes_every_use", rename_writes_every_use},
    {"lsp.workspace_symbol_lists_every_file", workspace_symbol_lists_every_file},
    {"lsp.workspace_symbol_follows_file_events", workspace_symbol_follows_file_events},
    {"lsp.references_reach_the_included_file", references_reach_the_included_file},
    {"lsp.references_do_not_link_import_to_export", references_do_not_link_import_to_export},
    {"lsp.rename_across_the_included_file", rename_across_the_included_file},
    {"lsp.rename_refused_when_a_file_would_compile_otherwise",
     rename_refused_when_a_file_would_compile_otherwise},
    {"lsp.file_names_of_an_analysis", file_names_of_an_analysis},
    {"lsp.outline_is_a_tree", outline_is_a_tree},
    {"lsp.outline_of_a_broken_source", outline_of_a_broken_source},
    {"lsp.symbol_requests_that_cannot_be_used", symbol_requests_that_cannot_be_used},
    {"lsp.survives_random_messages", survives_random_messages},
    {"lsp.bad_frame_answer", bad_frame_answer},
    {"lsp.formatting_indents_by_blocks", formatting_indents_by_blocks},
    {"lsp.formatting_leaves_a_broken_source", formatting_leaves_a_broken_source},
    {"lsp.formatting_keeps_the_meaning_of_every_tutorial_program",
     formatting_keeps_the_meaning_of_every_tutorial_program},
    {"lsp.completion_behind_a_record_and_dot", completion_behind_a_record_and_dot},
    {"lsp.completion_inside_using", completion_inside_using},
    {NULL, NULL}};
