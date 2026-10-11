/*
 * fe_internal.h - what the front-end phases share with each other. Not part of the
 * public interface (that is planc.h).
 */
#ifndef FE_INTERNAL_H
#define FE_INTERNAL_H

#include "planc.h"

struct planc_source {
    char  *name;
    char  *text;   /* a private copy, len bytes, followed by a NUL */
    size_t len;
};

/* Memory owned by a result is handed out from blocks that are freed together. */
typedef struct fe_block {
    struct fe_block *next;
    size_t           used, cap;
    /* the bytes follow */
} fe_block;

struct planc_result {
    const planc_source *src;
    planc_options       opt;
    fe_block           *blocks;
    planc_token        *tokens;
    size_t              ntokens, captokens;
    planc_diag         *diags;
    size_t              ndiags, capdiags;
};

/* A growable byte buffer for building one token's text. */
typedef struct {
    char    *p;
    uint32_t n, cap;
} fe_buf;

void  fe_buf_init(fe_buf *b);
void  fe_buf_put(fe_buf *b, int c);
void  fe_buf_free(fe_buf *b);

void *fe_alloc(planc_result *res, size_t n);
/* Copies n bytes and adds a NUL. The bytes may themselves contain NULs. */
char *fe_strndup(planc_result *res, const char *s, size_t n);

void  fe_push_token(planc_result *res, const planc_token *t);
/* Puts the tokens in source order. Comment tokens found while a longer token (a string
 * with a comment inside it) was being read are pushed before that token. */
void  fe_sort_tokens(planc_result *res);

void  fe_diag(planc_result *res, planc_severity sev, planc_diag_id id, int from_compiler,
              uint32_t offset, uint32_t length, uint32_t line, uint32_t column,
              const char *text);

/* Phases */
void  fe_lex(planc_result *res);

#endif /* FE_INTERNAL_H */
