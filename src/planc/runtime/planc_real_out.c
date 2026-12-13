/*
 * planc_real_out.c - the body of #UTRE, the OUTPUT routine for a REAL of the ND-500 PLANC
 * library: the formats Fw.d, Ew.d and Dw.d.
 *
 * WHERE THE BEHAVIOUR COMES FROM
 *   The steps below are those of the real library routine PLANC-LIB-F00 #UTRE, read from its
 *   machine code as the ND Linker put it into the domain of probe RL12 (tests/oracle/real;
 *   nd500-dis; "U xxxx" is the address of an instruction in its program segment, UTRE is
 *   U 0656). The routine does not look at the bits of the float: it works the number out
 *   with the D instructions of the machine (compare, multiply, divide, add, the convert
 *   instructions) and with integer instructions on the two words of a 64-bit number. Each
 *   of those instructions is carried out here by the routine of the same meaning in
 *   planc_real.c (the ND-500's own format and rounding) or by the integer operation in C
 *   that has the same result, so the digits come out as the machine's do, including the
 *   places where the machine is not exact (the number is scaled by a power of ten with D
 *   arithmetic and then cut into digits). Nothing here uses a host float.
 *
 *   The tables are the constants of the real routine's data (domain data 0658 to 0900),
 *   copied byte for byte. The table of the powers of ten has one entry (10**24) that is one
 *   bit away from the nearest double; it is the library's entry and is kept.
 *
 * THE STEPS (U addresses)
 *   0656  the wrapper: copies the device, the format descriptor and the 8-byte value to the
 *         frame of 0673 and calls it
 *   0673  width and decimals from the format (#GETNO, in planc_io.c), the letter; F is the
 *         default when the letter is neither E nor D; width 0, or a letter other than E, D, F,
 *         means 9 and 2
 *   06F5  zero value, sign, too large (more than the largest double: stars), too small
 *   0747  the decimal exponent: (exponent field - 256) * log10(2) cut to a whole number;
 *         the value divided or multiplied by that power of ten, then moved into 0.1 .. 1.0
 *   07A6  the number of significant digits wanted, the rounding term 0.5 * 10**-digits added
 *   07FB  the double as a 64-bit fixed point number with four bits in front of the point
 *   0846  E and D: width check (#SPASR, U 0A37), first digit, '.', the digits, 'E', sign,
 *         two exponent digits
 *   094B  F: width check, the integer digits or "0", '.', the leading zeros, the digits
 *   0B84  64-bit shift; 0C01  64-bit multiply by ten (the digit comes out in the top bits)
 *
 * WHAT THE ROUTINE READS THAT IS NOT THE CALLER'S VALUE
 *   The word behind the REAL (see planc_utre in planc_io.c).
 */
#include "planc_rt.h"

/* The constants of the real routine, data segment 0658 to 0690. */
#define K_ZERO UINT64_C(0x0000000000000000)
#define K_MIN  UINT64_C(0x011CA23849C7D44E) /* 0660: below this the value counts as zero */
#define K_TENTH                                                                                    \
    UINT64_C(0x3F66666666666666) /* 0668: "0.1", the multiplier that moves the value down */
#define K_LOG2 UINT64_C(0x3FCD104D427DE7FC) /* 0670: log10(2) */
#define K_HALF UINT64_C(0x4000000000000000) /* 0678: 0.5 */
#define K_ONE  UINT64_C(0x4040000000000000) /* 0680: 1.0 */
#define K_TEN  UINT64_C(0x4110000000000000) /* 0688: 10.0 */
#define K_MAX  UINT64_C(0x7F586F329C466457) /* 0690: the largest value that is printed */

/* The powers of ten, data 069C on: 10**0 to 10**76, eight bytes each. #INRE uses the same table
 * (domain of probe RX03, data 05FC: the same 77 entries, byte for byte). */
