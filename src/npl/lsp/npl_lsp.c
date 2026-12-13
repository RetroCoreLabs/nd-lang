/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/*
 * npl_lsp.c - the NPL language server: one message in, messages out. See npl_lsp.h.
 *
 * Every change of a document runs the whole NPL compiler over its text (the compiler takes a few milliseconds for a
 * file of the size of the SINTRAN units) and turns the records it keeps (npl_diag) into one
 * textDocument/publishDiagnostics. The compiler's output is the only source of diagnostics.
 */
#include "npl_lsp.h"

#include "json.h"
#include "npl.h"

#include <stdint.h>
#include <stdio.h> /* snprintf: the outline name of a SUBR with no name */
#include <stdlib.h>
#include <string.h>

#define SERVER_NAME    "npl"
#define SERVER_VERSION "0.1.0"

/* JSON-RPC and LSP error codes (LSP 3.17, "Error Codes"). */
#define ERR_PARSE            (-32700)
#define ERR_INVALID_REQUEST  (-32600)
#define ERR_METHOD_NOT_FOUND (-32601)
#define ERR_NOT_INITIALIZED  (-32002)
#define ERR_INVALID_PARAMS   (-32602)
#define ERR_INTERNAL         (-32603)

typedef struct
{
    char *uri;
    char *text;
    size_t len;
    long version;
    size_t *
        starts; /* where each line starts in the text (the lines are looked up for every message of a diagnostic list) */
    long nlines;
} document;

struct npl_lsp
{
    int initialized; /* the initialize request has been answered */
    int shutdown;    /* the shutdown request has been answered */
    int exit, exit_status;
    document *docs;
    size_t ndocs;
};

/* ---- small things ------------------------------------------------------------------ */

static char *copy_bytes(const char *text, size_t len)
{
    char *c = (char *)malloc(len + 1);
    if (c != NULL)
    {
        if (len != 0)
        {
            memcpy(c, text, len);
        }
        c[len] = 0;
    }
    return c;
}

void npl_lsp_out_init(npl_lsp_out *o)
{
    o->v = NULL;
    o->n = 0;
}

void npl_lsp_out_free(npl_lsp_out *o)
{
    for (size_t i = 0; i < o->n; i++)
    {
        free(o->v[i]);
    }
    free(o->v);
    npl_lsp_out_init(o);
}

/* Hands the text in `b` to the list and empties `b`. If the memory has run out the message is dropped: there is nothing
 * that could still be sent in its place. */
static void out_take(npl_lsp_out *o, sbuf *b)
{
    char *text = sbuf_take(b, NULL);
    char **nv;
    if (text == NULL)
    {
        return;
    }
    nv = (char **)realloc(o->v, (o->n + 1) * sizeof *nv);
    if (nv == NULL)
    {
        free(text);
        return;
    }
    o->v = nv;
    o->v[o->n++] = text;
}

/* The id of a request, written back as it came (a number with its digits, a string as a string; null when it cannot be
 * read, as JSON-RPC 2.0 asks). */
static void write_id(sbuf *b, const json_value *id)
{
    if (id != NULL && id->type == JSON_NUMBER)
    {
        sbuf_add(b, id->string, id->string_len);
    }
    else if (id != NULL && id->type == JSON_STRING)
    {
        json_write_string(b, id->string, id->string_len);
    }
    else
    {
        sbuf_adds(b, "null");
    }
}

static void reply_error(npl_lsp_out *o, const json_value *id, int code, const char *message)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    write_id(&b, id);
    sbuf_addf(&b, ",\"error\":{\"code\":%d,\"message\":", code);
    json_write_cstring(&b, message);
    sbuf_adds(&b, "}}");
    out_take(o, &b);
}

/* `result` is JSON text. */
static void reply_result(npl_lsp_out *o, const json_value *id, const char *result)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"id\":");
    write_id(&b, id);
    sbuf_adds(&b, ",\"result\":");
    sbuf_adds(&b, result);
    sbuf_addc(&b, '}');
    out_take(o, &b);
}

/* window/logMessage of type 1 (Error): the way to tell the editor about a notification that could not be used, since a
 * notification has no answer. */
static void log_error(npl_lsp_out *o, const char *message)
{
    sbuf b;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"jsonrpc\":\"2.0\",\"method\":\"window/"
                  "logMessage\",\"params\":{\"type\":1,\"message\":");
    json_write_cstring(&b, message);
    sbuf_adds(&b, "}}");
    out_take(o, &b);
}

/* ---- documents --------------------------------------------------------------------- */

static document *find_document(npl_lsp *s, const char *uri)
{
    for (size_t i = 0; i < s->ndocs; i++)
    {
        if (strcmp(s->docs[i].uri, uri) == 0)
        {
            return &s->docs[i];
        }
    }
    return NULL;
}

static void free_document(document *d)
{
    free(d->uri);
    free(d->text);
    free(d->starts);
}

/* The line index of the text. A text with no line break has one line; one that ends with a line break has an empty last line,
 * as the editor counts them. */
static void index_lines(document *d)
{
    long n = 1, l = 1;
    size_t *st;
    for (size_t i = 0; i < d->len; i++)
    {
        if (d->text[i] == '\n')
        {
            n++;
        }
    }
    free(d->starts);
    d->starts = NULL;
    d->nlines = 1;
    st = (size_t *)malloc((size_t)n * sizeof *st);
    if (st == NULL)
    {
        return;
    }
    st[0] = 0;
    for (size_t i = 0; i < d->len; i++)
    {
        if (d->text[i] == '\n')
        {
            st[l++] = i + 1;
        }
    }
    d->starts = st;
    d->nlines = n;
}

/* Opens the document, or gives it a new text if it is open already. NULL: no memory. */
static document *set_document(npl_lsp *s, const char *uri, const char *text, size_t len,
                              long version)
{
    document *d = find_document(s, uri);
    char *t = copy_bytes(text, len);
    if (t == NULL)
    {
        return NULL;
    }
    if (d == NULL)
    {
        document *nd = (document *)realloc(s->docs, (s->ndocs + 1) * sizeof *nd);
        if (nd == NULL)
        {
            free(t);
            return NULL;
        }
        s->docs = nd;
        d = &s->docs[s->ndocs];
        memset(d, 0, sizeof *d);
        d->uri = copy_bytes(uri, strlen(uri));
        if (d->uri == NULL)
        {
            free(t);
            return NULL;
        }
        s->ndocs++;
    }
    else
    {
        free(d->text);
    }
    d->text = t;
    d->len = len;
    d->version = version;
    index_lines(d);
    return d;
}

