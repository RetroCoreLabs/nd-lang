/*
 * realnum.h - the ND-500 floating point number, and the steps PLANC-500 G takes to turn the
 * text of a REAL literal into one (BUGS.md B3; docs/measurements/real-literals-2026-10-19.md).
 *
 * This is NOT the host's double. The ND-500 double has a 55-bit significand (54 bits behind
 * the implicit one), a 9-bit exponent with bias 256 and a sign (manual ND-05.009.4, 7.2.6),
 * and every arithmetic step rounds by the rule of 7.2.7. The real compiler works the number
 * out with the instructions W DCONV, D MUL2, D ADD2 and D DIV2 on such doubles; the same steps
 * are done here on integers, so the result has the same bits and the same rounding.
 */
#ifndef PLANC_REALNUM_H
#define PLANC_REALNUM_H

#include <stdint.h>

/* An ND-500 double. exp 0 means exactly zero (7.2.6: "an operand with exponent = 0 is
 * treated as exactly zero"). Otherwise the value is (-1)^neg * (1 + frac / 2^54) * 2^(exp-257). */
typedef struct
{
    uint8_t neg;
    uint16_t exp;
    uint64_t frac; /* 54 bits */
} nd_double;

/* The double of a whole number (W DCONV; exact for a 32-bit number). */
void nd_double_from_uint(nd_double *d, uint32_t n);

/* D MUL2, D ADD2 and D DIV2 of two numbers that are not negative: the result rounded by 7.2.7.
 * A result that is too large is the largest double (6.5.1, floating overflow); one that is too
 * small is zero (floating underflow). Division by zero is not done (the literal routine never
 * divides by zero). */
void nd_mul(nd_double *r, const nd_double *a, const nd_double *b);
void nd_add(nd_double *r, const nd_double *a, const nd_double *b);
void nd_div(nd_double *r, const nd_double *a, const nd_double *b);

/* a + b, a - b, a * b and a / b of any signs, each rounded once by 7.2.7 (the fold of two REAL
 * literals, BUGS.md B3, probes RL30 to RL32). An overflow is the largest value with the sign
 * of the result, a division by zero too (6.5.1), 0 / 0 is 0; an underflow is zero, and a
 * negative one has the sign bit set (the word 0x80000000, RL32). */
void nd_add_signed(nd_double *r, const nd_double *a, const nd_double *b);
void nd_sub_signed(nd_double *r, const nd_double *a, const nd_double *b);
void nd_mul_signed(nd_double *r, const nd_double *a, const nd_double *b);
void nd_div_signed(nd_double *r, const nd_double *a, const nd_double *b);

/* The text of a REAL literal (digits, a point, E, an exponent with an optional minus; no sign)
 * as PLANC-500 G works it out: only the first 17 digits count, whatever their place; see the
 * measurement document. Returns 0 for a text it cannot read. */
int nd_double_from_text(nd_double *d, const char *text);

/* The double as high and low 32-bit words (the object's D constant). */
void nd_double_words(const nd_double *d, uint32_t *hi, uint32_t *lo);

/* The 32-bit float word of a double the way the real compiler makes it for a literal in code:
 * the top 32 bits of the double, the rest cut off. */
uint32_t nd_float_cut(const nd_double *d);

/* The 32-bit float word the way it is made for a START VALUE: rounded to nearest, ties to
 * even (7.2.7). The word is incremented as a whole: the largest value rounds to 0x80000000
 * (measured, probe RL25). */
uint32_t nd_float_round(const nd_double *d);

/* The float word flips its sign: the minus of a literal. */
uint32_t nd_float_neg(uint32_t word);

/* Is the float word a whole number from -32767 to 32767? Then *v is that number. This is
 * the test that decides between an integer operand and the 4-byte float word. */
int nd_float_whole(uint32_t word, int32_t *v);

/* The float word of a whole number (W FCONV; exact below 2^23, cut above). */
uint32_t nd_float_from_int(int32_t v);

/* The double flips its sign (a zero stays zero): the minus of a REAL8 literal. */
void nd_double_neg(nd_double *d);

/* Is the 32-bit word the double is cut to a whole number from -32767 to 32767? Then *v is that
 * number (the test that decides between the integer operand and the 8-byte constant of a
 * REAL8: 1.0000000001 is the integer 1, probe RL34). */
int nd_double_whole(const nd_double *d, int32_t *v);

#endif
