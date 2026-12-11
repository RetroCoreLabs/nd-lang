/*
 * planc_real.c - the floating point arithmetic of the ND-500, on its own format.
 *
 * NOT THE HOST'S FLOAT. The ND-500 single (REAL) is a sign, a 9-bit exponent with bias 256
 * and a 22-bit stored mantissa with an implicit bit in front (manual ND-05.009.4, 7.2.5); the
 * double is the same with 54 stored bits (7.2.6). The mantissa has 23 or 55 significant bits
 * where IEEE has 24 or 53, the exponent range is different, and the rounding is the rule of
 * 7.2.7. A host float cannot give these results, so nothing in this file uses one. Every
 * operation forms the exact result as a whole number times a power of two, and rounds ONCE.
 *
 * THE RULES (all from the manual)
 *   7.2.5, 7.2.6  value = S * 2**e * M, e = exponent field - 256, 0.5 <= M < 1. "An operand
 *                 with exponent = 0 is treated as exactly zero, with no respect to the sign
 *                 nor the mantissa."
 *   7.2.7         L the last kept bit, G the bit after it, St the OR of all bits behind G:
 *                 "if G=1 and (St=1 or L=1) then add one to the least significant bit of
 *                 mantissa" (Figure 20). Bits beyond G are otherwise ignored.
 *   6.5.1         floating overflow stores "the largest possible floating point value ...
 *                 with the sign of the result"; floating underflow stores zero with the sign
 *                 of the result (a "minus zero" is then all bits zero but the sign bit).
 *                 A division by zero leaves the largest value with the sign of the dividend,
 *                 and zero for a zero dividend. No trap is enabled in a PLANC program
 *                 (docs/measurements/nd500-traps-2026-10-11.md), so the value is what stays.
 *   15.2          CONV "is not rounded": a word to a float keeps the top 23 (55) significant
 *                 bits and drops the rest; a float to a word drops the fraction (towards
 *                 zero). 15.3 CONR rounds by 7.2.7.
 *
 * The integers behind the exact results are held in six 32-bit limbs (192 bits), enough for
 * a 55-bit by 55-bit product and for 55 bits shifted by the largest exponent distance that
 * can still change a sum. The code is written for C99 without a 128-bit type.
 */
#include "planc_rt.h"

#define LIMBS 6u

/* An unsigned integer of 192 bits, least significant limb first. */
typedef struct
{
    uint32_t w[LIMBS];
} big;

static big big_from(uint64_t v)
{
    big r;
    unsigned i;
    for (i = 0; i < LIMBS; i++)
    {
        r.w[i] = 0u;
    }
    r.w[0] = (uint32_t)(v & 0xFFFFFFFFu);
    r.w[1] = (uint32_t)(v >> 32);
    return r;
}

static int big_is_zero(const big *a)
{
    unsigned i;
    for (i = 0; i < LIMBS; i++)
    {
        if (a->w[i] != 0u)
        {
            return 0;
        }
    }
    return 1;
}

static int big_bit(const big *a, unsigned n)
{
    return (int)((a->w[n / 32u] >> (n % 32u)) & 1u);
}

/* The number of bits up to and including the highest one bit; 0 for zero. */
static unsigned big_len(const big *a)
{
    unsigned i = LIMBS;
    while (i > 0u)
    {
        i--;
        if (a->w[i] != 0u)
        {
            unsigned n = 32u;
            uint32_t v = a->w[i];
            while ((v & 0x80000000u) == 0u)
            {
                v <<= 1;
                n--;
            }
            return i * 32u + n;
        }
    }
    return 0u;
}

/* Is any of the lowest n bits one? */
static int big_low_set(const big *a, unsigned n)
{
    unsigned i;
    for (i = 0; i < n; i++)
    {
        if (big_bit(a, i))
        {
            return 1;
        }
    }
    return 0;
}

static big big_shl(const big *a, unsigned n)
{
    big r = big_from(0u);
    unsigned limb = n / 32u;
    unsigned bits = n % 32u;
    unsigned i;
    for (i = LIMBS; i > limb; i--)
    {
        uint32_t v = a->w[i - 1u - limb] << bits;
        if (bits != 0u && i - 1u - limb > 0u)
        {
            v |= a->w[i - 2u - limb] >> (32u - bits);
        }
        r.w[i - 1u] = v;
    }
    return r;
}

