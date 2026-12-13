/*
 * test_real.c - unit tests of the ND-500 floating point in libplanc (src/planc/runtime/planc_real.c)
 * and of the output routine #UTRE (src/planc/runtime/planc_real_out.c).
 *
 * WHERE THE EXPECTED VALUES COME FROM (nothing is worked out by the code under test)
 *   1. The manual ND-05.009.4: the format (7.2.5, 7.2.6) and the rounding rule (7.2.7,
 *      Figure 20) are written a second time below as `ref_*`, with a different
 *      representation (one array cell for each bit, absolute bit positions, no shifting
 *      of whole numbers). The production code and the reference do not share a line.
 *      They are compared on the measured rows, on rounding cases written by hand, and on
 *      a few thousand operands made by a counter.
 *   2. nd500x: tests/host/real_rows_f.inc and real_rows_d.inc hold rows measured on the
 *      emulator (the build of 2026-10-19 13:59), and the conversion rows below were
 *      measured the same way. Where the emulator and the manual disagree the row is not
 *      in the table and the place is named (BUGS.md H21).
 *   3. The real PLANC-LIB-F00 routine #UTRE: the OUTPUT texts of tests/oracle/real RL12,
 *      tests/tutorial/ch17 and tests/host/probes HSR01 are what the real program printed.
 *   4. The real routine #INRE (src/planc/runtime/planc_real_in.c): what the real programs RX20, RX21
 *      and RX22 printed for the lines typed (W1 and the value through #UTRE).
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

/* ---- the reference: ND-05.009.4 7.2.5 to 7.2.7, one cell for each bit ----------------------- */

#define NB  1400 /* cells: bit i has the weight 2**(i - OFF) */
#define OFF 700

typedef struct
{
    int neg;
    uint8_t b[NB];
} rnum;

static int rget(const rnum *x, int i)
{
    return i < 0 || i >= NB ? 0 : x->b[i];
}

/* Bits of the format into an exact number. 7.2.5: an exponent field of 0 is zero. */
static void ref_decode(uint64_t bits, int dbl, rnum *x)
{
    int mb = dbl ? 54 : 22;
    int ex = (int)((bits >> mb) & 0x1FF);
    int k;
    memset(x, 0, sizeof *x);
    x->neg = (int)((bits >> (mb + 9)) & 1u);
    if (ex == 0)
    {
        return;
    }
    /* value = 2**(ex-256) * M, M = 0.1mmm... in binary: the hidden bit has the weight
     * 2**(ex-257), the stored bits the weights below it */
    x->b[OFF + ex - 257] = 1;
    for (k = 1; k <= mb; k++)
    {
        x->b[OFF + ex - 257 - k] = (uint8_t)((bits >> (mb - k)) & 1u);
    }
}

/* 7.2.7 on an exact number: the bits of the format. `sticky` is a one somewhere behind
 * the last cell (the rest of a division). */
static uint64_t ref_encode(const rnum *x, int sticky, int dbl)
{
    int mb = dbl ? 54 : 22;
    int top = -1;
    int i;
    int lo;
    int g;
    int st;
    int l;
    int ex;
    uint8_t m[64];
    uint64_t bits = 0;
    int k;
    for (i = NB - 1; i >= 0; i--)
    {
        if (x->b[i])
        {
            top = i;
            break;
        }
    }
    if (top < 0)
    {
        return 0;
    }
    lo = top - mb; /* the lowest kept bit: hidden bit and mb stored bits */
    l = rget(x, lo);
    g = rget(x, lo - 1);
    st = sticky;
    for (i = lo - 2; i >= 0; i--)
    {
        if (x->b[i])
        {
            st = 1;
        }
    }
    for (k = 0; k <= mb; k++)
    {
        m[k] = (uint8_t)rget(x, top - k); /* m[0] is the hidden bit */
    }
    if (g && (st || l))
    {
        k = mb;
        while (k >= 0 && m[k])
        {
            m[k] = 0;
            k--;
        }
        if (k >= 0)
        {
            m[k] = 1;
        }
        else
        {
            /* the carry went out of the top: 1000... with the exponent one more */
            m[0] = 1;
            top++;
        }
    }
    ex = top - OFF + 257;
    if (ex > 511)
    {
        return ((uint64_t)x->neg << (mb + 9)) | ((uint64_t)511 << mb) | (((uint64_t)1 << mb) - 1);
    }
    if (ex < 1)
    {
        return (uint64_t)x->neg << (mb + 9);
    }
    bits = ((uint64_t)x->neg << (mb + 9)) | ((uint64_t)ex << mb);
    for (k = 1; k <= mb; k++)
    {
        if (m[k])
        {
            bits |= (uint64_t)1 << (mb - k);
        }
    }
    return bits;
}

static int rmag_cmp(const rnum *a, const rnum *b)
{
    int i;
    for (i = NB - 1; i >= 0; i--)
    {
        if (a->b[i] != b->b[i])
        {
            return a->b[i] ? 1 : -1;
        }
    }
    return 0;
}

static void radd_mag(const rnum *a, const rnum *b, rnum *r)
{
    int carry = 0;
    int i;
    for (i = 0; i < NB; i++)
    {
        int s = a->b[i] + b->b[i] + carry;
        r->b[i] = (uint8_t)(s & 1);
        carry = s >> 1;
    }
}

