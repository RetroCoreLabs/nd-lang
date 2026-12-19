/*
 * directives.inc - compile-time values and the compiler commands that stand in the source.
 * Part of parse.c (included there after the expression parser, which it needs); kept in a
 * file of its own only for size.
 */

/* ---- compile-time values ----------------------------------------------------------- */

static int eval(const target_layout *L, fe_node *n, int32_t *v);

/* A binary operator between two compile-time values; see eval for the results. */
static int eval_binary(const target_layout *L, fe_node *n, int32_t *v)
{
    int32_t a = 0;
    int32_t b = 0;
    int ka;
    int kb;

    if (n->nkids != 2)
    {
        return 0;
    }
    ka = eval(L, n->kids[0], &a);
    kb = eval(L, n->kids[1], &b);
    if (!ka || ka != kb)
    {
        return 0;
    }
    switch (n->op)
    {
    case PLANC_OP_EQ:
        *v = a == b;
        return 2;
    case PLANC_OP_NE:
        *v = a != b;
        return 2;
    default:
        break;
    }
    if (ka != 1)
    {
        return 0;
    }
    switch (n->op)
    {
    case PLANC_OP_GT:
        *v = a > b;
        return 2;
    case PLANC_OP_LT:
        *v = a < b;
        return 2;
    case PLANC_OP_GE:
        *v = a >= b;
        return 2;
    case PLANC_OP_LE:
        *v = a <= b;
        return 2;
    case PLANC_OP_PLUS:
        *v = (int32_t)((uint32_t)a + (uint32_t)b);
        return 1;
    case PLANC_OP_MINUS:
        *v = (int32_t)((uint32_t)a - (uint32_t)b);
        return 1;
    case PLANC_OP_STAR:
        *v = (int32_t)((uint32_t)a * (uint32_t)b);
        return 1;
    case PLANC_OP_SLASH:
        if (b == 0 && L->machine == 100)
        {
            /* PLANC-100 F: x/0 is 1 for x from 0 up and -1 below 0 (probes FDZ01-FDZ05,
             * FDY02, FDY11, FDY17, FDY19 in tests/oracle100-fe; 20 values tried) */
            *v = a < 0 ? -1 : 1;
            return 1;
        }
        if (b == 0 && L->machine == 500)
        {
            /* PLANC-500 G: x/0 is the largest value for x above 0, the lowest for x below 0
             * and 0 for 0/0, in a $IF test and in a CONSTANT alike (probes LKN02, LKN09,
             * LKN19: 1/0, 5/0, -1/0, 0/0 tried; CMD41, CMD44 are 1/0 = 1, FALSE) */
            *v = a > 0 ? INT32_MAX : a < 0 ? INT32_MIN : 0;
            return 1;
        }
        if (b == 0 || (a == INT32_MIN && b == -1))
        {
            return 0; /* what the target machine gives here is not a compile-time fact */
        }
        *v = a / b;
        return 1;
    case PLANC_OP_POWER:
    {
        uint32_t r = 1;
        if (b < 0)
        {
            return 0;
        }
        while (b-- > 0)
        {
            r *= (uint32_t)a;
        }
        *v = (int32_t)r;
        return 1;
    }
    default:
        return 0;
    }
}

/* A call of a standard routine on compile-time values; see eval for the results. */
static int eval_call(const target_layout *L, fe_node *n, int32_t *v)
{
    int32_t a = 0;
    int32_t b = 0;
    int ka;
    int kb;
    const char *k;
    if (!n->sym || !n->sym->std || n->nkids < 1)
    {
        return 0;
    }
    k = n->sym->key;
    if (strcmp(k, "SIZE") == 0 && n->nkids == 1 && n->kids[0] && n->kids[0]->kind == N_TYPE &&
        n->kids[0]->type && n->kids[0]->type->kind != TY_ARRAY)
    {
        /* SIZE(type): the bytes one data-element of the type takes, a constant (RM
         * 4639; probe BE23: 6 for a record type). ND's own SLIB definitions work out
         * the size of an array with it: "... / Size(INTEGER)". */
        uint32_t size;
        uint32_t align;
        if (!type_size(L, n->kids[0]->type, &size, &align))
        {
            return 0;
        }
        *v = (int32_t)size;
        return 1;
    }
    ka = eval(L, n->kids[0], &a);
    if (!ka)
    {
        return 0;
    }
    if (strcmp(k, "CONVERT") == 0 && n->nkids == 2 && ka == 1 && n->kids[1] &&
        n->kids[1]->kind == N_TYPE && n->kids[1]->type &&
        (n->kids[1]->type->kind == TY_INTEGER || n->kids[1]->type->kind == TY_BYTE))
    {
        /* CONVERT of an integer to an integer type in a compile-time value: the value as it
         * is, NOT cut to the type. PLANC-500 G, tests/oracle/dcl QD47 ("1 CONVERT INTEGER4"
         * then a name without a value: 2) and QD69 ("300 CONVERT INTEGER1", "70000 CONVERT
         * INTEGER2" and "300 CONVERT BYTE" count on to 301, 70001, 301). CONVERT to other
         * types (REAL, BOOLEAN, an enumeration) stays "not known". */
        *v = a;
        return 1;
    }
    if (n->nkids == 1)
    {
        if (strcmp(k, "NOT") == 0)
        { /* bits of an integer, truth of a boolean */
            *v = ka == 2 ? !a : ~a;
            return ka;
        }
        if (strcmp(k, "ABS") == 0 && ka == 1)
        {
            *v = a < 0 ? (int32_t)(0u - (uint32_t)a) : a;
            return 1;
        }
        return 0;
    }
    kb = eval(L, n->kids[1], &b);
    if (kb != ka)
    {
        return 0;
    }
    if (strcmp(k, "AND") == 0)
    {
        *v = a & b;
        return ka;
    }
    if (strcmp(k, "OR") == 0)
    {
        *v = a | b;
        return ka;
    }
    if (strcmp(k, "XOR") == 0)
    {
        *v = a ^ b;
        return ka;
    }
    if (ka != 1)
    {
        return 0;
    }
    if (strcmp(k, "MOD") == 0)
    { /* sign of the first operand: probe EXP02 */
        if (b == 0 && L->machine == 100)
        {
            *v = a; /* PLANC-100 F: x MOD 0 is x (probes DZ06, DZ07) */
            return 1;
        }
        if (b == 0 && L->machine == 500)
        {
            *v = 0; /* PLANC-500 G: 7 MOD 0 is 0 ($IF test and CONSTANT: probes LKN09, LKN19) */
            return 1;
        }
        if (b == 0 || (a == INT32_MIN && b == -1))
        {
            return 0;
        }
        *v = a % b;
        return 1;
    }
    return 0;
}
/* Works out an expression of literals and constants. Returns 0 if it is not known at
 * compile time, 1 for an integer, 2 for a boolean (TRUE = 1). Arithmetic is 32-bit and
 * wraps, as integer literals do (probes LEX37, LEX45); division cuts towards zero (probe
 * EXP02). Reals are not worked out here: they stay text until a back end converts them.
 *
 * Used for $IF tests (which may use CONSTANT names, AND, NOT and relations: probe PRE06),
 * for CONSTANT values, bounds and start values.
 *
 * What comes back as "not known" (0) on purpose, and must stay so:
 *   - the lowest value divided by -1 (in C undefined; what the compilers give is not
 *     measured). A divide or MOD by zero is worked out as each real compiler does it at
 *     compile time (eval_binary, eval_call: PLANC-100 F probes FDZ01-FDZ05, DZ06, DZ07;
 *     PLANC-500 G probes LKN02, LKN09, LKN19);
 *   - `**` with a negative exponent;
 *   - anything with a REAL (no oracle for real constants, BUGS.md B3).
 *
 * Limit: the arithmetic here is 32 bits wide whatever the target is. For the ND-100,
 * where INTEGER is 16 bits, that is not checked against PLANC-100. */
static int eval(const target_layout *L, fe_node *n, int32_t *v)
{
    int32_t a = 0;

    if (!n)
    {
        return 0;
    }
    switch (n->kind)
    {
    case N_INT:
    case N_CHAR:
        *v = (int32_t)n->ivalue;
        return 1;
    case N_BOOL:
        *v = (int32_t)n->ivalue;
        return 2;
    case N_NAME:
        if (!n->sym || n->sym->kind != SY_CONST || !n->sym->has_value)
        {
            return 0;
        }
        *v = n->sym->value;
        return n->sym->is_bool ? 2 : 1;
    case N_UNARY:
        if (n->op != PLANC_OP_MINUS || n->nkids != 1 || eval(L, n->kids[0], &a) != 1)
        {
            return 0;
        }
        *v = (int32_t)(0u - (uint32_t)a);
        return 1;
    case N_BINARY:
        return eval_binary(L, n, v);
    case N_CALL:
        return eval_call(L, n, v);
    default:
        return 0;
    }
}

/* ---- compiler commands in the source ----------------------------------------------- */

