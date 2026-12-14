/*
 * test_lint.c - the linter: the command (src/planc/lint/planc_lint.c), the findings and the
 * lint rules (src/planc/lint/lint.c), and finding $INCLUDE files (src/planc/lint/tool_files.c).
 *
 * The first cases run the command over probe programs of tests/oracle/lex and compare
 * what it prints with the .diag file beside each probe, which holds what the real
 * PLANC-500 G compiler said. A real line looks like
 *        8/MAIN  *** ERROR   - ILLEGAL CHARACTER
 * and ours must then be
 *        <file>:8:<column>: error: ILLEGAL CHARACTER [C001]
 * The column is not in the .diag file, so it is not compared there.
 *
 * NOT TESTED HERE: that the linter reports every malformed token where the compiler
 * driver gives up after four (the decision of 2026-10-12, at lint_analyse in
 * src/planc/lint/lint.c). The front end's side of it is diag_text.chain_* in
 * tests/unit/test_diag_text.c; no case below runs planc --lint over LEX48, LEX65 or
 * LEX66 and counts more messages than their .diag holds. Those three probes must
 * NOT be added to probes_print_what_the_real_compiler_says: there the linter is
 * meant to differ from the real compiler.
 */
#include "ttest.h"
#include "json.h"
#include "lint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- helpers ----------------------------------------------------------------------- */

/* Runs the command with these arguments (after the program name; NULL ends the list). */
static int run(sbuf *out, sbuf *err, const char *a1, const char *a2, const char *a3, const char *a4,
               const char *a5)
{
    char *argv[9];
    int argc = 0;

    argv[argc++] = (char *)"planc --lint";
    /* these tests compare the real compiler's texts: the nd messages, every one of them */
    argv[argc++] = (char *)"--messages";
    argv[argc++] = (char *)"nd";
    if (a1)
    {
        argv[argc++] = (char *)a1;
    }
    if (a2)
    {
        argv[argc++] = (char *)a2;
    }
    if (a3)
    {
        argv[argc++] = (char *)a3;
    }
    if (a4)
    {
        argv[argc++] = (char *)a4;
    }
    if (a5)
    {
        argv[argc++] = (char *)a5;
    }
    argv[argc] = NULL;
    sbuf_init(out);
    sbuf_init(err);
    return planc_lint_run(argc, argv, out, err);
}

/* Analyses a text held in memory, with no include directories. */
static void analyse(const char *text, lint_findings *found)
{
    tool_files files;

    tool_files_init(&files);
    lint_findings_init(found);
    CHECK(lint_analyse("T.PLNC", text, strlen(text), &files, 0, found));
    tool_files_free(&files);
}

/* How many findings have this id. */
static size_t count_id(const lint_findings *f, const char *id)
{
    size_t i;
    size_t n = 0;
    for (i = 0; i < f->n; i++)
    {
        if (strcmp(f->v[i].id, id) == 0)
        {
            n++;
        }
    }
    return n;
}

/* The n-th finding (from 0) with this id, or NULL. */
static const lint_finding *nth_id(const lint_findings *f, const char *id, size_t n)
{
    size_t i;
    for (i = 0; i < f->n; i++)
    {
        if (strcmp(f->v[i].id, id) == 0 && n-- == 0)
        {
            return &f->v[i];
        }
    }
    return NULL;
}

/* A small program around the given statements. The statements start on line 6. */
static char *program(const char *statements)
{
    static const char head[] = "MODULE t\n"
                               "INTEGER ARRAY : stack(0:200)\n"
                               "INTEGER : a, b\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n";
    static const char tail[] = "ENDROUTINE\n"
                               "ENDMODULE\n";
    sbuf b;

    sbuf_init(&b);
    sbuf_adds(&b, head);
    sbuf_adds(&b, statements);
    sbuf_adds(&b, tail);
    return sbuf_take(&b, NULL);
}

/* ---- the command against the real compiler ----------------------------------------- */

/* Compares the output of the command for one probe with its .diag file. */
static void compare_probe(const char *name)
{
    char path[1024];
    char diag_path[1024];
    sbuf out;
    sbuf err;
    char *diag;
    size_t diag_len = 0;
    int status;
    int real_errors = 0;
    const char *want;
    const char *got;

    snprintf(path, sizeof path, "%s/oracle/lex/%s.PLNC", TOOLS_TEST_DATA_DIR, name);
    snprintf(diag_path, sizeof diag_path, "%s/oracle/lex/%s.diag", TOOLS_TEST_DATA_DIR, name);
    diag = tool_read_file(diag_path, &diag_len);
    CHECK(diag != NULL);
    if (diag == NULL)
    {
        return;
    }
    status = run(&out, &err, path, NULL, NULL, NULL, NULL);
    CHECK_STR(err.data, "");

    got = out.data;
    for (want = diag; want != NULL && *want; want = strchr(want, '\n'), want += want ? 1 : 0)
    {
        const char *eol = strchr(want, '\n');
        const char *stars;
        const char *dash;
        const char *text_end;
        char expect_head[1100];
        char expect_tail[400];
        const char *got_eol;
        int is_error;
        size_t n;
        int64_t line_no;
        char *line_end;

        if (eol == NULL)
        {
            eol = want + strlen(want);
        }
        /* Only the message lines: "<line>[/ROUTINE]  *** ERROR   - <text>". */
        stars = strstr(want, "*** ");
        if (stars == NULL || stars > eol)
        {
            continue;
        }
        dash = strstr(stars, " - ");
        if (dash == NULL || dash > eol)
        {
            continue;
        }
        is_error = stars[4] == 'E';
        real_errors += is_error;
        text_end = eol;
        while (text_end > dash + 3 && (text_end[-1] == '\r' || text_end[-1] == ' '))
        {
            text_end--;
        }

        line_no = (int64_t)strtol(want, &line_end, 10);
        CHECK(line_end != want);
        snprintf(expect_head, sizeof expect_head, "%s:%" PRId64 ":", path, line_no);
        snprintf(expect_tail, sizeof expect_tail, ": %s: %.*s [C", is_error ? "error" : "warning",
                 (int)(text_end - (dash + 3)), dash + 3);

        /* Our next line: the head, the column (digits), the tail, three digits, "]". */
        got_eol = strchr(got, '\n');
        if (got_eol == NULL)
        {
            printf("    %s: the real compiler has a message we do not print: %.*s\n", name,
                   (int)(eol - want), want);
            ttest_failed_checks++;
            break;
        }
        n = strlen(expect_head);
        if (strncmp(got, expect_head, n) != 0)
        {
            printf("    %s: got \"%.*s\", want it to start with \"%s\"\n", name,
                   (int)(got_eol - got), got, expect_head);
            ttest_failed_checks++;
        }
        else
        {
            const char *p = got + n;
            size_t m = strlen(expect_tail);
            CHECK(*p >= '1' && *p <= '9');
            while (*p >= '0' && *p <= '9')
            {
                p++;
            }
            if (strncmp(p, expect_tail, m) != 0 || p + m + 5 != got_eol + 1 || p[m + 3] != ']')
            {
                printf("    %s: got \"%.*s\", want it to end with \"%sNNN]\"\n", name,
                       (int)(got_eol - got), got, expect_tail);
                ttest_failed_checks++;
            }
        }
        got = got_eol + 1;
    }
    if (*got != 0)
    {
        printf("    %s: we print a line the real compiler does not have: %s", name, got);
        ttest_failed_checks++;
    }
    CHECK_INT(status, real_errors ? 1 : 0);
    sbuf_free(&out);
    sbuf_free(&err);
    free(diag);
}

/* Probes where the real compiler's answer is one known line (or none at all).
 * None of the seven is named in tests/oracle/TEXT-OPEN (checked 2026-10-12), the list
 * of probes whose messages are allowed to differ (BUGS.md B1 and B2). A probe from
 * that list would fail here for a cause that is the front end's and is already
 * written down; pick others. */
