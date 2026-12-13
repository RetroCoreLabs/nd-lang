/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* test_lsp.c - unit tests of the NPL language server (src/npl/lsp). They call npl_lsp_handle with strings and start no
 * process; what comes back is read with the JSON reader (src/planc/lsp/json.h). The diagnostics must be the records of the
 * compiler (docs/npl/diagnostics.md), so the expected codes and positions are those of the probe Y237. */
#include "json.h"
#include "npl_lsp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fail, g_checks;

#define CHECK(cond, ...)                                                                           \
    do                                                                                             \
    {                                                                                              \
        g_checks++;                                                                                \
        if (!(cond))                                                                               \
        {                                                                                          \
            g_fail++;                                                                              \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                            \
            printf(__VA_ARGS__);                                                                   \
            printf("\n");                                                                          \
        }                                                                                          \
    } while (0)

/* Sends one message and returns the list of answers. */
static void send(npl_lsp *s, const char *msg, npl_lsp_out *out)
{
    npl_lsp_out_init(out);
    npl_lsp_handle(s, msg, strlen(msg), out);
}

static json_value *answer(const npl_lsp_out *o, size_t i)
{
    return i < o->n ? json_parse(o->v[i], strlen(o->v[i]), NULL, NULL) : NULL;
}

static void initialize(npl_lsp *s)
{
    npl_lsp_out o;
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}", &o);
    npl_lsp_out_free(&o);
}

/* A didOpen message for the text, built with the JSON writer so that the text needs no escaping by hand. */
static char *open_message(const char *uri, const char *text, long version, const char *method)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"");
    sbuf_adds(&b, method);
    sbuf_adds(&b, "\",\"params\":{\"textDocument\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_addf(&b, ",\"version\":%ld", version);
    if (!strcmp(method, "textDocument/didOpen"))
    {
        sbuf_adds(&b, ",\"languageId\":\"npl\",\"text\":");
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}}}");
    }
    else
    {
        sbuf_adds(&b, "},\"contentChanges\":[{\"text\":");
        json_write_cstring(&b, text);
        sbuf_adds(&b, "}]}}");
    }
    return sbuf_take(&b, NULL);
}

static const char BAD[] =
    "SUBR S\nIF A=1 THEN\nDO\nFI\nOD\nFI\nRBUS\n"; /* the probe Y237: three nesting errors */
static const char GOOD[] = "SUBR S\nIF A=1 THEN\nA:=B\nFI\nRBUS\n";

static void test_handshake(void)
{
    npl_lsp *s = npl_lsp_new();
    npl_lsp_out o;
    json_value *a;
    int status = -1;

    send(s, "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"textDocument/hover\",\"params\":{}}", &o);
    a = answer(&o, 0);
    CHECK(a && json_get(a, "error") &&
              json_integer(json_get(json_get(a, "error"), "code"), &(long){0}),
          "a request before initialize must be an error");
    json_free(a);
    npl_lsp_out_free(&o);

    send(s, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}", &o);
    a = answer(&o, 0);
    CHECK(o.n == 1 && a != NULL, "initialize gives one answer");
    if (a)
    {
        const json_value *caps = json_get(json_get(a, "result"), "capabilities");
        long change = 0;
        CHECK(caps != NULL, "initialize has no capabilities");
        CHECK(json_integer(json_get(json_get(caps, "textDocumentSync"), "change"), &change) &&
                  change == 1,
              "sync must be whole-document (1)");
        CHECK(
            !strcmp(json_str(json_get(json_get(json_get(a, "result"), "serverInfo"), "name"))
                        ? json_str(json_get(json_get(json_get(a, "result"), "serverInfo"), "name"))
                        : "",
                    "npl"),
            "server name");
    }
    json_free(a);
    npl_lsp_out_free(&o);

    send(s, "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"no/suchMethod\",\"params\":{}}", &o);
    a = answer(&o, 0);
    {
        long code = 0;
        CHECK(a && json_integer(json_get(json_get(a, "error"), "code"), &code) && code == -32601,
              "an unknown request must be MethodNotFound, got %ld", code);
    }
    json_free(a);
    npl_lsp_out_free(&o);

    send(s, "this is not json", &o);
    a = answer(&o, 0);
    {
        long code = 0;
        CHECK(a && json_integer(json_get(json_get(a, "error"), "code"), &code) && code == -32700,
              "bad JSON must be a parse error, got %ld", code);
    }
    json_free(a);
    npl_lsp_out_free(&o);

    CHECK(!npl_lsp_wants_exit(s, &status), "exit before it was sent");
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"shutdown\"}", &o);
    npl_lsp_out_free(&o);
    send(s, "{\"jsonrpc\":\"2.0\",\"method\":\"exit\"}", &o);
    npl_lsp_out_free(&o);
    CHECK(npl_lsp_wants_exit(s, &status) && status == 0,
          "exit after shutdown must be status 0, got %d", status);
    npl_lsp_free(s);
}

