/*
 * lower.c - turns the checked syntax tree into the intermediate form of src/ir/ir.h.
 *
 * Only the compiler driver calls this; the linter and the language server stop before it.
 *
 * A construct the intermediate form does not cover yet is REFUSED with a diagnostic that
 * names it. Nothing is ever dropped silently: a program either lowers completely or
 * planc_lower returns NULL.
 *
 * "CP n.n" is a section of docs/be-nd500/code-patterns.md (what the real PLANC-500 G
 * compiler was measured to do), "BE nn" a probe in tests/oracle/be whose findings are in
 * docs/measurements/backend-2026-10-11.md, "RM nnnn" a line of the PLANC Reference Manual.
 *
 * THE FRAME OF A ROUTINE is laid out here, because callers and the routine itself must
 * agree on it and the real library and the real compiler's code use the same layout
 * (CP 2.3):
 *     0 .. 19     PREVB, RETA, FREES, ERRCODE, N
 *     20 ..       the parameters in the order written, each aligned as its type; an array
 *                 or BYTES parameter is a 12-byte descriptor (CP 3.4)
 *     then        ONE slot for the in-value and/or the out-value
 *     then        the locals in the order declared, each aligned as its type
 *     then        for every routine declared inside this one: a slot for its return
 *                 address, its parameters, its value slot and its locals (CP 2.4)
 * The back end puts its temporaries after all of that.
 */
#include "fe_internal.h"
#include "planc_lower.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARAMS 64
#define MAX_DIMS   2
#define FRAME_HEAD 20           /* PREVB, RETA, FREES, ERRCODE, N (RM 12329-12338) */
#define ERRCODE_SLOT 12         /* B.14B: where a handler keeps the error value (CP 6.7) */

/* What a name inside a routine stands for. */
typedef enum {
    F_SLOT,                     /* storage in the frame: a local, a value parameter */
    F_DESC                      /* a 12-byte array descriptor in the frame: an array parameter */
} fkind;

/* The bounds of an array data-element, one pair per dimension. */
typedef struct {
    int     ndims;
    int32_t lo[MAX_DIMS], hi[MAX_DIMS];
} bounds;

typedef struct {
    const fe_sym *sym;
    fkind         kind;
    uint32_t      offset;       /* from the frame base */
    bounds        dims;         /* F_SLOT arrays */
} fsym;

/* Where the parameters of a routine lie - the same for the routine and for its callers. */
typedef struct {
    int      nparams;
    uint32_t offset[MAX_PARAMS];
    uint8_t  size[MAX_PARAMS];          /* 1, 2, 4; 12 for a descriptor */
    uint8_t  is_desc[MAX_PARAMS];
    int32_t  value_slot;                /* in-value / out-value slot, or -1 */
    uint8_t  in_size, out_size;         /* 0: none */
    uint32_t end;                       /* first byte after parameters and value slot */
    int      ok;                        /* 0: a type in the heading is not compiled yet */
} signature;

typedef struct {
    const fe_sym  *sym;
    const fe_node *node;                /* the N_ROUTINE that has the body */
    ir_routine    *ir;
    signature      sig;
} rinfo;

typedef struct {
    const fe_sym *sym;
    int           label;
    int           depth;                /* how many local subroutines it is inside */
} label_entry;

/* One routine being lowered. A routine declared inside another one has a context of its
 * own, linked to the one around it. */
typedef struct rctx {
    struct rctx   *up;
    const fe_node *node;
    rinfo         *info;
    fsym          *syms;
    size_t         nsyms, capsyms;
} rctx;

typedef struct {
    planc_result *res;
    ir_unit      *unit;
    fe_sym      **syms;         /* syms[i] is the data-element unit->vars[i] was made from */
    bounds       *gdims;        /* gdims[i]: the bounds of unit->vars[i] */
    rinfo        *rinfos;
    size_t        nrinfos;
    ir_routine   *routine;      /* the routine whose statement list is being built: for a
                                   routine inside a routine, the outermost one */
    ir_stmt     **tail;         /* where the next statement of the routine is linked in */
    rctx         *cx;
    int           failed;
    int           loop_exit;    /* label a WHILE leaves to; -1 outside a loop */
    int           sub_depth;    /* > 0: inside a local subroutine */
    int           in_nested;    /* > 0: inside a routine that is declared in a routine */
    int           in_handler;   /* > 0: inside ON ... ENDON */
    uint32_t      leave_slot;   /* inside a routine that is declared in a routine: the slot
                                   of its return address; 0 elsewhere */
    int           on_error;     /* 1 + label of the ON ROUTINEERROR handler in force, or 0 */
    int           on_assert;    /* 1 + label of the ON ASSERTFALSE handler in force, or 0 */
    label_entry  *labels;
    size_t        nlabels, caplabels;
    const char  **exports;      /* the names in the EXPORT statements of the module */
    size_t        nexports;
} lowerer;

/* ---- helpers ------------------------------------------------------------------------ */

static void refuse(lowerer *lw, const fe_node *n, const char *what)
{
    char msg[200];
    snprintf(msg, sizeof msg, "not compiled yet: %s", what);
    fe_diag(lw->res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, &lw->res->tokens[n->tok],
            msg);
    lw->failed = 1;
}

static ir_expr *new_expr(lowerer *lw, ir_expr_kind kind, int size)
{
    ir_expr *e = fe_alloc(lw->res, sizeof *e);
    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->size = (uint8_t)size;
    return e;
}

static ir_expr *new_const(lowerer *lw, int32_t v)
{
    ir_expr *e = new_expr(lw, IRX_CONST, 4);
    e->value = v;
    e->nonneg = v >= 0;
    return e;
}

static ir_expr *new_local(lowerer *lw, uint32_t offset, int size)
{
    ir_expr *e = new_expr(lw, IRX_LOCAL, size);
    e->value = (int32_t)offset;
    return e;
}

static ir_stmt *emit(lowerer *lw, ir_stmt_kind kind, const fe_node *at)
{
    ir_stmt *s = fe_alloc(lw->res, sizeof *s);
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->line = at ? lw->res->tokens[at->tok].global_line : 0;
    *lw->tail = s;
    lw->tail = &s->next;
    return s;
}

static int new_label(lowerer *lw) { return lw->routine->nlabels++; }

static void emit_label(lowerer *lw, int label, const fe_node *at)
{
    emit(lw, IRS_LABEL, at)->label = label;
}

static void emit_jump(lowerer *lw, int label, const fe_node *at)
{
    emit(lw, IRS_JUMP, at)->label = label;
}

static ir_var *var_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->unit->nvars; i++)
        if (lw->syms[i] == y)
            return &lw->unit->vars[i];
    return NULL;
}

static int add_string(lowerer *lw, const planc_token *t)
{
    ir_unit *u = lw->unit;
    ir_string *s = fe_alloc(lw->res, (u->nstrings + 1) * sizeof *s);
    if (u->nstrings)
        memcpy(s, u->strings, u->nstrings * sizeof *s);
    s[u->nstrings].text = t->text;
    s[u->nstrings].len = t->text_len;
    u->strings = s;
    return (int)u->nstrings++;
}

/* ---- types -------------------------------------------------------------------------- */

/* What the back ends need to know about a type whose values fit in a register. */
typedef struct {
    uint8_t size;               /* bytes: 1, 2, 4 */
    uint8_t nonneg;             /* narrow and never negative: widened with zeros */
    uint8_t is_bool;
    uint8_t is_enum;
} scalar;

/* The integer types, BYTE, BOOLEAN and enumerations. Sizes as measured (CP 1.1; the same
 * table as src/fe/layout.inc, which lays out the module-level data):
 *   INTEGER, INTEGER4, BOOLEAN, enumeration   4 bytes
 *   INTEGER2                                  2
 *   INTEGER1, BYTE                            1
 *   INTEGER RANGE (lo:hi)                     the smallest of 1, 2, 4 that holds the range
 * A range that starts at 0 or above is read with a plain narrow load and used as it is, one
 * with a negative bound is widened by sign (CP 4.4, probe GEN31). */
static int scalar_of(const fe_type *t, scalar *s)
{
    memset(s, 0, sizeof *s);
    if (!t)
        return 0;
    switch (t->kind) {
    case TY_INTEGER:
        if (t->has_range) {
            if (!t->range_known)
                return 0;
            if ((t->lo >= 0 && t->hi <= 255) || (t->lo >= -128 && t->hi <= 127))
                s->size = 1;
            else if ((t->lo >= 0 && t->hi <= 65535) || (t->lo >= -32768 && t->hi <= 32767))
                s->size = 2;
            else
                s->size = 4;
            s->nonneg = t->lo >= 0 && s->size < 4;
        } else
            s->size = t->bits == 8 ? 1 : t->bits == 16 ? 2 : 4;
        return 1;
    case TY_BYTE:
        s->size = 1;
        s->nonneg = 1;
        return 1;
    case TY_BOOLEAN:
        s->size = 4;
        s->is_bool = 1;
        return 1;
    case TY_ENUM:
        s->size = 4;
        s->is_enum = 1;
        return 1;
    case TY_POINTER:
        /* a pointer to anything but an array is one word, the address; NIL is 0
         * (CP 1.1, 1.2). A pointer to an array is a 12-byte descriptor: not here. */
        if (!t->base || t->base->kind == TY_ARRAY)
            return 0;
        s->size = 4;
        return 1;
    default:
        return 0;
    }
}

/* Size and alignment of ONE element of a type as it lies in a frame: a scalar, or for an
 * array type its element; a record is its components (laid out by the front end) and is
 * not aligned (CP 1.2). Returns 0 for a type that is not compiled yet. */
static int storage_of(const fe_type *t, uint32_t *size, uint32_t *align)
{
    scalar s;
    if (!t)
        return 0;
    if (scalar_of(t, &s)) {
        *size = *align = s.size;
        return 1;
    }
    if (t->kind == TY_ARRAY)
        return storage_of(t->base, size, align);
    if (t->kind == TY_RECORD && t->rec_size) {
        *size = t->rec_size;
        *align = 1;
        return 1;
    }
    return 0;
}

static uint32_t align_up(uint32_t at, uint32_t align)
{
    return (at + align - 1u) / align * align;
}

static int array_dims(const fe_type *t)
{
    int n = 0;
    for (; t && t->kind == TY_ARRAY; t = t->base)
        n++;
    return n;
}

static const fe_type *array_element(const fe_type *t)
{
    while (t && t->kind == TY_ARRAY)
        t = t->base;
    return t;
}

/* ---- constants ---------------------------------------------------------------------- */

/* The position of an enumeration literal in its type, counted from 0 (CP 1.1). */
static int enum_value(const fe_sym *lit, int32_t *v)
{
    const fe_sym *f;
    int32_t i = 0;
    if (!lit->type || lit->type->kind != TY_ENUM)
        return 0;
    for (f = lit->type->fields; f; f = f->next, i++)
        if (strcmp(f->key, lit->key) == 0) {
            *v = i;
            return 1;
        }
    return 0;
}