static void probes_print_what_the_real_compiler_says(void)
{
    compare_probe("LEX06"); /* a warning: IDENTIFIER ALREADY SPECIFIED/DECLARED */
    compare_probe("LEX07"); /* ILLEGAL SYNTAX "." */
    compare_probe("LEX08"); /* ILLEGAL OPERAND FOR STORE OPERATOR "ZZZ" */
    compare_probe("LEX10"); /* no message at all */
    compare_probe("LEX21");
    compare_probe("LEX23");
    compare_probe("LEX32");
}

static void exact_text_line(void)
{
    char path[1024];
    char want[1200];
    sbuf out;
    sbuf err;

    /* LEX07: ".5 =: r" on line 8; the real compiler says ILLEGAL SYNTAX "." */
    snprintf(path, sizeof path, "%s/oracle/lex/LEX07.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, path, NULL, NULL, NULL, NULL), 1);
    snprintf(want, sizeof want, "%s:8:1: error: ILLEGAL SYNTAX \".\" [C002]\n", path);
    CHECK_STR(out.data, want);
    CHECK_STR(err.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
}

static void json_format(void)
{
    char path[1024];
    sbuf out;
    sbuf err;
    json_value *v;
    const json_value *o;
    long n = 0;

    /* LEX08, line 7: "1 =: a <many blanks> ; 2 =: b ; 3 =: zzz". */
    snprintf(path, sizeof path, "%s/oracle/lex/LEX08.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, "--format", "json", path, NULL, NULL), 1);
    v = json_parse(out.data, out.len, NULL, NULL);
    CHECK(v != NULL && v->type == JSON_ARRAY);
    if (v != NULL && v->type == JSON_ARRAY)
    {
        CHECK_INT(v->count, 1);
        o = v->count ? v->items[0] : NULL;
        CHECK_STR(json_str(json_get(o, "file")), path);
        CHECK(json_integer(json_get(o, "line"), &n) && n == 7);
        /* "zzz" are the last three characters of the line: columns 90 to 92. */
        CHECK(json_integer(json_get(o, "column"), &n));
        CHECK_INT(n, 90);
        CHECK(json_integer(json_get(o, "endLine"), &n) && n == 7);
        CHECK(json_integer(json_get(o, "endColumn"), &n));
        CHECK_INT(n, 93);
        CHECK_STR(json_str(json_get(o, "severity")), "error");
        CHECK_STR(json_str(json_get(o, "id")), "C011");
        CHECK_STR(json_str(json_get(o, "text")), "ILLEGAL OPERAND FOR STORE OPERATOR \"ZZZ\"");
        o = json_get(o, "fromCompiler");
        CHECK(o != NULL && o->type == JSON_BOOL && o->boolean == 1);
    }
    json_free(v);
    sbuf_free(&out);
    sbuf_free(&err);

    /* A clean file gives an empty array, and two files give ONE array. */
    snprintf(path, sizeof path, "%s/oracle/lex/LEX10.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, "--format", "json", path, path, NULL), 0);
    CHECK_STR(out.data, "[]\n");
    sbuf_free(&out);
    sbuf_free(&err);
}

static void exit_status_and_arguments(void)
{
    char good[1024];
    char bad[1024];
    char dir[1024];
    char want[1200];
    sbuf out;
    sbuf err;

    snprintf(good, sizeof good, "%s/oracle/lex/LEX10.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(bad, sizeof bad, "%s/oracle/lex/NO-SUCH-FILE.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(dir, sizeof dir, "%s/oracle/lex", TOOLS_TEST_DATA_DIR);

    /* A clean file: status 0 and nothing printed. */
    CHECK_INT(run(&out, &err, good, NULL, NULL, NULL, NULL), 0);
    CHECK_STR(out.data, "");
    CHECK_STR(err.data, "");
    sbuf_free(&out);
    sbuf_free(&err);

    /* A file that cannot be read: status 2, said on the error stream. */
    CHECK_INT(run(&out, &err, bad, NULL, NULL, NULL, NULL), 2);
    snprintf(want, sizeof want, "planc --lint: cannot read %s\n", bad);
    CHECK_STR(err.data, want);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);

    /* A directory is not a file that can be read. */
    CHECK_INT(run(&out, &err, dir, NULL, NULL, NULL, NULL), 2);
    sbuf_free(&out);
    sbuf_free(&err);

    /* The other files are still done, and 2 wins over 1. */
    snprintf(want, sizeof want, "%s/oracle/lex/LEX07.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, bad, want, NULL, NULL, NULL), 2);
    CHECK(strstr(out.data, "ILLEGAL SYNTAX \".\"") != NULL);
    sbuf_free(&out);
    sbuf_free(&err);

    /* Wrong arguments: status 2 and the usage line. */
    CHECK_INT(run(&out, &err, NULL, NULL, NULL, NULL, NULL), 2);
    CHECK(strncmp(err.data, "usage: planc --lint", 17) == 0);
    sbuf_free(&out);
    sbuf_free(&err);
    CHECK_INT(run(&out, &err, "--format", "xml", good, NULL, NULL), 2);
    CHECK(strncmp(err.data, "usage: planc --lint", 17) == 0);
    sbuf_free(&out);
    sbuf_free(&err);
    CHECK_INT(run(&out, &err, "--target", "68000", good, NULL, NULL), 2);
    sbuf_free(&out);
    sbuf_free(&err);
    CHECK_INT(run(&out, &err, "--nonsense", good, NULL, NULL, NULL), 2);
    sbuf_free(&out);
    sbuf_free(&err);
    CHECK_INT(run(&out, &err, "-I", NULL, NULL, NULL, NULL), 2);
    sbuf_free(&out);
    sbuf_free(&err);

    /* The options that are right are taken. */
    CHECK_INT(run(&out, &err, "--target", "100", "--format", "text", good), 0);
    CHECK_STR(err.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
}

/* ---- $INCLUDE ---------------------------------------------------------------------- */

static void include_names_become_host_names(void)
{
    char out[64];
    char tiny[8];

    CHECK(tool_include_file_name("(TCP-IP)SLIB:IMPT", out, sizeof out));
    CHECK_STR(out, "SLIB.IMPT");
    CHECK(tool_include_file_name("XMP-B02:DEFS", out, sizeof out));
    CHECK_STR(out, "XMP-B02.DEFS");
    CHECK(tool_include_file_name("screen", out, sizeof out));
    CHECK_STR(out, "SCREEN.SYMB");
    CHECK(tool_include_file_name("(user)mixed:Case", out, sizeof out));
    CHECK_STR(out, "MIXED.CASE");
    CHECK(tool_include_file_name("(unclosed", out, sizeof out));
    CHECK_STR(out, "(UNCLOSED.SYMB");
    /* A name that does not fit is refused, not cut. */
    CHECK(!tool_include_file_name("LONGNAME", tiny, sizeof tiny));
}

static void directory_of_a_path(void)
{
    char out[64];

    tool_dir_of("a/b/C.PLNC", out, sizeof out);
    CHECK_STR(out, "a/b");
    tool_dir_of("C.PLNC", out, sizeof out);
    CHECK_STR(out, ".");
    tool_dir_of("/C.PLNC", out, sizeof out);
    CHECK_STR(out, "/");
    tool_dir_of("a\\b\\C.PLNC", out, sizeof out);
    CHECK_STR(out, "a\\b");
}

/* -I: the file "(lib)tdefs" is TDEFS.SYMB in tests/tools/data/inc, not beside the
 * source. Without -I it is not found; with it the program is clean. */
static void include_directories(void)
{
    char path[1024];
    char inc[1024];
    char want[1200];
    sbuf out;
    sbuf err;

    snprintf(path, sizeof path, "%s/tools/data/INCMAIN.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(inc, sizeof inc, "%s/tools/data/inc", TOOLS_TEST_DATA_DIR);

    CHECK_INT(run(&out, &err, path, NULL, NULL, NULL, NULL), 1);
    snprintf(want, sizeof want, "%s:2:1: error: ", path);
    CHECK(strncmp(out.data, want, strlen(want)) == 0);
    CHECK(strstr(out.data, "(lib)tdefs") != NULL);
    CHECK(strstr(out.data, "[F1003]") != NULL); /* PLANC_D_INCLUDE_NOT_FOUND */
    sbuf_free(&out);
    sbuf_free(&err);

    CHECK_INT(run(&out, &err, "-I", inc, path, NULL, NULL), 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);

    /* -IDIR in one word, after a directory that does not exist. */
    snprintf(want, sizeof want, "-I%s", inc);
    CHECK_INT(run(&out, &err, "-I", "no-such-directory", want, path, NULL), 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
}

/* A diagnostic inside an included file names that file and its own line, and knows
 * the $INCLUDE line of the source it came in through. BADSYM.SYMB line 2 is
 * "INTEGER : bad__" (a name must not end with "_"); INCBAD.PLNC line 3 is
 * "  $INCLUDE badsym". After it the real compiler leaves the file, its declaration catcher
 * skips the main file's next line (PROGRAM : main), and INISTACK, the store and ENDROUTINE
 * are MISPLACED STATEMENT - three more findings, as in probe tests/oracle/pre/PRE04. */
static void diagnostic_in_an_included_file(void)
{
    char path[1024];
    char dir[1024];
    char want[1200];
    char *text;
    size_t len = 0;
    tool_files files;
    lint_findings found;

    snprintf(path, sizeof path, "%s/tools/data/INCBAD.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(dir, sizeof dir, "%s/tools/data", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    tool_files_init(&files);
    tool_files_add_dir(&files, dir);
    lint_findings_init(&found);
    CHECK(lint_analyse(path, text, len, &files, 0, &found));
    CHECK_INT(found.n, 4);
    if (found.n == 4)
    {
        const lint_finding *f = &found.v[0];
        CHECK_STR(found.v[1].text, "MISPLACED STATEMENT \"INISTACK\"");
        snprintf(want, sizeof want, "%s/BADSYM.SYMB", dir);
        CHECK_STR(f->file, want);
        CHECK_STR(f->id, "C001");
        CHECK_STR(f->text, "ILLEGAL CHARACTER");
        CHECK_INT(f->line, 2);
        CHECK_INT(f->in_source, 0);
        CHECK_INT(f->src_line, 3);   /* the $INCLUDE line */
        CHECK_INT(f->src_column, 3); /* after the two blanks */
        CHECK_INT(f->src_end_line, 3);
        CHECK_INT(f->src_end_column, 18); /* just after "$INCLUDE badsym" */
    }
    lint_findings_free(&found);
    tool_files_free(&files);
    free(text);
}

/* ---- positions --------------------------------------------------------------------- */

static void end_positions(void)
{
    static const char text[] = "ab\r\ncd\nef\rgh";
    uint32_t el = 0;
    uint32_t ec = 0;

    /* Inside one line. */
    tool_end_position(text, sizeof text - 1, 0, 2, 1, 1, &el, &ec);
    CHECK_INT(el, 1);
    CHECK_INT(ec, 3);
    /* No length: the end is the start. */
    tool_end_position(text, sizeof text - 1, 4, 0, 2, 1, &el, &ec);
    CHECK_INT(el, 2);
    CHECK_INT(ec, 1);
    /* Over CR LF (one line end), LF and CR: from "b" to just after "g". */
    tool_end_position(text, sizeof text - 1, 1, 10, 1, 2, &el, &ec);
    CHECK_INT(el, 4);
    CHECK_INT(ec, 2);
    /* A length that runs past the end of the text stops at the end. */
    tool_end_position(text, sizeof text - 1, 10, 100, 4, 1, &el, &ec);
    CHECK_INT(el, 4);
    CHECK_INT(ec, 3);
}

/* ---- the lint rules ---------------------------------------------------------------- */

/* L001: slang in a comment. */
static void rule_l001_comment_words(void)
{
    char *text = program("1 =: a % this hosed it, Wedged twice\n"
                         "% clobbered\n"
                         "% wedgedx and unhosed are other words\n"
                         "OUTPUT(1,'A9','wedged $')\n");
    lint_findings found;
    const lint_finding *f;

    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    analyse(text, &found);
    /* Three: not the words that only start or end like one, and not the string. */
    CHECK_INT(found.n, 3);
    CHECK_INT(count_id(&found, "L001"), 3);
    f = nth_id(&found, "L001", 0);
    if (f != NULL)
    {
        CHECK_INT(f->severity, PLANC_SEV_WARNING);
        CHECK_INT(f->from_compiler, 0);
        CHECK_STR(f->file, "T.PLNC");
        CHECK_INT(f->line, 6);
        CHECK_INT(f->column, 15); /* the h of "hosed" */
        CHECK_INT(f->end_line, 6);
        CHECK_INT(f->end_column, 20);
        CHECK(strstr(f->text, "\"hosed\"") != NULL);
    }
    f = nth_id(&found, "L001", 1);
    if (f != NULL)
    {
        CHECK_INT(f->line, 6);
        CHECK_INT(f->column, 25); /* "Wedged": letters compared without case */
        CHECK(strstr(f->text, "\"wedged\"") != NULL);
    }
    f = nth_id(&found, "L001", 2);
    if (f != NULL)
    {
        CHECK_INT(f->line, 7);
        CHECK_INT(f->column, 3);
        CHECK(strstr(f->text, "\"clobbered\"") != NULL);
    }
    lint_findings_free(&found);
    free(text);
}

/* Lints one probe of tests/oracle100-fe for a target; 1 if it was read. */
static int analyse_probe100(const char *name, int target, lint_findings *found)
{
    char path[1024];
    char *text;
    size_t len = 0;
    tool_files files;

    lint_findings_init(found);
    snprintf(path, sizeof path, "%s/oracle100-fe/%s.PLNC", TOOLS_TEST_DATA_DIR, name);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return 0;
    }
    tool_files_init(&files);
    CHECK(lint_analyse(name, text, len, &files, target, found));
    tool_files_free(&files);
    free(text);
    return 1;
}

/* Checks the one L004 of a probe linted for the ND-100, and that the ND-500 gets none. */
static void check_l004(const char *probe, uint32_t line, uint32_t column, uint32_t end_column,
                       const char *text)
{
    lint_findings found;
    const lint_finding *f;

    if (analyse_probe100(probe, 100, &found))
    {
        CHECK_INT(count_id(&found, "L004"), 1);
        f = nth_id(&found, "L004", 0);
        if (f != NULL)
        {
            CHECK_INT(f->severity, PLANC_SEV_WARNING);
            CHECK_INT(f->from_compiler, 0);
            CHECK_INT(f->line, line);
            CHECK_INT(f->column, column);
            CHECK_INT(f->end_line, line);
            CHECK_INT(f->end_column, end_column);
            CHECK_STR(f->text, text);
        }
    }
    lint_findings_free(&found);
    if (analyse_probe100(probe, 500, &found))
    {
        CHECK_INT(count_id(&found, "L004"), 0);
    }
    lint_findings_free(&found);
}

/* L004: exported names equal in 7 characters, ND-100 only. The probes are the ones the
 * loader of PLANC-100 F answered with "Redefinition. First applies"
 * (docs/measurements/export-names-2026-10-19.md). */
static void rule_l004_export_names_100(void)
{
    /* EXS01: two names, equal in their first 7 characters. */
    check_l004("EXS01", 4, 11, 19,
               "\"abcdefg2\" is linked as \"ABCDEFG\" on the ND-100, the same as \"abcdefg1\" at "
               "line 3: the BRF loader keeps the first and binds an import of this one to it");
    /* EXS04: different names, the ALIAS texts of the EXPORT are equal in 7. */
    check_l004("EXS04", 5, 11, 17,
               "\"second\" is linked as \"ABCDEFG\" on the ND-100, the same as \"first\" at "
               "line 4: the BRF loader keeps the first and binds an import of this one to it");
    /* EXS05: one name exported by two modules; the IMPORT of module cmd is not counted. */
    check_l004("EXS05", 15, 11, 17,
               "\"shared\" is linked as \"SHARED\" on the ND-100, the same as \"shared\" at "
               "line 11: the BRF loader keeps the first and binds an import of this one to it");
}

/* L005: two files of one run export names equal in 7 characters, ND-100 only. EXF01 (the
 * main module and abcdefg1) and EXF02 (abcdefg2) are the pair PLANC-100 F compiled on their
 * own and BRF-LINKER C01 loaded in that order: "Redefinition. First applies  ABCDEFG", and the
 * import of abcdefg2 printed 5, the value of abcdefg1
 * (docs/measurements/export-names-2026-10-19.md section 4). The finding is on the file
 * given later; the IMPORT of abcdefg2 in EXF01 is not an export. */
static void rule_l005_export_names_across_files_100(void)
{
    char p1[1024];
    char p2[1024];
    char want[4096];
    sbuf out;
    sbuf err;
    int status;

    snprintf(p1, sizeof p1, "%s/oracle100-fe/EXF01.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(p2, sizeof p2, "%s/oracle100-fe/EXF02.PLNC", TOOLS_TEST_DATA_DIR);

    status = run(&out, &err, "--target", "100", p1, p2, NULL);
    CHECK_INT(status, 0);
    snprintf(want, sizeof want,
             "%s:3:11: warning: \"abcdefg2\" is linked as \"ABCDEFG\" on the ND-100, the same as "
             "\"abcdefg1\" in %s line 11: when the files are loaded in this order the BRF loader "
             "keeps the first and binds an import of this one to it [L005]\n",
             p2, p1);
    CHECK_STR(out.data, want);
    CHECK_STR(err.data, "");
    sbuf_free(&out);
    sbuf_free(&err);

    /* The other order: the finding moves to the other file. */
    status = run(&out, &err, "--target", "100", p2, p1, NULL);
    CHECK_INT(status, 0);
    snprintf(want, sizeof want,
             "%s:11:11: warning: \"abcdefg1\" is linked as \"ABCDEFG\" on the ND-100, the same as "
             "\"abcdefg2\" in %s line 3: when the files are loaded in this order the BRF loader "
             "keeps the first and binds an import of this one to it [L005]\n",
             p1, p2);
    CHECK_STR(out.data, want);
    sbuf_free(&out);
    sbuf_free(&err);

    /* One file alone, and the ND-500: nothing. */
    status = run(&out, &err, "--target", "100", p1, NULL, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
    status = run(&out, &err, "--target", "500", p1, p2, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
}

/* L007: an IMPORT in one file whose type is not the type another file exports under that
 * linked name. EXF03 (main module, IMPORT (REAL : shared)) and EXF04 (exports INTEGER :
 * shared := 5) are the pair PLANC-100 F compiled on their own and BRF-LINKER C01 loaded in
 * that order, on 2026-12-12: 0 DIAGNOSTICS twice, no load message, the program printed
 * 25.6756 (docs/measurements/export-names-2026-10-19.md section 5). The import binds to the
 * one export whatever the order, so the finding is the same in both orders. */
static void rule_l007_import_differs_across_files_100(void)
{
    char p1[1024];
    char p2[1024];
    char want[4096];
    sbuf out;
    sbuf err;
    int status;

    snprintf(p1, sizeof p1, "%s/oracle100-fe/EXF03.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(p2, sizeof p2, "%s/oracle100-fe/EXF04.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(want, sizeof want,
             "%s:2:16: warning: \"shared\" is imported as \"IMPORT (REAL : shared)\" but exported "
             "as \"INTEGER : shared := 5\" in %s line 3: neither the compiler nor the loader "
             "compares the two [L007]\n",
             p1, p2);

    status = run(&out, &err, "--target", "100", p1, p2, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, want);
    CHECK_STR(err.data, "");
    sbuf_free(&out);
    sbuf_free(&err);

    status = run(&out, &err, "--target", "100", p2, p1, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, want);
    sbuf_free(&out);
    sbuf_free(&err);

    /* One file alone, and the ND-500 (its linker not run on two files): nothing. */
    status = run(&out, &err, "--target", "100", p1, NULL, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
    status = run(&out, &err, "--target", "500", p1, p2, NULL);
    CHECK_INT(status, 0);
    CHECK_STR(out.data, "");
    sbuf_free(&out);
    sbuf_free(&err);
}

/* Checks the L006 findings of one probe of tests/oracle100-fe linted for a target: `want`
 * of them, the place of the first, and its text when `text` is not NULL. */
static void check_l006(const char *probe, int target, size_t want, uint32_t line, uint32_t column,
                       const char *text)
{
    lint_findings found;
    const lint_finding *f;

    if (analyse_probe100(probe, target, &found))
    {
        CHECK_INT(count_id(&found, "L006"), want);
        f = nth_id(&found, "L006", 0);
        if (f != NULL)
        {
            CHECK_INT(f->severity, PLANC_SEV_WARNING);
            CHECK_INT(f->from_compiler, 0);
            CHECK_INT(f->line, line);
            CHECK_INT(f->column, column);
            if (text != NULL)
            {
                CHECK_STR(f->text, text);
            }
        }
    }
    lint_findings_free(&found);
}

/* L006: an IMPORT whose type is not the type of the declaration another module of the file
 * exports. The probes are the ones run on PLANC-500 G and PLANC-100 F with their loaders
 * (docs/measurements/export-names-2026-10-19.md section 1): no compiler or loader message
 * in any of them. */
static void rule_l006_import_differs_from_export(void)
{
    /* EXS06: imported as REAL, exported as INTEGER. G printed 0.0000, F 25.6756. */
    check_l006("EXS06", 500, 1, 2, 16,
               "\"shared\" is imported as \"IMPORT (REAL : shared)\" but exported as "
               "\"INTEGER : shared := 5\" at line 11: neither the compiler nor the loader "
               "compares the two");
    check_l006("EXS06", 100, 1, 2, 16, NULL);
    /* EXS07: imported as an array, exported as one INTEGER. */
    check_l006("EXS07", 500, 1, 2, 25, NULL);
    check_l006("EXS07", 100, 1, 2, 25, NULL);
    /* EXS14: INTEGER2 against INTEGER. Four bytes against two on the ND-500 (G printed 0);
     * one word each on the ND-100 (layout.inc), and F printed 5, the right value. */
    check_l006("EXS14", 500, 1, 2, 20, NULL);
    check_l006("EXS14", 100, 0, 0, 0, NULL);
    /* EXS15: a routine imported with two parameters, exported with one. */
    check_l006("EXS15", 500, 1, 2, 52, NULL);
    check_l006("EXS15", 100, 1, 2, 52, NULL);
    /* EXS05: imported with the type it is exported with: nothing. */
    check_l006("EXS05", 500, 0, 0, 0, NULL);
    check_l006("EXS05", 100, 0, 0, 0, NULL);
    /* The tutorial program of chapter 14 that imports both names wrongly on purpose: two
     * findings, one per name, at each name of the one IMPORT. */
    {
        char path[1024];
        char *src;
        size_t len = 0;
        tool_files files;
        lint_findings found;
        const lint_finding *f;

        snprintf(path, sizeof path, "%s/tutorial/ch14/T1406.PLNC", TOOLS_TEST_DATA_DIR);
        src = tool_read_file(path, &len);
        CHECK(src != NULL);
        if (src != NULL)
        {
            tool_files_init(&files);
            lint_findings_init(&found);
            CHECK(lint_analyse("T1406", src, len, &files, 500, &found));
            CHECK_INT(count_id(&found, "L006"), 2);
            f = nth_id(&found, "L006", 1);
            if (f != NULL)
            {
                CHECK_INT(f->line, 10);
                CHECK_INT(f->column, 60);
                CHECK(strstr(f->text, "\"addto\" is imported as") == f->text);
            }
            lint_findings_free(&found);
            tool_files_free(&files);
            free(src);
        }
    }
}

/* L002 and L003: the width of a text field against the string after it.
 * The lines that must give NO finding are as much the rule as the ones that do; each
 * stands for a row of the measurement in docs/tools/lint-rules.md section 1:
 *    9  a wider 'AL' field without "$" only fills with blanks (old rule 35 reported it);
 *   11  'A' fills in FRONT of the text, so no blanks come after the new line;
 *   12  'AR' printed nothing at all on the real library - not understood, not judged.
 * This case checks what the linter says, not what the real library prints; the
 * printed text is in that table and nowhere in the tests. */
static void rule_l002_l003_field_width(void)
{
    char *text = program("OUTPUT(1,'AL3','HELLO')\n"                   /*  6: L002 */
                         "OUTPUT(1,'A3','HELLO')\n"                    /*  7: L002 */
                         "OUTPUT(1,'AL9','AB$')\n"                     /*  8: L003 */
                         "OUTPUT(1,'AL9','ABC')\n"                     /*  9: fills, fine */
                         "OUTPUT(1,'AL5','HELLO')\n"                   /* 10: fits */
                         "OUTPUT(1,'A9','AB$')\n"                      /* 11: 'A' fills in front */
                         "OUTPUT(1,'AR2','HELLO')\n"                   /* 12: 'AR' is not judged */
                         "OUTPUT(a+(1),'AL2','it''s')\n"               /* 13: L002, 4 characters */
                         "OUTPUT(1,'I8',a)\n"                          /* 14: not a text field */
                         "IF a = 1 THEN OUTPUT(1,'A1','NO') ENDIF\n"); /* 15: L002 */
    lint_findings found;
    const lint_finding *f;

    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    analyse(text, &found);
    CHECK_INT(found.n, 5);
    CHECK_INT(count_id(&found, "L002"), 4);
    CHECK_INT(count_id(&found, "L003"), 1);
    f = nth_id(&found, "L002", 0);
    if (f != NULL)
    {
        CHECK_INT(f->line, 6);
        CHECK_INT(f->column, 10); /* the format string, with its quote */
        CHECK_INT(f->end_column, 15);
        CHECK_INT(f->severity, PLANC_SEV_WARNING);
        CHECK_STR(f->text, "the field 'AL3' is 3 wide and the string after it is 5 "
                           "characters - only the first 3 are printed");
    }
    f = nth_id(&found, "L002", 1);
    if (f != NULL)
    {
        CHECK_INT(f->line, 7);
    }
    f = nth_id(&found, "L002", 2);
    if (f != NULL)
    {
        CHECK_INT(f->line, 13);
        CHECK_INT(f->column, 14);
        CHECK(strstr(f->text, "is 4 characters") != NULL); /* '' is one character */
    }
    f = nth_id(&found, "L002", 3);
    if (f != NULL)
    {
        CHECK_INT(f->line, 15);
    }
    f = nth_id(&found, "L003", 0);
    if (f != NULL)
    {
        CHECK_INT(f->line, 8);
        CHECK_INT(f->column, 10);
        CHECK_STR(f->text, "the field 'AL9' is 9 wide and the string after it is 3 "
                           "characters and ends with $ - the 6 blanks that fill the field "
                           "are printed after the new line, at the start of the next line");
    }
    lint_findings_free(&found);
    free(text);
}

/* A field text has no upper length of its own: 'AL' and 135 zeros and a 3 is still a field of 3.
 * The message holds the whole field text and its end (src/planc/lint/lint.c, report_format;
 * a fixed 200-byte message buffer cut it; 'AL', 135 zeros and 3 make a message of over 230
 * characters). The text of a string is at most 140 characters and a line at most 255, as in
 * the real compiler's scanner (probes LEX87, LEX88). */
static void rule_l002_long_field_text(void)
{
    char stmt[400];
    char want_end[] = "' is 3 wide and the string after it is 5 "
                      "characters - only the first 3 are printed";
    char *text;
    lint_findings found;
    const lint_finding *f;
    size_t n = 0;
    size_t i;

    n += (size_t)snprintf(stmt + n, sizeof stmt - n, "OUTPUT(1,'AL");
    for (i = 0; i < 135; i++)
    {
        stmt[n++] = '0';
    }
    snprintf(stmt + n, sizeof stmt - n, "3','HELLO')\n");
    text = program(stmt);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    analyse(text, &found);
    CHECK_INT(count_id(&found, "L002"), 1);
    f = nth_id(&found, "L002", 0);
    if (f != NULL)
    {
        size_t len = strlen(f->text);
        size_t wl = strlen(want_end);
        CHECK(strncmp(f->text, "the field 'AL000", 16) == 0);
        CHECK(len > wl && strcmp(f->text + len - wl, want_end) == 0);
        CHECK_INT(len, 11 + 138 + wl);
    }
    lint_findings_free(&found);
    free(text);
}

/* A program with an OUTPUT of its own gets neither rule: its strings are not formats.
 * OUTPUT is a name a program may declare; the rule behind the silence is
 * output_is_standard in src/planc/lint/lint.c.
 * NOT KNOWN: this case expects NO finding at all for "ROUTINE ... : output(d,f,t)".
 * The real compiler gives the warning IDENTIFIER ALREADY SPECIFIED/DECLARED "OUTPUT"
 * when OUTPUT is declared as a data-element (probe LEX58,
 * docs/measurements/lexer-2026-10-11.md). What it says for a ROUTINE of that name
 * was not measured, so the 0 here is what the front end does today, not a fact about
 * PLANC-500. If the front end learns to warn, this count changes and the L002 count
 * must still be 0. */
static void field_width_rules_keep_off_a_program_s_own_output(void)
{
    static const char own[] = "MODULE t\n"
                              "INTEGER ARRAY : stack(0:200)\n"
                              "INTEGER : a\n"
                              "ROUTINE VOID,VOID (INTEGER,BYTES,BYTES) : output(d,f,t)\n"
                              "d =: a\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "output(1,'AL3','HELLO')\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char path[1024];
    char dir[1024];
    char *text;
    size_t len = 0;
    tool_files files;
    lint_findings found;

    analyse(own, &found);
    CHECK_INT(found.n, 0);
    lint_findings_free(&found);

    /* The same when the declaration is in an included file (OUTDEF.SYMB). */
    snprintf(path, sizeof path, "%s/tools/data/INCOUT.PLNC", TOOLS_TEST_DATA_DIR);
    snprintf(dir, sizeof dir, "%s/tools/data", TOOLS_TEST_DATA_DIR);
    text = tool_read_file(path, &len);
    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    tool_files_init(&files);
    tool_files_add_dir(&files, dir);
    lint_findings_init(&found);
    CHECK(lint_analyse(path, text, len, &files, 0, &found));
    CHECK_INT(found.n, 0);
    lint_findings_free(&found);
    tool_files_free(&files);

    /* And when that file cannot be read (no directory given): it might hold a
     * declaration, so the only finding is the missing file. */
    tool_files_init(&files);
    lint_findings_init(&found);
    CHECK(lint_analyse(path, text, len, &files, 0, &found));
    CHECK_INT(count_id(&found, "F1003"), 1);
    CHECK_INT(count_id(&found, "L002"), 0);
    lint_findings_free(&found);
    tool_files_free(&files);
    free(text);
}

/* Findings come out in the order of the lines, the lint rules between the messages of
 * the front end. */
static void findings_are_in_line_order(void)
{
    char *text = program("% munged\n"              /* 6: L001 */
                         "1 =: zzz\n"              /* 7: C011 */
                         "OUTPUT(1,'A1','NO')\n"); /* 8: L002 */
    lint_findings found;

    CHECK(text != NULL);
    if (text == NULL)
    {
        return;
    }
    analyse(text, &found);
    CHECK_INT(found.n, 3);
    if (found.n == 3)
    {
        CHECK_STR(found.v[0].id, "L001");
        CHECK_STR(found.v[1].id, "C011");
        CHECK_INT(found.v[1].severity, PLANC_SEV_ERROR);
        CHECK_INT(found.v[1].from_compiler, 1);
        CHECK_STR(found.v[2].id, "L002");
    }
    lint_findings_free(&found);
    free(text);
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

/* BUGS.md A15 (closed 2026-10-12): the test that was missing. The linter reports all six
 * malformed tokens of CHAIN_SOURCE - through its library call and through the command
 * itself, whose text output has one line for each. If the limit of the compiler driver
 * ever leaks into the tools, this is 4 and the case fails. The compiler's own half (four
 * messages, then silence) is held by diag_text.chain_limit_4_is_the_real_compilers_list
 * in the unit suite. */
static void reports_past_four_chained_illegal_characters(void)
{
    lint_findings found;
    char path[1024];
    sbuf out;
    sbuf err;
    const char *at;
    size_t lines = 0;

    analyse(CHAIN_SOURCE, &found);
    CHECK_INT(count_id(&found, "C001"), 6); /* PLANC_D_ILLEGAL_CHARACTER */
    lint_findings_free(&found);

    snprintf(path, sizeof path, "%s/oracle/lex/LEX65.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, path, NULL, NULL, NULL, NULL), 1);
    for (at = out.data; at && (at = strstr(at, "ILLEGAL CHARACTER")) != NULL; at++)
    {
        lines++;
    }
    CHECK_INT(lines, 6);
    sbuf_free(&out);
    sbuf_free(&err);
}

/* A routine's own data-element named like a standard word (here the operator SHIFT) is
 * reported as C005 IDENTIFIER ALREADY SPECIFIED/DECLARED "SHIFT", at the name, for both
 * targets. Measured 2026-12-11 with this program (probe SHL01 through
 * tools/oracle/planc500-oracle.sh and planc100-oracle.sh): PLANC-500 G and PLANC-100 F
 * both give "4/PAINT *** WARNING - IDENTIFIER ALREADY SPECIFIED/DECLARED "SHIFT"" and
 * finish with 1 DIAGNOSTICS. The same warning for a module-level SHIFT is probe STE09.
 * ndchat's CHAT.PLNC (routine paintChat) had such a local and its builds went on. */
static void routine_local_named_like_a_standard_word(void)
{
    static const char src[] = "MODULE shl01\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "ROUTINE VOID, VOID : paint\n"
                              "    INTEGER : shift\n"
                              "    INTEGER : k\n"
                              "    2 =: k\n"
                              "    k =: shift\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "paint\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const int targets[] = {500, 100};
    size_t t;

    for (t = 0; t < sizeof targets / sizeof targets[0]; t++)
    {
        tool_files files;
        lint_findings found;
        const lint_finding *f;

        tool_files_init(&files);
        lint_findings_init(&found);
        CHECK(lint_analyse("T.PLNC", src, strlen(src), &files, targets[t], &found));
        CHECK_INT(count_id(&found, "C005"), 1);
        f = nth_id(&found, "C005", 0);
        CHECK(f != NULL);
        if (f != NULL)
        {
            CHECK_INT(f->severity, PLANC_SEV_WARNING);
            CHECK_INT(f->line, 4);
            CHECK(strstr(f->text, "\"SHIFT\"") != NULL);
        }
        lint_findings_free(&found);
        tool_files_free(&files);
    }
}

/* ---- modern messages (the default; --messages nd gives the real texts) ------------------ */

/* planc --lint with the default messages: no --messages. */
static int run_modern(sbuf *out, sbuf *err, const char *a1, const char *a2)
{
    char *argv[4];
    int argc = 0;

    argv[argc++] = (char *)"planc --lint";
    if (a1)
    {
        argv[argc++] = (char *)a1;
    }
    if (a2)
    {
        argv[argc++] = (char *)a2;
    }
    argv[argc] = NULL;
    sbuf_init(out);
    sbuf_init(err);
    return planc_lint_run(argc, argv, out, err);
}

/* `want` with every "@" replaced by `path`. */
static void with_path(char *buf, size_t n, const char *want, const char *path)
{
    size_t len = 0;
    const char *s;
    buf[0] = 0;
    for (s = want; *s && len + 1 < n; s++)
    {
        if (*s == '@')
        {
            size_t k = strlen(path);
            if (len + k + 1 > n)
            {
                break;
            }
            memcpy(buf + len, path, k);
            len += k;
        }
        else
        {
            buf[len++] = *s;
        }
    }
    buf[len] = 0;
}

/* Real mistakes, most of them the tutorial programs' (tests/tutorial): the exact modern
 * output - the text, the source line, the marker and the help. "@" stands for the file. */
static const struct
{
    const char *file; /* below tests/ */
    int status;
    const char *want;
} modern_cases[] = {
    {"tools/data/modern/ASSIGN.PLNC", 1,
     "@:3:3: error[C004]: 'B' is not declared\n"
     " 3 |   B := 1\n"
     "   |   ^\n"
     "help: declare it before it is used, for example 'INTEGER : B'\n"
     "@:3:5: error[C003]: PLANC assigns with 'value =: name', not with ':='\n"
     " 3 |   B := 1\n"
     "   |     ^~\n"
     "help: write '1 =: B'\n"
     "@:3:8: error[C038]: the main program does not start with INISTACK\n"
     " 3 |   B := 1\n"
     "   |        ^\n"
     "help: make 'INISTACK stack' the first statement of the main program, with 'INTEGER ARRAY : stack(0:300)' declared in the module\n"},
    {"tutorial/ch01/T0104.PLNC", 1,
     "@:3:3: error[C038]: the main program does not start with INISTACK\n"
     " 3 |   OUTPUT(1,'A','Hello, world!')\n"
     "   |   ^~~~~~\n"
     "help: make 'INISTACK stack' the first statement of the main program, with 'INTEGER ARRAY : stack(0:300)' declared in the module\n"},
    {"tutorial/ch02/T0204.PLNC", 0,
     "@:3:31: warning[C005]: 'TEMPERATUR' already means something here\n"
     " 3 | INTEGER : temperature_inside, temperature_outside\n"
     "   |                               ^~~~~~~~~~~~~~~~~~~\n"
     "help: use another name, or remove one of the declarations\n"},
    {"tutorial/ch02/T0207.PLNC", 1,
     "@:6:3: error[C001]: this character, or this number, is not PLANC\n"
     " 6 |   78B =: n\n"
     "   |   ^~~~~~~~\n"},
    {"tutorial/ch02/T0208.PLNC", 1,
     "@:7:9: error[C011]: a value cannot be stored into 'PEARS'\n"
     " 7 |   30 =: pears\n"
     "   |         ^~~~~\n"},
    {"tutorial/ch03/T0304.PLNC", 1,
     "@:7:4: error[C002]: '*-' cannot stand here\n"
     " 7 |   a*-1 =: b\n"
     "   |    ^~\n"
     "@:8:4: error[C002]: '+-' cannot stand here\n"
     " 8 |   a+-1 =: b\n"
     "   |    ^~\n"},
    {"tutorial/ch03/T0309.PLNC", 0,
     "@:7:3: warning[C007]: the value of this expression is not stored anywhere\n"
     " 7 |   a + 1\n"
     "   |   ^\n"
     "help: store it with 'expression =: name'\n"
     "@:8:3: warning[C007]: the value of this expression is not stored anywhere\n"
     " 8 |   b = a + 1\n"
     "   |   ^\n"
     "help: store it with 'expression =: name'\n"},
    {"tutorial/ch03/T0310.PLNC", 1,
     "@:7:7: error[C002]: the statement ends before it is complete\n"
     " 7 |   a ++\n"
     "   |       ^\n"},
    {"tutorial/ch03/T0312.PLNC", 1,
     "@:6:5: error[C002]: PLANC assigns with 'value =: name', not with ':='\n"
     " 6 |   a := 5\n"
     "   |     ^~\n"
     "help: write '5 =: a'\n"
     "@:7:8: error[C011]: the target of '=:' cannot be stored into; PLANC stores with 'value =: name'\n"
     " 7 |   b =: 7\n"
     "   |        ^\n"},
    {"tutorial/ch04/T0408.PLNC", 1,
     "@:7:3: error[C018]: the parameters do not fit 'OUTPUT'\n"
     " 7 |   OUTPUT(1,'I4',a,b)\n"
     "   |   ^~~~~~\n"
     "help: check the number and the kinds of the parameters\n"},
    {"tutorial/ch05/T0503.PLNC", 1,
     "@:6:6: error[C024]: the test 'N' is not a BOOLEAN\n"
     " 6 |   IF n <> 5 THEN OUTPUT(1,'A','a$') ENDIF\n"
     "   |      ^\n"
     "help: write a comparison or another BOOLEAN value\n"
     "@:6:8: error[C003]: '<>' is not a PLANC operator\n"
     " 6 |   IF n <> 5 THEN OUTPUT(1,'A','a$') ENDIF\n"
     "   |        ^~\n"
     "help: PLANC writes 'not equal' as '><'\n"
     "@:7:6: error[C024]: the test 'N' is not a BOOLEAN\n"
     " 7 |   IF n =< 5 THEN OUTPUT(1,'A','b$') ENDIF\n"
     "   |      ^\n"
     "help: write a comparison or another BOOLEAN value\n"
     "@:7:8: error[C003]: '=<' is not a PLANC operator\n"
     " 7 |   IF n =< 5 THEN OUTPUT(1,'A','b$') ENDIF\n"
     "   |        ^~\n"
     "help: write 'less than or equal' as '<='\n"
     "@:8:6: error[C024]: the test 'N' is not a BOOLEAN\n"
     " 8 |   IF n THEN OUTPUT(1,'A','c$') ENDIF\n"
     "   |      ^\n"
     "help: write a comparison or another BOOLEAN value\n"
     "@:9:12: error[C010]: 'OUTPUT' has a type that does not fit here\n"
     " 9 |   IF n = 5 OUTPUT(1,'A','d$') ENDIF\n"
     "   |            ^~~~~~\n"
     "@:11:1: error[C008]: a construct is still open where the routine ends\n"
     " 11 | ENDROUTINE\n"
     "    | ^~~~~~~~~~\n"
     "help: close it with ENDIF, ENDCASE, ENDFOR, ENDDO or ENDON\n"},
    {"tutorial/ch05/T0508.PLNC", 1,
     "@:1:8: error[C005]: 'BITS' already means something here\n"
     " 1 | MODULE bits\n"
     "   |        ^~~~\n"
     "help: use another name, or remove one of the declarations\n"},
    {"tutorial/ch06/T0607.PLNC", 1,
     "@:7:3: error[C002]: 'AGAIN' cannot stand here\n"
     " 7 |   again : n + 1 =: n\n"
     "   |   ^~~~~\n"
     "@:8:20: error[C002]: 'AGAIN' cannot stand here\n"
     " 8 |   IF n < 5 THEN GO again ENDIF\n"
     "   |                    ^~~~~\n"},
    {"tutorial/ch08/T0803.PLNC", 1,
     "@:3:22: error[C003]: expected ')' here, found ','\n"
     " 3 | INTEGER ARRAY : m(1:3,1:4)\n"
     "   |                      ^\n"
     "@:8:13: error[C003]: expected ',' here, found ')'\n"
     " 8 |   MAXINDEX(v) =: n\n"
     "   |             ^\n"
     "@:9:4: error[C002]: '[' cannot stand here\n"
     " 9 |   v[1] =: n\n"
     "   |    ^\n"},
    {"tutorial/ch10/T1004.PLNC", 1,
     "@:6:12: error[C010]: 'V' has a type that does not fit here\n"
     " 6 |   v * 3 =: v\n"
     "   |            ^\n"
     "@:15:1: warning[C036]: this routine gives a value but has no RETURN\n"
     " 15 | ENDROUTINE\n"
     "    | ^~~~~~~~~~\n"
     "help: add a RETURN to the routine\n"
     "@:19:10: error[C025]: the routine writes this parameter, and the value given cannot be written to\n"
     " 19 |   treble(7)\n"
     "    |          ^\n"
     "help: pass a variable, not a constant or an expression\n"
     "@:20:12: error[C025]: the routine writes this parameter, and the value given cannot be written to\n"
     " 20 |   treble(x + 1)\n"
     "    |            ^\n"
     "help: pass a variable, not a constant or an expression\n"
     "@:21:3: error[C018]: the parameters do not fit 'LARGER'\n"
     " 21 |   larger(1) =: x\n"
     "    |   ^~~~~~\n"
     "help: check the number and the kinds of the parameters\n"
     "@:22:3: error[C018]: the parameters do not fit 'LARGER'\n"
     " 22 |   larger(1, 2, 3) =: x\n"
     "    |   ^~~~~~\n"
     "help: check the number and the kinds of the parameters\n"
     "@:23:10: error[C003]: expected '(' here, found '=:'\n"
     " 23 |   larger =: x\n"
     "    |          ^~\n"},
    {"tutorial/ch14/T1403.PLNC", 1,
     "@:5:1: warning[C019]: 'MISSING' is exported but this module never declares it\n"
     " 5 | ENDMODULE\n"
     "   | ^~~~~~~~~\n"
     "help: declare it in the module, or take it out of the EXPORT\n"
     "@:9:1: error[C006]: 'IMPORT' may not stand at this place\n"
     " 9 | IMPORT (INTEGER : count)\n"
     "   | ^~~~~~\n"
     "@:13:3: error[C004]: 'STEPS' is not declared\n"
     " 13 |   steps =: n\n"
     "    |   ^~~~~\n"
     "help: declare it before it is used, for example 'INTEGER : STEPS'\n"},
    {"tutorial/ch15/T1505.PLNC", 1,
     "@:6:1: error[C003]: expected ':' here, but the statement ends\n"
     " 6 | exmac(INTEGER,2) : i,j\n"
     "   | ^\n"
     "@:9:8: error[C011]: a value cannot be stored into 'I'\n"
     " 9 |   1 =: i\n"
     "   |        ^\n"},
};

static void modern_text_marker_and_help(void)
{
    size_t k;
    for (k = 0; k < sizeof modern_cases / sizeof modern_cases[0]; k++)
    {
        char path[1024];
        static char want[8192];
        sbuf out;
        sbuf err;
        snprintf(path, sizeof path, "%s/%s", TOOLS_TEST_DATA_DIR, modern_cases[k].file);
        with_path(want, sizeof want, modern_cases[k].want, path);
        CHECK_INT(run_modern(&out, &err, path, NULL), modern_cases[k].status);
        CHECK_STR(out.data ? out.data : "", want);
        CHECK_STR(err.data ? err.data : "", "");
        sbuf_free(&out);
        sbuf_free(&err);
    }
}

/* Knock-on messages: ch01/T0104 has no INISTACK. The real compiler gives three messages, the
 * INISTACK one on line 3 and again on the ENDROUTINE of line 4, and MISPLACED STATEMENT
 * "ENDMODULE" on line 5 (tests/tutorial/ch01/T0104.diag); the modern form shows the first. */
static void modern_drops_knock_on_messages(void)
{
    char path[1024];
    sbuf out;
    sbuf err;
    size_t lines = 0;
    size_t i;

    snprintf(path, sizeof path, "%s/tutorial/ch01/T0104.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run(&out, &err, path, NULL, NULL, NULL, NULL), 1); /* --messages nd */
    for (i = 0; i < out.len; i++)
    {
        lines += out.data[i] == '\n';
    }
    CHECK_INT(lines, 3);
    CHECK(strstr(out.data, "MISPLACED STATEMENT \"ENDMODULE\"") != NULL);
    sbuf_free(&out);
    sbuf_free(&err);

    CHECK_INT(run_modern(&out, &err, path, NULL), 1); /* still an error: the exit status */
    CHECK(strstr(out.data, "error[C038]: the main program does not start with INISTACK") != NULL);
    CHECK(strstr(out.data, ":4:") == NULL);
    CHECK(strstr(out.data, "ENDMODULE") == NULL);
    sbuf_free(&out);
    sbuf_free(&err);
}

/* The rules on their own: one statement, two statements on one line parted by ";", and the
 * INISTACK and ENDMODULE rules. */
static void modern_knock_on_rules(void)
{
    planc_msg_ref v[7];
    unsigned char drop[7];
    size_t i;
    memset(v, 0, sizeof v);
    for (i = 0; i < 7; i++)
    {
        v[i].file = "T.PLNC";
        v[i].front_end = 1;
        v[i].seq = (uint32_t)i;
        v[i].severity = PLANC_SEV_ERROR;
    }
    v[0].line = 3; /* "B := 1": the first error of the statement ... */
    v[0].id = PLANC_D_NOT_DECLARED;
    v[0].text = "NOT PREVIOUSLY DECLARED \"B\"";
    v[1].line = 3; /* ... the ":=" message, kept beside it ... */
    v[1].id = PLANC_D_EXPECTS;
    v[1].text = "EXPECTS \":\" ILLEGAL SYNTAX \":=\"";
    v[2].line = 3; /* ... and a knock-on of the misread statement */
    v[2].id = PLANC_D_ALREADY_DECLARED;
    v[2].severity = PLANC_SEV_WARNING;
    v[2].text = "IDENTIFIER ALREADY SPECIFIED/DECLARED \":=\"";
    v[3].line = 3; /* the main program has no INISTACK: not about the statement */
    v[3].id = PLANC_D_INISTACK_MISSING;
    v[3].text = "INISTACK INVOCATION MISSING";
    v[4].line = 4; /* the same again on the ENDROUTINE */
    v[4].id = PLANC_D_INISTACK_MISSING;
    v[4].text = "INISTACK INVOCATION MISSING";
    v[5].line = 5; /* and its ENDMODULE */
    v[5].id = PLANC_D_MISPLACED;
    v[5].text = "MISPLACED STATEMENT \"ENDMODULE\"";
    v[6].line = 3; /* a second statement on line 3, after a ";": its own first error */
    v[6].part = 1;
    v[6].id = PLANC_D_ILLEGAL_STORE_OPERAND;
    v[6].text = "ILLEGAL OPERAND FOR STORE OPERATOR \"\"";
    planc_messages_knock_on(v, 7, drop);
    CHECK_INT(drop[0], 0);
    CHECK_INT(drop[1], 0);
    CHECK_INT(drop[2], 1);
    CHECK_INT(drop[3], 0);
    CHECK_INT(drop[4], 1);
    CHECK_INT(drop[5], 1);
    CHECK_INT(drop[6], 0);
    CHECK_INT(planc_line_part("1 =: a ; 2 =: b ; ';' =: c", 26, 10), 1);
    CHECK_INT(planc_line_part("1 =: a ; 2 =: b ; ';' =: c", 26, 26), 2);
}

/* Every code has both texts: the real compiler's (or a remark in brackets for one of ours),
 * the modern text, and the long help; a modern text has as many words put in as the real
 * text has, and a short text for an empty word when it has any. */
static void modern_every_code_has_both_texts(void)
{
    size_t n = 0;
    size_t i;
    const planc_message *t = planc_messages(&n);
    CHECK(n > 0);
    for (i = 0; i < n; i++)
    {
        const char *s;
        int real_words = 0;
        int modern_words = 0;
        CHECK(t[i].real != NULL && t[i].real[0] != 0);
        CHECK(t[i].modern != NULL && t[i].modern[0] != 0);
        CHECK(t[i].plain != NULL && t[i].plain[0] != 0);
        CHECK(t[i].bare != NULL && t[i].help != NULL);
        if (t[i].real == NULL || t[i].modern == NULL || t[i].real[0] == '(')
        {
            continue;
        }
        for (s = t[i].real; *s; s++)
        {
            real_words += *s == '<' && strchr(s, '>') != NULL;
        }
        for (s = t[i].modern; *s; s++)
        {
            modern_words += *s == '<' && strchr(s, '>') != NULL;
        }
        if (modern_words != real_words)
        {
            fprintf(stderr, "  %s: %d words in the real text, %d in the modern\n", t[i].code,
                    real_words, modern_words);
        }
        CHECK_INT(modern_words, real_words);
        CHECK(real_words == 0 || (t[i].bare != NULL && t[i].bare[0] != 0));
    }
}

/* planc --explain CODE: by the shown code, by the table's code, and a code that is none. */
static void modern_explain(void)
{
    sbuf out;
    sbuf_init(&out);
    CHECK(lint_explain(&out, "C004"));
    CHECK_STR(out.data, "C004 (PLANC004): '<name>' is not declared\n"
                        "\n"
                        "The name is used before it is declared.\n"
                        "\n"
                        "help: declare it before it is used, for example 'INTEGER : <name>'\n"
                        "\n"
                        "The real compiler (PLANC-500 G) says: NOT PREVIOUSLY DECLARED \"<name>\"\n");
    sbuf_free(&out);
    sbuf_init(&out);
    CHECK(lint_explain(&out, "PLANC004"));
    CHECK(strncmp(out.data, "C004 (PLANC004): ", 17) == 0);
    sbuf_free(&out);
    sbuf_init(&out);
    CHECK(lint_explain(&out, "C038")); /* the shown code of INISTACK INVOCATION MISSING */
    CHECK(strncmp(out.data, "C038 (PLANC033): the main program does not start with INISTACK\n",
                  63) == 0);
    sbuf_free(&out);
    sbuf_init(&out);
    CHECK(lint_explain(&out, "F1003"));
    CHECK(strncmp(out.data, "F1003 (PLANC049): the file named in $INCLUDE cannot be found\n",
                  61) == 0);
    sbuf_free(&out);
    sbuf_init(&out);
    CHECK(!lint_explain(&out, "C999"));
    CHECK(!lint_explain(&out, "X004"));
    CHECK_INT(out.len, 0);
    sbuf_free(&out);
}

/* --format json with the modern messages: the modern text and a help field, knock-ons left
 * out; with --messages nd neither. */
static void modern_json(void)
{
    char path[1024];
    sbuf out;
    sbuf err;
    snprintf(path, sizeof path, "%s/tools/data/modern/ASSIGN.PLNC", TOOLS_TEST_DATA_DIR);
    CHECK_INT(run_modern(&out, &err, "--format", "json") , 2); /* no file: usage */
    sbuf_free(&out);
    sbuf_free(&err);
    {
        char *argv[5];
        argv[0] = (char *)"planc --lint";
        argv[1] = (char *)"--format";
        argv[2] = (char *)"json";
        argv[3] = path;
        argv[4] = NULL;
        sbuf_init(&out);
        sbuf_init(&err);
        CHECK_INT(planc_lint_run(4, argv, &out, &err), 1);
    }
    CHECK(strstr(out.data, "\"text\":\"PLANC assigns with 'value =: name', not with ':='\","
                           "\"help\":\"write '1 =: B'\"") != NULL);
    CHECK(strstr(out.data, "IDENTIFIER ALREADY") == NULL);
    sbuf_free(&out);
    sbuf_free(&err);
    CHECK_INT(run(&out, &err, "--format", "json", path, NULL, NULL), 1);
    CHECK(strstr(out.data, "\"help\"") == NULL);
    CHECK(strstr(out.data, "IDENTIFIER ALREADY SPECIFIED/DECLARED") != NULL);
    sbuf_free(&out);
    sbuf_free(&err);
}

const ttest_case lint_cases[] = {
    {"lint.routine_local_named_like_a_standard_word", routine_local_named_like_a_standard_word},
    {"lint.reports_past_four_chained_illegal_characters",
     reports_past_four_chained_illegal_characters},
    {"lint.probes_print_what_the_real_compiler_says", probes_print_what_the_real_compiler_says},
    {"lint.exact_text_line", exact_text_line},
    {"lint.json_format", json_format},
    {"lint.exit_status_and_arguments", exit_status_and_arguments},
    {"lint.include_names_become_host_names", include_names_become_host_names},
    {"lint.directory_of_a_path", directory_of_a_path},
    {"lint.include_directories", include_directories},
    {"lint.diagnostic_in_an_included_file", diagnostic_in_an_included_file},
    {"lint.end_positions", end_positions},
    {"lint.rule_l001_comment_words", rule_l001_comment_words},
    {"lint.rule_l002_l003_field_width", rule_l002_l003_field_width},
    {"lint.rule_l004_export_names_100", rule_l004_export_names_100},
    {"lint.rule_l005_export_names_across_files_100", rule_l005_export_names_across_files_100},
    {"lint.rule_l006_import_differs_from_export", rule_l006_import_differs_from_export},
    {"lint.rule_l007_import_differs_across_files_100", rule_l007_import_differs_across_files_100},
    {"lint.rule_l002_long_field_text", rule_l002_long_field_text},
    {"lint.field_width_rules_keep_off_a_program_s_own_output",
     field_width_rules_keep_off_a_program_s_own_output},
    {"lint.findings_are_in_line_order", findings_are_in_line_order},
    {"lint.modern_text_marker_and_help", modern_text_marker_and_help},
    {"lint.modern_drops_knock_on_messages", modern_drops_knock_on_messages},
    {"lint.modern_knock_on_rules", modern_knock_on_rules},
    {"lint.modern_every_code_has_both_texts", modern_every_code_has_both_texts},
    {"lint.modern_explain", modern_explain},
    {"lint.modern_json", modern_json},
    {NULL, NULL}};
