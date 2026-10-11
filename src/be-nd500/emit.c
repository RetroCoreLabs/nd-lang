/*
 * emit.c - ND-500 back end: the intermediate form (src/ir/ir.h) to assembly text for the
 * existing nd500-as assembler.
 *
 * Every instruction form used here was read from what the real PLANC-500 G compiler
 * emits and was assembled once with nd500-as to check that the text gives the same bytes:
 * docs/be-nd500/code-patterns.md ("CP <section>" below; section 10 holds the assembler
 * spellings). Nothing is taken from memory of the instruction set.
 *
 * WHAT IS THE SAME AS THE REAL COMPILER, AND WHAT IS NOT
 *   Same: where data lies, the frame, how a program starts and ends, how the runtime
 *         library is called and what is put where for it.
 *   Not the same: which register an expression is worked out in, and when a load is left
 *         out. The real compiler remembers what its registers hold across statements
 *         (CP 4.6) and its rule for picking a register is not worked out yet. This
 *         emitter always works in W1 and always loads. The programs are correct; their
 *         bytes are not yet the real compiler's bytes. PLAN.md carries that step.
 *
 * NAMES IN THE ASSEMBLY TEXT
 *   d_NAME    a data-element of the module
 *   s_n       the text of string literal n;  sd_n  its descriptor (address, 0, length-1)
 *   vd_n      a descriptor made for a BYTES data-element where one is passed
 *   p_NAME    the entry of a routine;  planc_start  the main program (global)
 *   Ln        a jump target
 *   ndlib_X   the runtime library routine "#X". nd500-as reads '#' as the start of a
 *             comment, so the name cannot be written as it is (CP 10); whatever turns the
 *             object file into NRF maps "ndlib_X" back to "#X".
 */
#include "emit.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char   *text;
    size_t  len, cap;
    const ir_unit *unit;
    int     temps, max_temps;       /* 4-byte temporaries in the frame of the routine */
    int     descriptors;            /* vd_n made so far */
    char   *late;                   /* data that is written after the code: descriptors */
    size_t  late_len, late_cap;
} emitter;

/* The frame of a routine starts with PREVB, RETA, FREES, ERRCODE and N: 20 bytes (RM
 * 12329-12338; CP 2.3). Parameters would follow; the main program has none, so its
 * temporaries start here. */
#define FRAME_HEAD 20

