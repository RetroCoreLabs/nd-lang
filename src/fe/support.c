/*
 * support.c - sources, results, memory and the diagnostics list of the PLANC front end.
 */
#include "fe_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Out of memory is the one condition the library does not carry on from. */
static void *must(void *p)
{
    if (!p) {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    return p;
}

/* ---- source ----------------------------------------------------------------------- */

planc_source *planc_source_from_buffer(const char *name, const char *text, size_t len)
{
    planc_source *s = must(malloc(sizeof *s));
    size_t nlen = strlen(name);
    s->name = must(malloc(nlen + 1));
    memcpy(s->name, name, nlen + 1);
    s->text = must(malloc(len + 1));
    if (len)
        memcpy(s->text, text, len);
    s->text[len] = 0;
    s->len = len;
    return s;
}

void planc_source_free(planc_source *src)
{
    if (!src)
        return;
    free(src->name);
    free(src->text);
    free(src);
}

const char *planc_source_name(const planc_source *src) { return src->name; }

/* ---- memory ----------------------------------------------------------------------- */

void *fe_alloc(planc_result *res, size_t n)
{
    fe_block *b = res->blocks;
    void *p;
    n = (n + 7u) & ~(size_t)7u;
    if (!b || b->cap - b->used < n) {
        size_t cap = n > 65536 ? n : 65536;
        b = must(malloc(sizeof *b + cap));
        b->next = res->blocks;
        b->used = 0;
        b->cap = cap;
        res->blocks = b;
    }
    p = (char *)(b + 1) + b->used;
    b->used += n;
    return p;
}

char *fe_strndup(planc_result *res, const char *s, size_t n)
{
    char *p = fe_alloc(res, n + 1);
    if (n)
        memcpy(p, s, n);
    p[n] = 0;
    return p;
}

void fe_buf_init(fe_buf *b)
{
    b->p = NULL;
    b->n = b->cap = 0;
}

void fe_buf_put(fe_buf *b, int c)
{
    if (b->n == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 32;
        b->p = must(realloc(b->p, b->cap));
    }
    b->p[b->n++] = (char)c;
}

void fe_buf_free(fe_buf *b)
{
    free(b->p);
    fe_buf_init(b);
}

/* ---- tokens and diagnostics ------------------------------------------------------- */

void fe_push_token(planc_result *res, const planc_token *t)
{
    if (res->ntokens == res->captokens) {
        res->captokens = res->captokens ? res->captokens * 2 : 256;
        res->tokens = must(realloc(res->tokens, res->captokens * sizeof *res->tokens));
    }
    res->tokens[res->ntokens++] = *t;
}

/* Insertion sort on the source offset: the list is already in order except for a comment
 * that sits inside a string or after a continuation mark, so this is close to one pass. */
void fe_sort_tokens(planc_result *res)
{
    size_t i;
    for (i = 1; i < res->ntokens; i++) {
        planc_token t = res->tokens[i];
        size_t j = i;
        while (j > 0 && res->tokens[j - 1].offset > t.offset) {
            res->tokens[j] = res->tokens[j - 1];
            j--;
        }
        res->tokens[j] = t;
    }
}

void fe_diag(planc_result *res, planc_severity sev, planc_diag_id id, int from_compiler,
             uint32_t offset, uint32_t length, uint32_t line, uint32_t column,
             const char *text)
{
    planc_diag *d;
    if (res->ndiags == res->capdiags) {
        res->capdiags = res->capdiags ? res->capdiags * 2 : 32;
        res->diags = must(realloc(res->diags, res->capdiags * sizeof *res->diags));
    }
    d = &res->diags[res->ndiags++];
    d->severity = sev;
    d->id = id;
    d->from_compiler = from_compiler;
    d->offset = offset;
    d->length = length;
    d->line = line;
    d->column = column;
    d->text = fe_strndup(res, text, strlen(text));
    d->routine = NULL;
}

/* ---- analysis --------------------------------------------------------------------- */

planc_result *planc_analyse(const planc_source *src, const planc_options *opt)
{
    planc_result *res = must(calloc(1, sizeof *res));
    res->src = src;
    if (opt)
        res->opt = *opt;
    fe_lex(res);
    if (!res->opt.lexer_only)
        fe_parse(res);
    /* The lexer ran over the whole file before the parser started, so its messages are
     * ahead of the parser's. Put all of them in source order (stable: messages at the same
     * place keep the order they were made in). */
    {
        size_t i;
        for (i = 1; i < res->ndiags; i++) {
            planc_diag d = res->diags[i];
            size_t j = i;
            while (j > 0 && res->diags[j - 1].offset > d.offset) {
                res->diags[j] = res->diags[j - 1];
                j--;
            }
            res->diags[j] = d;
        }
    }
    return res;
}

const planc_token *planc_tokens(const planc_result *res, size_t *count)
{
    if (count)
        *count = res->ntokens;
    return res->tokens;
}

const planc_diag *planc_diagnostics(const planc_result *res, size_t *count)
{
    if (count)
        *count = res->ndiags;
    return res->diags;
}

void planc_free(planc_result *res)
{
    fe_block *b, *next;
    if (!res)
        return;
    for (b = res->blocks; b; b = next) {
        next = b->next;
        free(b);
    }
    free(res->tokens);
    free(res->diags);
    free(res);
}