static void test_diagnostics(void)
{
    npl_lsp *s = npl_lsp_new();
    npl_lsp_out o;
    json_value *a;
    char *msg;

    initialize(s);

    /* open a text with three nesting errors */
    msg = open_message("file:///t/a.npl", BAD, 1, "textDocument/didOpen");
    send(s, msg, &o);
    free(msg);
    CHECK(o.n == 1, "didOpen must give one message, got %zu", o.n);
    a = answer(&o, 0);
    if (a)
    {
        const json_value *p = json_get(a, "params"), *list = json_get(p, "diagnostics");
        long ver = 0, sev = 0, line = -1, ch = -1;
        CHECK(!strcmp(json_str(json_get(a, "method")) ? json_str(json_get(a, "method")) : "",
                      "textDocument/publishDiagnostics"),
              "method");
        CHECK(!strcmp(json_str(json_get(p, "uri")) ? json_str(json_get(p, "uri")) : "",
                      "file:///t/a.npl"),
              "uri");
        CHECK(json_integer(json_get(p, "version"), &ver) && ver == 1, "version");
        CHECK(list && list->type == JSON_ARRAY && list->count == 3,
              "three diagnostics expected, got %zu", list ? list->count : 0);
        if (list && list->count == 3)
        {
            const json_value *d0 = list->items[0], *st = json_get(json_get(d0, "range"), "start");
            CHECK(!strcmp(json_str(json_get(d0, "code")) ? json_str(json_get(d0, "code")) : "",
                          "NPL011"),
                  "first code");
            CHECK(json_integer(json_get(d0, "severity"), &sev) && sev == 1, "severity error");
            CHECK(json_integer(json_get(st, "line"), &line) && line == 3 &&
                      json_integer(json_get(st, "character"), &ch) && ch == 0,
                  "first range starts at %ld:%ld, expected 3:0", line, ch);
            CHECK(!strcmp(json_str(json_get(d0, "source")) ? json_str(json_get(d0, "source")) : "",
                          "npl"),
                  "source");
            CHECK(strstr(json_str(json_get(d0, "message")) ? json_str(json_get(d0, "message")) : "",
                         "NPL-1896D: ERROR IN ELSE/FI") != NULL,
                  "the message must carry the real compiler's text");
            CHECK(!strcmp(json_str(json_get(list->items[1], "code"))
                              ? json_str(json_get(list->items[1], "code"))
                              : "",
                          "NPL018"),
                  "second code");
            CHECK(!strcmp(json_str(json_get(list->items[2], "code"))
                              ? json_str(json_get(list->items[2], "code"))
                              : "",
                          "NPL010"),
                  "third code");
        }
    }
    json_free(a);
    npl_lsp_out_free(&o);

    /* the text is mended: the list is empty, with the new version */
    msg = open_message("file:///t/a.npl", GOOD, 2, "textDocument/didChange");
    send(s, msg, &o);
    free(msg);
    a = answer(&o, 0);
    if (a)
    {
        const json_value *list = json_get(json_get(a, "params"), "diagnostics");
        long ver = 0;
        CHECK(list && list->type == JSON_ARRAY && list->count == 0,
              "a good text must have no diagnostics, got %zu", list ? list->count : 0);
        CHECK(json_integer(json_get(json_get(a, "params"), "version"), &ver) && ver == 2,
              "new version");
    }
    else
    {
        CHECK(0, "didChange gave no message");
    }
    json_free(a);
    npl_lsp_out_free(&o);

    /* a change with a range is refused and says so; nothing is published */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/"
         "didChange\",\"params\":{\"textDocument\":{\"uri\":\"file:///t/a.npl\",\"version\":3},"
         "\"contentChanges\":[{\"range\":{\"start\":{\"line\":0,\"character\":0},\"end\":{\"line\":"
         "0,\"character\":1}},\"text\":\"x\"}]}}",
         &o);
    a = answer(&o, 0);
    CHECK(o.n == 1 && a &&
              !strcmp(json_str(json_get(a, "method")) ? json_str(json_get(a, "method")) : "",
                      "window/logMessage"),
          "a change with a range must give a log message");
    json_free(a);
    npl_lsp_out_free(&o);

    /* a change for a document that is not open is refused too */
    msg = open_message("file:///t/other.npl", GOOD, 1, "textDocument/didChange");
    send(s, msg, &o);
    free(msg);
    a = answer(&o, 0);
    CHECK(o.n == 1 && a &&
              !strcmp(json_str(json_get(a, "method")) ? json_str(json_get(a, "method")) : "",
                      "window/logMessage"),
          "a change of a closed document must give a log message");
    json_free(a);
    npl_lsp_out_free(&o);

    /* close: the list is taken off the editor */
    send(s,
         "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/"
         "didClose\",\"params\":{\"textDocument\":{\"uri\":\"file:///t/a.npl\"}}}",
         &o);
    a = answer(&o, 0);
    CHECK(o.n == 1 && a && json_get(json_get(a, "params"), "diagnostics") &&
              json_get(json_get(a, "params"), "diagnostics")->count == 0,
          "didClose must clear the list");
    json_free(a);
    npl_lsp_out_free(&o);

    npl_lsp_free(s);
}

