/*
 * test_xmp_snx.c - unit tests of src/planc/runtime/xmp_snx.c, the XMP routines of a .snx program.
 *
 * src/planc/runtime/xmp_snx.c is built into this test with planc_mon_bind_call renamed to
 * test_mon_call (tests/host/CMakeLists.txt), so every monitor call a routine makes comes
 * here: the test records the call (number, operand addresses, the function word) and
 * answers it from a script, as the monitor would.
 *
 * Expected calls and letters come from the real XMP-500-B02's code, disassembled from
 * ndchat's CHATSV.DOM linked with the real library (XMPFP2M at 6DB1H, XMPFM2P at 6DDCH, XMPINFC at 6A2FH, XMPOPCN at 6730H,
 * XMPBAIN at 6F13H; nd500-dis): see the comments at each routine in src/planc/runtime/xmp_snx.c.
 */
#include "planc_rt.h"

#include <stdio.h>
#include <string.h>

void planc_p_XMPFP2M(uint32_t pb);
void planc_p_XMPFM2P(uint32_t pb);
void planc_p_XMPINFC(uint32_t pb);
void planc_p_XMPOPCN(uint32_t pb);
void planc_p_XMPOPNM(uint32_t pb);
void planc_p_XMPBLET(uint32_t pb);
void planc_p_XMPROUT(uint32_t pb);
void planc_p_XMPSEND(uint32_t pb);

/* -1: the real XMP-500-B02 loads the short constant 3FH, sign extended to a word
 * (ND-05.009.4 Table 13), for a failed letter step and for "no XFSCM" in XMPROUT/XMPSEND. */
#define MINUS_ONE 0xFFFFFFFFu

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

/* ---- the recorded calls and the script of answers ---------------------------------------- */

enum
{
    MAX_CALLS = 16,
    MAX_OPS = 8
};

typedef struct
{
    uint32_t number;
    uint32_t count;
    uint32_t addr[MAX_OPS];
    uint32_t word0;      /* the function word, read at the time of the call */
    uint8_t letter[46];  /* XFWRI: the letter (XMPOPCN's 46 bytes), at the time of the call */
} call_rec;

static call_rec calls[MAX_CALLS];
static unsigned ncalls;

/* What the monitor answers, per call in order: W1, and an optional value written into the
 * operand `out_op` (1-based after the function word; 0 for none). */
typedef struct
{
    uint32_t w1;
    unsigned out_op;
    uint32_t out_value;
} answer;

static const answer *script;
static unsigned script_len;

/* An XFREA call gets the answer letter "S" and `answer_byte1` written at its address. */
static uint32_t answer_byte1;

void test_mon_call(uint32_t number, uint32_t count, const uint32_t *addr)
{
    call_rec *c = &calls[ncalls < MAX_CALLS ? ncalls : MAX_CALLS - 1u];
    unsigned i;
    uint32_t fn;
    memset(c, 0, sizeof *c);
    c->number = number;
    c->count = count;
    for (i = 0; i < count && i < MAX_OPS; i++)
    {
        c->addr[i] = addr[i];
    }
    c->word0 = planc_ld4(addr[0]);
    fn = c->word0 & 0x7Fu;
    if (fn == 7u && count >= 3u)
    {
        for (i = 0; i < sizeof c->letter; i++)
        {
            c->letter[i] = (uint8_t)planc_ld1(addr[2] + i);
        }
    }
    if (fn == 6u && count >= 3u)
    {
        planc_st1(addr[2], 0x53u);
        planc_st1(addr[2] + 1u, answer_byte1);
    }
    if (ncalls < script_len)
    {
        const answer *a = &script[ncalls];
        if (a->out_op && a->out_op < count)
        {
            planc_st4(addr[a->out_op], a->out_value);
        }
        planc_w1 = a->w1;
    }
    else
    {
        planc_w1 = 1u;
    }
    planc_k = 0;
    ncalls++;
}

static void run_script(const answer *s, unsigned n)
{
    script = s;
    script_len = n;
    ncalls = 0;
}

