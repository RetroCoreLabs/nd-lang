/*
 * test_symbols.c - the symbol interface of the front end (planc.h: planc_symbol_count,
 * planc_symbol_get, planc_symbol_at), specified in docs/tools/needed-from-front-end.md.
 *
 * The language server builds the outline, hover and go-to-definition on these three
 * functions. Each test gives a source text to planc_analyse and asks about names by the
 * place where they stand in that text.
 */
#include "ptest.h"
#include "planc.h"

#include <inttypes.h>
#include <stdlib.h>

static const char demo[] = "MODULE demo\n"
                           "EXPORT counter, bump ALIAS 'BUMPIT'\n"
                           "TYPE colour = ENUMERATION (red, green)\n"
                           "TYPE node = RECORD\n"
                           "  INTEGER : num\n"
                           "  node POINTER : link\n"
                           "ENDRECORD\n"
                           "CONSTANT limit = 10\n"
                           "IMPORT (ROUTINE VOID,VOID : outside)\n"
                           "INTEGER ARRAY : stack(0:200)\n"
                           "INTEGER : counter, A_Very_Long_Name\n"
                           "node : n1\n"
                           "ROUTINE VOID,INTEGER (INTEGER) : later?\n"
                           "ROUTINE VOID,INTEGER (INTEGER) : bump(step)\n"
                           "  INTEGER : loc\n"
                           "  counter + step =: loc\n"
                           "  loc =: n1.num\n"
                           "  loc RETURN\n"
                           "ENDROUTINE\n"
                           "ROUTINE VOID,INTEGER (INTEGER) : later(v)\n"
                           "  v RETURN\n"
                           "ENDROUTINE\n"
                           "PROGRAM : main\n"
                           "INISTACK stack\n"
                           "bump(limit) =: counter\n"
                           "later(1) =: counter\n"
                           "ENDROUTINE\n"
                           "ENDMODULE\n";

static planc_result *analyse(const char *text, planc_source **src, const planc_options *opt)
{
    *src = planc_source_from_buffer("DEMO:SYMB", text, strlen(text));
    return planc_analyse(*src, opt);
}

/* The offset of the n-th (from 0) place `what` stands in `text`, plus `add`. */
static uint32_t place(const char *text, const char *what, int n, int add)
{
    const char *p = text;
    for (;;)
    {
        p = strstr(p, what);
        if (!p)
        {
            return 0xFFFFFFFFu;
        }
        if (n-- == 0)
        {
            return (uint32_t)(p - text) + (uint32_t)add;
        }
        p++;
    }
}

/* The index of the first symbol of this kind and name (as written), or -1. */
static int32_t find(const planc_result *res, planc_symbol_kind kind, const char *name, int nth)
{
    size_t i;
    size_t n = planc_symbol_count(res);
    for (i = 0; i < n; i++)
    {
        planc_symbol_info s;
        planc_symbol_get(res, i, &s);
        if (s.kind == kind && strcmp(s.name, name) == 0 && nth-- == 0)
        {
            return (int32_t)i;
        }
    }
    return -1;
}

