/*
 * realnum100.h - the 48-bit REAL of the ND-100 (PLANC-100 F), and the three words the real
 * compiler makes for a REAL literal (BUGS.md nd100 D45;
 * docs/measurements/real-nd100-2026-10-19.md).
 *
 * The format (ND-06.014.2A, 3.1.2.5): word 0 is the sign (bit 15) and the exponent biased by
 * 2^14; words 1 and 2 are a 32-bit mantissa, 0.5 <= m < 1, the leading bit written out. Zero is
 * three zero words, with no sign.
 */
#ifndef PLANC_REALNUM100_H
#define PLANC_REALNUM100_H

#include <stdint.h>

/* The three words of a REAL literal.
 *
 * `text`: digits, a point, E and an exponent with an optional minus, no sign (the lexer's text).
 * `negative`: the literal has a minus in front.
 *
 * Rule: the four words of nd100_real_wide, cut by nd100_real_lit_cut (measured on the real
 * PLANC-100 F: RJ01, RJ02, RK03, RK04, RK06 to RK09).
 *
 * Returns 1 and the words; 0 for a text that cannot be read; -1 for a written exponent beyond 76
 * either way (PLANC-100 F: EXPONENT IS TOO LARGE). */
int nd100_real_words(const char *text, int negative, uint16_t words[3]);

/* The four words of a REAL literal, the form PLANC-100 F works the literal out in and that OUTPUT
 * passes to the library (the 55-bit form of 5RCVD: word 0 is the sign, the exponent biased by 256
 * in bits 14 to 6 and the first 6 bits of the mantissa behind its leading 1, words 1 to 3 the
 * next 48 bits; the number is 0.1xxx times 2^e). The real compiler makes them itself (RM06).
 *
 * Rule (realnum100.c lit_wide; measured: RM06, RM10, RM11, RM30, RM44, RW01 to RW07, RK06 to
 * RK09): the first 17 digits are taken one by one (times 10, plus the digit, in this form), then
 * times 10 once per step of a net exponent above 0, or divided once by 10^k made by times 10; a
 * net exponent below -76 gives zero; the exponent field wraps at 2^255 (real-compiler-faults.md
 * 1.39). Returns 1 and the words; 2 and the words for a value from 2^255 up (the field wrapped:
 * the words are copied, never folded); 0 for a text that cannot be read; -1 for a written exponent
 * beyond 76 either way. */
int nd100_real_wide(const char *text, int negative, uint16_t words[4]);

/* The three words of the four-word form of a literal: T is 0 when the exponent field is 0, else
 * 2^14 plus the exponent; the leading 1 is written out only when the field is not 0; the top 32
 * bits, cut (RK07: 6.0E76 is 000000 002246 145752). Bit 15 is kept. Returns 1. */
int nd100_real_lit_cut(const uint16_t wide[4], uint16_t words[3]);

/* The fold of two REAL literals, `a op b` (op '+', '-', '*' or '/'), in the four-word form, as
 * PLANC-100 F works it out at compile time (docs/measurements/real-nd100-fold-2026-10-21.md;
 * probes RM07, RK02, RM41, RM51 to RM53; the * rule from 732 products, section 5). Returns 1 and
 * the four words of the result; 0 for an unknown op; -1 where it is not measured (a division by
 * zero, an exponent outside the 9 bits). */
int nd100_real_fold(int op, const uint16_t a[4], const uint16_t b[4], uint16_t r[4]);

/* The three words a four-word value is cut to when it is stored: the top 32 bits of the
 * mantissa, not rounded (section 2 of the same note). Returns -1 outside the range of
 * nd100_real_words. */
int nd100_real_cut(const uint16_t wide[4], uint16_t words[3]);

#endif
