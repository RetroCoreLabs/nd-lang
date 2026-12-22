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
 * (tests/oracle/ ... .out) is the end-to-end test, src/ndtools/ndlink/tests/e2e_nd500.c.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include "ptest.h"
#include "runcmd.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The labels the back end writes for ndlink --emit-nrf (BUGS.md N21): storage, late values,
 * jump distances, ends of nested routines, routine data, module starts. They are no code;
 * the checks below look for the code, so the labels are taken out of the text first. The
 * test "n21_marks" looks at them on the raw text. */
static void strip_n21_marks(char *as)
{
    static const char *const prefix[] = {"planc_sto", "planc_eno", "planc_late", "planc_jmp",
                                         "planc_rt",  "planc_rd",  "planc_mod"};
    char *r = as;
    char *w = as;
    while (*r)
    {
        char *eol = strchr(r, '\n');
        size_t n = eol ? (size_t)(eol - r) + 1 : strlen(r);
        int drop = 0;
        size_t i;
        for (i = 0; i < sizeof prefix / sizeof prefix[0]; i++)
        {
            if (strncmp(r, prefix[i], strlen(prefix[i])) == 0)
            {
                drop = 1;
            }
        }
        if (!drop)
        {
            memmove(w, r, n);
            w += n;
        }
        r += n;
    }
    *w = '\0';
}

static char *compile_raw(const char *name, const char *text, size_t len, int want_ok)
{
    planc_source *src = planc_source_from_buffer(name, text, len);
    planc_result *res = planc_analyse(src, NULL);
    const ir_unit *unit = planc_lower(res);
    char *as = NULL;

    if (unit)
    {
        as = nd500_emit(unit, NULL);
    }
    else if (want_ok)
    {
        size_t n;
        size_t i;
        const planc_diag *d = planc_diagnostics(res, &n);
        printf("    %s: not compiled\n", name);
        for (i = 0; i < n && i < 4; i++)
        {
            printf("      line %u: %s\n", (unsigned)d[i].line, d[i].text);
        }
        ptest_failed_checks++;
    }
    planc_free(res);
    planc_source_free(src);
    return as;
}

/* The text without the labels of strip_n21_marks. */
static char *compile(const char *name, const char *text, size_t len, int want_ok)
{
    char *as = compile_raw(name, text, len, want_ok);
    if (as)
    {
        strip_n21_marks(as);
    }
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
    if (as && !strstr(as, lines))
    {
        printf("    for \"%s\" these lines are missing:\n%s    got:\n%s\n", body, lines, as);
        ptest_failed_checks++;
    }
    free(as);
}

/* Card Q1B (owner rule 2026-10-13: copy the real compiler). No W AND 377B is written for the
 * out-value of a narrow routine, for a CASE selector, or for a narrow in-value that is in W1
 * already - even when the value does not fit (probes tests/oracle/be MK01 to MK07: the real
 * programs print what the manual does not say there, section 24 of byte-differences.md). */
static void expect_no_mask(const char *src, const char *what)
{
    char *as = compile(what, src, strlen(src), 1);
    if (as && strstr(as, "and $255"))
    {
        printf("    %s: a W AND 377B is written, the real compiler writes none:\n%s\n", what, as);
        ptest_failed_checks++;
    }
    free(as);
}

/* The labels for ndlink --emit-nrf (BUGS.md N21), on the raw text: a mark around every
 * declared storage and none around the gap bytes, a late mark behind the frame size of INIT
 * (3 bytes follow: the mode byte and the halfword) and of ENTS (none follows), a jump mark
 * behind a two-byte jump distance is written by the jump pass (test_jumps_nd500). */
static void t_n21_marks(void)
{
    static const char src[] =
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : a\n"
        "ROUTINE VOID,VOID : r\n  1 =: a\nENDROUTINE\nPROGRAM : main\nINISTACK stack\nr\n"
        "ENDROUTINE\nENDMODULE\n";
    char *as = compile_raw("marks", src, sizeof src - 1, 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, "planc_sto0_d:\n        .space 1204\nplanc_eno0_d:\n") != NULL);
        CHECK(strstr(as, "d_A:\nplanc_sto1_d:\n        .space 4\nplanc_eno1_d:\n") != NULL);
        CHECK(strstr(as, ":w\nplanc_late0_b0_t:\n") != NULL);
        CHECK(strstr(as, ":h\nplanc_late1_b3_t:\n") != NULL);
        CHECK(strstr(as, "planc_rd1_d:") == NULL); /* nothing is declared behind the routine */
    }
    free(as);
}

static void t_no_mask_for_narrow_values(void)
{
    /* the out-value of a BYTE routine, used as a word (MK03, MK04) */
    expect_no_mask("MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : c\n"
                   "ROUTINE VOID,BYTE (INTEGER) : rd(dev)\n  dev + 1 RETURN\nENDROUTINE\n"
                   "PROGRAM : main\nINISTACK stack\nrd(300) =: c\nENDROUTINE\nENDMODULE\n",
                   "out-value of a BYTE routine");
    /* a CASE selector stored from a word (MK01, MK02) */
    expect_no_mask("MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : x, b\n"
                   "INTEGER RANGE (0:255) : sel\nPROGRAM : main\nINISTACK stack\n"
                   "300 =: x\nx - 43 =: sel\nCASE sel\n INCASE 0\n  1 =: b\n INCASE 1\n  2 =: b\n"
                   "ENDCASE\nENDROUTINE\nENDMODULE\n",
                   "CASE selector");
    /* a word stored into a BYTE and used as the in-value of a routine that takes a BYTE
     * (MK05, MK06) */
    expect_no_mask("MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : k := 300\nBYTE : b\n"
                   "ROUTINE BYTE,VOID (INTEGER) : m2(dev)\n  dev =: k\nENDROUTINE\n"
                   "PROGRAM : main\nINISTACK stack\nk =: b\nb m2(1)\nENDROUTINE\nENDMODULE\n",
                   "call argument");
}

/* Card R1 (owner rule 2026-10-13: copy the real compiler), probe tests/oracle/be BE08 and
 * BE08A to BE08R, section 26 of byte-differences.md. After a register is stored into a
 * narrow data-element that is never negative, the register counts as holding it and the
 * next read takes the WHOLE register (the real program prints 300 where the manual's cut
 * gives 44). A data-element with a sign is read back with a conversion; a call forgets. */
static void t_store_narrow_whole_register(void)
{
    static const char mod[] =
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : w, x\n"
        "INTEGER RANGE (0:255) : u1\nINTEGER RANGE (0:65535) : h2\nINTEGER1 : b1\n"
        "ROUTINE VOID,VOID : g\nENDROUTINE\nPROGRAM : main\nINISTACK stack\n300 =: w\n";
    static const char end[] = "ENDROUTINE\nENDMODULE\n";
    static const struct
    {
        const char *body;
        const char *lines;
        const char *what;
        int absent;
    } c[] = {
        {"w =: u1\nu1 =: x\n", "        w1 := d_W\n        by1 =: d_U1\n        w1 =: d_X\n",
         "RANGE (0:255)", 0},
        {"w =: h2\nh2 =: x\n", "        w1 := d_W\n        h1 =: d_H2\n        w1 =: d_X\n",
         "RANGE (0:65535)", 0},
        {"w =: b1\nb1 =: x\n", "        by wconv ", "INTEGER1 is read back with a sign", 0},
        {"w =: u1\ng\nu1 =: x\n", "        by2 := d_U1\n", "a call forgets it", 0},
        {"w =: u1\nu1 =: x\n", "and $255", "no AND for the whole register", 1},
    };
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char src[1024];
        char *as;
        snprintf(src, sizeof src, "%s%s%s", mod, c[i].body, end);
        as = compile(c[i].what, src, strlen(src), 1);
        if (as && (strstr(as, c[i].lines) != NULL) == c[i].absent)
        {
            printf("    %s: %s \"%s\":\n%s\n", c[i].what, c[i].absent ? "found" : "missing",
                   c[i].lines, as);
            ptest_failed_checks++;
        }
        free(as);
    }
}

/* The facts for a host program (src/planc/ir/ir_facts.h, docs/host/register-memory-on-host.md;
 * PLAN.md A4): the read of u1 that the register serves whole (BE08) is the one FROM, its
 * register was told (a KEEP on the same register), and nothing else gets a FROM - not a
 * data-element with a sign, not a read behind a call, not a plain word. */
static void t_facts_for_the_host(void)
{
    static const char mod[] =
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : w, x\n"
        "INTEGER RANGE (0:255) : u1\nINTEGER1 : b1\n"
        "ROUTINE VOID,VOID : g\nENDROUTINE\nPROGRAM : main\nINISTACK stack\n300 =: w\n";
    static const char end[] = "ENDROUTINE\nENDMODULE\n";
    static const struct
    {
        const char *body;
        const char *what;
        int froms;
        int consts;
    } c[] = {
        {"w =: u1\nu1 =: x\n", "RANGE (0:255) read whole: one FROM", 1, 0},
        {"w =: b1\nb1 =: x\n", "INTEGER1 is read with a sign: no FROM", 0, 0},
        {"w =: u1\ng\nu1 =: x\n", "a call forgets it: no FROM", 0, 0},
        {"w =: x\nx =: w\n", "a word: no FROM", 0, 0},
        /* RM07 (PLAN.md A5): the copy after ++ is W STZ from the stale entry */
        {"0 =: x\n++ x\nx =: w\n", "0, ++, copy: one CONST", 0, 1},
        {"0 =: x\nx =: w\n", "0, copy: W STZ but no CONST", 0, 0},
    };
    size_t i;
    size_t k;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char src[1024];
        char *as = NULL;
        planc_source *s;
        planc_result *res;
        const ir_unit *unit;
        ir_facts facts;
        int froms = 0;
        int stops = 0;
        int consts = 0;
        int keep_ok = 1;

        memset(&facts, 0, sizeof facts);
        snprintf(src, sizeof src, "%s%s%s", mod, c[i].body, end);
        s = planc_source_from_buffer(c[i].what, src, strlen(src));
        res = planc_analyse(s, NULL);
        unit = planc_lower(res);
        if (unit)
        {
            as = nd500_emit_facts(unit, NULL, &facts);
        }
        if (!as)
        {
            printf("    %s: not compiled\n", c[i].what);
            ptest_failed_checks++;
        }
        for (k = 0; k < facts.n; k++)
        {
            const ir_fact *f = &facts.v[k];
            const ir_expr *e = (const ir_expr *)f->node;
            if (f->kind == IR_FACT_STOP)
            {
                stops++;
            }
            if (f->kind == IR_FACT_CONST &&
                (e->kind != IRX_VAR || strcmp(e->var->name, "X") != 0 || f->size != 0))
            {
                printf("    %s: a CONST that is not 0 for the read of X\n", c[i].what);
                ptest_failed_checks++;
            }
            if (f->kind == IR_FACT_CONST)
            {
                consts++;
            }
            if (f->kind != IR_FACT_FROM)
            {
                continue;
            }
            froms++;
            if (e->kind != IRX_VAR || strcmp(e->var->name, "U1") != 0)
            {
                printf("    %s: a FROM on another node than the read of U1\n", c[i].what);
                ptest_failed_checks++;
            }
            { /* a KEEP for the same register stands in front of it */
                size_t j;
                int seen = 0;
                for (j = 0; j < k; j++)
                {
                    if (facts.v[j].kind == IR_FACT_KEEP && facts.v[j].reg == f->reg)
                    {
                        seen = 1;
                    }
                }
                keep_ok &= seen;
            }
        }
        if (froms != c[i].froms || consts != c[i].consts || stops != 0 || !keep_ok)
        {
            printf("    %s: %d FROM (want %d), %d CONST (want %d), %d STOP, KEEP in front: "
                   "%s\n",
                   c[i].what, froms, c[i].froms, consts, c[i].consts, stops,
                   keep_ok ? "yes" : "no");
            ptest_failed_checks++;
        }
        ir_facts_free(&facts);
        free(as);
        planc_free(res);
        planc_source_free(s);
    }
}

static void t_program_frame(void) /* code-patterns 2.1 */
{
    expect_lines("", "planc_start:\n"
                     "p_MAIN:\n"
                     "        init d_STACK,$20:w,$1204:h\n"
                     "        call 0xf8000000,$0\n");
}

static void t_data_area(void) /* code-patterns 1.1 */
{
    expect_lines("", "        .data\n"
                     "d_STACK:\n"
                     "        .space 1204\n"
                     "d_A:\n"
                     "        .space 4\n"
                     "d_B:\n"
                     "        .space 4\n");
}

static void t_store_and_add(void) /* code-patterns 4.1: 0C C4.., 54 04, 20 C4.. */
{
    expect_lines("a + 4 =: b\n", "        w1 := d_A\n"
                                 "        w1 + $4\n"
                                 "        w1 =: d_B\n");
}

/* RM 6146: the value of a store is the value stored; probe EXP01 ("9 =: a =: b" leaves 9 in
 * both, docs/measurements/expressions-2026-10-11.md). */
static void t_store_chain(void) /* the value of a store is the value stored */
{
    expect_lines("9 =: a =: b\n", "        w1 := $9\n"
                                  "        w1 =: d_A\n"
                                  "        w1 =: d_B\n");
}

static void t_change_swaps(void) /* code-patterns 4.2: W SWAP b,Wn = 52 .. */
{
    expect_lines("a :=: b =: a\n", "        w1 := d_A\n"
                                   "        w swap d_B,r1\n"
                                   "        w1 =: d_A\n");
}

static void t_right_side_needs_a_slot(void)
{
    expect_lines("a - (b * c) =: a\n", "        w1 := d_B\n"
                                       "        w1 * d_C\n"
                                       "        w2 := d_A\n"
                                       "        w2 - r1\n"
                                       "        w2 =: d_A\n");
    /* the slot is in the frame, so the program asks for 4 bytes more of stack */
    expect_lines("a - (b * c) =: a\n", "        init d_STACK,$20:w,$1204:h\n");
}

static void t_if_else(void) /* code-patterns 6.1, GEN33 */
{
    expect_lines("IF a = 1 THEN 2 =: b ELSE 3 =: b ENDIF\n", "        w comp2 d_A,$1\n"
                                                             "        if >< go L1:b\n"
                                                             "        w move $2,d_B\n"
                                                             "        go L0:b\n"
                                                             "L1:\n"
                                                             "        w move $3,d_B\n"
                                                             "L0:\n");
}

static void t_do_while(void)
{
    expect_lines("DO WHILE a < 3\na + 1 =: a\nENDDO\n", "L0:\n"
                                                        "        w comp2 d_A,$3\n"
                                                        "        if >= go L1:b\n"
                                                        "        w incr d_A\n"
                                                        "        go L0:b\n"
                                                        "L1:\n");
}

static void t_output_integer(void) /* code-patterns 8 */
{
    expect_lines("OUTPUT(1,'I8',b)\n", "        r := b.8\n"
                                       "        w set1 r.20\n"
                                       "        by bmove vd_0,r.24,$12\n"
                                       "        w move d_B,r.36\n"
                                       "        call ndlib_UTI4,$0\n"
                                       "        if k ret\n");
    expect_lines("OUTPUT(1,'I8',b)\n", "s_0:\n"
                                       "        .byte 73, 56\n"
                                       "        .align 2\n"
                                       "vd_0:   .long s_0, 0, 1\n");
}

static void t_output_text(void)
{
    expect_lines("OUTPUT(1,'AL3','abc')\n", "        by bmove vd_0,r.24,$12\n"
                                            "        by bmove vd_1,r.36,$12\n"
                                            "        call ndlib_UTBY,$0\n"
                                            "        if k ret\n");
}

/* A power used as the value of a REAL8 argument, from a REAL, is refused: the lowering must give no
 * unit and a "not compiled yet" message on that line. Why: the real compiler would convert (F DCONV),
 * and that form was not measured (a store, the value of a CALL, an element of an array parameter and a
 * component of a packed record are: RD90 to RD95, BUGS.md B3). A conversion that compiles to a
 * plausible number with no oracle match is the one outcome nobody would catch. */
static void t_refuses_what_it_cannot_compile(void)
{
    static const char src[] =
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nREAL : r, s\nREAL8 : d\n"
        "ROUTINE VOID,VOID (REAL8) : show8(x)\nENDROUTINE\n"
        "PROGRAM : main\nINISTACK stack\nshow8(r ** 2)\nENDROUTINE\nENDMODULE\n";
    planc_source *s = planc_source_from_buffer("refuse", src, sizeof src - 1);
    planc_result *res = planc_analyse(s, NULL);
    size_t n;
    size_t i;
    const planc_diag *d;
    int named = 0;

    CHECK(planc_lower(res) == NULL);
    d = planc_diagnostics(res, &n);
    for (i = 0; i < n; i++)
    {
        if (d[i].id == PLANC_D_NOT_SUPPORTED_YET && d[i].line == 9)
        {
            named = 1;
        }
    }
    CHECK(named);
    planc_free(res);
    planc_source_free(s);
}

/* ---- routines, sizes, Booleans, loops, arrays --------------------------------------- */

/* One module that holds a small case of every pattern checked below. */
static const char patterns[] = "MODULE m\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER : a, b, c\n"
                               "INTEGER2 : h1\n"
                               "INTEGER1 : b1\n"
                               "BOOLEAN : f\n"
                               "INTEGER ARRAY : ia(1:5)\n"
                               "INTEGER RANGE (0:255) : u1, u2\n"
                               "TYPE rec = RECORD\n"
                               "  INTEGER1 : k1\n"
                               "  INTEGER : k2\n"
                               "ENDRECORD\n"
                               "rec : r1\n"
                               "ROUTINE VOID,INTEGER (INTEGER,INTEGER) : sub(p,q)\n"
                               "  p - q RETURN\n"
                               "ENDROUTINE\n"
                               "ROUTINE INTEGER,INTEGER : twice\n"
                               "  @ * 2 RETURN\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,VOID (INTEGER WRITE, INTEGER READ WRITE) : rw(p, q)\n"
                               "  INTEGER1 : z\n"
                               "  5 =: p\n"
                               "  3 =: z\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,VOID (INTEGER) : fail(p)\n"
                               "  p ERRETURN\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,INTEGER (INTEGER ARRAY) : first(v)\n"
                               "  v(1) RETURN\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,INTEGER (INTEGER) : outer(p)\n"
                               "  INTEGER : x\n"
                               "  ROUTINE VOID,INTEGER (INTEGER) : inner(q)\n"
                               "    q + x RETURN\n"
                               "  ENDROUTINE\n"
                               "  p =: x\n"
                               "  inner(3) RETURN\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "sub(a,3) =: b\n"
                               "a twice =: b\n"
                               "rw(a, b)\n"
                               "b1 + h1 =: c\n"
                               "u1 =: c\n"
                               "c =: b1\n"
                               "a < b =: f\n"
                               "IF a < b AND b < c THEN 1 =: a ENDIF\n"
                               "IF f OR NOT f THEN 2 =: a ENDIF\n"
                               "IF u1 > u2 THEN 3 =: a ENDIF\n"
                               "FOR a IN 1:10 DO\n"
                               "  b + a =: b\n"
                               "ENDFOR\n"
                               "FOR a IN REVERSE 1:c DO\n"
                               "  b + a =: b\n"
                               "ENDFOR\n"
                               "FOR a IN 1,5 DO\n"
                               "  b + a =: b\n"
                               "ENDFOR\n"
                               "ia(a) =: b\n"
                               "7 =: ia(a + 1)\n"
                               "first(ia) =: b\n"
                               "a MOD 5 =: b\n"
                               "a SHIFT b =: c\n"
                               "h1 ** 2 =: c\n"
                               "++ a\n"
                               "NOT a =: b\n"
                               "NOT f =: f\n"
                               "sub(a twice, sub(1,2)) =: b\n"
                               "9 =: r1.k2\n"
                               "OUTPUT(1,'B8',f)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";

static void expect_pattern(const char *lines)
{
    char *as = compile("patterns", patterns, sizeof patterns - 1, 1);
    if (as && !strstr(as, lines))
    {
        printf("    these lines are missing:\n%s    got:\n%s\n", lines, as);
        ptest_failed_checks++;
    }
    free(as);
}

static void t_routine_entry_and_exit(void) /* code-patterns 2.2, 2.3 */
{
    /* parameters at B.24B and B.30B, the out-value slot after them: 32 bytes of frame */
    expect_pattern("p_SUB:\n"
                   "        ents $32:w\n"
                   "        w1 := b.20\n"
                   "        w1 - b.24\n"
                   "        ret\n");
    /* a routine with an in-value stores it on entry */
    expect_pattern("p_TWICE:\n"
                   "        ents $24:w\n"
                   "        w1 =: b.20\n"
                   "        w1 * $2\n"
                   "        ret\n");
    /* a local after the parameters: INTEGER1 at B.34B, frame rounded up to 32 */
    expect_pattern("p_RW:\n"
                   "        ents $32:w\n"
                   "        w move $5,b.20\n"
                   "        by move $3,b.28\n"
                   "        ret\n");
    expect_pattern("        w1 := b.20\n" /* p ERRETURN: W1 := value, RETK */
                   "        retk\n");
}