/* The value of an expression that is known at compile time: bounds, INCASE values. */
static int const_int(const fe_node *n, int32_t *v)
{
    int32_t a, b;
    if (!n)
        return 0;
    switch (n->kind) {
    case N_INT: case N_CHAR:
        *v = (int32_t)n->ivalue;
        return 1;
    case N_NAME:
        if (n->sym && n->sym->kind == SY_CONST && n->sym->has_value && !n->sym->is_bool) {
            *v = n->sym->value;
            return 1;
        }
        if (n->sym && n->sym->kind == SY_ENUMLIT)
            return enum_value(n->sym, v);
        return 0;
    case N_UNARY:
        if (n->op != PLANC_OP_MINUS || n->nkids != 1 || !const_int(n->kids[0], &a))
            return 0;
        *v = (int32_t)(0u - (uint32_t)a);
        return 1;
    case N_BINARY:
        if (n->nkids != 2 || !const_int(n->kids[0], &a) || !const_int(n->kids[1], &b))
            return 0;
        switch (n->op) {
        case PLANC_OP_PLUS:  *v = (int32_t)((uint32_t)a + (uint32_t)b); return 1;
        case PLANC_OP_MINUS: *v = (int32_t)((uint32_t)a - (uint32_t)b); return 1;
        case PLANC_OP_STAR:  *v = (int32_t)((uint32_t)a * (uint32_t)b); return 1;
        default: return 0;
        }
    default:
        return 0;
    }
}

/* Reads the bounds of a declaration: its first kids are "lo : hi", one per dimension. */
static int decl_bounds(const fe_node *d, bounds *b)
{
    uint32_t k;
    b->ndims = 0;
    for (k = 0; k < d->nkids; k++) {
        const fe_node *r = d->kids[k];
        if (!r || r->kind != N_RANGE)
            break;
        if (b->ndims == MAX_DIMS || r->nkids != 2 ||
            !const_int(r->kids[0], &b->lo[b->ndims]) || !const_int(r->kids[1], &b->hi[b->ndims]))
            return 0;
        b->ndims++;
    }
    return 1;
}

/* ---- names -------------------------------------------------------------------------- */

static fsym *add_fsym(lowerer *lw, const fe_sym *y, fkind kind, uint32_t offset)
{
    rctx *cx = lw->cx;
    fsym *f;
    if (cx->nsyms == cx->capsyms) {
        size_t cap = cx->capsyms ? cx->capsyms * 2 : 16;
        fsym *bigger = fe_alloc(lw->res, cap * sizeof *bigger);
        if (cx->nsyms)
            memcpy(bigger, cx->syms, cx->nsyms * sizeof *bigger);
        cx->syms = bigger;
        cx->capsyms = cap;
    }
    f = &cx->syms[cx->nsyms++];
    memset(f, 0, sizeof *f);
    f->sym = y;
    f->kind = kind;
    f->offset = offset;
    return f;
}

/* Is this symbol a formal parameter of the routine of this context? Gives its number, or
 * -1. The parser keeps the formal parameters in the routine's node. */
static int formal_index(const rctx *cx, const fe_sym *y)
{
    uint32_t i;
    for (i = 0; i < cx->node->nformals; i++)
        if (cx->node->formals[i] == y)
            return (int)i;
    return -1;
}

/* Finds what a name used in the routine being lowered stands for in a frame: a local or
 * a parameter of this routine or of a routine around it. */
static fsym *find_fsym(lowerer *lw, const fe_sym *y)
{
    rctx *cx;
    size_t i;
    for (cx = lw->cx; cx; cx = cx->up)
        for (i = 0; i < cx->nsyms; i++)
            if (cx->syms[i].sym == y)
                return &cx->syms[i];
    if (y->kind != SY_VAR || y->placed)
        return NULL;
    for (cx = lw->cx; cx; cx = cx->up) {
        int k = formal_index(cx, y);
        if (k >= 0 && k < cx->info->sig.nparams) {
            rctx *saved = lw->cx;
            fsym *f;
            lw->cx = cx;
            f = add_fsym(lw, y, cx->info->sig.is_desc[k] ? F_DESC : F_SLOT,
                         cx->info->sig.offset[k]);
            lw->cx = saved;
            return f;
        }
    }
    return NULL;
}

static rinfo *rinfo_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->nrinfos; i++)
        if (lw->rinfos[i].sym == y)
            return &lw->rinfos[i];
    return NULL;
}

/* ---- the layout of a routine heading ------------------------------------------------- */

/* Lays out parameters and value slot from `at` on (CP 2.3). Measured in probe BE03: the
 * value slot has the size of the in-value type, or of the out-value type if there is no
 * in-value; INTEGER2 and INTEGER1 values travel in the low part of the same register. */
static void lay_out_signature(const fe_type *rt, uint32_t at, signature *sig)
{
    int i;
    scalar s;

    memset(sig, 0, sizeof *sig);
    sig->ok = 1;
    sig->value_slot = -1;
    sig->nparams = rt->nparams;
    if (rt->nparams < 0 || rt->nparams > MAX_PARAMS || (rt->mods & ~MOD_MAIN) != 0) {
        sig->ok = 0;                    /* INLINE, STANDARD, REFERENCE, SPECIAL: CP 3.5 */
        sig->nparams = 0;
        return;
    }
    for (i = 0; i < rt->nparams; i++) {
        const fe_type *pt = rt->params[i];
        if (pt && pt->kind == TY_ARRAY && array_dims(pt) == 1 && scalar_of(pt->base, &s)) {
            at = align_up(at, 4);       /* a descriptor: three words (CP 1.5, 3.4) */
            sig->offset[i] = at;
            sig->size[i] = 12;
            sig->is_desc[i] = 1;
            at += 12;
        } else if (scalar_of(pt, &s)) {
            at = align_up(at, s.size);
            sig->offset[i] = at;
            sig->size[i] = s.size;
            at += s.size;
        } else
            sig->ok = 0;
    }
    if (rt->in && rt->in->kind != TY_VOID) {
        if (scalar_of(rt->in, &s))
            sig->in_size = s.size;
        else
            sig->ok = 0;
    }
    if (rt->out && rt->out->kind != TY_VOID) {
        if (scalar_of(rt->out, &s))
            sig->out_size = s.size;
        else
            sig->ok = 0;
    }
    if (sig->in_size || sig->out_size) {
        uint32_t size = sig->in_size ? sig->in_size : sig->out_size;
        if (sig->in_size && sig->out_size && sig->out_size > size)
            size = sig->out_size;       /* room for the wider of the two; see the note in
                                           docs/measurements/backend-2026-10-11.md */
        at = align_up(at, size);
        sig->value_slot = (int32_t)at;
        at += size;
    }
    sig->end = at;
}

/* ---- expressions -------------------------------------------------------------------- */

static ir_expr *lower_expr(lowerer *lw, const fe_node *n);
static ir_expr *lower_place(lowerer *lw, const fe_node *n);

/* Brings a value to the size its user needs (CP 4.4): a narrower value is widened, a
 * constant simply takes the size, a wider value is left alone - its user takes the low
 * part. */
static ir_expr *fit(lowerer *lw, ir_expr *e, int size)
{
    ir_expr *w;
    if (!e)
        return NULL;
    if (e->kind == IRX_CONST) {
        e->size = (uint8_t)size;
        return e;
    }
    if (e->size >= size)
        return e;
    w = new_expr(lw, IRX_WIDEN, size);
    w->a = e;
    w->nonneg = e->nonneg && size < 4;
    w->is_bool = e->is_bool;
    return w;
}

/* The smallest integer size a constant can have beside another operand. Measured in
 * probe BE05: "b1 + 200" with an INTEGER1 is a byte add of the byte 310B (and gives 44
 * for b1 = 100), "b1 + 1000" widens b1 to a halfword first; probe BE06: "v1 > 40000" with
 * a two-byte range is H COMP2 v1,116100B. So a constant counts as fitting a size when it
 * can be written in it with or without sign. */
static int const_size(int32_t v)
{
    if (v >= -128 && v <= 255)
        return 1;
    if (v >= -32768 && v <= 65535)
        return 2;
    return 4;
}

/* Gives the two operands of an operator one size: the size of the wider one (CP 4.4). A
 * constant takes the size of the other operand if it fits there. Returns that size. */
static int unify(lowerer *lw, ir_expr **a, ir_expr **b)
{
    int sa, sb, size;
    if (!*a || !*b)
        return 4;
    sa = (*a)->kind == IRX_CONST ? 0 : (*a)->size;
    sb = (*b)->kind == IRX_CONST ? 0 : (*b)->size;
    if (!sa && !sb)
        size = 4;
    else {
        if (!sa)
            sa = const_size((*a)->value);
        if (!sb)
            sb = const_size((*b)->value);
        size = sa > sb ? sa : sb;
    }
    *a = fit(lw, *a, size);
    *b = fit(lw, *b, size);
    return size;
}

static ir_expr *binary(lowerer *lw, const fe_node *at, ir_expr_kind kind, ir_expr *a,
                       ir_expr *b)
{
    ir_expr *e;
    int size;
    if (kind == IRX_POW) {
        /* ** is always worked out in a word: both operands are widened first (probe
         * BE05: "h1 ** 2" is H WCONV h1,W2 and W3 IXI W2,2B, and gives 998001) */
        a = fit(lw, a, 4);
        b = fit(lw, b, 4);
    }
    size = unify(lw, &a, &b);
    e = new_expr(lw, kind, size);
    e->a = a;
    e->b = b;
    if (a && b) {
        /* two values that are never negative give one that is used as it is (probe GEN31
         * line 18: "u1 + 1 =: w" is BY1 := u1, BY1 + 1, W1 =: w) */
        e->nonneg = a->nonneg && b->nonneg && size < 4 &&
                    (kind == IRX_ADD || kind == IRX_MUL || kind == IRX_DIV || kind == IRX_AND ||
                     kind == IRX_OR || kind == IRX_XOR || kind == IRX_MOD);
        e->is_bool = a->is_bool && b->is_bool &&
                     (kind == IRX_AND || kind == IRX_OR || kind == IRX_XOR);
        if ((kind == IRX_DIV || kind == IRX_MOD) && size < 4 && (a->nonneg || b->nonneg)) {
            /* narrow values that are never negative are divided without sign: probe
             * BE15 has "u1 / 2" as BY2 := u1, BY3 := 2B, W3 UDIV W2,W3,W2 (100 for
             * u1 = 200, where a byte divide would give -28). One operand with sign
             * beside one without is not measured. */
            if (a->nonneg && b->nonneg)
                e->no_sign = 1;
            else if ((a->nonneg && a->kind != IRX_CONST) || (b->nonneg && b->kind != IRX_CONST)) {
                refuse(lw, at, "/ or MOD between a value that is never negative and one "
                               "that can be");
                return NULL;
            }
        }
    }
    return e;
}

static int is_enum_node(const fe_node *n)
{
    if (!n)
        return 0;
    if (n->kind == N_NAME && n->sym && n->sym->kind == SY_ENUMLIT)
        return 1;
    return n->type && n->type->kind == TY_ENUM;
}

