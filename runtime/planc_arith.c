/*
 * planc_arith.c - the integer operations of the ND-500 that C does not have with the
 * same result: divide, remainder, power, arithmetic shift, absolute value.
 *
 * A PLANC program linked the usual way has no trap enabled
 * (docs/measurements/nd500-traps-2026-10-11.md), so divide by zero, overflow and an
 * illegal shift count do not stop it: the instruction leaves a value and the program
 * goes on. That value is what these routines give. Where the ND-500 Reference Manual
 * ("ND5 n") states it, the line is named; where it does not, the value was measured with
 * the probes HST01 to HST04 (tests/host/probes, docs/host/measurements.md section 1,
 * "HM 1") - those cases rest on the nd500x emulator alone and are marked so.
 *
 * Every routine takes the size of the data type in bytes (1 = BY, 2 = H, 4 = W), reads
 * the low `size` bytes of its operands and gives back a register: the result in the low
 * `size` bytes, the rest zero (ND5 2718, 4636, 4758).
 *
 * WHAT THIS FILE DOES NOT DECIDE: which of these routines a source line gets. Divide
 * with or without sign, arithmetic or logical shift, and the size are chosen by the
 * front end from the TYPES of the operands, by tables measured on the real compiler
 * (`divide` and `shift` in src/fe/lower.c; docs/measurements/backend-2026-10-11.md 1.23,
 * 1.24). A routine here only does what one instruction does.
 *
 * EMULATOR ONLY, all in one place (docs/host/measurements.md 1): x MOD 0 = 0, the
 * remainder of UDIV by 0 = 0, 0 ** 0 = 1, and a shift (SHA or SHL) by the size in bits
 * or more leaving the value as it is. No manual line gives these values - the manual
 * says "trap condition" or nothing - and no real machine was asked. The checked
 * arithmetic of docs/measurements/nd500-traps-2026-10-11.md ("consequence" 2: traps
 * enabled, ERRCODE 7614B / 7611B) is not built: there is no checked form of any routine
 * here.
 */
#include "planc_rt.h"

/* The low `size` bytes with their sign. int32_t holds every value of 8, 16 and 32 bits. */
static int32_t with_sign(int size, uint32_t v)
{
    return size == 1 ? planc_s1(v) : size == 2 ? planc_s2(v) : planc_s4(v);
}

static uint32_t low(int size, uint32_t v)
{
    return size == 1 ? planc_z1(v) : size == 2 ? planc_z2(v) : v;
}

/* The most negative and the largest value of the data type. */
static int32_t lowest(int size)
{
    return size == 1 ? -128 : size == 2 ? -32768 : INT32_MIN;
}
static int32_t highest(int size)
{
    return size == 1 ? 127 : size == 2 ? 32767 : INT32_MAX;
}

/* A value with a sign back into a register: two's complement, done on unsigned numbers
 * so that no step can overflow a signed C type. */
static uint32_t reg(int size, int32_t v)
{
    uint32_t u = v < 0 ? ~(uint32_t)(-(v + 1)) : (uint32_t)v;
    return low(size, u);
}

/*
 * Xn / divisor (ND5 5850-5866): the quotient is cut towards 0.
 *   divisor 0        "the largest possible value in the destination with the sign of
 *                    the dividend ... Zero divided by zero gives a result of zero" (ND5
 *                    2049). Measured: -10/0 = -2147483648, 5/0 in a halfword = 32767,
 *                    -5/0 in a byte = -128 (HM 1).
 *   lowest / -1      "Integer overflow occurs if and only if the largest possible
 *                    negative integer is divided by -1" (ND5 5862); the low bits of the
 *                    result are stored (ND5 2043): the lowest value again. Measured.
 * C leaves both cases undefined, so they are answered before the C division is reached.
 */
uint32_t planc_div(int size, uint32_t a, uint32_t b)
{
    int32_t x = with_sign(size, a);
    int32_t y = with_sign(size, b);
    if (y == 0)
    {
        return reg(size, x < 0 ? lowest(size) : x > 0 ? highest(size) : 0);
    }
    if (y == -1 && x == lowest(size))
    {
        return reg(size, lowest(size));
    }
    return reg(size, x / y); /* C99 6.5.5: cut towards 0, as the machine */
}

/*
 * Xn DIV4 a,b,c - the remainder (ND5 6311-6334): it has the sign of the dividend (ND5
 * 5862; measured -7 MOD 2 = -1, 7 MOD -2 = 1).
 *   divisor 0        the manual does not say what the register gets. Measured: 0, for
 *                    every dividend and every size (HM 1; emulator only).
 *   lowest MOD -1    0 (measured; it is also the remainder in plain arithmetic).
 */
uint32_t planc_mod(int size, uint32_t a, uint32_t b)
{
    int32_t x = with_sign(size, a);
    int32_t y = with_sign(size, b);
    if (y == 0 || y == -1)
    {
        return 0; /* x MOD -1 is 0 for every x */
    }
    return reg(size, x % y); /* C99 6.5.5: the sign of the dividend */
}

