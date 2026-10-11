/*
 * emit_c.h - the host back end: the intermediate form (src/ir/ir.h) to C text.
 *
 * The C text is one translation unit in plain C99. It includes "planc_rt.h" and is
 * linked with the runtime library libplanc (runtime/). Design: docs/host/design.md.
 */
#ifndef PLANC_BE_C_EMIT_C_H
#define PLANC_BE_C_EMIT_C_H

#include "../ir/ir.h"

/*
 * Returns the C text (to be freed) and sets *len. If the unit holds a construct the host
 * back end cannot do properly yet, nothing is written: the answer is NULL and *why points
 * at a message that says which construct (it stays valid until the next call).
 */
char *c_emit(const ir_unit *unit, size_t *len, const char **why);

#endif /* PLANC_BE_C_EMIT_C_H */
