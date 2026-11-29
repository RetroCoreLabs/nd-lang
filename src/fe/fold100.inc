/* fold100.inc - part of lower.c: arithmetic between constants as PLANC-100 F does it.
 *
 * THE FOUR OPERATORS WHERE PLANC-100 F IS NOT PLANC-500 G: / MOD ** SHIFT
 *
 * Rule: PLANC-100 F works a part between constants out when it compiles, in 32 bits, as
 *   PLANC-500 G does (fold_constants in lower.c). + - * AND OR XOR NOT, the minus, ABS and
 *   the six relations gave the same 32 bits on both compilers; the four operators here did
 *   not, so each has a function of its own.
 * Why: the constant must be the one the real compiler puts into the object, and the part
 *   must not be left an operation: the ND-100 back end refuses an operation of four bytes
 *   between constants, which stopped the chat sources CHATKT (2**XFSEC) and CHATTST
 *   (bigBuf(8 + 300), 65 + (299 MOD 26)). BUGS.md nd100 D22.
 * Evidence: the probes tests/oracle100 KG1 to KGJ (made by tools/oracle/genkg100.py), every
 *   value printed by the program the real PLANC-100 F and BRF-LINKER built, and no
 *   reference to 5IMU, 5IDV or 5IMOD in any of the objects: the values are constants there.
 *   The table of every value is docs/be-nd100/const-patterns.md.
 * Widths: every value here is a 32-bit pattern in a uint32_t. The words of the ND-100 are
 *   16 bits and are held in uint16_t where the real routine works word by word
 *   (fold100_div). No host division, shift or conversion of a negative number is
 *   relied on: the sign is taken off first and put back by a subtraction from 0.
 */

/*
 * A CONSTANT DIVISION IS WHAT THE COMPILER'S OWN COPY OF 5IDV GIVES, RUN WORD BY WORD
 *
 * Rule: "a / b" between constants is the 32-bit value the library routine 5IDV (the 32-bit
 *   divide of PLANC-1BANK) leaves in A,D for the dividend a and the divisor b. That is the
 *   quotient cut towards zero for almost every pair, and not the quotient for these:
 *     "c / 0" is 1 for c from 0 to 65535, 3 up to 131071, 7 up to 262143 and so on up to
 *       65535 for c from 1073741824; the same with a minus for a negative c; 0 for
 *       -2147483648 (the shift-and-subtract way, below, run with a divisor of 0);
 *     -2147483648 divided by 65536, 32768, -32768, 65535, -65536 gives -1, -1, -65536,
 *       -1, 1 (KGJ): the quotient needs more than 16 bits, which the shift-and-subtract
 *       way cannot give, and the three-step redo of the RDIV way loses the sign of -32768.
 * Why: PLANC-100 F holds 5IDV word for word in its own program file (words 164551B to
 *   165002B of PLANC-100-F00:PROG are 5IMU and 5IDV as they stand in a linked program, only
 *   two address words differ) and what it gives for a constant division is what that
 *   routine gives. Ours runs the same instructions, with 16-bit words, so every pair gives
 *   the real value without a table of answers. The manual gives a division its quotient
 *   (RM 6288); where the routine does not, the difference is real-compiler-faults.md 1.20.
 * The routine (tests/nd100-golden/LH.PROG, byte-swapped, file words 3607B to 3770B; the
 *   numbers in the comments below are those file words): the dividend high/low word at
 *   ,B -170/-167, the divisor high/low word at ,B -172/-171.
 *     3613-3627  a divisor from -32768 to 32767 (not 0) goes the RDIV way, every other the
 *                shift-and-subtract way (a divisor of 0 too: the routine has no test for 0).
 *     3630-3637  one RDIV with Z cleared first; no overflow: the quotient is A, made 32 bits
 *                with SAD SHR 20.
 *     3640-3702  overflow: the signs taken off, three RDIVs on the parts, the sign put back.
 *     3703-3770  the shift-and-subtract loop: a 16-bit quotient.
 * RDIV (ND-06.014 pages 3-45 and 3-46): AD / sr, the quotient into A, the remainder into D,
 *   the remainder with the sign of the dividend; Z set on an overflow. On an overflow the
 *   manual gives NO value for A and D (its example table leaves them blank). Here an
 *   overflow keeps the low 16 bits of the quotient in A and the remainder in D. That is NOT
 *   from the manual: in this routine A,D of an overflowing RDIV are used in one case only,
 *   the first RDIV of the three-step redo for -2147483648 / 1 and -2147483648 / -1, and this
 *   choice gives the measured -2147483648 for both (KGA, KGD). BUGS.md nd100 D25.
 * Evidence: KG1, KG2, KGA, KGD, KGH, KGJ (every value printed by the program the real
 *   PLANC-100 F built; the table is docs/be-nd100/const-patterns.md). At run time the same
 *   routine gives 100000 / 0 = 3 (probe LH; docs/be-nd100/long-patterns.md 13).
 * Limit: a divisor of -2147483648 makes the loop at 3731B never end (probe KGF: the real
 *   compiler never finishes); ours gives the quotient there, 0 or 1 (BUGS.md nd100 D25).
 *   PLANC-500 G gives other values for a divisor of 0 (fold_constants); nothing here is
 *   used for the ND-500 or the host.
 * Widths: every register is a uint16_t; the carry C is 0 or 1. No host division of a
 *   negative number is relied on: RDIV divides the sizes and puts the signs back.
 */