static void t_call(void) /* code-patterns 3.1 */
{
    expect_pattern("        r := b.8\n"
                   "        w move d_A,r.20\n"
                   "        w move $3,r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w1 := d_A\n" /* the in-value goes in W1 */
                   "        call p_TWICE,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
    /* "sub(a twice, sub(1,2))": the parameters are filled in the order written. The
     * call in the first value has nothing to step over; around the call in the second
     * FREES is moved up over the first slot and back (regs.inc, val_call, "a call
     * inside the value of a parameter"; probes tests/oracle/be TS04 line 38, BE01 line
     * 53). Until round seven both calls were done first and kept in the frame. */
    expect_pattern("        w1 := d_A\n"
                   "        call p_TWICE,$0\n"
                   "        if k ret\n"
                   "        r := b.8\n"
                   "        w1 =: r.20\n"
                   "        w add2 b.8,$24\n"
                   "        r := b.8\n"
                   "        w set1 r.20\n"
                   "        w move $2,r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w add2 b.8,$-24\n"
                   "        r := b.8\n"
                   "        w1 =: r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
}

static void t_write_parameters(void) /* code-patterns 3.2 */
{
    /* WRITE: nothing stored before; READ WRITE: stored before; both copied back after
     * IF K RET with R loaded again */
    expect_pattern("        r := b.8\n"
                   "        w1 =: r.24\n"
                   "        call p_RW,$0\n"
                   "        if k ret\n"
                   "        r := b.8\n"
                   "        w move r.20,d_A\n"
                   "        w move r.24,d_B\n");
}

static void t_routine_inside_routine(void) /* code-patterns 2.4 */
{
    /* outer: p 24B, value slot 30B, x 34B; inner: return address 40B, q 44B, value
     * slot 50B - the layout of probe GEN07 */
    expect_pattern("        entd\n"
                   "        l =: b.32\n"
                   "        w1 := b.36\n"
                   "        w1 + b.28\n"
                   "        clrk\n"
                   "        jumpg b.32\n");
    expect_pattern("        w move $3,b.36\n"
                   "        call L1,$0\n"
                   "        if k ret\n");
    expect_pattern("p_OUTER:\n"
                   "        ents $44:w\n");
}

static void t_integer_sizes(void) /* code-patterns 4.4 */
{
    /* b1 + h1 =: c is BY HCONV, H +, H WCONV, store (line 18) */
    expect_pattern("        by hconv d_B1,r2\n"
                   "        h2 + d_H1\n"
                   "        h wconv r2,r3\n"
                   "        w3 =: d_C\n");
    /* a range from 0 up is loaded narrow and used as it is (probe GEN31, line 12) */
    expect_pattern("        by4 := d_U1\n"
                   "        w4 =: d_C\n");
    /* wide to narrow: the low part of the register is stored (line 14) */
    expect_pattern("        by4 =: d_B1\n");
    /* ** is worked out in a word (probe BE05) */
    expect_pattern("        h wconv d_H1,r4\n"
                   "        w3 ixi r4,$2\n");
}

static void t_booleans(void) /* code-patterns 5 */
{
    /* (b.20: the first temporary of the main program. The word of the FOR over a list
     * further down is made behind it, where its body starts - emit.c, "THE WORDS OF THE
     * FRAME THE FRONT END MADE"; probe tests/oracle/be FL02, routine lst.) */
    expect_pattern("        w stz b.20\n" /* a relation that is stored: line 10 */
                   "        w comp2 d_A,d_B\n"
                   "        if >= go M0:b\n"
                   "        w set1 b.20\n"
                   "M0:\n" /* the word is storage: W MOVE B.24B:S,f (GEN14 line 7) */
                   "        w move b.20,d_F\n");
    expect_pattern("        w comp2 d_A,d_B\n" /* AND in IF jumps out on the first FALSE */
                   "        if >= go L3:b\n"
                   "        w comp2 d_B,d_C\n"
                   "        if >= go L3:b\n");
    /* f was stored with W MOVE from the word of the relation (GEN14 line 7), so no register
     * holds it and the operand is f itself. (When a register does hold it the operand is
     * the register: GEN14 line 28, W TEST W1 - held by probe GEN14 in tests/bytes.) */
    expect_pattern("        w test d_F\n" /* OR jumps into the group on the first TRUE */
                   "        if >< go M1:b\n"
                   "        w test d_F\n"
                   "        if >< go L5:b\n"
                   "M1:\n");
    /* values that are never negative are compared without sign (probe BE06) */
    expect_pattern("        by comp2 d_U1,d_U2\n"
                   "        if <<= go L7:b\n");
    expect_pattern("        w2 := d_F\n" /* NOT on a BOOLEAN: BIn INV (line 18) */
                   "        bi2 inv\n"
                   "        w2 =: d_F\n");
    expect_pattern("        w1 := d_A\n" /* NOT on an integer: W1 INV */
                   "        w1 inv\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w move d_F,r.36\n" /* OUTPUT of a BOOLEAN: #UTBO (section 8) */
                   "        call ndlib_UTBO,$0\n");
}

static void t_for(void) /* code-patterns 6.5 */
{
    expect_pattern("        w set1 d_A\n"
                   "L10:\n"
                   "        w add2 d_B,d_A\n"
                   "        w loopi d_A,$10,L10:b\n");
    /* REVERSE with a bound that is no constant: start at the upper bound, test before
     * the loop, W LOOPD */
    expect_pattern("        w move d_C,d_A\n"
                   "        w comp2 d_A,$1\n"
                   "        if < go L15:b\n"
                   "L14:\n"
                   "        w add2 d_B,d_A\n"
                   "        w loopd d_A,$1,L14:b\n");
    /* a list: the body is a local subroutine, called for every value */
    /* a constant value of the list keeps its own size and is converted into the control
     * variable: BY WCONV 5B,a (probes BE16 line 13, FR02; regs.inc, val_store) */
    expect_pattern("        w set1 d_A\n"
                   "        call L18,$0\n"
                   "        by wconv $5,d_A\n"
                   "        call L18,$0\n"
                   "        go L19:b\n"
                   "L18:\n"
                   "        entd\n"
                   "        l =: b.24\n"
                   "        w add2 d_B,d_A\n"
                   "        jumpg b.24\n"
                   "L19:\n");
}


/* Card Q2A (BUGS.md C15, C18; owner rule 2026-10-13: copy the real compiler). The limit of a
 * FOR that is the NAME of a plain variable is read again at every round (the loop
 * instruction names the variable itself); the limit that is a record component, an array
 * element, an operation or a call is worked out once into a word of the frame. Measured on
 * both real compilers, probes tests/oracle/be FR06 and FR10. */
static void expect_for_limit(const char *decls, const char *loop, const char *want, int present,
                             const char *what)
{
    char src[2048];
    char *as;
    snprintf(
        src, sizeof src,
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : a, b, c, k\nINTEGER ARRAY : arr(0:4)\n"
        "TYPE rec = RECORD\n  INTEGER : f\nENDRECORD\nrec : r\n%s"
        "PROGRAM : main\nINISTACK stack\n%sENDROUTINE\nENDMODULE\n",
        decls, loop);
    as = compile(what, src, strlen(src), 1);
    if (as && (strstr(as, want) != NULL) != present)
    {
        printf("    %s: \"%s\" should be %s in:\n%s\n", what, want, present ? "there" : "absent",
               as);
        ptest_failed_checks++;
    }
    free(as);
}

static void t_for_limit_read_or_copied(void)
{
    /* a plain variable, changed by the body: the loop instruction reads b itself (FR10 loop 1) */
    expect_for_limit("", "FOR a IN 1:b DO\n  1 =: b\nENDFOR\n", "w loopi d_A,d_B", 1,
                     "plain variable limit");
    /* the same when the body calls something (FR10 loop 10: the body cannot be shown to leave
     * it alone, the real compiler reads it again all the same) */
    expect_for_limit("ROUTINE VOID,VOID : zap\n  1 =: b\nENDROUTINE\n",
                     "FOR a IN 1:b DO\n  zap\nENDFOR\n", "w loopi d_A,d_B", 1,
                     "plain variable limit, call in the body");
    /* a record component: copied once, the loop instruction names the word of the frame
     * (FR10 loop 7, BUGS.md C18) */
    expect_for_limit("", "FOR a IN 1:r.f DO\n  1 =: r.f\nENDFOR\n", "w loopi d_A,d_B", 0,
                     "record component limit (not the variable)");
    expect_for_limit("", "FOR a IN 1:r.f DO\n  1 =: r.f\nENDFOR\n", "w loopi d_A,b.", 1,
                     "record component limit (a word of the frame)");
    /* an array element, constant or variable index: copied once (FR10 loops 8 and 9) */
    expect_for_limit("", "FOR a IN 1:arr(2) DO\n  1 =: arr(2)\nENDFOR\n", "w loopi d_A,b.", 1,
                     "array element limit, constant index");
    expect_for_limit("", "2 =: k\nFOR a IN 1:arr(k) DO\n  1 =: arr(2)\nENDFOR\n", "w loopi d_A,b.",
                     1, "array element limit, variable index");
    /* an operation: copied once (FR10 loop 4) */
    expect_for_limit("", "FOR a IN 1:b + 0 DO\n  1 =: b\nENDFOR\n", "w loopi d_A,b.", 1,
                     "operation limit");
    /* REVERSE with a plain variable as the lower bound: read again (FR10 loops 15, 16) */
    expect_for_limit("", "FOR a IN REVERSE b:5 DO\n  1 =: b\nENDFOR\n", "w loopd d_A,d_B", 1,
                     "plain variable as the lower bound of a REVERSE range");
}
static void t_arrays(void) /* code-patterns 7.1, 3.4 */
{
    /* ia(1:5): the operand holds the address for index 0, the index is in a register */
    /* the index goes into the register GIREG gives and the element stands in the MOVE
     * (probes PT02 line 15: W MOVE B.24B(W1),a; DCL15 line 8) */
    expect_pattern("        w1 := d_A\n"
                   "        w move d_IA-4(r1),d_B\n");
    /* the index is worked out first - in W1, which holds a from the line before - and
     * stays in its register; the constant goes in with one MOVE (probe BE10 line 35 for
     * an index that is an operation; PT02 line 14: W MOVE 5B,B.24B(W1)) */
    expect_pattern("        w1 + $1\n"
                   "        w move $7,d_IA-4(r1)\n");
    /* an array as a parameter: its descriptor, 12 bytes (address for index 0, low, high).
     * A whole array of the module whose lowest index is not 0 has it built in the
     * parameter block by code, and no descriptor lies in the data area (probes
     * tests/oracle/be AP02 line 33: W2 := address; R := B.10B; W2 =: R.24B; W SET1 R.30B;
     * W MOVE 12B,R.34B; BE12 line 53. With the lowest index 0 it is a BY BMOVE of a
     * descriptor in the data area, AP02 line 29. Until round five ours always moved one) */
    expect_pattern("        r := b.8\n"
                   "        w2 =: r.20\n"
                   "        w set1 r.24\n"
                   "        w move $5,r.28\n"
                   "        call p_FIRST,$0\n");
    /* inside, the element is reached through the first word of the descriptor */
    /* (the index goes into W1 itself: the wanted register of a RETURN is not kept out
     * of the way for an indexed operand - regs.inc, load_value; probe tests/oracle/be
     * RM15 line 22: W1 := 1B; W1 := IND(B.24B)(W1)) */
    expect_pattern("p_FIRST:\n"
                   "        ents $36:w\n"
                   "        w1 := $1\n"
                   "        w1 := ind(b.20)(r1)\n"
                   "        ret\n");
    /* a component of a record of the module: R := address of the record, then R.offset
     * (probe PT02 line 22: R := address; W MOVE 3B,R.0B:S) */
    expect_pattern("        r := $d_R1\n"
                   "        w move $9,r.4\n");
}

/* A local subroutine runs in the frame of the code that calls it, so the two must not use
 * the same temporaries (found with probe BE15: a routine inside a routine overwrote a
 * value its caller kept across the call).
 * Since round ten the code of a routine declared inside a routine is written by the
 * register memory, lies IN FRONT OF the entry of the routine around it with no jump
 * around it, and has a pool of temporaries of its own right behind its locals - what
 * PLANC-500 G does (probes tests/oracle/gen GEN07, tests/oracle/be BE15, NR01; emit.c,
 * frame_plan and nested_statement). So a part result needs a call to wait over. */
static void t_local_subroutine_has_its_own_temporaries(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : a, b\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : f(v)\n"
                              "  v + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : outer(m)\n"
                              "  ROUTINE VOID,INTEGER (INTEGER) : inner(k)\n"
                              "    f(k) + f(k + 1) RETURN\n"
                              "  ENDROUTINE\n"
                              "  f(m) + inner(m) RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "outer(a) =: b\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char *as = compile("subtemps", src, sizeof src - 1, 1);
    /* frame: m 20, value slot 24, inner: return address 28, k 32, value slot 36, and the
     * temporary of inner at 40; the temporaries of the body start behind it, at 44. */
    static const char inner[] = "L1:\n"
                                "        entd\n"
                                "        l =: b.28\n"
                                "        r := b.8\n"
                                "        w move b.32,r.20\n"
                                "        call p_F,$0\n"
                                "        if -k go M0:b\n"
                                "        jumpg b.28\n"
                                "M0:\n"
                                "        w2 := b.32\n"
                                "        w2 + $1\n"
                                "        r := b.8\n"
                                "        w2 =: r.20\n"
                                "        w1 =: b.40\n"
                                "        call p_F,$0\n"
                                "        if -k go M1:b\n"
                                "        jumpg b.28\n"
                                "M1:\n"
                                "        w1 + b.40\n"
                                "        clrk\n"
                                "        jumpg b.28\n"
                                "p_OUTER:\n" /* the entry stands behind the inner routine */
                                "        ents $48:w\n";
    static const char caller[] =
        "        w move b.20,b.32\n" /* the parameter goes straight into its slot */
        "        w1 =: b.44\n"
        "        call L1,$0\n"
        "        if k ret\n"
        "        w1 + b.44\n"
        "        ret\n";
    if (as && (!strstr(as, inner) || !strstr(as, caller)))
    {
        printf("    the temporaries of a local subroutine and of its caller:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
}

/* EXPORT, IMPORT and two modules in one file (code-patterns 1.6): an exported name is a
 * global label with the name as written, an imported one is used under that name; the
 * second module's own names get a prefix of their own. */
/* Measured with probe BE17 (docs/measurements/backend-2026-10-11.md 1.11): our objects and
 * the real compiler's link with each other in every mix, because the global symbol of ours
 * has the name the real compiler's REF / DRF asks for. Limits, none of them tested here:
 * the real compiler cuts an external name at 10 characters (BLANKSCREE) and ours now does
 * the same (emit.c, link_name(); probe BE43) - the names in this test are shorter than
 * that, so the cut is not seen here; a name of the shape L1 or M1 is refused
 * because those are the emitter's own jump targets; IMPORT (SYSTEM) and
 * IMPORT (COMMON): t_import_system_common_real. */
static void t_modules(void)
{
    static const char src[] = "MODULE ma\n"
                              "EXPORT xg, xr\n"
                              "INTEGER : xg\n"
                              "ROUTINE VOID,VOID (INTEGER) : xr(p)\n"
                              "  p =: xg\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n"
                              "MODULE mb\n"
                              "IMPORT (INTEGER : xg), (ROUTINE VOID,VOID (INTEGER) : xr)\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : h\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "xr(5)\n"
                              "xg =: h\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        .globl XG\n"
                                       "XG:\n"
                                       "d_XG:\n",
                                       "        .globl XR\n"
                                       "XR:\n"
                                       "p_XR:\n"
                                       "        ents $24:w\n",
                                       "p2_MAIN:\n"
                                       "        init d2_STACK,$20:w,$1204:h\n"
                                       "        r := b.8\n"
                                       "        w move $5,r.20\n"
                                       "        call ndref_XR,$0\n"
                                       "        if k ret\n"
                                       "        w move nddrf_XG,d2_H\n"};
    char *as = compile("modules", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
}

/* A whole program: every piece of text in `want` must stand in what the back end writes. */
static void expect_program(const char *name, const char *src, const char *const *want, size_t nwant)
{
    char *as = compile(name, src, strlen(src), 1);
    size_t i;
    /* A compile that gives no text is a failure. Without this check a refused program
     * passed every case: be_nd500.monitor_call_value wrote "call ndlib_MON_P,$0" followed
     * by the unset bytes of its operand buffer, jumps.c refused the line, and the case
     * still passed; on Windows CI the same unset bytes crashed the unit test. */
    if (!as)
    {
        printf("    %s: the compile gave no text\n", name);
        ptest_failed_checks++;
    }
    for (i = 0; as && i < nwant; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    %s: these lines are missing:\n%s    got:\n%s\n", name, want[i], as);
            ptest_failed_checks++;
            break;
        }
    }
    free(as);
}

/* The name other modules and the loader see (emit.c, link_name(); probe BE43, whose real
 * object has DDF LONGDATANA, DEF LONGROUTIN and DEF ALIASNAME_OF_17CH): an exported or
 * imported name is cut to ten characters, an ALIAS is written in full, and the names
 * inside the module (d_..., p_...) keep every character. The whole name and the name of
 * the routine in place of its ALIAS must not be written as global names. A USE of such
 * a name is written as a reference by name, nddrf_NAME for data and ndref_NAME for a
 * routine (emit.c, var_name; BUGS.md N18); the definition keeps the plain name. */
static void t_link_names(void)
{
    static const char src[] =
        "MODULE la\n"
        "EXPORT longdatanam1, longroutine1, aliasedone\n"
        "INTEGER : longdatanam1\n"
        "ROUTINE VOID,VOID (INTEGER) : longroutine1(p)\n"
        "  p =: longdatanam1\n"
        "ENDROUTINE\n"
        "ROUTINE VOID,VOID : aliasedone ALIAS 'ALIASNAME_OF_17CH'\n"
        "  longdatanam1 + 1 =: longdatanam1\n"
        "ENDROUTINE\n"
        "ENDMODULE\n"
        "MODULE lb\n"
        "IMPORT (INTEGER : longdatanam1), (ROUTINE VOID,VOID (INTEGER) : longroutine1)\n"
        "IMPORT (ROUTINE VOID,VOID : aliasedone ALIAS 'ALIASNAME_OF_17CH')\n"
        "INTEGER ARRAY : stack(0:300)\n"
        "INTEGER : h\n"
        "PROGRAM : main\n"
        "INISTACK stack\n"
        "longroutine1(5)\n"
        "aliasedone\n"
        "longdatanam1 =: h\n"
        "ENDROUTINE\n"
        "ENDMODULE\n";
    static const char *const want[] = {"        .globl LONGDATANA\n"
                                       "LONGDATANA:\n"
                                       "d_LONGDATANAM1:\n",
                                       "        .globl LONGROUTIN\n"
                                       "LONGROUTIN:\n"
                                       "p_LONGROUTINE1:\n",
                                       "        .globl ALIASNAME_OF_17CH\n"
                                       "ALIASNAME_OF_17CH:\n"
                                       "p_ALIASEDONE:\n",
                                       "        call ndref_LONGROUTIN,$0\n",
                                       "        call ndref_ALIASNAME_OF_17CH,$0\n",
                                       "        w move nddrf_LONGDATANA,d2_H\n"};
    char *as = compile("link_names", src, sizeof src - 1, 1);
    expect_program("link_names", src, want, sizeof want / sizeof want[0]);
    if (as && (strstr(as, ".globl LONGDATANAM1") || strstr(as, ".globl LONGROUTINE1") ||
               strstr(as, ".globl ALIASEDONE")))
    {
        printf("    link_names: a name is written whole, or without its ALIAS:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
}

/* Round eight (docs/be-nd500/byte-differences.md section 14): the text of the rules that
 * were built from the probes TM01, SH01, IP02, NW03, RM16 and CO01. The bytes themselves
 * are held by tests/bytes (bytes_nd500); this case holds the text, so that a change of a
 * rule shows here by name. */
static void t_round_eight(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE prec = RECORD\n"
                              "  INTEGER : num\n"
                              "  INTEGER : cnt\n"
                              "ENDRECORD\n"
                              "prec : r1\n"
                              "BYTES : t4(1:4)\n"
                              "INTEGER ARRAY : oa(0:9)\n"
                              "INTEGER : a, n, w, g\n"
                              "INTEGER2 : h1\n"
                              "INTEGER1 : b1, b2\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : f(v)\n"
                              "  v + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (INTEGER, BOOLEAN) : sb(x, y)\n"
                              "  IF y THEN x =: g ENDIF\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : r(v)\n"
                              "  BYTES : la(0:1)\n"
                              "  INTEGER : st\n"
                              "  'hi' =: la\n"
                              "  'ab' =: t4\n"
                              "  h1 SHIFT b2 =: w\n"
                              "  b1 SHIFT b2 =: w\n"
                              "  a + r1.cnt =: a\n"
                              "  h1 + 0 =: h1\n"
                              "  f(v) =: st\n"
                              "  st =: oa(n)\n"
                              "  st =: g\n"
                              "  sb(1, f(2) = f(3))\n"
                              "  st RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "r(1) =: w\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* the text move into BYTES of the frame (TM01 line 17) */
        "        w1 laddr b.28\n"
        "        w1 =: b.40\n"
        "        w move $2,b.36\n"
        "        if < go M0:b\n"
        "        w1 clr\n"
        "        w2 clr\n"
        "        by smove vd_0,b.36\n"
        "M0:\n",
        /* into BYTES of the module with the lowest index 1 (TM01 line 44, BE14) */
        "        w add3 $d_T4-1,$1,b.40\n"
        "        w move $4,b.36\n"
        "        if < go M1:b\n"
        "        w1 clr\n"
        "        w2 clr\n"
        "        by smove vd_1,b.36\n",
        /* a count narrower than the value is converted first (BE37 line 31) */
        "        by hconv d_B2,r1\n"
        "        h2 := d_H1\n"
        "        h sha r2,r1\n",
        /* a count of one byte stands in the instruction (BE37 line 33) */
        "        by4 := d_B1\n"
        "        by sha r4,d_B2\n",
        /* an add in place with a component as the operand (IP02 line 44) */
        "        r := $d_R1\n"
        "        w add2 d_A,r.4\n",
        /* the constant 0 beside a halfword makes a word add, which is not written (NW03 line 18) */
        "        h wconv d_H1,r3\n"
        "        h3 =: d_H1\n",
        /* a register stored into an element no longer holds its data-element (RM16) */
        "        w1 =: b.32\n"
        "        w2 := d_N\n"
        "        w1 =: d_OA(r2)\n"
        "        w move b.32,d_G\n",
        /* a relation with calls as a parameter: the STZ behind the calls (CO01 line 76) */
        "        w1 =: b.44\n"
        "        call p_F,$0\n"
        "        if k ret\n"
        "        w add2 b.8,$-24\n"
        "        w stz b.48\n"
        "        w comp2 b.44,r1\n"};
    expect_program("round_eight", src, want, sizeof want / sizeof want[0]);
}

/* The rest of pointers, as measured in probes BE19 and BE20 (and code-patterns 3.5, 7.4):
 * list operators, DISPOSE, FOR over a linked list, routine pointers, array pointers. */
static void t_pointers_lists_and_array_pointers(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE node = RECORD\n"
                              "  INTEGER : num\n"
                              "  node POINTER : link\n"
                              "ENDRECORD\n"
                              "TYPE rtype = ROUTINE VOID,VOID (INTEGER)\n"
                              "node POINTER : head, cur, q\n"
                              "rtype POINTER : rp\n"
                              "INTEGER ARRAY POINTER : ap, ap2\n"
                              "INTEGER ARRAY : ia(1:5)\n"
                              "INTEGER : x\n"
                              "ROUTINE VOID,VOID (INTEGER) : p(v)\n"
                              "  v =: x\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "q INSERT head:link\n"
                              "q APPEND head:link\n"
                              "q REMOVE head:link\n"
                              "DISPOSE q\n"
                              "FOR cur IN head:link DO\n"
                              "  cur.num =: x\n"
                              "ENDFOR\n"
                              "ADDR p =: rp\n"
                              "IND(rp)(42)\n"
                              "ADDR ia =: ap\n"
                              "ap =: ap2\n"
                              "IND(ap)(2) =: x\n"
                              "MAXINDEX(IND(ap),1) =: x\n"
                              "NEW INTEGER ARRAY (2:4) =: ap\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* INSERT: nothing for NIL; record.link := head, head := record */
        /* (round eleven: W2 := head, W1 := q, and no W TEST - the load sets the
         * condition; probe BE19 lines 37 and 40) */
        "        w2 := $d_HEAD\n"
        "        w1 := d_Q\n"
        "        if = go M0:b\n"
        "        w move r2.0,r1.4\n"
        "        w1 =: r2.0\n"
        "M0:\n",
        /* APPEND and REMOVE: the library, with the link offset in W3 */
        /* The CLRK before and the IF K RET after are what the real compiler writes (probe
         * BE19), and they are pinned here for that reason only: #APPD and #REMV never
         * take the error exit. They are entered with ENTD, left with RETD and do not
         * touch K. REMOVE of a record that is not in the list (an empty list too) and
         * APPEND of one that is already in it END THE PROGRAM with monitor call 0; a
         * handler in force is not run (probes BE41, BE42;
         * docs/measurements/backend-2026-10-11.md 1.13, corrected 2026-10-12 - it first
         * said "leaves through the error exit"). Do not add a test that expects a
         * handler to run after REMOVE. */
        "        w2 := $d_HEAD\n"
        "        w1 := d_Q\n"
        "        w3 := $4\n"
        "        clrk\n"
        "        call ndlib_APPD,$0\n"
        "        if k ret\n",
        "        w2 := $d_HEAD\n"
        "        w1 := d_Q\n"
        "        w3 := $4\n"
        "        clrk\n"
        "        call ndlib_REMV,$0\n"
        "        if k ret\n",
        "        w1 := d_Q\n"
        "        call ndlib_DISPOSE,$0\n"
        "        if k ret\n",
        /* FOR over the list: until the pointer is NIL */
        "        w move d_HEAD,d_CUR\n"
        "        w test d_CUR\n"
        "        if = go L3:b\n"
        "L2:\n",
        /* the next record is ONE MOVE through R and a test in memory (BE19, BE41) */
        "        w move r.4,d_CUR\n"
        "        w test d_CUR\n"
        "        if >< go L2:b\n"
        "L3:\n",
        /* a routine pointer */
        "        w1 := $p_P\n"
        "        w1 =: d_RP\n"
        "        r := b.8\n"
        "        w move $42,r.20\n"
        "        callg d_RP,$0\n"
        "        if k ret\n",
        /* an array pointer is a descriptor: address for index 0, low, high */
        /* the words of the descriptor of a module array pointer are reached through R
         * (round eleven, probe BE20 line 24) */
        "        w2 := $d_IA-4\n"
        "        r := $d_AP\n"
        "        w2 =: r.0\n"
        "        w set1 r.4\n"
        "        w move $5,r.8\n"
        "        by bmove d_AP,d_AP2,$12\n"
        /* the first word of the pointer is copied BEFORE the index is loaded (read at
         * 0801AD6D-0801AE04 of the real compiler; regs.inc, asm_place) */
        "        w move d_AP,b.20\n"
        /* the registers: "ap =: ap2" (BY BMOVE ap,ap2,14B) gives out and stamps none, so
         * the stamps of the statements before it stay (the three stores through W2, then
         * the reads); the registers are those of the same rule that BE20 line 35 pins
         * against the real compiler (value W2, index W3 there, with fewer stamps) */
        "        w4 := $2\n"
        "        w3 := ind(b.20)(r4)\n"
        "        w3 =: d_X\n"
        "        r := $d_AP\n"
        "        w move r.8,d_X\n",
        /* NEW of an array: bounds aside, #DEMAND, the block waits in a word of the
         * frame, address for index 0, then the copy (probe BE20 line 42) */
        "        w1 * $4\n"
        "        call ndlib_DEMAND,$0\n"
        "        if k ret\n"
        "        w1 =: b.20\n"
        "        w1 := b.28\n"
        "        w1 * $-4\n"
        "        w1 + b.20\n"
        "        w1 =: b.24\n"
        "        by bmove b.24,d_AP,$12\n"};
    expect_program("pointers", src, want, sizeof want / sizeof want[0]);
}

/* Sets (code-patterns 1.2, 9.2; probes BE21, BE22): a set of four bytes is a word, a
 * longer one is worked on byte by byte; a member is one bit. */
static void t_sets(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)\n"
                              "TYPE dset = day SET\n"
                              "dset : week := (mon:fri), u\n"
                              "TYPE nset = INTEGER RANGE (0:40) SET\n"
                              "nset : odds := (1,3,5,39), n3\n"
                              "day : d\n"
                              "INTEGER : i\n"
                              "BOOLEAN : f\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "d IN week =: f\n"
                              "d INSERT u\n"
                              "sat REMOVE u\n"
                              "week OR u =: u\n"
                              "NOT week =: u\n"
                              "dset (mon, wed) =: u\n"
                              "week <= u =: f\n"
                              "ABS week =: i\n"
                              "odds OR n3 =: n3\n"
                              "nset (7, 8) =: n3\n"
                              "IF i IN (2, 6) THEN 1 =: i ENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* start values: the first member is the top bit of the first byte */
        "d_WEEK:\n"
        "        .byte 248, 0, 0, 0\n",
        "d_ODDS:\n"
        "        .byte 84, 0, 0, 0, 1, 0, 0, 0\n",
        /* IN: one bit is tested. The member goes into the register GIREG gives, W1 here
         * (round four; probe BE21 line 19: W1 := d; BI TEST u(W1)), and the value of the
         * membership is a word of the frame that is MOVEd (DCL38 line 17) */
        /* (the word is the first free temporary of the pool, B.24B here as in BE21 line 19 -
         * round thirteen: no word of the front end for good) */
        "        w stz b.20\n"
        "        w1 := d_D\n"
        "        bi test d_WEEK(r1)\n"
        "        if = go M0:b\n"
        "        w set1 b.20\n"
        "M0:\n"
        "        w move b.20,d_F\n",
        /* INSERT and REMOVE: one bit is set or cleared. d is still in W1 (probe SC03
         * lines 20 to 23: one load for four statements); the constant of an enumeration
         * is loaded as a word into the next register (BE21 line 63: W3 := 6B) */
        "        bi set1 d_U(r1)\n"
        "        w2 := $5\n"
        "        bi stz d_U(r2)\n",
        /* a set of four bytes is a word; NOT keeps to the seven members there are */
        /* (CP 9.2 line 19: the mask +37600000000B, here $-33554432. The mask is measured
         * for a set of an ENUMERATION only; NOT on a four-byte set of numbers is refused,
         * and a longer set is turned in all its bytes with no mask, probe BE22) */
        /* (round four: W1 holds d and W2 the constant, so the values go to W3 and W4 -
         * BE21 lines 46 and 53 have the same shape in W2. A set constant of one word is
         * a constant without a name in the data area, moved from there: DCL38 line 15,
         * BE21 line 48) */
        "        w3 := d_WEEK\n"
        "        w3 or d_U\n"
        "        w3 =: d_U\n"
        "        w4 := d_WEEK\n"
        "        w4 inv\n"
        "        w4 and $-33554432\n"
        "        w4 =: d_U\n"
        "        w move d_0C9,d_U\n",
        /* week <= u: the byte loop of PLANC-500 G, also for a set of one word (round
         * thirteen; probe BE21 lines 49 to 67): the flag, the count, W2 := count, BY1 :=
         * week(W2), BY3 := u(W2), BY3 AND BY1 (the second set is cut by the first),
         * BY1 COMP BY3, IF >< GO over, W LOOPI count,3B,back, W SET1 flag */
        "        w stz b.20\n"
        "        w stz b.24\n"
        "M1:\n"
        "        w2 := b.24\n"
        "        by1 := d_WEEK(r2)\n"
        "        by3 := d_U(r2)\n"
        "        by3 and r1\n"
        "        by1 comp r3\n"
        "        if >< go M3:b\n"
        "        w loopi b.24,$3,M1:b\n"
        "        w set1 b.20\n"
        "M3:\n",
        /* ABS of a set of an enumeration: its number of literals */
        /* (probe BE21: 7 for seven literals. For a set of NUMBERS the real compiler gives
         * the bits the set has room for - 32 for (0:20), 64 for (0:40), 128 for (0:99),
         * probes BE21, BE22 - which is not what RM 5714 says; that case is not pinned
         * here. docs/measurements/backend-2026-10-11.md 1.14) */
        /* (round thirteen: the number is not folded into the instruction - BE21 line 70,
         * "ABS week =: i" is BY2 := 7B; W2 =: i; here W4 is the register next in turn) */
        "        by4 := $7\n"
        "        w4 =: d_I\n",
        /* a longer set: byte by byte into a temporary, then a block move */
        /* the index is loaded once and stays known in W2 (regs.inc, asm_place: a
         * data-element loaded as an index stays in its register, probe PT02 lines 14-15);
         * the second element is an operand of the OR */
        /* (round thirteen: one statement of the intermediate form, IRX_SETOP; the count
         * and the result are words of the pool - B.24B and B.34B here, B.24B and B.30B in
         * BE22 line 31; the loop starts at the load of the count) */
        "        w stz b.20\n"
        "M5:\n"
        "        w2 := b.20\n"
        "        by1 := d_ODDS(r2)\n"
        "        by1 or d_N3(r2)\n"
        "        by1 =: b.28(r2)\n"
        "        w loopi b.20,$7,M5:b\n"
        "        by bmove b.28,d_N3,$8\n",
        /* a set constant lies among the literals of its routine, behind the data-elements
         * of the module, on a multiple of four, in the order the code uses them (round
         * four; probes SC01, SC02: emit.c, pool_const) */
        "        .data\n"
        "        .align 2\n"
        "d_0C9:\n"
        "        .byte 160, 0, 0, 0\n"
        "        .align 2\n"
        "d_0C10:\n"
        "        .byte 1, 128, 0, 0, 0, 0, 0, 0\n",
        "        by bmove d_0C10,d_N3,$8\n",
        /* IN a list: the value is compared with each */
        /* (i is still in W4: the store "ABS week =: i" left it there) */
        "        w4 comp $2\n"
        "        if = go M6:b\n"
        "        w4 comp $6\n"
        "        if >< go L1:b\n"
        "M6:\n"};
    expect_program("sets", src, want, sizeof want / sizeof want[0]);
}

/* A data-element of the module declared twice (the real compiler warns and compiles):
 * the name goes on meaning the FIRST one, the second gets room and its start value under
 * a label of its own (src/planc/fe/lower.c, "declared twice"; probes tests/oracle/dcl DCL11 and
 * RD01: the use reads the word at 2270B, the 4 lies at 2300B). Until 2026-10-12 the back
 * end ENDED WITH A SIGNAL on this source: the second one was named "X.2" and the pass
 * that sizes the jumps could not read that label. With two TYPES the real compiler reads
 * the first one's place with the second one's type - not copied: refused by name. */
static void t_declared_twice(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : x, y, x := 4\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "x + 1 =: y\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* x, y, and the second x with its start value */
        "d_X:\n"
        "        .space 4\n"
        "d_Y:\n"
        "        .space 4\n"
        "d_0D2_X:\n"
        "        .byte 0, 0, 0, 4\n",
        /* the name is the first one */
        "        w1 := d_X\n"
        "        w1 + $1\n"
        "        w1 =: d_Y\n",
    };
    static const char two_types[] = "MODULE m\n"
                                    "INTEGER ARRAY : stack(0:300)\n"
                                    "INTEGER : x := 1\n"
                                    "INTEGER2 : x := 2\n"
                                    "PROGRAM : main\n"
                                    "INISTACK stack\n"
                                    "7 =: x\n"
                                    "ENDROUTINE\n"
                                    "ENDMODULE\n";
    char *as;
    expect_program("a name declared twice", src, want, sizeof want / sizeof want[0]);
    as = compile("declared twice, two types", two_types, strlen(two_types), 0);
    CHECK(as == NULL);
    free(as);
}

