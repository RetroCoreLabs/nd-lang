/*
 * symkey.c - the type of a declaration as a short key (planc_symkey.h). Read-only: it
 * reads the types the parser made and changes nothing in the result.
 *
 * The sizes come from the table in layout.inc (fe_layout, fe_layout_kind), which holds
 * the sizes measured on PLANC-500 G and PLANC-100 F; this file adds no size of its own.
 */
#include "fe_internal.h"
#include "planc_symkey.h"

#include <stdio.h>
#include <string.h>

typedef struct
{
    char *buf;
    size_t cap;
    size_t n;
    int full; /* 1: buf ran out of room */
} key_buf;

static void put(key_buf *k, const char *s)
{
    size_t len = strlen(s);
    if (k->full || k->n + len + 1 > k->cap)
    {
        k->full = 1;
        return;
    }
    memcpy(k->buf + k->n, s, len + 1);
    k->n += len;
}

/* Writes the key of one type; returns 0 when the type has no key (planc_symkey.h).
 * `element` 1: the type is the element of an array, so the "element" row of sizes. */
static int type_key(const target_layout *L, const fe_type *t, int element, int depth, key_buf *k)
{
    layout_kind lk;
    char num[16];
    int i;

    if (t == NULL || depth > 32)
    {
        return 0;
    }
    switch (t->kind)
    {
    case TY_VOID:
        put(k, "V");
        return 1;
    case TY_BOOLEAN:
        put(k, "B");
        return 1;
    case TY_BYTE:
        put(k, "Y");
        return 1;
    case TY_INTEGER:
    case TY_REAL:
        if (t->has_range || !fe_layout_kind(t, &lk))
        {
            return 0; /* INTEGER RANGE: not compared */
        }
        if (lk == LK_INTEGER1)
        {
            /* INTEGER1 is its own key on both machines: on the ND-100 it lies in a whole
             * word like INTEGER (layout.inc), but whether the two read the same value from
             * that word is not measured */
            put(k, "I1b");
            return 1;
        }
        snprintf(num, sizeof num, "%c%u", t->kind == TY_INTEGER ? 'I' : 'R',
                 (unsigned)(element ? L->element[lk] : L->simple[lk]));
        put(k, num);
        return 1;
    case TY_ARRAY:
        put(k, "A");
        return type_key(L, t->base, 1, depth + 1, k);
    case TY_ROUTINE:
        if (t->nparams < 0)
        {
            return 0; /* a standard routine that takes any number */
        }
        put(k, "P(");
        if (!type_key(L, t->in, 0, depth + 1, k))
        {
            return 0;
        }
        put(k, ",");
        if (!type_key(L, t->out, 0, depth + 1, k))
        {
            return 0;
        }
        put(k, "(");
        for (i = 0; i < t->nparams; i++)
        {
            if (i > 0)
            {
                put(k, ",");
            }
            if (t->params == NULL || !type_key(L, t->params[i], 0, depth + 1, k))
            {
                return 0;
            }
        }
        put(k, "))");
        return 1;
    default:
        return 0;
    }
}

int planc_symbol_type_key(const planc_result *res, size_t index, int machine, char *buf,
                          size_t cap)
{
    const fe_sym *y;
    key_buf k;

    if (res == NULL || buf == NULL || cap == 0 || index >= res->nsymrecs)
    {
        return 0;
    }
    buf[0] = '\0';
    y = res->symrecs[index].sym;
    if (y == NULL || (y->kind != SY_VAR && y->kind != SY_ROUTINE) || y->pending)
    {
        return 0;
    }
    k.buf = buf;
    k.cap = cap;
    k.n = 0;
    k.full = 0;
    if (!type_key(fe_layout(machine == 100 ? 100 : 500), y->type, 0, 0, &k) || k.full)
    {
        buf[0] = '\0';
        return 0;
    }
    return 1;
}
