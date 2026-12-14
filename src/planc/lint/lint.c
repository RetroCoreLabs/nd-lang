/*
 * lint.c - the findings for one source: every diagnostic of the front end, and the lint
 * rules. L001 to L003 look at the token list only; L004 to L007 read the symbols of the front
 * end (planc_symbol_get; L006 and L007 also planc_symbol_type_key). L005 and L007 compare
 * the files of one lint run (lint_cross_file_exports_100). See lint.h.
 *
 * The rules and why there are so few of them: docs/tools/lint-rules.md.
 *
 * LIMIT - why only four rules. The old linter (planc-lint.py in the NDInsight
 * repository, 56 rules of regular expressions) is a list of mistakes to test against,
 * not a base. What became of each of its rules is the table in docs/tools/lint-rules.md
 * section 2: 13 are messages of the front end already, 5 are the four rules here, and
 * 38 are NOT carried over. A new rule must not be added here from the token list when
 * it really needs to know what a name is bound to or its type (old rules 16, 19, 53,
 * 55: docs/tools/needed-from-front-end.md section 3), and not when the real
 * compiler has a message for the mistake - then the message belongs in the front end
 * (the 17 "compiler" rows of that table), so that planc, the linter and the editor
 * all give it.
 *
 * A rule may only report what was MEASURED on the real tools. L002 and L003 rest on
 * six OUTPUT lines run through PLANC-500 G and PLANC-LIB under nd500x (the table in
 * docs/tools/lint-rules.md section 1); what was not understood there ('ARn') and what
 * is only a field doing its work (a wider field without "$") is not reported.
 *
 * The id of a finding:
 *     C<nnn>   a message with the text of the real compiler (planc_diag.from_compiler);
 *              nnn is the planc_diag_id
 *     F<nnnn>  a message of the front end that the real compiler does not have
 *     L<nnn>   a lint rule of this file
 */
#include "lint.h"
#include "planc_symkey.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void lint_findings_init(lint_findings *f)
{
    memset(f, 0, sizeof *f);
}

void lint_findings_free(lint_findings *f)
{
    size_t i;

    for (i = 0; i < f->n; i++)
    {
        free(f->v[i].file);
        free(f->v[i].text);
    }
    free(f->v);
    lint_findings_init(f);
}

static char *copy_string(const char *s)
{
    size_t n = strlen(s);
    char *c = (char *)malloc(n + 1);
    if (c != NULL)
    {
        memcpy(c, s, n + 1);
    }
    return c;
}

/* Where a finding is and what kind it is, for add_finding. */
typedef struct
{
    planc_severity severity;
    int from_compiler;
    uint32_t line;
    uint32_t column;
    uint32_t end_line;
    uint32_t end_column;
    uint32_t global_line;
    int from_front_end; /* 1: diag is the front end's message id; 0: a lint rule */
    planc_diag_id diag;
} finding_head;

/* Adds one finding. `file` and `text` are copied. */
static void add_finding(lint_findings *f, const finding_head *h, const char *id,
                        const char *file, const char *text)
{
    lint_finding *x;

    if (f->failed)
    {
        return;
    }
    if (f->n == f->cap)
    {
        size_t cap = f->cap ? f->cap * 2 : 32;
        lint_finding *nv = (lint_finding *)realloc(f->v, cap * sizeof *nv);
        if (nv == NULL)
        {
            f->failed = 1;
            return;
        }
        f->v = nv;
        f->cap = cap;
    }
    x = &f->v[f->n];
    memset(x, 0, sizeof *x);
    x->file = copy_string(file);
    x->text = copy_string(text);
    if (x->file == NULL || x->text == NULL)
    {
        free(x->file);
        free(x->text);
        f->failed = 1;
        return;
    }
    x->severity = h->severity;
    snprintf(x->id, sizeof x->id, "%s", id);
    x->from_compiler = h->from_compiler;
    x->from_front_end = h->from_front_end;
    x->diag = h->diag;
    x->line = h->line;
    x->column = h->column;
    x->end_line = h->end_line;
    x->end_column = h->end_column;
    x->global_line = h->global_line;
    x->seq = (uint32_t)f->n;
    /* Until lint_analyse knows better: the finding is in the source itself. */
    x->in_source = 1;
    x->src_line = h->line;
    x->src_column = h->column;
    x->src_end_line = h->end_line;
    x->src_end_column = h->end_column;
    f->n++;
}

/* ---- the lint rules ---------------------------------------------------------------- */

/* What a rule needs to see. Only tokens of the source itself (planc_token.file == 0)
 * are looked at: an included file is checked when it is linted as a file of its own. */
typedef struct
{
    const char *name; /* of the source */
    const char *text; /* of the source: a token says where its characters are */
    size_t len;
    const planc_token *tok;
    size_t ntok;
    const planc_diag *diag;
    size_t ndiag;
    const planc_result *res; /* the symbols, for rules that need what a name is */
    int target;              /* as lint_analyse's target: 100, 500 or 0 (= 500) */
    lint_findings *out;
} rule_input;

/* Where a rule's finding is: the characters (offset, length) and the position of the first. */
typedef struct
{
    uint32_t offset;
    uint32_t length;
    uint32_t line;
    uint32_t column;
    uint32_t global_line;
} found_at;

static void report(const rule_input *in, const char *id, const found_at *at, const char *text)
{
    uint32_t el;
    uint32_t ec;
    finding_head h;

    tool_end_position(in->text, in->len, at->offset, at->length, at->line, at->column, &el, &ec);
    memset(&h, 0, sizeof h); /* from_front_end 0: a lint rule */
    h.severity = PLANC_SEV_WARNING;
    h.from_compiler = 0;
    h.line = at->line;
    h.column = at->column;
    h.end_line = el;
    h.end_column = ec;
    h.global_line = at->global_line;
    add_finding(in->out, &h, id, in->name, text);
}

/* report() with a printf message, built in a buffer of the size the message needs: the
 * texts it holds come from the source and have no upper length. */
