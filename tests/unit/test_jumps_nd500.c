/*
 * test_jumps_nd500.c - the pass that picks the size of every jump of the ND-500 back end
 * (src/planc/be-nd500/jumps.c).
 *
 * Each case builds the instructions PLANC-500 G wrote for one routine of the probes
 * tests/oracle/be/JMP01 to JMP05 and expects the jump form the real listing shows
 * (tests/bytes/golden/JMPnn.LIST). The statements between a jump and its label are the
 * ones the probes use, with the lengths the real listings give them:
 *     c =: b  (c 2..31)   W MOVE c,b     7 bytes
 *     ++ b                W INCR b       6 bytes
 *     40 =: b             W MOVE 50B,b   8 bytes
 * So the numbers in the cases below are the numbers of the probes.
 *
 * Whether the pass counts the LENGTH of every instruction as nd500-as writes it is not
 * tested here (this program has no assembler): tests/bytes/lengths_nd500.c does that on
 * every probe.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "jumps.h"
#include "ptest.h"

static char text[160000];
static size_t used;

static void put(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    used += (size_t)vsnprintf(text + used, sizeof text - used, fmt, ap);
    va_end(ap);
}

static void start(void)
{
    used = 0;
    put("        .data\nd_A:\n        .space 4\nd_B:\n        .space 4\n        .text\n");
}

/* statements of exactly n bytes of code, the way the probes make them */
static void body(int n)
{
    int eights;
    int sixes;
    int i;
    for (eights = 0; eights < 8; eights++)
    {
        for (sixes = 0; sixes < 8; sixes++)
        {
            int rest = n - 8 * eights - 6 * sixes;
            if (rest < 0 || rest % 7 != 0)
            {
                continue;
            }
            for (i = 0; i < rest / 7; i++)
            {
                put("        w move $%d,d_B\n", 2 + i % 30);
            }
            for (i = 0; i < sixes; i++)
            {
                put("        w incr d_B\n");
            }
            for (i = 0; i < eights; i++)
            {
                put("        w move $40,d_B\n");
            }
            return;
        }
    }
    CHECK(!"no body of that length");
}

/* Runs the pass over the text built so far. */
static char *sized(void)
{
    char why[400];
    char *out = nd500_size_jumps(text, used, NULL, why, sizeof why);
    if (!out)
    {
        printf("    the pass refused the text: %s\n", why);
        ptest_failed_checks++;
    }
    return out;
}

/* The size letter the pass wrote on the jump whose line starts with `jump` (the line up
 * to and with the label): 'b', 'h', or 0 when the line is not there. */
static char form_of(const char *out, const char *jump)
{
    const char *p = out ? strstr(out, jump) : NULL;
    size_t n = strlen(jump);
    if (!p || p[n] != ':' || p[n + 2] != '\n')
    {
        return 0;
    }
    return p[n + 1];
}

/* JMP01: IF a = 1 THEN <n bytes> ENDIF. Real: 123 and 124 bytes one-byte form (distances
 * 125, 126); 125 and 126 bytes two-byte form - though a distance of 127 fits a byte. */
