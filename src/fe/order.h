/*
 * order.h - the statement order check of PLANC-500 G, as a function (plan K3).
 *
 * The real compiler runs one routine before each module-level or routine-body statement is
 * parsed (nd500/planc-500-g00.asm 08004C5A). It looks at the symbol kind of the statement's
 * first word and at the parse state, and either allows the statement and sets the new state,
 * or refuses it (MISPLACED STATEMENT; the old state stays). The whole mechanism with its
 * addresses: docs/measurements/order-check-2026-10-15.md. This file is that routine with the
 * parts that print and raise left to the caller.
 */
#ifndef FE_ORDER_H
#define FE_ORDER_H

/* The parse state (08008E24). */
enum
{
    FE_STATE_NONE = 0,      /* after the outermost ENDMODULE */
    FE_STATE_HEAD = 1,      /* the head of a module: IMPORT, EXPORT, TYPE, CONSTANT, declarations */
    FE_STATE_DECLS = 2,     /* module-level declarations */
    FE_STATE_ROUTINE = 3,   /* the declarations of a routine */
    FE_STATE_STATEMENTS = 4 /* the statements of a routine */
};

/* The symbol kinds of the real compiler that the check tells apart (the byte +4 of a symbol
 * entry, bits 0-6; docs/measurements/frontend-map-2026-10-15.md part 1 section 0). */
enum
{
    FE_KIND_TYPE_NAME = 0x03, /* a type: a declaration starts with it */
    FE_KIND_VALUE = 0x04,     /* a data element or routine name: executable */
    FE_KIND_INISTACK = 0x11,
    FE_KIND_ROUTINE = 0x12,
    FE_KIND_TYPE = 0x13,     /* the word TYPE */
    FE_KIND_CONSTANT = 0x14, /* the word CONSTANT */
    FE_KIND_IMPORT = 0x15,
    FE_KIND_EXPORT = 0x16,
    FE_KIND_MODULE = 0x2A,
    FE_KIND_ENDMODULE = 0x2B,
    FE_KIND_ENDRECORD = 0x2C,
    FE_KIND_ENDROUTINE = 0x2D,
    FE_KIND_TYPEOF = 0x10,   /* the predeclared name TYPEOF (G and F) */
    FE_KIND_USING = 0x56,    /* the predeclared name USING (PLANC-500 G) */
    FE_KIND_ENDUSING = 0x57, /* the predeclared name ENDUSING (PLANC-500 G) */
    FE_KIND_COUNT = 0x58
};

/* The class nibble of a symbol entry (+4, bits 1CH-1FH) that matters for a type name. */
enum
{
    FE_CLASS_ROUTINE = 0x0B, /* a routine heading ("ROUTINE VOID,VOID : name") */
    FE_CLASS_LABEL = 0x0D    /* LABEL */
};

/* The variables the check reads and writes. */
typedef struct
{
    int state;  /* S, 08008E24 */
    int level;  /* L, 08008E30: module nesting level */
    int depth;  /* D, 08008E38: routine depth, 1 = the outermost */
    int record; /* R, 08008E44: non-zero inside a record body */
    int marker; /* Q, 08008E34: 3 inside an INLINE expansion */
} fe_order;

/* What the caller must do besides setting the state. */
typedef struct
{
    int allowed;        /* 0: MISPLACED STATEMENT; the state is as it was */
    int inistack_check; /* 1: run the INISTACK test (080076A9) before the statement is read;
                              when it raises an error the state stays and the statement is
                              dropped */
    int head_end;       /* 1: the head-end work of the module (4FCD) is due */
} fe_order_out;

/**
 * @brief Sets the state a program starts in: 1 (08008E24 is set to 1 at 0800CE06).
 *
 * @param o The order state to set.
 */
void fe_order_init(fe_order *o);

/**
 * @brief Runs the statement order check of the real compiler.
 *
 * @param o     The order state; o->state is updated when the statement is allowed.
 * @param kind  Symbol kind of the first word of the statement, 0 to 0x57.
 * @param klass Class nibble of its symbol entry.
 * @return What the caller must do besides setting the state; out.allowed is 0 for MISPLACED
 *         STATEMENT. There is no other error return.
 */
fe_order_out fe_order_check(fe_order *o, int kind, int klass);

#endif /* FE_ORDER_H */
