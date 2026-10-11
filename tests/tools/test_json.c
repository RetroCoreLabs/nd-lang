/*
 * test_json.c - the JSON reader and writer and the text buffer (src/lsp/json.c).
 */
#include "ttest.h"
#include "json.h"

#include <stdlib.h>

/* Reads a C string as JSON. */
static json_value *parse(const char *text)
{
    return json_parse(text, strlen(text), NULL, NULL);
}

/* 1 if the text is refused. */
static int refused(const char *text)
{
    const char *why = NULL;
    json_value *v = json_parse(text, strlen(text), &why, NULL);
    int         bad = v == NULL && why != NULL;
    json_free(v);
    return bad;
}

static void buffer_grows(void)
{
    sbuf   b;
    int    i;
    size_t len = 0;
    char  *taken;

    sbuf_init(&b);
    CHECK_STR(b.data, "");                  /* a C string from the start */
    CHECK_INT(b.len, 0);
    for (i = 0; i < 1000; i++)
        sbuf_addf(&b, "%d,", i);
    sbuf_adds(&b, "end");
    sbuf_addc(&b, '!');
    CHECK_INT(b.failed, 0);
    CHECK_INT(b.len, 10 * 2 + 90 * 3 + 900 * 4 + 4);
    CHECK(strncmp(b.data, "0,1,2,3,", 8) == 0);
    CHECK_STR(b.data + b.len - 8, "999,end!");
    taken = sbuf_take(&b, &len);
    CHECK_INT(len, 10 * 2 + 90 * 3 + 900 * 4 + 4);
    CHECK_INT(b.len, 0);                    /* empty again, and usable */
    CHECK_STR(b.data, "");
    free(taken);
    taken = sbuf_take(&b, &len);            /* taking an empty buffer gives "" */
    CHECK_STR(taken, "");
    free(taken);
    sbuf_free(&b);
}

static void writes_escapes(void)
{
    sbuf b;
    /* quote, backslash, the five short escapes, a control character with no short
     * escape (01), DEL, and a NUL in the middle */
    static const char text[] = "a\"b\\c\n\r\t\b\f\001\177\0z";

    sbuf_init(&b);
    json_write_string(&b, text, sizeof text - 1);
    CHECK_STR(b.data, "\"a\\\"b\\\\c\\n\\r\\t\\b\\f\\u0001\\u007F\\u0000z\"");
    sbuf_free(&b);

    /* Bytes from 80 hex up (here "e acute" in UTF-8) are copied as they are. */
    sbuf_init(&b);
    json_write_cstring(&b, "caf\303\251");
    CHECK_STR(b.data, "\"caf\303\251\"");
    sbuf_free(&b);

    sbuf_init(&b);
    json_write_cstring(&b, "");
    CHECK_STR(b.data, "\"\"");
    sbuf_free(&b);
}

static void reads_plain_values(void)
{
    json_value *v;
    long        n = 0;

    v = parse(" null ");
    CHECK(v != NULL && v->type == JSON_NULL);
    json_free(v);
    v = parse("true");
    CHECK(v != NULL && v->type == JSON_BOOL && v->boolean == 1);
    json_free(v);
    v = parse("false");
    CHECK(v != NULL && v->type == JSON_BOOL && v->boolean == 0);
    json_free(v);

    v = parse("-12");
    CHECK(v != NULL && v->type == JSON_NUMBER);
    if (v != NULL) {
        CHECK(json_integer(v, &n));
        CHECK_INT(n, -12);
        CHECK_STR(v->string, "-12");        /* kept as written, for sending an id back */
    }
    json_free(v);

    v = parse("1.50e+2");
    CHECK(v != NULL && v->type == JSON_NUMBER);
    if (v != NULL) {
        CHECK(v->number == 150.0);
        CHECK_STR(v->string, "1.50e+2");
        CHECK(json_integer(v, &n));
        CHECK_INT(n, 150);
    }
    json_free(v);

    v = parse("0.5");
    CHECK(v != NULL && !json_integer(v, &n));       /* has a fraction */
    json_free(v);
    v = parse("1e30");
    CHECK(v != NULL && !json_integer(v, &n));       /* does not fit */
    json_free(v);

    v = parse("\"plain\"");
    CHECK_STR(json_str(v), "plain");
    json_free(v);
}

