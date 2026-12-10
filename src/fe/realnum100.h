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
 * `negative`: the literal has a minus in front (the sign bit is set, unless the value is 0).
 *
 * Rule (measured on the real PLANC-100 F, 130 literals; probes RJ01, RJ02, RK03, RK04): the
 * first 17 digits of the text count (leading zeros too, integer and fraction digits together);
 * the rest are dropped WITHOUT changing the magnitude; the value is those digits times 10 to the
 * exponent minus the fraction digits among them, and the mantissa is the exact value cut (not
 * rounded) to 32 bits.
 *
 * Returns 1 and the words; 0 for a text that cannot be read; -1 for a literal in the part of the
 * range where the real compiler's object is wrong or was not measured (a net decimal exponent
 * below -76: PLANC-100 F writes zero; a value from 2^254 up, or one below 2^-249). */
int nd100_real_words(const char *text, int negative, uint16_t words[3]);

/* The four words of a REAL literal that OUTPUT passes to the library (the 55-bit form of 5RCVD:
 * word 0 is the sign, the exponent biased by 256 in bits 14 to 6 and the first 6 bits of the
 * mantissa behind its leading 1, words 1 to 3 the next 48 bits; the number is 0.1xxx times 2^e).
 * The real compiler makes them itself, without 5RCVD (RM06).
 *
 * Rule (measured, 70 literals: RM06, RM10, RM30, RM44): the value is the digits as above, the
 * mantissa the NEAREST 55 bits (a tie goes down). Returns 1 and the words; 0 for a text that
 * cannot be read; -1 for what is not derived: more than 55 bits of digits (RM11 holds four ties),
 * a power of ten above 10^23 in a division, a product by a power of ten that does not fit 55
 * bits (that product was not checked against the * rule of nd100_real_fold, BUGS.md nd100 D45). */
int nd100_real_wide(const char *text, int negative, uint16_t words[4]);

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
