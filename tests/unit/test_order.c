/*
 * The statement order check (src/fe/order.c, nd500/planc-500-g00.asm 08004C5A). One row per
 * transition of docs/measurements/order-check-2026-10-15.md section 4; the probe sequences of
 * section 5 at the end.
 */
#include "ptest.h"
#include "order.h"

#include <stdio.h>

typedef struct {
    const char *what;
    int state, level, depth, record, marker;   /* before */
    int kind, klass;
    int allowed, state_after, inistack, head_end;
} row;

#define EXEC     FE_KIND_VALUE
#define DECL     FE_KIND_TYPE_NAME
#define ENDIF    0x1B
#define OTHERK   0x01
#define HEADING  FE_CLASS_ROUTINE
#define LABEL    FE_CLASS_LABEL

static const row rows[] = {
    /* what                          S  L  D  R  Q   kind                 class  ok S' ini head */
    { "MODULE at state 1",           1, 0, 0, 0, 0, FE_KIND_MODULE,       0,     1, 1, 0, 1 },
    { "MODULE at state 0",           0, 0, 0, 0, 0, FE_KIND_MODULE,       0,     1, 1, 0, 1 },
    { "MODULE at state 2",           2, 1, 0, 0, 0, FE_KIND_MODULE,       0,     0, 2, 0, 0 },
    { "IMPORT at state 1",           1, 1, 0, 0, 0, FE_KIND_IMPORT,       0,     1, 1, 0, 0 },
    { "EXPORT at state 2",           2, 1, 0, 0, 0, FE_KIND_EXPORT,       0,     0, 2, 0, 0 },
    { "TYPE at state 1",             1, 1, 0, 0, 0, FE_KIND_TYPE,         0,     1, 1, 0, 0 },
    { "TYPE at state 2",             2, 1, 0, 0, 0, FE_KIND_TYPE,         0,     1, 2, 0, 0 },
    { "CONSTANT at state 3",         3, 1, 1, 0, 0, FE_KIND_CONSTANT,     0,     1, 3, 0, 0 },
    { "TYPE at state 4",             4, 1, 1, 0, 0, FE_KIND_TYPE,         0,     0, 4, 0, 0 },
    { "declaration at state 1",      1, 1, 0, 0, 0, DECL,                 0,     1, 2, 0, 1 },
    { "declaration at state 2",      2, 1, 0, 0, 0, DECL,                 0,     1, 2, 0, 0 },
    { "declaration at state 3",      3, 1, 1, 0, 0, DECL,                 0,     1, 3, 0, 0 },
    { "declaration at state 4",      4, 1, 1, 0, 0, DECL,                 0,     0, 4, 0, 0 },
    { "heading at state 1",          1, 1, 0, 0, 0, DECL,                 HEADING, 1, 3, 0, 1 },
    { "heading at state 2",          2, 1, 0, 0, 0, DECL,                 HEADING, 1, 3, 0, 0 },
    { "heading at state 3",          3, 1, 1, 0, 0, DECL,                 HEADING, 1, 3, 0, 0 },
    { "heading at state 3 in record",3, 1, 1, 1, 0, DECL,                 HEADING, 0, 3, 0, 0 },
    { "heading at state 4",          4, 1, 1, 0, 0, DECL,                 HEADING, 0, 4, 0, 0 },
    { "heading at state 4 inline",   4, 1, 1, 0, 3, DECL,                 HEADING, 1, 3, 0, 0 },
    { "LABEL at state 3",            3, 1, 1, 0, 0, DECL,                 LABEL, 1, 3, 0, 0 },
    { "LABEL at state 2 (DCL24)",    2, 1, 0, 0, 0, DECL,                 LABEL, 0, 2, 0, 0 },
    { "statement at state 1 (CMD21)",1, 0, 0, 0, 0, EXEC,                 0,     0, 1, 0, 0 },
    { "statement at state 2",        2, 1, 0, 0, 0, EXEC,                 0,     0, 2, 0, 0 },
    { "number at state 2 (MAC19)",   2, 1, 0, 0, 0, 0x02,                 0,     0, 2, 0, 0 },
    { "statement at state 3",        3, 1, 1, 0, 0, EXEC,                 0,     1, 4, 1, 0 },
    { "statement at state 3 inline", 3, 1, 1, 0, 3, EXEC,                 0,     1, 4, 0, 0 },
    { "statement at state 4",        4, 1, 1, 0, 0, EXEC,                 0,     1, 4, 0, 0 },
    { "IF at state 3",               3, 1, 1, 0, 0, 0x17,                 0,     1, 4, 1, 0 },
    { "ENDIF at state 3 (INI07)",    3, 1, 1, 0, 0, ENDIF,                0,     0, 3, 0, 0 },
    { "ENDIF at state 4",            4, 1, 1, 0, 0, ENDIF,                0,     1, 4, 0, 0 },
    { "ENDDO at state 2",            2, 1, 0, 0, 0, 0x24,                 0,     0, 2, 0, 0 },
    { "INISTACK at state 3, depth 1",3, 1, 1, 0, 0, FE_KIND_INISTACK,     0,     1, 3, 0, 0 },
    { "INISTACK at depth 2",         3, 1, 2, 0, 0, FE_KIND_INISTACK,     0,     0, 3, 0, 0 },
    { "INISTACK at state 4",         4, 1, 1, 0, 0, FE_KIND_INISTACK,     0,     0, 4, 0, 0 },
    { "ROUTINE word, level 0",       1, 0, 0, 0, 0, FE_KIND_ROUTINE,      0,     1, 1, 0, 0 },
    { "ROUTINE word, level 1, state 1", 1, 1, 0, 0, 0, FE_KIND_ROUTINE,   0,     1, 2, 0, 1 },
    { "ROUTINE word at state 3",     3, 1, 1, 0, 0, FE_KIND_ROUTINE,      0,     1, 3, 0, 0 },
    { "ENDROUTINE at state 3",       3, 1, 1, 0, 0, FE_KIND_ENDROUTINE,   0,     1, 2, 1, 0 },
    { "ENDROUTINE at state 4",       4, 1, 1, 0, 0, FE_KIND_ENDROUTINE,   0,     1, 2, 0, 0 },
    { "ENDROUTINE at depth 2",       4, 1, 2, 0, 0, FE_KIND_ENDROUTINE,   0,     1, 3, 0, 0 },
    { "ENDROUTINE at state 2",       2, 1, 0, 0, 0, FE_KIND_ENDROUTINE,   0,     0, 2, 0, 0 },
    { "ENDROUTINE inline",           3, 1, 1, 0, 3, FE_KIND_ENDROUTINE,   0,     1, 3, 0, 0 },
    { "ENDRECORD in a record",       2, 1, 0, 1, 0, FE_KIND_ENDRECORD,    0,     1, 2, 0, 0 },
    { "ENDRECORD outside a record",  2, 1, 0, 0, 0, FE_KIND_ENDRECORD,    0,     0, 2, 0, 0 },
    { "ENDRECORD at state 4",        4, 1, 1, 1, 0, FE_KIND_ENDRECORD,    0,     0, 4, 0, 0 },
    { "ENDMODULE at state 2, level 1", 2, 1, 0, 0, 0, FE_KIND_ENDMODULE,  0,     1, 0, 0, 0 },
    { "ENDMODULE at state 2, level 2", 2, 2, 0, 0, 0, FE_KIND_ENDMODULE,  0,     1, 1, 0, 0 },
    { "ENDMODULE at state 1, level 1", 1, 1, 0, 0, 0, FE_KIND_ENDMODULE,  0,     1, 0, 0, 1 },
    { "ENDMODULE at state 3 (LEX67)", 3, 1, 1, 0, 0, FE_KIND_ENDMODULE,   0,     0, 3, 0, 0 },
    { "ENDMODULE at level 0",        2, 0, 0, 0, 0, FE_KIND_ENDMODULE,    0,     0, 2, 0, 0 },
    { "an unknown name",             1, 0, 0, 0, 0, OTHERK,               0,     1, 1, 0, 0 },
    { "an unknown name at state 4",  4, 1, 1, 0, 0, OTHERK,               0,     1, 4, 0, 0 },
    { "the end of a statement",      3, 1, 1, 0, 0, 0x2F,                 0,     1, 3, 0, 0 },
};

