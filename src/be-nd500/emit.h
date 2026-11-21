/*
 * emit.h - the ND-500 back end. See emit.c.
 */
#ifndef PLANC_BE_ND500_EMIT_H
#define PLANC_BE_ND500_EMIT_H

#include "../ir/ir.h"
#include "../ir/ir_facts.h"

/**
 * @brief Writes the assembly text of a file, for nd500-as: the unit and the units that
 *        follow it in the list (`next`), one module each.
 *
 * Not reentrant: the state of the back end is static.
 *
 * @param unit  the first unit from the front end (src/ir/ir.h); not changed.
 * @param len   if not NULL, gets the length of the text without the closing NUL.
 * @return the text, which the caller frees with free(); NULL when a limit of the back end
 *         was hit or memory ran out (one message went to stderr, and
 *         nd500_emit_last_limit() has it); *len is 0 then.
 */
char *nd500_emit(const ir_unit *unit, size_t *len);

/**
 * @brief The same as nd500_emit(), with a source line entry when `debug` is not 0 (planc -g):
 *        `.stabd 0104,0,N` in front of the code of each source line, N in octal with a
 *        leading 0, the form nd500-cc -g -S writes. With `debug` 0 the text is the text of
 *        nd500_emit(), byte for byte.
 *
 * @param unit   the first unit from the front end; not changed.
 * @param len    if not NULL, gets the length of the text without the closing NUL.
 * @param debug  1 for the line entries, 0 for none.
 * @return as nd500_emit().
 */
char *nd500_emit_g(const ir_unit *unit, size_t *len, int debug);

/**
 * @brief The same as nd500_emit(), and the facts of the register memory are added to
 *        `facts` while the text is written (src/ir/ir_facts.h): for `planc --emit c`,
 *        which throws the text away.
 *
 * @param unit   the first unit from the front end; not changed.
 * @param len    if not NULL, gets the length of the text without the closing NUL.
 * @param facts  where the facts are added; NULL for none.
 * @return as nd500_emit().
 */
char *nd500_emit_facts(const ir_unit *unit, size_t *len, ir_facts *facts);

/**
 * @brief FOR THE UNIT TESTS ONLY: sets the limits of the back end's own tables lower, so
 *        that a small source reaches them (emit.c, limit_hit; BUGS.md C14).
 *
 * A number that is 0 or out of range puts that limit back to what it is.
 *
 * @param temp_words  how many words of temporaries one routine may have.
 * @param indexed     how many indexed operands one statement may have.
 * @param case_depth  how many CASE statements may lie inside each other.
 * @param registers   how many of W1..W4 may be given out.
 * @param allocs      how many more times the text buffer may grow (-1: no limit).
 */
void nd500_emit_test_limits(int temp_words, int indexed, int case_depth, int registers,
                            int64_t allocs);

/**
 * @brief The message of the last limit nd500_emit ended a compile on: the limit by name
 *        and the source line. The same text went to stderr.
 *
 * @return the message, or "" if no limit was hit. Owned by the back end; do not free.
 */
const char *nd500_emit_last_limit(void);

#endif /* PLANC_BE_ND500_EMIT_H */