/* A POINTER stored through a pointer changes a pointer data-element - and the register that
 * was taken to hold that pointer IS used again, as PLANC-500 G does (card R6; regs.inc,
 * store_note: a store through a pointer forgets nothing). Probe tests/oracle/be PL01 lines
 * 37 to 40: the new content gives 4 and 6 for the two sums, the real program prints 4 and 4
 * (W2 := address of r1; W2 =: q; W3 := W2.0B; W3 + W2.4B; W3 =: c; W4 := address of r2;
 * R := qq; W4 =: R.0B; W1 := W2.0B; W1 + W2.4B; W1 =: d - q.f1 through the old W2).
 * From round four to card R6 ours read q from memory again there (the manual's reading, a
 * written difference); the owner's rule of 2026-10-13 is to copy the real compiler
 * (BUGS.md C8, docs/be-nd500/byte-differences.md 31). */
static void t_pointer_stored_through_pointer(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE rec = RECORD\n"
                              "  INTEGER : f1, f2\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : c, d\n"
                              "rec : r1, r2\n"
                              "rec POINTER : q\n"
                              "rec POINTER POINTER : qq\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ADDR q =: qq\n"
                              "ADDR r1 =: q\n"
                              "q.f1 + q.f2 =: c\n"
                              "ADDR r2 =: IND(qq)\n"
                              "q.f1 + q.f2 =: d\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* qq is in W1, q in W2 for the first sum (the order of PL01: the address of q is
         * taken before a register holds q, so it is the address as a number) */
        "        w1 := $d_Q\n"
        "        w1 =: d_QQ\n"
        "        w2 := $d_R1\n"
        "        w2 =: d_Q\n"
        "        w3 := r2.0\n"
        "        w3 + r2.4\n"
        "        w3 =: d_C\n",
        /* the store through qq (R := W1), and q STILL taken from W2 for the second sum */
        "        w4 := $d_R2\n"
        "        r := r1\n"
        "        w4 =: r.0\n"
        "        w1 := r2.0\n"
        "        w1 + r2.4\n"
        "        w1 =: d_D\n",
    };
    expect_program("a pointer stored through a pointer", src, want, sizeof want / sizeof want[0]);
}

/* The limits of the back end's own tables end the COMPILE with a message that names the
 * limit and the source line - never the process (BUGS.md C14; src/planc/be-nd500/emit.c,
 * limit_hit). Each case sets one limit low enough for a small source to reach it
 * (nd500_emit_test_limits), expects no text and the message, and then compiles the same
 * source with the limits as they are. No probe and no corpus program reaches a limit. */
static void limit_case(const char *name, const char *src, int temps, int indexed, int depth,
                       int registers, int64_t allocs, const char *want, const char *line)
{
    char *as;
    nd500_emit_test_limits(temps, indexed, depth, registers, allocs);
    as = compile(name, src, strlen(src), 1);
    nd500_emit_test_limits(0, 0, 0, 4, -1);
    CHECK(as == NULL);
    if (!strstr(nd500_emit_last_limit(), want) || !strstr(nd500_emit_last_limit(), line))
    {
        printf("    %s: the message is \"%s\", wanted \"%s\" and \"%s\"\n", name,
               nd500_emit_last_limit(), want, line);
        ptest_failed_checks++;
    }
    free(as);
    as = compile(name, src, strlen(src), 1);
    CHECK(as != NULL);
    free(as);
}

static void t_limits(void)
{
    static const char head[] = "MODULE m\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER ARRAY : ia(0:9)\n"
                               "INTEGER : a, b, c\n"
                               "INTEGER RANGE (0:3) : r, q\n"
                               "ROUTINE VOID,INTEGER (INTEGER) : f(x)\n"
                               "  x + 1 RETURN\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n";
    char src[1200];

    /* two part results wait over calls: two words of temporaries, one allowed */
    snprintf(src, sizeof src, "%s%s", head,
             "f(a) + (f(b) + f(c)) =: a\n"
             "ENDROUTINE\nENDMODULE\n");
    limit_case("limit_temps", src, 1, 0, 0, 4, -1, "more words of temporaries in one routine",
               "(source line 11)");
    /* no register may be given out: the first statement that needs one is "x + 1" of
     * the routine f, line 7 */
    snprintf(src, sizeof src, "%s%s", head,
             "1 =: b\n"
             "a + b =: c\n"
             "ENDROUTINE\nENDMODULE\n");
    limit_case("limit_registers", src, 0, 0, 0, 0, -1, "no register is free", "(source line 7)");
    /* two elements whose index is an operation in one statement, one allowed */
    snprintf(src, sizeof src, "%s%s", head,
             "ia(a + 1) + ia(b + 2) =: c\n"
             "ENDROUTINE\nENDMODULE\n");
    limit_case("limit_indexed", src, 0, 1, 0, 4, -1, "indexed operands", "(source line 11)");
    /* a CASE inside a CASE, one allowed */
    snprintf(src, sizeof src, "%s%s", head,
             "CASE r\n"
             "  INCASE 0\n"
             "    CASE q\n"
             "      INCASE 1\n"
             "        2 =: a\n"
             "    ENDCASE\n"
             "  INCASE 1\n"
             "    3 =: a\n"
             "ENDCASE\n"
             "ENDROUTINE\nENDMODULE\n");
    limit_case("limit_case_depth", src, 0, 0, 1, 4, -1, "CASE statements inside each other",
               "(source line 13)");
    /* the text buffer may not grow any more: out of memory */
    snprintf(src, sizeof src, "%s%s", head,
             "1 =: a\n"
             "ENDROUTINE\nENDMODULE\n");
    limit_case("limit_memory", src, 0, 0, 0, 4, 0, "out of memory", "nd500 back end");
}

/* A limit of the back end is a compile error, and the compile goes on behind it: a second
 * limit in a later statement is reported too, each with its source line, as PLANC-500 G
 * reports every error (tests/oracle/be BE25.diag; src/planc/be-nd500/emit.c, "A LIMIT OF
 * THE BACK END ITSELF IS A COMPILE ERROR"). Until 2026-12-20 the first limit ended the
 * compile (a longjmp, BUGS.md B37), and only line 11 was reported. A second limit in the
 * same statement is not counted: line 12 has two indexed operands past the limit. */
static void t_limits_go_on(void)
{
    static const char src[] = "MODULE m\n"                                  /* 1 */
                              "INTEGER ARRAY : stack(0:300)\n"              /* 2 */
                              "INTEGER ARRAY : ia(0:9)\n"                   /* 3 */
                              "INTEGER : a, b, c\n"                         /* 4 */
                              "PROGRAM : main\n"                            /* 5 */
                              "INISTACK stack\n"                            /* 6 */
                              "ia(a + 1) + ia(b + 2) =: c\n"                /* 7 */
                              "1 =: a\n"                                    /* 8 */
                              "ia(a + 1) + ia(b + 2) + ia(c + 3) =: c\n"    /* 9 */
                              "ENDROUTINE\nENDMODULE\n";
    char *as;
    nd500_emit_test_limits(0, 1, 0, 4, -1);
    as = compile("limits_go_on", src, strlen(src), 1);
    nd500_emit_test_limits(0, 0, 0, 4, -1);
    CHECK(as == NULL);
    if (!strstr(nd500_emit_last_limit(), "(source line 7)") ||
        !strstr(nd500_emit_last_limit(), "(source line 9)"))
    {
        printf("    limits_go_on: the messages are \"%s\", wanted lines 7 and 9\n",
               nd500_emit_last_limit());
        ptest_failed_checks++;
    }
    CHECK(nd500_emit_limit_count() == 2);
    free(as);
    /* the limits as they are: the same source compiles, and no limit is left over */
    as = compile("limits_go_on", src, strlen(src), 1);
    CHECK(as != NULL);
    CHECK(nd500_emit_limit_count() == 0);
    CHECK(strlen(nd500_emit_last_limit()) == 0);
    free(as);
}

/* The module's own names keep every character (src/planc/be-nd500/emit.c, link_name), so a name
 * longer than an operand buffer ends the compile with a message - it is never cut into a
 * different name (var_name, sym_text, operand_fits). */
static void t_long_name_is_a_limit(void)
{
    char name[151];
    char src[700];
    char *as;
    memset(name, 'n', 150);
    name[150] = '\0';
    snprintf(src, sizeof src,
             "MODULE m\n"
             "INTEGER ARRAY : stack(0:300)\n"
             "INTEGER : %s\n"
             "PROGRAM : main\n"
             "INISTACK stack\n"
             "1 =: %s\n"
             "ENDROUTINE\nENDMODULE\n",
             name, name);
    as = compile("long_name", src, strlen(src), 1);
    CHECK(as == NULL);
    if (!strstr(nd500_emit_last_limit(), "longer than its buffer"))
    {
        printf("    long_name: the message is \"%s\"\n", nd500_emit_last_limit());
        ptest_failed_checks++;
    }
    free(as);
}

/* After a limit the compile goes on (B37); a limit that answers a question must answer
 * it so that the caller refuses the statement. tests/oracle100/TM25 line 8: a part of a
 * BYTES parameter as a text-move target is a limit (BUGS.md T6); text_side_known still
 * answered "known" and the side was built from bounds that are no constants (segfault in
 * var_name, GitHub CI run 50686759596). */
static void t_part_of_bytes_parameter_is_a_limit(void)
{
    static const char src[] = "MODULE tm25\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "BYTES : g6(0:5), g4(0:3)\n"
                              "ROUTINE VOID,VOID (BYTES WRITE) : mv(p)\n"
                              "  g4 =: p(1:2)\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "mv(g6)\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char *as = compile("part_param", src, strlen(src), 1);
    CHECK(as == NULL);
    if (!strstr(nd500_emit_last_limit(), "T6: not measured"))
    {
        printf("    part_param: the message is \"%s\"\n", nd500_emit_last_limit());
        ptest_failed_checks++;
    }
    free(as);
}

/* A part of an array as a parameter, CONVERT, FORCE, SIZE, RETURN in the main program
 * (probe BE23) and STANDARD routines (code-patterns 3.5, probe BE24). */
static void t_sub_arrays_convert_and_standard(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : ia(1:8)\n"
                              "INTEGER : i, w\n"
                              "INTEGER1 : b1\n"
                              "INTEGER POINTER : ip\n"
                              "ROUTINE VOID,INTEGER (INTEGER ARRAY) : sum(a)\n"
                              "  a(1) RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE STANDARD VOID,VOID (INTEGER, INTEGER WRITE) : st(v,q)\n"
                              "  v + 1 =: q\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "sum(ia(i:4)) =: w\n"
                              "w CONVERT INTEGER1 =: b1\n"
                              "ip FORCE INTEGER =: w\n"
                              "SIZE(ia) =: w\n"
                              "st(5,w)\n"
                              "st(ia(2),w)\n"
                              "IF i = 3 THEN RETURN ENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* inside a STANDARD routine a parameter is reached through its address */
        /* (as IND(B.x), not through R: probe GEN34 line 6, W1 := IND(B.24B);
         * W1 + 1B; W1 =: IND(B.30B)) */
        "p_ST:\n"
        "        ents $28:w\n"
        "        w1 := ind(b.20)\n"
        "        w1 + $1\n"
        "        w1 =: ind(b.24)\n"
        "        ret\n",
        /* ia(i:4): the descriptor of the whole array with the bounds written, built in
         * three words of the frame - the highest index first, W MOVE for a constant and
         * for a data-element, the address through the register GIREG gives (probes
         * tests/oracle/be AP01 lines 34 and 35: W MOVE 5B,B.34B; W MOVE 2B,B.30B;
         * W2 := address; W2 =: B.24B; R := B.10B; BY BMOVE B.24B,R.24B,14B. Until round
         * five every word went through W1) */
        "        w move $4,b.28\n"
        "        w move d_I,b.24\n"
        "        w1 := $d_IA-4\n"
        "        w1 =: b.20\n"
        "        r := b.8\n"
        "        by bmove b.20,r.20,$12\n"
        "        call p_SUM,$0\n"
        "        if k ret\n",
        /* CONVERT to a narrower type takes the low part; FORCE changes nothing */
        "        by1 =: d_B1\n"
        "        w move d_IP,d_W\n"
        "        w move $32,d_W\n",
        /* a STANDARD routine: addresses in the CALL, no IF K RET. A constant goes into its
         * word with one instruction (probe GEN34 line 16: W MOVE 5B,B.24B:S) */
        /* (the word is b.32: the three words b.20 to b.28 are the descriptor temporary
         * of "sum(ia(i:4))" above, and a one-word temporary never takes those - probe
         * tests/oracle/be AP03, routine "second": the descriptor in B.40B to B.50B, the
         * part result of the next statement in B.54B) */
        "        w move $5,b.32\n"
        "        call p_ST,$2,b.32,d_W\n"
        "        w3 := $2\n"
        "        w2 laddr d_IA-4(r3)\n"
        "        w2 =: b.32\n"
        "        call p_ST,$2,ind(b.32),d_W\n"
        "        w comp2 d_I,$3\n"
        "        if >< go L1:b\n"
        /* RETURN in the main program ends the program; no GO follows at the end of an IF
         * without ELSE (GEN15 lines 6-8; regs.inc, IRS_JUMP with slot = 1) */
        "        call 0xf8000000,$0\n"
        "L1:\n"};
    expect_program("part C", src, want, sizeof want / sizeof want[0]);
}

/* MOD with sign is Xn DIV4 a,b,c: the remainder in register n, the quotient in c and not
 * used (ND5 6311-6330). SHIFT between two INTEGERs is W SHA with the count in register 4:
 * the count stays in its own size and the machine reads its low byte with sign (ND5 5124,
 * 5169). Which divide and which shift a line gets depends on the TYPES of the operands in
 * ways the manual does not give (docs/measurements/backend-2026-10-11.md 1.23, 1.24); this
 * test has only the plain INTEGER case. The narrow cases (UDIV, SHL, the halfword divide
 * that makes 40000 / 200 into 65409) are checked by the run-and-compare probes BE36 to
 * BE40 and HST01 to HST05. */
static void t_operators(void) /* code-patterns 4.2 */
{
    expect_pattern("        w2 div4 d_A,$5,r3\n"
                   "        w2 =: d_B\n");
    expect_pattern("        w1 := d_A\n"
                   "        w sha r1,r2\n"
                   "        w1 =: d_C\n");
    expect_pattern("        w incr d_A\n");
}

static void t_handlers_and_text(void) /* code-patterns 6.6, 6.7, 1.4 */
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : a, b\n"
                              "BYTES : s(0:9)\n"
                              "ROUTINE VOID,VOID (INTEGER) : fail(p)\n"
                              "  p ERRETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : mid\n"
                              "  ON ROUTINEERROR DO\n"
                              "    ERRCODE =: b\n"
                              "  ENDON\n"
                              "  fail(7)\n"
                              "  ASSERT a = 1\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "'abc' =: s\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* the handler: a jump around it, ENTD, L into its slot, W1 into B.14B, the
         * statements, CLRK and back (6.7) */
        "p_MID:\n"
        "        ents $24:w\n"
        "        go L0:b\n"
        "L1:\n"
        "        entd\n"
        "        l =: b.20\n"
        "        w1 =: b.12\n"
        "        w1 =: d_B\n"
        "        clrk\n"
        "        jumpg b.20\n"
        "L0:\n",
        /* while it is in force: IF -K GO over; CALL handler in place of IF K RET (6.7) */
        "        call p_FAIL,$0\n"
        "        if -k go M0:b\n"
        "        call L1,$0\n"
        "M0:\n",
        /* ASSERT: a jump over CALL #FATA when the condition holds; nothing after (6.6) */
        "        w comp2 d_A,$1\n"
        "        if = go L2:b\n"
        "        call ndlib_FATA,$0\n"
        "L2:\n",
        /* text into BYTES: two string descriptors (length, address) and BY SMOVE (1.4) */
        "        w1 clr\n"
        "        w2 clr\n"
        "        by smove vd_0,vd_1\n",
        ("vd_0:   .long 3, s_0\n"
        "vd_1:   .long 10, d_S\n")};
    char *as = compile("handlers", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
}

/* Records as parameters, in-values and out-values: always the ADDRESS of the record
 * (code-patterns 3.4, 3.5; probes BE26, BE27). */
static void t_records_as_parameters(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE rec = RECORD\n"
                              "  INTEGER : a, b\n"
                              "ENDRECORD\n"
                              "rec : r1, r2\n"
                              "INTEGER : g\n"
                              "ROUTINE VOID,VOID (rec WRITE, INTEGER) : setr(r, v)\n"
                              "  v =: r.b\n"
                              "ENDROUTINE\n"
                              "ROUTINE rec,rec : same\n"
                              "  @.b =: g\n"
                              "  @ RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (rec WRITE, rec) : cpy(d, s)\n"
                              "  rec : loc\n"
                              "  s =: d\n"
                              "  setr(loc, 1)\n"
                              "  setr(d, 2)\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "setr(r1, 5)\n"
                              "r1 same =: r2\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* the slot of a record parameter is one word, so v lies at B.30B; a component is
         * reached through the address in the slot: R := B.24B:S, R.4B:S (3.4 line 18) */
        "p_SETR:\n"
        "        ents $28:w\n"
        "        r := b.20\n"
        "        w move b.24,r.4\n",
        /* a record in-value: the address from W1 into the value slot; a record
         * out-value: the address in W1 (3.4 line 23, 3.5 line 25) */
        /* W1 holds the address, so it is the base of the component and is still the
         * out-value at the end (probe GEN08 line 24: W MOVE W1.4B,g) */
        "p_SAME:\n"
        "        ents $24:w\n"
        "        w1 =: b.20\n"
        "        w move r1.4,d_G\n"
        "        ret\n",
        /* record parameter into record parameter: the address of the target into the
         * register GIREG gives, the source as IND of its word (probe BE26 "s =: d":
         * W1 := B.24B; BY BMOVE IND(B.30B),W1.0B,11B; regs.inc, val_copy) */
        "        w1 := b.20\n"
        "        by bmove ind(b.24),r1.0,$8\n",
        /* a record in the frame as a parameter: BY LADDR (probes BE26, RC02 line 49:
         * BY2 LADDR B.30B; R := B.10B; W2 =: R.24B; regs.inc, addr_load) */
        "        by2 laddr b.28\n"
        "        r := b.8\n"
        "        w2 =: r.20\n"
        "        w set1 r.24\n"
        "        call p_SETR,$0\n",
        /* a record parameter passed on: the word in its slot is an address, which is
         * loaded and stored, never moved (probes BE26 "sum(r)", RC02 line 47:
         * W2 := B.24B; R := B.10B; W2 =: R.24B) */
        "        w2 := b.20\n"
        "        r := b.8\n"
        "        w2 =: r.20\n"
        "        w move $2,r.24\n"
        "        call p_SETR,$0\n",
        /* a record of the module: its address as a word constant (3.4 line 34) */
        "        w1 := $d_R1\n"
        "        r := b.8\n"
        "        w1 =: r.20\n"
        "        w move $5,r.24\n"
        "        call p_SETR,$0\n",
        /* the record that comes back is copied from the address in W1 (3.5 line 38); the
         * source is reached through a pointer, so the address of the target goes into a
         * register first (probe BE27 line 31, "mk(1) =: r1": W2 := address; R := W1;
         * BY BMOVE R.0B,W2.0B,10B; regs.inc, val_copy) */
        "        w1 := $d_R1\n"
        "        call p_SAME,$0\n"
        "        if k ret\n"
        "        w2 := $d_R2\n"
        "        r := r1\n"
        "        by bmove r.0,r2.0,$8\n"};
    expect_program("records", src, want, sizeof want / sizeof want[0]);
}

/* INISTACK in a routine that is not the main program: ENTM, the parameters fetched from
 * the caller's block, the old top of stack put back before every way out
 * (code-patterns 2.1; probes GEN34, BE28). */
static void t_routine_with_its_own_stack(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : stk2(0:200)\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : dbl(p)\n"
                              "  p * 2 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : os(p)\n"
                              "  INISTACK stk2\n"
                              "  dbl(p) RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE STANDARD VOID,VOID (INTEGER) : ss(p)\n"
                              "  INISTACK stk2\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        "p_OS:\n"
        "        entm d_STK2,$28:w,$804:h\n"
        /* BY BMOVE R.24B:S,B.24B:S,10B: the parameter and the value slot */
        "        r := b.0\n"
        "        r := r.8\n"
        "        by bmove r.20,b.20,$8\n"
        "        r := b.8\n"
        "        w move b.20,r.20\n"
        "        call p_DBL,$0\n"
        /* in place of IF K RET */
        "        if -k go M0:b\n"
        "        r := b.0\n"
        "        r := r.8\n"
        "        tos := r.0\n"
        "        retk\n"
        "M0:\n"
        "        r := b.0\n"
        "        r := r.8\n"
        "        tos := r.0\n"
        "        ret\n",
        /* STANDARD: the CALL instruction fills the slots, nothing is fetched */
        "p_SS:\n"
        "        entm d_STK2,$24:w,$804:h\n"
        "        r := b.0\n"
        "        r := r.8\n"
        "        tos := r.0\n"
        "        ret\n"};
    expect_program("own stack", src, want, sizeof want / sizeof want[0]);
}

/* MONITOR_CALL: a call of #MON_P with every operand as an address, the number first
 * (probes BE29 to BE32; docs/measurements/backend-2026-10-11.md 1.19). */
