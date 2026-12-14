/*
 * macros.inc - $MACRO ... $ENDMACRO and the calls of macros. Part of parse.c (included
 * there after directives.inc); kept in a file of its own only for size.
 *
 * The manual gives one page (RM 10790-10850, rules C-016 to C-024 of
 * docs/spec/routines-modules-commands.md). Everything below that the page does not say
 * was measured on the real PLANC-500 G with the probes tests/oracle/pre/MACnn.PLNC and is
 * written down in docs/measurements/macros-using-2026-10-12.md section 1 ("M 1.n" below).
 *
 * WHERE EXPANSION HAPPENS, AND WHY
 *
 * The real compiler replaces a call by text while it reads the source: the parameters
 * "INTEGER" and "2" make the one word INTEGER2 (probe MAC20), a call may stand anywhere
 * in a statement (probe MAC06), and the text of a call is read again from its first
 * character, so a call inside it is carried out too (probes MAC13, MAC16). That is the
 * level of the character reader.
 *
 * But whether a name IS a macro is a question for the symbol table: a macro cannot have the
 * name of a data-element (probe MAC04), and a macro defined inside a routine is gone after
 * its ENDROUTINE (probe MAC15). And a definition or a call inside text that $IF skips is
 * not there at all (probe MAC22) - $IF is worked out by the parser, because its test may
 * use names the program declares.
 *
 * Our lexer runs over a whole file before the parser starts, so it cannot know either
 * thing. Therefore the parser does it, at the one place where it takes the next token
 * (tk() in parse.c):
 *
 *   - the text of a macro body and the parameters of a call are taken from the SOURCE
 *     TEXT, by the offsets of the tokens around them - never from tokens;
 *   - the text of the call is built, given to the lexer as a source of its own, and the
 *     tokens that come back take the place of the tokens of the call.
 *
 * The end of that text is a token boundary in the real compiler as well: a call that
 * gives INTEGER, followed directly by 2 in the source, is INTEGER and then 2 (probe
 * MAC20). So nothing is lost by working on the token list.
 *
 * Each such text is entered in res->files like an included file (a token's `file` and
 * `offset` say where in it the token is; that is how the parameters of a call inside the
 * text are found), but it is not a file: its tokens and messages carry the line of the
 * call (probe MAC03), and p->file_depth says how many calls deep it is.
 *
 * WHAT MUST NOT BE "TIDIED UP"
 *
 *   - The body keeps EVERY line end, also the one of its last line (M 1.2). So the
 *     manual's own example (RM 10818) does not compile on the real compiler: probe MAC01,
 *     nine messages for the one line. A body without a line end at its end is written
 *     with $ENDMACRO on the last body line (probe MAC07) or with '&' at the end of that
 *     line (probes MAC06, MAC20). Do not strip the last line end to make the manual's
 *     example work.
 *   - Macro names are not looked for inside a string or a comment (probe MAC26). That
 *     comes for free here: only a name TOKEN is ever looked up (tk() in parse.c).
 *   - A $IF in a body is worked out each time the macro is called (probes MAC16, MAC04;
 *     with a CONSTANT that is FALSE the call leaves nothing: tutorial program ch15/T1512,
 *     docs/tutorial/new-findings.md B.12). That also comes for free: the text of the call
 *     is lexed and parsed as source.
 *
 * OPEN
 *
 *   - What the real compiler reads after a call that cannot be carried out is BUGS.md B1
 *     (see bad_call).
 *   - The follow-on messages for the manual's example (MAC01) differ from the real
 *     compiler's: BUGS.md B2; the probe is named in tests/oracle/TEXT-OPEN.
 */

/* The real compiler carries out 15 calls inside each other and refuses the 16th (probe
 * MAC21: the body was read 15 times). The message speaks of includes as well; how an
 * $INCLUDE counts towards the 15 is not measured, and it is not counted here. */
#define MACRO_MAX_DEPTH 15

/* A formal parameter is one byte of the body (fe_macro), so there cannot be more.
 *
 * How that byte works: copy_body() writes a reference as 0x80 + the number of the formal,
 * and expand_macro() takes every body byte with bit 7 set for a reference. That is safe
 * only because text_at() takes the parity bit off every source byte, so plain text in a
 * body never has bit 7 set. Whoever changes text_at() to keep 8-bit text has to change
 * this coding too. 100 is a limit of ours (7 bits would hold 128); how many formal
 * parameters PLANC-500 G takes is not measured, and more than 100 is refused with an
 * error of our own in define_macro(). */
#define MACRO_MAX_FORMALS 100

/* A byte of the text of file `file`, without its parity bit; -1 after the end. */
static int text_at(parser *p, int file, uint32_t pos)
{
    const planc_source *s = p->res->files[file];
    return pos < s->len ? (uint8_t)s->text[pos] & 0x7F : -1;
}

static int is_line_end(int c)
{
    return c == '\r' || c == '\n';
}

static int is_name_char(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}