static void rsub_mag(const rnum *a, const rnum *b, rnum *r) /* a >= b */
{
    int borrow = 0;
    int i;
    for (i = 0; i < NB; i++)
    {
        int s = a->b[i] - b->b[i] - borrow;
        borrow = s < 0;
        r->b[i] = (uint8_t)(s & 1);
    }
}

static uint64_t ref_add(uint64_t a, uint64_t b, int negate_b, int dbl)
{
    static rnum x;
    static rnum y;
    static rnum r;
    ref_decode(a, dbl, &x);
    ref_decode(b, dbl, &y);
    y.neg = y.neg != negate_b;
    memset(&r, 0, sizeof r);
    if (x.neg == y.neg)
    {
        radd_mag(&x, &y, &r);
        r.neg = x.neg;
    }
    else if (rmag_cmp(&x, &y) >= 0)
    {
        rsub_mag(&x, &y, &r);
        r.neg = x.neg;
    }
    else
    {
        rsub_mag(&y, &x, &r);
        r.neg = y.neg;
    }
    return ref_encode(&r, 0, dbl);
}

static uint64_t ref_mul(uint64_t a, uint64_t b, int dbl)
{
    static rnum x;
    static rnum y;
    static rnum r;
    int i;
    int j;
    ref_decode(a, dbl, &x);
    ref_decode(b, dbl, &y);
    memset(&r, 0, sizeof r);
    r.neg = x.neg != y.neg;
    for (i = 0; i < NB; i++)
    {
        if (!x.b[i])
        {
            continue;
        }
        for (j = 0; j < NB; j++)
        {
            int at;
            int carry;
            if (!y.b[j])
            {
                continue;
            }
            /* weight 2**(i-OFF) * 2**(j-OFF) is the cell i + j - OFF; add one there */
            at = i + j - OFF;
            carry = 1;
            while (carry && at >= 0 && at < NB)
            {
                int s = r.b[at] + carry;
                r.b[at] = (uint8_t)(s & 1);
                carry = s >> 1;
                at++;
            }
        }
    }
    return ref_encode(&r, 0, dbl);
}

static uint64_t ref_div(uint64_t a, uint64_t b, int dbl)
{
    static rnum x;
    static rnum y;
    static rnum r;
    int mb = dbl ? 54 : 22;
    int ia;
    int ib;
    int i;
    uint64_t sa = 0;
    uint64_t sb = 0;
    uint64_t rest = 0;
    int ea;
    int eb;
    int kk =
        150; /* extra quotient bits: the dividend has been cut to its set cells, so a small dividend would give too few without it */
    ref_decode(a, dbl, &x);
    ref_decode(b, dbl, &y);
    /* the divisor and the dividend as integers: the lowest set cell is the unit */
    ia = -1;
    ib = -1;
    for (i = 0; i < NB; i++)
    {
        if (x.b[i] && ia < 0)
        {
            ia = i;
        }
        if (y.b[i] && ib < 0)
        {
            ib = i;
        }
    }
    if (ib < 0)
    {
        /* 6.5.1, DZ */
        if (ia < 0)
        {
            return 0;
        }
        return ((uint64_t)x.neg << (mb + 9)) | ((uint64_t)511 << mb) | (((uint64_t)1 << mb) - 1);
    }
    if (ia < 0)
    {
        return 0;
    }
    /* the cells from the highest set one down to the lowest set one, as an integer */
    for (i = NB - 1; i >= ia; i--)
    {
        if (i <= ia + 63 && (sa != 0 || x.b[i]))
        {
            sa = (sa << 1) | (uint64_t)x.b[i];
        }
    }
    for (i = NB - 1; i >= ib; i--)
    {
        if (i <= ib + 63 && (sb != 0 || y.b[i]))
        {
            sb = (sb << 1) | (uint64_t)y.b[i];
        }
    }
    ea = ia - OFF;
    eb = ib - OFF;
    memset(&r, 0, sizeof r);
    r.neg = x.neg != y.neg;
    /* long division of sa * 2**kk by sb, one quotient bit a step, from the top */
    {
        int nbits = 0;
        uint64_t t = sa;
        int step;
        while (t)
        {
            nbits++;
            t >>= 1;
        }
        for (step = nbits - 1 + kk; step >= 0; step--)
        {
            int nb = step >= kk ? (int)((sa >> (step - kk)) & 1u) : 0;
            rest = (rest << 1) | (uint64_t)nb;
            if (rest >= sb)
            {
                rest -= sb;
                /* this quotient bit has the weight 2**(step) * 2**(ea - eb - kk) */
                {
                    int cell = step + (ea - eb - kk) + OFF;
                    if (cell >= 0 && cell < NB)
                    {
                        r.b[cell] = 1;
                    }
                }
            }
        }
    }
    return ref_encode(&r, rest != 0, dbl);
}

/* ---- the tables ---------------------------------------------------------------------------- */

enum
{
    ADD,
    SUB,
    MUL,
    DIV
};

typedef struct
{
    int op;
    uint64_t a;
    uint64_t b;
    uint64_t r;
} row;

static const row rows_f[] = {
#include "real_rows_f.inc"
};

static const row rows_d[] = {
#include "real_rows_d.inc"
};

static uint64_t prod(int op, uint64_t a, uint64_t b, int dbl)
{
    switch (op)
    {
    case ADD:
        return planc_fx_add(a, b, dbl);
    case SUB:
        return planc_fx_sub(a, b, dbl);
    case MUL:
        return planc_fx_mul(a, b, dbl);
    default:
        return planc_fx_div(a, b, dbl);
    }
}

