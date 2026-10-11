/*
 * directives.inc - compile-time values and the compiler commands that stand in the source.
 * Part of parse.c (included there after the expression parser, which it needs); kept in a
 * file of its own only for size.
 */

/* ---- compile-time values ----------------------------------------------------------- */

/* Works out an expression of literals and constants. Returns 0 if it is not known at
 * compile time, 1 for an integer, 2 for a boolean (TRUE = 1). Arithmetic is 32-bit and
 * wraps, as integer literals do (probes LEX37, LEX45); division cuts towards zero (probe
 * EXP02). Reals are not worked out here: they stay text until a back end converts them. */
static int eval(fe_node *n, int32_t *v)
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
        if (n->op != PLANC_OP_MINUS || n->nkids != 1 || eval(n->kids[0], &a) != 1)
            return 0;
        *v = (int32_t)(0u - (uint32_t)a);
        return 1;
    case N_BINARY:
        if (n->nkids != 2)
            return 0;
        ka = eval(n->kids[0], &a);
        kb = eval(n->kids[1], &b);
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
            if (!type_size(n->kids[0]->type, &size, &align))
                return 0;
            *v = (int32_t)size;
            return 1;
        }
        ka = eval(n->kids[0], &a);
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
        kb = eval(n->kids[1], &b);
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
 * lines still count as lines (probe PRE01). */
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
 * cursor at the first line to compile. */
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
        if (eval(e, &v) != 2 && !p->failed)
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
 * numbers after the $INCLUDE line and everything after moves up by that many. */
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
    case PLANC_CMD_UNKNOWN:
        own_error_here(p, t, "unknown compiler command");
        next(p);
        return 1;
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