static ir_expr *relation(lowerer *lw, const fe_node *n)
{
    ir_expr *e = new_expr(lw, IRX_REL, 4), *a, *b;
    switch (n->op) {
    case PLANC_OP_EQ: e->cmp = IRC_EQ; break;
    case PLANC_OP_NE: e->cmp = IRC_NE; break;
    case PLANC_OP_GT: e->cmp = IRC_GT; break;
    case PLANC_OP_LT: e->cmp = IRC_LT; break;
    case PLANC_OP_GE: e->cmp = IRC_GE; break;
    default:          e->cmp = IRC_LE; break;
    }
    a = lower_expr(lw, n->kids[0]);
    b = lower_expr(lw, n->kids[1]);
    unify(lw, &a, &b);
    e->a = a;
    e->b = b;
    e->is_bool = 1;
    /* enumerations are compared without sign (CP 7.5), and so are narrow values that are
     * never negative - INTEGER RANGE from 0 up and BYTE (probe BE06: "u1 > u2" is
     * BY COMP2 u1,u2 and IF <<= GO). One such operand is enough: probe BE15 has
     * "u1 > b1" with an INTEGER1 b1 and "s1 < u1" with a range from -100, both compared
     * in a byte without sign. */
    e->no_sign = is_enum_node(n->kids[0]) || is_enum_node(n->kids[1]) ||
                 (a && b && a->size < 4 &&
                  ((a->nonneg && a->kind != IRX_CONST) || (b->nonneg && b->kind != IRX_CONST)));
    return e;
}

