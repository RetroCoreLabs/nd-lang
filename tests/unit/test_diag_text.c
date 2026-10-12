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

#include <stdlib.h>

static int is_open(const char *open_list, const char *name)
{
    const char *p = open_list;
    size_t n = strlen(name);
    while (p && *p) {
        if (strncmp(p, name, n) == 0 && (p[n] == ' ' || p[n] == '\n' || p[n] == '\r' || !p[n]))
            return 1;
        p = strchr(p, '\n');
        if (p)
            p++;
    }
    return 0;
}

/* Renders one real message line as "line S text" (S = E or W). Returns 0 for other lines. */
static int golden_line(const char *line, char *out, size_t cap)
{
    const char *stars = strstr(line, "*** ");
    const char *dash;
    if (!stars)
        return 0;
    dash = strstr(stars, " - ");
    if (!dash)
        return 0;
    snprintf(out, cap, "%d %c %s", atoi(line), stars[4] == 'E' ? 'E' : 'W', dash + 3);
    return 1;
}

/* `limit` is planc_options.max_chained_illegal_characters. `need_summary`: 1 = a probe
 * the real compiler did not finish is not compared (-1 is returned). `root` is the folder
 * of the probes under tests/ ("oracle": PLANC-500 G; "oracle100-fe": PLANC-100 F) and
 * `machine` the compiler ours is asked to be: 0 (the ND-500) or 100. */
static int compare_probe_in(const char *root, int machine, const char *name, int report,
                            int limit, int need_summary)
{
    char path[1024], dir[1024], want[256], got[256];
    char *text, *diag, *slash;
    size_t text_len, diag_len, ndiag, i = 0;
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
    if (!text || !diag) {
        free(text);
        free(diag);
        return -1;
    }
    if (need_summary && !strstr(diag, "LINES COMPILED")) { /* the real compiler never finished */
        free(text);
        free(diag);
        return -1;
    }
    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/%s/%s", PLANC_TEST_DATA_DIR, root, name);
    slash = strrchr(dir, '/');
    if (slash)
        *slash = 0;
    opt.include = test_include;
    opt.include_user = dir;
    opt.max_chained_illegal_characters = limit;
    opt.target_machine = machine;
    opt.data_layout = machine;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);

    for (p = diag; *p;) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[256];
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        if (golden_line(line, want, sizeof want)) {
            while (i < ndiag && !d[i].from_compiler)
                i++;
            if (i < ndiag)
                snprintf(got, sizeof got, "%u %c %s", (unsigned)d[i].global_line,
                         d[i].severity == PLANC_SEV_ERROR ? 'E' : 'W', d[i].text);
            else
                strcpy(got, "(nothing)");
            if (strcmp(got, want) != 0) {
                if (report && same)
                    printf("    %s: real \"%s\"\n    %*s  ours \"%s\"\n", name, want,
                           (int)strlen(name), "", got);
                same = 0;
            }
            if (i < ndiag)
                i++;
        }
        if (!eol)
            break;
        p = eol + 1;
    }
    while (i < ndiag && !d[i].from_compiler)
        i++;
    if (i < ndiag) {
        if (report && same)
            printf("    %s: we report one more: \"%u %s\"\n", name,
                   (unsigned)d[i].global_line, d[i].text);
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
    size_t text_len, ndiag, i;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;
    int n = 0;

    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, name);
    text = test_read_file(path, &text_len);
    if (!text)
        return -1;
    memset(&opt, 0, sizeof opt);
    opt.max_chained_illegal_characters = limit;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
        n += d[i].id == PLANC_D_ILLEGAL_CHARACTER;
    planc_free(res);
    planc_source_free(src);
    free(text);
    return n;
}

/* The limit the compiler driver sets: after the fourth ILLEGAL CHARACTER in a row the
 * real compiler prints nothing more and never gets to its summary line (probes LEX48,
 * LEX65, LEX66). With the limit 4 our list is the real list, message for message, and
 * ends where the real one ends. LEX69 has five such errors with good statements between
 * them: all five are reported.
 *
 * Going quiet after four looks like a fault of PLANC-500 G, not a rule of the language.
 * The owner decided on 2026-10-12 that the compiler copies it by default and the tools do
 * not (PLAN.md, "Decided by Ronny", item 2; docs/measurements/lexer-2026-10-11.md, last
 * section). 4 here is what src/driver/plancc.c sets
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

/* The limit is a number, not a switch: other values cut at their own place. */
static void t_chain_limit_other_values(void)
{
    CHECK(count_messages("lex/LEX65", 1) == 1);
    CHECK(count_messages("lex/LEX65", 2) == 2);
    CHECK(count_messages("lex/LEX65", 5) == 5);
    CHECK(count_messages("lex/LEX65", 6) == 6);
    CHECK(count_messages("lex/LEX65", 7) == 6);
    /* LEX69: one error, then good statements - a limit of 1 stops at the first */
    CHECK(count_messages("lex/LEX69", 1) == 1);
    CHECK(count_messages("lex/LEX69", 2) == 5);
}