/* RDIV: AD / sr as two's complement numbers. Returns 1 when Z is set (overflow). */
static int fold100_rdiv(uint16_t *a, uint16_t *d, uint16_t sr)
{
    const uint32_t ad = ((uint32_t)*a << 16) | *d;
    const int nad = (ad & 0x80000000u) != 0;
    const int nsr = (sr & 0x8000u) != 0;
    const uint32_t mad = nad ? 0u - ad : ad;
    const uint32_t msr = nsr ? (uint32_t)(0x10000u - sr) : sr;
    uint32_t q;
    uint32_t r;
    int over;
    if (msr == 0)
    {
        return 1; /* not reached from 5IDV: the RDIV way is never taken for a divisor of 0 */
    }
    q = mad / msr;
    r = mad % msr;
    /* the quotient fits 16 bits with sign: up to 32767, or 32768 when it is negative */
    over = (nad != nsr) ? (q > 0x8000u) : (q > 0x7FFFu);
    q = (nad != nsr) ? 0u - q : q;
    r = nad ? 0u - r : r;
    *a = (uint16_t)(q & 0xFFFFu);
    *d = (uint16_t)(r & 0xFFFFu);
    return over;
}

/* RADD AD1 CM1 CLD SD DD ; RADD ADC CM1 CLD SA DA: AD made negative (two's complement) */
static void fold100_neg_ad(uint16_t *a, uint16_t *d)
{
    const unsigned c = (*d == 0) ? 1u : 0u; /* the carry out of ~D + 1 */
    *d = (uint16_t)(~*d + 1u);
    *a = (uint16_t)(~*a + c);
}

