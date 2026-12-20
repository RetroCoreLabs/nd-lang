/*
 * emit.h - the ND-500 back end. See emit.c.
 */
#ifndef PLANC_BE_ND500_EMIT_H
#define PLANC_BE_ND500_EMIT_H

#include "../ir/ir.h"
#include "../ir/ir_facts.h"

/*
 * ONE OBJECT PER MODULE
 *
 * Rule: the text of a file with several modules is one assembly text per module, joined
 *   with the line ND500_OBJECT_SEPARATOR between them. Each piece is assembled into its own
 *   nd500-as object, and the objects go to the linker in the order of the modules.
 * Why: PLANC-500 G writes every module as its own BEG .. END, and ND Linker B01 keeps the
 *   first of a name two modules define, and the first main start address, with a warning
 *   (probes tests/oracle/dcl/EXS05, QR01; BUGS.md B35). One nd500-as object can hold only
 *   one definition of a name, so the modules must be separate objects.
 * The line is a comment to nd500-as: a text with separators still assembles as a whole
 * when the modules define no name twice.
 */
#define ND500_OBJECT_SEPARATOR "# planc: next object\n"

/**
 * @brief Writes the assembly text of a file, for nd500-as: the unit and the units that
 *        follow it in the list (`next`), one module each, one object each (see
 *        ND500_OBJECT_SEPARATOR).
 *
 * Not reentrant: the state of the back end is static.
 *
 * @param unit  the first unit from the front end (src/planc/ir/ir.h); not changed.
 * @param len   if not NULL, gets the length of the text without the closing NUL.
 * @return the text, which the caller frees with free(); NULL when one or more limits of
 *         the back end were hit or memory ran out (one message per limit and a count went
 *         to stderr, and nd500_emit_last_limit() has the messages); *len is 0 then.
 */
char *nd500_emit(const ir_unit *unit, size_t *len);

/**
 * @brief The same as nd500_emit(), with a source line entry when `debug` is not 0 (planc -g):
 *        `.stabd 0104,0,N` in front of the code of each source line, N in octal with a
 *        leading 0, the form nd500-cc -g -S writes. With `debug` 0 the text is the text of
 *        nd500_emit(), byte for byte.
 *
 * @param unit   the first unit from the front end; not changed.
 * @param len    if not NULL, gets the length of the text without the closing NUL.
 * @param debug  1 for the line entries, 0 for none.
 * @return as nd500_emit().
 */
char *nd500_emit_g(const ir_unit *unit, size_t *len, int debug);

/**
 * @brief The same as nd500_emit_g() with `debug` 1, and the stabs a debugger needs to name
 *        what it shows (src/ndtools/ndlink writes them into the source map of the domain, ndlink -m):
 *
 *          .stabs "SOURCE",0144,0,0,0          N_SO (100): the source file, at the top
 *          .stabs "NAME",044,0,0,LABEL          N_FUN (36): a routine, at its entry
 *          .stabs "NAME:TYPE",0200,0,0,OFFSET   N_LSYM (128): a named local of that routine,
 *                                               at B + OFFSET (ir_frame_name)
 *          .stabs "NAME:TYPE",046,0,0,LABEL     N_STSYM (38): a data-element of the module
 *
 *        TYPE is the text of ir_var.dbg_type / ir_frame_name.dbg_type, or, when the front end
 *        gave none, "byte", "word" or "N bytes" from the size. A stab is a symbol of the
 *        object, no byte of its text or data: the text and data are those of nd500_emit().
 *
 * @param unit    the first unit from the front end; not changed.
 * @param len     if not NULL, gets the length of the text without the closing NUL.
 * @param source  the source file as the N_SO stab names it; NULL: nd500_emit_g(unit, len, 1).
 * @return as nd500_emit().
 */
char *nd500_emit_src(const ir_unit *unit, size_t *len, const char *source);

/**
 * @brief The same as nd500_emit(), and the facts of the register memory are added to
 *        `facts` while the text is written (src/planc/ir/ir_facts.h): for `planc --emit c`,
 *        which throws the text away.
 *
 * @param unit   the first unit from the front end; not changed.
 * @param len    if not NULL, gets the length of the text without the closing NUL.
 * @param facts  where the facts are added; NULL for none.
 * @return as nd500_emit().
 */
char *nd500_emit_facts(const ir_unit *unit, size_t *len, ir_facts *facts);

/**
 * @brief FOR THE UNIT TESTS ONLY: sets the limits of the back end's own tables lower, so
 *        that a small source reaches them (emit.c, limit_hit; BUGS.md C14).
 *
 * A number that is 0 or out of range puts that limit back to what it is.
 *
 * @param temp_words  how many words of temporaries one routine may have.
 * @param indexed     how many indexed operands one statement may have.
 * @param case_depth  how many CASE statements may lie inside each other.
 * @param registers   how many of W1..W4 may be given out.
 * @param allocs      how many more times the text buffer may grow (-1: no limit).
 */
void nd500_emit_test_limits(int temp_words, int indexed, int case_depth, int registers,
                            int64_t allocs);

/**
 * @brief The messages of the limits the last run of nd500_emit hit, one line each: the
 *        limit by name and the source line. A limit is a compile error: the compile goes
 *        on with the next statement and reports every limit, as PLANC-500 G reports every
 *        error; one statement gives at most one. The same lines went to stderr.
 *
 * @return the messages, or "" if no limit was hit. Owned by the back end; do not free.
 */
const char *nd500_emit_last_limit(void);

/**
 * @brief The number of limits the last run of nd500_emit hit (the lines of
 *        nd500_emit_last_limit()).
 *
 * @return the count; 0 when the compile gave its text.
 */
int nd500_emit_limit_count(void);

#endif /* PLANC_BE_ND500_EMIT_H */