static big big_shr(const big *a, unsigned n)
{
    big r = big_from(0u);
    unsigned limb = n / 32u;
    unsigned bits = n % 32u;
    unsigned i;
    for (i = 0; i + limb < LIMBS; i++)
    {
        uint32_t v = a->w[i + limb] >> bits;
        if (bits != 0u && i + limb + 1u < LIMBS)
        {
            v |= a->w[i + limb + 1u] << (32u - bits);
        }
        r.w[i] = v;
    }
    return r;
}

static big big_add(const big *a, const big *b)
{
    big r;
    uint64_t carry = 0u;
    unsigned i;
    for (i = 0; i < LIMBS; i++)
    {
        uint64_t s = (uint64_t)a->w[i] + b->w[i] + carry;
        r.w[i] = (uint32_t)(s & 0xFFFFFFFFu);
        carry = s >> 32;
    }
    return r;
}

/* a - b, for a >= b. */
static big big_sub(const big *a, const big *b)
{
    big r;
    uint64_t borrow = 0u;
    unsigned i;
    for (i = 0; i < LIMBS; i++)
    {
        uint64_t d = (uint64_t)a->w[i] - b->w[i] - borrow;
        r.w[i] = (uint32_t)(d & 0xFFFFFFFFu);
        borrow = (d >> 32) & 1u;
    }
    return r;
}

static int big_cmp(const big *a, const big *b)
{
    unsigned i = LIMBS;
    while (i > 0u)
    {
        i--;
        if (a->w[i] != b->w[i])
        {
            return a->w[i] > b->w[i] ? 1 : -1;
        }
    }
    return 0;
}

/* a * b for two numbers of up to 64 bits, in 32-bit pieces. */
static big big_mul(uint64_t a, uint64_t b)
{
    uint32_t x[2];
    uint32_t y[2];
    big r = big_from(0u);
    unsigned i;
    unsigned j;
    x[0] = (uint32_t)(a & 0xFFFFFFFFu);
    x[1] = (uint32_t)(a >> 32);
    y[0] = (uint32_t)(b & 0xFFFFFFFFu);
    y[1] = (uint32_t)(b >> 32);
    for (i = 0; i < 2u; i++)
    {
        uint64_t carry = 0u;
        for (j = 0; j < 2u; j++)
        {
            uint64_t t = (uint64_t)x[i] * y[j] + r.w[i + j] + carry;
            r.w[i + j] = (uint32_t)(t & 0xFFFFFFFFu);
            carry = t >> 32;
        }
        r.w[i + 2u] += (uint32_t)carry;
    }
    return r;
}

/* num / d, d of up to 56 bits and not zero: one quotient bit a step. *rem is the rest. */
static big big_div(const big *num, uint64_t d, uint64_t *rem)
{
    big q = big_from(0u);
    uint64_t r = 0u;
    unsigned n = big_len(num);
    while (n > 0u)
    {
        n--;
        r = (r << 1) | (uint64_t)big_bit(num, n);
        if (r >= d)
        {
            r -= d;
            q.w[n / 32u] |= (uint32_t)1u << (n % 32u);
        }
    }
    *rem = r;
    return q;
}

/* ---- the format -------------------------------------------------------------------------- */

static unsigned mant_bits(int dbl)
{
    return dbl ? 54u : 22u;
}

/* The largest value: exponent field 511, every mantissa bit set (6.5.1). */
static uint64_t largest(int neg, int dbl)
{
    unsigned mb = mant_bits(dbl);
    uint64_t sign = neg ? (UINT64_C(1) << (mb + 9u)) : 0u;
    return sign | (UINT64_C(511) << mb) | ((UINT64_C(1) << mb) - 1u);
}

/* Bits into sign, significand (0 for the exponent field 0) and the power of two it is
 * multiplied by: value = +/- sig * 2**scale. */
