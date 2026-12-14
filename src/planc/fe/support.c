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
    if (!p)
    {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    return p;
}

/* realloc through a temporary: the result is checked before it replaces the old pointer. */
static void *must_realloc(void *old, size_t n)
{
    void *tmp = realloc(old, n);
    return must(tmp);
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
    {
        memcpy(s->text, text, len);
    }
    s->text[len] = 0;
    s->len = len;
    return s;
}

void planc_source_free(planc_source *src)
{
    if (!src)
    {
        return;
    }
    free(src->name);
    free(src->text);
    free(src);
}

const char *planc_source_name(const planc_source *src)
{
    return src->name;
}

/* ---- memory ----------------------------------------------------------------------- */

void *fe_alloc(planc_result *res, size_t n)
{
    fe_block *b = res->blocks;
    void *p;
    n = (n + 7u) & ~(size_t)7u;
    if (!b || b->cap - b->used < n)
    {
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
    {
        memcpy(p, s, n);
    }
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
    if (b->n == b->cap)
    {
        b->cap = b->cap ? b->cap * 2 : 32;
        b->p = must_realloc(b->p, b->cap);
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
    if (res->ntokens == res->captokens)
    {
        res->captokens = res->captokens ? res->captokens * 2 : 256;
        res->tokens = must_realloc(res->tokens, res->captokens * sizeof *res->tokens);
    }
    res->tokens[res->ntokens++] = *t;
}

/* Insertion sort on the source offset, from index `from` on: the list is already in order
 * except for a comment that sits inside a string or after a continuation mark, so this is
 * close to one pass. */
/* (Such a comment is pushed by the character reader while the string or the joined
 * statement is still being read - probe LEX20, a '%' inside a string - so its token comes
 * before the token it lies inside. Only one source is sorted at a time: `from` is the
 * first token of that source.) */
void fe_sort_tokens(planc_result *res, size_t from)
{
    size_t i;
    for (i = from + 1; i < res->ntokens; i++)
    {
        planc_token t = res->tokens[i];
        size_t j = i;
        while (j > from && res->tokens[j - 1].offset > t.offset)
        {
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
    if (res->ndiags == res->capdiags)
    {
        res->capdiags = res->capdiags ? res->capdiags * 2 : 32;
        res->diags = must_realloc(res->diags, res->capdiags * sizeof *res->diags);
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
    res->diag_file = must_realloc(res->diag_file, res->ndiags * sizeof *res->diag_file);
    res->diag_file[res->ndiags - 1] = at->file;
    res->diag_lex = must_realloc(res->diag_lex, res->ndiags * sizeof *res->diag_lex);
    res->diag_lex[res->ndiags - 1] = res->lexing > 0;
}

int fe_add_file(planc_result *res, const planc_source *src)
{
    res->files = must_realloc(res->files, (res->nfiles + 1) * sizeof *res->files);
    res->files[res->nfiles] = src;
    res->file_is_macro = must_realloc(res->file_is_macro, res->nfiles + 1);
    res->file_is_macro[res->nfiles] = 0;
    return (int)res->nfiles++;
}

/* As fe_add_file, for the text a macro call stands for: it has a file number of its own
 * (its tokens carry it) but it is no file on the host, so planc_file_name gives NULL. */
int fe_add_macro_text(planc_result *res, const planc_source *src)
{
    int file = fe_add_file(res, src);
    res->file_is_macro[file] = 1;
    return file;
}

const char *planc_file_name(const planc_result *res, uint16_t file)
{
    if (res == NULL || file >= res->nfiles || res->file_is_macro[file])
    {
        return NULL;
    }
    return res->files[file]->name;
}

void fe_refuse(planc_result *res, const planc_token *at, const char *what)
{
    fe_refusal *r = fe_alloc(res, sizeof *r);
    r->next = NULL;
    r->at = *at;
    r->what = fe_strndup(res, what, strlen(what));
    if (res->refused_last)
    {
        res->refused_last->next = r;
    }
    else
    {
        res->refused = r;
    }
    res->refused_last = r;
}

void fe_keep(planc_result *res, void *block)
{
    res->kept = must_realloc(res->kept, (res->nkept + 1) * sizeof *res->kept);
    res->kept[res->nkept++] = block;
}

/* ---- $INCLUDE names ---------------------------------------------------------------- */

static char include_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
}

int planc_include_split(const char *written, char *user, size_t user_cap, char *file,
                        size_t file_cap)
{
    size_t n = 0;
    int has_type = 0;

    if (user_cap == 0 || file_cap < 6)
    {
        return 0;
    }
    user[0] = 0;
    if (written[0] == '(')
    {
        const char *close = strchr(written, ')');
        if (close)
        {
            size_t k = 0;
            const char *c;
            for (c = written + 1; c < close; c++)
            {
                if (k + 1 >= user_cap)
                {
                    return 0;
                }
                user[k++] = include_upper(*c);
            }
            user[k] = 0;
            written = close + 1;
        }
    }
    for (; *written; written++)
    {
        if (n + 6 >= file_cap) /* room for ".SYMB" and the NUL */
        {
            return 0;
        }
        if (*written == ':')
        {
            file[n++] = '.';
            has_type = 1;
        }
        else
        {
            file[n++] = include_upper(*written);
        }
    }
    file[n] = 0;
    if (!has_type)
    {
        memcpy(file + n, ".SYMB", 6); /* the default file type, RM 10695 */
    }
    return 1;
}

planc_source *planc_include_find(const char *written, const char *const *dirs, size_t ndirs,
                                 planc_read_file_fn read, void *ctx, char *found_path,
                                 size_t found_cap)
{
    char user[64];
    char file[300];
    int pass;
    size_t d;

    if (!read || !planc_include_split(written, user, sizeof user, file, sizeof file))
    {
        return NULL;
    }
    for (pass = 0; pass < 2; pass++)
    {
        /* the directory inside DIR that is tried in this pass: see planc.h */
        const char *sub = user[0] ? (pass == 0 ? user : "") : (pass == 0 ? "" : "SYSTEM");
        for (d = 0; d < ndirs; d++)
        {
            size_t need = strlen(dirs[d]) + strlen(sub) + strlen(file) + 3;
            size_t len = 0;
            char *path = malloc(need);
            char *text;
            planc_source *src;
            if (!path)
            {
                return NULL;
            }
            if (sub[0])
            {
                snprintf(path, need, "%s/%s/%s", dirs[d], sub, file);
            }
            else
            {
                snprintf(path, need, "%s/%s", dirs[d], file);
            }
            text = read(ctx, path, &len);
            if (!text)
            {
                free(path);
                continue;
            }
            src = planc_source_from_buffer(path, text, len);
            if (found_path && found_cap)
            {
                snprintf(found_path, found_cap, "%s", path);
            }
            free(text);
            free(path);
            return src;
        }
    }
    return NULL;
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
 * the lexer's messages are fitted in by their place.
 *
 * This order is what tests/unit/test_diag_text.c compares with the real compiler's .diag
 * files, message for message. A change here shows up there for every probe.
 *
 * Messages of our own (from_compiler = 0) are ordered with the rest; the comparison skips
 * them. */
static void order_diagnostics(planc_result *res)
{
    size_t *key;
    size_t i;
    size_t j;
    size_t parser_key = 0;
    size_t quiet_key;
    size_t kept = 0;
    if (res->ndiags < 2 && !res->quiet)
    {
        return;
    }
    key = must(malloc((res->ndiags + 1) * sizeof *key));
    for (i = 0; i < res->ndiags; i++)
    {
        key[i] = res->ntokens;
        for (j = 0; j < res->ntokens; j++)
        {
            if (res->tokens[j].file == res->diag_file[i] &&
                res->tokens[j].offset >= res->diags[i].offset)
            {
                key[i] = j;
                break;
            }
        }
        if (!res->diag_lex[i])
        {
            if (key[i] < parser_key)
            {
                key[i] = parser_key;
            }
            parser_key = key[i];
        }
    }
    if (res->quiet)
    {
        /* The compile was left (parse.c, leave_compile): an error chain went past the
         * module's catcher, and PLANC-500 G prints nothing after the message that did it
         * (in a routine body the fourth ILLEGAL CHARACTER in a row: probes LEX48, LEX65,
         * LEX66; docs/measurements/recovery-2026-10-15.md). Taken out: every message made
         * after that moment, and every message the lexer had already made for text that
         * is read later than the token that did it. Both an error and a WARNING made
         * later go: nothing at all is reported.
         *
         * It looks like a fault of that compiler, not a rule of the language. The owner
         * decided on 2026-10-12 (PLAN.md, "Decided by Ronny", item 2): the COMPILER gives
         * up the same way by default, the tools do not (planc_options.
         * max_chained_illegal_characters: 0 in the linter and the language server).
         *
         * Not built: after it has gone quiet the real compiler still prints ILLEGAL
         * MODULE TERMINATION when its next command arrives (that line is in the oracle's
         * compile.log, not in the .diag files). */
        quiet_key = res->ntokens;
        for (j = 0; j < res->ntokens; j++)
        {
            if (res->tokens[j].file == res->quiet_file &&
                res->tokens[j].offset >= res->quiet_offset)
            {
                quiet_key = j;
                break;
            }
        }
        for (i = 0; i < res->ndiags; i++)
        {
            if (i >= res->quiet_ndiags || (res->diag_lex[i] && key[i] > quiet_key))
            {
                continue;
            }
            res->diags[kept] = res->diags[i];
            res->diag_file[kept] = res->diag_file[i];
            res->diag_lex[kept] = res->diag_lex[i];
            key[kept] = key[i];
            kept++;
        }
        res->ndiags = kept;
    }
    for (i = 1; i < res->ndiags; i++)
    {
        planc_diag d = res->diags[i];
        size_t k = key[i];
        j = i;
        while (j > 0 && key[j - 1] > k)
        {
            res->diags[j] = res->diags[j - 1];
            key[j] = key[j - 1];
            j--;
        }
        res->diags[j] = d;
        key[j] = k;
    }
    free(key);
}

/* ---- symbols for the tools ---------------------------------------------------------- */

/* A piece of a source as one line: the parity bit taken off every character, every run of
 * blanks, tabs and line ends made one blank, none at either end. `first_line`: stop at
 * the first line end. */
/* (The parity bit is taken off as raw_at() in lexer.c does it; the two must agree, or a
 * name shown by a tool differs from the name the compiler knows.) */
static const char *source_piece(planc_result *res, uint16_t file, uint32_t offset, uint32_t length,
                                int first_line)
{
    const planc_source *src = file < res->nfiles ? res->files[file] : NULL;
    char *out;
    uint32_t i;
    uint32_t n = 0;
    int gap = 0;

    if (!src || offset > src->len)
    {
        return "";
    }
    if (length > src->len - offset)
    {
        length = (uint32_t)(src->len - offset);
    }
    out = fe_alloc(res, (size_t)length + 1);
    for (i = 0; i < length; i++)
    {
        char c = (char)(src->text[offset + i] & 0x7F);
        if (first_line && (c == '\r' || c == '\n'))
        {
            break;
        }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {
            gap = n > 0;
            continue;
        }
        if (gap)
        {
            out[n++] = ' ';
        }
        gap = 0;
        out[n++] = c;
    }
    out[n] = 0;
    return out;
}

void fe_symbols_finish(planc_result *res)
{
    size_t i;
    size_t k;

    for (i = 0; i < res->nsymrecs; i++)
    {
        fe_symrec *r = &res->symrecs[i];
        planc_symbol_info *s = &r->info;

        s->file_name = r->info.file < res->nfiles ? res->files[r->info.file]->name : "";
        if (s->kind == PLANC_SYM_MACRO)
        {
            s->name = r->sym ? r->sym->name : "";
        }
        else
        {
            s->name = source_piece(res, s->file, s->name_offset, s->name_length, 0);
        }
        if (r->block || s->kind == PLANC_SYM_MACRO)
        {
            s->type_text = source_piece(res, s->file, s->decl_offset, r->head_length, 0);
        }
        else if (s->kind == PLANC_SYM_PARAMETER || s->kind == PLANC_SYM_ENUM_VALUE)
        {
            /* the heading, or the TYPE statement, it stands in: made before it, so its
             * text is there already */
            s->type_text = s->parent >= 0 && (size_t)s->parent < i
                               ? res->symrecs[s->parent].info.type_text
                               : s->name;
        }
        else
        {
            /* a TYPE with a body over several lines (a record) is shown by its first
             * line */
            s->type_text = source_piece(res, s->file, s->decl_offset, s->decl_length,
                                        s->kind == PLANC_SYM_TYPE);
        }
        /* named in an EXPORT of the module it stands in */
        for (k = 0; k < res->nexports; k++)
        {
            if (res->exports[k].module >= 0 && res->exports[k].module == s->parent &&
                s->kind != PLANC_SYM_PARAMETER && strcmp(res->exports[k].key, r->key) == 0)
            {
                s->exported = 1;
                if (!s->alias)
                {
                    s->alias = res->exports[k].alias;
                }
            }
        }
    }
}

size_t planc_symbol_count(const planc_result *res)
{
    return res->nsymrecs;
}

int planc_symbol_get(const planc_result *res, size_t index, planc_symbol_info *out)
{
    if (index >= res->nsymrecs)
    {
        return 0;
    }
    *out = res->symrecs[index].info;
    return 1;
}

int32_t planc_symbol_at(const planc_result *res, uint16_t file, uint32_t offset)
{
    size_t i;
    size_t k;

    for (i = res->nbinds; i > 0; i--)
    {
        const fe_bind *b = &res->binds[i - 1];
        const fe_sym *y = b->sym;
        if (b->file != file || offset < b->offset || offset >= b->offset + b->length)
        {
            continue;
        }
        if (!y)
        {
            /* a name in an EXPORT list: the declaration of that name in the same module;
             * the real one if it was predeclared too */
            const fe_export *x = b->export_id ? &res->exports[b->export_id - 1] : NULL;
            int32_t found = -1;
            for (k = 0; x && k < res->nsymrecs; k++)
            {
                const fe_symrec *r = &res->symrecs[k];
                if (r->info.parent == x->module && r->info.kind != PLANC_SYM_PARAMETER &&
                    strcmp(r->key, x->key) == 0 && (found < 0 || !r->info.predeclared))
                {
                    found = (int32_t)k;
                }
            }
            return found;
        }
        /* a component named alone inside USING stands for the component itself */
        if (y->kind == SY_USING && y->using_field)
        {
            y = y->using_field;
        }
        return y->decl_id ? (int32_t)y->decl_id - 1 : -1;
    }
    return -1;
}

/* planc.h: the components of a record type, as indexes for planc_symbol_get, in the order
 * of the record's chain (layout order; a variant has the components of its base record
 * first, RM 5267-5290 - they are copies that keep the number of the base's entry). A
 * component without an entry of its own is left out. Gives the number there are; writes
 * at most `cap`. */
static size_t record_components(const fe_type *rec, int32_t *out, size_t cap)
{
    const fe_sym *f;
    size_t n = 0;
    for (f = rec ? rec->fields : NULL; f; f = f->next)
    {
        if (!f->decl_id)
        {
            continue;
        }
        if (n < cap && out)
        {
            out[n] = (int32_t)f->decl_id - 1;
        }
        n++;
    }
    return n;
}

size_t planc_record_components(const planc_result *res, size_t index, int32_t *out, size_t cap)
{
    const fe_type *t;
    int guard = 64;

    if (index >= res->nsymrecs || !res->symrecs[index].sym)
    {
        return 0;
    }
    t = res->symrecs[index].sym->type;
    /* a pointer is followed without a mark (RM 5343-5349); an element of an array of
     * records has the record's components (RM 5209-5223) */
    while (t && (t->kind == TY_POINTER || t->kind == TY_ARRAY) && guard-- > 0)
    {
        t = t->base;
    }
    if (!t || t->kind != TY_RECORD)
    {
        return 0;
    }
    return record_components(t, out, cap);
}

size_t planc_using_components(const planc_result *res, uint16_t file, uint32_t offset, int32_t *out,
                              size_t cap)
{
    size_t i;
    size_t n = 0;
    for (i = 0; i < res->nusings; i++)
    {
        const fe_using *u = &res->usings[i];
        if (u->file != file || u->end <= u->start || offset < u->start || offset > u->end)
        {
            continue;
        }
        n += record_components(u->rec, out ? out + (n < cap ? n : cap) : NULL,
                               n < cap ? cap - n : 0);
    }
    return n;
}

planc_result *planc_analyse(const planc_source *src, const planc_options *opt)
{
    planc_result *res = must(calloc(1, sizeof *res));
    res->src = src;
    if (opt)
    {
        res->opt = *opt;
    }
    /* The order matters. The whole file is cut into tokens first; the parser then works
     * on the token list and puts the tokens of included files and of macro calls into it
     * as it meets them (directives.inc, macros.inc); the messages are put in order last,
     * when the token list is final, because their order is the order of that list. */
    fe_add_file(res, src);
    fe_lex(res, src, 0, 0);
    if (!res->opt.lexer_only)
    {
        fe_parse(res);
        fe_symbols_finish(res);
    }
    order_diagnostics(res);
    return res;
}

const planc_token *planc_tokens(const planc_result *res, size_t *count)
{
    if (count)
    {
        *count = res->ntokens;
    }
    return res->tokens;
}

const planc_diag *planc_diagnostics(const planc_result *res, size_t *count)
{
    if (count)
    {
        *count = res->ndiags;
    }
    return res->diags;
}

size_t planc_data_count(const planc_result *res)
{
    return res->ndata;
}

int planc_data_get(const planc_result *res, size_t index, planc_data_info *out)
{
    if (index >= res->ndata)
    {
        return 0;
    }
    out->name = res->data[index]->name;
    out->offset = res->data[index]->offset;
    out->size = res->data[index]->size;
    return 1;
}

/* planc.h: for the tests of the layout. A data-element of the outer level by its name. */
static const fe_sym *data_by_name(const planc_result *res, const char *name)
{
    size_t i;
    for (i = 0; i < res->ndata; i++)
    {
        if (res->data[i]->name && strcmp(res->data[i]->name, name) == 0)
        {
            return res->data[i];
        }
    }
    return NULL;
}

int planc_component_get(const planc_result *res, const char *data, const char *component,
                        planc_component_info *out)
{
    const fe_sym *y = data_by_name(res, data);
    const fe_sym *f;

    if (!y || !y->type || y->type->kind != TY_RECORD)
    {
        return 0;
    }
    for (f = y->type->fields; f; f = f->next)
    {
        if (f->name && strcmp(f->name, component) == 0)
        {
            out->placed = f->placed;
            out->offset = f->offset;
            out->size = f->size;
            out->bit_width = f->bit_width;
            out->bit_first = f->bit_first;
            return 1;
        }
    }
    return 0;
}

int planc_bit_element_get(const planc_result *res, const char *data, int32_t index, uint32_t *byte,
                          unsigned *bit)
{
    const fe_sym *y = data_by_name(res, data);
    uint32_t b;

    if (!y || !fe_bit_element(fe_layout(res->opt.data_layout), y, index, byte, &b))
    {
        return 0;
    }
    *bit = (unsigned)b;
    return 1;
}

void planc_free(planc_result *res)
{
    fe_block *b;
    fe_block *next;
    size_t i;
    if (!res)
    {
        return;
    }
    for (b = res->blocks; b; b = next)
    {
        next = b->next;
        free(b);
    }
    for (i = 1; i < res->nfiles; i++) /* 0 is the caller's source */
    {
        planc_source_free((planc_source *)res->files[i]);
    }
    for (i = 0; i < res->nkept; i++)
    {
        free(res->kept[i]);
    }
    free(res->symrecs);
    free(res->binds);
    free(res->exports);
    free(res->usings);
    free(res->data);
    free(res->files);
    free(res->file_is_macro);
    free(res->kept);
    free(res->diag_file);
    free(res->diag_lex);
    free(res->tokens);
    free(res->diags);
    free(res);
}

/* ---- the syntax tree (planc.h; docs/frontend-design.md 7) ---------------------------- */

/* planc_node_kind in planc.h copies node_kind here one for one; the build fails when the
 * two lists differ in length, and planc_node_kind_name's table names every kind. */
typedef char fe_node_kinds_match[(N_LIST + 1 == PLANC_NODE_KIND_COUNT) ? 1 : -1];

static const char *const node_kind_names[PLANC_NODE_KIND_COUNT] = {
    "ERROR",    "FILE",   "MODULE",  "ROUTINE", "PROGRAM",  "DECL",     "TYPEDEF", "CONSTDEF",
    "IMPORT",   "EXPORT", "DIRECTIVE", "IF",    "CASE",     "INCASE",   "FOR",     "DO",
    "WHILE",    "ON",     "GO",      "ASSERT",  "RETURN",   "ERRETURN", "LABELLED", "USING",
    "BLOCK",    "EXPR",   "INT",     "REAL",    "CHAR",     "STRING",   "BOOL",    "NIL",
    "NAME",     "INVALUE", "ERRCODE", "BINARY", "UNARY",    "STORE",    "CHANGE",  "CALL",
    "INDEX",    "FIELD",  "TYPE",    "RANGE",   "LIST"};

/* A planc_node is an fe_node: the public name only hides the fields. */
static const fe_node *as_fe(const planc_node *n)
{
    return (const fe_node *)(const void *)n;
}

const planc_node *planc_root(const planc_result *res)
{
    return (const planc_node *)(const void *)res->root;
}

planc_node_kind planc_node_get_kind(const planc_node *n)
{
    return (planc_node_kind)as_fe(n)->kind;
}

const char *planc_node_kind_name(planc_node_kind kind)
{
    if ((unsigned)kind >= (unsigned)PLANC_NODE_KIND_COUNT)
    {
        return "";
    }
    return node_kind_names[kind];
}

uint32_t planc_node_token(const planc_node *n)
{
    return as_fe(n)->tok;
}

planc_op planc_node_op(const planc_node *n)
{
    const fe_node *f = as_fe(n);
    if (f->kind != N_BINARY && f->kind != N_UNARY)
    {
        return (planc_op)0;
    }
    return (planc_op)f->op;
}

size_t planc_node_kid_count(const planc_node *n)
{
    return as_fe(n)->nkids;
}

const planc_node *planc_node_kid(const planc_node *n, size_t index)
{
    const fe_node *f = as_fe(n);
    if (index >= f->nkids)
    {
        return NULL;
    }
    return (const planc_node *)(const void *)f->kids[index];
}

/* One entry of the walk's own stack. */
typedef struct
{
    const fe_node *n;
    uint32_t depth;
} walk_entry;

size_t planc_walk(const planc_result *res, planc_walk_fn fn, void *ctx)
{
    walk_entry *stack;
    size_t top = 0;
    size_t cap = 64;
    size_t visited = 0;
    if (!res->root)
    {
        return 0;
    }
    stack = must(malloc(cap * sizeof *stack));
    stack[top].n = res->root;
    stack[top].depth = 0;
    top++;
    while (top > 0)
    {
        walk_entry e = stack[--top];
        planc_walk_answer a = fn((const planc_node *)(const void *)e.n, e.depth, ctx);
        uint32_t k;
        visited++;
        if (a == PLANC_WALK_STOP)
        {
            break;
        }
        if (a == PLANC_WALK_SKIP_KIDS)
        {
            continue;
        }
        if (top + e.n->nkids > cap)
        {
            while (top + e.n->nkids > cap)
            {
                cap *= 2;
            }
            stack = must_realloc(stack, cap * sizeof *stack);
        }
        /* pushed last to first, so the first child comes off the stack first */
        for (k = e.n->nkids; k > 0; k--)
        {
            stack[top].n = e.n->kids[k - 1];
            stack[top].depth = e.depth + 1;
            top++;
        }
    }
    free(stack);
    return visited;
}