/* A name as a place or as a constant. Returns NULL without a message if it is neither. */
static ir_expr *name_place(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n->sym;
    scalar s;
    fsym *f;
    ir_expr *e;

    if (!y || y->kind != SY_VAR || !scalar_of(y->type, &s))
        return NULL;
    f = find_fsym(lw, y);
    if (f) {
        if (f->kind != F_SLOT || f->dims.ndims)
            return NULL;
        e = new_local(lw, f->offset, s.size);
    } else if (y->count == 1 && var_of(lw, y)) {
        e = new_expr(lw, IRX_VAR, s.size);
        e->var = var_of(lw, y);
    } else
        return NULL;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/* An element of an array: name ( index { , index } ). Arrays of the scalar types with one
 * or two dimensions; module-level, local, or an array parameter (one dimension). */
static ir_expr *index_place(lowerer *lw, const fe_node *n)
{
    const fe_node *arr = n->nkids ? n->kids[0] : NULL;
    const fe_sym *y = arr && arr->kind == N_NAME ? arr->sym : NULL;
    const fe_type *et;
    scalar s;
    fsym *f;
    bounds *dims = NULL;
    ir_expr *e, *base, *index = NULL;
    int32_t origin = 0;
    int nidx = (int)n->nkids - 1, k;

    if (!y || y->kind != SY_VAR || !y->type || y->type->kind != TY_ARRAY) {
        refuse(lw, n, "an index on this kind of data-element");
        return NULL;
    }
    et = array_element(y->type);
    if (!scalar_of(et, &s) || array_dims(y->type) != nidx || nidx > MAX_DIMS) {
        refuse(lw, n, "this kind of array or this number of indexes");
        return NULL;
    }
    for (k = 1; k <= nidx; k++)
        if (!n->kids[k] || n->kids[k]->kind == N_RANGE) {
            refuse(lw, n, "a part of an array (lo:hi)");
            return NULL;
        }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC) {
        /* an array parameter: the first word of its descriptor is the address the array
         * would have for index 0, so the index is used as it is (CP 3.4) */
        base = new_expr(lw, IRX_DESC, 4);
        base->value = (int32_t)f->offset;
        index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    } else {
        if (f)
            dims = &f->dims;
        else if (var_of(lw, y))
            dims = &lw->gdims[var_of(lw, y) - lw->unit->vars];
        if (!dims || dims->ndims != nidx) {
            refuse(lw, n, "an array whose bounds are not known here");
            return NULL;
        }
        /* index = first * (length of the second dimension) + second, and the address in
         * the operand is the one for index (0,0) (CP 7.1) */
        for (k = 0; k < nidx; k++) {
            ir_expr *ix = fit(lw, lower_expr(lw, n->kids[k + 1]), 4);
            int32_t len = dims->hi[k] - dims->lo[k] + 1;
            if (k == 0) {
                index = ix;
                origin = dims->lo[0];
            } else {
                index = binary(lw, n, IRX_MUL, index, new_const(lw, len));
                index = binary(lw, n, IRX_ADD, index, ix);
                origin = origin * len + dims->lo[k];
            }
        }
        if (f)
            base = new_local(lw, f->offset, s.size);
        else {
            base = new_expr(lw, IRX_VAR, s.size);
            base->var = var_of(lw, y);
        }
        base->value -= origin * (int32_t)s.size;
    }
    e = new_expr(lw, IRX_ELEM, s.size);
    e->a = base;
    e->b = index;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/* Where a record lies that is named by "name" or by "record . component" (a record inside
 * a record): in the module's data (*var) or in a frame, `*off` bytes in. Returns 0 if it
 * is something else. */
static int record_base(lowerer *lw, const fe_node *n, ir_var **var, uint32_t *off)
{
    fsym *f;
    if (!n)
        return 0;
    if (n->kind == N_FIELD) {
        const fe_sym *fld = n->sym;
        if (!fld || !fld->placed || fld->count != 1 || !fld->type ||
            fld->type->kind != TY_RECORD || !n->nkids ||
            !record_base(lw, n->kids[0], var, off))
            return 0;
        *off += fld->offset;
        return 1;
    }
    if (n->kind != N_NAME || !n->sym || n->sym->kind != SY_VAR || !n->sym->type ||
        n->sym->type->kind != TY_RECORD)
        return 0;
    f = find_fsym(lw, n->sym);
    if (f && f->kind == F_SLOT && !f->dims.ndims) {
        *var = NULL;
        *off = f->offset;
        return 1;
    }
    if (!f && n->sym->placed && n->sym->count == 1 && var_of(lw, n->sym)) {
        *var = var_of(lw, n->sym);
        *off = 0;
        return 1;
    }
    return 0;
}

/* A component of a record data-element: record . name. The record lies in the module's
 * data or in a frame, so the component is plain storage at a known place; the offsets of
 * the components, PACKED or not, are the front end's (CP 1.2). */
static ir_expr *field_place(lowerer *lw, const fe_node *n)
{
    const fe_sym *fld = n->sym;
    scalar s;
    ir_expr *e;
    ir_var *var = NULL;
    uint32_t off = 0;

    if (!n->nkids || !fld || !fld->placed || fld->count != 1 || !scalar_of(fld->type, &s)) {
        refuse(lw, n, "this kind of record component");
        return NULL;
    }
    {
        /* through a pointer: pointer . name, or IND(pointer) . name - the component
         * lies `offset` bytes after the address the pointer holds (CP 7.2, 7.4) */
        const fe_node *base = n->kids[0], *ptr = NULL;
        if (base->kind == N_CALL && base->sym && base->sym->std &&
            strcmp(base->sym->key, "IND") == 0 && base->nkids == 1)
            ptr = base->kids[0];
        else if (base->type && base->type->kind == TY_POINTER)
            ptr = base;
        if (ptr) {
            ir_expr *p = lower_expr(lw, ptr);
            if (!p)
                return NULL;
            e = new_expr(lw, IRX_AT, s.size);
            e->a = fit(lw, p, 4);
            e->value = (int32_t)fld->offset;
            e->nonneg = s.nonneg;
            e->is_bool = s.is_bool;
            return e;
        }
    }
    if (!record_base(lw, n->kids[0], &var, &off)) {
        refuse(lw, n, "a component of something that is not a record data-element");
        return NULL;
    }
    if (var) {
        e = new_expr(lw, IRX_VAR, s.size);
        e->var = var;
        e->value = (int32_t)(off + fld->offset);
    } else
        e = new_local(lw, off + fld->offset, s.size);
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/* A place: a name, an array element, a record component or the in-value. */
static ir_expr *lower_place(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    if (!n)
        return NULL;
    switch (n->kind) {
    case N_NAME:
        e = name_place(lw, n);
        if (!e)
            refuse(lw, n, "a store into this kind of data-element");
        return e;
    case N_INDEX:
        return index_place(lw, n);
    case N_FIELD:
        return field_place(lw, n);
    case N_CALL:
        if (n->sym && n->sym->std && strcmp(n->sym->key, "IND") == 0) {
            /* IND(pointer): the storage whose address the pointer holds (CP 7.2) */
            scalar s;
            ir_expr *p;
            if (n->nkids != 1 || !scalar_of(n->type, &s)) {
                refuse(lw, n, "IND of this kind of pointer");
                return NULL;
            }
            p = lower_expr(lw, n->kids[0]);
            if (!p)
                return NULL;
            e = new_expr(lw, IRX_AT, s.size);
            e->a = fit(lw, p, 4);
            e->nonneg = s.nonneg;
            e->is_bool = s.is_bool;
            return e;
        }
        refuse(lw, n, "a store into this kind of data-element");
        return NULL;
    case N_INVALUE:
        if (lw->cx && lw->cx->info->sig.in_size) {
            scalar s;
            scalar_of(lw->cx->info->node->sym->type->in, &s);
            e = new_local(lw, (uint32_t)lw->cx->info->sig.value_slot, s.size);
            e->nonneg = s.nonneg;
            e->is_bool = s.is_bool;
            return e;
        }
        refuse(lw, n, "@ where the routine has no in-value");
        return NULL;
    default:
        refuse(lw, n, "a store into this kind of data-element");
        return NULL;
    }
}

/* An array or BYTES as an argument or as the text of OUTPUT: a string literal, an array
 * data-element, or an array parameter passed on (CP 3.4). */
static ir_expr *array_argument(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    const fe_sym *y;
    fsym *f;
    scalar s;

    if (n && n->kind == N_STRING) {
        e = new_expr(lw, IRX_ADDR_STR, 4);
        e->value = add_string(lw, &lw->res->tokens[n->tok]);
        return e;
    }
    y = n && n->kind == N_NAME ? n->sym : NULL;
    if (!y || y->kind != SY_VAR || !y->type || y->type->kind != TY_ARRAY ||
        array_dims(y->type) != 1 || !scalar_of(y->type->base, &s)) {
        if (n)
            refuse(lw, n, "this kind of array as a parameter");
        return NULL;
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC) {
        e = new_expr(lw, IRX_DESC, 4);
        e->value = (int32_t)f->offset;
        return e;
    }
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    if (f && f->dims.ndims == 1) {
        e->a = new_local(lw, f->offset, s.size);
        e->lo = f->dims.lo[0];
        e->hi = f->dims.hi[0];
    } else if (!f && var_of(lw, y)) {
        ir_var *v = var_of(lw, y);
        e->a = new_expr(lw, IRX_VAR, s.size);
        e->a->var = v;
        e->lo = v->lower;
        e->hi = v->lower + (int32_t)v->count - 1;
    } else {
        refuse(lw, n, "this kind of array as a parameter");
        return NULL;
    }
    /* the first word of a descriptor is the address for index 0 (CP 1.5) */
    e->a->value -= e->lo * (int32_t)s.size;
    return e;
}

static int is_array_node(const fe_node *n)
{
    return n && (n->kind == N_STRING ||
                 (n->kind == N_NAME && n->sym && n->sym->kind == SY_VAR && n->sym->type &&
                  n->sym->type->kind == TY_ARRAY));
}

/* MININDEX(array, dimension) and MAXINDEX: constants for an array data-element, read from
 * the descriptor for an array parameter (CP 7.1, CP 3.4 probe GEN35). */
static ir_expr *index_bound(lowerer *lw, const fe_node *call, int want_max)
{
    const fe_node *arr = call->nkids ? call->kids[0] : NULL;
    const fe_sym *y = arr && arr->kind == N_NAME ? arr->sym : NULL;
    int32_t dim = 1;
    fsym *f;
    bounds *dims = NULL;

    if (!y || !y->type || y->type->kind != TY_ARRAY ||
        (call->nkids > 1 && !const_int(call->kids[1], &dim)) || call->nkids > 2) {
        refuse(lw, call, "this form of MININDEX / MAXINDEX");
        return NULL;
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC && dim == 1)
        return new_local(lw, f->offset + (want_max ? 8u : 4u), 4);
    if (f)
        dims = &f->dims;
    else if (var_of(lw, y))
        dims = &lw->gdims[var_of(lw, y) - lw->unit->vars];
    if (!dims || dim < 1 || dim > dims->ndims) {
        refuse(lw, call, "this form of MININDEX / MAXINDEX");
        return NULL;
    }
    return new_const(lw, want_max ? dims->hi[dim - 1] : dims->lo[dim - 1]);
}

/* A call of a routine of this module (CP 3.1, 3.2). */
static ir_expr *lower_call(lowerer *lw, const fe_node *n)
{
    rinfo *ri = rinfo_of(lw, n->sym);
    const fe_type *rt = n->sym->type;
    ir_expr *e;
    uint32_t first = 0, i;
    scalar s;

    if (!ri) {
        refuse(lw, n, "a call of a routine that has no body in this module");
        return NULL;
    }
    if (!ri->sig.ok) {
        refuse(lw, n, "a call of a routine with this kind of heading");
        return NULL;
    }
    e = new_expr(lw, IRX_CALL, ri->sig.out_size ? ri->sig.out_size : 4);
    e->callee = ri->ir;
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    if (ri->sig.out_size && scalar_of(rt->out, &s)) {
        e->nonneg = s.nonneg;
        e->is_bool = s.is_bool;
    }
    if (ri->sig.in_size) {
        if (!n->nkids) {
            refuse(lw, n, "a call without its in-value");
            return NULL;
        }
        e->a = fit(lw, lower_expr(lw, n->kids[0]), ri->sig.in_size);
        first = 1;
    }
    if ((int)(n->nkids - first) != ri->sig.nparams) {
        refuse(lw, n, "a call with another number of parameters than the routine has");
        return NULL;
    }
    e->nargs = ri->sig.nparams;
    e->args = fe_alloc(lw->res, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    memset(e->args, 0, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    for (i = 0; i < (uint32_t)e->nargs; i++) {
        const fe_node *arg = n->kids[first + i];
        const fe_type *pt = rt->params[i];
        ir_arg *a = &e->args[i];
        a->offset = ri->sig.offset[i];
        a->size = ri->sig.size[i];
        if (ri->sig.is_desc[i]) {
            a->mode = IRA_DESC;
            a->e = array_argument(lw, arg);
        } else if (pt->access & ACC_WRITE) {
            /* WRITE and READ WRITE: the caller copies the slot back (CP 3.2) */
            a->mode = (pt->access & ACC_READ) ? IRA_READWRITE : IRA_WRITE;
            a->e = lower_place(lw, arg);
            if (a->e && (a->e->size != a->size ||
                         (a->e->kind != IRX_VAR && a->e->kind != IRX_LOCAL))) {
                refuse(lw, arg, "a WRITE parameter that is not a plain data-element of the "
                                "parameter's size");
                return NULL;
            }
        } else {
            a->mode = IRA_VALUE;
            a->e = fit(lw, lower_expr(lw, arg), a->size);
        }
    }
    return e;
}

/* The standard routines and word operators that are compiled (R-086..R-118). */
static ir_expr *lower_standard(lowerer *lw, const fe_node *n)
{
    const char *key = n->sym->key;
    ir_expr *e, *a, *b;

    if (strcmp(key, "IND") == 0)
        return lower_place(lw, n);
    if (strcmp(key, "ADDR") == 0 && n->nkids == 1) {
        /* ADDR place: its address (CP 7.2 lines 24, 28, 36) */
        const fe_node *k = n->kids[0];
        ir_var *var = NULL;
        uint32_t off = 0;
        ir_expr *pl;
        if (k && k->kind == N_NAME && k->sym && k->sym->kind == SY_ROUTINE) {
            refuse(lw, n, "ADDR of a routine");
            return NULL;
        }
        if (record_base(lw, k, &var, &off)) {
            if (var) {
                pl = new_expr(lw, IRX_VAR, 4);
                pl->var = var;
                pl->value = (int32_t)off;
            } else
                pl = new_local(lw, off, 4);
        } else
            pl = lower_place(lw, k);
        if (!pl)
            return NULL;
        e = new_expr(lw, IRX_ADDR, 4);
        e->a = pl;
        return e;
    }
    if (strcmp(key, "NEW") == 0) {
        /* NEW type [IN array] (RM 5866-5876; CP 7.4) */
        uint32_t size, align;
        if (n->nkids < 1 || n->nkids > 2 || n->kids[0]->kind != N_TYPE || !n->kids[0]->type ||
            n->kids[0]->type->kind == TY_ARRAY || !storage_of(n->kids[0]->type, &size, &align)) {
            refuse(lw, n, "this form of NEW");
            return NULL;
        }
        e = new_expr(lw, IRX_NEW, 4);
        e->value = (int32_t)size;
        e->handler = lw->on_error;
        e->leave_slot = lw->leave_slot;
        if (n->nkids == 2) {
            e->a = array_argument(lw, n->kids[1]);
            if (!e->a)
                return NULL;
        }
        return e;
    }
    if (strcmp(key, "MININDEX") == 0)
        return index_bound(lw, n, 0);
    if (strcmp(key, "MAXINDEX") == 0)
        return index_bound(lw, n, 1);
    if (n->nkids == 1 && (strcmp(key, "ABS") == 0 || strcmp(key, "NOT") == 0)) {
        a = lower_expr(lw, n->kids[0]);
        if (!a)
            return NULL;
        if (a->kind == IRX_CONST)
            a->size = 4;
        if (key[0] == 'A')
            e = new_expr(lw, IRX_ABS, a->size);
        else if (a->is_bool) {
            e = new_expr(lw, IRX_BNOT, 4);
            e->is_bool = 1;
        } else
            e = new_expr(lw, IRX_INV, a->size);
        e->a = a;
        return e;
    }
    if (n->nkids == 2) {
        ir_expr_kind k;
        if (strcmp(key, "AND") == 0)        k = IRX_AND;
        else if (strcmp(key, "OR") == 0)    k = IRX_OR;
        else if (strcmp(key, "XOR") == 0)   k = IRX_XOR;
        else if (strcmp(key, "MOD") == 0)   k = IRX_MOD;
        else if (strcmp(key, "SHIFT") == 0) k = IRX_SHIFT;
        else {
            refuse(lw, n, "this standard routine");
            return NULL;
        }
        a = lower_expr(lw, n->kids[0]);
        b = lower_expr(lw, n->kids[1]);
        if (!a || !b)
            return NULL;
        if (k == IRX_SHIFT) {
            /* the value is shifted in its own size; the count is a number of its own
             * (CP 4.2: W SHA Wn,count with the count as a byte) */
            if (a->kind == IRX_CONST)
                a->size = 4;
            e = new_expr(lw, IRX_SHIFT, a->size);
            e->a = a;
            e->b = fit(lw, b, 4);
            return e;
        }
        if (a->is_bool != b->is_bool) {
            refuse(lw, n, "an operator between a BOOLEAN and a number");
            return NULL;
        }
        return binary(lw, n, k, a, b);
    }
    refuse(lw, n, "this standard routine");
    return NULL;
}

static ir_expr *lower_expr(lowerer *lw, const fe_node *n)
{
    ir_expr *e;

    if (!n) {
        lw->failed = 1;
        return NULL;
    }
    switch (n->kind) {
    case N_INT:
        return new_const(lw, (int32_t)n->ivalue);
    case N_CHAR:
        return new_const(lw, (int32_t)n->ivalue);
    case N_NIL:
        return new_const(lw, 0);                 /* four zero bytes (CP 1.1) */
    case N_BOOL:
        e = new_const(lw, n->ivalue ? 1 : 0);    /* TRUE is the word 1 (CP 1.1, CP 5) */
        e->is_bool = 1;
        return e;
    case N_NAME:
        if (n->sym && n->sym->kind == SY_CONST && n->sym->has_value) {
            e = new_const(lw, n->sym->value);
            e->is_bool = (uint8_t)(n->sym->is_bool != 0);
            return e;
        }
        if (n->sym && n->sym->kind == SY_ENUMLIT) {
            int32_t v;
            if (enum_value(n->sym, &v))
                return new_const(lw, v);         /* its position, counted from 0 (CP 1.1) */
        }
        e = name_place(lw, n);
        if (!e)
            refuse(lw, n, "this kind of data-element in an expression");
        return e;
    case N_INDEX:
    case N_FIELD:
    case N_INVALUE:
        return lower_place(lw, n);
    case N_ERRCODE:
        /* inside a handler: the ERRCODE slot of the frame, which the handler filled
         * from W1 on entry (CP 6.7). Outside a handler it is not measured (CP 13). */
        if (!lw->in_handler) {
            refuse(lw, n, "ERRCODE outside ON ... ENDON");
            return NULL;
        }
        return new_local(lw, ERRCODE_SLOT, 4);
    case N_UNARY:
        if (n->nkids != 1) {
            lw->failed = 1;
            return NULL;
        }
        if (n->op == PLANC_OP_MINUS) {
            int32_t v;
            if (const_int(n, &v))
                return new_const(lw, v);
            e = lower_expr(lw, n->kids[0]);
            if (!e)
                return NULL;
            {
                ir_expr *neg = new_expr(lw, IRX_NEG, e->size);
                neg->a = e;
                return neg;
            }
        }
        /* ++ place, -- place (CP 4.2) */
        e = new_expr(lw, n->op == PLANC_OP_PLUSPLUS ? IRX_INCR : IRX_DECR, 4);
        e->b = lower_place(lw, n->kids[0]);
        if (!e->b)
            return NULL;
        e->size = e->b->size;
        e->nonneg = e->b->nonneg;
        return e;
    case N_BINARY: {
        ir_expr_kind k;
        if (n->nkids != 2) {
            lw->failed = 1;
            return NULL;
        }
        switch (n->op) {
        case PLANC_OP_PLUS:  k = IRX_ADD; break;
        case PLANC_OP_MINUS: k = IRX_SUB; break;
        case PLANC_OP_STAR:  k = IRX_MUL; break;
        case PLANC_OP_SLASH: k = IRX_DIV; break;
        case PLANC_OP_POWER: k = IRX_POW; break;
        case PLANC_OP_EQ: case PLANC_OP_NE: case PLANC_OP_GT: case PLANC_OP_LT:
        case PLANC_OP_GE: case PLANC_OP_LE:
            return relation(lw, n);
        default:
            refuse(lw, n, "this operator in a value");
            return NULL;
        }
        {
            ir_expr *a = lower_expr(lw, n->kids[0]);
            ir_expr *b = lower_expr(lw, n->kids[1]);
            if (!a || !b)
                return NULL;
            return binary(lw, n, k, a, b);
        }
    }
    case N_STORE:
    case N_CHANGE: {
        const fe_node *target = n->nkids > 1 ? n->kids[1] : NULL;
        ir_expr *value, *place;
        if (!target) {
            refuse(lw, n, "a store into this kind of data-element");
            return NULL;
        }
        if (is_array_node(n->kids[0]) || is_array_node(target)) {
            refuse(lw, n, "a store of a whole array or of text");
            return NULL;
        }
        value = lower_expr(lw, n->kids[0]);
        place = lower_place(lw, target);
        if (!value || !place)
            return NULL;
        if (value->is_bool != place->is_bool && value->kind != IRX_CONST) {
            refuse(lw, n, "a store between a BOOLEAN and a number");
            return NULL;
        }
        e = new_expr(lw, n->kind == N_STORE ? IRX_STORE : IRX_CHANGE, place->size);
        e->a = fit(lw, value, place->size);
        e->b = place;
        e->nonneg = place->nonneg;
        e->is_bool = place->is_bool;
        return e;
    }
    case N_CALL:
        if (!n->sym) {
            refuse(lw, n, "a call through a routine pointer");
            return NULL;
        }
        if (n->sym->std)
            return lower_standard(lw, n);
        return lower_call(lw, n);
    default:
        refuse(lw, n, "this kind of expression");
        return NULL;
    }
}

/* The condition of IF, WHILE and the like: a BOOLEAN. */
static ir_expr *lower_condition(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    if (!n) {
        lw->failed = 1;
        return NULL;
    }
    e = lower_expr(lw, n);
    if (e && !e->is_bool) {
        refuse(lw, n, "a condition that is not a BOOLEAN");
        return NULL;
    }
    return e;
}

/* ---- statements --------------------------------------------------------------------- */

static void lower_block(lowerer *lw, const fe_node *block);
static void lower_routine(lowerer *lw, rinfo *ri);

/* Room in the frame of the routine being built (the outermost one, CP 2.4). */
static uint32_t frame_alloc(lowerer *lw, uint32_t size, uint32_t align)
{
    uint32_t at = align_up(lw->routine->frame_size, align);
    lw->routine->frame_size = at + size;
    return at;
}

/* OUTPUT(device, format, value). The routine of the runtime library that is called is
 * chosen by the type of the VALUE, never by the format (code-patterns.md section 8). */
static void lower_output(lowerer *lw, const fe_node *call)
{
    const fe_node *fmt, *val;
    ir_stmt *s;
    ir_expr *dev, *v;

    if (call->nkids != 3 || !call->kids[1] || call->kids[1]->kind != N_STRING) {
        refuse(lw, call, "this form of OUTPUT");
        return;
    }
    fmt = call->kids[1];
    val = call->kids[2];
    /* the operands are lowered before the statement is linked in: a call inside them
     * must not come after it */
    dev = fit(lw, lower_expr(lw, call->kids[0]), 4);
    if (is_array_node(val)) {
        v = array_argument(lw, val);
        if (v && val->kind != N_STRING && array_element(val->sym->type)->kind != TY_BYTE) {
            refuse(lw, val, "OUTPUT of an array that is not BYTES");
            return;
        }
        s = emit(lw, IRS_OUTPUT_TEXT, call);
    } else {
        v = lower_expr(lw, val);
        if (v && v->is_bool)
            s = emit(lw, IRS_OUTPUT_BOOL, call);         /* #UTBO */
        else
            s = emit(lw, IRS_OUTPUT_INT, call);          /* #UTI4, also for a BYTE */
        v = fit(lw, v, 4);
    }
    s->handler = lw->on_error;          /* a library call is a call too (CP 6.7) */
    s->leave_slot = lw->leave_slot;
    s->e = dev;
    s->e2 = v;
    s->format = add_string(lw, &lw->res->tokens[fmt->tok]);
}

/* Evaluates a bound or a selector once: a constant or a plain data-element is used as it
 * is, anything else is worked out into a hidden local of the frame (CP 6.5: "a bound that
 * is an expression is worked out once into a temporary"). */
static ir_expr *once(lowerer *lw, ir_expr *e, int size, const fe_node *at)
{
    ir_expr *slot, *st;
    if (!e)
        return NULL;
    e = fit(lw, e, size);
    if (e->kind == IRX_CONST || ((e->kind == IRX_VAR || e->kind == IRX_LOCAL) && e->size == size))
        return e;
    slot = new_local(lw, frame_alloc(lw, (uint32_t)size, (uint32_t)size), size);
    slot->nonneg = e->nonneg;
    st = new_expr(lw, IRX_STORE, size);
    st->a = e;
    st->b = slot;
    emit(lw, IRS_EVAL, at)->e = st;
    return slot;
}

static ir_expr *copy_expr(lowerer *lw, const ir_expr *e)
{
    ir_expr *c = fe_alloc(lw->res, sizeof *c);
    *c = *e;
    return c;
}

static void emit_store(lowerer *lw, ir_expr *value, const ir_expr *place, const fe_node *at)
{
    ir_expr *st = new_expr(lw, IRX_STORE, place->size);
    st->a = fit(lw, value, place->size);
    st->b = copy_expr(lw, place);
    emit(lw, IRS_EVAL, at)->e = st;
}

static void emit_jump_rel(lowerer *lw, ir_stmt_kind kind, const ir_expr *a, ir_cmp cmp,
                          const ir_expr *b, int no_sign, int label, const fe_node *at)
{
    ir_expr *r = new_expr(lw, IRX_REL, 4);
    ir_stmt *s;
    r->cmp = cmp;
    r->no_sign = (uint8_t)no_sign;
    r->a = copy_expr(lw, a);
    r->b = copy_expr(lw, b);
    r->is_bool = 1;
    s = emit(lw, kind, at);
    s->e = r;
    s->label = label;
}

/* One range "lo : hi" of a FOR: the control variable runs from lo up to hi, or with
 * REVERSE from hi down to lo. `call_label` >= 0: the body is a local subroutine that is
 * called for every value (a FOR over a list, CP 6.5); otherwise the body is lowered here.
 * `after` is where control goes when the range is used up. */
static void lower_for_range(lowerer *lw, const fe_node *n, const ir_expr *var,
                            const fe_node *lo_n, const fe_node *hi_n, ir_expr *lo_e,
                            ir_expr *hi_e, int reverse, int call_label, const fe_node *body)
{
    ir_expr *lo, *hi, *start, *limit;
    int top = new_label(lw), after = new_label(lw);
    int32_t lo_c, hi_c;
    int both_const;
    ir_stmt *s;

    lo = lo_e ? lo_e : lower_expr(lw, lo_n);
    hi = hi_e ? hi_e : lower_expr(lw, hi_n);
    if (!lo || !hi)
        return;
    both_const = lo->kind == IRX_CONST && hi->kind == IRX_CONST;
    lo_c = lo->value;
    hi_c = hi->value;
    /* the limit is worked out once, before the start value is stored (CP 6.5, line 13) */
    if (reverse) {
        limit = once(lw, lo, var->size, n);
        start = hi;
    } else {
        limit = once(lw, hi, var->size, n);
        start = lo;
    }
    emit_store(lw, start, var, n);
    /* A range whose bounds are not both constants may be empty: test before the first
     * round (CP 6.5: W COMP2 i,n and IF > GO past the loop). */
    if (!both_const || lo_c > hi_c)
        emit_jump_rel(lw, IRS_JUMP_IF, var, reverse ? IRC_LT : IRC_GT, limit, 0, after, n);
    emit_label(lw, top, n);
    if (call_label >= 0)
        emit(lw, IRS_SUB_CALL, n)->label = call_label;
    else
        lower_block(lw, body);
    s = emit(lw, reverse ? IRS_LOOP_DOWN : IRS_LOOP_UP, n);
    s->e = copy_expr(lw, var);
    s->e2 = copy_expr(lw, limit);
    s->label = top;
    emit_label(lw, after, n);
}

/* FOR variable IN [REVERSE] item { , item } DO body [EXITFOR group] [EXITWHILE group]
 * ENDFOR (S-023..S-035; CP 6.5). */
static void lower_for(lowerer *lw, const fe_node *n)
{
    const fe_node *body = NULL, *exitfor = NULL, *exitwhile = NULL;
    uint32_t nitems = 0, i;
    int reverse = 0, saved_exit = lw->loop_exit;
    int out = new_label(lw), end = new_label(lw);
    ir_expr *var;

    for (i = 1; i < n->nkids; i++) {
        const fe_node *k = n->kids[i];
        if (k->kind == N_BLOCK && !body) {
            body = k;
            nitems = i - 1;
        } else if (k->kind == N_BLOCK && body) {
            if (k->flags & NF_EXITFOR)
                exitfor = k;
            else if (k->flags & NF_EXITWHILE)
                exitwhile = k;
            else {
                refuse(lw, n, "this form of FOR");
                return;
            }
        }
    }
    if (!body || nitems == 0 || n->kids[0]->kind != N_NAME) {
        refuse(lw, n, "this form of FOR");
        return;
    }
    reverse = (n->flags & NF_REVERSE) != 0;
    var = name_place(lw, n->kids[0]);
    if (!var || var->is_bool) {
        refuse(lw, n->kids[0], "this kind of control variable");
        return;
    }

    lw->loop_exit = out;
    if (nitems == 1 && (n->kids[1]->kind == N_RANGE || is_array_node(n->kids[1]))) {
        const fe_node *item = n->kids[1];
        if (item->kind == N_RANGE)
            lower_for_range(lw, n, var, item->kids[0], item->kids[1], NULL, NULL, reverse, -1,
                            body);
        else {
            /* FOR i IN array: the index set of the array (CP 6.5, line 28) */
            fe_node fake = *n;
            ir_expr *lo, *hi;
            fake.kids = (fe_node **)&n->kids[1];
            fake.nkids = 1;
            lo = index_bound(lw, &fake, 0);
            hi = index_bound(lw, &fake, 1);
            if (lo && hi)
                lower_for_range(lw, n, var, NULL, NULL, lo, hi, reverse, -1, body);
        }
    } else {
        /* A list: the body is compiled once as a local subroutine and called for every
         * value (CP 6.5, lines 22 and 25). */
        int sub = new_label(lw), past = new_label(lw);
        uint32_t slot;
        ir_stmt *s;
        if (reverse) {
            refuse(lw, n, "FOR ... IN REVERSE over a list");
            lw->loop_exit = saved_exit;
            return;
        }
        slot = frame_alloc(lw, 4, 4);
        for (i = 1; i <= nitems; i++) {
            const fe_node *item = n->kids[i];
            if (item->kind == N_RANGE)
                lower_for_range(lw, n, var, item->kids[0], item->kids[1], NULL, NULL, 0, sub,
                                NULL);
            else {
                ir_expr *v = lower_expr(lw, item);
                if (!v)
                    break;
                emit_store(lw, v, var, n);
                emit(lw, IRS_SUB_CALL, n)->label = sub;
            }
        }
        emit_jump(lw, past, n);
        s = emit(lw, IRS_SUB_ENTRY, n);
        s->label = sub;
        s->slot = slot;
        lw->sub_depth++;
        lower_block(lw, body);
        lw->sub_depth--;
        emit(lw, IRS_SUB_RETURN, n)->slot = slot;
        emit(lw, IRS_SUB_END, n);
        emit_label(lw, past, n);
    }
    lw->loop_exit = saved_exit;
    /* the EXITFOR group runs when the list is used up, the EXITWHILE group when a WHILE
     * left the loop (CP 6.5, line 31) */
    if (exitfor)
        lower_block(lw, exitfor);
    emit_jump(lw, end, n);
    emit_label(lw, out, n);
    if (exitwhile)
        lower_block(lw, exitwhile);
    emit_label(lw, end, n);
}

/* CASE selector INCASE values group ... [ELSE group] ENDCASE (S-014..S-020). The real
 * compiler jumps through a table (CP 6.3); here the selector is compared with the values
 * of each group in turn, which picks the same group. */
static void lower_case(lowerer *lw, const fe_node *n)
{
    int end = new_label(lw), other = new_label(lw);
    const fe_node *else_block = NULL;
    ir_expr *sel;
    uint32_t i, k;
    int *arm_label;
    int is_enum = is_enum_node(n->kids[0]);

    sel = lower_expr(lw, n->kids[0]);
    if (!sel)
        return;
    if (sel->is_bool) {
        refuse(lw, n, "CASE on a BOOLEAN");
        return;
    }
    sel = once(lw, sel, sel->kind == IRX_CONST ? 4 : sel->size, n);
    arm_label = fe_alloc(lw->res, (n->nkids + 1) * sizeof *arm_label);
    for (i = 1; i < n->nkids; i++) {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE) {
            else_block = arm;
            continue;
        }
        arm_label[i] = new_label(lw);
        for (k = 0; k + 1 < arm->nkids; k++) {
            const fe_node *v = arm->kids[k];
            int32_t lo, hi;
            if (v->kind == N_RANGE && v->nkids == 2 && const_int(v->kids[0], &lo) &&
                const_int(v->kids[1], &hi)) {
                int skip = new_label(lw);
                emit_jump_rel(lw, IRS_JUMP_IF, sel, IRC_LT, new_const(lw, lo), is_enum, skip,
                              arm);
                emit_jump_rel(lw, IRS_JUMP_IF, sel, IRC_LE, new_const(lw, hi), is_enum,
                              arm_label[i], arm);
                emit_label(lw, skip, arm);
            } else if (const_int(v, &lo))
                emit_jump_rel(lw, IRS_JUMP_IF, sel, IRC_EQ, new_const(lw, lo), is_enum,
                              arm_label[i], arm);
            else {
                refuse(lw, v, "an INCASE value that is not known at compile time");
                return;
            }
        }
    }
    emit_jump(lw, other, n);
    for (i = 1; i < n->nkids; i++) {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE)
            continue;
        emit_label(lw, arm_label[i], arm);
        lower_block(lw, arm->kids[arm->nkids - 1]);
        emit_jump(lw, end, arm);
    }
    emit_label(lw, other, n);
    if (else_block)
        lower_block(lw, else_block);
    emit_label(lw, end, n);
}

/* The label of the routine being built that belongs to a LABEL data-element. */
static label_entry *label_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    label_entry *l;
    for (i = 0; i < lw->nlabels; i++)
        if (lw->labels[i].sym == y)
            return &lw->labels[i];
    if (lw->nlabels == lw->caplabels) {
        size_t cap = lw->caplabels ? lw->caplabels * 2 : 16;
        label_entry *bigger = fe_alloc(lw->res, cap * sizeof *bigger);
        if (lw->nlabels)
            memcpy(bigger, lw->labels, lw->nlabels * sizeof *bigger);
        lw->labels = bigger;
        lw->caplabels = cap;
    }
    l = &lw->labels[lw->nlabels++];
    l->sym = y;
    l->label = new_label(lw);
    l->depth = -1;                      /* not placed yet */
    return l;
}

/* A data-element declared inside a routine: room in the frame (CP 2.3). */
static void lower_local(lowerer *lw, const fe_node *d)
{
    const fe_sym *y = d->sym;
    uint32_t size, align, k;
    bounds dims;
    fsym *f;

    if (!y || y->kind == SY_LABEL)
        return;                                   /* LABEL : name - nothing to lay out */
    if (y->kind != SY_VAR || !storage_of(y->type, &size, &align) || y->count == 0 ||
        !decl_bounds(d, &dims) || dims.ndims != array_dims(y->type)) {
        refuse(lw, d, "this kind of data-element declared inside a routine");
        return;
    }
    for (k = (uint32_t)dims.ndims; k < d->nkids; k++)
        if (d->kids[k]) {
            refuse(lw, d->kids[k], "a start value or an equivalence inside a routine");
            return;
        }
    f = add_fsym(lw, y, F_SLOT, frame_alloc(lw, size * y->count, align));
    f->dims = dims;
}

static void lower_statement(lowerer *lw, const fe_node *n)
{
    if (!n)
        return;
    switch (n->kind) {
    case N_EXPR: {
        const fe_node *e = n->nkids ? n->kids[0] : NULL;
        ir_expr *x;
        if (e && e->kind == N_CALL && e->sym && e->sym->std) {
            if (strcmp(e->sym->key, "OUTPUT") == 0) {
                lower_output(lw, e);
                return;
            }
            if (strcmp(e->sym->key, "INISTACK") == 0) {
                const fe_node *arr = e->nkids ? e->kids[0] : NULL;
                if (!lw->routine->is_main || lw->in_nested || !arr || arr->kind != N_NAME ||
                    !var_of(lw, arr->sym)) {
                    refuse(lw, e, "INISTACK outside the main program");
                    return;
                }
                lw->routine->stack = var_of(lw, arr->sym);
                return;
            }
        }
        if (e && e->kind == N_STORE && e->nkids == 2 && is_array_node(e->kids[0]) &&
            is_array_node(e->kids[1]) && e->kids[1]->kind == N_NAME) {
            /* text into BYTES: 'abc' =: s, s =: t (CP 1.4, 7.3) */
            ir_expr *src = array_argument(lw, e->kids[0]);
            ir_expr *dst = array_argument(lw, e->kids[1]);
            const fe_type *st = e->kids[0]->kind == N_STRING
                                    ? NULL : array_element(e->kids[0]->sym->type);
            const fe_type *dt = array_element(e->kids[1]->sym->type);
            if (!src || !dst)
                return;
            if ((st && st->kind != TY_BYTE) || !dt || dt->kind != TY_BYTE ||
                src->kind == IRX_DESC || dst->kind == IRX_DESC) {
                refuse(lw, e, "a store of a whole array that is not BYTES, or of a BYTES "
                              "parameter");
                return;
            }
            x = new_expr(lw, IRX_TEXT_MOVE, 1);
            x->a = src;
            x->b = dst;
            emit(lw, IRS_EVAL, n)->e = x;
            return;
        }
        x = lower_expr(lw, e);
        emit(lw, IRS_EVAL, n)->e = x;
        return;
    }
    case N_IF: {
        /* kids: condition, block { condition, block } [ block ] (S-010) */
        int end = new_label(lw);
        uint32_t i = 0;
        while (i + 1 < n->nkids && n->kids[i]->kind != N_BLOCK) {
            int next = new_label(lw);
            ir_expr *c = lower_condition(lw, n->kids[i]);
            ir_stmt *s = emit(lw, IRS_JUMP_UNLESS, n->kids[i]);
            s->label = next;
            s->e = c;
            lower_block(lw, n->kids[i + 1]);
            emit_jump(lw, end, n);
            emit_label(lw, next, n);
            i += 2;
        }
        if (i < n->nkids)
            lower_block(lw, n->kids[i]);
        emit_label(lw, end, n);
        return;
    }
    case N_DO: {
        /* DO statements ENDDO runs again and again; a WHILE inside leaves it (S-021,
         * S-036); the EXITWHILE group runs on that way out (S-038) */
        int top = new_label(lw), out = new_label(lw), saved = lw->loop_exit;
        emit_label(lw, top, n);
        lw->loop_exit = out;
        if (n->nkids)
            lower_block(lw, n->kids[0]);
        lw->loop_exit = saved;
        emit_jump(lw, top, n);
        emit_label(lw, out, n);
        if (n->nkids > 1)
            lower_block(lw, n->kids[1]);
        return;
    }
    case N_WHILE: {
        ir_stmt *s;
        ir_expr *c;
        if (lw->loop_exit < 0) {
            refuse(lw, n, "WHILE outside a loop");
            return;
        }
        c = lower_condition(lw, n->nkids ? n->kids[0] : NULL);
        s = emit(lw, IRS_JUMP_UNLESS, n);
        s->label = lw->loop_exit;
        s->e = c;
        return;
    }
    case N_FOR:
        lower_for(lw, n);
        return;
    case N_CASE:
        if (!n->nkids) {
            lw->failed = 1;
            return;
        }
        lower_case(lw, n);
        return;
    case N_LABELLED: {
        /* label : statement (S-005). A label emits nothing but a place to jump to. */
        label_entry *l = label_of(lw, n->sym);
        if (l->depth >= 0) {
            refuse(lw, n, "a label that stands at two statements");
            return;
        }
        l->depth = lw->sub_depth;
        emit_label(lw, l->label, n);
        if (n->nkids)
            lower_statement(lw, n->kids[0]);
        return;
    }
    case N_GO: {
        label_entry *l;
        if (!n->sym) {
            lw->failed = 1;
            return;
        }
        if (lw->sub_depth || lw->in_nested) {
            /* a jump out of a routine inside a routine or out of the body of a FOR over
             * a list leaves a return address behind: not measured */
            refuse(lw, n, "GO inside a routine that is inside a routine, or inside FOR over "
                          "a list");
            return;
        }
        l = label_of(lw, n->sym);
        emit_jump(lw, l->label, n);
        return;
    }
    case N_RETURN: {
        ir_stmt *s;
        ir_expr *v = NULL;
        rinfo *ri = lw->cx->info;
        if (lw->routine->is_main && !lw->in_nested) {
            refuse(lw, n, "RETURN in the main program");
            return;
        }
        if (lw->sub_depth || lw->in_handler) {
            refuse(lw, n, "RETURN inside FOR over a list or inside ON ... ENDON");
            return;
        }
        if (n->nkids) {
            if (!ri->sig.out_size) {
                refuse(lw, n, "a value before RETURN in a routine without out-value");
                return;
            }
            v = fit(lw, lower_expr(lw, n->kids[0]), ri->sig.out_size);
        }
        if (lw->in_nested) {
            /* CLRK and a jump through the saved return address (CP 2.4) */
            s = emit(lw, IRS_SUB_RETURN, n);
            s->slot = ri->ir->sub_slot;
            s->label = 1;
        } else
            s = emit(lw, IRS_RETURN, n);
        s->e = v;
        return;
    }
    case N_ERRETURN: {
        ir_stmt *s;
        ir_expr *v;
        if (lw->in_nested || lw->sub_depth || (lw->routine->is_main)) {
            refuse(lw, n, "ERRETURN in the main program, in a routine inside a routine or "
                          "inside FOR over a list");
            return;
        }
        v = fit(lw, lower_expr(lw, n->nkids ? n->kids[0] : NULL), 4);
        s = emit(lw, IRS_ERRETURN, n);
        s->e = v;
        return;
    }
    case N_ON: {
        /* ON condition DO statements ENDON (S-043; CP 6.7). The handler is a local
         * subroutine: a jump around it, ENTD, the return address into its own slot of
         * the frame, the error value from W1 into the ERRCODE slot, the statements,
         * CLRK and back. From here to the end of the routine a ROUTINEERROR handler is
         * called after every call that came back through the error exit, and an
         * ASSERTFALSE handler by every ASSERT that does not hold. An OVERFLOW handler is
         * compiled and never called: no trap is enabled in a program linked the usual
         * way (docs/measurements/nd500-traps-2026-10-11.md). */
        int past = new_label(lw), sub = new_label(lw), saved_exit = lw->loop_exit;
        int saved_error = lw->on_error;
        uint32_t cond = n->flags & (NF_ON_ROUTINEERROR | NF_ON_ASSERTFALSE | NF_ON_OVERFLOW);
        uint32_t slot;
        ir_stmt *s;

        if (n->ivalue != 1 || !cond) {
            refuse(lw, n, "ON with this condition or with more than one condition");
            return;
        }
        if (lw->in_nested || lw->sub_depth || lw->in_handler) {
            refuse(lw, n, "ON ... ENDON inside a routine that is inside a routine, inside "
                          "FOR over a list or inside another ON ... ENDON");
            return;
        }
        slot = frame_alloc(lw, 4, 4);
        emit_jump(lw, past, n);
        s = emit(lw, IRS_SUB_ENTRY, n);
        s->label = sub;
        s->slot = slot;
        s->e = new_local(lw, ERRCODE_SLOT, 4);
        /* inside the handler no handler is in force: calls there are followed by IF K
         * RET (probe BE13) */
        lw->on_error = 0;
        lw->loop_exit = -1;
        lw->in_handler++;
        if (n->nkids)
            lower_block(lw, n->kids[0]);
        lw->in_handler--;
        lw->loop_exit = saved_exit;
        lw->on_error = saved_error;
        s = emit(lw, IRS_SUB_RETURN, n);
        s->slot = slot;
        s->label = 1;
        emit(lw, IRS_SUB_END, n);
        emit_label(lw, past, n);
        if (cond == NF_ON_ROUTINEERROR)
            lw->on_error = sub + 1;
        else if (cond == NF_ON_ASSERTFALSE)
            lw->on_assert = sub + 1;
        return;
    }
    case N_ASSERT: {
        /* ASSERT condition: the condition as in IF, jumping over the call of the
         * handler or of the library's #FATA when it holds (S-041; CP 6.6) */
        int ok = new_label(lw);
        ir_expr *c = lower_condition(lw, n->nkids ? n->kids[0] : NULL);
        ir_stmt *s = emit(lw, IRS_JUMP_IF, n);
        s->e = c;
        s->label = ok;
        emit(lw, IRS_FATAL, n)->handler = lw->on_assert;
        emit_label(lw, ok, n);
        return;
    }
    case N_DECL:
        lower_local(lw, n);
        return;
    case N_TYPEDEF: case N_CONSTDEF:
        return;
    case N_ROUTINE: {
        /* a routine declared inside a routine (CP 2.4) */
        rinfo *ri = rinfo_of(lw, n->sym);
        if (!n->nkids)
            refuse(lw, n, "a predeclaration of a routine inside a routine");
        else if (ri)
            lower_routine(lw, ri);
        return;
    }
    default:
        refuse(lw, n, "this statement");
        return;
    }
}

static void lower_block(lowerer *lw, const fe_node *block)
{
    uint32_t i;
    if (!block)
        return;
    for (i = 0; i < block->nkids; i++)
        lower_statement(lw, block->kids[i]);
}

/* One routine with its body. At module level it gets a statement list of its own; inside
 * another routine it becomes a local subroutine in that routine's list and frame. */
static void lower_routine(lowerer *lw, rinfo *ri)
{
    const fe_node *r = ri->node;
    rctx cx;
    ir_routine *out = ri->ir;
    int nested = lw->cx != NULL;

    memset(&cx, 0, sizeof cx);
    cx.up = lw->cx;
    cx.node = r;
    cx.info = ri;

    if (!nested) {
        lay_out_signature(r->sym->type, FRAME_HEAD, &ri->sig);
        if (!ri->sig.ok) {
            refuse(lw, r, "a routine with this kind of heading");
            return;
        }
        if (out->is_main && (ri->sig.nparams || ri->sig.in_size || ri->sig.out_size)) {
            lw->failed = 1;
            return;
        }
        lw->routine = out;
        lw->tail = &out->body;
        lw->loop_exit = -1;
        lw->sub_depth = 0;
        lw->nlabels = 0;
        lw->in_handler = 0;
        lw->on_error = 0;
        lw->on_assert = 0;
        out->frame_size = ri->sig.end;
        out->in_slot = ri->sig.in_size ? ri->sig.value_slot : -1;
        out->in_size = ri->sig.in_size;
        out->out_size = ri->sig.out_size;
        lw->cx = &cx;
        lower_block(lw, r->kids[0]);
        lw->cx = NULL;
        {
            size_t l;
            for (l = 0; l < lw->nlabels; l++)
                if (lw->labels[l].depth < 0 && !lw->failed)
                    refuse(lw, r, "GO to a label that stands at no statement");
        }
        if (out->is_main && !out->stack && !lw->failed)
            refuse(lw, r, "a main program without INISTACK");
    } else {
        /* CP 2.4: a slot for the return address, then parameters, value slot, locals -
         * all in the frame of the routine around it; the code is a local subroutine. */
        int past = new_label(lw), saved_exit = lw->loop_exit, saved_depth = lw->sub_depth;
        ir_stmt *s;
        if (lw->in_nested) {
            refuse(lw, r, "a routine inside a routine inside a routine");
            return;
        }
        out->outer = lw->routine;
        out->sub_slot = frame_alloc(lw, 4, 4);
        out->sub_label = new_label(lw);
        lay_out_signature(r->sym->type, lw->routine->frame_size, &ri->sig);
        if (!ri->sig.ok || ri->sig.in_size) {
            /* a routine inside a routine with an in-value is not measured (CP 13) */
            refuse(lw, r, "a routine inside a routine with this kind of heading");
            return;
        }
        if (ri->sig.end > lw->routine->frame_size)
            lw->routine->frame_size = ri->sig.end;
        out->in_slot = -1;
        out->out_size = ri->sig.out_size;
        emit_jump(lw, past, r);
        s = emit(lw, IRS_SUB_ENTRY, r);
        s->label = out->sub_label;
        s->slot = out->sub_slot;
        lw->cx = &cx;
        lw->in_nested++;
        lw->leave_slot = out->sub_slot;
        lw->loop_exit = -1;
        lw->sub_depth = 0;
        lower_block(lw, r->kids[0]);
        lw->in_nested--;
        lw->leave_slot = 0;
        lw->loop_exit = saved_exit;
        lw->sub_depth = saved_depth;
        lw->cx = cx.up;
        s = emit(lw, IRS_SUB_RETURN, r);
        s->slot = out->sub_slot;
        s->label = 1;
        emit(lw, IRS_SUB_END, r);
        emit_label(lw, past, r);
    }
}

/* ---- data --------------------------------------------------------------------------- */

static void put_be(uint8_t *at, uint32_t size, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < size; i++)                    /* high byte first (code-patterns 1.1) */
        at[i] = (uint8_t)(v >> (8 * (size - 1 - i)));
}

