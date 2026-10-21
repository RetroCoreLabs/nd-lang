/*
 * order.c - the statement order check of PLANC-500 G (nd500/planc-500-g00.asm 08004C5A).
 * The specification with every address is docs/measurements/order-check-2026-10-15.md; the
 * table here is the real table 08009680, read from the domain file.
 */
#include "order.h"

#include <stdint.h>
#include <string.h>

typedef enum
{
    CASE_OTHER,         /* 08004F97: always allowed, no change */
    CASE_MODULE,        /* 08004C73 */
    CASE_IMPORT_EXPORT, /* 08004C9D */
    CASE_TYPE_CONSTANT, /* 08004CB0 */
    CASE_DECLARATION,   /* 08004CF2 */
    CASE_INISTACK,      /* 08004F5B */
    CASE_ROUTINE,       /* 08004F7D */
    CASE_ENDROUTINE,    /* 08004DD4 */
    CASE_ENDRECORD,     /* 08004E53 */
    CASE_ENDMODULE,     /* 08004EF9 */
    CASE_CLOSER,        /* 08004F42 */
    CASE_EXECUTABLE     /* 08004E84 */
} order_case;

/* Which case a symbol kind goes to: the 88 words of the table 08009680. */
static order_case case_of(int kind)
{
    static const uint8_t exec_kinds[] = {0x02, 0x04, 0x07, 0x17, 0x1C, 0x1F, 0x20, 0x26, 0x27,
                                         0x28, 0x30, 0x36, 0x37, 0x3C, 0x3E, 0x3F, 0x42, 0x43,
                                         0x47, 0x48, 0x49, 0x4A, 0x54, 0x55, 0x56};
    static const uint8_t closer_kinds[] = {0x18, 0x19, 0x1A, 0x1B, 0x1D, 0x1E, 0x21,
                                           0x22, 0x23, 0x24, 0x25, 0x29, 0x57};
    size_t i;

    switch (kind)
    {
    case FE_KIND_MODULE:
        return CASE_MODULE;
    case FE_KIND_IMPORT:
    case FE_KIND_EXPORT:
        return CASE_IMPORT_EXPORT;
    case FE_KIND_TYPE:
    case FE_KIND_CONSTANT:
        return CASE_TYPE_CONSTANT;
    case FE_KIND_TYPE_NAME:
        return CASE_DECLARATION;
    case FE_KIND_INISTACK:
        return CASE_INISTACK;
    case FE_KIND_ROUTINE:
        return CASE_ROUTINE;
    case FE_KIND_ENDROUTINE:
        return CASE_ENDROUTINE;
    case FE_KIND_ENDRECORD:
        return CASE_ENDRECORD;
    case FE_KIND_ENDMODULE:
        return CASE_ENDMODULE;
    default:
        break;
    }
    for (i = 0; i < sizeof exec_kinds; i++)
    {
        if (exec_kinds[i] == kind)
        {
            return CASE_EXECUTABLE;
        }
    }
    for (i = 0; i < sizeof closer_kinds; i++)
    {
        if (closer_kinds[i] == kind)
        {
            return CASE_CLOSER;
        }
    }
    return CASE_OTHER;
}

void fe_order_init(fe_order *o)
{
    memset(o, 0, sizeof *o);
    o->state = FE_STATE_HEAD;
}

/* The declaration case of fe_order_check (4CF2): returns whether the declaration of class
 * `klass` is allowed in state `old`, and sets *s to the state that follows. */
