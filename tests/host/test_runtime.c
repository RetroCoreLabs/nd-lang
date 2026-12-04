/*
 * test_runtime.c - unit tests of the host runtime library libplanc.
 *
 * Every expected value is one the real machine gave: the arithmetic values are those the
 * probes HST01 to HST04 printed, the OUTPUT texts those of HSF01 and HSF02 (the .out
 * files beside the probes in tests/host/probes; docs/host/measurements.md).
 * Later additions follow the same rule: HST05 (the logical shift), and single values
 * from BE05, BE14, BE15, BE19, BE33 and TRAP1, each named beside its check.
 *
 * "The real machine" is nd500x running the real compiler's program. Some expected
 * values rest on the emulator alone - x MOD 0, the remainder of UDIV by 0, 0 ** 0, a
 * shift by the size in bits or more (docs/host/measurements.md 1, "emulator only").
 * They are tested here as what the gate needs, not as facts about an ND-500.
 *
 * NOT TESTED HERE: #REMV with a record that is not in the list and #APPD with one that
 * is (both end the program; probes BE41 and BE42 in the gate cover #REMV), #FATA
 * (BUGS.md H2), the byte 0 that the terminal does not write, and a device other than 1.
 */
#include "planc_rt.h"

#include <stdio.h>
#include <string.h>

static int failures;
static int checks;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("FAILED line %d: %s\n", __LINE__, #cond);                                       \
        }                                                                                          \
    } while (0)

/* What the runtime sent to the terminal. */
static char seen[4096];
static size_t nseen;

static void catch_byte(uint8_t byte)
{
    if (nseen + 1 < sizeof seen)
    {
        seen[nseen++] = (char)byte;
    }
    seen[nseen] = 0;
}

/* A value with a sign as the register that holds it. */
static uint32_t r(int32_t v)
{
    return (uint32_t)v;
}

static uint32_t area; /* a piece of the address space for the tests */

/* A frame for a caller at `area` whose next frame lies 256 bytes on. */
static uint32_t caller_frame(void)
{
    planc_st4(area + 8u, area + 256u);
    return area;
}

/* A text into the address space; gives its address. */
static uint32_t put_text(uint32_t at, const char *text)
{
    planc_load(at, (const uint8_t *)text, (uint32_t)strlen(text));
    return at;
}

/* OUTPUT(1, format, value) through the routine `which`; gives what was printed. */
static const char *output(void (*which)(uint32_t), const char *format, uint32_t value,
                          const char *text)
{
    uint32_t b = caller_frame();
    uint32_t rr = area + 256u;
    uint32_t f = put_text(area + 600u, format);
    nseen = 0;
    seen[0] = 0;
    /* The real #GETNO reads one byte PAST the format text and takes it if it is a digit
     * (docs/host/measurements.md 5, point 11). So the byte after the text is part of
     * the test's input: a zero here, and a width is what the format says. */
    planc_st1(f + (uint32_t)strlen(format), 0u); /* what follows the text: no digit */
    planc_st4(rr + 20u, 1u);
    planc_st4(rr + 24u, f);
    planc_st4(rr + 28u, 0u);
    planc_st4(rr + 32u, (uint32_t)strlen(format) - 1u);
    if (text)
    {
        planc_st4(rr + 36u, put_text(area + 700u, text));
        planc_st4(rr + 40u, 0u);
        planc_st4(rr + 44u, (uint32_t)strlen(text) - 1u);
    }
    else
    {
        planc_st4(rr + 36u, value);
    }
    which(b);
    planc_terminal_flush();
    return seen;
}

static int prints(void (*which)(uint32_t), const char *format, uint32_t value, const char *text,
                  const char *want)
{
    const char *got = output(which, format, value, text);
    if (strcmp(got, want) != 0)
    {
        printf("  format %s: got \"%s\", the real library prints \"%s\"\n", format, got, want);
    }
    return strcmp(got, want) == 0;
}