/* Fills the start value image of one data-element. Returns 0 if the start value is of a
 * kind not handled yet. */
static int fill_init(lowerer *lw, const fe_node *init, uint8_t *image, uint32_t size,
                     uint32_t elem)
{
    int32_t v;
    uint32_t i, pos = 0;

    if (init->kind == N_STRING) {
        const planc_token *t = &lw->res->tokens[init->tok];
        if (t->text_len > size)
            return 0;
        memcpy(image, t->text, t->text_len);
        return 1;
    }
    if (init->kind == N_LIST) {
        for (i = 0; i < init->nkids; i++) {
            const fe_node *k = init->kids[i];
            if (!k || pos + elem > size)
                return 0;
            if (k->kind == N_INT || k->kind == N_CHAR)
                v = (int32_t)k->ivalue;
            else if (k->kind == N_UNARY && k->op == PLANC_OP_MINUS && k->nkids == 1 &&
                     k->kids[0]->kind == N_INT)
                v = (int32_t)(0u - k->kids[0]->ivalue);
            else
                return 0;
            put_be(image + pos, elem, (uint32_t)v);
            pos += elem;
        }
        return 1;
    }
    if (init->kind == N_INT || init->kind == N_CHAR) {
        put_be(image, elem, init->ivalue);
        return 1;
    }
    if (init->kind == N_NIL)                      /* four zero bytes (CP 1.1) */
        return 1;
    if (init->kind == N_BOOL) {                   /* TRUE is the word 1 (CP 1.1) */
        put_be(image, elem, init->ivalue ? 1u : 0u);
        return 1;
    }
    if (init->kind == N_UNARY && init->op == PLANC_OP_MINUS && init->nkids == 1 &&
        init->kids[0]->kind == N_INT) {
        put_be(image, elem, 0u - init->kids[0]->ivalue);
        return 1;
    }
    if (init->kind == N_NAME) {                   /* a constant or an enumeration literal */
        if (!const_int(init, &v))
            return 0;
        put_be(image, elem, (uint32_t)v);
        return 1;
    }
    return 0;
}