static void reads_string_escapes(void)
{
    json_value *v;

    v = parse("\"q\\\" b\\\\ s\\/ \\b\\f\\n\\r\\t.\"");
    CHECK_STR(json_str(v), "q\" b\\ s/ \b\f\n\r\t.");
    json_free(v);

    /* \u0041 is A; \u00e9 and \u00E9 are two bytes; \u20AC (the euro sign) is three. */
    v = parse("\"\\u0041\\u00e9\\u00E9\\u20AC\"");
    CHECK_STR(json_str(v), "A\303\251\303\251\342\202\254");
    json_free(v);

    /* A pair of surrogates is ONE character: U+1F600 is F0 9F 98 80. */
    v = parse("\"\\uD83D\\uDE00\"");
    CHECK_STR(json_str(v), "\360\237\230\200");
    json_free(v);

    /* A surrogate alone becomes U+FFFD (EF BF BD) and what follows is kept. */
    v = parse("\"\\uD83Dx\"");
    CHECK_STR(json_str(v), "\357\277\275x");
    json_free(v);
    v = parse("\"\\uDE00x\"");
    CHECK_STR(json_str(v), "\357\277\275x");
    json_free(v);
    v = parse("\"\\uD83D\\u0041\"");        /* high surrogate, then an ordinary escape */
    CHECK_STR(json_str(v), "\357\277\275A");
    json_free(v);

    /* \u0000 is kept: the length says so. */
    v = parse("\"a\\u0000b\"");
    CHECK(v != NULL && v->type == JSON_STRING);
    if (v != NULL) {
        CHECK_INT(v->string_len, 3);
        CHECK(memcmp(v->string, "a\0b", 4) == 0);
    }
    json_free(v);

    /* Bytes from 80 hex up pass through. */
    v = parse("\"caf\303\251\"");
    CHECK_STR(json_str(v), "caf\303\251");
    json_free(v);
}

static void reads_arrays_and_objects(void)
{
    json_value       *v;
    const json_value *x;
    long              n = 0;

    v = parse("{ \"a\" : [1, 2 , {\"b\":null}], \"c\":{}, \"d\":[], \"a\":\"second\" }");
    CHECK(v != NULL && v->type == JSON_OBJECT);
    if (v != NULL) {
        CHECK_INT(v->count, 4);
        x = json_get(v, "a");               /* the first of two keys "a" */
        CHECK(x != NULL && x->type == JSON_ARRAY && x->count == 3);
        if (x != NULL && x->type == JSON_ARRAY && x->count == 3) {
            CHECK(json_integer(x->items[1], &n) && n == 2);
            CHECK(json_get(x->items[2], "b") != NULL);
            CHECK(json_get(x->items[2], "b")->type == JSON_NULL);
        }
        x = json_get(v, "c");
        CHECK(x != NULL && x->type == JSON_OBJECT && x->count == 0);
        x = json_get(v, "d");
        CHECK(x != NULL && x->type == JSON_ARRAY && x->count == 0);
        CHECK(json_get(v, "nokey") == NULL);
        /* Asking a value that is not an object, or NULL, gives NULL and no crash. */
        CHECK(json_get(json_get(v, "d"), "x") == NULL);
        CHECK(json_get(NULL, "x") == NULL);
        CHECK(json_str(json_get(v, "c")) == NULL);
        CHECK(json_str(NULL) == NULL);
    }
    json_free(v);
}