static void t_monitor_call(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : dev, ch, g\n"
                              "INTEGER1 : b1\n"
                              "BYTES : msg(0:9)\n"
                              "INTEGER ARRAY : ia(0:3)\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "MONITOR_CALL(2B, dev, ch)\n"
                              "MONITOR_CALL('OutByte', dev, ch + 1)\n"
                              "MONITOR_CALL('outbyt', 1, b1)\n"
                              "MONITOR_CALL(g, ia(2))\n"
                              "MONITOR_CALL(32B, msg)\n"
                              "MONITOR_CALL('LEAVE')\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* W MOVE 2B,B.x; CALL #MON_P,3B,B.x,dev,ch; IF K RET */
        "        w move $2,b.20\n"
        "        call ndlib_MON_P,$3,b.20,d_DEV,d_CH\n"
        "        if k ret\n",
        /* a name is the number the MON-CALL-NAMES file gives it; a value that is worked
         * out goes into a word of the frame */
        "        w move $2,b.20\n"
        "        w2 := d_CH\n"
        "        w2 + $1\n"
        "        w2 =: b.24\n"
        "        call ndlib_MON_P,$3,b.20,d_DEV,b.24\n",
        /* the start of exactly one name is that name; a constant goes into a word; a
         * data-element of any size is passed as it is */
        /* (with one instruction, like any store of a constant: W MOVE 5B,B.24B:S in
         * probe GEN34 line 16; also 1: W MOVE 1B, not W SET1 - probe BE29 line 51) */
        "        w move $2,b.20\n"
        "        w move $1,b.24\n"
        "        call ndlib_MON_P,$3,b.20,b.24,d_B1\n",
        /* a number in a data-element: its address; an array element: its address is
         * worked out and passed IND; the register of the address comes first, the index
         * goes into the next one (probe BE24 lines 41 and 43) */
        "        w3 := $2\n"
        "        w2 laddr d_IA(r3)\n"
        "        w2 =: b.20\n"
        "        call ndlib_MON_P,$2,d_G,ind(b.20)\n",
        /* an array: its descriptor into three words, each passed IND. The three words
         * are a descriptor temporary: new words behind the two one-word temporaries the
         * statements above made (b.20, b.24), never over a free one (emit.c,
         * gen_mon_call; regs.inc, desc_take) */
        "        w move $26,b.20\n"
        "        by bmove vd_0,b.28,$12\n"
        "        call ndlib_MON_P,$4,b.20,ind(b.28),ind(b.32),ind(b.36)\n",
        "vd_0:   .long d_MSG, 0, 9\n",
        /* no parameters: the number alone */
        ("        w move $0,b.20\n"
        "        call ndlib_MON_P,$1,b.20\n")};
    static const char bad[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : dev\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "MONITOR_CALL('Out', dev)\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char dir[1024];
    planc_options opt;
    planc_source *source;
    planc_result *res;
    const ir_unit *unit;
    const planc_diag *d;
    char *as = NULL;
    size_t n;
    size_t i;

    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/oracle/be", PLANC_TEST_DATA_DIR);
    opt.include = test_include;
    opt.include_user = dir;

    source = planc_source_from_buffer("moncall", src, sizeof src - 1);
    res = planc_analyse(source, &opt);
    unit = planc_lower(res);
    CHECK(unit != NULL);
    if (unit)
    {
        as = nd500_emit(unit, NULL);
        strip_n21_marks(as);
    }
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
    planc_free(res);
    planc_source_free(source);

    /* the start of several names is no name (probe BE31) */
    source = planc_source_from_buffer("moncall", bad, sizeof bad - 1);
    res = planc_analyse(source, &opt);
    d = planc_diagnostics(res, &n);
    CHECK_INT(n, 1);
    if (n == 1)
    {
        CHECK_STR(d[0].text, "INVALID MONITOR CALL NAME");
        CHECK_INT(d[0].line, 6);
    }
    planc_free(res);
    planc_source_free(source);

    /* without the file a name cannot be used, a number can (probe BE29 as first run) */
    source = planc_source_from_buffer("moncall", src, sizeof src - 1);
    res = planc_analyse(source, NULL);
    d = planc_diagnostics(res, &n);
    CHECK_INT(n, 3);
    for (i = 0; i < n; i++)
    {
        CHECK_STR(d[i].text, "THE MON-CALL-NAMES FILE WAS NOT FOUND");
    }
    if (n == 3)
    {
        CHECK_INT(d[0].line, 10);
        CHECK_INT(d[2].line, 14);
    }
    planc_free(res);
    planc_source_free(source);
}

/* ERRCODE outside a handler is the frame word B.14B, read and written (PLANC-500 G,
 * tests/oracle exp QF19 "W MOVE B.14B:S,R.44B:S", QE56 "W MOVE 5B,B.14B:S"). */
static void t_errcode_outside_handler(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "5 =: ERRCODE\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move $5,b.12\n"};
    expect_program("errcode outside a handler", src, want, sizeof want / sizeof want[0]);
}

/* BIT_SIZE of an INTEGER data-element: the constant 32 (PLANC-500 G, tests/oracle dcl STL18:
 * W MOVE 40B,n). */
static void t_bit_size_of_integer(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "bit_size(n) =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move $32,d_N\n"};
    expect_program("bit size of an integer", src, want, sizeof want / sizeof want[0]);
}

/* MOD 4 in a RECORD PACKED (PLANC-500 G, tests/oracle dcl MD06 and the probes in
 * src/planc/fe/layout.inc at layout_packed_mod4): a component of whole bytes that fits the
 * pack word in use starts that word again; one that does not fit starts at the next multiple
 * of 4 behind the bits used. SIZE of each type is a constant. */
static void t_packed_mod4_size(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE t1 = RECORD PACKED\nINTEGER1 : c\nINTEGER2 : a MOD 4\nENDRECORD\n"
                              "TYPE t2 = RECORD PACKED\nINTEGER1 : c\nINTEGER2 : a MOD 4\n"
                              "INTEGER1 : e\nENDRECORD\n"
                              "TYPE t3 = RECORD PACKED\nINTEGER1 : c\nINTEGER : a MOD 4\nENDRECORD\n"
                              "TYPE t4 = RECORD PACKED\nBOOLEAN : b\nINTEGER1 : c MOD 4\nENDRECORD\n"
                              "TYPE t5 = RECORD PACKED\nINTEGER1 : c1, c2, c3, c4, c5\n"
                              "INTEGER2 : a MOD 4\nENDRECORD\n"
                              "INTEGER : n1, n2, n3, n4, n5\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "SIZE t1 =: n1\nSIZE t2 =: n2\nSIZE t3 =: n3\n"
                              "SIZE t4 =: n4\nSIZE t5 =: n5\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    /* MD06 / MDP1 p1: 2; p5: 3; p6: 8; p7: 1; MDP2 q11: 6 */
    static const char *const want[] = {"        w move $2,d_N1\n", "        w move $3,d_N2\n",
                                       "        w move $8,d_N3\n", "        w set1 d_N4\n",
                                       "        w move $6,d_N5\n"};
    expect_program("packed mod 4 size", src, want, sizeof want / sizeof want[0]);
}

/* "i IN a" with an array: the index set of the array (PLANC-500 G, tests/oracle dcl K4P162):
 * a lowest index 0 is W TEST, the highest a W COMP2 with the constant. */
static void t_in_array(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : a(0:2)\n"
                              "INTEGER : i, s\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "IF i IN a THEN\n1 =: s\nENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w test d_I\n        if < go ",
                                       "        w comp2 d_I,$2\n        if > go "};
    expect_program("in array", src, want, sizeof want / sizeof want[0]);
}

/* "i IN m(1)" with a row of an array of arrays (PLANC-500 G, tests/oracle dcl K4P165): the
 * descriptor of the row is built in the frame once for the lowest index and once more for
 * the highest, and the bound is loaded into a register before the compare. */
static void t_in_array_row(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY ARRAY : m(0:2,0:2)\n"
                              "INTEGER : i, s\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "IF i IN m(1) THEN\n1 =: s\nENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move $2,b.28\n"
                                       "        w stz b.24\n"
                                       "        w2 := $3\n"
                                       "        w1 laddr d_M(r2)\n"
                                       "        w1 =: b.20\n"
                                       "        w3 := b.24\n"
                                       "        w comp2 d_I,r3\n"
                                       "        if < go ",
                                       "        w move $2,b.40\n"
                                       "        w stz b.36\n"
                                       "        w4 laddr d_M(r2)\n"
                                       "        w4 =: b.32\n"
                                       "        w1 := b.40\n"
                                       "        w comp2 d_I,r1\n"
                                       "        if > go "};
    expect_program("in array row", src, want, sizeof want / sizeof want[0]);
}

/* MONITOR_CALL as a value, and the bare name with no parameters (PLANC-500 G, tests/oracle
 * exp QL06, dcl STL29, STJ29, STK29): the call as the statement is written, then W1 is the
 * value; the bare name is CALL #MON_P,0B with no number. */
static void t_monitor_call_value(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "MONITOR_CALL(n) =: n\n"
                              "monitor_call + 1 =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* STL29: CALL #MON_P,1B,n; IF K RET; W1 =: n */
        "        call ndlib_MON_P,$1,d_N\n"
        "        if k ret\n"
        "        w1 =: d_N\n",
        /* STK29: CALL #MON_P,0B; IF K RET; W1 + 1B; W1 =: n */
        "        call ndlib_MON_P,$0\n"
        "        if k ret\n"
        "        w1 + $1\n"
        "        w1 =: d_N\n"};
    expect_program("monitor call value", src, want, sizeof want / sizeof want[0]);
}

/* "p IN (h:nxt)", IN with a pointer implied range: a call of #NIP (PLANC-500 G, tests/oracle
 * dcl K4P347, K4P353; docs/measurements/cross-compiler-gaps-2026-12-17.md, row 4). K4P353:
 * W1 holds p after "h =: p", and W1 := p is loaded again; the address of h is the number.
 * K4P347: W1 holds h, so the address is W2 LADDR h. */
static void t_in_pointer_range(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : i\n"
                              "TYPE node = RECORD\n"
                              "  INTEGER : val\n"
                              "  node POINTER : nxt\n"
                              "ENDRECORD\n"
                              "node : n1\n"
                              "node POINTER : p, h\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ADDR n1 =: h\n"
                              "h =: p\n"
                              "IF p IN (h:nxt) THEN 1 =: i ENDIF\n"
                              "ADDR n1 =: h\n"
                              "IF p IN h:nxt THEN 1 =: i ENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* K4P353 */
        "        w1 =: d_P\n"
        "        w2 := $d_H\n"
        "        w1 := d_P\n"
        "        w3 := $4\n"
        "        clrk\n"
        "        call ndlib_NIP,$0\n"
        "        if k ret\n"
        "        w test r1\n"
        "        if = go L",
        /* K4P347 */
        "        w2 laddr d_H\n"
        "        w1 := d_P\n"
        "        w3 := $4\n"
        "        clrk\n"
        "        call ndlib_NIP,$0\n"};
    expect_program("in pointer range", src, want, sizeof want / sizeof want[0]);
}

/* Nested modules (PLANC-500 G, tests/oracle dcl K4P210, MOD08, QL20, QL21, QM18, QO11;
 * docs/measurements/cross-compiler-gaps-2026-12-17.md, row 10): one module in the object.
 * The data of a nested module lies in the outer module's data area in source order (MOD08:
 * q of the nested module at 0B, stack after it); an EXPORT in a nested module writes no
 * name (QL20: no DEF for r1 or its ALIAS XRONE); an IMPORT of a routine another nested
 * module has is a call inside the object (QL20: CALL #PCLC+offset, no REF). */
static void t_nested_modules(void)
{
    static const char src[] = "MODULE ql20\n"
                              "MODULE m0\n"
                              "INTEGER : q\n"
                              "ENDMODULE\n"
                              "MODULE m1\n"
                              "EXPORT r1\n"
                              "ROUTINE VOID,VOID : r1 ALIAS 'XRONE'\n"
                              "OUTPUT(1,'I4',7)\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n"
                              "MODULE m2\n"
                              "IMPORT (ROUTINE VOID,VOID : r1)\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "r1\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n"
                              "ENDMODULE\n";
    char *as = compile("nested modules", src, strlen(src), 1);
    const char *q;
    const char *stack;
    if (!as)
    {
        return;
    }
    q = strstr(as, "d_Q:");
    stack = strstr(as, "d_STACK:");
    if (!q || !stack || q > stack || !strstr(as, "call p_R1,$0") || strstr(as, "XRONE") ||
        strstr(as, "ndref_") || strstr(as, ".globl p_R1"))
    {
        printf("    nested modules: q not before stack, the call of r1 not inside the object, "
               "or a name of r1 written for other files; got:\n%s\n",
               as);
        ptest_failed_checks++;
    }
    free(as);
}

/* Parts of arrays that are not BYTES, a part of a part, and a value into a part (PLANC-500 G:
 * tests/oracle/dcl K4P402, K4P411, exp QE31; docs/measurements/cross-compiler-gaps-2026-12-17.md
 * rows 12 to 14). ia(1:3) =: ib(1:3) is two descriptors built with W LADDR and a W SMOVE behind
 * IF < GO; ia(1:3)(1:2) cuts the outer part through IND(B.24B) of the inner one's twelve bytes;
 * 9 =: a(2:3) is W4 SFILL of the part's descriptor. A part and a whole array that is not BYTES
 * was not measured: refused by name. */
static void t_array_parts(void)
{
    static const char move[] = "MODULE k4p402\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER ARRAY : ia(0:9), ib(0:9)\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "ia(1:3) =: ib(1:3)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char pop[] = "MODULE k4p411\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : ia(0:9), ib(0:9)\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ia(1:3)(1:2) =: ib\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char fill[] = "MODULE qe31\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER ARRAY : a(1:4)\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "9 =: a(2:3)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char mixed[] = "MODULE mix\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER ARRAY : ia(0:9), ib(0:9)\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "ia(1:3) =: ib\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    char *a = compile("array parts: part into part", move, strlen(move), 1);
    char *b = compile("array parts: part of a part", pop, strlen(pop), 1);
    char *c = compile("array parts: value into a part", fill, strlen(fill), 1);
    char *d = compile("array parts: part into a whole array", mixed, strlen(mixed), 0);
    if (a && !(strstr(a, "w2 laddr ") && strstr(a, "if < go ") && strstr(a, "w smove b.")))
    {
        printf("    array parts: part into part is not W LADDR / IF < GO / W SMOVE; got:\n%s\n", a);
        ptest_failed_checks++;
    }
    if (b && !(strstr(b, "w3 laddr ind(b.20)(r2)") && strstr(b, "w smove b.32,")))
    {
        printf("    array parts: a part of a part is not cut through IND(B.24B); got:\n%s\n", b);
        ptest_failed_checks++;
    }
    if (c && !strstr(c, "w4 sfill b.20"))
    {
        printf("    array parts: a value into a part is not W4 SFILL of its descriptor; got:\n%s\n",
               c);
        ptest_failed_checks++;
    }
    if (d)
    {
        printf("    array parts: a part into a whole INTEGER array was compiled, it must be "
               "refused (not measured); got:\n%s\n",
               d);
        ptest_failed_checks++;
    }
    free(a);
    free(b);
    free(c);
    free(d);
}

/* An array of arrays with no bounds, its start value a list of lists or of texts (PLANC-500 G,
 * tests/oracle dcl QF36, QF37, QF42, QF43; docs/measurements/cross-compiler-gaps-2026-12-17.md
 * row 15): as many rows as the list, each as long as the first inner list, both from 0; a
 * shorter row is filled with zeros. ((1,2,3),(4,5)) is the words 1 2 3 4 5 0, ('abc','de') the
 * bytes abcde 0, and a(1,1) of ((1,2),(3,4)) the fourth word (W2 := 3B). The ND-100 refuses it
 * (PLANC-100 F not measured). */
static void t_start_values_no_bounds(void)
{
    static const char words[] = "MODULE qf42\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER ARRAY ARRAY : a := ((1,2,3),(4,5))\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char text[] = "MODULE qf43\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "BYTES ARRAY : ba := ('abc','de')\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char use[] = "MODULE qf36\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY ARRAY : a := ((1,2),(3,4))\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "OUTPUT(1,'I8',MAXINDEX(a,2))\n"
                              "OUTPUT(1,'I8',a(1,1))\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char *a = compile("no bounds: words", words, strlen(words), 1);
    char *b = compile("no bounds: texts", text, strlen(text), 1);
    char *c = compile("no bounds: MAXINDEX and an element", use, strlen(use), 1);
    planc_options opt;
    planc_source *src;
    planc_result *res;
    if (a && !strstr(a, ".byte 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3\n"
                        "        .byte 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 0\n"))
    {
        printf("    no bounds: ((1,2,3),(4,5)) is not the words 1 2 3 4 5 0; got:\n%s\n", a);
        ptest_failed_checks++;
    }
    if (b && !strstr(b, ".byte 97, 98, 99, 100, 101, 0\n"))
    {
        printf("    no bounds: ('abc','de') is not the bytes abcde 0; got:\n%s\n", b);
        ptest_failed_checks++;
    }
    if (c && !strstr(c, "w2 := $3"))
    {
        printf("    no bounds: a(1,1) of ((1,2),(3,4)) is not the fourth word; got:\n%s\n", c);
        ptest_failed_checks++;
    }
    memset(&opt, 0, sizeof opt);
    opt.data_layout = 100;
    opt.target_machine = 100;
    src = planc_source_from_buffer("no bounds nd100", words, strlen(words));
    res = planc_analyse(src, &opt);
    if (planc_lower(res))
    {
        printf("    no bounds: the ND-100 compiled it; it must be refused (PLANC-100 F not "
               "measured)\n");
        ptest_failed_checks++;
    }
    planc_free(res);
    planc_source_free(src);
    free(a);
    free(b);
    free(c);
}

/* The standard routine BIT(word, bit) (PLANC-500 G, tests/oracle dcl QR11, QR14, exp QE38;
 * docs/measurements/cross-compiler-gaps-2026-12-17.md rows 1 and 2). As a value it is a
 * relation as a value with GETBI: W STZ B.t; W1 GETBI i,3B; IF = GO; W SET1 B.t - a bit in a
 * data-element is loaded as a word first and is the bit operand (W1 := n; W2 GETBI i,BY1).
 * "TRUE =: BIT(i,3)" is W1 := 1B; W1 PUTBI i,3B. A store of anything but TRUE, the host and
 * the ND-100 refuse by name (not measured). */
static void t_bit_standard_routine(void)
{
    static const char rd_const[] = "MODULE qr14\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "INTEGER : i\n"
                                   "BOOLEAN : b\n"
                                   "PROGRAM : main\n"
                                   "INISTACK stack\n"
                                   "8 =: i\n"
                                   "BIT(i,3) =: b\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    static const char rd_var[] = "MODULE qr11\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "INTEGER : i, n\n"
                                 "BOOLEAN : b\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "3 =: n\n"
                                 "BIT(i,n) =: b\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char st[] = "MODULE qe38\n"
                             "INTEGER ARRAY : stack(0:300)\n"
                             "INTEGER : i\n"
                             "PROGRAM : main\n"
                             "INISTACK stack\n"
                             "0 =: i\n"
                             "TRUE =: BIT(i,3)\n"
                             "ENDROUTINE\n"
                             "ENDMODULE\n";
    static const char st_false[] = "MODULE qe38f\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "INTEGER : i\n"
                                   "PROGRAM : main\n"
                                   "INISTACK stack\n"
                                   "FALSE =: BIT(i,3)\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    char *a = compile("BIT: constant bit read", rd_const, strlen(rd_const), 1);
    char *b = compile("BIT: bit in a data-element read", rd_var, strlen(rd_var), 1);
    char *c = compile("BIT: TRUE stored", st, strlen(st), 1);
    char *d = compile("BIT: FALSE stored is refused", st_false, strlen(st_false), 0);
    planc_options opt;
    planc_source *src;
    planc_result *res;
    if (a && !strstr(a, "        w stz b.20\n"
                        "        w1 getbi d_I,$3\n"
                        "        if = go M0:b\n"
                        "        w set1 b.20\n"))
    {
        printf("    BIT: BIT(i,3) is not W STZ; W1 GETBI i,3B; IF = GO; W SET1; got:\n%s\n", a);
        ptest_failed_checks++;
    }
    if (b && !strstr(b, "        w2 getbi d_I,r1\n"))
    {
        printf("    BIT: BIT(i,n) is not W1 := n; W2 GETBI i,BY1; got:\n%s\n", b);
        ptest_failed_checks++;
    }
    if (c && !strstr(c, "        w1 := $1\n"
                        "        w1 putbi d_I,$3\n"))
    {
        printf("    BIT: TRUE =: BIT(i,3) is not W1 := 1B; W1 PUTBI i,3B; got:\n%s\n", c);
        ptest_failed_checks++;
    }
    memset(&opt, 0, sizeof opt);
    opt.data_layout = 100;
    opt.target_machine = 100;
    src = planc_source_from_buffer("BIT nd100", rd_const, strlen(rd_const));
    res = planc_analyse(src, &opt);
    if (planc_lower(res))
    {
        printf("    BIT: the ND-100 compiled it; it must be refused (PLANC-100 F not "
               "measured)\n");
        ptest_failed_checks++;
    }
    planc_free(res);
    planc_source_free(src);
    free(a);
    free(b);
    free(c);
    free(d);
}

/* A second INISTACK straight after the first in the main program (PLANC-500 G, tests/oracle
 * dcl INI08, STI10, STM03, STM10; docs/measurements/cross-compiler-gaps-2026-12-17.md,
 * row 11): G compiles only the last one - INIT takes the array of the second INISTACK
 * (STM10: a2, size 50B) and the first leaves no code. `INISTACK (stack)` is `INISTACK
 * stack` (STM03). INISTACK after another statement, and a second INISTACK in a routine that
 * is not the main program, were not measured: refused by name. */
static void t_inistack_twice(void)
{
    static const char once[] = "MODULE stm10\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER ARRAY : a2(0:9)\n"
                               "PROGRAM : main\n"
                               "INISTACK a2\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char twice[] = "MODULE stm10\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER ARRAY : a2(0:9)\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "INISTACK a2\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char paren[] = "MODULE stm10\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER ARRAY : a2(0:9)\n"
                                "PROGRAM : main\n"
                                "INISTACK a2\n"
                                "INISTACK (a2)\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char later[] = "MODULE stm10\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER : n\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "1 =: n\n"
                                "INISTACK stack\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    char *a = compile("inistack twice: once", once, strlen(once), 1);
    char *b = compile("inistack twice: twice", twice, strlen(twice), 1);
    char *c = compile("inistack twice: in brackets", paren, strlen(paren), 1);
    char *d = compile("inistack twice: after a statement", later, strlen(later), 0);
    if (a && b && c && (strcmp(a, b) != 0 || strcmp(a, c) != 0))
    {
        printf("    inistack twice: the text is not the text of the last INISTACK alone; "
               "once:\n%s\ntwice:\n%s\nin brackets:\n%s\n",
               a, b, c);
        ptest_failed_checks++;
    }
    if (a && !(strstr(a, "init d_A2,") && strstr(a, ":w,$40:b\n")))
    {
        /* G writes the size 40 as CD and one byte (STM10: "(LDI,2) 50B") */
        printf("    inistack twice: the size of a 40-byte stack is not one byte; got:\n%s\n", a);
        ptest_failed_checks++;
    }
    if (d)
    {
        printf("    inistack twice: INISTACK after a statement was compiled, it must be "
               "refused (not measured); got:\n%s\n",
               d);
        ptest_failed_checks++;
    }
    free(a);
    free(b);
    free(c);
    free(d);
}

/* $LIBRARY-MODE (PLANC-500 G, tests/oracle pre CMD06, CMD28, QG13, CMD11;
 * docs/measurements/cross-compiler-gaps-2026-12-17.md, row 16): over a module that exports
 * nothing G writes no library mark, the object is the one without the command, whether the
 * command stands before MODULE (CMD06) or inside it (QG13). A module that exports gets a LIB
 * group our object cannot hold (CMD11): refused by name (BUGS.md B32). */
static void t_library_mode(void)
{
    static const char plain[] = "MODULE qg13\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char before[] = "$LIBRARY-MODE ON\n"
                                 "MODULE qg13\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char inside[] = "MODULE qg13\n"
                                 "$LIBRARY-MODE\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char exports[] = "$LIBRARY-MODE ON\n"
                                  "MODULE lib\n"
                                  "EXPORT shared\n"
                                  "INTEGER : shared := 5\n"
                                  "ENDMODULE\n";
    char *a = compile("library mode: without", plain, strlen(plain), 1);
    char *b = compile("library mode: before MODULE", before, strlen(before), 1);
    char *c = compile("library mode: inside MODULE", inside, strlen(inside), 1);
    char *d = compile("library mode: a module that exports", exports, strlen(exports), 0);
    if (a && b && c && (strcmp(a, b) != 0 || strcmp(a, c) != 0))
    {
        printf("    library mode: the text with $LIBRARY-MODE is not the text without it; "
               "without:\n%s\nbefore MODULE:\n%s\ninside:\n%s\n",
               a, b, c);
        ptest_failed_checks++;
    }
    if (d)
    {
        printf("    library mode: a module that exports was compiled, it must be refused "
               "(no LIB group in our object); got:\n%s\n",
               d);
        ptest_failed_checks++;
    }
    free(a);
    free(b);
    free(c);
    free(d);
}

/* EXPORT with ALIAS and ALIAS on a routine predeclaration (PLANC-500 G, tests/oracle dcl
 * EXS04, exp QH01, QH02, QJ10; docs/measurements/cross-compiler-gaps-2026-12-17.md, row 17).
 * Read in G's objects: one ALIAS in the EXPORT is the name of the DDF / DEF and of the REF of
 * each call (EXS04 DDF ABCDEFG1; QH02 DEF XR1, REF XR1); a list "ALIAS 'XR1' OR 'YR1'" with
 * no ALIAS on the declaration leaves the plain name (QH01 DEF R1, REF R1); the ALIAS of a
 * predeclaration of a routine that is not exported puts no name in the object (QJ10: the
 * call is by offset). */
