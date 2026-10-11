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
 * WHAT IS COVERED TODAY - the front end refuses everything else with a diagnostic, it never
 * leaves a construct out silently:
 *   data      module-level INTEGER (32 bit) data-elements, INTEGER arrays, BYTES
 *   code      the main program with INISTACK; stores; + - * / and unary minus on INTEGER;
 *             relations in IF; IF / ELSIF / ELSE; DO ... WHILE ... ENDDO;
 *             OUTPUT(device, format, integer or string or BYTES)
 */
#ifndef PLANC_IR_H
#define PLANC_IR_H

#include <stddef.h>
#include <stdint.h>

typedef struct ir_var    ir_var;
typedef struct ir_expr   ir_expr;
typedef struct ir_stmt   ir_stmt;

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
};

/* A string literal. The real compiler emits the text and, after it, a descriptor of three
 * words - address, lowest index 0, highest index length-1 - each time the literal is used
 * (docs/be-nd500/code-patterns.md 1.4). */
typedef struct {
    const char *text;
    uint32_t    len;
} ir_string;

typedef enum {
    IRX_CONST,      /* value                                                        */
    IRX_VAR,        /* var                                                          */
    IRX_NEG,        /* a                                                            */
    IRX_ADD, IRX_SUB, IRX_MUL, IRX_DIV,     /* a, b. 32-bit, wrapping; x/0 as the machine
                                               gives it (docs/ir.md section 7)      */
    IRX_STORE,      /* a = the value, var = where it goes. The value of the expression is
                       the value stored (RM 6146): "5 =: a =: b" nests two of these */
    IRX_CHANGE      /* a = the value, var = where it goes. The value of the expression is
                       what var held BEFORE (RM 6219): "i :=: j =: i" swaps i and j */
} ir_expr_kind;

struct ir_expr {
    ir_expr_kind kind;
    int32_t      value;
    ir_var      *var;
    ir_expr     *a, *b;
};

typedef enum { IRC_EQ, IRC_NE, IRC_GT, IRC_LT, IRC_GE, IRC_LE } ir_cmp;

typedef enum {
    IRS_EVAL,        /* e: an expression worked out for its stores                     */
    IRS_OUTPUT_INT,  /* e = the device, format = the format text, e2 = the integer     */
    IRS_OUTPUT_TEXT, /* e = the device, format, text = a string literal, or var = BYTES */
    IRS_LABEL,       /* label                                                          */
    IRS_JUMP,        /* label                                                          */
    IRS_JUMP_UNLESS  /* jump to label unless "e cmp e2" holds                          */
} ir_stmt_kind;

struct ir_stmt {
    ir_stmt_kind kind;
    uint32_t     line;          /* the source line, as the real compiler numbers it */
    ir_expr     *e, *e2;
    ir_cmp       cmp;
    int          format, text;  /* indexes into ir_unit.strings; text is -1 with var */
    ir_var      *var;
    int          label;
    ir_stmt     *next;
};

typedef struct {
    const char *name;           /* upper case */
    int         is_main;        /* the PROGRAM: it is the start address of the module */
    ir_var     *stack;          /* INISTACK array of the main program */
    ir_stmt    *body;
    int         nlabels;
} ir_routine;

typedef struct {
    const char *module;         /* upper case */
    ir_var     *vars;
    size_t      nvars;
    uint32_t    data_size;      /* bytes of data-elements, before the string literals */
    ir_string  *strings;
    size_t      nstrings;
    ir_routine *routines;
    size_t      nroutines;
} ir_unit;

#endif /* PLANC_IR_H */
