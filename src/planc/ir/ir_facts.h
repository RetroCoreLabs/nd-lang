/*
 * ir_facts.h - what the ND-500 back end tells the C back end about its register memory.
 *
 * WHY IT EXISTS
 *   A host program must print what the real ND-500 program prints, also where that comes
 *   from the register memory of PLANC-500 G and not from the manual (owner, 2026-10-14,
 *   PLAN.md Q21). The rules of that memory live in ONE place, src/planc/be-nd500/regs.inc. For
 *   `planc --emit c` the ND-500 back end runs first over the same ir_unit (its text is
 *   thrown away) and notes here, keyed by the address of an IR node, each place where
 *   the code it writes gives another value than the plain meaning of the node. The C
 *   back end (src/planc/be-c/emit_c.c) reads the notes. The IR itself is not changed.
 *   docs/host/register-memory-on-host.md is the design.
 *
 * THE FACTS
 *   KEEP  node, reg, size  the value of `node` goes into register `reg` (4 to 7: W1 to W4)
 *                          and the register may later serve a read. The C program keeps
 *                          a copy of the register: rg[reg] = the value, cut to `size`
 *                          bytes when size is 1 or 2 (a constant loaded in the size of the
 *                          place it is stored into), whole when it is 4.
 *   FROM  node, reg        the read `node` (IRX_VAR, IRX_LOCAL) is served from register
 *                          `reg`, which may hold another value than the data-element: the
 *                          C program reads rg[reg].
 *   CONST node, size       the read `node` was written as W STZ / W SET1 from the entries
 *                          "last stored with 0 / 1" while the data-element holds something
 *                          else (an operation in place changed it, docs/be-nd500/byte-
 *                          differences.md 30): the C program takes the number (`size`
 *                          holds it, 0 or 1).
 *   WORD  node, reg, size  the value of `node` waits in the frame word B.reg (its true
 *                          offset; `size` bytes) while something else is worked out - a
 *                          call, whose handler may use the same word for its own part
 *                          result (docs/be-nd500/byte-differences.md 32, probe FL04): the C
 *                          program puts the value there and reads it back from there.
 *   RUN   string, reg      the string literal `string` (a const ir_string * of the unit) is
 *                          followed in the data, with no gap, by literal number `reg` of the
 *                          same unit: the real compiler puts the characters of all literals
 *                          of a statement in one run (CP 1.4). The real #GETNO reads one byte
 *                          past a format text, so the host lays its literals out the same
 *                          way (BUGS.md A9, probe FM01: 'A3' then '9abcdef' is A39).
 *   STOP  node, text       the ND-500 back end served a read from a register whose content
 *                          the C side was not told: the host compile stops by name with
 *                          `text` rather than print a value that may be wrong.
 *
 * A program with no FROM and no STOP needs nothing of this: the C back end then ignores
 * the KEEP facts and its text is what it was before (e2e_host is the proof).
 */
#ifndef IR_FACTS_H
#define IR_FACTS_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum
{
    IR_FACT_KEEP = 1,
    IR_FACT_FROM,
    IR_FACT_STOP,
    IR_FACT_CONST,
    IR_FACT_WORD,
    IR_FACT_RUN
};

typedef struct
{
    const void *node; /* a const ir_expr * */
    int kind;
    int reg;
    int size;         /* KEEP only */
    const char *text; /* STOP only: a string literal */
    size_t seq;       /* the order the facts were written in */
} ir_fact;

typedef struct
{
    ir_fact *v;
    size_t n;
    size_t cap;
    int sorted;
    int reads; /* how many FROM, CONST, WORD and STOP facts: 0 means none
                                   is needed */
} ir_facts;

static inline void ir_facts_add(ir_facts *f, const void *node, int kind, int reg, int size,
                                const char *text)
{
    if (f == NULL || node == NULL)
    {
        return;
    }
    if (f->n == f->cap)
    {
        size_t want = f->cap ? f->cap * 2 : 256;
        ir_fact *nv = (ir_fact *)realloc(f->v, want * sizeof *nv);
        if (nv == NULL)
        {
            return; /* the caller sees too few facts: see ir_facts_ok */
        }
        f->v = nv;
        f->cap = want;
    }
    f->v[f->n].node = node;
    f->v[f->n].kind = kind;
    f->v[f->n].reg = reg;
    f->v[f->n].size = size;
    f->v[f->n].text = text;
    f->v[f->n].seq = f->n;
    f->n++;
    f->sorted = 0;
    if (kind != IR_FACT_KEEP)
    {
        f->reads++;
    }
}

static inline int ir_fact_cmp(const void *a, const void *b)
{
    const ir_fact *x = (const ir_fact *)a;
    const ir_fact *y = (const ir_fact *)b;
    if (x->node != y->node)
    {
        return (uintptr_t)x->node < (uintptr_t)y->node ? -1 : 1;
    }
    if (x->kind != y->kind)
    {
        return x->kind < y->kind ? -1 : 1;
    }
    return x->seq < y->seq ? -1 : x->seq > y->seq;
}

/* The LAST fact of `kind` for `node`, or NULL. The ND-500 back end may write a node's
 * code more than once (a body written again); the last writing is the one in the text. */
static inline const ir_fact *ir_facts_find(ir_facts *f, const void *node, int kind)
{
    size_t lo = 0;
    size_t hi;
    const ir_fact *hit = NULL;
    if (f == NULL || f->n == 0)
    {
        return NULL;
    }
    if (!f->sorted)
    {
        qsort(f->v, f->n, sizeof *f->v, ir_fact_cmp);
        f->sorted = 1;
    }
    hi = f->n;
    while (lo < hi)
    { /* the first fact not below (node, kind) */
        size_t mid = lo + ((hi - lo) / 2);
        const ir_fact *m = &f->v[mid];
        if ((uintptr_t)m->node < (uintptr_t)node || (m->node == node && m->kind < kind))
        {
            lo = mid + 1;
        }
        else
        {
            hi = mid;
        }
    }
    for (; lo < f->n && f->v[lo].node == node && f->v[lo].kind == kind; lo++)
    {
        hit = &f->v[lo];
    }
    return hit;
}

static inline void ir_facts_free(ir_facts *f)
{
    if (f == NULL)
    {
        return;
    }
    free(f->v);
    memset(f, 0, sizeof *f);
}

#endif
