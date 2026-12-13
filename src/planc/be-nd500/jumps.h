/*
 * jumps.h - the ND-500 back end: the size of every jump. See jumps.c.
 */
#ifndef PLANC_BE_ND500_JUMPS_H
#define PLANC_BE_ND500_JUMPS_H

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Gives the finished assembly text of a file (all its modules) back with a size
 *        written on every jump: ":b" for the one-byte distance, ":h" for the two-byte
 *        one, picked the way PLANC-500 G picks them.
 *
 * A size that already stands on a jump is replaced. Nothing is ever guessed.
 *
 * @param text     the assembly text; not changed.
 * @param len      its length in bytes.
 * @param out_len  if not NULL, gets the length of the result.
 * @param err      gets the reason, with the line, when the result is NULL (NULL or errcap 0:
 *                 no reason).
 * @param errcap   the size of `err` in bytes.
 * @return the new text, which the caller frees with free(); NULL when a line of the text
 *         part cannot be sized, a jump cannot be written or memory ran out.
 */
char *nd500_size_jumps(const char *text, size_t len, size_t *out_len, char *err, size_t errcap);

/**
 * @brief Walks assembly text whose jumps carry their sizes and reports every label of the
 *        text part with its offset from the start of the text part.
 *
 * This is the length function of the pass on its own, so that a test can hold it against
 * what the assembler really wrote (tests/bytes/lengths_nd500.c).
 *
 * @param text       the assembly text; not changed.
 * @param len        its length in bytes.
 * @param label      called once per label (NULL for none): its name (not NUL-ended), the
 *                   length of the name and its offset.
 * @param ctx        passed to `label` as it is.
 * @param text_size  if not NULL, gets the length of the text part.
 * @param err        gets the reason when the result is -1 (NULL or errcap 0: no reason).
 * @param errcap     the size of `err` in bytes.
 * @return 0, or -1 with the reason in `err`.
 */
int nd500_text_labels(const char *text, size_t len,
                      void (*label)(void *ctx, const char *name, size_t name_len, int64_t offset),
                      void *ctx, int64_t *text_size, char *err, size_t errcap);

/**
 * @brief The operands of a typed inline assembly word that are places written to.
 *
 * Only for the words whose long constants there were measured on PLANC-500 G (probes
 * ASP57, ASP59, ASP65 in tests/oracle/pre); 0 for every other line.
 *
 * @param line  one instruction, lower case ("w add2 $500,d_N"), NUL-ended.
 * @return bit k set when operand k (from 0) is written to.
 */
int nd500_written_places(const char *line);

#endif /* PLANC_BE_ND500_JUMPS_H */