static void report_format(const rule_input *in, const char *id, const planc_token *at,
                          const char *format, ...)
{
    va_list ap;
    int n;
    char *msg;
    found_at w;

    va_start(ap, format);
    n = vsnprintf(NULL, 0, format, ap);
    va_end(ap);
    if (n < 0)
    {
        in->out->failed = 1;
        return;
    }
    msg = (char *)malloc((size_t)n + 1);
    if (msg == NULL)
    {
        in->out->failed = 1;
        return;
    }
    va_start(ap, format);
    vsnprintf(msg, (size_t)n + 1, format, ap);
    va_end(ap);
    w.offset = at->offset;
    w.length = at->length;
    w.line = at->line;
    w.column = at->column;
    w.global_line = at->global_line;
    report(in, id, &w, msg);
    free(msg);
}

static int is_word_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/*
 * L001 - a comment uses a word of old computer slang.
 *
 * The list is the one in planc-lint.py (BANNED_WORDS). The house rule is plain words:
 * say hung, stuck, crashed or overwritten. Unlike the old linter, which only looked at
 * lines that were nothing but a comment, this looks at every comment token, so a
 * comment after a statement is checked too.
 *
 * Source of the rule: old rule 7 (docs/tools/lint-rules.md section 2). It is a rule of
 * this project's house style, not of PLANC: no compiler cares.
 * LIMIT: only comment tokens of the source itself (file 0). A word in a string, in a
 * name or in an included file is not reported, and a word that only starts or ends
 * like one of the list ("wedgedx", "unhosed") is another word. The list has seven
 * words because the old linter had those seven; it is not the whole of the house
 * list ("thrash" is not in it).
 */
static void rule_comment_words(const rule_input *in)
{
    static const char *const words[] = {"wedge",  "wedged",    "wedges", "hosed",
                                        "borked", "clobbered", "munged", NULL};
    size_t t;

    for (t = 0; t < in->ntok; t++)
    {
        const planc_token *k = &in->tok[t];
        size_t i;
        size_t end;

        if (k->kind != PLANC_TOK_COMMENT || k->file != 0)
        {
            continue;
        }
        end = (size_t)k->offset + k->length;
        if (end > in->len)
        {
            continue; /* not inside the text we hold: nothing to read */
        }
        for (i = k->offset; i < end; i++)
        {
            int w;
            /* Only at the start of a word. */
            if (i > k->offset && is_word_char((char)(in->text[i - 1] & 0x7F)))
            {
                continue;
            }
            for (w = 0; words[w] != NULL; w++)
            {
                size_t n = strlen(words[w]);
                size_t j;
                found_at fa;
                char msg[160];

                if (i + n > end)
                {
                    continue;
                }
                for (j = 0; j < n; j++)
                {
                    /* Bit 7 is the parity bit; letters are compared without case. */
                    char c = (char)(in->text[i + j] & 0x7F);
                    if (c >= 'A' && c <= 'Z')
                    {
                        c = (char)(c - 'A' + 'a');
                    }
                    if (c != words[w][j])
                    {
                        break;
                    }
                }
                if (j < n)
                {
                    continue;
                }
                if (i + n < end && is_word_char((char)(in->text[i + n] & 0x7F)))
                {
                    continue; /* the word goes on: "wedges" is tried on its own */
                }
                snprintf(msg, sizeof msg,
                         "the comment says \"%s\" - use a plain word: hung, stuck, "
                         "crashed or overwritten",
                         words[w]);
                /* A comment is on one line, so the column is the token's plus the
                 * distance into it. */
                fa.offset = (uint32_t)i;
                fa.length = (uint32_t)n;
                fa.line = k->line;
                fa.column = k->column + (uint32_t)(i - k->offset);
                fa.global_line = k->global_line;
                report(in, "L001", &fa, msg);
                i += n - 1;
                break;
            }
        }
    }
}

/* The next token from `t` on that is not a comment, or ntok. */
static size_t skip_comments(const rule_input *in, size_t t)
{
    while (t < in->ntok && in->tok[t].kind == PLANC_TOK_COMMENT)
    {
        t++;
    }
    return t;
}

static int is_punct(const planc_token *k, int c)
{
    return k->kind == PLANC_TOK_PUNCT && k->sub == c;
}

/* If the string is a text field format with a width - A or AL and then digits, for
 * example AL12 - gives the letter after the A (0 if there is none) and the width, and
 * returns 1. 'ARn' is not taken: in the measurement it printed nothing at all, which is
 * not understood, so nothing is said about it.
 *
 * The letters are compared as capitals because the front end hands out k->text of a
 * string as it was written: 'al3' in small letters is NOT taken here. What the real
 * #UTBY does with a small "a" was not measured for this rule, so nothing is said.
 * The stop at 100000 only keeps the sum inside a uint32_t; it is no limit of
 * PLANC. A format with anything after the digits ('AL3$', 'A3,I2') is not taken. */
static int text_field(const planc_token *k, char *side, uint32_t *width)
{
    const char *s = k->text;
    size_t n = k->text_len;
    size_t i = 1;
    uint32_t w = 0;

    if (s == NULL || n < 2 || s[0] != 'A')
    {
        return 0;
    }
    *side = 0;
    if (s[1] == 'L')
    {
        *side = 'L';
        i = 2;
    }
    if (i >= n)
    {
        return 0;
    }
    for (; i < n; i++)
    {
        if (s[i] < '0' || s[i] > '9' || w > 100000u)
        {
            return 0;
        }
        w = (w * 10) + (uint32_t)(s[i] - '0');
    }
    *width = w;
    return 1;
}

/* The token before `t` that is not a comment, or NULL. */
static const planc_token *token_before(const rule_input *in, size_t t)
{
    while (t > 0)
    {
        t--;
        if (in->tok[t].kind != PLANC_TOK_COMMENT)
        {
            return &in->tok[t];
        }
    }
    return NULL;
}

