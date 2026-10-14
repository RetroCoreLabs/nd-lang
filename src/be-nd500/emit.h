/*
 * emit.h - the ND-500 back end. See emit.c.
 */
#ifndef PLANC_BE_ND500_EMIT_H
#define PLANC_BE_ND500_EMIT_H

#include "../ir/ir.h"
#include "../ir/ir_facts.h"

/* Returns the assembly text for a unit, for nd500-as. The caller frees it with free().
 * `len`, if not NULL, gets the length without the closing NUL. */
char *nd500_emit(const ir_unit *unit, size_t *len);

/* The same, and the facts of the register memory are added to `facts` while the text is
 * written (src/ir/ir_facts.h): for `plancc --emit c`, which throws the text away. */
char *nd500_emit_facts(const ir_unit *unit, size_t *len, ir_facts *facts);

/* FOR THE UNIT TESTS ONLY: sets the limits of the back end's own tables lower, so that a
 * small source reaches them (emit.c, limit_hit; BUGS.md C14). A number that is 0 or out of
 * range puts that limit back to what it is. `registers` is how many of W1..W4 may be given
 * out, `allocs` how many more times the text buffer may grow (-1: no limit). */
void nd500_emit_test_limits(int temp_words, int indexed, int case_depth, int registers,
                            long allocs);

/* The message of the last limit nd500_emit ended a compile on ("" if none): the limit by
 * name and the source line. The same text went to stderr. */
const char *nd500_emit_last_limit(void);

#endif /* PLANC_BE_ND500_EMIT_H */