static void t_list(void)
{
    static const struct
    {
        planc_symbol_kind kind;
        const char *name;
    } want[] = {{PLANC_SYM_MODULE, "demo"},     {PLANC_SYM_TYPE, "colour"},
                {PLANC_SYM_ENUM_VALUE, "red"},  {PLANC_SYM_ENUM_VALUE, "green"},
                {PLANC_SYM_TYPE, "node"},       {PLANC_SYM_FIELD, "num"},
                {PLANC_SYM_FIELD, "link"},      {PLANC_SYM_CONSTANT, "limit"},
                {PLANC_SYM_ROUTINE, "outside"}, {PLANC_SYM_DATA, "stack"},
                {PLANC_SYM_DATA, "counter"},    {PLANC_SYM_DATA, "A_Very_Long_Name"},
                {PLANC_SYM_DATA, "n1"},         {PLANC_SYM_ROUTINE, "later"},
                {PLANC_SYM_ROUTINE, "bump"},    {PLANC_SYM_PARAMETER, "step"},
                {PLANC_SYM_DATA, "loc"},        {PLANC_SYM_ROUTINE, "later"},
                {PLANC_SYM_PARAMETER, "v"},     {PLANC_SYM_PROGRAM, "main"}};
    planc_source *src;
    planc_result *res = analyse(demo, &src, NULL);
    size_t i;
    size_t n = planc_symbol_count(res);
    size_t ndiag = 0;
    planc_symbol_info s;

    planc_diagnostics(res, &ndiag);
    CHECK(ndiag == 0);
    CHECK(n == sizeof want / sizeof want[0]);
    for (i = 0; i < n && i < sizeof want / sizeof want[0]; i++)
    {
        CHECK(planc_symbol_get(res, i, &s) == 1);
        if (s.kind != want[i].kind || strcmp(s.name, want[i].name) != 0)
        {
            printf("    symbol %" PRIu64 ": kind %d \"%s\", wanted kind %d \"%s\"\n", (uint64_t)i,
                   (int)s.kind, s.name, (int)want[i].kind, want[i].name);
            ptest_failed_checks++;
        }
        CHECK(s.file == 0 && strcmp(s.file_name, "DEMO:SYMB") == 0 && !s.from_macro);
        /* the name stands where the entry says */
        CHECK(strncmp(demo + s.name_offset, s.name, s.name_length) == 0);
        CHECK(strlen(s.name) == s.name_length);
    }
    CHECK(planc_symbol_get(res, n, &s) == 0);
    planc_free(res);
    planc_source_free(src);
}

static void t_parents_and_flags(void)
{
    planc_source *src;
    planc_result *res = analyse(demo, &src, NULL);
    planc_symbol_info s;
    int32_t module = find(res, PLANC_SYM_MODULE, "demo", 0);
    int32_t bump = find(res, PLANC_SYM_ROUTINE, "bump", 0);
    int32_t node = find(res, PLANC_SYM_TYPE, "node", 0);
    int32_t colour = find(res, PLANC_SYM_TYPE, "colour", 0);

    CHECK(module == 0 && bump > 0 && node > 0 && colour > 0);
    planc_symbol_get(res, (size_t)module, &s);
    CHECK(s.parent == -1);
    planc_symbol_get(res, (size_t)bump, &s);
    CHECK(s.parent == module && s.exported == 1 && !s.imported && !s.predeclared);
    CHECK(s.alias && strcmp(s.alias, "BUMPIT") == 0);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_PARAMETER, "step", 0), &s);
    CHECK(s.parent == bump && !s.exported);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "loc", 0), &s);
    CHECK(s.parent == bump);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_FIELD, "link", 0), &s);
    CHECK(s.parent == node);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ENUM_VALUE, "green", 0), &s);
    CHECK(s.parent == colour);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "counter", 0), &s);
    CHECK(s.parent == module && s.exported == 1 && s.alias == NULL);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "stack", 0), &s);
    CHECK(s.exported == 0);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "outside", 0), &s);
    CHECK(s.imported == 1 && s.parent == module);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "later", 0), &s);
    CHECK(s.predeclared == 1);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "later", 1), &s);
    CHECK(s.predeclared == 0);
    planc_free(res);
    planc_source_free(src);
}