static void close_document(npl_lsp *s, document *d)
{
    size_t i = (size_t)(d - s->docs);
    free_document(d);
    memmove(&s->docs[i], &s->docs[i + 1], (s->ndocs - i - 1) * sizeof *d);
    s->ndocs--;
}

/* ---- diagnostics ------------------------------------------------------------------- */

/* The number of lines of the text (a text with no line break has one; one that ends with a line break has an empty last
 * line, as the editor counts them). */
static long count_lines(const document *d)
{
    return d->nlines;
}

/* The length of line `line` (0-based), without its line break (CR LF or LF); 0 for a line past the end. */
static long line_length(const document *d, long line)
{
    size_t i;
    long n = 0;
    if (d->starts == NULL || line < 0 || line >= d->nlines)
    {
        return 0;
    }
    i = d->starts[line];
    while (i < d->len && d->text[i] != '\n' && d->text[i] != '\r')
    {
        n++;
        i++;
    }
    return n;
}

/* The protocol position of a record's 1-based line and column, kept inside the document: a line past the end goes to the
 * last line, a column past the end of its line to the end of the line. */
static void write_position(sbuf *b, const document *d, int line1, int col1)
{
    long lines = count_lines(d), line = line1 > 0 ? line1 - 1 : 0, col = col1 > 0 ? col1 - 1 : 0,
         len;
    if (line > lines - 1)
    {
        line = lines - 1;
    }
    len = line_length(d, line);
    if (col > len)
    {
        col = len;
    }
    sbuf_addf(b, "{\"line\":%ld,\"character\":%ld}", line, col);
}

/* The end of a record's range: end_col 0 means "to the end of the line". */
static void write_end_position(sbuf *b, const document *d, const npl_diag *g)
{
    if (g->end_col == 0)
    {
        long lines = count_lines(d), line = g->end_line > 0 ? g->end_line - 1 : 0;
        if (line > lines - 1)
        {
            line = lines - 1;
        }
        sbuf_addf(b, "{\"line\":%ld,\"character\":%ld}", line, line_length(d, line));
    }
    else
    {
        write_position(b, d, g->end_line, g->end_col);
    }
}

/* Runs the compiler over the document and sends textDocument/publishDiagnostics: one diagnostic for every record. */
static void publish_diagnostics(const document *d, npl_lsp_out *o)
{
    npl_result r;
    npl_options opt;
    sbuf b;

    memset(&r, 0, sizeof r);
    memset(&opt, 0, sizeof opt);
    opt.file_name = d->uri;
    (void)npl_compile_ex(
        d->text, d->len, &opt,
        &r); /* (void): the result is only "has errors"; the records are in the result */

    sbuf_init(&b);
    sbuf_adds(
        &b,
        "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
    json_write_cstring(&b, d->uri);
    sbuf_addf(&b, ",\"version\":%ld,\"diagnostics\":[", d->version);
    for (size_t i = 0; i < r.ndiags; i++)
    {
        const npl_diag *g = &r.diags[i];
        sbuf m;
        sbuf_init(&m);
        sbuf_adds(&m, g->message);
        if (g->element[0])
        {
            sbuf_addf(&m, ": '%s'", g->element);
        }
        sbuf_addf(&m, " (NPL-1896D: %s)", g->classic);
        if (i)
        {
            sbuf_addc(&b, ',');
        }
        sbuf_adds(&b, "{\"range\":{\"start\":");
        write_position(&b, d, g->line, g->col);
        sbuf_adds(&b, ",\"end\":");
        write_end_position(&b, d, g);
        sbuf_addf(&b, "},\"severity\":%d,\"code\":",
                  g->severity == NPL_DIAG_ERROR     ? 1
                  : g->severity == NPL_DIAG_WARNING ? 2
                                                    : 3);
        json_write_cstring(&b, g->code);
        sbuf_adds(&b, ",\"source\":\"" SERVER_NAME "\",\"message\":");
        json_write_cstring(&b, m.data);
        sbuf_adds(&b, ",\"data\":{\"classic\":");
        json_write_cstring(&b, g->classic);
        sbuf_adds(&b, ",\"routine\":");
        json_write_cstring(&b, g->routine);
        sbuf_adds(&b, ",\"element\":");
        json_write_cstring(&b, g->element);
        sbuf_adds(&b, "}}");
        sbuf_free(&m);
    }
    sbuf_adds(&b, "]}}");
    out_take(o, &b);
    npl_result_free(&r);
}

/* ---- outline, definition, hover, completion ---------------------------------------- */
/* All four read the records of the compiler (npl_result.syms and the word lists): the server has no parser of its own. The
 * document is compiled again for every request; the compiler takes a few milliseconds for the biggest SINTRAN unit. */

#include <ctype.h>

/* The start of line `line` (0-based) in the text, or len when there is no such line. */
static size_t line_start(const document *d, long line)
{
    if (d->starts == NULL || line < 0 || line >= d->nlines)
    {
        return d->len;
    }
    return d->starts[line];
}

static int is_name_char(int c)
{
    return isalnum((unsigned char)c) != 0;
}

/* The name under the cursor: the letters and digits around (line, character) in the document, both 0-based. Returns the
 * length, 0 when there is none; `key` gets the first five characters in upper case, as the compiler keeps a name. */
static size_t name_at(const document *d, long line, long character, char key[8], size_t *from,
                      size_t *to)
{
    size_t ls = line_start(d, line), le = ls, p, a, b, n;
    while (le < d->len && d->text[le] != '\n' && d->text[le] != '\r')
    {
        le++;
    }
    p = ls + (size_t)(character < 0 ? 0 : character);
    if (p > le)
    {
        p = le;
    }
    a = p;
    b = p;
    while (a > ls && is_name_char(d->text[a - 1]))
    {
        a--;
    }
    while (b < le && is_name_char(d->text[b]))
    {
        b++;
    }
    key[0] = 0;
    if (b == a)
    {
        return 0;
    }
    for (n = 0; n < 5 && a + n < b; n++)
    {
        key[n] = (char)toupper((unsigned char)d->text[a + n]);
    }
    key[n] = 0;
    if (from != NULL)
    {
        *from = a - ls;
    }
    if (to != NULL)
    {
        *to = b - ls;
    }
    return b - a;
}

static const char *sym_kind_name(const npl_sym *s)
{
    switch (s->kind)
    {
    case NPL_SYM_SUBR:
    case NPL_SYM_ENTRY:
        return "SUBR";
    case NPL_SYM_LABEL:
        return "label";
    case NPL_SYM_SYMBOL:
        return "SYMBOL constant";
    case NPL_SYM_FIELD:
        return s->is_pointer   ? "pointer in a DISP"
               : s->is_array   ? "array in a DISP"
               : s->words == 1 ? "INTEGER in a DISP"
               : s->words == 2 ? "DOUBLE in a DISP"
                               : "TRIPLE in a DISP";
    default:
        if (s->is_array)
        {
            return s->is_pointer   ? "array of pointers"
                   : s->words == 1 ? "INTEGER ARRAY"
                   : s->words == 2 ? "DOUBLE ARRAY"
                                   : "TRIPLE ARRAY";
        }
        return s->is_pointer   ? "POINTER"
               : s->words == 1 ? "INTEGER"
               : s->words == 2 ? "DOUBLE"
                               : "TRIPLE";
    }
}

/* The SUBR body that holds line1 (1-based), or NULL. */
static const npl_sym *subr_at(const npl_result *r, int line1)
{
    for (size_t i = 0; i < r->nsyms; i++)
    {
        const npl_sym *s = &r->syms[i];
        if (s->kind == NPL_SYM_SUBR && s->line <= line1 &&
            (s->end_line == 0 || line1 <= s->end_line))
        {
            return s;
        }
    }
    return NULL;
}

/* Is the name record `s` visible inside the SUBR body `in` (NULL: outside any SUBR): a global name, or a name of that body. */
static int visible(const npl_sym *s, const npl_sym *in)
{
    if (s->kind == NPL_SYM_SUBR)
    {
        return 0;
    }
    if (s->routine[0] == 0 || s->kind == NPL_SYM_ENTRY)
    {
        return 1;
    }
    return in != NULL && strcmp(s->routine, in->routine) == 0 && s->line >= in->line &&
           (in->end_line == 0 || s->line <= in->end_line);
}

/* The record a name refers to at line1: a name of the SUBR first, then a global one; a label that was written before one that
 * was only named. NULL when the compiler entered no such name. */
static const npl_sym *find_name(const npl_result *r, const char *key, int line1)
{
    const npl_sym *in = subr_at(r, line1), *best = NULL;
    int best_rank = -1;
    for (size_t i = 0; i < r->nsyms; i++)
    {
        const npl_sym *s = &r->syms[i];
        int rank;
        if (s->kind == NPL_SYM_SUBR || strcmp(s->name, key) != 0 || s->line == 0 || !visible(s, in))
        {
            continue;
        }
        rank = (s->routine[0] && s->kind != NPL_SYM_ENTRY ? 2 : 0) +
               (s->kind == NPL_SYM_LABEL ? (s->defined ? 1 : 0) : 1);
        if (rank > best_rank)
        {
            best_rank = rank;
            best = s;
        }
    }
    return best;
}

static void write_name_range(sbuf *b, const document *d, const npl_sym *s)
{
    sbuf_adds(b, "{\"start\":");
    write_position(b, d, s->line, s->col);
    sbuf_adds(b, ",\"end\":");
    write_position(b, d, s->line, s->end_col > s->col ? s->end_col : s->col + 1);
    sbuf_addc(b, '}');
}

/* The 0-based line and character of a request's position; returns 0 when they are missing. */
static int request_position(const json_value *params, long *line, long *character)
{
    const json_value *p = json_get(params, "position");
    return json_integer(json_get(p, "line"), line) &&
           json_integer(json_get(p, "character"), character);
}

static document *request_document(npl_lsp *s, const json_value *params)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    return uri == NULL ? NULL : find_document(s, uri);
}

