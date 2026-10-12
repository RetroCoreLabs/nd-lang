/*
 * jumps.h - the ND-500 back end: the size of every jump. See jumps.c.
 */
#ifndef PLANC_BE_ND500_JUMPS_H
#define PLANC_BE_ND500_JUMPS_H

#include <stddef.h>

/* Takes the finished assembly text of a file (all its modules) and gives it back with a
 * size written on every jump: ":b" for the one-byte distance, ":h" for the two-byte one,
 * picked the way PLANC-500 G picks them. A size that already stands on a jump is
 * replaced. The caller frees the result with free().
 * Returns NULL when a line of the text part cannot be sized or a jump cannot be written;
 * `err` then holds the reason with the line. Nothing is ever guessed. */
char *nd500_size_jumps(const char *text, size_t len, size_t *out_len, char *err, size_t errcap);

/* Walks assembly text whose jumps carry their sizes and reports every label of the text
 * part with its offset from the start of the text part, then the length of the text part
 * in *text_size. This is the length function of the pass on its own, so that a test can
 * hold it against what the assembler really wrote (tests/bytes/lengths_nd500.c).
 * Returns 0, or -1 with the reason in `err`. */
int nd500_text_labels(const char *text, size_t len,
                      void (*label)(void *ctx, const char *name, size_t name_len, long offset),
                      void *ctx, long *text_size, char *err, size_t errcap);

#endif /* PLANC_BE_ND500_JUMPS_H */