/* A caller's frame: pb, with the parameter area R = pb + 100H (pb + 8 holds R); parameter i
 * at R + 14H + 4i. */
static uint32_t area;

static uint32_t frame(void)
{
    planc_st4(area + 8u, area + 0x100u);
    return area;
}

static uint32_t param(unsigned i)
{
    return area + 0x100u + 0x14u + 4u * i;
}

/* ---- XMPFP2M ---------------------------------------------------------------------------- */

static void test_fp2m(void)
{
    static const answer ok[] = {{1u, 2u, 0x12345678u}};
    static const answer bad[] = {{0xFFFFFFF0u, 0u, 0u}};
    uint32_t pb = frame();

    planc_st4(param(0), 0x80u | 0x100u); /* flags: every bit goes into the function word */
    planc_st4(param(1), 5u);             /* the port */
    planc_st4(param(2), 0u);
    run_script(ok, 1u);
    planc_p_XMPFP2M(pb);
    CHECK(ncalls == 1u);
    CHECK(calls[0].number == 0513u);
    CHECK(calls[0].count == 3u);
    CHECK(calls[0].word0 == (23u | 0x180u));
    CHECK(calls[0].addr[1] == param(1));
    CHECK(calls[0].addr[2] == param(2));
    CHECK(planc_ld4(param(2)) == 0x12345678u); /* the magic number, written by the call */
    CHECK(planc_w1 == 0u);                     /* XMPXETS of raw 1 */

    run_script(bad, 1u);
    planc_p_XMPFP2M(pb);
    CHECK(planc_w1 == 041000u - 0xFFFFFFF0u); /* XMPXETS of any other raw r: 41000B - r */
}

/* ---- XMPFM2P ---------------------------------------------------------------------------- */

static void test_fm2p(void)
{
    static const answer ok[] = {{7u, 0u, 0u}};
    static const answer bad[] = {{0u, 0u, 0u}};
    uint32_t pb = frame();
    unsigned i;

    planc_st4(param(0), 0x80u);
    for (i = 1; i <= 4u; i++)
    {
        planc_st4(param(i), 100u + i);
    }
    planc_st4(param(5), 0xAAAAu);
    run_script(ok, 1u);
    planc_p_XMPFM2P(pb);
    CHECK(ncalls == 1u && calls[0].number == 0513u && calls[0].count == 5u);
    CHECK(calls[0].word0 == (22u | 0x80u));
    CHECK(calls[0].addr[1] == param(1) && calls[0].addr[2] == param(2));
    CHECK(calls[0].addr[3] == param(3) && calls[0].addr[4] == param(4));
    CHECK(planc_ld4(param(5)) == 7u && planc_w1 == 0u); /* W1 > 0: P5 := W1, result 0 */

    planc_st4(param(5), 0xAAAAu);
    run_script(bad, 1u);
    planc_p_XMPFM2P(pb);
    CHECK(planc_ld4(param(5)) == 0xAAAAu); /* W1 <= 0: P5 not written */
    CHECK(planc_w1 == 041000u);            /* XMPXETS(0) */
}

/* ---- XMPINFC ---------------------------------------------------------------------------- */

