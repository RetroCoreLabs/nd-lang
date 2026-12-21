/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* test_npl.c - unit tests of the NPL compiler (src/npl/compiler).
 *
 * The main test compiles every probe of tests/npl/probes/MANIFEST and compares the MAC text and
 * the console text with the golden files NAME.mac and NAME.diag, which the REAL compiler wrote
 * on the ND-100 oracle lane (tools/oracle/run-probes-npl.sh). A probe named in
 * tests/npl/probes/OPEN may differ; it must still differ (an OPEN probe that is equal must be
 * taken out of OPEN, so the list only shrinks). Every other probe must be equal.
 */
#include "npl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NPL_TEST_DATA_DIR
#error "NPL_TEST_DATA_DIR must be defined by the build"
#endif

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

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *b;
    long n;
    if (!f)
    {
        return NULL;
    }
    n = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (n < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    b = (char *)malloc((size_t)n + 1);
    if (b == NULL)
    {
        fclose(f);
        return NULL;
    }
    if (fread(b, 1, (size_t)n, f) != (size_t)n)
    {
        fclose(f);
        free(b);
        return NULL;
    }
    b[n] = 0;
    fclose(f);
    *len = (size_t)n;
    return b;
}

static int in_list(const char *list, const char *name)
{
    size_t nl = strlen(name);
    const char *p = list;
    while (p && *p)
    {
        if (!strncmp(p, name, nl) &&
            (p[nl] == ' ' || p[nl] == '\n' || p[nl] == '\r' || p[nl] == 0) &&
            (p == list || p[-1] == '\n'))
        {
            return 1;
        }
        p = strchr(p, '\n');
        if (p)
        {
            p++;
        }
    }
    return 0;
}

/* a short text of the first difference, for the failure line */
static void first_diff(const char *a, size_t al, const char *b, size_t bl, char *out, size_t osz)
{
    size_t i = 0, line = 1;
    while (i < al && i < bl && a[i] == b[i])
    {
        if (a[i] == '\n')
        {
            line++;
        }
        i++;
    }
    snprintf(out, osz, "first difference at line %zu (ours %zu bytes, real %zu bytes)", line, al,
             bl);
}

static void test_probes(void)
{
    char path[512];
    size_t mlen = 0, olen = 0;
    char *manifest, *open_list;
    char *p;
    int n_equal = 0, n_open = 0;

    snprintf(path, sizeof path, "%s/npl/probes/MANIFEST", NPL_TEST_DATA_DIR);
    manifest = read_file(path, &mlen);
    CHECK(manifest != NULL, "cannot read %s", path);
    if (!manifest)
    {
        return;
    }
    snprintf(path, sizeof path, "%s/npl/probes/OPEN", NPL_TEST_DATA_DIR);
    open_list = read_file(path, &olen);
    if (!open_list)
    {
        open_list = (char *)calloc(1, 1); /* an empty list (plain C99 has no strdup) */
        if (!open_list)
        {
            g_fail++;
            printf("FAIL %s:%d: out of memory\n", __FILE__, __LINE__);
            free(manifest);
            return;
        }
    }

    for (p = manifest; *p;)
    {
        char name[64];
        size_t k = 0, sl = 0, ml = 0, dl = 0;
        char *src, *mac, *diag;
        npl_result r;
        int equal;
        while (*p && *p != '\n' && *p != '\r' && k < sizeof name - 1)
        {
            name[k++] = *p++;
        }
        name[k] = 0;
        while (*p == '\n' || *p == '\r')
        {
            p++;
        }
        if (!k)
        {
            continue;
        }
        snprintf(path, sizeof path, "%s/npl/probes/%s.npl", NPL_TEST_DATA_DIR, name);
        src = read_file(path, &sl);
        snprintf(path, sizeof path, "%s/npl/probes/%s.mac", NPL_TEST_DATA_DIR, name);
        mac = read_file(path, &ml);
        snprintf(path, sizeof path, "%s/npl/probes/%s.diag", NPL_TEST_DATA_DIR, name);
        diag = read_file(path, &dl);
        CHECK(src && mac && diag, "%s: probe or golden file missing", name);
        if (!(src && mac && diag))
        {
            free(src);
            free(mac);
            free(diag);
            continue;
        }
        memset(&r, 0, sizeof r);
        (void)npl_compile(
            src, sl,
            &r); /* (void): the result is only "has errors"; the records are in the result */
        equal = r.mac_len == ml && !memcmp(r.mac, mac, ml) && r.diag_len == dl &&
                !memcmp(r.diag, diag, dl);
        if (in_list(open_list, name))
        {
            n_open++;
            CHECK(!equal, "%s is in OPEN but now equals the real compiler: take it out of OPEN",
                  name);
        }
        else
        {
            char why[160] = "";
            if (!equal)
            {
                if (r.mac_len != ml || memcmp(r.mac, mac, ml))
                {
                    first_diff(r.mac, r.mac_len, mac, ml, why, sizeof why);
                }
                else
                {
                    first_diff(r.diag, r.diag_len, diag, dl, why, sizeof why);
                }
            }
            CHECK(equal, "%s differs from the real compiler: %s", name, why);
            if (equal)
            {
                n_equal++;
            }
        }
        npl_result_free(&r);
        free(src);
        free(mac);
        free(diag);
    }
    printf("probes: %d equal to the real compiler, %d open\n", n_equal, n_open);
    free(manifest);
    free(open_list);
}