static void t_texts_and_ranges(void)
{
    planc_source *src;
    planc_result *res = analyse(demo, &src, NULL);
    planc_symbol_info s;

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "bump", 0), &s);
    CHECK(strcmp(s.type_text, "ROUTINE VOID,INTEGER (INTEGER) : bump(step)") == 0);
    CHECK(s.decl_offset == place(demo, "ROUTINE VOID,INTEGER (INTEGER) : bump", 0, 0));
    /* to the end of its ENDROUTINE */
    CHECK(s.decl_offset + s.decl_length == place(demo, "ENDROUTINE", 0, 10));
    CHECK(s.name_line == 14 && s.name_column == 34 && s.decl_line == 14 && s.decl_column == 1);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_PARAMETER, "step", 0), &s);
    CHECK(strcmp(s.type_text, "ROUTINE VOID,INTEGER (INTEGER) : bump(step)") == 0);
    CHECK(s.decl_offset == s.name_offset && s.decl_length == 4);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "stack", 0), &s);
    CHECK(strcmp(s.type_text, "INTEGER ARRAY : stack(0:200)") == 0);
    CHECK(s.decl_offset == place(demo, "INTEGER ARRAY", 0, 0) && s.decl_length == 28);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "A_Very_Long_Name", 0), &s);
    CHECK(strcmp(s.type_text, "INTEGER : counter, A_Very_Long_Name") == 0);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_TYPE, "node", 0), &s);
    CHECK(strcmp(s.type_text, "TYPE node = RECORD") == 0);
    CHECK(s.decl_offset + s.decl_length == place(demo, "ENDRECORD", 0, 9));

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_FIELD, "link", 0), &s);
    CHECK(strcmp(s.type_text, "node POINTER : link") == 0);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ENUM_VALUE, "green", 0), &s);
    CHECK(strcmp(s.type_text, "TYPE colour = ENUMERATION (red, green)") == 0);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_CONSTANT, "limit", 0), &s);
    CHECK(strcmp(s.type_text, "CONSTANT limit = 10") == 0);

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_MODULE, "demo", 0), &s);
    CHECK(strcmp(s.type_text, "MODULE demo") == 0);
    CHECK(s.decl_offset == 0 && s.decl_length == strlen(demo) - 1); /* less the last LF */

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_PROGRAM, "main", 0), &s);
    CHECK(strcmp(s.type_text, "PROGRAM : main") == 0);
    CHECK(s.decl_offset + s.decl_length == place(demo, "ENDROUTINE", 2, 10));

    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "later", 0), &s);
    CHECK(strcmp(s.type_text, "ROUTINE VOID,INTEGER (INTEGER) : later?") == 0);
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_ROUTINE, "outside", 0), &s);
    CHECK(strcmp(s.type_text, "IMPORT (ROUTINE VOID,VOID : outside)") == 0);
    planc_free(res);
    planc_source_free(src);
}

static void t_symbol_at(void)
{
    planc_source *src;
    planc_result *res = analyse(demo, &src, NULL);
    int32_t counter = find(res, PLANC_SYM_DATA, "counter", 0);
    int32_t step = find(res, PLANC_SYM_PARAMETER, "step", 0);
    int32_t loc = find(res, PLANC_SYM_DATA, "loc", 0);
    int32_t num = find(res, PLANC_SYM_FIELD, "num", 0);
    int32_t bump = find(res, PLANC_SYM_ROUTINE, "bump", 0);
    int32_t later_real = find(res, PLANC_SYM_ROUTINE, "later", 1);
    int32_t node = find(res, PLANC_SYM_TYPE, "node", 0);

    /* uses */
    CHECK(planc_symbol_at(res, 0, place(demo, "counter + step", 0, 0)) == counter);
    CHECK(planc_symbol_at(res, 0, place(demo, "counter + step", 0, 6)) == counter);
    CHECK(planc_symbol_at(res, 0, place(demo, "counter + step", 0, 10)) == step);
    CHECK(planc_symbol_at(res, 0, place(demo, "step =: loc", 0, 8)) == loc);
    CHECK(planc_symbol_at(res, 0, place(demo, "n1.num", 0, 0)) ==
          find(res, PLANC_SYM_DATA, "n1", 0));
    CHECK(planc_symbol_at(res, 0, place(demo, "n1.num", 0, 3)) == num);
    CHECK(planc_symbol_at(res, 0, place(demo, "bump(limit)", 0, 0)) == bump);
    CHECK(planc_symbol_at(res, 0, place(demo, "bump(limit)", 0, 5)) ==
          find(res, PLANC_SYM_CONSTANT, "limit", 0));
    /* a name that was predeclared gives its real declaration */
    CHECK(planc_symbol_at(res, 0, place(demo, "later(1)", 0, 0)) == later_real);
    /* a type name where it is used */
    CHECK(planc_symbol_at(res, 0, place(demo, "node : n1", 0, 0)) == node);
    CHECK(planc_symbol_at(res, 0, place(demo, "node POINTER", 0, 0)) == node);
    /* the name inside its own declaration */
    CHECK(planc_symbol_at(res, 0, place(demo, "INTEGER : loc", 0, 10)) == loc);
    CHECK(planc_symbol_at(res, 0, place(demo, "bump(step)", 0, 5)) == step);
    CHECK(planc_symbol_at(res, 0, place(demo, "bump(step)", 0, 0)) == bump);
    /* a name in the EXPORT list, which stands before its declaration */
    CHECK(planc_symbol_at(res, 0, place(demo, "EXPORT counter, bump", 0, 7)) == counter);
    CHECK(planc_symbol_at(res, 0, place(demo, "EXPORT counter, bump", 0, 16)) == bump);
    /* nothing there, or nothing that is declared in the source */
    CHECK(planc_symbol_at(res, 0, place(demo, "INISTACK", 0, 0)) == -1);
    CHECK(planc_symbol_at(res, 0, place(demo, "counter + step", 0, 7)) == -1); /* a blank */
    CHECK(planc_symbol_at(res, 0, place(demo, "=: loc", 0, 0)) == -1);
    CHECK(planc_symbol_at(res, 0, 100000u) == -1);
    CHECK(planc_symbol_at(res, 7, 0) == -1);
    planc_free(res);
    planc_source_free(src);
}