static void refuses_what_is_not_json(void)
{
    const char *why = NULL;
    size_t      at = 0;

    CHECK(refused(""));
    CHECK(refused("   "));
    CHECK(refused("{"));
    CHECK(refused("[1,"));
    CHECK(refused("[1,]"));
    CHECK(refused("[1 2]"));
    CHECK(refused("{\"a\"}"));
    CHECK(refused("{\"a\":}"));
    CHECK(refused("{\"a\":1,}"));
    CHECK(refused("{a:1}"));
    CHECK(refused("\"open"));
    CHECK(refused("\"bad \\x escape\""));
    CHECK(refused("\"\\u12\""));
    CHECK(refused("\"\\u12G4\""));
    CHECK(refused("\"\\uD83D\\uZZZZ\""));
    CHECK(refused("\"line\nbreak\""));      /* a raw control character */
    CHECK(refused("01"));
    CHECK(refused("-"));
    CHECK(refused("1."));
    CHECK(refused("1e"));
    CHECK(refused("+1"));
    CHECK(refused(".5"));
    CHECK(refused("tru"));
    CHECK(refused("nulll"));
    CHECK(refused("1 2"));                  /* text after the value */
    CHECK(refused("{} x"));
    CHECK(refused("'single'"));

    /* The place and the reason are given. */
    CHECK(json_parse("[1, x]", 6, &why, &at) == NULL);
    CHECK_INT(at, 4);
    CHECK_STR(why, "this is not the start of a value");
}

static void refuses_deep_nesting_without_crashing(void)
{
    enum { DEEP = 100000 };
    char       *text = (char *)malloc(DEEP + 1);
    json_value *v;
    char        ok[2 * 50 + 1];
    int         i;

    CHECK(text != NULL);
    if (text == NULL)
        return;
    memset(text, '[', DEEP);
    text[DEEP] = 0;
    v = json_parse(text, DEEP, NULL, NULL);
    CHECK(v == NULL);
    json_free(v);
    free(text);

    /* Fifty deep is fine. */
    for (i = 0; i < 50; i++) {
        ok[i]      = '[';
        ok[99 - i] = ']';
    }
    ok[100] = 0;
    v = parse(ok);
    CHECK(v != NULL);
    json_free(v);
}

/* What the writer writes, the reader reads back: every byte value in one string. */
static void write_then_read(void)
{
    char        all[256];
    sbuf        b;
    json_value *v;
    int         i;

    for (i = 0; i < 256; i++)
        all[i] = (char)i;
    sbuf_init(&b);
    json_write_string(&b, all, sizeof all);
    v = json_parse(b.data, b.len, NULL, NULL);
    CHECK(v != NULL && v->type == JSON_STRING);
    if (v != NULL && v->type == JSON_STRING) {
        CHECK_INT(v->string_len, 256);
        CHECK(v->string_len == 256 && memcmp(v->string, all, 256) == 0);
    }
    json_free(v);
    sbuf_free(&b);
}

/* Random bytes: the reader must come back, with a value or without. */
static void survives_random_bytes(void)
{
    static const char alphabet[] = "{}[]\",:\\ux0159eE+-. \ntfalsrn\001\377";
    unsigned long     seed = 12345;
    int               round;

    for (round = 0; round < 20000; round++) {
        char        text[64];
        size_t      n, i;
        json_value *v;

        seed = seed * 1103515245UL + 12345UL;
        n = (size_t)((seed >> 16) % sizeof text);
        for (i = 0; i < n; i++) {
            seed = seed * 1103515245UL + 12345UL;
            text[i] = alphabet[(seed >> 16) % (sizeof alphabet - 1)];
        }
        v = json_parse(text, n, NULL, NULL);
        json_free(v);
    }
    CHECK(1);
}

const ttest_case json_cases[] = {
    { "json.buffer_grows", buffer_grows },
    { "json.writes_escapes", writes_escapes },
    { "json.reads_plain_values", reads_plain_values },
    { "json.reads_string_escapes", reads_string_escapes },
    { "json.reads_arrays_and_objects", reads_arrays_and_objects },
    { "json.refuses_what_is_not_json", refuses_what_is_not_json },
    { "json.refuses_deep_nesting_without_crashing", refuses_deep_nesting_without_crashing },
    { "json.write_then_read", write_then_read },
    { "json.survives_random_bytes", survives_random_bytes },
    { NULL, NULL }
};