static void t_export_alias(void)
{
    static const char exs04[] = "MODULE exs04\n"
                                "EXPORT first ALIAS 'ABCDEFG1'\n"
                                "EXPORT second ALIAS 'ABCDEFG2'\n"
                                "INTEGER : first\n"
                                "INTEGER : second\n"
                                "ENDMODULE\n";
    static const char *const want_exs04[] = {"        .globl ABCDEFG1\n"
                                             "ABCDEFG1:\n"
                                             "d_FIRST:\n",
                                             "        .globl ABCDEFG2\n"
                                             "ABCDEFG2:\n"
                                             "d_SECOND:\n"};
    static const char qh02[] = "MODULE qh02\n"
                               "EXPORT r1 ALIAS 'XR1', r2 ALIAS 'XR2'\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "ROUTINE VOID,VOID : r1\n"
                               "OUTPUT(1,'I4',1)\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,VOID : r2\n"
                               "OUTPUT(1,'I4',2)\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "r1\n"
                               "r2\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char *const want_qh02[] = {"        .globl XR1\n"
                                            "XR1:\n"
                                            "p_R1:\n",
                                            "        .globl XR2\n"
                                            "XR2:\n"
                                            "p_R2:\n",
                                            "        call ndref_XR1,$0\n",
                                            "        call ndref_XR2,$0\n"};
    static const char qh01[] = "MODULE qh01\n"
                               "EXPORT r1 ALIAS 'XR1' OR 'YR1'\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "ROUTINE VOID,VOID : r1\n"
                               "OUTPUT(1,'I4',1)\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "r1\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char *const want_qh01[] = {"        .globl R1\n"
                                            "R1:\n"
                                            "p_R1:\n",
                                            "        call ndref_R1,$0\n"};
    static const char qj10[] = "MODULE qj10\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "ROUTINE VOID,VOID : r1? ALIAS 'XR1'\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "r1\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,VOID : r1\n"
                               "  OUTPUT(1,'I4',7)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    char *as;
    expect_program("export_alias EXS04", exs04, want_exs04, 2);
    expect_program("export_alias QH02", qh02, want_qh02, 4);
    expect_program("export_alias QH01", qh01, want_qh01, 2);
    as = compile("export_alias QH01", qh01, sizeof qh01 - 1, 1);
    if (as && (strstr(as, "XR1") || strstr(as, "YR1")))
    {
        printf("    export_alias: QH01 writes a name of its ALIAS list:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
    as = compile("export_alias QJ10", qj10, sizeof qj10 - 1, 1);
    if (as && (strstr(as, "XR1") || strstr(as, ".globl R1")))
    {
        printf("    export_alias: QJ10 writes a global name:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
}

/* $OPTION SQUEEZE (PLANC-500 G, tests/oracle pre OPT2, OPT6, OPT8, QG11;
 * docs/measurements/cross-compiler-gaps-2026-12-17.md, row 8): G's objects for OPT2 ("ON"),
 * OPT6 ("SQ ON") and OPT8 (the name alone) are byte for byte the object of OPT4, the same
 * program without the option. The option takes no code of its own on the ND-500: the text
 * with it is the text without it, before MODULE and inside it. */
static void t_squeeze(void)
{
    static const char plain[] = "MODULE cmd\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER ARRAY : a(1:3)\n"
                                "INTEGER : n\n"
                                "PROGRAM : main\n"
                                "  INISTACK stack\n"
                                "  4 =: n\n"
                                "  9 =: a(n)\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char *const lines[] = {"$OPTION SQUEEZE ON\n", "$OPTION SQ ON\n",
                                        "$OPTION SQUEEZE\n", "$OPTION SQUEEZE OFF\n"};
    char *a = compile("squeeze: without", plain, strlen(plain), 1);
    size_t i;
    for (i = 0; i < sizeof lines / sizeof lines[0]; i++)
    {
        char src[600];
        char *b;
        snprintf(src, sizeof src, "%s%s", lines[i], plain);
        b = compile("squeeze: with the option", src, strlen(src), 1);
        if (a && b && strcmp(a, b) != 0)
        {
            printf("    squeeze: the text with %s is not the text without it; without:\n%s\n"
                   "with:\n%s\n",
                   lines[i], a, b);
            ptest_failed_checks++;
        }
        free(b);
    }
    free(a);
}

/* $OPTION BOOLEAN2-ENUMERATION2 (PLANC-500 G, tests/oracle pre/OPT9, pre/LKN15, exp/QF27;
 * docs/measurements/cross-compiler-gaps-2026-12-17.md, row 9): a program with no BOOLEAN is
 * the program without the option ("B" is the name cut short); a BOOLEAN data-element of the
 * module is 2 bytes and SIZE gives 2. A BOOLEAN value, a BOOLEAN in a routine, an
 * enumeration and OFF after ON are not measured and refused. */
static void t_bool2(void)
{
    static const char plain[] = "MODULE cmd\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER : n\n"
                                "PROGRAM : main\n"
                                "  INISTACK stack\n"
                                "  4 =: n\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    static const char *const lines[] = {"$OPTION BOOLEAN2-ENUMERATION2 ON\n", "$OPTION B ON\n"};
    static const char qf27[] = "MODULE qf27\n"
                               "$OPTION BOOLEAN2-ENUMERATION2 ON\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "BOOLEAN : b\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "OUTPUT(1,'I8',SIZE b)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    /* each compiles without the option in front (checked below), so the refusal is the
     * option's */
    static const char *const refused[] = {
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nBOOLEAN : b\nPROGRAM : main\n"
        "INISTACK stack\nTRUE =: b\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : n\nPROGRAM : main\n"
        "INISTACK stack\nIF n = 1 THEN 2 =: n ENDIF\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nROUTINE VOID, VOID : r\n"
        "BOOLEAN : x\nENDROUTINE\nPROGRAM : main\nINISTACK stack\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nTYPE c = ENUMERATION (red, blue)\n"
        "PROGRAM : main\nINISTACK stack\nENDROUTINE\nENDMODULE\n",
        "$OPTION B OFF\nMODULE m\nINTEGER ARRAY : stack(0:300)\nPROGRAM : main\n"
        "INISTACK stack\nENDROUTINE\nENDMODULE\n"};
    char *a = compile("boolean2: without", plain, strlen(plain), 1);
    char *q;
    size_t i;
    for (i = 0; i < sizeof lines / sizeof lines[0]; i++)
    {
        char src[600];
        char *b;
        snprintf(src, sizeof src, "%s%s", lines[i], plain);
        b = compile("boolean2: with the option", src, strlen(src), 1);
        CHECK(a != NULL && b != NULL);
        if (a && b && strcmp(a, b) != 0)
        {
            printf("    boolean2: the text with %s is not the text without it\n", lines[i]);
            ptest_failed_checks++;
        }
        free(b);
    }
    free(a);
    q = compile("boolean2: QF27", qf27, strlen(qf27), 1);
    CHECK(q != NULL);
    if (q)
    {
        CHECK(strstr(q, "d_B:\n        .space 2\n") != NULL);
        CHECK(strstr(q, "w move $2,r.36\n") != NULL);
    }
    free(q);
    for (i = 0; i < sizeof refused / sizeof refused[0]; i++)
    {
        char src[600];
        char *r = compile("boolean2: the case without the option", refused[i],
                          strlen(refused[i]), 1);
        free(r);
        snprintf(src, sizeof src, "$OPTION B ON\n%s", refused[i]);
        r = compile("boolean2: refused", src, strlen(src), 0);
        if (r)
        {
            printf("    boolean2: case %u compiled, it should be refused\n", (unsigned)i);
            ptest_failed_checks++;
        }
        free(r);
    }
}

/* ADDR of a worked-out INTEGER value (PLANC-500 G, tests/oracle exp/QF09 line 7,
 * "ADDR (a + 1) =: p"; docs/measurements/cross-compiler-gaps-2026-12-17.md, row 30): the
 * value goes into the first free word of the frame (B.24B) and ADDR is that word's address:
 * W1 := a; W1 + 1B; W1 =: B.24B:S; W2 LADDR B.24B:S; W2 =: p. Any other value under ADDR,
 * and every other target, stays refused. */
static void t_addr_value(void)
{
    static const char qf09[] = "MODULE qf09\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER : a\n"
                               "INTEGER POINTER : p\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "ADDR (a + 1) =: p\n"
                               "OUTPUT(1,'I8',IND p)\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    static const char *const refused[] = {
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : a\nINTEGER POINTER : p\n"
        "PROGRAM : main\nINISTACK stack\nADDR (a * 2) =: p\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER2 : a\nINTEGER2 POINTER : p\n"
        "PROGRAM : main\nINISTACK stack\nADDR (a + 1) =: p\nENDROUTINE\nENDMODULE\n"};
    char *q = compile("addr value: QF09", qf09, strlen(qf09), 1);
    size_t i;
    CHECK(q != NULL);
    if (q && (!strstr(q, "        w1 := d_A\n"
                         "        w1 + $1\n"
                         "        w1 =: b.20\n"
                         "        w2 laddr b.20\n"
                         "        w2 =: d_P\n") ||
              !strstr(q, "        r := r2\n"
                         "        w1 := r.0\n")))
    {
        printf("    addr value: QF09 text is not G's:\n%s\n", q);
        ptest_failed_checks++;
    }
    free(q);
    for (i = 0; i < sizeof refused / sizeof refused[0]; i++)
    {
        char *r = compile("addr value: refused", refused[i], strlen(refused[i]), 0);
        if (r)
        {
            printf("    addr value: case %u compiled, it should be refused\n", (unsigned)i);
            ptest_failed_checks++;
        }
        free(r);
    }
}

/* A routine declared again with the same name (PLANC-500 G, tests/oracle exp/QH13: two
 * "ff", one with an INTEGER and one with an INTEGER2 parameter; docs/measurements/
 * cross-compiler-gaps-2026-12-17.md, row 32): G writes both routines, and the call after
 * the second goes to the second (its CALL reaches #PCLC 11B, the second ENTS). The two
 * labels must differ, or nd500-as finds one label defined twice. */
static void t_routine_again(void)
{
    static const char qh13[] = "MODULE qh13\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "INTEGER : n\n"
                               "INTEGER1 : b\n"
                               "ROUTINE VOID,INTEGER (INTEGER) : ff(x)\n"
                               "  1 RETURN\n"
                               "ENDROUTINE\n"
                               "ROUTINE VOID,INTEGER (INTEGER2) : ff(x)\n"
                               "  2 RETURN\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "3 =: b\n"
                               "ff(b) =: n\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    char *q = compile("routine again: QH13", qh13, strlen(qh13), 1);
    CHECK(q != NULL);
    if (q && (!strstr(q, "\np_FF:\n        ents $28:w\n        w1 := $1\n") ||
              !strstr(q, "\np_FF_2:\n        ents $28:w\n        w1 := $2\n") ||
              !strstr(q, "        call p_FF_2,$0\n")))
    {
        printf("    routine again: QH13 text is not G's:\n%s\n", q);
        ptest_failed_checks++;
    }
    free(q);
}

/* A link name that starts with a digit (PLANC-500 G, tests/oracle exp/QP01: "ROUTINE
 * VOID,VOID : mystco ALIAS '5STCO'", exported; G's object defines 5STCO, listing line 8
 * "(DEF,0 5STCO=#PCLC)"; docs/measurements/cross-compiler-gaps-2026-12-17.md, row 32).
 * nd500-as takes no name that starts with a digit, so the text writes "ndnum_5STCO" and
 * ndlink turns it back into 5STCO (aorder.c, aout_link_name). */
static void t_digit_link_name(void)
{
    static const char qp01[] = "MODULE qp01\n"
                               "EXPORT mystco\n"
                               "INTEGER ARRAY : stack(0:300)\n"
                               "ROUTINE VOID,VOID : mystco ALIAS '5STCO'\n"
                               "  OUTPUT(1,'I4',77)\n"
                               "ENDROUTINE\n"
                               "PROGRAM : main\n"
                               "INISTACK stack\n"
                               "mystco\n"
                               "ENDROUTINE\n"
                               "ENDMODULE\n";
    char *q = compile("digit link name: QP01", qp01, strlen(qp01), 1);
    CHECK(q != NULL);
    if (q && (!strstr(q, "        .globl ndnum_5STCO\nndnum_5STCO:\np_MYSTCO:\n") ||
              !strstr(q, "        .globl ndref_ndnum_5STCO\n") ||
              !strstr(q, "        call ndref_ndnum_5STCO,$0\n") || strstr(q, " 5STCO")))
    {
        printf("    digit link name: QP01 text is not what G's object needs:\n%s\n", q);
        ptest_failed_checks++;
    }
    free(q);
}

/* $OPTION ARRAY-INDEX-CHECK ON (PLANC-500 G, tests/oracle dcl K4P193, K4P197, K4P227,
 * K4P228, pre OPT1; docs/measurements/cross-compiler-gaps-2026-12-17.md, row 7): a constant
 * index inside its bounds gets no test; an index that is a data-element is tested against
 * both bounds (W TEST for a lowest index 0, else W COMP2), a bad index runs W1 LIND
 * W1,1B,0B; a constant outside its bounds is a jump to that instruction, written where its
 * test would stand. */
static void t_index_check(void)
{
    static const char src[] = "$OPTION ARRAY-INDEX-CHECK ON\n"
                              "MODULE m\n"
                              "INTEGER ARRAY : a(0:3)\n"
                              "INTEGER ARRAY : b(1:3)\n"
                              "INTEGER ARRAY ARRAY : c(0:2,0:3)\n"
                              "INTEGER : n\n"
                              "ROUTINE VOID, VOID : r1\n"
                              "a(2) =: n\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID, VOID : r2\n"
                              "a(n) =: n\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID, VOID : r3\n"
                              "9 =: b(n)\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID, VOID : r4\n"
                              "c(5,n) =: n\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID, VOID : r5\n"
                              "c(n,5) =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* K4P197 */
        "        w test d_N\n"
        "        if < go L0:b\n"
        "        w comp2 d_N,$3\n"
        "        if <= go L1:b\n"
        "L0:\n"
        "        w1 lind r1,$1,$0\n"
        "L1:\n",
        /* OPT1: a lowest index 1 */
        "        w comp2 d_N,$1\n"
        "        if < go L2:b\n"
        "        w comp2 d_N,$3\n"
        "        if <= go L3:b\n"
        "L2:\n"
        "        w1 lind r1,$1,$0\n"
        "L3:\n",
        /* K4P227: the constant outside its bounds first */
        "        go L4:b\n"
        "        w test d_N\n"
        "        if < go L4:b\n"
        "        w comp2 d_N,$3\n"
        "        if <= go L5:b\n"
        "L4:\n"
        "        w1 lind r1,$1,$0\n"
        "L5:\n",
        /* K4P228: the constant outside its bounds last */
        "        w test d_N\n"
        "        if < go L6:b\n"
        "        w comp2 d_N,$2\n"
        "        if > go L6:b\n"
        "L6:\n"
        "        w1 lind r1,$1,$0\n"};
    char *as = compile("index check", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    index check: these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
            break;
        }
    }
    /* K4P193: a constant inside its bounds gets no test; r1 holds no LIND */
    if (as && strstr(as, "lind") && strstr(as, "lind") < strstr(as, "d_N,$3"))
    {
        printf("    index check: a test was written for a constant index\n");
        ptest_failed_checks++;
    }
    free(as);
}

/* MONITOR_CALL with a value that is a call, and an ARRAY parameter beside it (card T7,
 * probe be/OE04, the real listing read in order). The number in the pair of W ADD2 B.10B
 * around the inner call is 24B + 4 * the number of the parameter, and an array - three words
 * of the block - counts as ONE parameter: 34B (28) behind one array, 40B (32) behind two
 * arrays, 30B (24) for a call in front of an array. The three words of an array in front of
 * the call are copied before the first ADD2, those of an array behind it after the second. */
static void t_monitor_call_array_call(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : dev\n"
                              "INTEGER ARRAY : ia(0:9)\n"
                              "BYTES : msg(0:9)\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : dbl(v)\n"
                              "  v * 3 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (INTEGER) : onearr(n)\n"
                              "  MONITOR_CALL(267B, ia, dbl(n))\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (INTEGER) : twoarr(n)\n"
                              "  MONITOR_CALL(267B, ia, msg, dbl(n))\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (INTEGER) : callarr(n)\n"
                              "  MONITOR_CALL(267B, dbl(n), ia)\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* OE04 line 17: W MOVE 267B,B.30B; BY BMOVE ..,B.34B,14B; W ADD2 B.10B,34B;
         * R := B.10B; W MOVE B.24B,R.24B; CALL dbl; IF K RET; W ADD2 B.10B,-34B;
         * W1 =: B.50B; CALL #MON_P,5B,B.30B,IND(B.34B),IND(B.40B),IND(B.44B),B.50B */
        "        w move $183,b.24\n"
        "        by bmove vd_0,b.28,$12\n"
        "        w add2 b.8,$28\n"
        "        r := b.8\n"
        "        w move b.20,r.20\n"
        "        call p_DBL,$0\n"
        "        if k ret\n"
        "        w add2 b.8,$-28\n"
        "        w1 =: b.40\n"
        "        call ndlib_MON_P,$5,b.24,ind(b.28),ind(b.32),ind(b.36),b.40\n",
        /* OE04 line 23: two arrays are six words and the call is still the 3rd
         * parameter: W ADD2 B.10B,40B; the value waits in B.64B */
        "        by bmove vd_1,b.28,$12\n"
        "        by bmove vd_2,b.40,$12\n"
        "        w add2 b.8,$32\n"
        "        r := b.8\n"
        "        w move b.20,r.20\n"
        "        call p_DBL,$0\n"
        "        if k ret\n"
        "        w add2 b.8,$-32\n"
        "        w1 =: b.52\n"
        "        call ndlib_MON_P,$8,b.24,ind(b.28),ind(b.32),ind(b.36),ind(b.40),ind(b.44),"
        "ind(b.48),b.52\n",
        /* OE04 line 29: the call first (30B), the array's words copied behind the
         * second ADD2, the value saved by the CALL of #MON_P into the word behind them */
        "        w add2 b.8,$24\n"
        "        r := b.8\n"
        "        w move b.20,r.20\n"
        "        call p_DBL,$0\n"
        "        if k ret\n"
        "        w add2 b.8,$-24\n"
        "        by bmove vd_3,b.28,$12\n"
        "        w1 =: b.40\n"
        "        call ndlib_MON_P,$5,b.24,b.40,ind(b.28),ind(b.32),ind(b.36)\n"};
    planc_source *source;
    planc_result *res;
    const ir_unit *unit;
    char *as = NULL;
    size_t i;

    source = planc_source_from_buffer("moncallarr", src, sizeof src - 1);
    res = planc_analyse(source, NULL);
    unit = planc_lower(res);
    CHECK(unit != NULL);
    if (unit)
    {
        as = nd500_emit(unit, NULL);
        if (as)
        {
            strip_n21_marks(as);
        }
    }
    CHECK(as != NULL);
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
    planc_free(res);
    planc_source_free(source);
}

/* FOR over an enumeration IN REVERSE ends a round with a compare WITHOUT sign, for every
 * limit (card R3; probes be/FR04 and be/PKU24 on PLANC-500 G). Down to the first value of
 * the type that loop never ends by itself (the manual, RM 7157, says it ends); ours copies
 * the real compiler (owner's rule of 2026-10-13, docs/be-nd500/byte-differences.md 28). */
static void t_for_enum_reverse_unsigned(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE color = ENUMERATION (red, green, blue, pink)\n"
                              "TYPE pr = RECORD PACKED\n"
                              "  BOOLEAN : pz\n"
                              "  color : pe\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : s\n"
                              "color : c, c2\n"
                              "pr : v\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  FOR c IN REVERSE c2:blue DO s + 1 =: s ENDFOR\n"
                              "  FOR c IN REVERSE red:blue DO\n"
                              "    s + 1 =: s\n"
                              "    WHILE s < 12\n"
                              "  ENDFOR\n"
                              "  FOR v.pe IN REVERSE red:blue DO\n"
                              "    s + 1 =: s\n"
                              "    WHILE s < 20\n"
                              "  ENDFOR\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {/* FR04 line 14: W DECR c; W COMP2 c,c2; IF >>= GO */
                                       "        w decr d_C\n"
                                       "        w comp2 d_C,d_C2\n"
                                       "        if >>= go ",
                                       /* FR04 line 16: W DECR c; W TEST c; IF >>= GO */
                                       "        w decr d_C\n"
                                       "        w test d_C\n"
                                       "        if >>= go ",
                                       /* PKU24 line 27: W1 PUTBF; W2 GETBF; W TEST W2; IF >>= GO */
                                       ("        w test r2\n"
                                       "        if >>= go ")};
    char *as;

    expect_program("FOR over an enumeration IN REVERSE", src, want, sizeof want / sizeof want[0]);
    /* and no compare with sign at the end of any of the three loops: the only "if >= go"
     * of the program are the two WHILE tests */
    as = compile("FOR over an enumeration IN REVERSE", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        int n = 0;
        const char *q = as;
        while ((q = strstr(q, "        if >= go ")) != NULL)
        {
            n++;
            q++;
        }
        CHECK_INT(n, 2);
    }
    free(as);
}

/* An operation IN PLACE does not forget "last stored with 0" and "last stored with 1"
 * (card R5; probes be/RM07 and be/RM07A to RM07C on PLANC-500 G): "0 =: d; ++ d; d =: e" is
 * W STZ d; W INCR d; W STZ e - e gets the content d had BEFORE the ++ (the manual's value is
 * the new content). A register that holds d IS forgotten: "a + 1 =: d; ++ d; d =: e" reads
 * d from memory. Ours copies the real compiler (owner's rule of 2026-10-13,
 * docs/be-nd500/byte-differences.md 30). */
static void t_in_place_keeps_zero_and_one(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : a, d1, d2, d3, d4, e, f\n"
                              "INTEGER2 : h1, h2\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "0 =: d1\n"
                              "++ d1\n"
                              "d1 =: e\n"
                              "1 =: d2\n"
                              "d2 * 3 =: d2\n"
                              "d2 =: f\n"
                              "0 =: h1\n"
                              "-- h1\n"
                              "h1 =: h2\n"
                              "a + 1 =: d3\n"
                              "++ d3\n"
                              "d3 =: e\n"
                              "0 =: d4\n"
                              "++ d4\n"
                              "a + d4 =: f\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* RM07 lines 9 to 11: W STZ d; W INCR d; W STZ e */
        "        w stz d_D1\n"
        "        w incr d_D1\n"
        "        w stz d_E\n",
        /* RM07A lines 38 to 40: W SET1 d7; W MUL2 d7,3B; W SET1 e */
        "        w set1 d_D2\n"
        "        w mul2 d_D2,$3\n"
        "        w set1 d_F\n",
        /* RM07C lines 38 to 40: H STZ h1; H INCR h1; H STZ h2 (here with --) */
        "        h stz d_H1\n"
        "        h decr d_H1\n"
        "        h stz d_H2\n",
        /* RM07B lines 14 to 16: W1 =: d1; W INCR d1; W MOVE d1,e - the register is forgotten */
        "        w incr d_D3\n"
        "        w move d_D3,d_E\n",
        /* RM07B lines 26 to 28: W STZ d4; W INCR d4; W2 := a; W2 + d4 - an operand is read
         * from memory */
        "        w stz d_D4\n"
        "        w incr d_D4\n"};
    char *as;

    expect_program("an operation in place keeps last-stored-with-0/1", src, want,
                   sizeof want / sizeof want[0]);
    as = compile("an operation in place keeps last-stored-with-0/1", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, " + d_D4\n") != NULL); /* W2 + d4, from memory */
    }
    free(as);
}

/* A store through a pointer forgets nothing, and the address of a data-element a register
 * holds is loaded with LADDR (card R6; probes be/PT01, PT03, PL01 to PL03 on PLANC-500 G).
 * "c + 1 =: a; 7 =: IND(p); a =: d" with p = ADDR a is W2 =: a; W3 := 7B; R := W1;
 * W3 =: R.0B; W2 =: d - d gets the content a had BEFORE the store through the pointer.
 * Ours copies the real compiler (owner's rule of 2026-10-13,
 * docs/be-nd500/byte-differences.md 31). */
static void t_pointer_store_forgets_nothing(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : a, b, c, d\n"
                              "INTEGER POINTER : p, pb\n"
                              "INTEGER POINTER POINTER : pp\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  ADDR a =: p\n"
                              "  3 =: c\n"
                              "  c + 1 =: a\n"
                              "  7 =: IND(p)\n"
                              "  a =: d\n"
                              "  0 =: b\n"
                              "  7 =: IND(p)\n"
                              "  b =: d\n"
                              "  c + 1 =: b\n"
                              "  ADDR b =: pb\n"
                              "  ADDR pb =: pp\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* PT01 lines 7 to 11 */
        "        w1 := $d_A\n"
        "        w1 =: d_P\n"
        "        w move $3,d_C\n"
        "        w2 := d_C\n"
        "        w2 + $1\n"
        "        w2 =: d_A\n"
        "        w3 := $7\n"
        "        r := r1\n"
        "        w3 =: r.0\n"
        "        w2 =: d_D\n",
        /* PT03 lines 38 to 40: "0 =: a; 7 =: IND(pa); a =: d" is W STZ a; ..; W STZ d */
        "        w stz d_B\n", "        w stz d_D\n",
        /* PL02 line 30: a register holds b, so its address is W LADDR b, not the number */
        " laddr d_B\n",
        /* PL02 line 38: a register holds pb */
        " laddr d_PB\n"};
    expect_program("a store through a pointer forgets nothing", src, want,
                   sizeof want / sizeof want[0]);
}

/* The words of the frame a handler took for its part results are free again for the code
 * behind it (card R7; probes be/FL04 and be/FL05 on PLANC-500 G): the handler's part
 * result and the part result of the statement that calls it are both W1 =: B.44B, so the
 * handler overwrites the statement's part result when it runs in the middle of it (the
 * real program prints 14 where 14 + 10 is 24). Ours copies the real compiler (owner's rule
 * of 2026-10-13, docs/be-nd500/byte-differences.md 32). */
static void t_handler_words_are_shared(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:400)\n"
                              "INTEGER : t\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : f(x)\n"
                              "  x + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : bad(x)\n"
                              "  IF x = 7 THEN\n"
                              "    1 ERRETURN\n"
                              "  ENDIF\n"
                              "  x + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : hclash(m)\n"
                              "  INTEGER : s\n"
                              "  ON ROUTINEERROR DO\n"
                              "    f(m) + f(m + 2) =: t\n"
                              "  ENDON\n"
                              "  f(m + 10) + bad(7) =: s\n"
                              "  s RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  hclash(3) =: t\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char *as = compile("the words of a handler", src, strlen(src), 1);
    const char *h;
    const char *mn;
    const char *q;
    int n36 = 0;

    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    h = strstr(as, "\np_HCLASH:\n");
    mn = strstr(as, "\np_MAIN:\n");
    CHECK(h != NULL && mn != NULL && h < mn);
    if (h && mn && h < mn)
    {
        /* FL04: ENTS 50B (40 bytes); W1 =: B.44B in the handler and in the statement */
        CHECK(strstr(h, "        ents $40:w\n") != NULL && strstr(h, "        ents $40:w\n") < mn);
        for (q = h; (q = strstr(q, "        w1 =: b.36\n")) != NULL && q < mn; q++)
        {
            n36++;
        }
        CHECK_INT(n36, 2);
        q = strstr(h, "b.40"); /* no word of its own for the second one */
        CHECK(q == NULL || q > mn);
    }
    free(as);
}