/* $INCLUDE: a declaration in an included file says so, and a use in the main file finds
 * it there. */
static planc_source *give_defs(void *user, const char *name)
{
    /* the file ends with $EOF: without it the source ends with the included file
     * (probe PRE07; include_file in src/planc/fe/directives.inc) */
    static const char defs[] = "CONSTANT wide = 80\nINTEGER : shared\n$EOF\n";
    (void)user;
    if (strcmp(name, "DEFS") != 0)
    {
        return NULL;
    }
    return planc_source_from_buffer("DEFS:SYMB", defs, sizeof defs - 1);
}

static void t_include(void)
{
    static const char text[] =
        "MODULE inc ; INTEGER ARRAY : stk(0:9)\n"
        "$INCLUDE DEFS\n"
        "INTEGER : here\n"
        "PROGRAM : main ; INISTACK stk\n" /* a main program has its INISTACK: probe INI06 */
        "wide =: shared\n"
        "ENDROUTINE\n"
        "ENDMODULE\n";
    planc_source *src;
    planc_options opt;
    planc_result *res;
    planc_symbol_info s;
    int32_t wide;
    int32_t shared;

    memset(&opt, 0, sizeof opt);
    opt.include = give_defs;
    res = analyse(text, &src, &opt);
    wide = find(res, PLANC_SYM_CONSTANT, "wide", 0);
    shared = find(res, PLANC_SYM_DATA, "shared", 0);
    CHECK(wide > 0 && shared > 0);
    if (wide > 0 && shared > 0)
    {
        planc_symbol_get(res, (size_t)wide, &s);
        CHECK(s.file == 1 && strcmp(s.file_name, "DEFS:SYMB") == 0);
        CHECK(s.name_offset == 9 && s.name_line == 1 && s.name_column == 10);
        CHECK(strcmp(s.type_text, "CONSTANT wide = 80") == 0);
        planc_symbol_get(res, (size_t)shared, &s);
        CHECK(s.file == 1 && s.name_line == 2);
        CHECK(planc_symbol_at(res, 0, place(text, "wide =: shared", 0, 0)) == wide);
        CHECK(planc_symbol_at(res, 0, place(text, "wide =: shared", 0, 8)) == shared);
        /* the same offset in the other file is another place */
        CHECK(planc_symbol_at(res, 1, 9) == wide);
    }
    planc_symbol_get(res, (size_t)find(res, PLANC_SYM_DATA, "here", 0), &s);
    CHECK(s.file == 0 && strcmp(s.file_name, "DEMO:SYMB") == 0);
    planc_free(res);
    planc_source_free(src);
}

