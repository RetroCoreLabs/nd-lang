/*
 * realnum100.c - see realnum100.h. The value is worked out with whole numbers of up to 544 bits,
 * so the cut mantissa is exact.
 */
#include "realnum100.h"

#include <string.h>

#define LIMBS 17 /* 544 bits: 10^76 is 253 bits, 17 digits are 57 more, the shift 33 more */

typedef struct
{
    uint32_t w[LIMBS]; /* little endian limbs */
} big;

static void big_set(big *a, uint64_t v)
{
    memset(a, 0, sizeof *a);
    a->w[0] = (uint32_t)v;
    a->w[1] = (uint32_t)(v >> 32);
}

static void big_mul10(big *a)
{
    uint64_t carry = 0;
    int i;
    for (i = 0; i < LIMBS; i++)
    {
        uint64_t t = (uint64_t)a->w[i] * 10u + carry;
        a->w[i] = (uint32_t)t;
        carry = t >> 32;
    }
}

static int big_bits(const big *a)
{
    int i;
    for (i = LIMBS - 1; i >= 0; i--)
    {
        if (a->w[i] != 0)
        {
            int b = 31;
            while (((a->w[i] >> b) & 1u) == 0)
            {
                b--;
            }
            return i * 32 + b + 1;
        }
    }
    return 0;
}

static int big_bit(const big *a, int n)
{
    return (int)((a->w[n / 32] >> (n % 32)) & 1u);
}

static void big_shl1(big *a, int in)
{
    int i;
    uint32_t carry = (uint32_t)in;
    for (i = 0; i < LIMBS; i++)
    {
        uint32_t next = a->w[i] >> 31;
        a->w[i] = (a->w[i] << 1) | carry;
        carry = next;
    }
}

static int big_ge(const big *a, const big *b)
{
    int i;
    for (i = LIMBS - 1; i >= 0; i--)
    {
        if (a->w[i] != b->w[i])
        {
            return a->w[i] > b->w[i];
        }
    }
    return 1;
}

static void big_sub(big *a, const big *b)
{
    int i;
    uint64_t borrow = 0;
    for (i = 0; i < LIMBS; i++)
    {
        uint64_t t = (uint64_t)a->w[i] - b->w[i] - borrow;
        a->w[i] = (uint32_t)t;
        borrow = (t >> 32) & 1u;
    }
}

/* The 64 bits of a starting at bit `lo` (bits above the number are 0). */
static uint64_t big_take(const big *a, int lo)
{
    uint64_t v = 0;
    int i;
    for (i = 63; i >= 0; i--)
    {
        int n = lo + i;
        v = (v << 1) | ((n >= 0 && n < LIMBS * 32) ? (uint64_t)big_bit(a, n) : 0u);
    }
    return v;
}

/* Reads the digits, the point and the exponent of a real constant. n is the first 17 digits as an
 * integer, nfrac how many of them stand behind the point, exp the exponent. Returns 0 when the
 * text is no real constant. */
static int real100_scan(const char *text, uint64_t *pn, int *pnfrac, int *pexp)
{
    uint64_t n = 0;
    int ndig = 0;    /* digits taken, at most 17 */
    int nfrac = 0;   /* fraction digits among the taken */
    int infrac = 0;
    int exp = 0;
    int expneg = 0;
    const char *p = text;

    while ((*p >= '0' && *p <= '9') || *p == '.')
    {
        if (*p == '.')
        {
            if (infrac)
            {
                return 0;
            }
            infrac = 1;
        }
        else if (ndig < 17)
        {
            n = n * 10u + (uint64_t)(*p - '0');
            ndig++;
            if (infrac)
            {
                nfrac++;
            }
        }
        p++;
    }
    if (ndig == 0 && p == text)
    {
        return 0;
    }
    if (*p == 'E')
    {
        p++;
        if (*p == '-')
        {
            expneg = 1;
            p++;
        }
        if (*p < '0' || *p > '9')
        {
            return 0;
        }
        while (*p >= '0' && *p <= '9')
        {
            if (exp < 1000)
            {
                exp = exp * 10 + (*p - '0');
            }
            p++;
        }
        if (expneg)
        {
            exp = -exp;
        }
    }
    if (*p != '\0')
    {
        return 0;
    }
    *pn = n;
    *pnfrac = nfrac;
    *pexp = exp;
    return 1;
}

