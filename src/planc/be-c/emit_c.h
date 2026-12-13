/*
 * emit_c.h - the host back end: the intermediate form (src/planc/ir/ir.h) to C text.
 *
 * The C text is one translation unit in plain C99. It includes "planc_rt.h" and is
 * linked with the runtime library libplanc (src/planc/runtime/). Design: docs/host/design.md.
 */
#ifndef PLANC_BE_C_EMIT_C_H
#define PLANC_BE_C_EMIT_C_H

#include "../ir/ir.h"
#include "../ir/ir_facts.h"

/**
 * @brief Writes a unit as C text.
 *
 * If the unit holds a construct the host back end cannot do properly yet, nothing is
 * written. The rule: a construct is refused by name, never compiled to something that
 * gives a likely value. What is refused today is listed in docs/host/design.md 8. A unit
 * is refused too when the memory runs out.
 * The unit must have been lowered with the ND-500's sizes and offsets: the runtime has
 * the ND-500's frame layout built in. The driver refuses "--emit c" with "--target 100"
 * for that reason (src/planc/driver/planc.c); this function does not test it itself.
 *
 * @param unit  the unit, and the modules behind it
 * @param len   out: the length of the text
 * @param why   out: when the result is NULL, a message that says which construct (it
 *              stays valid until the next call)
 * @return the C text (the caller frees it); NULL if the unit was refused.
 */
char *c_emit(const ir_unit *unit, size_t *len, const char **why);

/**
 * @brief c_emit with the facts of the ND-500 back end's register memory.
 *
 * Where the real compiler serves a read from a register that holds another value than the
 * data-element, the C program does too (src/planc/ir/ir_facts.h;
 * docs/host/register-memory-on-host.md). The driver runs nd500_emit_facts over the same
 * unit first.
 *
 * @param unit   as for c_emit
 * @param len    as for c_emit
 * @param why    as for c_emit
 * @param facts  the facts; NULL: as c_emit
 * @return as for c_emit.
 */
char *c_emit_facts(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts);

/**
 * @brief c_emit_facts with the source lines in the C text (planc -g --emit c).
 *
 * In front of every C line of the code of a PLANC source line N stands the line
 * `#line N "SOURCE"`: the C compiler numbers the line after a #line with its number and
 * counts on from there (C99 6.10.4), so one #line in front of a statement of several C
 * lines would give its second line to the source line N + 1. After the body of each
 * routine stands `#line K "C FILE"`, K the number of the line after it in the C text:
 * the exit of the routine and the lines up to the next body are the C file's own lines
 * again. The line of a statement is the one lowering gave it (src/planc/fe/lower.c), as for
 * the line entries of the ND-500 text. With source_name or c_name NULL: as c_emit_facts,
 * the same bytes.
 *
 * @param unit         as for c_emit
 * @param len          as for c_emit
 * @param why          as for c_emit
 * @param facts        as for c_emit_facts
 * @param source_name  the name of the PLANC source file written into the #line lines
 * @param c_name       the name of the C file this text is written to
 * @return as for c_emit.
 */
char *c_emit_lines(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts,
                   const char *source_name, const char *c_name);

/**
 * @brief Whether the C text gets a main() for the unit's PROGRAM (planc --emit c --no-main).
 *
 * The ND linkers start the program at the PROGRAM of the FIRST unit loaded; a unit loaded
 * after it that has a PROGRAM of its own is loaded as code only (the chat's CHATVT.MODE loads
 * CHATVT, then the server CHATSV, which is a program too). A unit compiled with no_main set is
 * that second kind: its PROGRAM routine is written as any routine and no main() is written,
 * so it links beside the first one. Set before the c_emit call; 0 (the default) writes main().
 *
 * @param no_main  1: no main(); 0: main() for the PROGRAM, as before
 */
void c_emit_set_no_main(int no_main);

#endif /* PLANC_BE_C_EMIT_C_H */