static void t_rows(void)
{
    size_t i;
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        const row *r = &rows[i];
        fe_order o;
        fe_order_out out;
        o.state = r->state;
        o.level = r->level;
        o.depth = r->depth;
        o.record = r->record;
        o.marker = r->marker;
        out = fe_order_check(&o, r->kind, r->klass);
        if (out.allowed != r->allowed || o.state != r->state_after ||
            out.inistack_check != r->inistack || out.head_end != r->head_end) {
            printf("    row \"%s\": allowed %d (want %d), state %d (want %d), inistack %d (want %d), "
                   "head-end %d (want %d)\n", r->what, out.allowed, r->allowed, o.state,
                   r->state_after, out.inistack_check, r->inistack, out.head_end, r->head_end);
            ptest_failed_checks++;
        }
    }
}

/* A program starts in state 1 (08008E24 is set to 1 at 0800CE06). */
static void t_start(void)
{
    fe_order o;
    fe_order_init(&o);
    CHECK_INT(o.state, FE_STATE_HEAD);
    CHECK_INT(o.level, 0);
}

/* Every symbol kind goes to one case: the 88 words of the table 08009680. The kinds that a
 * statement can start with are tested at the state that tells the cases apart: at state 0 only
 * MODULE and the "others" are allowed (and ROUTINE, which is never refused). */
