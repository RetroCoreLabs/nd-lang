/* stmt.inc - conditions, declarations, control statements and the main loop (included by npl.c).
 *
 * Rules measured on the real compiler: tests/npl/probes D*, S*, C*, M*, X* and their golden files. */

/* ---------------------------------------------------------------- conditions */
static int is_rel(const char *s)
{
    static const char *const rels[] = {
        "=", "><", "<", ">=", ">", "<=", ">>", "<<", ">>=", "<<=", NULL};
    for (int i = 0; rels[i]; i++)
    {
        if (!strcmp(rels[i], s))
        {
            return 1;
        }
    }
    return 0;
}

/* a target that is a far jump (JMP I (NAME), also when the jump itself is left out: IF cond GO FAR VARIABLE, Y200) */
static int tgt_far(const char *target)
{
    return target[0] == '*' || (target[0] == '!' && target[1] == '*');
}

/* A jump target named before it is defined. Outside a SUBR (after a refused statement) it is a global name like an entry: not
 * in )KILL, reached as JMP I (NAME, and a test against zero is SKP and JMP I (measured: GF02 GF03 GF06 GF09, GL12). In a SUBR it
 * is a local label listed in )KILL, unless the declaration mode is 0 and kill is 0 (Y657). */
static int new_jump_target(C *c, const char *nm, int kill)
{
    int gi;
    if (!c->in_subr)
    {
        return add_sym(c, nm, SK_ENTRY);
    }
    gi = add_sym(c, nm, SK_LABEL);
    c->sym[gi].local = 1;
    if (kill && c->nkill < MAXKILL)
    {
        c->userkill[c->nkill++] = gi;
    }
    return gi;
}

/* The relations: the condition of the SKP that skips the jump when the test is TRUE (cc_true) or FALSE (cc_false),
 * and whether the two sides are written exchanged (swap). Measured in the N* and T* probes; the real compiler
 * always skips over a JMP, so a jump on a true test uses the opposite condition. */
struct rel_form
{
    const char *rel;
    const char *cc_true, *cc_false;
    int swap;
};
static const struct rel_form REL_FORM[] = {
    {"=", "UEQ", "EQL", 0},     {"><", "EQL", "UEQ", 0},   {"<", "GRE", "LST", 0},
    {">=", "LST", "GRE", 0},    {">", "GRE", "LST", 1},    {"<=", "LST", "GRE", 1},
    {">>", "MGRE", "MLST", 1},  {"<<", "MGRE", "MLST", 0}, {">>=", "MLST", "MGRE", 0},
    {"<<=", "MLST", "MGRE", 1},
};
static const struct rel_form *rel_form(const char *rel)
{
    for (size_t i = 0; i < sizeof REL_FORM / sizeof REL_FORM[0]; i++)
    {
        if (!strcmp(REL_FORM[i].rel, rel))
        {
            return &REL_FORM[i];
        }
    }
    return NULL;
}

/* The jump instructions the real compiler writes for a test against zero instead of SKP and JMP (measured: N15..N19,
 * U09, U13, U14, U17, U23, U25, U42, Y115, R15, U20, Y277). The target decides: T_ANY = always; T_NEAR = only a label
 * not seen yet (not an entry, not a pointer, not a variable, and no label waiting in front of the jump);
 * T_NEAR_OR_VAR = also a local variable as the target (then nothing is written at all: R15). */
enum
{
    T_ANY,
    T_NEAR,
    T_NEAR_OR_VAR
};
enum
{
    TC_NEAR,
    TC_VAR,
    TC_OTHER
};
struct jump_form
{
    int reg;
    int on_true;
    const char *rel;
    int tgt;
    const char *mn;
};
static const struct jump_form JUMP_FORM[] = {
    {R_A, 0, "=", T_ANY, "JAF"},         {R_A, 0, "><", T_ANY, "JAZ"},
    {R_A, 0, "<", T_ANY, "JAP"},         {R_A, 0, ">=", T_ANY, "JAN"},
    {R_A, 1, "=", T_NEAR_OR_VAR, "JAZ"}, {R_A, 1, "><", T_NEAR, "JAF"},
    {R_A, 1, "<", T_NEAR, "JAN"},        {R_A, 1, ">=", T_NEAR, "JAP"},
    {R_X, 0, "><", T_NEAR, "JXZ"},       {R_X, 1, "=", T_NEAR, "JXZ"},
};

static int target_class(C *c, const char *target)
{
    if (c->pre_jmp_label || tgt_far(target) || target[0] == '^')
    {
        return TC_OTHER;
    }
    return target[0] == '!' ? TC_VAR : TC_NEAR;
}


static void emit_jmp(C *c, const char *mn, const char *target)
{
    if (target[0] == '!')
    {
        return; /* the jump is left out (IF cond GO VARIABLE) */
    }
    if (c->pre_jmp_label && !strcmp(mn, "JMP"))
    {
        print_gen_label(c, c->pre_jmp_label);
        c->pre_jmp_label = 0;
    }
    if (target[0] == '^')
    { /* JMP I NAME: through a pointer */
        Img im;
        img_clear(&im);
        img_put(&im, COL_MN, mn);
        img_put(&im, COL_I, " I");
        img_put(&im, COL_ARG, target + 1);
        img_out(c, &im);
        return;
    }
    if (target[0] == '*')
    { /* JMP I (NAME: an entry outside */
        Img im;
        img_clear(&im);
        img_put(&im, COL_MN, mn);
        img_put(&im, COL_I, " I");
        img_put(&im, COL_PAREN, "(");
        img_put(&im, COL_ARG, target + 1);
        img_out(c, &im);
        return;
    }
    emit_arg(c, mn, target);
}

/* One condition. on_true = 0: jump to target when the condition is FALSE (IF/AND/WHILE).
 * on_true = 1: jump to target when it is TRUE (before an OR, and IF cond GO label).
 * Returns 0, or -1 after an error has been reported. */
static int cond_one(C *c, int *prim, int on_true, const char *target)
{
    Tok *t0 = cur(c);
    Opnd l, r;
    int R = *prim ? *prim : R_A;
    int rc;
    int zero_reg = 0; /* IF 0 BIT n: the bit test is on the zero register field */
    char f6[8], f10[8];

    if (c->cond_word && (t0->type == TK_EOL || t0->type == TK_SEMI || t0->type == TK_EOF))
    {
        /* IF with nothing after it: ERROR IN IF naming the word, and the end that was read is lost with the next statement
         * (measured: P12 MMON IF) */
        char wn[8];
        last_name_read(c, wn);
        report(c, ctx_error(c->cond_word), wn, t0, t0->line + 1, 1);
        c->swallow_next = 1;
        skip_stmt(c);
        return -1;
    }
    if (t0->type == TK_NUM && t0->val == 0 && peek_at(c, 1)->type == TK_OP &&
        (!strcmp(peek_at(c, 1)->text, "=") || !strcmp(peek_at(c, 1)->text, "><")))
    {
        /* IF 0><V, IF 0=T : the zero stays the zero register, the right side is compared with it: SKP ST  UEQ
         * (measured: Y177, Y178, U03) */
        int eq = !strcmp(peek_at(c, 1)->text, "=");
        Opnd z;
        int zrc, rr = R_T;
        adv(c);
        adv(c);
        zrc = parse_operand(c, &z);
        if (zrc == -3 && c->force_ctx && z.kind == O_VAR && z.sym >= 0)
        {
            /* 0><V( : the name is loaded, then the error (Y180, U03) */
            do_load(c, R_T, &z);
            c->force_ctx = NULL;
            error_at(c, E_ELEM, z.name, t0);
            skip_stmt(c);
            return -1;
        }
        if (zrc == -2)
        {
            error_at(c, E_ELEM, z.name, t0);
            skip_stmt(c);
            return -1;
        }
        if (zrc == -3)
        {
            err_expr(c, z.name, t0);
            return -1;
        }
        if (zrc < 0)
        {
            error_at(c, E_RELATION, NULL, t0);
            skip_stmt(c);
            return -1;
        }
        if (z.kind == O_REG)
        {
            rr = z.reg;
        }
        else if (do_load(c, R_T, &z) < 0)
        {
            err_op(c, z.sym >= 0 ? z.name : "T", t0);
            return -1;
        }
        rfield(f6, 'S', rr);
        emit_zero_cmd(c, "SKP", f6, NULL,
                      eq ? (on_true ? "UEQ" : "EQL") : (on_true ? "EQL" : "UEQ"));
        emit_jmp(c, "JMP", target);
        *prim = R_A;
        return 0;
    }

    if (t0->type == TK_ID && reg_of(t0->text) && reg_is1bit(reg_of(t0->text)) &&
        (peek_at(c, 1)->type == TK_ID &&
         (word_of(peek_at(c, 1)->text) == W_NBIT || word_of(peek_at(c, 1)->text) == W_BIT)))
    {
        /* IF K NBIT GO X : the one-bit register tested for "not set" (measured: U13) */
        int nb = word_of(peek_at(c, 1)->text) == W_NBIT;
        if (!nb)
        {
            /* IF K BIT is ILL. ELEM -BIT-, with or without a bit number after it, for K and C; only NBIT is taken
             * (measured: BZ22, BZ48, BZ49, BZ53, BZ54) */
            error_at(c, E_ELEM, "BIT", peek_at(c, 1));
            skip_stmt(c);
            return -1;
        }
        R = reg_of(t0->text);
        adv(c);
        adv(c);
        *prim = R;
        emit_zero_cmd(c, "BSKP", (nb ^ on_true) ? "ZRO" : "ONE", onebit_text(R), NULL);
        emit_jmp(c, "JMP", target);
        return 0;
    }
    if (t0->type == TK_NUM && t0->val == 0 && peek_at(c, 1)->type == TK_ID &&
        (word_of(peek_at(c, 1)->text) == W_BIT || word_of(peek_at(c, 1)->text) == W_NBIT))
    {
        /* IF 0 BIT n, IF 0 NBIT n: the zero register field, nothing loaded and no destination register: BSKP ONE 0,
         * BSKP ZRO 30. IF 5 BIT 0 loads A (SAA 5, BSKP .. DA) as any other constant does (measured: BZ12, BZ13, BZ19,
         * BZ31, BZ32, BZ33, BZ52, BZ58) */
        adv(c);
        zero_reg = 1;
    }
    else if (!(t0->type == TK_OP && is_rel(t0->text)) &&
             !(t0->type == TK_ID && (word_of(t0->text) == W_BIT || word_of(t0->text) == W_NBIT)))
    {
        /* IF X:=RTREF=RTRES, IF D:=A SHZ -10<3 : loads and operations first, then the relation (measured: U02, U10) */
        int before = c->errors, pr = R_NONE;
        (void)l;
        (void)rc;
        do_expr_stmt(c, &pr, NULL);
        if (c->errors != before || pr == R_NONE)
        {
            return -1;
        }
        R = pr;
    }
    if (t0->type == TK_OP && is_rel(t0->text))
    {
        R = R_A; /* a relation with no left side is about A, after AND and after OR (Y61..Y64, U12) */
    }
    *prim = R;

    /* bit tests */
    if (is_word(c, W_BIT) || is_word(c, W_NBIT))
    {
        int nbit = is_word(c, W_NBIT);
        char bit[24];
        adv(c);
        rc = parse_operand(c, &r);
        if (rc == -2 || (rc == 0 && r.kind != O_CONST && r.kind != O_ZERO))
        {
            /* a bit number that is a variable or a name not seen: ILL. ELEM -NAME- (measured: U20) */
            error_at(c, E_ELEM, r.name, t0);
            skip_stmt(c);
            return -1;
        }
        if (rc < 0)
        {
            err_op(c, REGNAME[R], t0);
            return -1;
        }
        octal(bit, (r.kind == O_ZERO ? 0 : r.val) * 8);
        if (zero_reg)
        {
            f10[0] = 0;
        }
        else
        {
            rfield(f10, 'D', R);
        }
        emit_zero_cmd(c, "BSKP", (nbit ^ on_true) ? "ZRO" : "ONE", f10, bit);
        emit_jmp(c, "JMP", target);
        return 0;
    }
    if (!(cur(c)->type == TK_OP && is_rel(cur(c)->text)))
    {
        if (reg_is1bit(R))
        {
            emit_zero_cmd(c, "BSKP", on_true ? "ZRO" : "ONE", onebit_text(R), NULL);
            emit_jmp(c, "JMP", target);
            return 0;
        }
        if (c->cond_word)
        {
            /* A condition with an operand and no relation after it. The element that stands there is named: a word or a name
             * the compiler does not know gives ERROR IN IF/WHILE (IF D0 THEN, IF 3 GO, IF V UNDEF: Y276 C3 C4 C5 C7 C8), a
             * register or a name it knows gives ERROR IN EXPR. (IF A SIBAS, IF 3 T: C1 C2 C11 C10), the end of the line
             * names the word of the statement (C6) and a number the same word in ERROR IN EXPR. (C9) */
            Tok *x = cur(c);
            char wn[8];
            int code;
            if (x->type == TK_ID)
            {
                int known = !word_of(x->text) && (reg_of(x->text) || find_sym(c, x->text) >= 0);
                canon5(x->text, wn);
                code = known ? E_EXPR : ctx_error(c->cond_word);
            }
            else
            {
                /* no name follows: the last name read is blamed, which is the operand when that is a name and else the word
                 * of the statement (IF is entered as ",IF", WHILE as WHILE: C6 K3 K4) */
                int at_end = x->type == TK_EOL || x->type == TK_SEMI || x->type == TK_EOF;
                last_name_read(c, wn);
                code = at_end ? ctx_error(c->cond_word) : E_EXPR;
                if (at_end)
                {
                    c->swallow_next =
                        1; /* the end of the line was read to find out: it is lost with the next statement */
                }
            }
            report(c, code, wn, t0, t0->line + 1, 1);
            skip_stmt(c);
            return -1;
        }
        error_at(c, E_RELATION, NULL, t0);
        skip_stmt(c);
        return -1;
    }
    {
        char rel[8];
        const char *cc, *first_S, *second_D;
        int swap;
        Tok *rt = cur(c);
        str_set(rel, sizeof rel, rt->text);
        adv(c);
        rc = parse_operand(c, &r);
        if (rc == -2)
        {
            error_at(c, E_ELEM, r.name, rt);
            skip_stmt(c);
            return -1;
        }
        if (rc == -3 && c->force_ctx && strcmp(c->force_ctx, "DATA EXPR"))
        {
            c->force_ctx = NULL;
            if (r.kind == O_VAR && r.sym >= 0)
            {
                do_load(c, R_T, &r); /* the name is loaded, then the error (U39, U42) */
            }
            error_at(c, E_ELEM, r.name, rt);
            skip_stmt(c);
            return -1;
        } /* A<=NAME( : ILL. ELEM (U39) */
        if (rc == -3)
        {
            err_expr(c, r.name, rt);
            return -1;
        } /* IF A=X.DIPO1: ERROR IN EXPR. -DIPO1- (measured: U17) */ /* IF V>=NOTDEF: ILL. ELEM -NOTDE- (measured: U13, Y01, Y02) */
        if (rc < 0)
        {
            error_at(c, E_RELATION, NULL, rt);
            skip_stmt(c);
            return -1;
        }
        (void)first_S;
        (void)second_D;
        {
            const struct rel_form *rf = rel_form(rel);
            if (!rf)
            {
                error_at(c, E_RELATION, NULL, rt);
                skip_stmt(c);
                return -1;
            }
            cc = on_true ? rf->cc_true : rf->cc_false;
            swap = rf->swap;
        }

        if (r.kind == O_ZERO && c->no_compare)
        {
            return 0;
        }
        if (r.kind == O_ZERO)
        {
            /* a jump instruction instead of SKP and JMP, where the real compiler uses one (table JUMP_FORM) */
            {
                int tc = target_class(c, target);
                for (size_t k = 0; k < sizeof JUMP_FORM / sizeof JUMP_FORM[0]; k++)
                {
                    const struct jump_form *jf = &JUMP_FORM[k];
                    if (jf->reg != R || jf->on_true != on_true || strcmp(jf->rel, rel))
                    {
                        continue;
                    }
                    if (jf->tgt == T_NEAR && tc != TC_NEAR)
                    {
                        continue;
                    }
                    if (jf->tgt == T_NEAR_OR_VAR && tc != TC_NEAR && tc != TC_VAR)
                    {
                        continue;
                    }
                    emit_jmp(c, jf->mn, target);
                    return 0;
                }
            }
            /* zero as the other side: the source (or destination) field stays empty */
            if (!swap)
            {
                rfield(f10, 'D', R);
                emit_zero_cmd(c, "SKP", NULL, f10, cc);
            }
            else
            {
                rfield(f6, 'S', R);
                emit_zero_cmd(c, "SKP", f6, NULL, cc);
            }
            emit_jmp(c, "JMP", target);
            return 0;
        }
        {
            int rr = R_T;
            if (r.kind == O_REG)
            {
                rr = r.reg;
                if (is_op(c, ":="))
                {
                    /* IF T=X:=7 : the right side is loaded first, then the registers are compared (measured: Y99, Y10) */
                    Opnd v;
                    Tok *vt;
                    adv(c);
                    vt = cur(c);
                    {
                        int vrc = parse_operand(c, &v);
                        if (vrc == -2)
                        {
                            err_op(c, v.name, vt);
                            return -1;
                        }
                        if (vrc == -3)
                        {
                            err_expr(c, v.name, vt);
                            return -1;
                        } /* IF A=X:=7ISRS: the unknown name (U25) */
                        if (vrc < 0 || do_load(c, rr, &v) < 0)
                        {
                            err_op(c, REGNAME[rr], vt);
                            return -1;
                        }
                    }
                }
                if ((is_op(c, "+") || is_op(c, "-")) && peek_at(c, 1)->type == TK_NUM)
                {
                    /* IF REMSIZ<T+3 : the number is added to T first (measured: U42 AAT 3);
                     * with another register it is ILL. OPERATION -REG- (Y205: X<D+3 gives -D-) */
                    int ch = cur(c)->text[0];
                    long nv = peek_at(c, 1)->val;
                    if (rr != R_T)
                    {
                        err_op(c, REGNAME[rr], rt);
                        return -1;
                    }
                    adv(c);
                    adv(c);
                    emit_num_arg(c, "AAT", ch == '-' ? -nv : nv);
                }
                else if ((is_op(c, "+") || is_op(c, "-")) && peek_at(c, 1)->type == TK_ID &&
                         reg_of(peek_at(c, 1)->text))
                {
                    /* IF X<D+A : the register is added to (taken from) the right side register first:
                     * RADD SA DD, then SKP SD DX (measured: Y203, Y204, Y206, Y207) */
                    int ch = cur(c)->text[0];
                    int r2 = reg_of(peek_at(c, 1)->text);
                    char s6[8], d10[8];
                    adv(c);
                    adv(c);
                    rfield(s6, 'S', r2);
                    rfield(d10, 'D', rr);
                    emit_zero_cmd(c, ch == '-' ? "RSUB" : "RADD", s6, d10, NULL);
                }
                else if ((is_op(c, "+") || is_op(c, "-")) && peek_at(c, 1)->type == TK_ID)
                {
                    /* IF X<D+V, IF X<T+V with a variable: ILL. OPERATION -V-, nothing written (measured: Y216, Y217) */
                    char vn[8];
                    canon5(peek_at(c, 1)->text, vn);
                    err_op(c, vn, rt);
                    return -1;
                }
            }
            else if (do_load(c, R_T, &r) < 0)
            {
                err_op(c, r.sym >= 0 ? r.name : REGNAME[R], rt);
                return -1;
            }
            else if (is_op(c, "+") || is_op(c, "-"))
            {
                /* V-W on the right: the next operand is added to T; a variable cannot be (measured: T09, T18) */
                int ch = cur(c)->text[0];
                Opnd o2;
                Tok *at;
                char mn2[8];
                adv(c);
                at = cur(c);
                if (parse_operand(c, &o2) < 0 || (o2.kind != O_CONST && o2.kind != O_ZERO))
                {
                    err_op(c, o2.name[0] ? o2.name : REGNAME[R], at);
                    return -1;
                }
                snprintf(mn2, sizeof mn2, "AAT");
                emit_num_arg(c, mn2, ch == '-' ? -o2.val : o2.val);
            }
            if (rr == R_T)
            {
                int wr;
                while ((wr = word_on_t(c)) > 0)
                {
                }
                if (wr < 0)
                {
                    return -1;
                }
            }
            if (!swap)
            {
                rfield(f6, 'S', rr);
                rfield(f10, 'D', R);
            }
            else
            {
                rfield(f6, 'S', R);
                rfield(f10, 'D', rr);
            }
            if (c->no_compare)
            {
                return 0;
            }
            emit_zero_cmd(c, "SKP", f6, f10, cc);
            emit_jmp(c, "JMP", target);
        }
    }
    return 0;
}

