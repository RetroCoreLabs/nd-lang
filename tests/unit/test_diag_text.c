/*
 * test_diag_text.c - our messages against the real compiler's, word for word.
 *
 * For every probe in tests/oracle/MANIFEST whose .diag ends with the summary line (the
 * real compiler finished), the list of our diagnostics that carry the compiler's own text
 * must equal the real list: same order, same line number, same severity, same text.
 * A real line looks like
 *        8/MAIN  *** ERROR   - ILLEGAL CHARACTER
 *       12     (8)/MAIN  *** ERROR   - ILLEGAL CHARACTER      (after an $INCLUDE)
 * The "/ROUTINE" part and the "(n)" part are not compared yet.
 *
 * Probes that do not match yet are listed by name in tests/oracle/TEXT-OPEN, each with the
 * reason; a probe named there is skipped, and the test FAILS if such a probe starts to
 * match, so the list cannot go stale. Everything else must match.
 *
 * What this test does NOT cover, so that a green run is not read as more than it is:
 *   - a probe the real compiler did not finish (no summary line in its .diag) is left
 *     out of the big comparison; the three chain probes are compared on their own below;
 *   - messages of our own (from_compiler = 0: things that were not measured) are skipped
 *     on our side. So a construct we refuse with our own error and the real compiler
 *     takes without a message "matches" here. Those are the limits written at the place
 *     in the front end that refuses;
 *   - the "/ROUTINE" and "(n)" parts, as said above.
 *
 * The open causes behind TEXT-OPEN are BUGS.md B1 (what the real compiler drops after a
 * malformed token) and B2 (follow-on messages in a statement that already has an error).
 */
#include "ptest.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit_c.h"

#include <dirent.h>
#include <stdlib.h>

