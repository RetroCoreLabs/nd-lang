/*
 * The statement table (src/planc/fe/stmt.c, nd500/planc-500-g00.asm 08009344): the target of every
 * kind 00-57 as docs/measurements/frontend-map-2026-10-15.md part 1 section 1 lists them. The
 * kinds the table sends to ILLEGAL SYNTAX are checked as a group, because the map names them
 * only as "every other kind".
 */
#include "ptest.h"
#include "stmt.h"
#include "order.h"

#include <string.h>

typedef struct
{
    int kind;
    fe_route_kind route;
    unsigned target;
} row;

static const row rows[] = {
    {0x01, FE_ROUTE_EXPR_OR_DECL, 0},    {0x03, FE_ROUTE_EXPR_OR_DECL, 0},
    {0x0F, FE_ROUTE_EXPR_OR_DECL, 0},    {0x10, FE_ROUTE_EXPR_OR_DECL, 0},
    {0x12, FE_ROUTE_EXPR_OR_DECL, 0},    {0x02, FE_ROUTE_EXPRESSION, 0},
    {0x04, FE_ROUTE_EXPRESSION, 0},      {0x07, FE_ROUTE_EXPRESSION, 0},
    {0x30, FE_ROUTE_EXPRESSION, 0},      {0x36, FE_ROUTE_EXPRESSION, 0},
    {0x3C, FE_ROUTE_EXPRESSION, 0},      {0x3E, FE_ROUTE_EXPRESSION, 0},
    {0x3F, FE_ROUTE_EXPRESSION, 0},      {0x42, FE_ROUTE_EXPRESSION, 0},
    {0x43, FE_ROUTE_EXPRESSION, 0},      {0x47, FE_ROUTE_EXPRESSION, 0},
    {0x48, FE_ROUTE_EXPRESSION, 0},      {0x49, FE_ROUTE_EXPRESSION, 0},
    {0x4A, FE_ROUTE_EXPRESSION, 0},      {0x54, FE_ROUTE_EXPRESSION, 0},
    {0x55, FE_ROUTE_EXPRESSION, 0},      {0x11, FE_ROUTE_TARGET, 0x08007B95},
    {0x13, FE_ROUTE_TARGET, 0x08005F2E}, {0x14, FE_ROUTE_TARGET, 0x0800614B},
    {0x15, FE_ROUTE_TARGET, 0x08005B13}, {0x16, FE_ROUTE_TARGET, 0x08005D6C},
    {0x17, FE_ROUTE_TARGET, 0x0800960E}, {0x1C, FE_ROUTE_TARGET, 0x08009752},
    {0x1F, FE_ROUTE_TARGET, 0x08009B27}, {0x20, FE_ROUTE_TARGET, 0x08009C66},
    {0x25, FE_ROUTE_TARGET, 0x08009D1F}, {0x26, FE_ROUTE_TARGET, 0x08009FCA},
    {0x27, FE_ROUTE_TARGET, 0x0800A029}, {0x28, FE_ROUTE_TARGET, 0x0800A060},
    {0x2A, FE_ROUTE_TARGET, 0x08005169}, {0x2B, FE_ROUTE_TARGET, 0x080053FF},
    {0x2C, FE_ROUTE_RETURN, 0},          {0x2D, FE_ROUTE_TARGET_RETURN, 0x08007863},
    {0x2F, FE_ROUTE_GO_ON, 0},           {0x37, FE_ROUTE_TARGET, 0x0801C462},
    {0x56, FE_ROUTE_TARGET, 0x08009D5C}, {0x57, FE_ROUTE_TARGET, 0x08009F28},
};

static void t_rows(void)
{
    size_t i;
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        fe_route r = fe_statement_route(rows[i].kind);
        if (r.route != rows[i].route || r.target != rows[i].target)
        {
            printf("    kind %02X: route %d target %08X, expected %d %08X\n", rows[i].kind,
                   (int)r.route, r.target, (int)rows[i].route, rows[i].target);
            ptest_failed_checks++;
        }
    }
}

/* The map names these as ILLEGAL SYNTAX: 00 (end of input), POINTER, ARRAY, RANGE, the error
 * names, THEN, ELSE, ENDIF, EXITFOR and EXITWHILE. Every kind that is in no row is too. */
static void t_illegal(void)
{
    static const int named[] = {0x00, 0x05, 0x06, 0x08, 0x2E, 0x18, 0x1A, 0x1B, 0x21, 0x22};
    int kind;
    size_t i;
    size_t j;
    for (i = 0; i < sizeof named / sizeof named[0]; i++)
    {
        CHECK(fe_statement_route(named[i]).route == FE_ROUTE_ILLEGAL_SYNTAX);
    }
    for (kind = 0; kind < FE_KIND_COUNT; kind++)
    {
        int listed = 0;
        for (j = 0; j < sizeof rows / sizeof rows[0]; j++)
        {
            listed |= rows[j].kind == kind;
        }
        if (!listed)
        {
            CHECK(fe_statement_route(kind).route == FE_ROUTE_ILLEGAL_SYNTAX);
        }
    }
    CHECK(fe_statement_route(-1).route == FE_ROUTE_ILLEGAL_SYNTAX);
    CHECK(fe_statement_route(FE_KIND_COUNT).route == FE_ROUTE_ILLEGAL_SYNTAX);
}

const ptest_case stmt_cases[] = {{"stmt.the_table_of_kinds", t_rows},
                                 {"stmt.every_other_kind_is_illegal_syntax", t_illegal},
                                 {NULL, NULL}};
