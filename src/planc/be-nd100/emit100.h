/*
 * emit100.h - the ND-100 back end: the intermediate form (src/planc/ir/ir.h) to assembly text
 * for the assembler nd100-as. What it covers and what it refuses: the top of emit100.c.
 */
#ifndef PLANC_BE_ND100_EMIT_H
#define PLANC_BE_ND100_EMIT_H

#include <stddef.h>

#include "ir.h"

/*
 * ONE OBJECT PER MODULE
 *
 * Rule: the text of a file with several modules (the unit and the units behind it in `next`)
 *   is one assembly text per module, in the order of the source, joined with the line
 *   ND100_OBJECT_SEPARATOR. The driver cuts the text there (OUT.s, OUT.2.s ...: the names of
 *   src/planc/be-nd500/objpath.h), each piece is assembled into its own nd100-as object, and
 *   aout2brf writes the objects, in that order, as the units of ONE BRF file
 *   (src/ndtools/brf/aout2brf.h, aout2brf_units).
 * Why: PLANC-100 F writes a file of several modules as one BRF file with one BEG .. END unit
 *   per module, the first module first, and one EOF at the end (measured 2026-12-23 on
 *   tests/oracle100 T1401, T1405, T1406, T1407; BUGS.md B44). One nd100-as object is one
 *   unit, and its labels and names are those of one module: the local labels of two modules
 *   would clash, and a name one module imports from another must stay an external (REF).
 * The line is the one of the ND-500 back end (be-nd500/emit.h), a comment to nd100-as.
 */
#define ND100_OBJECT_SEPARATOR "# planc: next object\n"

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
