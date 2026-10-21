/*
 * realnum.c - the ND-500 double and the literal routine of PLANC-500 G, on integers.
 * See realnum.h and docs/measurements/real-literals-2026-10-19.md.
 *
 * Source of the rules: manual ND-05.009.4, 7.2.5 to 7.2.7 (formats, rounding), 6.5.1 (floating
 * overflow gives the largest value, underflow zero); the order of the steps is the order of
 * the instructions of the real compiler's text routine (trace of 2026-10-19).
 */
#include "realnum.h"

#include <stddef.h>

/* ---- 128-bit arithmetic: C99 has no such type, and the host's long double is no help ---- */

typedef struct
{
    uint64_t hi;
    uint64_t lo;
} u128;

/* Number of bits up to the highest one bit (0 for 0). */
static int bitlen64(uint64_t x)
{
    int n = 0;
    while (x != 0)
    {
        n++;
        x >>= 1;
    }
    return n;
}

static int bitlen128(u128 x)
{
    return x.hi != 0 ? 64 + bitlen64(x.hi) : bitlen64(x.lo);
}

/* a * b, 64 by 64 bits, in four 32-bit pieces. */
static u128 mul64(uint64_t a, uint64_t b)
{
    uint64_t a0 = a & UINT64_C(0xFFFFFFFF);
    uint64_t a1 = a >> 32;
    uint64_t b0 = b & UINT64_C(0xFFFFFFFF);
    uint64_t b1 = b >> 32;
    uint64_t p00 = a0 * b0;
    uint64_t p01 = a0 * b1;
    uint64_t p10 = a1 * b0;
    uint64_t p11 = a1 * b1;
    uint64_t mid = (p00 >> 32) + (p01 & UINT64_C(0xFFFFFFFF)) + (p10 & UINT64_C(0xFFFFFFFF));
    u128 r;

    r.lo = (p00 & UINT64_C(0xFFFFFFFF)) | (mid << 32);
    r.hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
    return r;
}

/* x << n, n from 0 to 127 */
static u128 shl128(u128 x, unsigned n)
{
    u128 r;

    if (n == 0)
    {
        return x;
    }
    if (n >= 64)
    {
        r.hi = x.lo << (n - 64);
        r.lo = 0;
        return r;
    }
    r.hi = (x.hi << n) | (x.lo >> (64 - n));
    r.lo = x.lo << n;
    return r;
}

/* x >> n, n from 0 to 127 */
static u128 shr128(u128 x, unsigned n)
{
    u128 r;

    if (n == 0)
    {
        return x;
    }
    if (n >= 64)
    {
        r.lo = x.hi >> (n - 64);
        r.hi = 0;
        return r;
    }
    r.lo = (x.lo >> n) | (x.hi << (64 - n));
    r.hi = x.hi >> n;
    return r;
}

/* Is any of the lowest n bits of x one? */
static int low_bits_set(u128 x, unsigned n)
{
    if (n == 0)
    {
        return 0;
    }
    if (n >= 64)
    {
        uint64_t mask = n == 64 ? 0 : (UINT64_C(1) << (n - 64)) - 1;
        return x.lo != 0 || (x.hi & mask) != 0;
    }
    return (x.lo & ((UINT64_C(1) << n) - 1)) != 0;
}

static u128 u128_of(uint64_t v)
{
    u128 r;

    r.hi = 0;
    r.lo = v;
    return r;
}

/* ---- the double -------------------------------------------------------------------------- */

#define SIG_BITS 55
#define BIAS     257 /* 256 + 1: the value is (1 + frac/2^54) * 2^(exp-257), see realnum.h */

/*
 * Round m * 2^e2 (+ a sticky tail) to a 55-bit significand and make the double.
 *
 * Rule (manual 7.2.7, figure 20): L is the lowest kept bit, G the bit below it, St the OR of
 * all bits below G; "if G=1 and (St=1 or L=1) then add one". An exponent field above 511 is
 * the largest double (floating overflow, 6.5.1), one below 1 is zero (floating underflow).
 * `sticky` says that bits below m were already cut off (the division's remainder).
 */
static void pack(nd_double *r, uint8_t neg, int32_t e2, u128 m, int sticky)
{
    int shift = bitlen128(m) - SIG_BITS;
    int32_t exp;

    if (shift > 0)
    {
        int g = (int)(shr128(m, (unsigned)(shift - 1)).lo & 1u);
        int st = sticky || low_bits_set(m, (unsigned)(shift - 1));

        m = shr128(m, (unsigned)shift);
        if (g && (st || (m.lo & 1u)))
        {
            m.lo += 1u;
            if (m.lo == (UINT64_C(1) << SIG_BITS))
            {
                m.lo >>= 1;
                shift++;
            }
        }
        e2 += shift;
    }
    else if (shift < 0)
    {
        m = shl128(m, (unsigned)(-shift));
        e2 += shift;
    }
    exp = e2 + (SIG_BITS - 1) + BIAS;
    r->neg = neg;
    if (exp < 1)
    {
        r->exp = 0;
        r->frac = 0;
        return;
    }
    if (exp > 511)
    {
        r->exp = 511;
        r->frac = (UINT64_C(1) << 54) - 1;
        return;
    }
    r->exp = (uint16_t)exp;
    r->frac = m.lo & ((UINT64_C(1) << 54) - 1);
}