/* Is the name of this symbol in an EXPORT of the module? Names count by their first ten
 * characters (RM 3801). */
static int is_exported(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->nexports; i++)
        if (strncmp(lw->exports[i], y->key, PLANC_IDENT_SIGNIFICANT) == 0 &&
            strlen(lw->exports[i]) >= strlen(y->key))
            return 1;
    return 0;
}

static void lower_data(lowerer *lw, const fe_node *module)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    uint32_t i;

    size_t room = res->ndata + 1, k2;

    /* imported data-elements get an entry too: they are used like the module's own */
    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_IMPORT)
            room += module->kids[i]->nkids;
    u->vars = fe_alloc(res, room * sizeof *u->vars);
    lw->syms = fe_alloc(res, room * sizeof *lw->syms);
    lw->gdims = fe_alloc(res, room * sizeof *lw->gdims);
    memset(lw->gdims, 0, room * sizeof *lw->gdims);
    for (i = 0; i < module->nkids; i++) {
        const fe_node *im = module->kids[i];
        if (im->kind != N_IMPORT)
            continue;
        for (k2 = 0; k2 < im->nkids; k2++) {
            const fe_node *d = im->kids[k2];
            ir_var *v;
            uint32_t size, align;
            bounds dims;
            if (d->kind != N_DECL || !d->sym)
                continue;                         /* a routine: collect_routines */
            if (!storage_of(d->sym->type, &size, &align) || d->sym->count == 0 ||
                !decl_bounds(d, &dims) || dims.ndims != array_dims(d->sym->type)) {
                refuse(lw, d, "IMPORT of this kind of data-element");
                continue;
            }
            v = &u->vars[u->nvars];
            lw->syms[u->nvars] = (fe_sym *)d->sym;
            lw->gdims[u->nvars++] = dims;
            memset(v, 0, sizeof *v);
            v->name = d->sym->name;
            v->external = 1;
            v->count = d->sym->count;
            v->elem_size = size;
            v->size = size * d->sym->count;
            v->is_array = d->sym->type->kind == TY_ARRAY;
            v->lower = dims.ndims ? dims.lo[0] : 0;
        }
    }
    for (i = 0; i < module->nkids; i++) {
        const fe_node *d = module->kids[i];
        const fe_node *init = NULL;
        fe_sym *y;
        ir_var *v;
        uint32_t k;
        bounds dims;

        if (d->kind != N_DECL || !d->sym || !d->sym->placed)
            continue;
        y = d->sym;
        /* A data-element that was predeclared with '?' has two declaration nodes and one
         * place (probe DCL10): the second node only brings the start value. */
        v = var_of(lw, y);
        if (!v) {
            size_t same = 0, j;
            v = &u->vars[u->nvars];
            lw->syms[u->nvars++] = y;
            memset(v, 0, sizeof *v);
            v->name = y->name;
            /* Two data-elements with the same name (the real compiler only warns, probe
             * DCL11) each have their own place; in the assembly text the later ones get a
             * number so that every label is written once. */
            for (j = 0; j + 1 < u->nvars; j++)
                if (strcmp(lw->syms[j]->key, y->key) == 0)
                    same++;
            if (same) {
                char *nm = fe_alloc(res, strlen(y->name) + 16);
                sprintf(nm, "%s.%lu", y->name, (unsigned long)(same + 1));
                v->name = nm;
            }
        }
        v->exported = is_exported(lw, y);
        v->offset = y->offset;
        v->size = y->size;
        v->count = y->count;
        v->elem_size = y->count ? y->size / y->count : y->size;
        v->is_array = y->type && y->type->kind == TY_ARRAY;
        if (y->offset + y->size > u->data_size)
            u->data_size = y->offset + y->size;
        /* the bounds, for indexing; a declaration whose bounds are not plain numbers
         * keeps ndims 0 and cannot be indexed */
        if (decl_bounds(d, &dims) && dims.ndims)
            lw->gdims[v - u->vars] = dims;
        else if (v->is_array && array_dims(y->type) == 1 && y->count) {
            /* bounds taken from the start value: counted from 0 (probe GEN03) */
            bounds *g = &lw->gdims[v - u->vars];
            g->ndims = 1;
            g->lo[0] = 0;
            g->hi[0] = (int32_t)y->count - 1;
        }
        for (k = 0; k < d->nkids; k++) {
            int32_t lo;
            if (d->kids[k] && d->kids[k]->kind == N_RANGE) {
                if (k == 0 && const_int(d->kids[k]->kids[0], &lo))
                    v->lower = lo;
            } else
                init = d->kids[k];
        }
        if (init) {
            uint8_t *image = fe_alloc(res, v->size ? v->size : 1);
            memset(image, 0, v->size);
            if (y->type && y->type->kind == TY_RECORD && y->count == 1 &&
                init->kind == N_LIST) {
                /* a record: one value per component, each at the component's place and
                 * in its size (CP 1.2, probe GEN02 lines 19 and 27) */
                const fe_sym *f = y->type->fields;
                uint32_t c;
                scalar sc;
                int32_t val;
                for (c = 0; c < init->nkids; c++, f = f->next) {
                    const fe_node *k = init->kids[c];
                    int known = k && k->kind == N_BOOL;
                    if (known)
                        val = k->ivalue ? 1 : 0;          /* TRUE is the word 1 (CP 1.1) */
                    else
                        known = const_int(k, &val);
                    if (!f || !f->placed || f->count != 1 || !scalar_of(f->type, &sc) ||
                        !known) {
                        refuse(lw, init, "this kind of start value");
                        break;
                    }
                    put_be(image + f->offset, f->size, (uint32_t)val);
                }
            } else {
                /* numbers and text only go into data-elements of the integer types,
                 * BYTE, BOOLEAN and enumerations, and arrays of them: a set, a real or a
                 * pointer has another start value image (CP 1.1, 1.2) */
                scalar sc;
                if (!scalar_of(array_element(y->type), &sc) ||
                    !fill_init(lw, init, image, v->size, v->elem_size))
                    refuse(lw, init, "this kind of start value");
            }
            v->init = image;
        }
    }
}