static void t_texts_match_with(int limit)
{
    char path[1024], name[256];
    char *open_list;
    size_t open_len;
    FILE *m;
    int compared = 0, open = 0;

    snprintf(path, sizeof path, "%s/oracle/TEXT-OPEN", PLANC_TEST_DATA_DIR);
    open_list = test_read_file(path, &open_len);
    CHECK(open_list != NULL);
    snprintf(path, sizeof path, "%s/oracle/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m || !open_list) {
        free(open_list);
        return;
    }
    while (fgets(name, sizeof name, m)) {
        int listed, same;
        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
            continue;
        listed = is_open(open_list, name);
        same = compare_probe(name, !listed, limit);
        if (same < 0)
            continue;
        if (listed) {
            open++;
            if (same) {
                printf("    %s matches now: take it out of tests/oracle/TEXT-OPEN\n", name);
                ptest_failed_checks++;
            }
        } else {
            compared++;
            if (!same)
                ptest_failed_checks++;
        }
    }
    fclose(m);
    free(open_list);
    /* The 50 below is not a count of failures that are put up with: every probe that
     * differs has already failed the test above. It only catches a run in which the
     * MANIFEST or the probe files were not found and next to nothing was compared, which
     * would otherwise look like a pass. */
    printf("    message texts (limit %d): %d probes match word for word, %d still open\n",
           limit, compared, open);
    CHECK(compared >= 50);
}

/* The whole list twice: as the linter and the language server see a source (no limit),
 * and as the compiler driver does (limit 4). Every probe that the real compiler finished
 * must match under both; tests/oracle/TEXT-OPEN is the same list for both. */
static void t_texts_match(void) { t_texts_match_with(0); }
static void t_texts_match_limit_4(void) { t_texts_match_with(4); }

/* The front-end probes of PLANC-100 F (tests/oracle100-fe/MANIFEST; made with
 * tools/oracle/run-probes100.sh): the compiler commands, which the two real compilers do
 * not answer alike - "$ND100-EXTENDED" is a command of PLANC-100 and INVALID COMMAND on
 * the ND-500, "$CPU-EXTENSION" the other way round (docs/measurements/
 * commands-2026-10-12.md). Ours is asked to be the ND-100 compiler (target_machine and
 * data_layout 100) and every listed probe must match word for word: there is no open list
 * for this folder. A probe that cannot match is not put into its MANIFEST and is named in
 * BUGS.md instead (CH17: a mistake inside a "$*" line, which needs the inline assembler). */
