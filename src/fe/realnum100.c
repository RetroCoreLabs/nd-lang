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