static uint64_t ref(int op, uint64_t a, uint64_t b, int dbl)
{
    switch (op)
    {
    case ADD:
        return ref_add(a, b, 0, dbl);
    case SUB:
        return ref_add(a, b, 1, dbl);
    case MUL:
        return ref_mul(a, b, dbl);
    default:
        return ref_div(a, b, dbl);
    }
}

static void test_measured_rows(void)
{
    size_t i;
    int bad = 0;
    for (i = 0; i < sizeof rows_f / sizeof rows_f[0]; i++)
    {
        uint64_t p = prod(rows_f[i].op, rows_f[i].a, rows_f[i].b, 0);
        uint64_t q = ref(rows_f[i].op, rows_f[i].a, rows_f[i].b, 0);
        if (p != rows_f[i].r || q != rows_f[i].r)
        {
            if (bad++ < 10)
            {
                printf(
                    "F row %u: op %d %08llX %08llX nd500x %08llX runtime %08llX reference %08llX\n",
                    (unsigned)i, rows_f[i].op, (unsigned long long)rows_f[i].a,
                    (unsigned long long)rows_f[i].b, (unsigned long long)rows_f[i].r,
                    (unsigned long long)p, (unsigned long long)q);
            }
        }
        checks++;
    }
    for (i = 0; i < sizeof rows_d / sizeof rows_d[0]; i++)
    {
        uint64_t p = prod(rows_d[i].op, rows_d[i].a, rows_d[i].b, 1);
        uint64_t q = ref(rows_d[i].op, rows_d[i].a, rows_d[i].b, 1);
        if (p != rows_d[i].r || q != rows_d[i].r)
        {
            if (bad++ < 10)
            {
                printf("D row %u: op %d %016llX %016llX nd500x %016llX runtime %016llX reference "
                       "%016llX\n",
                       (unsigned)i, rows_d[i].op, (unsigned long long)rows_d[i].a,
                       (unsigned long long)rows_d[i].b, (unsigned long long)rows_d[i].r,
                       (unsigned long long)p, (unsigned long long)q);
            }
        }
        checks++;
    }
    failures += bad;
}

typedef struct
{
    const char *kind;
    uint64_t in;
    uint64_t out;
} crow;

static const crow conv_rows[] = {
#include "real_rows_c.inc"
};

/*
 * The conversion rows. Float to integer: the manual says "may cause integer overflow" and
 * names no value (15.2), and the value nd500x leaves is not in the manual either (a large
 * exponent gives the largest or the smallest word, a smaller one the low bits). Those rows
 * are counted but not compared; the runtime stops the program for such a value instead of
 * inventing one (planc_f_to_int in planc_real.c; BUGS.md H21). The rest must agree.
 */
static void test_conversions(void)
{
    size_t i;
    int bad = 0;
    int skipped = 0;
    for (i = 0; i < sizeof conv_rows / sizeof conv_rows[0]; i++)
    {
        const crow *c = &conv_rows[i];
        const char *k = c->kind;
        uint64_t got = 0;
        int compare = 1;
        int over = 0;
        if (strcmp(k, "wf") == 0)
        {
            got = planc_fx_from_int((int32_t)(uint32_t)c->in, 0, 0);
        }
        else if (strcmp(k, "wd") == 0)
        {
            got = planc_fx_from_int((int32_t)(uint32_t)c->in, 1, 0);
        }
        else if (strcmp(k, "fd") == 0)
        {
            got = planc_fx_to_double((uint32_t)c->in);
        }
        else if (strcmp(k, "df") == 0)
        {
            got = planc_fx_to_float(c->in, 0);
        }
        else if (strcmp(k, "dr") == 0)
        {
            got = planc_fx_to_float(c->in, 1);
        }
        else
        {
            int dbl = k[0] == 'd';
            uint32_t w = planc_fx_to_int(c->in, dbl, &over);
            int32_t s = (int32_t)w;
            int lim = k[1] == 'b' ? 8 : k[1] == 'h' ? 16 : 32;
            if (over || (lim < 32 && (s < -(1 << (lim - 1)) || s >= (1 << (lim - 1)))))
            {
                compare = 0;
                skipped++;
            }
            got = lim == 8 ? (w & 0xFFu) : lim == 16 ? (w & 0xFFFFu) : w;
        }
        if (compare)
        {
            checks++;
            if (got != c->out && bad++ < 10)
            {
                printf("conversion %s %016llX nd500x %llX runtime %llX\n", k,
                       (unsigned long long)c->in, (unsigned long long)c->out,
                       (unsigned long long)got);
            }
        }
    }
    failures += bad;
    /* D FCONR by 7.2.7 (nd500x differs, see real_rows_c.inc): the bit after the last kept
     * one is the top bit of the low word */
    CHECK(planc_fx_to_float(UINT64_C(0x4040000080000000), 1) == 0x40400000u); /* tie, L = 0 */
    CHECK(planc_fx_to_float(UINT64_C(0x4040000180000000), 1) == 0x40400002u); /* tie, L = 1 */
    CHECK(planc_fx_to_float(UINT64_C(0x4040000080000001), 1) == 0x40400001u); /* over a tie */
    CHECK(planc_fx_to_float(UINT64_C(0x404000007FFFFFFF), 1) == 0x40400000u); /* under */
    CHECK(planc_fx_to_float(UINT64_C(0x4040000080000001), 0) == 0x40400000u); /* FCONV cuts */
    printf("conversions: %d rows, %d out of range and not compared\n",
           (int)(sizeof conv_rows / sizeof conv_rows[0]), skipped);
}