/* A condition goes on at the next line when that line starts with AND, OR or THEN: after a test the compiler reads
 * the next element, and the end of the line only fetches the next statement, whose first word is then the connector
 * (U20, U37). After a test that failed the error recovery stops at the end of the line, so that next line is read as a
 * statement of its own: AND / OR there is an ILL. STATEMENT (measured: Y245, Y246). */
static int cont_word(Tok *t)
{
    int w = t->type == TK_ID ? word_of(t->text) : 0;
    return w == W_AND || w == W_OR || w == W_THEN;
}

static void cont_line(C *c)
{
    if (cur(c)->type == TK_EOL && cont_word(peek_at(c, 1)))
    {
        adv(c);
    }
}

static int cond_one(C *c, int *prim, int on_true, const char *target);
static int cond_one_c(C *c, int *prim, int on_true, const char *target)
{
    int r = cond_one(c, prim, on_true, target);
    if (r >= 0)
    {
        cont_line(c);
    }
    return r;
}

/* the word that ends the condition now at the cursor (not nested in parentheses) */
static int next_connector(C *c)
{
    int depth = 0;
    for (int i = c->pos; i < c->ts.n; i++)
    {
        Tok *t = &c->ts.t[i];
        if (t->type == TK_EOF)
        {
            return W_NONE;
        }
        if (t->type == TK_OP && !strcmp(t->text, "("))
        {
            depth++;
        }
        else if (t->type == TK_OP && !strcmp(t->text, ")"))
        {
            depth--;
        }
        else if (t->type == TK_ID && depth == 0)
        {
            int w = word_of(t->text);
            if (w == W_AND || w == W_OR || w == W_THEN || w == W_GO || w == W_DO)
            {
                return w;
            }
        }
        else if (t->type == TK_EOL && depth == 0 && i > c->pos)
        {
            /* a condition ends at the end of the line (WHILE) unless the next line starts with a connector */
            if (i + 1 < c->ts.n && cont_word(&c->ts.t[i + 1]))
            {
                continue;
            }
            return W_NONE;
        }
    }
    return W_NONE;
}

static void gen_target(C *c, int lab, char *dst)
{
    (void)c;
    labname(dst, lab);
}

/* ---------------------------------------------------------------- nesting */
static Nest *nest_top(C *c)
{
    return c->nnest ? &c->nest[c->nnest - 1] : NULL;
}

static Nest *nest_push(C *c, int type)
{
    Nest *n;
    if (c->nnest >= 32)
    {
        return NULL;
    }
    n = &c->nest[c->nnest++];
    memset(n, 0, sizeof *n);
    n->type = type;
    n->ctrlsym = -1;
    return n;
}

static void do_if_body(C *c)
{
    Tok *t0 = cur(c);
    Nest n;
    int prim = R_A;
    char tg[16];
    int gen_save = c->ngen, lab_save = c->nlab;
    int done_one = 0;
    memset(&n, 0, sizeof n);
    n.type = N_IF;
    adv(c);

    {
        /* IF ... GO NAME: the name is entered in the table before the tests are read, so it keeps that place in
         * )KILL even when a test fails and no jump is written (Y260..Y263; U13 XOUT before OUT, U20 EN5TI before
         * P0STA). A name entered this way and never defined is not listed (Y46). */
        int depth = 0;
        for (int i = c->pos; i < c->ts.n; i++)
        {
            Tok *t = &c->ts.t[i];
            if (t->type == TK_EOF || t->type == TK_SEMI)
            {
                break;
            }
            if (t->type == TK_EOL && !(i + 1 < c->ts.n && cont_word(&c->ts.t[i + 1])))
            {
                break;
            }
            if (t->type == TK_OP && !strcmp(t->text, "("))
            {
                depth++;
            }
            else if (t->type == TK_OP && !strcmp(t->text, ")"))
            {
                depth--;
            }
            else if (t->type == TK_ID && depth == 0)
            {
                int w = word_of(t->text);
                if (w == W_THEN || w == W_DO)
                {
                    break;
                }
                if (w == W_GO)
                {
                    Tok *g = &c->ts.t[i + 1];
                    if (g->type == TK_ID && word_of(g->text) == W_FAR)
                    {
                        g = &c->ts.t[i + 2];
                    }
                    if (g->type == TK_ID && !word_of(g->text) && !reg_of(g->text) &&
                        find_sym(c, g->text) < 0)
                    {
                        char gn[8];
                        int gi;
                        symkey(g->text, gn);
                        /* in the declaration mode 0 the target is not listed in )KILL (measured: Y657) */
                        gi = new_jump_target(c, gn, !c->decl_dead);
                        if (c->sym[gi].kind == SK_LABEL)
                        {
                            c->sym[gi].quote_only = 1;
                        }
                    }
                    break;
                }
            }
        }
    }

    for (;;)
    {
        int conn = next_connector(c);
        if (conn == W_NONE)
        {
            /* no THEN, GO, AND or OR after this test: the test is read first (its loads are written, not the compare),
             * so an error in the test comes first (IF B><V AND W BIT NOTDEF: LDA W, ILL. ELEM -NOTDE-, Y247); else
             * the element after the test is the error: ERROR IN EXPR. -A- (measured: T20) */
            char en[8] = "";
            int rc;
            c->no_compare = 1;
            rc = cond_one_c(c, &prim, 0, "!");
            c->no_compare = 0;
            if (rc < 0)
            {
                if (!done_one)
                {
                    c->ngen = gen_save;
                    c->nlab = lab_save;
                }
                return;
            }
            if (cur(c)->type == TK_ID)
            {
                canon5(cur(c)->text, en);
            }
            error_at(c, E_EXPR, en[0] ? en : NULL, t0);
            skip_stmt(c);
            return;
        }
        if (conn == W_OR)
        {
            int fresh_tl = !n.tl, g0 = c->ngen, l0 = c->nlab;
            if (!n.tl)
            {
                n.tl = newgen(c);
            }
            gen_target(c, n.tl, tg);
            if (cond_one_c(c, &prim, 1, tg) < 0)
            {
                if (!done_one)
                {
                    c->ngen = gen_save;
                    c->nlab = lab_save;
                }
                else if (fresh_tl)
                {
                    c->ngen = g0;
                    c->nlab = l0;
                } /* the label of an OR that failed is not kept (Y59) */
                return;
            }
            done_one = 1;
            adv(c);
            continue;
        }
        if (conn == W_AND)
        {
            if (!n.fl)
            {
                n.fl = newgen(c);
            }
            gen_target(c, n.fl, tg);
            if (cond_one_c(c, &prim, 0, tg) < 0)
            {
                if (!done_one)
                {
                    c->ngen = gen_save;
                    c->nlab = lab_save;
                }
                return;
            }
            done_one =
                1; /* a label that a jump already uses stays, also after an error (measured: Y45) */
            adv(c);
            continue;
        }
        if (conn == W_GO)
        {
            /* IF cond GO label: the jump is taken when the condition is true */
            Tok *g;
            char nm[24];
            int fl;
            int far_go = 0;
            int gofar = 0;
            int new_label = 0;
            /* parse the target first to know its text, then emit the condition */
            int save = c->pos;
            while (!is_word(c, W_GO))
            {
                adv(c);
            }
            adv(c);
            if (is_word(c, W_FAR))
            {
                gofar = 1;
                adv(c);
            }
            g = cur(c);
            if (g->type != TK_ID)
            {
                error_at(c, E_STATEMENT, NULL, g);
                skip_stmt(c);
                return;
            }
            {
                int gv = find_sym(c, g->text);
                if (c->decl_dead || (gv >= 0 && c->sym[gv].kind == SK_VAR && (!c->sym[gv].isptr || gofar)))
                {
                    /* IF cond GO VARIABLE: nothing is written, ILL. OPERATION -GO- (measured: R15); GO FAR VARIABLE the same (Y200, Y202),
                     * and GO FAR POINTER too (measured: JI11).
                     * In the declaration mode 0 (after the PSID of a DISP that failed) every target is taken so (measured: Y657) */
                    int sv = c->pos;
                    int vg0 = c->ngen, vl0 = c->nlab;
                    if (!n.fl)
                    {
                        n.fl = newgen(c); /* the label is made (measured: R15) */
                    }
                    /* the compare is written without its jump: A=5 gives SAT and SKP, A=0 nothing (G01, G06, R15) */
                    c->pos = save;
                    {
                        int crc;
                        c->pre_jmp_label = n.tl;
                        /* GO FAR, or a global variable (reached as a far target): the zero compare is a SKP, not a
                         * jump (Y200, Y277); a local variable: no compare for A=0 (R15) */
                        crc = cond_one_c(
                            c, &prim, 1,
                            (gofar || (gv >= 0 && c->sym[gv].attr == AT_GLOBAL)) ? "!*" : "!");
                        if (crc < 0)
                        {
                            c->pre_jmp_label = 0;
                            c->ngen = vg0;
                            c->nlab = vl0;
                        } /* a failed test makes no label (U42) */
                        else
                        {
                            /* in front of an OR the label of the first test stands where the jump would be (measured: Y192, U41) */
                            if (c->pre_jmp_label)
                            {
                                print_gen_label(c, c->pre_jmp_label);
                                c->pre_jmp_label = 0;
                            }
                            c->pos = sv;
                            /* IF cond GO VARIABLE: the element is GO, for a bit test the BIT or NBIT word (U10) */
                            const char *el = "GO";
                            {
                                int jj;
                                for (jj = save; jj < c->ts.n && c->ts.t[jj].type != TK_EOL; jj++)
                                {
                                    if (c->ts.t[jj].type == TK_ID &&
                                        word_of(c->ts.t[jj].text) == W_GO)
                                    {
                                        break;
                                    }
                                    if (c->ts.t[jj].type == TK_ID &&
                                        word_of(c->ts.t[jj].text) == W_BIT)
                                    {
                                        el = "BIT";
                                        break;
                                    }
                                    if (c->ts.t[jj].type == TK_ID &&
                                        word_of(c->ts.t[jj].text) == W_NBIT)
                                    {
                                        el = "NBIT";
                                        break;
                                    }
                                }
                            }
                            error_at(c, E_OPERATION, el, t0);
                            skip_stmt(c);
                        }
                    }
                    return;
                }
            }
            symkey(g->text, nm);
            {
                int gi = find_sym(c, g->text);
                if (gi < 0 && !reg_of(nm))
                {
                    new_label = 1;
                    /* the name is entered at its first use, so it is in )KILL in the order of the real compiler (U07) */
                    gi = new_jump_target(c, nm, 1);
                }
                c->go_defined = (gi >= 0 && c->sym[gi].kind == SK_LABEL && c->sym[gi].defined);
                if (gofar || (gi >= 0 && c->sym[gi].kind == SK_ENTRY))
                {
                    memmove(nm + 1, nm, strlen(nm) + 1);
                    nm[0] = '*'; /* emit_jmp: JMP I (NAME */
                }
                else if (gi >= 0 && c->sym[gi].kind == SK_VAR && c->sym[gi].isptr)
                {
                    memmove(nm + 1, nm, strlen(nm) + 1);
                    nm[0] = '^'; /* emit_jmp: JMP I NAME */
                }
                far_go = 1;
            }
            c->pos = save;
            c->pre_jmp_label = n.tl;
            if (cond_one_c(c, &prim, 1, nm) < 0)
            {
                c->pre_jmp_label = 0;
                /* the jump was not written: the name keeps its place in the table, so when it is defined later it
                 * stands in )KILL where the IF was (Y260..Y263; U13 XOUT before OUT, U20 EN5TI before P0STA),
                 * but a name that is never defined is not listed (measured: Y46) */
                (void)new_label;
                return;
            }
            if (c->pre_jmp_label)
            {
                print_gen_label(c, c->pre_jmp_label);
                c->pre_jmp_label = 0;
            }
            {
                int gi3 = find_sym(c, g->text);
                if (gi3 >= 0 && c->sym[gi3].kind == SK_LABEL)
                {
                    /* the jump is written: the name is listed, also a name carried from an earlier SUBR (measured: KL11) */
                    c->sym[gi3].quote_only = 0;
                }
            }
            while (!is_word(c, W_GO))
            {
                adv(c);
            }
            adv(c);
            if (is_word(c, W_FAR))
            {
                adv(c);
            }
            adv(c);
            c->go_defined = 0;
            (void)far_go;
            fl = n.fl ? n.fl : newgen(c);
            print_gen_label(c, fl);
            return;
        }
        /* THEN (or the end of the line) */
        {
            int fresh_fl = !n.fl, g0 = c->ngen, l0 = c->nlab;
            if (!n.fl)
            {
                n.fl = newgen(c);
            }
            gen_target(c, n.fl, tg);
            if (cond_one_c(c, &prim, 0, tg) < 0)
            {
                if (!done_one)
                {
                    c->ngen = gen_save;
                    c->nlab = lab_save;
                }
                else if (fresh_fl)
                {
                    c->ngen = g0;
                    c->nlab = l0;
                } /* the label of a failed last test is not kept (U14) */
                return;
            }
        }
        if (is_word(c, W_THEN))
        {
            adv(c);
        }
        else
        {
            char en[8] = "";
            if (cur(c)->type == TK_ID)
            {
                canon5(cur(c)->text, en);
            }
            error_at(c, E_EXPR, en[0] ? en : NULL, t0); /* measured: T20 */
            skip_stmt(c);
            return;
        }
        if (n.tl)
        {
            print_gen_label(c, n.tl);
        }
        {
            Nest *p = nest_push(c, N_IF);
            if (!p)
            {
                return;
            }
            *p = n;
        }
        return;
    }
}

/* the word of the statement is known while its condition is read: a name followed by ( that is no array is
 * ERROR IN IF / ERROR IN WHILE with the name (measured: U12, U21, U06, U27, U41) */
static void do_if(C *c)
{
    c->cond_word = "IF";
    do_if_body(c);
    c->cond_word = NULL;
}

static void do_else(C *c)
{
    Nest *n = nest_top(c);
    Tok *t = cur(c);
    adv(c);
    if (!n || n->type != N_IF || n->el)
    {
        if (n)
        {
            error_at(c, E_ELSE_FI, NULL, t);
            c->nnest--;
        } /* something else is open (U10, U21, G03, G04) */
        else
        {
            error_at(c, E_ELSE_FI_OD, NULL, t);
        }
        skip_stmt(c);
        return;
    }
    n->el = newgen(c);
    {
        char tg[16];
        /* GO LABEL directly in front of ELSE on the same line: the jump over the ELSE part is not written, the label
         * stays (measured: Y103..Y107). With ELSE on a line of its own it is written (U17, U27). */
        int after_jump = c->prev_go;
        labname(tg, n->el);
        if (!after_jump)
        {
            emit_jmp(c, "JMP", tg);
        }
    }
    if (!n->fl)
    {
        n->fl = newgen(c);
    }
    print_gen_label(c, n->fl);
}

static void do_fi(C *c)
{
    Nest *n = nest_top(c);
    Tok *t = cur(c);
    adv(c);
    if (!n || n->type != N_IF)
    {
        if (n)
        {
            error_at(c, E_ELSE_FI, NULL, t);
            c->nnest--;
        }
        else
        {
            error_at(c, E_ELSE_FI_OD, NULL, t);
        }
        skip_stmt(c);
        return;
    }
    if (n->el)
    {
        print_gen_label(c, n->el);
    }
    else
    {
        if (!n->fl)
        {
            n->fl = newgen(c);
        }
        print_gen_label(c, n->fl);
    }
    c->nnest--;
}

static void do_do(C *c)
{
    Nest *n = nest_push(c, N_DO);
    adv(c);
    if (!n)
    {
        return;
    }
    n->sl = newgen(c);
    n->el = newgen(c);
    print_gen_label(c, n->sl);
}