/* A macro is a symbol; a declaration that the text of a macro call makes is marked. */
static void t_macro(void)
{
    static const char text[] = "MODULE mac ; INTEGER ARRAY : stk(0:9)\n"
                               "$MACRO twovars\n"
                               "INTEGER : m1, m2\n"
                               "$ENDMACRO\n"
                               "twovars\n"
                               "PROGRAM : main ; INISTACK stk\n" /* as in t_include */
                               "1 =: m1\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    planc_source *src;
    planc_result *res = analyse(text, &src, NULL);
    planc_symbol_info s;
    int32_t macro = find(res, PLANC_SYM_MACRO, "TWOVARS", 0);
    int32_t m1 = find(res, PLANC_SYM_DATA, "m1", 0);

    CHECK(macro > 0 && m1 > 0);
    if (macro > 0 && m1 > 0)
    {
        planc_symbol_get(res, (size_t)macro, &s);
        CHECK(s.file == 0 && s.name_line == 2 && !s.from_macro);
        CHECK(strcmp(s.type_text, "$MACRO twovars") == 0);
        CHECK(s.decl_offset == place(text, "$MACRO", 0, 0));
        CHECK(s.decl_offset + s.decl_length == place(text, "$ENDMACRO", 0, 9));
        planc_symbol_get(res, (size_t)m1, &s);
        CHECK(s.from_macro == 1 && s.name_line == 5 && strcmp(s.file_name, "DEMO:SYMB") == 0);
        /* the call is bound to the macro, the use of m1 to the declaration the call made */
        CHECK(planc_symbol_at(res, 0, place(text, "twovars\nPROGRAM", 0, 0)) == macro);
        CHECK(planc_symbol_at(res, 0, place(text, "1 =: m1", 0, 5)) == m1);
    }
    planc_free(res);
    planc_source_free(src);
}

/* What is not there: no symbols after the lexer alone; a source with errors still gives
 * the declarations that were read; a routine without its ENDROUTINE has length 0. */
static void t_edges(void)
{
    static const char broken[] = "MODULE brk\n"
                                 "INTEGER : ok\n"
                                 "ROUTINE VOID,VOID : r1\n"
                                 "  1 =: ok\n";
    planc_source *src;
    planc_options opt;
    planc_result *res;
    planc_symbol_info s;
    int32_t r1;

    memset(&opt, 0, sizeof opt);
    opt.lexer_only = 1;
    res = analyse(demo, &src, &opt);
    CHECK(planc_symbol_count(res) == 0);
    CHECK(planc_symbol_at(res, 0, place(demo, "counter + step", 0, 0)) == -1);
    planc_free(res);
    planc_source_free(src);

    res = analyse(broken, &src, NULL);
    r1 = find(res, PLANC_SYM_ROUTINE, "r1", 0);
    CHECK(find(res, PLANC_SYM_DATA, "ok", 0) == 1 && r1 == 2);
    if (r1 >= 0)
    {
        planc_symbol_get(res, (size_t)r1, &s);
        CHECK(s.decl_length == 0);
        CHECK(strcmp(s.type_text, "ROUTINE VOID,VOID : r1") == 0);
    }
    planc_symbol_get(res, 0, &s);
    CHECK(s.kind == PLANC_SYM_MODULE && s.decl_length == 0);
    CHECK(planc_symbol_at(res, 0, place(broken, "1 =: ok", 0, 5)) == 1);
    planc_free(res);
    planc_source_free(src);
}

/* planc_record_components and planc_using_components: a record in a record (RM 5355), a
 * pointer to a record (RM 5343-5349), an array of records (RM 5209-5223), a variant
 * (RM 5267-5290), a record type's own pointer component (RM 4624-4627) and two USING
 * blocks, one inside the other (RM 6723-6819). */
static const char recs[] = "MODULE rc\n"
                           "TYPE inner = RECORD\n"
                           "  INTEGER : x, y\n"
                           "ENDRECORD\n"
                           "TYPE outer = RECORD\n"
                           "  INTEGER : a\n"
                           "  inner : in1\n"
                           "  outer POINTER : next\n"
                           "ENDRECORD\n"
                           "TYPE more = outer RECORD\n"
                           "  INTEGER : extra\n"
                           "ENDRECORD\n"
                           "outer : o\n"
                           "outer POINTER : op\n"
                           "outer ARRAY : oa(1:3)\n"
                           "more : m\n"
                           "INTEGER : plain\n"
                           "INTEGER ARRAY : stack(0:100)\n"
                           "PROGRAM : main\n"
                           "INISTACK stack\n"
                           "USING o, op\n"
                           "  1 =: a\n"
                           "  USING o.in1\n"
                           "    2 =: x\n"
                           "  ENDUSING\n"
                           "ENDUSING\n"
                           "3 =: plain\n"
                           "ENDROUTINE\n"
                           "ENDMODULE\n";

/* The names of the components the indexes stand for, parted by blanks. */
static void names_of(const planc_result *res, const int32_t *ix, size_t n, char *buf, size_t cap)
{
    size_t i;
    planc_symbol_info s;
    buf[0] = 0;
    for (i = 0; i < n; i++)
    {
        if (planc_symbol_get(res, (size_t)ix[i], &s))
        {
            if (buf[0])
            {
                strncat(buf, " ", cap - strlen(buf) - 1);
            }
            strncat(buf, s.name, cap - strlen(buf) - 1);
        }
    }
}