static int is_open(const char *open_list, const char *name)
{
    const char *p = open_list;
    size_t n = strlen(name);
    while (p && *p)
    {
        if (strncmp(p, name, n) == 0 && (p[n] == ' ' || p[n] == '\n' || p[n] == '\r' || !p[n]))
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

/* Renders one real message line as "line S text" (S = E or W). Returns 0 for other lines. */
static int golden_line(const char *line, char *out, size_t cap)
{
    const char *stars = strstr(line, "*** ");
    const char *dash;
    if (!stars)
    {
        return 0;
    }
    dash = strstr(stars, " - ");
    if (!dash)
    {
        return 0;
    }
    snprintf(out, cap, "%d %c %s", atoi(line), stars[4] == 'E' ? 'E' : 'W', dash + 3);
    return 1;
}

/* `limit` is planc_options.max_chained_illegal_characters. `need_summary`: 1 = a probe
 * the real compiler did not finish is not compared (-1 is returned). `root` is the folder
 * of the probes under tests/ ("oracle": PLANC-500 G; "oracle100-fe": PLANC-100 F) and
 * `machine` the compiler ours is asked to be: 0 (the ND-500) or 100. */
static int compare_probe_in(const char *root, int machine, const char *name, int report, int limit,
                            int need_summary)
{
    char path[1024];
    char dir[1024];
    char want[256];
    char got[256];
    char *text;
    char *diag;
    char *slash;
    size_t text_len;
    size_t diag_len;
    size_t ndiag;
    size_t i = 0;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;
    const char *p;
    int same = 1;

    snprintf(path, sizeof path, "%s/%s/%s.PLNC", PLANC_TEST_DATA_DIR, root, name);
    text = test_read_file(path, &text_len);
    snprintf(path, sizeof path, "%s/%s/%s.diag", PLANC_TEST_DATA_DIR, root, name);
    diag = test_read_file(path, &diag_len);
    if (!text || !diag)
    {
        free(text);
        free(diag);
        return -1;
    }
    if (need_summary && !strstr(diag, "LINES COMPILED"))
    { /* the real compiler never finished */
        free(text);
        free(diag);
        return -1;
    }
    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/%s/%s", PLANC_TEST_DATA_DIR, root, name);
    slash = strrchr(dir, '/');
    if (slash)
    {
        *slash = 0;
    }
    opt.include = test_include;
    opt.include_user = dir;
    opt.max_chained_illegal_characters = limit;
    opt.target_machine = machine;
    opt.data_layout = machine;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);

    for (p = diag; *p;)
    {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[256];
        if (len >= sizeof line)
        {
            len = sizeof line - 1;
        }
        memcpy(line, p, len);
        line[len] = 0;
        if (golden_line(line, want, sizeof want))
        {
            while (i < ndiag && !d[i].from_compiler)
            {
                i++;
            }
            if (i < ndiag)
            {
                char *dollar;
                snprintf(got, sizeof got, "%u %c %s", (unsigned)d[i].global_line,
                         d[i].severity == PLANC_SEV_ERROR ? 'E' : 'W', d[i].text);
                /* The real compiler's text writer (nd500/planc-500-g00.asm 080039A8) writes a
                 * line end for every '$' in a text and goes on on the next line; the .diag
                 * file keeps the first line only. So ours is compared up to its first '$'
                 * (probe LEX77: ILLEGAL SYNTAX "+$" is printed as ILLEGAL SYNTAX "+ and the
                 * closing quote on a line of its own; "+$+" as "+ and +"). */
                dollar = strchr(got, '$');
                if (dollar)
                {
                    *dollar = 0;
                }
            }
            else
            {
                strcpy(got, "(nothing)");
            }
            if (strcmp(got, want) != 0)
            {
                if (report && same)
                {
                    printf("    %s: real \"%s\"\n    %*s  ours \"%s\"\n", name, want,
                           (int)strlen(name), "", got);
                }
                same = 0;
            }
            if (i < ndiag)
            {
                i++;
            }
        }
        if (!eol)
        {
            break;
        }
        p = eol + 1;
    }
    while (i < ndiag && !d[i].from_compiler)
    {
        i++;
    }
    if (i < ndiag)
    {
        if (report && same)
        {
            printf("    %s: we report one more: \"%u %s\"\n", name, (unsigned)d[i].global_line,
                   d[i].text);
        }
        same = 0;
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    free(diag);
    return same;
}

static int compare_probe_with(const char *name, int report, int limit, int need_summary)
{
    return compare_probe_in("oracle", 0, name, report, limit, need_summary);
}

static int compare_probe(const char *name, int report, int limit)
{
    return compare_probe_with(name, report, limit, 1);
}

/* How many ILLEGAL CHARACTER messages a probe gets under a limit. */
static int count_messages(const char *name, int limit)
{
    char path[1024];
    char *text;
    size_t text_len;
    size_t ndiag;
    size_t i;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;
    int n = 0;

    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, name);
    text = test_read_file(path, &text_len);
    if (!text)
    {
        return -1;
    }
    memset(&opt, 0, sizeof opt);
    opt.max_chained_illegal_characters = limit;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
    {
        n += d[i].id == PLANC_D_ILLEGAL_CHARACTER;
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    return n;
}

/* What the compiler driver sets (any value but 0 works the same, t_chain_limit_is_a_switch):
 * when an error chain goes past the module's catcher - in a routine body the fourth
 * ILLEGAL CHARACTER in a row - the real compiler prints nothing more and never gets to its
 * summary line (probes LEX48, LEX65, LEX66; docs/measurements/recovery-2026-10-15.md). Our
 * list is the real list, message for message, and ends where the real one ends. LEX69 has
 * five such errors with good statements between them: all five are reported.
 *
 * Going quiet after four looks like a fault of PLANC-500 G, not a rule of the language.
 * The owner decided on 2026-10-12 that the compiler copies it by default and the tools do
 * not (PLAN.md, "Decided by Ronny", item 2; docs/measurements/lexer-2026-10-11.md, last
 * section). 4 here is what src/planc/driver/planc.c sets
 * (PLANCC_DEFAULT_MAX_ILLEGAL_CHARACTERS); the two must stay the same number. The three
 * cut probes have no summary line, so they are compared with need_summary = 0. */
static void t_chain_limit_as_the_real_compiler(void)
{
    CHECK(compare_probe_with("lex/LEX48", 1, 4, 0) == 1);
    CHECK(compare_probe_with("lex/LEX65", 1, 4, 0) == 1);
    CHECK(compare_probe_with("lex/LEX66", 1, 4, 0) == 1);
    CHECK(compare_probe_with("lex/LEX69", 1, 4, 1) == 1);
    CHECK(count_messages("lex/LEX48", 4) == 4);
    CHECK(count_messages("lex/LEX65", 4) == 4);
    CHECK(count_messages("lex/LEX66", 4) == 4);
    CHECK(count_messages("lex/LEX69", 4) == 5);
}

/* Without a limit (the linter, the language server) every malformed token is reported:
 * LEX65 has six bad lines, LEX66 five, LEX48 eight (lines 9, 10, 12-17; line 11 is good
 * text that the error on line 10 swallows). */
static void t_chain_no_limit_reports_all(void)
{
    CHECK(count_messages("lex/LEX65", 0) == 6);
    CHECK(count_messages("lex/LEX66", 0) == 5);
    CHECK(count_messages("lex/LEX48", 0) == 8);
    CHECK(count_messages("lex/LEX69", 0) == 5);
    /* and the real compiler's list is the start of ours */
    CHECK(compare_probe_with("lex/LEX65", 0, 0, 0) == 0);
}

/* The option is a switch, not a count: the real compiler leaves the compile where an error
 * chain goes past the module's catcher (docs/measurements/recovery-2026-10-15.md), which in
 * a routine body is the fourth error and at module level never happens. Every value but 0
 * gives that list. */
static void t_chain_limit_is_a_switch(void)
{
    CHECK(count_messages("lex/LEX65", 1) == 4);
    CHECK(count_messages("lex/LEX65", 7) == 4);
    CHECK(count_messages("lex/LEX69", 1) == 5);
    /* LEX71: four bad declarations in a row at module level - not cut, and the line after
     * them is read (the real compiler's list, with its summary line) */
    CHECK(count_messages("lex/LEX71", 4) == 4);
    CHECK(compare_probe_with("lex/LEX71", 1, 4, 1) == 1);
}

/* The real order check (src/planc/fe/order.c, plan K3) run beside the parser: how many places a source
 * has where it and the parser disagree about MISPLACED STATEMENT (opt.order_shadow; messages of
 * ours, PLANC_D_ORDER_SHADOW). -1: the files are not there. */
static int order_disagreements(const char *root, const char *name)
{
    char path[1024];
    char dir[1024];
    char *text;
    char *slash;
    size_t text_len;
    size_t ndiag;
    size_t i;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;
    int n = 0;

    snprintf(path, sizeof path, "%s/%s/%s.PLNC", PLANC_TEST_DATA_DIR, root, name);
    text = test_read_file(path, &text_len);
    if (!text)
    {
        return -1;
    }
    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/%s/%s", PLANC_TEST_DATA_DIR, root, name);
    slash = strrchr(dir, '/');
    if (slash)
    {
        *slash = 0;
    }
    opt.include = test_include;
    opt.include_user = dir;
    opt.max_chained_illegal_characters = 4;
    opt.order_shadow = 1;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
    {
        n += d[i].id == PLANC_D_ORDER_SHADOW;
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    return n;
}

/* Every probe of tests/oracle/MANIFEST and every program of tests/tutorial/MANIFEST: the real
 * order check and the parser agree about which statements are MISPLACED, or the program is named
 * with its cause in tests/oracle/ORDER-OPEN (a named one that starts to agree fails the test, as
 * with TEXT-OPEN). Nothing here counts failures that are put up with. */
static void t_order_check_agrees(void)
{
    static const char *const manifests[] = {"oracle", "tutorial"};
    char path[1024];
    char line[512];
    char *open_list;
    size_t open_len;
    size_t k;
    int checked = 0;
    int open = 0;

    snprintf(path, sizeof path, "%s/oracle/ORDER-OPEN", PLANC_TEST_DATA_DIR);
    open_list = test_read_file(path, &open_len);
    CHECK(open_list != NULL);
    if (!open_list)
    {
        return;
    }
    for (k = 0; k < sizeof manifests / sizeof manifests[0]; k++)
    {
        FILE *m;
        snprintf(path, sizeof path, "%s/%s/MANIFEST", PLANC_TEST_DATA_DIR, manifests[k]);
        m = fopen(path, "r");
        CHECK(m != NULL);
        if (!m)
        {
            continue;
        }
        while (fgets(line, sizeof line, m))
        {
            int listed;
            int n;
            line[strcspn(line, " \t\r\n")] = 0; /* the path; the fields behind it are not read */
            if (!line[0] || line[0] == '#')
            {
                continue;
            }
            n = order_disagreements(manifests[k], line);
            if (n < 0)
            {
                continue;
            }
            listed = is_open(open_list, line);
            if (listed)
            {
                open++;
                if (n == 0)
                {
                    printf("    %s agrees now: take it out of tests/oracle/ORDER-OPEN\n", line);
                    ptest_failed_checks++;
                }
            }
            else
            {
                checked++;
                if (n > 0)
                {
                    printf("    %s: the real order check and the parser disagree in %d place(s)\n",
                           line, n);
                    ptest_failed_checks++;
                }
            }
        }
        fclose(m);
    }
    free(open_list);
    printf("    order check beside the parser: %d programs agree, %d named in ORDER-OPEN\n",
           checked, open);
    CHECK(checked >= 500); /* only catches a run that found next to nothing to compare */
}

static void t_texts_match_with(int limit)
{
    char path[1024];
    char name[256];
    char *open_list;
    size_t open_len;
    FILE *m;
    int compared = 0;
    int open = 0;

    snprintf(path, sizeof path, "%s/oracle/TEXT-OPEN", PLANC_TEST_DATA_DIR);
    open_list = test_read_file(path, &open_len);
    CHECK(open_list != NULL);
    snprintf(path, sizeof path, "%s/oracle/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m || !open_list)
    {
        free(open_list);
        return;
    }
    while (fgets(name, sizeof name, m))
    {
        int listed;
        int same;
        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
        {
            continue;
        }
        listed = is_open(open_list, name);
        same = compare_probe(name, !listed, limit);
        if (same < 0)
        {
            continue;
        }
        if (listed)
        {
            open++;
            if (same)
            {
                printf("    %s matches now: take it out of tests/oracle/TEXT-OPEN\n", name);
                ptest_failed_checks++;
            }
        }
        else
        {
            compared++;
            if (!same)
            {
                ptest_failed_checks++;
            }
        }
    }
    fclose(m);
    free(open_list);
    /* The 50 below is not a count of failures that are put up with: every probe that
     * differs has already failed the test above. It only catches a run in which the
     * MANIFEST or the probe files were not found and next to nothing was compared, which
     * would otherwise look like a pass. */
    printf("    message texts (limit %d): %d probes match word for word, %d still open\n", limit,
           compared, open);
    CHECK(compared >= 50);
}

/* The whole list twice: as the linter and the language server see a source (no limit),
 * and as the compiler driver does (limit 4). Every probe that the real compiler finished
 * must match under both; tests/oracle/TEXT-OPEN is the same list for both. */
static void t_texts_match(void)
{
    t_texts_match_with(0);
}
static void t_texts_match_limit_4(void)
{
    t_texts_match_with(4);
}

/* The tutorial programs that have NO real output (tests/tutorial/MANIFEST, PLAN.md phase 8
 * todo 1 (a)): the real compiler gave a message, so the gate tutorial_nd500 does not run
 * them and only the messages can be compared. Each must give the real list word for word,
 * or be named with its cause in tests/tutorial/TEXT-OPEN; a named one that starts to match
 * fails the test, as above. Compared as the linter sees a source (no limit). The day $DATE
 * gives is not set here: no such program uses it. */
static void t_texts_match_tutorial(void)
{
    char path[1024];
    char line[512];
    char *open_list;
    size_t open_len;
    FILE *m;
    int compared = 0;
    int open = 0;

    snprintf(path, sizeof path, "%s/tutorial/TEXT-OPEN", PLANC_TEST_DATA_DIR);
    open_list = test_read_file(path, &open_len);
    CHECK(open_list != NULL);
    snprintf(path, sizeof path, "%s/tutorial/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m || !open_list)
    {
        if (m)
        {
            fclose(m);
        }
        free(open_list);
        return;
    }
    while (fgets(line, sizeof line, m))
    {
        char out[1024];
        FILE *o;
        int listed;
        int same;
        line[strcspn(line, " \t\r\n")] = 0; /* the path; the fields behind it are not read */
        if (!line[0] || line[0] == '#')
        {
            continue;
        }
        snprintf(out, sizeof out, "%s/tutorial/%s.out", PLANC_TEST_DATA_DIR, line);
        o = fopen(out, "r");
        if (o)
        { /* it has a real output: tutorial_nd500 runs it */
            fclose(o);
            continue;
        }
        listed = is_open(open_list, line);
        same = compare_probe_in("tutorial", 0, line, !listed, 0, 0);
        if (same < 0)
        {
            continue;
        }
        if (listed)
        {
            open++;
            if (same)
            {
                printf("    %s matches now: take it out of tests/tutorial/TEXT-OPEN\n", line);
                ptest_failed_checks++;
            }
        }
        else
        {
            compared++;
            if (!same)
            {
                ptest_failed_checks++;
            }
        }
    }
    fclose(m);
    free(open_list);
    printf("    message texts, tutorial programs without an output: %d match word for word, "
           "%d still open\n",
           compared, open);
    CHECK(compared >= 20); /* the list was found and read, as the 50 above */
}

/* The front-end probes of PLANC-100 F (tests/oracle100-fe/MANIFEST; made with
 * tools/oracle/run-probes100.sh): the compiler commands, which the two real compilers do
 * not answer alike - "$ND100-EXTENDED" is a command of PLANC-100 and INVALID COMMAND on
 * the ND-500, "$CPU-EXTENSION" the other way round (docs/measurements/
 * commands-2026-10-12.md). Ours is asked to be the ND-100 compiler (target_machine and
 * data_layout 100) and every listed probe must match word for word: there is no open list
 * for this folder. A probe that cannot match is not put into its MANIFEST and is named in
 * BUGS.md instead (IW14, JB04 and JB06: BUGS.md A1). */
static void t_texts_match_planc100(void)
{
    char path[1024];
    char name[256];
    FILE *m;
    int compared = 0;

    snprintf(path, sizeof path, "%s/oracle100-fe/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
    {
        return;
    }
    while (fgets(name, sizeof name, m))
    {
        int same;
        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
        {
            continue;
        }
        same = compare_probe_in("oracle100-fe", 100, name, 1, 0, 1);
        CHECK(same == 1);
        compared += same == 1;
    }
    fclose(m);
    {
        /* Probes PLANC-100 F never finishes (it reads on past the end of the source; the
         * shell lane stops it waiting for input, SINTRAN shows no summary line;
         * docs/real-compiler-faults.md, the K5 section). The MANIFEST takes finished probes
         * only, so these are compared here without the summary line: a message inside an
         * IMPORT makes a routine of it a definition (import_reads_definition), and the
         * heading forms that follow from it (parse_routine). */
        static const char *const unfinished[] = {
            "FTYN09", "FTYN21", "FTYN22", "FTYN23", "FTYN24", "FTYN25", "FTYN26",
            "FRHD01", "FRHD02", "FRHD03", "FRHD04", "FRHD05", "FRHD06", "FRHD07",
        };
        size_t k;
        for (k = 0; k < sizeof unfinished / sizeof unfinished[0]; k++)
        {
            int same = compare_probe_in("oracle100-fe", 100, unfinished[k], 1, 0, 0);
            CHECK(same == 1);
            compared += same == 1;
        }
    }
    /* OUTPUT / INPUT with a record number of an INTEGER ARRAY: ILLEGAL DATA TYPE "OUTPUT"
     * and "INPUT" (tests/oracle100 FO5, made with run-probes100.sh; BUGS.md nd100 D47) */
    CHECK(compare_probe_in("oracle100", 100, "FO5", 1, 0, 1) == 1);
    printf("    message texts, PLANC-100 F: %d probes match word for word\n", compared);
    CHECK(compared >= 18); /* the list was found and read, as the 50 above */
}

/* Analyses `text`, runs the lowering, and says what came of it: the number of messages
 * the front end made (*front), whether the lowering gave a unit (*compiled), and whether
 * one of the messages after the lowering holds `needle` (the return value). */
static int compile_says(const char *text, int machine, const char *needle, size_t *front,
                        int *compiled)
{
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    size_t n;
    size_t i;
    int found = 0;

    memset(&opt, 0, sizeof opt);
    opt.target_machine = machine;
    opt.data_layout = machine;
    src = planc_source_from_buffer("T", text, strlen(text));
    res = planc_analyse(src, &opt);
    (void)planc_diagnostics(res, front);
    *compiled = planc_lower(res) != NULL;
    d = planc_diagnostics(res, &n);
    for (i = 0; i < n; i++)
    {
        if (needle && strstr(d[i].text, needle))
        {
            found = 1;
        }
    }
    planc_free(res);
    planc_source_free(src);
    return found;
}

#define PROG_HEAD                                                                                  \
    "MODULE cmd\nINTEGER ARRAY : stack(0:300)\nINTEGER : n, m\n"                                   \
    "PROGRAM : main\n  INISTACK stack\n  20 =: n\n"
#define PROG_TAIL "  OUTPUT(1,'I4',m)\nENDROUTINE\nENDMODULE\n"

/* BUGS.md A1. A "$*" line used to be dropped without a word: the program compiled and did
 * something else. The front end takes the line as the real compilers do (tutorial program
 * ch16/T1605, probes ASM1, ASM3; PLANC-100 F: CH11) - no message, so the linter and the
 * language server stay quiet. Since 2026-10-14 the measured ND-500 forms compile (parse_asm
 * in parse.c), since 2026-10-18 the measured ND-100 forms (asm100.inc); any other form
 * fails the COMPILE by name.
 * Outside a routine the line is the real compilers' MISPLACED STATEMENT "" (probes ASM2,
 * ASM5, CH16), which the word-for-word cases above hold. */
static void t_inline_assembly_fails_the_compile(void)
{
    size_t front = 99;
    int compiled = 0;

    CHECK(!compile_says(PROG_HEAD "$* W1 := n; W1 + 1; W1 =: m\n" PROG_TAIL, 0, "not compiled yet",
                        &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    /* "1K": a letter glued to a number that was not measured (asm500_expr.inc) */
    CHECK(compile_says(PROG_HEAD "$* W1 := 1K\n" PROG_TAIL, 0,
                       "not compiled yet: an inline assembly instruction of a form that was "
                       "not measured",
                       &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 0);
    /* a word that no table of the real assembler holds (ASM4, ASM21, ASM49 to ASM51, ASM57,
     * ASM60, tutorial T2007, T2016) */
    CHECK(compile_says(PROG_HEAD "$* W1 MOD 7\n" PROG_TAIL, 0, "OPERATION   NOT RECOGNIZED",
                       &front, &compiled));
    CHECK(front == 1);
    /* PLANC-500 G (src/planc/fe/asm500.inc; tests/oracle/pre ASM6 to ASM64): the measured forms
     * compile, the three messages are the real ones */
    CHECK(!compile_says(PROG_HEAD "$* W1 := n; W1 * 3; W SHA W1,2; W1 =: m\n" PROG_TAIL, 0,
                        "not compiled yet", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    CHECK(compile_says(PROG_HEAD "$* W1 := nosuch\n" PROG_TAIL, 0, "ILLEGAL REFERENCE(S)", &front,
                       &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* W1 := n+1\n" PROG_TAIL, 0,
                       "OPERATION   UPON WRONG DATA TYPE", &front, &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* W COMP2 n,m; IF = GO 10B\n" PROG_TAIL, 0,
                       "ILLEGAL GO DESTINATION", &front, &compiled));
    CHECK(front == 1);
    /* POLY (probes ASP80 to ASP82): INTEGER data-elements, numbers and F and D registers in
     * the measured places compile; a register of another letter is WRONG REGISTER TYPE in
     * any place (ASP81 place 3, ASP110 W in place 5, H in place 1); ten to forty operands
     * compile (ASP117, ASP122), forty-one are refused by name; one operand is MISSING
     * OPERAND(S) */
    CHECK(!compile_says(PROG_HEAD "$* F1 POLY n,2,m,F2,n; D3 POLY D2,1,n,m,D4,7\n" PROG_TAIL,
                        0, "not compiled yet", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    CHECK(compile_says(PROG_HEAD "$* F1 POLY n,1,W2,m\n" PROG_TAIL, 0, "WRONG REGISTER TYPE",
                       &front, &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* F1 POLY n,1,m,n,W2\n" PROG_TAIL, 0, "WRONG REGISTER TYPE",
                       &front, &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* F1 POLY n,2,m,n,m,H2\n" PROG_TAIL, 0, "WRONG REGISTER TYPE",
                       &front, &compiled));
    CHECK(!compile_says(PROG_HEAD "$* F1 POLY n,1,m,n,m,n,m,n,m,n\n" PROG_TAIL, 0,
                        "not compiled yet", &front, &compiled));
    CHECK(compiled == 1);
    CHECK(compile_says(PROG_HEAD "$* F1 POLY n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,"
                                 "n,n,n,n,n,n,n,n,n,n,n,n,n,n,n,n\n" PROG_TAIL,
                       0,
                       "not compiled yet: an inline assembly instruction with more than four "
                       "operands, or more than forty for POLY",
                       &front, &compiled));
    CHECK(compile_says(PROG_HEAD "$* F1 POLY n\n" PROG_TAIL, 0, "MISSING OPERAND(S)", &front,
                       &compiled));
    CHECK(front == 1);
    /* PLANC-100 F (src/planc/fe/asm100.inc; tests/oracle100 IA.. to JB..): the measured forms
     * compile, a form that was not measured fails the compile by name, a mistake is the
     * real message on the line */
    CHECK(!compile_says(PROG_HEAD "$* LDA n; AAA 1; STA m\n" PROG_TAIL, 100, "not compiled yet",
                        &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    /* measured and built: the operands added in (IT40), a name with a sign and a number is
     * the name (IO01) */
    CHECK(!compile_says(PROG_HEAD "$* SKP IF DA EQL ST\n" PROG_TAIL, 100, "not compiled yet",
                        &front, &compiled));
    CHECK(compiled == 1);
    CHECK(!compile_says(PROG_HEAD "$* LDA n+2\n" PROG_TAIL, 100, "not compiled yet", &front,
                        &compiled));
    CHECK(compiled == 1);
    /* not measured: a symbol behind a word it was not measured with, a number behind a name */
    CHECK(compile_says(PROG_HEAD "$* COPY SA DA ZIN\n" PROG_TAIL, 100,
                       "not compiled yet: an inline assembly instruction of a form that was "
                       "not measured",
                       &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 0);
    CHECK(compile_says(PROG_HEAD "$* LDA n 5\n" PROG_TAIL, 100,
                       "not compiled yet: an inline assembly instruction of a form that was "
                       "not measured",
                       &front, &compiled));
    CHECK(compile_says(PROG_HEAD "$* NOSUCH n\n" PROG_TAIL, 100, "ILL. REFERENCE(S)", &front,
                       &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* SAA 200\n" PROG_TAIL, 100, "ILL. INSTRUCTION/EXPRESSION",
                       &front, &compiled));
    CHECK(front == 1);
    CHECK(compile_says(PROG_HEAD "$* SAA 8\n" PROG_TAIL, 100, "ILL. CHARACTER", &front, &compiled));
    CHECK(front == 1);
    /* the first mistake of a line is the only message of the line (IW01 to IW05) */
    CHECK(compile_says(PROG_HEAD "$* LDA zz; SAA 8\n" PROG_TAIL, 100, "ILL. REFERENCE(S)", &front,
                       &compiled));
    CHECK(front == 1);
    CHECK(!compile_says(PROG_HEAD "$* LDA zz; SAA 8\n" PROG_TAIL, 100, "ILL. CHARACTER", &front,
                        &compiled));
    /* a comment ends the line, also over a ";" (IO22); empty instructions are nothing (IO15) */
    CHECK(!compile_says(PROG_HEAD "$* lda n % c; nosuch\n" PROG_TAIL, 100, "ILL. REFERENCE(S)",
                        &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    CHECK(!compile_says(PROG_HEAD "$* ;; lda n ;;\n" PROG_TAIL, 100, "ILL.", &front, &compiled));
    CHECK(compiled == 1);
    /* the same words on the ND-500 are not ND-100 instructions */
    CHECK(compile_says(PROG_HEAD "$* LDA n; AAA 1; STA m\n" PROG_TAIL, 0,
                       "OPERATION   NOT RECOGNIZED", &front, &compiled));
    /* the same program without the line compiles */
    CHECK(!compile_says(PROG_HEAD "  n + 1 =: m\n" PROG_TAIL, 0, "not compiled yet", &front,
                        &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    /* a "$*" line in text a $IF skips is never compiled, so nothing is refused */
    CHECK(!compile_says(PROG_HEAD "$IF FALSE $THEN\n$* W1 := n\n$ENDIF\n  n + 1 =: m\n" PROG_TAIL,
                        0, "not compiled yet", &front, &compiled));
    CHECK(compiled == 1);
}

/* The commands that change what the real compiler makes fail the compile; the ones
 * measured to change nothing, or only debug information, do not. One line per command;
 * the probe behind each is at its case in src/planc/fe/directives.inc, command. */
static void t_commands_that_change_code_fail_the_compile(void)
{
    static const struct
    {
        const char *line;
        int machine;
        int compiles;
    } rows[] = {
        /* ND-500: a module that exports nothing gets no library mark, so the program is
         * compiled (CMD06, CMD28, QG13); the ND-100 still refuses it (CMD11 against CMD12) */
        {"$LIBRARY-MODE ON\n", 0, 1},
        {"$LIBRARY-MODE ON\n", 100, 0},
        {"$LIBRARY-MODE OFF\n", 0, 1},       /* CMD29 */
        {"$MODULE-LIBRARY-MODE ON\n", 0, 0}, /* CMD07 */
        {"$MODULE-LIBRARY-MODE OFF\n", 0, 1},
        {"$REAL-PRECISION 7\n", 0, 1},   /* CMD04: the same object; RD54, RD65 */
        {"$REAL-PRECISION 15\n", 0, 1},  /* RD53, RD56: every REAL is a REAL8 (no REAL here) */
        {"$REAL-PRECISION 7\n", 100, 0}, /* CH04: the effect on PLANC-100 F was not probed */
        {"$REAL-PRECISION\n", 0, 0},     /* CMD27: the real compiler answers "?" and stops */
        {"$DEBUG-MODE ON\n", 0, 1},      /* CMD05: DBG groups only */
        {"$SEPARATE-DATA ON\n", 0, 1},   /* CMD01: the same object */
        {"$SEPARATE-DATA ON\n", 100, 1}, /* CH01, TB1: a two-bank object, built (BUGS.md nd100 D49) */
        {"$SEPARATE-DATA OFF\n", 100, 1},
        {"$ND100-EXTENDED ON\n", 100, 0}, /* CH02: PERT, LEAV */
        {"$ND100-EXTENDED OFF\n", 100, 1},
        {"$CPU-EXTENSION 2\n", 0, 1},              /* CMD03 */
        {"$CPU-EXTENSION\n", 0, 1},                /* CMD13 */
        {"$CPU-EXTENSION 7\n", 0, 0},              /* not measured */
        {"$OPTION ARRAY-INDEX-CHECK ON\n", 0, 1},  /* ND-500: built (OPT1, K4P197) */
        {"$OPTION ARRAY-INDEX-CHECK ON\n", 100, 0}, /* PLANC-100 F not measured */
        {"$OPTION ARRAY-INDEX-CHECK OFF\n", 0, 1}, /* OPT5 */
        {"$OPTION SQ ON\n", 0, 1},                 /* OPT6: a short name is SQUEEZE */
        {"$OPTION SQUEEZE ON\n", 0, 1},            /* OPT2, QG11: the object without it */
        {"$OPTION SQUEEZE\n", 0, 1},               /* OPT8 */
        {"$OPTION SQUEEZE ON\n", 100, 0},          /* PLANC-100 F not measured */
        {"$OPTION OBLIST ON\n", 0, 1},             /* the listing */
        {"$LIST OFF\n", 0, 1},
        {"$EJECT\n", 0, 1} /* CMD09 */
    };
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        char text[600];
        size_t front = 99;
        int compiled = -1;
        int refused;
        snprintf(text, sizeof text, "%s%s  n + 1 =: m\n%s", rows[i].line, PROG_HEAD, PROG_TAIL);
        refused = compile_says(text, rows[i].machine, "not compiled yet: $", &front, &compiled);
        if (front != 0 || compiled != rows[i].compiles || refused == rows[i].compiles)
        {
            printf("    %s    machine %d: %u front-end messages, compiled %d, refused %d\n",
                   rows[i].line, rows[i].machine, (unsigned)front, compiled, refused);
        }
        CHECK(front == 0); /* the front end takes every one of them */
        CHECK(compiled == rows[i].compiles);
        CHECK(refused == !rows[i].compiles);
    }
}

/* $REAL-PRECISION inside a module is COMMAND NOT PERMITTED WITHIN MODULES on the real
 * compiler (probes RD58, RD60), in the data part and inside a routine (RD58 line 22): one
 * message each, from the front end. */
static void t_real_precision_inside_a_module_is_refused(void)
{
    size_t front = 99;
    int compiled = -1;
    CHECK(compile_says("MODULE cmd\n$REAL-PRECISION 15\nINTEGER ARRAY : stack(0:300)\n"
                       "INTEGER : n, m\nPROGRAM : main\n  INISTACK stack\n  20 =: n\n"
                       "$REAL-PRECISION 7\n"
                       "  n + 1 =: m\n  OUTPUT(1,'I4',m)\nENDROUTINE\nENDMODULE\n",
                       0, "COMMAND NOT PERMITTED WITHIN MODULES", &front, &compiled));
    CHECK(front == 2);
    CHECK(compiled == 0);
}

/* Probes the real compiler never finished: it gave its messages and then no summary
 * line, so the big comparison above leaves them out. For these six the list it printed
 * before it stopped is the whole of what ours must say (BUGS.md A6, closed 2026-10-12):
 *   MOD01, MOD06, MOD07   a module whose name is taken: IDENTIFIER ALREADY
 *                         SPECIFIED/DECLARED "<name>" on the MODULE line, MISPLACED
 *                         STATEMENT "ENDMODULE" at its end;
 *   INI02, INI03, INI06   a main program that ends without INISTACK: INISTACK INVOCATION
 *                         MISSING on every statement and on the ENDROUTINE, then
 *                         MISPLACED STATEMENT "ENDMODULE".
 * Never finishing is a fault of PLANC-500 G and is not copied for these: ours ends normally.
 *   FB22, FB23            "INTEGER POINTER" and "INTEGER POINTER t" first in an IF: ILLEGAL
 *                         SYNTAX "<word>", then PLANC-500 G reads through a type word that
 *                         is 0 and traps. This stop IS copied for the compiler (limit 4,
 *                         type_value_operand in parse.c): nothing after the first message.
 *                         The tools (limit 0) read on: t_pointer_stop_is_the_compilers_only. */
static void t_probes_the_real_compiler_never_finished(void)
{
    static const char *const names[] = {"dcl/MOD01", "dcl/MOD06", "dcl/MOD07",
                                        "dcl/INI02", "dcl/INI03", "dcl/INI06",
                                        "dcl/FB22",  "dcl/FB23"};
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        if (strncmp(names[i], "dcl/FB", 6) != 0)
        {
            CHECK(compare_probe_with(names[i], 1, 0, 0) == 1);
        }
        CHECK(compare_probe_with(names[i], 1, 4, 0) == 1);
    }
}

/* An INLINE routine invoked inside the body of an INLINE routine being expanded (parse.c,
 * inline_expand): ILLEGAL INLINE INVOCATION on the line of the outermost invocation, and then
 * neither real compiler finishes (G: ASSERT VIOLATION, F: no summary line). The compiler
 * (limit 4) stops there too, so the real list is the whole of ours, on PLANC-500 G
 * (tests/oracle/dcl) and PLANC-100 F (tests/oracle100-fe). K4P366 is not here: both real
 * compilers give one more message first (MISSING KEYWORD on the ENDROUTINE of the invoking
 * routine) that ours does not (PLAN.md row K4, docs/real-compiler-faults.md). */
static void t_inline_invocation_inside_an_expansion(void)
{
    static const char *const names[] = {"K4P222", "K4P361", "K4P362", "K4P365"};
    size_t i;
    char name[64];
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        snprintf(name, sizeof name, "dcl/%s", names[i]);
        CHECK(compare_probe_with(name, 1, 4, 0) == 1);
        CHECK(compare_probe_in("oracle100-fe", 100, names[i], 1, 4, 0) == 1);
    }
}

/* A ROUTINE heading refused inside a record (parse.c, orphan_heading) and then two routine
 * ends on line 9 for that same routine (parse.c, orphan_end_run): PLANC-100 F stops at the
 * second one with ASSERT VIOLATION AT 136747B and no summary line (traced on nd100x --shell,
 * docs/measurements/k4-routine-levels-2026-12-13.md, third round). The compiler (limit 4)
 * stops there too on the ND-100, so F's list is the whole of ours (tests/oracle100-fe). */
static void t_second_routine_end_of_a_refused_routine_f(void)
{
    static const char *const names[] = {"K4P90", "K4P255", "K4P370", "K4P371", "K4P372"};
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        CHECK(compare_probe_in("oracle100-fe", 100, names[i], 1, 4, 0) == 1);
    }
}

/* The messages of `text` on the ND-500 with max_chained_illegal_characters `limit`: how many,
 * and whether one holds `needle`. */
static size_t messages_at_limit(const char *text, int limit, const char *needle, int *found)
{
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    size_t n;
    size_t i;

    memset(&opt, 0, sizeof opt);
    opt.max_chained_illegal_characters = limit;
    src = planc_source_from_buffer("T", text, strlen(text));
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &n);
    *found = 0;
    for (i = 0; i < n; i++)
    {
        if (strstr(d[i].text, needle))
        {
            *found = 1;
        }
    }
    planc_free(res);
    planc_source_free(src);
    return n;
}

/* FB22 with a later error: the compiler (limit 4) stops after ILLEGAL SYNTAX "END OF
 * STATEMENT" as PLANC-500 G does, the linter and the language server (limit 0) read on and
 * report the later line too (owner decision 2026-10-12, real-compiler-faults.md 4.18). */
static void t_pointer_stop_is_the_compilers_only(void)
{
    static const char text[] = "MODULE fb22\nINTEGER ARRAY : stack(0:300)\nINTEGER : n\n"
                               "PROGRAM : main\nINISTACK stack\n1 =: n\nIF n = 1 THEN\n"
                               "  INTEGER POINTER\n  2 =: n\nENDIF\nnosuch =: n\n"
                               "ENDROUTINE\nENDMODULE\n";
    int found = 0;
    CHECK(messages_at_limit(text, 4, "NOSUCH", &found) == 2); /* the message and ours */
    CHECK(!found);
    CHECK(messages_at_limit(text, 0, "NOSUCH", &found) == 2); /* the message and NOSUCH */
    CHECK(found);
    (void)messages_at_limit(text, 0, "stops here", &found);
    CHECK(!found);
}

/* A type named as the target of a pointer before it is declared (BUGS.md A5): the
 * front end takes it without a message and the pointers made before the TYPE statement
 * see the components afterwards - the lowering can compile "xa.pb.vb" (probes FWD07 and
 * FWD13 print 42 when built by the real compiler). */
static void t_pointer_to_a_type_declared_later(void)
{
    size_t front = 99;
    int compiled = 0;
    CHECK(!compile_says("MODULE m\n"
                        "TYPE ra = RECORD\n  rb POINTER : pb\n  INTEGER : va\nENDRECORD\n"
                        "TYPE rb = RECORD\n  INTEGER : vb\nENDRECORD\n"
                        "INTEGER ARRAY : stack(0:300)\nINTEGER : n\nra : xa\nrb : xb\n"
                        "PROGRAM : main\n  INISTACK stack\n  41 =: xb.vb\n"
                        "  ADDR(xb) =: xa.pb\n  xa.pb.vb + 1 =: n\nENDROUTINE\nENDMODULE\n",
                        0, "not compiled yet", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
}

/* The messages ours gives for a probe, as "line S text | ..." (S = E or W; a message of
 * our own is "line O"). The include files are looked for beside the probe. */
static const char *probe_messages(const char *name)
{
    static char buf[600];
    char path[1024];
    char dir[1024];
    char *text;
    char *slash;
    size_t text_len;
    size_t ndiag;
    size_t i;
    size_t n = 0;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;

    buf[0] = 0;
    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, name);
    text = test_read_file(path, &text_len);
    if (!text)
    {
        return "(probe not found)";
    }
    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/oracle/%s", PLANC_TEST_DATA_DIR, name);
    slash = strrchr(dir, '/');
    if (slash)
    {
        *slash = 0;
    }
    opt.include = test_include;
    opt.include_user = dir;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag && n < sizeof buf - 1; i++)
    {
        n += (size_t)snprintf(buf + n, sizeof buf - n, "%s%u %c %s", i ? " | " : "",
                              (unsigned)d[i].global_line,
                              !d[i].from_compiler                ? 'O'
                              : d[i].severity == PLANC_SEV_ERROR ? 'E'
                                                                 : 'W',
                              d[i].from_compiler ? d[i].text : "(ours)");
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    return buf;
}

/* BUGS.md A8 (closed 2026-10-12): an included file that ends without $EOF ends the whole
 * source; the real compiler never comes back to the including file
 * (docs/measurements/frontend-2026-10-12.md section 7).
 *   PRE09, PRE11  the included file holds the rest of the module: 0 diagnostics from the
 *                 real compiler, the program prints 77 and 5. PRE11 has two lines after
 *                 the $INCLUDE, one of them a declaration outside every module, and
 *                 still gets no message: they are not read.
 *   PRE07, PRE08  the included file ends in the middle of the module: ILLEGAL MODULE
 *                 TERMINATION as the line after its last line, which is line 7 of
 *                 everything read (include on line 3, three lines). The real compiler
 *                 prints that text in its listing and no summary line, so the .diag of
 *                 these two is empty and the list tests above cannot hold them. PRE08's
 *                 file has no line end after its last line; the real listing shows no
 *                 line number for the text there, so only the text is held.
 *   PRE10         the same with $EOF: clean. */
static void t_include_without_eof_ends_the_source(void)
{
    CHECK(strcmp(probe_messages("pre/PRE09"), "") == 0);
    CHECK(strcmp(probe_messages("pre/PRE11"), "") == 0);
    CHECK(strcmp(probe_messages("pre/PRE10"), "") == 0);
    CHECK(strcmp(probe_messages("pre/PRE07"), "7 E ILLEGAL MODULE TERMINATION") == 0);
    CHECK(strstr(probe_messages("pre/PRE08"), " E ILLEGAL MODULE TERMINATION") != NULL);
    CHECK(strchr(probe_messages("pre/PRE08"), '|') == NULL); /* and nothing else */
    if (strcmp(probe_messages("pre/PRE07"), "7 E ILLEGAL MODULE TERMINATION") != 0)
    {
        printf("    pre/PRE07: \"%s\"\n", probe_messages("pre/PRE07"));
    }
    if (probe_messages("pre/PRE11")[0])
    {
        printf("    pre/PRE11: \"%s\"\n", probe_messages("pre/PRE11"));
    }
}

/* ---- the one $INCLUDE name mapping (BUGS.md A12, closed 2026-10-12) ------------------- */

/* A file system for planc_include_find: the paths asked for are written down in order,
 * and a path is "there" when it is one of `have`. The text of a file is its own path. */
typedef struct
{
    const char *have[4];
    char asked[600];
} fake_files;

static char *fake_read(void *ctx, const char *path, size_t *len)
{
    fake_files *ff = ctx;
    size_t i;
    size_t n = strlen(ff->asked);
    snprintf(ff->asked + n, sizeof ff->asked - n, "%s%s", n ? " " : "", path);
    for (i = 0; i < 4 && ff->have[i]; i++)
    {
        if (strcmp(ff->have[i], path) == 0)
        {
            char *copy = malloc(strlen(path) + 1);
            if (copy)
            {
                strcpy(copy, path);
                *len = strlen(path);
            }
            return copy;
        }
    }
    return NULL;
}

static void t_include_names(void)
{
    static const char *const dirs[] = {"own", "lib"};
    char user[64];
    char file[300];
    char found[200];
    char tiny[8];
    char long_name[400];
    fake_files ff;
    planc_source *src;

    /* the parts of a name, in upper case; the default type is SYMB (RM 10695) */
    CHECK(planc_include_split("(tcp-ip)slib:impt", user, sizeof user, file, sizeof file));
    CHECK(strcmp(user, "TCP-IP") == 0 && strcmp(file, "SLIB.IMPT") == 0);
    CHECK(planc_include_split("XMP-B02:DEFS", user, sizeof user, file, sizeof file));
    CHECK(strcmp(user, "") == 0 && strcmp(file, "XMP-B02.DEFS") == 0);
    CHECK(planc_include_split("screen", user, sizeof user, file, sizeof file));
    CHECK(strcmp(user, "") == 0 && strcmp(file, "SCREEN.SYMB") == 0);
    CHECK(planc_include_split("(unclosed", user, sizeof user, file, sizeof file));
    CHECK(strcmp(user, "") == 0 && strcmp(file, "(UNCLOSED.SYMB") == 0);
    /* a name that does not fit is refused, never cut */
    CHECK(!planc_include_split("LONGNAME", user, sizeof user, tiny, sizeof tiny));
    memset(long_name, 'A', sizeof long_name - 1);
    long_name[sizeof long_name - 1] = 0;
    memset(&ff, 0, sizeof ff);
    CHECK(planc_include_find(long_name, dirs, 2, fake_read, &ff, NULL, 0) == NULL);
    CHECK(ff.asked[0] == 0); /* and no file was even tried */

    /* THE USER IS PART OF THE LOOK-UP: two files of one name under two users are two
     * files when the directory has one directory per user */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/A/X.SYMB";
    ff.have[1] = "lib/B/X.SYMB";
    ff.have[2] = "own/X.SYMB";
    src = planc_include_find("(a)x", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "lib/A/X.SYMB") == 0);
    CHECK(src != NULL && strcmp(planc_source_name(src), "lib/A/X.SYMB") == 0);
    CHECK(strcmp(ff.asked, "own/A/X.SYMB lib/A/X.SYMB") == 0);
    planc_source_free(src);
    memset(&ff.asked, 0, sizeof ff.asked);
    src = planc_include_find("(B)X", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "lib/B/X.SYMB") == 0);
    planc_source_free(src);
    /* a user that has no directory: the plain directories, in the order given */
    memset(&ff.asked, 0, sizeof ff.asked);
    src = planc_include_find("(C)X", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "own/X.SYMB") == 0);
    CHECK(strcmp(ff.asked, "own/C/X.SYMB lib/C/X.SYMB own/X.SYMB") == 0);
    planc_source_free(src);

    /* no user: the directories themselves first, then SYSTEM in each (where SINTRAN
     * looks: the own user, then SYSTEM) */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/SYSTEM/Y.DEFS";
    src = planc_include_find("y:defs", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "lib/SYSTEM/Y.DEFS") == 0);
    CHECK(strcmp(ff.asked, "own/Y.DEFS lib/Y.DEFS own/SYSTEM/Y.DEFS lib/SYSTEM/Y.DEFS") == 0);
    planc_source_free(src);
    /* nowhere: NULL */
    memset(&ff, 0, sizeof ff);
    CHECK(planc_include_find("nosuch", dirs, 2, fake_read, &ff, NULL, 0) == NULL);

    /* THE MEASURED RULES (tests/oracle-include/RESULTS.txt, both compilers; the same files under
     * the same users): a name with a user is looked for in that user's directory and nowhere
     * else - not under SYSTEM (IA2), not under the user who compiles (IA3), not under another
     * user (IA4) */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/SYSTEM/IA2.SYMB";
    CHECK(planc_include_find("(ANNA)IA2", dirs, 2, fake_read, &ff, NULL, 0) == NULL);
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/KARI/IA4.SYMB";
    CHECK(planc_include_find("(ANNA)IA4", dirs, 2, fake_read, &ff, NULL, 0) == NULL);
    /* the user's file wins over the one under SYSTEM (IA5) */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/SYSTEM/IA5.SYMB";
    ff.have[1] = "lib/ANNA/IA5.SYMB";
    src = planc_include_find("(ANNA)IA5", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "lib/ANNA/IA5.SYMB") == 0);
    planc_source_free(src);
    /* a name without a user: the own directory before SYSTEM (IB4), and a file under another
     * user is not seen (IB3) */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/SYSTEM/IB4.SYMB";
    ff.have[1] = "lib/IB4.SYMB";
    src = planc_include_find("IB4", dirs, 2, fake_read, &ff, found, sizeof found);
    CHECK(src != NULL && strcmp(found, "lib/IB4.SYMB") == 0);
    planc_source_free(src);
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "lib/ANNA/IB3.SYMB";
    CHECK(planc_include_find("IB3", dirs, 2, fake_read, &ff, NULL, 0) == NULL);
    /* no type written: the type is SYMB and no other (IC4: a file IC4:DEFS is not taken) */
    memset(&ff, 0, sizeof ff);
    ff.have[0] = "own/IC4.DEFS";
    CHECK(planc_include_find("IC4", dirs, 2, fake_read, &ff, NULL, 0) == NULL);
}

/* BUGS.md A2: what the real compiler packs by BITS is laid out as measured (layout_record
 * and bit_array_bytes in src/planc/fe/layout.inc) and the code that reaches a bit is not built:
 * a statement that uses a component of some bits, or an element of a row of bits, is
 * refused by name, and one that only uses the components the real compiler reaches as
 * plain bytes compiles. Until 2026-10-12 all of it was compiled with a wrong size (four
 * bytes for a BOOLEAN in a packed record or a packed array). BUGS.md A3: a set whose
 * range starts at 1 has its measured size and every use is refused (probe SET02). The
 * front end takes all of them: they are correct PLANC. */
static void t_packed_by_bits_is_refused(void)
{
    static const struct
    {
        const char *decl;
        const char *use;
        int compiles;
    } rows[] = {
        /* whole bytes: laid out without gaps and compiled (GEN02, PKD01) */
        {"TYPE r1 = RECORD PACKED\n  INTEGER1 : a1\n  INTEGER : b1\nENDRECORD\nr1 : v\n",
         "  5 =: v.b1\n  v.b1 =: m\n", 1},
        {"INTEGER1 ARRAY PACKED : v(1:4)\n", "  5 =: v(2)\n  v(2) =: m\n", 1},
        /* bits: a read and a plain store are built for the ND-500 since 2026-10-13
         * (src/planc/be-nd500/packed.inc; probes PKR06, PKR07, PKA02, PKA03) */
        {"TYPE r2 = RECORD PACKED\n  INTEGER1 : a2\n  BOOLEAN : b2\nENDRECORD\nr2 : v\n",
         "  TRUE =: v.b2\n", 1},
        /* the INTEGER1 in front of the BOOLEAN is a plain byte (probe T0903: BY2 =:
         * R.0B:S), and so are the four 8-bit ranges of ND's SLinaddr (probe PKR05) */
        {"TYPE r6 = RECORD PACKED\n  INTEGER1 : a6\n  BOOLEAN : b6\nENDRECORD\nr6 : v\n",
         "  5 =: v.a6\n  v.a6 =: m\n", 1},
        {"TYPE u7 = INTEGER RANGE (0:255)\nTYPE r7 = RECORD PACKED\n  u7 : a7, b7\n"
         "  INTEGER RANGE (0:37777777777B) : l7 = a7\nENDRECORD\nr7 : v\n",
         "  5 =: v.b7\n  0 =: v.l7\n", 1},
        /* 16 bits that share their place with 8: PLANC-500 G reads them one byte off
         * (probe PKR05); ours reads the two bytes the manual means since 2026-10-13 - a
         * written difference, BUGS.md A18 */
        {"TYPE u8 = INTEGER RANGE (0:255)\nTYPE r8 = RECORD PACKED\n  u8 : a8, b8\n"
         "  INTEGER RANGE (0:65535) : w8 = a8\nENDRECORD\nr8 : v\n",
         "  v.w8 =: m\n", 1},
        /* some bits that share their place with another component: not measured, no
         * place, refused (BUGS.md A18) */
        {"TYPE u8 = INTEGER RANGE (0:255)\nTYPE r8 = RECORD PACKED\n  u8 : a8, b8\n"
         "  INTEGER RANGE (0:7) : w8 = a8\nENDRECORD\nr8 : v\n",
         "  v.w8 =: m\n", 0},
        /* a negative lowest value and a highest value with more binary digits: the real
         * compiler adds a sign bit and holds the range right (probe PKW03); built */
        {"TYPE r9 = RECORD PACKED\n  INTEGER RANGE (-1:2) : a9\nENDRECORD\nr9 : v\n",
         "  -1 =: v.a9\n  v.a9 =: m\n", 1},
        {"TYPE r9 = RECORD PACKED\n  INTEGER RANGE (-100:128) : a9\nENDRECORD\nr9 : v\n",
         "  -100 =: v.a9\n  v.a9 =: m\n", 1},
        /* a whole row of bits as an argument compiles (the chat programs: MON3) */
        {"BOOLEAN ARRAY PACKED : v(0:127)\n"
         "ROUTINE VOID,VOID (BOOLEAN ARRAY PACKED) : take(a)\nENDROUTINE\n",
         "  take(v)\n", 1},
        {"TYPE r3 = RECORD PACKED\n  INTEGER RANGE (0:7) : a3\nENDRECORD\nr3 : v\n",
         "  5 =: v.a3\n  v.a3 + 1 =: m\n", 1},
        /* a range the real compiler gives too few bits, (-1:1): refused until 2026-12-19;
         * now laid out and compiled with G's width and a warning (BUGS.md A19) - the case
         * layout.packed_short_range_warns */
        {"TYPE c4 = ENUMERATION (red, green)\n"
         "TYPE r4 = RECORD PACKED\n  c4 : a4\nENDRECORD\nr4 : v\n",
         "  green =: v.a4\n", 1},
        {"BOOLEAN ARRAY PACKED : v(1:16)\n", "  TRUE =: v(3)\n", 1},
        {"BITS : v(0:15)\n", "  TRUE =: v(3)\n  IF v(m) THEN 1 =: m ENDIF\n", 1},
        /* a set from 1 on is laid out and worked as one from 0 on (BUGS.md A3; probes SL01
         * to SL12) */
        {"TYPE s5 = INTEGER RANGE (1:20) SET\ns5 : v\n", "  IF 3 IN v THEN 1 =: m ENDIF\n", 1}};
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        char text[900];
        size_t front = 99;
        int compiled = -1;
        int refused;
        snprintf(text, sizeof text,
                 "MODULE m\n%sINTEGER ARRAY : stack(0:300)\nINTEGER : n, m\n"
                 "PROGRAM : main\n  INISTACK stack\n%sENDROUTINE\nENDMODULE\n",
                 rows[i].decl, rows[i].use);
        refused = compile_says(text, 0, "not compiled yet", &front, &compiled);
        if (front != 0 || compiled != rows[i].compiles || refused == rows[i].compiles)
        {
            printf("    %s    %u front-end messages, compiled %d, refused %d\n", rows[i].decl,
                   (unsigned)front, compiled, refused);
        }
        CHECK(front == 0);
        CHECK(compiled == rows[i].compiles);
        CHECK(refused == !rows[i].compiles);
    }
}

/* BUGS.md A19 (owner 2026-12-19): a range with a negative bound in a RECORD PACKED whose
 * values PLANC-500 G's width cannot all hold gets that width on the ND-500 and a WARNING of
 * ours that says how many bits; the program compiles. The ND-100 (PLANC-100 F not measured
 * for it) and the host back end refuse it by name. */
static void t_packed_short_range_warns(void)
{
    static const char text[] =
        "MODULE m\nTYPE r9 = RECORD PACKED\n  BOOLEAN : x9\n  INTEGER RANGE (-1:1) : a9\n"
        "  BOOLEAN : z9\nENDRECORD\nTYPE r10 = RECORD PACKED\n"
        "  INTEGER RANGE (-1000:1000) : a10\nENDRECORD\nr9 : v\nr10 : w\n"
        "INTEGER ARRAY : stack(0:300)\nINTEGER : m\n"
        "PROGRAM : main\n  INISTACK stack\n  1 =: v.a9\n  v.a9 =: m\n  5 =: w.a10\n"
        "ENDROUTINE\nENDMODULE\n";
    static const char right[] = /* (-2:1) fits its 2 bits: no warning */
        "MODULE m\nTYPE r9 = RECORD PACKED\n  INTEGER RANGE (-2:1) : a9\nENDRECORD\nr9 : v\n"
        "INTEGER ARRAY : stack(0:300)\nINTEGER : m\n"
        "PROGRAM : main\n  INISTACK stack\n  1 =: v.a9\nENDROUTINE\nENDMODULE\n";
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    const ir_unit *unit;
    size_t n = 0;
    size_t i;
    int warned_1 = 0;
    int warned_10 = 0;
    size_t front = 99;
    int compiled = -1;
    const char *why = NULL;
    char *c;

    /* ND-500 layout: two warnings, one per range, on the line of the range; compiled */
    memset(&opt, 0, sizeof opt);
    src = planc_source_from_buffer("T", text, strlen(text));
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &n);
    for (i = 0; i < n; i++)
    {
        if (n != 2)
        {
            printf("    [%u] line %u: %s\n", (unsigned)d[i].severity, (unsigned)d[i].line,
                   d[i].text);
        }
        if (d[i].id == PLANC_D_PACKED_RANGE_SHORT && d[i].severity == PLANC_SEV_WARNING &&
            !d[i].from_compiler)
        {
            warned_1 += d[i].line == 4 && strstr(d[i].text, "(-1:1)") &&
                        strstr(d[i].text, " 1 bit") && strstr(d[i].text, "PLANC-500");
            warned_10 += d[i].line == 8 && strstr(d[i].text, "(-1000:1000)") &&
                         strstr(d[i].text, " 10 bits");
        }
    }
    CHECK(n == 2);
    CHECK(warned_1 == 1);
    CHECK(warned_10 == 1);
    unit = planc_lower(res);
    CHECK(unit != NULL);
    /* the host back end: refused by name */
    c = unit ? c_emit(unit, NULL, &why) : NULL;
    CHECK(c == NULL);
    CHECK(why != NULL && strstr(why, "range") != NULL);
    free(c);
    planc_free(res);
    planc_source_free(src);

    /* a range its bits hold: no message */
    CHECK(!compile_says(right, 0, "bit", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);

    /* ND-100: refused, no layout */
    CHECK(!compile_says(text, 100, "PLANC-500", &front, &compiled));
    CHECK(compiled == 0);
}

/* BUGS.md A20 and A19 on the ND-100 (owner 2026-12-04: the real compiler's width and read
 * on the ND targets). INTEGER1 ARRAY PACKED is laid out and reached as BYTES (probe
 * tests/oracle100 PKN3), BYTES "= other" over its whole words too; a range whose highest
 * value has more binary digits than the size of its lowest one gets the added sign bit
 * (PKN4, PKN8). A range PLANC-100 F gives too few bits stays refused (PKN4: (-1:1)). */
static void t_packed_nd100_int1_and_signed_ranges(void)
{
    static const struct
    {
        const char *decl;
        const char *use;
        int compiles;
    } rows[] = {
        {"INTEGER1 ARRAY PACKED : v(1:4)\n", "  -2 =: v(4)\n  v(4) =: m\n", 1},
        {"INTEGER1 ARRAY PACKED : v(1:4)\nBYTES : x(0:5) = v\n", "  x(1) =: m\n", 1},
        {"TYPE r9 = RECORD PACKED\n  INTEGER RANGE (-1:2) : a9\nENDRECORD\nr9 : v\n",
         "  -1 =: v.a9\n  v.a9 =: m\n", 1},
        {"TYPE r9 = RECORD PACKED\n  INTEGER RANGE (-100:128) : a9\nENDRECORD\nr9 : v\n",
         "  128 =: v.a9\n  v.a9 =: m\n", 1},
        {"TYPE r9 = RECORD PACKED\n  INTEGER RANGE (-1:1) : a9\nENDRECORD\nr9 : v\n",
         "  1 =: v.a9\n", 0},
        /* an enumeration ARRAY PACKED: size (PKL1) and code (tests/oracle100 PKQR, PKQS)
         * measured, built as BYTES */
        {"TYPE c4 = ENUMERATION (red, green)\nc4 ARRAY PACKED : v(1:4)\n", "  green =: v(2)\n",
         1}};
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        char text[900];
        size_t front = 99;
        int compiled = -1;
        snprintf(text, sizeof text,
                 "MODULE m\n%sINTEGER ARRAY : stack(0:300)\nINTEGER : n, m\n"
                 "PROGRAM : main\n  INISTACK stack\n%sENDROUTINE\nENDMODULE\n",
                 rows[i].decl, rows[i].use);
        (void)compile_says(text, 100, "not compiled yet", &front, &compiled);
        if (front != 0 || compiled != rows[i].compiles)
        {
            printf("    %s    %u front-end messages, compiled %d\n", rows[i].decl,
                   (unsigned)front, compiled);
        }
        CHECK(front == 0);
        CHECK(compiled == rows[i].compiles);
    }
}

/* The table of messages (src/planc/fe/messages.c, plan C16): one entry for each id, unique codes
 * PLANC001 ..., and every message the front end gives on the probes has an entry. */
static void t_message_table(void)
{
    size_t n;
    size_t i;
    size_t j;
    size_t checked = 0;
    const planc_message *tab = planc_messages(&n);
    char path[1024];
    char line[512];
    FILE *m;

    CHECK(n >= 50);
    for (i = 0; i < n; i++)
    {
        CHECK(strlen(tab[i].code) == 8 && strncmp(tab[i].code, "PLANC", 5) == 0);
        CHECK(tab[i].real[0] != 0 && tab[i].plain[0] != 0);
        for (j = i + 1; j < n; j++)
        {
            CHECK(tab[i].id != tab[j].id);
            CHECK(strcmp(tab[i].code, tab[j].code) != 0);
        }
    }
    snprintf(path, sizeof path, "%s/oracle/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
    {
        return;
    }
    while (fgets(line, sizeof line, m))
    {
        char *text;
        size_t text_len;
        size_t k;
        size_t ndiag;
        planc_options opt;
        planc_source *src;
        planc_result *res;
        const planc_diag *d;
        line[strcspn(line, " \t\r\n")] = 0;
        if (!line[0] || line[0] == '#')
        {
            continue;
        }
        snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, line);
        text = test_read_file(path, &text_len);
        if (!text)
        {
            continue;
        }
        memset(&opt, 0, sizeof opt);
        {
            char dir[1024];
            char *slash;
            snprintf(dir, sizeof dir, "%s/oracle/%s", PLANC_TEST_DATA_DIR, line);
            slash = strrchr(dir, '/');
            if (slash)
            {
                *slash = 0;
            }
            opt.include = test_include;
            opt.include_user = dir;
            src = planc_source_from_buffer(line, text, text_len);
            res = planc_analyse(src, &opt);
        }
        d = planc_diagnostics(res, &ndiag);
        for (k = 0; k < ndiag; k++)
        {
            const planc_message *e = planc_message_of(d[k].id);
            if (e == NULL)
            {
                printf("    %s: message id %d has no entry in the table\n", line, (int)d[k].id);
                ptest_failed_checks++;
            }
            else if (d[k].from_compiler && e->real[0] != '(')
            {
                /* the text written where the message is made starts as the table's form does:
                 * the form up to its first quote with a <...> in it */
                char head[160];
                const char *cut = strstr(e->real, "\"<");
                size_t hl = cut ? (size_t)(cut - e->real) : strlen(e->real);
                while (hl && e->real[hl - 1] == ' ')
                {
                    hl--;
                }
                if (hl >= sizeof head)
                {
                    hl = sizeof head - 1;
                }
                memcpy(head, e->real, hl);
                head[hl] = 0;
                if (strncmp(d[k].text, head, hl) != 0)
                {
                    printf("    %s: message text \"%s\" does not start as the table's form \"%s\" "
                           "(%s)\n",
                           line, d[k].text, e->real, e->code);
                    ptest_failed_checks++;
                }
            }
            checked++;
        }
        planc_free(res);
        planc_source_free(src);
        free(text);
    }
    fclose(m);
    printf("    message table: %u entries, %u messages of the probes found in it\n", (unsigned)n,
           (unsigned)checked);
    CHECK(checked >= 500);
}

/* The form of the entry `name` (PLANC_D_...) in the source of messages.c, copied to form;
 * 0 when messages.c has no entry of that name. */
static int form_of(const char *table_src, const char *name, size_t name_len, char *form,
                   size_t n)
{
    const char *at = table_src;
    while ((at = strstr(at, "{PLANC_D_")) != NULL)
    {
        const char *q;
        size_t k = 0;
        at++;
        if (strncmp(at, name, name_len) != 0 || at[name_len] != ',')
        {
            continue;
        }
        /* the first string is the code, the second the form */
        q = strchr(at, '"');
        q = q ? strchr(q + 1, '"') : NULL;
        q = q ? strchr(q + 1, '"') : NULL;
        if (!q)
        {
            return 0;
        }
        for (q++; *q && *q != '"' && k + 1 < n; q++)
        {
            if (*q == '\\' && q[1])
            {
                q++;
            }
            form[k++] = *q;
        }
        form[k] = 0;
        return 1;
    }
    return 0;
}

/* Plan C16: the table is the only place a text of the real compiler is written. Reads every
 * .c and .inc of src/planc/fe and fails on
 *   - a message call that gives a text in quotes right behind its PLANC_D_ id (diag_at,
 *     error_text, command_error, ...), or behind "id, 1, <token>," of fe_diag;
 *   - planc_message_text(PLANC_D_x) for a form that has a <...> in it (the <...> would be
 *     printed as it stands).
 * Allowed: the ids whose form is a remark in brackets (texts of our own), and fe_diag with
 * from_compiler 0 (a refusal in our words). */
static void t_only_the_table_writes_texts(void)
{
    char dir[1024];
    char path[1400];
    char *table_src;
    size_t len;
    size_t files = 0;
    size_t ids = 0;
    DIR *d;
    struct dirent *e;

    snprintf(dir, sizeof dir, "%s/../src/planc/fe", PLANC_TEST_DATA_DIR);
    snprintf(path, sizeof path, "%s/messages.c", dir);
    table_src = test_read_file(path, &len);
    CHECK(table_src != NULL);
    d = opendir(dir);
    CHECK(d != NULL);
    if (!table_src || !d)
    {
        free(table_src);
        if (d)
        {
            closedir(d);
        }
        return;
    }
    while ((e = readdir(d)) != NULL)
    {
        size_t nl = strlen(e->d_name);
        char *src;
        const char *at;
        if (strcmp(e->d_name, "messages.c") == 0 ||
            !((nl > 2 && strcmp(e->d_name + nl - 2, ".c") == 0) ||
              (nl > 4 && strcmp(e->d_name + nl - 4, ".inc") == 0)))
        {
            continue;
        }
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        src = test_read_file(path, &len);
        CHECK(src != NULL);
        if (!src)
        {
            continue;
        }
        files++;
        for (at = strstr(src, "PLANC_D_"); at; at = strstr(at + 1, "PLANC_D_"))
        {
            const char *name = at;
            const char *q = at + 8;
            size_t name_len;
            char form[256];
            int from_compiler = 1;
            int is_text_call = at - src >= 19 && strncmp(at - 19, "planc_message_text(", 19) == 0;
            int is_text_for =
                at - src >= 23 && strncmp(at - 23, "planc_message_text_for(", 23) == 0;
            /* msg_word(PLANC_D_x, "word") (parse.c) gives the word put in, not a text */
            int is_word = at - src >= 9 && strncmp(at - 9, "msg_word(", 9) == 0;
            while ((*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9') || *q == '_')
            {
                q++;
            }
            name_len = (size_t)(q - name);
            if (is_word)
            {
                continue;
            }
            if ((is_text_call || is_text_for) &&
                form_of(table_src, name, name_len, form, sizeof form))
            {
                ids++;
                if (strchr(form, '<'))
                {
                    printf("    %s: planc_message_text of %.*s, whose form \"%s\" has a <...>\n",
                           e->d_name, (int)name_len, name, form);
                    ptest_failed_checks++;
                }
                continue;
            }
            /* behind the id: ", " then the text, or fe_diag's ", 0|1, <token>, " */
            while (*q == ' ' || *q == '\n' || *q == '\t' || *q == ',')
            {
                q++;
            }
            if ((*q == '0' || *q == '1') && (q[1] == ',' || q[1] == ' '))
            {
                from_compiler = *q == '1';
                q++;
                while (*q == ' ' || *q == ',')
                {
                    q++;
                }
                while (*q && *q != ',' && *q != '(' && *q != ')' && *q != ';')
                {
                    q++;
                }
                while (*q == ' ' || *q == '\n' || *q == '\t' || *q == ',')
                {
                    q++;
                }
            }
            if (*q != '"' || !from_compiler)
            {
                continue;
            }
            ids++;
            if (!form_of(table_src, name, name_len, form, sizeof form) || form[0] != '(')
            {
                const char *eol = strchr(q, '\n');
                printf("    %s: %.*s is given a text in quotes: %.*s\n", e->d_name,
                       (int)name_len, name, eol ? (int)(eol - q) : 60, q);
                ptest_failed_checks++;
            }
        }
        free(src);
    }
    closedir(d);
    free(table_src);
    printf("    %u source files read, %u message calls with a text checked\n", (unsigned)files,
           (unsigned)ids);
    CHECK(files >= 10);
}

const ptest_case diag_text_cases[] = {
    {"layout.packed_by_bits_is_refused", t_packed_by_bits_is_refused},
    {"layout.packed_short_range_warns", t_packed_short_range_warns},
    {"layout.packed_nd100_int1_and_signed_ranges", t_packed_nd100_int1_and_signed_ranges},
    {"include.one_name_mapping_keeps_the_user", t_include_names},
    {"include.without_eof_ends_the_source", t_include_without_eof_ends_the_source},
    {"diag_text.probes_the_real_compiler_never_finished",
     t_probes_the_real_compiler_never_finished},
    {"diag_text.inline_invocation_inside_an_expansion", t_inline_invocation_inside_an_expansion},
    {"diag_text.second_routine_end_of_a_refused_routine_f",
     t_second_routine_end_of_a_refused_routine_f},
    {"diag_text.pointer_stop_is_the_compilers_only", t_pointer_stop_is_the_compilers_only},
    {"types.pointer_to_a_type_declared_later", t_pointer_to_a_type_declared_later},
    {"diag_text.messages_match_planc100_for_the_commands", t_texts_match_planc100},
    {"diag_text.messages_match_tutorial_without_output", t_texts_match_tutorial},
    {"commands.inline_assembly_fails_the_compile", t_inline_assembly_fails_the_compile},
    {"commands.what_changes_code_fails_the_compile", t_commands_that_change_code_fail_the_compile},
    {"commands.real_precision_inside_a_module_is_refused",
     t_real_precision_inside_a_module_is_refused},
    {"diag_text.messages_match_planc500_word_for_word", t_texts_match},
    {"diag_text.messages_match_with_the_compilers_limit_of_4", t_texts_match_limit_4},
    {"diag_text.chain_limit_4_is_the_real_compilers_list", t_chain_limit_as_the_real_compiler},
    {"diag_text.chain_no_limit_reports_every_illegal_character", t_chain_no_limit_reports_all},
    {"diag_text.chain_limit_is_a_switch", t_chain_limit_is_a_switch},
    {"diag_text.order_check_agrees_with_the_parser", t_order_check_agrees},
    {"messages.every_id_has_one_entry", t_message_table},
    {"messages.only_the_table_writes_texts", t_only_the_table_writes_texts},
    {NULL, NULL}};