static void do_while_body(C *c)
{
    int prim = R_A;
    int tl = 0;
    char tg[16], tg2[16];
    int k;
    Tok *t = cur(c);
    adv(c);

    for (k = c->nnest - 1; k >= 0; k--)
    {
        if (c->nest[k].type == N_DO || c->nest[k].type == N_FOR)
        {
            break;
        }
    }
    if (k < 0)
    {
        /* WHILE with no DO open: the last name of the line is the element (measured: U03, U21, U30, U37) */
        char en[8] = "";
        int j = c->pos, has_and = 0;
        while (j < c->ts.n && c->ts.t[j].type != TK_EOL && c->ts.t[j].type != TK_SEMI &&
               c->ts.t[j].type != TK_EOF)
        {
            if (c->ts.t[j].type == TK_ID || c->ts.t[j].type == TK_QUOTE)
            {
                canon5(c->ts.t[j].text, en);
            }
            if (c->ts.t[j].type == TK_ID && word_of(c->ts.t[j].text) == W_AND)
            {
                has_and = 1;
            }
            j++;
        }
        int werr0 = c->errors;
        {
            /* the loads of the test are written, not the compare; then the error; the next line is lost (U37, Y78) */
            int pr = R_A, tlab = 0;
            char tgx[16];
            for (;;)
            {
                int conn = next_connector(c);
                if (conn == W_OR)
                {
                    /* an OR in front: that test is written in full, jumping to a label of its own (U09) */
                    if (!tlab)
                    {
                        tlab = newgen(c);
                    }
                    gen_target(c, tlab, tgx);
                    if (cond_one_c(c, &pr, 1, tgx) < 0)
                    {
                        break;
                    }
                    adv(c);
                    continue;
                }
                c->no_compare = 1; /* the last test: its loads only (U37, Y78) */
                cond_one_c(c, &pr, 0, "!");
                c->no_compare = 0;
                break;
            }
        }
        c->nnest =
            0; /* the real WHILE pops the nesting list while it looks for a DO or FOR and finds none: the list is empty afterwards, so the next OD and FI say ILL. ELSE/FI/OD (measured: U23 MRP66; read in STMT_WHILE 0x5FE3/0x6000) */
        if (c->errors != werr0)
        {
            /* a load of the test failed (WHILE X+DTLEN<<"ENDDD" with DTLEN not declared: ILL. OPERATION -DTLEN-): that is the
             * only message, and the next line is read (its OD is ILL. ELSE/FI/OD; measured: unit U38 lines 672, 702) */
            if (!tok_is_stmt_end(cur(c)))
            {
                skip_stmt(c);
            }
            return;
        }
        error_at(c, E_WHILE, en[0] ? en : NULL, t);
        skip_stmt(c);
        if (!has_and && c->ts.t[c->pos].type == TK_EOL)
        {
            adv(c);
            skip_stmt(c);
        } /* with an AND the next line stays (Y172) */
        return;
    }
    for (;;)
    {
        int conn = next_connector(c);
        labname(tg, c->nest[k].el);
        if (conn == W_OR)
        {
            /* WHILE a OR b : a true first test jumps to the body, which is the label after the tests (Y79) */
            int fresh = !tl, g0 = c->ngen, l0 = c->nlab;
            if (!tl)
            {
                tl = newgen(c);
            }
            gen_target(c, tl, tg2);
            if (cond_one_c(c, &prim, 1, tg2) < 0)
            {
                if (fresh)
                {
                    c->ngen = g0;
                    c->nlab = l0;
                }
                return;
            } /* a failed test keeps no label (U04) */
            adv(c);
            continue;
        }
        if (cond_one_c(c, &prim, 0, tg) < 0)
        {
            return;
        }
        if (conn == W_AND)
        {
            adv(c);
            continue;
        }
        if (tl)
        {
            print_gen_label(c, tl);
        }
        return;
    }
}

static void do_while(C *c)
{
    c->cond_word = "WHILE";
    do_while_body(c);
    c->cond_word = NULL;
}

static void do_od(C *c)
{
    Nest *n = nest_top(c);
    Tok *t = cur(c);
    char tg[16];
    adv(c);
    if (!n || (n->type != N_DO && n->type != N_FOR))
    {
        if (n)
        {
            error_at(c, E_OD_NESTING, NULL, t);
            c->nnest--;
        }
        else
        {
            error_at(c, E_ELSE_FI_OD, NULL, t);
        }
        skip_stmt(c);
        return;
    }
    if (n->type == N_FOR && n->deadctrl)
    {
        error_at(c, E_OPERATION, NULL, t); /* the MIN of a dead name (U38, see do_for) */
        c->nnest--;
        skip_stmt(c);
        return;
    }
    if (n->type == N_FOR && n->ctrlreg == R_X && n->step == 0)
    {
        /* FOR X:=-20 DO ... OD: the end of the loop is JNC to the start (measured: Y121, Y125) */
        labname(tg, n->sl);
        emit_jmp(c, "JNC", tg);
        print_gen_label(c, n->el);
        c->nnest--;
        return;
    }
    if (n->type == N_FOR && n->ctrlreg == R_NONE)
    {
        emit_var(c, "MIN", n->ctrlsym, 0, 0);
    }
    else if (n->type == N_FOR)
    {
        if (n->ctrlsym >= 0)
        {
            emit_var(c, "LDA", n->ctrlsym, 0, 0);
            emit_num_arg(c, "AAA", n->step);
            emit_var(c, "STA", n->ctrlsym, 0, 0);
        }
        else
        {
            char mn[8], f10[8];
            if ((n->ctrlreg == R_D || n->ctrlreg == R_L || n->ctrlreg == R_P) && n->step == 1)
            {
                /* the loop register D, L or P is stepped with RADD  Dr  AD1 (measured: U31) */
                rfield(f10, 'D', n->ctrlreg);
                emit_zero_cmd(c, "RADD", NULL, f10, "AD1");
            }
            else
            {
                snprintf(mn, sizeof mn, "AA%s",
                         regletter(n->ctrlreg) ? regletter(n->ctrlreg) : "A");
                emit_num_arg(c, mn, n->step);
            }
        }
    }
    labname(tg, n->sl);
    emit_jmp(c, "JMP", tg);
    print_gen_label(c, n->el);
    c->nnest--;
}

static void do_for(C *c)
{
    Tok *t0 = cur(c);
    int R = R_NONE, sym = -1;
    long step = 1;
    Nest *n;
    Opnd lim;
    char tg[16], f6[8];
    int rc;
    adv(c);
    if (cur(c)->type == TK_EOL || cur(c)->type == TK_SEMI || cur(c)->type == TK_EOF)
    {
        /* FOR with nothing after it: ERROR IN FOR, no name, and the end that was read is lost with the next statement (K5) */
        report(c, E_FOR, NULL, t0, t0->line + 1, 1);
        c->swallow_next = 1;
        skip_stmt(c);
        return;
    }
    if (cur(c)->type == TK_ID && !reg_of(cur(c)->text) &&
        word_of(peek_at(c, 1)->type == TK_ID ? peek_at(c, 1)->text : "") == W_DO)
    {
        int vi = find_sym(c, cur(c)->text);
        int dead = 0;
        if (vi < 0)
        {
            /* FOR COUNT DO with COUNT declared in the declaration mode 0 (after PSID of a failed DISP): the loop is opened and
             * its start label written as usual, and its OD is ILL. OPERATION and writes nothing (measured: unit U38 DOABM,
             * lines 480 and 490) */
            char dk[8];
            symkey(cur(c)->text, dk);
            for (int k = 0; k < c->nsym; k++)
            {
                if (c->sym[k].dead && c->sym[k].kind == SK_VAR && !strcmp(c->sym[k].name, dk))
                {
                    vi = k;
                    dead = 1;
                }
            }
        }
        if (vi >= 0 && c->sym[vi].kind == SK_VAR)
        {
            Nest *nn = nest_push(c, N_FOR);
            if (!nn)
            {
                return;
            }
            nn->sl = newgen(c);
            nn->el = newgen(c);
            nn->ctrlsym = vi;
            nn->ctrlreg = R_NONE;
            nn->step = 0; /* 0: the end of the loop is MIN V, no compare */
            nn->deadctrl = dead;
            adv(c);
            adv(c);
            print_gen_label(c, nn->sl);
            return;
        }
    }
    {
        int e0 = c->errors;
        do_expr_stmt(c, &R, &sym);
        if (c->errors != e0)
        {
            /* the start value gave an error (FOR X:=D0 with D0 not declared: ILL. OPERATION -D0-): the rest of the statement
             * is skipped and the FOR is not opened, so its OD is ILL. ELSE/FI/OD (measured: FR01 FR02 FR05 FR06 FR07) */
            if (!tok_is_stmt_end(cur(c)))
            {
                skip_stmt(c);
            }
            return;
        }
    }
    if (R == R_NONE)
    {
        return;
    }
    if (is_word(c, W_STEP))
    {
        Opnd st;
        adv(c);
        rc = parse_operand(c, &st);
        if (rc < 0 || (st.kind != O_CONST && st.kind != O_ZERO))
        {
            error_at(c, E_STATEMENT, NULL, t0);
            skip_stmt(c);
            return;
        }
        step = st.val;
    }
    if (is_word(c, W_DO) && step == 1)
    {
        /* FOR X:=-20 DO: only X may count up to zero (JNC); another register is ERROR IN FOR -DO- (Y121..Y125) */
        if (R == R_X)
        {
            n = nest_push(c, N_FOR);
            if (!n)
            {
                return;
            }
            n->sl = newgen(c);
            n->el = newgen(c);
            n->ctrlreg = R_X;
            n->ctrlsym = -1;
            n->step = 0;
            adv(c);
            print_gen_label(c, n->sl);
            return;
        }
        error_at(c, E_FOR, "DO", t0);
        skip_stmt(c);
        return;
    }
    if (!is_word(c, W_TO))
    {
        error_at(c, E_STATEMENT, NULL, t0);
        skip_stmt(c);
        return;
    }
    adv(c);
    n = nest_push(c, N_FOR);
    if (!n)
    {
        return;
    }
    n->sl = newgen(c);
    n->el = newgen(c);
    n->ctrlreg = R;
    n->ctrlsym = sym;
    n->step = step;
    print_gen_label(c, n->sl);
    rc = parse_operand(c, &lim);
    if (rc == -2)
    {
        /* FOR X:=A TO NOTDEF: the test is written without a load, then ILL. ELEM (U42) */
        rfield(f6, 'S', R);
        emit_zero_cmd(c, "SKP", f6, "DT", "GRE");
        labname(tg, n->el);
        emit_jmp(c, "JMP", tg);
        error_at(c, E_ELEM, lim.name, t0);
        skip_stmt(c);
        c->nnest--; /* the loop is not open: its OD is ILL. ELSE/FI/OD (U42) */
        return;
    }
    if (rc == -3 && c->force_ctx && !strcmp(c->force_ctx, "DATA EXPR"))
    {
        /* FOR X:=0 TO "ESMAX-1*3": ERROR IN DATA EXPR naming the name with no value; no test is written and the loop is not
         * open, so its OD is ILL. ELSE/FI/OD (measured: F1 F2 F5 F6, U31) */
        err_expr(c, lim.name, t0);
        c->nnest--;
        c->nlab--; /* the end label is not given out yet: the next label is the one after the start label */
        if (c->ngen)
        {
            c->ngen--;
        }
        return;
    }
    if (rc < 0)
    {
        err_op(c, REGNAME[R], t0);
        return;
    }
    if (lim.kind == O_ZERO && step < 0 && (R == R_X || R == R_A))
    {
        /* counting down to zero: leave when the register is negative (measured: P14 JXN) */
        labname(tg, n->el);
        emit_jmp(c, R == R_X ? "JXN" : "JAN", tg);
        if (is_word(c, W_DO))
        {
            adv(c);
        }
        return;
    }
    if (lim.kind == O_ZERO)
    {
        /* TO 0 : the register is compared with the zero register, nothing is loaded: SKP SD GRE (measured: Y274, U13) */
        rfield(f6, 'S', R);
        emit_zero_cmd(c, "SKP", f6, NULL, "GRE");
        labname(tg, n->el);
        emit_jmp(c, "JMP", tg);
        if (is_word(c, W_DO))
        {
            adv(c);
        }
        return;
    }
    if (lim.kind == O_REG && lim.reg != R_T && reg_is16(lim.reg) && reg_is16(R))
    {
        /* TO L : the register is compared as it is (measured: U13 SKP SX DL GRE); TO A:=13 loads A first, inside the
         * loop (measured: Y280, U34) */
        char f10[8];
        if (is_op(c, ":="))
        {
            Opnd v;
            Tok *vt;
            adv(c);
            vt = cur(c);
            if (parse_operand(c, &v) < 0 || do_load(c, lim.reg, &v) < 0)
            {
                err_op(c, REGNAME[lim.reg], vt);
                return;
            }
        }
        rfield(f6, 'S', R);
        rfield(f10, 'D', lim.reg);
        emit_zero_cmd(c, "SKP", f6, f10, "GRE");
        labname(tg, n->el);
        emit_jmp(c, "JMP", tg);
        if (is_word(c, W_DO))
        {
            adv(c);
        }
        return;
    }
    if (lim.kind == O_REG)
    {
        if (lim.reg != R_T)
        {
            rfield(f6, 'S', lim.reg);
            emit_zero_cmd(c, "COPY", f6, "DT", NULL);
        }
    }
    else if (do_load(c, R_T, &lim) < 0)
    {
        err_op(c, lim.sym >= 0 ? lim.name : "T", t0);
        return;
    }
    else if (is_op(c, "+") || is_op(c, "-"))
    {
        /* TO W-1 : the limit is worked out in T (measured: T04, T05) */
        int pr = R_T;
        (void)pr;
        for (;;)
        {
            Opnd o2;
            int ch = cur(c)->text[0];
            Tok *at;
            char mn[8];
            if (!(is_op(c, "+") || is_op(c, "-")))
            {
                break;
            }
            adv(c);
            at = cur(c);
            if (parse_operand(c, &o2) < 0 || (o2.kind != O_CONST && o2.kind != O_ZERO))
            {
                err_op(c, o2.name[0] ? o2.name : "T", at);
                return;
            }
            snprintf(mn, sizeof mn, "AAT");
            emit_num_arg(c, mn, ch == '-' ? -o2.val : o2.val);
        }
    }
    rfield(f6, 'S', R);
    emit_zero_cmd(c, "SKP", f6, "DT", "GRE");
    labname(tg, n->el);
    emit_jmp(c, "JMP", tg);
    if (is_word(c, W_DO))
    {
        adv(c);
    }
}

/* ---------------------------------------------------------------- GO, CALL, EXIT, GOSW */
static void do_go_call(C *c, int is_call)
{
    Tok *t0 = cur(c);
    int far = 0;
    Img im;
    adv(c);
    if (is_word(c, W_FAR))
    {
        far = 1;
        adv(c);
    }
    if (cur(c)->type == TK_SEMI || cur(c)->type == TK_EOL || cur(c)->type == TK_EOF)
    {
        /* GO; or GO at the end of the line: the element read is the separator, ERROR IN JUMP, and the statement
         * after the separator is lost with it (measured: Y198, Y210, Y211, Y212, Y215) */
        error_at(c, E_JUMP, NULL, t0);
        eat_next_stmt(c);
        return;
    }
    if (cur(c)->type != TK_ID)
    {
        error_at(c, E_JUMP, NULL, t0);
        skip_stmt(c);
        return;
    } /* GO 5 (measured: Y219) */
    if (word_of(cur(c)->text))
    {
        error_at(c, E_JUMP, NULL, t0);
        skip_stmt(c);
        return;
    } /* GO FAR OD (measured: Y36) */
    int ptr_target = 0;
    {
        int ps = cur(c)->type == TK_ID ? find_sym(c, cur(c)->text) : -1;
        ptr_target = ps >= 0 && c->sym[ps].kind == SK_VAR && c->sym[ps].isptr && c->sym[ps].attr != AT_GLOBAL;
    }
    /* GO through a local POINTER is not refused there: GO HOME is JMP I HOME (measured: unit U38 line 705, HOME declared
     * between a DISP that failed with ILL. ELEM and its PSID) */
    if (!is_call && c->decl_dead && !ptr_target)
    {
        /* in the declaration mode 0 (after the PSID of a DISP that failed) a GO is ILL. OPERATION and writes nothing, to a
         * label before or after it; the rest of the statement is lost, a FI in it too (measured: Y654 Y655 Y656 Y658; U38) */
        error_at(c, E_OPERATION, NULL, t0);
        skip_stmt(c);
        return;
    }
    {
        Tok *nt = cur(c);
        int si = find_sym(c, nt->text);
        char nm[8];
        symkey(nt->text, nm);
        adv(c);
        if (si >= 0 && c->sym[si].dead_label && !is_call)
        {
            /* GO to a label that a SUBR before this one defined in the declaration mode 0: ILL. OPERATION, nothing written
             * (measured: unit U38, GO ERR in RDDMH and WRDMH after ERR: in WRDMT) */
            error_at(c, E_OPERATION, NULL, t0);
            skip_stmt(c);
            return;
        }
        if (far && si >= 0 && c->sym[si].kind == SK_VAR && c->sym[si].isptr)
        {
            /* GO FAR / CALL FAR through a POINTER, local, DISP or DOUBLE: ILL. OPERATION, nothing written; the statement after a
             * ; is kept (measured: JI06..JI09, JI12, JI13, JI15). Without FAR it is JMP I NAME (JI01, 006-S3FS round 20). */
            error_at(c, E_OPERATION, NULL, t0);
            skip_stmt(c);
            return;
        }
        if (si >= 0 && c->sym[si].kind == SK_VAR && c->sym[si].isarr)
        {
            error_at(c, E_JUMP, NULL, t0); /* measured: R14 "IN JUMP" */
            skip_stmt(c);
            return;
        }
        if (si >= 0 && c->sym[si].kind == SK_VAR &&
            (!c->sym[si].isptr || c->sym[si].attr == AT_GLOBAL))
        {
            /* GO / CALL of a plain variable: not a place to jump to (measured: U02 CALL 9FLER); of a global pointer neither
             * (GP06 GO RP) */
            error_at(c, E_OPERATION, NULL, t0);
            skip_stmt(c);
            return;
        }
        if (si < 0 && is_call && !reg_of(nm))
        {
            /* CALL of a name not seen: an entry; a label of that name later is not killed (measured: T07) */
            si = add_sym(c, nm, SK_ENTRY);
        }
        if (si >= 0 && is_call && c->sym[si].kind == SK_LABEL && c->sym[si].local && !c->sym[si].defined &&
            !c->sym[si].quote_only && !c->sym[si].carried)
        {
            /* CALL of a name a GO before it entered as a local label, not defined yet: the name becomes an entry, it is taken
             * out of )KILL and lives on past RBUS, so a later SUBR AA,BB defines it. The GO already written stays a direct
             * JMP BB. (Measured: FE01 GO BB, CALL BB gives JMP ,BB, JPL I (,BB and no )KILL; FE05 the same for QX; GO only
             * keeps )KILL, FE02 FE04 FE08.) */
            int w = 0;
            for (int i = 0; i < c->nkill; i++)
            {
                if (c->userkill[i] != si)
                {
                    c->userkill[w++] = c->userkill[i];
                }
            }
            c->nkill = w;
            c->sym[si].kind = SK_ENTRY;
            c->sym[si].local = 0;
        }
        if (si < 0 && !is_call && !reg_of(nm) && !c->in_subr)
        {
            /* GO outside a SUBR (after a refused statement) to a name not seen: a global name, JMP I (L1 (measured: GL12) */
            si = add_sym(c, nm, SK_ENTRY);
        }
        if (si < 0 && !is_call && !reg_of(nm))
        {
            si = add_sym(c, nm, SK_LABEL);
            c->sym[si].local = 1;
            if (c->nkill < MAXKILL)
            {
                c->userkill[c->nkill++] = si;
            }
        }
        /* a jump to a name seen only in a quote so far: the jump is written, so the name is listed in )KILL like any jump
         * target, as IF ... GO does (measured: Y651, MIN "LBL" then GO LBL lists LBL; U38 HOME) */
        /* a name carried from an earlier SUBR (quoted, or the value of a declaration there, and never defined) is listed in the
         * )KILL of each SUBR that jumps to it by GO or GO FAR; CALL does not list it (measured: KL01, KL04..KL07, KL09, KL12,
         * KL14) */
        if (!is_call && si >= 0 && c->sym[si].kind == SK_LABEL)
        {
            c->sym[si].quote_only = 0;
        }
        img_clear(&im);
        img_put(&im, COL_MN, is_call ? "JPL" : "JMP");
        if (si >= 0 && c->sym[si].kind == SK_VAR && c->sym[si].isptr)
        {
            img_put(&im, COL_I, " I");
            if (c->sym[si].attr == AT_DISP)
            {
                img_put(&im, COL_B, ",B"); /* JMP I,B LREG (measured: U36) */
            }
            img_put(&im, COL_ARG, nm);
        }
        else if ((is_call && si >= 0 && c->sym[si].kind == SK_LABEL && c->sym[si].defined && !far))
        {
            img_put(&im, COL_ARG, nm); /* a label seen already: JPL LABEL (measured: T06) */
        }
        else if (is_call || far || (si >= 0 && c->sym[si].kind == SK_ENTRY))
        {
            /* GO to a SUBR entry is a far jump too (measured: U06 JMP I (CVCAL) */
            img_put(&im, COL_I, " I");
            img_put(&im, COL_PAREN, "(");
            img_put(&im, COL_ARG, nm);
        }
        else
        {
            img_put(&im, COL_ARG, nm);
        }
        img_out(c, &im);
    }
    /* parameter list: CALL name (p1, p2) */
    if (is_call && is_op(c, "("))
    {
        adv(c);
        int first_arg =
            1; /* only the first argument line stands after 14 blanks (measured: CA, CB probes) */
        for (;;)
        {
            Opnd p;
            Tok *pt = cur(c);
            int rc;
            int asi = pt->type == TK_ID && !word_of(pt->text) && !reg_of(pt->text) ? find_sym(c, pt->text) : -1;
            if (asi >= 0 && c->sym[asi].kind == SK_VAR && c->sym[asi].isarr &&
                (is_op_at(c, 1, ",") || is_op_at(c, 1, ")")))
            {
                /* a whole array as an argument: its name, as for a variable (measured: probes KB16, KB17 INTEGER ARRAY,
                 * KB18 DOUBLE ARRAY; unit U20 CALL 9FLER(TRPELIST,4)) */
                memset(&p, 0, sizeof p);
                p.kind = O_VAR;
                p.sym = asi;
                p.ix_sym = -1;
                adv(c);
                rc = 0;
            }
            else
            {
                rc = parse_operand(c, &p);
            }
            if (rc < 0)
            {
                error_at(c, E_STATEMENT, NULL, pt);
                skip_stmt(c);
                return;
            }
            if (p.kind == O_VAR || p.kind == O_CONST || p.kind == O_ZERO || p.kind == O_ADDR)
            {
                char ab[130], body[110];
                if (p.kind == O_VAR)
                {
                    snprintf(body, sizeof body, "%s", c->sym[p.sym].name);
                }
                else if (p.kind == O_ADDR)
                {
                    snprintf(body, sizeof body, "(%s", p.text);
                }
                else
                {
                    octal(body, p.kind == O_ZERO ? 0 : p.val);
                }
                snprintf(ab, sizeof ab, "%s%s", first_arg ? "              " : "", body);
                out_line(c, ab);
                first_arg = 0;
            }
            else
            {
                error_at(c, E_STATEMENT, NULL, pt);
                skip_stmt(c);
                return;
            }
            if (is_op(c, ","))
            {
                adv(c);
                continue;
            }
            break;
        }
        if (is_op(c, ")"))
        {
            adv(c);
        }
    }
}