/* ---- the unit ----------------------------------------------------------------------- */

/* Counts the routines with a body in a block, the ones inside them as well. */
static uint32_t count_routines(const fe_node *n, int imported)
{
    uint32_t i, count = 0;
    if (!n)
        return 0;
    if (n->kind == N_ROUTINE && (n->nkids || imported))
        count++;
    if (n->kind == N_MODULE || n->kind == N_ROUTINE || n->kind == N_BLOCK ||
        n->kind == N_IMPORT)
        for (i = 0; i < n->nkids; i++)
            count += count_routines(n->kids[i], n->kind == N_IMPORT);
    return count;
}

/* Makes the list of routines before any body is lowered: a call may come before the body
 * of the routine it calls (a predeclaration with '?', R-032), and every caller needs to
 * know where the parameters go. */
static void collect_routines(lowerer *lw, const fe_node *n, int depth)
{
    uint32_t i;
    if (!n)
        return;
    if (n->kind == N_ROUTINE && n->nkids && n->sym) {
        rinfo *ri = &lw->rinfos[lw->nrinfos++];
        ir_routine *out = &lw->unit->routines[lw->unit->nroutines++];
        memset(ri, 0, sizeof *ri);
        memset(out, 0, sizeof *out);
        ri->sym = n->sym;
        ri->node = n;
        ri->ir = out;
        out->name = n->sym->name;
        out->is_main = n->sym->type && (n->sym->type->mods & MOD_MAIN) != 0;
        out->in_slot = -1;
        out->exported = depth == 0 && is_exported(lw, n->sym);
        if (depth == 0 && n->sym->type)
            lay_out_signature(n->sym->type, FRAME_HEAD, &ri->sig);
        depth++;
    }
    if (n->kind == N_MODULE || n->kind == N_ROUTINE || n->kind == N_BLOCK)
        for (i = 0; i < n->nkids; i++)
            collect_routines(lw, n->kids[i], depth);
}

