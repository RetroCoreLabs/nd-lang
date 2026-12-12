/*
 * stmt.h - the statement table of PLANC-500 G, as a function (plan K4).
 *
 * The statement list of the real compiler (nd500/planc-500-g00.asm 08004620) reads a symbol,
 * runs the order check (order.h), and goes to the routine the table at 08009344 names for the
 * symbol kind (byte +4 of the symbol entry, bits 0-6). The table with the target of every kind:
 * docs/measurements/frontend-map-2026-10-15.md part 1 section 1. This file is that table.
 *
 * fe_statement_route is the table of the statement lists at module level and in a routine body
 * (08009344). fe_inner_route is the table of the lists inside IF, CASE, FOR, DO, WHILE and ON
 * (080094E4, used by the list 0800488A; its callers are the readers of those words only,
 * 0800963A to 0800A135 - USING, 08009D5C, reads its head and returns, it has no list of its own).
 * Both tables read word by word from nd500/planc-500-g00.dom (file offset = address - 07FD9000).
 */
#ifndef FE_STMT_H
#define FE_STMT_H

typedef enum
{
    FE_ROUTE_ILLEGAL_SYNTAX, /* 08004848: ILLEGAL SYNTAX, every kind not named below */
    FE_ROUTE_EXPR_OR_DECL,   /* 0800469A: an expression statement (0800D33C) in parse state 4,
                                  otherwise a declaration (080063D4) */
    FE_ROUTE_EXPRESSION,     /* 080046D2: an expression statement (0800D33C) */
    FE_ROUTE_TARGET,         /* the routine at `target` reads the statement */
    FE_ROUTE_RETURN,         /* ENDRECORD: the list returns */
    FE_ROUTE_TARGET_RETURN,  /* ENDROUTINE: the routine at `target` runs, then the list returns */
    FE_ROUTE_GO_ON           /* `;`: read the next symbol */
} fe_route_kind;

typedef struct
{
    fe_route_kind route;
    unsigned target; /* the address in the real compiler, for FE_ROUTE_TARGET and
                                  FE_ROUTE_TARGET_RETURN; otherwise 0 */
} fe_route;

/**
 * @brief Tells where the statement table sends a statement that starts with a symbol of
 *        this kind.
 *
 * @param kind Kind of the symbol, 0 to FE_KIND_COUNT - 1; anything else is ILLEGAL SYNTAX.
 * @return The route; there is no error return, ILLEGAL SYNTAX is a route of its own.
 */
fe_route fe_statement_route(int kind);

typedef enum
{
    FE_INNER_END,        /* 080049F2: the word is put back (0800C618) and the list returns with
                            no message; the construct then wants its end word */
    FE_INNER_EXPRESSION, /* 080048D4 (kinds 02-04, 07, 10, 30, 36, 3C, 3E, 3F, 42, 43, 47-4A,
                            54, 55) and 080049D4 (kind 01, an unknown name): the same code - the
                            word is put back and the expression statement 0800D33C reads the
                            statement; there is no declaration in this list */
    FE_INNER_GO_ON,      /* 080048F3, kind 2F (`;`): read the next symbol */
    FE_INNER_ENDROUTINE, /* 080049B5, kind 2D: MISSING KEYWORD with the text at 080094D8 */
    FE_INNER_TARGET      /* the routine at `target` reads the statement (a stub that calls the
                            same reader as the outer table) */
} fe_inner_kind;

typedef struct
{
    fe_inner_kind route;
    unsigned target; /* the reader's address for FE_INNER_TARGET, otherwise 0 */
} fe_inner;

/**
 * @brief Tells where the table of the lists inside a construct (080094E4) sends a statement
 *        that starts with a symbol of this kind.
 *
 * @param kind Kind of the symbol; anything outside 0 to FE_KIND_COUNT - 1 ends the list.
 * @return The route.
 */
fe_inner fe_inner_route(int kind);

/* 0800F104: ILLEGAL SYNTAX, the operand-start target of every kind not named in
 * fe_operand_start (00, 01, 05, 06, 08-0F, 11-35 but 30, 37-3B, 3D, 40, 41, 44-46, 4B-53, 56,
 * 57; read from the table words of the .dom). Kind 01 (an unknown name) goes there too, but
 * where its NOT PREVIOUSLY DECLARED comes from is not settled (frontend-map part 2 section 2). */
#define FE_OPERAND_ILLEGAL_SYNTAX 0x0800F104u

/**
 * @brief Tells which routine of the expression reader (table 0800A55C, used by 0800E416)
 *        reads an operand that starts with a symbol of this kind.
 *
 * @param kind Kind of the symbol.
 * @return The routine's address in PLANC-500 G; FE_OPERAND_ILLEGAL_SYNTAX for every kind the
 *         table sends to ILLEGAL SYNTAX.
 */
unsigned fe_operand_start(int kind);

/**
 * @brief Gives the symbol kind of a predeclared name that the parser reads as a word: the kind
 *        byte of its entry in the real compiler's symbol table.
 *
 * Only the names TYPEOF, USING and ENDUSING are in it. The caller asks only when the program
 * has not declared the name itself: the program's entry is found first.
 *
 * @param name           The name, in capitals.
 * @param target_machine 500 for PLANC-500 G, 100 for PLANC-100 F.
 * @return The kind (FE_KIND_TYPEOF, FE_KIND_USING, FE_KIND_ENDUSING), or 0 when the name has
 *         no such entry on that compiler.
 */
int fe_predeclared_kind(const char *name, int target_machine);

/**
 * @brief Gives the symbol kind PLANC-500 G finds for an operator token: the kind byte of the
 *        first entry with that spelling in its symbol table.
 *
 * @param op A planc_op value (planc.h).
 * @return The kind; 0 for an operator whose entry was not read.
 */
int fe_operator_kind(int op);

/**
 * @brief Gives the operator a word names when the word is found as its predeclared entry:
 *        ABS, MOD, SHIFT, AND, OR, XOR, NOT, IN. Their entries in PLANC-500 G are operator
 *        entries (kind 04 class B, fe_operator_kind), not routines.
 *
 * @param key The name, in capitals, cut to ten characters.
 * @return The planc_op value, or 0 when the name is none of these words.
 */
int fe_word_operator(const char *key);

#endif /* FE_STMT_H */