const uint64_t planc_real_pow10[77] = {
    UINT64_C(0x4040000000000000), /* 10**0 */
    UINT64_C(0x4110000000000000), /* 10**1 */
    UINT64_C(0x41E4000000000000), /* 10**2 */
    UINT64_C(0x42BD000000000000), /* 10**3 */
    UINT64_C(0x438E200000000000), /* 10**4 */
    UINT64_C(0x4461A80000000000), /* 10**5 */
    UINT64_C(0x453A120000000000), /* 10**6 */
    UINT64_C(0x460C4B4000000000), /* 10**7 */
    UINT64_C(0x46DF5E1000000000), /* 10**8 */
    UINT64_C(0x47B7359400000000), /* 10**9 */
    UINT64_C(0x488A817C80000000), /* 10**10 */
    UINT64_C(0x495D21DBA0000000), /* 10**11 */
    UINT64_C(0x4A346A5288000000), /* 10**12 */
    UINT64_C(0x4B08C27395000000), /* 10**13 */
    UINT64_C(0x4BDAF3107A400000), /* 10**14 */
    UINT64_C(0x4CB1AFD498D00000), /* 10**15 */
    UINT64_C(0x4D870DE4DF820000), /* 10**16 */
    UINT64_C(0x4E58D15E17628000), /* 10**17 */
    UINT64_C(0x4F2F05B59D3B2000), /* 10**18 */
    UINT64_C(0x500563918244F400), /* 10**19 */
    UINT64_C(0x50D6BC75E2D63100), /* 10**20 */
    UINT64_C(0x51AC6B935B8BBD40), /* 10**21 */
    UINT64_C(0x5283C33C19375648), /* 10**22 */
    UINT64_C(0x5354B40B1F852BDA), /* 10**23 */
    UINT64_C(0x5429E10DE76676D1), /* 10**24 */
    UINT64_C(0x55022CA8B0A00A42), /* 10**25 */
    UINT64_C(0x55D2B7D2DCC80CD3), /* 10**26 */
    UINT64_C(0x56A765C793FA1008), /* 10**27 */
    UINT64_C(0x57809F9CBC7C4A05), /* 10**28 */
    UINT64_C(0x5850C783EB9B5C86), /* 10**29 */
    UINT64_C(0x5924F964E68233A7), /* 10**30 */
    UINT64_C(0x59FE37BE2022C091), /* 10**31 */
    UINT64_C(0x5ACEE2D6D415B85B), /* 10**32 */
    UINT64_C(0x5BA29B8C891B2672), /* 10**33 */
    UINT64_C(0x5C7B426FAB61F00E), /* 10**34 */
    UINT64_C(0x5D4D0985CB1D3609), /* 10**35 */
    UINT64_C(0x5E204BE73DE4838B), /* 10**36 */
    UINT64_C(0x5EF85EE10D5DA46E), /* 10**37 */
    UINT64_C(0x5FCB3B4CA85A86C4), /* 10**38 */
    UINT64_C(0x609E0A1FD2712876), /* 10**39 */
    UINT64_C(0x61758CA7C70D7293), /* 10**40 */
    UINT64_C(0x624977E8DC68679C), /* 10**41 */
    UINT64_C(0x631BD5E313828183), /* 10**42 */
    UINT64_C(0x63F2CB5BD86321E4), /* 10**43 */
    UINT64_C(0x64C7BF19673DF52E), /* 10**44 */
    UINT64_C(0x6599AEDFC10D727A), /* 10**45 */
    UINT64_C(0x66701A97B150CF18), /* 10**46 */
    UINT64_C(0x6746109ECED2816F), /* 10**47 */
    UINT64_C(0x681794C6828721CB), /* 10**48 */
    UINT64_C(0x68ED79F82328EA3E), /* 10**49 */
    UINT64_C(0x69C46C3B15F99267), /* 10**50 */
    UINT64_C(0x6A958749DB77F700), /* 10**51 */
    UINT64_C(0x6B6AE91C5255F4C0), /* 10**52 */
    UINT64_C(0x6C42D1B1B375B8F8), /* 10**53 */
    UINT64_C(0x6D13861E20532736), /* 10**54 */
    UINT64_C(0x6DE867A5A867F104), /* 10**55 */
    UINT64_C(0x6EC140C78940F6A2), /* 10**56 */
    UINT64_C(0x6F9190F96B91344B), /* 10**57 */
    UINT64_C(0x7065F537C675815E), /* 10**58 */
    UINT64_C(0x713F7285B812E1B5), /* 10**59 */
    UINT64_C(0x720FA793930BCD11), /* 10**60 */
    UINT64_C(0x72E3917877CEC055), /* 10**61 */
    UINT64_C(0x73BC75D695C2706B), /* 10**62 */
    UINT64_C(0x748DC9A61D998643), /* 10**63 */
    UINT64_C(0x75613C0FA4FFE7D3), /* 10**64 */
    UINT64_C(0x76398B138E3FE1C8), /* 10**65 */
    UINT64_C(0x770BF6EC38E7ED1D), /* 10**66 */
    UINT64_C(0x77DEF4A74721E864), /* 10**67 */
    UINT64_C(0x78B6B1D118EA627E), /* 10**68 */
    UINT64_C(0x798A2F22AF927D8E), /* 10**69 */
    UINT64_C(0x7A5CBAEB5B771CF2), /* 10**70 */
    UINT64_C(0x7B33E9A63254E42F), /* 10**71 */
    UINT64_C(0x7C087207DF750E9D), /* 10**72 */
    UINT64_C(0x7CDA8E89D7525244), /* 10**73 */
    UINT64_C(0x7DB1322C4D26E6D6), /* 10**74 */
    UINT64_C(0x7E86BF5BB0385045), /* 10**75 */
    UINT64_C(0x7F586F329C466457), /* 10**76 */
};