/* 3703-3770: the shift-and-subtract way. a,d the dividend, vh,vl the divisor. */
static uint32_t fold100_div_loop(uint16_t a, uint16_t d, uint16_t vh, uint16_t vl)
{
    /* 3703-3705: K is the top bit of divisor-high XOR A */
    const int k = ((uint16_t)(vh ^ a) & 0x8000u) != 0;
    uint16_t t;
    uint16_t x;
    unsigned m;
    uint32_t r;
    if (a & 0x8000u)
    { /* 3706-3710: the dividend made positive */
        fold100_neg_ad(&a, &d);
    }
    if (vh & 0x8000u)
    { /* 3714-3721: the divisor made positive and stored back */
        fold100_neg_ad(&vh, &vl);
    }
    /* 3722-3736: L is the divisor's high word; X = 0, T = 0; while L < A (with sign): AD one
     * place right with a 0 coming in (SAD ZIN SHR 1), the bit that fell out into the top of
     * T (SHT LIN SHR 1), X counts. A high word of 100000B is negative, so -2147483648 is not
     * shifted at all. */
    x = 0;
    t = 0;
    while ((int16_t)vh < (int16_t)a)
    {
        m = d & 1u;
        d = (uint16_t)((d >> 1) | ((a & 1u) << 15));
        a = (uint16_t)(a >> 1);
        t = (uint16_t)((t >> 1) | (m << 15));
        x++;
    }
    /* 3741: X = ~X; the JNC at 3761 adds 1 to X and jumps while X is negative: X + 1 rounds */
    x = (uint16_t)~x;
    for (;;)
    {
        /* 3742-3747: AD - divisor: RSUB ST DD sets C when there is no borrow, then RADD ADC,
         * AAA -1, SUB ,B -172 */
        const uint16_t sd = (uint16_t)(d - vl);
        const unsigned c = (d >= vl) ? 1u : 0u;
        const uint16_t sa = (uint16_t)(a + c - 1u - vh);
        /* 3750-3755: T one place left, its top bit into the link (SHT 1); when the difference
         * is not negative (JAN) a 1 into T and the difference kept (STD ,B -170) */
        m = (t >> 15) & 1u;
        t = (uint16_t)(t << 1);
        if ((sa & 0x8000u) == 0)
        {
            t |= 1u;
            a = sa;
            d = sd;
        }
        /* 3756-3760: AD one place left with the link coming in (SAD LIN 1) */
        a = (uint16_t)((a << 1) | (d >> 15));
        d = (uint16_t)((d << 1) | m);
        x = (uint16_t)(x + 1u);
        if ((x & 0x8000u) == 0)
        {
            break;
        }
    }
    /* 3762-3770: the quotient is T with a high word of 0, made negative when K is set */
    r = t;
    return k ? 0u - r : r;
}