/* The runtime against the reference on operands made by a counter: the same fields chosen
 * to meet the hard places (equal exponents, a difference of one bit, a difference of the
 * width of the mantissa, ties, the ends of the range). */
static uint64_t next_operand(uint32_t *state, int dbl)
{
    static const int exps[] = {256, 257, 255, 258, 254, 280, 233, 234, 235, 202,
                               203, 204, 1,   2,   510, 511, 100, 400, 0,   300};
    int mb = dbl ? 54 : 22;
    uint64_t m;
    uint64_t sign;
    int ex;
    *state = *state * 1664525u + 1013904223u;
    ex = exps[(*state >> 16) % (sizeof exps / sizeof exps[0])];
    *state = *state * 1664525u + 1013904223u;
    sign = (*state >> 20) & 1u;
    *state = *state * 1664525u + 1013904223u;
    switch ((*state >> 18) & 7u)
    {
    case 0:
        m = 0;
        break;
    case 1:
        m = ((uint64_t)1 << mb) - 1;
        break;
    case 2:
        m = 1;
        break;
    case 3:
        m = (uint64_t)1 << (mb - 1);
        break;
    default:
        *state = *state * 1664525u + 1013904223u;
        m = (uint64_t)(*state);
        *state = *state * 1664525u + 1013904223u;
        m = (m << 32) | (uint64_t)(*state);
        m &= ((uint64_t)1 << mb) - 1;
        break;
    }
    return (sign << (mb + 9)) | ((uint64_t)ex << mb) | m;
}

static void test_against_reference(void)
{
    uint32_t state = 12345u;
    int dbl;
    int n;
    int bad = 0;
    for (dbl = 0; dbl < 2; dbl++)
    {
        for (n = 0; n < 1500; n++)
        {
            uint64_t a = next_operand(&state, dbl);
            uint64_t b = next_operand(&state, dbl);
            int op;
            for (op = ADD; op <= DIV; op++)
            {
                uint64_t p = prod(op, a, b, dbl);
                uint64_t q = ref(op, a, b, dbl);
                checks++;
                if (p != q && bad++ < 10)
                {
                    printf("op %d dbl %d a %016llX b %016llX runtime %016llX reference %016llX\n",
                           op, dbl, (unsigned long long)a, (unsigned long long)b,
                           (unsigned long long)p, (unsigned long long)q);
                }
            }
        }
    }
    failures += bad;
}

/* ND-05.009.4 7.2.5 (examples) and 7.2.7 (the rounding rule, case by case). Single:
 * fields are  sign : exponent (257 is 1.0) : 22 stored bits. */
static void test_manual(void)
{
    /* 7.2.5 examples, worked from the fields: -1.0 is 1 : 257 : 0, 5.0 is 2**3 * 0.625 (field
     * 259, stored bits 01), 3.1875 is 2**2 * 0.796875 (field 258, stored bits 10011), 0.375 is
     * 2**-1 * 0.75 (field 255, stored bits 1) */
    CHECK(planc_f_from_int(4, (uint32_t)-1) == 0xC0400000u);
    CHECK(planc_f_from_int(4, 1) == 0x40400000u);
    CHECK(planc_f_from_int(4, 5) == 0x40D00000u);
    CHECK(planc_f_from_int(4, (uint32_t)-5) == 0xC0D00000u);
    CHECK(planc_f_from_int(4, 0) == 0u);
    CHECK(planc_f_div(planc_f_from_int(4, 51), planc_f_from_int(4, 16)) == 0x40A60000u);
    CHECK(planc_f_div(planc_f_from_int(4, 3), planc_f_from_int(4, 8)) == 0x3FE00000u);
    /* an exponent field of 0 is zero whatever else the word holds (7.2.5) */
    CHECK(planc_f_add(0x00200000u, 0x40400000u) == 0x40400000u);
    CHECK(planc_f_cmp(0x80200000u, 0u) == 0);
    CHECK(planc_f_mul(0x00200000u, 0x40400000u) == 0u);
    /* 7.2.7. 1.0 has 23 significant bits, so its last place is worth 2**-22. 2**-22 is kept.
     * 2**-23 is half a last place: a tie with L = 0, rounds DOWN (stays 1.0). The same tie
     * with L = 1 rounds UP. A little more than half rounds up. */
    {
        uint32_t one = 0x40400000u;
        uint32_t e22 = planc_f_div(one, planc_f_from_int(4, 4194304));
        uint32_t e23 = planc_f_div(one, planc_f_from_int(4, 8388608));
        uint32_t e24 = planc_f_div(one, planc_f_from_int(4, 16777216));
        CHECK(planc_f_add(one, e22) == 0x40400001u);
        CHECK(planc_f_add(one, e23) == one);
        CHECK(planc_f_add(planc_f_add(one, e22), e23) == 0x40400002u);
        CHECK(planc_f_add(one, planc_f_add(e23, e24)) == 0x40400001u);
    }
    /* 6.5.1: overflow gives the largest value with the sign of the result, underflow zero */
    CHECK(planc_f_mul(0x7FFFFFFFu, 0x41100000u) == 0x7FFFFFFFu);
    CHECK(planc_f_mul(0xFFFFFFFFu, 0x41100000u) == 0xFFFFFFFFu);
    CHECK(planc_f_div(0x00400000u, 0x41100000u) == 0u); /* 2**-255 * 0.5 / 10 */
    /* 6.5.1, DZ: the largest value with the sign of the dividend; 0 / 0 is 0 */
    CHECK(planc_f_div(0x40400000u, 0u) == 0x7FFFFFFFu);
    CHECK(planc_f_div(0xC0400000u, 0u) == 0xFFFFFFFFu);
    CHECK(planc_f_div(0u, 0u) == 0u);
    /* comparison */
    CHECK(planc_f_cmp(0x40400000u, 0x40600000u) < 0);
    CHECK(planc_f_cmp(0xC0400000u, 0xC0600000u) > 0);
    CHECK(planc_f_cmp(0xC0400000u, 0x40400000u) < 0);
    CHECK(planc_f_cmp(0x40400000u, 0x40400000u) == 0);
    CHECK(planc_f_cmp(0xC0400000u, 0u) < 0);
    CHECK(planc_f_cmp(0u, 0x001FFFFFu) == 0);
    /* sign */
    CHECK(planc_f_neg(0x40400000u) == 0xC0400000u);
    CHECK(planc_f_neg(0xC0400000u) == 0x40400000u);
    CHECK(planc_f_neg(0u) == 0u);
    CHECK(planc_f_abs(0xC0400000u) == 0x40400000u);
    CHECK(planc_f_abs(0x40400000u) == 0x40400000u);
}

