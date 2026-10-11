/*
 * lower.c - turns the checked syntax tree into the intermediate form of src/ir/ir.h.
 *
 * Only the compiler driver calls this; the linter and the language server stop before it.
 *
 * A construct the intermediate form does not cover yet is REFUSED with a diagnostic that
 * names it. Nothing is ever dropped silently: a program either lowers completely or
 * planc_lower returns NULL.
 */
#include "fe_internal.h"
#include "planc_lower.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    planc_result *res;
    ir_unit      *unit;
    fe_sym      **syms;         /* syms[i] is the data-element unit->vars[i] was made from */
    ir_routine   *routine;
    ir_stmt     **tail;         /* where the next statement of the routine is linked in */
    int           failed;
    int           loop_exit;    /* label a WHILE leaves to; -1 outside a loop */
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

static ir_expr *new_expr(lowerer *lw, ir_expr_kind kind)
{
    ir_expr *e = fe_alloc(lw->res, sizeof *e);
    memset(e, 0, sizeof *e);
    e->kind = kind;
    return e;
}

static ir_stmt *emit(lowerer *lw, ir_stmt_kind kind, const fe_node *at)
{
    ir_stmt *s = fe_alloc(lw->res, sizeof *s);
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->text = -1;
    s->line = at ? lw->res->tokens[at->tok].global_line : 0;
    *lw->tail = s;
    lw->tail = &s->next;
    return s;
}

static int new_label(lowerer *lw) { return lw->routine->nlabels++; }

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

/* A plain 32-bit INTEGER data-element at module level? */
static int is_int32_var(const fe_sym *y)
{
    return y && y->kind == SY_VAR && y->placed && y->count == 1 && y->type &&
           y->type->kind == TY_INTEGER && !y->type->has_range &&
           (y->type->bits == 0 || y->type->bits == 32);
}

/* ---- expressions -------------------------------------------------------------------- */

static ir_expr *lower_expr(lowerer *lw, const fe_node *n)
{
    ir_expr *e;

    if (!n) {
        lw->failed = 1;
        return NULL;
    }
    switch (n->kind) {
    case N_INT:
        e = new_expr(lw, IRX_CONST);
        e->value = (int32_t)n->ivalue;
        return e;
    case N_NAME:
        if (n->sym && n->sym->kind == SY_CONST && n->sym->has_value && !n->sym->is_bool) {
            e = new_expr(lw, IRX_CONST);
            e->value = n->sym->value;
            return e;
        }
        if (is_int32_var(n->sym) && var_of(lw, n->sym)) {
            e = new_expr(lw, IRX_VAR);
            e->var = var_of(lw, n->sym);
            return e;
        }
        refuse(lw, n, "this kind of data-element in an expression");
        return NULL;
    case N_UNARY:
        if (n->op != PLANC_OP_MINUS || n->nkids != 1) {
            refuse(lw, n, "++ and --");
            return NULL;
        }
        e = new_expr(lw, IRX_NEG);
        e->a = lower_expr(lw, n->kids[0]);
        return e;
    case N_BINARY: {
        ir_expr_kind k;
        switch (n->op) {
        case PLANC_OP_PLUS:  k = IRX_ADD; break;
        case PLANC_OP_MINUS: k = IRX_SUB; break;
        case PLANC_OP_STAR:  k = IRX_MUL; break;
        case PLANC_OP_SLASH: k = IRX_DIV; break;
        default:
            refuse(lw, n, "this operator in a value");
            return NULL;
        }
        e = new_expr(lw, k);
        e->a = lower_expr(lw, n->kids[0]);
        e->b = n->nkids > 1 ? lower_expr(lw, n->kids[1]) : NULL;
        return e;
    }
    case N_STORE:
    case N_CHANGE: {
        const fe_node *target = n->nkids > 1 ? n->kids[1] : NULL;
        if (!target || target->kind != N_NAME || !is_int32_var(target->sym) ||
            !var_of(lw, target->sym)) {
            refuse(lw, target ? target : n, "a store into this kind of data-element");
            return NULL;
        }
        e = new_expr(lw, n->kind == N_STORE ? IRX_STORE : IRX_CHANGE);
        e->a = lower_expr(lw, n->kids[0]);
        e->var = var_of(lw, target->sym);
        return e;
    }
    default:
        refuse(lw, n, "this kind of expression");
        return NULL;
    }
}