/* A range that ends "at the end of the line" (end_col 0 in the record) is sent with the length of that line: an inline MAC
 * line in the middle of a statement list is such a record in a text of the compiler's own test (a line longer than 127
 * characters gives the message TOO LONG INPUT LINE with a range to the end of the line). */
static void test_range_to_end_of_line(void)
{
    npl_lsp *s = npl_lsp_new();
    npl_lsp_out o;
    json_value *a;
    char text[400], *msg;
    long linelen;
    size_t n = 0;

    initialize(s);
    n += (size_t)snprintf(text + n, sizeof text - n, "SUBR S\n");
    n += (size_t)snprintf(text + n, sizeof text - n, "A:=");
    while (n < 150)
    {
        text[n++] = '1';
    }
    linelen =
        (long)n - 7; /* the line "A:=111...": 7 is the length of the first line with its break */
    text[n++] = '\n';
    n += (size_t)snprintf(text + n, sizeof text - n, "RBUS\n");
    text[n] = 0;
    msg = open_message("file:///t/long.npl", text, 1, "textDocument/didOpen");
    send(s, msg, &o);
    free(msg);
    a = answer(&o, 0);
    if (a)
    {
        const json_value *list = json_get(json_get(a, "params"), "diagnostics");
        int found = 0;
        for (size_t i = 0; list && i < list->count; i++)
        {
            const char *code = json_str(json_get(list->items[i], "code"));
            if (code && !strcmp(code, "NPL022"))
            {
                long sev = 0, el = -1, ec = -1;
                const json_value *end = json_get(json_get(list->items[i], "range"), "end");
                found = 1;
                CHECK(json_integer(json_get(list->items[i], "severity"), &sev) && sev == 2,
                      "the long line is a warning");
                CHECK(json_integer(json_get(end, "line"), &el) && el == 1, "end line %ld", el);
                CHECK(json_integer(json_get(end, "character"), &ec) && ec == linelen,
                      "the range must end at the end of the line (%ld), got %ld", linelen, ec);
            }
        }
        CHECK(found, "no NPL022 for a line of more than 127 characters");
    }
    else
    {
        CHECK(0, "no answer for the long line");
    }
    json_free(a);
    npl_lsp_out_free(&o);
    npl_lsp_free(s);
}

/* ---- outline, definition, hover, completion --------------------------------------------------------------------- */

static const char FEATURES[] = "SYMBOL FIVE=5\n"
                               "INTEGER GVARIABLE\n"
                               "SUBR SQ\n"
                               "INTEGER LOCV\n"
                               "SQ: A:=LOCV\n"
                               "L1: A:=FIVE\n"
                               " GO L1\n"
                               "RBUS\n";

/* A request with a position in the document `uri`. */
static void position_request(npl_lsp *s, const char *method, const char *uri, long line,
                             long character, npl_lsp_out *o)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_addf(
        &b,
        "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"%s\",\"params\":{\"textDocument\":{\"uri\":",
        method);
    json_write_cstring(&b, uri);
    sbuf_addf(&b, "},\"position\":{\"line\":%ld,\"character\":%ld}}}", line, character);
    send(s, b.data, o);
    sbuf_free(&b);
}

static const json_value *find_named(const json_value *list, const char *name)
{
    for (size_t i = 0; list && i < list->count; i++)
    {
        const char *n = json_str(json_get(list->items[i], "name"));
        if (n && !strcmp(n, name))
        {
            return list->items[i];
        }
    }
    return NULL;
}