static void test_infc(void)
{
    /* XFGET gives message 161610B; XFWRI, XFSCM, XFSND answer 1 */
    static const answer ok[] = {{1u, 2u, 0161610u}, {1u, 0u, 0u}, {1u, 0u, 0u}, {1u, 0u, 0u}};
    static const answer route_fails[] = {
        {1u, 2u, 0161610u}, {1u, 0u, 0u}, {1u, 0u, 0u}, {0u, 0u, 0u}, {1u, 0u, 0u}};
    static const uint8_t want[8] = {'T', 'Q', 0, 4, 1, 2, 0x01, 0x2C};
    uint32_t pb = frame();
    unsigned i;
    int same = 1;

    planc_st4(param(0), 0x81u);
    planc_st4(param(1), 9u);   /* the port */
    planc_st4(param(2), 300u); /* the value */
    planc_st4(param(3), 'T');  /* the type */
    run_script(ok, 4u);
    planc_p_XMPINFC(pb);
    CHECK(ncalls == 4u && planc_w1 == 0u);
    CHECK(calls[0].word0 == (2u | 0x80u) && planc_ld4(calls[0].addr[1]) == 8u);
    CHECK(calls[1].number == 0512u && calls[1].word0 == (7u | 0x80u));
    CHECK(planc_ld4(calls[1].addr[1]) == 8u);
    for (i = 0; i < sizeof want; i++)
    {
        if (calls[1].letter[i] != want[i])
        {
            same = 0;
            printf("infc letter byte %u: %02X, want %02X\n", i, calls[1].letter[i], want[i]);
        }
    }
    CHECK(same);
    /* XMPROUT: XFSCM(message, port), then XFSND with XFROU to the port */
    CHECK(calls[2].word0 == (8u | 0x80u) && planc_ld4(calls[2].addr[1]) == 0161610u);
    CHECK(planc_ld4(calls[2].addr[2]) == 9u);
    CHECK(calls[3].word0 == (12u | 0x80u | 0x400u) && planc_ld4(calls[3].addr[2]) == 9u);

    run_script(route_fails, 5u);
    planc_p_XMPINFC(pb);
    CHECK(ncalls == 5u);
    CHECK(calls[4].word0 == (3u | 0x80u) && planc_ld4(calls[4].addr[1]) == 0161610u); /* XFREL */
    CHECK(planc_w1 == 041000u);
}

/* ---- XMPOPCN ---------------------------------------------------------------------------- */

static uint32_t put_name(const char *s)
{
    uint32_t a = area + 0x400u;
    size_t i;
    for (i = 0; s[i]; i++)
    {
        planc_st1(a + (uint32_t)i, (uint32_t)(unsigned char)s[i]);
    }
    return a;
}

static void set_opcn_params(uint32_t flags, const char *name, uint32_t unique, uint32_t seats)
{
    planc_st4(param(0), flags);
    planc_st4(param(1), put_name(name));
    planc_st4(param(2), 0u);
    planc_st4(param(3), (uint32_t)strlen(name) - 1u);
    planc_st4(param(4), unique);
    planc_st4(param(5), seats);
    planc_st4(param(6), 0u);
}

/* The calls of a whole open in order: XFOPN, XFGET, XFWRI (512B), XFSND+XFROU, XFRCV,
 * XFREA, XFREL. XFOPN gives port 4, XFGET message 161610B, XFRCV type 2. */
static const answer opcn_ok[] = {
    {1u, 1u, 4u}, {1u, 2u, 0161610u}, {1u, 0u, 0u}, {1u, 0u, 0u},
    {2u, 0u, 0u}, {1u, 0u, 0u},       {1u, 0u, 0u},
};