/* "++" and "--" on a plain data-element when the value is used (BUGS.md C19; probes
 * be/RM07D to RM07G on PLANC-500 G; regs.inc, val_incr_plain). A data-element of the module
 * goes through R (R := its address, or W RLADDR when a register holds it); one of a
 * routine is loaded from its word of the frame, or taken in the register that holds it. */
static void t_incr_value_plain(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : g1, g2, c, h\n"
                              "INTEGER2 : s1, s2\n"
                              "ROUTINE VOID,VOID : loc\n"
                              "  INTEGER : l, m\n"
                              "  c + 1 =: l\n"
                              "  ++ l =: m\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "-- g1 =: h\n"
                              "c + 1 =: g2\n"
                              "++ g2 =: h\n"
                              "++ s1 =: s2\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* RM07G line 15: W1 =: B.30B; W1 + 1B; W1 =: B.30B; W1 =: B.34B - no load */
        "        w1 =: b.20\n"
        "        w1 + $1\n"
        "        w1 =: b.20\n"
        "        w1 =: b.24\n",
        /* RM07E line 23: R := address; W1 := R.0B; W1 - 1B; W1 =: R.0B; W1 =: h */
        "        r := $d_G1\n"
        "        w1 := r.0\n"
        "        w1 - $1\n"
        "        w1 =: r.0\n"
        "        w1 =: d_H\n",
        /* RM07F line 20: W2 =: g2; W RLADDR g2; W2 := R.0B; W2 + 1B; W2 =: R.0B */
        "        w2 =: d_G2\n"
        "        w rladdr d_G2\n"
        "        w2 := r.0\n"
        "        w2 + $1\n"
        "        w2 =: r.0\n",
        /* RM07E line 34: R := address; H2 := R.0B; H2 + 1B; H2 =: R.0B; H2 =: s2 */
        "        r := $d_S1\n"};
    expect_program("++ on a plain data-element, the value used", src, want,
                   sizeof want / sizeof want[0]);
}

/* R is stored into a word of the frame when it holds a pointer that was itself read
 * through R - the second step of IND(IND(pp)) - and R is then loaded for the parameter
 * block in the same statement (BUGS.md C20; probes be/PL04 and be/PL05 on PLANC-500 G;
 * regs.inc, load_frees). Not behind one pointer, not when the value goes into a
 * data-element first, and not for a chain of record components (be/BE18 line 60). */
static void t_r_part_result_saved(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE node = RECORD\n"
                              "  INTEGER : val\n"
                              "  node POINTER : next\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : b, c\n"
                              "INTEGER POINTER : pb\n"
                              "INTEGER POINTER POINTER : ppa\n"
                              "node POINTER : np\n"
                              "ROUTINE VOID,VOID (INTEGER) : p(v)\n"
                              "  v =: c\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : two\n"
                              "  p(IND(IND(ppa)))\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : one\n"
                              "  p(IND(pb))\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : tostore\n"
                              "  IND(IND(ppa)) =: c\n"
                              "  p(c)\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : chain\n"
                              "  p(np.next.val)\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "two\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* PL04 line 19: R := ppa; R := R.0B; W1 := R.0B; R =: B.24B; R := B.10B */
        "        r := d_PPA\n"
        "        r := r.0\n"
        "        w1 := r.0\n"
        "        r =: b.20\n"
        "        r := b.8\n"};
    char *as = compile("R holds a part result", src, strlen(src), 1);
    const char *q;
    int n = 0;

    expect_program("R holds a part result", src, want, sizeof want / sizeof want[0]);
    CHECK(as != NULL);
    if (as)
    {
        /* exactly one store of R in the whole program: routine "two" */
        for (q = as; (q = strstr(q, "        r =: b.")) != NULL; q++)
        {
            n++;
        }
        CHECK_INT(n, 1);
    }
    free(as);
}

/* NEW and DISPOSE do not call the handler in force: behind CALL #NEW, #DEMAND and
 * #DISPOSE stands IF K RET, where a call of a routine of the program is followed by
 * IF -K GO; CALL handler (probe be/ND01 on PLANC-500 G; the tutorial program T1207 printed
 * its handler's text for ever when ours called the handler there). */
static void t_new_dispose_no_handler(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE node = RECORD\n"
                              "  INTEGER : num\n"
                              "  node POINTER : link\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : heap(0:99)\n"
                              "node POINTER : q, r\n"
                              "INTEGER : n\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : f(x)\n"
                              "  x + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : work\n"
                              "  ON ROUTINEERROR DO\n"
                              "    0 =: n\n"
                              "  ENDON\n"
                              "  NEW node IN heap =: q\n"
                              "  NEW node =: r\n"
                              "  f(3) =: n\n"
                              "  DISPOSE q\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  work\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        call ndlib_NEW,$0\n"
                                       "        if k ret\n",
                                       "        call ndlib_DEMAND,$0\n"
                                       "        if k ret\n",
                                       "        call p_F,$0\n"
                                       "        if -k go ",
                                       "        call ndlib_DISPOSE,$0\n"
                                       "        if k ret\n"};
    expect_program("NEW and DISPOSE under a handler", src, want, sizeof want / sizeof want[0]);
}

/* A text moved into a BYTES that is a component of a record, and OUTPUT of such a BYTES
 * (BUGS.md T6; probe be/TM02 on PLANC-500 G; regs.inc, comp_array). The descriptor is built
 * from "Wn LADDR place of index 0" - below the component when its lowest index is above 0. */
static void t_text_into_bytes_component(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE rec = RECORD\n"
                              "  INTEGER : num\n"
                              "  BYTES : one(1:6)\n"
                              "  BYTES : zero(0:5)\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:400)\n"
                              "rec : r1\n"
                              "rec ARRAY : ra(1:3)\n"
                              "ROUTINE VOID,VOID : modrec\n"
                              "  'abcdef' =: r1.one\n"
                              "  'ghijkl' =: r1.zero\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : arrrec\n"
                              "  'MNOPQR' =: ra(2).one\n"
                              "  OUTPUT(1,'A',ra(2).one)\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  modrec\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* TM02 line 20: R := address; W1 LADDR R.3B; W ADD3 W1,1B,B.30B; W MOVE 6B,B.24B;
         * IF < GO; W1 CLR; W2 CLR; BY SMOVE literal,B.24B */
        "        r := $d_R1\n"
        "        w1 laddr r.3\n"
        "        w add3 r1,$1,b.24\n"
        "        w move $6,b.20\n"
        "        if < go ",
        /* TM02 line 21, lowest index 0: R := address again; W1 LADDR R.12B; W1 =: B.30B */
        "        r := $d_R1\n"
        "        w1 laddr r.10\n"
        "        w1 =: b.24\n"
        "        w move $6,b.20\n",
        /* TM02 line 37, an element of an array of records: the constant index gets the
         * register behind the LADDR's: W2 := 40B; BY RLADDR ra(W2); W1 LADDR R.3B */
        "        w2 := $32\n"
        "        by rladdr d_RA-16(r2)\n"
        "        w1 laddr r.3\n",
        /* TM02 line 39, OUTPUT: the place first, the same register for the LADDR:
         * W1 := 40B; BY RLADDR ra(W1); W1 LADDR R.3B; R := B.10B; W1 =: R.44B */
        "        w1 := $32\n"
        "        by rladdr d_RA-16(r1)\n"
        "        w1 laddr r.3\n"
        "        r := b.8\n"
        "        w1 =: r.36\n"
        "        w set1 r.40\n"
        "        w move $6,r.44\n"};
    expect_program("a text into a BYTES component", src, want, sizeof want / sizeof want[0]);
}

/* A part of a BYTES of the module as the target and the source of a text move (BUGS.md T6;
 * probe be/TM03 on PLANC-500 G; regs.inc, text_side_build). The length is worked out by the
 * program, and the descriptor lies in twelve bytes beside eight that stay unused. */
static void t_text_into_part_of_bytes(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "BYTES : magic(1:20)\n"
                              "BYTES : word(1:5)\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              /* TM03 line 12, which takes the eight bytes at B.24B first:
                               * without it the twelve of line 13 would lie at B.24B (the
                               * twelve are taken before the eight, probe dcl/K4P401) */
                              "  '....................' =: magic\n"
                              "  'abracadabra' =: magic(5:15)\n"
                              "  magic(9:13) =: word\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* TM03 line 13: W1 := 5B; BY2 LADDR magic(W1); W2 =: B.40B; W3 := 17B; W3 + -4B;
         * W3 =: B.34B; IF < GO - the eight bytes at B.24B stay unused */
        "        w1 := $5\n"
        "        by2 laddr d_MAGIC-1(r1)\n"
        "        w2 =: b.32\n"
        "        w3 := $15\n"
        "        w3 + $-4\n"
        "        w3 =: b.28\n"
        "        if < go ",
        /* TM03 line 15: the part as the source in the same twelve bytes, the target's
         * descriptor behind them (B.50B), not in the eight bytes the source left unused */
        "        w3 =: b.28\n"
        "        w add3 $d_WORD-1,$1,b.44\n"
        "        w move $5,b.40\n"};
    expect_program("a text into a part of a BYTES", src, want, sizeof want / sizeof want[0]);
}

/* Start values with lists inside lists (BUGS.md T5; probe dcl/SV01, whose real object has
 * these bytes in its data area; src/planc/fe/lower.c, init_nested): an array of arrays in the
 * order of the first index, rows of BYTES from texts, a record with a text and a record
 * inside it, an array of records. */
static void t_start_values_nested(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE date = RECORD\n"
                              "  INTEGER2 : year\n"
                              "  INTEGER1 : month, dayno\n"
                              "ENDRECORD\n"
                              "TYPE book = RECORD\n"
                              "  BYTES : title(1:12)\n"
                              "  date : bought\n"
                              "  INTEGER : pages\n"
                              "ENDRECORD\n"
                              "TYPE pair = RECORD\n"
                              "  INTEGER : left, right\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))\n"
                              "BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')\n"
                              "book : b1 := ('PLANC manual', (1986, 5, 17), 310)\n"
                              "pair ARRAY : pt(1:2) := ((1, 2), (3, 4))\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        "d_K:\n"
        "        .byte 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3\n"
        "        .byte 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 6\n",
        "d_TOWN:\n"
        "        .byte 79, 115, 108, 111, 32, 32, 66, 101, 114, 103, 101, 110\n"
        "        .byte 84, 114, 111, 109, 115, 111\n",
        /* the text, the halfword 1986 (7, 194), the bytes 5 and 17, the word 310 */
        "d_B1:\n"
        "        .byte 80, 76, 65, 78, 67, 32, 109, 97, 110, 117, 97, 108\n"
        "        .byte 7, 194, 5, 17, 0, 0, 1, 54\n",
        "d_PT:\n"
        "        .byte 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3\n"
        "        .byte 0, 0, 0, 4\n"};
    expect_program("start values with lists inside lists", src, want, sizeof want / sizeof want[0]);
}

/* SUCC and PRED, FORCE of a word to an enumeration type, and FOR ... IN REVERSE over a list
 * (BUGS.md T2, T4, T3; probe be/SU01 on PLANC-500 G). SUCC stored into its own operand is
 * NOT an operation in place; FORCE writes no code of its own; the list keeps its order and
 * each range counts down. */
static void t_succ_force_reverse_list(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE colour = ENUMERATION (red, amber, green, blue)\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "colour : light, c\n"
                              "INTEGER : w, i, n\n"
                              "ROUTINE VOID,VOID : a\n"
                              "  SUCC light =: light\n"
                              "  PRED light =: c\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : b\n"
                              "  w FORCE colour =: c\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : d\n"
                              "  FOR i IN REVERSE 1:3, 7 DO n + i =: n ENDFOR\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  a\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* SU01 line 17: W1 := light; W1 + 1B; W1 =: light - no W INCR */
        "        w1 := d_LIGHT\n"
        "        w1 + $1\n"
        "        w1 =: d_LIGHT\n",
        /* SU01 line 21: PRED: - 1B, into another data-element (W1 holds light) */
        ("        w1 - $1\n"
        "        w1 =: d_C\n"),
        /* SU01 line 26: W MOVE w,c */
        "        w move d_W,d_C\n",
        /* SU01 line 30: the range from its highest value down */
        "        by wconv $3,d_I\n", "        w loopd d_I,$1,"};
    char *as;

    expect_program("SUCC, FORCE, a list in reverse", src, want, sizeof want / sizeof want[0]);
    as = compile("SUCC, FORCE, a list in reverse", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, "w incr d_LIGHT") == NULL);
    }
    free(as);
}

/* FORCE of a record of one INTEGER to INTEGER (probe tests/oracle exp/QG26 on PLANC-500 G):
 * "p FORCE INTEGER =: i" with p a record of the module is W MOVE p,i - the record's word as
 * it is. */
static void t_force_record_to_integer(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE pair = RECORD\n"
                              "  INTEGER : a\n"
                              "ENDRECORD\n"
                              "pair : p\n"
                              "INTEGER : i\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  p FORCE INTEGER =: i\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move d_P,d_I\n"};
    expect_program("FORCE of a record to INTEGER", src, want, sizeof want / sizeof want[0]);
}

/* A routine as the target of a store (probes tests/oracle dcl/QR24, exp/QE30 on PLANC-500 G;
 * RM ND-60.117.5 section 7.3): "a =: rtn" calls rtn with a as its in-value and drops the
 * out-value; in "i =: rtn =: j" the value stored into j is i, read again after the call
 * (W2 := i; W2 =: j), not the out-value of rtn. */
static void t_store_into_routine(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : i, j\n"
                              "ROUTINE INTEGER,INTEGER : rtn\n"
                              "  @ + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  4 =: i\n"
                              "  i =: rtn\n"
                              "  i =: rtn =: j\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move $4,d_I\n"
                                       "        w1 := d_I\n"
                                       "        call p_RTN,$0\n"
                                       "        if k ret\n"
                                       "        w1 := d_I\n"
                                       "        call p_RTN,$0\n"
                                       "        if k ret\n"
                                       "        w2 := d_I\n"
                                       "        w2 =: d_J\n"};
    expect_program("a store into a routine", src, want, sizeof want / sizeof want[0]);
}

/* ERRETURN in the main program and in a routine inside a routine (probes exp/QF20, QM15,
 * QO05 on PLANC-500 G): in the main program with INISTACK the old top of stack is put
 * back, then RETK (W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK); in a routine
 * inside a routine the value into W1, SETK and back through its own return address
 * (W1 := 5B; SETK; JUMPG B.24B). */
static void t_erreturn_main_and_nested(void)
{
    static const char src_main[] = "MODULE m\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "PROGRAM : main\n"
                                   "  INISTACK stack\n"
                                   "  5 ERRETURN\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    static const char src_nest[] = "MODULE m\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "ROUTINE VOID,VOID : r1\n"
                                   "  ROUTINE VOID,VOID : r2\n"
                                   "    5 ERRETURN\n"
                                   "  ENDROUTINE\n"
                                   "  r2\n"
                                   "ENDROUTINE\n"
                                   "PROGRAM : main\n"
                                   "  INISTACK stack\n"
                                   "  r1\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    static const char *const want_main[] = {"        w1 := $5\n"
                                            "        r := b.0\n"
                                            "        r := r.8\n"
                                            "        tos := r.0\n"
                                            "        retk\n"};
    static const char *const want_nest[] = {"        w1 := $5\n"
                                            "        setk\n"
                                            "        jumpg b.20\n"};
    expect_program("ERRETURN in the main program", src_main, want_main, 1);
    expect_program("ERRETURN in a routine inside a routine", src_nest, want_nest, 1);
}

/* ON ROUTINEERROR in a routine inside a routine (probe exp/QO05 on PLANC-500 G): after a
 * call there its handler is called (IF -K GO; CALL handler), not the way out through the
 * return word; a failed call in the handler goes out through that word (IF -K GO; JUMPG
 * B.30B); and the routine around it does not call that handler (IF K RET in its own
 * handler). */
static void t_on_in_nested_routine(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "ROUTINE VOID,VOID : outer\n"
                              "  ROUTINE VOID,VOID : inner\n"
                              "    5 ERRETURN\n"
                              "  ENDROUTINE\n"
                              "  ROUTINE VOID,VOID : caller\n"
                              "    ON ROUTINEERROR DO\n"
                              "      inner\n"
                              "    ENDON\n"
                              "    inner\n"
                              "  ENDROUTINE\n"
                              "  ON ROUTINEERROR DO\n"
                              "    inner\n"
                              "  ENDON\n"
                              "  caller\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  outer\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        call L1,$0\n"
                                       "        if -k go M0:b\n"
                                       "        jumpg b.24\n",
                                       "        call L1,$0\n"
                                       "        if -k go M1:b\n"
                                       "        call L5,$0\n",
                                       "        w1 =: b.12\n"
                                       "        call L1,$0\n"
                                       "        if k ret\n"};
    expect_program("ON in a routine inside a routine", src, want, sizeof want / sizeof want[0]);
}

/* ROUTINE DOMAIN and ROUTINE STANDARD REFERENCE (probes dcl/K4P128, exp/QG17, QG18 on
 * PLANC-500 G, gap list row 18): the routine is made as an ordinary routine with a stack of
 * its own (ENTM ...; R := B.0B; R := R.10B; TOS := R.0B; RET), and as a REFERENCE routine
 * (ENTS; W1 := IND(B.24B)); in both the call is NOT followed by IF K RET (K4P128: CALL r,0B;
 * QG17: CALL f,1B,B.24B; W1 =: n). STANDARD REFERENCE and REFERENCE STANDARD are the same. */
static void t_domain_and_standard_reference(void)
{
    static const char src_dom[] = "MODULE m\n"
                                  "INTEGER ARRAY : stack(0:300)\n"
                                  "INTEGER : n\n"
                                  "ROUTINE DOMAIN VOID,VOID : r\n"
                                  "  INISTACK stack\n"
                                  "  1 =: n\n"
                                  "ENDROUTINE\n"
                                  "PROGRAM : main\n"
                                  "  INISTACK stack\n"
                                  "  r\n"
                                  "ENDROUTINE\n"
                                  "ENDMODULE\n";
    static const char src_sr[] = "MODULE m\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "INTEGER : n\n"
                                 "ROUTINE STANDARD REFERENCE VOID,INTEGER (INTEGER) : f(x)\n"
                                 "  x + 1 RETURN\n"
                                 "ENDROUTINE\n"
                                 "PROGRAM : main\n"
                                 "  INISTACK stack\n"
                                 "  f(4) =: n\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char *const srcs[] = {src_dom, src_sr};
    /* DOMAIN: the old top of stack is read through ALT (K4P128: R := ALT(R.10B); TOS :=
     * ALT(R.0B); RET) */
    static const char *const must[] = {"        r := alt(r.8)\n        tos := alt(r.0)\n        ret\n",
                                       "        ents "};
    size_t i;
    for (i = 0; i < 2; i++)
    {
        char *as = compile(i ? "STANDARD REFERENCE" : "DOMAIN", srcs[i], strlen(srcs[i]), 1);
        if (as && (!strstr(as, must[i]) || !strstr(as, "        call ") || strstr(as, "if k ret")))
        {
            printf("    %s: want %s, a call and no IF K RET; got:\n%s\n", i ? "STANDARD REFERENCE" : "DOMAIN",
                   must[i], as);
            ptest_failed_checks++;
        }
        free(as);
    }
}

/* IMPORT (SYSTEM), IMPORT (COMMON) and IMPORT of a REAL (probes exp/QJ05, exp/QK17, dcl/EXS06
 * on PLANC-500 G, gap list row 24). An IMPORT (SYSTEM) or (COMMON) of a data-element that is
 * never used writes nothing into G's object: the object is the program without the IMPORT
 * (QJ05, QK17). One that is used is not measured and stays refused. An imported REAL is read
 * with F MOVE through its DRF, whatever the exporting module declared it as (EXS06: the
 * other module exports an INTEGER and G does not check it). */