static void compile_document(const document *d, npl_result *r)
{
    npl_options opt;
    memset(r, 0, sizeof *r);
    memset(&opt, 0, sizeof opt);
    opt.file_name = d->uri;
    (void)npl_compile_ex(
        d->text, d->len, &opt,
        r); /* (void): the result is only "has errors"; the records are in the result */
}

static int sym_order(const void *a, const void *b)
{
    const npl_sym *x = (const npl_sym *)a, *y = (const npl_sym *)b;
    if (x->line != y->line)
    {
        return x->line - y->line;
    }
    return x->col - y->col;
}

static int symbol_kind_number(const npl_sym *s)
{
    switch (s->kind)
    {
    case NPL_SYM_SUBR:
    case NPL_SYM_ENTRY:
        return 12; /* Function */
    case NPL_SYM_LABEL:
        return 6; /* Method: an entry point inside a SUBR */
    case NPL_SYM_SYMBOL:
        return 14; /* Constant */
    case NPL_SYM_FIELD:
        return 8; /* Field */
    default:
        return 13; /* Variable */
    }
}

static void write_line_range(sbuf *b, const document *d, int from_line, int to_line)
{
    long lines = count_lines(d), l2 = to_line > 0 ? to_line - 1 : lines - 1;
    if (l2 > lines - 1)
    {
        l2 = lines - 1;
    }
    sbuf_adds(b, "{\"start\":");
    write_position(b, d, from_line, 1);
    sbuf_addf(b, ",\"end\":{\"line\":%ld,\"character\":%ld}}", l2, line_length(d, l2));
}

static void write_symbol_node(sbuf *b, const document *d, const npl_sym *u)
{
    sbuf_adds(b, "{\"name\":");
    json_write_cstring(b, u->name);
    sbuf_addf(b, ",\"kind\":%d,\"detail\":", symbol_kind_number(u));
    json_write_cstring(b, sym_kind_name(u));
    sbuf_adds(b, ",\"range\":");
    write_name_range(b, d, u);
    sbuf_adds(b, ",\"selectionRange\":");
    write_name_range(b, d, u);
    sbuf_addc(b, '}');
}

/* textDocument/documentSymbol: the SUBRs as functions, with their labels, variables, constants and DISP names inside, and the
 * names outside any SUBR after them. */
