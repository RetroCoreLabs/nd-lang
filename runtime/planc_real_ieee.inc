/*
 * planc_real_ieee.inc - REAL as the PC's floating point (IEEE 754), the second choice of the
 * compile-time switch (docs/snx-format.md, owner 2026-12-04: "REAL is a compile-time switch:
 * ND-exact or PC (IEEE)"). Included at the end of planc_real.c, so it can use unpack and pack.
 *
 * Built with -DPLANC_REAL_IEEE, a REAL in PLANC memory is the 4 bytes of an IEEE single and a
 * REAL8 the 8 bytes of an IEEE double, high byte first like every word of PLANC memory, and the
 * forms the compiled code calls (planc_f_*, planc_d_*) are the host's float and double
 * operations: round to nearest even, overflow to an infinity, division by zero to an infinity
 * (a NaN for 0/0). These are NOT the ND-500's results - that is the point of the choice - and a
 * program that looks at the bits of a REAL sees other bits.
 *
 * What stays the ND-500's, on purpose:
 *   - OUTPUT and INPUT of a REAL run the routines read from the real #UTRE and #INRE
 *     (planc_real_out.c, planc_real_in.c), on the ND double. An IEEE number is turned into the
 *     ND double exactly (an IEEE single has 24 significant bits and a double 53, the ND double
 *     keeps 55); the number read is turned into an IEEE single rounded once to nearest even.
 *   - A REAL constant is written by the compiler as ND bits (the C back end, const_text); the
 *     program turns it into IEEE bits with planc_f_k / planc_d_k, rounded once.
 * What stops the program by name, never a made-up value:
 *   - a NaN in a comparison or a conversion to INTEGER, a REAL that does not fit the INTEGER
 *     (the same rule as the ND forms, BUGS.md H21);
 *   - an infinity or a NaN given to OUTPUT, or a number outside the ND double's range (the ND
 *     routine cannot write it);
 *   - a constant or a number read that falls outside the range of a normal IEEE single or
 *     double (below it the host would round a second time, in the subnormal range).
 *
 * The conversions between the formats are built in both choices, so the unit tests reach them.
 */
#include <string.h>

/* Rounds `sig` (below 2**63, not 0) to exactly `keep` significant bits, to nearest even; the
 * scale moves so that sig * 2**scale keeps its value (before the rounding). */
static uint64_t round_to_bits(uint64_t sig, unsigned keep, int *scale)
{
    unsigned len = 0u;
    uint64_t t;
    for (t = sig; t; t >>= 1)
    {
        len++;
    }
    if (len < keep)
    {
        *scale -= (int)(keep - len);
        return sig << (keep - len);
    }
    if (len > keep)
    {
        unsigned drop = len - keep;
        uint64_t half = UINT64_C(1) << (drop - 1u);
        uint64_t rest = sig & ((UINT64_C(1) << drop) - 1u);
        sig >>= drop;
        *scale += (int)drop;
        if (rest > half || (rest == half && (sig & 1u)))
        {
            sig++;
            if (sig >> keep)
            {
                sig >>= 1;
                (*scale)++;
            }
        }
    }
    return sig;
}

/**
 * @brief ND bits (dbl 0 single, 1 double) as the bits of an IEEE single, rounded once to
 * nearest even. *ok is 0 (and the result 0) when the value lies outside the normal range of
 * an IEEE single.
 */
uint32_t planc_real_ieee_f_of_nd(uint64_t nd, int dbl, int *ok)
{
    int neg;
    uint64_t sig;
    int scale;
    int e;
    unpack(nd, dbl, &neg, &sig, &scale);
    *ok = 1;
    if (sig == 0u)
    {
        return neg ? 0x80000000u : 0u;
    }
    sig = round_to_bits(sig, 24u, &scale); /* 2**23 <= sig < 2**24 */
    e = scale + 23;                        /* the value is 1.f * 2**e */
    if (e < -126 || e > 127)
    {
        *ok = 0;
        return 0u;
    }
    return (neg ? 0x80000000u : 0u) | ((uint32_t)(e + 127) << 23) | (uint32_t)(sig & 0x7FFFFFu);
}

/** @brief ND bits as the bits of an IEEE double, rounded once to nearest even; *ok as above. */
uint64_t planc_real_ieee_d_of_nd(uint64_t nd, int dbl, int *ok)
{
    int neg;
    uint64_t sig;
    int scale;
    int e;
    unpack(nd, dbl, &neg, &sig, &scale);
    *ok = 1;
    if (sig == 0u)
    {
        return neg ? (UINT64_C(1) << 63) : 0u;
    }
    sig = round_to_bits(sig, 53u, &scale);
    e = scale + 52;
    if (e < -1022 || e > 1023)
    {
        *ok = 0;
        return 0u;
    }
    return (neg ? (UINT64_C(1) << 63) : 0u) | ((uint64_t)(e + 1023) << 52) |
           (sig & ((UINT64_C(1) << 52) - 1u));
}

