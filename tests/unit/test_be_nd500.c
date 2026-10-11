/*
 * test_be_nd500.c - the ND-500 back end.
 *
 * Two kinds of check:
 *   1. exact text for small pieces of code, where the expected lines are the ones that
 *      docs/be-nd500/code-patterns.md shows to assemble to the real compiler's bytes;
 *   2. whole probe programs through front end, lowering and emitter, then through the
 *      real assembler nd500-as, which must accept the text without a message. If nd500-as
 *      is not on the PATH that check says so loudly and counts as NOT RUN, not as passed.
 *
 * Running the programs and comparing what they print with the real compiler's output
 * (tests/oracle/ ... .out) comes when the linker can build a domain from our object files.
 */
#include "ptest.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit.h"

#include <stdlib.h>

static char *compile(const char *name, const char *text, size_t len, int want_ok)
{
    planc_source *src = planc_source_from_buffer(name, text, len);
    planc_result *res = planc_analyse(src, NULL);
    const ir_unit *unit = planc_lower(res);
    char *as = NULL;

    if (unit)
        as = nd500_emit(unit, NULL);
    else if (want_ok) {
        size_t n, i;
        const planc_diag *d = planc_diagnostics(res, &n);
        printf("    %s: not compiled\n", name);
        for (i = 0; i < n && i < 4; i++)
            printf("      line %u: %s\n", (unsigned)d[i].line, d[i].text);
        ptest_failed_checks++;
    }
    planc_free(res);
    planc_source_free(src);
    return as;
}

static const char head[] =
    "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : a, b, c\nPROGRAM : main\n"
    "INISTACK stack\n";
static const char tail[] = "ENDROUTINE\nENDMODULE\n";

static char *compile_body(const char *body)
{
    char src[2048];
    snprintf(src, sizeof src, "%s%s%s", head, body, tail);
    return compile("body", src, strlen(src), 1);
}

static void expect_lines(const char *body, const char *lines)
{
    char *as = compile_body(body);
    if (as && !strstr(as, lines)) {
        printf("    for \"%s\" these lines are missing:\n%s    got:\n%s\n", body, lines, as);
        ptest_failed_checks++;
    }
    free(as);
}

static void t_program_frame(void)           /* code-patterns 2.1 */
{
    expect_lines("",
                 "planc_start:\n"
                 "p_MAIN:\n"
                 "        init d_STACK,$20:w,$1204:h\n"
                 "        call 0xf8000000,$0\n");
}

static void t_data_area(void)               /* code-patterns 1.1 */
{
    expect_lines("",
                 "        .data\n"
                 "d_STACK:\n"
                 "        .space 1204\n"
                 "d_A:\n"
                 "        .space 4\n"
                 "d_B:\n"
                 "        .space 4\n");
}

static void t_store_and_add(void)           /* code-patterns 4.1: 0C C4.., 54 04, 20 C4.. */
{
    expect_lines("a + 4 =: b\n",
                 "        w1 := d_A\n"
                 "        w1 + $4\n"
                 "        w1 =: d_B\n");
}

static void t_store_chain(void)             /* the value of a store is the value stored */
{
    expect_lines("9 =: a =: b\n",
                 "        w1 := $9\n"
                 "        w1 =: d_A\n"
                 "        w1 =: d_B\n");
}

static void t_change_swaps(void)            /* code-patterns 4.2: W SWAP b,Wn = 52 .. */
{
    expect_lines("a :=: b =: a\n",
                 "        w1 := d_A\n"
                 "        w swap d_B,r1\n"
                 "        w1 =: d_A\n");
}

static void t_right_side_needs_a_slot(void)
{
    expect_lines("a - (b * c) =: a\n",
                 "        w1 := d_B\n"
                 "        w1 * d_C\n"
                 "        w1 =: b.20\n"
                 "        w1 := d_A\n"
                 "        w1 - b.20\n"
                 "        w1 =: d_A\n");
    /* the slot is in the frame, so the program asks for 4 bytes more of stack */
    expect_lines("a - (b * c) =: a\n", "        init d_STACK,$24:w,$1204:h\n");
}

static void t_if_else(void)                 /* code-patterns 6.1, GEN33 */
{
    expect_lines("IF a = 1 THEN 2 =: b ELSE 3 =: b ENDIF\n",
                 "        w comp2 d_A,$1\n"
                 "        if >< go L1\n"
                 "        w1 := $2\n"
                 "        w1 =: d_B\n"
                 "        go L0\n"
                 "L1:\n"
                 "        w1 := $3\n"
                 "        w1 =: d_B\n"
                 "L0:\n");
}