static void unpack(uint64_t bits, int dbl, int *neg, uint64_t *sig, int *scale)
{
    unsigned mb = mant_bits(dbl);
    unsigned ex = (unsigned)((bits >> mb) & 0x1FFu);
    *neg = (int)((bits >> (mb + 9u)) & 1u);
    if (ex == 0u)
    {
        *sig = 0u;
        *scale = 0;
        return;
    }
    *sig = (UINT64_C(1) << mb) | (bits & ((UINT64_C(1) << mb) - 1u));
    *scale = (int)ex - 256 - (int)(mb + 1u);
}

/*
 * (-1)**neg * mag * 2**scale to bits, rounded by 7.2.7. `sticky` says that bits below mag
 * (a division with a rest) are not zero. `round` 0 cuts instead (the CONV instructions).
 */
static uint64_t pack(int neg, const big *mag, int scale, int sticky, int dbl, int round)
{
    unsigned mb = mant_bits(dbl);
    unsigned keep = mb + 1u;
    uint64_t sign = neg ? (UINT64_C(1) << (mb + 9u)) : 0u;
    unsigned len = big_len(mag);
    big q;
    int shift;
    int exponent;
    uint64_t sig;

    if (len == 0u)
    {
        return 0u;
    }
    shift = (int)len - (int)keep;
    if (shift > 0)
    {
        int g = big_bit(mag, (unsigned)shift - 1u);
        int st = sticky || big_low_set(mag, (unsigned)shift - 1u);
        q = big_shr(mag, (unsigned)shift);
        sig = (uint64_t)q.w[0] | ((uint64_t)q.w[1] << 32);
        if (round && g && (st || (sig & 1u)))
        {
            sig++;
            if (sig >> keep)
            {
                sig >>= 1;
                shift++;
            }
        }
    }
    else
    {
        q = big_shl(mag, (unsigned)(-shift));
        sig = (uint64_t)q.w[0] | ((uint64_t)q.w[1] << 32);
    }
    exponent = scale + shift + (int)keep + 256;
    if (exponent > 511)
    {
        return largest(neg, dbl);
    }
    if (exponent < 1)
    {
        return sign;
    }
    return sign | ((uint64_t)exponent << mb) | (sig & ((UINT64_C(1) << mb) - 1u));
}

/* ---- the four operations ----------------------------------------------------------------- */

static uint64_t add_signed(uint64_t a, uint64_t b, int negate_b, int dbl)
{
    int na;
    int nb;
    uint64_t sa;
    uint64_t sb;
    int xa;
    int xb;
    big va;
    big vb;
    big m;
    int neg;
    int d;
    int sticky = 0;

    unpack(a, dbl, &na, &sa, &xa);
    unpack(b, dbl, &nb, &sb, &xb);
    nb = nb != negate_b;
    if (sa == 0u)
    {
        va = big_from(sb);
        return sb == 0u ? 0u : pack(nb, &va, xb, 0, dbl, 1);
    }
    if (sb == 0u)
    {
        va = big_from(sa);
        return pack(na, &va, xa, 0, dbl, 1);
    }
    if (xb > xa)
    {
        int t = na;
        uint64_t ts = sa;
        int tx = xa;
        na = nb;
        nb = t;
        sa = sb;
        sb = ts;
        xa = xb;
        xb = tx;
    }
    d = xa - xb;
    if (d > 64)
    {
        /* b lies wholly below a: it can only set the sticky bit */
        sticky = 1;
        sb = 0u;
        d = 64;
    }
    /* two spare bits below b, so a b that was shifted out still leaves G and St */
    va = big_from(sa);
    va = big_shl(&va, (unsigned)d + 2u);
    vb = big_from(sb);
    vb = big_shl(&vb, 2u);
    if (sticky)
    {
        vb = big_from(1u);
    }
    if (na == nb)
    {
        m = big_add(&va, &vb);
        neg = na;
    }
    else if (big_cmp(&va, &vb) >= 0)
    {
        m = big_sub(&va, &vb);
        neg = na;
    }
    else
    {
        m = big_sub(&vb, &va);
        neg = nb;
    }
    if (big_is_zero(&m))
    {
        return 0u;
    }
    return pack(neg, &m, xa - d - 2, 0, dbl, 1);
}