/* Compare of two doubles, "D COMP2 a,b" then IF = / >= / <= GO: the sign of a - b. */
static int dcmp(uint64_t a, uint64_t b)
{
    return planc_fx_cmp(a, b, 1);
}

/*
 * U 0B84: shift the 64-bit number at the pointer, high word first. A positive count is a
 * shift to the left, a negative one to the right (logical). The routine has branches for
 * counts of 32 and more; they go through "W SHL x,0x20", a shift by the size of the
 * operand, which the manual calls an illegal operand value (ND5 10.24). The number being
 * shifted here is a value between 0.1 and 1.0 and the count is its exponent minus 4,
 * between -7 and 0 (a value of exactly 1.0 gives -3): those branches are not entered, and
 * a count that would enter them stops the program instead of guessing what that
 * instruction leaves.
 */
static void shift64(uint32_t *h, uint32_t *l, int32_t count)
{
    uint32_t n;
    if (count == 0)
    {
        return;
    }
    if (count > 31 || count < -31)
    {
        planc_stop("#UTRE: a shift of 32 or more bits (U 0B84): not reached by any value seen; "
                   "what the machine leaves for it is not known (BUGS.md H21)");
    }
    if (count > 0)
    {
        n = (uint32_t)count;
        *h = (*h << n) | (*l >> (32u - n));
        *l = *l << n;
    }
    else
    {
        n = (uint32_t)(-count);
        *l = (*l >> n) | (*h << (32u - n));
        *h = *h >> n;
    }
}

/*
 * U 0C01: the 64-bit number times ten. Gives 0 where the routine leaves with RETK:
 * the part of the product above 64 bits is not zero (U 0C2E).
 *   A negative number is negated first and the result negated back (the sign flag in the
 *   frame is +1 or -1); the high word of the product is the low word of H * 10 plus the
 *   carry word of L * 10 (W UMUL, ND5 11.15: the upper half of the product goes to the
 *   register, the lower half to the operand).
 *   U 0C34 tests bit 3 of the status register after the addition (IF ST GO 3,...). Bit 3
 *   is not one of the data status bits of Table 7 (Z C S O are bits 5, 6, 7, 9), and what
 *   sets it was not found. The addition cannot carry out while the high word is below
 *   0x19999999 (the digits are cut to 28 bits after each step, and the first number is at
 *   most 0x10000000), so the test is not reached; a carry out stops the program.
 */
