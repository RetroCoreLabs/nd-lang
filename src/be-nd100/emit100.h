/*
 * emit100.h - the ND-100 back end: the intermediate form (src/ir/ir.h) to assembly text
 * for the assembler nd100-as. What it covers and what it refuses: the top of emit100.c.
 */
#ifndef PLANC_BE_ND100_EMIT_H
#define PLANC_BE_ND100_EMIT_H

#include <stddef.h>

#include "ir.h"

/* Returns the assembly text for a unit (to be freed with free()); `len`, if not NULL,
 * gets its length without the closing NUL. Returns NULL for a unit that holds something
 * this back end does not make code for yet; `*why` then says what (a text that lives as
 * long as the program). */
char *nd100_emit(const ir_unit *unit, size_t *len, const char **why);

#endif /* PLANC_BE_ND100_EMIT_H */
