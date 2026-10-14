/*
 * emit_c.h - the host back end: the intermediate form (src/ir/ir.h) to C text.
 *
 * The C text is one translation unit in plain C99. It includes "planc_rt.h" and is
 * linked with the runtime library libplanc (runtime/). Design: docs/host/design.md.
 */
#ifndef PLANC_BE_C_EMIT_C_H
#define PLANC_BE_C_EMIT_C_H

#include "../ir/ir.h"
#include "../ir/ir_facts.h"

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

/* The same with the facts of the ND-500 back end's register memory (src/ir/ir_facts.h;
 * docs/host/register-memory-on-host.md): where the real compiler serves a read from a
 * register that holds another value than the data-element, the C program does too. The
 * driver runs nd500_emit_facts over the same unit first. NULL: as c_emit. */
char *c_emit_facts(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts);

#endif /* PLANC_BE_C_EMIT_C_H */