static void t_forward_limit(void)
{
    static const struct
    {
        int n;
        char want;
    } c[] = {{123, 'b'}, {124, 'b'}, {125, 'h'}, {126, 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\n        w comp2 d_A,$1\n        if >< go L1\n");
        body(c[i].n);
        put("L1:\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "if >< go L1"), c[i].want);
        free(out);
    }
}

/* JMP02: t : ++ b; <n - 6 bytes>; IF a = 1 THEN GO t ENDIF. Real: the GO back is the
 * one-byte form for n = 117 and 118 (distances -126, -127) and the two-byte form for 119
 * and 120 - though -128 fits a byte. The jump over the GO is short in all four. */
static void t_backward_limit(void)
{
    static const struct
    {
        int n;
        char want;
    } c[] = {{117, 'b'}, {118, 'b'}, {119, 'h'}, {120, 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\nL0:\n        w incr d_B\n");
        body(c[i].n - 6);
        put("        w comp2 d_A,$1\n        if >< go L1\n        go L0\nL1:\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "go L0"), c[i].want);
        CHECK_INT(form_of(out, "if >< go L1"), 'b');
        free(out);
    }
}

/* JMP03: IF a = 1 THEN <x bytes> IF a = 2 THEN <14 bytes> ENDIF ENDIF, x picked so that
 * the outer distance, counted with BOTH jumps in the two-byte form, is n. Real: n = 127
 * one-byte form; n = 128 two-byte form, with a final distance of 127 because the inner
 * jump came out short AFTER the outer one was decided; n = 129 two-byte form. */
static void t_a_jump_inside_a_jump(void)
{
    static const struct
    {
        int n;
        char want;
    } c[] = {{127, 'b'}, {128, 'h'}, {129, 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\n        w comp2 d_A,$1\n        if >< go L1\n");
        body(c[i].n - 3 - 7 - 3 - 14);
        put("        w comp2 d_A,$2\n        if >< go L2\n");
        body(14);
        put("L2:\nL1:\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "if >< go L1"), c[i].want);
        CHECK_INT(form_of(out, "if >< go L2"), 'b');
        free(out);
    }
}

/* JMP03, the routines e124 and e125: IF a = 1 THEN 2 =: b ELSE <n bytes> ENDIF. The GO at
 * the end of the THEN part: real one-byte form over 124 bytes, two-byte form over 125. */
static void t_go_over_an_else_part(void)
{
    static const struct
    {
        int n;
        char want;
    } c[] = {{124, 'b'}, {125, 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\n        w comp2 d_A,$1\n        if >< go L1\n"
            "        w move $2,d_B\n        go L0\nL1:\n");
        body(c[i].n);
        put("L0:\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "go L0"), c[i].want);
        CHECK_INT(form_of(out, "if >< go L1"), 'b');
        free(out);
    }
}

/* JMP04: FOR a IN 1:2 DO <n bytes> ENDFOR and the same with REVERSE. Real: W LOOPI and
 * W LOOPD back over 126 and 127 bytes are the one-byte form, over 128 the two-byte form;
 * the distance counts from the first byte of the loop instruction. */
static void t_loops(void)
{
    static const struct
    {
        int n;
        char want;
    } c[] = {{126, 'b'}, {127, 'b'}, {128, 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\n        w set1 d_A\nL2:\n");
        body(c[i].n);
        put("        w loopi d_A,$2,L2\n        ret\n");
        put("        ents $20:w\n        w move $2,d_A\nL3:\n");
        body(c[i].n);
        put("        w loopd d_A,$1,L3:h\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "w loopi d_A,$2,L2"), c[i].want);
        CHECK_INT(form_of(out, "w loopd d_A,$1,L3"), c[i].want); /* the :h is replaced */
        free(out);
    }
}

/* JMP05, the routines w118 to w122: DO WHILE a < 0 <n bytes> ENDDO - a jump out forward
 * and a GO back; "a < 0" is W TEST a, 6 bytes. Real: n = 118 and 119 both one-byte (the
 * GO back -126 and -127); 121 the GO back two-byte (-129), the jump out still one-byte
 * (126); 122 both two-byte (128 and -131). */
static void t_do_while(void)
{
    static const struct
    {
        int n;
        char out;
        char back;
    } c[] = {{118, 'b', 'b'}, {119, 'b', 'b'}, {121, 'b', 'h'}, {122, 'h', 'h'}};
    size_t i;
    for (i = 0; i < sizeof c / sizeof c[0]; i++)
    {
        char *out;
        start();
        put("        ents $20:w\nL0:\n        w test d_A\n        if >= go L1\n");
        body(c[i].n);
        put("        go L0\nL1:\n        ret\n");
        out = sized();
        CHECK_INT(form_of(out, "if >= go L1"), c[i].out);
        CHECK_INT(form_of(out, "go L0"), c[i].back);
        free(out);
    }
}

/* A line of the text part whose length is not known is refused with the line in the
 * message - never sized by a guess. Lines of the data part are not looked at. */
static void t_refuses_what_it_cannot_size(void)
{
    char why[400];
    char *out;

    start();
    put("        w frobnicate d_A,$1\n        ret\n");
    why[0] = 0;
    out = nd500_size_jumps(text, used, NULL, why, sizeof why);
    CHECK(out == NULL);
    CHECK(strstr(why, "w frobnicate d_A,$1") != NULL);
    free(out);

    start();
    put("        go L9\n        ret\n"); /* a label that is nowhere */
    why[0] = 0;
    out = nd500_size_jumps(text, used, NULL, why, sizeof why);
    CHECK(out == NULL);
    CHECK(strstr(why, "go L9") != NULL);
    free(out);

    start();
    put("L0:\n        go L0\n        .data\nvd_0:   .long 3, s_0\n        frobnicate\n");
    out = sized();
    CHECK_INT(form_of(out, "go L0"), 'b');
    CHECK(out && strstr(out, "vd_0:   .long 3, s_0\n        frobnicate\n") != NULL);
    free(out);
}

typedef struct
{
    int64_t l1;
    int64_t l2;
} seen;

static void note(void *ctx, const char *name, size_t n, int64_t offset)
{
    seen *s = ctx;
    if (n == 2 && name[0] == 'L' && name[1] == '1')
    {
        s->l1 = offset;
    }
    if (n == 2 && name[0] == 'L' && name[1] == '2')
    {
        s->l2 = offset;
    }
}

/* The length function on a few lines whose bytes stand in
 * docs/be-nd500/code-patterns.md section 10: 1A 05 C4 aaaa (7), 0C C4 aaaa (6), 54 04
 * (2), 1A 45 47 (3), 19 04 C1 1E (4), B8 CF 00 00 00 14 (6), C3 aaaa 00 (6), C6 dd (2),
 * C1 dd dd (3), BF C4 aaaa 0A dd (8). */
static void t_lengths_of_known_lines(void)
{
    seen s = {-1, -1};
    int64_t size = -1;
    char why[400];

    start();
    put("L1:\n"
        "        w move $5,d_A\n"
        "        w1 := d_A\n"
        "        w1 + $4\n"
        "        w move b.20,b.28\n"
        "        by move $4,b.30\n"
        "        ents $20:w\n"
        "        call L1,$0\n"
        "        if >< go L1:b\n"
        "        go L1:h\n"
        "L2:\n"
        "        w loopi d_A,$10,L1:b\n");
    CHECK_INT(nd500_text_labels(text, used, note, &s, &size, why, sizeof why), 0);
    CHECK_INT(s.l1, 0);
    CHECK_INT(s.l2, 7 + 6 + 2 + 3 + 4 + 6 + 6 + 2 + 3);
    CHECK_INT(size, 7 + 6 + 2 + 3 + 4 + 6 + 6 + 2 + 3 + 8);
}

/* A jump back over more than 32768 bytes is written as its bytes (raw_jump): the low 16
 * bits of the distance, from the first byte of the instruction. 5000 lines of 7 bytes
 * (w move $5,d_B) lie between the label and the jump: distance -35000 = 0x7748 modulo
 * 65536. The loop forms are those of the probes MJ03 (data symbol), MJ07 (b.n) and MJ08
 * (loopd); the real objects of those are in tests/bytes. */
static void far_back(const char *jump, const char *want_bytes)
{
    char *out;
    int i;
    seen s = {-1, -1};
    int64_t size = -1;
    char why[400];

    start();
    put("L1:\n");
    for (i = 0; i < 5000; i++)
    {
        put("        w move $5,d_B\n");
    }
    put("        %s\n        ret\n", jump);
    out = sized();
    CHECK(out != NULL && strstr(out, want_bytes) != NULL);
    if (out)
    {
        /* the sized text still has the length it had: .byte and .long are counted */
        CHECK_INT(nd500_text_labels(out, strlen(out), note, &s, &size, why, sizeof why), 0);
        CHECK_INT(s.l1, 0);
    }
    free(out);
}

static void t_far_back_is_written_as_bytes(void)
{
    far_back("go L1", "        .byte 0xc1,0x77,0x48\n");
    far_back("w loopi d_A,$2,L1",
             "        .byte 0xe1,0xc4\n        .long d_A\n        .byte 0x02,0x77,0x48\n");
    far_back("w loopd d_A+4,$1,L1",
             "        .byte 0xfd,0x2a,0xc4\n        .long d_A+4\n        .byte 0x01,0x77,0x48\n");
    far_back("w loopi b.52,$2,L1", "        .byte 0xe1,0x4d,0x02,0x77,0x48\n");
    far_back("w loopi b.300,$-5,L1", "        .byte 0xe1,0xc2,0x01,0x2c,0x3b,0x77,0x48\n");
    far_back("by loopi b.41,$2,L1", "        .byte 0xfd,0x1e,0xc1,0x29,0x02,0x77,0x48\n");
}

/* A far jump of a form whose bytes are not known stops the compile by name. */
static void t_far_back_refuses_unknown_forms(void)
{
    char why[400];
    int i;
    start();
    put("L1:\n");
    for (i = 0; i < 5000; i++)
    {
        put("        w move $5,d_B\n");
    }
    put("        if >< go L1\n        ret\n");
    CHECK(nd500_size_jumps(text, used, NULL, why, sizeof why) == NULL);
    CHECK(strstr(why, "not compiled yet: a jump back over more than 32768 bytes") != NULL);
}

const ptest_case jumps_nd500_cases[] = {
    {"jumps_nd500.forward_limit", t_forward_limit},
    {"jumps_nd500.backward_limit", t_backward_limit},
    {"jumps_nd500.a_jump_inside_a_jump", t_a_jump_inside_a_jump},
    {"jumps_nd500.go_over_an_else_part", t_go_over_an_else_part},
    {"jumps_nd500.loops", t_loops},
    {"jumps_nd500.do_while", t_do_while},
    {"jumps_nd500.refuses_what_it_cannot_size", t_refuses_what_it_cannot_size},
    {"jumps_nd500.lengths_of_known_lines", t_lengths_of_known_lines},
    {"jumps_nd500.far_back_is_written_as_bytes", t_far_back_is_written_as_bytes},
    {"jumps_nd500.far_back_refuses_unknown_forms", t_far_back_refuses_unknown_forms},
    {NULL, NULL}};