static void do_document_symbol(npl_lsp *s, const json_value *id, const json_value *params,
                               npl_lsp_out *o)
{
    document *d = request_document(s, params);
    npl_result r;
    sbuf b;
    int first = 1;

    if (d == NULL)
    {
        reply_result(o, id, "null");
        return;
    }
    compile_document(d, &r);
    if (r.nsyms > 1)
    {
        qsort(r.syms, r.nsyms, sizeof r.syms[0], sym_order);
    }
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    for (size_t i = 0; i < r.nsyms; i++)
    {
        const npl_sym *u = &r.syms[i];
        int firstc = 1;
        if (u->kind != NPL_SYM_SUBR)
        {
            continue;
        }
        if (!first)
        {
            sbuf_addc(&b, ',');
        }
        first = 0;
        sbuf_adds(&b, "{\"name\":");
        if (u->name[0])
        {
            json_write_cstring(&b, u->name);
        }
        else
        {
            /* A SUBR with no name the compiler could take: "SUBR" alone (the moment it is typed, before the name), or a register,
             * a word of the language, a number or a string after it. The compiler keeps the body (as the real one does), so the
             * outline keeps it too, but under a name: the protocol does not allow an empty one, and VS Code then refuses the
             * WHOLE outline with "name must not be falsy" (seen by the owner 2026-11-02). */
            char label[48];
            snprintf(label, sizeof label, "SUBR (no name), line %d", u->line);
            json_write_cstring(&b, label);
        }
        sbuf_adds(&b, ",\"kind\":12,\"range\":");
        write_line_range(&b, d, u->line, u->end_line);
        sbuf_adds(&b, ",\"selectionRange\":");
        write_line_range(&b, d, u->line, u->line);
        sbuf_adds(&b, ",\"children\":[");
        /* the records are sorted by line: find the first one on the SUBR line and read on to its RBUS */
        size_t lo = 0, hi = r.nsyms;
        while (lo < hi)
        {
            size_t mid = lo + (hi - lo) / 2;
            if (r.syms[mid].line < u->line)
            {
                lo = mid + 1;
            }
            else
            {
                hi = mid;
            }
        }
        for (size_t k = lo; k < r.nsyms; k++)
        {
            const npl_sym *c = &r.syms[k];
            if (u->end_line && c->line > u->end_line)
            {
                break;
            }
            if (c->kind == NPL_SYM_SUBR || c->kind == NPL_SYM_ENTRY || c->routine[0] == 0 ||
                c->line == 0)
            {
                continue;
            }
            if (strcmp(c->routine, u->routine) != 0 || c->line < u->line)
            {
                continue;
            }
            if (c->kind == NPL_SYM_LABEL && !c->defined)
            {
                continue;
            }
            if (!firstc)
            {
                sbuf_addc(&b, ',');
            }
            firstc = 0;
            write_symbol_node(&b, d, c);
        }
        sbuf_adds(&b, "]}");
    }
    for (size_t i = 0; i < r.nsyms; i++)
    {
        const npl_sym *u = &r.syms[i];
        if (u->kind == NPL_SYM_SUBR || u->kind == NPL_SYM_ENTRY || u->routine[0] != 0 ||
            u->line == 0)
        {
            continue;
        }
        if (u->kind == NPL_SYM_LABEL && !u->defined)
        {
            continue;
        }
        if (!first)
        {
            sbuf_addc(&b, ',');
        }
        first = 0;
        write_symbol_node(&b, d, u);
    }
    sbuf_addc(&b, ']');
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    npl_result_free(&r);
}

/* textDocument/definition: the place where the name under the cursor was entered, cut to five characters the way the compiler
 * cuts it, so INTEGER and INTEG are one name. */
static void do_definition(npl_lsp *s, const json_value *id, const json_value *params,
                          npl_lsp_out *o)
{
    document *d = request_document(s, params);
    long line, character;
    char key[8];
    npl_result r;
    const npl_sym *def;
    sbuf b;

    if (d == NULL || !request_position(params, &line, &character) ||
        name_at(d, line, character, key, NULL, NULL) == 0)
    {
        reply_result(o, id, "null");
        return;
    }
    compile_document(d, &r);
    def = find_name(&r, key, (int)line + 1);
    if (def == NULL)
    {
        reply_result(o, id, "null");
        npl_result_free(&r);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"uri\":");
    json_write_cstring(&b, d->uri);
    sbuf_adds(&b, ",\"range\":");
    write_name_range(&b, d, def);
    sbuf_addc(&b, '}');
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    npl_result_free(&r);
}

/* The name tokens of the document as the compiler's lexer reads them (npl_tokens_json, class "name"; comments, strings and
 * MAC lines are no names), each with the record its key refers to on its line (find_name, the question definition asks).
 * Calls `each` for every token whose record is `def`. Returns 0 when the tokens could not be read. */
typedef void (*use_fn)(void *ctx, int line1, int col0, int end0);

static int each_use(const document *d, const npl_result *r, const npl_sym *def, use_fn each, void *ctx)
{
    char *tj = npl_tokens_json(d->text, d->len);
    json_value *t = tj ? json_parse(tj, strlen(tj), NULL, NULL) : NULL;
    size_t i;
    free(tj);
    if (t == NULL || t->type != JSON_ARRAY)
    {
        json_free(t);
        return 0;
    }
    for (i = 0; i < t->count; i++)
    {
        const json_value *k = t->items[i];
        const char *cls = json_str(json_get(k, "class"));
        long line, col, end;
        char key[8];
        size_t n;
        size_t ls;
        if (cls == NULL || strcmp(cls, "name") != 0 || !json_integer(json_get(k, "line"), &line) ||
            !json_integer(json_get(k, "col"), &col) || !json_integer(json_get(k, "end"), &end) || end <= col)
        {
            continue;
        }
        ls = line_start(d, line - 1);
        for (n = 0; n < 5 && n < (size_t)(end - col) && ls + (size_t)col + n < d->len; n++)
        {
            key[n] = (char)toupper((unsigned char)d->text[ls + (size_t)col + n]);
        }
        key[n] = 0;
        if (find_name(r, key, (int)line) == def)
        {
            each(ctx, (int)line, (int)col, (int)end);
        }
    }
    json_free(t);
    return 1;
}

/* SEMANTIC TOKENS. The legend (its order is the number sent for each token): MUST STAY IN STEP with semantic_type and
 * with do_initialize. */
static const char *const legend_types[] = {"keyword", "type", "variable", "number", "string", "operator", "macro", "property"};

/* The legend number of a class of npl_tokens_json, or -1 for a class not sent. */
static int semantic_type(const char *cls)
{
    if (strcmp(cls, "word:type") == 0)
    {
        return 1;
    }
    if (strncmp(cls, "word:", 5) == 0)
    {
        return 0; /* word:declaration, word:control, word:operator */
    }
    if (strcmp(cls, "name") == 0)
    {
        return 2;
    }
    if (strcmp(cls, "number") == 0 || strcmp(cls, "float") == 0)
    {
        return 3;
    }
    if (strcmp(cls, "string") == 0 || strcmp(cls, "quote") == 0)
    {
        return 4;
    }
    if (strcmp(cls, "operator") == 0)
    {
        return 5;
    }
    if (strcmp(cls, "command") == 0 || strcmp(cls, "commandArg") == 0 || strcmp(cls, "mac") == 0)
    {
        return 6;
    }
    if (strcmp(cls, "register") == 0)
    {
        return 7;
    }
    return -1;
}