/* n * 10^net for net >= 0: the binary exponent e and the 32 bits of the mantissa below its top bit. */
static void real100_scale_up(uint64_t n, int net, int *pe, uint64_t *pm)
{
    big v;
    int bits;
    int i;

    big_set(&v, n);
    for (i = 0; i < net; i++)
    {
        big_mul10(&v);
    }
    bits = big_bits(&v);
    *pe = bits;
    *pm = big_take(&v, bits - 32) & UINT32_C(0xFFFFFFFF);
}

/* n / 10^(-net) for net < 0: same results as real100_scale_up. */
static void real100_scale_down(uint64_t n, int net, int *pe, uint64_t *pm)
{
    big num;
    big den;
    big rem;
    big quo;
    int nb;
    int db;
    int s;
    int i;
    int top;
    int qbits;

    big_set(&den, 1);
    for (i = 0; i < -net; i++)
    {
        big_mul10(&den);
    }
    big_set(&num, n);
    nb = big_bits(&num);
    db = big_bits(&den);
    s = 33 + db - nb;
    if (s < 0)
    {
        s = 0;
    }
    for (i = 0; i < s; i++)
    {
        big_shl1(&num, 0);
    }
    /* num / den by long division, one bit at a time */
    memset(&rem, 0, sizeof rem);
    memset(&quo, 0, sizeof quo);
    top = big_bits(&num);
    for (i = top - 1; i >= 0; i--)
    {
        big_shl1(&rem, big_bit(&num, i));
        big_shl1(&quo, 0);
        if (big_ge(&rem, &den))
        {
            big_sub(&rem, &den);
            quo.w[0] |= 1u;
        }
    }
    qbits = big_bits(&quo);
    *pe = qbits - s;
    *pm = big_take(&quo, qbits - 32) & UINT32_C(0xFFFFFFFF);
}

int nd100_real_words(const char *text, int negative, uint16_t words[3])
{
    uint64_t n = 0;
    int nfrac = 0;
    int exp = 0;
    int net;
    int e;
    uint64_t m;

    if (!real100_scan(text, &n, &nfrac, &exp))
    {
        return 0;
    }
    net = exp - nfrac;
    if (net < -76 || net > 120)
    {
        return -1;
    }
    if (n == 0)
    {
        words[0] = words[1] = words[2] = 0;
        return 1;
    }
    if (net >= 0)
    {
        real100_scale_up(n, net, &e, &m);
    }
    else
    {
        real100_scale_down(n, net, &e, &m);
    }
    if (e > 253 || e < -249)
    {
        return -1;
    }
    words[0] = (uint16_t)((0x4000 + e) | (negative ? 0x8000 : 0));
    words[1] = (uint16_t)(m >> 16);
    words[2] = (uint16_t)(m & 0xFFFFu);
    return 1;
}

/* ---- the four-word form (OUTPUT of a REAL literal) ----------------------------------------- */

#define WIDE_MASK ((UINT64_C(1) << 55) - 1u)

/* The largest power of ten that is a whole number of 55 bits: 10^23 = 5^23 * 2^23, and 5^23 has
 * 54 bits. A literal whose digits are divided by a power of ten above this is not derived. */
#define WIDE_MAX_DIV_POW 23

/* 1 when the bits of v below its top 55 are all 0 (the value is exact in 55 bits). */
static int wide_exact(const big *v, int bits)
{
    int i;
    for (i = 0; i < bits - 55; i++)
    {
        if (big_bit(v, i))
        {
            return 0;
        }
    }
    return 1;
}