/* A name that other modules see is written into the assembly text as it is, in upper
 * case; nd500-as tells upper from lower case, so it cannot be taken for a register or an
 * instruction (checked: labels B, R1, W1 are plain symbols). The only names of ours in
 * upper case are the jump targets Ln and Mn of the ND-500 back end: such a name cannot be
 * exported or imported yet. */
static void check_link_name(lowerer *lw, const fe_node *at, const char *name)
{
    const char *p = name + 1;
    if ((name[0] != 'L' && name[0] != 'M') || !*p)
        return;
    while (*p >= '0' && *p <= '9')
        p++;
    if (!*p)
        refuse(lw, at, "EXPORT or IMPORT of a name like L1 or M1");
}

/* One module of the source file. */
static ir_unit *lower_module(planc_result *res, const fe_node *module, int *failed)
{
    lowerer lws, *lw = &lws;
    uint32_t i, k, nroutines;

    memset(lw, 0, sizeof *lw);
    lw->res = res;
    lw->loop_exit = -1;
    lw->unit = fe_alloc(res, sizeof *lw->unit);
    memset(lw->unit, 0, sizeof *lw->unit);
    lw->unit->module = res->tokens[module->tok + 1].text;

    /* EXPORT name { , name } (M-014): the names, as written */
    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_EXPORT)
            lw->nexports += module->kids[i]->nkids;
    lw->exports = fe_alloc(res, (lw->nexports + 1) * sizeof *lw->exports);
    lw->nexports = 0;
    for (i = 0; i < module->nkids; i++) {
        const fe_node *ex = module->kids[i];
        if (ex->kind != N_EXPORT)
            continue;
        if (ex->flags & NF_ALIAS)
            refuse(lw, ex, "EXPORT with ALIAS");
        for (k = 0; k < ex->nkids; k++) {
            lw->exports[lw->nexports++] = res->tokens[ex->kids[k]->tok].text;
            check_link_name(lw, ex, res->tokens[ex->kids[k]->tok].text);
        }
    }
    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_IMPORT && (module->kids[i]->flags & NF_SYSTEM))
            refuse(lw, module->kids[i], "IMPORT (SYSTEM) and IMPORT (COMMON)");
    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_IMPORT)
            for (k = 0; k < module->kids[i]->nkids; k++)
                if (module->kids[i]->kids[k]->sym)
                    check_link_name(lw, module->kids[i]->kids[k],
                                    module->kids[i]->kids[k]->sym->name);
    lower_data(lw, module);

    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_MODULE)
            refuse(lw, module->kids[i], "nested modules");
    nroutines = count_routines(module, 0);
    lw->unit->routines = fe_alloc(res, (nroutines + 1) * sizeof *lw->unit->routines);
    lw->rinfos = fe_alloc(res, (nroutines + 1) * sizeof *lw->rinfos);
    for (i = 0; i < module->nkids; i++) {
        const fe_node *n = module->kids[i];
        if (n->kind == N_ROUTINE)
            collect_routines(lw, n, 0);
        else if (n->kind == N_IMPORT)
            /* IMPORT ( ROUTINE ... : name ): a routine of another module, called under
             * its name with the same parameter layout (CP 1.6, 3.3) */
            for (k = 0; k < n->nkids; k++) {
                const fe_node *r = n->kids[k];
                rinfo *ri;
                ir_routine *out;
                if (r->kind != N_ROUTINE || !r->sym || !r->sym->type)
                    continue;
                ri = &lw->rinfos[lw->nrinfos++];
                out = &lw->unit->routines[lw->unit->nroutines++];
                memset(ri, 0, sizeof *ri);
                memset(out, 0, sizeof *out);
                ri->sym = r->sym;
                ri->node = r;
                ri->ir = out;
                out->name = r->sym->name;
                out->external = 1;
                out->in_slot = -1;
                lay_out_signature(r->sym->type, FRAME_HEAD, &ri->sig);
                out->in_size = ri->sig.in_size;
                out->out_size = ri->sig.out_size;
            }
    }
    for (i = 0; i < module->nkids; i++) {
        const fe_node *r = module->kids[i];
        rinfo *ri;
        if (r->kind != N_ROUTINE || !r->nkids)    /* a predeclaration has no body */
            continue;
        for (ri = lw->rinfos; ri < lw->rinfos + lw->nrinfos; ri++)
            if (ri->node == r)
                break;
        if (ri < lw->rinfos + lw->nrinfos)
            lower_routine(lw, ri);
    }
    if (lw->failed)
        *failed = 1;
    return lw->unit;
}

const ir_unit *planc_lower(planc_result *res)
{
    const fe_node *root = res->root;
    ir_unit *first = NULL, *last = NULL;
    uint32_t i;
    size_t d;
    int failed = 0;

    for (d = 0; d < res->ndiags; d++)
        if (res->diags[d].severity == PLANC_SEV_ERROR)
            return NULL;                          /* a program in error is not compiled */
    if (!root)
        return NULL;
    for (i = 0; i < root->nkids; i++)
        if (root->kids[i]->kind == N_MODULE) {
            ir_unit *u = lower_module(res, root->kids[i], &failed);
            if (last)
                last->next = u;
            else
                first = u;
            last = u;
        }
    return failed ? NULL : first;
}