int planc_real_mul10(uint32_t *h, uint32_t *l)
{
    uint32_t hh = *h;
    uint32_t ll = *l;
    uint64_t plo;
    uint64_t phi;
    uint32_t nh;
    int negative = 0;
    if ((hh & 0x80000000u) != 0u)
    {
        uint32_t nl = 0u - ll;
        hh = ~hh + (ll == 0u ? 1u : 0u);
        ll = nl;
        negative = 1;
    }
    plo = (uint64_t)ll * 10u;
    phi = (uint64_t)hh * 10u;
    if ((uint32_t)(phi >> 32) != 0u)
    {
        return 0;
    }
    nh = (uint32_t)phi + (uint32_t)(plo >> 32);
    if (nh < (uint32_t)phi)
    {
        planc_stop("#UTRE: carry out of the high word (U 0C34): bit 3 of the status register "
                   "is not known (BUGS.md H21)");
    }
    ll = (uint32_t)plo;
    if (negative)
    {
        uint32_t nl = 0u - ll;
        nh = ~nh + (ll == 0u ? 1u : 0u);
        ll = nl;
    }
    *h = nh;
    *l = ll;
    return 1;
}

/*
 * U 0A37: the blanks and the sign in front of a number that takes `need` characters
 * (the digits, the point, and the sign place counted in `need`).
 *      need = need - 1 if there is no sign (the sign is a blank)
 *      need + 1 more than the width: the star field, the answer is minus its length
 *      width - need - 1 blanks, then the sign if there is one
 * Gives the number of characters written, or minus the star field. (The first routine of
 * the library for integers, planc_io.c spasi, counts the sign inside `need` the other way.)
 */
static uint32_t spasr(uint32_t dev, uint32_t width, uint32_t sign, uint32_t need)
{
    uint32_t count = 0u;
    uint32_t m = need;
    uint32_t blanks;
    if (sign == ' ')
    {
        m--;
    }
    if (planc_s4(m + 1u) > planc_s4(width))
    {
        return 0u - planc_star_field(dev, width);
    }
    blanks = width - m - 1u;
    while (blanks != 0u)
    {
        planc_outbt(dev, ' ');
        count++;
        blanks--;
    }
    if (sign != ' ')
    {
        planc_outbt(dev, sign);
        count++;
    }
    return count;
}

/* One digit: the number times ten, the top four bits are the digit (U 0880: W SHA by -28,
 * AND 0F, plus 30), sent to the device; then the number is cut to 28 bits. 0 when the
 * multiply left with RETK. */
static int put_digit(uint32_t dev, uint32_t *h, uint32_t *l, uint32_t *count)
{
    uint32_t d;
    if (!planc_real_mul10(h, l))
    {
        return 0;
    }
    d = (uint32_t)(planc_s4(*h) >> 28) & 0xFu;
    planc_outbt(dev, 0x30u + d);
    (*count)++;
    *h &= 0x0FFFFFFFu;
    return 1;
}

static void put_char(uint32_t dev, uint32_t c, uint32_t *count)
{
    planc_outbt(dev, c);
    (*count)++;
}

/* What format_e and format_f need: the device, the field, the digits after the point, the
 * decimal exponent and the fixed point number h:l the digits are taken from. */
typedef struct
{
    uint32_t dev;
    uint32_t width;
    uint32_t sign;
    int32_t dec;
    int32_t exp10;
    uint32_t h;
    uint32_t l;
} real_fmt;

/* U 0846: E and D. The number is in h:l as a fixed point number, four bits before the
 * point. `exp10` is the decimal exponent, `dec` the digits after the point. */