/* A relation "a op b" between integers, as IF and WHILE need it. */
static int lower_condition(lowerer *lw, const fe_node *n, ir_stmt *s)
{
    if (!n || n->kind != N_BINARY || n->nkids != 2) {
        if (n)
            refuse(lw, n, "a condition that is not a single relation");
        return 0;
    }
    switch (n->op) {
    case PLANC_OP_EQ: s->cmp = IRC_EQ; break;
    case PLANC_OP_NE: s->cmp = IRC_NE; break;
    case PLANC_OP_GT: s->cmp = IRC_GT; break;
    case PLANC_OP_LT: s->cmp = IRC_LT; break;
    case PLANC_OP_GE: s->cmp = IRC_GE; break;
    case PLANC_OP_LE: s->cmp = IRC_LE; break;
    default:
        refuse(lw, n, "a condition that is not a single relation");
        return 0;
    }
    s->e = lower_expr(lw, n->kids[0]);
    s->e2 = lower_expr(lw, n->kids[1]);
    return 1;
}

/* ---- statements --------------------------------------------------------------------- */

static void lower_block(lowerer *lw, const fe_node *block);

/* OUTPUT(device, format, value). The routine of the runtime library that is called is
 * chosen by the type of the VALUE, never by the format (code-patterns.md section 8). */
static void lower_output(lowerer *lw, const fe_node *call)
{
    const fe_node *fmt, *val;
    ir_stmt *s;

    if (call->nkids != 3 || !call->kids[1] || call->kids[1]->kind != N_STRING) {
        refuse(lw, call, "this form of OUTPUT");
        return;
    }
    fmt = call->kids[1];
    val = call->kids[2];
    if (val && val->kind == N_STRING) {
        s = emit(lw, IRS_OUTPUT_TEXT, call);
        s->text = add_string(lw, &lw->res->tokens[val->tok]);
    } else if (val && val->kind == N_NAME && val->sym && val->sym->kind == SY_VAR &&
               val->sym->placed && val->sym->type && val->sym->type->kind == TY_ARRAY &&
               val->sym->type->base && val->sym->type->base->kind == TY_BYTE &&
               var_of(lw, val->sym)) {
        s = emit(lw, IRS_OUTPUT_TEXT, call);
        s->var = var_of(lw, val->sym);
    } else {
        s = emit(lw, IRS_OUTPUT_INT, call);
        s->e2 = lower_expr(lw, val);
    }
    s->e = lower_expr(lw, call->kids[0]);
    s->format = add_string(lw, &lw->res->tokens[fmt->tok]);
}

static void lower_statement(lowerer *lw, const fe_node *n)
{
    if (!n)
        return;
    switch (n->kind) {
    case N_EXPR: {
        const fe_node *e = n->nkids ? n->kids[0] : NULL;
        if (e && e->kind == N_CALL && e->sym && e->sym->std) {
            if (strcmp(e->sym->key, "OUTPUT") == 0) {
                lower_output(lw, e);
                return;
            }
            if (strcmp(e->sym->key, "INISTACK") == 0) {
                const fe_node *arr = e->nkids ? e->kids[0] : NULL;
                if (!lw->routine->is_main || !arr || arr->kind != N_NAME ||
                    !var_of(lw, arr->sym)) {
                    refuse(lw, e, "INISTACK outside the main program");
                    return;
                }
                lw->routine->stack = var_of(lw, arr->sym);
                return;
            }
        }
        emit(lw, IRS_EVAL, n)->e = lower_expr(lw, e);
        return;
    }
    case N_IF: {
        /* kids: condition, block { condition, block } [ block ] (S-010) */
        int end = new_label(lw);
        uint32_t i = 0;
        while (i + 1 < n->nkids && n->kids[i]->kind != N_BLOCK) {
            int next = new_label(lw);
            ir_stmt *s = emit(lw, IRS_JUMP_UNLESS, n->kids[i]);
            s->label = next;
            lower_condition(lw, n->kids[i], s);
            lower_block(lw, n->kids[i + 1]);
            emit(lw, IRS_JUMP, n)->label = end;
            emit(lw, IRS_LABEL, n)->label = next;
            i += 2;
        }
        if (i < n->nkids)
            lower_block(lw, n->kids[i]);
        emit(lw, IRS_LABEL, n)->label = end;
        return;
    }
    case N_DO: {
        /* DO statements ENDDO runs again and again; a WHILE inside leaves it (S-021,
         * S-036); the EXITWHILE group runs on that way out (S-038) */
        int top = new_label(lw), out = new_label(lw), saved = lw->loop_exit;
        emit(lw, IRS_LABEL, n)->label = top;
        lw->loop_exit = out;
        if (n->nkids)
            lower_block(lw, n->kids[0]);
        lw->loop_exit = saved;
        emit(lw, IRS_JUMP, n)->label = top;
        emit(lw, IRS_LABEL, n)->label = out;
        if (n->nkids > 1)
            lower_block(lw, n->kids[1]);
        return;
    }
    case N_WHILE: {
        ir_stmt *s;
        if (lw->loop_exit < 0) {
            refuse(lw, n, "WHILE outside a DO loop");
            return;
        }
        s = emit(lw, IRS_JUMP_UNLESS, n);
        s->label = lw->loop_exit;
        lower_condition(lw, n->nkids ? n->kids[0] : NULL, s);
        return;
    }
    case N_DECL: case N_TYPEDEF: case N_CONSTDEF:
        if (n->kind == N_DECL)
            refuse(lw, n, "data-elements declared inside a routine");
        return;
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
    if (init->kind == N_UNARY && init->op == PLANC_OP_MINUS && init->nkids == 1 &&
        init->kids[0]->kind == N_INT) {
        put_be(image, elem, 0u - init->kids[0]->ivalue);
        return 1;
    }
    return 0;
}

static void lower_data(lowerer *lw, const fe_node *module)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    uint32_t i;

    u->vars = fe_alloc(res, (res->ndata + 1) * sizeof *u->vars);
    lw->syms = fe_alloc(res, (res->ndata + 1) * sizeof *lw->syms);
    for (i = 0; i < module->nkids; i++) {
        const fe_node *d = module->kids[i];
        const fe_node *init = NULL;
        fe_sym *y;
        ir_var *v;
        uint32_t k;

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
        v->offset = y->offset;
        v->size = y->size;
        v->count = y->count;
        v->elem_size = y->count ? y->size / y->count : y->size;
        v->is_array = y->type && y->type->kind == TY_ARRAY;
        if (y->offset + y->size > u->data_size)
            u->data_size = y->offset + y->size;
        for (k = 0; k < d->nkids; k++) {
            int32_t lo;
            if (d->kids[k] && d->kids[k]->kind == N_RANGE) {
                if (k == 0 && d->kids[k]->kids[0]->kind == N_INT) {
                    lo = (int32_t)d->kids[k]->kids[0]->ivalue;
                    v->lower = lo;
                }
            } else
                init = d->kids[k];
        }
        if (init) {
            uint8_t *image = fe_alloc(res, v->size ? v->size : 1);
            memset(image, 0, v->size);
            if (!fill_init(lw, init, image, v->size, v->elem_size))
                refuse(lw, init, "this kind of start value");
            v->init = image;
        }
    }
}