/* the compiler is a pure function of its input: twice gives the same bytes */
static void test_deterministic(void)
{
    static const char src[] = "SUBR S\nINTEGER V\nIF A=0 THEN V:=5 FI\nRBUS\n";
    npl_result a, b;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    (void)npl_compile(
        src, sizeof src - 1,
        &a); /* (void): the result is only "has errors"; the records are in the result */
    (void)npl_compile(src, sizeof src - 1, &b);
    CHECK(a.mac_len == b.mac_len && !memcmp(a.mac, b.mac, a.mac_len),
          "two compiles of one source differ");
    npl_result_free(&a);
    npl_result_free(&b);
}

/* an empty source gives the bare frame the real compiler writes */
static void test_empty(void)
{
    npl_result r;
    memset(&r, 0, sizeof r);
    (void)npl_compile(
        "", 0, &r); /* (void): the result is only "has errors"; the records are in the result */
    CHECK(r.errors == 0, "empty source gave %d errors", r.errors);
    CHECK(r.mac_len == strlen("\n%\n)LINE\n%\n\f") &&
              !memcmp(r.mac, "\n%\n)LINE\n%\n\f", r.mac_len),
          "empty source text is wrong");
    npl_result_free(&r);
}

/* The table of messages: every code is there once, has both texts, and the codes run NPL001 ... in order. */
static void test_error_table(void)
{
    size_t n = npl_error_count();
    CHECK(n >= 20, "the error table has %zu entries", n);
    for (size_t i = 0; i < n; i++)
    {
        npl_error_info e;
        char want[32];
        npl_error_info_at(i, &e);
        snprintf(want, sizeof want, "NPL%03zu", i + 1);
        CHECK(e.code && !strcmp(e.code, want), "entry %zu has the code %s, expected %s", i,
              e.code ? e.code : "(null)", want);
        CHECK(e.classic[0] && e.plain && e.plain[0], "entry %zu has an empty text", i);
    }
}

/* The options change the console text and nothing else: the MAC text is equal, the records are equal, and the default
 * (no options) is the classic text of the real compiler. */
/* npl --grammar: the editor metadata comes from the compiler's own tables. Every reserved word must have a class (a word
 * added to WORDS without one would be coloured as a plain name), and the samples below are words the probes measured. */
static void test_grammar(void)
{
    char *g = npl_grammar_json();
    CHECK(g != NULL, "npl_grammar_json gave nothing");
    if (!g)
    {
        return;
    }
    CHECK(strstr(g, "\"class\": \"\"") == NULL, "a reserved word has no class in WORD_CLASS");
    CHECK(strstr(g, "{\"text\": \"INTEG\", \"class\": \"type\"}") != NULL,
          "INTEG is not a type word");
    CHECK(strstr(g, "{\"text\": \"SUBR\", \"class\": \"declaration\"}") != NULL,
          "SUBR is not a declaration word");
    CHECK(strstr(g, "{\"text\": \"GOSW\", \"class\": \"control\"}") != NULL,
          "GOSW is not a control word");
    CHECK(strstr(g, "{\"text\": \"BZERO\", \"class\": \"operator\"}") != NULL,
          "BZERO is not an operator word");
    CHECK(strstr(g, "\"registers\": [\"A\", \"X\", \"T\", \"B\", \"L\", \"D\", \"P\", \"AD\", "
                    "\"TAD\", \"K\", \"Z\", \"Q\", \"O\", \"C\", \"M\"]") != NULL,
          "the register list is not the compiler's");
    CHECK(strstr(g, "\"/\\\\\", \"\\\\/\"") != NULL,
          "the two logical operators are missing or not escaped");
    CHECK(strstr(g, "{\"text\": \"EOF\", \"letters\": 3}") != NULL,
          "@EOF is not compared by three letters");
    CHECK(strstr(g, "\"IOF\"") != NULL,
          "IOF (measured: a declared IOF gets a comma) is not in the MAC words");
    CHECK(strstr(g, "\"code\": \"NPL024\"") != NULL, "the messages are missing");
    free(g);
}