static uint32_t fold100_div(uint32_t ua, uint32_t ub)
{
    uint16_t a = (uint16_t)(ua >> 16);
    uint16_t d = (uint16_t)(ua & 0xFFFFu);
    const uint16_t vh = (uint16_t)(ub >> 16);
    const uint16_t vl = (uint16_t)(ub & 0xFFFFu);
    uint16_t t;
    uint16_t lo;
    uint16_t bit;
    uint16_t q1;
    uint16_t q2;
    unsigned c;
    int k;
    if (ub == 0x80000000u)
    {
        /* the loop at 3731B never ends (KGF); see Limit above */
        const uint32_t m = (ua & 0x80000000u) ? 0u - ua : ua;
        return m == 0x80000000u ? 1u : 0u;
    }
    /* 3613-3627: the RDIV way when the high word is 0 and the low word from 1 to 32767, or
     * the high word is -1 and the low word negative */
    if (!((vh == 0 && vl != 0 && (vl & 0x8000u) == 0) || (vh == 0xFFFFu && (vl & 0x8000u))))
    {
        return fold100_div_loop(a, d, vh, vl);
    }
    /* 3630-3637: one RDIV; no overflow: A made 32 bits with its sign (SAD SHR 20) */
    {
        uint16_t qa = a;
        uint16_t qd = d;
        if (!fold100_rdiv(&qa, &qd, vl))
        {
            return (qa & 0x8000u) ? (0xFFFF0000u | qa) : qa;
        }
    }
    /* 3640-3647: K is the top bit of A XOR the divisor's low word; the dividend made
     * positive (-2147483648 stays 100000B 0) */
    k = ((uint16_t)(a ^ vl) & 0x8000u) != 0;
    if (a & 0x8000u)
    {
        fold100_neg_ad(&a, &d);
    }
    lo = d;
    /* 3650-3652: T the size of the divisor (-32768 stays 100000B, which RDIV reads as
     * -32768) */
    t = (vl & 0x8000u) ? (uint16_t)(~vl + 1u) : vl;
    /* 3653-3656: (0 : high word) over T, the quotient kept at ,B -170 */
    d = a;
    a = 0;
    (void)fold100_rdiv(&a, &d, t);
    q1 = a;
    /* 3657-3664: A = the remainder, D = the low word (SWAP SD DA); the low word's last bit
     * kept in X; AD one place right with its sign (SAD SHR 1), over T */
    bit = (uint16_t)(lo & 1u);
    a = d;
    d = lo;
    d = (uint16_t)((d >> 1) | ((a & 1u) << 15));
    a = (uint16_t)((a >> 1) | (a & 0x8000u));
    (void)fold100_rdiv(&a, &d, t);
    /* 3665-3666: AD one place left (SAD 1); A kept at ,B -167 */
    a = (uint16_t)((a << 1) | (d >> 15));
    d = (uint16_t)(d << 1);
    q2 = a;
    /* 3667-3671: (0 : D + X) over T */
    d = (uint16_t)(d + bit);
    a = 0;
    (void)fold100_rdiv(&a, &d, t);
    /* 3672-3675: low word = that quotient + ,B -167 (ADD sets C); high word = ,B -170 + C */
    c = ((uint32_t)a + q2) > 0xFFFFu ? 1u : 0u;
    d = (uint16_t)(a + q2);
    a = (uint16_t)(q1 + c);
    /* 3676-3701: the sign put back when K is set */
    if (k)
    {
        fold100_neg_ad(&a, &d);
    }
    return ((uint32_t)a << 16) | d;
}

/*
 * MOD BETWEEN CONSTANTS IS a - (a / b) * b, IN 32 BITS THAT WRAP
 *
 * Rule: "a MOD b" is a - (a / b) * b with the division of fold100_div. So the sign is the
 *   left operand's (-7 MOD 3 = -1, 7 MOD -3 = 1) and "a MOD 0" is a: the quotient is
 *   multiplied by 0.
 * Why: that is how the library does it - 5IMOD is PLANC code, "a - (a / b) * b" with 5IDV
 *   and 5IMU (docs/be-nd100/long-patterns.md 13) - and what PLANC-100 F gives.
 * Evidence: KG1 (7 MOD 3 = 1, -7 MOD 3 = -1, 7 MOD -3 = 1, -7 MOD -3 = -1), KG3 (7 MOD 0 =
 *   7, -7 MOD 0 = -7), KGA (0 MOD 0 = 0, 100 MOD 0 = 100, -2147483648 MOD -1 = 0), KGD
 *   (1000000 MOD 70000 = 20000), KGH (-7 MOD 32768 = -7, 100000 MOD -32768 = 1696).
 * Limit: where the real division is not the quotient (fold100_div) MOD follows it:
 *   -2147483648 MOD 65536 is -2147418112 (KGJ), as in PLANC-100 F.
 */
static uint32_t fold100_mod(uint32_t ua, uint32_t ub)
{
    return ua - (fold100_div(ua, ub) * ub);
}