static int format_e(const real_fmt *fm, uint32_t *count)
{
    uint32_t dev = fm->dev;
    int32_t dec = fm->dec;
    int32_t exp10 = fm->exp10;
    uint32_t h = fm->h;
    uint32_t l = fm->l;
    uint32_t n = 0u;
    uint32_t r = spasr(dev, fm->width, fm->sign, (uint32_t)dec + 6u);
    int is_zero;
    n += r;
    if (planc_s4(n) < 0)
    {
        *count = n;
        return 1;
    }
    /* U 0867: the comparison is of the fixed point number read as a double */
    is_zero = dcmp(((uint64_t)h << 32) | l, K_ZERO) == 0;
    if (is_zero)
    {
        put_char(dev, '0', &n);
    }
    else
    {
        exp10--;
        if (!put_digit(dev, &h, &l, &n))
        {
            return 0;
        }
    }
    put_char(dev, '.', &n);
    while (dec != 0)
    {
        dec--;
        if (!put_digit(dev, &h, &l, &n))
        {
            return 0;
        }
    }
    put_char(dev, 'E', &n);
    if (exp10 >= 0)
    {
        put_char(dev, '+', &n);
    }
    else
    {
        exp10 = -exp10;
        put_char(dev, '-', &n);
    }
    put_char(dev, 0x30u + (uint32_t)(exp10 / 10), &n);
    put_char(dev, 0x30u + (uint32_t)(exp10 % 10), &n);
    *count = n;
    return 1;
}

/* U 094B: F. */
static int format_f(const real_fmt *fm, uint32_t *count)
{
    uint32_t dev = fm->dev;
    int32_t dec = fm->dec;
    int32_t exp10 = fm->exp10;
    uint32_t h = fm->h;
    uint32_t l = fm->l;
    uint32_t n = 0u;
    int32_t before = exp10 < 1 ? 1 : exp10;
    int32_t i;
    n += spasr(dev, fm->width, fm->sign, (uint32_t)(before + 1 + dec));
    if (planc_s4(n) < 0)
    {
        *count = n;
        return 1;
    }
    if (exp10 > 0)
    {
        for (i = exp10; i != 0; i--)
        {
            if (!put_digit(dev, &h, &l, &n))
            {
                return 0;
            }
        }
    }
    else
    {
        put_char(dev, '0', &n);
    }
    put_char(dev, '.', &n);
    if (dec > 0)
    {
        while (exp10 < 0 && dec > 0)
        {
            put_char(dev, '0', &n);
            dec--;
            exp10++;
        }
        while (dec > 0)
        {
            dec--;
            if (!put_digit(dev, &h, &l, &n))
            {
                return 0;
            }
        }
    }
    *count = n;
    return 1;
}

/* The number being printed, scaled: the value, its decimal exponent, and the fixed
 * point number h:l the digits are taken from. `stars` is set when it does not fit. */
typedef struct
{
    uint64_t v;
    int32_t exp10;
    uint32_t h;
    uint32_t l;
    int stars;
} scaled;

/* U 0747 to 07FB: the decimal exponent, the value moved into 0.1 to 1.0, the rounding
 * and the shift into the fixed point number. */
