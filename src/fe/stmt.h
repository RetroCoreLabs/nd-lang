/*
 * stmt.h - the statement table of PLANC-500 G, as a function (plan K4).
 *
 * The statement list of the real compiler (nd500/planc-500-g00.asm 08004620) reads a symbol,
 * runs the order check (order.h), and goes to the routine the table at 08009344 names for the
 * symbol kind (byte +4 of the symbol entry, bits 0-6). The table with the target of every kind:
 * docs/measurements/frontend-map-2026-10-15.md part 1 section 1. This file is that table.
 *
 * Only the table of the statement lists at module level and in a routine body is here. The table
 * of the lists inside IF, CASE, FOR, DO and ON (080094E4) differs in a few kinds; which kinds it
 * ends the list for is not read completely, so it is not built.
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

#endif /* FE_STMT_H */