static void test_load_store(void)
{
    planc_st4(area, 0x11223344u);
    CHECK(planc_mem[area] == 0x11 && planc_mem[area + 3] == 0x44); /* high byte first */
    CHECK(planc_ld4(area) == 0x11223344u);
    CHECK(planc_ld2(area) == 0x1122u && planc_ld2(area + 2u) == 0x3344u);
    CHECK(planc_ld1(area + 1u) == 0x22u);
    planc_st2(area + 1u, 0xFFFFABCDu); /* a narrow store: the low bytes */
    CHECK(planc_ld4(area) == 0x11ABCD44u);
    planc_st1(area, 0x1FFu);
    CHECK(planc_ld1(area) == 0xFFu);
    CHECK(planc_s1(0xFFu) == -1 && planc_s1(0x17Fu) == 127 && planc_s1(0x80u) == -128);
    CHECK(planc_s2(0x8000u) == -32768 && planc_s2(0x7FFFu) == 32767);
    CHECK(planc_s4(0x80000000u) == INT32_MIN && planc_s4(0xFFFFFFFFu) == -1);
    planc_st4(area, 0u);
    planc_bit_put(area, 0u, 1); /* bit 0: the top bit of byte 0 */
    planc_bit_put(area, 9u, 1);
    CHECK(planc_ld4(area) == 0x80400000u);
    CHECK(planc_bit(area, 0u) == 1u && planc_bit(area, 1u) == 0u && planc_bit(area, 9u) == 1u);
    planc_bit_put(area, 0u, 0);
    CHECK(planc_ld4(area) == 0x00400000u);
}

static void test_format(void)
{
    char text[64];
    size_t n;
    n = planc_format(text, sizeof text, "%s %u %XH %oB 100%%", "call", 4294967295u, 0x8000ABCDu, 0177u);
    CHECK(strcmp(text, "call 4294967295 8000ABCDH 177B 100%") == 0 && n == strlen(text));
    n = planc_format(text, sizeof text, "%u %X %o", 0u, 0u, 0u);
    CHECK(strcmp(text, "0 0 0") == 0 && n == 5u);
    /* too small: cut short, always closed, the full length given back */
    n = planc_format(text, 5u, "monitor call %oB", 2u);
    CHECK(strcmp(text, "moni") == 0 && n == 15u);
}

static void test_divide(void)
{
    /* HST01, in the order the probe prints them */
    CHECK(planc_div(4, r(-10), 0u) == 0x80000000u);
    CHECK(planc_mod(4, r(-10), 0u) == 0u);
    CHECK(planc_mod(4, 10u, 0u) == 0u);
    CHECK(planc_div(4, 0u, 0u) == 0u);
    CHECK(planc_div(4, 10u, 0u) == 0x7FFFFFFFu); /* TRAP1 */
    CHECK(planc_div(4, 0x80000000u, r(-1)) == 0x80000000u);
    CHECK(planc_mod(4, 0x80000000u, r(-1)) == 0u);
    CHECK(planc_div(4, 0x80000000u, 0u) == 0x80000000u);
    CHECK(planc_abs(4, 0x80000000u) == 0x80000000u);
    CHECK(planc_div(2, r(-5), 0u) == 0x8000u); /* -32768, the rest of the register 0 */
    CHECK(planc_div(2, 5u, 0u) == 0x7FFFu);
    CHECK(planc_div(2, 0x8000u, 0xFFFFu) == 0x8000u);
    CHECK(planc_abs(2, 0x8000u) == 0x8000u);
    CHECK(planc_div(1, r(-5), 0u) == 0x80u);
    CHECK(planc_div(1, 5u, 0u) == 0x7Fu);
    CHECK(planc_div(1, 0x80u, 0xFFu) == 0x80u);
    CHECK(planc_mod(1, 0x80u, 0xFFu) == 0u);
    CHECK(planc_abs(1, 0x80u) == 0x80u && planc_abs(1, 0xFBu) == 5u);
    CHECK(planc_udiv(1, 200u, 0u) == 0xFFFFFFFFu); /* printed as -1 */
    CHECK(planc_umod(1, 200u, 0u) == 0u);
    CHECK(planc_udiv(1, 0u, 0u) == 0u && planc_umod(1, 0u, 0u) == 0u);
    CHECK(planc_udiv(2, 40000u, 7u) == 5714u && planc_umod(2, 40000u, 7u) == 2u);
    CHECK(planc_udiv(1, 200u, 2u) == 100u); /* BE15 */
    CHECK(planc_div(4, r(-7), 2u) == r(-3) && planc_mod(4, r(-7), 2u) == r(-1));
    CHECK(planc_div(4, 7u, r(-2)) == r(-3) && planc_mod(4, 7u, r(-2)) == 1u);
    CHECK(planc_div(1, 0xFBu, 2u) == 0xFEu); /* BE05: -5 / 2 = -2 in a byte */
}

