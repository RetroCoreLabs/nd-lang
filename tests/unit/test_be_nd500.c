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
 * (tests/oracle/ ... .out) is the end-to-end test, src/ndlink/tests/e2e_nd500.c.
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

/* ---- routines, sizes, Booleans, loops, arrays --------------------------------------- */

/* One module that holds a small case of every pattern checked below. */
static const char patterns[] =
    "MODULE m\n"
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
    if (as && !strstr(as, lines)) {
        printf("    these lines are missing:\n%s    got:\n%s\n", lines, as);
        ptest_failed_checks++;
    }
    free(as);
}

static void t_routine_entry_and_exit(void)  /* code-patterns 2.2, 2.3 */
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
                   "        w1 := b.20\n"
                   "        w1 * $2\n"
                   "        ret\n");
    /* a local after the parameters: INTEGER1 at B.34B, frame rounded up to 32 */
    expect_pattern("p_RW:\n"
                   "        ents $32:w\n"
                   "        w1 := $5\n"
                   "        w1 =: b.20\n"
                   "        w1 := $3\n"
                   "        by1 =: b.28\n"
                   "        ret\n");
    expect_pattern("        w1 := b.20\n"       /* p ERRETURN: W1 := value, RETK */
                   "        retk\n");
}

static void t_call(void)                    /* code-patterns 3.1 */
{
    expect_pattern("        r := b.8\n"
                   "        w move d_A,r.20\n"
                   "        w move $3,r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w1 := d_A\n"        /* the in-value goes in W1 */
                   "        call p_TWICE,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
    /* calls inside parameters are done first and kept in the frame; only then is the
     * parameter block of the outer call filled (code-patterns 4.3, line 18) */
    expect_pattern("        w1 := d_A\n"
                   "        call p_TWICE,$0\n"
                   "        if k ret\n"
                   "        w1 =: b.28\n"
                   "        r := b.8\n"
                   "        w move $1,r.20\n"
                   "        w move $2,r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w1 =: b.32\n"
                   "        r := b.8\n"
                   "        w move b.28,r.20\n"
                   "        w move b.32,r.24\n"
                   "        call p_SUB,$0\n"
                   "        if k ret\n"
                   "        w1 =: d_B\n");
}

static void t_write_parameters(void)        /* code-patterns 3.2 */
{
    /* WRITE: nothing stored before; READ WRITE: stored before; both copied back after
     * IF K RET with R loaded again */
    expect_pattern("        r := b.8\n"
                   "        w move d_B,r.24\n"
                   "        call p_RW,$0\n"
                   "        if k ret\n"
                   "        r := b.8\n"
                   "        w move r.20,d_A\n"
                   "        w move r.24,d_B\n");
}

static void t_routine_inside_routine(void)  /* code-patterns 2.4 */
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

static void t_integer_sizes(void)           /* code-patterns 4.4 */
{
    /* b1 + h1 =: c is BY HCONV, H +, H WCONV, store (line 18) */
    expect_pattern("        by hconv d_B1,r1\n"
                   "        h1 + d_H1\n"
                   "        h wconv r1,r1\n"
                   "        w1 =: d_C\n");
    /* a range from 0 up is loaded narrow and used as it is (probe GEN31, line 12) */
    expect_pattern("        by1 := d_U1\n"
                   "        w1 =: d_C\n");
    /* wide to narrow: the low part of the register is stored (line 14) */
    expect_pattern("        w1 := d_C\n"
                   "        by1 =: d_B1\n");
    /* ** is worked out in a word (probe BE05) */
    expect_pattern("        h wconv d_H1,r1\n"
                   "        w1 =: b.28\n"
                   "        w1 ixi b.28,$2\n");
}

static void t_booleans(void)                /* code-patterns 5 */
{
    expect_pattern("        w stz b.24\n"       /* a relation that is stored: line 10 */
                   "        w comp2 d_A,d_B\n"
                   "        if >= go M0\n"
                   "        w set1 b.24\n"
                   "M0:\n"
                   "        w1 := b.24\n"
                   "        w1 =: d_F\n");
    expect_pattern("        w comp2 d_A,d_B\n"  /* AND in IF jumps out on the first FALSE */
                   "        if >= go L3\n"
                   "        w comp2 d_B,d_C\n"
                   "        if >= go L3\n");
    expect_pattern("        w test d_F\n"       /* OR jumps into the group on the first TRUE */
                   "        if >< go M1\n"
                   "        w test d_F\n"
                   "        if >< go L5\n"
                   "M1:\n");
    /* values that are never negative are compared without sign (probe BE06) */
    expect_pattern("        by comp2 d_U1,d_U2\n"
                   "        if <<= go L7\n");
    expect_pattern("        w1 := d_F\n"        /* NOT on a BOOLEAN: BI1 INV (line 18) */
                   "        bi1 inv\n"
                   "        w1 =: d_F\n");
    expect_pattern("        w1 := d_A\n"        /* NOT on an integer: W1 INV */
                   "        w1 inv\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w move d_F,r.36\n"  /* OUTPUT of a BOOLEAN: #UTBO (section 8) */
                   "        call ndlib_UTBO,$0\n");
}

static void t_for(void)                     /* code-patterns 6.5 */
{
    expect_pattern("        w1 := $1\n"
                   "        w1 =: d_A\n"
                   "L10:\n"
                   "        w1 := d_B\n"
                   "        w1 + d_A\n"
                   "        w1 =: d_B\n"
                   "        w loopi d_A,$10,L10:h\n");
    /* REVERSE with a bound that is no constant: start at the upper bound, test before
     * the loop, W LOOPD */
    expect_pattern("        w1 := d_C\n"
                   "        w1 =: d_A\n"
                   "        w comp2 d_A,$1\n"
                   "        if < go L15\n"
                   "L14:\n"
                   "        w1 := d_B\n"
                   "        w1 + d_A\n"
                   "        w1 =: d_B\n"
                   "        w loopd d_A,$1,L14:h\n");
    /* a list: the body is a local subroutine, called for every value */
    expect_pattern("        w1 := $1\n"
                   "        w1 =: d_A\n"
                   "        call L18,$0\n"
                   "        w1 := $5\n"
                   "        w1 =: d_A\n"
                   "        call L18,$0\n"
                   "        go L19\n"
                   "L18:\n"
                   "        entd\n"
                   "        l =: b.20\n"
                   "        w1 := d_B\n"
                   "        w1 + d_A\n"
                   "        w1 =: d_B\n"
                   "        jumpg b.20\n"
                   "L19:\n");
}

static void t_arrays(void)                  /* code-patterns 7.1, 3.4 */
{
    /* ia(1:5): the operand holds the address for index 0, the index is in a register */
    expect_pattern("        w2 := d_A\n"
                   "        w1 := d_IA-4(r2)\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w1 := d_A\n"        /* the index is worked out before the value */
                   "        w1 + $1\n"
                   "        w1 =: b.28\n"
                   "        w1 := $7\n"
                   "        w2 := b.28\n"
                   "        w1 =: d_IA-4(r2)\n");
    /* an array as a parameter: its descriptor, 12 bytes (address for index 0, low, high) */
    expect_pattern("        r := b.8\n"
                   "        by bmove vd_0,r.20,$12\n"
                   "        call p_FIRST,$0\n");
    expect_pattern("vd_0:   .long d_IA-4, 1, 5\n");
    /* inside, the element is reached through the first word of the descriptor */
    expect_pattern("p_FIRST:\n"
                   "        ents $36:w\n"
                   "        w2 := $1\n"
                   "        w1 := ind(b.20)(r2)\n"
                   "        ret\n");
    expect_pattern("        w1 := $9\n"         /* a record component: record + offset */
                   "        w1 =: d_R1+4\n");
}

/* A local subroutine runs in the frame of the code that calls it, so the two must not use
 * the same temporaries (found with probe BE15: a routine inside a routine overwrote a
 * value its caller kept across the call). */
static void t_local_subroutine_has_its_own_temporaries(void)
{
    static const char src[] =
        "MODULE m\n"
        "INTEGER ARRAY : stack(0:300)\n"
        "INTEGER : a, b\n"
        "ROUTINE VOID,INTEGER (INTEGER) : outer(m)\n"
        "  ROUTINE VOID,INTEGER (INTEGER) : inner(k)\n"
        "    (k + 1) * (k + 2) RETURN\n"
        "  ENDROUTINE\n"
        "  (m + 1) * inner(m) RETURN\n"
        "ENDROUTINE\n"
        "PROGRAM : main\n"
        "INISTACK stack\n"
        "outer(a) =: b\n"
        "ENDROUTINE\n"
        "ENDMODULE\n";
    char *as = compile("subtemps", src, sizeof src - 1, 1);
    /* frame: m 20, value slot 24, inner: return address 28, k 32, value slot 36; the
     * temporaries start at 40. inner uses the one at 40, its caller the one at 44. */
    static const char inner[] =
        "        w1 := b.32\n"
        "        w1 + $1\n"
        "        w1 =: b.40\n"
        "        w1 := b.32\n"
        "        w1 + $2\n"
        "        w1 * b.40\n";
    static const char caller[] =
        "        w1 := b.20\n"
        "        w1 + $1\n"
        "        w1 =: b.44\n"
        "        w move b.20,b.32\n"
        "        call L1,$0\n"
        "        if k ret\n"
        "        w1 * b.44\n";
    if (as && (!strstr(as, inner) || !strstr(as, caller) || !strstr(as, "        ents $48:w\n"))) {
        printf("    the temporaries of a local subroutine and of its caller:\n%s\n", as);
        ptest_failed_checks++;
    }
    free(as);
}

/* EXPORT, IMPORT and two modules in one file (code-patterns 1.6): an exported name is a
 * global label with the name as written, an imported one is used under that name; the
 * second module's own names get a prefix of their own. */
static void t_modules(void)
{
    static const char src[] =
        "MODULE ma\n"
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
    static const char *const want[] = {
        "        .globl XG\n"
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
        "        call XR,$0\n"
        "        if k ret\n"
        "        w1 := XG\n"
        "        w1 =: d2_H\n"
    };
    char *as = compile("modules", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
        if (!strstr(as, want[i])) {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    free(as);
}

static void t_operators(void)               /* code-patterns 4.2 */
{
    expect_pattern("        w1 div4 d_A,$5,r3\n"
                   "        w1 =: d_B\n");
    expect_pattern("        w1 := d_A\n"
                   "        w4 := d_B\n"
                   "        w sha r1,r4\n"
                   "        w1 =: d_C\n");
    expect_pattern("        w incr d_A\n");
}

static void t_handlers_and_text(void)       /* code-patterns 6.6, 6.7, 1.4 */
{
    static const char src[] =
        "MODULE m\n"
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
        "        go L0\n"
        "L1:\n"
        "        entd\n"
        "        l =: b.20\n"
        "        w1 =: b.12\n"
        "        w1 := b.12\n"
        "        w1 =: d_B\n"
        "        clrk\n"
        "        jumpg b.20\n"
        "L0:\n",
        /* while it is in force: IF -K GO over; CALL handler in place of IF K RET (6.7) */
        "        call p_FAIL,$0\n"
        "        if -k go M0\n"
        "        call L1,$0\n"
        "M0:\n",
        /* ASSERT: a jump over CALL #FATA when the condition holds; nothing after (6.6) */
        "        w comp2 d_A,$1\n"
        "        if = go L2\n"
        "        call ndlib_FATA,$0\n"
        "L2:\n",
        /* text into BYTES: two string descriptors (length, address) and BY SMOVE (1.4) */
        "        w1 clr\n"
        "        w2 clr\n"
        "        by smove vd_0,vd_1\n",
        "vd_0:   .long 3, s_0\n"
        "vd_1:   .long 10, d_S\n"
    };
    char *as = compile("handlers", src, sizeof src - 1, 1);
    size_t i;
    for (i = 0; as && i < sizeof want / sizeof want[0]; i++)
        if (!strstr(as, want[i])) {
            printf("    these lines are missing:\n%s    got:\n%s\n", want[i], as);
            ptest_failed_checks++;
        }
    free(as);
}

/* Whole probes through the real assembler. */
static void t_probes_assemble(void)
{
    static const char *const probes[] = {
        "lex/LEX22", "lex/LEX34", "lex/LEX42", "exp/EXP01", "exp/EXP10", "gen/GEN04",
        "be/BE01", "be/BE03", "be/BE05", "be/BE07", "be/BE09", "be/BE10", "be/BE11", "be/BE12",
        "be/BE13", "be/BE14"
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
    { "be_nd500.routine_entry_and_exit", t_routine_entry_and_exit },
    { "be_nd500.call", t_call },
    { "be_nd500.write_parameters", t_write_parameters },
    { "be_nd500.routine_inside_routine", t_routine_inside_routine },
    { "be_nd500.integer_sizes", t_integer_sizes },
    { "be_nd500.booleans", t_booleans },
    { "be_nd500.for", t_for },
    { "be_nd500.arrays", t_arrays },
    { "be_nd500.operators", t_operators },
    { "be_nd500.handlers_and_text", t_handlers_and_text },
    { "be_nd500.modules", t_modules },
    { "be_nd500.local_subroutine_has_its_own_temporaries",
      t_local_subroutine_has_its_own_temporaries },
    { "be_nd500.probes_assemble_with_nd500_as", t_probes_assemble },
    { NULL, NULL }
};