/* textDocument/semanticTokens/full: the tokens of the compiler's own lexer (npl_tokens_json, the same classes the colouring
 * grammar is tested against), five numbers each: line and start relative to the token before, length, legend number, 0. A
 * token that runs to the end of its line (end -1) gets the rest of the line. A token over several lines is not made by the
 * lexer (each has one line). */
static void do_semantic_tokens(npl_lsp *s, const json_value *id, const json_value *params,
                               npl_lsp_out *o)
{
    document *d = request_document(s, params);
    char *tj;
    json_value *t;
    sbuf b;
    size_t i;
    long prev_line = 0, prev_col = 0;
    int n = 0;

    if (d == NULL)
    {
        reply_result(o, id, "null");
        return;
    }
    tj = npl_tokens_json(d->text, d->len);
    t = tj ? json_parse(tj, strlen(tj), NULL, NULL) : NULL;
    free(tj);
    if (t == NULL || t->type != JSON_ARRAY)
    {
        json_free(t);
        reply_error(o, id, ERR_INTERNAL, "the tokens of the document could not be read");
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"data\":[");
    for (i = 0; i < t->count; i++)
    {
        const json_value *k = t->items[i];
        const char *cls = json_str(json_get(k, "class"));
        long line, col, end, l0;
        int type;
        if (cls == NULL || (type = semantic_type(cls)) < 0 || !json_integer(json_get(k, "line"), &line) ||
            !json_integer(json_get(k, "col"), &col) || !json_integer(json_get(k, "end"), &end))
        {
            continue;
        }
        l0 = line - 1;
        if (end < 0)
        {
            end = line_length(d, l0);
        }
        if (end <= col)
        {
            continue;
        }
        sbuf_addf(&b, "%s%ld,%ld,%ld,%d,0", n++ ? "," : "", l0 - prev_line, l0 == prev_line ? col - prev_col : col,
                  end - col, type);
        prev_line = l0;
        prev_col = col;
    }
    sbuf_adds(&b, "]}");
    json_free(t);
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
}

typedef struct
{
    sbuf *b;
    const document *d;
    const char *new_name; /* rename: the text of every edit; NULL for references */
    int n;
} use_out;

static void write_use(void *ctx, int line1, int col0, int end0)
{
    use_out *u = ctx;
    if (u->n++)
    {
        sbuf_addc(u->b, ',');
    }
    if (u->new_name == NULL)
    {
        sbuf_adds(u->b, "{\"uri\":");
        json_write_cstring(u->b, u->d->uri);
        sbuf_adds(u->b, ",\"range\":");
    }
    else
    {
        sbuf_adds(u->b, "{\"range\":");
    }
    sbuf_addf(u->b, "{\"start\":{\"line\":%d,\"character\":%d},\"end\":{\"line\":%d,\"character\":%d}}", line1 - 1,
              col0, line1 - 1, end0);
    if (u->new_name != NULL)
    {
        sbuf_adds(u->b, ",\"newText\":");
        json_write_cstring(u->b, u->new_name);
    }
    sbuf_addc(u->b, '}');
}

/* textDocument/references: every name of the document that refers to the same record as the name under the cursor (the
 * record definition finds, cut to five characters, a name of the SUBR before a global one). Only the open document. */
static void do_references(npl_lsp *s, const json_value *id, const json_value *params,
                          npl_lsp_out *o)
{
    document *d = request_document(s, params);
    long line, character;
    char key[8];
    npl_result r;
    const npl_sym *def;
    sbuf b;
    use_out u;

    if (d == NULL || !request_position(params, &line, &character) ||
        name_at(d, line, character, key, NULL, NULL) == 0)
    {
        reply_result(o, id, "null");
        return;
    }
    compile_document(d, &r);
    def = find_name(&r, key, (int)line + 1);
    if (def == NULL)
    {
        reply_result(o, id, "[]");
        npl_result_free(&r);
        return;
    }
    sbuf_init(&b);
    sbuf_addc(&b, '[');
    u.b = &b;
    u.d = d;
    u.new_name = NULL;
    u.n = 0;
    if (!each_use(d, &r, def, write_use, &u))
    {
        sbuf_free(&b);
        npl_result_free(&r);
        reply_error(o, id, ERR_INTERNAL, "the tokens of the document could not be read");
        return;
    }
    sbuf_addc(&b, ']');
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    npl_result_free(&r);
}

static int find_word(const char *key, size_t len, npl_word *out);

/* textDocument/rename: the same names as references, each replaced by the new name. Refused (an error answer): a place
 * with no name the compiler entered; a new name that is not letters and digits starting with a letter, that is a reserved
 * word or a register of NPL, or whose first five letters (all the compiler keeps) are those of a name the compiler entered
 * already. */
static void do_rename(npl_lsp *s, const json_value *id, const json_value *params, npl_lsp_out *o)
{
    document *d = request_document(s, params);
    const char *nn = json_str(json_get(params, "newName"));
    long line, character;
    char key[8], nkey[8];
    npl_result r;
    const npl_sym *def;
    sbuf b;
    use_out u;
    size_t i, len;
    npl_word w;

    if (d == NULL || !request_position(params, &line, &character) ||
        name_at(d, line, character, key, NULL, NULL) == 0 || nn == NULL)
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "no name at this place");
        return;
    }
    len = strlen(nn);
    if (len == 0 || !isalpha((unsigned char)nn[0]))
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "a name of NPL starts with a letter");
        return;
    }
    for (i = 0; i < len; i++)
    {
        if (!isalnum((unsigned char)nn[i]))
        {
            reply_error(o, id, ERR_INVALID_PARAMS, "a name of NPL is letters and digits only");
            return;
        }
    }
    for (i = 0; i < 5 && i < len; i++)
    {
        nkey[i] = (char)toupper((unsigned char)nn[i]);
    }
    nkey[i] = 0;
    if (find_word(nkey, len, &w))
    {
        reply_error(o, id, ERR_INVALID_PARAMS, "the new name is a word of NPL");
        return;
    }
    for (i = 0; i < npl_register_count(); i++)
    {
        if (strcmp(npl_register_at(i), nkey) == 0)
        {
            reply_error(o, id, ERR_INVALID_PARAMS, "the new name is a register");
            return;
        }
    }
    compile_document(d, &r);
    def = find_name(&r, key, (int)line + 1);
    if (def == NULL)
    {
        npl_result_free(&r);
        reply_error(o, id, ERR_INVALID_PARAMS, "the compiler entered no such name");
        return;
    }
    for (i = 0; i < r.nsyms; i++)
    {
        if (strcmp(r.syms[i].name, nkey) == 0 && strcmp(nkey, key) != 0)
        {
            npl_result_free(&r);
            reply_error(o, id, ERR_INVALID_PARAMS,
                        "the first five letters of the new name are those of a name already entered");
            return;
        }
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"changes\":{");
    json_write_cstring(&b, d->uri);
    sbuf_adds(&b, ":[");
    u.b = &b;
    u.d = d;
    u.new_name = nn;
    u.n = 0;
    if (!each_use(d, &r, def, write_use, &u))
    {
        sbuf_free(&b);
        npl_result_free(&r);
        reply_error(o, id, ERR_INTERNAL, "the tokens of the document could not be read");
        return;
    }
    sbuf_adds(&b, "]}}");
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    npl_result_free(&r);
}