static void test_shift(void)
{
    /* HST05: the logical shift, in a byte and in a halfword */
    CHECK(planc_shl(1, 200u, 1u) == 144u && planc_shl(1, 200u, 2u) == 32u);
    CHECK(planc_shl(1, 200u, 7u) == 0u && planc_shl(1, 200u, 8u) == 200u);
    CHECK(planc_shl(1, 200u, 9u) == 200u && planc_shl(1, 200u, 127u) == 200u);
    CHECK(planc_shl(1, 200u, 0xFFu) == 100u && planc_shl(1, 200u, 0xFEu) == 50u);
    CHECK(planc_shl(1, 200u, 0xF9u) == 1u && planc_shl(1, 200u, 0xF8u) == 200u);
    CHECK(planc_shl(1, 200u, 0x80u) == 200u);
    CHECK(planc_shl(2, 40000u, 1u) == 14464u && planc_shl(2, 40000u, 15u) == 0u);
    CHECK(planc_shl(2, 40000u, 16u) == 40000u && planc_shl(2, 40000u, 0xFFu) == 20000u);
    CHECK(planc_shl(2, 40000u, 0xF1u) == 1u && planc_shl(2, 40000u, 0xF0u) == 40000u);
    CHECK(planc_shl(2, 3u, 15u) == 32768u && planc_shl(1, 1u, 7u) == 128u);
    /* HST02: a word */
    CHECK(planc_sha(4, 1u, 31u) == 0x80000000u);
    CHECK(planc_sha(4, 1u, 32u) == 1u && planc_sha(4, 1u, 127u) == 1u);
    CHECK(planc_sha(4, 1u, 128u) == 1u && planc_sha(4, 1u, 129u) == 1u);
    CHECK(planc_sha(4, 1u, 255u) == 0u); /* the low byte is -1 */
    CHECK(planc_sha(4, 1u, 256u) == 1u && planc_sha(4, 1u, 257u) == 2u);
    CHECK(planc_sha(4, 0x80000000u, r(-1)) == r(-1073741824));
    CHECK(planc_sha(4, 0x80000000u, r(-31)) == r(-1));
    CHECK(planc_sha(4, 0x80000000u, r(-32)) == 0x80000000u);
    CHECK(planc_sha(4, 0x80000000u, r(-257)) == r(-1073741824));
    CHECK(planc_sha(4, 1073741829u, 1u) == r(-2147483638));
    CHECK(planc_sha(4, 1073741829u, r(-30)) == 1u && planc_sha(4, 1073741829u, r(-31)) == 0u);
    CHECK(planc_sha(4, r(-3), r(-1)) == r(-2) && planc_sha(4, r(-3), r(-2)) == r(-1));
    CHECK(planc_sha(4, r(-3), r(-40)) == r(-3));
    /* HST04: a byte and a halfword */
    CHECK(planc_sha(1, 3u, 5u) == 96u && planc_sha(1, 3u, 6u) == 0xC0u);
    CHECK(planc_sha(1, 3u, 7u) == 0x80u && planc_sha(1, 3u, 8u) == 3u);
    CHECK(planc_sha(1, 3u, r(-1)) == 1u && planc_sha(1, 3u, r(-7)) == 0u);
    CHECK(planc_sha(1, 3u, r(-8)) == 3u);
    CHECK(planc_sha(1, 0x80u, 1u) == 0u && planc_sha(1, 0x80u, r(-1)) == 0xC0u);
    CHECK(planc_sha(1, 0x80u, r(-7)) == 0xFFu && planc_sha(1, 0x80u, r(-8)) == 0x80u);
    CHECK(planc_sha(2, 3u, 14u) == 0xC000u && planc_sha(2, 3u, 15u) == 0x8000u);
    CHECK(planc_sha(2, 3u, 16u) == 3u && planc_sha(2, 3u, r(-15)) == 0u);
    CHECK(planc_sha(2, 0x8000u, r(-15)) == 0xFFFFu && planc_sha(2, 0x8000u, r(-16)) == 0x8000u);
}