/* 1 if it is certain that OUTPUT is the standard routine everywhere in this source.
 *
 * OUTPUT is not a reserved word. It is a predeclared name (planc.h, the note at
 * planc_op) and a program may declare an OUTPUT of its own; the strings in a call of
 * that one are not field formats. The token list does not say what a name is bound
 * to, so the two rules below run only when NO token OUTPUT - in the source or in any
 * file it includes - could be a declaration: each one must be a call that starts a
 * statement, that is, stand right after a statement end or after THEN, ELSE or DO,
 * and have "(" right after it. Every form of declaration puts the name somewhere
 * else: after ":" or "," (data, routines, record fields, imports), after CONSTANT or
 * TYPE, or inside the brackets of a parameter list without a "(" behind it.
 * A file that could not be read might hold a declaration, so then nothing is certain.
 *
 * The price: a source that calls OUTPUT in any other place (after a label, say)
 * gets neither rule. That is silence, never a wrong finding.
 *
 * EVIDENCE that OUTPUT can be declared by a program: probe LEX58 (the real compiler
 * only warns, docs/measurements/lexer-2026-10-11.md, "Predeclared names are not
 * reserved"), and DCL28 for what a second OUTPUT on one line is taken as.
 * LIMIT: this is a stand-in for asking the front end what the name is bound to. The
 * front end can say that since 2026-10-12 (planc_symbol_at gives -1 for a standard
 * routine: docs/tools/needed-from-front-end.md section 2a), but this rule was written
 * on the token list before that and still is. The tokens of included files ARE in the
 * list (k->file is not tested in this loop, on purpose: a declaration of OUTPUT in an
 * included file counts), while the rule itself only reports in file 0. */
static int output_is_standard(const rule_input *in)
{
    size_t t;
    size_t i;

    for (i = 0; i < in->ndiag; i++)
    {
        if (in->diag[i].id == PLANC_D_INCLUDE_NOT_FOUND)
        {
            return 0;
        }
    }
    for (t = 0; t < in->ntok; t++)
    {
        const planc_token *k = &in->tok[t];
        const planc_token *before;
        size_t u;

        if (k->kind != PLANC_TOK_IDENT || k->text == NULL || strcmp(k->text, "OUTPUT") != 0)
        {
            continue;
        }
        u = skip_comments(in, t + 1);
        if (u >= in->ntok || !is_punct(&in->tok[u], '('))
        {
            return 0;
        }
        before = token_before(in, t);
        if (before != NULL && before->kind != PLANC_TOK_EOS &&
            !(before->kind == PLANC_TOK_KEYWORD &&
              (before->sub == PLANC_KW_THEN || before->sub == PLANC_KW_ELSE ||
               before->sub == PLANC_KW_DO)))
        {
            return 0;
        }
    }
    return 1;
}

/* *up is the index of the "(" after OUTPUT. The first argument: everything up to the comma
 * that is not inside brackets of its own. A statement end before that comma means this is
 * not the shape. Gives 1 with *up at the comma, else 0. */
static int skip_first_argument(const rule_input *in, size_t *up)
{
    size_t u;
    int depth = 1;

    for (u = *up + 1; u < in->ntok; u++)
    {
        const planc_token *a = &in->tok[u];
        if (a->kind == PLANC_TOK_EOS || a->kind == PLANC_TOK_EOF)
        {
            break;
        }
        if (is_punct(a, '('))
        {
            depth++;
        }
        else if (is_punct(a, ')'))
        {
            if (--depth == 0)
            {
                break;
            }
        }
        else if (is_punct(a, ',') && depth == 1)
        {
            break;
        }
    }
    *up = u;
    return u < in->ntok && is_punct(&in->tok[u], ',') && depth == 1;
}

/*
 * L002 and L003 - OUTPUT(device, 'ALn', 'literal') where n is not what the literal needs.
 *
 * Looked for: the name OUTPUT, "(", the first argument, ",", one string that is a text
 * field with a width, ",", one string, and then "," or ")". Anything else - a format
 * held in a variable, a string built by an expression - is left alone. And nothing is
 * looked at unless OUTPUT is certain to be the standard routine (output_is_standard).
 *
 *   L002  the field ('An' or 'ALn') is narrower than the string. The program prints
 *         the first n characters and drops the rest ('ALn' prints " **" after them).
 *   L003  the field is 'ALn', wider than the string, and the string ends with "$".
 *         OUTPUT writes the "$" as a new line and then fills the field with blanks,
 *         so the blanks land at the start of the NEXT line.
 *
 * Both were measured on PLANC-500 G with its PLANC-LIB under nd500x; the table is in
 * docs/tools/lint-rules.md.
 *
 * EVIDENCE, the six lines of that table (2026-10-12; each followed by OUTPUT(1,'A','|$')
 * to mark the end): 'AL3','HELLO' prints "HEL **"; 'AL8','HI' prints HI and six blanks;
 * 'AL6','AB$' prints AB, a new line, then three blanks; 'A3','HELLO' prints "HEL";
 * 'A8','HI' prints six blanks and HI; 'AR6','AB$' prints nothing at all. The same cut
 * and star field were later read from the code of the real #UTBY
 * (docs/host/measurements.md sections 2 and 5: "A cuts a long text; AL cuts it and
 * adds a star field"). It is the real library on an EMULATED machine; not run on a real
 * ND-500.
 * They take the place of old rules 15, 22 and 35 (docs/tools/lint-rules.md section 2).
 *
 * LIMITS - a later change must not widen these without a new measurement:
 *   - a field wider than a string WITHOUT "$" is not reported (old rule 35 did): it
 *     only fills with blanks, which is what a field is for;
 *   - 'An' wider than a string that ends with "$" is not reported: 'A' fills in FRONT
 *     of the text ('A8','HI' is six blanks and HI), so no blanks come after the new
 *     line;
 *   - 'ARn' is never judged (text_field);
 *   - "$$" in the string is counted as two characters here, as the compiler stores it
 *     (docs/measurements/lexer-2026-10-11.md, probe LEX18); the library prints it as
 *     one "$" that fills two positions (docs/host/measurements.md section 5, #UTBY),
 *     so the count of positions is the same;
 *   - a "$" in the MIDDLE of the string (a new line there) is not looked at;
 *   - only the string right after the format is compared: OUTPUT with more values
 *     after it, or a format with more than one field, is not followed.
 */