static void grow(char **buf, size_t *len, size_t *cap, const char *s, size_t n)
{
    if (*len + n + 1 > *cap) {
        *cap = (*len + n + 1) * 2;
        *buf = realloc(*buf, *cap);
        if (!*buf) {
            fputs("nd500 back end: out of memory\n", stderr);
            abort();
        }
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = 0;
}

static void out(emitter *em, const char *fmt, ...)
{
    char line[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    grow(&em->text, &em->len, &em->cap, line, (size_t)n);
}

static void late(emitter *em, const char *fmt, ...)
{
    char line[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    grow(&em->late, &em->late_len, &em->late_cap, line, (size_t)n);
}

/* ---- operands ----------------------------------------------------------------------- */

static int is_simple(const ir_expr *e)
{
    return e && (e->kind == IRX_CONST || e->kind == IRX_VAR);
}

/* The text of a constant or a data-element as an operand. */
static const char *operand(const ir_expr *e, char *buf, size_t cap)
{
    if (e->kind == IRX_CONST)
        snprintf(buf, cap, "$%ld", (long)e->value);
    else
        snprintf(buf, cap, "d_%s", e->var->name);
    return buf;
}

static int push_temp(emitter *em)
{
    int at = FRAME_HEAD + 4 * em->temps++;
    if (em->temps > em->max_temps)
        em->max_temps = em->temps;
    return at;
}

static void pop_temp(emitter *em) { em->temps--; }

/* ---- expressions: the value ends up in W1 ------------------------------------------- */

static void gen(emitter *em, const ir_expr *e)
{
    char buf[80];
    const char *op;

    switch (e->kind) {
    case IRX_CONST:
    case IRX_VAR:
        out(em, "        w1 := %s\n", operand(e, buf, sizeof buf));      /* CP 4.1 */
        return;
    case IRX_NEG:
        gen(em, e->a);
        out(em, "        w1 neg\n");                                     /* CP 4.3 */
        return;
    case IRX_STORE:
        gen(em, e->a);
        out(em, "        w1 =: d_%s\n", e->var->name);                   /* CP 4.1 */
        return;
    case IRX_CHANGE:
        /* W SWAP var,W1: var gets the value, W1 gets what var held (CP 4.2, GEN10) */
        gen(em, e->a);
        out(em, "        w swap d_%s,r1\n", e->var->name);
        return;
    case IRX_ADD: op = "+"; break;
    case IRX_SUB: op = "-"; break;
    case IRX_MUL: op = "*"; break;
    case IRX_DIV: op = "/"; break;
    default:
        return;
    }
    if (is_simple(e->b)) {
        gen(em, e->a);
        out(em, "        w1 %s %s\n", op, operand(e->b, buf, sizeof buf));
    } else {
        /* the right side first, into a frame slot, so that W1 is free for the left */
        int t;
        gen(em, e->b);
        t = push_temp(em);
        out(em, "        w1 =: b.%d\n", t);
        gen(em, e->a);
        out(em, "        w1 %s b.%d\n", op, t);
        pop_temp(em);
    }
}

/* Puts a value into a place given as operand text (a parameter slot of a call). */
static void gen_into(emitter *em, const ir_expr *e, const char *place)
{
    char buf[80];
    if (is_simple(e))
        out(em, "        w move %s,%s\n", operand(e, buf, sizeof buf), place);   /* CP 4.1 */
    else {
        gen(em, e);
        out(em, "        w1 =: %s\n", place);
    }
}

/* ---- statements --------------------------------------------------------------------- */

/* The jump that is taken when "a cmp b" does NOT hold, after W COMP2 a,b. Measured:
 * IF a < b skips with IF >=, IF a > b with IF <=, IF g = 1 with IF >< (CP 5, CP 6.1). */
static const char *unless(ir_cmp c)
{
    switch (c) {
    case IRC_EQ: return "><";
    case IRC_NE: return "=";
    case IRC_GT: return "<=";
    case IRC_LT: return ">=";
    case IRC_GE: return "<";
    default:     return ">";
    }
}

/* OUTPUT(device, format, value) - CP 8:
 *     R := B.10B              where the next frame will lie (FREES)
 *     device        -> R.24B  first parameter
 *     format        -> R.30B  an array descriptor, 12 bytes, copied with BY BMOVE
 *     value         -> R.44B  a word for an integer, a descriptor for text
 *     CALL #UTI4 or #UTBY, then IF K RET
 */
static void gen_output(emitter *em, const ir_stmt *s)
{
    out(em, "        r := b.8\n");
    gen_into(em, s->e, "r.20");
    out(em, "        by bmove sd_%d,r.24,$12\n", s->format);
    if (s->kind == IRS_OUTPUT_INT) {
        gen_into(em, s->e2, "r.36");
        out(em, "        call ndlib_UTI4,$0\n");
    } else {
        if (s->text >= 0)
            out(em, "        by bmove sd_%d,r.36,$12\n", s->text);
        else {
            int n = em->descriptors++;
            late(em, "vd_%d:   .long d_%s, %ld, %ld\n", n, s->var->name, (long)s->var->lower,
                 (long)s->var->lower + (long)s->var->count - 1);
            out(em, "        by bmove vd_%d,r.36,$12\n", n);
        }
        out(em, "        call ndlib_UTBY,$0\n");
    }
    out(em, "        if k ret\n");
}

static void gen_statement(emitter *em, const ir_stmt *s)
{
    char a[80], b[80];

    switch (s->kind) {
    case IRS_EVAL:
        if (s->e)
            gen(em, s->e);
        return;
    case IRS_OUTPUT_INT:
    case IRS_OUTPUT_TEXT:
        gen_output(em, s);
        return;
    case IRS_LABEL:
        out(em, "L%d:\n", s->label);
        return;
    case IRS_JUMP:
        out(em, "        go L%d\n", s->label);                           /* CP 6.2 */
        return;
    case IRS_JUMP_UNLESS: {
        int ta = -1, tb = -1;
        if (is_simple(s->e))
            operand(s->e, a, sizeof a);
        else {
            gen(em, s->e);
            ta = push_temp(em);
            out(em, "        w1 =: b.%d\n", ta);
            snprintf(a, sizeof a, "b.%d", ta);
        }
        if (is_simple(s->e2))
            operand(s->e2, b, sizeof b);
        else {
            gen(em, s->e2);
            tb = push_temp(em);
            out(em, "        w1 =: b.%d\n", tb);
            snprintf(b, sizeof b, "b.%d", tb);
        }
        out(em, "        w comp2 %s,%s\n", a, b);                        /* CP 5 */
        out(em, "        if %s go L%d\n", unless(s->cmp), s->label);
        if (tb >= 0)
            pop_temp(em);
        if (ta >= 0)
            pop_temp(em);
        return;
    }
    }
}

/* ---- data --------------------------------------------------------------------------- */

static void emit_bytes(emitter *em, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (i % 12 == 0)
            out(em, "%s        .byte ", i ? "\n" : "");
        else
            out(em, ", ");
        out(em, "%u", (unsigned)p[i]);
    }
    if (n)
        out(em, "\n");
}

static void emit_data(emitter *em)
{
    const ir_unit *u = em->unit;
    uint32_t pos = 0;
    size_t i;

    out(em, "        .data\n");
    for (i = 0; i < u->nvars; i++) {
        const ir_var *v = &u->vars[i];
        if (v->offset > pos)                           /* the gap alignment leaves: zeros */
            out(em, "        .space %lu\n", (unsigned long)(v->offset - pos));
        out(em, "d_%s:\n", v->name);
        if (v->init)
            emit_bytes(em, v->init, v->size);
        else
            out(em, "        .space %lu\n", (unsigned long)v->size);
        pos = v->offset + v->size;
    }
    /* String literals: the text, then on a multiple of four its descriptor (CP 1.4). */
    for (i = 0; i < u->nstrings; i++) {
        const ir_string *s = &u->strings[i];
        out(em, "s_%lu:\n", (unsigned long)i);
        emit_bytes(em, (const uint8_t *)s->text, s->len);
        out(em, "        .align 4\n");
        out(em, "sd_%lu:   .long s_%lu, 0, %ld\n", (unsigned long)i, (unsigned long)i,
            (long)s->len - 1);
    }
}

/* ---- the unit ----------------------------------------------------------------------- */

char *nd500_emit(const ir_unit *unit, size_t *len)
{
    emitter ems, *em = &ems;
    size_t r;

    memset(em, 0, sizeof *em);
    em->unit = unit;
    out(em, "# ND-500 code for PLANC module %s - made by the new PLANC compiler\n",
        unit->module);
    emit_data(em);
    out(em, "        .text\n");
    for (r = 0; r < unit->nroutines; r++) {
        const ir_routine *rt = &unit->routines[r];
        const ir_stmt *s;
        char *head = em->text, *body;
        size_t head_len = em->len, head_cap = em->cap, body_len;

        /* The body is made first, into a buffer of its own: the stack demand that the
         * entry instruction states is only known when the body is done. */
        em->text = NULL;
        em->len = em->cap = 0;
        em->temps = em->max_temps = 0;
        for (s = rt->body; s; s = s->next)
            gen_statement(em, s);
        body = em->text;
        body_len = em->len;
        em->text = head;
        em->len = head_len;
        em->cap = head_cap;

        out(em, "        .globl planc_start\n");
        out(em, "planc_start:\n");
        out(em, "p_%s:\n", rt->name);
        /* PROGRAM + INISTACK are one instruction, INIT: the stack array, the stack demand
         * of the main program as a word, the size of the array as a halfword (CP 2.1). */
        out(em, "        init d_%s,$%d:w,$%lu:%s\n", rt->stack->name,
            FRAME_HEAD + 4 * em->max_temps, (unsigned long)rt->stack->size,
            rt->stack->size <= 32767 ? "h" : "w");
        if (body_len)
            grow(&em->text, &em->len, &em->cap, body, body_len);
        free(body);
        /* the end of the main program (CP 2.1) */
        out(em, "        call 0xf8000000,$0\n");
    }
    if (em->late_len) {
        out(em, "        .data\n        .align 4\n");
        grow(&em->text, &em->len, &em->cap, em->late, em->late_len);
    }
    free(em->late);
    if (len)
        *len = em->len;
    return em->text;
}