static void test_power(void)
{
    /* HST03 */
    CHECK(planc_ixi(4, 2u, 0u) == 1u && planc_ixi(4, 2u, 10u) == 1024u);
    CHECK(planc_ixi(4, 2u, 31u) == 0x80000000u && planc_ixi(4, 2u, 32u) == 0u);
    CHECK(planc_ixi(4, 2u, r(-1)) == 0u);
    CHECK(planc_ixi(4, 1u, r(-2)) == 1u);
    CHECK(planc_ixi(4, r(-1), r(-1)) == r(-1) && planc_ixi(4, r(-1), r(-2)) == 1u);
    CHECK(planc_ixi(4, r(-1), 5u) == r(-1) && planc_ixi(4, r(-1), 6u) == 1u);
    CHECK(planc_ixi(4, 0u, 0u) == 1u && planc_ixi(4, 0u, 5u) == 0u &&
          planc_ixi(4, 0u, r(-1)) == 0u);
    CHECK(planc_ixi(4, 3u, 20u) == r(-808182895) && planc_ixi(4, 3u, 21u) == 1870418611u);
    CHECK(planc_ixi(4, 3u, 40u) == 689956897u);
    CHECK(planc_ixi(4, r(-3), 3u) == r(-27) && planc_ixi(4, r(-3), 41u) == r(-2069870691));
    CHECK(planc_ixi(4, 10u, 9u) == 1000000000u && planc_ixi(4, 10u, 10u) == 1410065408u);
    CHECK(planc_ixi(4, 10u, 11u) == 1215752192u);
    CHECK(planc_ixi(4, 0x80000000u, 1u) == 0x80000000u && planc_ixi(4, 0x80000000u, 2u) == 0u);
    CHECK(planc_ixi(4, 999u, 2u) == 998001u && planc_ixi(4, 999u, 4u) == r(-426416671));
    CHECK(planc_ixi(4, 7u, 20u) == r(-1199696159));
}

