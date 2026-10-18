/*
 * emit100.h - the ND-100 back end: the intermediate form (src/ir/ir.h) to assembly text
 * for the assembler nd100-as. What it covers and what it refuses: the top of emit100.c.
 */
#ifndef PLANC_BE_ND100_EMIT_H
#define PLANC_BE_ND100_EMIT_H

#include <stddef.h>

#include "ir.h"

/**
 * @brief Writes the assembly text for nd100-as for one unit of the intermediate form.
 *
 * @param unit The unit (from the front end, src/ir/ir.h); must not be NULL.
 * @param len  If not NULL, receives the length of the text without the closing NUL.
 * @param why  If not NULL and the unit is refused, receives the reason (a text that lives
 *             as long as the program).
 * @return The text, to be freed with free(). NULL when the unit holds something this back
 *         end does not make code for yet, or when memory ran short ("out of memory");
 *         `*why` then says what.
 */
char *nd100_emit(const ir_unit *unit, size_t *len, const char **why);

#endif /* PLANC_BE_ND100_EMIT_H */