int nd100_real_wide(const char *text, int negative, uint16_t words[4])
{
    uint64_t n = 0;
    int nfrac = 0;
    int exp = 0;
    int net;
    int e;
    uint64_t m;
    big v;
    int i;

    if (!real100_scan(text, &n, &nfrac, &exp))
    {
        return 0;
    }
    net = exp - nfrac;
    if (n == 0)
    {
        words[0] = words[1] = words[2] = words[3] = 0;
        return 1;
    }
    if (n >= (UINT64_C(1) << 55) || net > 120)
    {
        /* more than 55 bits of digits: how the real compiler rounds them is not derived beyond
         * the four ties measured (RM11) */
        return -1;
    }
    big_set(&v, n);
    if (net >= 0)
    {
        int bits;

        for (i = 0; i < net; i++)
        {
            big_mul10(&v);
        }
        bits = big_bits(&v);
        if (bits > 55 && !wide_exact(&v, bits))
        {
            return -1; /* a product that rounds: the real compiler's multiply is not derived */
        }
        m = big_take(&v, bits - 55) & WIDE_MASK;
        e = bits;
    }
    else
    {
        big den;
        big rem;
        big quo;
        int nb;
        int db;
        int s;
        int top;
        int qbits;
        int shift;
        int rest = 0;

        if (-net > WIDE_MAX_DIV_POW)
        {
            return -1; /* the power of ten is not a whole number of 55 bits (RM44) */
        }
        big_set(&den, 1);
        for (i = 0; i < -net; i++)
        {
            big_mul10(&den);
        }
        nb = big_bits(&v);
        db = big_bits(&den);
        s = 58 + db - nb;
        if (s < 0)
        {
            s = 0;
        }
        for (i = 0; i < s; i++)
        {
            big_shl1(&v, 0);
        }
        memset(&rem, 0, sizeof rem);
        memset(&quo, 0, sizeof quo);
        top = big_bits(&v);
        for (i = top - 1; i >= 0; i--)
        {
            big_shl1(&rem, big_bit(&v, i));
            big_shl1(&quo, 0);
            if (big_ge(&rem, &den))
            {
                big_sub(&rem, &den);
                quo.w[0] |= 1u;
            }
        }
        qbits = big_bits(&quo);
        shift = qbits - 55;
        m = big_take(&quo, shift) & WIDE_MASK;
        for (i = 0; i < shift - 1; i++)
        {
            if (big_bit(&quo, i))
            {
                rest = 1;
            }
        }
        if (big_bits(&rem) != 0)
        {
            rest = 1;
        }
        /* the nearest 55 bits; a tie goes down (measured on the four ties of RM11) */
        if (big_bit(&quo, shift - 1) && rest)
        {
            m++;
        }
        e = qbits - s;
    }
    if (m == (UINT64_C(1) << 55))
    {
        m >>= 1;
        e++;
    }
    if (e + 256 < 1 || e + 256 > 511)
    {
        return -1;
    }
    words[0] = (uint16_t)((negative ? 0x8000u : 0u) | ((uint32_t)(e + 256) << 6) |
                          (uint32_t)((m >> 48) & 0x3Fu));
    words[1] = (uint16_t)((m >> 32) & 0xFFFFu);
    words[2] = (uint16_t)((m >> 16) & 0xFFFFu);
    words[3] = (uint16_t)(m & 0xFFFFu);
    return 1;
}

/* ---- the fold of two REAL literals (four-word form) ----------------------------------------- */

/* A four-word value taken apart: neg, the exponent e (value = M / 2^55 * 2^e) and the 55-bit
 * mantissa M with its leading 1 (2^54 <= M < 2^55). Zero has M = 0. */
typedef struct
{
    int neg;
    int e;
    uint64_t m;
} wide_val;