static int components_are(const planc_result *res, planc_symbol_kind kind, const char *decl,
                          const char *want)
{
    int32_t ix[16];
    char got[200];
    int32_t d = find(res, kind, decl, 0);
    size_t n;
    if (d < 0)
    {
        printf("    no declaration %s\n", decl);
        return 0;
    }
    n = planc_record_components(res, (size_t)d, ix, 16);
    names_of(res, ix, n < 16 ? n : 16, got, sizeof got);
    if (strcmp(got, want) != 0)
    {
        printf("    components of %s: \"%s\", wanted \"%s\"\n", decl, got, want);
        return 0;
    }
    return 1;
}

static int using_is(const planc_result *res, uint32_t offset, const char *want)
{
    int32_t ix[16];
    char got[200];
    size_t n = planc_using_components(res, 0, offset, ix, 16);
    names_of(res, ix, n < 16 ? n : 16, got, sizeof got);
    if (strcmp(got, want) != 0)
    {
        printf("    USING at %u: \"%s\", wanted \"%s\"\n", (unsigned)offset, got, want);
        return 0;
    }
    return 1;
}

static void t_record_components(void)
{
    planc_source *src;
    planc_result *res = analyse(recs, &src, NULL);
    size_t ndiag = 0;
    int32_t ix[2];

    planc_diagnostics(res, &ndiag);
    CHECK(ndiag == 0);
    CHECK(components_are(res, PLANC_SYM_DATA, "o", "a in1 next"));
    CHECK(components_are(res, PLANC_SYM_DATA, "op", "a in1 next"));
    CHECK(components_are(res, PLANC_SYM_DATA, "oa", "a in1 next"));
    CHECK(components_are(res, PLANC_SYM_DATA, "m", "a in1 next extra"));
    CHECK(components_are(res, PLANC_SYM_FIELD, "in1", "x y"));
    CHECK(components_are(res, PLANC_SYM_FIELD, "next", "a in1 next"));
    CHECK(components_are(res, PLANC_SYM_TYPE, "inner", "x y"));
    CHECK(components_are(res, PLANC_SYM_DATA, "plain", ""));
    CHECK(components_are(res, PLANC_SYM_FIELD, "x", ""));
    /* the count is the whole number, also when out has less room */
    CHECK(planc_record_components(res, (size_t)find(res, PLANC_SYM_DATA, "m", 0), ix, 2) == 4);
    CHECK(planc_record_components(res, (size_t)find(res, PLANC_SYM_DATA, "m", 0), NULL, 0) == 4);
    CHECK(planc_record_components(res, planc_symbol_count(res), ix, 2) == 0);

    CHECK(using_is(res, place(recs, "1 =: a", 0, 0), "a in1 next a in1 next"));
    CHECK(using_is(res, place(recs, "2 =: x", 0, 0), "a in1 next a in1 next x y"));
    CHECK(using_is(res, place(recs, "  ENDUSING\nENDUSING", 0, 11), "a in1 next a in1 next"));
    CHECK(using_is(res, place(recs, "3 =: plain", 0, 0), ""));
    CHECK(using_is(res, place(recs, "USING o, op", 0, 0), ""));
    CHECK(using_is(res, place(recs, "INISTACK", 0, 0), ""));
    CHECK(planc_using_components(res, 0, place(recs, "2 =: x", 0, 0), NULL, 0) == 8);
    planc_free(res);
    planc_source_free(src);
}

const ptest_case symbols_cases[] = {
    {"symbols.record_components_and_using", t_record_components},
    {"symbols.every_declaration_in_source_order", t_list},
    {"symbols.parents_exported_imported_predeclared", t_parents_and_flags},
    {"symbols.type_text_and_ranges", t_texts_and_ranges},
    {"symbols.symbol_at_uses_and_declarations", t_symbol_at},
    {"symbols.included_file", t_include},
    {"symbols.macro_and_what_a_macro_call_declares", t_macro},
    {"symbols.lexer_only_and_broken_source", t_edges},
    {NULL, NULL}};