/* A reserved word of NPL whose first five letters are `key` (a word of five letters or more matches every longer name that
 * starts with it, a shorter word only the whole name). */
static int find_word(const char *key, size_t len, npl_word *out)
{
    for (size_t i = 0, n = npl_word_count(); i < n; i++)
    {
        size_t wl;
        npl_word_at(i, out);
        wl = strlen(out->text);
        if (wl >= 5 ? strncmp(out->text, key, 5) == 0 : (len == wl && strcmp(out->text, key) == 0))
        {
            return 1;
        }
    }
    return 0;
}

/* textDocument/hover: for a name of the program its kind, its declaration line and the name the compiler uses; for a word of
 * NPL its class. */
static void do_hover(npl_lsp *s, const json_value *id, const json_value *params, npl_lsp_out *o)
{
    document *d = request_document(s, params);
    long line, character;
    char key[8];
    size_t len, from = 0, to = 0;
    npl_result r;
    const npl_sym *def;
    npl_word w;
    sbuf b, md;

    if (d == NULL || !request_position(params, &line, &character) ||
        (len = name_at(d, line, character, key, &from, &to)) == 0)
    {
        reply_result(o, id, "null");
        return;
    }
    sbuf_init(&md);
    compile_document(d, &r);
    def = find_name(&r, key, (int)line + 1);
    if (def != NULL)
    {
        size_t ls = line_start(d, def->line - 1), le = ls;
        while (le < d->len && d->text[le] != '\n' && d->text[le] != '\r')
        {
            le++;
        }
        while (ls < le && (d->text[ls] == ' ' || d->text[ls] == '\t'))
        {
            ls++;
        }
        sbuf_addf(&md, "**%s** - %s", def->name, sym_kind_name(def));
        if (def->kind == NPL_SYM_SYMBOL)
        {
            sbuf_addf(&md, " = %ld", def->value);
        }
        sbuf_adds(&md, "\n\n```npl\n");
        sbuf_add(&md, d->text + ls, le - ls);
        sbuf_adds(&md, "\n```\n");
        if (len > 5)
        {
            sbuf_addf(&md,
                      "\nThe compiler reads only the first five characters of a name: this one is "
                      "`%s`.\n",
                      key);
        }
        if (npl_is_mac_word(key))
        {
            sbuf_addf(
                &md, "\n`%s` is also a word of MAC: in the MAC text the name is written `,%.4s`.\n",
                key, key);
        }
    }
    else if (find_word(key, len, &w))
    {
        sbuf_addf(&md, "**%s** - NPL word (%s)\n", w.text, w.cls[0] ? w.cls : "word");
    }
    else
    {
        for (size_t i = 0, n = npl_register_count(); i < n; i++)
        {
            if (strcmp(npl_register_at(i), key) == 0)
            {
                sbuf_addf(&md, "**%s** - register\n", key);
                break;
            }
        }
    }
    if (md.failed || md.len == 0)
    {
        reply_result(o, id, "null");
        sbuf_free(&md);
        npl_result_free(&r);
        return;
    }
    sbuf_init(&b);
    sbuf_adds(&b, "{\"contents\":{\"kind\":\"markdown\",\"value\":");
    json_write_string(&b, md.data, md.len);
    sbuf_addf(&b,
              "},\"range\":{\"start\":{\"line\":%ld,\"character\":%lu},\"end\":{\"line\":%ld,"
              "\"character\":%lu}}}",
              line, (unsigned long)from, line, (unsigned long)to);
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    sbuf_free(&md);
    npl_result_free(&r);
}

/* textDocument/completion: the words and registers of NPL and the names the compiler entered that are visible at the cursor.
 * The editor filters by what has been typed. */
static void do_completion(npl_lsp *s, const json_value *id, const json_value *params,
                          npl_lsp_out *o)
{
    document *d = request_document(s, params);
    long line = 0, character = 0;
    npl_result r;
    const npl_sym *in;
    sbuf b;

    if (d == NULL || !request_position(params, &line, &character))
    {
        reply_result(o, id, "null");
        return;
    }
    compile_document(d, &r);
    in = subr_at(&r, (int)line + 1);
    sbuf_init(&b);
    sbuf_adds(&b, "{\"isIncomplete\":false,\"items\":[");
    for (size_t i = 0, n = npl_word_count(); i < n; i++)
    {
        npl_word w;
        npl_word_at(i, &w);
        if (i)
        {
            sbuf_addc(&b, ',');
        }
        sbuf_adds(&b, "{\"label\":");
        json_write_cstring(&b, w.text);
        sbuf_adds(&b, ",\"kind\":14,\"detail\":");
        json_write_cstring(&b, w.cls[0] ? w.cls : "word");
        sbuf_addc(&b, '}');
    }
    for (size_t i = 0, n = npl_register_count(); i < n; i++)
    {
        sbuf_addc(&b, ',');
        sbuf_adds(&b, "{\"label\":");
        json_write_cstring(&b, npl_register_at(i));
        sbuf_adds(&b, ",\"kind\":12,\"detail\":\"register\"}");
    }
    for (size_t i = 0; i < r.nsyms; i++)
    {
        const npl_sym *u = &r.syms[i];
        int dup = 0, kind;
        if (u->line == 0 || !visible(u, in) || (u->kind == NPL_SYM_LABEL && !u->defined))
        {
            continue;
        }
        for (size_t k = 0; k < i && !dup; k++)
        {
            if (!strcmp(r.syms[k].name, u->name) && visible(&r.syms[k], in) && r.syms[k].line != 0)
            {
                dup = 1;
            }
        }
        if (dup)
        {
            continue;
        }
        kind = u->kind == NPL_SYM_ENTRY    ? 3
               : u->kind == NPL_SYM_LABEL  ? 18
               : u->kind == NPL_SYM_SYMBOL ? 21
               : u->kind == NPL_SYM_FIELD  ? 5
                                           : 6;
        sbuf_addc(&b, ',');
        sbuf_adds(&b, "{\"label\":");
        json_write_cstring(&b, u->name);
        sbuf_addf(&b, ",\"kind\":%d,\"detail\":", kind);
        json_write_cstring(&b, sym_kind_name(u));
        sbuf_addc(&b, '}');
    }
    sbuf_adds(&b, "]}");
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    npl_result_free(&r);
}