static void t_import_system_common_real(void)
{
    static const char src_com[] = "MODULE m\n"
                                  "IMPORT (COMMON) INTEGER : cc\n"
                                  "INTEGER ARRAY : stack(0:300)\n"
                                  "PROGRAM : main\n"
                                  "INISTACK stack\n"
                                  "ENDROUTINE\n"
                                  "ENDMODULE\n";
    static const char src_sys[] = "MODULE m\n"
                                  "IMPORT (SYSTEM) INTEGER : ss\n"
                                  "INTEGER ARRAY : stack(0:300)\n"
                                  "PROGRAM : main\n"
                                  "INISTACK stack\n"
                                  "ENDROUTINE\n"
                                  "ENDMODULE\n";
    static const char src_used[] = "MODULE m\n"
                                   "IMPORT (COMMON) INTEGER : cc\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "INTEGER : h\n"
                                   "PROGRAM : main\n"
                                   "INISTACK stack\n"
                                   "cc =: h\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    static const char src_real[] = "MODULE m\n"
                                   "IMPORT (REAL : shared)\n"
                                   "INTEGER ARRAY : stack(0:300)\n"
                                   "REAL : h\n"
                                   "PROGRAM : main\n"
                                   "INISTACK stack\n"
                                   "shared =: h\n"
                                   "ENDROUTINE\n"
                                   "ENDMODULE\n";
    static const char *const want_real[] = {"        f move nddrf_SHARED,d_H\n"};
    char *as = compile("IMPORT (COMMON)", src_com, strlen(src_com), 1);
    if (as && strstr(as, "CC"))
    {
        printf("    IMPORT (COMMON) unused: nothing of cc may be written; got:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
    as = compile("IMPORT (SYSTEM)", src_sys, strlen(src_sys), 1);
    if (as && strstr(as, "SS"))
    {
        printf("    IMPORT (SYSTEM) unused: nothing of ss may be written; got:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
    as = compile("IMPORT (COMMON) used", src_used, strlen(src_used), 0);
    if (as)
    {
        printf("    IMPORT (COMMON) used: not measured, must be refused; got:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
    expect_program("IMPORT of a REAL", src_real, want_real, 1);
}

/* An INCASE range whose end is a data-element, "INCASE 1 : x" (probe dcl/K4P397 on PLANC-500
 * G, gap list row 27): G's member walk sets no member for it and gives no message, so the
 * table has one entry, value 0 to the end of the CASE, with the limit 0: BY COMP2 r,limit;
 * IF >> GO end; BY1 := r; JUMPG table(W1). The group is still compiled behind it and is never
 * reached. */
static void t_incase_range_unknown_end(void)
{
    static const char src[] = "MODULE k4p397\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER RANGE (0:7) : r\n"
                              "INTEGER : x, b\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "CASE r\n"
                              "INCASE 1 : x\n"
                              "1 =: b\n"
                              "ENDCASE\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        by comp2 d_R,", "        by1 := d_R\n",
                                       "        w set1 d_B\n", "   .byte 0\n"};
    char *as = compile("incase range unknown end", src, strlen(src), 1);
    size_t i;
    const char *t;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    incase range unknown end: missing %s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
            free(as);
            return;
        }
    }
    if (!as)
    {
        ptest_failed_checks++;
        return;
    }
    /* one entry in the table, the end of the CASE */
    t = strstr(as, "   .long L");
    if (!t || (strchr(t, ',') && strchr(t, ',') < strchr(t, '\n')))
    {
        printf("    incase range unknown end: the table is not one entry:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
}

/* An index on one row of an array of arrays, "t(2) (3)" (probe exp/QF10 on PLANC-500 G, gap
 * list row 26): the descriptor of the row is built in the frame as for "i IN m(1)" -
 * highest, lowest, the row index times the length of a row, Wn LADDR, Wn =: B.t - and the
 * element is read through its first word: W1 := 3B; W4 := IND(B.24B)(W1). The pointer
 * element behind it takes the next free word, B.40B. */
static void t_index_on_row(void)
{
    static const char src[] = "MODULE qf10\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY ARRAY : t(1:3,1:4)\n"
                              "INTEGER ARRAY : v(1:3)\n"
                              "INTEGER ARRAY POINTER : ap\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "23 =: t(2,3)\n"
                              "OUTPUT(1,'I8',t(2) (3))\n"
                              "8 =: v(2)\n"
                              "ADDR(v) =: ap\n"
                              "OUTPUT(1,'I8',IND (ap) (2))\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w move $4,b.28\n"
                                       "        w move $1,b.24\n"
                                       "        w3 := $8\n"
                                       "        w2 laddr d_T-20(r3)\n"
                                       "        w2 =: b.20\n"
                                       "        w1 := $3\n"
                                       "        w4 := ind(b.20)(r1)\n"
                                       "        w4 =: r.36\n",
                                       "        w move d_AP,b.32\n"
                                       "        w1 := $2\n"
                                       "        w4 := ind(b.32)(r1)\n"};
    expect_program("index on a row", src, want, sizeof want / sizeof want[0]);
}

/* A REAL as the index of an INTEGER ARRAY of the module, "ma(x) =: n" (probe dcl/K4P323 on
 * PLANC-500 G, gap list row 28): G takes it with no message, cuts it to a word with the
 * instruction of x CONVERT INTEGER and indexes with that word: F WCONV x,W1;
 * W MOVE ma(W1),n (docs/real-compiler-faults.md). */
static void t_real_index(void)
{
    static const char src[] = "MODULE k4p323\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : ma(1:3)\n"
                              "INTEGER : n\n"
                              "REAL : x\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ma(x) =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        f wconv d_X,r1\n"
                                       "        w move d_MA-4(r1),d_N\n"};
    expect_program("REAL index", src, want, sizeof want / sizeof want[0]);
}

/* Inline assembly words of one name with operands (probes pre/ASP139 and pre/ASP140 on
 * PLANC-500 G, gap list row 29): the opcode, then each operand, an INTEGER data-element as
 * C4 and its address, a number as one byte, CD or CF; the first operand of CALL, ENTF and
 * ENTFN has no operand byte and a number there is four bytes (docs/real-compiler-faults.md). */
static void t_inline_plain_words(void)
{
    static const char src[] = "MODULE asp\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n, m\n"
                              "ROUTINE VOID, VOID : never\n"
                              "$* RPHS n\n"
                              "$* RPHS 70000\n"
                              "$* CALL n,m\n"
                              "$* ENTF -3\n"
                              "$* ENTD\n"
                              "$* PUPACKR n,5\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        .byte 0xff,0xf5,0xc4\n"
                                       "        .long d_N\n"
                                       "        .byte 0xff,0xf5,0xcf,0x00,0x01,0x11,0x70\n"
                                       "        .byte 0xc3\n"
                                       "        .long d_N\n"
                                       "        .byte 0xc4\n"
                                       "        .long d_M\n"
                                       "        .byte 0xdd,0xff,0xff,0xff,0xfd\n"
                                       "        .byte 0x9c\n"
                                       "        .byte 0xfe,0x93,0xc4\n"
                                       "        .long d_N\n"
                                       "        .byte 0x05\n"};
    /* expect_program passes when the compile gives no text; this case must compile */
    char *as = compile("inline words of one name", src, sizeof src - 1, 1);
    if (!as)
    {
        printf("    inline words of one name: not compiled\n");
        ptest_failed_checks++;
        return;
    }
    free(as);
    expect_program("inline words of one name", src, want, sizeof want / sizeof want[0]);
}

/* INLINE with STANDARD in its heading, in either order (probes exp/QH05, exp/QH06 on
 * PLANC-500 G, gap list row 25). The QH05 and QH06 objects are equal byte for byte: the
 * body is expanded at the call, the constant stored as a value into a slot and read
 * through that slot as an address, the value kept in W1 with GO 2B behind it:
 * W MOVE 4B,B.24B; W1 := IND(B.24B); W1 + 1B; GO 2B; W1 =: n. The plain INLINE routine
 * (src_i) reads the slot as a value, with the same W1 and GO 2B at the end (be/IL06 to
 * IL15 on G: THE WORDS OF AN INLINE INVOCATION in lower.c). On the host it is refused. */
static void t_inline_standard(void)
{
    static const char src_is[] = "MODULE m\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "INTEGER : n\n"
                                 "ROUTINE INLINE STANDARD VOID,INTEGER (INTEGER) : f(x)\n"
                                 "  x + 1 RETURN\n"
                                 "ENDROUTINE\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "f(4) =: n\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char src_si[] = "MODULE m\n"
                                 "INTEGER ARRAY : stack(0:300)\n"
                                 "INTEGER : n\n"
                                 "ROUTINE STANDARD INLINE VOID,INTEGER (INTEGER) : f(x)\n"
                                 "  x + 1 RETURN\n"
                                 "ENDROUTINE\n"
                                 "PROGRAM : main\n"
                                 "INISTACK stack\n"
                                 "f(4) =: n\n"
                                 "ENDROUTINE\n"
                                 "ENDMODULE\n";
    static const char src_i[] = "MODULE m\n"
                                "INTEGER ARRAY : stack(0:300)\n"
                                "INTEGER : n\n"
                                "ROUTINE INLINE VOID,INTEGER (INTEGER) : f(x)\n"
                                "  x + 1 RETURN\n"
                                "ENDROUTINE\n"
                                "PROGRAM : main\n"
                                "INISTACK stack\n"
                                "f(4) =: n\n"
                                "ENDROUTINE\n"
                                "ENDMODULE\n";
    char *plain = compile("INLINE", src_i, strlen(src_i), 1);
    char *is = compile("INLINE STANDARD", src_is, strlen(src_is), 1);
    char *si = compile("STANDARD INLINE", src_si, strlen(src_si), 1);
    static const char want[] = "        w move $4,b.20\n"
                               "        w1 := ind(b.20)\n"
                               "        w1 + $1\n"
                               "        go M0:b\n"
                               "M0:\n"
                               "        w1 =: d_N\n";
    if (!is || !si || strcmp(is, si) != 0 || !strstr(is, want))
    {
        printf("    INLINE STANDARD and STANDARD INLINE must both give G's QH05 code:\n%s"
               "got:\n%s\n---\n%s\n",
               want, is ? is : "(refused)", si ? si : "(refused)");
        ptest_failed_checks++;
    }
    if (!plain || strstr(plain, "ind(") || !strstr(plain, "go M"))
    {
        printf("    plain INLINE: the slot read as a value, then GO 2B; got:\n%s\n",
               plain ? plain : "(none)");
        ptest_failed_checks++;
    }
    free(plain);
    free(is);
    free(si);
}

/* RETURN before the end of an INLINE body (BUGS.md B40; probes be/IL14, IL16 to IL20 on
 * PLANC-500 G). Every RETURN puts its value into W1 and jumps to the end of the inline code;
 * the RETURN that ends the body writes GO 2B, and the early ones jump to the instruction
 * behind that GO: IL14 line 14 "W1 := 11B; GO 6B; W1 + 1B; GO 2B; W1 =: B.34B". */
static void t_inline_early_return(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : w\n"
                              "ROUTINE INLINE VOID,INTEGER (INTEGER) : lim(a)\n"
                              "  INTEGER : t\n"
                              "  a * 2 =: t\n"
                              "  IF t > 9 THEN\n"
                              "    9 RETURN\n"
                              "  ENDIF\n"
                              "  t + 1 RETURN\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,INTEGER (INTEGER) : f(m)\n"
                              "  INTEGER : z\n"
                              "  lim(3) =: z\n"
                              "  z RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "f(4) =: w\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char go_early[] = "        w1 := $9\n        go L";
    char *as = compile("INLINE early RETURN", src, strlen(src), 1);
    const char *early = as ? strstr(as, go_early) : NULL;
    const char *last = as ? strstr(as, "        w1 + $1\n        go M") : NULL;
    char want_label[40];
    int n = -1;
    if (early)
    {
        (void)sscanf(early + strlen(go_early), "%d", &n);
    }
    snprintf(want_label, sizeof want_label, "\nL%d:\n        w1 =: b.", n);
    if (!early || !last || last < early || n < 0 || !strstr(last, want_label))
    {
        printf("    an early RETURN must be W1 := 9; GO to behind the last GO 2B; got:\n%s\n",
               as ? as : "(refused)");
        ptest_failed_checks++;
    }
    free(as);
}

/* Pointers (BUGS.md T12, T16; probes be/AD01 to AD03 on PLANC-500 G): the address of a
 * component of a record of the module is Wn LADDR R.offset; "++" on a pointer adds the size
 * of what it points at (W ADD2 ip,4B - ours wrote W INCR, one byte); FOR with a pointer
 * over an array gives it the address of the first element, keeps the address of the last
 * in a word of the frame and steps by the element size, with compares without sign (ours
 * gave it the index values). */
static void t_pointer_steps(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE point = RECORD\n"
                              "  INTEGER : px, py\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : ia(1:5)\n"
                              "point : corner\n"
                              "INTEGER POINTER : ip\n"
                              "ROUTINE VOID,VOID : a\n"
                              "  ADDR(corner.py) =: ip\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : b\n"
                              "  ++ ip\n"
                              "  -- ip\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : c\n"
                              "  FOR ip IN ia DO IND(ip) + 1 =: IND(ip) ENDFOR\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  a\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* AD01 line 21: R := address of corner; W1 LADDR R.4B; W1 =: ip */
        "        r := $d_CORNER\n"
        "        w1 laddr r.4\n"
        "        w1 =: d_IP\n",
        /* AD02 lines 30 and 32: W ADD2 ip,4B; W SUB2 ip,4B */
        "        w add2 d_IP,$4\n"
        "        w sub2 d_IP,$4\n",
        /* AD03 line 26: the first address into the pointer, the last into the frame */
        "        w1 := $1\n"
        "        w1 laddr d_IA-4(r1)\n"
        "        w1 =: d_IP\n"
        "        w2 := $5\n"
        "        w2 laddr d_IA-4(r2)\n"
        "        w2 =: b.20\n"
        "        w1 comp r2\n"
        "        if >> go ",
        /* the end of a round: W ADD2 ip,4B; W COMP2 ip,B.24B; IF <<= GO */
        "        w add2 d_IP,$4\n"
        "        w comp2 d_IP,b.20\n"
        "        if <<= go "};
    char *as;

    expect_program("pointer steps", src, want, sizeof want / sizeof want[0]);
    as = compile("pointer steps", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, "w incr d_IP") == NULL && strstr(as, "w decr d_IP") == NULL);
    }
    free(as);
}

/* A record store with an IMPORTED record on one side (BUGS.md T10; probe be/RI01 and the
 * tutorial program T1402 on PLANC-500 G): the same block move as for a record of the
 * module, with the outside name as the operand - BY BMOVE ORIGIN,W2.0B,10B. */
static void t_imported_record_store(void)
{
    static const char src[] = "TYPE point = RECORD\n"
                              "  INTEGER : px, py\n"
                              "ENDRECORD\n"
                              "MODULE m\n"
                              "IMPORT (point : origin)\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "point ARRAY : dots(1:3)\n"
                              "point : mine\n"
                              "INTEGER : i\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  origin =: dots(i)\n"
                              "  mine =: origin\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w1 := d_I\n"
                                       "        w1 * $8\n"
                                       "        by2 laddr d_DOTS-8(r1)\n"
                                       "        by bmove nddrf_ORIGIN,r2.0,$8\n",
                                       "        by bmove d_MINE,nddrf_ORIGIN,$8\n"};
    expect_program("a record store with an imported record", src, want,
                   sizeof want / sizeof want[0]);
}

/* A whole array of words or halfwords stored into another, and one value stored into such
 * an array (BUGS.md T7; probe be/WM01 on PLANC-500 G): the text move's code with the size
 * of an element - the length in elements, the lowest index added in bytes. */
static void t_whole_array_store(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER ARRAY : a(1:4), b(1:4)\n"
                              "INTEGER2 ARRAY : h(1:3), g(1:3)\n"
                              "ROUTINE VOID,VOID : x\n"
                              "  a =: b\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : y\n"
                              "  h =: g\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID : z\n"
                              "  7 =: a\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  x\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* WM01 line 24: W ADD3 address for index 0,4B,B.30B; W MOVE 4B,B.24B; the same
         * for b; IF < GO; W1 CLR; W2 CLR; W SMOVE B.24B,B.34B */
        "        w add3 $d_A-4,$4,b.24\n"
        "        w move $4,b.20\n"
        "        w add3 $d_B-4,$4,b.32\n"
        "        w move $4,b.28\n"
        "        if < go ",
        "        w smove b.20,b.28\n",
        /* WM01 line 28, INTEGER2: 2B for the lowest index, 3 elements, H SMOVE */
        "        w add3 $d_H-2,$2,b.24\n"
        "        w move $3,b.20\n",
        "        h smove b.20,b.28\n",
        /* WM01 line 30: W2 CLR; W3 := 7B; W3 SFILL B.24B (here the register is W1: nothing
         * is stamped in front of it) */
        "        w2 clr\n"
        "        w1 := $7\n"
        "        w1 sfill b.20\n"};
    expect_program("a whole array store", src, want, sizeof want / sizeof want[0]);
}

/* A routine named by operator characters (BUGS.md T11; probe be/OP01): its label is spelt
 * with "_xHH" for every character an assembler name cannot have - the label never leaves
 * the object. Until 2026-10-13 the text had "p_+++:" and the jump pass stopped. */
static void t_operator_named_routine(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n\n"
                              "ROUTINE INTEGER,INTEGER (INTEGER) : +++(k)\n"
                              "  @ * 10 + k RETURN\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  1 +++ 2 =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"p__x2B_x2B_x2B:\n", "        call p__x2B_x2B_x2B,$0\n"};
    char *as;

    expect_program("a routine named by an operator", src, want, sizeof want / sizeof want[0]);
    as = compile("a routine named by an operator", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, "+++") == NULL);
    }
    free(as);
}

/* A macro parameter in double quotes with blanks in front of the opening quote (BUGS.md
 * T13; probe pre/MAC31 and the tutorial program T1504 on PLANC-500 G): the quote still opens
 * the parameter, so a macro call inside it, with its own parentheses and comma, is one
 * parameter. Until 2026-10-13 ours refused it ("a double quote inside a parameter"). */
static void t_macro_quoted_parameter_after_blank(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : a, b\n"
                              "$MACRO sum (x, y)\n"
                              "((\"x\") + (\"y\")) $ENDMACRO\n"
                              "$MACRO twice (x)\n"
                              "((\"x\") * 2) $ENDMACRO\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  sum(a,   \"twice(a)\") =: b\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {/* a + (a * 2) */
                                       " * $2\n", "        w1 =: d_B\n"};
    expect_program("a quoted macro parameter after blanks", src, want,
                   sizeof want / sizeof want[0]);
}

/* Two BYTES compared as a whole, as a value (BUGS.md T8; probe be/TR01 and the tutorial
 * program T0809 on PLANC-500 G; regs.inc, val_textrel): a word of the frame is cleared, the
 * two descriptors are built, BY SCOPA compares, the opposite jump skips W SET1. */
static void t_bytes_relation(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "BYTES : p(1:5), q(1:5)\n"
                              "BOOLEAN : f\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  p = q =: f\n"
                              "  p < q =: f\n"
                              "  p >< 'pears' =: f\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w add3 $d_P-1,$1,",
                                       "        w1 clr\n"
                                       "        w2 clr\n"
                                       "        by scopa ",
                                       "        if >< go ", "        if >= go ",
                                       "        if = go "};
    expect_program("two BYTES compared", src, want, sizeof want / sizeof want[0]);
}

/* Two records compared with "=" in a condition (BUGS.md T8; probe be/RQ01 and the tutorial
 * program T0901 on PLANC-500 G): the byte loop of a set relation over the size of the record
 * - W STZ i; W2 := i; BY1 := p1(W2); BY3 := p2(W2); BY1 COMP BY3; IF >< GO; W LOOPI. */
static void t_record_relation(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE small = RECORD\n"
                              "  INTEGER2 : a\n"
                              "  INTEGER : b\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "small : s1, s2\n"
                              "INTEGER : n\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  IF s1 = s2 THEN 1 =: n ENDIF\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"by1 := d_S1(r2)\n", "by3 := d_S2(r2)\n",
                                       ("        by1 comp r3\n"
                                       "        if >< go "),
                                       "        w loopi "};
    expect_program("two records compared", src, want, sizeof want / sizeof want[0]);
}

/* INPUT, and the value of INPUT and OUTPUT (BUGS.md T1; probes be/IN01, be/IN02, be/SU02
 * and the tutorial programs T0405, T0407, T0811 on PLANC-500 G; regs.inc, val_output): the
 * block of OUTPUT, CALL #INI4 or #INBY, the number read moved from R.44B into the place
 * behind the call (an element after its index), and the value is W1. */
static void t_input_and_io_value(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n, got\n"
                              "BYTES : who(0:7)\n"
                              "INTEGER ARRAY : a(1:3)\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  INPUT(1,'I8',n) =: got\n"
                              "  INPUT(1,'A8',who)\n"
                              "  INPUT(1,'I',a(2))\n"
                              "  OUTPUT(1,'I',n) + got =: got\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        call ndlib_INI4,$0\n"
                                       "        if k ret\n"
                                       "        r := b.8\n"
                                       "        w move r.36,d_N\n"
                                       "        w1 =: d_GOT\n",
                                       "        by bmove vd_2,r.36,$12\n"
                                       "        call ndlib_INBY,$0\n",
                                       "        call ndlib_INI4,$0\n"
                                       "        if k ret\n"
                                       "        w2 := $2\n"
                                       "        r := b.8\n"
                                       "        w move r.36,d_A-4(r2)\n",
                                       "        call ndlib_UTI4,$0\n"
                                       "        if k ret\n"
                                       "        w1 + d_GOT\n"
                                       "        w1 =: d_GOT\n"};
    expect_program("INPUT and the value of INPUT and OUTPUT", src, want,
                   sizeof want / sizeof want[0]);
}

/* One row of an array of BYTES as a text (BUGS.md T15; probes be/BR01, be/BR02 and the
 * tutorial program T0810 on PLANC-500 G; regs.inc, row_desc_build): the descriptor in
 * twelve bytes of the frame - the index first, highest, lowest, BYn LADDR array(Wi) - moved
 * into OUTPUT's block, or, as the target of a text move, built before the source and then
 * turned into the eight bytes of the move. */
static void t_bytes_row(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "BYTES ARRAY : town(1:3,1:6)\n"
                              "BYTES : s(1:6)\n"
                              "INTEGER : i\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  OUTPUT(1,'A',town(i))\n"
                              "  s =: town(1)\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w1 := d_I\n"
                                       "        w1 * $6\n"
                                       "        w move $6,b.28\n"
                                       "        w move $1,b.24\n"
                                       "        by2 laddr d_TOWN-7(r1)\n"
                                       "        w2 =: b.20\n"
                                       "        by bmove b.20,r.36,$12\n",
                                       "        w3 := $6\n"
                                       "        by2 laddr d_TOWN-7(r3)\n"
                                       "        w2 =: b.20\n"
                                       "        w add3 $d_S-1,$1,b.36\n"
                                       "        w move $6,b.32\n"
                                       "        w sub3 b.28,b.24,b.40\n"
                                       "        w add3 b.24,b.20,b.44\n"
                                       "        w incr b.40\n"
                                       "        if < go "};
    expect_program("one row of an array of BYTES", src, want, sizeof want / sizeof want[0]);
}

/* FOR over the members of a set that is a data-element (BUGS.md T9; probes be/FS01, be/CV01
 * and the tutorial program T1306 on PLANC-500 G): the enumeration runs from its first value to
 * its last, each member is tested with BI TEST and the body, a local subroutine, is called
 * for those in the set; CONVERT of the enumeration to INTEGER is a load into a register. */
static void t_for_over_set(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE day = ENUMERATION (mon, tue, wed, thu, fri, sat, sun)\n"
                              "TYPE days = day SET\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "days : free\n"
                              "day : d\n"
                              "INTEGER : n\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  FOR d IN free DO\n"
                              "    d CONVERT INTEGER =: n\n"
                              "  ENDFOR\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {"        w stz d_D\n",
                                       "        w1 := d_D\n"
                                       "        bi test d_FREE(r1)\n"
                                       "        if = go ",
                                       "        w incr d_D\n"
                                       "        w comp2 d_D,$6\n"
                                       "        if <<= go ",
                                       "        w1 := d_D\n"
                                       "        w1 =: d_N\n"
                                       "        jumpg b.20\n"};
    expect_program("FOR over a set", src, want, sizeof want / sizeof want[0]);
}

/* No RET for the ENDROUTINE behind a CASE in which every group ends with RETURN - also
 * when the CASE has NO ELSE group (card R4; probe be/CS08 on PLANC-500 G: no RET at program
 * 110B, a value without a group runs on into the next routine). The manual's reading is
 * that the routine returns; ours copies the real compiler (owner's rule of 2026-10-13,
 * docs/be-nd500/byte-differences.md 29). A CASE with a group that does not return keeps
 * the RET (routine h of the probe). */
static void t_case_all_return_no_ret(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "INTEGER : n\n"
                              "ROUTINE VOID,VOID (INTEGER RANGE (0:5)) : f(x)\n"
                              "  CASE x\n"
                              "    INCASE 1\n"
                              "      1 =: n\n"
                              "      RETURN\n"
                              "    INCASE 2\n"
                              "      2 =: n\n"
                              "      RETURN\n"
                              "  ENDCASE\n"
                              "ENDROUTINE\n"
                              "ROUTINE VOID,VOID (INTEGER RANGE (0:5)) : g(x)\n"
                              "  CASE x\n"
                              "    INCASE 1\n"
                              "      7 =: n\n"
                              "    INCASE 3\n"
                              "      8 =: n\n"
                              "      RETURN\n"
                              "  ENDCASE\n"
                              "ENDROUTINE\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "f(1)\n"
                              "g(1)\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    char *as = compile("a CASE whose groups all return", src, strlen(src), 1);
    const char *f;
    const char *g;
    const char *mn;
    const char *q;
    int nf = 0;
    int ng = 0;

    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    f = strstr(as, "\np_F:\n");
    g = strstr(as, "\np_G:\n");
    mn = strstr(as, "\np_MAIN:\n");
    CHECK(f != NULL && g != NULL && mn != NULL && f < g && g < mn);
    if (f && g && mn && f < g && g < mn)
    {
        for (q = f; (q = strstr(q, "        ret\n")) != NULL && q < g; q++)
        {
            nf++;
        }
        for (q = g; (q = strstr(q, "        ret\n")) != NULL && q < mn; q++)
        {
            ng++;
        }
        CHECK_INT(nf, 2); /* the two RETURN statements, none for the ENDROUTINE */
        CHECK_INT(ng, 2); /* one RETURN and the RET of the ENDROUTINE */
    }
    free(as);
}

/* The value of a store into a component of some bits, and of "++" on one, when it is used
 * (card R2; probes be/PKU08 and be/PKU01, real listings read in order). PLANC-500 G hands
 * the UNCUT register on: nothing stands between the PUTBF and the store of the value for a
 * component without a sign (no Wn AND mask), and for one with a sign only the BY WCONV of
 * the taker (no W SHA pair behind a plain store; "++" keeps its two shifts). The manual's
 * value is the cut one (RM 6148, 6163); ours copies the real compiler (owner's rule of
 * 2026-10-13, docs/be-nd500/byte-differences.md 27). */
static void t_packed_value_uncut(void)
{
    static const char src[] = "MODULE m\n"
                              "TYPE pr = RECORD PACKED\n"
                              "  BOOLEAN : pz\n"
                              "  INTEGER RANGE (0:7) : py\n"
                              "  INTEGER RANGE (-8:7) : ps\n"
                              "ENDRECORD\n"
                              "INTEGER ARRAY : stack(0:400)\n"
                              "INTEGER : n, m\n"
                              "pr : v\n"
                              "PROGRAM : main\n"
                              "  INISTACK stack\n"
                              "  13 =: m\n"
                              "  m =: v.py =: n\n"
                              "  -3 =: m\n"
                              "  m =: v.ps =: n\n"
                              "  ++ v.py =: n\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* PKU08 62B to 103B: W1 := m; R := v; W1 PUTBF R.0B,34B,3B; W1 =: n */
        "        w1 putbf r.0,$28,$3\n"
        "        w1 =: d_N\n",
        /* PKU08 262B to 307B: W2 PUTBF R.0B,30B,4B; BY WCONV BY2,W3; W3 =: n */
        "        w2 putbf r.0,$24,$4\n"
        "        by wconv r2,r3\n"
        "        w3 =: d_N\n",
        /* PKU01 305B to 323B: W2 GETBF; W2 + 1B; W2 PUTBF; W2 =: n (here the register
         * given out is W1: nothing is stamped in front of it) */
        "        w1 getbf r.0,$28,$3\n"
        "        w1 + $1\n"
        "        w1 putbf r.0,$28,$3\n"
        "        w1 =: d_N\n"};
    char *as;

    expect_program("the uncut value of a packed store", src, want, sizeof want / sizeof want[0]);
    /* and no cut anywhere in the program: neither the mask nor the pair of shifts */
    as = compile("the uncut value of a packed store", src, strlen(src), 1);
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, " and $7") == NULL);
        CHECK(strstr(as, "w sha") == NULL);
    }
    free(as);
}

/* A single value stored into a whole BYTES data-element fills it (probes BE33, TS01,
 * TS03; regs.inc, val_fill): a value that is worked out goes into a byte of the frame of
 * its own, eight bytes are kept for a string descriptor, W2 CLR, BYn SFILL descriptor. */
static void t_fill_bytes(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "BYTES : buf(0:9)\n"
                              "BYTES : one := ' '\n"
                              "BYTES : two(0:1)\n"
                              "INTEGER : i\n"
                              "PROGRAM : main\n"
                              "BYTES : loc(0:0)\n"
                              "INISTACK stack\n"
                              "buf(i) =: one\n"
                              "72 =: two\n"
                              "buf(2) =: loc\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* BYTES of the module: the descriptor - length, address - is data */
        "        w2 := d_I\n"
        "        by1 := d_BUF(r2)\n"
        "        by1 =: b.21\n" /* a byte of its own, right behind loc */
        "        w2 clr\n"
        "        by1 sfill vd_0\n",
        "vd_0:   .long 1, d_ONE\n",
        /* a constant: its low byte, into both bytes; loaded behind W2 CLR */
        "        w2 clr\n"
        "        by1 := $72\n"
        "        by1 sfill vd_1\n",
        "vd_1:   .long 2, d_TWO\n",
        /* BYTES in the frame: the value into a byte of its own (behind the eight bytes
         * the first fill kept for a string descriptor, B.24 to B.31), then the
         * descriptor is built there and a jump goes past the fill (regs.inc, val_fill;
         * probe BE33 line 25) */
        "        w2 := $2\n"
        "        by1 := d_BUF(r2)\n"
        "        by1 =: b.32\n"
        "        w3 laddr b.20\n"
        "        w3 =: b.28\n"
        "        w move $1,b.24\n"
        "        if < go M0",
        "        w2 clr\n"
        "        by1 sfill b.24\n"
        "M0:\n"};
    char *as = compile("fill", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
    /* A value into a whole array that is not BYTES was refused here until 2026-10-13
     * ("not measured"). The listing has been read since (tests/oracle/be WM01 line 32,
     * "9 =: y" with an INTEGER ARRAY (0:2): W2 CLR; W3 := 11B; W3 SFILL descriptor in the
     * data) and the store is built (BUGS.md T7; regs.inc, val_fill_wide; the unit case
     * be_nd500.whole_array_store has the other shapes). */
    {
        static const char other[] =
            "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER ARRAY : ia(0:3)\n"
            "PROGRAM : main\nINISTACK stack\n5 =: ia\nENDROUTINE\nENDMODULE\n";
        char *as2 = compile("fill2", other, sizeof other - 1, 1);
        CHECK(as2 != NULL);
        if (as2)
        {
            CHECK(strstr(as2, "        w2 clr\n        w1 := $5\n        w1 sfill vd_") != NULL);
            CHECK(strstr(as2, ".long 4, d_IA\n") != NULL); /* 4 elements, the address */
        }
        free(as2);
    }
}