/* ---- #UTRE -------------------------------------------------------------------------------- */

static char seen[4096];
static size_t nseen;
static uint32_t area;

static void catch_byte(uint8_t byte)
{
    if (nseen + 1 < sizeof seen)
    {
        seen[nseen++] = (char)byte;
    }
    seen[nseen] = 0;
}

/* OUTPUT(1, format, value) of a REAL: the caller's frame as the compiled code leaves it. The
 * REAL is stored as four bytes at R.44B; the word behind it is `behind`. */
static const char *out_real(const char *format, uint32_t word, uint32_t behind)
{
    uint32_t rr = area + 256u;
    uint32_t f = area + 600u;
    size_t len = strlen(format);
    planc_st4(area + 8u, rr);
    planc_load(f, (const uint8_t *)format, (uint32_t)len);
    planc_st1(f + (uint32_t)len, 0u);
    planc_st4(rr + 20u, 1u);
    planc_st4(rr + 24u, f);
    planc_st4(rr + 28u, 0u);
    planc_st4(rr + 32u, (uint32_t)len - 1u);
    planc_st4(rr + 36u, word);
    planc_st4(rr + 40u, behind);
    nseen = 0;
    seen[0] = 0;
    planc_k = 0;
    planc_utre(area);
    planc_terminal_flush();
    return seen;
}

/* A float word of a short decimal number worked out with the runtime's own arithmetic: a / b. */
static uint32_t ratio(int32_t a, int32_t b)
{
    return planc_f_div(planc_f_from_int(4, (uint32_t)a), planc_f_from_int(4, (uint32_t)b));
}

static int says(const char *format, uint32_t word, const char *want)
{
    const char *got = out_real(format, word, 0u);
    if (strcmp(got, want) != 0)
    {
        printf("  %s of %08X: got \"%s\", the real library prints \"%s\"\n", format, (unsigned)word,
               got, want);
    }
    return strcmp(got, want) == 0;
}

/*
 * What the real PLANC program printed (tests/oracle/real RL12, tests/tutorial/ch17 T1701,
 * T1702, T1703, T1704, T1706, T1707): the values are made here with the same operations the
 * program used, from whole numbers, so that the bits are those of the real run.
 */
static void test_output(void)
{
    uint32_t x = ratio(12345, 10);                /* T1702: n CONVERT REAL / ten */
    CHECK(says("F8.3", ratio(7, 2), "   3.500")); /* RL12, T1701 a / b */
    CHECK(says("F8.3", planc_f_from_int(4, 7), "   7.000"));
    CHECK(says("E14.6", planc_f_from_int(4, 9), "  9.000000E+00")); /* RL12 */
    CHECK(says("F10.2", planc_f_from_int(4, (uint32_t)-7), "     -7.00"));
    CHECK(says("F6.2", 0u, "  0.00"));
    CHECK(says("F4.1", planc_f_from_int(4, 7), " 7.0"));
    CHECK(says("F10.2", x, "   1234.50")); /* T1702 */
    CHECK(says("F10.0", x, "     1234."));
    CHECK(says("F6.3", x, " *****"));
    CHECK(says("E14.6", x, "  1.234500E+03"));
    CHECK(says("E10.2", x, "  1.23E+03"));
    CHECK(says("F10.2", planc_f_neg(x), "  -1234.50"));
    CHECK(says("E14.6", planc_f_neg(x), " -1.234500E+03"));
    CHECK(says("F6.2", ratio(3, 2), "  1.50")); /* T1703 */
    CHECK(says("F6.2", ratio(-3, 2), " -1.50"));
    CHECK(says("F6.2", ratio(5, 2), "  2.50"));
    CHECK(says("F6.2", planc_f_from_int(4, 6), "  6.00"));
    CHECK(says("F22.18", ratio(1, 3), "  0.333333313465118408")); /* T1704 */
    CHECK(says("E22.14", ratio(1, 3), "  3.33333313465118E-01"));
    CHECK(says("F8.3", planc_f_div(planc_f_from_int(4, 1), 0u), " *******")); /* T1706 */
    CHECK(says("F22.18", planc_f_mul(ratio(1, 3), planc_f_from_int(4, 3)),
               "  1.000000000000000003"));        /* T1704 */
    CHECK(says("F8.3", ratio(3, 2), "   1.500")); /* T1707 */
    CHECK(says("F8.3", ratio(5, 2), "   2.500"));
}

