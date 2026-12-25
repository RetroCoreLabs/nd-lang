/*
 * realnum100.c - see realnum100.h. A literal is worked out in the four-word form, step by step,
 * as PLANC-100 F does it (lit_wide).
 */
#include "realnum100.h"

#include <string.h>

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
/* ---- a REAL literal, as PLANC-100 F works it out ------------------------------------------- */

/* A whole number of at most 55 bits as a four-word value. */
static wide_val wide_of_int(uint64_t k)
{
    wide_val v;
    int bits = 0;

    while (bits < 64 && (k >> bits) != 0)
    {
        bits++;
    }
    v.neg = 0;
    v.e = bits;
    v.m = k << (55 - bits);
    return v;
}

/*
 * The four words of a literal (docs/measurements/cross-compiler-gaps-2026-12-17.md, moves of
 * 2026-12-24 third round; probes RW01 to RW07, RK06 to RK09, RM11, RM42, RM44):
 * - the 17 digits are taken one after the other in the four-word form: the value so far times
 *   10 (wide_mul), plus the digit (wide_add, the bits shifted out are lost). So digits of more
 *   than 55 bits are cut, not rounded (RW06: 2^56 + 3 is 2^56);
 * - a net exponent k above 0: k more times 10 (wide_mul), one step each (RW01 to RW03: 1E24
 *   to 1E75, 3E30, 31E45 ...); below 0: 10^-k made by k times 10 from 1 (wide_mul), and one
 *   division (wide_div; RW04, RW05);
 * - a net exponent below -76 is zero (RK03, RK04, RK06);
 * - the exponent field is 9 bits and wraps: a value from 2^255 up has E = e + 256 - 512, and
 *   E = 0 (e = 256) is cut to T = 0 with no leading 1 (RK07 to RK09). A step of times 10 whose
 *   exponents add to 256 and that is then normalised to 255 leaves bit 15 set (4.0E76 is
 *   140377 130336 062470; RK07, RK08);
 * - the minus turns bit 15 of word 0 unless word 0 is 0 (-5.8E76 has word 0 = 0 and stays
 *   000000; RK08, RK09).
 * Returns 1, 2 for a value from 2^255 up (wrapped: no fold), 0 for no literal, -1 for a written
 * exponent beyond 76 either way (PLANC-100 F: EXPONENT IS TOO LARGE).
 */
static int lit_wide(const char *text, int negative, uint16_t w[4])
{
    uint64_t n = 0;
    int nfrac = 0;
    int exp = 0;
    int net;
    int nd = 0;
    int i;
    int borrow = 0;
    int big_e;
    unsigned E;
    char dig[20];
    wide_val v;
    wide_val t;
    const wide_val ten = wide_of_int(10);

    if (!real100_scan(text, &n, &nfrac, &exp))
    {
        return 0;
    }
    if (exp > 76 || exp < -76)
    {
        return -1;
    }
    net = exp - nfrac;
    w[0] = w[1] = w[2] = w[3] = 0;
    if (n == 0 || net < -76)
    {
        return 1;
    }
    while (n != 0)
    {
        dig[nd++] = (char)(n % 10u);
        n /= 10u;
    }
    v = wide_of_int(0);
    for (i = nd - 1; i >= 0; i--)
    {
        if (v.m != 0)
        {
            wide_mul(&v, &ten, &t);
            v = t;
        }
        if (dig[i] != 0)
        {
            wide_val d = wide_of_int((uint64_t)dig[i]);
            wide_add(&v, &d, &t);
            v = t;
        }
    }
    if (net > 0)
    {
        for (i = 0; i < net; i++)
        {
            int raw = v.e + ten.e;

            wide_mul(&v, &ten, &t);
            if (raw == 256 && t.e == 255)
            {
                borrow ^= 1;
            }
            v = t;
        }
    }
    else if (net < 0)
    {
        wide_val p = wide_of_int(1);

        for (i = 0; i < -net; i++)
        {
            wide_mul(&p, &ten, &t);
            p = t;
        }
        wide_div(&v, &p, &t);
        v = t;
    }
    big_e = v.e > 255;
    if (v.e + 256 < 1)
    {
        return -1; /* cannot be reached from a literal: e is -252 or more */
    }
    E = (unsigned)(v.e + 256) & 0x1FFu;
    w[0] = (uint16_t)((borrow ? 0x8000u : 0u) | (E << 6) | (unsigned)((v.m >> 48) & 0x3Fu));
    w[1] = (uint16_t)((v.m >> 32) & 0xFFFFu);
    w[2] = (uint16_t)((v.m >> 16) & 0xFFFFu);
    w[3] = (uint16_t)(v.m & 0xFFFFu);
    if (negative && w[0] != 0)
    {
        w[0] ^= 0x8000u;
    }
    return big_e ? 2 : 1;
}

int nd100_real_lit_cut(const uint16_t wide[4], uint16_t words[3])
{
    unsigned E = (wide[0] >> 6) & 0x1FFu;
    uint64_t m;

    if ((wide[0] | wide[1] | wide[2] | wide[3]) == 0)
    {
        words[0] = words[1] = words[2] = 0;
        return 1;
    }
    m = (E != 0 ? (UINT64_C(1) << 54) : 0u) | ((uint64_t)(wide[0] & 0x3Fu) << 48) |
        ((uint64_t)wide[1] << 32) | ((uint64_t)wide[2] << 16) | (uint64_t)wide[3];
    m >>= 23; /* the top 32 bits, cut */
    words[0] = (uint16_t)((E != 0 ? 0x4000u + E - 256u : 0u) | (wide[0] & 0x8000u));
    words[1] = (uint16_t)(m >> 16);
    words[2] = (uint16_t)(m & 0xFFFFu);
    return 1;
}

int nd100_real_wide(const char *text, int negative, uint16_t words[4])
{
    return lit_wide(text, negative, words);
}

int nd100_real_words(const char *text, int negative, uint16_t words[3])
{
    uint16_t w[4];
    int r = lit_wide(text, negative, w);

    if (r <= 0)
    {
        return r;
    }
    return nd100_real_lit_cut(w, words);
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
