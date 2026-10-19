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

#endif
