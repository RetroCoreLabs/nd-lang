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
 *   (fold100_div_zero). No host division, shift or conversion of a negative number is
 *   relied on: the sign is taken off first and put back by a subtraction from 0.
 */

/*
 * A CONSTANT DIVIDED BY THE CONSTANT 0 IS WHAT THE COMPILER'S OWN DIVIDE ROUTINE LEAVES
 *
 * Rule: "c / 0" is 1 for c from 0 to 65535, 3 up to 131071, 7 up to 262143 and so on up to
 *   65535 for c from 1073741824; the same with a minus for a negative c; 0 for -2147483648.
 * Why: PLANC-100 F holds the library routine 5IDV (the 32-bit divide of PLANC-1BANK) word
 *   for word in its own program file - words 164551B to 165002B of PLANC-100-F00:PROG
 *   (counted from 0) are 5IMU and 5IDV as they stand in a linked program at 3140B to
 *   3371B, only the two address words at 3205B and 3206B differ - and what it gives for a
 *   constant division is what that routine gives.
 *   The routine has no test for a divisor of 0: it takes the path for a divisor that does
 *   not fit 16 bits (3303B to 3371B), and that path is written out below, instruction by
 *   instruction, for a divisor of 0. The manual gives "c / 0" no value (RM 7566: overflow
 *   is found by "hardware checks only", and this path makes no hardware division), so the
 *   real compiler's value is taken.
 * Evidence: KG2 (7 / 0 = 1, -7 / 0 = -1, 0 / 0 = 1), KGA (100 / 0 = 1, 1 / 0 = 1, -1 / 0 =
 *   -1, -100 / 0 = -1, 2147483647 / 0 = 65535, -2147483648 / 0 = 0). At run time the same
 *   routine gives 100000 / 0 = 3 (probe LH; docs/be-nd100/long-patterns.md 13).
 * Limit: only the divisor 0. For every other divisor see fold100_div.
 */
static uint32_t fold100_div_zero(uint32_t dividend)
{
    /* the registers of the ND-100, 16 bits each; M is the link, the bit a shift pushes out */
    uint16_t a = (uint16_t)(dividend >> 16);
    uint16_t d = (uint16_t)(dividend & 0xFFFFu);
    uint16_t t = 0;
    uint16_t x = 0;
    unsigned m = 0;
    /* 3303-3305: K is the top bit of divisor-high XOR dividend-high; the divisor is 0 */
    const int negative = (a & 0x8000u) != 0;
    uint32_t r;

    if (negative)
    { /* 3306-3310: the dividend made positive */
        d = (uint16_t)(0u - d);
        a = (uint16_t)(~a + (d == 0 ? 1u : 0u));
    }
    /* 3327-3336: while the divisor's high word (0) is below the dividend's high word, read
     * with sign (SKP IF DL LST SA): the dividend one place right with a 0 coming in (SAD ZIN
     * SHR 1), the bit that fell out into the top of T (SHT LIN SHR 1), X counts. A high word
     * of 100000B is negative, so -2147483648 is not shifted at all. */
    while ((a & 0x8000u) == 0 && a != 0)
    {
        m = d & 1u;
        d = (uint16_t)((d >> 1) | ((a & 1u) << 15));
        a = (uint16_t)(a >> 1);
        t = (uint16_t)((t >> 1) | (m << 15));
        x++;
    }
    /* 3341-3361: X + 1 rounds. In each the divisor is subtracted (3344-3347; it is 0, so the
     * words stay as they are), T goes one place left and its top bit into the link (SHT 1),
     * a 1 goes into T when the high word is not negative (JAN, BSET ONE 0 DT), and the
     * dividend goes one place left with the link coming in (SAD LIN 1). */
    x = (uint16_t)(x + 1);
    while (x)
    {
        m = (t >> 15) & 1u;
        t = (uint16_t)(t << 1);
        if ((a & 0x8000u) == 0)
        {
            t |= 1u;
        }
        a = (uint16_t)((a << 1) | (d >> 15));
        d = (uint16_t)((d << 1) | m);
        x--;
    }
    /* 3362-3370: the quotient is T with a high word of 0, made negative when K is set */
    r = t;
    return negative ? 0u - r : r;
}

/*
 * A CONSTANT DIVISION WITH A DIVISOR THAT IS NOT 0 IS THE QUOTIENT, CUT TOWARDS ZERO
 *
 * Rule: "a / b" between constants, b not 0, is the quotient of the two 32-bit values with
 *   the part behind the point dropped (-7 / 3 = -2, 7 / -3 = -2); -2147483648 / -1 is
 *   -2147483648.
 * Why: that is integer division (RM 6288) and what PLANC-100 F gives - EXCEPT in the
 *   cases below, where the real compiler's own divide routine (5IDV, see
 *   fold100_div_zero) gives another value than the quotient. There ours gives the
 *   quotient and the object differs: a written difference, BUGS.md nd100 D25, decided by
 *   the owner for every place where the real compiler's result is not the manual's.
 *     -2147483648 / 65536  real -1         quotient -32768      (probe KGJ)
 *     -2147483648 / 32768  real -1         quotient -65536
 *     -2147483648 / -32768 real -65536     quotient 65536
 *     -2147483648 / 65535  real -1         quotient -32768
 *     -2147483648 / -65536 real 1          quotient 32768
 *     any constant / -2147483648: the real compiler never finishes (probe KGF: the loop
 *       at 3331B never ends when the divisor's high word is 100000B); the quotient is 0,
 *       or 1 for -2147483648 / -2147483648.
 *   Read from the routine's code, not measured one by one: the dividend -2147483648 with
 *   any divisor from 32768 up in size goes wrong; no other pair does.
 * Evidence: KG1, KGA, KGD, KGH (41 divisions that are the quotient, among them
 *   2147483647 / 32767 = 65538, -2147483648 / 3 = -715827882, -2147483648 / -1 =
 *   -2147483648, -1073741824 / -32768 = 32768); KGJ and KGF for the cases above.
 * Limit: PLANC-500 G gives other values for a divisor of 0 (fold_constants); nothing here
 *   is used for the ND-500 or the host.
 */
static uint32_t fold100_div(uint32_t ua, uint32_t ub)
{
    const int na = (ua & 0x80000000u) != 0;
    const int nb = (ub & 0x80000000u) != 0;
    uint32_t q;
    if (ub == 0)
    {
        return fold100_div_zero(ua);
    }
    /* the sizes, which fit 32 bits without sign (2147483648 too), and the sign after */
    q = (na ? 0u - ua : ua) / (nb ? 0u - ub : ub);
    return na != nb ? 0u - q : q;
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
 * Limit: where the real division is not the quotient (fold100_div) the real MOD follows
 *   it: -2147483648 MOD 65536 is -2147418112 in PLANC-100 F and 0 here (KGJ, D25).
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