/* The token classes the colouring grammar is tested against (vscode-npl/tests/grammar-test.js), the names the compiler enters
 * for the editor, and the word lists of the language server. */
static void test_tokens_and_names(void)
{
    static const char SRC[] = "SYMBOL FIVE=5\nINTEGER GVARIABLE\nSUBR SQ\nINTEGER LOCV\nSQ: "
                              "A:=LOCV\nL1: A:=FIVE\n GO L1\nRBUS\n";
    char *t = npl_tokens_json("SUBR S\nA:=17 % c\n", 17);
    npl_result r;
    size_t sq = 0, locv = 0, five = 0, gvari = 0, l1 = 0;

    CHECK(t != NULL, "npl_tokens_json gave nothing");
    if (t)
    {
        CHECK(strstr(t, "{\"line\":1,\"col\":0,\"end\":4,\"class\":\"word:declaration\"}") != NULL,
              "SUBR is not a declaration word token");
        CHECK(strstr(t, "{\"line\":2,\"col\":0,\"end\":1,\"class\":\"register\"}") != NULL,
              "A is not a register token");
        CHECK(strstr(t, "{\"line\":2,\"col\":3,\"end\":5,\"class\":\"number\"}") != NULL,
              "17 is not a number token");
        free(t);
    }

    /* #A at the end of a line (probe Y703): the compiler counts it to the next line for its error messages, but the
     * text is on line 2, columns 3 to 5, and the editor colours it there (BUGS.md P1) */
    t = npl_tokens_json("SUBR S\nA:=#A\nRBUS\n", 18);
    CHECK(t != NULL, "npl_tokens_json gave nothing for #A");
    if (t)
    {
        CHECK(strstr(t, "{\"line\":2,\"col\":3,\"end\":5,\"class\":\"number\"}") != NULL,
              "#A at the end of line 2 is not a number token on line 2: %s", t);
        CHECK(strstr(t, "{\"line\":3,\"col\":3,") == NULL, "#A is given to line 3: %s", t);
        free(t);
    }

    /* A line of 128 characters or more: the real compiler counts its leftover as a line of its own in its messages (U21),
     * but the editor and the tools need the line in the file: the tokens and the message records after it keep the file's
     * line numbers (measured: SINTRAN unit U21 line 1179, every token after it was given the next line) */
    {
        char longsrc[400];
        npl_result lr;
        int found = 0;
        memset(longsrc, 0, sizeof longsrc);
        (void)snprintf(longsrc, sizeof longsrc, "SUBR S\nS: A:=1\n%% %0126d\nA:=QQQQQ\nRBUS\n", 0);
        t = npl_tokens_json(longsrc, strlen(longsrc));
        CHECK(t != NULL, "npl_tokens_json gave nothing for the long line");
        if (t)
        {
            CHECK(strstr(t, "{\"line\":4,\"col\":0,\"end\":1,\"class\":\"register\"}") != NULL,
                  "A after a 128 character line is not a token of line 4: %s", t);
            free(t);
        }
        memset(&lr, 0, sizeof lr);
        (void)npl_compile(longsrc, strlen(longsrc), &lr); /* (void): the records are in the result */
        for (size_t i = 0; i < lr.ndiags; i++)
        {
            if (lr.diags[i].severity == NPL_DIAG_ERROR)
            {
                found = 1;
                CHECK(lr.diags[i].line == 4, "the error after a 128 character line is on line %d, not 4",
                      lr.diags[i].line);
            }
        }
        CHECK(found, "no error for the unknown name after the long line");
        npl_result_free(&lr);

        /* The line map and the name records name the line in the file too. The real NPL-1896D's listing has no line
         * numbers (probe LMP1: the source lines, then "***** TOO LONG INPUT LINE"); only its console messages count the
         * leftover (S+5 for file line 6, S on line 2). Our line map gave every line after the long one the number of the
         * line after it (U21: X=:T:=0 on line 1180 was recorded as 1181). */
        memset(longsrc, 0, sizeof longsrc);
        (void)snprintf(longsrc, sizeof longsrc, "SUBR S\nS: A:=1\n%% %0126d\nA:=2\nL2: T:=3\nRBUS\n", 0);
        memset(&lr, 0, sizeof lr);
        (void)npl_compile(longsrc, strlen(longsrc), &lr); /* (void): the records are in the result */
        {
            const char *m = lr.mac;
            size_t ln = 0;
            int saa2 = 0, sat3 = 0, subr = 0, l2 = 0;
            while (m && *m)
            {
                const char *e = strchr(m, '\n');
                size_t n = e ? (size_t)(e - m) : strlen(m);
                if (ln < lr.nlinemap && n == 15 && !strncmp(m, "SAA           2", 15))
                {
                    saa2 = lr.linemap[ln];
                }
                if (ln < lr.nlinemap && n == 15 && !strncmp(m, "SAT           3", 15))
                {
                    sat3 = lr.linemap[ln];
                }
                ln++;
                m = e ? e + 1 : m + n;
            }
            CHECK(saa2 == 4, "A:=2 on line 4 after a 128 character line is mapped to line %d", saa2);
            CHECK(sat3 == 5, "T:=3 on line 5 after a 128 character line is mapped to line %d", sat3);
            for (size_t i = 0; i < lr.nsyms; i++)
            {
                if (lr.syms[i].kind == NPL_SYM_SUBR && !strcmp(lr.syms[i].name, "S"))
                {
                    subr = 1;
                    CHECK(lr.syms[i].line == 1 && lr.syms[i].end_line == 6,
                          "SUBR S runs from line 1 to line 6 of the file, got %d..%d", lr.syms[i].line,
                          lr.syms[i].end_line);
                }
                else if (lr.syms[i].kind == NPL_SYM_LABEL && !strcmp(lr.syms[i].name, "L2"))
                {
                    l2 = 1;
                    CHECK(lr.syms[i].line == 5, "L2 is written on line 5 of the file, got %d", lr.syms[i].line);
                }
            }
            CHECK(subr && l2, "the records of SUBR S (%d) and L2 (%d) after the long line", subr, l2);
        }
        npl_result_free(&lr);
    }

    memset(&r, 0, sizeof r);
    (void)npl_compile(
        SRC, sizeof SRC - 1,
        &r); /* (void): the result is only "has errors"; the records are in the result */
    for (size_t i = 0; i < r.nsyms; i++)
    {
        const npl_sym *s = &r.syms[i];
        if (s->kind == NPL_SYM_SUBR && !strcmp(s->name, "SQ"))
        {
            sq++;
            CHECK(s->line == 3 && s->end_line == 8, "SQ runs from line 3 to line 8, got %d..%d",
                  s->line, s->end_line);
        }
        else if (s->kind == NPL_SYM_VAR && !strcmp(s->name, "LOCV"))
        {
            locv++;
            CHECK(s->line == 4 && s->col == 9 && s->end_col == 13,
                  "LOCV stands at 4:9..13, got %d:%d..%d", s->line, s->col, s->end_col);
            CHECK(!strcmp(s->routine, "SQ"), "LOCV belongs to SQ, got '%s'", s->routine);
        }
        else if (s->kind == NPL_SYM_SYMBOL && !strcmp(s->name, "FIVE"))
        {
            five++;
            CHECK(s->value == 5, "FIVE is 5, got %ld", s->value);
            CHECK(s->routine[0] == 0, "FIVE is a global name");
        }
        else if (s->kind == NPL_SYM_VAR && !strcmp(s->name, "GVARI"))
        {
            gvari++; /* GVARIABLE: the compiler keeps five characters */
        }
        else if (s->kind == NPL_SYM_LABEL && !strcmp(s->name, "L1"))
        {
            l1++;
            CHECK(s->defined && s->line == 6, "L1 is a label written on line 6");
        }
    }
    CHECK(sq == 1 && locv == 1 && five == 1 && gvari == 1 && l1 == 1,
          "every name once: SQ %zu LOCV %zu FIVE %zu GVARI %zu L1 %zu", sq, locv, five, gvari, l1);
    npl_result_free(&r);

    CHECK(npl_word_count() > 30 && npl_register_count() == 15,
          "the word lists: %zu words, %zu registers", npl_word_count(), npl_register_count());
    {
        npl_word w;
        int found = 0;
        for (size_t i = 0; i < npl_word_count(); i++)
        {
            npl_word_at(i, &w);
            if (!strcmp(w.text, "INTEGER"))
            {
                found = 1;
            }
        }
        CHECK(found, "INTEGER is offered as written");
    }
    CHECK(npl_is_mac_word("IOF") && !npl_is_mac_word("LOCV"), "IOF is a word of MAC, LOCV is not");
}

