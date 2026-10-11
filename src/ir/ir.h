/*
 * ir.h - the intermediate form between the front end and every back end.
 *
 * Design: docs/ir.md. The front end makes an ir_unit (planc_lower, src/fe/lower.c); a back
 * end reads nothing else. No back end sees a syntax tree, and nothing here knows a target
 * beyond the sizes and offsets the front end already laid out.
 *
 * Shape: a unit holds its data-elements, its string literals and its routines. A routine
 * is a list of statements; a statement holds expression trees. Expressions stay trees (they
 * are not flattened into temporaries) because the first target, the ND-500, is a
 * memory-to-memory machine: its code generator wants "operand" and "operator", and the real
 * compiler's code is laid out that way (docs/be-nd500/code-patterns.md section 4).
 *
 * "CP n.n" below is a section of docs/be-nd500/code-patterns.md, "RM nnnn" a line of the
 * PLANC Reference Manual ND-60.117.5, "ND5 nnnn" a line of the ND-500 Reference Manual
 * ND-05.009.4.
 *
 * WHAT IS COVERED TODAY - the front end refuses everything else with a diagnostic, it never
 * leaves a construct out silently:
 *   data      module-level and routine-level data-elements of the integer types (INTEGER,
 *             INTEGER1, INTEGER2, INTEGER4, INTEGER RANGE, BYTE), BOOLEAN and enumerations;
 *             arrays of those in one and two dimensions; BYTES; records of those
 *   code      the main program with INISTACK and ordinary routines (parameters, in-value,
 *             out-value, RETURN, ERRETURN, WRITE and READ WRITE parameters, routines inside
 *             routines); stores; the integer and Boolean operators; relations; IF; DO /
 *             WHILE; FOR; CASE; GO; OUTPUT of integers, Booleans and text
 */
#ifndef PLANC_IR_H
#define PLANC_IR_H

#include <stddef.h>
#include <stdint.h>

typedef struct ir_var     ir_var;
typedef struct ir_expr    ir_expr;
typedef struct ir_stmt    ir_stmt;
typedef struct ir_routine ir_routine;
typedef struct ir_unit    ir_unit;

/* A data-element at the outer level of a module. */
struct ir_var {
    const char    *name;        /* upper case, as in the source */
    uint32_t       offset;      /* in the data area of the module */
    uint32_t       size;        /* bytes */
    uint32_t       elem_size;   /* bytes of one element (the size, if it is no array) */
    int32_t        lower;       /* arrays: the lowest index of the first dimension */
    uint32_t       count;       /* arrays: number of elements; 1 otherwise */
    int            is_array;
    const uint8_t *init;        /* start value image, size bytes, or NULL: zero-filled */
    int            exported;    /* named in EXPORT: other modules reach it under `name`
                                   (CP 1.6: a DDF group in the real compiler's object) */
    int            external;    /* declared in IMPORT: it lies in another module, which
                                   exports it under `name`; no room is made for it here
                                   (CP 1.6: a DRF group) */
};

/* A string literal. The real compiler emits the text and, after it, a descriptor of three
 * words - address, lowest index 0, highest index length-1 - each time the literal is used
 * (docs/be-nd500/code-patterns.md 1.4). */
typedef struct {
    const char *text;
    uint32_t    len;
} ir_string;

/*
 * EXPRESSIONS
 *
 * Every expression has a size in bytes - 1, 2 or 4 - which is the size of the integer
 * type it is worked out in. The rule for mixed sizes is the measured one (CP 4.4): the
 * narrower operand is widened first (IRX_WIDEN), the operation is done in the size of the
 * wider operand and wraps in that size, and the result is widened to what the target needs
 * AFTER the operation. The front end puts in every IRX_WIDEN; a back end never guesses.
 *
 * `nonneg` marks a narrow value that cannot be negative (INTEGER RANGE from 0 up, BYTE):
 * widening such a value fills with zeros, any other narrow value is widened with its
 * sign (CP 4.4, probe GEN31: "u1 =: w" against "s1 =: w").
 *
 * A PLACE is an expression that names storage: IRX_VAR, IRX_LOCAL, IRX_ELEM, IRX_AT. A
 * place read as a value gives what is stored there; IRX_STORE and IRX_CHANGE write one.
 */
