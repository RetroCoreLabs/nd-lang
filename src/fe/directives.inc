/*
 * directives.inc - compile-time values and the compiler commands that stand in the source.
 * Part of parse.c (included there after the expression parser, which it needs); kept in a
 * file of its own only for size.
 */

/* ---- compile-time values ----------------------------------------------------------- */

/* Works out an expression of literals and constants. Returns 0 if it is not known at
 * compile time, 1 for an integer, 2 for a boolean (TRUE = 1). Arithmetic is 32-bit and
 * wraps, as integer literals do (probes LEX37, LEX45); division cuts towards zero (probe
 * EXP02). Reals are not worked out here: they stay text until a back end converts them.
 *
 * Used for $IF tests (which may use CONSTANT names, AND, NOT and relations: probe PRE06),
 * for CONSTANT values, bounds and start values.
 *
 * What comes back as "not known" (0) on purpose, and must stay so:
 *   - a divide or MOD by zero, and the lowest value divided by -1: the result is what
 *     the TARGET machine gives (on the ND-500 the largest value with the sign of the
 *     dividend, docs/measurements/nd500-traps-2026-10-11.md; on the ND-100 `10/0` is 0,
 *     docs/be-nd100/nd100-vs-nd500.md), not something the host's C may work out - in C
 *     both are undefined;
 *   - `**` with a negative exponent;
 *   - anything with a REAL (no oracle for real constants, BUGS.md B3).
 *
 * Limit: the arithmetic here is 32 bits wide whatever the target is. For the ND-100,
 * where INTEGER is 16 bits, that is not checked against PLANC-100. */
static int eval(const target_layout *L, fe_node *n, int32_t *v)
{
    int32_t a = 0, b = 0;
    int ka, kb;

    if (!n)
        return 0;
    switch (n->kind) {
    case N_INT: case N_CHAR:
        *v = (int32_t)n->ivalue;
        return 1;
    case N_BOOL:
        *v = (int32_t)n->ivalue;
        return 2;
    case N_NAME:
        if (!n->sym || n->sym->kind != SY_CONST || !n->sym->has_value)
            return 0;
        *v = n->sym->value;
        return n->sym->is_bool ? 2 : 1;
    case N_UNARY:
        if (n->op != PLANC_OP_MINUS || n->nkids != 1 || eval(L, n->kids[0], &a) != 1)
            return 0;
        *v = (int32_t)(0u - (uint32_t)a);
        return 1;
    case N_BINARY:
        if (n->nkids != 2)
            return 0;
        ka = eval(L, n->kids[0], &a);
        kb = eval(L, n->kids[1], &b);
        if (!ka || ka != kb)
            return 0;
        switch (n->op) {
        case PLANC_OP_EQ: *v = a == b; return 2;
        case PLANC_OP_NE: *v = a != b; return 2;
        default: break;
        }
        if (ka != 1)
            return 0;
        switch (n->op) {
        case PLANC_OP_GT: *v = a > b; return 2;
        case PLANC_OP_LT: *v = a < b; return 2;
        case PLANC_OP_GE: *v = a >= b; return 2;
        case PLANC_OP_LE: *v = a <= b; return 2;
        case PLANC_OP_PLUS:  *v = (int32_t)((uint32_t)a + (uint32_t)b); return 1;
        case PLANC_OP_MINUS: *v = (int32_t)((uint32_t)a - (uint32_t)b); return 1;
        case PLANC_OP_STAR:  *v = (int32_t)((uint32_t)a * (uint32_t)b); return 1;
        case PLANC_OP_SLASH:
            if (b == 0 || (a == INT32_MIN && b == -1))
                return 0;   /* what the target machine gives here is not a compile-time fact */
            *v = a / b;
            return 1;
        case PLANC_OP_POWER: {
            uint32_t r = 1;
            if (b < 0)
                return 0;
            while (b-- > 0)
                r *= (uint32_t)a;
            *v = (int32_t)r;
            return 1;
        }
        default:
            return 0;
        }
    case N_CALL: {
        const char *k;
        if (!n->sym || !n->sym->std || n->nkids < 1)
            return 0;
        k = n->sym->key;
        if (strcmp(k, "SIZE") == 0 && n->nkids == 1 && n->kids[0] &&
            n->kids[0]->kind == N_TYPE && n->kids[0]->type &&
            n->kids[0]->type->kind != TY_ARRAY) {
            /* SIZE(type): the bytes one data-element of the type takes, a constant (RM
             * 4639; probe BE23: 6 for a record type). ND's own SLIB definitions work out
             * the size of an array with it: "... / Size(INTEGER)". */
            uint32_t size, align;
            if (!type_size(L, n->kids[0]->type, &size, &align))
                return 0;
            *v = (int32_t)size;
            return 1;
        }
        ka = eval(L, n->kids[0], &a);
        if (!ka)
            return 0;
        if (n->nkids == 1) {
            if (strcmp(k, "NOT") == 0) {       /* bits of an integer, truth of a boolean */
                *v = ka == 2 ? !a : ~a;
                return ka;
            }
            if (strcmp(k, "ABS") == 0 && ka == 1) {
                *v = a < 0 ? (int32_t)(0u - (uint32_t)a) : a;
                return 1;
            }
            return 0;
        }
        kb = eval(L, n->kids[1], &b);
        if (kb != ka)
            return 0;
        if (strcmp(k, "AND") == 0) { *v = a & b; return ka; }
        if (strcmp(k, "OR") == 0)  { *v = a | b; return ka; }
        if (strcmp(k, "XOR") == 0) { *v = a ^ b; return ka; }
        if (ka != 1)
            return 0;
        if (strcmp(k, "MOD") == 0) {           /* sign of the first operand: probe EXP02 */
            if (b == 0 || (a == INT32_MIN && b == -1))
                return 0;
            *v = a % b;
            return 1;
        }
        return 0;
    }
    default:
        return 0;
    }
}