static void t_do_while(void)
{
    expect_lines("DO WHILE a < 3\na + 1 =: a\nENDDO\n",
                 "L0:\n"
                 "        w comp2 d_A,$3\n"
                 "        if >= go L1\n"
                 "        w1 := d_A\n"
                 "        w1 + $1\n"
                 "        w1 =: d_A\n"
                 "        go L0\n"
                 "L1:\n");
}

static void t_output_integer(void)          /* code-patterns 8 */
{
    expect_lines("OUTPUT(1,'I8',b)\n",
                 "        r := b.8\n"
                 "        w move $1,r.20\n"
                 "        by bmove sd_0,r.24,$12\n"
                 "        w move d_B,r.36\n"
                 "        call ndlib_UTI4,$0\n"
                 "        if k ret\n");
    expect_lines("OUTPUT(1,'I8',b)\n",
                 "s_0:\n"
                 "        .byte 73, 56\n"
                 "        .align 4\n"
                 "sd_0:   .long s_0, 0, 1\n");
}

static void t_output_text(void)
{
    expect_lines("OUTPUT(1,'AL3','abc')\n",
                 "        by bmove sd_1,r.24,$12\n"
                 "        by bmove sd_0,r.36,$12\n"
                 "        call ndlib_UTBY,$0\n"
                 "        if k ret\n");
}

static void t_refuses_what_it_cannot_compile(void)
{
    static const char src[] =
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nREAL : r\nPROGRAM : main\nINISTACK stack\n"
        "1.5 =: r\nENDROUTINE\nENDMODULE\n";
    planc_source *s = planc_source_from_buffer("refuse", src, sizeof src - 1);
    planc_result *res = planc_analyse(s, NULL);
    size_t n, i;
    const planc_diag *d;
    int named = 0;

    CHECK(planc_lower(res) == NULL);
    d = planc_diagnostics(res, &n);
    for (i = 0; i < n; i++)
        if (d[i].id == PLANC_D_NOT_SUPPORTED_YET && d[i].line == 6)
            named = 1;
    CHECK(named);
    planc_free(res);
    planc_source_free(s);
}

/* Whole probes through the real assembler. */
static void t_probes_assemble(void)
{
    static const char *const probes[] = {
        "lex/LEX22", "lex/LEX34", "lex/LEX42", "exp/EXP01", "exp/EXP10", "gen/GEN04"
    };
    char path[1024], cmd[2400];
    size_t i;

    if (system("nd500-as --version > /dev/null 2>&1") != 0 &&
        system("command -v nd500-as > /dev/null 2>&1") != 0) {
        printf("    NOT RUN: nd500-as is not on the PATH - the emitted text was not "
               "assembled\n");
        return;
    }
    for (i = 0; i < sizeof probes / sizeof probes[0]; i++) {
        char *text, *as;
        size_t len;
        FILE *f;

        snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, probes[i]);
        text = test_read_file(path, &len);
        CHECK(text != NULL);
        if (!text)
            continue;
        as = compile(probes[i], text, len, 1);
        free(text);
        if (!as)
            continue;
        snprintf(path, sizeof path, "%s/be_nd500_test.s", PLANC_TEST_WORK_DIR);
        f = fopen(path, "wb");
        CHECK(f != NULL);
        if (f) {
            fputs(as, f);
            fclose(f);
            snprintf(cmd, sizeof cmd, "nd500-as -o '%s/be_nd500_test.o' '%s' > '%s/be_nd500_test.log' 2>&1",
                     PLANC_TEST_WORK_DIR, path, PLANC_TEST_WORK_DIR);
            if (system(cmd) != 0) {
                char *log;
                size_t loglen;
                snprintf(path, sizeof path, "%s/be_nd500_test.log", PLANC_TEST_WORK_DIR);
                log = test_read_file(path, &loglen);
                printf("    %s: nd500-as rejects our text:\n%s\n", probes[i], log ? log : "");
                free(log);
                ptest_failed_checks++;
            }
        }
        free(as);
    }
}

const ptest_case be_nd500_cases[] = {
    { "be_nd500.program_frame", t_program_frame },
    { "be_nd500.data_area", t_data_area },
    { "be_nd500.store_and_add", t_store_and_add },
    { "be_nd500.store_chain", t_store_chain },
    { "be_nd500.change_swaps", t_change_swaps },
    { "be_nd500.right_side_needs_a_slot", t_right_side_needs_a_slot },
    { "be_nd500.if_else", t_if_else },
    { "be_nd500.do_while", t_do_while },
    { "be_nd500.output_integer", t_output_integer },
    { "be_nd500.output_text", t_output_text },
    { "be_nd500.refuses_what_it_cannot_compile", t_refuses_what_it_cannot_compile },
    { "be_nd500.probes_assemble_with_nd500_as", t_probes_assemble },
    { NULL, NULL }
};