static void rule_output_width(const rule_input *in)
{
    size_t t;

    if (!output_is_standard(in))
    {
        return;
    }
    for (t = 0; t < in->ntok; t++)
    {
        const planc_token *k = &in->tok[t];
        const planc_token *fmt;
        const planc_token *lit;
        size_t u;
        char side = 0;
        uint32_t width = 0;

        if (k->kind != PLANC_TOK_IDENT || k->file != 0 || k->text == NULL ||
            strcmp(k->text, "OUTPUT") != 0)
        {
            continue;
        }
        u = skip_comments(in, t + 1);
        if (u >= in->ntok || !is_punct(&in->tok[u], '('))
        {
            continue;
        }
        if (!skip_first_argument(in, &u))
        {
            continue;
        }
        u = skip_comments(in, u + 1);
        if (u >= in->ntok || in->tok[u].kind != PLANC_TOK_STRING)
        {
            continue;
        }
        fmt = &in->tok[u];
        u = skip_comments(in, u + 1);
        if (u >= in->ntok || !is_punct(&in->tok[u], ','))
        {
            continue;
        }
        u = skip_comments(in, u + 1);
        if (u >= in->ntok || in->tok[u].kind != PLANC_TOK_STRING)
        {
            continue;
        }
        lit = &in->tok[u];
        u = skip_comments(in, u + 1);
        if (u >= in->ntok || !(is_punct(&in->tok[u], ',') || is_punct(&in->tok[u], ')')))
        {
            continue;
        }
        if (!text_field(fmt, &side, &width))
        {
            continue;
        }

        if (width < lit->text_len)
        {
            report_format(in, "L002", fmt,
                          "the field '%s' is %" PRIu32 " wide and the string after it is "
                          "%" PRIu64 " characters - only the first %" PRIu32 " are printed",
                          fmt->text, width, (uint64_t)lit->text_len, width);
        }
        else if (width > lit->text_len && side == 'L' && lit->text_len > 0 &&
                 lit->text[lit->text_len - 1] == '$')
        {
            report_format(in, "L003", fmt,
                          "the field '%s' is %" PRIu32 " wide and the string after it is "
                          "%" PRIu64 " characters and ends with $ - the %" PRIu64 " blanks "
                          "that fill the field "
                          "are printed after the new line, at the start of the next line",
                          fmt->text, width, (uint64_t)lit->text_len,
                          (uint64_t)width - (uint64_t)lit->text_len);
        }
    }
}

/*
 * L004 - two names exported from the source are one name to the ND-100 BRF loader.
 *
 * Fires only with --target 100. For every declaration of the source itself (not in an
 * included file, not made by a macro call, not an IMPORT) that is named in an EXPORT,
 * the linked name is its ALIAS text when it has one (of the declaration or of the
 * EXPORT), else its name in upper case; either is cut to its first 7 characters. When
 * two linked names are equal, the later declaration gets, at its name:
 *
 *     "<name>" is linked as "<LINKED>" on the ND-100, the same as "<first>" at line <n>:
 *     the BRF loader keeps the first and binds an import of this one to it
 *
 * Measured 2026-10-19 on PLANC-100 F with BRF-LINKER C01 (probes EXS01, EXS02, EXS04,
 * EXS05, EXS11, EXS12; docs/measurements/export-names-2026-10-19.md): the compiler says
 * nothing, the loader prints "Redefinition. First applies" and an import of the second
 * name gets the first one's variable. PLANC-500 G has no such limit (same probes), so
 * nothing is reported for 500. Old rule 6 of docs/tools/lint-rules.md.
 *
 * LIMIT: an ALIAS is compared byte for byte as written; what the loader does with small
 * letters in an ALIAS was not measured, so an alias "abc..." against a name ABC... is
 * not reported (silence, not a wrong report). Names exported by two different files
 * (old rule 53) are rule L005 below.
 */
static void linked_name_100(const planc_symbol_info *s, char out[8])
{
    const char *n = s->alias != NULL ? s->alias : s->name;
    size_t i;
    for (i = 0; i < 7 && n[i] != '\0'; i++)
    {
        char c = n[i];
        if (s->alias == NULL && c >= 'a' && c <= 'z')
        {
            c = (char)(c - 'a' + 'A');
        }
        out[i] = c;
    }
    out[i] = '\0';
}

/* The token of the source itself that starts at this offset, or NULL. */
static const planc_token *token_at_offset(const rule_input *in, uint32_t offset)
{
    size_t t;
    for (t = 0; t < in->ntok; t++)
    {
        if (in->tok[t].file == 0 && in->tok[t].offset == offset)
        {
            return &in->tok[t];
        }
    }
    return NULL;
}

/* 1: a declaration of the source itself that its module exports. */
static int is_own_export(const planc_symbol_info *s)
{
    return s->exported && !s->imported && !s->from_macro && s->file == 0 && s->name != NULL;
}

static void rule_export_names_100(const rule_input *in)
{
    size_t n;
    size_t i;
    size_t j;

    if (in->target != 100 || in->res == NULL)
    {
        return;
    }
    n = planc_symbol_count(in->res);
    for (i = 1; i < n; i++)
    {
        planc_symbol_info si;
        char li[8];
        if (!planc_symbol_get(in->res, i, &si) || !is_own_export(&si))
        {
            continue;
        }
        linked_name_100(&si, li);
        for (j = 0; j < i; j++)
        {
            planc_symbol_info sj;
            char lj[8];
            const planc_token *at;
            if (!planc_symbol_get(in->res, j, &sj) || !is_own_export(&sj))
            {
                continue;
            }
            linked_name_100(&sj, lj);
            if (strcmp(li, lj) != 0)
            {
                continue;
            }
            at = token_at_offset(in, si.name_offset);
            if (at != NULL)
            {
                report_format(in, "L004", at,
                              "\"%s\" is linked as \"%s\" on the ND-100, the same as \"%s\" at line "
                              "%" PRIu32 ": the BRF loader keeps the first and binds an import of "
                              "this one to it",
                              si.name, li, sj.name, sj.name_line);
            }
            break; /* one finding per declaration */
        }
    }
}

/*
 * L006 - an IMPORT whose type is not the type of the declaration that another module of
 * the same source exports. Old rule 55 of docs/tools/lint-rules.md, inside one file.
 *
 * For every IMPORT of the source itself (not in an included file, not made by a macro
 * call) the exported declaration is looked for: the first declaration of the source,
 * in another module, that is named in an EXPORT and has the same name (upper case, first
 * ten characters, RM 3801) - the first, because both loaders keep the first of two
 * exports of one name (probe EXS05). Both types are turned into a key
 * (planc_symbol_type_key, src/planc/fe/symkey.c) with the sizes of the target; when both have
 * a key and the keys differ, the IMPORT gets, at its name:
 *
 *     "<name>" is imported as "<import text>" but exported as "<export text>" at line
 *     <n>: neither the compiler nor the loader compares the two
 *
 * Measured 2026-10-19 (docs/measurements/export-names-2026-10-19.md, probes EXS06,
 * EXS07, EXS14, EXS15 of tests/oracle/dcl and tests/oracle100-fe): neither PLANC-500 G
 * and its linker nor PLANC-100 F and BRF-LINKER C01 says anything about an IMPORT of a
 * different type, array or parameter list. The sizes come from the measured table in
 * src/planc/fe/layout.inc, so INTEGER2 against INTEGER is reported for the ND-500 (four bytes
 * against two; G printed 0) and not for the ND-100 (one word each; F printed 5).
 *
 * LIMIT: types with no key are not compared (INTEGER RANGE, records, sets, enumerations,
 * pointers; a record or set that differs was not measured), and the bounds of an array
 * are not in the key, only the number of dimensions and the element. An ALIAS is not
 * looked at: the names are compared. A pair in two different files is L007.
 */