/* ---- #INRE -------------------------------------------------------------------------------- */

/* The bytes the routine reads: one line with its carriage return, as nd500x hands a typed
 * line to the program (planc_io.c, the notes on INPUT). */
static const char *feed;

static int feed_byte(uint32_t dev)
{
    (void)dev;
    if (*feed == 0)
    {
        return -1;
    }
    return (int)(uint8_t)*feed++;
}

typedef struct
{
    const char *line;  /* what was typed, the carriage return follows          */
    uint32_t width;    /* the field width of the format                         */
    int ok;            /* 1: the routine came back with K clear                 */
    uint32_t w1;       /* W1: the bytes read, or with K the character           */
    const char *shown; /* OUTPUT(1,'E16.9',x) of the value, or NULL with K      */
} in_row;

/*
 * What the real programs printed (tests/oracle/real RX20 with 'F12.2' and 'F40.0', RX21,
 * RX22; the lines typed are those of tests/host/e2e_host.c). The value is printed with
 * #UTRE, with the low word of the double #INRE gave as the word behind the REAL: the real
 * OUTPUT read the same word (the eighth to tenth digits of 3.14159265 show it).
 */
static const in_row in_rows[] = {
    {"12.5", 12u, 1, 5u, " 1.250000000E+01"},
    {"-3.5", 12u, 1, 5u, "-3.500000000E+00"},
    {"  .5", 12u, 1, 5u, " 5.000000000E-01"},
    {"1.5E-3", 12u, 1, 7u, " 1.500000000E-03"},
    {"1.5E80", 12u, 1, 7u, " ***************"},
    {"1.5E-80", 12u, 1, 8u, " 0.000000000E+00"},
    {"+7.0", 12u, 1, 5u, " 7.000000000E+00"},
    {"1.5D2", 12u, 1, 6u, " 1.500000000E+02"},
    {"1.5+2", 12u, 1, 6u, " 1.500000000E+02"},
    {"1234567.8901", 12u, 1, 13u, " 1.234567890E+06"},
    {"3.14159265", 12u, 1, 11u, " 3.141592650E+00"},
    {"-0.0", 12u, 1, 5u, " 0.000000000E+00"},
    {"0.12345678901234567890123", 40u, 1, 26u, " 1.234567890E-01"},
    {"12345678901234567890.5", 40u, 1, 23u, " 1.234567890E+17"},
    {"1.5E3  ", 40u, 1, 8u, " ***************"},
    {"  -2.5E+1", 40u, 1, 10u, "-2.500000000E+01"},
    {"abc", 12u, 0, 98u, NULL},   /* RX21: K, W1 = 'b', the character 073F stopped at */
    {"12.5x", 12u, 0, 0xFFFFFFFFu, NULL}, /* RX22: K, W1 = -1 (the carriage return) */
};

static void test_input(void)
{
    size_t i;
    char line[64];
    for (i = 0; i < sizeof in_rows / sizeof in_rows[0]; i++)
    {
        const in_row *r = &in_rows[i];
        uint32_t hi = 0u;
        uint32_t lo = 0u;
        uint32_t w1 = 0u;
        int got;
        snprintf(line, sizeof line, "%s\r", r->line);
        feed = line;
        got = planc_real_in(1u, r->width, feed_byte, &hi, &lo, &w1);
        CHECK(got == r->ok);
        CHECK(w1 == r->w1);
        if (got != r->ok || w1 != r->w1)
        {
            printf("  #INRE of \"%s\": gave %d, W1 %u; the real routine %d, W1 %u\n", r->line,
                   got, (unsigned)w1, r->ok, (unsigned)r->w1);
        }
        if (r->shown != NULL && got == 1)
        {
            const char *s = out_real("E16.9", hi, lo);
            CHECK(strcmp(s, r->shown) == 0);
            if (strcmp(s, r->shown) != 0)
            {
                printf("  #INRE of \"%s\": %08X %08X prints \"%s\", the real program \"%s\"\n",
                       r->line, (unsigned)hi, (unsigned)lo, s, r->shown);
            }
        }
    }
}

/* The REAL8 entry points the C emitter calls (planc_d_*, planc_ld8, planc_st8). The words
 * are worked out by hand from the manual: 7.2.6 (sign bit 63, exponent field bits 62..54
 * with bias 256, 54 stored mantissa bits behind an implicit 1, value 0.1m * 2**(e-256)),
 * 7.2.7 (rounding), 15.2 (CONV not rounded), 15.3 (CONR rounded). */