/* ---- the unit ----------------------------------------------------------------------- */

const ir_unit *planc_lower(planc_result *res)
{
    lowerer lws, *lw = &lws;
    const fe_node *root = res->root, *module = NULL;
    uint32_t i, nroutines = 0;
    size_t d;

    memset(lw, 0, sizeof *lw);
    lw->res = res;
    lw->loop_exit = -1;
    for (d = 0; d < res->ndiags; d++)
        if (res->diags[d].severity == PLANC_SEV_ERROR)
            return NULL;                          /* a program in error is not compiled */
    if (!root)
        return NULL;
    lw->unit = fe_alloc(res, sizeof *lw->unit);
    memset(lw->unit, 0, sizeof *lw->unit);

    for (i = 0; i < root->nkids; i++)
        if (root->kids[i]->kind == N_MODULE) {
            if (module) {
                refuse(lw, root->kids[i], "more than one module in a file");
                return NULL;
            }
            module = root->kids[i];
        }
    if (!module)
        return NULL;
    lw->unit->module = res->tokens[module->tok + 1].text;
    lower_data(lw, module);

    for (i = 0; i < module->nkids; i++)
        if (module->kids[i]->kind == N_ROUTINE)
            nroutines++;
        else if (module->kids[i]->kind == N_MODULE)
            refuse(lw, module->kids[i], "nested modules");
    lw->unit->routines = fe_alloc(res, (nroutines + 1) * sizeof *lw->unit->routines);
    for (i = 0; i < module->nkids; i++) {
        const fe_node *r = module->kids[i];
        ir_routine *out;
        if (r->kind != N_ROUTINE || !r->nkids)    /* a predeclaration has no body */
            continue;
        out = &lw->unit->routines[lw->unit->nroutines++];
        memset(out, 0, sizeof *out);
        out->name = r->sym->name;
        out->is_main = r->sym->type && (r->sym->type->mods & MOD_MAIN) != 0;
        if (!out->is_main) {
            refuse(lw, r, "routines other than the main program");
            continue;
        }
        lw->routine = out;
        lw->tail = &out->body;
        lower_block(lw, r->kids[0]);
        if (out->is_main && !out->stack && !lw->failed)
            refuse(lw, r, "a main program without INISTACK");
    }
    return lw->failed ? NULL : lw->unit;
}
