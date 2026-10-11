/*
 * emit.h - the ND-500 back end. See emit.c.
 */
#ifndef PLANC_BE_ND500_EMIT_H
#define PLANC_BE_ND500_EMIT_H

#include "../ir/ir.h"

/* Returns the assembly text for a unit, for nd500-as. The caller frees it with free().
 * `len`, if not NULL, gets the length without the closing NUL. */
char *nd500_emit(const ir_unit *unit, size_t *len);

#endif /* PLANC_BE_ND500_EMIT_H */