static void wide_split(const uint16_t w[4], wide_val *v)
{
    v->neg = (w[0] & 0x8000u) != 0;
    if ((w[0] | w[1] | w[2] | w[3]) == 0)
    {
        v->neg = 0;
        v->e = 0;
        v->m = 0;
        return;
    }
    v->e = (int)((w[0] >> 6) & 0x1FFu) - 256;
    v->m = (UINT64_C(1) << 54) | ((uint64_t)(w[0] & 0x3Fu) << 48) | ((uint64_t)w[1] << 32) |
           ((uint64_t)w[2] << 16) | (uint64_t)w[3];
}

/* The four words of v; -1 when the exponent does not fit the 9 bits (not measured). */
static int wide_join(const wide_val *v, uint16_t w[4])
{
    if (v->m == 0)
    {
        w[0] = w[1] = w[2] = w[3] = 0;
        return 1;
    }
    if (v->e + 256 < 1 || v->e + 256 > 511)
    {
        return -1;
    }
    w[0] = (uint16_t)((v->neg ? 0x8000u : 0u) | ((unsigned)(v->e + 256) << 6) |
                      (unsigned)((v->m >> 48) & 0x3Fu));
    w[1] = (uint16_t)((v->m >> 32) & 0xFFFFu);
    w[2] = (uint16_t)((v->m >> 16) & 0xFFFFu);
    w[3] = (uint16_t)(v->m & 0xFFFFu);
    return 1;
}

/* a + b (b already carries the sign of a subtraction). Measured (real-nd100-fold-2026-10-21.md
 * section 3, 70 sums and differences): the smaller is shifted right to the exponent of the
 * larger, the bits shifted out are LOST; a carry out shifts right one bit (lost); a difference
 * is normalised left with zeros. */
static void wide_add(const wide_val *pa, const wide_val *pb, wide_val *r)
{
    wide_val a = *pa;
    wide_val b = *pb;
    int d;

    if (a.m == 0)
    {
        *r = b;
        return;
    }
    if (b.m == 0)
    {
        *r = a;
        return;
    }
    if (a.e < b.e || (a.e == b.e && a.m < b.m))
    {
        wide_val t = a;
        a = b;
        b = t;
    }
    d = a.e - b.e;
    b.m = d < 64 ? b.m >> d : 0;
    r->e = a.e;
    r->neg = a.neg;
    if (a.neg == b.neg)
    {
        r->m = a.m + b.m;
        if (r->m >= (UINT64_C(1) << 55))
        {
            r->m >>= 1;
            r->e++;
        }
        return;
    }
    r->m = a.m - b.m;
    if (r->m == 0)
    {
        r->neg = 0;
        r->e = 0;
        return;
    }
    while (r->m < (UINT64_C(1) << 54))
    {
        r->m <<= 1;
        r->e--;
    }
}

/* a * b. Rule (measured 2026-12-10, 732 products, docs/measurements/real-nd100-fold-2026-10-21.md
 * section 5): the exact product of the two 55-bit mantissas is held from its top bit (bit 109)
 * down to bit 48, the lower bits are dropped. Call Z the bits from 109 down to 54 and g its last
 * bit. Z is rounded at the bit above g: up when g is 1 and (a bit from 53 to 48 is 1, or the bit
 * above g is 1) - nearest, a tie to even - and the 1 is added there. Then Z is normalised: with
 * its top bit at 109 the result is Z without g; with its top bit at 108 the result is Z itself,
 * g included (when nothing was added g keeps its value, so an exact odd result stays). */