uint64_t planc_fx_add(uint64_t a, uint64_t b, int dbl)
{
    return add_signed(a, b, 0, dbl);
}

uint64_t planc_fx_sub(uint64_t a, uint64_t b, int dbl)
{
    return add_signed(a, b, 1, dbl);
}

uint64_t planc_fx_mul(uint64_t a, uint64_t b, int dbl)
{
    int na;
    int nb;
    uint64_t sa;
    uint64_t sb;
    int xa;
    int xb;
    big p;
    unpack(a, dbl, &na, &sa, &xa);
    unpack(b, dbl, &nb, &sb, &xb);
    if (sa == 0u || sb == 0u)
    {
        return 0u;
    }
    p = big_mul(sa, sb);
    return pack(na != nb, &p, xa + xb, 0, dbl, 1);
}

uint64_t planc_fx_div(uint64_t a, uint64_t b, int dbl)
{
    int na;
    int nb;
    uint64_t sa;
    uint64_t sb;
    int xa;
    int xb;
    unsigned k;
    big num;
    big q;
    uint64_t rem;
    unpack(a, dbl, &na, &sa, &xa);
    unpack(b, dbl, &nb, &sb, &xb);
    if (sb == 0u)
    {
        /* 6.5.1, DZ: the largest value with the sign of the dividend; 0 / 0 is 0 */
        return sa == 0u ? 0u : largest(na, dbl);
    }
    if (sa == 0u)
    {
        return 0u;
    }
    /* sa / sb lies between 1/2 and 2, so mant+4 extra bits give a quotient of at least
     * mant+3 bits: the kept bits, G, and a rest that decides St */
    k = mant_bits(dbl) + 4u;
    num = big_from(sa);
    num = big_shl(&num, k);
    q = big_div(&num, sb, &rem);
    return pack(na != nb, &q, xa - xb - (int)k, rem != 0u, dbl, 1);
}

/* ---- sign, comparison, conversions ------------------------------------------------------- */

uint64_t planc_fx_neg(uint64_t a, int dbl)
{
    unsigned mb = mant_bits(dbl);
    int neg;
    uint64_t sig;
    int scale;
    unpack(a, dbl, &neg, &sig, &scale);
    if (sig == 0u)
    {
        return 0u; /* the exponent field 0 is zero whatever the rest holds (7.2.5) */
    }
    return a ^ (UINT64_C(1) << (mb + 9u));
}

uint64_t planc_fx_abs(uint64_t a, int dbl)
{
    unsigned mb = mant_bits(dbl);
    int neg;
    uint64_t sig;
    int scale;
    unpack(a, dbl, &neg, &sig, &scale);
    if (sig == 0u)
    {
        return 0u;
    }
    return a & ~(UINT64_C(1) << (mb + 9u));
}

int planc_fx_cmp(uint64_t a, uint64_t b, int dbl)
{
    int na;
    int nb;
    uint64_t sa;
    uint64_t sb;
    int xa;
    int xb;
    int mag;
    unpack(a, dbl, &na, &sa, &xa);
    unpack(b, dbl, &nb, &sb, &xb);
    if (sa == 0u && sb == 0u)
    {
        return 0;
    }
    if (sa == 0u)
    {
        return nb ? 1 : -1;
    }
    if (sb == 0u)
    {
        return na ? -1 : 1;
    }
    if (na != nb)
    {
        return na ? -1 : 1;
    }
    /* same sign: the exponent field, then the stored mantissa, as unsigned numbers */
    {
        unsigned mb = mant_bits(dbl);
        uint64_t ma = a & ((UINT64_C(1) << (mb + 9u)) - 1u);
        uint64_t mbits = b & ((UINT64_C(1) << (mb + 9u)) - 1u);
        mag = ma == mbits ? 0 : (ma > mbits ? 1 : -1);
    }
    return na ? -mag : mag;
}

uint64_t planc_fx_from_int(int32_t v, int dbl, int round)
{
    big m;
    int neg = v < 0;
    uint32_t mag = neg ? 0u - (uint32_t)v : (uint32_t)v;
    if (mag == 0u)
    {
        return 0u;
    }
    m = big_from(mag);
    return pack(neg, &m, 0, 0, dbl, round);
}