static void test_double_forms(void)
{
    const uint64_t one = UINT64_C(0x4040000000000000);   /* 1.0 = 0.5 * 2**1: field 257 */
    const uint64_t two = UINT64_C(0x4080000000000000);   /* 2.0: field 258 */
    const uint64_t three = UINT64_C(0x40A0000000000000); /* 3.0 = 0.11b * 2**2 */
    const uint64_t m_one = UINT64_C(0xC040000000000000); /* -1.0: the sign bit */
    /* 1/3 = 0.1010...b * 2**-1: field 255; the 55 significant bits end on a 1 and the
     * bit after them is 0, so 7.2.7 adds nothing: stored bits 0101...01 (54 bits) */
    const uint64_t third = UINT64_C(0x3FD5555555555555);
    uint8_t bytes[8];
    int i;

    /* W DCONV, H DCONV, BY DCONV: the operand read with its sign (15.2) */
    CHECK(planc_d_from_int(4, 1u) == one);
    CHECK(planc_d_from_int(4, 3u) == three);
    CHECK(planc_d_from_int(4, 0xFFFFFFFFu) == m_one);
    CHECK(planc_d_from_int(1, 0xFFu) == m_one);   /* a byte 0xFF is -1 */
    CHECK(planc_d_from_int(2, 0xFFFFu) == m_one); /* a halfword 0xFFFF is -1 */
    CHECK(planc_d_from_int(4, 0u) == 0u);
    /* 2**31 - 1 has 31 significant bits: exact in the 55 of the double (field 256 + 31) */
    CHECK(planc_d_from_int(4, 0x7FFFFFFFu) ==
          ((UINT64_C(287) << 54) | (UINT64_C(0x3FFFFFFF) << 24)));

    /* the four operations, NEG, ABS, the compare */
    CHECK(planc_d_add(one, one) == two);
    CHECK(planc_d_sub(three, one) == two);
    CHECK(planc_d_sub(one, three) == (two | (UINT64_C(1) << 63)));
    CHECK(planc_d_mul(one, three) == three);
    CHECK(planc_d_div(one, three) == third);
    CHECK(planc_d_neg(one) == m_one);
    CHECK(planc_d_abs(m_one) == one);
    CHECK(planc_d_cmp(one, three) < 0);
    CHECK(planc_d_cmp(three, one) > 0);
    CHECK(planc_d_cmp(m_one, one) < 0);
    CHECK(planc_d_cmp(one, one) == 0);

    /* D WCONV: the fraction dropped */
    CHECK(planc_d_to_int(4, three) == 3u);
    CHECK(planc_d_to_int(4, m_one) == 0xFFFFFFFFu);
    CHECK(planc_d_to_int(2, m_one) == 0xFFFFu); /* the register cut to the halfword */
    CHECK(planc_d_to_int(4, third) == 0u);

    /* F DCONV: exact; the single 1.0 is 0x40400000 (field 257 at bit 22) */
    CHECK(planc_d_from_f(0x40400000u) == one);
    CHECK(planc_d_from_f(0x3FD55555u) == UINT64_C(0x3FD5555500000000));

    /* D FCONR of 1/3: 23 significant bits end on a 1 (s23), the bit after (s24) is 0, so
     * 7.2.7 adds nothing: 0x3FD55555. nd500x gave 0x3FD55556 here until 2026-11-23 (BUGS.md
     * H21 item 5); fixed to the manual, it gives 0x3FD55555 and ch17/T1708 prints
     * 0.3333333135. */
    CHECK(planc_d_to_f(third) == 0x3FD55555u);
    CHECK(planc_d_to_f(one) == 0x40400000u);

    /* a REAL8 in memory: eight bytes, the high word (sign, exponent) first */
    planc_st8(area + 1000u, third);
    for (i = 0; i < 8; i++)
    {
        bytes[i] = (uint8_t)planc_ld1(area + 1000u + (uint32_t)i);
    }
    CHECK(bytes[0] == 0x3Fu && bytes[1] == 0xD5u && bytes[2] == 0x55u && bytes[7] == 0x55u);
    CHECK(planc_ld4(area + 1000u) == 0x3FD55555u);
    CHECK(planc_ld8(area + 1000u) == third);
}

/* F AXI (planc_f_axi): the cases ND5 12.1 settles whatever the order of the products; the
 * others stop the program and are not called here */
static void test_power(void)
{
    uint32_t three = planc_f_from_int(4, 3);
    uint32_t two = planc_f_from_int(4, 2);
    uint32_t one = planc_f_from_int(4, 1);
    CHECK(planc_f_axi(three, 0) == one);
    CHECK(planc_f_axi(0u, 0) == one);
    CHECK(planc_f_axi(0u, 5) == 0u);
    CHECK(planc_f_axi(three, 1) == three);
    CHECK(planc_f_axi(three, 2) == planc_f_from_int(4, 9));
    CHECK(planc_f_axi(three, 3) == planc_f_from_int(4, 27));
    CHECK(planc_f_axi(planc_f_neg(three), 3) == planc_f_from_int(4, (uint32_t)-27));
    CHECK(planc_f_axi(planc_f_neg(three), 2) == planc_f_from_int(4, 9));
    CHECK(planc_f_axi(three, 14) == planc_f_from_int(4, 4782969)); /* 3**14 < 2**23 */
    CHECK(planc_f_axi(two, -3) == planc_f_div(one, planc_f_from_int(4, 8)));
    CHECK(planc_f_axi(planc_f_div(one, two), 4) == planc_f_div(one, planc_f_from_int(4, 16)));
    CHECK(planc_f_axi(planc_f_div(three, two), 2) ==
          planc_f_div(planc_f_from_int(4, 9), planc_f_from_int(4, 4)));
    CHECK(planc_f_axi(two, 120) == planc_f_mul(planc_f_axi(two, 60), planc_f_axi(two, 60)));
}