static void name_key(const char *name, char out[PLANC_IDENT_SIGNIFICANT + 1])
{
    size_t i;
    for (i = 0; i < PLANC_IDENT_SIGNIFICANT && name[i] != '\0'; i++)
    {
        char c = name[i];
        out[i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
    }
    out[i] = '\0';
}

static void rule_import_differs(const rule_input *in)
{
    size_t n;
    size_t i;
    size_t j;
    int machine = in->target == 100 ? 100 : 500;

    if (in->res == NULL)
    {
        return;
    }
    n = planc_symbol_count(in->res);
    for (i = 0; i < n; i++)
    {
        planc_symbol_info si;
        char ki[PLANC_IDENT_SIGNIFICANT + 1];
        char ti[256];

        if (!planc_symbol_get(in->res, i, &si) || !si.imported || si.from_macro ||
            si.file != 0 || si.name == NULL)
        {
            continue;
        }
        name_key(si.name, ki);
        for (j = 0; j < n; j++)
        {
            planc_symbol_info sj;
            char kj[PLANC_IDENT_SIGNIFICANT + 1];
            char tj[256];
            const planc_token *at;

            if (!planc_symbol_get(in->res, j, &sj) || !is_own_export(&sj) ||
                sj.parent == si.parent)
            {
                continue;
            }
            name_key(sj.name, kj);
            if (strcmp(ki, kj) != 0)
            {
                continue;
            }
            /* the first export of the name is the one the loaders keep */
            if (planc_symbol_type_key(in->res, i, machine, ti, sizeof ti) &&
                planc_symbol_type_key(in->res, j, machine, tj, sizeof tj) && strcmp(ti, tj) != 0)
            {
                at = token_at_offset(in, si.name_offset);
                if (at != NULL)
                {
                    report_format(in, "L006", at,
                                  "\"%s\" is imported as \"%s\" but exported as \"%s\" at line "
                                  "%" PRIu32 ": neither the compiler nor the loader compares "
                                  "the two",
                                  si.name, si.type_text ? si.type_text : "",
                                  sj.type_text ? sj.type_text : "", sj.name_line);
                }
            }
            break;
        }
    }
}

/*
 * L005 - two FILES of one lint run export names that are one name to the ND-100 BRF
 * loader. Old rule 53 of docs/tools/lint-rules.md: L004 over several files.
 *
 * lint_analyse sees one source at a time, so the work is in two steps: keep_exports_100
 * keeps every name a source exports (the same names L004 compares, is_own_export) with
 * its linked name (linked_name_100), and lint_cross_file_exports_100, called by
 * planc --lint after the last file, compares them. An export gets, at its name:
 *
 *     "<name>" is linked as "<LINKED>" on the ND-100, the same as "<first>" in <file>
 *     line <n>: when the files are loaded in this order the BRF loader keeps the first
 *     and binds an import of this one to it
 *
 * Measured 2026-12-11 on PLANC-100 F with BRF-LINKER C01 (planc100-oracle.sh, probes
 * EXF01 + EXF02 of tests/oracle100-fe, each file compiled on its own, loaded in that
 * order; docs/measurements/export-names-2026-10-19.md section 4): both compiles are
 * silent, the loader prints "Redefinition. First applies  ABCDEFG" and the import of
 * abcdefg2 (exported by EXF02) gets the value of abcdefg1 (exported by EXF01): 5.
 *
 * LIMIT: which file the loader takes first is the order of the LOAD commands, which the
 * linter does not see; "earlier" here is earlier on the command line. Only the order
 * EXF01, EXF02 was run on the real loader. An ALIAS is compared as written, as in L004.
 */
static void keep_exports_100(const rule_input *in, lint_exports *ex)
{
    size_t n;
    size_t i;

    if (ex == NULL || ex->failed || in->target != 100 || in->res == NULL)
    {
        return;
    }
    n = planc_symbol_count(in->res);
    for (i = 1; i < n; i++)
    {
        planc_symbol_info si;
        const planc_token *at;
        lint_export *x;

        int imported;

        if (!planc_symbol_get(in->res, i, &si))
        {
            continue;
        }
        /* an IMPORT of the source itself, for L007 (the same ones L006 looks at) */
        imported = si.imported && !si.from_macro && si.file == 0 && si.name != NULL;
        if (!imported && !is_own_export(&si))
        {
            continue;
        }
        at = token_at_offset(in, si.name_offset);
        if (at == NULL)
        {
            continue; /* no token to point at: L004 and L006 do not report it either */
        }
        if (ex->n == ex->cap)
        {
            size_t cap = ex->cap ? ex->cap * 2 : 16;
            lint_export *nv = (lint_export *)realloc(ex->v, cap * sizeof *nv);
            if (nv == NULL)
            {
                ex->failed = 1;
                return;
            }
            ex->v = nv;
            ex->cap = cap;
        }
        x = &ex->v[ex->n];
        memset(x, 0, sizeof *x);
        x->file = copy_string(in->name);
        x->name = copy_string(si.name);
        x->type_text = si.type_text != NULL ? copy_string(si.type_text) : NULL;
        if (x->file == NULL || x->name == NULL || (si.type_text != NULL && x->type_text == NULL))
        {
            free(x->file);
            free(x->name);
            free(x->type_text);
            ex->failed = 1;
            return;
        }
        x->imported = imported;
        x->has_key = planc_symbol_type_key(in->res, i, 100, x->type_key, sizeof x->type_key);
        linked_name_100(&si, x->linked);
        x->line = at->line;
        x->column = at->column;
        x->global_line = at->global_line;
        tool_end_position(in->text, in->len, at->offset, at->length, at->line, at->column,
                          &x->end_line, &x->end_column);
        ex->n++;
    }
}

void lint_exports_init(lint_exports *e)
{
    memset(e, 0, sizeof *e);
}

void lint_exports_free(lint_exports *e)
{
    size_t i;
    for (i = 0; i < e->n; i++)
    {
        free(e->v[i].file);
        free(e->v[i].name);
        free(e->v[i].type_text);
    }
    free(e->v);
    memset(e, 0, sizeof *e);
}

/* Adds one finding at `x` with the text made from `fmt`. 0 when the memory ran out. */
static int add_cross_finding(lint_findings *out, const lint_export *x, const char *id,
                             const char *fmt, ...)
{
    finding_head h;
    char *msg;
    int len;
    va_list ap;

    va_start(ap, fmt);
    len = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (len < 0)
    {
        out->failed = 1;
        return 0;
    }
    msg = (char *)malloc((size_t)len + 1);
    if (msg == NULL)
    {
        out->failed = 1;
        return 0;
    }
    va_start(ap, fmt);
    vsnprintf(msg, (size_t)len + 1, fmt, ap);
    va_end(ap);
    memset(&h, 0, sizeof h); /* from_front_end 0: a lint rule */
    h.severity = PLANC_SEV_WARNING;
    h.from_compiler = 0;
    h.line = x->line;
    h.column = x->column;
    h.end_line = x->end_line;
    h.end_column = x->end_column;
    h.global_line = x->global_line;
    add_finding(out, &h, id, x->file, msg);
    free(msg);
    return !out->failed;
}

/*
 * L007 - an IMPORT in one file whose type is not the type of the declaration ANOTHER file
 * of the same lint run exports under that linked name. Old rule 55 of
 * docs/tools/lint-rules.md across files; L006 is the same inside one file.
 *
 * Only with --target 100 (the names are kept by keep_exports_100). For every IMPORT the
 * first export with the same linked name (linked_name_100) is looked for over all files,
 * in the order they were given and in file order inside a file - the BRF loader keeps
 * the first (L005, probes EXF01 + EXF02). When that export is in another file and both
 * have a type key (planc_symbol_type_key, the ND-100 sizes) and the keys differ, the
 * IMPORT gets, at its name:
 *
 *     "<name>" is imported as "<import text>" but exported as "<export text>" in <file>
 *     line <n>: neither the compiler nor the loader compares the two
 *
 * Measured 2026-12-12 on PLANC-100 F with BRF-LINKER C01 (planc100-oracle.sh, shell lane
 * under nd100x; probes EXF03 + EXF04 of tests/oracle100-fe, each file compiled on its own,
 * loaded in that order; docs/measurements/export-names-2026-10-19.md section 5): EXF03
 * imports shared as REAL, EXF04 exports it as INTEGER := 5. Both compiles give 0
 * DIAGNOSTICS, the load gives no message, and the program prints 25.6756, as EXS06 (the
 * same two modules in one file) did.
 *
 * LIMIT: not for --target 500 - the ND-500 linker was not run on two files. The order is
 * the command line's, not the loader's (as L005). An IMPORT whose first export is in its
 * own file is left to L006, which matches names by their first ten characters, not by the
 * linked name. Types with no key are not compared (as L006).
 */
static void cross_file_imports_100(const lint_exports *exports, lint_findings *out)
{
    size_t i;
    size_t j;

    for (i = 0; i < exports->n; i++)
    {
        const lint_export *xi = &exports->v[i];
        if (!xi->imported)
        {
            continue;
        }
        for (j = 0; j < exports->n; j++)
        {
            const lint_export *xj = &exports->v[j];
            if (xj->imported || strcmp(xi->linked, xj->linked) != 0)
            {
                continue;
            }
            /* xj is the export the loader binds the import to */
            if (strcmp(xi->file, xj->file) != 0 && xi->has_key && xj->has_key &&
                strcmp(xi->type_key, xj->type_key) != 0)
            {
                if (!add_cross_finding(out, xi, "L007",
                                       "\"%s\" is imported as \"%s\" but exported as \"%s\" in "
                                       "%s line %" PRIu32 ": neither the compiler nor the loader "
                                       "compares the two",
                                       xi->name, xi->type_text ? xi->type_text : "",
                                       xj->type_text ? xj->type_text : "", xj->file, xj->line))
                {
                    return;
                }
            }
            break;
        }
    }
}

void lint_cross_file_exports_100(const lint_exports *exports, lint_findings *out)
{
    size_t i;
    size_t j;

    for (i = 1; i < exports->n; i++)
    {
        const lint_export *xi = &exports->v[i];
        if (xi->imported)
        {
            continue; /* L007's */
        }
        for (j = 0; j < i; j++)
        {
            const lint_export *xj = &exports->v[j];

            /* The same file is L004's; the names of one file are kept together and in
             * file order, so a name of the same file never stands for an earlier file. */
            if (xj->imported || strcmp(xi->file, xj->file) == 0 ||
                strcmp(xi->linked, xj->linked) != 0)
            {
                continue;
            }
            if (!add_cross_finding(out, xi, "L005",
                                   "\"%s\" is linked as \"%s\" on the ND-100, the same as \"%s\" "
                                   "in %s line %" PRIu32 ": when the files are loaded in this "
                                   "order the BRF loader keeps the first and binds an import of "
                                   "this one to it",
                                   xi->name, xi->linked, xj->name, xj->file, xj->line))
            {
                return;
            }
            break; /* one finding per declaration */
        }
    }
    cross_file_imports_100(exports, out);
}

/* ---- one source -------------------------------------------------------------------- */

/* Order: the line as the compiler counts it, then the column. */
static int before_or_same(const lint_finding *a, const lint_finding *b)
{
    if (a->global_line != b->global_line)
    {
        return a->global_line < b->global_line;
    }
    return a->column <= b->column;
}

/* Sorts v[0..n) by position with a merge sort, which keeps findings at the same
 * position in the order they were made (qsort does not promise that). `tmp` is room
 * for n findings. */
static void sort_findings(lint_finding *v, lint_finding *tmp, size_t n)
{
    size_t half = n / 2;
    size_t i = 0;
    size_t j = half;
    size_t k = 0;

    if (n < 2)
    {
        return;
    }
    sort_findings(v, tmp, half);
    sort_findings(v + half, tmp, n - half);
    while (i < half && j < n)
    {
        tmp[k++] = before_or_same(&v[i], &v[j]) ? v[i++] : v[j++];
    }
    while (i < half)
    {
        tmp[k++] = v[i++];
    }
    while (j < n)
    {
        tmp[k++] = v[j++];
    }
    memcpy(v, tmp, n * sizeof *v);
}

/* Turn the compiler diagnostics of the source into findings. */
static void add_compiler_findings(const rule_input *in, tool_files *files)
{
    const char *name = in->name;
    const planc_diag *diag = in->diag;
    size_t ndiag = in->ndiag;
    lint_findings *out = in->out;
    size_t i;

    for (i = 0; i < ndiag; i++)
    {
        const planc_diag *d = &diag[i];
        const char *file = d->file != NULL ? d->file : name;
        const tool_file *tf = tool_files_find(files, file);
        uint32_t el = d->line;
        uint32_t ec = d->column + d->length;
        char id[12];
        finding_head h;

        /* The end of the stretch, from the text it lies in. Without the text (which
         * does not happen for a file this code read itself) the stretch is taken to
         * lie on one line. */
        if (tf != NULL)
        {
            tool_end_position(tf->text, tf->len, d->offset, d->length, d->line, d->column, &el,
                              &ec);
        }
        /* The id (docs/tools/lint-rules.md, the table at the top): C and three digits
         * for a message with the real compiler's text, F and four digits for one the
         * real compiler does not have (planc_diag_id from 1000 up in src/planc/fe/planc.h).
         * The text of a C message is passed on untouched: it is compared word for word
         * with the real compiler's (tests/tools/test_lint.c, compare_probe), so nothing
         * may be added to it or cut from it here. The "% 10000" only keeps the number
         * inside the 12 bytes of `id`. */
        snprintf(id, sizeof id, d->from_compiler ? "C%03d" : "F%04d", (int)d->id % 10000);
        h.severity = d->severity;
        h.from_compiler = d->from_compiler;
        h.line = d->line;
        h.column = d->column;
        h.end_line = el;
        h.end_column = ec;
        h.global_line = d->global_line;
        h.from_front_end = 1;
        h.diag = d->id;
        add_finding(out, &h, id, file, d->text != NULL ? d->text : "");
    }
}

/* Give the findings that lie in an included file a place in the source (src_line ...). */
static void note_include_sources(const rule_input *in, size_t first)
{
    const char *name = in->name;
    const char *text = in->text;
    size_t len = in->len;
    const planc_token *tok = in->tok;
    size_t ntok = in->ntok;
    lint_findings *out = in->out;
    size_t i;

    /* A finding in an included file: note the $INCLUDE command of the source it came
     * in through. The compiler's line count (global_line) runs through every line it
     * reads, so everything inside an included file - and inside the files that one
     * includes - has a count above its $INCLUDE line in the source and below the
     * source line after it. The command is therefore the last $INCLUDE of the source
     * whose count is below the finding's.
     * EVIDENCE for the count: probe PRE02 (docs/measurements/
     * preprocessor-keywords-2026-10-11.md: "the line number counts every line read,
     * through includes").
     * LIMIT: what decides is the file NAME of the finding (strcmp below). A message
     * about the text of a macro call carries the line of the call (probe MAC03,
     * docs/measurements/macros-using-2026-10-12.md 1.3); which file name the front
     * end gives such a message was not checked from here. An $INCLUDE that itself stands
     * in an included file is not a token of file 0, so
     * a finding below it is shown at the outer $INCLUDE - which is the place in the
     * open file. */
    for (i = first; i < out->n; i++)
    {
        lint_finding *x = &out->v[i];
        const planc_token *inc = NULL;
        size_t t;

        if (strcmp(x->file, name) == 0)
        {
            continue;
        }
        x->in_source = 0;
        for (t = 0; t < ntok; t++)
        {
            const planc_token *k = &tok[t];
            if (k->file == 0 && k->kind == PLANC_TOK_DIRECTIVE && k->sub == PLANC_CMD_INCLUDE &&
                k->global_line < x->global_line)
            {
                inc = k;
            }
        }
        if (inc != NULL)
        {
            x->src_line = inc->line;
            x->src_column = inc->column;
            tool_end_position(text, len, inc->offset, inc->length, inc->line, inc->column,
                              &x->src_end_line, &x->src_end_column);
        }
        else
        {
            /* No such command in the token list. Then the place is not known, and the
             * finding is shown at the very start of the source so that it is not lost. */
            x->src_line = x->src_end_line = 1;
            x->src_column = x->src_end_column = 1;
        }
    }
}

/* Sort what this source added: the lint findings were made after the
 * diagnostics and belong between them. */
static void sort_new_findings(lint_findings *out, size_t first)
{
    if (!out->failed && out->n - first > 1)
    {
        size_t n = out->n - first;
        lint_finding *tmp = (lint_finding *)malloc(n * sizeof *tmp);

        if (tmp == NULL)
        {
            out->failed = 1;
        }
        else
        {
            sort_findings(out->v + first, tmp, n);
            free(tmp);
        }
    }
}

int lint_analyse(const char *name, const char *text, size_t len, tool_files *files, int target,
                 lint_findings *out)
{
    return lint_analyse_exports(name, text, len, files, target, out, NULL);
}

int lint_analyse_exports(const char *name, const char *text, size_t len, tool_files *files,
                         int target, lint_findings *out, lint_exports *exports)
{
    planc_options opt;
    planc_source *src;
    planc_result *res;
    const planc_diag *diag;
    const planc_token *tok;
    size_t ndiag = 0;
    size_t ntok = 0;
    size_t first = out->n;
    rule_input in;

    if (!tool_files_add_text(files, name, text, len))
    {
        return 0;
    }
    /* RULE (decided by the owner 2026-10-12): the linter and the language server report
     * EVERY malformed token. The memset leaves max_chained_illegal_characters at 0, which
     * means no limit, and it must stay 0 here.
     * WHY: the real PLANC-500 G prints nothing more after the fourth ILLEGAL CHARACTER
     * in a row with no good statement between them (probes LEX48, LEX65, LEX66:
     * docs/measurements/lexer-2026-10-11.md, "What the compiler does after ILLEGAL
     * CHARACTER"). That looks like a fault of the real compiler. The compiler driver
     * copies it (src/planc/driver/planc.c sets 4) so that its messages are the real ones; a
     * tool that helps somebody fix a file must not go quiet.
     * LIMIT: so for a source with such a chain planc --lint prints more than planc and
     * more than the real compiler; the C ids are the same, the list is longer. No case
     * in tests/tools/test_lint.c checks this; the front end's own cases are
     * diag_text.chain_no_limit_reports_every_illegal_character and its two
     * neighbours in tests/unit/test_diag_text.c.
     * This function is also what the language server runs for its diagnostics
     * (publish_diagnostics in src/planc/lsp/server.c), so the rule holds there through here. */
    memset(&opt, 0, sizeof opt);
    opt.keep_comments = 1; /* rule L001 reads the comments */
    /* 0 is "the front end's default", which is 500. The target changes what the front
     * end reports, not only $TARGET-MACHINE: an imported array without bounds is the
     * error ARRAY BOUNDS MISSING for the ND-500 and no error for 100 (probe BE34,
     * docs/measurements/backend-2026-10-11.md 1.21). data_layout is left 0 on
     * purpose: the tools keep the ND-500 sizes whatever the target (the note at
     * planc_options.data_layout in src/planc/fe/planc.h). */
    opt.target_machine = target;
    opt.include = tool_include;
    opt.include_user = files;
    src = planc_source_from_buffer(name, text, len);
    res = src != NULL ? planc_analyse(src, &opt) : NULL;
    if (res == NULL)
    {
        planc_source_free(src);
        return 0;
    }


    diag = planc_diagnostics(res, &ndiag);
    tok = planc_tokens(res, &ntok);
    in.name = name;
    in.text = text;
    in.len = len;
    in.tok = tok;
    in.ntok = ntok;
    in.diag = diag;
    in.ndiag = ndiag;
    in.res = res;
    in.target = target;
    in.out = out;
    add_compiler_findings(&in, files);
    note_include_sources(&in, first);
    rule_comment_words(&in);
    rule_output_width(&in);
    rule_export_names_100(&in);
    rule_import_differs(&in);
    keep_exports_100(&in, exports);

    planc_free(res);
    planc_source_free(src);

    sort_new_findings(out, first);
    return !out->failed && !files->failed;
}

/* ---- modern messages ------------------------------------------------------------------ */

/* The bytes of line `line` (1-based) of a text, without its line end; NULL when the text has
 * no such line. A line ends with CR LF, LF or CR, as the front end reads them. */
static const char *line_of(const char *src, size_t len, uint32_t line, size_t *out_len)
{
    size_t i = 0;
    uint32_t at = 1;
    size_t start;
    if (src == NULL || line == 0)
    {
        return NULL;
    }
    while (at < line && i < len)
    {
        if (src[i] == '\r')
        {
            at++;
            i += (i + 1 < len && src[i + 1] == '\n') ? 2 : 1;
            continue;
        }
        if (src[i] == '\n')
        {
            at++;
        }
        i++;
    }
    if (at != line || i > len)
    {
        return NULL;
    }
    start = i;
    while (i < len && src[i] != '\n' && src[i] != '\r')
    {
        i++;
    }
    *out_len = i - start;
    return src + start;
}

int lint_explain(sbuf *out, const char *code)
{
    const planc_message *e = planc_message_by_code(code);
    char shown[16];
    if (e == NULL)
    {
        return 0;
    }
    planc_message_code(e->id, e->real[0] != '(', shown, sizeof shown);
    sbuf_addf(out, "%s (%s): %s\n\n%s\n", shown, e->code, e->modern, e->plain);
    if (e->help[0] != 0)
    {
        sbuf_addf(out, "\nhelp: %s\n", e->help);
    }
    if (e->real[0] != '(')
    {
        sbuf_addf(out, "\nThe real compiler (PLANC-500 G) says: %s\n", e->real);
    }
    else
    {
        sbuf_addf(out, "\nThe real compiler has no text for this: %s\n", e->real);
    }
    return 1;
}

uint32_t lint_line_part(const char *src, size_t len, uint32_t line, uint32_t column)
{
    size_t ll = 0;
    const char *l = line_of(src, len, line, &ll);
    return planc_line_part(l, ll, column);
}

void lint_modern_help(planc_diag_id diag, const char *text, const char *src, size_t len,
                      uint32_t line, char *buf, size_t n)
{
    size_t ll = 0;
    const char *l = line_of(src, len, line, &ll);
    planc_message_help(diag, text, l, ll, buf, n);
}

void lint_render_modern(sbuf *out, const lint_modern_msg *m)
{
    size_t ll = 0;
    const char *l = line_of(m->src, m->src_len, m->line, &ll);
    sbuf_addf(out, "%s:%" PRIu32 ":%" PRIu32 ": %s[%s]: %s\n", m->file, m->line, m->column,
              m->severity == PLANC_SEV_ERROR ? "error" : "warning", m->code, m->text);
    if (l != NULL)
    {
        char num[16];
        size_t w;
        size_t i;
        size_t col = m->column ? (size_t)m->column - 1 : 0;
        size_t end = m->end_line == m->line && m->end_column > m->column ? (size_t)m->end_column - 1
                                                                       : ll;
        snprintf(num, sizeof num, "%" PRIu32, m->line);
        w = strlen(num);
        sbuf_addf(out, " %s | ", num);
        sbuf_add(out, l, ll);
        sbuf_addc(out, '\n');
        sbuf_addc(out, ' ');
        for (i = 0; i < w; i++)
        {
            sbuf_addc(out, ' ');
        }
        sbuf_adds(out, " | ");
        if (col > ll)
        {
            col = ll;
        }
        if (end > ll)
        {
            end = ll;
        }
        for (i = 0; i < col; i++)
        {
            sbuf_addc(out, l[i] == '\t' ? '\t' : ' '); /* a tab stays a tab, so the marker lines up */
        }
        sbuf_addc(out, '^');
        for (i = col + 1; i < end; i++)
        {
            sbuf_addc(out, '~');
        }
        sbuf_addc(out, '\n');
    }
    if (m->help != NULL && m->help[0] != 0)
    {
        sbuf_addf(out, "help: %s\n", m->help);
    }
}