static void test_output(void)
{
    /* HSF01: integers */
    CHECK(prints(planc_uti4, "I8", 123456789u, NULL, " *******"));
    CHECK(planc_w1 == r(-8) && planc_k == 0); /* a negative count, no error exit */
    CHECK(prints(planc_uti4, "I9", 123456789u, NULL, "123456789"));
    CHECK(planc_w1 == 9u);
    CHECK(prints(planc_uti4, "I10", 123456789u, NULL, " 123456789"));
    CHECK(prints(planc_uti4, "I1", r(-15), NULL, "15"));
    CHECK(prints(planc_uti4, "I2", r(-15), NULL, " *"));
    CHECK(prints(planc_uti4, "I3", r(-15), NULL, "-15"));
    CHECK(prints(planc_uti4, "I4", r(-15), NULL, " -15"));
    CHECK(prints(planc_uti4, "I", r(-15), NULL, "-15"));
    CHECK(prints(planc_uti4, "i5", r(-15), NULL, "  -15"));
    CHECK(prints(planc_uti4, "I1", 5u, NULL, "5"));
    CHECK(prints(planc_uti4, "I0", 5u, NULL, "5"));
    CHECK(prints(planc_uti4, "I3", 0u, NULL, "  0"));
    CHECK(prints(planc_uti4, "O4", 0u, NULL, "   0"));
    CHECK(prints(planc_uti4, "Z4", 0u, NULL, "0000"));
    CHECK(prints(planc_uti4, "O4", 8u, NULL, "  10"));
    CHECK(prints(planc_uti4, "O", 8u, NULL, "10"));
    CHECK(prints(planc_uti4, "O1", 8u, NULL, "10"));
    CHECK(prints(planc_uti4, "Z5", 8u, NULL, "00010"));
    CHECK(prints(planc_uti4, "Z1", 8u, NULL, "0"));
    CHECK(prints(planc_uti4, "o4", 8u, NULL, "  10"));
    CHECK(prints(planc_uti4, "z4", 8u, NULL, "8"));
    CHECK(prints(planc_uti4, "O3", 4095u, NULL, " **"));
    CHECK(prints(planc_uti4, "Z3", 4095u, NULL, "777"));
    CHECK(prints(planc_uti4, "O8", r(-1), NULL, " *******"));
    CHECK(prints(planc_uti4, "O11", r(-1), NULL, "37777777777"));
    CHECK(prints(planc_uti4, "O12", r(-1), NULL, " 37777777777"));
    CHECK(prints(planc_uti4, "Z12", r(-1), NULL, "037777777777"));
    CHECK(prints(planc_uti4, "H8", 255u, NULL, "255"));
    CHECK(prints(planc_uti4, "X4", 255u, NULL, "255"));
    CHECK(prints(planc_uti4, "I8", 0x80000000u, NULL, "-2147483648"));
    CHECK(prints(planc_uti4, "I14", 0x80000000u, NULL, "-2147483648"));
    CHECK(prints(planc_uti4, "O12", 0x80000000u, NULL, "-2147483648"));
    CHECK(prints(planc_uti4, "I12", 0x7FFFFFFFu, NULL, "  2147483647")); /* TRAP1 */
    /* HSF01: BOOLEAN */
    CHECK(prints(planc_utbo, "L5", 1u, NULL, "     T"));
    CHECK(prints(planc_utbo, "L1", 0u, NULL, " F"));
    CHECK(prints(planc_utbo, "L", 0u, NULL, "F"));
    CHECK(prints(planc_utbo, "B8", 1u, NULL, "T"));
    CHECK(prints(planc_utbo, "X", 1u, NULL, "T"));
    /* HSF02: text. A line end made from '$' is the bytes 15B 12B; the terminal layer
     * writes the pair as one line feed. */
    CHECK(prints(planc_utby, "A5", 0u, "abc", "  abc"));
    CHECK(prints(planc_utby, "AL5", 0u, "abc", "abc  "));
    CHECK(prints(planc_utby, "A3", 0u, "abcdef", "abc"));
    CHECK(prints(planc_utby, "AL3", 0u, "abcdef", "abc **"));
    CHECK(prints(planc_utby, "A", 0u, "abc", "abc"));
    CHECK(prints(planc_utby, "AL", 0u, "abc", "abc"));
    CHECK(prints(planc_utby, "a5", 0u, "abc", "  abc"));
    CHECK(prints(planc_utby, "al5", 0u, "abc", "abc  "));
    CHECK(prints(planc_utby, "X5", 0u, "abc", "abc"));
    CHECK(prints(planc_utby, "A6", 0u, "a$b", "   a\nb"));
    CHECK(planc_w1 == 7u); /* the line end counts two */
    CHECK(prints(planc_utby, "AL6", 0u, "a$b", "a\nb   "));
    CHECK(prints(planc_utby, "A", 0u, "p$$q", "p$q"));
    CHECK(prints(planc_utby, "A6", 0u, "p$$q", "  p$q"));
    CHECK(prints(planc_utby, "A2", 0u, "p$$q", "p$"));
    CHECK(prints(planc_utby, "A3", 0u, "p$$q", "p$"));
    CHECK(prints(planc_utby, "A3", 0u, "a$b$c", "a\nb"));
    CHECK(prints(planc_utby, "A0", 0u, "abc", ""));
    CHECK(prints(planc_utby, "A12", 0u, "abc", "         abc"));
    CHECK(prints(planc_utby, "A4", 0u, "abc$", "abc\n"));
    CHECK(prints(planc_utby, "AL1", 0u, "abc", "a"));
    CHECK(prints(planc_utby, "AL2", 0u, "abc", "ab *"));
}