static void test_opcn_letter(void)
{
    static const uint8_t want[20] = {'S', 'P', 0, 16,  0xFF, 5, '*', 'C', 'H', 'A',
                                     'T', 0,   2, 2,  0,    16, 3,  2,   0,   1};
    uint32_t pb = frame();
    unsigned i;
    int same = 1;

    set_opcn_params(0x80u | 0x01u, "*CHAT", 1u, 16u);
    answer_byte1 = 0u;
    run_script(opcn_ok, 7u);
    planc_p_XMPOPCN(pb);

    CHECK(ncalls == 7u);
    CHECK(planc_w1 == 0u);
    CHECK(planc_ld4(param(6)) == 4u); /* the caller's port */

    /* XFOPN: flags AND 2**7 */
    CHECK(calls[0].number == 0513u && calls[0].word0 == (10u | 0x80u) && calls[0].count == 2u);
    /* XFGET of the letter's length, 20 */
    CHECK(calls[1].word0 == (2u | 0x80u) && planc_ld4(calls[1].addr[1]) == 20u);
    /* XFWRI through 512B, 20 bytes at offset 0 */
    CHECK(calls[2].number == 0512u && calls[2].word0 == (7u | 0x80u));
    CHECK(planc_ld4(calls[2].addr[1]) == 20u && planc_ld4(calls[2].addr[3]) == 0u);
    for (i = 0; i < sizeof want; i++)
    {
        if (i == 11u)
        {
            continue; /* the pad byte after an odd name: XMPBAST does not write it */
        }
        if (calls[2].letter[i] != want[i])
        {
            same = 0;
            printf("letter byte %u: %02X, want %02X\n", i, calls[2].letter[i], want[i]);
        }
    }
    CHECK(same);
    /* XMPROUT with -1: no XFSCM, XFSND with XFROU (2**10) and magic 0 */
    CHECK(calls[3].word0 == (12u | 0x80u | 0x400u) && planc_ld4(calls[3].addr[1]) == 0u);
    CHECK(planc_ld4(calls[3].addr[2]) == 4u);
    /* XFRCV with 2**15 added to the own flags */
    CHECK(calls[4].word0 == (13u | 0x80u | 0x8000u) && planc_ld4(calls[4].addr[1]) == 4u);
    /* XFREA of 2 bytes, XFREL of -1 (the current message) */
    CHECK(calls[5].word0 == (6u | 0x8080u) && planc_ld4(calls[5].addr[1]) == 2u);
    CHECK(calls[6].word0 == (3u | 0x8080u) && planc_ld4(calls[6].addr[1]) == 0xFFFFFFFFu);
}

static void test_opcn_not_unique(void)
{
    uint32_t pb = frame();
    set_opcn_params(0u, "LOBBY", 0u, 300u);
    answer_byte1 = 0u;
    run_script(opcn_ok, 7u);
    planc_p_XMPOPCN(pb);
    CHECK(planc_w1 == 0u);
    /* no unique field: 4 + 8 + 4 = 16 bytes; seats 300 = 012CH */
    CHECK(planc_ld4(calls[1].addr[1]) == 16u);
    CHECK(calls[2].letter[3] == 12u);
    CHECK(calls[2].letter[12] == 2u && calls[2].letter[13] == 2u);
    CHECK(calls[2].letter[14] == 0x01u && calls[2].letter[15] == 0x2Cu);
}

static void test_opcn_refused(void)
{
    uint32_t pb = frame();
    set_opcn_params(0u, "*CHAT", 1u, 16u);
    answer_byte1 = 3u; /* the answer's byte 1: XMPXRTS gives 3 + 4240H, the port is closed */
    run_script(opcn_ok, 7u);
    planc_p_XMPOPCN(pb);
    CHECK(ncalls == 8u);
    /* XFCLS of the port; 2**15, added before XFRCV, stays in the own flags */
    CHECK(calls[7].word0 == (11u | 0x8000u) && planc_ld4(calls[7].addr[1]) == 4u);
    CHECK(planc_w1 == 3u + 0x4240u);
}

static void test_opcn_long_name(void)
{
    /* 41 bytes of name (42 with the pad) + 6 do not fit in 46: XMPBAST fails, XMPFCLS, its
     * result */
    uint32_t pb = frame();
    set_opcn_params(0u, "ABCDEFGHIJABCDEFGHIJABCDEFGHIJABCDEFGHIJK", 0u, 1u);
    run_script(opcn_ok, 1u);
    planc_p_XMPOPCN(pb);
    CHECK(ncalls == 2u);
    CHECK(calls[1].word0 == 11u);
    CHECK(planc_w1 == MINUS_ONE); /* XMPBAST's failure, W1 := 3FH:S at 6FABH */
}

/* ---- failure value -1 of the letter routines, and XF_DIRECT -1 ----------------------------- */