static void own_error_here(parser *p, const planc_token *t, const char *text);
static void command_error(parser *p, const planc_token *t, planc_diag_id id, const char *text);
static void command_error_line_gone(parser *p, size_t at);
static int command_error_raised(parser *p);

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
    size_t i;
    size_t k = 0;
    for (i = 0; i < res->ndiags; i++)
    {
        if (res->diag_file[i] == file && res->diags[i].offset >= from && res->diags[i].offset < to)
        {
            continue;
        }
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
 * line can be lost with it. An ILLEGAL CHARACTER in an included file no longer stops that
 * file here: the parser stops it only when it reads the token (stop_included_file; probe
 * LKN20, PLANC-500 G reads on); other scanner errors there still stop it. A string that is not closed in a skipped line still runs on over the following
 * lines. What PLANC-500 G does with such text is not measured (probe MAC22 measured a
 * macro call that is not closed, in a skipped line: no message). No document lists this. */
static int skip_branch_text(parser *p);

static int skip_branch(parser *p)
{
    int which;
    p->no_expand++; /* a name in skipped text is no macro call:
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

    for (;;)
    {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOF)
        {
            return PLANC_CMD_UNKNOWN;
        }
        if (t->kind == PLANC_TOK_DIRECTIVE)
        {
            if (t->sub == PLANC_CMD_IF)
            {
                depth++;
            }
            else if (t->sub == PLANC_CMD_ENDIF && depth > 0)
            {
                depth--;
            }
            else if (depth == 0 && (t->sub == PLANC_CMD_ENDIF || t->sub == PLANC_CMD_ELSE ||
                                    t->sub == PLANC_CMD_ELSIF))
            {
                if (t->file == file)
                {
                    drop_diagnostics(p, file, from, t->offset);
                }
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
 * p->if_depth counts the groups whose text is being compiled, so that a $ELSE, $ELSIF or
 * $ENDIF with no $IF open can be told from the one that ends a compiled branch: the real
 * compiler answers ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND (probes CMD22, CMD26, CMD34;
 * PLANC-100 F: CH15).
 *
 * A TEST THAT IS NOT A BOOLEAN KNOWN AT COMPILE TIME. Measured on PLANC-500 G
 * (docs/measurements/commands-2026-10-12.md, "$IF"):
 *   a name that is not declared, alone        FALSE, no message          CMD37, CMD43
 *   a BOOLEAN data-element, alone             FALSE, no message          CMD39, CMD42
 *   an INTEGER data-element, alone            ILLEGAL DATA TYPE "N"      CMD40
 *   a number                                  ILLEGAL DATA TYPE ""       CMD38
 *   data-element = number                     ILLEGAL DATA TYPE "="      CMD36
 *   1/0 = 1                                   FALSE, no message          CMD44
 * The five first are built as measured. The last is no special case: 1/0 has a value at
 * compile time, the largest integer (probes LKN02, LKN09, LKN19; eval_binary), so the test
 * is a known FALSE. After ILLEGAL DATA TYPE the real compiler gives
 * two more messages on the line (MISPLACED STATEMENT, EXPRESSION DOES NOT STORE A
 * VALUE); ours gives them too since 2026-10-14 (BUGS.md B2), and does not compile the
 * branch. Every other test whose value is not known is an error of OUR OWN, so that
 * nothing is taken for FALSE in silence.
 *
 * Fixed 2026-10-12: the message used to be placed on the first token AFTER the $THEN and
 * was thrown away together with the skipped branch (drop_diagnostics), so a test like
 * "n = 1" compiled without a word. It now stands on the $IF itself.
 * Believed before: that UNABLE TO EVALUATE EXPRESSION AT COMPILE-TIME (RM 11543) is the
 * message for this case. PLANC-500 G gives that text for "$KILL nosuch" (probe CMD08),
 * and for none of the six tests above. */
static void conditional(parser *p)
{
    for (;;)
    {
        const planc_token *at = tk(p); /* the $IF or $ELSIF */
        fe_node *e;
        int32_t v = 0;
        int which;

        next(p);
        if (tk(p)->kind == PLANC_TOK_IDENT && !lookup(p, tk(p)->text) &&
            peek1(p)->kind == PLANC_TOK_DIRECTIVE && peek1(p)->sub == PLANC_CMD_THEN)
        {
            next(p); /* an undeclared name alone: FALSE (CMD37) */
            next(p);
        }
        else
        {
            e = parse_expr(p, 1);
            /* the $THEN may stand on the next line: PLANC-500 G takes "$IF 1 = 1", then
             * "$THEN" alone on the line after it, with no message, and compiles the
             * branch (probe QF31, prints 2). One line end was measured; more lines
             * between, or a ";", were not. */
            if (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n' &&
                peek1(p)->kind == PLANC_TOK_DIRECTIVE && peek1(p)->sub == PLANC_CMD_THEN)
            {
                next(p);
            }
            if (tk(p)->kind == PLANC_TOK_DIRECTIVE && tk(p)->sub == PLANC_CMD_THEN)
            {
                next(p);
            }
            else if (command_error_raised(p))
            {
                /* PLANC-500 G: a command word that is no command where $THEN should be
                 * ("$IF FALSE $TH", probes QP10, QP41-QP43). tk() has given its message and
                 * raised the error (command_error_raises); it comes out of the $IF handler
                 * after the skip flag was cleared, so every branch is compiled (the case
                 * below, read in G). The error is left at tk(p) for the catcher of the
                 * list around: in a routine body the next statement is skipped with no
                 * message (QP41-QP43: nothing for line 7; trace of QP44, 08004628). */
                p->failed = 0;
                if (p->if_depth + 1 >= (int)sizeof p->if_else_on)
                {
                    own_error_here(p, at, "$IF groups nested deeper than 62");
                    return;
                }
                p->if_depth++;
                p->if_else_on[p->if_depth] = 1;
                return;
            }
            else if (tk(p)->kind == PLANC_TOK_DIRECTIVE &&
                     (tk(p)->sub == PLANC_CMD_UNKNOWN || tk(p)->sub == PLANC_CMD_AMBIGUOUS))
            {
                /* A command word that is no command where $THEN should be ("$IF FALSE $TH",
                 * probe QP10): PLANC-500 G's command reader gives INVALID COMMAND (or
                 * AMBIGUOUS COMMAND) for the word itself (08002094, 080022B5) and no other
                 * message. The messages stand on the $IF line.
                 *
                 * Which text is compiled then, read in G: the $IF handler (08002D8D) keeps
                 * the skip flag of the text around it (080070D4) in 080070D8 (08002DC5);
                 * the test reader (0800C07C) clears 080070D4 before it reads the test
                 * (0800C083) and, when the test fails, returns at 0800C09D without putting
                 * it back. So the text after the $IF line is compiled whatever the test
                 * says, and $ELSE (08002DE1) sets 080070D4 from 080070D8: its text is
                 * compiled too. Measured on G and F, with TRUE and FALSE and with an error
                 * in each branch (probes QP41, QP42, QP43): every branch gives its
                 * messages. $ELSIF after it is not measured: refused by name (else_command).
                 *
                 * PLANC-100 F: the line after the $IF line takes the path of a malformed
                 * first word (next_line_joins; QP10: ILLEGAL SYNTAX ")" on line 7, QP41:
                 * "aa" read again alone). F's $IF reader is not read; measured only in a
                 * routine body (command_error_line_gone).
                 * PLANC-500 G does not come here: tk() has raised the error already (the
                 * case above, command_error_raises; BUGS.md B27). */
                const planc_token *w = tk(p);
                planc_diag_id id = w->sub == PLANC_CMD_UNKNOWN ? PLANC_D_INVALID_COMMAND
                                                               : PLANC_D_AMBIGUOUS_COMMAND;
                size_t wat = p->i;
                command_error(p, w, id, planc_message_text(id));
                next(p);
                p->failed = 0;
                if (p->if_depth + 1 >= (int)sizeof p->if_else_on)
                {
                    own_error_here(p, at, "$IF groups nested deeper than 62");
                    return;
                }
                p->if_depth++;
                p->if_else_on[p->if_depth] = 1;
                command_error_line_gone(p, wat);
                return;
            }
            else
            {
                error_expects(p, "$THEN");
            }
            if (eval(p->lay, e, &v) != 2 && !p->failed)
            {
                int is_var = e && e->kind == N_NAME && e->sym && e->sym->kind == SY_VAR && e->type;
                int var_side = e && e->kind == N_BINARY && e->nkids == 2 && e->kids[0] &&
                               e->kids[0]->kind == N_NAME && e->kids[0]->sym &&
                               e->kids[0]->sym->kind == SY_VAR && e->kids[1] &&
                               e->kids[1]->kind == N_INT;
                v = 0;
                if (is_var && e->type->kind == TY_BOOLEAN)
                {
                    /* FALSE, no message: probes CMD39, CMD42 */
                }
                else if ((is_var && e->type->kind == TY_INTEGER) || (e && e->kind == N_INT) ||
                         (var_side && e->op == PLANC_OP_EQ))
                {
                    char buf[160];
                    planc_message_put(PLANC_D_ILLEGAL_DATA_TYPE, buf, sizeof buf, 100,
                                      tok_name(&p->t[e->tok]), NULL);
                    command_error(p, at, PLANC_D_ILLEGAL_DATA_TYPE, buf);
                    /* ... and the test is then read as a statement where it stands: two
                     * more messages on the line, MISPLACED STATEMENT - naming the
                     * data-element when the test is one, "" for a number and for "n = 1" -
                     * and the warning EXPRESSION DOES NOT STORE A VALUE (probes CMD36,
                     * CMD38, CMD40; BUGS.md B2) */
                    planc_message_put(PLANC_D_MISPLACED, buf, sizeof buf, 100,
                                      is_var ? tok_name(&p->t[e->tok]) : "", NULL);
                    command_error(p, at, PLANC_D_MISPLACED, buf);
                    diag_at(p, at, PLANC_SEV_WARNING, PLANC_D_NO_STORE,
                            planc_message_text(PLANC_D_NO_STORE));
                }
                else
                {
                    own_error_here(p, at,
                                   "the test of this $IF has no value at compile "
                                   "time (what PLANC-500 does is measured for six "
                                   "shapes only)");
                }
            }
        }
        p->failed = 0;
        if (v)
        {
            if (p->if_depth + 1 >= (int)sizeof p->if_else_on)
            {
                own_error_here(p, at, "$IF groups nested deeper than 62");
                return;
            }
            p->if_depth++; /* this branch is compiled */
            p->if_else_on[p->if_depth] = 0;
            return;
        }
        which = skip_branch(p);
        if (which == PLANC_CMD_ELSIF)
        {
            continue;
        }
        if (which == PLANC_CMD_ELSE)
        {
            if (p->if_depth + 1 >= (int)sizeof p->if_else_on)
            {
                own_error_here(p, at, "$IF groups nested deeper than 62");
                return;
            }
            p->if_depth++; /* the $ELSE branch is compiled */
            p->if_else_on[p->if_depth] = 0;
        }
        if (which != PLANC_CMD_UNKNOWN)
        {
            next(p); /* $ELSE: compile what follows; $ENDIF: done */
        }
        return;
    }
}

/* The pieces include_file puts together: the old token list, the tokens of the included file and
 * the place where the file goes in. */
typedef struct
{
    planc_token *old;  /* the token list before the file (kept: pointers into it are in use) */
    size_t nold;
    planc_token *inc;  /* the tokens of the file, without the end-of-file token at index ninc */
    size_t ninc;
    size_t cut;        /* the file goes in before old[cut] */
    size_t at;         /* index of the $INCLUDE token */
    uint32_t lines;    /* lines the file adds to everything after it */
    int file;          /* number of the included file */
} include_parts;

/* The included file has no $EOF: the source ends with this file (see the head comment of
 * include_file). The tokens up to the $INCLUDE, the tokens of the file WITH its end-of-file
 * token, and nothing of what stood after the $INCLUDE. */
static void include_end_source(parser *p, const include_parts *ip)
{
    planc_result *res = p->res;
    planc_token *old = ip->old;
    planc_token *all;
    size_t nold = ip->nold;
    size_t ninc = ip->ninc;
    size_t cut = ip->cut;
    size_t i;
    size_t k = 0;

    all = malloc((cut + ninc + 1) * sizeof *all);
    if (!all)
    {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    memcpy(all, old, cut * sizeof *all);
    memcpy(all + cut, ip->inc, (ninc + 1) * sizeof *all);
    /* the lexer ran over the including file before this was known: its messages
     * for text that is never read go */
    for (i = 0; i < res->ndiags; i++)
    {
        size_t j;
        int gone = 0;
        if (res->diag_file[i] != ip->file)
        {
            for (j = cut; j < nold; j++)
            {
                if (old[j].file == res->diag_file[i])
                {
                    gone = res->diags[i].offset >= old[j].offset;
                    break;
                }
            }
        }
        if (gone)
        {
            continue;
        }
        res->diags[k] = res->diags[i];
        res->diag_file[k] = res->diag_file[i];
        res->diag_lex[k] = res->diag_lex[i];
        k++;
    }
    res->ndiags = k;
    free(ip->inc);
    fe_keep(res, old); /* pointers into it are still in use */
    res->tokens = all;
    res->ntokens = res->captokens = cut + ninc + 1;
    p->t = all;
    p->n = res->ntokens;
    p->i = ip->at + 1;
}

/* The included file ends with $EOF: its tokens go in at the cut and everything after moves up
 * by the lines of the file. */
static void include_insert(parser *p, const include_parts *ip)
{
    planc_result *res = p->res;
    planc_token *old = ip->old;
    planc_token *all;
    size_t nold = ip->nold;
    size_t ninc = ip->ninc;
    size_t cut = ip->cut;
    uint32_t lines = ip->lines;
    size_t i;

    all = malloc((nold + ninc) * sizeof *all);
    if (!all)
    {
        fputs("libplancfe: out of memory\n", stderr);
        abort();
    }
    memcpy(all, old, cut * sizeof *all);
    if (ninc)
    {
        memcpy(all + cut, ip->inc, ninc * sizeof *all);
    }
    memcpy(all + cut + ninc, old + cut, (nold - cut) * sizeof *all);
    for (i = cut + ninc; i < nold + ninc; i++)
    {
        all[i].global_line += lines;
    }
    /* messages the lexer already made for text that comes after this point */
    for (i = 0; i < res->ndiags; i++)
    {
        size_t j;
        if (res->diag_file[i] == ip->file)
        {
            continue;
        }
        for (j = cut + ninc; j < nold + ninc; j++)
        {
            if (all[j].file == res->diag_file[i])
            {
                if (res->diags[i].offset >= all[j].offset)
                {
                    res->diags[i].global_line += lines;
                }
                break;
            }
        }
    }
    free(ip->inc);
    fe_keep(res, old); /* pointers into it are still in use */
    res->tokens = all;
    res->ntokens = res->captokens = nold + ninc;
    p->t = all;
    p->n = res->ntokens;
    p->i = ip->at + 1;
}

/* The parser reads an ILLEGAL CHARACTER of an included file as source (tk in parse.c): the
 * real compiler reads no more of that file, and the listing goes on with the line after the
 * $INCLUDE (probe PRE04). The tokens of the rest of the file go, with the messages the lexer
 * made for them, and everything after moves down by the lines that are no longer read (the
 * error's line was read: the scanner took its line end). The same token on a line a $IF
 * skips is never read here: no message, the file reads on (probe tests/oracle/pre/LKN20).
 * The mark (ivalue = lines of the whole file) is set by include_file. */
static void stop_included_file(parser *p)
{
    planc_result *res = p->res;
    planc_token *t = &res->tokens[p->i];
    int file = t->file;
    uint32_t left = t->ivalue > t->line ? t->ivalue - t->line : 0;
    size_t end = p->i + 1;
    size_t i;

    t->ivalue = 0;
    while (end < p->n && p->t[end].file == file)
    {
        end++;
    }
    drop_diagnostics(p, file, t->offset + 1, UINT32_MAX);
    /* messages the lexer already made for text after the file: their lines move down, as
     * include_insert moved them up */
    for (i = 0; i < res->ndiags; i++)
    {
        size_t j;
        if (res->diag_file[i] == file)
        {
            continue;
        }
        for (j = end; j < p->n; j++)
        {
            if (p->t[j].file == res->diag_file[i])
            {
                if (res->diags[i].offset >= p->t[j].offset)
                {
                    res->diags[i].global_line -= left;
                }
                break;
            }
        }
    }
    for (i = end; i < p->n; i++)
    {
        res->tokens[i].global_line -= left;
    }
    memmove(&res->tokens[p->i + 1], &res->tokens[end], (p->n - end) * sizeof *res->tokens);
    p->n -= end - (p->i + 1);
    res->ntokens = p->n;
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
 *   - (built 2026-10-12, BUGS.md A8) AN INCLUDED FILE THAT ENDS WITHOUT $EOF ENDS THE
 *     WHOLE SOURCE. The real compiler never comes back to the including file: nothing
 *     after the $INCLUDE line is read or counted. Measured: the included file holds the
 *     rest of the module up to ENDMODULE - 0 diagnostics, the program runs, also with
 *     two more lines after the $INCLUDE that would be errors if they were read (probes
 *     PRE09, PRE11: "12 LINES COMPILED" for 2 + 9 lines both times); the included file
 *     ends in the middle of the module - ILLEGAL MODULE TERMINATION, printed in the
 *     listing as the line after the last line of the included file, and no summary line
 *     (PRE07; PRE08, the same file without a line end after its last line). With $EOF
 *     the same files compile and run (PRE10). So here the tokens after the $INCLUDE are
 *     dropped and the end-of-file token of the included file ends the source; the
 *     parser's own ILLEGAL MODULE TERMINATION then comes where the real one does.
 *     Believed before: ours "comes back at the end of the file with no message", with
 *     no decision recorded.
 *   - A file that is not there stops the real compile: "[SINTRAN ERROR 56B]" and no
 *     summary line (probe PRE05). Ours gives an error of its own and goes on with the
 *     next line, so that the linter and the language server can still show the rest.
 *   - A malformed token in the file ends the reading of that file (probe PRE04); that
 *     part IS built: lexer.c, scanner_error, and for ILLEGAL CHARACTER only when the
 *     parser reads the token (stop_included_file; a line a $IF skips does not stop the
 *     file, probe LKN20).
 *   - Not measured: how an $INCLUDE counts towards the fifteen levels of nesting the real
 *     compiler allows for includes and macro calls together (probe MAC21 measured macro
 *     calls only). Here includes are not counted at all - see the 4096 below.
 *
 * The file name: only the text up to the first blank of the command line is the name.
 * How a SINTRAN name "(USER)NAME:TYPE" becomes a host file: the caller gives a function
 * (planc_options.include), and every caller there is builds it on ONE mapping of this
 * library, planc_include_find in support.c (declared in planc.h) - the compiler driver,
 * the linter, the language server and the tests. The names file of MONITOR_CALL is asked
 * for through the same function, under the name "(SYSTEM)MON-CALL-NAMES:DATA" (parse.c).
 * (Until 2026-10-12 there were three copies of the mapping and they differed: BUGS.md
 * A12.) */
static void include_file(parser *p)
{
    planc_result *res = p->res;
    const planc_token *cmd = tk(p);
    char name[256];
    size_t n = 0;
    planc_source *src;
    include_parts ip;
    int ran_out;
    int marked;
    size_t i;

    ip.at = p->i;
    ip.old = res->tokens;
    ip.nold = res->ntokens;

    while (cmd->text[n] && cmd->text[n] != ' ' && cmd->text[n] != '\t' && n < sizeof name - 1)
    {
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
    src = (res->opt.include && res->nfiles < 4096) ? res->opt.include(res->opt.include_user, name)
                                                   : NULL;
    if (!src)
    {
        char msg[320];
        snprintf(msg, sizeof msg, "cannot read the $INCLUDE file \"%s\"", name);
        p->failed = 0;
        fe_diag(res, PLANC_SEV_ERROR, PLANC_D_INCLUDE_NOT_FOUND, 0, cmd, msg);
        next(p);
        return;
    }
    ip.file = fe_add_file(res, src);
    res->tokens = NULL;
    res->ntokens = res->captokens = 0;
    res->include_ran_out = 0;
    /* An ILLEGAL CHARACTER does not stop this lexing: the file ends when the parser reads
     * the token (stop_included_file), so a line a $IF skips does not end it (probe
     * tests/oracle/pre/LKN20: PLANC-500 G gives no message and reads the rest of the file,
     * output 7 77). */
    res->include_stop_later = 1;
    ip.lines = fe_lex(res, src, ip.file, cmd->global_line);
    res->include_stop_later = 0;
    ran_out = res->include_ran_out;
    res->include_ran_out = 0;
    marked = 0;
    for (i = 0; i < res->ntokens; i++)
    {
        if (res->tokens[i].kind == PLANC_TOK_ERROR &&
            res->tokens[i].sub == PLANC_D_ILLEGAL_CHARACTER)
        {
            marked = 1;
            res->tokens[i].ivalue = ip.lines; /* the mark: lines of the whole file */
        }
    }
    if (ran_out && marked)
    {
        /* LIMIT: a file with no $EOF AND an ILLEGAL CHARACTER. The tokens after the $INCLUDE
         * are dropped for a file with no $EOF (include_end_source), but they are needed when
         * the error is read and the file stops. A skipped such line in a file with no $EOF is
         * not measured, so the file is read again the old way: the first ILLEGAL CHARACTER
         * stops it, skipped or not (probe PRE04 rule). */
        drop_diagnostics(p, ip.file, 0, UINT32_MAX);
        free(res->tokens);
        res->tokens = NULL;
        res->ntokens = res->captokens = 0;
        ip.lines = fe_lex(res, src, ip.file, cmd->global_line);
        ran_out = res->include_ran_out;
        res->include_ran_out = 0;
    }
    ip.inc = res->tokens;
    ip.ninc = res->ntokens - 1; /* without its end-of-file token */
    /* The included tokens go behind the line end of the $INCLUDE line: the real compiler
     * has read that whole line before it reads the file. It matters after an error in the
     * file: the catcher that skips to the next end of statement then reads on into the
     * main file's next line (probe PRE04: "PROGRAM : main" is lost), where a line end
     * between them would stop it at once. */
    ip.cut = ip.at + 1;
    if (ip.cut < ip.nold && ip.old[ip.cut].kind == PLANC_TOK_EOS &&
        ip.old[ip.cut].file == ip.old[ip.at].file)
    {
        ip.cut++;
    }

    if (ran_out)
    {
        include_end_source(p, &ip);
        return;
    }
    include_insert(p, &ip);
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

/* A message of the real compiler for the command itself. The statement around is not
 * given up for it: the real compiler reads on with the next line (probes CMD16, CMD22:
 * one message, the module after it compiled). */
static void command_error(parser *p, const planc_token *t, planc_diag_id id, const char *text)
{
    p->failed = 0;
    error_text(p, t, id, text);
    p->failed = 0;
}

/* The first word of the text behind a command, in upper case: "ON" of "$LIST ON  % x".
 * Returns its length (0: there is none). */
static size_t command_word(const char *text, char *word, size_t cap)
{
    size_t n = 0;
    while (*text == ' ' || *text == '\t')
    {
        text++;
    }
    while (*text && *text != ' ' && *text != '\t' && *text != '%' && n < cap - 1)
    {
        char c = *text++;
        word[n++] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
    }
    word[n] = 0;
    return n;
}

/* Is the parameter of an ON / OFF command the word OFF? OFF is the state every one of
 * these commands starts in (RM 10996, 11004, 11081, 11103), so a line that says OFF
 * changes nothing (probe CMD29: four such lines, the object is the same). */
static int command_is_off(const planc_token *t)
{
    char word[8];
    return command_word(t->text ? t->text : "", word, sizeof word) == 3 && strcmp(word, "OFF") == 0;
}

/* Does `given` name the option `full`? A name may be cut short like a command name: each
 * part between dashes on its own ("$OPTION SQ ON" is SQUEEZE, probe OPT6). */
static int names_option(const char *given, const char *full)
{
    for (;;)
    {
        size_t part = 0;
        while (*given && *given != '-' && *full && *full != '-')
        {
            if (*given != *full)
            {
                return 0;
            }
            given++;
            full++;
            part++;
        }
        if (part == 0)
        {
            return 0;
        }
        while (*full && *full != '-')
        {
            full++;
        }
        if (!*given)
        {
            return 1;
        }
        if (*given != '-' || *full != '-')
        {
            return 0;
        }
        given++;
        full++;
    }
}

/* $OPTION name ON / OFF (RM 11017-11037).
 *
 * THE RULE: an option that only changes the listing is taken; an option that changes the
 * code is taken by the front end and the COMPILE is refused (fe_refuse), unless the line
 * says OFF; a name that is none of the four known ones is an error of our own.
 *
 * Measured on PLANC-500 G (docs/measurements/commands-2026-10-12.md):
 *   OBLIST                 the code listing: no code changes (the oracle harness gives
 *                          this option for every probe);
 *   ARRAY-INDEX-CHECK ON   the object is another one (probe OPT1 against OPT4): index
 *                          checks are compiled in (RM 11027);
 *   SQUEEZE ON             "optimization ... will be attempted" (RM 11010). OPT2, OPT6,
 *                          OPT8 give the object of OPT4 (no option), QG11 the object
 *                          without it: taken on the ND-500 (below), refused on the
 *                          ND-100 and the host (not measured there);
 *   BOOLEAN2-ENUMERATION2  "allocate two bytes for BOOLEAN and ENUMERATION variables" on
 *                          the ND-500 (RM p.263). G's objects for OPT9 and LKN15 ("B ON"),
 *                          programs with no BOOLEAN, are the objects of the same programs
 *                          without the option; in QF27 a BOOLEAN of the module is 2 bytes
 *                          and SIZE gives 2. Taken on the ND-500 (below) with the sizes of
 *                          fe_layout_bool2; refused on the ND-100 and the host;
 *   a name cut short       is taken (OPT6, "SQ"); the option name alone, without ON or
 *                          OFF, is taken too (OPT8) - what state that sets is not
 *                          measured, so only the word OFF counts as "off" here;
 *   a name it does not have is INVALID COMMAND (OPT3 "NOSUCH", LKN11 "XREF").
 * The real option table, read in nd500/planc-500-g00.dom (its text starts at file offset
 * 2F170H): HELP, SQUEEZE, ARRAY-INDEX-CHECK, BOOLEAN2-ENUMERATION2, OBLIST. HELP is taken without a
 * message and the compile goes on (probe LKN10); "OB", "A-I-C" and "B" are taken (LKN12,
 * LKN13, LKN15). No two of the five start alike, so a name fits one or none.
 * Not copied: "$OPTION" with no name. PLANC-500 G then reads the NEXT line as the option,
 * says INVALID COMMAND on it and ends without a summary line (probe LKN14); ours gives an
 * error of its own on the $OPTION line. */
static void option_command(parser *p, const planc_token *t)
{
    static const struct
    {
        const char *name;
        int changes_code;
    } options[] = {
        {"HELP", 0},
        {"OBLIST", 0},
        {"ARRAY-INDEX-CHECK", 1},
        {"SQUEEZE", 1},
        {"BOOLEAN2-ENUMERATION2", 1}};
    char name[40];
    char state[8];
    const char *text = t->text ? t->text : "";
    size_t n = command_word(text, name, sizeof name);
    int i;
    int found = -1;
    int count = 0;

    for (i = 0; n && i < (int)(sizeof options / sizeof options[0]); i++)
    {
        if (names_option(name, options[i].name))
        {
            found = i;
            count++;
        }
    }
    if (n == 0)
    {
        own_error_here(p, t,
                       "this $OPTION names no option (PLANC-500 reads the next line as "
                       "the option and ends the compile without a summary)");
        p->failed = 0;
        return;
    }
    if (count != 1)
    {
        command_error(p, t, PLANC_D_INVALID_COMMAND,
                      planc_message_text(PLANC_D_INVALID_COMMAND)); /* OPT3, LKN11 */
        p->failed = 0;
        return;
    }
    if (!options[found].changes_code)
    {
        return;
    }
    while (*text == ' ' || *text == '\t')
    {
        text++;
    }
    while (*text && *text != ' ' && *text != '\t' && *text != '%')
    {
        text++;
    }
    if (command_word(text, state, sizeof state) == 3 && strcmp(state, "OFF") == 0)
    {
        if (found == 2)
        {
            p->index_check = 0; /* G 08002AEB stores the state into bit 5 of 0800710C */
        }
        if (found == 4 && p->res->bool2)
        {
            /* BOOLEAN2-ENUMERATION2 OFF after it was taken: not measured */
            fe_refuse(p->res, t, "$OPTION BOOLEAN2-ENUMERATION2 OFF after ON (not measured)");
        }
        return;
    }
    if (found == 3 && p->lay->machine == 500)
    {
        /* SQUEEZE on the ND-500: G's objects for OPT2 ("ON"), OPT6 ("SQ ON") and OPT8 (the
         * name alone) are byte for byte the object of OPT4, the same program without the
         * option, and QG11 is the object of the same program without it too
         * (docs/measurements/cross-compiler-gaps-2026-12-17.md, row 8). In G the $OPTION
         * cases are entries 30-34 of the command jump table 080084E0 (file offsets
         * 2F558-2F56B); the entry 08002AE7 jumps straight to the end of the command
         * (08002B48, 08002BB8) and stores nothing, beside 08002AE9 (ARRAY-INDEX-CHECK, bit 5
         * of 0800710C) and 08002AF5 (bit 11). That 08002AE7 is SQUEEZE's entry follows from
         * the order of the names in G's table (2F170) and is not read from the matching
         * code. G holds the text SQUEEZE OPTION GENERATES INCORRECT CODE FOR THIS ROUTINE
         * (0800B83C, descriptor 0800BEC8, used at 08013EF6); when it is given is not read.
         * The host keeps the option out by name (unit->squeeze, emit_c.c); PLANC-100 F is
         * not measured, refused below. */
        if (p->outer_module)
        {
            p->outer_module->flags |= NF_SQUEEZE;
        }
        else
        {
            p->squeeze = 1;
        }
        return;
    }
    if (found == 4 && p->lay->machine == 500 && p->res->ndata == 0)
    {
        /* BOOLEAN2-ENUMERATION2 on the ND-500, read before the first data-element
         * (docs/measurements/cross-compiler-gaps-2026-12-17.md, row 9). Measured, PLANC-500
         * G: OPT9 ("ON" before MODULE) and LKN15 ("B ON", the name cut to one letter) give
         * the objects of the same programs without the option - neither has a BOOLEAN; QF27
         * ("ON" behind MODULE) makes "BOOLEAN : b" of the module 2 bytes, (REP,1 2B), and
         * SIZE b the constant 2. So from here on the sizes are those of fe_layout_bool2.
         * Not measured, so refused by name: the option after a data-element (would the
         * earlier ones keep 4 bytes?), any BOOLEAN or enumeration but a BOOLEAN data-element
         * of the outer module (declare_how in parse.c), and every BOOLEAN value - a
         * comparison, TRUE, FALSE, a read or a store (lower.c, lower_expr): their code for
         * a 2-byte BOOLEAN is not measured. The User Guide's "++" and "--" were not
         * measured either; only OFF counts as off here, as for the other options. */
        p->lay = fe_layout_bool2();
        p->res->bool2 = 1;
        return;
    }
    if (found == 2 && command_word(text, state, sizeof state) == 2 && strcmp(state, "ON") == 0)
    {
        /* the index tests of postfix_index (ARRAY INDEX OUT OF RANGE, probes dcl/K4P192,
         * K4P196, K4P198). The name alone (OPT8) sets a state not measured: not taken here. */
        p->index_check = 1;
        if (p->lay->machine != 100)
        {
            /* ND-500: the tests are built (lower.c, index_check_statement: the forms G
             * writes in K4P193, K4P197, K4P227, K4P228 and OPT1; any other form is refused
             * there by name). The host back end refuses a unit with a test (IRS_INDEX_TRAP).
             * PLANC-100 F's code for the option is not measured: refused below. */
            return;
        }
    }
    {
        char what[120];
        snprintf(what, sizeof what, "$OPTION %s (it changes the code the real compiler makes)",
                 options[found].name);
        fe_refuse(p->res, t, what);
    }
}

/* $ELSIF and $ELSE met by running into them. */
static void else_command(parser *p, const planc_token *t)
{
    /* With no $IF open: ILLEGAL CONSTRUCTION OF IF-ENDIF COMMAND, and the line is
     * dropped (probe CMD26, "$ELSE" as the first line: one message, the module after
     * it is compiled). $ELSIF alone is not probed; it is the same case in the
     * manual's syntax (RM 10731-10742) and shares the message here. */
    if (p->if_depth == 0)
    {
        command_error(p, t, PLANC_D_IF_CONSTRUCTION, planc_message_text(PLANC_D_IF_CONSTRUCTION));
        next(p);
        skip_statement(p);
        return;
    }
    if (p->if_else_on[p->if_depth])
    {
        /* the group of a $IF whose test failed (conditional): G's $ELSE (08002DE1) sets the
         * skip flag from the text around the group, so its text is compiled (QP41-QP43) */
        if (t->sub == PLANC_CMD_ELSIF)
        {
            own_error_here(p, t,
                           "$ELSIF after a $IF whose test failed (what PLANC-500 G does is "
                           "not measured)");
        }
        p->if_else_on[p->if_depth] = 0;
        next(p);
        return;
    }
    /* reached by running into it: the branch before it was compiled, so the rest of
     * the group is not */
    next(p);
    while (skip_branch(p) != PLANC_CMD_ENDIF && tk(p)->kind != PLANC_TOK_EOF)
    {
        next(p);
    }
    next(p);
    p->if_depth--;
}

/* $CONSTANT name=value,... (RM 10719) */
static void constant_command(parser *p)
{
    p->failed = 0;
    p->put_back = 0;
    parse_constant(p, p->res->root);
    if (p->failed && p->put_back)
    {
        /* A name that is taken (CMD21, CST01-CST03): the command's error drops the rest of
         * its line, line end included, and puts the name it read last back; the statement
         * list reads on from that name, and the next line's words go on that statement
         * (instruction trace of CMD21: 08000DF7, 0800C618, 08004670; docs/measurements/
         * recovery-2026-10-15.md). Comment tokens are skipped by tk(). */
        size_t k;
        size_t at = p->put_back - 1;
        planc_token *w = p->res->tokens;
        /* Does the word behind the name touch it (no space between)? "$CONSTANT cc=2"
         * keeps the "=" for after_put_back, "$CONSTANT cc = 2" keeps nothing of the line
         * (probes exp/QF30 and the same with "cc=2", both inside a module). */
        p->put_back_touches = at + 1 < p->n && w[at + 1].kind != PLANC_TOK_EOS &&
                              w[at + 1].kind != PLANC_TOK_EOF && w[at + 1].line == w[at].line &&
                              w[at + 1].offset == w[at].offset + w[at].length;
        for (k = at + 1; k < p->n && w[k].kind != PLANC_TOK_EOF; k++)
        {
            int eos = w[k].kind == PLANC_TOK_EOS;
            w[k].kind = PLANC_TOK_COMMENT;
            if (eos)
            {
                break;
            }
        }
        p->i = at;
        p->dropped_line = 1;
        p->failed = 0;
        p->put_back = 0;
    }
    else if (p->failed)
    {
        skip_statement(p);
    }
}

/* $KILL name,... (RM 10721-10727): the constants named may be set again. Measured on
 * both compilers: "$CONSTANT ka=1 / $KILL ka / $CONSTANT ka=2" compiles without a
 * message and the program prints 2 (probes CMD20, CH08); without the $KILL the second
 * $CONSTANT is an error (CMD21). Believed before: "no manual line and no probe".
 *
 * What is built: every CONSTANT with one of the names is taken out of every scope
 * around.
 * A name that is no constant: PLANC-500 G gives UNABLE TO EVALUATE EXPRESSION AT
 * COMPILE-TIME and then reads the name as the start of the next statement (probe
 * CMD08: at the outer level of the module, before MODULE, that is the unknown-name
 * declaration of unknown_type_statement, and the MODULE after it is MISPLACED
 * STATEMENT). */
static void kill_command(parser *p)
{
    next(p);
    while (tk(p)->kind == PLANC_TOK_IDENT)
    {
        scope *s;
        char key[PLANC_IDENT_SIGNIFICANT + 1];
        int found = 0;
        make_key(key, tk(p)->text);
        for (s = p->sc; s; s = s->up)
        {
            fe_sym **link = &s->syms;
            for (; *link; link = &(*link)->next)
            {
                if ((*link)->kind == SY_CONST && strcmp((*link)->key, key) == 0)
                {
                    *link = (*link)->next;
                    found = 1;
                    break;
                }
            }
        }
        if (!found)
        {
            command_error(p, tk(p), PLANC_D_UNABLE_TO_EVALUATE,
                          planc_message_text(PLANC_D_UNABLE_TO_EVALUATE));
            p->failed = 0; /* the name stays: the statement list reads it as the
                                       start of the next statement (probe CMD08) */
            return;
        }
        next(p);
        if (!accept_punct(p, ','))
        {
            break;
        }
    }
}
/* Carries out the command the cursor is on. Returns 0 for a command that is part of an
 * expression ($TARGET-MACHINE, $DATE) and must be left for the expression parser.
 *
 * THE RULE FOR A COMMAND THIS COMPILER DOES NOT CARRY OUT (BUGS.md A1, closed
 * 2026-10-12): a command that can change what a program does is never dropped in
 * silence. Either the real compiler's own message is given, or the command is taken by
 * the front end - the source is correct PLANC, the linter and the language server say
 * nothing - and the compile fails with "not compiled yet: ..." (fe_refuse; planc_lower
 * prints the list). A command is taken and ignored ONLY where it was measured that the
 * object stays the same, or that only listing or debug information changes; the probe
 * stands at the case. All of it: docs/measurements/commands-2026-10-12.md.
 * Believed before: "everything that lands in the default branch is read and then
 * ignored, with no message" - that was the code, and it compiled a program with a "$*"
 * line into something else without a word. */
/* Is the cursor inside a module: in its data part or in one of its routines? A routine
 * pushes a scope of the kind SC_OUTER, so the scopes are walked up to the module. */
static int in_module(const parser *p)
{
    const scope *s;
    for (s = p->sc; s != NULL; s = s->up)
    {
        if (s->kind == SC_MODULE)
        {
            return 1;
        }
    }
    return 0;
}

/* PLANC-100 F: an INVALID or AMBIGUOUS COMMAND is a scanner error. The command reader 0DDD
 * counts the rows the name fits (B-160): none gives message code 0FH (0E1A-0E1F), more than
 * one code 11H (0E24-0E29), both through 1599, the raiser ILLEGAL CHARACTER uses too (14EF
 * loads code 10H and calls 1599); 1599 ends with the error exit and code 0 (15A7-15A8). So a
 * command error at the start of a line in a routine body takes the path of a malformed
 * first word: the rest of the line and its line end are gone, and next_line_joins (parse.c)
 * reads the last word of the next statement again. Probes tests/oracle100-fe FLEX88 to
 * FLEX92 ("1 =: b" on the next line: EXPRESSION DOES NOT STORE A VALUE), QP03, QP17, QP18
 * (an OUTPUT line: ILLEGAL SYNTAX ")"). Behind a statement on the same line, in a
 * construct's list, at module level and on PLANC-500 G nothing changes here (not probed in
 * this form). `at` is the place of the command token. */
static void command_error_joins(parser *p, size_t at)
{
    size_t k = at;
    if (p->lay->machine != 100 || !p->res->routine || p->list_nest != 0 || p->eos_back)
    {
        return;
    }
    while (k > 0 && p->t[k - 1].kind == PLANC_TOK_COMMENT)
    {
        k--;
    }
    if (k > 0 && p->t[k - 1].kind != PLANC_TOK_EOS && p->t[k - 1].line == p->t[at].line)
    {
        return; /* not the first word of its line */
    }
    command_error_line_gone(p, at);
}

/* PLANC-100 F, the part of command_error_joins that does not ask where on its line the command
 * stands: in a routine body, at the level of the body's list, the line end of the bad line is
 * gone and next_line_joins reads the last word of the next statement again. Used alone for a
 * command error where $THEN belongs: measured, not read in F (probes tests/oracle100-fe QP10,
 * QP41-QP43). Nothing on PLANC-500 G. `at` is the place of the command token. */
static void command_error_line_gone(parser *p, size_t at)
{
    if (p->lay->machine != 100 || !p->res->routine || p->list_nest != 0 || p->eos_back)
    {
        return;
    }
    if (tk(p)->kind == PLANC_TOK_EOS && tk(p)->sub == '\n')
    {
        next(p); /* the line end of the bad line is gone with it */
    }
    next_line_joins(p, &p->t[at]);
}

/* PLANC-500 G and PLANC-100 F: an INVALID or AMBIGUOUS COMMAND raises an error where the parser
 * asked for the word, as a malformed token does. On F the command reader 0DDD raises it through
 * 1599 and the scanner's error exit 04B6 (code 0, the line end gone), as ILLEGAL CHARACTER;
 * behind an expression statement the expression reader's catcher 6254 then skips the next line
 * (parse_expression_statement; BUGS.md B27; probes tests/oracle100-fe QP45, QP52). Since tk()
 * raises it on F too, command_error_joins below is reached only where tk() does not raise it.
 * Read in nd500/planc-500-g00.asm and followed in nd500x
 * traces of probes tests/oracle/pre/QP44 and QP45 (2026-12-12):
 * - the command reader (08002094) writes the message through 080035A8 (080022C4); after an
 *   error message 080035A8 returns with the error mark and code 0 (080035D4-080035D6). The
 *   command reader's catcher 0800220B passes it on (08002237), the word reader's catcher
 *   08000DF7 too (08000E31-08000E33): the path a malformed token takes out of the word reader.
 *   The command took its whole line with its line end: the next word read is the first of
 *   the next line.
 * - Asked for at the start of a statement in a routine body (QP44: "$ENDI" alone), the body's
 *   catcher 08004628 reads words (0800C652) to one of kind 2FH (end of statement) or 2DH
 *   (ENDROUTINE) (08004643-0800464D), puts it back (0800C618) and goes on: "aa =: aa" on the
 *   next line gives no message, "dd =: dd" after it is read as a statement.
 * - Asked for behind ")" of an expression (QP45: "OUTPUT(1,'I4',1) $ENDI"), the expression's
 *   catcher 0800E41E reads words to one of kind 18H-2FH (the line end of the next line),
 *   puts it back and passes the error on; the statement's catcher 0800D344 ends the
 *   statement normally. The next line gives no message, "dd" after it ILLEGAL SYNTAX.
 * - A command error where $THEN belongs ("$IF FALSE $TH", QP41-QP43) comes out of the $IF
 *   handler the same way (conditional).
 * Ours: the message, then the command token and the line end after it are gone past, and a
 * malformed token standing in the command's place is handed to the parser (in eos_back, read
 * next by tk). The catchers that meet it are those of a malformed token (catcher_skip,
 * list_catches, parse_expression_statement). Called from tk() with p->i at the command;
 * p->failed is left as it was. */
static const planc_token *command_error_raises_id(parser *p, planc_diag_id id);
static const planc_token *command_error_keeps_line_end(parser *p, planc_diag_id id);

static const planc_token *command_error_raises(parser *p)
{
    const planc_token *t = &p->t[p->i];
    return command_error_raises_id(
        p, t->sub == PLANC_CMD_UNKNOWN ? PLANC_D_INVALID_COMMAND : PLANC_D_AMBIGUOUS_COMMAND);
}

/* PLANC-100 F: $EOF or $EXIT in the main source file, met where a word is asked for (tk).
 * F's handler 0E6F (lexer.c, main_file_end_on_f, has the addresses) raises ILLEGAL MODULE
 * TERMINATION through 1599 and the command reader's error exit, as an INVALID COMMAND, when its
 * word data 1BE2 is not 0; then the reading goes on. Measured: so inside a module (probes
 * tests/oracle100-fe QP02, QP55-QP57, QP59), so ours does it while a MODULE is open. Before
 * MODULE and after the last ENDMODULE the compile ends with no message (QP58, QP60, QP61): ours
 * goes to the end of the source and drops the messages the lexer gave for the text after it.
 * Data 1BE2 is the count of open modules (nd100x traces, BUGS.md B22): cleared by the COMPILE
 * handler (0F12), counted up by the MODULE statement (20F6-20F8, in 20C7 called from 1C9B),
 * down by ENDMODULE (235F-2361, in 21ED called from 1C9E); a misplaced MODULE inside a module
 * is counted too. The -1 (02AC-02AD) is set by the compiler's command loop after a compile
 * that ended with the count at 0 (029F-02A0), so only a command typed at the compiler's own
 * prompt sees it, never one inside a source.
 * The line end after the command: the EXIT row has flag 1 (data 1758; EOF's row 1753 has 0),
 * and for it the command reader first calls 14FE (0DFB-0DFD), which puts the character right
 * behind the command name back to be read again (lexer.c, the ivalue of the EXIT token). A
 * blank there is skipped and the next line joins, as after $EOF (QP63, QP82-QP84). The line
 * end, ";" or "%" there ends the statement: the error is raised as for $EOF but the line end
 * stays, so the catcher stops at it at once and the next lines are read as they are (QP57,
 * QP62, QP85-QP90; measured in a routine body only). Anything else right behind the name, or
 * the end of the file, is not measured and refused by name. */
static const planc_token *end_command_on_f(parser *p)
{
    const planc_token *t = &p->t[p->i];
    if (p->modules_open > 0)
    {
        if (t->sub == PLANC_CMD_EXIT && t->ivalue == 3)
        {
            own_error_here(p, t,
                           "$EXIT with a character behind it that is no blank, line end, \";\" "
                           "or \"%\" inside a module on the ND-100 (what PLANC-100 F reads then "
                           "is not measured)");
            p->i++;
            return tk(p);
        }
        if (t->sub == PLANC_CMD_EXIT && t->ivalue == 2)
        {
            return command_error_keeps_line_end(p, PLANC_D_MODULE_END);
        }
        return command_error_raises_id(p, PLANC_D_MODULE_END);
    }
    drop_diagnostics(p, 0, t->offset, UINT32_MAX);
    while (p->t[p->i].kind != PLANC_TOK_EOF)
    {
        p->i++;
    }
    return &p->t[p->i];
}

/* PLANC-100 F: $LOAD inside a module. F's LOAD handler 1380 (row data 1799, code 5, jump table
 * data 1AE0) first tests data word 1BE2, the word the EOF/EXIT handler tests (end_command_on_f):
 * not 0 raises code 23H, COMMAND NOT PERMITTED WITHIN MODULES (text data 19A9), through the
 * raiser 1599 (1380-1386), error exit pointer 1355; so the command-error path. Measured: in a
 * routine body the next line joins (tests/oracle100-fe QP65: EXPRESSION DOES NOT STORE A VALUE
 * on line 8), between declarations one message (QP66). $LOAD outside a module stays refused
 * (command, PLANC_CMD_LOAD): what the handler does with the file is not read. */
static const planc_token *load_in_module_on_f(parser *p)
{
    return command_error_raises_id(p, PLANC_D_NOT_PERMITTED_IN_MODULE);
}

static const planc_token *command_error_raise(parser *p, planc_diag_id id, int keep_line_end)
{
    const planc_token *t = &p->t[p->i];
    int failed = p->failed;
    command_error(p, t, id, planc_message_text(id));
    p->failed = failed;
    p->eos_back_tok = *t;
    p->eos_back_tok.kind = PLANC_TOK_ERROR;
    p->eos_back_tok.sub = (int)id;
    p->i++; /* not next(): that asks tk() */
    if (!keep_line_end && p->t[p->i].kind == PLANC_TOK_EOS && p->t[p->i].sub == '\n')
    {
        p->i++; /* the line end went with the command line */
    }
    p->eos_back = &p->eos_back_tok;
    return p->eos_back;
}

static const planc_token *command_error_raises_id(parser *p, planc_diag_id id)
{
    return command_error_raise(p, id, 0);
}

/* The same error, but the line end after the command stays: PLANC-100 F's $EXIT with the line
 * end, ";" or "%" right behind its name (end_command_on_f). */
static const planc_token *command_error_keeps_line_end(parser *p, planc_diag_id id)
{
    return command_error_raise(p, id, 1);
}

/* The malformed token command_error_raises handed to the parser, at tk(p). */
static int command_error_raised(parser *p)
{
    return p->eos_back && p->eos_back->kind == PLANC_TOK_ERROR &&
           (p->eos_back->sub == (int)PLANC_D_INVALID_COMMAND ||
            p->eos_back->sub == (int)PLANC_D_AMBIGUOUS_COMMAND);
}

/* size exemption: opcode table */
static int command(parser *p)
{
    const planc_token *t = tk(p);

    switch ((planc_cmd)t->sub)
    {
    /* $TARGET-MACHINE is a number in an expression: 500, or what planc_options says
     * (probe PRE03: prints 500, 500, 1; "$TA-MA" is the same command). parse.c makes
     * the value.
     *
     * $DATE is made a STRING token by the lexer (lexer.c, date_text: "JANUARY 2, 2026",
     * the day from SOURCE_DATE_EPOCH when that is set, so the bytes can be made again;
     * BUGS.md B6, probe tests/oracle/pre/DT01). It reaches this place only when no
     * date could be read; the expression parser refuses it by name. */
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
        else_command(p, t);
        return 1;
    case PLANC_CMD_ENDIF:
        /* the end of a branch that was compiled, or - with no $IF open - the error the
         * real compiler gives (probes CMD22, CMD34 line 4; PLANC-100 F: CH15) */
        if (p->if_depth == 0)
        {
            command_error(p, t, PLANC_D_IF_CONSTRUCTION,
                          planc_message_text(PLANC_D_IF_CONSTRUCTION));
        }
        else
        {
            p->if_depth--;
        }
        next(p);
        return 1;
    case PLANC_CMD_THEN:
        /* $THEN belongs to conditional(), which takes it after the test. Anywhere else:
         * probe CMD23 ("$THEN" as the first line). */
        command_error(p, t, PLANC_D_IF_CONSTRUCTION, planc_message_text(PLANC_D_IF_CONSTRUCTION));
        next(p);
        return 1;
    case PLANC_CMD_CONSTANT: /* $CONSTANT name=value,... (RM 10719) */
        constant_command(p);
        return 1;
    case PLANC_CMD_KILL:
        kill_command(p);
        return 1;
    case PLANC_CMD_MACRO:
        define_macro(p);
        return 1;
    case PLANC_CMD_ENDMACRO:
        misplaced_endmacro(p);
        return 1;
    /* '$' and a word that is no command of the compiler asked for: INVALID COMMAND, and
     * the rest of the line is gone with it (probes CMD16, CMD33 "$NOSUCH 1 =: n": one
     * message; PLANC-100 F: CH13). "$ND100-EXTENDED" on the ND-500 and "$CPU-EXTENSION"
     * on the ND-100 come here too (CMD02, CH03; lexer.c, `commands`).
     * Believed before: "not measured, an error of our own". */
    case PLANC_CMD_UNKNOWN:
    {
        size_t at = p->i;
        command_error(p, t, PLANC_D_INVALID_COMMAND, planc_message_text(PLANC_D_INVALID_COMMAND));
        next(p);
        command_error_joins(p, at);
        return 1;
    }
    /* a short name that fits several commands (probes CMD17 "$L", CMD30 "$CO"; CH14) */
    case PLANC_CMD_AMBIGUOUS:
    {
        size_t at = p->i;
        command_error(p, t, PLANC_D_AMBIGUOUS_COMMAND,
                      planc_message_text(PLANC_D_AMBIGUOUS_COMMAND));
        next(p);
        command_error_joins(p, at);
        return 1;
    }

    /* "$*", a line for the inline assembler (RM 11121-11154).
     *
     * The real compilers translate the line: "$* W1 := n; W1 + 1; W1 =: m" gives
     * m = n + 1 on PLANC-500 G (tutorial program ch16/T1605; probe ASM1, and ASM3 with a
     * parameter and a local) and "$* LDA n; AAA 1; STA m" on PLANC-100 F (CH11). Outside
     * a routine both say MISPLACED STATEMENT "" (ASM2 and CH16 between the declarations
     * of a module, ASM5 before the first module).
     *
     * This compiler has no inline assembler. Inside a routine the line is taken and the
     * COMPILE IS REFUSED: "not compiled yet: an inline assembly line ($*)". Until
     * 2026-10-12 the line was dropped without a word and the program did something
     * else. What building it needs, per back end:
     * docs/measurements/commands-2026-10-12.md, "What an inline assembler needs". */
    case PLANC_CMD_ASM:
        /* inside a routine the line is a statement: left for parse_statement (parse_asm,
         * BUGS.md A1); outside one it is the real message (probes ASM2, ASM5) */
        if (p->res->routine)
        {
            return 0;
        }
        command_error(p, t, PLANC_D_MISPLACED, msg_word(PLANC_D_MISPLACED, ""));
        next(p);
        return 1;

    /* $SEPARATE-DATA ON: code and data for separate memory areas, an ND-100 run-time
     * option (RM 10984-10996). PLANC-100 F makes another object for it and the program
     * can no longer be loaded with the one-bank library ("Mixed one/two bank routines",
     * probe CH01). For the ND-100 the unit is marked two-bank (ir_unit.two_bank): the
     * back end writes the data into the data area and the code into the program area
     * (tests/oracle100 TB1, TB3 to TB6; docs/measurements/two-bank-nd100-2026-11-29.md).
     * PLANC-500 G takes the line and writes the same object as without it, outside the
     * module and inside (probes CMD01, CMD25 against CMD10): nothing to do for the
     * ND-500. */
    case PLANC_CMD_SEPARATE_DATA:
        if (!command_is_off(t) && p->lay->machine == 100)
        {
            p->res->two_bank = 1;
        }
        next(p);
        return 1;
    /* $ND100-EXTENDED ON: PLANC-100 F then uses the extra instructions of the ND-100/CX
     * (RM 10998; probe CH02: PERT and LEAV where the plain object has JPL I). The ND-100
     * back end writes the plain instructions only: refused. The lexer gives this command
     * to no other target (INVALID COMMAND on PLANC-500 G, probe CMD02). */
    case PLANC_CMD_ND100_EXTENDED:
        if (!command_is_off(t))
        {
            fe_refuse(p->res, t, "$ND100-EXTENDED ON (the extra instructions of the ND-100/CX)");
        }
        next(p);
        return 1;
    /* $CPU-EXTENSION number (UG 7709-7722): which CPU of a family the code is for. On
     * PLANC-500 G the object is the same without a number and with 0, 1 and 2 (probes
     * CMD13, CMD15, CMD14, CMD03 against CMD10), so those four are taken. Any other
     * parameter was not measured: the compile is refused. PLANC-100 F does not have the
     * command (CH03); the lexer does not give it for that target. */
    case PLANC_CMD_CPU_EXTENSION:
    {
        char word[8];
        size_t n = command_word(t->text ? t->text : "", word, sizeof word);
        /* A run of operator characters as the parameter is read and dropped by the real
         * compiler, the number stays as with no parameter (lexer.c lex_directive, probe
         * exp/QF26): taken. */
        int dropped = t->text && t->text[0] &&
                      strchr("!\"*+-/:<=>?[\\]^{|}~.", t->text[0]) != NULL;
        if (!dropped && !(n == 0 || (n == 1 && word[0] >= '0' && word[0] <= '2')))
        {
            fe_refuse(p->res, t,
                      "$CPU-EXTENSION with a parameter other than 0, 1 or 2 "
                      "(not measured on PLANC-500 G)");
        }
        next(p);
        return 1;
    }
    /* $REAL-PRECISION number changes how many bytes a REAL takes (RM 11039-11049: 7
     * gives 32-bit, 10 gives 48-bit floating point). Both real compilers take the line
     * (probes CMD04, CH04; the object is the same when the program has no REAL). This
     * compiler knows one size per REAL type, so the compile is refused. (Every REAL is
     * refused today anyway, BUGS.md B3; this line must not start to pass in silence the
     * day REAL is built.)
     * PLANC-500 G, probes RD53 to RD73 (docs/measurements/real8-2026-10-19.md section 6):
     * a number of 8 or more makes EVERY REAL of the modules that follow a REAL8 (a plain
     * REAL, REAL PRECISION (6), a REAL literal, a named REAL constant); 7 and less change
     * nothing (RD54, RD65). A later 7 does not take it back (RD68, RD72), and the line
     * stands between modules, not inside one (RD58, RD60: COMMAND NOT PERMITTED WITHIN
     * MODULES, inside a routine too, RD58 line 22). Without a number the
     * real compiler answers "?" and stops (CMD27): refused. PLANC-100 F was not probed
     * for the effect: refused as before. */
    case PLANC_CMD_REAL_PRECISION:
    {
        char word[16];
        size_t n = command_word(t->text ? t->text : "", word, sizeof word);
        size_t k;
        int digits_only = n > 0 && n <= 9; /* nine digits fit an int32_t */
        int32_t value = 0;

        for (k = 0; digits_only && k < n; k++)
        {
            digits_only = word[k] >= '0' && word[k] <= '9';
            value = digits_only ? value * 10 + (word[k] - '0') : value;
        }
        if (p->lay->machine == 100)
        {
            fe_refuse(p->res, t, "$REAL-PRECISION on PLANC-100 F (the effect was not measured)");
        }
        else if (!digits_only)
        {
            fe_refuse(p->res, t, "$REAL-PRECISION without a plain number (not measured)");
        }
        else if (in_module(p))
        {
            /* PLANC-500 G, probes RD58 and RD60: one message per line, the number is
             * not taken, the compile goes on. */
            command_error(p, t, PLANC_D_NOT_PERMITTED_IN_MODULE,
                          planc_message_text(PLANC_D_NOT_PERMITTED_IN_MODULE));
        }
        else if (value >= 8)
        {
            p->real_double = 1;
        }
        next(p);
        return 1;
    }
    /* $LIBRARY-MODE ON puts a library mark in front of each outer module (RM
     * 11051-11081): the loader then takes the module only when something refers to it.
     * Measured on both compilers: with a module that exports, the object is another one
     * and the program no longer links as before (probes CMD11 against CMD12, CH18
     * against CH19); with a main program alone the object is the same (CMD06, CH06). No
     * back end here writes library marks.
     * PLANC-500 G (objects read group by group, docs/measurements/cross-compiler-gaps-
     * 2026-12-17.md row 16): a module that exports nothing gets no mark, its object is the
     * one without the command (CMD06, CMD28 with the command before MODULE, QG13 with it
     * inside the module); a module that exports gets one LIB group per exported name in
     * front of its definitions (CMD11: BEG, DMO, LIB SHARED, DDF SHARED). So on the ND-500
     * the command is taken and the outer module it covers is marked (NF_LIBRARY_MODE); the
     * lowering refuses a marked module that exports, as our object (nd500-as a.out) has
     * no place for a LIB group. The ND-100 and the host refuse ON as before: PLANC-100 F's
     * object was not read for this row.
     * $MODULE-LIBRARY-MODE ON (RM 11083-11093) makes every routine a library module of
     * its own; the object differs and the program fails when run or loaded (CMD07,
     * CH07): refused the same way. G writes a data module (DDF NAME@MODULE per variable)
     * and then one module per routine (LIB name, DEF name@MODULE, DRF NAME@MODULE for
     * each variable used, REF #X@MODULE for a library routine) - more than one module and
     * LIB groups, which our object cannot hold (CMD07, QG15; BUGS.md B32). */
    case PLANC_CMD_LIBRARY_MODE:
        if (p->lay->machine != 500)
        {
            if (!command_is_off(t))
            {
                fe_refuse(p->res, t, "$LIBRARY-MODE ON (library marks in the object)");
            }
        }
        else
        {
            p->library_mode = !command_is_off(t);
            if (p->library_mode && p->outer_module)
            {
                p->outer_module->flags |= NF_LIBRARY_MODE; /* QG13: inside the module */
            }
        }
        next(p);
        return 1;
    case PLANC_CMD_MODULE_LIBRARY_MODE:
        if (p->lay->machine == 500 && p->debug_mode)
        {
            /* PLANC-500 G, command case 17 (MODULE-LIBRARY-MODE, jump table 08008778):
             * when 080070E0 (DEBUG-MODE ON) is not 0, 08002F2E-08002F41 give ILLEGAL
             * COMMAND IN DEBUG-MODE (descriptor 0800865C, through 080035A8) and jump to
             * 08002F6D, past the ON/OFF reader 08001EC2 and the set of bit 7 of
             * 0800710C: the command is not carried out (probe dcl/K4P285, one message).
             * PLANC-100 F gives no message (real-compiler-faults.md) and takes the
             * command, so it is refused there as below. */
            command_error(p, t, PLANC_D_COMMAND_IN_DEBUG_MODE,
                          planc_message_text(PLANC_D_COMMAND_IN_DEBUG_MODE));
            next(p);
            return 1;
        }
        if (!command_is_off(t))
        {
            fe_refuse(p->res, t, "$MODULE-LIBRARY-MODE ON (every routine a library module)");
        }
        next(p);
        return 1;
    case PLANC_CMD_OPTION:
        option_command(p, t);
        next(p);
        return 1;
    /* Rows of PLANC-100 F's command table that PLANC-500 G does not have (BUGS.md B26;
     * the lexer gives them to no other target). What F's handlers do is not read: the
     * compile is refused by name. */
    case PLANC_CMD_DEFINE:
    case PLANC_CMD_LINK_TO:
    case PLANC_CMD_LOAD:
    case PLANC_CMD_OVERLAY:
    case PLANC_CMD_PROG_FILE:
    {
        planc_cmd c = (planc_cmd)t->sub;
        const char *name = c == PLANC_CMD_DEFINE    ? "DEFINE"
                           : c == PLANC_CMD_LINK_TO ? "LINK-TO"
                           : c == PLANC_CMD_LOAD    ? "LOAD"
                           : c == PLANC_CMD_OVERLAY ? "OVERLAY"
                                                    : "PROG-FILE";
        char what[80];
        snprintf(what, sizeof what, "$%s (what PLANC-100 F does with it is not read)", name);
        fe_refuse(p->res, t, what);
        next(p);
        return 1;
    }
    /* CROSS-REFERENCE (code 8), LINKAGE-REFERENCE (26H) and XREF (4; the lexer gives it the
     * id of CROSS-REFERENCE) go to one handler in PLANC-500 G, 08002E6E (jump table
     * 08008778, rows 4, 8 and 26H), which opens a work file (BUGS.md B26):
     *   - only when none is open yet (080075FC is 0, 08002E6E-08002E74), it reads a file
     *     name from the source with 08001A1C: default type XREF (descriptor 08008624),
     *     prompt WORK FILE-NAME: (08008630), buffer 08007560; a line end before the name
     *     is passed over (08001A2E-08001A32), so with no name the next line is the name;
     *   - opens it (MON 50B at 080212A1, through 080004A2 called at 08001BD3); for
     *     LINKAGE-REFERENCE it then sets bit 9 of 0800710C (08002F04-08002F0C).
     * Measured on G: with no such file (QP40 XREF, QP53 CROSS-REFERENCE, QP54
     * LINKAGE-REFERENCE; QP28 `$X` with no name) MON 50B answers 2EH, the terminal shows
     * NO SUCH FILE NAME and the COMPILE ends after line 1 with 0 diagnostics. With a file
     * XRF:XREF there, G maps it with MON 412B (access code 10), which ndmonlib does not
     * carry out, so what G writes into it and how the compile goes on is not measured.
     * Neither is copied: refused by name on both targets (F's handler is not read). */
    case PLANC_CMD_CROSS_REFERENCE:
    case PLANC_CMD_LINKAGE_REFERENCE:
        fe_refuse(p->res, t,
                  t->sub == PLANC_CMD_LINKAGE_REFERENCE
                      ? "$LINKAGE-REFERENCE (it opens a work file; not copied)"
                      : "$CROSS-REFERENCE or $XREF (it opens a work file; not copied)");
        next(p);
        return 1;
    /* $COMPILE is a command of the compiler's prompt (RM 10579). In a source file it is
     * not measured: an error of our own. */
    case PLANC_CMD_COMPILE:
        own_error_here(p, t,
                       "$COMPILE inside a source file (what PLANC-500 does with it "
                       "is not measured)");
        p->failed = 0;
        next(p);
        return 1;

    /* $EXIT in the source file itself ended the reading of the file in the lexer
     * (lex_directive: probes CMD32, CMD35) and is passed over here. In an included file
     * or in the text of a macro call nothing is measured: an error of our own. */
    case PLANC_CMD_EXIT:
        if (t->file != 0)
        {
            own_error_here(p, t,
                           "$EXIT in an included file or in a macro (what PLANC-500 "
                           "does with it is not measured)");
            p->failed = 0;
        }
        next(p);
        return 1;

    /* TAKEN AND IGNORED, each because it was measured or because the manual says it only
     * changes the listing:
     *   LIST, EJECT, LINE-BIAS, CALL-HIERARCHY: the listing only (RM 10852-10982).
     *       LIST and EJECT are in probes (LEX59, CMD18, CMD19; CH09), the other two have
     *       the manual line and no probe. (CROSS-REFERENCE and LINKAGE-REFERENCE are not
     *       here: G's handler opens a work file, see their case above.)
     *   NOLIST, OBLIST: the object is the one made without them on PLANC-500 G (probes
     *       QP29, QP30, QP38, QP39 against QP37, the NRF byte for byte).
     *   MESSAGE-TO-TERMINAL: prints its line while compiling (UG 9097).
     *   HELP: taken without a message in a source file (probe CMD31).
     *   DEBUG-MODE ON: the object gets information for the Symbolic Debugger (RM
     *       11095-11119) and nothing else changes: in the listings of probes CMD05 (G)
     *       and CH05 (F) every added group is a DBG group, the instructions are the
     *       same and the programs print the same; inside a module it is taken too
     *       (CMD24). Our object has no debug information with or without the line, so
     *       it is not the real compiler's bytes for such a source - a matter of the byte
     *       comparison, not of what the program does.
     *   EOF: the lexer stopped reading the file at this token (lex_directive). */
    case PLANC_CMD_DEBUG_MODE:
    {
        /* G keeps what the ON/OFF reader 08001EC2 returns in 080070E0 (08002C13);
         * $MODULE-LIBRARY-MODE tests it (above). A word that is neither ON nor OFF is
         * not measured and changes nothing here. */
        char word[8];
        size_t n = command_word(t->text ? t->text : "", word, sizeof word);
        if (n == 2 && strcmp(word, "ON") == 0)
        {
            p->debug_mode = 1;
        }
        else if (n == 3 && strcmp(word, "OFF") == 0)
        {
            p->debug_mode = 0;
        }
        next(p);
        return 1;
    }
    default:
        next(p);
        return 1;
    }
}

/* What may stand between two statements: line ends, ';' and compiler commands (C-004). */
static void separators(parser *p)
{
    for (;;)
    {
        const planc_token *t = tk(p);
        if (t->kind == PLANC_TOK_EOS)
        {
            next(p);
        }
        else if (t->kind == PLANC_TOK_DIRECTIVE)
        {
            if (!command(p))
            {
                break;
            }
        }
        else
        {
            break;
        }
    }
}