/* D AXI, r ** n on a REAL8: the same cases the manual settles as for F AXI (ND5 12.1: n = 0
 * gives one; an exact power has no rounding in any order of the products), with the 55
 * significant bits of the double (7.2.6) in place of the 23 of the single. The expected
 * values are made with D MUL and D DIV of exact operands, which round nothing either. */
static void test_power_double(void)
{
    uint64_t three = planc_d_from_int(4, 3);
    uint64_t two = planc_d_from_int(4, 2);
    uint64_t one = planc_d_from_int(4, 1);
    uint64_t p17 = planc_d_from_int(4, 129140163u); /* 3**17 */
    CHECK(planc_d_axi(three, 0) == one);
    CHECK(planc_d_axi(0u, 0) == one);
    CHECK(planc_d_axi(0u, 5) == 0u);
    CHECK(planc_d_axi(three, 1) == three);
    CHECK(planc_d_axi(three, 2) == planc_d_from_int(4, 9));
    CHECK(planc_d_axi(three, 3) == planc_d_from_int(4, 27));
    CHECK(planc_d_axi(planc_d_neg(three), 3) == planc_d_from_int(4, (uint32_t)-27));
    CHECK(planc_d_axi(planc_d_neg(three), 2) == planc_d_from_int(4, 9));
    /* 3**20 and 3**34 need more than the 23 bits of the single, and fit the 55 of the double */
    CHECK(planc_d_axi(three, 20) == planc_d_mul(p17, planc_d_from_int(4, 27)));
    CHECK(planc_d_axi(three, 34) == planc_d_mul(p17, p17));
    CHECK(planc_d_axi(two, -3) == planc_d_div(one, planc_d_from_int(4, 8)));
    CHECK(planc_d_axi(planc_d_div(one, two), 4) == planc_d_div(one, planc_d_from_int(4, 16)));
    /* 1.5 ** 2 = 2.25, the power of RD59 */
    CHECK(planc_d_axi(planc_d_div(three, two), 2) ==
          planc_d_div(planc_d_from_int(4, 9), planc_d_from_int(4, 4)));
    CHECK(planc_d_axi(two, 120) == planc_d_mul(planc_d_axi(two, 60), planc_d_axi(two, 60)));
}

/* The edges between the ND-500 float and IEEE (src/planc/runtime/planc_real_ieee.inc), built in both
 * choices of the REAL switch. */
static void test_ieee_edges(void)
{
    int ok;
    uint64_t nd;
    /* 1.0 is 0.5 * 2**1: exponent field 257 (7.2.5); IEEE 1.0f is 3F800000 */
    CHECK(planc_real_ieee_f_of_nd(0x40400000u, 0, &ok) == 0x3F800000u && ok);
    CHECK(planc_real_ieee_f_of_nd(planc_fx_from_int(-5, 0, 0), 0, &ok) == 0xC0A00000u && ok);
    /* an exponent field of 0 is zero whatever the mantissa says (7.2.5) */
    CHECK(planc_real_ieee_f_of_nd(0x0012345u, 0, &ok) == 0u && ok);
    /* 2**254 does not fit an IEEE single */
    CHECK(planc_real_ieee_f_of_nd(0x7FC00000u, 0, &ok) == 0u && !ok);
    /* rounded once to nearest even at 24 bits: 2**24 + 1 -> 2**24, 2**24 + 3 -> 2**24 + 4 */
    CHECK(planc_real_ieee_f_of_nd(planc_fx_from_int(16777217, 1, 0), 1, &ok) == 0x4B800000u && ok);
    CHECK(planc_real_ieee_f_of_nd(planc_fx_from_int(16777219, 1, 0), 1, &ok) == 0x4B800002u && ok);
    CHECK(planc_real_ieee_d_of_nd(planc_fx_from_int(1, 1, 0), 1, &ok) ==
              UINT64_C(0x3FF0000000000000) &&
          ok);
    /* IEEE double -> ND double, exact */
    CHECK(planc_real_nd_of_ieee_d(UINT64_C(0x3FF0000000000000), &nd) &&
          nd == planc_fx_from_int(1, 1, 0));
    CHECK(planc_real_nd_of_ieee_d(UINT64_C(0xC004000000000000), &nd) &&
          planc_fx_cmp(nd, planc_fx_div(planc_fx_from_int(-5, 1, 0), planc_fx_from_int(2, 1, 0), 1),
                       1) == 0);
    CHECK(planc_real_nd_of_ieee_d(UINT64_C(0x3FB999999999999A), &nd) &&
          planc_real_ieee_d_of_nd(nd, 1, &ok) == UINT64_C(0x3FB999999999999A) && ok);
    CHECK(!planc_real_nd_of_ieee_d(UINT64_C(0x7FF0000000000000), &nd)); /* infinity */
    CHECK(!planc_real_nd_of_ieee_d(UINT64_C(0x7FF8000000000000), &nd)); /* NaN */
    CHECK(!planc_real_nd_of_ieee_d(UINT64_C(0x52B0000000000000), &nd)); /* 2**300 */
    CHECK(planc_real_nd_of_ieee_d(UINT64_C(0x8000000000000000), &nd) &&
          nd == (UINT64_C(1) << 63)); /* minus zero */
}

int main(void)
{
    planc_start();
    planc_terminal_sink(catch_byte);
    area = planc_place(8192u);
    test_manual();
    test_power();
    test_power_double();
    test_output();
    test_input();
    test_measured_rows();
    test_conversions();
    test_against_reference();
    test_double_forms();
    test_ieee_edges();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