static void t_table(void)
{
    int kind, allowed_at_0 = 0;
    for (kind = 0; kind < FE_KIND_COUNT; kind++) {
        fe_order o;
        fe_order_init(&o);
        o.state = FE_STATE_NONE;
        o.level = 1;
        if (fe_order_check(&o, kind, 0).allowed)
            allowed_at_0++;
    }
    /* MODULE (2A), ROUTINE (12), and the 39 kinds of the "others" group of the table (88 words:
     * 25 executable, 13 closing words, 11 with a case of their own, 39 others) */
    CHECK_INT(allowed_at_0, 2 + 39);
}

/* The probe sequences of section 5. */
static void t_ini07(void)
{
    /* module level: INTEGER ARRAY stack: state 2; PROGRAM main: a routine heading, state 3 */
    fe_order o = { FE_STATE_DECLS, 1, 0, 0, 0 };
    fe_order_out out;
    o.depth = 1;
    out = fe_order_check(&o, FE_KIND_TYPE_NAME, FE_CLASS_ROUTINE);
    CHECK(out.allowed && o.state == FE_STATE_ROUTINE);
    /* line 5, IF: allowed at state 3, and the INISTACK test comes first; it raises an error, so
     * the statement is dropped and the state stays 3 */
    out = fe_order_check(&o, 0x17, 0);
    CHECK(out.allowed && out.inistack_check);
    o.state = FE_STATE_ROUTINE;
    /* line 6, INISTACK: allowed, state stays 3 */
    out = fe_order_check(&o, FE_KIND_INISTACK, 0);
    CHECK(out.allowed && o.state == FE_STATE_ROUTINE);
    /* line 7, ENDIF: refused at state 3: MISPLACED STATEMENT "ENDIF" */
    out = fe_order_check(&o, 0x1B, 0);
    CHECK(!out.allowed && o.state == FE_STATE_ROUTINE);
    /* line 8, 7 =: n: allowed, state 4 (no INISTACK test: it was done at line 5? it is asked
     * again, and now passes) */
    out = fe_order_check(&o, 0x02, 0);
    CHECK(out.allowed && o.state == FE_STATE_STATEMENTS);
    /* line 9, ENDROUTINE: back to state 2 */
    out = fe_order_check(&o, FE_KIND_ENDROUTINE, 0);
    CHECK(out.allowed && o.state == FE_STATE_DECLS);
    /* line 10, ENDMODULE at level 1: state 0 */
    out = fe_order_check(&o, FE_KIND_ENDMODULE, 0);
    CHECK(out.allowed && o.state == FE_STATE_NONE);
}

static void t_lex02(void)
{
    /* LEX02: the declaration line `INTEGER : abc_` raised an error and the catcher skipped
     * `PROGRAM : main`, so the state is still 2: INISTACK, a number statement and ENDROUTINE are
     * refused, and ENDMODULE is allowed (state 0) */
    fe_order o = { FE_STATE_DECLS, 1, 0, 0, 0 };
    CHECK(!fe_order_check(&o, FE_KIND_INISTACK, 0).allowed);
    CHECK(!fe_order_check(&o, 0x02, 0).allowed);
    CHECK(!fe_order_check(&o, FE_KIND_ENDROUTINE, 0).allowed);
    CHECK(fe_order_check(&o, FE_KIND_ENDMODULE, 0).allowed && o.state == FE_STATE_NONE);
}

const ptest_case order_cases[] = {
    { "order.every_transition_of_the_check", t_rows },
    { "order.a_program_starts_in_state_1", t_start },
    { "order.the_table_of_kinds", t_table },
    { "order.probe_INI07", t_ini07 },
    { "order.probe_LEX02", t_lex02 },
    { NULL, NULL }
};