/**
 * @brief The bits of an IEEE double as the ND double, exactly (53 significant bits fit the
 * 55). @return 1, or 0 for an infinity, a NaN or a value outside the ND double's range
 * (2**-256 <= |v| < 2**255).
 */
int planc_real_nd_of_ieee_d(uint64_t w, uint64_t *nd)
{
    int neg = (int)(w >> 63);
    unsigned ex = (unsigned)((w >> 52) & 0x7FFu);
    uint64_t sig = w & ((UINT64_C(1) << 52) - 1u);
    int scale;
    unsigned len = 0u;
    uint64_t t;
    int e;
    big mag;
    if (ex == 0x7FFu)
    {
        return 0; /* an infinity or a NaN */
    }
    if (ex == 0u && sig == 0u)
    {
        *nd = neg ? (UINT64_C(1) << 63) : 0u;
        return 1;
    }
    if (ex == 0u)
    {
        scale = -1074; /* a subnormal: far below the ND range, refused just below */
    }
    else
    {
        sig |= UINT64_C(1) << 52;
        scale = (int)ex - 1075;
    }
    for (t = sig; t; t >>= 1)
    {
        len++;
    }
    e = scale + (int)len; /* the value is M * 2**e with 0.5 <= M < 1 (7.2.6) */
    if (e < -255 || e > 255)
    {
        return 0;
    }
    mag = big_from(sig);
    *nd = pack(neg, &mag, scale, 0, 1, 1); /* exact: at most 53 bits */
    return 1;
}

#if defined(PLANC_REAL_IEEE)

static float ieee_f(uint32_t w)
{
    float f;
    memcpy(&f, &w, sizeof f);
    return f;
}

static uint32_t ieee_f_bits(float f)
{
    uint32_t w;
    memcpy(&w, &f, sizeof w);
    return w;
}

static double ieee_d(uint64_t w)
{
    double d;
    memcpy(&d, &w, sizeof d);
    return d;
}

static uint64_t ieee_d_bits(double d)
{
    uint64_t w;
    memcpy(&w, &d, sizeof w);
    return w;
}

/* x != x is true only for a NaN (no <math.h>: the host runtime is not linked with libm) */
static int is_nan(double x)
{
    return x != x;
}

static void ieee_stop_nan(const char *what)
{
    char text[160];
    planc_format(text, sizeof text, "%s: a REAL that is not a number (NaN); IEEE REAL, "
                                    "-DPLANC_REAL_IEEE",
                 what);
    planc_stop(text);
}

/* The ND bits of a REAL constant as IEEE bits (the C back end writes ND bits). */
uint32_t planc_f_k(uint32_t nd)
{
    int ok;
    uint32_t w = planc_real_ieee_f_of_nd(nd, 0, &ok);
    if (!ok)
    {
        planc_stop("a REAL constant outside the normal range of an IEEE single "
                   "(-DPLANC_REAL_IEEE)");
    }
    return w;
}

uint64_t planc_d_k(uint64_t nd)
{
    int ok;
    uint64_t w = planc_real_ieee_d_of_nd(nd, 1, &ok);
    if (!ok)
    {
        planc_stop("a REAL8 constant outside the normal range of an IEEE double "
                   "(-DPLANC_REAL_IEEE)");
    }
    return w;
}

/* #UTRE's operand: the IEEE single as the ND double the output routine works on. */
uint64_t planc_real_out_value(uint32_t ieee)
{
    uint64_t nd = 0u; /* set by the conversion; planc_stop does not come back */
    if (!planc_real_nd_of_ieee_d(ieee_d_bits((double)ieee_f(ieee)), &nd))
    {
        planc_stop("OUTPUT of a REAL that is an infinity or not a number (IEEE REAL, "
                   "-DPLANC_REAL_IEEE)");
    }
    return nd;
}

/* #INRE's result: the ND double read, as an IEEE single rounded once. */
uint32_t planc_real_in_value(uint64_t nd)
{
    int ok;
    uint32_t w = planc_real_ieee_f_of_nd(nd, 1, &ok);
    if (!ok)
    {
        planc_stop("INPUT of a REAL outside the normal range of an IEEE single "
                   "(-DPLANC_REAL_IEEE)");
    }
    return w;
}

/* ---- the single ---------------------------------------------------------------------- */

uint32_t planc_f_add(uint32_t a, uint32_t b)
{
    return ieee_f_bits(ieee_f(a) + ieee_f(b));
}

uint32_t planc_f_sub(uint32_t a, uint32_t b)
{
    return ieee_f_bits(ieee_f(a) - ieee_f(b));
}

uint32_t planc_f_mul(uint32_t a, uint32_t b)
{
    return ieee_f_bits(ieee_f(a) * ieee_f(b));
}

uint32_t planc_f_div(uint32_t a, uint32_t b)
{
    return ieee_f_bits(ieee_f(a) / ieee_f(b));
}

uint32_t planc_f_neg(uint32_t a)
{
    return a ^ 0x80000000u;
}

uint32_t planc_f_abs(uint32_t a)
{
    return a & 0x7FFFFFFFu;
}