static int is_zero(const nd_double *d)
{
    return d->exp == 0;
}

/* the significand with the implicit bit, and the power of two it is multiplied by */
static uint64_t sig_of(const nd_double *d)
{
    return (UINT64_C(1) << 54) | d->frac;
}

static int32_t scale_of(const nd_double *d)
{
    return (int32_t)d->exp - BIAS - 54;
}

static void set_zero(nd_double *d)
{
    d->neg = 0;
    d->exp = 0;
    d->frac = 0;
}

void nd_double_from_uint(nd_double *d, uint32_t n)
{
    if (n == 0)
    {
        set_zero(d);
        return;
    }
    pack(d, 0, 0, u128_of(n), 0);
}

void nd_mul(nd_double *r, const nd_double *a, const nd_double *b)
{
    nd_double x = *a;
    nd_double y = *b;

    if (is_zero(&x) || is_zero(&y))
    {
        set_zero(r);
        return;
    }
    pack(r, 0, scale_of(&x) + scale_of(&y), mul64(sig_of(&x), sig_of(&y)), 0);
}

void nd_add(nd_double *r, const nd_double *a, const nd_double *b)
{
    nd_double x = *a;
    nd_double y = *b;
    int32_t d;

    if (is_zero(&x))
    {
        *r = y;
        return;
    }
    if (is_zero(&y))
    {
        *r = x;
        return;
    }
    if (scale_of(&x) < scale_of(&y))
    {
        nd_double t = x;
        x = y;
        y = t;
    }
    /* x has the larger power of two. Line them up on y's power. When the gap is over 70 bits
     * y lies below a sixteenth of the lowest kept bit of x: G stays 0, the result is x. */
    d = scale_of(&x) - scale_of(&y);
    if (d > 70)
    {
        *r = x;
        return;
    }
    {
        u128 mx = shl128(u128_of(sig_of(&x)), (unsigned)d);
        u128 s;

        s.lo = mx.lo + sig_of(&y);
        s.hi = mx.hi + (s.lo < mx.lo ? 1u : 0u);
        pack(r, 0, scale_of(&y), s, 0);
    }
}

void nd_div(nd_double *r, const nd_double *a, const nd_double *b)
{
    nd_double x = *a;
    nd_double y = *b;
    uint64_t ma;
    uint64_t mb;
    uint64_t rem = 0;
    uint64_t q = 0;
    int i;

    if (is_zero(&x) || is_zero(&y))
    {
        set_zero(r);
        return;
    }
    ma = sig_of(&x);
    mb = sig_of(&y);
    /* q = floor((ma * 2^57) / mb) by restoring division, one bit at a time. ma/mb lies
     * between 1/2 and 2, so q has 57 or 58 bits: at least two below the 55 that are kept, so
     * G is inside q, and the remainder is the sticky bit. rem < mb < 2^55 keeps rem*2 in 64. */
    for (i = 111; i >= 0; i--)
    {
        unsigned bit = i >= 57 ? (unsigned)((ma >> (i - 57)) & 1u) : 0u;

        rem = (rem << 1) | bit;
        q <<= 1;
        if (rem >= mb)
        {
            rem -= mb;
            q |= 1u;
        }
    }
    pack(r, 0, scale_of(&x) - scale_of(&y) - 57, u128_of(q), rem != 0);
}

/* ---- signed arithmetic (the fold of two REAL literals) ------------------------------------ */

/* |x| - |y| for |x| >= |y|: the exact difference, rounded once by 7.2.7. */
static void sub_magnitude(nd_double *r, const nd_double *x, const nd_double *y)
{
    int32_t d;
    u128 mx;
    u128 s;

    if (is_zero(y))
    {
        *r = *x;
        r->neg = 0;
        return;
    }
    d = scale_of(x) - scale_of(y);
    if (d > 70)
    {
        *r = *x; /* y is far below the lowest kept bit of x */
        r->neg = 0;
        return;
    }
    mx = shl128(u128_of(sig_of(x)), (unsigned)d);
    s.lo = mx.lo - sig_of(y);
    s.hi = mx.hi - (mx.lo < sig_of(y) ? 1u : 0u);
    if (s.hi == 0 && s.lo == 0)
    {
        set_zero(r);
        return;
    }
    pack(r, 0, scale_of(y), s, 0);
}

