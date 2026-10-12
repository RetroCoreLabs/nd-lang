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
 * The rule: a construct is refused by name, never compiled to something that gives a
 * likely value. What is refused today is listed in docs/host/design.md 8.
 * The unit must have been lowered with the ND-500's sizes and offsets: the runtime has
 * the ND-500's frame layout built in. The driver refuses "--emit c" with "--target 100"
 * for that reason (src/driver/plancc.c); this function does not test it itself.
 */
char *c_emit(const ir_unit *unit, size_t *len, const char **why);

#endif /* PLANC_BE_C_EMIT_C_H */