static void scale_number(scaled *sc, int32_t dec, int is_f)
{
    /* U 0747: the decimal exponent, the value moved into 0.1 to 1.0 */
    int over;
    int32_t e = (int32_t)((uint32_t)(sc->v >> 32) >> 22) - 256;
    uint64_t d1 = planc_fx_mul(planc_fx_from_int(e, 1, 0), K_LOG2, 1);
    int32_t w3 = (int32_t)planc_fx_to_int(d1, 1, &over);
    int32_t w4;
    uint32_t hv;
    uint32_t lv;
    int carry_case = 0;
    sc->exp10 = w3;
    if (w3 >= 0)
    {
        sc->v = planc_fx_div(sc->v, planc_real_pow10[w3], 1);
    }
    else
    {
        sc->v = planc_fx_mul(sc->v, planc_real_pow10[-w3], 1);
    }
    if (dcmp(sc->v, K_TENTH) < 0)
    {
        sc->exp10--;
        sc->v = planc_fx_mul(sc->v, K_TEN, 1);
    }
    else if (dcmp(sc->v, K_ONE) > 0)
    {
        sc->exp10++;
        sc->v = planc_fx_mul(sc->v, K_TENTH, 1);
    }
    /* U 07A6: the digits wanted, and 0.5 * 10**-digits added (the word at data
     * 0698, which the routine adds to the count, holds 0) */
    w4 = dec + 1;
    if (is_f)
    {
        w4 = w4 + sc->exp10 - 1;
    }
    if (w4 >= 0 && w4 < 20)
    {
        uint64_t d4 = planc_fx_div(K_HALF, planc_real_pow10[w4], 1);
        sc->v = planc_fx_add(d4, sc->v, 1);
        if (dcmp(sc->v, K_ONE) >= 0)
        {
            sc->exp10++;
            if (sc->exp10 > 0x4B)
            {
                sc->stars = 1;
            }
            else
            {
                sc->h = 0x01999999u; /* 0.1 with four bits before the point */
                sc->l = 0x9999999Au;
                carry_case = 1;
            }
        }
    }
    if (!sc->stars && !carry_case)
    {
        /* U 07FB: 1 . 54 bits . 9 zeros, shifted so that four bits stand before
         * the point */
        hv = (uint32_t)(sc->v >> 32);
        lv = (uint32_t)sc->v;
        sc->h = ((hv << 9) + ((lv >> 23) & 0x1FFu)) | 0x80000000u;
        sc->l = lv << 9;
        shift64(&sc->h, &sc->l, (int32_t)(hv >> 22) - 0x104);
    }
}

int planc_real_out(uint32_t dev, uint32_t letter, uint32_t width, uint32_t decimals, uint32_t hi,
                   uint32_t lo, uint32_t *count)
{
    uint32_t up = letter & 0xDFu;
    int is_f = !(up == 'E' || up == 'D');
    uint32_t sign = ' ';
    int32_t exp10 = 0;
    int32_t dec;
    uint64_t v = ((uint64_t)hi << 32) | lo;
    uint32_t h = hi;
    uint32_t l = lo;
    int stars = 0;
    real_fmt fm;

    *count = 0u;
    /* U 06D8 to 06F2: a letter other than E, D, F, and a width of 0, mean 9 and 2 */
    if ((is_f && up != 'F') || width == 0u)
    {
        width = 9u;
        decimals = 2u;
    }
    dec = (int32_t)decimals;

    if (dcmp(v, K_ZERO) != 0)
    {
        if (dcmp(v, K_ZERO) < 0)
        {
            sign = '-';
            v &= ~(UINT64_C(1) << 63); /* F1 ABS: the sign bit of the high word */
        }
        if (dcmp(v, K_MAX) > 0)
        {
            stars = 1; /* U 072F: the star field, and 0 characters are counted */
        }
        else if (dcmp(v, K_MIN) < 0)
        {
            exp10 = 0; /* U 073B: too small: zero */
            v = K_ZERO;
            h = 0u;
            l = 0u;
        }
        else
        {
            scaled sc;
            sc.v = v;
            sc.exp10 = exp10;
            sc.h = h;
            sc.l = l;
            sc.stars = stars;
            scale_number(&sc, dec, is_f);
            exp10 = sc.exp10;
            h = sc.h;
            l = sc.l;
            stars = sc.stars;
        }
    }
    if (stars)
    {
        planc_star_field(dev, width);
        return 1;
    }
    fm.dev = dev;
    fm.width = width;
    fm.sign = sign;
    fm.dec = dec;
    fm.exp10 = exp10;
    fm.h = h;
    fm.l = l;
    if (is_f)
    {
        return format_f(&fm, count);
    }
    return format_e(&fm, count);
}