/* 1 when |a| < |b| */
static int less_magnitude(const nd_double *a, const nd_double *b)
{
    if (is_zero(a) || is_zero(b))
    {
        return is_zero(a) && !is_zero(b);
    }
    if (a->exp != b->exp)
    {
        return a->exp < b->exp;
    }
    return a->frac < b->frac;
}

void nd_add_signed(nd_double *r, const nd_double *a, const nd_double *b)
{
    nd_double x = *a;
    nd_double y = *b;

    if (is_zero(&x))
    {
        *r = y;
        return;
    }
    if (is_zero(&y))
    {
        *r = x;
        return;
    }
    if (x.neg == y.neg)
    {
        uint8_t neg = x.neg;
        nd_add(r, &x, &y);
        r->neg = neg;
        return;
    }
    if (less_magnitude(&x, &y))
    {
        nd_double t = x;
        x = y;
        y = t;
    }
    {
        uint8_t neg = x.neg; /* the larger magnitude gives the sign */
        sub_magnitude(r, &x, &y);
        if (!is_zero(r))
        {
            r->neg = neg;
        }
    }
}

void nd_sub_signed(nd_double *r, const nd_double *a, const nd_double *b)
{
    nd_double nb = *b;
    nd_double_neg(&nb);
    nd_add_signed(r, a, &nb);
}

/* The sign of a product or quotient: an exact zero (an operand was zero) is positive; an
 * underflow keeps the sign and is a zero with the sign bit set (RL32: -1.0E-60 * 1.0E-60 is
 * the word 0x80000000, 1.0E-60 * 1.0E-60 is 0); an overflow is the largest value of that sign. */
static void set_product_sign(nd_double *r, const nd_double *a, const nd_double *b, uint8_t neg)
{
    if (is_zero(r))
    {
        r->neg = (!is_zero(a) && !is_zero(b)) ? neg : 0;
    }
    else
    {
        r->neg = neg;
    }
}

void nd_mul_signed(nd_double *r, const nd_double *a, const nd_double *b)
{
    uint8_t neg = (uint8_t)(a->neg ^ b->neg);
    nd_mul(r, a, b);
    set_product_sign(r, a, b, neg);
}

void nd_div_signed(nd_double *r, const nd_double *a, const nd_double *b)
{
    uint8_t neg = (uint8_t)(a->neg ^ b->neg);
    if (is_zero(b))
    {
        /* division by zero: the largest value (6.5.1); 0 / 0 is 0 (RL32) */
        if (is_zero(a))
        {
            set_zero(r);
            return;
        }
        r->neg = neg;
        r->exp = 511;
        r->frac = (UINT64_C(1) << 54) - 1;
        return;
    }
    nd_div(r, a, b);
    set_product_sign(r, a, b, neg);
}

/* ---- the literal routine ------------------------------------------------------------------ */

#define DIGITS_READ 17 /* the real compiler reads this many digits and drops the rest */

/* The digits and the point of a literal, up to the 'E' or the end: v is the value of the kept
 * digits as an integer, *pnfrac how many of them stand behind the point. Returns the position
 * where the scan stopped, or NULL when the text is no literal. */
static const char *literal_digits(const char *text, nd_double *v, const nd_double *ten, int *pnfrac)
{
    const char *p = text;
    int seen = 0;  /* digits seen, kept or not */
    int kept = 0;  /* digits that count */
    int nfrac = 0; /* kept digits behind the point */
    int after_point = 0;
    int have_value = 0;
    nd_double digit;

    set_zero(v);
    while (*p != '\0' && *p != 'E' && *p != 'e')
    {
        if (*p == '.' && !after_point)
        {
            after_point = 1;
        }
        else if (*p >= '0' && *p <= '9')
        {
            seen++;
            if (kept < DIGITS_READ)
            {
                uint32_t dv = (uint32_t)(*p - '0');

                if (!have_value)
                {
                    nd_double_from_uint(v, dv); /* the first digit is the start value */
                    have_value = 1;
                }
                else
                {
                    nd_mul(v, v, ten);
                    nd_double_from_uint(&digit, dv);
                    nd_add(v, v, &digit);
                }
                kept++;
                if (after_point)
                {
                    nfrac++;
                }
            }
        }
        else
        {
            return NULL;
        }
        p++;
    }
    if (seen == 0)
    {
        return NULL;
    }
    *pnfrac = nfrac;
    return p;
}

/* The exponent part of a literal, from p (at the 'E' or at the end of the text) to the end of
 * the text. Returns 0 when it is malformed; *pexp10 is the exponent with its sign. */