/* Arrays inside records and arrays of records (code-patterns 7.2, probe BE35). */
static void t_arrays_and_records(void)
{
    static const char src[] = "MODULE m\n"
                              "INTEGER ARRAY : stack(0:300)\n"
                              "TYPE rec = RECORD\n"
                              "  INTEGER : a\n"
                              "  INTEGER ARRAY : v(2:5)\n"
                              "ENDRECORD\n"
                              "rec : r1\n"
                              "rec POINTER : rp\n"
                              "INTEGER : x, i\n"
                              "rec ARRAY : ra(1:3)\n"
                              "PROGRAM : main\n"
                              "INISTACK stack\n"
                              "r1.v(i) =: x\n"
                              "rp.v(i) =: x\n"
                              "ra(i).a =: x\n"
                              "ADDR(ra(2)) =: rp\n"
                              "ENDROUTINE\n"
                              "ENDMODULE\n";
    static const char *const want[] = {
        /* an array inside a record of the module: v starts 4 bytes in, its lowest
         * index is 2, so index 0 would lie 4 bytes in FRONT of r1 - the address of that
         * place is taken through R into a word of the frame and the element is reached
         * through the word (probe RC01 line 48: R := address of r1;
         * W1 LADDR R.37777777774B; W1 =: B.24B; W2 := 6B; W MOVE IND(B.24B)(W2),x) */
        "        r := $d_R1\n"
        "        w1 laddr r.-4\n"
        "        w1 =: b.20\n"
        "        w2 := d_I\n"
        "        w move ind(b.20)(r2),d_X\n",
        /* the same behind a pointer: R := pointer; W2 holds i from the line before
         * (probe RC01 line 50) */
        "        r := d_RP\n"
        "        w3 laddr r.-4\n"
        "        w3 =: b.20\n"
        "        w move ind(b.20)(r2),d_X\n",
        /* a component of an element of an array of records: index * 20, the size of
         * the record, in the register that holds i; R := the address of the element
         * with BY RLADDR; then R.offset (probe GEN22 line 31: W4 * 40B;
         * BY RLADDR ra(W4); W MOVE R.0B,x). The lowest index is 1, so index 0 would lie
         * 20 bytes before ra */
        "        w2 * $20\n"
        "        by rladdr d_RA-20(r2)\n"
        "        w move r.0,d_X\n",
        /* the address of an element, constant index: the index times the size is
         * worked out when the program is compiled and loaded into the register of
         * the address (probe RC01 line 35: W1 := 100B; BY1 LADDR ra(W1); W1 =: rp) */
        "        w4 := $40\n"
        "        by4 laddr d_RA-20(r4)\n"
        "        w4 =: d_RP\n"};
    char *as = compile("arrrec", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
}

/* Whole probes through the real assembler. */
/* USING (S-062..S-065; probes USE01, USE06). Every item has a pointer of its own in the
 * frame, set once at the USING; a component is reached through it. The real compiler's
 * listing for the first lines below (oracle-out/USE01/USE01.LIST):
 *     W1 := <address of r1> / W1 =: B.24B / W MOVE 13B,IND(B.24B) / H MOVE 14B,W1.4B
 * Ours has the same places (b.20 is B.24B) and loads the pointer for each component
 * instead of remembering that W1 holds it. The second USING gets the next place, b.24
 * (the real one: B.30B). */
static void t_using(void)
{
    static const char src[] = "MODULE m\nINTEGER ARRAY : stack(0:300)\n"
                              "TYPE prec = RECORD\n  INTEGER : num\n  INTEGER2 : cnt\nENDRECORD\n"
                              "prec : r1\nprec POINTER : pp\n"
                              "PROGRAM : main\nINISTACK stack\n"
                              "USING r1\n11 =: num\n12 =: cnt\nENDUSING\n"
                              "USING pp\n31 =: num\nENDUSING\n"
                              "ENDROUTINE\nENDMODULE\n";
    char *as = compile("using", src, strlen(src), 1);
    static const char *const want[] = {
        /* the hidden pointer is in the register it was stored from: offset 0 is
         * IND(B.x), any other offset Wn.offset (probe USE02 line 17: W MOVE 5B,
         * IND(B.30B); W MOVE 7B,W2.4B) */
        "        w1 := $d_R1\n"
        "        w1 =: b.20\n"
        "        w move $11,ind(b.20)\n"
        "        h move $12,r1.4\n",
        /* a pointer that is a data-element OF THE MODULE is moved as it is. Real listing
         * of tests/oracle/exp/USE06 (tests/bytes/golden/USE06.LIST):
         *    17  USING gp      35B  W MOVE #DCLC+37777777770B,B.50B:S
         *    23  USING gp      54B  W MOVE #DCLC+37777777770B,B.54B:S
         * Only a record PARAMETER goes through a register (line 13, "USING r":
         * W2 := B.24B:S; W2 =: B.44B:S). Until round eleven this case pinned the
         * register form for the module pointer too, which the real bytes do not have. */
        "        w move d_PP,b.24\n"
        "        r := b.24\n"
        "        w move $31,r.0\n"};
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
    {
        if (!strstr(as, want[i]))
        {
            printf("    USING: these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    }
    free(as);
}

/* Each probe below goes through front end, lowering and emitter, and nd500-as must take
 * the text without a message. This proves the text ASSEMBLES, nothing more: that the
 * program prints the right thing is the end-to-end test, and that its bytes are the real
 * compiler's is the test bytes_nd500. A fault of the assembler that this list can hit:
 * nd500-as ends with a segmentation fault on NAME-4(r2) when NAME starts with a capital L
 * and is neither defined nor declared .globl in the file (BUGS.md C3); the emitter
 * declares every imported name with .globl for that reason. */
/* The F and D registers with the operators in a "$*" line (asm500.inc a5_float_form; probes
 * tests/oracle/pre ASP12 and ASP13, equal to the real PLANC-500 G object in tests/bytes): each
 * instruction is written as it stands, a data-element by its name, a register as rN. A number
 * as the operand and a register with "*" were not measured: no unit is made. */
static void t_inline_float_registers(void)
{
    static const char src[] = "MODULE m\nINTEGER ARRAY : stack(0:300)\nREAL : q, s\nREAL8 : u, v\n"
                              "PROGRAM : main\nINISTACK stack\n"
                              "$* F1 := q ; F1 + s ; F1 / q ; F1 =: s\n"
                              "$* D2 := u ; D2 * v ; D2 - u ; D2 =: v\n"
                              "$* F3 := F1 ; F3 + F1 ; D3 := D2 ; D3 + D2\n"
                              "$* F1 := -3 ; F1 * 40 ; D1 - -5\n"
                              "$* F1 * F2 ; F1 - F2 ; F1 / F2 ; F1 =: F3 ; D1 =: D2\n"
                              "ENDROUTINE\nENDMODULE\n";
    static const char *const want[] = {"        f1 := d_Q\n        f1 + d_S\n        f1 / d_Q\n"
                                       "        f1 =: d_S\n",
                                       "        d2 := d_U\n        d2 * d_V\n        d2 - d_U\n"
                                       "        d2 =: d_V\n",
                                       "        f3 := r1\n        f3 + r1\n        d3 := r2\n"
                                       "        d3 + r2\n",
                                       /* a number with := + - * / (probes ASP18, ASP19) */
                                       "        f1 := $-3\n        f1 * $40\n        d1 - $-5\n",
                                       /* a register of the same letter with * - / =: (ASP20) */
                                       "        f1 * r2\n        f1 - r2\n        f1 / r2\n"
                                       "        f1 =: r3\n        d1 =: r2\n"};
    static const char other[] = "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : i\nREAL : x\n"
                                "REAL8 : y\nPROGRAM : main\nINISTACK stack\n"
                                "$* F1 := i ; D1 =: x ; F1 + y ; D1 / i\n"
                                "ENDROUTINE\nENDMODULE\n";
    static const char *const want_other[] = {"        f1 := d_I\n        d1 =: d_X\n        f1 + d_Y\n"
                                             "        d1 / d_I\n"};
    static const char *const refused[] = {
        /* a whole INTEGER ARRAY after "F1 :=": not measured (probes ASP58, ASP59, ASP68
         * measured the single data-elements of every type) */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER ARRAY : q(0:1)\nPROGRAM : main\n"
        "INISTACK stack\n$* F1 := q\nENDROUTINE\nENDMODULE\n",
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nREAL : r\nPROGRAM : main\nINISTACK stack\n"
        "$* F1 := r\nENDROUTINE\nENDMODULE\n"};
    size_t i;
    expect_program("F and D registers", src, want, sizeof want / sizeof want[0]);
    /* a data-element of another type: its address, the bytes there taken as the register's
     * type (probes ASP58, ASP59) */
    expect_program("F and D registers, other types", other, want_other, 1);
    for (i = 0; i < sizeof refused / sizeof refused[0]; i++)
    {
        char *as = compile("F register form not measured", refused[i], strlen(refused[i]), 0);
        if (as)
        {
            printf("    case %u: compiled, a refusal by name was wanted\n", (unsigned)i);
            ptest_failed_checks++;
        }
        free(as);
    }
}

/* How often `what` stands in `text`. */
static unsigned occurrences(const char *text, const char *what)
{
    unsigned n = 0;
    const char *p = text;
    while ((p = strstr(p, what)) != NULL)
    {
        n++;
        p += strlen(what);
    }
    return n;
}

/*
 * ONE OBJECT PER MODULE (emit.h, ND500_OBJECT_SEPARATOR; BUGS.md B35).
 * EXS05: three modules, two of them export SHARED. PLANC-500 G writes one BEG .. END per
 * module; ND Linker B01 keeps the first SHARED. Ours: three texts, each with its own end
 * labels, SHARED defined once in each of the last two.
 * QR01: two PROGRAMs in one module. G writes two MSA groups; ours: planc_start for the first,
 * planc_start_2 for the second (aout_is_start_symbol in src/ndtools/ndlink/aorder.c).
 */
static void t_one_object_per_module(void)
{
    static const char exs05[] = "MODULE cmd\nIMPORT (INTEGER : shared)\n"
                                "INTEGER ARRAY : stack(0:300)\nPROGRAM : main\nINISTACK stack\n"
                                "OUTPUT(1,'I4',shared)\nENDROUTINE\nENDMODULE\n"
                                "MODULE lib\nEXPORT shared\nINTEGER : shared := 5\nENDMODULE\n"
                                "MODULE lib2\nEXPORT shared\nINTEGER : shared := 6\nENDMODULE\n";
    static const char qr01[] = "MODULE qr01\nINTEGER ARRAY : stack(0:300)\nPROGRAM : main\n"
                               "INISTACK stack\nENDROUTINE\nPROGRAM : main2\nINISTACK stack\n"
                               "ENDROUTINE\nENDMODULE\n";
    char *as = compile_raw("EXS05", exs05, strlen(exs05), 1); /* with the N21 marks */
    CHECK(as != NULL);
    if (as != NULL)
    {
        const char *first = strstr(as, ND500_OBJECT_SEPARATOR);
        const char *second = first != NULL ? strstr(first + 1, ND500_OBJECT_SEPARATOR) : NULL;
        CHECK(occurrences(as, ND500_OBJECT_SEPARATOR) == 2);
        CHECK(occurrences(as, "planc_text_end:") == 3);
        CHECK(occurrences(as, "planc_data_end:") == 3);
        CHECK(occurrences(as, "\nSHARED:") == 2);
        CHECK(occurrences(as, "planc_mod") == 0);
        if (first != NULL && second != NULL)
        {
            /* the first module defines no SHARED; each of the other two defines one */
            CHECK(strstr(as, "\nSHARED:") > first);
            CHECK(strstr(first, "\nSHARED:") < second);
            CHECK(strstr(second, "\nSHARED:") != NULL);
            /* the numbered marks count from 0 in every object (aorder.c checks so) */
            CHECK(strstr(first, "planc_sync0_d:") != NULL);
            CHECK(strstr(second, "planc_sync0_d:") != NULL);
        }
    }
    free(as);
    as = compile("QR01", qr01, strlen(qr01), 1);
    CHECK(as != NULL);
    if (as != NULL)
    {
        CHECK(occurrences(as, ND500_OBJECT_SEPARATOR) == 0);
        CHECK(occurrences(as, "\nplanc_start:") == 1);
        CHECK(occurrences(as, "\nplanc_start_2:") == 1);
        CHECK(strstr(as, "\nplanc_start:") < strstr(as, "\nplanc_start_2:"));
    }
    free(as);
}

static void t_probes_assemble(void)
{
    static const char *const probes[] = {
        "lex/LEX22", "lex/LEX34", "lex/LEX42", "exp/EXP01", "exp/EXP10", "gen/GEN04", "be/BE01",
        "be/BE03",   "be/BE05",   "be/BE07",   "be/BE09",   "be/BE10",   "be/BE11",   "be/BE12",
        "be/BE13",   "be/BE14",   "be/BE19",   "be/BE20",   "be/BE21",   "be/BE22",   "be/BE23",
        "be/BE24",   "be/BE26",   "be/BE27",   "be/BE28",   "be/BE33",   "be/BE35",   "gen/GEN22",
        "exp/USE01", "exp/USE02", "exp/USE06", "pre/MAC13", "pre/MAC16"};
    char path[1024];
    char obj[1024];
    char logpath[1024];
    size_t i;

    if (!have_program("nd500-as"))
    {
        printf("    NOT RUN: nd500-as is not on the PATH - the emitted text was not "
               "assembled\n");
        return;
    }
    for (i = 0; i < sizeof probes / sizeof probes[0]; i++)
    {
        char *text;
        char *as;
        size_t len;
        FILE *f;

        snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, probes[i]);
        text = test_read_file(path, &len);
        CHECK(text != NULL);
        if (!text)
        {
            continue;
        }
        as = compile(probes[i], text, len, 1);
        free(text);
        if (!as)
        {
            continue;
        }
        /* one text per module, each assembled on its own (emit.h, ND500_OBJECT_SEPARATOR) */
        {
            const char *from = as;
            for (;;)
            {
                const char *hit = strstr(from, ND500_OBJECT_SEPARATOR);
                size_t piece = hit != NULL ? (size_t)(hit - from) : strlen(from);
                snprintf(path, sizeof path, "%s/be_nd500_test.s", PLANC_TEST_WORK_DIR);
                f = fopen(path, "wb");
                CHECK(f != NULL);
                if (f)
                {
                    const char *const as_argv[] = {"nd500-as", "-o", obj, path, NULL};
                    fwrite(from, 1, piece, f);
                    fclose(f);
                    snprintf(obj, sizeof obj, "%s/be_nd500_test.o", PLANC_TEST_WORK_DIR);
                    snprintf(logpath, sizeof logpath, "%s/be_nd500_test.log", PLANC_TEST_WORK_DIR);
                    if (runcmd_to_log(as_argv, logpath, NULL) != 0)
                    {
                        char *log;
                        size_t loglen;
                        log = test_read_file(logpath, &loglen);
                        printf("    %s: nd500-as rejects our text:\n%s\n", probes[i],
                               log ? log : "");
                        free(log);
                        ptest_failed_checks++;
                    }
                }
                if (hit == NULL)
                {
                    break;
                }
                from = hit + strlen(ND500_OBJECT_SEPARATOR);
            }
        }
        free(as);
    }
}

/* The program of t_line_entries in test_be_nd100.c, line for line. */
static const char lines_g[] = "MODULE lines\n"                         /* 1 */
                              "INTEGER ARRAY : stack(0:300)\n"         /* 2 */
                              "INTEGER : n, total\n"                   /* 3 */
                              "\n"                                     /* 4 */
                              "ROUTINE INTEGER,INTEGER : twice\n"      /* 5 */
                              "  @ * 2 RETURN\n"                       /* 6 */
                              "ENDROUTINE\n"                           /* 7 */
                              "\n"                                     /* 8 */
                              "ROUTINE INTEGER,VOID : show\n"          /* 9 */
                              "  IF @ > 10 THEN\n"                     /* 10 */
                              "    OUTPUT(1,'A',' big')\n"             /* 11 */
                              "  ELSE\n"                               /* 12 */
                              "    OUTPUT(1,'A',' low')\n"             /* 13 */
                              "  ENDIF\n"                              /* 14 */
                              "  OUTPUT(1,'I6',@)\n"                   /* 15 */
                              "ENDROUTINE\n"                           /* 16 */
                              "\n"                                     /* 17 */
                              "PROGRAM : main\n"                       /* 18 */
                              "  INISTACK stack\n"                     /* 19 */
                              "  0 =: total\n"                         /* 20 */
                              "  FOR n IN 1:5 DO\n"                    /* 21 */
                              "    total + n twice =: total\n"         /* 22 */
                              "  ENDFOR\n"                             /* 23 */
                              "  total show\n"                         /* 24 */
                              "ENDROUTINE\n"                           /* 25 */
                              "ENDMODULE\n";                           /* 26 */

/* planc -g on the ND-500: `.stabd 0104,0,N` with N in octal, the form of nd500-cc -g -S
 * (docs/measurements/c-compilers-assembly-and-lines-2026-11-21.md section 3). The same lines
 * as on the ND-100 (t_line_entries there): INISTACK (19 = 023) in front of INIT, ELSE (014)
 * in front of the jump over the ELSE group, ENDIF (016) at its labels, ENDFOR (027). Without
 * -g the text is the -g text with the entry lines taken out, byte for byte. */
static void t_line_entries(void)
{
    planc_source *src = planc_source_from_buffer("LINES.PLNC", lines_g, strlen(lines_g));
    planc_result *res = planc_analyse(src, NULL);
    const ir_unit *unit = planc_lower(res);
    char *with = NULL;
    char *plain = NULL;
    char got[256];
    size_t used = 0;
    const char *p;
    const char mark[] = "\t.stabd\t0104,0,";

    CHECK(unit != NULL);
    if (unit)
    {
        with = nd500_emit_g(unit, NULL, 1);
        plain = nd500_emit_g(unit, NULL, 0);
    }
    CHECK(with != NULL && plain != NULL);
    if (with && plain)
    {
        char *w;
        got[0] = '\0';
        for (p = strstr(with, mark); p; p = strstr(p + 1, mark))
        {
            const char *d = p + sizeof mark - 1;
            while (*d >= '0' && *d <= '9' && used + 2 < sizeof got)
            {
                got[used++] = *d++;
            }
            got[used++] = ' ';
            got[used] = '\0';
        }
        CHECK_STR(got, "06 012 013 014 015 016 017 023 024 025 026 025 027 030 ");
        CHECK(strstr(with, "\t.stabd\t0104,0,023\n        init d_STACK,") != NULL);
        CHECK(strstr(with, "\t.stabd\t0104,0,014\n        go L0:b\n") != NULL);
        CHECK(strstr(plain, ".stabd") == NULL);
        /* take the entry lines out of the -g text: what is left is the text without -g */
        for (w = strstr(with, mark); w; w = strstr(w, mark))
        {
            char *eol = strchr(w, '\n');
            memmove(w, eol + 1, strlen(eol + 1) + 1);
        }
        CHECK_STR(with, plain);
    }
    free(with);
    free(plain);
    planc_free(res);
    planc_source_free(src);
}

const ptest_case be_nd500_cases[] = {
    {"be_nd500.line_entries", t_line_entries},
    {"be_nd500.program_frame", t_program_frame},
    {"be_nd500.data_area", t_data_area},
    {"be_nd500.store_and_add", t_store_and_add},
    {"be_nd500.store_chain", t_store_chain},
    {"be_nd500.change_swaps", t_change_swaps},
    {"be_nd500.right_side_needs_a_slot", t_right_side_needs_a_slot},
    {"be_nd500.if_else", t_if_else},
    {"be_nd500.do_while", t_do_while},
    {"be_nd500.output_integer", t_output_integer},
    {"be_nd500.output_text", t_output_text},
    {"be_nd500.refuses_what_it_cannot_compile", t_refuses_what_it_cannot_compile},
    {"be_nd500.routine_entry_and_exit", t_routine_entry_and_exit},
    {"be_nd500.call", t_call},
    {"be_nd500.write_parameters", t_write_parameters},
    {"be_nd500.routine_inside_routine", t_routine_inside_routine},
    {"be_nd500.integer_sizes", t_integer_sizes},
    {"be_nd500.booleans", t_booleans},
    {"be_nd500.for", t_for},
    {"be_nd500.for_limit_read_or_copied", t_for_limit_read_or_copied},
    {"be_nd500.arrays", t_arrays},
    {"be_nd500.operators", t_operators},
    {"be_nd500.handlers_and_text", t_handlers_and_text},
    {"be_nd500.modules", t_modules},
    {"be_nd500.link_names", t_link_names},
    {"be_nd500.pointers_lists_and_array_pointers", t_pointers_lists_and_array_pointers},
    {"be_nd500.sets", t_sets},
    {"be_nd500.pointer_stored_through_pointer", t_pointer_stored_through_pointer},
    {"be_nd500.declared_twice", t_declared_twice},
    {"be_nd500.limits", t_limits},
    {"be_nd500.limits_go_on", t_limits_go_on},
    {"be_nd500.long_name_is_a_limit", t_long_name_is_a_limit},
    {"be_nd500.part_of_bytes_parameter_is_a_limit", t_part_of_bytes_parameter_is_a_limit},
    {"be_nd500.sub_arrays_convert_and_standard", t_sub_arrays_convert_and_standard},
    {"be_nd500.local_subroutine_has_its_own_temporaries",
     t_local_subroutine_has_its_own_temporaries},
    {"be_nd500.records_as_parameters", t_records_as_parameters},
    {"be_nd500.routine_with_its_own_stack", t_routine_with_its_own_stack},
    {"be_nd500.monitor_call", t_monitor_call},
    {"be_nd500.monitor_call_value", t_monitor_call_value},
    {"be_nd500.index_check", t_index_check},
    {"be_nd500.in_pointer_range", t_in_pointer_range},
    {"be_nd500.nested_modules", t_nested_modules},
    {"be_nd500.library_mode", t_library_mode},
    {"be_nd500.squeeze", t_squeeze},
    {"be_nd500.boolean2", t_bool2},
    {"be_nd500.addr_value", t_addr_value},
    {"be_nd500.routine_again", t_routine_again},
    {"be_nd500.digit_link_name", t_digit_link_name},
    {"be_nd500.export_alias", t_export_alias},
    {"be_nd500.packed_mod4_size", t_packed_mod4_size},
    {"be_nd500.in_array", t_in_array},
    {"be_nd500.in_array_row", t_in_array_row},
    {"be_nd500.inistack_twice", t_inistack_twice},
    {"be_nd500.array_parts", t_array_parts},
    {"be_nd500.start_values_no_bounds", t_start_values_no_bounds},
    {"be_nd500.bit_standard_routine", t_bit_standard_routine},
    {"be_nd500.bit_size_of_integer", t_bit_size_of_integer},
    {"be_nd500.errcode_outside_handler", t_errcode_outside_handler},
    {"be_nd500.monitor_call_array_call", t_monitor_call_array_call},
    {"be_nd500.in_place_keeps_zero_and_one", t_in_place_keeps_zero_and_one},
    {"be_nd500.pointer_store_forgets_nothing", t_pointer_store_forgets_nothing},
    {"be_nd500.handler_words_are_shared", t_handler_words_are_shared},
    {"be_nd500.incr_value_plain", t_incr_value_plain},
    {"be_nd500.r_part_result_saved", t_r_part_result_saved},
    {"be_nd500.new_dispose_no_handler", t_new_dispose_no_handler},
    {"be_nd500.text_into_bytes_component", t_text_into_bytes_component},
    {"be_nd500.text_into_part_of_bytes", t_text_into_part_of_bytes},
    {"be_nd500.start_values_nested", t_start_values_nested},
    {"be_nd500.succ_force_reverse_list", t_succ_force_reverse_list},
    {"be_nd500.force_record_to_integer", t_force_record_to_integer},
    {"be_nd500.store_into_routine", t_store_into_routine},
    {"be_nd500.erreturn_main_and_nested", t_erreturn_main_and_nested},
    {"be_nd500.on_in_nested_routine", t_on_in_nested_routine},
    {"be_nd500.domain_and_standard_reference", t_domain_and_standard_reference},
    {"be_nd500.import_system_common_real", t_import_system_common_real},
    {"be_nd500.inline_standard", t_inline_standard},
    {"be_nd500.inline_early_return", t_inline_early_return},
    {"be_nd500.index_on_row", t_index_on_row},
    {"be_nd500.real_index", t_real_index},
    {"be_nd500.inline_plain_words", t_inline_plain_words},
    {"be_nd500.incase_range_unknown_end", t_incase_range_unknown_end},
    {"be_nd500.pointer_steps", t_pointer_steps},
    {"be_nd500.imported_record_store", t_imported_record_store},
    {"be_nd500.whole_array_store", t_whole_array_store},
    {"be_nd500.operator_named_routine", t_operator_named_routine},
    {"be_nd500.macro_quoted_parameter_after_blank", t_macro_quoted_parameter_after_blank},
    {"be_nd500.bytes_relation", t_bytes_relation},
    {"be_nd500.record_relation", t_record_relation},
    {"be_nd500.input_and_io_value", t_input_and_io_value},
    {"be_nd500.bytes_row", t_bytes_row},
    {"be_nd500.for_over_set", t_for_over_set},
    {"be_nd500.case_all_return_no_ret", t_case_all_return_no_ret},
    {"be_nd500.packed_value_uncut", t_packed_value_uncut},
    {"be_nd500.for_enum_reverse_unsigned", t_for_enum_reverse_unsigned},
    {"be_nd500.fill_bytes", t_fill_bytes},
    {"be_nd500.arrays_and_records", t_arrays_and_records},
    {"be_nd500.using", t_using},
    {"be_nd500.round_eight", t_round_eight},
    {"be_nd500.n21_marks", t_n21_marks},
    {"be_nd500.no_mask_for_narrow_values", t_no_mask_for_narrow_values},
    {"be_nd500.store_narrow_whole_register", t_store_narrow_whole_register},
    {"be_nd500.facts_for_the_host", t_facts_for_the_host},
    {"be_nd500.inline_float_registers", t_inline_float_registers},
    {"be_nd500.one_object_per_module", t_one_object_per_module},
    {"be_nd500.probes_assemble_with_nd500_as", t_probes_assemble},
    {NULL, NULL}};