typedef enum {
    IRX_CONST,      /* value                                                        */

    /* places */
    IRX_VAR,        /* var, value = bytes added to its address (a record component)  */
    IRX_LOCAL,      /* value = offset from the frame base of the routine (B on the
                       ND-500): a parameter, the in-value slot or a local (CP 2.3)   */
    IRX_ELEM,       /* an array element. a = the array: IRX_VAR / IRX_LOCAL give the
                       address the array WOULD have for index 0 (CP 1.5, 7.1), IRX_DESC
                       gives a descriptor whose first word is that address. b = the
                       index, a 4-byte value; the element is `size` bytes and the index
                       is scaled by that size (ND5 3543). Two dimensions are folded by
                       the front end into one index: first * length of the second +
                       second (CP 7.1). */
    IRX_AT,         /* the storage `value` bytes after the address a gives (a 4-byte
                       value): a component of a record that is reached through its
                       address - a record parameter or in-value (CP 3.4)             */
    IRX_DESC,       /* value = offset from the frame base of a 12-byte array descriptor:
                       an array or BYTES parameter (CP 3.4). Only inside IRX_ELEM and as
                       an argument. */

    /* values */
    IRX_WIDEN,      /* a, a narrower value, in `size` bytes: by sign, or with zeros if
                       a->nonneg                                                     */
    IRX_NEG,        /* a                                                            */
    IRX_ABS,        /* a (RM: ABS)                                                  */
    IRX_INV,        /* NOT on an integer: every bit turned (CP 4.2)                 */
    IRX_BNOT,       /* NOT on a BOOLEAN: TRUE <-> FALSE (CP 5: BI1 INV)             */
    IRX_ADD, IRX_SUB, IRX_MUL, IRX_DIV,     /* a, b. Wrapping in `size`; x/0 as the machine
                                               gives it (docs/ir.md section 7)      */
    IRX_MOD,        /* a MOD b: the remainder the machine's divide leaves (ND5 6311).
                       IRX_DIV and IRX_MOD with `no_sign`: both operands are narrow values
                       that are never negative, and the division is done on them as
                       numbers without sign (probe BE15: Wn UDIV, ND5 6395-6430)     */
    IRX_POW,        /* a ** b (CP 4.2: IXI)                                         */
    IRX_SHIFT,      /* a SHIFT b: arithmetic shift, left for b > 0 (CP 4.2: SHA)    */
    IRX_AND, IRX_OR, IRX_XOR,   /* a, b: bit by bit; on BOOLEANs as well (CP 5). As the
                                   condition of a jump, AND and OR between BOOLEANs stop
                                   as soon as the answer is known; as a value both sides
                                   are always worked out - both as measured in CP 5.  */
    IRX_REL,        /* a cmp b: a BOOLEAN, 1 or 0, in 4 bytes. `no_sign`: the two
                       are compared as numbers without sign (enumerations, CP 7.5;
                       narrow values that are never negative, probes BE06, BE15)     */
    IRX_STORE,      /* a = the value, b = the place it goes to. The value of the
                       expression is the value stored (RM 6146): "5 =: a =: b" nests two
                       of these */
    IRX_CHANGE,     /* a = the value, b = the place. The value of the expression is what
                       the place held BEFORE (RM 6219): "i :=: j =: i" swaps i and j */
    IRX_INCR, IRX_DECR, /* "++ place", "-- place": b = the place; the value is the new
                       content (CP 4.2)                                             */
    IRX_CALL,       /* callee, a = the in-value or NULL, args/nargs. The value is the
                       out-value. The call has two exits (docs/ir.md section 6): after
                       an error exit the caller leaves through its own error exit, or
                       runs its handler if one is in force                           */
    IRX_ADDR,       /* a = a place: its address, a 4-byte value (ADDR, CP 7.2)        */
    IRX_NEW,        /* NEW: `value` bytes of fresh storage; the value is its address.
                       a = NULL: the storage comes from the stack (CP 7.4: #DEMAND);
                       a = an array argument: it is taken IN that array (#NEW). A call
                       with two exits, like IRX_CALL (handler, leave_slot).           */
    IRX_TEXT_MOVE,  /* a = the source, b = the target, both IRX_ADDR_STR or IRX_ADDR_ARR of
                       BYTE elements: "'abc' =: s", "s =: t" - the characters are moved
                       until the source ends or the target is full (CP 1.4, 7.3; ND5
                       8334-8362: string move). Only as a statement. */
    IRX_ADDR_STR,   /* value = index into ir_unit.strings: a string literal as an array
                       argument (its descriptor). Only as an argument.               */
    IRX_ADDR_ARR    /* a = IRX_VAR or IRX_LOCAL (address for index 0), lo, hi: an array
                       data-element as an array argument - the back end makes or builds
                       the descriptor (CP 1.5, 3.4). Only as an argument.            */
} ir_expr_kind;