static int literal_exponent(const char *p, int *pexp10)
{
    int exp10 = 0;
    int exp_neg = 0;

    if (*p == 'E' || *p == 'e')
    {
        int exp_digits = 0;

        p++;
        if (*p == '-')
        {
            exp_neg = 1;
            p++;
        }
        while (*p >= '0' && *p <= '9' && exp10 < 100000)
        {
            exp10 = exp10 * 10 + (*p - '0');
            exp_digits++;
            p++;
        }
        if (exp_digits == 0 || *p != '\0')
        {
            return 0;
        }
    }
    else if (*p != '\0')
    {
        return 0;
    }
    *pexp10 = exp_neg ? -exp10 : exp10;
    return 1;
}

int nd_double_from_text(nd_double *d, const char *text)
{
    const char *p;
    int nfrac = 0; /* kept digits behind the point */
    int exp10 = 0;
    nd_double ten;
    nd_double v;
    int n;

    if (!text)
    {
        return 0;
    }
    nd_double_from_uint(&ten, 10);
    p = literal_digits(text, &v, &ten, &nfrac);
    if (!p || !literal_exponent(p, &exp10))
    {
        return 0;
    }
    n = exp10 - nfrac;
    if (n >= 0)
    {
        int i;

        for (i = 0; i < n; i++)
        {
            nd_mul(&v, &v, &ten);
        }
    }
    else
    {
        nd_double scale;
        int i;

        nd_double_from_uint(&scale, 1);
        for (i = 0; i < -n; i++)
        {
            nd_mul(&scale, &scale, &ten);
        }
        nd_div(&v, &v, &scale);
    }
    *d = v;
    return 1;
}

/* ---- the words ---------------------------------------------------------------------------- */

void nd_double_words(const nd_double *d, uint32_t *hi, uint32_t *lo)
{
    if (is_zero(d))
    {
        *hi = (uint32_t)d->neg << 31; /* only an underflow of a negative number has the bit */
        *lo = 0;
        return;
    }
    *hi = ((uint32_t)d->neg << 31) | ((uint32_t)d->exp << 22) | (uint32_t)(d->frac >> 32);
    *lo = (uint32_t)(d->frac & UINT64_C(0xFFFFFFFF));
}

uint32_t nd_float_cut(const nd_double *d)
{
    uint32_t hi;
    uint32_t lo;

    nd_double_words(d, &hi, &lo);
    return hi;
}

uint32_t nd_float_round(const nd_double *d)
{
    uint32_t hi;
    uint32_t lo;
    int l;
    int g;
    int st;

    nd_double_words(d, &hi, &lo);
    if (is_zero(d))
    {
        return 0;
    }
    l = (int)(hi & 1u);
    g = (int)(lo >> 31);
    st = (lo & UINT32_C(0x7FFFFFFF)) != 0;
    if (g && (st || l))
    {
        /* One is added to the whole word, also when that carries out of the exponent: the
         * largest double 5.8E76 gives 0x80000000 as a start value (RL25, measured). */
        hi += 1u;
    }
    return hi;
}

uint32_t nd_float_neg(uint32_t word)
{
    if ((word & UINT32_C(0x7FFFFFFF)) == 0)
    {
        return 0;
    }
    return word ^ UINT32_C(0x80000000);
}

uint32_t nd_float_from_int(int32_t v)
{
    nd_double d;
    uint32_t mag = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;

    nd_double_from_uint(&d, mag);
    if (v < 0 && d.exp != 0)
    {
        d.neg = 1;
    }
    return nd_float_cut(&d);
}

int nd_float_whole(uint32_t word, int32_t *v)
{
    uint32_t e = (word >> 22) & 0x1FFu;
    uint32_t m;
    int k;
    int32_t x;

    if (e == 0)
    {
        /* the zero with the sign bit (the underflow of a negative number, RL32) is a 4-byte
         * constant, not the integer 0 */
        if ((word >> 31) != 0)
        {
            return 0;
        }
        *v = 0;
        return 1;
    }
    k = (int)e - BIAS;
    if (k < 0 || k > 14)
    {
        return 0;
    }
    m = (UINT32_C(1) << 22) | (word & UINT32_C(0x3FFFFF));
    if ((m & ((UINT32_C(1) << (22 - k)) - 1u)) != 0)
    {
        return 0;
    }
    x = (int32_t)(m >> (22 - k));
    *v = (word >> 31) ? -x : x;
    return 1;
}

/* ---- the double itself (REAL8) ------------------------------------------------------------ */

void nd_double_neg(nd_double *d)
{
    if (!is_zero(d))
    {
        d->neg = (uint8_t)(d->neg ^ 1u);
    }
}

int nd_double_whole(const nd_double *d, int32_t *v)
{
    /* The real compiler decides on the 32-bit word the double is cut to, not on the double:
     * 1.0000000001 as a REAL8 literal is the integer operand 1 and loses its low digits
     * (probe RL34; the same decision explains why 3.3 / 1.1 is the integer 3 in RL33). */
    return nd_float_whole(nd_float_cut(d), v);
}