/* ---- compiler commands in the source ----------------------------------------------- */

/* Throws away the messages the lexer made for text that $IF skips (it was never compiled). */
/* Why this is needed at all: the lexer runs over a whole file before the parser decides
 * what is compiled, so it has already made its messages for text the real compiler never
 * reads as PLANC. Three users, and all three must call it or stale messages show up:
 *   - skip_branch_text() below: text a $IF skips (probe MAC22: `nomacro(1,2` in a skipped
 *     line gives no message);
 *   - define_macro() in macros.inc: the body of a macro, which is text until it is called;
 *   - expand_macro() and bad_call() in macros.inc: the parameters of a call, and the rest
 *     of the line a failed call takes with it.
 * Only messages of file `file` with an offset in [from, to) go. */
static void drop_diagnostics(parser *p, int file, uint32_t from, uint32_t to)
{
    planc_result *res = p->res;
    size_t i, k = 0;
    for (i = 0; i < res->ndiags; i++) {
        if (res->diag_file[i] == file && res->diags[i].offset >= from &&
            res->diags[i].offset < to)
            continue;
        res->diags[k] = res->diags[i];
        res->diag_file[k] = res->diag_file[i];
        res->diag_lex[k] = res->diag_lex[i];
        k++;
    }
    res->ndiags = k;
}

/* Skips the lines of a branch that is not compiled. Stops ON the $ELSIF, $ELSE or $ENDIF
 * that belongs to the same $IF (groups nest, C-012) and returns which it is. The skipped
 * lines still count as lines (probe PRE01).
 *
 * Limit that follows from "the lexer ran first": the skipped text was already cut into
 * tokens as if it were compiled. Its messages are thrown away, but not what the lexer DID
 * because of them. A malformed token in a skipped line still swallowed the rest of its
 * line and the line end (lexer.c, illegal_character) - so a $ELSE or $ENDIF on the next
 * line can be lost with it - and in an included file it still stopped the reading of that
 * file. A string that is not closed in a skipped line still runs on over the following
 * lines. What PLANC-500 G does with such text is not measured (probe MAC22 measured a
 * macro call that is not closed, in a skipped line: no message). No document lists this. */
static int skip_branch_text(parser *p);

static int skip_branch(parser *p)
{
    int which;
    p->no_expand++;                            /* a name in skipped text is no macro call:
                                                  probe MAC22 */
    which = skip_branch_text(p);
    p->no_expand--;
    return which;
}

static int skip_branch_text(parser *p)
{
    int depth = 0;
    const planc_token *first = tk(p);
    int file = first->file;
    uint32_t from = first->offset;

    for (;;) {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOF)
            return PLANC_CMD_UNKNOWN;
        if (t->kind == PLANC_TOK_DIRECTIVE) {
            if (t->sub == PLANC_CMD_IF)
                depth++;
            else if (t->sub == PLANC_CMD_ENDIF && depth > 0)
                depth--;
            else if (depth == 0 && (t->sub == PLANC_CMD_ENDIF || t->sub == PLANC_CMD_ELSE ||
                                    t->sub == PLANC_CMD_ELSIF)) {
                if (t->file == file)
                    drop_diagnostics(p, file, from, t->offset);
                return t->sub;
            }
        }
        next(p);
    }
}