/*
 * ** BETWEEN CONSTANTS: THE EXPONENT IS ITS LOW 16 BITS, READ WITH SIGN
 *
 * Rule: "a ** n" is the product of n factors a in 32 bits that wrap, where n is the low
 *   16 bits of the exponent read with sign. A negative n gives 1 for the base 1, 1 or -1
 *   for the base -1 (-1 for an odd n) and 0 for every other base, 0 too.
 * Why: PLANC-100 F gives these values; PLANC-500 G takes all 32 bits of the exponent
 *   (fold_constants), so "7 ** 65537" is 7 here and something else there.
 * Evidence: KG4 (2 ** 10 = 1024, 2 ** 31 = -2147483648, 2 ** 32 = 0, 3 ** 40 = 689956897,
 *   (-2) ** 31 = -2147483648, 0 ** 0 = 1, 2 ** 0 = 1), KG5 (2 ** -1 = 0, 1 ** -1 = 1,
 *   (-1) ** -3 = -1, 0 ** -1 = 0), KGE ((-1) ** -2 = 1, (-2) ** -1 = 0, 3 ** -1 = 0,
 *   (-1) ** -1 = -1, 1 ** -2 = 1, 2 ** -2 = 0, 3 ** 100 = -818408495, (-3) ** 101 =
 *   -1839741811, 7 ** 65536 = 1, 7 ** 65537 = 7), KGH (3 ** 32768 = 0, 3 ** 65535 = 0,
 *   3 ** 65539 = 27, 3 ** -65535 = 3).
 * Limit: how PLANC-100 F gets there (a loop, or squaring) is not known; wrapping products
 *   are the same 32 bits in any order, so the product is made by squaring.
 */
static uint32_t fold100_pow(uint32_t ua, uint32_t ub)
{
    uint16_t n = (uint16_t)(ub & 0xFFFFu); /* the exponent: 16 bits */
    uint32_t f = ua;
    uint32_t r = 1;
    if (n & 0x8000u) /* negative when read with sign */
    {
        return ua == 1u ? 1u : ua == 0xFFFFFFFFu ? ((n & 1u) ? 0xFFFFFFFFu : 1u) : 0u;
    }
    while (n)
    {
        if (n & 1u)
        {
            r *= f;
        }
        f *= f;
        n = (uint16_t)(n >> 1);
    }
    return r;
}

/*
 * SHIFT BETWEEN CONSTANTS: THE COUNT IS ITS LOW 6 BITS, READ WITH SIGN
 *
 * Rule: "a SHIFT n" takes the low six bits of n as a number from -32 to 31. 0 to 31: a
 *   goes that many places left, bits falling out. -1 to -31: right, the sign bit filling
 *   in. -32: a as it is.
 * Why: PLANC-100 F gives these values. Six bits with sign is the count of the ND-100's
 *   own shift instructions (SHD, SAD), which is where the rule most likely comes from;
 *   that was not looked up in the compiler's code. PLANC-500 G takes the low BYTE of the
 *   count and leaves the value alone outside -31 to 31 (fold_constants).
 * Evidence: KG6 (7 SHIFT 2 = 28, -8 SHIFT -1 = -4, 1 SHIFT 31 = -2147483648, -8 SHIFT -31 =
 *   -1), KG7 (1 SHIFT 32 = 1, 1 SHIFT 40 = 0, -8 SHIFT -32 = -8, 64 SHIFT 250 = 1, 1 SHIFT
 *   257 = 2, 1 SHIFT -250 = 64), KGB (1 SHIFT 63 = 0, 64 = 1, 65 = 2, 96 = 1, 127 = 0,
 *   223 = -2147483648, 224 = 1, 225 = 0), KGC (1073741824 SHIFT -31 = 0, -32 =
 *   1073741824, -33 = 0, -63 = -2147483648, -65 = 536870912; -8 SHIFT -40 = -134217728).
 * Limit: the value for a count of -32 was measured under the emulator nd100x only; if it
 *   comes from a shift instruction with the count 40B, a real machine was not asked.
 */
static uint32_t fold100_shift(uint32_t ua, uint32_t ub)
{
    int c = (int)(ub & 0x3Fu);
    if (c > 31)
    {
        c -= 64;
    }
    if (c == -32)
    {
        return ua;
    }
    if (c >= 0)
    {
        return ua << c;
    }
    /* right, keeping the sign: written out so that no host shift of a negative number is
     * relied on */
    return ua & 0x80000000u ? ~(~ua >> -c) : ua >> -c;
}