static void test_opnm_long_name(void)
{
    /* 33 bytes of name (34 with the pad) + 6 do not fit in XMPOPNM's 38: XMPBAST gives -1,
     * XMPFCLS, then that -1 */
    static const char name[] = "ABCDEFGHIJABCDEFGHIJABCDEFGHIJABC";
    uint32_t pb = frame();
    planc_st4(param(0), 0u);
    planc_st4(param(1), put_name(name));
    planc_st4(param(2), 0u);
    planc_st4(param(3), (uint32_t)strlen(name) - 1u);
    planc_st4(param(4), 0u);
    run_script(opcn_ok, 1u);
    planc_p_XMPOPNM(pb);
    CHECK(ncalls == 2u && calls[1].word0 == 11u);
    CHECK(planc_w1 == MINUS_ONE);
}

/* XMPBLET's parameters: letter (0..2), size 3, offset 4, type 5, system (6..8), name (9..11). */
static void set_blet(uint32_t low, uint32_t size, uint32_t off, const char *name)
{
    planc_st4(param(0), area + 0x600u);
    planc_st4(param(1), low);
    planc_st4(param(2), low + 63u);
    planc_st4(param(3), size);
    planc_st4(param(4), off);
    planc_st4(param(5), 'X');
    planc_st4(param(6), put_name(name));
    planc_st4(param(7), 0u);
    planc_st4(param(8), 0xFFFFFFFFu); /* no system: length 0 */
    planc_st4(param(9), put_name(name));
    planc_st4(param(10), 0u);
    planc_st4(param(11), (uint32_t)strlen(name) - 1u);
}

static void test_blet_failures(void)
{
    uint32_t pb = frame();
    run_script(opcn_ok, 0u);

    set_blet(1u, 32u, 0u, "AB"); /* XMPBINI: odd lowest index (6EBFH) */
    planc_p_XMPBLET(pb);
    CHECK(planc_w1 == MINUS_ONE && ncalls == 0u);

    set_blet(0u, 3u, 0u, "AB"); /* XMPBINI: size below 4 (6EC7H) */
    planc_p_XMPBLET(pb);
    CHECK(planc_w1 == MINUS_ONE);

    set_blet(0u, 8u, 0u, "ABC"); /* XMPBAST: 0 + 4 + 6 > 8 */
    planc_p_XMPBLET(pb);
    CHECK(planc_w1 == MINUS_ONE);

    set_blet(0u, 32u, 0u, "AB"); /* the good case: result 0 */
    planc_p_XMPBLET(pb);
    CHECK(planc_w1 == 0u);
}

static void test_rout_send_direct(void)
{
    static const answer ones[] = {{1u, 0u, 0u}, {1u, 0u, 0u}};
    uint32_t pb = frame();

    /* XMPROUT with -1: no XFSCM, one XFSND (W COMP2 B.18H,3FH:S at 6B43H) */
    planc_st4(param(0), 0x80u);
    planc_st4(param(1), MINUS_ONE);
    planc_st4(param(2), 5u);
    run_script(ones, 2u);
    planc_p_XMPROUT(pb);
    CHECK(ncalls == 1u && calls[0].word0 == (12u | 0x80u | 0x400u));
    /* 63 is a message number like any other: XFSCM first */
    planc_st4(param(1), 63u);
    run_script(ones, 2u);
    planc_p_XMPROUT(pb);
    CHECK(ncalls == 2u && calls[0].word0 == (8u | 0x80u));

    /* XMPSEND the same (6B7EH) */
    planc_st4(param(1), MINUS_ONE);
    planc_st4(param(3), 0u);
    run_script(ones, 2u);
    planc_p_XMPSEND(pb);
    CHECK(ncalls == 1u && (calls[0].word0 & 0x7Fu) == 12u);
    planc_st4(param(1), 63u);
    run_script(ones, 2u);
    planc_p_XMPSEND(pb);
    CHECK(ncalls == 2u && (calls[0].word0 & 0x7Fu) == 8u);
}

int main(void)
{
    area = planc_place(4096u);
    test_fp2m();
    test_fm2p();
    test_infc();
    test_opcn_letter();
    test_opcn_not_unique();
    test_opcn_refused();
    test_opcn_long_name();
    test_opnm_long_name();
    test_blet_failures();
    test_rout_send_direct();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