/* $IF expression $THEN ... { $ELSIF expression $THEN ... } [ $ELSE ... ] $ENDIF
 * (C-010..C-014; probes PRE01, PRE06). Called on the $IF or $ELSIF. Returns with the
 * cursor at the first line to compile.
 *
 * $IF is worked out HERE, by the parser, and not in the lexer, because the test may use
 * names the program declares ($CONSTANT before the module: probe PRE01; CONSTANT names:
 * probe PRE06). That is also why macros are expanded in the parser (macros.inc, top).
 *
 * The message UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME is the text of the manual's
 * message list (RM 11543). No probe has made the real compiler print it, so its wording,
 * and that this is the case it is given for, are not measured. */
static void conditional(parser *p)
{
    for (;;) {
        fe_node *e;
        int32_t v = 0;
        int which;

        next(p);
        e = parse_expr(p, 1);
        if (tk(p)->kind == PLANC_TOK_DIRECTIVE && tk(p)->sub == PLANC_CMD_THEN)
            next(p);
        else
            error_expects(p, "$THEN");
        if (eval(p->lay, e, &v) != 2 && !p->failed)
            error_text(p, tk(p), PLANC_D_ILLEGAL_SYNTAX,
                       "UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME");   /* RM 11543 */
        p->failed = 0;
        if (v)
            return;
        which = skip_branch(p);
        if (which == PLANC_CMD_ELSIF)
            continue;
        if (which != PLANC_CMD_UNKNOWN)
            next(p);                           /* $ELSE: compile what follows; $ENDIF: done */
        return;
    }
}

/* $INCLUDE file (RM 10695; probes PRE02, PRE04). The file is lexed and its tokens are put
 * into the token list right after the command, so the parser simply reads on. Line
 * numbers: the real compiler counts every line it reads, so the lines of the file get the
 * numbers after the $INCLUDE line and everything after moves up by that many.
 *
 * Evidence: probe PRE02 - include on line 3, its 4 lines are 4-7, the next line of the
 * main file is 8 (docs/measurements/preprocessor-keywords-2026-10-11.md).
 *
 * Where ours is NOT the real compiler:
 *   - The real compiler prints a message after the first include as
 *     "12     (8)/MAIN  *** ERROR" - the counted line and, in brackets, the line in its
 *     own file (probes PRE02, PRE04). We keep both numbers (global_line, line) but the
 *     "(n)" part is not compared by tests/unit/test_diag_text.c.
 *   - An include file must end with $EOF in the real compiler; without it the compiler
 *     never comes back to the including file (first version of PRE02). Ours comes back
 *     at the end of the file with no message (lexer.c, lex_directive). Not built, and no
 *     document records a decision.
 *   - A file that is not there stops the real compile: "[SINTRAN ERROR 56B]" and no
 *     summary line (probe PRE05). Ours gives an error of its own and goes on with the
 *     next line, so that the linter and the language server can still show the rest.
 *   - A malformed token in the file ends the reading of that file (probe PRE04); that
 *     part IS built, in lexer.c, illegal_character.
 *   - Not measured: how an $INCLUDE counts towards the fifteen levels of nesting the real
 *     compiler allows for includes and macro calls together (probe MAC21 measured macro
 *     calls only). Here includes are not counted at all - see the 4096 below.
 *
 * The file name: only the text up to the first blank of the command line is the name.
 * How a SINTRAN name "(USER)NAME:TYPE" becomes a host file is NOT decided here: the caller
 * gives a function (planc_options.include). The two that exist must stay in step with
 * each other - find_include() in src/driver/plancc.c and test_include() in
 * tests/unit/test_files.c: the "(user)" part dropped, ':' made '.', upper case, default
 * type SYMB (RM 10695). The names file of MONITOR_CALL is asked for through the same
 * function, under the name "(SYSTEM)MON-CALL-NAMES:DATA" (parse.c). */