typedef enum { IRC_EQ, IRC_NE, IRC_GT, IRC_LT, IRC_GE, IRC_LE } ir_cmp;

/* How an argument of a call is passed (CP 3.1, 3.2, 3.4). */
typedef enum {
    IRA_VALUE,      /* stored into the parameter slot before the call                 */
    IRA_WRITE,      /* WRITE: nothing before the call; the slot is copied back into the
                       place after a normal return                                    */
    IRA_READWRITE,  /* READ WRITE: stored before, copied back after                   */
    IRA_DESC        /* an array or BYTES: its 12-byte descriptor is put in the slot   */
} ir_arg_mode;

typedef struct {
    ir_expr    *e;          /* the value, or the place for IRA_WRITE / IRA_READWRITE */
    ir_arg_mode mode;
    uint32_t    offset;     /* of the parameter slot in the frame of the routine called */
    uint8_t     size;       /* bytes of the slot: 1, 2, 4, or 12 for a descriptor */
} ir_arg;

struct ir_expr {
    ir_expr_kind kind;
    uint8_t      size;          /* 1, 2 or 4: see above */
    uint8_t      nonneg;        /* a narrow value that is never negative */
    uint8_t      is_bool;       /* a BOOLEAN: 0 or 1 */
    uint8_t      no_sign;       /* IRX_REL, IRX_DIV, IRX_MOD: see there */
    int32_t      value;
    int32_t      lo, hi;        /* IRX_ADDR_ARR: the bounds of the first dimension */
    ir_var      *var;
    ir_expr     *a, *b;
    ir_cmp       cmp;           /* IRX_REL */
    ir_routine  *callee;        /* IRX_CALL */
    ir_arg      *args;
    int          nargs;
    uint32_t     leave_slot;    /* IRX_CALL inside a routine that is declared inside a
                                   routine: the frame slot of that routine's return
                                   address. After an error exit the caller goes back
                                   through it with the error flag still set (probe BE15),
                                   it does not leave the frame. 0: not in such a routine */
    int          handler;       /* IRX_CALL: 0, or 1 + the label of the local subroutine
                                   that is the ON ROUTINEERROR handler in force: after an
                                   error exit it is called in place of leaving through
                                   the caller's own error exit, and the caller goes on
                                   after the call (CP 6.7) */
};

/*
 * STATEMENTS
 *
 * A LOCAL SUBROUTINE is a piece of code inside a routine that is called from the same
 * routine and runs in the same frame: the body of a FOR over a list of values, a routine
 * declared inside a routine, a handler (CP 12, finding 4). It has a slot in the frame for
 * its return address. IRS_SUB_ENTRY is where it starts, IRS_SUB_CALL calls it,
 * IRS_SUB_RETURN goes back to after the call.
 */