/* ---- the messages ------------------------------------------------------------------ */

static void do_initialize(npl_lsp *s, const json_value *id, npl_lsp_out *o)
{
    /* textDocumentSync.change = 1 is TextDocumentSyncKind.Full: every change brings the whole text.
     * MUST STAY IN STEP: what is offered here and what npl_lsp_handle answers. A capability added here without its branch
     * there makes the editor ask for something that gets MethodNotFound; do_did_change refuses a change with a range
     * because of the 1. */
    sbuf b;
    size_t i;
    sbuf_init(&b);
    sbuf_adds(&b, "{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,\"change\":1},"
                  "\"documentSymbolProvider\":true,\"definitionProvider\":true,\"hoverProvider\":true,"
                  "\"referencesProvider\":true,\"renameProvider\":true,"
                  "\"completionProvider\":{\"triggerCharacters\":[]},"
                  "\"semanticTokensProvider\":{\"legend\":{\"tokenTypes\":[");
    for (i = 0; i < sizeof legend_types / sizeof legend_types[0]; i++)
    {
        if (i)
        {
            sbuf_addc(&b, ',');
        }
        json_write_cstring(&b, legend_types[i]);
    }
    sbuf_adds(&b, "],\"tokenModifiers\":[]},\"full\":true}},"
                  "\"serverInfo\":{\"name\":\"" SERVER_NAME "\",\"version\":\"" SERVER_VERSION "\"}}");
    reply_result(o, id, b.failed ? "null" : b.data);
    sbuf_free(&b);
    s->initialized = 1;
}

static void do_did_open(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *text = json_get(td, "text");
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;

    if (uri == NULL || text == NULL || text->type != JSON_STRING)
    {
        log_error(
            o, SERVER_NAME
            ": textDocument/didOpen without textDocument.uri or textDocument.text was ignored");
        return;
    }
    (void)json_integer(json_get(td, "version"),
                       &version); /* (void): no version number leaves `version` at 0 */
    d = set_document(s, uri, text->string, text->string_len, version);
    if (d == NULL)
    {
        log_error(o, SERVER_NAME ": out of memory while opening a document");
        return;
    }
    publish_diagnostics(d, o);
}

static void do_did_change(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const json_value *td = json_get(params, "textDocument");
    const json_value *changes = json_get(params, "contentChanges");
    const json_value *whole = NULL;
    const char *uri = json_str(json_get(td, "uri"));
    long version = 0;
    document *d;

    if (uri == NULL || changes == NULL || changes->type != JSON_ARRAY)
    {
        log_error(
            o, SERVER_NAME
            ": textDocument/didChange without textDocument.uri or contentChanges was ignored");
        return;
    }
    if (find_document(s, uri) == NULL)
    {
        log_error(o, SERVER_NAME
                  ": textDocument/didChange for a document that is not open was ignored");
        return;
    }
    /* This server asked for whole-document changes: each entry is {"text": ...} and the last one is the document. An entry
     * with a "range" is a change to a part, which was not asked for; the document is then left as it is, and the editor is
     * told, because the text here would no longer be the text there. */
    for (size_t i = 0; i < changes->count; i++)
    {
        const json_value *c = changes->items[i];
        const json_value *t = json_get(c, "text");
        if (json_get(c, "range") != NULL || t == NULL || t->type != JSON_STRING)
        {
            log_error(
                o, SERVER_NAME
                ": textDocument/didChange with a change that is not the whole text was ignored "
                "(the server asks for whole-document changes)");
            return;
        }
        whole = t;
    }
    if (whole == NULL)
    {
        return; /* an empty list: nothing changed */
    }
    (void)json_integer(json_get(td, "version"),
                       &version); /* (void): no version number leaves `version` at 0 */
    d = set_document(s, uri, whole->string, whole->string_len, version);
    if (d == NULL)
    {
        log_error(o, SERVER_NAME ": out of memory while changing a document");
        return;
    }
    publish_diagnostics(d, o);
}

static void do_did_close(npl_lsp *s, const json_value *params, npl_lsp_out *o)
{
    const char *uri = json_str(json_get(json_get(params, "textDocument"), "uri"));
    document *d;
    sbuf b;

    if (uri == NULL)
    {
        log_error(o, SERVER_NAME ": textDocument/didClose without textDocument.uri was ignored");
        return;
    }
    d = find_document(s, uri);
    if (d == NULL)
    {
        return;
    }
    /* Take the diagnostics of the closed document off the editor's list. */
    sbuf_init(&b);
    sbuf_adds(
        &b,
        "{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{\"uri\":");
    json_write_cstring(&b, uri);
    sbuf_adds(&b, ",\"diagnostics\":[]}}");
    out_take(o, &b);
    close_document(s, d);
}

/* ---- the server -------------------------------------------------------------------- */

npl_lsp *npl_lsp_new(void)
{
    return (npl_lsp *)calloc(1, sizeof(npl_lsp));
}

void npl_lsp_free(npl_lsp *s)
{
    if (s == NULL)
    {
        return;
    }
    for (size_t i = 0; i < s->ndocs; i++)
    {
        free_document(&s->docs[i]);
    }
    free(s->docs);
    free(s);
}

int npl_lsp_wants_exit(const npl_lsp *s, int *status)
{
    if (status != NULL)
    {
        *status = s->exit_status;
    }
    return s->exit;
}

void npl_lsp_bad_frame(npl_lsp *s, const char *error, npl_lsp_out *out)
{
    sbuf m;
    (void)s;
    sbuf_init(&m);
    sbuf_addf(&m, "Parse error: %s", error);
    reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
    sbuf_free(&m);
}