static void include_file(parser *p)
{
    planc_result *res = p->res;
    const planc_token *cmd = tk(p);
    char name[256];
    size_t n = 0, at = p->i, ninc, i;
    planc_source *src;
    planc_token *old = res->tokens, *inc, *all;
    size_t nold = res->ntokens;
    uint32_t lines;
    int file;

    while (cmd->text[n] && cmd->text[n] != ' ' && cmd->text[n] != '\t' && n < sizeof name - 1) {
        name[n] = cmd->text[n];
        n++;
    }
    name[n] = 0;
    /* 4096: when that many sources are already open (included files and the texts of
     * macro calls both count, fe_add_file) the file is not read and the message below
     * says it cannot be read. This is what ends a file that includes itself. The number
     * is ours; it comes from no measurement and no manual line, and the message it leads
     * to does not say that a limit was hit. (macros.inc has its own stop at 60000 files,
     * because a token names its file in 16 bits.) */
    src = (res->opt.include && res->nfiles < 4096)
              ? res->opt.include(res->opt.include_user, name) : NULL;
    if (!src) {
        char msg[320];
        snprintf(msg, sizeof msg, "cannot read the $INCLUDE file \"%s\"", name);
        p->failed = 0;
        fe_diag(res, PLANC_SEV_ERROR, PLANC_D_INCLUDE_NOT_FOUND, 0, cmd, msg);
        next(p);
        return;
    }
    file = fe_add_file(res, src);
    res->tokens = NULL;
    res->ntokens = res->captokens = 0;
    lines = fe_lex(res, src, file, cmd->global_line);
    inc = res->tokens;
    ninc = res->ntokens - 1;                   /* without its end-of-file token */

    all = malloc((nold + ninc) * sizeof *all);
    if (!all) {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    memcpy(all, old, (at + 1) * sizeof *all);
    if (ninc)
        memcpy(all + at + 1, inc, ninc * sizeof *all);
    memcpy(all + at + 1 + ninc, old + at + 1, (nold - at - 1) * sizeof *all);
    for (i = at + 1 + ninc; i < nold + ninc; i++)
        all[i].global_line += lines;
    /* messages the lexer already made for text that comes after this point */
    for (i = 0; i < res->ndiags; i++) {
        size_t j;
        if (res->diag_file[i] == file)
            continue;
        for (j = at + 1 + ninc; j < nold + ninc; j++)
            if (all[j].file == res->diag_file[i]) {
                if (res->diags[i].offset >= all[j].offset)
                    res->diags[i].global_line += lines;
                break;
            }
    }
    free(inc);
    fe_keep(res, old);                         /* pointers into it are still in use */
    res->tokens = all;
    res->ntokens = res->captokens = nold + ninc;
    p->t = all;
    p->n = res->ntokens;
    p->i = at + 1;
}

/* An error of our own (from_compiler = 0) for a compiler command: used where what
 * PLANC-500 G does is not measured. The message is marked as ours after error_text() has
 * made it, so the word-for-word comparison with the real compiler leaves it out. */
static void own_error_here(parser *p, const planc_token *t, const char *text)
{
    p->failed = 0;
    error_text(p, t, PLANC_D_NOT_SUPPORTED_YET, text);
    p->res->diags[p->res->ndiags - 1].from_compiler = 0;
}

/* Carries out the command the cursor is on. Returns 0 for a command that is part of an
 * expression ($TARGET-MACHINE, $DATE) and must be left for the expression parser. */
static int command(parser *p)
{
    const planc_token *t = tk(p);

    switch ((planc_cmd)t->sub) {
    /* $TARGET-MACHINE is a number in an expression: 500, or what planc_options says
     * (probe PRE03: prints 500, 500, 1; "$TA-MA" is the same command). parse.c makes
     * the value.
     *
     * $DATE is NOT BUILT. It is handed to the expression parser like $TARGET-MACHINE,
     * and the expression parser has no case for it, so a source that uses $DATE gets a
     * syntax error - it fails loudly, on purpose (PLAN.md, "Not done"). What the real
     * compiler does: $DATE works in version G, though it is not in the compiler's HELP
     * list, and gives a text with a four-digit year, "OCTOBER 12, 2026"; the manual
     * prints "month dd, 19yy" (tutorial program ch15/T1509, docs/tutorial/
     * new-findings.md B.12). Whoever builds it: the date of the compile goes into the
     * object file, so two compiles of the same source on different days cannot give the
     * same bytes - the byte comparison of PLAN.md ("the final files must match") needs
     * a way to set the date. */
    case PLANC_CMD_TARGET_MACHINE:
    case PLANC_CMD_DATE:
        return 0;
    case PLANC_CMD_INCLUDE:
        include_file(p);
        return 1;
    case PLANC_CMD_IF:
        conditional(p);
        return 1;
    case PLANC_CMD_ELSIF:
    case PLANC_CMD_ELSE:
        /* reached by running into it: the branch before it was compiled, so the rest of
         * the group is not */
        next(p);
        while (skip_branch(p) != PLANC_CMD_ENDIF && tk(p)->kind != PLANC_TOK_EOF)
            next(p);
        next(p);
        return 1;
    case PLANC_CMD_CONSTANT:                   /* $CONSTANT name=value,... (RM 10719) */
        p->failed = 0;
        parse_constant(p, p->res->root);
        if (p->failed)
            skip_statement(p);
        return 1;
    /* $KILL: no manual line and no probe is written down for this command anywhere in the
     * repository. What is built: every CONSTANT with one of the names is taken out of
     * every scope around, with no message when a name is not a constant. Not checked
     * against PLANC-500 G (the command is not in its HELP list). */
    case PLANC_CMD_KILL:                       /* $KILL name,... : the names may be set again */
        next(p);
        while (tk(p)->kind == PLANC_TOK_IDENT) {
            scope *s;
            char key[PLANC_IDENT_SIGNIFICANT + 1];
            make_key(key, tk(p)->text);
            for (s = p->sc; s; s = s->up) {
                fe_sym **link = &s->syms;
                for (; *link; link = &(*link)->next)
                    if ((*link)->kind == SY_CONST && strcmp((*link)->key, key) == 0) {
                        *link = (*link)->next;
                        break;
                    }
            }
            next(p);
            if (!accept_punct(p, ','))
                break;
        }
        return 1;
    case PLANC_CMD_MACRO:
        define_macro(p);
        return 1;
    case PLANC_CMD_ENDMACRO:
        misplaced_endmacro(p);
        return 1;
    /* '$' and a word that is no command, or that fits several (lexer.c, find_command):
     * what PLANC-500 G says is not measured (docs/measurements/lexer-2026-10-11.md, "Not
     * measured here"). An error of our own; the rest of the line is gone with the token. */
    case PLANC_CMD_UNKNOWN:
        own_error_here(p, t, "unknown compiler command");
        next(p);
        return 1;
    /* LIMIT - everything that lands here is read and then IGNORED, with no message:
     *
     *   - listing commands, which change no code: LIST, OPTION, EJECT, LINE-BIAS,
     *     CALL-HIERARCHY, CROSS-REFERENCE, LINKAGE-REFERENCE, MESSAGE-TO-TERMINAL;
     *   - commands that DO change what the real compiler makes: CPU-EXTENSION,
     *     REAL-PRECISION, SEPARATE-DATA, ND100-EXTENDED, DEBUG-MODE, LIBRARY-MODE,
     *     MODULE-LIBRARY-MODE. A source with one of these compiles here as if the line
     *     were not there. $CPU-EXTENSION is outstanding work in PLAN.md phase 2; the
     *     others are named in no plan and no BUGS.md entry;
     *   - "$*", an inline assembly line (PLANC_CMD_ASM). The real compiler compiles it:
     *     "$* W1 := n; W1 + 1; W1 =: m" gives m = n + 1 (tutorial program ch16/T1605,
     *     docs/tutorial/new-findings.md C). Here the line is dropped without a word, so
     *     the program compiles and does something else. Passing "$*" lines through is
     *     outstanding work in PLAN.md phase 3; until then this is a silent drop and
     *     goes against the rule that nothing the compiler cannot do is left out
     *     silently. It has no BUGS.md entry.
     *
     * Also $ENDIF and $THEN come here when they are met outside the place conditional()
     * looks for them ($ENDIF at the end of a branch that was compiled: that is the normal
     * way out; a stray $ENDIF or $THEN gets no message - not measured). */
    default:                                   /* listing and code options: nothing to parse */
        next(p);
        return 1;
    }
}

/* What may stand between two statements: line ends, ';' and compiler commands (C-004). */
static void separators(parser *p)
{
    for (;;) {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOS)
            next(p);
        else if (t->kind == PLANC_TOK_DIRECTIVE) {
            if (!command(p))
                break;
        } else
            break;
    }
}