/*
 * Wn UDIV a,b,c (ND5 6395-6430): both operands as numbers without sign, in a word. The
 * compiler loads the two narrow values with BYn := (the rest of the register zero) and
 * divides whole words, so the answer is a whole word and is NOT cut to `size`.
 *   divisor 0        the largest value, which without a sign is every bit set (the
 *                    rule of ND5 2049); 0 / 0 = 0. Measured: 200 / 0 prints -1 (HM 1).
 * NOT CUT TO `size` ON PURPOSE: 200 / 0 in a byte range is FFFFFFFFH and the program
 * prints -1, not 255. Cutting the answer "to be tidy" changes what programs print.
 * UDIV is not "the divide for every range from 0 up": that was the first reading and it
 * was too short. `v1 / v2` with two (0:65535) operands is a word divide WITH sign
 * (planc_div, size 4), and `v1 / u1` a halfword divide with sign (40000 / 200 = 65409);
 * see the table in docs/measurements/backend-2026-10-11.md 1.23.
 */
uint32_t planc_udiv(int size, uint32_t a, uint32_t b)
{
    uint32_t x = low(size, a);
    uint32_t y = low(size, b);
    if (y == 0)
    {
        return x ? 0xFFFFFFFFu : 0u;
    }
    return x / y;
}

/* The remainder of the same instruction. Divisor 0: measured 0 (HM 1; emulator only). */
uint32_t planc_umod(int size, uint32_t a, uint32_t b)
{
    uint32_t x = low(size, a);
    uint32_t y = low(size, b);
    return y ? x % y : 0u;
}

/*
 * Xn IXI i,j - i to the power j (ND5 6690-6700):
 *   j < 0            "A negative value of <j> and a value of <i> different from 1 or -1
 *                    will give zero"; with i = 0 also zero (and a trap condition that
 *                    is not enabled). 1 stays 1, -1 is 1 or -1.
 *   overflow         "the specified register will be loaded with the least significant
 *                    part of the result".
 * The least significant part of a product depends only on the least significant parts of
 * its factors, so the multiplications are done on uint32_t, which keeps exactly those 32
 * bits, and squaring is used to get there in few steps: whichever order the factors are
 * multiplied in, the low 32 bits are the same number. Measured with HST03: 2 ** 31,
 * 3 ** 40, (-3) ** 41, 10 ** 11, 0 ** 0 = 1 (HM 1).
 */
uint32_t planc_ixi(int size, uint32_t i, uint32_t j)
{
    int32_t base = with_sign(size, i);
    int32_t n = with_sign(size, j);
    uint32_t factor;
    uint32_t result = 1u;
    uint32_t left;
    if (n < 0)
    {
        if (base == 1)
        {
            return reg(size, 1);
        }
        if (base == -1)
        {
            return reg(size, (n % 2) ? -1 : 1);
        }
        return 0u;
    }
    factor = reg(4, base);
    for (left = (uint32_t)n; left; left >>= 1)
    {
        if (left & 1u)
        {
            result *= factor;
        }
        factor *= factor;
    }
    return low(size, result);
}

/*
 * X SHA operand,count (ND5 5161-5175): "<shiftcount> is interpreted as a signed byte.
 * Positive <shiftcount> implies left shift, negative <shiftcount> implies right shift.
 * A shiftcount equal to or greater than the size of the operand will produce an illegal
 * operand value trap condition." That trap is not enabled; measured (HM 1, emulator
 * only): the operand is left as it is - 1 SHIFT 32 = 1, 1 SHIFT 127 = 1, and the same for
 * -32 and below. Only the low byte of the count is looked at: SHIFT 256 shifts by 0,
 * SHIFT 255 by -1, SHIFT 257 by 1.
 * Left: the low bits of the result, the sign is not kept (1073741829 SHIFT 1 =
 * -2147483638). Right: the sign fills from the top (-3 SHIFT -1 = -2).
 * C leaves a shift of a negative number and a shift by the width or more undefined;
 * neither is done here.
 */
uint32_t planc_sha(int size, uint32_t v, uint32_t count)
{
    int32_t c = planc_s1(count);
    int bits = 8 * size;
    uint32_t x = low(size, v);
    if (c >= bits || c <= -bits)
    {
        return v; /* not shifted; the register is not written */
    }
    if (c >= 0)
    {
        return low(size, x << c);
    }
    if (with_sign(size, v) < 0) /* ones come in from the top */
    {
        return low(size, ~((~reg(4, with_sign(size, v))) >> (-c)));
    }
    return x >> (-c);
}

/*
 * X SHL operand,count (ND5 5107-5124): the logical shift - "<shiftcount> is interpreted
 * as a signed byte. Positive <shiftcount> implies left shift, negative <shiftcount>
 * implies right shift", and zeros come in at either end. The compiler takes it for a
 * value that is never negative and is shifted in its own size (probes BE37, HST05).
 * A count of the size in bits or more is the same trap condition as for SHA, not
 * enabled; measured (probe HST05, emulator only): the operand is left as it is -
 * 200 SHIFT 8 = 200 and 200 SHIFT -8 = 200 in a byte, 40000 SHIFT 16 = 40000 in a
 * halfword, and the same for 127 and -128.
 */
uint32_t planc_shl(int size, uint32_t v, uint32_t count)
{
    int32_t c = planc_s1(count);
    int bits = 8 * size;
    uint32_t x = low(size, v);
    if (c >= bits || c <= -bits)
    {
        return v; /* not shifted; the register is not written */
    }
    if (c >= 0)
    {
        return low(size, x << c);
    }
    return x >> (-c);
}

/* Xn ABS (ND5 4758): "Overflow occurs if and only if the greatest negative integer is
 * negated" - its low bits are that same integer. Measured: ABS of the lowest value is
 * the lowest value in every size (HM 1). */
uint32_t planc_abs(int size, uint32_t v)
{
    return with_sign(size, v) < 0 ? low(size, 0u - v) : low(size, v);
}