/* A float as a whole number with the fraction dropped; *over is set when it does not fit
 * 32 bits with a sign. The value then is the low 32 bits of the whole number. */
uint32_t planc_fx_to_int(uint64_t a, int dbl, int *over)
{
    int neg;
    uint64_t sig;
    int scale;
    big m;
    uint32_t low;
    unpack(a, dbl, &neg, &sig, &scale);
    *over = 0;
    if (sig == 0u)
    {
        return 0u;
    }
    m = big_from(sig);
    if (scale >= 0)
    {
        if (scale > 100)
        {
            *over = 1;
            return 0u;
        }
        m = big_shl(&m, (unsigned)scale);
    }
    else if (-scale >= 128)
    {
        return 0u;
    }
    else
    {
        m = big_shr(&m, (unsigned)(-scale));
    }
    low = m.w[0];
    if (big_len(&m) > 32u || (!neg && low > 0x7FFFFFFFu) || (neg && low > 0x80000000u))
    {
        *over = 1;
    }
    return neg ? 0u - low : low;
}

uint64_t planc_fx_to_double(uint32_t f)
{
    int neg;
    uint64_t sig;
    int scale;
    big m;
    unpack(f, 0, &neg, &sig, &scale);
    if (sig == 0u)
    {
        return 0u;
    }
    m = big_from(sig);
    return pack(neg, &m, scale, 0, 1, 1);
}

uint32_t planc_fx_to_float(uint64_t d, int round)
{
    int neg;
    uint64_t sig;
    int scale;
    big m;
    unpack(d, 1, &neg, &sig, &scale);
    if (sig == 0u)
    {
        return 0u;
    }
    m = big_from(sig);
    return (uint32_t)pack(neg, &m, scale, 0, 0, round);
}

#if !defined(PLANC_REAL_IEEE) /* the ND-exact forms; planc_real_ieee.inc has the IEEE ones */

/* ---- the single, as the compiled code calls it ------------------------------------------- */

uint32_t planc_f_add(uint32_t a, uint32_t b)
{
    return (uint32_t)planc_fx_add(a, b, 0);
}

uint32_t planc_f_sub(uint32_t a, uint32_t b)
{
    return (uint32_t)planc_fx_sub(a, b, 0);
}

uint32_t planc_f_mul(uint32_t a, uint32_t b)
{
    return (uint32_t)planc_fx_mul(a, b, 0);
}

uint32_t planc_f_div(uint32_t a, uint32_t b)
{
    return (uint32_t)planc_fx_div(a, b, 0);
}

uint32_t planc_f_neg(uint32_t a)
{
    return (uint32_t)planc_fx_neg(a, 0);
}

uint32_t planc_f_abs(uint32_t a)
{
    return (uint32_t)planc_fx_abs(a, 0);
}

int planc_f_cmp(uint32_t a, uint32_t b)
{
    return planc_fx_cmp(a, b, 0);
}

uint32_t planc_f_from_int(int size, uint32_t v)
{
    int32_t s = size == 1 ? planc_s1(v) : size == 2 ? planc_s2(v) : planc_s4(v);
    return (uint32_t)planc_fx_from_int(s, 0, 0);
}

uint32_t planc_f_to_int(int size, uint32_t f)
{
    int over;
    uint32_t v = planc_fx_to_int(f, 0, &over);
    int32_t s = (int32_t)v;
    if (over || (size == 1 && (s < -128 || s > 127)) || (size == 2 && (s < -32768 || s > 32767)))
    {
        /* 15.2: "Conversion from float to integer may also cause integer overflow", and no
         * value is named. nd500x leaves the low bits for a small excess and the largest or
         * smallest word for a large one; that is the emulator's choice, not the manual's,
         * so the program stops here rather than print a value nobody has shown to be the
         * machine's (BUGS.md H21). */
        planc_stop("r CONVERT INTEGER: the REAL does not fit the INTEGER (ND5 15.2 gives no "
                   "value for the overflow; BUGS.md H21)");
    }
    return size == 1 ? planc_z1(v) : size == 2 ? planc_z2(v) : v;
}