static void test_options_and_records(void)
{
    static const char src[] =
        "SUBR S\nIF A=1 THEN\nDO\nFI\nOD\nFI\nRBUS\n"; /* the probe Y237 shape: three nesting errors */
    npl_result a, b, c;
    npl_options m;
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    memset(&c, 0, sizeof c);
    memset(&m, 0, sizeof m);
    m.modern_messages = 1;
    m.file_name = "t.npl";
    (void)npl_compile(
        src, sizeof src - 1,
        &a); /* (void): the result is only "has errors"; the records are in the result */
    (void)npl_compile_ex(src, sizeof src - 1, NULL, &b);
    (void)npl_compile_ex(src, sizeof src - 1, &m, &c);
    CHECK(a.diag_len == b.diag_len && !memcmp(a.diag, b.diag, a.diag_len),
          "no options differs from npl_compile");
    CHECK(a.mac_len == c.mac_len && !memcmp(a.mac, c.mac, a.mac_len),
          "the MAC text changes with the message form");
    CHECK(a.errors == c.errors && a.ndiags == c.ndiags && a.ndiags == (size_t)a.errors,
          "error and record counts differ: %d %zu %zu", a.errors, a.ndiags, c.ndiags);
    CHECK(strstr(a.diag, "ERRORS DETECTED") != NULL, "the classic text lost its end line");
    CHECK(strstr(c.diag, "t.npl:4:1: error: ") != NULL && strstr(c.diag, "NPL011") != NULL,
          "the modern text is not file:line:col: error: ... [code]");
    CHECK(strstr(c.diag, "ERRORS DETECTED") == NULL, "the modern text has a classic end line");
    if (a.ndiags >= 3)
    {
        CHECK(!strcmp(a.diags[0].code, "NPL011") && a.diags[0].line == 4 && a.diags[0].col == 1,
              "record 0: %s %d:%d", a.diags[0].code, a.diags[0].line, a.diags[0].col);
        CHECK(!strcmp(a.diags[1].code, "NPL018") && a.diags[1].line == 5, "record 1: %s line %d",
              a.diags[1].code, a.diags[1].line);
        CHECK(!strcmp(a.diags[2].code, "NPL010") && a.diags[2].line == 6, "record 2: %s line %d",
              a.diags[2].code, a.diags[2].line);
        CHECK(a.diags[0].severity == NPL_DIAG_ERROR &&
                  !strcmp(a.diags[0].classic, "ERROR IN ELSE/FI") &&
                  !strcmp(a.diags[0].routine, "S"),
              "record 0 fields");
    }
    npl_result_free(&a);
    npl_result_free(&b);
    npl_result_free(&c);
}

