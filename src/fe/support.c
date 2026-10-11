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

/* Insertion sort on the source offset, from index `from` on: the list is already in order
 * except for a comment that sits inside a string or after a continuation mark, so this is
 * close to one pass. */
void fe_sort_tokens(planc_result *res, size_t from)
{
    size_t i;
    for (i = from + 1; i < res->ntokens; i++) {
        planc_token t = res->tokens[i];
        size_t j = i;
        while (j > from && res->tokens[j - 1].offset > t.offset) {
            res->tokens[j] = res->tokens[j - 1];
            j--;
        }
        res->tokens[j] = t;
    }
}

void fe_diag(planc_result *res, planc_severity sev, planc_diag_id id, int from_compiler,
             const planc_token *at, const char *text)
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
    d->offset = at->offset;
    d->length = at->length;
    d->line = at->line;
    d->column = at->column;
    d->global_line = at->global_line;
    d->file = res->files[at->file]->name;
    d->text = fe_strndup(res, text, strlen(text));
    d->routine = NULL;
    /* where it belongs in the order of the messages: filled in by planc_analyse */
    res->diag_file = must(realloc(res->diag_file, res->ndiags * sizeof *res->diag_file));
    res->diag_file[res->ndiags - 1] = at->file;
    res->diag_lex = must(realloc(res->diag_lex, res->ndiags * sizeof *res->diag_lex));
    res->diag_lex[res->ndiags - 1] = res->lexing > 0;
}

int fe_add_file(planc_result *res, const planc_source *src)
{
    res->files = must(realloc(res->files, (res->nfiles + 1) * sizeof *res->files));
    res->files[res->nfiles] = src;
    return (int)res->nfiles++;
}

void fe_keep(planc_result *res, void *block)
{
    res->kept = must(realloc(res->kept, (res->nkept + 1) * sizeof *res->kept));
    res->kept[res->nkept++] = block;
}

/* ---- analysis --------------------------------------------------------------------- */

/* The messages are made in two streams - the lexer runs over a whole file before the
 * parser sees it - and an included file is read in the middle of the file that includes
 * it. The order the real compiler prints them in is the order of the text it reads, which
 * is the order of the final token list. So each message gets the index of the first token
 * at or after its position, and the list is sorted on that (stable).
 *
 * The parser's own messages are already in the order the real compiler gives them, and
 * that is not always the order of their places: the warning about a statement that stores
 * nothing is made when the statement is done and names its first token, after the errors
 * found inside it (probe MAC11: EXPECTS ")", then the warning, then ILLEGAL SYNTAX). So a
 * message of the parser never moves in front of an earlier message of the parser; only
 * the lexer's messages are fitted in by their place. */
static void order_diagnostics(planc_result *res)
{
    size_t *key, i, j, parser_key = 0;
    if (res->ndiags < 2)
        return;
    key = must(malloc(res->ndiags * sizeof *key));
    for (i = 0; i < res->ndiags; i++) {
        key[i] = res->ntokens;
        for (j = 0; j < res->ntokens; j++)
            if (res->tokens[j].file == res->diag_file[i] &&
                res->tokens[j].offset >= res->diags[i].offset) {
                key[i] = j;
                break;
            }
        if (!res->diag_lex[i]) {
            if (key[i] < parser_key)
                key[i] = parser_key;
            parser_key = key[i];
        }
    }
    for (i = 1; i < res->ndiags; i++) {
        planc_diag d = res->diags[i];
        size_t k = key[i];
        j = i;
        while (j > 0 && key[j - 1] > k) {
            res->diags[j] = res->diags[j - 1];
            key[j] = key[j - 1];
            j--;
        }
        res->diags[j] = d;
        key[j] = k;
    }
    free(key);
}

planc_result *planc_analyse(const planc_source *src, const planc_options *opt)
{
    planc_result *res = must(calloc(1, sizeof *res));
    res->src = src;
    if (opt)
        res->opt = *opt;
    fe_add_file(res, src);
    fe_lex(res, src, 0, 0);
    if (!res->opt.lexer_only)
        fe_parse(res);
    order_diagnostics(res);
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

size_t planc_data_count(const planc_result *res) { return res->ndata; }

int planc_data_get(const planc_result *res, size_t index, planc_data_info *out)
{
    if (index >= res->ndata)
        return 0;
    out->name = res->data[index]->name;
    out->offset = res->data[index]->offset;
    out->size = res->data[index]->size;
    return 1;
}

void planc_free(planc_result *res)
{
    fe_block *b, *next;
    size_t i;
    if (!res)
        return;
    for (b = res->blocks; b; b = next) {
        next = b->next;
        free(b);
    }
    for (i = 1; i < res->nfiles; i++)          /* 0 is the caller's source */
        planc_source_free((planc_source *)res->files[i]);
    for (i = 0; i < res->nkept; i++)
        free(res->kept[i]);
    free(res->data);
    free(res->files);
    free(res->kept);
    free(res->diag_file);
    free(res->diag_lex);
    free(res->tokens);
    free(res->diags);
    free(res);
}