/* Is there an item with this label in the list of a completion answer? */
static int has_label(const json_value *items, const char *label)
{
    for (size_t i = 0; items && i < items->count; i++)
    {
        const char *l = json_str(json_get(items->items[i], "label"));
        if (l && !strcmp(l, label))
        {
            return 1;
        }
    }
    return 0;
}

static void test_features(void)
{
    npl_lsp *s = npl_lsp_new();
    npl_lsp_out o;
    json_value *a;
    char *msg;
    long n = 0;
    const char *uri = "file:///t/f.npl";

    /* the server offers what it answers */
    send(s, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}", &o);
    a = answer(&o, 0);
    {
        const json_value *caps = json_get(json_get(a, "result"), "capabilities");
        CHECK(json_get(caps, "documentSymbolProvider") && json_get(caps, "definitionProvider") &&
                  json_get(caps, "hoverProvider") && json_get(caps, "completionProvider"),
              "the four capabilities must be offered");
    }
    json_free(a);
    npl_lsp_out_free(&o);
    msg = open_message(uri, FEATURES, 1, "textDocument/didOpen");
    send(s, msg, &o);
    free(msg);
    npl_lsp_out_free(&o);

    /* outline: the SUBR with its names inside, the global names after it */
    position_request(s, "textDocument/documentSymbol", uri, 0, 0, &o);
    a = answer(&o, 0);
    {
        const json_value *list = json_get(a, "result"), *sq = find_named(list, "SQ"),
                         *kids = json_get(sq, "children");
        CHECK(list && list->type == JSON_ARRAY, "documentSymbol must give a list");
        CHECK(sq != NULL && json_integer(json_get(sq, "kind"), &n) && n == 12, "SQ is a function");
        CHECK(find_named(kids, "LOCV") != NULL, "LOCV must be inside SQ");
        CHECK(find_named(kids, "L1") != NULL, "L1 must be inside SQ");
        CHECK(find_named(list, "FIVE") != NULL && find_named(list, "GVARI") != NULL,
              "the global names (FIVE, and GVARI for GVARIABLE) must follow");
        CHECK(find_named(list, "LOCV") == NULL, "LOCV is not a global name");
        if (sq)
        {
            const json_value *r = json_get(sq, "range");
            long l0 = -1, l1 = -1;
            CHECK(json_integer(json_get(json_get(r, "start"), "line"), &l0) && l0 == 2 &&
                      json_integer(json_get(json_get(r, "end"), "line"), &l1) && l1 == 7,
                  "SQ runs from line 2 to line 7, got %ld..%ld", l0, l1);
        }
    }
    json_free(a);
    npl_lsp_out_free(&o);

    /* definition: LOCV in the line SQ: A:=LOCV goes to its INTEGER line; L1 in GO L1 goes to the label; a long name is cut to five */
    position_request(s, "textDocument/definition", uri, 4, 8, &o);
    a = answer(&o, 0);
    {
        const json_value *r = json_get(json_get(a, "result"), "range");
        long l = -1, c = -1;
        CHECK(json_integer(json_get(json_get(r, "start"), "line"), &l) && l == 3 &&
                  json_integer(json_get(json_get(r, "start"), "character"), &c) && c == 8,
              "LOCV is defined at 3:8, got %ld:%ld", l, c);
    }
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/definition", uri, 6, 5, &o);
    a = answer(&o, 0);
    {
        const json_value *r = json_get(json_get(a, "result"), "range");
        long l = -1, c = -1;
        CHECK(json_integer(json_get(json_get(r, "start"), "line"), &l) && l == 5 &&
                  json_integer(json_get(json_get(r, "start"), "character"), &c) && c == 0,
              "L1 is defined at 5:0, got %ld:%ld", l, c);
    }
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/definition", uri, 1, 12,
                     &o); /* GVARIABLE: the name the compiler keeps is GVARI */
    a = answer(&o, 0);
    CHECK(a && json_get(a, "result") && json_get(a, "result")->type == JSON_OBJECT,
          "a long name must find its definition by its first five characters");
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/definition", uri, 3, 0,
                     &o); /* the word INTEGER is no name of the program */
    a = answer(&o, 0);
    CHECK(a && json_get(a, "result") && json_get(a, "result")->type == JSON_NULL,
          "a word of NPL has no definition");
    json_free(a);
    npl_lsp_out_free(&o);

    /* hover: the kind and the declaration line */
    position_request(s, "textDocument/hover", uri, 4, 9, &o);
    a = answer(&o, 0);
    {
        const char *v = json_str(json_get(json_get(json_get(a, "result"), "contents"), "value"));
        CHECK(v && strstr(v, "INTEGER LOCV"),
              "hover over LOCV must show the kind and its line, got %s", v ? v : "(none)");
    }
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/hover", uri, 5, 10, &o);
    a = answer(&o, 0);
    {
        const char *v = json_str(json_get(json_get(json_get(a, "result"), "contents"), "value"));
        CHECK(v && strstr(v, "SYMBOL") && strstr(v, "= 5"),
              "hover over FIVE must show the constant, got %s", v ? v : "(none)");
    }
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/hover", uri, 3, 2, &o);
    a = answer(&o, 0);
    {
        const char *v = json_str(json_get(json_get(json_get(a, "result"), "contents"), "value"));
        CHECK(v && strstr(v, "NPL word"), "hover over INTEGER must name it a word of NPL, got %s",
              v ? v : "(none)");
    }
    json_free(a);
    npl_lsp_out_free(&o);

    /* completion: words, registers and the names visible in the SUBR (LOCV is not visible outside it) */
    position_request(s, "textDocument/completion", uri, 5, 0, &o);
    a = answer(&o, 0);
    {
        const json_value *items = json_get(json_get(a, "result"), "items");
        CHECK(has_label(items, "INTEGER") && has_label(items, "A") && has_label(items, "LOCV") &&
                  has_label(items, "FIVE") && has_label(items, "L1"),
              "completion inside SQ must hold INTEGER, A, LOCV, FIVE and L1");
    }
    json_free(a);
    npl_lsp_out_free(&o);
    position_request(s, "textDocument/completion", uri, 0, 0, &o);
    a = answer(&o, 0);
    {
        const json_value *items = json_get(json_get(a, "result"), "items");
        CHECK(!has_label(items, "LOCV") && has_label(items, "FIVE"),
              "outside the SUBR LOCV is not offered and FIVE is");
    }
    json_free(a);
    npl_lsp_out_free(&o);

    /* a document that is not open: null, not a crash */
    position_request(s, "textDocument/hover", "file:///t/none.npl", 0, 0, &o);
    a = answer(&o, 0);
    CHECK(a && json_get(a, "result") && json_get(a, "result")->type == JSON_NULL,
          "hover of an unknown document is null");
    json_free(a);
    npl_lsp_out_free(&o);
    npl_lsp_free(s);
}