/* ---- the double (REAL8), as the compiled code calls it: the D instructions --------------
 * The same routines with dbl 1: 55 significant bits, rounded by 7.2.7 (ND-05.009.4 7.2.6,
 * 7.2.7). The 64-bit word is the value; no host double is used (it has 53 bits). */

uint64_t planc_d_add(uint64_t a, uint64_t b)
{
    return planc_fx_add(a, b, 1);
}

uint64_t planc_d_sub(uint64_t a, uint64_t b)
{
    return planc_fx_sub(a, b, 1);
}

uint64_t planc_d_mul(uint64_t a, uint64_t b)
{
    return planc_fx_mul(a, b, 1);
}

uint64_t planc_d_div(uint64_t a, uint64_t b)
{
    return planc_fx_div(a, b, 1);
}

uint64_t planc_d_neg(uint64_t a)
{
    return planc_fx_neg(a, 1);
}

uint64_t planc_d_abs(uint64_t a)
{
    return planc_fx_abs(a, 1);
}

int planc_d_cmp(uint64_t a, uint64_t b)
{
    return planc_fx_cmp(a, b, 1);
}

/* W DCONV, H DCONV, BY DCONV (15.2: CONV is not rounded; a 32-bit number has at most 32
 * significant bits and the double keeps 55, so nothing is dropped). */
uint64_t planc_d_from_int(int size, uint32_t v)
{
    int32_t s = size == 1 ? planc_s1(v) : size == 2 ? planc_s2(v) : planc_s4(v);
    return planc_fx_from_int(s, 1, 0);
}

/* D WCONV, D HCONV, D BYCONV: the fraction dropped (15.2). */
uint32_t planc_d_to_int(int size, uint64_t d)
{
    int over;
    uint32_t v = planc_fx_to_int(d, 1, &over);
    int32_t s = (int32_t)v;
    if (over || (size == 1 && (s < -128 || s > 127)) || (size == 2 && (s < -32768 || s > 32767)))
    {
        /* 15.2 names no value for the integer overflow of a conversion (as planc_f_to_int;
         * BUGS.md H21 item 4) */
        planc_stop("d CONVERT INTEGER: the REAL8 does not fit the INTEGER (ND5 15.2 gives no "
                   "value for the overflow; BUGS.md H21)");
    }
    return size == 1 ? planc_z1(v) : size == 2 ? planc_z2(v) : v;
}

/* F DCONV: exact, the 23 significant bits fit the 55 (15.2). */
uint64_t planc_d_from_f(uint32_t f)
{
    return planc_fx_to_double(f);
}

/* D FCONR: rounded by 7.2.7 (15.3: CONR rounds). nd500x rounds at the bit after the 24th
 * significant bit instead (BUGS.md H21 item 5: 26 of 120 measured rows differ); this
 * follows the manual. */
uint32_t planc_d_to_f(uint64_t d)
{
    return planc_fx_to_float(d, 1);
}

/*
 * F AXI and D AXI: r ** n, n a whole number with its sign (ND-05.009.4 12.1).
 *
 * The manual says what the result is, not how the machine multiplies (BUGS.md H21 item 2):
 * powers by repeated multiplication, by squaring, in single or in double, differ in the last
 * bit once a product has to be rounded. So this gives a value only where the manual settles
 * it whatever the order of the products:
 *   - n = 0: one (12.1 "When <i> is zero, the result is one");
 *   - r = 0 and n above 0: zero (every product with a zero factor is zero, 6.5.1);
 *   - r ** n exact: the significand of r with its low zero bits taken off, raised to |n|,
 *     fits the significant bits of r's format (23 for the single, 55 for the double, 7.2.6),
 *     and for n below 0 that significand is 1 (r a power of two). Then every partial product
 *     of any order is exact too (each is r ** k with k at most |n|, so it fits the format
 *     and any wider one the machine may work in), no step rounds, and the 7.2.7 rounding of
 *     the end leaves the exact value. The exponent of r ** (2 ** b), b the number of bits of
 *     |n|, must lie inside the range, so that no square the machine may form overflows or
 *     underflows either.
 * Every other case stops the program by name rather than print a value nobody has shown
 * to be the machine's: r = 0 with n below 0 (12.1 says IOV and the largest number; the
 * host does not carry the IOV trap), and a power that needs rounding.
 */