void npl_lsp_handle(npl_lsp *s, const char *message, size_t len, npl_lsp_out *out)
{
    const char *why = NULL, *method;
    size_t at = 0;
    json_value *msg = json_parse(message, len, &why, &at);
    const json_value *id, *params;
    int is_request;
    sbuf m;

    sbuf_init(&m);
    if (msg == NULL)
    {
        sbuf_addf(&m, "Parse error: %s (at byte %lu)", why, (unsigned long)at);
        reply_error(out, NULL, ERR_PARSE, m.failed ? "Parse error" : m.data);
        goto done;
    }
    if (msg->type != JSON_OBJECT)
    {
        /* An array would be a JSON-RPC batch; the Language Server Protocol has none. */
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: a message must be a JSON object");
        goto done;
    }
    id = json_get(msg, "id");
    if (id != NULL && id->type != JSON_NUMBER && id->type != JSON_STRING)
    {
        reply_error(out, NULL, ERR_INVALID_REQUEST,
                    "Invalid Request: the id must be a number or a string");
        goto done;
    }
    method = json_str(json_get(msg, "method"));
    if (method == NULL)
    {
        /* With "result" or "error" it is the answer to a request of ours. This server sends no requests, so there is
         * nothing to match it with: it is dropped. */
        if (json_get(msg, "result") == NULL && json_get(msg, "error") == NULL)
        {
            reply_error(out, id, ERR_INVALID_REQUEST, "Invalid Request: the message has no method");
        }
        goto done;
    }
    is_request = id != NULL;
    params = json_get(msg, "params");

    /* exit ends the server at any time (LSP 3.17, "Exit Notification"): status 0 if shutdown came before it, 1 if not.
     * ORDER MATTERS: this test stands before the "not initialized" and "shut down" tests below, because exit must work in
     * both of those states. */
    if (strcmp(method, "exit") == 0)
    {
        s->exit = 1;
        s->exit_status = s->shutdown ? 0 : 1;
        goto done;
    }
    if (!s->initialized)
    {
        /* Before initialize: a request gets ServerNotInitialized, a notification is dropped (LSP 3.17, "Initialize
         * Request"). */
        if (strcmp(method, "initialize") == 0 && is_request)
        {
            do_initialize(s, id, out);
        }
        else if (is_request)
        {
            reply_error(out, id, ERR_NOT_INITIALIZED, "the server has not been initialized");
        }
        goto done;
    }
    if (s->shutdown)
    {
        /* After shutdown: a request gets InvalidRequest, a notification is dropped (LSP 3.17, "Shutdown Request"). */
        if (is_request)
        {
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: the server has been shut down");
        }
        goto done;
    }

    if (strcmp(method, "initialize") == 0)
    {
        if (is_request)
        {
            reply_error(out, id, ERR_INVALID_REQUEST,
                        "Invalid Request: initialize was sent before");
        }
    }
    else if (strcmp(method, "shutdown") == 0)
    {
        if (is_request)
        {
            s->shutdown = 1;
            reply_result(out, id, "null");
        }
    }
    else if (strcmp(method, "textDocument/didOpen") == 0)
    {
        do_did_open(s, params, out);
    }
    else if (strcmp(method, "textDocument/didChange") == 0)
    {
        do_did_change(s, params, out);
    }
    else if (strcmp(method, "textDocument/didClose") == 0)
    {
        do_did_close(s, params, out);
    }
    else if (strcmp(method, "textDocument/documentSymbol") == 0 && is_request)
    {
        do_document_symbol(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/definition") == 0 && is_request)
    {
        do_definition(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/hover") == 0 && is_request)
    {
        do_hover(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/semanticTokens/full") == 0 && is_request)
    {
        do_semantic_tokens(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/references") == 0 && is_request)
    {
        do_references(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/rename") == 0 && is_request)
    {
        do_rename(s, id, params, out);
    }
    else if (strcmp(method, "textDocument/completion") == 0 && is_request)
    {
        do_completion(s, id, params, out);
    }
    else if (is_request)
    {
        sbuf_addf(&m, "Method not found: %s", method);
        reply_error(out, id, ERR_METHOD_NOT_FOUND, m.failed ? "Method not found" : m.data);
    }
    /* Any other notification (initialized, $/cancelRequest, textDocument/didSave, ones this server does not know) needs no
     * answer and gets none. */

done:
    sbuf_free(&m);
    json_free(msg);
}

/* ---- The editor mode of the npl program: npl --lsp --------------------------------------------------------------
 *
 * Reads frames from standard input and writes frames to standard output until the editor says "exit" or the input
 * ends. The frame reader is frame.h (src/planc/lsp), shared with the PLANC server; everything else is npl_lsp_handle above.
 *
 * RULE: no printf to standard output anywhere in the server or in what it calls (the compiler library included). One
 * stray line there breaks the frame count and the editor loses the connection. Messages for a person go to standard
 * error, or to the editor as window/logMessage (log_error above). */
#include "frame.h"
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static int serve_read_stdin(void *user)
{
    int c = getc((FILE *)user);
    return c == EOF ? -1 : c;
}

/* Writes each message as one frame and empties the list. Returns 0 if the output cannot be written any more (the
 * editor has gone). */
static int serve_send_all(npl_lsp_out *out)
{
    int ok = 1;
    for (size_t i = 0; i < out->n; i++)
    {
        size_t n = strlen(out->v[i]);
        if (fprintf(stdout, "Content-Length: %lu\r\n\r\n", (unsigned long)n) < 0 ||
            fwrite(out->v[i], 1, n, stdout) != n)
        {
            ok = 0;
        }
    }
    if (fflush(stdout) != 0)
    {
        ok = 0;
    }
    npl_lsp_out_free(out);
    return ok;
}

int npl_lsp_serve(void)
{
    npl_lsp *server = npl_lsp_new();
    npl_lsp_out out;
    int status = 1; /* the input ending without "exit" is not a clean end */

    if (server == NULL)
    {
        fputs("npl --lsp: out of memory\n", stderr);
        return 1;
    }
#ifdef _WIN32
    /* Text mode would turn LF into CR LF on the way out and stop at a Ctrl-Z on the way in; the frames are counted in
     * bytes. */
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    npl_lsp_out_init(&out);
    for (;;)
    {
        char *body = NULL;
        size_t len = 0;
        const char *error = NULL;
        int got = lsp_read_frame(serve_read_stdin, stdin, &body, &len, &error);

        if (got == LSP_FRAME_END)
        {
            break;
        }
        if (got == LSP_FRAME_BAD)
        {
            npl_lsp_bad_frame(server, error, &out);
        }
        else
        {
            npl_lsp_handle(server, body, len, &out);
        }
        free(body);
        if (!serve_send_all(&out))
        {
            break;
        }
        if (npl_lsp_wants_exit(server, &status))
        {
            break;
        }
    }
    npl_lsp_out_free(&out);
    npl_lsp_free(server);
    return status;
}