static void t_texts_match_planc100(void)
{
    char path[1024], name[256];
    FILE *m;
    int compared = 0;

    snprintf(path, sizeof path, "%s/oracle100-fe/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
        return;
    while (fgets(name, sizeof name, m)) {
        int same;
        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
            continue;
        same = compare_probe_in("oracle100-fe", 100, name, 1, 0, 1);
        CHECK(same == 1);
        compared += same == 1;
    }
    fclose(m);
    printf("    message texts, PLANC-100 F: %d probes match word for word\n", compared);
    CHECK(compared >= 18);       /* the list was found and read, as the 50 above */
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
    size_t n, i;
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
        if (needle && strstr(d[i].text, needle))
            found = 1;
    planc_free(res);
    planc_source_free(src);
    return found;
}

#define PROG_HEAD "MODULE cmd\nINTEGER ARRAY : stack(0:300)\nINTEGER : n, m\n" \
                  "PROGRAM : main\n  INISTACK stack\n  20 =: n\n"
#define PROG_TAIL "  OUTPUT(1,'I4',m)\nENDROUTINE\nENDMODULE\n"

/* BUGS.md A1 (closed 2026-10-12). A "$*" line used to be dropped without a word: the
 * program compiled and did something else. Now the front end takes the line as the real
 * compilers do (tutorial program ch16/T1605, probes ASM1, ASM3; PLANC-100 F: CH11) - no
 * message, so the linter and the language server stay quiet - and the COMPILE fails by
 * name. Outside a routine the line is the real compilers' MISPLACED STATEMENT "" (probes
 * ASM2, ASM5, CH16), which the word-for-word cases above hold. */
static void t_inline_assembly_fails_the_compile(void)
{
    size_t front = 99;
    int compiled = 1;

    CHECK(compile_says(PROG_HEAD "$* W1 := n; W1 + 1; W1 =: m\n" PROG_TAIL, 0,
                       "not compiled yet: an inline assembly line ($*)", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 0);
    CHECK(compile_says(PROG_HEAD "$* LDA n; AAA 1; STA m\n" PROG_TAIL, 100,
                       "not compiled yet: an inline assembly line ($*)", &front, &compiled));
    CHECK(front == 0);
    CHECK(compiled == 0);
    /* the same program without the line compiles */
    CHECK(!compile_says(PROG_HEAD "  n + 1 =: m\n" PROG_TAIL, 0, "not compiled yet", &front,
                        &compiled));
    CHECK(front == 0);
    CHECK(compiled == 1);
    /* a "$*" line in text a $IF skips is never compiled, so nothing is refused */
    CHECK(!compile_says(PROG_HEAD "$IF FALSE $THEN\n$* W1 := n\n$ENDIF\n  n + 1 =: m\n"
                        PROG_TAIL, 0, "not compiled yet", &front, &compiled));
    CHECK(compiled == 1);
}

/* The commands that change what the real compiler makes fail the compile; the ones
 * measured to change nothing, or only debug information, do not. One line per command;
 * the probe behind each is at its case in src/fe/directives.inc, command. */
static void t_commands_that_change_code_fail_the_compile(void)
{
    static const struct { const char *line; int machine; int compiles; } rows[] = {
        { "$LIBRARY-MODE ON\n",            0,   0 },   /* CMD11 against CMD12 */
        { "$LIBRARY-MODE OFF\n",           0,   1 },   /* CMD29 */
        { "$MODULE-LIBRARY-MODE ON\n",     0,   0 },   /* CMD07 */
        { "$MODULE-LIBRARY-MODE OFF\n",    0,   1 },
        { "$REAL-PRECISION 7\n",           0,   0 },   /* RM 11039 */
        { "$DEBUG-MODE ON\n",              0,   1 },   /* CMD05: DBG groups only */
        { "$SEPARATE-DATA ON\n",           0,   1 },   /* CMD01: the same object */
        { "$SEPARATE-DATA ON\n",           100, 0 },   /* CH01: a two-bank object */
        { "$SEPARATE-DATA OFF\n",          100, 1 },
        { "$ND100-EXTENDED ON\n",          100, 0 },   /* CH02: PERT, LEAV */
        { "$ND100-EXTENDED OFF\n",         100, 1 },
        { "$CPU-EXTENSION 2\n",            0,   1 },   /* CMD03 */
        { "$CPU-EXTENSION\n",              0,   1 },   /* CMD13 */
        { "$CPU-EXTENSION 7\n",            0,   0 },   /* not measured */
        { "$OPTION ARRAY-INDEX-CHECK ON\n", 0,  0 },   /* OPT1 against OPT4 */
        { "$OPTION ARRAY-INDEX-CHECK OFF\n", 0, 1 },   /* OPT5 */
        { "$OPTION SQ ON\n",               0,   0 },   /* OPT6: a short name is SQUEEZE */
        { "$OPTION OBLIST ON\n",           0,   1 },   /* the listing */
        { "$LIST OFF\n",                   0,   1 },
        { "$EJECT\n",                      0,   1 }    /* CMD09 */
    };
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        char text[600];
        size_t front = 99;
        int compiled = -1, refused;
        snprintf(text, sizeof text, "%s%s  n + 1 =: m\n%s", rows[i].line, PROG_HEAD,
                 PROG_TAIL);
        refused = compile_says(text, rows[i].machine, "not compiled yet: $", &front, &compiled);
        if (front != 0 || compiled != rows[i].compiles || refused == rows[i].compiles)
            printf("    %s    machine %d: %u front-end messages, compiled %d, refused %d\n",
                   rows[i].line, rows[i].machine, (unsigned)front, compiled, refused);
        CHECK(front == 0);                       /* the front end takes every one of them */
        CHECK(compiled == rows[i].compiles);
        CHECK(refused == !rows[i].compiles);
    }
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
 * Never finishing is a fault of PLANC-500 G and is not copied: ours ends normally. */
static void t_probes_the_real_compiler_never_finished(void)
{
    static const char *const names[] = { "dcl/MOD01", "dcl/MOD06", "dcl/MOD07",
                                         "dcl/INI02", "dcl/INI03", "dcl/INI06" };
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++) {
        CHECK(compare_probe_with(names[i], 1, 0, 0) == 1);
        CHECK(compare_probe_with(names[i], 1, 4, 0) == 1);
    }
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

const ptest_case diag_text_cases[] = {
    { "diag_text.probes_the_real_compiler_never_finished", t_probes_the_real_compiler_never_finished },
    { "types.pointer_to_a_type_declared_later", t_pointer_to_a_type_declared_later },
    { "diag_text.messages_match_planc100_for_the_commands", t_texts_match_planc100 },
    { "commands.inline_assembly_fails_the_compile", t_inline_assembly_fails_the_compile },
    { "commands.what_changes_code_fails_the_compile", t_commands_that_change_code_fail_the_compile },
    { "diag_text.messages_match_planc500_word_for_word", t_texts_match },
    { "diag_text.messages_match_with_the_compilers_limit_of_4", t_texts_match_limit_4 },
    { "diag_text.chain_limit_4_is_the_real_compilers_list", t_chain_limit_as_the_real_compiler },
    { "diag_text.chain_no_limit_reports_every_illegal_character", t_chain_no_limit_reports_all },
    { "diag_text.chain_limit_other_values", t_chain_limit_other_values },
    { NULL, NULL }
};