static void do_gosw(C *c, int reg)
{
    Tok *t0 = cur(c);
    char sr[8];
    adv(c);
    snprintf(sr, sizeof sr, "S%s", REGNAME[reg ? reg : R_A]);
    emit_zero_cmd(c, "RADD", sr, "DP", NULL); /* T:=V GOSW ... is RADD ST DP (measured: T08) */
    if (cur(c)->type == TK_EOL)
    {
        /* the list starts on the next line: ERROR IN JUMP -GOSW-, no jumps. The first list line goes with the
         * GOSW (its names are not entered), the lines after it are statements of their own, so a
         * list over several lines gives more errors (measured: Y15, Y19, Y20, Y26..Y29) */
        error_at(c, E_JUMP, "GOSW", t0);
        adv(c);
        for (;;)
        {
            Tok *nt = cur(c);
            if (nt->type == TK_SEMI)
            {
                adv(c);
                break;
            }
            if (nt->type == TK_EOF)
            {
                break;
            }
            if (nt->type == TK_EOL)
            {
                adv(c);
                break;
            }
            adv(c);
        }
        return;
    }
    for (;;)
    {
        int far = 0;
        char nm[8];
        Img im;
        if (is_word(c, W_FAR))
        {
            far = 1;
            adv(c);
        }
        if (cur(c)->type != TK_ID)
        {
            error_at(c, E_STATEMENT, NULL, t0);
            skip_stmt(c);
            return;
        }
        if (word_of(cur(c)->text))
        {
            error_at(c, E_JUMP, "GOSW", t0);
            skip_stmt(c);
            return;
        } /* a word in the list (measured: Y38) */
        {
            int vi = find_sym(c, cur(c)->text);
            if (vi >= 0 && c->sym[vi].kind == SK_VAR)
            {
                /* a variable in the list: ILL. OPERATION -GOSW-, the jumps in front of it stay (Y147, Y148, U43).
                 * The names after it are still entered, in the order of the list, so they keep their place in )KILL
                 * (U20: RAMED before WAMED, MONCO before MPHSW, with the error at the first name of the list) */
                error_at(c, E_OPERATION, "GOSW", t0);
                while (!tok_is_stmt_end(cur(c)))
                {
                    Tok *lt = cur(c);
                    if (lt->type == TK_ID && !word_of(lt->text) && find_sym(c, lt->text) < 0)
                    {
                        char ln[8];
                        symkey(lt->text, ln);
                        if (!reg_of(ln))
                        {
                            int gi = add_sym(c, ln, SK_LABEL);
                            c->sym[gi].local = 1;
                            if (c->nkill < MAXKILL)
                            {
                                c->userkill[c->nkill++] = gi;
                            }
                        }
                    }
                    adv(c);
                }
                return;
            }
        }
        symkey(cur(c)->text, nm);
        if (find_sym(c, cur(c)->text) < 0 && !reg_of(nm))
        {
            /* a label named in GOSW is entered when it is named (measured: U07, the order of )KILL) */
            new_jump_target(c, nm, 1);
        }
        {
            int ei = find_sym(c, cur(c)->text);
            if (ei >= 0 && c->sym[ei].kind == SK_ENTRY)
            {
                far = 1; /* an entry is reached as JMP I (X (measured: U27, U40) */
            }
        }
        adv(c);
        img_clear(&im);
        img_put(&im, COL_MN, "JMP");
        if (far)
        {
            img_put(&im, COL_I, " I");
            img_put(&im, COL_PAREN, "(");
        }
        img_put(&im, COL_ARG, nm);
        img_out(c, &im);
        if (is_op(c, ","))
        {
            adv(c);
            continue;
        }
        break;
    }
}

/* ---------------------------------------------------------------- declarations */
/* A name that is not known yet, met in a DATA( ) list or in the ( ) list of an INTEGER ARRAY NAME:=( ), is entered at its
 * first mention, as a label, and so takes its place in )KILL there (measured: unit U35, where MICP5 in a DATA list and
 * CXKXM in an array list come before FUSPE in the real )KILL line and not at the places where they are defined). */
static void enter_forward_names(C *c, int from, int to)
{
    /* outside a SUBR there is no )KILL line for the name to take a place in (measured: unit J08, INTEGER PX9CL:=(X9CL1) before the
     * declaration of X9CL1: the next RBUS does not kill them) */
    if (!c->in_subr)
    {
        return;
    }
    for (int i = from; i < to && i < c->ts.n; i++)
    {
        Tok *t = &c->ts.t[i];
        char nm[8];
        int gi;
        if (t->type != TK_ID)
        {
            continue;
        }
        if (find_sym(c, t->text) >= 0 || reg_of(t->text) || word_of(t->text))
        {
            continue;
        }
        symkey(t->text, nm);
        gi = add_sym(c, nm, SK_LABEL);
        c->sym[gi].local = 1;
        c->sym[gi].quote_only =
            1; /* not listed in )KILL while it is never defined here (a name taken from outside) */
        if (c->nkill < MAXKILL)
        {
            c->userkill[c->nkill++] = gi;
        }
    }
}

static void define_var(C *c, const char *name, int words, int isarr, int isptr, int *si_out)
{
    int si;
    Sym *s;
    int again = c->reuse_sym > 0;
    int slot = 0;
    if (again)
    {
        si = c->reuse_sym - 1;
        c->reuse_sym = 0;
    }
    else
    {
        int fi = find_sym(c, name);
        if (fi >= 0 && c->sym[fi].kind == SK_LABEL && c->sym[fi].quote_only && !c->sym[fi].defined)
        {
            /* the name was met in a DATA list before: it keeps the place it got in )KILL then (measured: U35 SPDES, LPDES) */
            si = fi;
            c->sym[si].kind = SK_VAR;
            c->sym[si].quote_only = 0;
            slot = 1;
            if (!c->in_subr)
            {
                /* declared outside every SUBR after a SUBR quoted it: a global name, killed at no later RBUS (measured:
                 * KZ01..KZ06; round 23 FP04, FP05; 006-S3FS GNAMT, GDNMT) */
                c->sym[si].local = 0;
                c->sym[si].carried = 0;
                for (int k = 0; k < c->nkill; k++)
                {
                    if (c->userkill[k] == si)
                    {
                        memmove(&c->userkill[k], &c->userkill[k + 1],
                                (size_t)(c->nkill - k - 1) * sizeof c->userkill[0]);
                        c->nkill--;
                        break;
                    }
                }
            }
        }
        else if (fi >= 0 && c->sym[fi].kind == SK_LABEL && c->sym[fi].local && !c->sym[fi].defined && c->in_subr)
        {
            /* a jump target named before (GO L2) and declared here as a variable is the same name: it keeps the place
             * the jump gave it in )KILL and is listed once, with no empty line (measured: KV01..KV06; round 23 FP01..FP05) */
            si = fi;
            c->sym[si].kind = SK_VAR;
            slot = 0;
            for (int k = 0; k < c->nkill; k++)
            {
                if (c->userkill[k] == si)
                {
                    slot = 1; /* already listed: not listed again */
                    break;
                }
            }
        }
        else
        {
            si = add_sym(c, name, SK_VAR);
        }
    }
    s = &c->sym[si];
    s->words = words;
    s->isarr = isarr;
    s->isptr = isptr;
    if (c->indisp)
    {
        s->attr = AT_DISP;
        s->local = c->in_subr ? 1 : 0;
    } /* inside a SUBR it dies at RBUS (U09, U18) */
    else if (c->in_subr)
    {
        s->attr = AT_LOCAL;
        s->local = 1;
    }
    else if (c->curbase >= 0)
    {
        s->attr = AT_BASE;
        s->base = c->curbase;
    }
    else
    {
        s->attr = AT_GLOBAL;
    }
    s->dead = c->decl_dead;
    if (s->local && !again && !slot && c->nkill < MAXKILL)
    {
        c->userkill[c->nkill++] = si;
    }
    *si_out = si;
}

static void do_decl(C *c, int words)
{
    int isarr = 0, isptr = 0;
    c->reuse_sym = 0;
    Tok *t0 = cur(c);
    adv(c);
    if (is_word(c, W_ARRAY))
    {
        isarr = 1;
        adv(c);
    }
    if (is_word(c, W_POINT))
    {
        isptr = 1;
        adv(c);
    }
    if (is_word(c, W_ARRAY))
    {
        isarr = 1;
        adv(c);
    }
    for (;;)
    {
        Tok *nt = cur(c);
        char nm[8], ln[160];
        int si, i;
        if (nt->type != TK_ID || reg_of(nt->text) || word_of(nt->text))
        {
            error_at(c, E_DOUBLE_DEF, NULL, nt);
            skip_stmt(c);
            return;
        }
        symkey(nt->text, nm);
        {
            int ex = find_sym(c, nm);
            if (ex >= 0 && c->sym[ex].kind == SK_VAR && c->sym[ex].pending)
            {
                /* NAME=? gave the name before; this declaration allocates it (manual 3.1.1) */
                c->sym[ex].pending = 0;
                c->reuse_sym = ex + 1;
            }
            else if (ex >= 0 && c->sym[ex].kind != SK_ENTRY && c->sym[ex].kind != SK_LABEL)
            {
                /* a name declared again: ERROR IN DECL -NAME-; for an ARRAY it is DOUBLE DEF (measured: U34 BLOC1, BRTPR) */
                if (isarr)
                {
                    error_at(c, E_DOUBLE_DEF, NULL, nt);
                }
                else
                {
                    error_at(c, E_DECL, nm, nt);
                }
                skip_stmt(c);
                return;
            }
        }
        adv(c);
        if (is_op(c, "=") && !is_op_at(c, 1, "?"))
        {
            /* alias: NAME=OTHER, in a DISP too (measured: U11) */
            Tok *at;
            int oi;
            adv(c);
            at = cur(c);
            if (at->type != TK_ID)
            {
                error_at(c, E_DOUBLE_DEF, NULL, at);
                skip_stmt(c);
                return;
            }
            oi = find_sym(c, at->text);
            if (oi < 0 || c->sym[oi].kind != SK_VAR)
            {
                /* the other name is a SYMBOL or not known: not an address (measured: Q04, U11, U12, U31) */
                char en[8];
                canon5(at->text, en);
                define_var(c, nm, words, isarr, isptr, &si);
                error_at(c, E_DECL, en, at);
                skip_stmt(c);
                return;
            }
            if (oi >= 0 && c->indisp && c->sym[oi].attr != AT_DISP)
            {
                char en[8];
                canon5(at->text, en);
                define_var(c, nm, words, isarr, isptr, &si);
                error_at(c, E_DECL, en, at);
                skip_stmt(c);
                return;
            }
            if (oi >= 0)
            {
                define_var(c, nm, words, isarr, isptr, &si);
            }
            else
            {
                define_var(c, nm, words, isarr, isptr, &si);
            }
            {
                char an[8];
                if (oi >= 0)
                {
                    str_set(an, sizeof an, c->sym[oi].name);
                }
                else
                {
                    symkey(at->text, an);
                }
                snprintf(ln, sizeof ln, "%s=%s", nm, an);
            }
            out_line(c, ln);
            adv(c);
        }
        else if (c->indisp)
        {
            long span =
                isptr
                    ? 1
                    : words; /* DOUBLE POINTER in a DISP takes one word (measured: U20 MEMOP=11, BLOCP=12) */
            define_var(c, nm, words, isarr, isptr, &si);
            if (is_op(c, "("))
            {
                long v;
                char tx[96];
                int isc, pi;
                adv(c);
                pi = c->pos;
                if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0 || !isc)
                {
                    error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                    skip_stmt(c);
                    return;
                }
                c->pos = pi;
                if (is_op(c, ")"))
                {
                    adv(c);
                }
                span = v; /* INTEGER XTERM(3) in a DISP takes 3 (measured: U18) */
            }
            c->sym[si].val = c->dispval;
            octal(ln + 0, 0);
            snprintf(ln, sizeof ln, "%s=%lo", nm, (unsigned long)(c->dispval & 0xFFFF));
            out_line(c, ln);
            c->dispval += span;
        }
        else if (is_op(c, "=") && is_op_at(c, 1, "?"))
        {
            /* delayed allocation: the name now, the room at a later declaration (manual 3.1.1); no text */
            adv(c);
            adv(c);
            define_var(c, nm, words, isarr, isptr, &si);
            c->sym[si].pending = 1;
        }
        else if (is_op(c, "="))
        {
            /* alias: NAME=OTHER */
            Tok *at;
            int oi;
            adv(c);
            at = cur(c);
            oi = at->type == TK_ID ? find_sym(c, at->text) : -1;
            if (oi < 0)
            {
                error_at(c, E_DOUBLE_DEF, NULL, at);
                skip_stmt(c);
                return;
            }
            define_var(c, nm, words, isarr, isptr, &si);
            snprintf(ln, sizeof ln, "%s=%s", nm, c->sym[oi].name);
            out_line(c, ln);
            adv(c);
        }
        else if (is_op(c, ":="))
        {
            adv(c);
            define_var(c, nm, words, isarr, isptr, &si);
            snprintf(ln, sizeof ln, "%s=*", nm);
            out_line(c, ln);
            if (is_op(c, "("))
            {
                adv(c);
                for (;;)
                {
                    long v;
                    char tx[96];
                    int isc, pi = c->pos;
                    if (cur(c)->type == TK_QUOTE)
                    {
                        /* "5" in a list: a literal, written (5 (measured: U21) */
                        Opnd qo;
                        if (parse_quoted(c, cur(c), &qo) < 0)
                        {
                            error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL,
                                     cur(c));
                            skip_stmt(c);
                            return;
                        }
                        if (qo.kind == O_CONST)
                        {
                            char nb[24];
                            octal(nb, qo.val);
                            snprintf(ln, sizeof ln, "(%s", nb);
                        }
                        else
                        {
                            snprintf(ln, sizeof ln, "(%s", qo.text);
                        }
                        adv(c);
                        out_line(c, ln);
                        if (is_op(c, ","))
                        {
                            adv(c);
                            continue;
                        }
                        break;
                    }
                    if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0)
                    {
                        error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                        skip_stmt(c);
                        return;
                    }
                    enter_forward_names(c, c->pos, pi);
                    c->pos = pi;
                    if (isc)
                    {
                        octal(ln, v);
                    }
                    else
                    {
                        snprintf(ln, sizeof ln, "%s", tx);
                    }
                    out_line(c, ln);
                    if (is_op(c, ","))
                    {
                        adv(c);
                        continue;
                    }
                    break;
                }
                if (is_op(c, ")"))
                {
                    adv(c);
                }
            }
            else if (cur(c)->type == TK_STR)
            {
                out_line(c, cur(c)->text);
                adv(c);
            }
            else
            {
                long v;
                char tx[96];
                int isc, pi = c->pos;
                if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0)
                {
                    error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                    skip_stmt(c);
                    return;
                }
                enter_forward_names(c, c->pos, pi);
                c->pos = pi;
                if (isc)
                {
                    octal(ln, v);
                }
                else
                {
                    snprintf(ln, sizeof ln, "%s", tx);
                }
                out_line(c, ln);
            }
        }
        else if (is_op(c, "("))
        {
            /* ARRAY NAME(size), and a scalar NAME(0) (measured: U30, U32, U43) */
            long v;
            char tx[96];
            int isc, pi;
            Tok *szt;
            adv(c);
            szt = cur(c);
            pi = c->pos;
            if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0)
            {
                /* the name is entered and its label written before the size is judged: ARR=* and no size line (measured: A1 A3 A4 A6 A7) */
                define_var(c, nm, words, isarr, isptr, &si);
                snprintf(ln, sizeof ln, "%s=*", nm);
                out_line(c, ln);
                error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                skip_stmt(c);
                return;
            }
            c->pos = pi;
            if (is_op(c, ")"))
            {
                adv(c);
            }
            define_var(c, nm, words, isarr, isptr, &si);
            snprintf(ln, sizeof ln, "%s=*", nm);
            out_line(c, ln);
            if (!isc && szt->type == TK_ID)
            {
                /* the size is a name that has no value: the size is 0 and the name is the error (measured: U22) */
                char en[8];
                canon5(szt->text, en);
                out_line(c, "*0/");
                error_at(c, E_DECL, en, szt);
            }
            else
            {
                snprintf(ln, sizeof ln, "*%lo/", (unsigned long)((v * words) & 0xFFFF));
                out_line(c, ln);
            }
        }
        else if (cur(c)->type == TK_ID)
        {
            /* two names with no comma between: the first is entered (it is in )KILL) but not written, and ERROR IN DECL names
             * the second; the rest up to the end of the statement is skipped and the next statement is read (measured: Y629
             * Y630 Y632 Y633 Y627, INTEGER V,W X) */
            char en[8];
            define_var(c, nm, words, isarr, isptr, &si);
            canon5(cur(c)->text, en);
            error_at(c, E_DECL, en, cur(c));
            skip_stmt(c);
            return;
        }
        else if (cur(c)->type == TK_CMD && cur(c)->lost)
        {
            /* under @ICR a command where the list goes on: the name before it is entered but not written, ERROR IN DECL
             * names that name, and the command is lost (measured: Y623 Y628 Y631) */
            Tok *ct = cur(c);
            define_var(c, nm, words, isarr, isptr, &si);
            /* the error is found when the command's text has ended (at its ;): the line after that one is in the message
             * (Y628 7, Y623 6); a command whose text runs to the end of the source ends the compile before the list is
             * judged: no message (M08, Y624) */
            if (ct->val > 0)
            {
                report(c, E_DECL, nm, nt, (int)ct->val + 1, 1);
            }
            adv(c);
            if (cur(c)->type == TK_STR)
            {
                adv(c);
            }
            return;
        }
        else
        {
            define_var(c, nm, words, isarr, isptr, &si);
            snprintf(ln, sizeof ln, "%s=*", nm);
            for (i = 0; i < (isptr ? 1 : words); i++)
            {
                str_cat(ln, sizeof ln,
                        ";0"); /* a pointer is one word, whatever it points to (U39) */
            }
            out_line(c, ln);
        }
        if (is_op(c, ","))
        {
            adv(c);
            continue;
        }
        break;
    }
    if (!tok_is_stmt_end(cur(c)))
    {
        /* after an item the element must be , (the next item) or ; (the end, a CR is a ;); anything else is ERROR IN DECL
         * with the last name looked up (0x645B..0x6464): REAL R:=1.5+2 writes [1.5 and names R (measured: Y693, Y699) */
        char en[8];
        last_name_read(c, en);
        error_at(c, E_DECL, en[0] ? en : NULL, cur(c));
        skip_stmt(c);
    }
    (void)t0;
}