typedef enum {
    IRS_EVAL,        /* e: an expression worked out for its stores and calls           */
    IRS_OUTPUT_INT,  /* e = the device, format = the format text, e2 = the integer     */
    IRS_OUTPUT_BOOL, /* e = the device, format, e2 = the BOOLEAN (CP 8: #UTBO)          */
    IRS_OUTPUT_TEXT, /* e = the device, format, e2 = IRX_ADDR_STR, IRX_ADDR_ARR or
                        IRX_DESC: the text                                             */
    IRS_LABEL,       /* label                                                          */
    IRS_JUMP,        /* label                                                          */
    IRS_JUMP_UNLESS, /* jump to label unless the BOOLEAN e holds                       */
    IRS_JUMP_IF,     /* jump to label if the BOOLEAN e holds                           */
    IRS_LOOP_UP,     /* e = a place, e2 = the limit: add 1 to the place; if it is now
                        <= the limit jump to label (ND5 7452-7460: LOOPI)              */
    IRS_LOOP_DOWN,   /* e = a place, e2 = the limit: take 1 from the place; if it is now
                        >= the limit jump to label (ND5 7534-7542: LOOPD)              */
    IRS_RETURN,      /* e = the out-value or NULL: leave through the normal exit (CP 2.2) */
    IRS_ERRETURN,    /* e = the error value: leave through the error exit (CP 2.2)     */
    IRS_SUB_ENTRY,   /* label = where it starts, slot = frame offset for the return
                        address. Control never runs into it from above: the front end
                        puts a jump around every local subroutine. e = NULL, or the
                        place the error value is stored into when the subroutine is a
                        handler (the ERRCODE slot of the frame, CP 6.7)                */
    IRS_SUB_CALL,    /* label                                                          */
    IRS_SUB_RETURN,  /* slot; e = NULL or the out-value of a routine inside a routine;
                        label = 1: the error flag is cleared first (CP 2.4, 6.7)       */
    IRS_SUB_END,     /* the local subroutine that began at the last IRS_SUB_ENTRY ends
                        here. Nothing is executed; a back end that keeps temporaries in
                        the frame must not let the subroutine and the code that calls it
                        share them, since they run in the same frame                   */
    IRS_FATAL        /* an ASSERT did not hold: handler = 1 + the label of the ON
                        ASSERTFALSE handler to call, or 0: the library's fatal error
                        routine is called (CP 6.6, 6.7)                                */
} ir_stmt_kind;

struct ir_stmt {
    ir_stmt_kind kind;
    uint32_t     line;          /* the source line, as the real compiler numbers it */
    ir_expr     *e, *e2;
    int          format;        /* index into ir_unit.strings */
    int          label;
    uint32_t     slot;
    int          handler;       /* the OUTPUT statements: as ir_expr.handler; IRS_FATAL */
    uint32_t     leave_slot;    /* the OUTPUT statements: as ir_expr.leave_slot */
    ir_stmt     *next;
};

struct ir_routine {
    const char *name;           /* upper case */
    int         is_main;        /* the PROGRAM: it is the start address of the module */
    ir_var     *stack;          /* INISTACK array of the main program */
    ir_stmt    *body;
    int         nlabels;
    /* The frame (CP 2.3): 20 bytes of PREVB, RETA, FREES, ERRCODE and N, then the
     * parameters, one slot for the in-value and/or out-value, the locals, and the areas
     * of the routines declared inside this one. `frame_size` is how far that reaches; the
     * back end puts its temporaries after it. */
    uint32_t    frame_size;
    int32_t     in_slot;        /* offset of the slot the in-value is stored into on entry;
                                   -1: the routine takes no in-value */
    uint8_t     in_size;        /* bytes of the in-value: 1, 2 or 4 */
    uint8_t     out_size;       /* bytes of the out-value; 0: none */
    /* A routine declared inside another one has no frame and no code of its own: it is a
     * local subroutine of `outer` (CP 2.4). `sub_label` is its entry there, `sub_slot`
     * the slot of its return address. */
    ir_routine *outer;
    int         sub_label;
    uint32_t    sub_slot;
    int         exported;       /* named in EXPORT: other modules call it under `name`
                                   (CP 1.6: a DEF group in the real compiler's object) */
    int         external;       /* declared in IMPORT: no body here, another module
                                   exports it under `name` (CP 1.6: a REF group) */
};

/* One module. A source file with several modules gives a chain of units (CP 1.6: the
 * real compiler writes them as separate modules into one object file). */
struct ir_unit {
    const char *module;         /* upper case */
    ir_var     *vars;
    size_t      nvars;
    uint32_t    data_size;      /* bytes of data-elements, before the string literals */
    ir_string  *strings;
    size_t      nstrings;
    ir_routine *routines;       /* in the order of the source; routines declared inside
                                   another one are in the list too (see `outer`), and so
                                   are imported ones (see `external`) */
    size_t      nroutines;
    const ir_unit *next;        /* the next module of the same source file, or NULL */
};

#endif /* PLANC_IR_H */