/* A number of more than 16 bits: the MAC text and the console text are those of the real compiler (it says nothing; probes
 * OV01..OV04 and NW01..NW04), and one warning record NPL026 per such number is there for the editor. */
static void test_wide_number(void)
{
    static const char wide[] = "SUBR S\nS: A:=123442342323442\nA:=177777\nA:=200000\nEXIT\nRBUS\n";
    npl_result r;
    memset(&r, 0, sizeof r);
    (void)npl_compile(wide, sizeof wide - 1, &r);
    CHECK(r.errors == 0, "a wide number gave %d errors", r.errors);
    CHECK(strstr(r.mac, "LDA          (123442") != NULL, "the low 16 bits of the wide number are not kept");
    CHECK(strstr(r.mac, "COPY      DA") != NULL, "200000 is not COPY DA");
    CHECK(strstr(r.diag, "NPL026") == NULL && strstr(r.diag, "0 ERRORS DETECTED") != NULL,
          "the classic console text is not that of the real compiler");
    CHECK(r.ndiags == 2, "expected 2 warning records (123442342323442 and 200000), got %zu", r.ndiags);
    if (r.ndiags == 2)
    {
        CHECK(!strcmp(r.diags[0].code, "NPL026") && r.diags[0].severity == NPL_DIAG_WARNING &&
                  r.diags[0].line == 2 && r.diags[0].col == 7,
              "record 0: %s line %d col %d", r.diags[0].code, r.diags[0].line, r.diags[0].col);
    }
    npl_result_free(&r);
}

int main(void)
{
    test_empty();
    test_deterministic();
    test_error_table();
    test_options_and_records();
    test_wide_number();
    test_grammar();
    test_tokens_and_names();
    test_probes();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
