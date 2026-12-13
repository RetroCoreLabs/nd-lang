/*
 * emit100.h - the ND-100 back end: the intermediate form (src/planc/ir/ir.h) to assembly text
 * for the assembler nd100-as. What it covers and what it refuses: the top of emit100.c.
 */
#ifndef PLANC_BE_ND100_EMIT_H
#define PLANC_BE_ND100_EMIT_H

#include <stddef.h>

#include "ir.h"

/**
 * @brief Writes the assembly text for nd100-as for one unit of the intermediate form.
 *
 * @param unit The unit (from the front end, src/planc/ir/ir.h); must not be NULL.
 * @param len  If not NULL, receives the length of the text without the closing NUL.
 * @param why  If not NULL and the unit is refused, receives the reason (a text that lives
 *             as long as the program).
 * @return The text, to be freed with free(). NULL when the unit holds something this back
 *         end does not make code for yet, or when memory ran short ("out of memory");
 *         `*why` then says what.
 */
char *nd100_emit(const ir_unit *unit, size_t *len, const char **why);

/**
 * @brief nd100_emit() with the source line entries of "-g": in front of the code of every
 *        statement a `.stabn 68` entry, and `.stabs` / `.file` for the source file, the
 *        forms that ccom -g writes (nd100-as makes line records of them, nd100-ld -m a
 *        source map for the debugger of nd100x).
 *
 * @param source_name The name of the source file as the debugger is to see it, or NULL:
 *                    then the text is exactly the one of nd100_emit().
 */
char *nd100_emit_g(const ir_unit *unit, size_t *len, const char **why, const char *source_name);

#endif /* PLANC_BE_ND100_EMIT_H */