static int order_declaration(const fe_order *o, int old, int klass, int *s)
{
    int allowed;

    if (klass == FE_CLASS_ROUTINE)
    { /* 4D2A, 4D49, 4D5C: a routine heading */
        allowed = (old == FE_STATE_HEAD || old == FE_STATE_DECLS ||
                   (old == FE_STATE_ROUTINE && o->record == 0) ||
                   (old == FE_STATE_STATEMENTS && o->marker == 3));
        *s = FE_STATE_ROUTINE;
    }
    else if (klass == FE_CLASS_LABEL)
    { /* 4D6E */
        allowed = (old == FE_STATE_ROUTINE);
    }
    else
    { /* 4D80: an ordinary declaration */
        allowed = (old == FE_STATE_HEAD || old == FE_STATE_DECLS || old == FE_STATE_ROUTINE);
        if (old == FE_STATE_HEAD)
        {
            *s = FE_STATE_DECLS;
        }
    }
    return allowed;
}

fe_order_out fe_order_check(fe_order *o, int kind, int klass)
{
    fe_order_out out;
    int old = o->state;
    int s = old;
    int allowed = 1;
    int boundary = 0;

    memset(&out, 0, sizeof out);
    switch (case_of(kind))
    {
    case CASE_MODULE: /* 4C73: state 0 or 1, then 1 */
        allowed = (old == FE_STATE_NONE || old == FE_STATE_HEAD);
        s = FE_STATE_HEAD;
        boundary = 1;
        break;
    case CASE_IMPORT_EXPORT: /* 4C9D */
        allowed = (old == FE_STATE_HEAD);
        break;
    case CASE_TYPE_CONSTANT: /* 4CB0: at state 4 the state is set to 3 and refused */
        allowed = (old == FE_STATE_HEAD || old == FE_STATE_DECLS || old == FE_STATE_ROUTINE);
        break;
    case CASE_DECLARATION: /* 4CF2 */
        allowed = order_declaration(o, old, klass, &s);
        break;
    case CASE_ENDROUTINE: /* 4DD4 */
        allowed = (old == FE_STATE_ROUTINE || old == FE_STATE_STATEMENTS);
        if (allowed && o->marker != 3)
        {
            out.inistack_check = (old == FE_STATE_ROUTINE); /* 04E0A */
            s = o->depth == 1 ? FE_STATE_DECLS : FE_STATE_ROUTINE;
        }
        break;
    case CASE_ENDRECORD: /* 4E53 */
        allowed = ((old == FE_STATE_DECLS || old == FE_STATE_ROUTINE) && o->record != 0);
        break;
    case CASE_EXECUTABLE: /* 4E84 */
        allowed = (old == FE_STATE_ROUTINE || old == FE_STATE_STATEMENTS);
        if (allowed)
        {
            out.inistack_check = (old == FE_STATE_ROUTINE && o->marker != 3); /* 04EB6 */
            s = FE_STATE_STATEMENTS;                                          /* 04EEF */
        }
        break;
    case CASE_ENDMODULE: /* 4EF9 */
        allowed = ((old == FE_STATE_HEAD || old == FE_STATE_DECLS) && o->level > 0);
        if (allowed)
        {
            s = o->level == 1 ? FE_STATE_NONE : FE_STATE_HEAD;
        }
        boundary = 1;
        break;
    case CASE_CLOSER: /* 4F42 */
        allowed = (old == FE_STATE_STATEMENTS);
        break;
    case CASE_INISTACK: /* 4F5B */
        allowed = (old == FE_STATE_ROUTINE && o->depth == 1);
        break;
    case CASE_ROUTINE: /* 4F7D: never refused */
        if (o->level > 0 && old == FE_STATE_HEAD)
        {
            s = FE_STATE_DECLS;
        }
        break;
    case CASE_OTHER: /* 4F97 */
        /* fall through */
    default:
        break;
    }

    out.allowed = allowed;
    if (!allowed)
    { /* 4F9B: the old state is put back */
        out.inistack_check = 0;
        return out;
    }
    o->state = s;
    /* 4FB6-5009: when the head-end work of the module is due */
    if (s >= FE_STATE_DECLS)
    {
        out.head_end = (old < FE_STATE_DECLS);
    }
    else
    {
        out.head_end = (boundary && old < FE_STATE_DECLS);
    }
    return out;
}