static void wide_mul(const wide_val *a, const wide_val *b, wide_val *r)
{
    uint64_t al = a->m & 0xFFFFFFFFu;
    uint64_t ah = a->m >> 32;
    uint64_t bl = b->m & 0xFFFFFFFFu;
    uint64_t bh = b->m >> 32;
    uint64_t ll = al * bl;
    uint64_t lh = al * bh;
    uint64_t hl = ah * bl;
    uint64_t hh = ah * bh; /* ah, bh < 2^23: no overflow anywhere below */
    uint64_t mid = (ll >> 32) + (lh & 0xFFFFFFFFu) + (hl & 0xFFFFFFFFu);
    uint64_t lo = (ll & 0xFFFFFFFFu) | (mid << 32);
    uint64_t hi = hh + (lh >> 32) + (hl >> 32) + (mid >> 32);
    uint64_t z;
    int sticky;
    int top;

    if (a->m == 0 || b->m == 0)
    {
        r->neg = 0;
        r->e = 0;
        r->m = 0;
        return;
    }
    /* P = hi * 2^64 + lo; Z = P >> 54, the bits 53..48 decide the sticky part */
    z = (hi << 10) | (lo >> 54);
    sticky = ((lo >> 48) & 0x3Fu) != 0;
    top = (z >> 55) != 0; /* top bit of P at 109 */
    if ((z & 1u) && (sticky || (z & 2u)))
    {
        z += 1; /* g was 1: the 1 at the bit above g, g becomes 0 */
    }
    r->neg = a->neg != b->neg;
    r->e = a->e + b->e;
    if (top || (z >> 55) != 0)
    {
        z >>= 1;
    }
    else
    {
        r->e--;
    }
    if (top && (z >> 55) != 0)
    {
        z >>= 1;
        r->e++;
    }
    r->m = z;
}

/* a / b: the quotient rounded to the nearest 55 bits (section 3; a tie cannot occur). */
static void wide_div(const wide_val *a, const wide_val *b, wide_val *r)
{
    uint64_t rem = a->m;
    uint64_t q = 0;
    int i;
    int n;

    r->neg = a->neg != b->neg;
    r->e = a->e - b->e;
    if (rem >= b->m)
    {
        r->e++;
        n = 54; /* quotient in [1, 2): 1 + 54 bits */
    }
    else
    {
        n = 55; /* quotient in (0.5, 1): 55 bits behind the point */
    }
    if (rem >= b->m)
    {
        q = 1;
        rem -= b->m;
    }
    for (i = 0; i < n; i++)
    {
        rem <<= 1;
        q <<= 1;
        if (rem >= b->m)
        {
            rem -= b->m;
            q |= 1u;
        }
    }
    /* the next bit and the rest: nearest */
    rem <<= 1;
    if (rem >= b->m)
    {
        rem -= b->m;
        if (rem != 0 || (q & 1u))
        {
            q++;
        }
    }
    if (q >= (UINT64_C(1) << 55))
    {
        q >>= 1;
        r->e++;
    }
    r->m = q;
}

int nd100_real_fold(int op, const uint16_t a[4], const uint16_t b[4], uint16_t r[4])
{
    wide_val va;
    wide_val vb;
    wide_val vr;

    wide_split(a, &va);
    wide_split(b, &vb);
    switch (op)
    {
    case '+':
        wide_add(&va, &vb, &vr);
        break;
    case '-':
        if (vb.m != 0)
        {
            vb.neg = !vb.neg;
        }
        wide_add(&va, &vb, &vr);
        break;
    case '*':
        wide_mul(&va, &vb, &vr);
        break;
    case '/':
        if (vb.m == 0)
        {
            return -1; /* a division by zero literal: not measured */
        }
        if (va.m == 0)
        {
            vr = va;
            break;
        }
        wide_div(&va, &vb, &vr);
        break;
    default:
        return 0;
    }
    return wide_join(&vr, r);
}

int nd100_real_cut(const uint16_t wide[4], uint16_t words[3])
{
    wide_val v;
    uint64_t m;

    wide_split(wide, &v);
    if (v.m == 0)
    {
        words[0] = words[1] = words[2] = 0;
        return 1;
    }
    if (v.e > 253 || v.e < -249)
    {
        return -1;
    }
    m = v.m >> 23; /* the top 32 bits, cut */
    words[0] = (uint16_t)((0x4000 + v.e) | (v.neg ? 0x8000 : 0));
    words[1] = (uint16_t)(m >> 16);
    words[2] = (uint16_t)(m & 0xFFFFu);
    return 1;
}