/* Every outline entry has a name. A SUBR with no name the compiler takes ("SUBR" alone, the moment it is typed; a register, a word
 * of the language, a number or a string after it) gave an entry with an empty name, and VS Code refused the whole outline with
 * "name must not be falsy" (2026-11-02). The texts are the shapes measured with the server that day. */
static void test_outline_names_never_empty(void)
{
    static const char *texts[] = {"SUBR\nRBUS\n",   "SUBR \n",      "SUBR A\nRBUS\n", "SUBR IF\nRBUS\n",
                                  "SUBR 5\nRBUS\n", "SUBR \"SQ\"\nRBUS\n"};
    for (size_t t = 0; t < sizeof texts / sizeof texts[0]; t++)
    {
        npl_lsp *s = npl_lsp_new();
        npl_lsp_out o;
        json_value *a;
        char *msg;
        char uri[32];
        snprintf(uri, sizeof uri, "file:///t/n%u.npl", (unsigned)t);
        initialize(s); /* the server answers nothing before initialize */
        msg = open_message(uri, texts[t], 1, "textDocument/didOpen");
        send(s, msg, &o);
        free(msg);
        npl_lsp_out_free(&o);
        position_request(s, "textDocument/documentSymbol", uri, 0, 0, &o);
        a = answer(&o, 0);
        {
            const json_value *list = json_get(a, "result");
            const json_value *first = list && list->type == JSON_ARRAY && list->count > 0 ? list->items[0] : NULL;
            const json_value *name = json_get(first, "name");
            CHECK(first != NULL, "text %u: the outline holds the SUBR", (unsigned)t);
            CHECK(name != NULL && name->type == JSON_STRING && strcmp(name->string, "SUBR (no name), line 1") == 0,
                  "text %u: the SUBR with no name is named \"SUBR (no name), line 1\"", (unsigned)t);
        }
        json_free(a);
        npl_lsp_out_free(&o);
        npl_lsp_free(s);
    }
}

int main(void)
{
    test_handshake();
    test_diagnostics();
    test_range_to_end_of_line();
    test_features();
    test_outline_names_never_empty();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