static void test_terminal(void)
{
    nseen = 0;
    planc_outbt(1u, 'a');
    planc_outbt(1u, 0x0D);
    planc_outbt(1u, 0x0A); /* the pair: one line feed */
    planc_outbt(1u, 0x0D);
    planc_outbt(1u, 'b'); /* a carriage return alone stays */
    planc_outbt(1u, 0x0A);
    planc_outbt(1u, 0x0D);
    planc_terminal_flush();
    CHECK(nseen == 6 && memcmp(seen, "a\n\rb\n\r", 6) == 0);
}

static void test_storage(void)
{
    uint32_t b = caller_frame();
    uint32_t heap = area + 1024u;
    uint32_t rr = area + 256u;
    uint32_t p1;
    uint32_t p2;
    uint32_t p3;
    uint32_t head;
    uint32_t i;

    /* #DEMAND: the storage is the room after the frame; no room is the error exit */
    planc_tos = area + 400u;
    planc_w1 = 12u;
    planc_demand(b);
    CHECK(planc_k == 0 && planc_w1 == area + 256u && planc_ld4(b + 8u) == area + 268u);
    planc_w1 = 200u;
    planc_demand(b);
    CHECK(planc_k == 1 && planc_w1 == area + 468u && planc_ld4(b + 8u) == area + 268u);
    planc_st4(b + 8u, area + 256u);

    /* #NEW in an array of 100 words, index 0 to 99; #DISPOSE; the block comes again
     * (probe BE19: "q = cur" printed 1) */
    for (i = 0; i < 400u; i += 4u)
    {
        planc_st4(heap + i, 0u);
    }
    planc_st4(rr + 20u, heap);
    planc_st4(rr + 24u, 0u);
    planc_st4(rr + 28u, 99u);
    planc_w1 = 8u;
    planc_new(b);
    p1 = planc_w1;
    CHECK(planc_k == 0 && p1 == heap + 0x48u + 8u);
    planc_w1 = 8u;
    planc_new(b);
    p2 = planc_w1;
    CHECK(p2 == p1 + 16u);
    planc_w1 = p1;
    planc_dispose(b);
    planc_w1 = 8u;
    planc_new(b);
    CHECK(planc_w1 == p1);
    /* This check holds the routine to how #NEW was READ from its code (RETK, W1 = 0).
     * It is not a measurement: a real run showed NIL and no handler running for a full
     * heap (tutorial program ch12/T1207, docs/tutorial/new-findings.md A 8). If a trace
     * shows K is not set there, this expected value changes with planc_new. */
    planc_w1 = 1000u; /* more than the array has */
    planc_new(b);
    CHECK(planc_k == 1 && planc_w1 == 0u);

    /* the list routines: records with a number at 0 and the link at 4 */
    head = area + 2000u;
    p1 = area + 2016u;
    p2 = area + 2032u;
    p3 = area + 2048u;
    for (i = 0; i < 64u; i += 4u)
    {
        planc_st4(head + i, 0u);
    }
    planc_w1 = p1;
    planc_w2 = head;
    planc_w3 = 4u;
    planc_appd(b);
    planc_w1 = p2;
    planc_w2 = head;
    planc_w3 = 4u;
    planc_appd(b);
    planc_w1 = p3;
    planc_w2 = head;
    planc_w3 = 4u;
    planc_appd(b);
    CHECK(planc_ld4(head) == p1 && planc_ld4(p1 + 4u) == p2 && planc_ld4(p2 + 4u) == p3);
    planc_w1 = p2;
    planc_w2 = head;
    planc_w3 = 4u;
    planc_remv(b);
    CHECK(planc_ld4(p1 + 4u) == p3 && planc_ld4(p2 + 4u) == 0u);
    planc_w1 = 0u;
    planc_w2 = head;
    planc_w3 = 4u;
    planc_appd(b); /* NIL: nothing */
    CHECK(planc_ld4(p3 + 4u) == 0u);

    /* text move: no filling up, cut at the end of the target (probe BE14); fill */
    put_text(area + 3000u, "abcdefghij");
    put_text(area + 3100u, "12345");
    /* K after a move where source and target have the SAME length is not tested: the
     * runtime takes 0, the manual does not say and it was not measured
     * (docs/host/measurements.md 7). */
    planc_smove(area + 3100u, 5u, area + 3000u, 10u);
    CHECK(memcmp(planc_mem + area + 3000u, "12345fghij", 10) == 0 && planc_k == 0);
    planc_smove(area + 3000u, 10u, area + 3100u, 4u);
    CHECK(memcmp(planc_mem + area + 3100u, "12345", 5) == 0 && planc_k == 1);
    planc_sfill(area + 3100u, 2u, 0x168u); /* the low byte: 'h' (probe BE33) */
    CHECK(memcmp(planc_mem + area + 3100u, "hh345", 5) == 0 && planc_k == 1);
    /* W3 SFILL: every word gets the value, not every byte (probe WM01 "7 =: a",
     * BUGS.md T7); H3 SFILL the same for halfwords; the word behind is left alone */
    planc_st4(area + 3216u, 0x55u);
    planc_k = 0;
    planc_sfill_wide(area + 3200u, 16u, 4u, 7u);
    CHECK(planc_ld4(area + 3200u) == 7u && planc_ld4(area + 3212u) == 7u &&
          planc_ld4(area + 3216u) == 0x55u && planc_k == 1);
    /* BY SCOPA (ND-05.009.4 14.12): unsigned bytes, the shorter string padded */
    put_text(area + 3300u, "apple");
    put_text(area + 3310u, "apply");
    CHECK(planc_scopa(area + 3300u, 5u, area + 3310u, 5u, 0u) == -1);
    CHECK(planc_scopa(area + 3310u, 5u, area + 3300u, 5u, 0u) == 1);
    CHECK(planc_scopa(area + 3300u, 5u, area + 3300u, 5u, 0u) == 0);
    CHECK(planc_scopa(area + 3300u, 4u, area + 3310u, 4u, 0u) == 0);  /* "appl" */
    CHECK(planc_scopa(area + 3300u, 4u, area + 3300u, 5u, 0u) == -1); /* pad 0 < 'e' */
    planc_st1(area + 3320u, 0xC1u);
    CHECK(planc_scopa(area + 3320u, 1u, area + 3300u, 1u, 0u) == 1); /* no sign */
    planc_sfill_wide(area + 3200u, 4u, 2u, 0x12345u);
    CHECK(planc_ld2(area + 3200u) == 0x2345u && planc_ld2(area + 3202u) == 0x2345u &&
          planc_ld4(area + 3204u) == 7u);
}

int main(void)
{
    planc_start();
    planc_terminal_sink(catch_byte);
    area = planc_place(8192u);
    test_load_store();
    test_format();
    test_divide();
    test_shift();
    test_power();
    test_output();
    test_terminal();
    test_storage();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