static int is_name_start(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/* Names are compared in upper case (RM 3354). */
static int fold_upper(int c)
{
    return (c >= 'a' && c <= 'z') ? c - 0x20 : c;
}

/* Is `c` a character that the lexer puts into a run of operator characters? The same rule
 * as is_run_char() in lexer.c; needed here to know whether a double quote in a macro body
 * starts a parameter or goes on a run (M 1.6).
 *
 * Must stay in step with is_solo() and is_run_char() in lexer.c: the list of characters
 * below is is_solo()'s ('_' is in is_name_char here). The double quote itself is an
 * operator character by this rule, as in the lexer (probes MAC11, MAC12). '$' goes on with a
 * run but starts none; body_copy_text_char() handles it before this is asked. */
static int is_operator_char(int c)
{
    if (c <= ' ' || c >= 0x7F || is_name_char(c))
    {
        return 0;
    }
    return !(c == '(' || c == ')' || c == ',' || c == ';' || c == '\'' || c == '#' || c == '$' ||
             c == '@');
}

static int file_depth(parser *p, int file)
{
    return (size_t)file < p->nfile_depth ? p->file_depth[file] : 0;
}

static void set_file_depth(parser *p, int file, int depth)
{
    if ((size_t)file >= p->nfile_depth)
    {
        size_t n = p->nfile_depth ? p->nfile_depth * 2 : 64;
        uint8_t *d;
        while (n <= (size_t)file)
        {
            n *= 2;
        }
        d = fe_alloc(p->res, n);
        memset(d, 0, n);
        if (p->nfile_depth)
        {
            memcpy(d, p->file_depth, p->nfile_depth);
        }
        p->file_depth = d;
        p->nfile_depth = n;
    }
    p->file_depth[file] = (uint8_t)depth;
}

/* Puts the `nins` tokens of `ins` in the place of the tokens [from, to) of the list.
 *
 * Only tokens at or after the parser's place are ever replaced, so the token numbers that
 * syntax-tree nodes hold (fe_node.tok) stay right. The list is changed where it lies when
 * there is room; when it has to grow, the old one is kept until planc_free, because
 * callers hold pointers to tokens they have already passed. */
static void replace_tokens(parser *p, size_t from, size_t to, const planc_token *ins, size_t nins)
{
    planc_result *res = p->res;
    size_t nold = res->ntokens;
    size_t nnew = nold - (to - from) + nins;

    if (nnew > res->captokens)
    {
        size_t cap = nnew + (nnew / 2) + 64;
        planc_token *all = malloc(cap * sizeof *all);
        if (!all)
        {
            fputs("libplancfe: out of memory\n", stderr);
            abort();
        }
        memcpy(all, res->tokens, from * sizeof *all);
        memcpy(all + from + nins, res->tokens + to, (nold - to) * sizeof *all);
        fe_keep(res, res->tokens);
        res->tokens = all;
        res->captokens = cap;
    }
    else
    {
        memmove(res->tokens + from + nins, res->tokens + to, (nold - to) * sizeof *res->tokens);
    }
    if (nins)
    {
        memcpy(res->tokens + from, ins, nins * sizeof *ins);
    }
    res->ntokens = nnew;
    p->t = res->tokens;
    p->n = nnew;
    p->not_macro = 0;
}

/* Makes tokens of `text`, which stands at the token `at` (a macro call, or a $MACRO line
 * that is compiled as PLANC text). The text becomes a source of its own, `depth` calls
 * deep. Returns the tokens without the end-of-file token, to be freed by the caller. */
static planc_token *lex_text(parser *p, const char *text, size_t len, const planc_token *at,
                             int depth, size_t *count)
{
    planc_result *res = p->res;
    planc_token *old = res->tokens;
    planc_token *made;
    planc_token position = *at;
    size_t nold = res->ntokens;
    size_t capold = res->captokens;
    planc_source *src = planc_source_from_buffer(res->files[at->file]->name, text, len);
    int file = fe_add_macro_text(res, src);

    set_file_depth(p, file, depth);
    res->tokens = NULL;
    res->ntokens = res->captokens = 0;
    fe_lex_expansion(res, src, file, &position);
    made = res->tokens;
    *count = res->ntokens - 1;
    res->tokens = old;
    res->ntokens = nold;
    res->captokens = capold;
    return made;
}

/* A message of the real compiler that does not depend on what the parser thinks of the
 * statement around it: the real compiler gives these while it reads the source. */
static void macro_diag(parser *p, const planc_token *at, planc_severity sev, planc_diag_id id,
                       const char *text)
{
    diag_at(p, at, sev, id, text);
}

/* A situation in a macro that was not measured on the real compiler. It is an error of
 * ours, never a guess at what the real one would do. */
static void macro_not_measured(parser *p, const planc_token *at, const char *what)
{
    char buf[240];
    snprintf(buf, sizeof buf, "macro: %s (what PLANC-500 does here is not measured)", what);
    fe_diag(p->res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, at, buf);
    p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
}

/* A call that cannot be carried out. What the real compiler compiles in its place is
 * something it reports as ILLEGAL CHARACTER (probes MAC05, MAC14, MAC17, MAC18, MAC21), so
 * the call becomes what the lexer makes of a malformed token: one error token that takes
 * the rest of its line with it, line end included (lexer.c, illegal_character). `say` is 0
 * when no ILLEGAL CHARACTER was measured for the case.
 *
 * What follows the call is then what follows any malformed token: the error catchers of
 * parse.c (catcher_skip; docs/measurements/recovery-2026-10-15.md). Not measured: whether
 * the real compiler's catchers treat a failed macro call the same way as a malformed
 * token met by the scanner; the five probes named above match as they stand. */
static void bad_call(parser *p, size_t at, int say)
{
    planc_token err = p->t[at];
    size_t j = at;
    int file = err.file;

    while (p->t[j].kind != PLANC_TOK_EOF && p->t[j].file == file &&
           !(p->t[j].kind == PLANC_TOK_EOS && p->t[j].sub == '\n'))
    {
        j++;
    }
    if (p->t[j].kind == PLANC_TOK_EOS && p->t[j].file == file)
    {
        j++;
    }
    /* what the lexer said about the text that is dropped */
    if (j > at + 1)
    {
        drop_diagnostics(p, file, p->t[at + 1].offset, p->t[j - 1].offset + p->t[j - 1].length + 1);
    }
    err.kind = PLANC_TOK_ERROR;
    err.sub = PLANC_D_ILLEGAL_CHARACTER;
    replace_tokens(p, at, j, &err, 1);
    if (say)
    {
        macro_diag(p, &p->t[at], PLANC_SEV_ERROR, PLANC_D_ILLEGAL_CHARACTER,
                   planc_message_text(PLANC_D_ILLEGAL_CHARACTER));
    }
}

/* ---- the call ---------------------------------------------------------------------- */

typedef struct
{
    uint32_t start; /* in the text of the file the call stands in */
    uint32_t len;
} macro_actual;

/* Reads the actual parameters from the source text, starting after the '('. RM 10834: a
 * parameter is any text without ',' ')' and '"'; one that needs a comma or a right
 * parenthesis stands between double quotes. Measured (M 1.4): blanks are part of the
 * parameter, letters keep their case, and "()" is one empty parameter.
 * Returns the number of parameters and sets *end to the offset after the ')'; -1: the list
 * is not closed on its line; -2: a case that is not measured (*why says which).
 *
 * The FIRST ')' outside double quotes ends the list - parentheses are not counted. So
 * p(1,f(2)) has the parameters "1" and "f(2", and the ')' left over stays in the source
 * (probe MAC14). A parameter that is itself a macro call, show(square(a)), fails the same
 * way; written in double quotes, show("square(a)"), it works (tutorial programs
 * ch15/T1511 and ch15/T1504, docs/tutorial/new-findings.md B.12). Do not add bracket
 * matching here: the real compiler has none.
 *
 * Not measured and refused (M 1.6, last paragraph): a double quote inside a parameter
 * that does not start with one; text between the closing quote of a parameter and the
 * ',' or ')'; a quoted parameter that is not closed on its line; a list that goes on
 * after '&' (M 1.7). */
static int read_actuals(parser *p, int file, uint32_t pos, macro_actual *act, uint32_t *end,
                        const char **why)
{
    int n = 0;

    for (;;)
    {
        uint32_t start = pos;
        int c = text_at(p, file, pos);

        /* Blanks in front of a parameter in double quotes: the quote still opens the
         * parameter. Measured on PLANC-500 G with the tutorial program
         * tests/tutorial/ch15/T1504 line 27, show('a + 1 squared is', "square(a + 1)") -
         * a blank stands between the comma and the quote, the program compiles and
         * prints 64 - and with probe tests/oracle/pre MAC31. Whether those blanks belong
         * to the parameter cannot be seen where the parameter is used as code; here they
         * are left out, like the quotes (BUGS.md T13). */
        if (c == ' ' || c == '\t')
        {
            uint32_t q = pos;
            int d;
            while ((d = text_at(p, file, q)) == ' ' || d == '\t')
            {
                q++;
            }
            if (d == '"')
            {
                pos = q;
                c = d;
            }
        }
        if (c == '"')
        {
            start = ++pos;
            while ((c = text_at(p, file, pos)) >= 0 && c != '"' && !is_line_end(c))
            {
                pos++;
            }
            if (c != '"')
            {
                *why = "a parameter in double quotes that is not closed on its line";
                return -2;
            }
            if (n < MACRO_MAX_FORMALS)
            {
                act[n].start = start;
                act[n].len = pos - start;
            }
            c = text_at(p, file, ++pos);
            if (c != ',' && c != ')')
            {
                *why = "text after a parameter in double quotes";
                return -2;
            }
        }
        else
        {
            uint32_t last = pos; /* after the last character that is not a blank */
            while ((c = text_at(p, file, pos)) >= 0 && c != ',' && c != ')' && c != '"' &&
                   !is_line_end(c))
            {
                pos++;
                if (c != ' ' && c != '\t')
                {
                    last = pos;
                }
            }
            if (c == '"')
            {
                *why = "a double quote inside a parameter";
                return -2;
            }
            if (c < 0 || is_line_end(c))
            {
                if (last > start && text_at(p, file, last - 1) == '&')
                {
                    *why = "a parameter list that goes on after '&'";
                    return -2;
                }
                return -1;
            }
            if (n < MACRO_MAX_FORMALS)
            {
                act[n].start = start;
                act[n].len = pos - start;
            }
        }
        n++;
        pos++; /* the ',' or the ')' */
        if (c == ')')
        {
            break;
        }
    }
    *end = pos;
    return n;
}

/* One call of a macro as expand_macro reads it. */
typedef struct
{
    size_t at;          /* index of the name token */
    size_t last;        /* index of the last token of the call */
    planc_token call;   /* the name token */
    uint32_t end;       /* offset just after the call in its file */
    int file;
    int nact;
    macro_actual act[MACRO_MAX_FORMALS];
} macro_call;

/* Reads the parameter list of a call of a macro that has formals. Returns 1 when the call is
 * read; 0 when a message was given and the call was dealt with (bad_call), so that the caller
 * returns 1 at once. */
static int macro_read_call(parser *p, const fe_macro *m, macro_call *c)
{
    const char *why = NULL;
    size_t j = c->at + 1;
    size_t at = c->at;
    int file = c->file;
    planc_token *call = &c->call;

    /* A macro with parameters is called with a '(' after the name; blanks may stand
     * between (probe MAC01, "show (i)"). A macro without parameters takes none: a
     * "()" after it stays in the source (probe MAC10). */
    while (p->t[j].kind == PLANC_TOK_COMMENT)
    {
        j++;
    }
    if (p->t[j].file != file)
    {
        macro_not_measured(p, call,
                           "a call at the end of the text of another call, "
                           "without its parameters");
        bad_call(p, at, 0);
        return 0;
    }
    if (!(p->t[j].kind == PLANC_TOK_PUNCT && p->t[j].sub == '('))
    {
        /* probe MAC05: this message, and then the real compiler never finishes */
        /* (Ours gives the message and goes on with the next line. There is no
         * behaviour of the real compiler to copy after it: it reads to the end of the
         * file and prints no summary line.) */
        char buf[200];
        expects_text(buf, sizeof buf, "(", tok_name(&p->t[j]));
        bad_call(p, at, 0);
        macro_diag(p, &p->t[at], PLANC_SEV_ERROR, PLANC_D_EXPECTS, buf);
        return 0;
    }
    c->nact = read_actuals(p, file, p->t[j].offset + 1, c->act, &c->end, &why);
    if (c->nact == -2)
    {
        macro_not_measured(p, call, why);
        bad_call(p, at, 0);
        return 0;
    }
    if (c->nact == -1)
    {
        /* the list does not end on its line: probe MAC14 */
        bad_call(p, at, 1);
        return 0;
    }
    if (c->nact != m->nformals)
    {
        /* Too few or too many (probes MAC05, MAC17, MAC18): the warning, and then the
         * real compiler compiles the body with something in the place of a parameter
         * that it reports as ILLEGAL CHARACTER. Which parameter that is depends on
         * the numbers in a way that was not worked out (M 1.5), so the body is not
         * compiled here at all.
         *
         * Limit, and a known difference: the real compiler DOES compile part of the
         * body (listing of MAC17: "7 =: A" is compiled for p(7); MAC18: "8 =: B" for
         * p(7,8,9)). The two messages are the real ones and the program is in error
         * either way; what differs is which statements of the body were seen. Note
         * the severities: INVALID PARAMETER LIST is a WARNING here, the error is the
         * ILLEGAL CHARACTER that follows. Do not make the warning an error. */
        macro_diag(p, call, PLANC_SEV_WARNING, PLANC_D_INVALID_PARAMETER_LIST,
                   planc_message_head_str(PLANC_D_INVALID_PARAMETER_LIST));
        bad_call(p, at, 1);
        return 0;
    }
    /* the tokens the lexer made of the call */
    c->last = j;
    while (p->t[c->last].kind != PLANC_TOK_EOF && p->t[c->last].file == file &&
           p->t[c->last].offset < c->end)
    {
        if (p->t[c->last].offset + p->t[c->last].length > c->end)
        {
            /* a string or a comment that starts inside the parameters and ends after
             * them: the lexer read the rest of the line differently from what a
             * parameter list means */
            macro_not_measured(p, call,
                               "an apostrophe or a '%' in the parameters "
                               "that takes text after the call with it");
            bad_call(p, at, 0);
            return 0;
        }
        c->last++;
    }
    /* what the lexer said about the parameters as if they were PLANC text */
    drop_diagnostics(p, file, call->offset + call->length, c->end);
    return 1;
}

/* The text of a call: the body, with every reference replaced by its parameter as written. */
static void macro_call_text(parser *p, const fe_macro *m, const macro_call *c, fe_buf *text)
{
    uint32_t i;

    fe_buf_init(text);
    for (i = 0; i < m->body_len; i++)
    {
        uint8_t ch = (uint8_t)m->body[i];
        if (ch & 0x80)
        {
            const macro_actual *a = &c->act[ch & 0x7F];
            uint32_t q;
            for (q = 0; q < a->len; q++)
            {
                fe_buf_put(text, text_at(p, c->file, a->start + q));
            }
        }
        else
        {
            fe_buf_put(text, ch);
        }
    }
}

/* The parser is at a name. If the name is a macro, the call is replaced by the tokens of
 * its text (or by an error token) and 1 is returned: the parser looks again. */
static int expand_macro(parser *p)
{
    size_t at = p->i;
    size_t nmade = 0;
    fe_sym *y;
    fe_macro *m;
    macro_call c;
    int depth;
    planc_token *made;
    fe_buf text;

    c.at = at;
    c.last = at + 1;
    c.call = p->t[at];
    c.end = c.call.offset + c.call.length;
    c.file = c.call.file;
    c.nact = 0;

    if (p->not_macro == at + 1)
    {
        return 0;
    }
    /* lookup() compares the first ten characters only, as for every name: `verylongname2`
     * calls the macro `verylongname1` (probe MAC15). It looks in every scope around the
     * call, and a macro defined inside a routine lives in that routine's scope, so it is
     * gone after the ENDROUTINE (probe MAC15: ILLEGAL SYNTAX "LOC" in the next routine). */
    y = lookup(p, c.call.text);
    if (!y || y->kind != SY_MACRO)
    {
        p->not_macro = at + 1;
        return 0;
    }
    m = y->macro;

    depth = file_depth(p, c.file) + 1;
    if (depth > MACRO_MAX_DEPTH)
    {
        /* PLANC-500 G checks the depth before it opens the text (08001CBC: depth word
         * 080073C0 >= 15 gives the message and returns with the error mark). It has two
         * places that open a macro's text: 0800C55B for a macro with no parameters and
         * 0800C5BD for one with parameters (which first moves the read place back two
         * characters, 0800C5B1). Measured, G and PLANC-100 F alike (BUGS.md B23):
         *   - no parameters (QP13 to QP15, "m + 1" 16 deep): the message, then the rest
         *     of the line the call stands in is gone with no other message, and reading
         *     goes on behind it: the " + 1" of the 14 texts around it give 14 ILLEGAL
         *     DATA TYPE "+";
         *   - with parameters (MAC21, "r("n")"): the message and ILLEGAL CHARACTER, the
         *     rest of the line gone (bad_call).
         * Why the second gives ILLEGAL CHARACTER (what G reads after it moved back) is
         * not read; the two measured shapes are what is built. */
        macro_diag(p, &c.call, PLANC_SEV_ERROR, PLANC_D_TOO_MANY_NESTED,
                   planc_message_text(PLANC_D_TOO_MANY_NESTED));
        if (m->nformals > 0)
        {
            bad_call(p, at, 1); /* probe MAC21 */
        }
        else if (p->res->opt.target_machine == 100)
        {
            /* PLANC-100 F (read in nd100/PLANC-100-F00.PROG, instruction trace of QP15 on
             * nd100x; BUGS.md B23): the scanner (514b) finds the name is a macro (kind 4BH,
             * 5193-519b) and calls the macro opener 53c9 (519e). With no parameters
             * (53ce-53cf: count word +12 is 0, on to 5420) the opener sets 2 in the read
             * state (5455-5457) and calls the depth check 0b68 (5458), which raises with
             * code 0 (0b6f-0b73, 1599). The error goes out of the opener (5459), the scanner
             * (519f) and the word reader 54cb (54cf), all through their error exits, NOT
             * through the scanner's own error exit 04b6: the line is not cut, and the rest
             * of the text line behind the name is still there to read. In the first word of
             * a statement the error comes back in the statement tail (1cd8) and goes to the
             * body list's catcher 1c3a, the path of a malformed first word
             * (next_line_joins): the words up to the end of the statement are skipped and
             * the word before the stopper is read again. Measured (tests/oracle100-fe
             * QP13-QP15, QP67-QP76, QP78-QP80): text "rr + 1" leaves "1", a statement of
             * its own: WARNING EXPRESSION DOES NOT STORE A VALUE; "rr x1 x2 x3" leaves X3, "rr x1 ; x2"
             * X1 then X2, a text line with nothing behind the name nothing. Inside an
             * expression the same error token goes to the expression's catcher (6254).
             * So here the name becomes a malformed token and the rest of the line stays. */
            planc_token err = p->t[at];
            err.kind = PLANC_TOK_ERROR;
            err.sub = PLANC_D_TOO_MANY_NESTED;
            err.ivalue = 0;
            replace_tokens(p, at, at + 1, &err, 1);
        }
        else
        {
            size_t j = at;
            while (p->t[j].kind != PLANC_TOK_EOF && p->t[j].file == c.file &&
                   !(p->t[j].kind == PLANC_TOK_EOS && p->t[j].sub == '\n'))
            {
                j++;
            }
            if (j > at + 1)
            { /* what the lexer said about the text that is gone */
                drop_diagnostics(p, c.file, p->t[at + 1].offset,
                                 p->t[j - 1].offset + p->t[j - 1].length + 1);
            }
            replace_tokens(p, at, j, NULL, 0); /* the line end stays: probes QP13-QP15 */
        }
        return 1;
    }
    if (p->res->nfiles >= 60000)
    { /* a token names its file in 16 bits */
        macro_not_measured(p, &c.call, "more than 60000 macro calls in one compilation");
        bad_call(p, at, 0);
        return 1;
    }

    if (m->nformals > 0 && !macro_read_call(p, m, &c))
    {
        return 1;
    }

    macro_call_text(p, m, &c, &text);
    made = lex_text(p, text.p ? text.p : "", text.n, &c.call, depth, &nmade);
    fe_buf_free(&text);
    replace_tokens(p, at, c.last, made, nmade);
    free(made);
    return 1;
}

/* ---- the definition ---------------------------------------------------------------- */

/* A place in the body of a macro, as a token to hang a message on: the line is counted
 * from the $MACRO line (probes MAC11, MAC12: the warnings carry the line of the body
 * line). */
static planc_token body_place(const planc_token *cmd, uint32_t pos, uint32_t lines_down)
{
    planc_token t = *cmd;
    t.offset = pos;
    t.length = 1;
    t.line = cmd->line + lines_down;
    t.global_line = cmd->global_line + lines_down;
    t.column = 1;
    return t;
}

/* Where copy_body is in the text of a body. */
typedef enum
{
    BC_TEXT,
    BC_STRING,
    BC_COMMENT,
    BC_STRING_COMMENT
} body_where;

/* The state of one copy_body run, passed to the helpers below. */
typedef struct
{
    parser *p;
    const planc_token *cmd;
    int file;
    uint32_t pos;
    uint32_t to;
    uint32_t lines;
    int after_operator;
    int ok;
    body_where where;
    char (*formal)[PLANC_IDENT_SIGNIFICANT + 1];
    int nformals;
    fe_buf *out;
} body_copy;

/* A double quote in the text of a body (outside a string and a comment, not after an operator
 * character): a parameter reference "name", or one of the cases the comment of copy_body lists. */
static void body_copy_quote(body_copy *b)
{
    parser *p = b->p;
    int file = b->file;
    uint32_t to = b->to;
    planc_token here = body_place(b->cmd, b->pos, b->lines);
    uint32_t q = b->pos + 1;
    int which = -1;
    int next_c = text_at(p, file, q);

    if (q < to && is_name_start(next_c))
    {
        char key[PLANC_IDENT_SIGNIFICANT + 1];
        size_t n = 0;
        int f;
        while (q < to && is_name_char(text_at(p, file, q)))
        {
            if (n < PLANC_IDENT_SIGNIFICANT)
            {
                key[n++] = (char)fold_upper(text_at(p, file, q));
            }
            q++;
        }
        key[n] = 0;
        for (f = 0; f < b->nformals; f++)
        {
            if (strcmp(b->formal[f], key) == 0)
            {
                which = f;
            }
        }
    }
    else if (q < to && next_c == ')')
    {
        q++; /* probe MAC11: the character is lost */
    }
    else
    {
        macro_not_measured(p, &here,
                           "a double quote in a macro body that is not "
                           "followed by a name");
        fe_buf_put(b->out, '"');
        b->pos++;
        b->ok = 0;
        return;
    }
    if (which >= 0)
    {
        fe_buf_put(b->out, 0x80 | which);
    }
    else
    {
        macro_diag(p, &here, PLANC_SEV_WARNING, PLANC_D_MACRO_FORMAL,
                   planc_message_text(PLANC_D_MACRO_FORMAL));
        fe_buf_put(b->out, '"');
    }
    if (q < to && text_at(p, file, q) == '"')
    {
        q++;
    }
    else
    {
        macro_diag(p, &here, PLANC_SEV_WARNING, PLANC_D_MACRO_REFERENCE,
                   planc_message_text(PLANC_D_MACRO_REFERENCE));
    }
    b->pos = q;
    b->after_operator = 0;
}

/* The character c, already copied, was read in the text of a body (not in a string or a comment). */
static void body_copy_text_char(body_copy *b, int c)
{
    parser *p = b->p;

    if (c == '\'')
    {
        b->where = BC_STRING;
        b->after_operator = 0;
    }
    else if (c == '%' || c == '&')
    {
        /* doubled: one literal character, which the lexer puts into a run of
         * operator characters (lexer.c, C_LIT) */
        if (b->pos < b->to && text_at(p, b->file, b->pos) == c)
        {
            fe_buf_put(b->out, c);
            b->pos++;
            b->after_operator = 1;
        }
        else
        {
            if (c == '%')
            {
                b->where = BC_COMMENT;
            }
            b->after_operator = 0;
        }
    }
    else if (c == '#')
    {
        /* the next character is taken as it is (RM 3754) */
        if (b->pos < b->to && !is_line_end(text_at(p, b->file, b->pos)))
        {
            if (text_at(p, b->file, b->pos) == '"')
            {
                planc_token here = body_place(b->cmd, b->pos, b->lines);
                macro_not_measured(p, &here, "#\" in a macro body");
                b->ok = 0;
            }
            fe_buf_put(b->out, text_at(p, b->file, b->pos));
            b->pos++;
        }
        b->after_operator = 0;
    }
    else if (c == '$')
    {
        /* '$' goes on with a run of operator characters but never starts one (class 9 of the
         * real scanner, nd500/planc-500-g00.asm 08000F6E; is_run_char() in lexer.c): a run
         * stays open, no run is started */
    }
    else
    {
        b->after_operator = is_operator_char(c);
    }
}

/* The character c, already copied, was read inside a string of a body. */
static void body_copy_string_char(body_copy *b, int c)
{
    parser *p = b->p;

    if (c == '\'')
    {
        if (b->pos < b->to && text_at(p, b->file, b->pos) == '\'')
        {
            fe_buf_put(b->out, '\'');
            b->pos++;
        }
        else
        {
            b->where = BC_TEXT;
        }
    }
    else if (c == '%')
    {
        /* '%' is a comment inside a string too, '%%' one percent (probe LEX20) */
        if (b->pos < b->to && text_at(p, b->file, b->pos) == '%')
        {
            fe_buf_put(b->out, '%');
            b->pos++;
        }
        else
        {
            b->where = BC_STRING_COMMENT;
        }
    }
}

/* Copies the body [from, to) of file `file` into `out`, with every parameter reference
 * "name" turned into one byte (0x80 + the number of the formal).
 *
 * What a double quote in a body does, measured (M 1.6):
 *   - "x" with x a formal                  the parameter (probe MAC01)
 *   - directly after an operator character  it goes on that run of operator characters
 *     and is plain text: in ("x"+"y") the second quote of the +" is no reference, the
 *     body keeps +"Y" as written (probe MAC11)
 *   - "q" with q no formal                  warning ILLEGAL FORMAL PARAMETER IN MACRO, and
 *     one quote is left in the body (probe MAC12)
 *   - " followed by ')' and no closing "    that warning and then ILLEGAL PARAMETER
 *     REFERENCE IN MACRO BODY; the quote is left, the ')' is gone (probe MAC11)
 *   - in a string or in a comment          plain text: nothing is replaced and no
 *     message is given. 'say "x" now' with the formal x prints  say "x" now  (probe
 *     MAC27; tutorial program ch15/T1510); one quote alone in a string and one alone in a
 *     comment are taken (probes MAC28, MAC29); '"nosuch" and "x' prints as written
 *     (MAC30). BUGS.md A7, closed 2026-10-12. Believed before: "not measured, refused",
 *     so a macro the real compiler compiles got an error of our own.
 * A quote in any other place - after '#', before a blank, a digit or a line end, and in
 * front of '(' ',' '.' or ';' - was not measured and is refused. Returns 0 if something
 * was refused.
 *
 * The character after a quote that is no reference: probe MAC11 measured ')' - "the
 * quote is left, the ')' is gone". Until 2026-10-12 the code did the same for '(' ','
 * '.' and ';' by likeness. No probe was made for those four, so they are refused now
 * like every other place that is not measured (BUGS.md A14). */
static int copy_body(parser *p, const planc_token *cmd, int file, uint32_t from, uint32_t to,
                     char (*formal)[PLANC_IDENT_SIGNIFICANT + 1], int nformals, fe_buf *out)
{
    body_copy b;

    b.p = p;
    b.cmd = cmd;
    b.file = file;
    b.pos = from;
    b.to = to;
    b.lines = 1;
    b.after_operator = 0;
    b.ok = 1;
    b.where = BC_TEXT;
    b.formal = formal;
    b.nformals = nformals;
    b.out = out;

    while (b.pos < to)
    {
        int c = text_at(p, file, b.pos);

        if (is_line_end(c))
        {
            fe_buf_put(out, c);
            b.pos++;
            if (c == '\r' && b.pos < to && text_at(p, file, b.pos) == '\n')
            {
                fe_buf_put(out, '\n');
                b.pos++;
            }
            b.lines++;
            /* a comment ends with its line; a string does not (probe LEX19) */
            b.where = b.where == BC_COMMENT          ? BC_TEXT
                      : b.where == BC_STRING_COMMENT ? BC_STRING
                                                     : b.where;
            b.after_operator = 0;
            continue;
        }
        if (c == '"' && b.where == BC_TEXT && !b.after_operator)
        {
            body_copy_quote(&b);
            continue;
        }
        /* a double quote in a string or in a comment is a character like any other
         * (probes MAC27-MAC30): it is copied as it stands */
        fe_buf_put(out, c);
        b.pos++;
        if (b.where == BC_TEXT)
        {
            body_copy_text_char(&b, c);
        }
        else if (b.where == BC_STRING)
        {
            body_copy_string_char(&b, c);
        }
    }
    return b.ok;
}

/* The size of the buffer for a macro name. */
enum
{
    MACRO_NAME_SIZE = 64
};

/* The formal parameters of $MACRO, from the first character behind the "(". *ps moves past the list
 * and the blanks after it; *pnformals is how many were read. Returns the reason when the list is of a
 * shape that is refused, else NULL. */
static const char *macro_formals(const char **ps, char formal[][PLANC_IDENT_SIGNIFICANT + 1],
                                 int *pnformals)
{
    const char *s = *ps;
    const char *why = NULL;
    int nformals = 0;
    int g;

    for (;;)
    {
        size_t k = 0;
        while (*s == ' ' || *s == '\t')
        {
            s++;
        }
        if (!is_name_start(*s))
        {
            why = "a formal parameter that is not a name";
            break;
        }
        if (nformals == MACRO_MAX_FORMALS)
        {
            why = "more than 100 formal parameters";
            break;
        }
        /* The name of a formal is cut at ten characters like any name, here and where
         * a reference "name" is read in copy_body(). That the real compiler cuts
         * formals at ten is not measured (MAC15 measured it for the macro's own
         * name). Formal names live in a list of their own: they do not clash with
         * data-elements or with the formals of other macros (probe MAC08). What the
         * manual means by a formal that "clashes" (RM 11369) was not found. */
        while (is_name_char(*s))
        {
            if (k < PLANC_IDENT_SIGNIFICANT)
            {
                formal[nformals][k++] = (char)fold_upper(*s);
            }
            s++;
        }
        formal[nformals][k] = 0;
        for (g = 0; g < nformals; g++)
        {
            if (strcmp(formal[g], formal[nformals]) == 0)
            {
                why = "two formal parameters with the same name";
            }
        }
        nformals++;
        while (*s == ' ' || *s == '\t')
        {
            s++;
        }
        if (*s == ',')
        {
            s++;
            continue;
        }
        if (*s == ')')
        {
            s++;
        }
        else if (!why)
        {
            why = "a list of formal parameters that is not closed";
        }
        break;
    }
    while (*s == ' ' || *s == '\t')
    {
        s++;
    }
    *ps = s;
    *pnformals = nformals;
    return why;
}

/* The command line of $MACRO: the name, and the formal parameters in parentheses. Returns the
 * reason when the line is of a shape that is refused, else NULL. missing_end is set when the
 * definition has no $ENDMACRO. */
static const char *macro_command_line(const char *s, char name[MACRO_NAME_SIZE], size_t *pn,
                                      char formal[][PLANC_IDENT_SIGNIFICANT + 1], int *pnformals,
                                      int missing_end)
{
    size_t n = 0;
    int nformals = 0;
    const char *why = NULL;

    if (is_name_start(*s))
    {
        while (is_name_char(*s))
        {
            if (n < MACRO_NAME_SIZE - 1)
            {
                name[n++] = (char)fold_upper(*s);
            }
            s++;
        }
    }
    else
    {
        why = "$MACRO without a name";
    }
    name[n] = 0;
    while (*s == ' ' || *s == '\t')
    {
        s++;
    }
    if (!why && *s == '(')
    {
        s++;
        why = macro_formals(&s, formal, &nformals);
    }
    /* a comment may follow (probe MAC23) */
    if (!why && *s && !(s[0] == '%' && s[1] != '%'))
    {
        why = "text after the name and the parameters on the $MACRO line";
    }
    if (!why && missing_end)
    {
        why = "$MACRO without $ENDMACRO";
    }
    *pn = n;
    *pnformals = nformals;
    return why;
}

/* The name of the macro is taken. Returns 1 when the definition was dealt with (the error was
 * given and the tokens of the line were put back). */
static int macro_name_taken(parser *p, const planc_token *cmd, size_t at, const char *name)
{
    fe_sym *old;
    /* A macro shares its names with everything else. If the name is taken, the real
     * compiler gives the error and then compiles the rest of the line, the body and the
     * $ENDMACRO as the source text they are (probes MAC04, MAC19).
     *
     * This is an ERROR, where a data-element with a taken name is only a warning.
     *
     * When the name is already a MACRO, the name on the command line is read as the symbol
     * it expands to (the listing shows "1" under the "$MACRO m" line): see below, probes
     * MAC19 and MAD01-MAD04. */
    old = lookup(p, name); /* in every scope around: see declare */
    if (old)
    {
        char buf[120];
        planc_token *made;
        size_t nmade = 0;
        const char *shown = old->key;
        size_t keep = (size_t)-1;
        planc_token *body_toks = NULL;
        size_t nbody = 0;
        if (old->kind == SY_MACRO && old->macro && old->macro->nformals == 0 &&
            old->macro->body_len)
        {
            /* The name on the command line is a macro: the real compiler reads it as the
             * symbol it expands to, the FIRST word of the body, and drops the rest of the
             * body. A word that is taken is the name of the message; a number is not a name
             * and the message names the macro (probes MAC19, MAD01-MAD04). */
            size_t k;
            body_toks = lex_text(p, old->macro->body, old->macro->body_len, cmd, 0, &nbody);
            for (k = 0; k < nbody; k++)
            {
                if (body_toks[k].kind != PLANC_TOK_EOS && body_toks[k].kind != PLANC_TOK_COMMENT)
                {
                    break;
                }
            }
            if (k < nbody &&
                (body_toks[k].kind == PLANC_TOK_IDENT || body_toks[k].kind == PLANC_TOK_KEYWORD) &&
                lookup(p, body_toks[k].text) == NULL && body_toks[k].kind == PLANC_TOK_IDENT)
            {
                k = nbody; /* a new word: not measured, the old way */
            }
            if (k < nbody)
            {
                keep = k;
                if (body_toks[k].kind == PLANC_TOK_IDENT || body_toks[k].kind == PLANC_TOK_KEYWORD)
                {
                    shown = body_toks[k].text;
                }
            }
        }
        planc_message_put(PLANC_D_ALREADY_DECLARED, buf, sizeof buf, 0, shown, NULL);
        macro_diag(p, cmd, PLANC_SEV_ERROR, PLANC_D_ALREADY_DECLARED, buf);
        /* The command token stays in the list, in front of the tokens of its line: the
         * messages are put in the order of the token list, and this one comes first. */
        if (keep != (size_t)-1)
        {
            replace_tokens(p, at + 1, at + 1, body_toks + keep, 1);
            free(body_toks);
            p->i = at + 1;
            return 1;
        }
        free(body_toks);
        made = lex_text(p, cmd->text, strlen(cmd->text), cmd, 0, &nmade);
        replace_tokens(p, at + 1, at + 1, made, nmade);
        free(made);
        p->i = at + 1;
        return 1;
    }
    return 0;
}

/* An operator character that touches the $ENDMACRO: PLANC-500 never finishes on it (probe
 * MAC24). Returns 1 after the refusal. */
static int macro_end_blocked(parser *p, const planc_token *cmd, int file, uint32_t from,
                             uint32_t to)
{
    /* An operator character that touches the $ENDMACRO - on the same line, or on the line
     * before with '&' after it: the real compiler does not find the end of the definition
     * and never finishes (probe MAC24, a body that is "-&"). Refused.
     *
     * What was measured is ONE shape: the body line "-&" with $ENDMACRO on the next line.
     * The same-line shape ("-$ENDMACRO") is refused by likeness, not by a probe. The
     * double quote is left out of the test although it is an operator character: a body
     * that ends with a parameter reference and '&' - "p1""p2"& - is the working form of
     * probe MAC20. A doubled '&&' before the line end is a literal ampersand, not a
     * continuation, so it does not join the lines and is not looked at.
     *
     * A probe that makes the real compiler never finish costs the whole time limit of the
     * oracle harness; run a doubtful one with ORACLE_TIMEOUT=40. */
    {
        uint32_t q = to;
        if (q > from && text_at(p, file, q - 1) == '\n')
        {
            q--;
        }
        if (q > from && text_at(p, file, q - 1) == '\r')
        {
            q--;
        }
        if (q < to)
        { /* a line end: only '&' joins the lines */
            while (q > from && (text_at(p, file, q - 1) == ' ' || text_at(p, file, q - 1) == '\t'))
            {
                q--;
            }
            q = (q > from && text_at(p, file, q - 1) == '&' &&
                 !(q - 1 > from && text_at(p, file, q - 2) == '&'))
                    ? q - 1
                    : from;
        }
        if (q > from && is_operator_char(text_at(p, file, q - 1)) && text_at(p, file, q - 1) != '"')
        {
            fe_diag(p->res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, cmd,
                    "macro: an operator character directly in front of $ENDMACRO "
                    "(PLANC-500 never finishes on this)");
            p->res->diags[p->res->ndiags - 1].routine = p->res->routine;
            return 1;
        }
    }
    return 0;
}

/* For the tools: the name is read out of the command line and has no token of its own, so the
 * entry stands at the $MACRO command and runs to the end of the $ENDMACRO (token j). */
static void record_macro_symbol(parser *p, const planc_token *cmd, fe_sym *y, size_t j)
{
    {
        /* for the tools: the name is read out of the command line and has no token of
         * its own, so the entry stands at the $MACRO command and runs to the end of the
         * $ENDMACRO */
        planc_token at_cmd = *cmd;
        const planc_token *saved_stmt = p->stmt;
        int32_t idx;
        at_cmd.text = y->name;
        p->stmt = NULL;
        idx = sym_record(p, &at_cmd, PLANC_SYM_MACRO, y);
        p->stmt = saved_stmt;
        if (idx >= 0)
        {
            fe_symrec *sr = &p->res->symrecs[idx];
            uint32_t end = p->t[j].file == cmd->file ? p->t[j].offset + p->t[j].length : 0;
            sr->head_length = cmd->length;
            sr->info.decl_length = end > cmd->offset ? end - cmd->offset : 0;
            sr->closed = 1;
        }
    }
}

/* Inside the text of a call: the real compiler stops reading that text (probe MAC09:
 * a definition cannot hold another one - the first $ENDMACRO ends the outer one - so
 * the inner $MACRO is met only when the outer macro is called). */
static void macro_nested_definition(parser *p, const planc_token *cmd, size_t at, int file)
{
    size_t j;
    macro_diag(p, cmd, PLANC_SEV_ERROR, PLANC_D_MACRO_NESTED_DEFINITION,
               planc_message_text(PLANC_D_MACRO_NESTED_DEFINITION));
    j = at;
    while (p->t[j].kind != PLANC_TOK_EOF && p->t[j].file == file)
    {
        j++;
    }
    p->i = j;
}

/* $MACRO name [(formal {, formal})] / body / $ENDMACRO. The parser is at the $MACRO. */
static void define_macro(parser *p)
{
    size_t at = p->i;
    size_t j;
    planc_token cmd = p->t[at];
    char name[MACRO_NAME_SIZE];
    char formal[MACRO_MAX_FORMALS][PLANC_IDENT_SIGNIFICANT + 1];
    size_t n = 0;
    int nformals = 0;
    int file = cmd.file;
    const char *why = NULL;
    uint32_t from;
    uint32_t to;
    fe_sym *y;
    fe_macro *m;
    fe_buf body;

    if (file_depth(p, file) > 0)
    {
        macro_nested_definition(p, &cmd, at, file);
        return;
    }

    /* the end of the body: the first $ENDMACRO (probe MAC09) */
    j = at + 1;
    while (p->t[j].kind != PLANC_TOK_EOF &&
           !(p->t[j].kind == PLANC_TOK_DIRECTIVE && p->t[j].sub == PLANC_CMD_ENDMACRO &&
             p->t[j].file == file))
    {
        j++;
    }

    why = macro_command_line(cmd.text, name, &n, formal, &nformals, p->t[j].kind == PLANC_TOK_EOF);
    /* Every `why` above is a shape of the $MACRO line that was not run on the real
     * compiler (M 1.7, "Not measured": a definition on one line, a parameter list that
     * goes on after '&'; also no name, a formal that is no name, the same formal twice,
     * a list that is not closed, text after the list, no $ENDMACRO). The whole definition
     * up to its $ENDMACRO is skipped with one error of our own; nothing of it is
     * compiled. */
    if (why)
    {
        macro_not_measured(p, &cmd, why);
        p->i = p->t[j].kind == PLANC_TOK_EOF ? j : j + 1;
        return;
    }

    if (macro_name_taken(p, &cmd, at, name))
    {
        return;
    }

    /* the body: from the line after $MACRO up to the $ENDMACRO, which may stand on the
     * last line of the body (probe MAC07) */
    from = cmd.offset + cmd.length;
    if (text_at(p, file, from) == '\r')
    {
        from++;
    }
    if (text_at(p, file, from) == '\n')
    {
        from++;
    }
    to = p->t[j].offset;
    if (to < from)
    {
        to = from;
    }
    if (macro_end_blocked(p, &cmd, file, from, to))
    {
        p->i = j + 1;
        return;
    }
    fe_buf_init(&body);
    drop_diagnostics(p, file, from, to); /* the lexer read the body as PLANC text */
    copy_body(p, &cmd, file, from, to, formal, nformals, &body);

    m = fe_alloc(p->res, sizeof *m);
    m->nformals = nformals;
    m->body = fe_strndup(p->res, body.p ? body.p : "", body.n);
    m->body_len = body.n;
    fe_buf_free(&body);
    /* The macro goes into the scope the parser is in (p->sc), the same list as
     * data-elements: that is what makes a taken name an error above (probe MAC04) and
     * what ends a macro defined inside a routine at its ENDROUTINE (probe MAC15). A
     * definition in text that $IF skips never gets here (probe MAC22: two definitions of
     * `m` in the two branches, no message). */
    y = new_sym(p, fe_strndup(p->res, name, n), SY_MACRO, NULL);
    y->macro = m;
    y->next = p->sc->syms;
    p->sc->syms = y;
    record_macro_symbol(p, &cmd, y, j);
    p->nmacros++;
    p->not_macro = 0;
    p->i = j + 1;
}

/* A $ENDMACRO that ends no definition (probes MAC04, MAC10). The manual prints the
 * message with a '$' in it (RM 11469); the real compiler has none. */
static void misplaced_endmacro(parser *p)
{
    macro_diag(p, tk(p), PLANC_SEV_ERROR, PLANC_D_MISPLACED_ENDMACRO,
               planc_message_text(PLANC_D_MISPLACED_ENDMACRO));
    next(p);
}