static uint64_t axi_exact(uint64_t a, int32_t n, int dbl)
{
    unsigned keep = mant_bits(dbl) + 1u; /* significant bits: 23 or 55 */
    int neg;
    uint64_t sig;
    int scale;
    uint64_t odd;
    uint64_t p;
    uint64_t k;
    uint64_t left;
    int64_t e;
    int bits;
    big m;
    if (n == 0)
    {
        return dbl ? planc_d_from_int(4, 1u) : planc_f_from_int(4, 1u);
    }
    unpack(a, dbl, &neg, &sig, &scale);
    if (sig == 0u)
    {
        if (n > 0)
        {
            return 0u;
        }
        planc_stop("r ** n: r is 0 and n is below 0 (ND5 12.1 gives IOV and the largest number; "
                   "the host does not carry the IOV trap: BUGS.md H21)");
    }
    odd = sig;
    while ((odd & 1u) == 0u)
    {
        odd >>= 1;
        scale++;
    }
    k = n < 0 ? (uint64_t)(-(int64_t)n) : (uint64_t)n;
    if (n < 0 && odd != 1u)
    {
        planc_stop("r ** n: n below 0 and r not a power of two, the result needs rounding and "
                   "the order of the products of AXI is not known (BUGS.md H21 item 2)");
    }
    if (n < 0)
    {
        scale = -scale; /* odd is 1: 1 / r is 2 ** -scale, and r ** n is (1 / r) ** |n| */
    }
    p = 1u;
    for (left = odd == 1u ? 0u : k; left; left--)
    {
        /* p and odd are both below 2 ** keep, so the product is worked out in big */
        big t = big_mul(p, odd);
        if (big_len(&t) > keep)
        {
            planc_stop("r ** n: the result needs rounding and the order of the products of AXI "
                       "is not known (BUGS.md H21 item 2)");
        }
        p = (uint64_t)t.w[0] | ((uint64_t)t.w[1] << 32);
    }
    /* r ** n = p * 2 ** e; the largest square formed is r ** (2 ** bits) */
    bits = 0;
    for (left = k; left; left >>= 1)
    {
        bits++;
    }
    e = (int64_t)scale * (int64_t)k;
    {
        /* the exponent field of r ** (2 ** bits) is scale * 2**bits + L + 256 (the sum pack
         * makes), L the length of odd ** (2 ** bits). 2 ** (bits - 1) is at most |n|, so
         * half = odd ** (2 ** (bits - 1)) is at most odd ** |n|, which passed the test above
         * (below 2 ** keep), and half * half is worked out exactly in big. The powers
         * between r and that square lie between the two in size, so both in the range keep
         * every partial product in it. */
        uint64_t half = odd;
        big sq;
        int64_t field;
        int i;
        for (i = 1; i < bits; i++)
        {
            half *= half;
        }
        sq = big_mul(half, half);
        field = ((int64_t)scale * ((int64_t)1 << bits)) + (int64_t)big_len(&sq) + 256;
        if (field > 511 || field < 1)
        {
            planc_stop(dbl ? "r ** n: a square of r leaves the range of the REAL8 (no value is "
                             "settled for it: BUGS.md H21 item 2)"
                           : "r ** n: a square of r leaves the range of the REAL (no value is "
                             "settled for it: BUGS.md H21 item 2)");
        }
    }
    m = big_from(p);
    return pack(neg && (k & 1u), &m, (int)e, 0, dbl, 1);
}

/* F AXI: r ** n on a REAL (axi_exact). */
uint32_t planc_f_axi(uint32_t a, int32_t n)
{
    return (uint32_t)axi_exact(a, n, 0);
}

/* D AXI: r ** n on a REAL8 (axi_exact); 12.1 gives D AXI the same rule as F AXI. */
uint64_t planc_d_axi(uint64_t a, int32_t n)
{
    return axi_exact(a, n, 1);
}
#endif /* !PLANC_REAL_IEEE */

/* The edges between the two formats and the IEEE forms (built with -DPLANC_REAL_IEEE). */
#include "planc_real_ieee.inc"