int planc_f_cmp(uint32_t a, uint32_t b)
{
    float x = ieee_f(a);
    float y = ieee_f(b);
    if (is_nan(x) || is_nan(y))
    {
        ieee_stop_nan("a comparison");
    }
    return x < y ? -1 : x > y ? 1 : 0;
}

uint32_t planc_f_from_int(int size, uint32_t v)
{
    int32_t s = size == 1 ? planc_s1(v) : size == 2 ? planc_s2(v) : planc_s4(v);
    return ieee_f_bits((float)s); /* rounded to nearest even above 2**24 */
}

/* the fraction dropped (towards zero), as in C */
static uint32_t ieee_to_int(int size, double d, const char *what)
{
    int32_t s;
    if (is_nan(d))
    {
        ieee_stop_nan(what);
    }
    if (!(d > -2147483649.0 && d < 2147483648.0))
    {
        char text[160];
        planc_format(text, sizeof text, "%s: the REAL does not fit the INTEGER (IEEE REAL, "
                                        "-DPLANC_REAL_IEEE; BUGS.md H21)",
                     what);
        planc_stop(text);
    }
    s = (int32_t)d;
    if ((size == 1 && (s < -128 || s > 127)) || (size == 2 && (s < -32768 || s > 32767)))
    {
        char text[160];
        planc_format(text, sizeof text, "%s: the REAL does not fit the INTEGER (IEEE REAL, "
                                        "-DPLANC_REAL_IEEE; BUGS.md H21)",
                     what);
        planc_stop(text);
    }
    return size == 1 ? planc_z1((uint32_t)s) : size == 2 ? planc_z2((uint32_t)s) : (uint32_t)s;
}

uint32_t planc_f_to_int(int size, uint32_t f)
{
    return ieee_to_int(size, (double)ieee_f(f), "r CONVERT INTEGER");
}

/* r ** n: the product by squaring in double, rounded to the single once at the end; n below 0
 * is 1 / r ** |n|. The PC has no instruction for it, so this is the C library's way, not the
 * ND-500's AXI. */
uint32_t planc_f_axi(uint32_t a, int32_t n)
{
    double base = (double)ieee_f(a);
    double p = 1.0;
    uint32_t k = n < 0 ? (uint32_t)(-(int64_t)n) : (uint32_t)n;
    while (k)
    {
        if (k & 1u)
        {
            p *= base;
        }
        base *= base;
        k >>= 1;
    }
    return ieee_f_bits((float)(n < 0 ? 1.0 / p : p));
}

/* r ** n on a REAL8: the same as planc_f_axi, the product by squaring in double, n below 0
 * as 1 / r ** |n|; the C library's way, not the ND-500's AXI. */
uint64_t planc_d_axi(uint64_t a, int32_t n)
{
    double base = ieee_d(a);
    double p = 1.0;
    uint32_t k = n < 0 ? (uint32_t)(-(int64_t)n) : (uint32_t)n;
    while (k)
    {
        if (k & 1u)
        {
            p *= base;
        }
        base *= base;
        k >>= 1;
    }
    return ieee_d_bits(n < 0 ? 1.0 / p : p);
}

/* ---- the double ---------------------------------------------------------------------- */

uint64_t planc_d_add(uint64_t a, uint64_t b)
{
    return ieee_d_bits(ieee_d(a) + ieee_d(b));
}

uint64_t planc_d_sub(uint64_t a, uint64_t b)
{
    return ieee_d_bits(ieee_d(a) - ieee_d(b));
}

uint64_t planc_d_mul(uint64_t a, uint64_t b)
{
    return ieee_d_bits(ieee_d(a) * ieee_d(b));
}

uint64_t planc_d_div(uint64_t a, uint64_t b)
{
    return ieee_d_bits(ieee_d(a) / ieee_d(b));
}

uint64_t planc_d_neg(uint64_t a)
{
    return a ^ (UINT64_C(1) << 63);
}

uint64_t planc_d_abs(uint64_t a)
{
    return a & ~(UINT64_C(1) << 63);
}

int planc_d_cmp(uint64_t a, uint64_t b)
{
    double x = ieee_d(a);
    double y = ieee_d(b);
    if (is_nan(x) || is_nan(y))
    {
        ieee_stop_nan("a comparison");
    }
    return x < y ? -1 : x > y ? 1 : 0;
}

uint64_t planc_d_from_int(int size, uint32_t v)
{
    int32_t s = size == 1 ? planc_s1(v) : size == 2 ? planc_s2(v) : planc_s4(v);
    return ieee_d_bits((double)s); /* exact */
}

uint32_t planc_d_to_int(int size, uint64_t d)
{
    return ieee_to_int(size, ieee_d(d), "d CONVERT INTEGER");
}

uint64_t planc_d_from_f(uint32_t f)
{
    return ieee_d_bits((double)ieee_f(f)); /* exact */
}

uint32_t planc_d_to_f(uint64_t d)
{
    return ieee_f_bits((float)ieee_d(d)); /* rounded to nearest even */
}

#endif /* PLANC_REAL_IEEE */