/* does the expression that starts at token index p use a SYMBOL whose own definition failed? (U03) */
static int symbol_uses_bad(C *c, int p, char *out)
{
    for (; p < c->ts.n && c->ts.t[p].type != TK_EOL && c->ts.t[p].type != TK_SEMI &&
           c->ts.t[p].type != TK_EOF;
         p++)
    {
        if (c->ts.t[p].type == TK_ID)
        {
            char nm[8];
            symkey(c->ts.t[p].text, nm);
            for (int b = 0; b < c->nbad_sym; b++)
            {
                if (!strcmp(c->bad_sym[b], nm))
                {
                    str_set(out, NAME_CAP, nm);
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void do_symbol(C *c)
{
    long prev = -1;
    adv(c);
    for (;;)
    {
        Tok *nt = cur(c);
        char nm[8], ln[96];
        long v = prev + 1;
        int si;
        if (nt->type != TK_ID || reg_of(nt->text) || word_of(nt->text))
        {
            error_at(c, E_DOUBLE_DEF, NULL, nt);
            skip_stmt(c);
            return;
        }
        symkey(nt->text, nm);
        {
            int vi = find_sym(c, nt->text);
            if (vi >= 0 && (c->sym[vi].kind == SK_VAR || c->sym[vi].kind == SK_CONST))
            {
                /* SYMBOL with a name that is a variable or a symbol already: ILL. ELEM -NAME-, the rest of the list
                 * is lost (measured: Y265, Y266, Y268; U34 5RTPR, U08 LBA, U35 0FURE) */
                error_at(c, E_ELEM, nm, nt);
                skip_stmt(c);
                return;
            }
            if (vi >= 0 && c->sym[vi].kind == SK_LABEL)
            {
                /* SYMBOL with the name of a label: ERROR IN DECL -NAME- (measured: Y267) */
                error_at(c, E_DECL, nm, nt);
                skip_stmt(c);
                return;
            }
        }
        for (int b = 0; b < c->nbad_sym; b++)
        {
            if (!strcmp(c->bad_sym[b], nm))
            {
                /* a SYMBOL name whose first definition failed is still taken: ERROR IN DECL names it (U03) */
                error_at(c, E_DECL, nm, nt);
                skip_stmt(c);
                return;
            }
        }
        adv(c);
        if (is_op(c, "="))
        {
            long ev;
            char tx[96];
            int isc, pi, pi0;
            adv(c);
            pi = c->pos;
            pi0 = pi;
            int dfail = dexpr(c, &c->ts, &pi, &ev, tx, sizeof tx, &isc) < 0;
            if (dfail || !isc)
            {
                if (c->nbad_sym < 32)
                {
                    str_set(c->bad_sym[c->nbad_sym], sizeof c->bad_sym[0], nm);
                    c->nbad_sym++;
                }
                /* SYMBOL W10=WND10*2+174000 : the name that has no value is the element (measured: U43, U44) */
                char en[8];
                size_t k = 0;
                if (dfail)
                {
                    str_set(en, sizeof en, c->dexpr_name);
                    k = strlen(en);
                }
                else if (symbol_uses_bad(c, pi0, en))
                {
                    k = strlen(en);
                }
                else
                {
                    /* SYMBOL X=A+B+C with no value: ERROR IN DECL names the last name looked up (U03, Y101, Y173) */
                    str_set(en, sizeof en, c->dexpr_name);
                    k = strlen(en);
                }
                en[k] = 0;
                report(c, dfail ? E_DATA_EXPR : E_DECL, en[0] ? en : NULL, cur(c), cur(c)->line + 1,
                       1);
                skip_stmt(c);
                return;
            }
            c->pos = pi;
            v = ev;
        }
        si = add_sym(c, nm, SK_CONST);
        c->sym[si].val = v;
        if (c->in_subr)
        {
            c->sym[si].local = 1;
            if (c->nkill < MAXKILL)
            {
                c->userkill[c->nkill++] = si;
            }
        }
        snprintf(ln, sizeof ln, "%s=%lo", nm, (unsigned long)(v & 0xFFFF));
        out_line(c, ln);
        prev = v;
        if (is_op(c, ","))
        {
            adv(c);
            if (cur(c)->type == TK_EOL)
            {
                /* a list may not go on at the next line: ILL. ELEM and that next line is lost (measured: Q21) */
                error_at(c, E_ELEM, nm, nt);
                adv(c);
                skip_stmt(c);
                return;
            }
            continue;
        }
        break;
    }
    if (cur(c)->type == TK_ID && !tok_is_stmt_end(cur(c)))
    {
        /* SYMBOL A1=1 SYMBOL A2=2 : a name or word where the , or ; should be: ERROR IN DECL -SYMBO- and the rest
         * of the statement is lost (measured: Y234, under @ICR with the ; missing at the end of the line) */
        char wn[8];
        canon5(cur(c)->text, wn);
        error_at(c, E_DECL, wn, cur(c));
        skip_stmt(c);
    }
}

static void do_data(C *c)
{
    adv(c);
    if (!is_op(c, "("))
    {
        error_at(c, E_NO_PAREN, NULL, cur(c));
        skip_stmt(c);
        return;
    }
    adv(c);
    for (;;)
    {
        char ln[160];
        if (cur(c)->type == TK_STR)
        {
            out_line(c, cur(c)->text);
            adv(c);
        }
        else if (cur(c)->type == TK_QUOTE)
        {
            Opnd qo;
            if (parse_quoted(c, cur(c), &qo) < 0)
            {
                error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                skip_stmt(c);
                return;
            }
            if (qo.kind == O_CONST)
            {
                char nb[24];
                octal(nb, qo.val);
                snprintf(ln, sizeof ln, "(%s", nb);
            }
            else
            {
                snprintf(ln, sizeof ln, "(%s", qo.text);
            }
            adv(c);
            out_line(c, ln);
        }
        else
        {
            long v;
            char tx[96];
            int isc, pi = c->pos;
            if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0)
            {
                error_at(c, E_DATA_EXPR, c->dexpr_name[0] ? c->dexpr_name : NULL, cur(c));
                skip_stmt(c);
                return;
            }
            enter_forward_names(c, c->pos, pi);
            c->pos = pi;
            if (isc)
            {
                octal(ln, v);
            }
            else
            {
                snprintf(ln, sizeof ln, "%s", tx);
            }
            out_line(c, ln);
        }
        if (is_op(c, ","))
        {
            adv(c);
            continue;
        }
        break;
    }
    if (is_op(c, ")"))
    {
        adv(c);
    }
}

/* ---------------------------------------------------------------- SUBR, RBUS, labels */
static void do_subr(C *c)
{
    if (c->in_subr || c->ghost)
    {
        Tok *t = cur(c);
        adv(c);
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        return;
    }
    c->subr_line = cur(c)->line - cur(c)->extra; /* the line in the file (diag_range) */
    c->subr_first[0] = 0;
    adv(c);
    c->in_subr = 1;
    c->decl_dead = 0; /* SUBR sets the declaration mode again */
    c->nlab = 0;      /* the generated labels start at ,0001 in every SUBR (measured: U03) */
    /* the last label stays over a new SUBR: SCGLN+13 IN CTRSC (measured: U09) */
    char prev_subr[sizeof c->subr];
    memcpy(prev_subr, c->subr, sizeof prev_subr);
    c->subr[0] = 0;
    for (;;)
    {
        Tok *nt = cur(c);
        int si;
        if (nt->type != TK_ID)
        {
            if (c->subr[0] && (nt->type == TK_EOL || nt->type == TK_SEMI) && c->pos > 0 &&
                c->ts.t[c->pos - 1].type == TK_OP && c->ts.t[c->pos - 1].text[0] == ',')
            {
                /* SUBR XQA,XQB, with the list ended after the ,: ILL. ELEM names the last entry, which is entered all
                 * the same; at a line end the next statement is lost with it (skip_stmt) (measured: SL01 SL14 SL16
                 * SL21) */
                char bn[8];
                canon5(c->ts.t[c->pos - 2].text, bn);
                error_at(c, E_ELEM, bn, nt);
                skip_stmt(c);
                return;
            }
            break;
        }
        if (reg_of(nt->text) || word_of(nt->text))
        {
            if (!c->subr[0])
            {
                memcpy(
                    c->subr, prev_subr,
                    sizeof prev_subr); /* the name of the last SUBR stays in the error line (W6) */
            }
            /* a register or a word of the language cannot be the name of a SUBR: ILL. ELEM, and the SUBR is entered all the same
             * (its RBUS is taken, the body is compiled) (measured: W1..W7) */
            char bn[8];
            canon5(nt->text, bn);
            adv(c);
            error_at(c, E_ELEM, bn, nt);
            skip_stmt(c);
            return;
        }
        {
            /* the name in error lines is the LAST entry name (measured: U02 5RELW), in its comma form when it is a MAC
             * word: 4 IN ,MCDE (MW17) */
            char key[8];
            symkey(nt->text, key);
            memcpy(c->subr, key, sizeof c->subr - 1);
            c->subr[sizeof c->subr - 1] = 0;
            if (!c->subr_first[0])
            {
                snprintf(c->subr_first, sizeof c->subr_first, "%s", key);
            }
            if (key[0] == ',')
            {
                console_entry(c, key, nt);
            }
        }
        si = find_sym(c, nt->text);
        if (si >= 0 && c->sym[si].carried)
        {
            /* a name quoted in an earlier SUBR and named here as an entry is a new name: the entry is no label, and it is not
             * killed (measured: U19 XSSND, U14, U16, U25, U26, U40) */
            for (int k = 0; k < c->nkill; k++)
            {
                if (c->userkill[k] == si)
                {
                    memmove(&c->userkill[k], &c->userkill[k + 1],
                            (size_t)(c->nkill - k - 1) * sizeof c->userkill[0]);
                    c->nkill--;
                    break;
                }
            }
            srec_push(c, &c->sym[si]);
            c->sym[si].kind = 0;
            c->sym[si].name[0] = 0;
            si = -1;
        }
        if (si < 0)
        {
            si = add_sym(c, nt->text, SK_ENTRY);
        }
        adv(c);
        if (is_op(c, ","))
        {
            adv(c);
            continue;
        }
        break;
    }
}

/* The real compiler walks its symbol table to write )KILL: 64 chains, ascending; a name goes to the
 * chain ((second last char AND 7) * 8 + (last char AND 7)), the characters as 6 bit values, a one
 * character name having 0 as its second last; inside a chain the names are in the order they were
 * entered. Eight names to a line. (Read from the hash at 6764..676D of the binary; measured with
 * probes D02, D10, D12, N32.) */
static int kill_hash(const char *name)
{
    size_t n = strlen(name);
    int last = (int)(name[n - 1] & 0x3F) & 7;
    int prev = n > 1 ? ((int)(name[n - 2] & 0x3F) & 7) : 0;
    return prev * 8 + last;
}

/* Write the )KILL line being built (an empty line when it holds no name yet) and start the next one. */
static void kill_line_end(C *c, Buf *b)
{
    out_line(c, b->p ? b->p : "");
    free(b->p);
    b->p = NULL;
    b->n = 0;
    b->cap = 0;
}

static void kill_lines(C *c, const char *const *names, int count)
{
    for (int i = 0; i < count; i += 8)
    {
        Buf b = {0, 0, 0};
        buf_str(&b, ")KILL");
        for (int j = i; j < count && j < i + 8; j++)
        {
            buf_str(&b, " ");
            buf_str(&b, names[j]);
        }
        kill_line_end(c, &b);
    }
}

static void flush_kill(C *c, int line)
{
    const char *names[MAXKILL];
    int hs[MAXKILL], order[MAXKILL], ks[MAXKILL], n = 0;
    for (int i = 0; i < c->nkill; i++)
    {
        Sym *s = &c->sym[c->userkill[i]];
        if (s->kind == SK_LABEL && !s->defined && s->quote_only)
        {
            continue; /* a quoted name never defined is not listed (Y76) */
        }
        ks[n] = c->userkill[i];
        names[n] = s->name;
        hs[n] = kill_hash(s->name);
        order[n] = n;
        n++;
    }
    /* stable sort by chain */
    for (int i = 1; i < n; i++)
    {
        int o = order[i], j = i - 1;
        while (j >= 0 && hs[order[j]] > hs[o])
        {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = o;
    }
    /* all names in hash order, 8 to a line. A line is written when a ninth name comes, and a name that is never
     * defined (taken from outside) writes the line before it whatever it holds, so it starts a line of its own. That
     * line can be empty: at the first name (measured: Y31..Y38, C21, C23, GU01) and after a full line of 8 names,
     * where the real compiler writes the 8 names, an empty line and then the undefined name (measured: UK01..UK12;
     * UK01 7 names before it give no empty line, UK02 8 names do, UK03 9 names do not). */
    {
        Buf b = {0, 0, 0};
        int cnt = 0;
        for (int i = 0; i < n; i++)
        {
            Sym *s = &c->sym[ks[order[i]]];
            int undef = (s->kind == SK_LABEL && !s->defined) || s->pending; /* =? names too (U20) */
            if (undef)
            {
                /* the same flag (bit 1 of the symbol's word 4) writes %****UNDEF: NAME to the listing as a line of its
                 * own before the name goes into )KILL (0x67CC..0x67D5; measured: Y651, Y652, Y653) */
                char ul[24];
                snprintf(ul, sizeof ul, "%%****UNDEF: %s", names[order[i]]);
                listing_add(c, line, ul, 1);
            }
            if (cnt == 8)
            {
                kill_line_end(c, &b);
                cnt = 0;
            }
            if (undef)
            {
                kill_line_end(c, &b);
                cnt = 0;
            }
            if (cnt == 0)
            {
                buf_str(&b, ")KILL");
            }
            buf_str(&b, " ");
            buf_str(&b, names[order[i]]);
            cnt++;
        }
        if (cnt > 0)
        {
            kill_line_end(c, &b);
        }
    }
    if (c->ngen)
    {
        char store[MAXKILL][8];
        const char *gl[MAXKILL];
        for (int i = 0; i < c->ngen; i++)
        {
            labname(store[i], c->genlabs[i]);
            gl[i] = store[i];
        }
        kill_lines(c, gl, c->ngen);
    }
}

static void do_rbus(C *c)
{
    Tok *t = cur(c);
    adv(c);
    if (!c->in_subr && !c->ghost)
    {
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        return;
    }
    out_line(c, ")FILL");
    listing_add(c, t->line + 1, "", 3);
    flush_kill(c, t->line + 1);
    if (c->nnest)
    {
        report(c, E_NO_FI_OD, NULL, t, t->line + 1, 0);
        c->nnest = 0;
    }
    /* the local symbols die; a name only quoted so far ("NAME" and never defined) is a name taken from outside and stays, with
     * its place from its first mention: when a later SUBR defines it, it stands in the )KILL line of that SUBR before the
     * names that SUBR entered (measured: KP01 KP04 KP05 KP07, unit J25 DIS12) */
    {
        int carry[MAXKILL], nc = 0;
        for (int i = 0; i < c->nkill; i++)
        {
            Sym *q = &c->sym[c->userkill[i]];
            if (q->kind == SK_LABEL && !q->defined && q->quote_only)
            {
                carry[nc++] = c->userkill[i];
                q->carried = 1;
            }
        }
        for (int i = 0; i < c->nsym; i++)
        {
            Sym *q = &c->sym[i];
            if (q->local && !(q->kind == SK_LABEL && !q->defined && q->quote_only) && !q->dead_label)
            {
                srec_push(c, q);
                q->kind = 0;
                q->name[0] = 0;
            }
        }
        c->nkill = 0;
        for (int i = 0; i < nc; i++)
        {
            c->userkill[c->nkill++] = carry[i];
        }
    }
    c->ngen = 0;
    {
        /* the body of the SUBR for the editor: from its SUBR line to this RBUS */
        npl_sym *r;
        r = srec_slot(c);
        memset(r, 0, sizeof *r);
        r->kind = NPL_SYM_SUBR;
        snprintf(r->name, sizeof r->name, "%s", c->subr_first);
        snprintf(r->routine, sizeof r->routine, "%s",
                 c->subr); /* the name the symbols of the body carry */
        r->line = c->subr_line;
        r->end_line = t->line - t->extra; /* the line in the file (diag_range) */
    }
    c->in_subr = 0;
    c->ghost = 0;
    c->nlab =
        0; /* the generated labels start again at RBUS: text compiled after it with no SUBR in between
                                           * is numbered from ,0001 (measured: unit J17, a SUBR header in text skipped by a false @LIB) */
    c->decl_dead = 0; /* and so does RBUS */
    c->seen_rbus = 1;
}

static void do_label(C *c)
{
    Tok *t = cur(c);
    char nm[8], ln[48];
    int si;
    symkey(t->text, nm);
    adv(c);
    adv(c); /* the colon */
    if (!c->in_subr && !c->ghost)
    {
        /* a label outside a SUBR is refused like an executable statement: the rest of the statement is lost and the compiler
         * reads on as after any refused statement (the next SUBR refused, RBUS taken, later labels global; measured: GK01..GK05,
         * unit J20 PDRIV) */
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        c->ghost = 1;
        return;
    }
    si = find_sym(c, nm);
    if (si >= 0 && (c->sym[si].kind == SK_LABEL || c->sym[si].kind == SK_ENTRY) &&
        c->sym[si].defined)
    {
        error_at(c, E_DOUBLE_DEF, nm, t); /* measured: R16 */
        skip_stmt(c);
        return;
    }
    if (si < 0 && !c->in_subr)
    {
        /* after a refused statement outside a SUBR a label is taken, as a global name like an entry: it is not in )KILL,
         * a jump to it is JMP I (L1, it stays after RBUS and is DOUBLE DEF when a later SUBR defines it again (measured:
         * GL01..GL12) */
        si = add_sym(c, nm, SK_ENTRY);
    }
    else if (si < 0 || c->sym[si].kind == SK_CONST)
    {
        si = add_sym(c, nm, SK_LABEL);
        c->sym[si].local = 1;
        /* a label defined in the declaration mode 0 is written but not listed in )KILL (measured: Y654 Y656) */
        if (!c->decl_dead && c->nkill < MAXKILL)
        {
            c->userkill[c->nkill++] = si;
        }
    }
    snprintf(ln, sizeof ln, "              %s=*", nm);
    out_line(c, ln);
    c->sym[si].defined = 1;
    /* a defined name is false for @LIB, also after @STLIB (measured: LX02, LY11, LY13, LY14) */
    flag_set(c, c->sym[si].name, 0);
    if (c->decl_dead && c->sym[si].kind == SK_LABEL)
    {
        c->sym[si].dead_label = 1;
    }
    str_set(c->lastlabel_name, sizeof c->lastlabel_name, c->sym[si].name);
    c->lastlabel = si;
    c->lastlabel_line =
        stmt_end_line(c, t); /* the line the compiler has read to when the label is defined (U20) */
}

/* ---------------------------------------------------------------- @ commands and @LIB */
static int flag_get(C *c, const char *name)
{
    char k[6];
    canon5(name, k);
    for (int i = 0; i < c->nflags; i++)
    {
        if (!strcmp(c->flags[i].n, k))
        {
            return c->flags[i].v;
        }
    }
    return 0; /* a name never met is false (E08, LX10) */
}

/* The entry of a name in the flag table; -1 when there is no room. */
static int flag_slot(C *c, const char *k)
{
    for (int i = 0; i < c->nflags; i++)
    {
        if (!strcmp(c->flags[i].n, k))
        {
            return i;
        }
    }
    if (c->nflags == c->capflags)
    {
        int nc = c->capflags ? c->capflags * 2 : 64;
        struct lib_flag *g = (struct lib_flag *)grow_block(c->flags, (size_t)nc * sizeof *g);
        if (!g)
        {
            return -1;
        }
        c->flags = g;
        c->capflags = nc;
    }
    str_set(c->flags[c->nflags].n, sizeof c->flags[c->nflags].n, k);
    c->flags[c->nflags].v = 0;
    return c->nflags++;
}

static void flag_set(C *c, const char *name, int v)
{
    char k[6];
    int i;
    canon5(name, k);
    i = flag_slot(c, k);
    if (i >= 0)
    {
        c->flags[i].v = v;
    }
}

/* A name that enters the symbol table undefined is true for @LIB, unless @STLIB, @NSLIB or a definition has set its flag
 * already: @NSLIB after CALL ZZ makes ZZ false, and a second CALL ZZ does not make it true again (measured: LY12, LW08). */
static void flag_ref(C *c, const char *name)
{
    char k[6];
    canon5(name, k);
    for (int i = 0; i < c->nflags; i++)
    {
        if (!strcmp(c->flags[i].n, k))
        {
            return;
        }
    }
    int i = flag_slot(c, k);
    if (i >= 0)
    {
        c->flags[i].v = 1;
    }
}

/* What lib_eval gives back besides 0 and 1: an expression the real compiler refuses with ILL. CONDITION. That @LIB opens
 * no level and nothing is skipped (LX15 LY01 LY02 LY04 LW05 LW06 P11). When the fault is only seen at the end of the line
 * the statement after the @LIB line is lost as well, as after other errors that have read the line end (LW01..LW04:
 * A:=1 lost, A:=2 compiled). */
enum
{
    LIB_ERR = -1,     /* refused, nothing lost */
    LIB_ERR_EOL = -2, /* refused, and the next statement is lost */
};

static int lib_rest_empty(const char *p)
{
    while (*p == ' ')
    {
        p++;
    }
    return *p == 0;
}

/* @LIB expression: names, "-," after a name or term for not (the complement of the value so far: XX\/YY-, is NOT
 * (XX OR YY), LY08), /\ and \/ strictly left to right (LY09). A name is true while it is undefined in the symbol table or
 * set by @STLIB (flag_get). The refused forms, all ILL. CONDITION (measured):
 *   -XX            a minus first                          LIB_ERR       (P11 LY02)
 *   XX,YY  XX-YY   a lone comma or minus with more after  LIB_ERR       (LX15 LY01 LY04)
 *   XX,  XX-       a lone comma or minus at the end       LIB_ERR_EOL   (LX10 LX11 LX13 LX14 LW01 LW03)
 *   XX\/           an operator with no name after it      LIB_ERR_EOL   (LY05 LW04)
 *   XX YY          two names with a blank between them    LIB_ERR_EOL   (LY03 LW02) */
static int lib_eval(C *c, const char *text)
{
    int val = 0, op = 0;
    const char *p = text;
    int have = 0, need_name = 0;
    while (*p == ' ')
    {
        p++;
    }
    if (*p == '-' && p[1] != ',')
    {
        return LIB_ERR;
    }
    while (*p)
    {
        if (*p == ' ')
        {
            while (*p == ' ')
            {
                p++;
            }
            if (have && !need_name && isalnum((unsigned char)*p))
            {
                return LIB_ERR_EOL;
            }
            continue;
        }
        if (*p == '-' && p[1] == ',')
        {
            val = !val;
            p += 2;
            continue;
        }
        if (have && !need_name && (*p == '-' || *p == ','))
        {
            return lib_rest_empty(p + 1) ? LIB_ERR_EOL : LIB_ERR;
        }
        if (*p == ',')
        {
            p++;
            continue;
        }
        if (*p == '-')
        {
            val = !val;
            p++;
            continue;
        }
        if (*p == '/' && p[1] == '\\')
        {
            op = '&';
            need_name = 1;
            p += 2;
            continue;
        }
        if (*p == '\\' && p[1] == '/')
        {
            op = '|';
            need_name = 1;
            p += 2;
            continue;
        }
        if (isalnum((unsigned char)*p))
        {
            char nm[16];
            int w = 0, v;
            while (isalnum((unsigned char)*p) && w < 15)
            {
                nm[w++] = *p++;
            }
            nm[w] = 0;
            v = flag_get(c, nm);
            if (!have)
            {
                val = v;
            }
            else if (op == '&')
            {
                val = val && v;
            }
            else
            {
                val = val || v;
            }
            have = 1;
            need_name = 0;
            continue;
        }
        p++;
    }
    if (need_name)
    {
        return LIB_ERR_EOL;
    }
    return val;
}

static void do_command(C *c)
{
    Tok *t = cur(c);
    Tok *arg = peek_at(c, 1);
    const char *nm = t->text;
    adv(c);
    adv(c); /* the argument token */
    if (!strncmp(nm, "EOF", 3))
    {
        c->pos = c->ts.n - 1;
        return;
    }
    if (!strncmp(nm, "STLIB", 3) || !strncmp(nm, "STL", 3))
    {
        flag_set(c, arg->text, 1);
        return;
    }
    if (!strncmp(nm, "NSL", 3))
    {
        flag_set(c, arg->text, 0);
        return;
    }
    /* DEC OCT ICR CR CLEAR DEV MODE FLO32 FLO48 XREF: no text of their own (measured: probes M05 M06 M08 M09) */
}

/* ---------------------------------------------------------------- one statement */
/* BASE NAME: a base header, NAME=*200 (measured: the B* probes) */
static void do_base(C *c, int arg)
{
    Tok *t = cur(c);
    (void)arg;
    char ln[48];
    int si;
    adv(c);
    if (cur(c)->type != TK_ID)
    {
        error_at(c, E_DOUBLE_DEF, NULL, t);
        skip_stmt(c);
        return;
    }
    si = add_sym(c, cur(c)->text, SK_BASEHDR);
    snprintf(ln, sizeof ln, "%s=*200", c->sym[si].name);
    out_line(c, ln);
    c->curbase = si;
    adv(c);
    return;
}

/* DISP value: the names declared up to PSID are relative to B */
/* Enters the NAME of DISP NAME=value: a constant (SK_DISP) with the value, local to the SUBR and killed at its RBUS; or,
 * when the value failed, a name without a value that is not killed (measured: Y644..Y647, Y641) */
static void disp_name(C *c, Tok *nt, long v, int failed)
{
    char key[8];
    int si;
    symkey(nt->text, key);
    if (find_sym(c, key) >= 0)
    {
        return;
    }
    si = add_sym(c, key, SK_DISP);
    c->sym[si].val = v;
    c->sym[si].novalue = failed;
    if (!failed && c->in_subr)
    {
        c->sym[si].local = 1;
        if (c->nkill < MAXKILL)
        {
            c->userkill[c->nkill++] = si;
        }
    }
}

/* A DISP value is the 8-bit signed displacement of a ,B / ,X memory reference: the real NPL-1896D takes a value
 * whose 16-bit word is -128..127 (0..177, 177600..177777, -200) and refuses every other one with ILL. DISP, the
 * same way as a DISP of a variable: the declarations after it are global (measured: EDA0, EDA177, EDA177600,
 * EDAM200 accepted; EDA200, EDA376, EDA400B, EDA177577, EDAM201, EDA100P100, EDN377, EDS377 refused) */
static int disp_value_fits(int word)
{
    int w = word & 0xFFFF;
    if (w >= 0x8000)
    {
        w -= 0x10000;
    }
    return (w >= -128) && (w <= 127);
}

static void do_disp(C *c, int arg)
{
    Tok *t = cur(c);
    (void)arg;
    long v;
    char tx[96];
    int isc, pi;
    adv(c);
    c->disp_open = 1; /* also when it fails: its PSID is taken (Y654) */
    pi = c->pos;
    /* DISP NAME=value (manual: DISP DV=10): the value after the = is the displacement. The name makes no MAC line
         * (measured: probe D01-DISP-NAME, ATLEN=0). Whether NAME can be used afterwards was not probed. */
    Tok *dname = NULL;
    if (cur(c)->type == TK_ID && peek_at(c, 1)->type == TK_OP && !strcmp(peek_at(c, 1)->text, "="))
    {
        dname = cur(c);
        pi = c->pos + 2;
    }
    if (dname)
    {
        /* DISP NAME= with NAME left by a DISP that failed earlier (it is not killed, so it outlives RBUS): ILL. ELEM -NAME-,
         * and the DISP stays failed, so its PSID gives the mode 0 (measured: unit U38, DISP SYWA=SYUWA a second and a third
         * time, lines 564 and 644, after the first at line 449 was ILL. DISP) */
        char dk[8];
        int ds;
        symkey(dname->text, dk);
        ds = find_sym(c, dk);
        if (ds >= 0 && c->sym[ds].kind == SK_DISP && c->sym[ds].novalue)
        {
            error_at(c, E_ELEM, c->sym[ds].name, t);
            skip_stmt(c);
            c->disp_err = 1;
            return;
        }
    }
    c->dexpr_name[0] = 0;
    if (dexpr(c, &c->ts, &pi, &v, tx, sizeof tx, &isc) < 0 || !isc || !disp_value_fits((int)(v & 0xFFFF)))
    {
        /* the name of a DISP that failed is known but has no value (measured: Y645, Y641) */
        if (dname)
        {
            disp_name(c, dname, 0, 1);
        }
        if (c->dexpr_name[0] && find_sym(c, c->dexpr_name) >= 0 &&
            c->sym[find_sym(c, c->dexpr_name)].novalue)
        {
            /* its value is the name of a DISP that failed: ERROR IN DATA EXPR -NAME- (measured: Y641, Y602) */
            error_at(c, E_DATA_EXPR, c->dexpr_name, t);
            skip_stmt(c);
            c->disp_err = 1;
            return;
        }
        /* DISP of a variable, or of a name not seen: ILL. DISP. A name not seen has been looked past, so the
             * statement after the separator is lost too (Y71, Y214, Y225); a variable is not (Y72, Y213, Y224) */
        int unknown = cur(c)->type == TK_ID && find_sym(c, cur(c)->text) < 0 &&
                      !reg_of(cur(c)->text) &&
                      (peek_at(c, 1)->type == TK_SEMI ||
                       peek_at(c, 1)->type == TK_EOL); /* DISP SUWA=SYUWA eats nothing (U16) */
        error_at(c, E_DISP, NULL, t);
        skip_stmt(c);
        if (unknown)
        {
            eat_next_stmt(c);
        }
        c->disp_err = 1;
        return;
    }
    c->pos = pi;
    /* the name of a DISP that worked is a constant with the value, and in a SUBR it is killed at RBUS (measured:
         * Y644 Y646 Y647, )KILL C1 SUWB) */
    if (dname)
    {
        disp_name(c, dname, v, 0);
    }
    c->indisp = 1;
    c->saved_mode = c->in_subr ? 1 : 2; /* the mode before the DISP, for PSID */
    c->dispval = v;
    return;
}

/* MIN operand */
static void do_min(C *c, int arg)
{
    Tok *t = cur(c);
    (void)arg;
    Opnd o;
    adv(c);
    {
        Tok *mt = cur(c);
        int mrc = parse_operand(c, &o);
        if (mrc == -2)
        {
            err_op(c, o.name, t);
            return;
        } /* MIN NOTDEF: ILL. OPERATION -NOTDE- (U23) */
        if (mrc == 0 && (o.kind == O_CONST || o.kind == O_ZERO) && mt->type == TK_ID)
        {
            /* MIN S1 with S1 a SYMBOL or a DISP value: the name is the element (measured: U23) */
            char cn[8];
            canon5(mt->text, cn);
            err_op(c, cn, t);
            return;
        }
        if (mrc == 0 && o.kind == O_CHAIN && o.sym >= 0)
        {
            chain_prelude(c, &o);
            emit_var(c, "MIN", o.sym, 1, 0);
            return;
        } /* MIN X.D1: MIN ,X D1 (Y96) */
        if (mrc == -3)
        {
            err_expr(c, o.name, t);
            return;
        } /* MIN X.S0: ERROR IN EXPR. -S0- (measured: U14, U20, U25) */
        if (mrc < 0 ||
            (o.kind != O_VAR && o.kind != O_PTRSELF && o.kind != O_ADDR && o.kind != O_ARRAY))
        {
            err_op(c, "MIN", t);
            return;
        }
        if (o.kind == O_ARRAY)
        {
            load_index(c, &o);
            emit_var(c, "MIN", o.sym, 0, 0);
            return;
        } /* MIN 9CLOC(X): MIN ,X I (9CLOC (measured: U44) */
    }
    {
        /* MIN "HOME" with HOME declared in the dead mode (after PSID of a failed DISP): ILL. OPERATION -HOME- (measured: unit
         * U38 at WRDMT+34, INTEGER POINTER HOME) */
        char dn[8] = "";
        if (o.kind == O_ADDR)
        {
            canon5(o.text, dn);
        }
        else if (o.sym >= 0)
        {
            str_set(dn, sizeof dn, c->sym[o.sym].name);
        }
        for (int k = 0; dn[0] && k < c->nsym; k++)
        {
            if (c->sym[k].dead && !strcmp(c->sym[k].name, dn))
            {
                err_op(c, dn, t);
                return;
            }
        }
    }
    if (o.kind == O_ADDR)
    {
        emit_lit_addr(c, "MIN", o.text);
        return;
    } /* MIN "MTLRG": MIN (MTLRG */
    if (o.kind == O_PTRSELF)
    {
        /* MIN "PT": the pointer's own word, the same form as a store to "PT" (measured: Q10 a SUBR's pointer MIN PT,
         * QK02 a DISP pointer MIN ,B PT, QK06 a pointer declared outside the SUBR MIN I (PT) */
        emit_self(c, "MIN", o.sym);
    }
    else
    {
        emit_var(c, "MIN", o.sym, 0, 0);
    }
    return;
}

static void do_esab(C *c, int arg)
{
    (void)arg;
    adv(c);
    c->curbase = -1;
}
/* PSID takes the mode back from the cell the last successful DISP saved it in (STMT_PSID 6321: B-0x44 to B-0x42). After a DISP that
 * failed, nothing was saved by it: the mode is the one saved by an earlier DISP, or 0, and what is declared in mode 0 is printed
 * as usual but cannot be used in an expression (measured: D1..D4, E1..E6). SUBR and RBUS set the mode again. */
static void do_psid(C *c, int arg)
{
    Tok *t = cur(c);
    (void)arg;
    adv(c);
    if (!c->disp_open)
    {
        /* a PSID that belongs to no DISP: ILL. STATEMENT in a SUBR, outside one and after a refused statement, and outside a
         * SUBR it does not refuse the next SUBR (measured: PS01..PS05; Y634 Y635 a DISP ended by another statement) */
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        return;
    }
    c->disp_open = 0;
    c->indisp = 0;
    c->decl_dead = c->saved_mode == 0;
}
static void do_exit(C *c, int arg)
{
    adv(c);
    out_line(c, arg ? "EXIT AD1" : "EXIT");
}
static void h_decl(C *c, int arg)
{
    do_decl(c, arg);
}
static void h_symbol(C *c, int arg)
{
    (void)arg;
    do_symbol(c);
}
static void h_data(C *c, int arg)
{
    (void)arg;
    do_data(c);
}
static void h_subr(C *c, int arg)
{
    (void)arg;
    do_subr(c);
}
static void h_rbus(C *c, int arg)
{
    (void)arg;
    do_rbus(c);
}
static void h_go_call(C *c, int arg)
{
    do_go_call(c, arg);
}
static void h_gosw(C *c, int arg)
{
    do_gosw(c, arg);
}
static void h_if(C *c, int arg)
{
    (void)arg;
    do_if(c);
}
static void h_else(C *c, int arg)
{
    (void)arg;
    do_else(c);
}
static void h_fi(C *c, int arg)
{
    (void)arg;
    do_fi(c);
}
static void h_do(C *c, int arg)
{
    (void)arg;
    do_do(c);
}
static void h_while(C *c, int arg)
{
    (void)arg;
    do_while(c);
}
static void h_od(C *c, int arg)
{
    (void)arg;
    do_od(c);
}
static void h_for(C *c, int arg)
{
    (void)arg;
    do_for(c);
}

/* The statement words: the word, its handler and argument, and whether it is only read inside a SUBR (outside one
 * it is an ILL. STATEMENT, as any word the table does not hold). The words of the language are in npl.c (WORDS). */
typedef void (*StmtFn)(C *c, int arg);
static const struct
{
    int word;
    StmtFn fn;
    int arg;
    int subr_only;
} STMT_TABLE[] = {
    {W_INTEG, h_decl, 1, 0}, {W_DOUBL, h_decl, 2, 0},   {W_TRIPL, h_decl, 3, 0},
    {W_REAL, h_decl, 3, 0},  {W_SYMBO, h_symbol, 0, 0}, {W_DATA, h_data, 0, 0},
    {W_BASE, do_base, 0, 0}, {W_ESAB, do_esab, 0, 0},   {W_DISP, do_disp, 0, 0},
    {W_PSID, do_psid, 0, 0}, {W_SUBR, h_subr, 0, 0},    {W_RBUS, h_rbus, 0, 0},
    {W_GO, h_go_call, 0, 1}, {W_CALL, h_go_call, 1, 1}, {W_GOSW, h_gosw, R_A, 1},
    {W_IF, h_if, 0, 1},      {W_ELSE, h_else, 0, 0},    {W_FI, h_fi, 0, 0},
    {W_DO, h_do, 0, 1},      {W_WHILE, h_while, 0, 0},  {W_OD, h_od, 0, 0},
    {W_FOR, h_for, 0, 1},    {W_EXIT, do_exit, 0, 1},   {W_EXITA, do_exit, 1, 1},
    {W_MIN, do_min, 0, 1},
};

/* The compiler reads a statement into a buffer of 128 bytes before it looks at it: all of it up to the ; or the end of the
 * line, and the end counts one byte. A statement that does not fit gives ERROR, BUFFER FULL (the line is the line of the
 * byte that did not fit, as always plus one), and the rest of it, up to its end, is passed over without a word. When that
 * rest is the leftover of a too long line and is itself longer than the buffer, it is a second BUFFER FULL (Y513; made in
 * the lexer as a TK_ELEMERR with val 1). A rest on an ordinary next line that is longer than the buffer is not measured.
 * Returns 1 when it reported. */
static int buffer_full(C *c)
{
    int bytes = 0, i;
    Tok *ov = NULL;
    for (i = c->pos; i < c->ts.n; i++)
    {
        Tok *t = &c->ts.t[i];
        if (t->type == TK_SEMI || t->type == TK_EOL || t->type == TK_EOF)
        {
            if (!ov && bytes + 1 > 128)
            {
                ov = t;
            }
            break;
        }
        if (t->type == TK_OP && !strcmp(t->text, ","))
        {
            /* a comma ends a fill of the buffer as a ; does: the names of a list, the entries of a GOSW table or the items of
             * a DATA list are read a chunk at a time (measured: S2C, the 64 entry GOSW table of Y32) */
            if (!ov && bytes + 1 > 128)
            {
                ov = t;
            }
            if (ov)
            {
                break;
            }
            bytes = 0;
            continue;
        }
        if (t->type == TK_CMD || t->type == TK_STAR || t->type == TK_MACBLK || t->type == TK_LONG ||
            t->type == TK_ELEMERR)
        {
            if (i == c->pos)
            {
                return 0;
            }
            break;
        }
        bytes += tok_cost(t);
        if (!ov && bytes > 128)
        {
            ov = t;
        }
    }
    if (!ov)
    {
        return 0;
    }
    report(c, E_BUFFER_FULL, NULL, ov, ov->line + 1, 1);
    /* The compiler throws the line it was reading away from the byte that did not fit, and the whole line after it (its line
     * image is flushed, as after a line that is too long): the rest of the statement, and whatever stands on those two lines,
     * is lost, ; or no ; (measured: V1..V8, K-M10, R1; T1-41 where the byte was the end of the line itself). */
    {
        int last = ov->line + 1;
        i = (int)(ov - c->ts.t);
        while (i < c->ts.n && c->ts.t[i].type != TK_EOF && c->ts.t[i].line <= last &&
               !(c->ts.t[i].type == TK_ELEMERR && c->ts.t[i].val == 1))
        {
            i++;
        }
        c->pos = i;
    }
    return 1;
}

static void stmt(C *c);
static void stmt(C *c)
{
    Tok *t = cur(c);
    c->curline = t->line - t->extra; /* the line in the file: the leftover of a line of 128 characters or more is a line only to the
                                        * compiler's messages (U21; the real listing numbers no lines, probe LMP1) */
    c->cond_ctx = NULL;
    c->stmt_over = 0;
    /* The compiler keeps the handler of the statement before this one (B-0x63, copied from B-0x64 at the top of its main loop).
     * Every statement counts, and so does the end of a line or a ; (a statement of its own); the end that an error has read and
     * skipped does not (measured: S1..S10, Y103..Y107, U06). */
    if ((t->type == TK_EOL || t->type == TK_SEMI) && c->term_eaten)
    {
        c->term_eaten = 0;
        adv(c);
        return;
    }
    c->term_eaten = 0;
    c->prev_go = c->cur_go;
    c->cur_go = t->type == TK_ID && word_of(t->text) == W_GO;
    if (t->type != TK_EOL && t->type != TK_SEMI && t->type != TK_EOF && buffer_full(c))
    {
        return;
    }
    if (c->indisp && !c->disp_err && t->type != TK_SEMI && t->type != TK_EOL && t->type != TK_EOF &&
        t->type != TK_CMD && t->type != TK_STAR && t->type != TK_MACBLK && t->type != TK_LONG)
    {
        /* inside a DISP that worked the same: a declaration is read, PSID ends it, any other statement (A1:=1) is an
         * ILL. STATEMENT and ends the DISP, so the PSID after it is an ILL. STATEMENT too (measured: Y635) */
        int w = t->type == TK_ID ? word_of(t->text) : 0;
        if (w != W_PSID && w != W_INTEG && w != W_DOUBL && w != W_TRIPL && w != W_REAL &&
            w != W_SYMBO && w != W_DATA && w != W_ARRAY && w != W_POINT)
        {
            c->indisp = 0;
            c->disp_open = 0;
            c->psid_refused = 1;
            error_at(c, E_STATEMENT, NULL, t);
            skip_stmt(c);
            return;
        }
    }
    if (c->psid_refused && t->type == TK_ID && word_of(t->text) == W_PSID)
    {
        /* the DISP was ended by a statement it does not take: this PSID belongs to no DISP (measured: Y634, Y635) */
        c->psid_refused = 0;
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        return;
    }
    if (c->disp_err && t->type != TK_SEMI && t->type != TK_EOL && t->type != TK_EOF &&
        t->type != TK_CMD)
    {
        /* after an ILL. DISP the compiler is inside the DISP: a declaration is read as usual (U16 INTEGER ARRAY after
         * DISP SUWA=SYUWA) and PSID ends it; any other statement (EXIT, GO, RBUS, A:=B) is an ILL. STATEMENT and is
         * skipped, and that ends the DISP too (measured: Y72, Y213, Y224, Y225, Y226, Y227) */
        int w = t->type == TK_ID ? word_of(t->text) : 0;
        if (w == W_PSID)
        {
            c->disp_err = 0;
        }
        else if (w != W_INTEG && w != W_DOUBL && w != W_TRIPL && w != W_REAL && w != W_SYMBO &&
                 w != W_DATA)
        {
            c->disp_err = 0;
            c->disp_open = 0;
            c->psid_refused = 1; /* the PSID after it belongs to no DISP (Y634) */
            error_at(c, E_STATEMENT, NULL, t);
            skip_stmt(c);
            return;
        }
    }
    if (t->type != TK_EOL && t->type != TK_SEMI && t->type != TK_LONG && t->type != TK_ELEMERR)
    {
        c->last_simple = 0;
    }
    switch (t->type)
    {
    case TK_LONG:
        console_toolong(c, t);
        adv(c);
        return;
    case TK_ELEMERR:
        if (t->val == 1)
        {
            /* the leftover of a too long line overflowed the buffer again (Y513, see the lexer) */
            report(c, E_BUFFER_FULL, NULL, t, t->line + 1, 1);
            adv(c);
            return;
        }
        error_at(c, E_ELEMENT, c->elemerr_name[0] ? c->elemerr_name : NULL, t);
        c->elemerr_name[0] = 0;
        adv(c);
        return;
    case TK_EOL:
    case TK_SEMI:
        adv(c);
        return;
    case TK_STAR:
        out_line(c, t->text);
        adv(c);
        return;
    case TK_MACBLK:
    {
        const char *q;
        size_t nlines = 0;
        size_t done = 0, total = strlen(t->big);
        for (q = t->big; *q; q++)
        {
            if (*q == '\n')
            {
                nlines++;
            }
        }
        note_lines(c, nlines);
        /* the text up to each event, then the event: the empty line that an error writes lands where the line was */
        for (int e = 0; e + 2 < t->nev; e += 3)
        {
            Tok at = *t;
            size_t off = (size_t)t->ev[e + 2];
            at.line = t->ev[e + 1];
            if (off > done)
            {
                buf_add(&c->mac, t->big + done, off - done);
                done = off;
            }
            if (t->ev[e] == 1)
            {
                c->in_mac_event = 1;
                console_toolong(c, &at);
                c->in_mac_event = 0;
            }
            else
            {
                report(c, E_BUFFER_FULL, NULL, &at, at.line + 1, 1);
            }
        }
        if (total > done)
        {
            buf_add(&c->mac, t->big + done, total - done);
        }
        adv(c);
        return;
    }
    case TK_CMD:
        do_command(c);
        return;
    case TK_ID:
    {
        int w = word_of(t->text);
        if (!w && !reg_of(t->text) && is_op_at(c, 1, ":"))
        {
            /* a name that is a variable or a SYMBOL constant is no label: it is read as an expression (LDA V, SAA 5) and the
             * colon is ILL. STATEMENT, with the rest of the statement (measured: GL13 GL14 GL15 GL16 GL18) */
            int ls = find_sym(c, t->text);
            int is_value = ls >= 0 && ((c->sym[ls].kind == SK_VAR && !c->sym[ls].isptr) ||
                                       c->sym[ls].kind == SK_CONST);
            if (!is_value)
            {
                do_label(c);
                return;
            }
        }
        if (w)
        {
            size_t k;
            for (k = 0; k < sizeof STMT_TABLE / sizeof STMT_TABLE[0]; k++)
            {
                if (STMT_TABLE[k].word == w)
                {
                    break;
                }
            }
            if (k == sizeof STMT_TABLE / sizeof STMT_TABLE[0] ||
                (STMT_TABLE[k].subr_only && !c->in_subr && !c->ghost))
            {
                error_at(c, E_STATEMENT, NULL, t);
                skip_stmt(c);
                if (k != sizeof STMT_TABLE / sizeof STMT_TABLE[0])
                {
                    c->ghost = 1; /* GO and DO outside a SUBR (V5, V6) */
                }
                return;
            }
            c->last_simple = w == W_GO;
            STMT_TABLE[k].fn(c, STMT_TABLE[k].arg);
            return;
        }
        break;
    }
    case TK_OP:
        if (!strcmp(t->text, "*") && peek_at(c, 1)->type == TK_QUOTE)
        {
            /* GO OUT1 followed at the next line by *"8DIMI under @ICR: the * is not at the start of a statement, so it
             * is no MAC line: ERROR IN EXPR., and the rest up to the ; is lost (measured: Y276, U38) */
            error_at(c, E_EXPR, NULL, t);
            skip_stmt(c);
            return;
        }
        break;
    case TK_NUM:
    case TK_QUOTE:
        break;
    default:
        break;
    }
    /* an expression statement */
    if (!c->in_subr && !c->ghost)
    {
        if (t->type == TK_QUOTE)
        {
            /* the quote is read before the statement is judged: its own error comes first and then there is no refusal
             * (measured: T02 T07 T08) */
            Opnd qo;
            int qrc = parse_quoted(c, t, &qo);
            if (qrc == -4 || qrc == -5)
            {
                error_at(c, qrc == -4 ? E_DATA_EXPR : E_ELEM, c->dexpr_name, t);
                adv(c);
                if (qrc == -5 && !c->quote_kept)
                {
                    c->swallow_next = 1;
                }
                skip_stmt(c);
                return;
            }
        }
        error_at(c, E_STATEMENT, NULL, t);
        skip_stmt(c);
        /* An operator above element 0x56 at the start of a statement is refused by the main loop itself (5AC9..5ACC: the
         * element is compared with 0x56 and the larger ones go to ILL. STATEMENT at 5B19 without the expression handler
         * 5F9B), so the compiler stays outside a SUBR: the next SUBR is taken and the next executable statement is refused
         * again (measured: GH01 GH02 GH07 GH08 GH10 GH12 for ), GH13 . GH14 = GH15 < GH16 ( GH17 \ GH18 >= GH21 ><
         * GH23 >>). : and , are the same (GH20 GH24; the lower bound of the expression range is not read in the binary).
         * =: + - / , a number, A:=1 and a closed quote do set it (GH03..GH05 GH09 GH11 GH19 GH22). */
        static const char *const NO_GHOST[] = {".",   ">",  ">=", "=", "><", "<=", "<", ">>", ">>=",
                                               "<<=", "<<", "(",  ")", "\\", ":",  ",", NULL};
        int keep = 0;
        if (t->type == TK_OP)
        {
            for (int k = 0; NO_GHOST[k]; k++)
            {
                if (!strcmp(t->text, NO_GHOST[k]))
                {
                    keep = 1;
                    break;
                }
            }
        }
        if (!keep)
        {
            c->ghost = 1;
        }
        return;
    }
    c->last_simple = 1;
    if (t->type == TK_OP)
    {
        /* Inside a SUBR a statement that starts with an assignment or an arithmetic operator goes to the expression and is
         * ERROR IN EXPR. with no name: + := =: /\ :=: alone, doubled, or with an operand after them (measured: OS01..OS07,
         * OS14, OS16..OS19, OS21, OS22, OS25..OS27; Y541 Y543 Y545 Y550..Y552 Y554 under @ICR; \/ / and /1: OT01..OT03).
         * A - with an operator, a register or the end after it is ILL. OPERATION with no name (OS11, OT04, OT05); -1 and - 1
         * are the constant (OS10, OT06). A relation there stays ILL. STATEMENT (OS08 OS09 OS13 OS15 OS20 OS23
         * OS24; Y547 Y549). */
        static const char *const EXPR_START[] = {"+", ":=", "=:", "/\\", ":=:", "\\/", "/", NULL};
        for (int k = 0; EXPR_START[k]; k++)
        {
            if (!strcmp(t->text, EXPR_START[k]))
            {
                error_at(c, E_EXPR, NULL, t);
                skip_stmt(c);
                return;
            }
        }
        if (!strcmp(t->text, "-") &&
            (peek_at(c, 1)->type == TK_OP || tok_is_stmt_end(peek_at(c, 1)) ||
             (peek_at(c, 1)->type == TK_ID && reg_of(peek_at(c, 1)->text))))
        {
            error_at(c, E_OPERATION, NULL, t);
            skip_stmt(c);
            return;
        }
    }
    if (t->type == TK_QUOTE && t->text[0])
    {
        /* inside a SUBR too, a statement that starts with a quote: the quote's own error first, as outside (measured:
         * Y619 " * CH5CP=TEXIT is ERROR IN DATA EXPR -CH5CP-, Y622 " CH5CP=TEXIT is ILL. ELEM -CH5CP-) */
        Opnd qo;
        int qrc = parse_quoted(c, t, &qo);
        if (qrc == -4 || qrc == -5)
        {
            error_at(c, qrc == -4 ? E_DATA_EXPR : E_ELEM, c->dexpr_name, t);
            adv(c);
            if (qrc == -5 && !c->quote_kept)
            {
                c->swallow_next = 1;
            }
            skip_stmt(c);
            return;
        }
    }
    {
        size_t mac0 = c->mac.n;
        int errs0 = c->errors;
        do_expr_stmt(c, NULL, NULL);
        /* anything left that is not the end of the statement is not understood */
        if (c->stmt_over)
        {
            c->stmt_over = 0;
        }
        else
        {
            Tok *e = cur(c);
            if (e->type == TK_OP && !strcmp(e->text, "*") && peek_at(c, 1)->type == TK_QUOTE)
            {
                /* GO OUT1 followed at the next line by *"8DIMI under @ICR: ERROR IN EXPR., the rest of the statement
             * (up to the ;) is lost (measured: Y276, U38) */
                error_at(c, E_EXPR, NULL, e);
                skip_stmt(c);
            }
            else if (e->type == TK_ID && !word_of(e->text) && c->mac.n > mac0 &&
                     c->errors == errs0 && !is_op_at(c, 1, ":"))
            {
                /* D:=0 V=:W on one line (or joined under @ICR): a name right after a finished expression statement that
             * wrote text is ERROR IN EXPR. -V- and the rest of the statement is lost (measured: Y281, Y282; U38).
             * A register there is the same: the expression table (629F) has no entry for a register after an operand,
             * A:=1 X:=2 writes SAA 1 only (measured: Y712..Y716).
             * After a statement that wrote nothing the name starts a statement of its own (Y20: ILL. ELEM -L2-) */
                char en[8];
                canon5(e->text, en);
                error_at(c, E_EXPR, en, e);
                skip_stmt(c);
            }
            else if (e->type == TK_QUOTE && !e->closed && !e->text[0])
            {
                /* A:=1" : a quote opened at the end of a finished statement and never closed: ERROR IN DATA EXPR with the last
             * name read, and the end of the line is lost with the next statement (measured: R08) */
                Opnd qo;
                if (parse_quoted(c, e, &qo) == -4)
                {
                    error_at(c, E_DATA_EXPR, c->dexpr_name, e);
                    adv(c);
                    skip_stmt(c);
                }
            }
            else if ((e->type == TK_NUM || (e->type == TK_QUOTE && e->text[0])) && c->mac.n > mac0 &&
                     c->errors == errs0)
            {
                /* MMON 3 : a number right after a finished expression statement that wrote text: ERROR IN EXPR. with the last name
             * read (measured: P11). A quote there is the same, and a name inside a quote counts as read: "ABC" "ABC" and
             * "ABC" 1 are -ABC- (measured: QP01..QP03, QP05..QP08; Y537..Y540 under @ICR) */
                char en[8];
                last_name_read_q(c, en);
                error_at(c, E_EXPR, en, e); /* the line is the end of the statement (under @ICR: Y534, Y558) */
                skip_stmt(c);
            }
            else if (e->type == TK_OP || e->type == TK_NUM || e->type == TK_QUOTE)
            {
                error_at(c, E_STATEMENT, NULL, e);
                skip_stmt(c);
            }
        }
    }
}

/* ---------------------------------------------------------------- driver */
static void result_text(Buf *b, npl_result *r_text, char **dst, size_t *len)
{
    (void)r_text;
    if (!b->p)
    {
        buf_add(b, "", 0);
    }
    *dst = b->p;
    *len = b->n;
}

/* The listing file (NAME.LIST, the second file of @DEV). Every source line is written as a line end and then the line,
 * so the file starts with an empty line and its last line has no line end. A message comes after the line the compiler
 * had read when it found it (its line counter less one): a line end, ***** and the message, a line end; every message
 * after the first has one more empty line before it (measured: Y676, Y693, Y712, Y717, U44, U45). */
static void listing_entry(C *c, int m, int *nmsg, Buf *out)
{
    if (c->lst_raw[m] == 3)
    {
        /* RBUS writes nothing, but the first message after it has the empty line in front like a later one, outside a
         * SUBR and in the next SUBR alike (measured: LS01 LS05 LS07 LS09 LS10 LS11 EF05 VO02; before any RBUS it has not,
         * LS04) */
        (*nmsg)++;
        return;
    }
    if (c->lst_raw[m] == 4)
    {
        /* TOO LONG INPUT LINE stands right under the cut line with one line end in front, whatever came before, and counts as a
         * message for the next (measured: the BF listings, unit J03 line 454) */
        buf_str(out, "\n");
        buf_str(out, c->lst_text[m]);
        buf_str(out, "\n");
        (*nmsg)++;
        return;
    }
    if (c->lst_raw[m] == 2)
    {
        /* the entry warning has one line end in front even after another message, and counts as a message for the next
         * (measured: MW16 two warnings, MW20 an error after them, MW19 a warning after an error) */
        buf_str(out, "\n");
        buf_str(out, c->lst_text[m]);
        buf_str(out, "\n");
        (*nmsg)++;
        return;
    }
    if (c->lst_raw[m])
    {
        /* a line of its own, written like a source line (%****UNDEF: NAME) */
        buf_str(out, "\n");
        buf_str(out, c->lst_text[m]);
        return;
    }
    buf_str(out, *nmsg ? "\n\n" : "\n");
    buf_str(out, c->lst_text[m]);
    buf_str(out, "\n");
    (*nmsg)++;
}

/* a source line as the listing shows it: a NUL character is not written (measured: Y605, MIN 5; 0/ then NUL is listed
 * as MIN 5; 0/) */
static void list_src(Buf *out, const char *p, size_t n)
{
    size_t a = 0;
    for (size_t k = 0; k < n; k++)
    {
        if (p[k] == 0)
        {
            buf_add(out, p + a, k - a);
            a = k + 1;
        }
    }
    buf_add(out, p + a, n - a);
}

static void build_listing(C *c, const char *src, size_t len, Buf *out)
{
    size_t i = 0;
    int line = 0, m = 0, nmsg = 0;
    /* A line of 128 characters or more is read as 127 and the rest as a line of its own: the listing shows the line cut, the
     * TOO LONG message under it, and the rest as the next line (measured: the real listings of BF01..BF06). `line` counts
     * the lines the way the compiler does, the rest included, as the tokens and the messages do. */
    unsigned char *lng = NULL;
    int lngcap = 0;
    for (int ti = 0; ti < c->ts.n; ti++)
    {
        if (c->ts.t[ti].type != TK_LONG || c->ts.t[ti].line < 0)
        {
            continue;
        }
        if (c->ts.t[ti].line >= lngcap)
        {
            int nc = c->ts.t[ti].line * 2 + 64;
            unsigned char *g = (unsigned char *)grow_block(lng, (size_t)nc);
            if (!g)
            {
                break; /* out of memory: the lines after this one are not marked */
            }
            lng = g;
            memset(lng + lngcap, 0, (size_t)(nc - lngcap));
            lngcap = nc;
        }
        lng[c->ts.t[ti].line] = 1;
    }
    while (i < len)
    {
        size_t e = i;
        while (e < len && src[e] != '\n')
        {
            e++;
        }
        size_t ll = e - i;
        while (ll && src[i + ll - 1] == '\r')
        {
            ll--;
        }
        line++;
        int split = line < lngcap && lng[line] && ll >= 128;
        if (!(line < c->nolist_cap && c->nolist[line]))
        {
            buf_str(out, "\n");
            list_src(out, src + i, split ? 128 : ll);
        }
        for (; m < c->nlst && c->lst_line[m] <= line + 1; m++)
        {
            listing_entry(c, m, &nmsg, out);
        }
        if (split)
        {
            line++;
            if (!(line < c->nolist_cap && c->nolist[line]))
            {
                buf_str(out, "\n");
                list_src(out, src + i + 128, ll - 128);
            }
            for (; m < c->nlst && c->lst_line[m] <= line + 1; m++)
            {
                listing_entry(c, m, &nmsg, out);
            }
        }
        i = e < len ? e + 1 : e;
    }
    free(lng);
    {
        /* the source is read up to the @EOF line that ends the input (the oracle types it after the file); a source
         * without one is compiled as if it were there, so the listing has it as its last line too */
        size_t e = len;
        while (e > 0 && (src[e - 1] == '\n' || src[e - 1] == '\r' || src[e - 1] == ' '))
        {
            e--;
        }
        size_t s = e;
        while (s > 0 && src[s - 1] != '\n')
        {
            s--;
        }
        while (s < e && src[s] == ' ')
        {
            s++;
        }
        if (!(e - s >= 4 && !strncmp(src + s, "@EOF", 4)))
        {
            line++;
            for (; m < c->nlst && c->lst_line[m] <= line; m++)
            {
                listing_entry(c, m, &nmsg, out);
            }
            buf_str(out, "\n@EOF");
        }
    }
    for (; m < c->nlst; m++)
    {
        listing_entry(c, m, &nmsg, out);
    }
    if (!out->p)
    {
        buf_add(out, "", 0);
    }
}

int npl_compile(const char *src, size_t len, npl_result *out)
{
    return npl_compile_ex(src, len, NULL, out);
}

int npl_compile_ex(const char *src, size_t len, const npl_options *opt, npl_result *out)
{
    C c;
    memset(&c, 0, sizeof c);
    if (opt)
    {
        c.modern = opt->modern_messages;
        c.fname = opt->file_name;
    }
    c.curbase = -1;
    c.lastlabel = -1;
    c.src = src;
    c.srclen = len;
    s_oom = 0;
    c.sym =
        (Sym *)grow_block(NULL, 64 * sizeof(Sym)); /* add_sym falls back on a name that exists */
    c.capsym = c.sym ? 64 : 0;
    lex_source(src, len, &c.ts);
    if (s_oom)
    {
        /* out of memory before the first statement: nothing to hand back */
        memset(out, 0, sizeof *out);
        free(c.ts.t);
        free(c.flags);
        free(c.sym);
        return -1;
    }
    out_line(&c, ""); /* the real compiler starts its object text with an empty line */
    while (cur(&c)->type != TK_EOF)
    {
        Tok *t = cur(&c);
        if (c.lib_skip && t->line >= 0)
        {
            /* a line read inside text skipped by a false @LIB is not in the listing, the @ELIB that ends the skip and the line
             * of an ERROR IN ELEMENT that ends it neither; the @LIB line itself is (measured: LB06 LD01 LD04 LD07). The lines
             * of an @MAC block there have no tokens of their own: every line up to the next token is marked (LB06). */
            int last = t->line;
            if (c.pos + 1 < c.ts.n && c.ts.t[c.pos + 1].line - 1 > last && t->type != TK_EOL)
            {
                last = c.ts.t[c.pos + 1].line - 1;
            }
            if (last >= c.nolist_cap)
            {
                int nc = last * 2 + 64;
                unsigned char *g = (unsigned char *)grow_block(c.nolist, (size_t)nc);
                if (g)
                {
                    c.nolist = g;
                    memset(c.nolist + c.nolist_cap, 0, (size_t)(nc - c.nolist_cap));
                    c.nolist_cap = nc;
                }
            }
            for (int q = t->line; q <= last && q < c.nolist_cap; q++)
            {
                c.nolist[q] = 1;
            }
        }
        if (c.lib_skip && (t->type == TK_LONG || t->type == TK_ELEMERR))
        { /* the line is read, so it is counted */
            /* a character with no element inside text skipped by a false @LIB is ERROR IN ELEMENT and ends the skip, at any
             * depth: the line after it is lost as usual and the source after that is compiled (measured: LD01 LD02 LD03
             * LD06 LD07, unit J24 at its line 2816). A line that is too long there is not measured. */
            if (t->type == TK_ELEMERR)
            {
                c.lib_skip = 0;
                c.lib_depth = 0;
            }
            stmt(&c);
            continue;
        }
        if (c.lib_skip)
        {
            /* inside @LIB with a false expression: only @LIB and @ELIB are looked at */
            if (t->type == TK_CMD)
            {
                if (!strncmp(t->text, "LIB", 3))
                {
                    c.lib_depth++;
                }
                else if (!strncmp(t->text, "ELI", 3))
                {
                    if (c.lib_depth)
                    {
                        c.lib_depth--;
                    }
                    else
                    {
                        c.lib_skip = 0;
                    }
                }
                else if (!t->lost && !t->lexicr)
                {
                    /* any other command does nothing here: an @MAC starts no block, so the lines after it are read as
                     * source and a bad character there ends the skip (measured: unit J24 line 2813, probe LC02); the
                     * lexer acted on it already, so the rest is read again (lose_command) */
                    lose_command(&c);
                    continue;
                }
                adv(&c);
                adv(&c);
            }
            else
            {
                adv(&c);
            }
            continue;
        }
        if (t->type == TK_CMD && !strncmp(t->text, "LIB", 3))
        {
            Tok *a = peek_at(&c, 1);
            int lv = lib_eval(&c, a->text);
            if (lv < 0)
            {
                report(&c, E_LIB_COND, NULL, t, t->line + 1, 1);
            }
            else if (!lv)
            {
                c.lib_skip = 1;
                c.lib_depth = 0;
            }
            adv(&c);
            adv(&c);
            if (lv == LIB_ERR_EOL)
            {
                /* the refusal was found at the line end, so the statement after the @LIB line is lost (LW01..LW04) */
                c.swallow_next = 1;
                skip_stmt(&c);
            }
            continue;
        }
        if (t->type == TK_CMD && !strncmp(t->text, "ELI", 3))
        {
            adv(&c);
            adv(&c);
            continue;
        }
        stmt(&c);
    }
    if (c.lib_skip || c.ts.open_mac || c.eof_lost || c.ts.open_cmd || c.ts.open_hash)
    {
        /* The file ended inside something open: text skipped by a false @LIB with no @ELIB, or an @MAC block with
         * no closing @. The appended @EOF line is lost in it, so the real compiler prints END OF FILE and waits
         * for a command; the oracle script types @EOF; and the compile ends. The text file holds only the whole
         * 512 byte blocks written out, no frame (measured: probes Q25, E08, units U15 U24 U28 U33 ...). */
        size_t crlf = 0, keep = 0, i;
        if (c.ts.open_mac && !c.lib_skip)
        {
            /* inside text skipped by a false @LIB an @MAC does nothing, so the end of the file is only END OF FILE (measured:
             * LB01 LB03) */
            Tok *eoft = &c.ts.t[c.ts.n - 1];
            c.curline = eoft->line - eoft->extra;
            if (c.in_subr)
            {
                c.eof_report = 1;
                report(&c, E_ELEM, "EOF", eoft, eoft->line + 1, 1);
                c.eof_report = 0;
            }
            else
            {
                report(&c, E_STATEMENT, NULL, eoft, eoft->line + 1, 1);
            }
        }
        for (i = 0; i < c.mac.n; i++)
        {
            size_t w = c.mac.p[i] == '\n' ? 2 : 1;
            /* the CR of a line end is the last byte of a block and the LF the first of the next: the block holds the line
             * without its end (measured: unit J07, whose text ends with ")FILL" and no line end) */
            if (w == 2 && (crlf + 1) % 512 == 0)
            {
                keep = i;
            }
            crlf += w;
            if (crlf % 512 == 0)
            {
                keep = i + 1;
            }
        }
        c.mac.n = keep;
        if (c.mac.p)
        {
            c.mac.p[keep] = 0;
        }
        /* one more empty line when there was no error (measured: E08, M08) */
        console_eof(&c);
    }
    else
    {
        /* the source ended inside a SUBR, or after a refused statement outside one, with no RBUS, and the last line written was
     * an instruction: the % that ends the text stands after 14 blanks (measured: EF01 EF02 EF04 LS02 LS04 LS05); after an
     * error, a MAC line or nothing it is plain (LS01 LS03 LS06 LS07, Y78 Y399, J05). The rule is read from these results; the
     * binary path is not read. */
        out_line(&c, ((c.in_subr || c.ghost) && c.last_instr) ? "              %" : "%");
        out_line(&c, ")LINE");
        out_line(&c, "%");
        buf_str(&c.mac, "\f");
    }
    warn_wide_numbers(&c);
    console_end(&c);
    result_text(&c.mac, out, &out->mac, &out->mac_len);
    result_text(&c.diag, out, &out->diag, &out->diag_len);
    {
        Buf lst = {0, 0, 0};
        build_listing(&c, src, len, &lst);
        if (c.lib_skip || c.ts.open_mac || c.eof_lost || c.ts.open_cmd || c.ts.open_hash)
        {
            /* the compile ended at END OF FILE: like the text file, the listing holds only the whole 512 byte blocks
             * written out, a line end counting as CR LF (measured: Y623..Y627, an empty listing) */
            size_t crlf = 0, keep = 0;
            for (size_t k = 0; k < lst.n; k++)
            {
                crlf += lst.p[k] == '\n' ? 2 : 1;
                if (crlf % 512 == 0)
                {
                    keep = k + 1;
                }
            }
            lst.n = keep;
            lst.p[keep] = 0;
        }
        out->list = lst.p;
        out->list_len = lst.n;
    }
    free(c.lst_line);
    free(c.lst_text);
    free(c.lst_raw);
    free(c.nolist);
    out->errors = c.errors;
    out->linemap = c.lmap;
    for (int i = 0; i < c.nsym; i++)
    {
        srec_push(&c, &c.sym[i]);
    }
    if (c.in_subr)
    {
        npl_sym *r;
        r = srec_slot(&c);
        memset(r, 0, sizeof *r);
        r->kind = NPL_SYM_SUBR;
        snprintf(r->name, sizeof r->name, "%s", c.subr_first);
        snprintf(r->routine, sizeof r->routine, "%s", c.subr);
        r->line = c.subr_line;
    }
    out->syms = c.srec;
    out->nsyms = (size_t)c.nsrec;
    out->diags = c.dg;
    out->ndiags = (size_t)c.ndg;
    out->nlinemap = c.nl;
    for (int i = 0; i < c.ts.n; i++)
    {
        free(c.ts.t[i].big);
        free(c.ts.t[i].ev);
    }
    free(c.ts.t);
    free(c.flags);
    free(c.sym); /* c.dg is handed to the caller in the result */
    if (s_oom)
    {
        npl_result_free(
            out); /* a request for memory failed on the way: no result is better than a wrong one */
        return -1;
    }
    return c.errors ? 1 : 0;
}

void npl_result_free(npl_result *r)
{
    free(r->mac);
    free(r->diag);
    free(r->linemap);
    free(r->diags);
    free(r->syms);
    r->syms = NULL;
    r->nsyms = 0;
    free(r->list);
    r->list = NULL;
    r->list_len = 0;
    r->diags = NULL;
    r->ndiags = 0;
    r->linemap = NULL;
    r->nlinemap = 0;
    r->mac = r->diag = NULL;
    r->mac_len = r->diag_len = 0;
}
