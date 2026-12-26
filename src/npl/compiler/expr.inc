/* expr.inc - loads, stores and operations of one expression statement (included by npl.c).
 *
 * Rules measured on the real compiler: tests/npl/probes L*, A*, H*, R* and their .mac files. */

static void rfield(char *dst, char pfx, int r)
{
    snprintf(dst, FIELD_CAP, "%c%s", pfx, REGNAME[r]);
}

static void emit_num_arg(C *c, const char *mn, long v)
{
    char b[24];
    octal(b, v);
    emit_arg(c, mn, b);
}

/* the pointer's own word ("PT"): a DISP pointer is reached relative to B (measured: U36 STA ,B LREG) */
static void emit_self(C *c, const char *mn, int si)
{
    Img m;
    img_clear(&m);
    img_put(&m, COL_MN, mn);
    if (c->sym[si].attr == AT_DISP)
    {
        img_put(&m, COL_B, ",B");
    }
    if (c->sym[si].attr == AT_GLOBAL)
    {
        /* the word of a pointer declared outside a SUBR is reached through a literal: STT I (RP, LDA I (RP (measured: GP01
         * GP02 GP04 GP05; a pointer of the SUBR stays STT RP, GP03 and U02 LREG) */
        img_put(&m, COL_I, " I");
        img_put(&m, COL_PAREN, "(");
    }
    img_put(&m, COL_ARG, c->sym[si].name);
    img_out(c, &m);
}

/* put a number into the index register X (array subscript) */
static void load_index(C *c, Opnd *o)
{
    char f6[8];
    if (o->ix_kind == O_REG)
    {
        if (o->ix_reg == R_X)
        {
            return;
        }
        rfield(f6, 'S', o->ix_reg);
        emit_zero_cmd(c, "COPY", f6, "DX", NULL);
    }
    else if (o->ix_kind == O_CONST)
    {
        if (small(o->ix_val))
        {
            emit_num_arg(c, "SAX", o->ix_val);
        }
        else
        {
            emit_literal(c, "LDX", o->ix_val);
        }
    }
    else if (o->ix_kind == O_ZERO)
    {
        emit_num_arg(c, "SAX", 0); /* V(0) is SAX 0, not the zero register (measured: U29) */
    }
    else if (o->ix_kind == O_VAR)
    {
        emit_var(c, "LDX", o->ix_sym, 0, 0);
    }
}

static const char *onebit_text(int r)
{
    switch (r)
    {
    case R_K:
        return "SSK";
    case R_Z:
        return "SSZ";
    case R_Q:
        return "SSQ";
    case R_O:
        return "SSO";
    case R_C:
        return "SSC";
    case R_M:
        return "SSM";
    default:
        break;
    }
    return "";
}

/* X.D1.D2 : the register goes to X, every name but the last is loaded into X (measured: P08, P09) */
static void chain_prelude(C *c, Opnd *o)
{
    char f6[8];
    if (o->kind != O_CHAIN)
    {
        return;
    }
    if (o->reg != R_X && o->reg != R_NONE && !o->prelude_done)
    {
        rfield(f6, 'S', o->reg);
        emit_zero_cmd(c, "COPY", f6, "DX", NULL);
    }
    for (int i = 0; i + 1 < o->nchain; i++)
    {
        emit_var(c, "LDX", o->chain[i], 1, 0);
    }
}

static int is_rel(const char *s);

static void chain_fail(C *c, Opnd *o)
{
    char f6[8];
    if (o->reg != R_X && o->reg != R_NONE && !o->prelude_done && o->nchain > 0)
    {
        rfield(f6, 'S', o->reg);
        emit_zero_cmd(c, "COPY", f6, "DX", NULL);
    }
    for (int i = 0; i < o->nchain; i++)
    {
        emit_var(c, "LDX", o->chain[i], 1, 0);
    }
}

/* 0 = done, -1 = this register cannot take this operand (ILL. OPERATION) */
/* A constant into a register (do_load). Rows in order; the first whose register class (rc) and value class (vc, a
 * set of bits) hold is used. Measured: U26 (D:=0 and D:=1 are COPY DD and COPY DD AD1, no SAD exists), U03, U30
 * (K:="0" is BSET ZRO), the L* probes (SAA for -128..127, else LDA (literal). */
enum
{
    V_ZERO_REG,
    V_0,
    V_1,
    V_SMALL,
    V_LARGE
}; /* the bare number 0 (parse_operand: O_ZERO), any other 0 ("0", -0, a SYMBOL), 1, -128..127, else */
enum
{
    RC_DLP,
    RC_LETTER,
    RC_LETTER_NOT_B,
    RC_16,
    RC_1BIT
}; /* D L P; A X T B; A X T; any 16-bit; a one-bit register */
enum
{
    H_COPY,
    H_LITERAL,
    H_SET,
    H_BSET
};
struct const_load
{
    int rc;
    int vc;
    int how;
    const char *arg;
};
static const struct const_load CONST_LOAD[] = {
    {RC_DLP, (1 << V_0) | (1 << V_ZERO_REG), H_COPY, NULL},             /* COPY      DD */
    {RC_DLP, (1 << V_1), H_COPY, "AD1"},                                /* COPY      DD  AD1 */
    {RC_LETTER_NOT_B, (1 << V_LARGE), H_LITERAL, NULL},                 /* LDA          (177777 */
    {RC_LETTER, (1 << V_0) | (1 << V_1) | (1 << V_SMALL), H_SET, NULL}, /* SAA           5 */
    {RC_16, (1 << V_ZERO_REG), H_COPY, NULL},                 /* COPY      DT (the zero register) */
    {RC_1BIT, (1 << V_1), H_BSET, "ONE"},                     /* BSET  ONE 170 DK */
    /* BSET  ZRO 170 DK: K:="0", K:=-0 or a SYMBOL of value 0. The bare number 0 (or 00) has no row: K:=0 is
     * ILL. OPERATION -K- and writes nothing, on K Z Q O C M alike (real NPL-1896D, probes FK01..FK27) */
    {RC_1BIT, (1 << V_0), H_BSET, "ZRO"},
};

/* the registers that load or store a variable, and how many words the variable must have (INTEGER 1, DOUBLE 2,
 * TRIPLE 3); a register not in the table takes any width (a chain, a pointer word) */
static const struct
{
    int reg;
    int words;
} REG_WIDTH[] = {{R_A, 1}, {R_T, 1}, {R_X, 1}, {R_AD, 2}, {R_TAD, 3}};
static int width_fits(int R, int words)
{
    for (size_t i = 0; i < sizeof REG_WIDTH / sizeof REG_WIDTH[0]; i++)
    {
        if (REG_WIDTH[i].reg == R)
        {
            return REG_WIDTH[i].words == words;
        }
    }
    return 1;
}

static int do_load(C *c, int R, Opnd *o)
{
    char f6[8], f10[8], mn[8];
    const char *L = regletter(R);
    switch (o->kind)
    {
    case O_CONST:
    case O_ZERO:
    {
        /* a number into a register: the first row of CONST_LOAD whose register class and value class hold */
        long v = o->kind == O_ZERO ? 0 : o->val;
        int vc = o->kind == O_ZERO ? V_ZERO_REG
                 : v == 0          ? V_0
                 : v == 1          ? V_1
                 : small(v)        ? V_SMALL
                                   : V_LARGE;
        for (size_t i = 0; i < sizeof CONST_LOAD / sizeof CONST_LOAD[0]; i++)
        {
            const struct const_load *cl = &CONST_LOAD[i];
            if (!(cl->rc == RC_DLP            ? (R == R_D || R == R_L || R == R_P)
                  : cl->rc == RC_LETTER       ? (L != NULL)
                  : cl->rc == RC_LETTER_NOT_B ? (L != NULL && R != R_B)
                  : cl->rc == RC_16           ? reg_is16(R)
                                              : reg_is1bit(R)))
            {
                continue;
            }
            if (!(cl->vc & (1 << vc)))
            {
                continue;
            }
            switch (cl->how)
            {
            case H_COPY:
                rfield(f10, 'D', R);
                emit_zero_cmd(c, "COPY", NULL, f10, cl->arg);
                return 0;
            case H_LITERAL:
                snprintf(mn, sizeof mn, "LD%s", L);
                emit_literal(c, mn, v);
                return 0;
            case H_SET:
                snprintf(mn, sizeof mn, "SA%s", L);
                emit_num_arg(c, mn, v);
                return 0;
            case H_BSET:
                emit_zero_cmd(c, "BSET", cl->arg, onebit_text(R), NULL);
                return 0;
            default:
                break;
            }
        }
        return -1;
    }
    case O_REG:
        if (R == o->reg)
        {
            return 0; /* A:=A+1 : no code for the load (measured: A01) */
        }
        if (reg_is16(R) && reg_is16(o->reg))
        {
            rfield(f6, 'S', o->reg);
            rfield(f10, 'D', R);
            emit_zero_cmd(c, "COPY", f6, f10, NULL);
            return 0;
        }
        return -1;
    case O_VAR:
    case O_ARRAY:
    case O_CHAIN:
    {
        const char *m = mem_mn(R, 'L');
        if (!m)
        {
            return -1;
        }
        if (o->kind != O_CHAIN)
        {
            if (!width_fits(R, c->sym[o->sym].words))
            {
                return -1;
            }
        }
        if (o->kind == O_ARRAY)
        {
            load_index(c, o);
        }
        chain_prelude(c, o);
        emit_var(c, m, o->sym, o->kind == O_CHAIN, 0);
        return 0;
    }
    case O_ADDR:
    {
        const char *m = mem_mn(R, 'L');
        Img im;
        if (!m || R == R_AD || R == R_TAD)
        {
            return -1;
        }
        img_clear(&im);
        img_put(&im, COL_MN, m);
        img_put(&im, COL_PAREN, "(");
        img_put(&im, COL_ARG, o->text);
        img_out(c, &im);
        return 0;
    }
    case O_PTRSELF:
    {
        const char *m = mem_mn(R, 'L');
        if (!m)
        {
            return -1;
        }
        emit_self(c, m, o->sym);
        return 0;
    }
    case O_FLOAT:
        return emit_float(c, R, 'L', o->text);
    default:
        break;
    }
    return -1;
}

static int do_store(C *c, int R, int zero_primary, Opnd *t)
{
    char f6[8], f10[8];
    switch (t->kind)
    {
    case O_REG:
        if (zero_primary && reg_is16(t->reg))
        {
            rfield(f6, 'D', t->reg);
            emit_zero_cmd(c, "COPY", f6, NULL, NULL); /* measured: L10 "COPY  DT" */
            return 0;
        }
        if (reg_is16(R) && reg_is16(t->reg))
        {
            rfield(f6, 'D', t->reg);
            rfield(f10, 'S', R);
            emit_zero_cmd(c, "COPY", f6, f10, NULL);
            return 0;
        }
        return -1;
    case O_PTRSELF:
    {
        /* "PT" is the pointer's own word: stored into directly (measured: U02 "=:\"LREG\"" gives STA LREG) */
        const char *m = zero_primary ? "STZ" : mem_mn(R, 'S');
        if (!m)
        {
            return -1;
        }
        emit_self(c, m, t->sym);
        return 0;
    }
    case O_VAR:
    case O_ARRAY:
    case O_CHAIN:
    {
        const char *m = zero_primary ? "STZ" : mem_mn(R, 'S');
        if (!m)
        {
            return -1;
        }
        if (t->kind != O_CHAIN && !zero_primary)
        {
            if (!width_fits(R, c->sym[t->sym].words))
            {
                return -1;
            }
        }
        if (t->kind == O_ARRAY)
        {
            load_index(c, t);
        }
        chain_prelude(c, t);
        emit_var(c, m, t->sym, t->kind == O_CHAIN, 0);
        return 0;
    }
    default:
        break;
    }
    return -1;
}

/* the shift instruction of a register (measured: the S* probes) */
static const struct
{
    int reg;
    const char *mn;
} SHIFT_MN[] = {{R_A, "SHA"}, {R_T, "SHT"}, {R_D, "SHD"}, {R_AD, "SAD"}};
static int shift_mn(int R, const char **mn)
{
    for (size_t i = 0; i < sizeof SHIFT_MN / sizeof SHIFT_MN[0]; i++)
    {
        if (SHIFT_MN[i].reg == R)
        {
            *mn = SHIFT_MN[i].mn;
            return 0;
        }
    }
    return -1;
}

static void err_op(C *c, const char *elem, Tok *at)
{
    error_at(c, E_OPERATION, elem, at);
    skip_stmt(c);
}

/* ILL. OPERATION for an operation the register R cannot do: the element is the last name the statement read, the register
 * itself when it is the only one (A:= is -A-; V/ and A:=V/ are -V-, measured: VO01 VO03 VO04 VO05 VO07) */
static void err_op_last(C *c, int R, const char *nm, Tok *at)
{
    err_op(c, nm[0] ? nm : c->num_start ? "" : REGNAME[R], at);
}

static void err_op_r(C *c, int R, Tok *at)
{
    char nm[8];
    last_name_read(c, nm);
    err_op_last(c, R, nm, at);
}

/* as err_op_r, with a quote counting as the last name its reader looked up. R:=operand that R cannot load names the last
 * name the statement read: a quoted BASE, INTEGER, DISP field or SYMBOL (B:="SBF" -SBF-, D:="SY" -SY-), a flag word
 * (A:=Q -Q-), the register itself when no other name was read (D:=5 -D-) (measured: probes IN01..IN45) */
static void err_op_rq(C *c, int R, Tok *at)
{
    char nm[8];
    last_name_read_q(c, nm);
    err_op_last(c, R, nm, at);
}

/* a name after a period that is not a displacement: ERROR IN EXPR. (measured: U02 L.S0) */
static void err_expr(C *c, const char *elem, Tok *at)
{
    {
        const char *fc = c->force_ctx;
        c->force_ctx = NULL;
        report(c, fc ? ctx_error(fc) : E_EXPR, elem, at, stmt_end_line(c, at) + 1, 1);
    } /* ERROR IN IF -NAME- (measured: U12, U04); the line is the end of the statement, which under @ICR may be lines later
       * (measured: Y534, Y558) */
    skip_stmt(c);
}

/* the operand could not be read: when a word stands there it is the element named, and it is read over
 * (measured: X12 "THEN A:= FI" names -FI- and the FI is gone); at the end of the line the last name read is named, which is
 * the register for A:= (X01) and the variable for V/ and A:=V/ (VO01 VO03 VO05 VO07) */
static void err_op_bad(C *c, const char *regname, Tok *at)
{
    if (is_op(c, ",") && peek_at(c, 1)->type == TK_ID)
    {
        char nm2[8];
        canon5(peek_at(c, 1)->text, nm2);
        adv(c);
        adv(c);
        error_at(c, E_OPERATION, nm2, at);
        skip_stmt(c);
        return;
    }
    if (cur(c)->type == TK_ID)
    {
        char nm[8];
        canon5(cur(c)->text, nm);
        adv(c);
        error_at(c, E_OPERATION, nm, at);
        skip_stmt(c);
        return;
    }
    {
        char ln[8];
        last_name_read(c, ln);
        err_op(c, ln[0] ? ln : c->num_start ? "" : regname, at);
    }
}

/* One expression statement: the chain of operations on one primary register. */
/* A shift or bit word after the right side of a relation works on T: IF A=V SHZ -10, IF X><V SH 2,
 * IF A><V BZERO 17 (measured: U10, U23, U37). Returns 1 when one word was done, 0 when none follows, -1 after an
 * error was reported. */
static int word_on_t(C *c)
{
    Tok *t = cur(c);
    int w;
    Opnd v;
    char f10[8], bit[24], b[24];
    if (t->type != TK_ID)
    {
        return 0;
    }
    w = word_of(t->text);
    if (w != W_SHZ && w != W_SH && w != W_SHR && w != W_SHL && w != W_BONE && w != W_BZERO)
    {
        return 0;
    }
    adv(c);
    if (parse_operand(c, &v) < 0 || (v.kind != O_CONST && v.kind != O_ZERO))
    {
        return 0;
    }
    if ((w == W_BONE || w == W_BZERO) && v.kind == O_ZERO)
    {
        /* the bit number written as the number 0 is ILL. OPERATION -BZERO-, after the LDT; "0" is BSET ZRO DT 0
         * (measured: BZ50, BZ51) */
        canon5(t->text, b);
        err_op(c, b, t);
        return -1;
    }
    if (w == W_BONE || w == W_BZERO)
    {
        octal(bit, v.val * 8);
        rfield(f10, 'D', R_T);
        emit_zero_cmd(c, "BSET", w == W_BONE ? "ONE" : "ZRO", f10, bit);
    }
    else
    {
        const char *smn;
        Img im;
        long n = v.val;
        int neg = 0;
        const char *ty = w == W_SHZ ? "ZIN" : w == W_SH ? "" : w == W_SHR ? "ROT" : "LIN";
        if (shift_mn(R_T, &smn) < 0)
        {
            return 0;
        }
        if (n < 0)
        {
            neg = 1;
            n = -n;
        }
        img_clear(&im);
        img_put(&im, COL_MN, smn);
        img_put(&im, COL_I, ty);
        if (neg)
        {
            img_put(&im, COL_CC, "SHR");
        }
        octal(b, n);
        img_put(&im, COL_ARG, b);
        img_out(c, &im);
    }
    return 1;
}

/* The token at offset k makes the minus in front of it a negation of the register (X- or X-,) instead of a
 * subtraction: the end of the statement, =:, *, a relation, +, the OR and AND signs, a shift word (U11: CFORM-, SHZ -16),
 * or a statement word (the register is negated and the word starts the next statement: Y195..Y199, U30). */
static int neg_follow(C *c, int k)
{
    Tok *n = peek_at(c, k);
    int w;
    if (tok_is_stmt_end(n))
    {
        return 1;
    }
    if (n->type == TK_OP)
    {
        return !strcmp(n->text, "=:") || !strcmp(n->text, "*") || is_rel(n->text) ||
               !strcmp(n->text, "+") || !strcmp(n->text, "\\/") || !strcmp(n->text, "/\\");
    }
    if (n->type != TK_ID)
    {
        return 0;
    }
    w = word_of(n->text);
    return w == W_SHZ || w == W_SH || w == W_SHR || w == W_SHL || w == W_DO || w == W_FI ||
           w == W_THEN || w == W_GO || w == W_OD;
}

/* A statement 0+R... with the zero register as its destination (the rules are at the call in do_expr_stmt). The current
 * token is the + after the 0. Returns 1 when the statement is finished (its end, or an error reported), 0 when it stops
 * at =:, which the caller stores as the zero register. */
static int do_zero_target(C *c)
{
    for (;;)
    {
        Tok *at;
        Tok *opnd;
        int ch;
        char f6[FIELD_CAP];
        if (tok_is_stmt_end(cur(c)))
        {
            return 1;
        }
        if (is_op(c, "=:"))
        {
            return 0;
        }
        if (is_op(c, "+") || is_op(c, "-"))
        {
            ch = cur(c)->text[0];
        }
        else if (is_op(c, "/\\"))
        {
            ch = '&';
        }
        else if (is_op(c, "\\/"))
        {
            ch = '|';
        }
        else
        {
            ch = 0;
        }
        at = cur(c);
        opnd = peek_at(c, 1);
        if (ch && opnd->type == TK_ID && reg_is16(reg_of(opnd->text)))
        {
            const char *rm = ch == '+' ? "RADD" : ch == '-' ? "RSUB" : ch == '&' ? "RAND" : "RORA";
            const char *arg = NULL;
            rfield(f6, 'S', reg_of(opnd->text));
            adv(c);
            adv(c);
            if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_NUM && peek_at(c, 1)->val == 1)
            {
                arg = "AD1"; /* 0+X+1 (RQ28), 0+X+A+1 (RQ42) */
            }
            else if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_ID &&
                     reg_of(peek_at(c, 1)->text) == R_C)
            {
                arg = "ADC"; /* 0+X+C (RQ32), 0+X+A+C (RQ47) */
            }
            if (arg)
            {
                adv(c);
                adv(c);
            }
            emit_zero_cmd(c, rm, f6, NULL, arg);
            continue;
        }
        if ((ch == '+' || ch == '-') && opnd->type == TK_NUM && (opnd->val == 0 || opnd->val == 1))
        {
            /* +1 RADD AD1 (RQ33), -1 RADD CM1 (RQ39), +0 RADD (RQ51), -0 RSUB (RQ53) */
            const char *mn = ch == '-' && opnd->val == 0 ? "RSUB" : "RADD";
            const char *arg = opnd->val == 0 ? NULL : ch == '+' ? "AD1" : "CM1";
            adv(c);
            adv(c);
            emit_zero_cmd(c, mn, NULL, NULL, arg);
            continue;
        }
        {
            /* +5 names the last name read, -X- (RQ35, RQ46); a name as the operand is named itself: +1+C, +C+C and -C
             * are -C- (RQ44, RQ45, RQ57), *A is -A- (RQ56) */
            char nm[8];
            if (opnd->type == TK_ID)
            {
                canon5(opnd->text, nm);
            }
            else
            {
                last_name_read(c, nm);
            }
            err_op(c, nm, at);
            return 1;
        }
    }
}

static void do_expr_stmt(C *c, int *prim_out, int *sym_out)
{
    Opnd o;
    int R = R_NONE, zero_primary = 0;
    Tok *start = cur(c);
    int rc;
    int forceR = c->force_prim;
    c->num_start = cur(c)->type == TK_NUM;
    c->force_prim = 0;
    if (sym_out)
    {
        *sym_out = -1;
    }
    if (start->type == TK_ID && reg_of(start->text) && !is_op_at(c, 1, "."))
    {
        R = reg_of(start->text);
        adv(c);
    }
    else
    {
        rc = parse_operand(c, &o);
        if (rc == -2)
        {
            /* a name not seen, at the start of a statement: ILL. ELEM (measured: Q23); as an operand it is OPERATION */
            int bare; /* the element after the name is the separator */
            int defdef = 0;
            int dead_name = 0; /* the name was declared in the dead mode */
            {
                /* an unknown name followed by a word of the language (BONE, SHZ ...): the word is the element (Y47, Y51, U08) */
                Tok *nx = peek_at(c, 1);
                char wn[8];
                int cdead = 0;
                for (int k = 0; c->cond_word && k < c->nsym; k++)
                {
                    if (c->sym[k].dead && !strcmp(c->sym[k].name, o.name))
                    {
                        cdead = 1;
                    }
                }
                if (cdead)
                {
                    /* a name declared in the dead mode (after PSID of a failed DISP) that starts a condition is known: ILL.
                     * OPERATION -NAME-, as in a plain statement (measured: unit U38, IF WIMFL><0 THEN at WRDMT+30) */
                    error_at(c, E_OPERATION, o.name, start);
                }
                else if (c->cond_word)
                {
                    report(
                        c, ctx_error(c->cond_word), o.name, start, start->line + 1,
                        1); /* an unknown name that starts a condition: ERROR IN IF -NAME- (U08, U41) */
                }
                else if (nx->type == TK_ID && word_of(nx->text) && !reg_of(nx->text))
                {
                    canon5(nx->text, wn);
                    error_at(c, E_ELEM, wn, start);
                }
                else
                {
                    /* a name declared in the dead mode (after PSID of a failed DISP) is known, and cannot be operated on */
                    int dead = 0;
                    for (int k = 0; k < c->nsym; k++)
                    {
                        if (c->sym[k].dead && !strcmp(c->sym[k].name, o.name))
                        {
                            dead = 1;
                            dead_name = 1;
                        }
                    }
                    /* a global POINTER is known too and cannot be followed: RP:=A is ILL. OPERATION -RP- (measured: GP06) */
                    {
                        int gp = find_sym(c, start->text);
                        if (gp >= 0 && c->sym[gp].kind == SK_VAR && c->sym[gp].isptr &&
                            c->sym[gp].attr == AT_GLOBAL)
                        {
                            dead = 1;
                        }
                    }
                    /* a label that is defined already, at the start of a statement: DOUBLE DEF, and the compiler has not read on
                     * past the end (measured: AE01, AE02, AE05, AE07, AE11, AE12, J04) */
                    int gl = find_sym(c, start->text);
                    if (gl >= 0 && (c->sym[gl].kind == SK_LABEL || c->sym[gl].kind == SK_ENTRY) &&
                        c->sym[gl].defined)
                    {
                        defdef = 1;
                    }
                    error_at(c,
                             defdef                  ? E_DOUBLE_DEF
                             : (dead || c->force_op) ? E_OPERATION
                                                     : E_ELEM,
                             o.name, start);
                }
            }
            /* a name declared in the dead mode is known: the compiler does not look past the separator for it, and the next
             * statement stays (measured: unit U38 line 497, MIN "HOME"; 0/\0; SAVA then ERR: on the next line) */
            bare = !defdef && !dead_name &&
                   (peek_at(c, 1)->type == TK_SEMI || peek_at(c, 1)->type == TK_EOL);
            skip_stmt(c);
            if (bare)
            {
                /* a name alone before a ; or the end of the line: the compiler has looked one element past the separator
                 * to see what the name is, so the statement after the separator is already in its statement buffer and the
                 * error recovery eats it (the lexer at 5D44 reads one statement into a buffer, the reporter at 5990 skips
                 * elements to the end of that buffer; measured: Y184..Y187, Y208, Y209, Y220; an empty statement after the
                 * separator eats nothing: Y221, Y20, Y26) */
                eat_next_stmt(c);
            }
            return;
        }
        if (rc == -3)
        {
            /* NAME( in a condition, NAME no array: the name is loaded first, then the error (U12, U21) */
            if (c->force_ctx && o.kind == O_VAR && o.sym >= 0)
            {
                int w = c->sym[o.sym].words;
                do_load(c, w == 1 ? R_A : (w == 2 ? R_AD : R_TAD), &o);
            }
            err_expr(c, o.name, start);
            return;
        }
        if (rc < 0)
        {
            error_at(c, E_STATEMENT, NULL, start);
            skip_stmt(c);
            return;
        }
        if (o.kind == O_PTRSELF)
        {
            /* "PT" starts a statement: a global pointer is loaded into A (Y52..Y55); a local one is loaded and then
             * the statement is an error without an element (U17, U45) */
            R = R_A;
            if (c->sym[o.sym].attr == AT_GLOBAL)
            {
                Img gm;
                img_clear(&gm);
                img_put(&gm, COL_MN, "LDA");
                img_put(&gm, COL_I, " I");
                img_put(&gm, COL_PAREN, "(");
                img_put(&gm, COL_ARG, c->sym[o.sym].name);
                img_out(c, &gm);
            } /* LDA I (PT: the global name is a literal address */
            else if (do_load(c, R, &o) < 0)
            {
                err_op(c, c->sym[o.sym].name, start);
                return;
            }
        }
        else

            if (o.kind == O_ZERO)
        {
            R = forceR ? forceR : R_A;
            if (is_op(c, "=:") || is_op(c, "/\\") || is_op(c, "\\/") ||
                (cur(c)->type == TK_ID &&
                 (word_of(cur(c)->text) == W_BONE || word_of(cur(c)->text) == W_BZERO)))
            {
                zero_primary = 1;
            }
            else if (!forceR && tok_is_stmt_end(cur(c)))
            {
                /* a statement that is the constant 0 and nothing else writes nothing: 5 is SAA 5, but 0 is not COPY DA, in a
                 * SUBR and outside one (measured: ZR01..ZR05, ZR07; A:=0 names the register and is COPY DA, N09) */
            }
            else if (!forceR && is_op(c, "+") && peek_at(c, 1)->type == TK_ID && reg_of(peek_at(c, 1)->text) &&
                     tok_is_stmt_end(peek_at(c, 2)))
            {
                /* 0+X with a register and nothing after it: RADD  SX, with no destination field (measured: OT10). Other
                 * registers, 0-X and a longer statement are not measured. */
                char f6[FIELD_CAP];
                rfield(f6, 'S', reg_of(peek_at(c, 1)->text));
                emit_zero_cmd(c, "RADD", f6, NULL, NULL);
                adv(c);
                adv(c);
                return;
            }
            else if (!forceR && is_op(c, "+") && peek_at(c, 1)->type == TK_ID &&
                     reg_is16(reg_of(peek_at(c, 1)->text)))
            {
                /* 0+X and more: the zero register stays the destination of the whole statement, every step is one
                 * register command with no destination field (measured: RQ28..RQ58):
                 *   +R RSUB -R /\R \/R   RADD SR, RSUB SR, RAND SR, RORA SR; +R+1 and +R+C fold into AD1 / ADC
                 *   +1 -1 +0 -0          RADD AD1, RADD CM1, RADD, RSUB
                 *   =:                   a store of the zero register (COPY DA, STZ V)
                 * Anything else (+5, +C not right after a register, -C, *A) is ILL. OPERATION; the element is the
                 * operand when it is a name, otherwise the last name read (+5 is -X-) */
                if (do_zero_target(c))
                {
                    return;
                }
                zero_primary = 1;
            }
            else if (!forceR && (is_op(c, "+") || is_op(c, "-") || is_op(c, "*") || is_op(c, "/")))
            {
                /* a bare 0 is not loaded, and an operation on it is ILL. OPERATION with no name (measured: OP07..OP10, OP13).
                 * The operand after the operator is read first: a name or a register there is the last name read and is
                 * named (0/ and, under @ICR on the next line, A:=2 is -A-; measured: Y605) */
                char on[8] = "";
                if (peek_at(c, 1)->type == TK_ID)
                {
                    canon5(peek_at(c, 1)->text, on);
                }
                err_op(c, on, cur(c));
                return;
            }
            else if (!forceR && cur(c)->type == TK_ID &&
                     (word_of(cur(c)->text) == W_SHZ || word_of(cur(c)->text) == W_SH ||
                      word_of(cur(c)->text) == W_SHR || word_of(cur(c)->text) == W_SHL))
            {
                char wn[8];
                canon5(cur(c)->text, wn); /* the shift word is named (measured: OP12) */
                err_op(c, wn, cur(c));
                return;
            }
            else if (!forceR && is_op(c, "<<"))
            {
                /* not loaded either; the operator is refused below as ILL. STATEMENT (measured: OP11) */
            }
            else if (do_load(c, R, &o) < 0)
            {
                err_op(c, "A", start);
                return;
            }
        }
        else
        {
            if (forceR)
            {
                R = forceR;
                if (o.sym >= 0 && o.kind != O_CHAIN && sym_out)
                {
                    *sym_out = o.sym;
                }
            }
            else if (o.sym >= 0 && (o.kind != O_CHAIN || c->sym[o.sym].words >= 2))
            {
                /* the size of the last name of a chain decides the register too: X.P1 with P1 triple is LDF (Y65..Y67) */
                int w = c->sym[o.sym].words;
                R = w == 1 ? R_A : (w == 2 ? R_AD : R_TAD);
                if (sym_out && o.kind != O_CHAIN)
                {
                    *sym_out = o.sym;
                }
            }
            else
            {
                R = R_A;
            }
            if (do_load(c, R, &o) < 0)
            {
                err_op(c, o.sym >= 0 ? o.name : REGNAME[R], start);
                return;
            }
        }
    }
    if (prim_out)
    {
        *prim_out = R;
    }
    for (;;)
    {
        Tok *t = cur(c);
        char f6[8], f10[8], mn[8];
        if (tok_is_stmt_end(t))
        {
            return;
        }
        if (t->type == TK_ID)
        {
            int w = word_of(t->text);
            if (w == W_XOR || w == W_SHZ || w == W_SH || w == W_SHR || w == W_SHL || w == W_BONE ||
                w == W_BZERO)
            {
                Opnd v;
                int neg = 0;
                adv(c);
                rc = parse_operand(c, &v);
                if ((w == W_BONE || w == W_BZERO) && rc == 0 && v.kind == O_ZERO)
                {
                    /* The bit number written as the number 0 (or 00) is ILL. OPERATION with the word as the element, for
                     * every register and for the zero register: 0 BZERO 0, A BONE 0, K BONE 0. The same bit written "0",
                     * -0 or as a SYMBOL whose value is 0 is BSET .. 0. What was written before stays: 5 BONE 0 keeps
                     * SAA 5, A BONE 3 BZERO 0 keeps the first BSET (measured: BZ01..BZ04, BZ24, BZ44, BZ55..BZ57). */
                    char bw[8];
                    canon5(t->text, bw);
                    err_op(c, bw, t);
                    return;
                }
                if (rc == -2 || (rc == 0 && v.kind != O_CONST && v.kind != O_ZERO &&
                                 !(w == W_XOR && v.kind == O_REG) && v.kind != O_REG && v.sym >= 0))
                {
                    /* a count or bit number that is a variable: ILL. OPERATION -NAME- (measured: U20 ESC50, U37 D1);
                     * A XOR "NP" names the pointer (measured: EQA14; the shift and bit words with a pointer quote
                     * were not measured, so they keep v.name) */
                    const char *en = (rc == 0 && w == W_XOR && v.kind == O_PTRSELF) ? c->sym[v.sym].name : v.name;
                    error_at(c, E_OPERATION, en, t);
                    skip_stmt(c);
                    return;
                }
                if (rc == -3 && (w == W_BONE || w == W_BZERO))
                {
                    /* a quote whose data expression fails: ERROR IN DATA EXPR naming the last name it read, as after A:=
                     * (measured: BZ65 A BONE "N+M" is -M-) */
                    err_expr(c, v.name, t);
                    return;
                }
                if ((w == W_BONE || w == W_BZERO || w == W_SHZ) && rc == 0 && v.kind == O_ADDR)
                {
                    /* a quote whose value is not a constant ("N", "N+1", "1+N", "V"): ILL. OPERATION names the last name
                     * the quote read, cut to 5 characters (measured: BZ39, BZ60..BZ64) */
                    char qn[8];
                    last_name_read_q(c, qn);
                    if (qn[0])
                    {
                        err_op(c, qn, t);
                        return;
                    }
                }
                if (rc < 0 ||
                    (v.kind != O_CONST && v.kind != O_ZERO && !(w == W_XOR && v.kind == O_REG)))
                {
                    if (w == W_SHZ || w == W_SH || w == W_SHR || w == W_SHL)
                    {
                        /* a shift count that cannot be read: the shift word is the element (measured: U30 A SHZ -7CUTY) */
                        char sw[8];
                        canon5(t->text, sw);
                        err_op(c, sw, t);
                        return;
                    }
                    err_op_r(c, R, t);
                    return;
                }
                if (w == W_XOR)
                {
                    if (!reg_is16(R) || v.kind != O_REG || !reg_is16(v.reg))
                    {
                        err_op_r(c, R, t);
                        return;
                    }
                    rfield(f6, 'S', v.reg);
                    rfield(f10, 'D', R);
                    emit_zero_cmd(c, "REXO", f6, f10, NULL);
                    continue;
                }
                if (w == W_BONE || w == W_BZERO)
                {
                    char bit[24];
                    if (!reg_is16(R))
                    {
                        err_op_r(c, R, t);
                        return;
                    }
                    octal(
                        bit,
                        v.val *
                            8); /* BSET takes the bit number times 8 (measured: 3 -> 30, 7 -> 70) */
                    if (zero_primary)
                    {
                        f10[0] = 0; /* 0 BZERO "0": the zero register, no destination (U17, BZ01) */
                    }
                    else
                    {
                        rfield(f10, 'D', R);
                    }
                    emit_zero_cmd(c, "BSET", w == W_BONE ? "ONE" : "ZRO", f10, bit);
                    continue;
                }
                {
                    const char *smn;
                    Img im;
                    char b[24];
                    long n = v.val;
                    const char *ty = w == W_SHZ   ? "ZIN"
                                     : w == W_SH  ? ""
                                     : w == W_SHR ? "ROT"
                                                  : "LIN";
                    if (shift_mn(R, &smn) < 0)
                    {
                        err_op_r(c, R, t);
                        return;
                    }
                    if (n < 0)
                    {
                        neg = 1;
                        n = -n;
                    }
                    img_clear(&im);
                    img_put(&im, COL_MN, smn);
                    img_put(&im, COL_I, ty);
                    if (neg)
                    {
                        img_put(&im, COL_CC, "SHR");
                    }
                    octal(b, n);
                    img_put(&im, COL_ARG, b);
                    img_out(c, &im);
                }
                continue;
            }
            if (w == W_GOSW)
            {
                do_gosw(c, R);
                return;
            }
            return; /* a statement word, or a name or number that starts the next statement */
        }
        if (t->type != TK_OP)
        {
            return;
        }
        if ((!strcmp(t->text, "-") || !strcmp(t->text, "-,")) && neg_follow(c, 1))
        {
            /* X- : the register negated in place, X-, : one's complement (measured: U02 COPY DA SA CM2). -, is one element of
             * the real lexer (4E, LEXER_TWO_CHAR_OPERATORS 0x5D27) */
            int ones = !strcmp(t->text, "-,");
            char g6[8], g10[8];
            if (!reg_is16(R))
            {
                err_op_r(c, R, t);
                return;
            }
            adv(c);
            rfield(g6, 'D', R);
            rfield(g10, 'S', R);
            emit_zero_cmd(c, "COPY", g6, g10, ones ? "CM1" : "CM2");
            continue;
        }
        if (!strcmp(t->text, "-,"))
        {
            /* -, with an operand after it: the complement takes none, ILL. OPERATION names the last name read, the operand
             * when it is a name (measured: R22 A:=A-,T names T, Y664 A:=X-,1 names X) */
            char en[8];
            Tok *nt = peek_at(c, 1);
            if (nt->type == TK_ID)
            {
                canon5(nt->text, en);
            }
            else
            {
                last_name_read(c, en);
            }
            err_op(c, en, t);
            return;
        }
        {
            const char *op = t->text;
            if (!strcmp(op, ":="))
            {
                Tok *at;
                adv(c);
                at = cur(c);
                rc = parse_operand(c, &o);
                if (rc == -2)
                {
                    err_op(c, o.name, at);
                    return;
                }
                if (rc == -3)
                {
                    if (c->force_ctx && o.kind == O_VAR && o.sym >= 0)
                    {
                        do_load(c, R, &o); /* X:=NAME( : the name is loaded, then the error (U21) */
                    }
                    err_expr(c, o.name, at);
                    return;
                }
                if (rc < 0)
                {
                    err_op_bad(c, REGNAME[R], t);
                    return;
                }
                if (o.kind == O_ZERO && reg_is16(R) && is_op(c, "+") &&
                    ((peek_at(c, 1)->type == TK_NUM && peek_at(c, 1)->val == 1) ||
                     (peek_at(c, 1)->type == TK_ID && reg_of(peek_at(c, 1)->text) == R_C)))
                {
                    /* R:=0+1 and R:=0+C: the zero register as the source of one COPY with the increment or the carry,
                     * for every 16-bit register: COPY DA AD1, COPY DD ADC (measured: RK01-RK12, RK35, RK36). Only the
                     * first +1 or +C folds: A:=0+C+1 is COPY DA ADC then AAA 1 (RK15, RK16); -1 and -C do not fold
                     * (RK13, RK14, RK38); "0" in quotes is the number 0, SAA 0 (RK57, RK58) */
                    int carry = peek_at(c, 1)->type == TK_ID;
                    adv(c);
                    adv(c);
                    rfield(f10, 'D', R);
                    emit_zero_cmd(c, "COPY", NULL, f10, carry ? "ADC" : "AD1");
                    continue;
                }
                if (o.kind == O_REG && reg_is16(o.reg) && reg_is16(R) && is_op(c, "+") &&
                    peek_at(c, 1)->type == TK_NUM && peek_at(c, 1)->val == 1)
                {
                    /* R:=Q+1 is one COPY with the increment modifier (measured: A01, A07, A15; T+1 alone is AAT 1) */
                    adv(c);
                    adv(c);
                    rfield(f6, 'S', o.reg);
                    rfield(f10, 'D', R);
                    emit_zero_cmd(c, "COPY", f6, f10, "AD1");
                    continue;
                }
                if (o.kind == O_REG && reg_is16(o.reg) && reg_is16(R) && is_op(c, "+") &&
                    peek_at(c, 1)->type == TK_ID && reg_of(peek_at(c, 1)->text) == R_C)
                {
                    /* T:=A+C : one COPY with the carry added (measured: U45) */
                    adv(c);
                    adv(c);
                    rfield(f6, 'S', o.reg);
                    rfield(f10, 'D', R);
                    emit_zero_cmd(c, "COPY", f6, f10, "ADC");
                    continue;
                }
                if (do_load(c, R, &o) < 0)
                {
                    err_op_rq(c, R, at);
                    return;
                }
                continue;
            }
            if (!strcmp(op, "=:"))
            {
                Tok *at;
                adv(c);
                at = cur(c);
                rc = parse_operand(c, &o);
                if (rc == -2)
                {
                    err_op(c, o.name, at);
                    return;
                }
                if (rc == -3)
                {
                    err_expr(c, o.name, at);
                    return;
                }
                if (rc < 0)
                {
                    err_op_bad(c, REGNAME[R], t);
                    return;
                }
                if (do_store(c, R, zero_primary, &o) < 0)
                {
                    if (o.kind == O_ADDR)
                    {
                        /* A=:"V" : the quoted name is the element, cut to 5 (measured: Y13, Y14, U14) */
                        char en[8];
                        canon5(o.text, en);
                        err_op(c, en, at);
                        return;
                    }
                    if (at->type == TK_QUOTE)
                    {
                        /* T:=L+1=:"LRSA" with LRSA a SYMBOL: the quoted name is the element (measured: probe K08-QSYM-T) */
                        char en[8];
                        canon5(at->text, en);
                        err_op(c, en, at);
                        return;
                    }
                    /* a store to a name that is not declared names that name, the last one the statement read (A=:B=:C+1...:
                     * -C-; measured Y526..Y529) */
                    err_op(c, (o.sym >= 0 || (at->type == TK_ID && o.name[0])) ? o.name : REGNAME[R], at);
                    return;
                }
                continue;
            }
            if (!strcmp(op, ":=:"))
            {
                Tok *at;
                adv(c);
                at = cur(c);
                rc = parse_operand(c, &o);
                if (rc < 0 || o.kind != O_REG || !reg_is16(R) || !reg_is16(o.reg))
                {
                    err_op_r(c, R, at);
                    return;
                }
                rfield(f6, 'S', o.reg);
                rfield(f10, 'D', R);
                emit_zero_cmd(c, "SWAP", f6, f10, NULL);
                continue;
            }
            if (!strcmp(op, "+") || !strcmp(op, "-") || !strcmp(op, "*") || !strcmp(op, "/") ||
                !strcmp(op, "/\\") || !strcmp(op, "\\/"))
            {
                int ch = (op[0] == '/' && op[1] == '\\') ? '&' : (op[0] == '\\' ? '|' : op[0]);
                Tok *at;
                adv(c);
                at = cur(c);
                rc = parse_operand(c, &o);
                if (rc == -2 && ch == '-' && c->cond_word && reg_is16(R))
                {
                    /* IF A-NAME : the register is negated, and the unknown name is an error in the condition (measured: Y188, U41);
                     * with + * and the others it is ILL. OPERATION (Y189, Y191) */
                    rfield(f6, 'D', R);
                    rfield(f10, 'S', R);
                    emit_zero_cmd(c, "COPY", f6, f10, "CM2");
                    report(c, ctx_error(c->cond_word), o.name, at, at->line + 1, 1);
                    skip_stmt(c);
                    return;
                }
                if (rc == -2)
                {
                    err_op(c, o.name, at);
                    return;
                }
                if (rc == -3)
                {
                    if (c->force_ctx && o.kind == O_VAR && o.sym >= 0 && (ch == '+' || ch == '-'))
                    {
                        const char *am = mem_mn(R, ch);
                        if (am)
                        {
                            emit_var(c, am, o.sym, 0, 0);
                        }
                    }
                    err_expr(c, o.name, at);
                    return;
                }
                if (rc < 0)
                {
                    err_op_bad(c, REGNAME[R], t);
                    return;
                }
                if (zero_primary && o.kind == O_ZERO && (ch == '&' || ch == '|'))
                {
                    emit_zero_cmd(c, ch == '&' ? "RAND" : "RORA", NULL, NULL,
                                  NULL); /* 0/\0 (measured: T10) */
                    zero_primary = 0;
                    continue;
                }
                if (o.kind == O_REG && o.reg == R_C && ch == '+' && reg_is16(R))
                {
                    /* +C is only the carry modifier of the one register step it follows: R:=Q+C (U06, U45, RK40),
                     * R:=0+C (RK01), X+Q+C (U20, RK41). Anywhere else, here, it is ILL. OPERATION -C-: after a
                     * constant or a variable (RK28, RK39, RK43), after a step that has its modifier already
                     * (RK17, RK34, RK45, RK46), after RSUB or RAND (RK54, RK55), after a store (RK64), and as
                     * A+C alone (RK56, RK61) */
                    err_op(c, "C", at);
                    return;
                }
                if (o.kind == O_REG)
                {
                    const char *rm = ch == '+'   ? "RADD"
                                     : ch == '-' ? "RSUB"
                                     : ch == '&' ? "RAND"
                                     : ch == '|' ? "RORA"
                                                 : NULL;
                    if (!rm || !reg_is16(R) || !reg_is16(o.reg))
                    {
                        err_op_r(c, R, at);
                        return;
                    }
                    rfield(f6, 'S', o.reg);
                    rfield(f10, 'D', R);
                    if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_NUM &&
                        peek_at(c, 1)->val == 1)
                    {
                        adv(c);
                        adv(c);
                        emit_zero_cmd(c, rm, f6, f10, "AD1");
                        continue;
                    }
                    if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_ID &&
                        reg_of(peek_at(c, 1)->text) == R_C)
                    {
                        /* X+A+C : the one RADD with the carry added (measured: U20) */
                        adv(c);
                        adv(c);
                        emit_zero_cmd(c, rm, f6, f10, "ADC");
                        continue;
                    }
                    emit_zero_cmd(c, rm, f6, f10, NULL);
                    continue;
                }
                if (o.kind == O_CONST || o.kind == O_ZERO)
                {
                    if (ch == '+' || ch == '-')
                    {
                        long v = o.kind == O_ZERO ? 0 : o.val;
                        const char *L = regletter(R);
                        if (ch == '-')
                        {
                            v = -v;
                        }
                        if (ch == '+' && v == 1 && (R == R_D || R == R_L || R == R_P))
                        {
                            /* L+1 : the zero register added with the increment (measured: R12) */
                            rfield(f10, 'D', R);
                            emit_zero_cmd(c, "RADD", NULL, f10, "AD1");
                            continue;
                        }
                        if (ch == '-' && o.kind == O_CONST && o.val == 1 &&
                            (R == R_D || R == R_L || R == R_P))
                        {
                            /* L-1 : the zero register added with the complement (measured: U13 RADD DL CM1) */
                            rfield(f10, 'D', R);
                            emit_zero_cmd(c, "RADD", NULL, f10, "CM1");
                            continue;
                        }
                        if (o.kind == O_ZERO && reg_is16(R))
                        {
                            /* P+0 : add the zero register (measured: U27 RADD with an empty source) */
                            rfield(f10, 'D', R);
                            if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_NUM &&
                                peek_at(c, 1)->val == 1)
                            {
                                /* X+0+1 : the +1 is the increment of the same RADD, as after a register source
                                 * (X+A+1): RADD DX AD1, for every register (measured: RQ01..RQ06, RQ25). +2 and
                                 * -1 are not taken in (RQ09..RQ13), nor +1 after X-0 (RQ24) */
                                adv(c);
                                adv(c);
                                emit_zero_cmd(c, "RADD", NULL, f10, "AD1");
                                continue;
                            }
                            if (ch == '+' && is_op(c, "+") && peek_at(c, 1)->type == TK_ID &&
                                reg_of(peek_at(c, 1)->text) == R_C)
                            {
                                /* X+0+C : RADD DX ADC (measured: RQ07, RQ08, RQ23, RQ26) */
                                adv(c);
                                adv(c);
                                emit_zero_cmd(c, "RADD", NULL, f10, "ADC");
                                continue;
                            }
                            emit_zero_cmd(c, ch == '+' ? "RADD" : "RSUB", NULL, f10, NULL);
                            continue;
                        }
                        if (L && small(v))
                        {
                            snprintf(mn, sizeof mn, "AA%s", L);
                            emit_num_arg(c, mn, v);
                            continue;
                        }
                        if (R == R_A)
                        {
                            emit_literal(c, ch == '+' ? "ADD" : "SUB", o.val);
                            continue;
                        }
                        err_op_r(c, R, at);
                        return;
                    }
                    if (ch == '*' && R == R_A)
                    {
                        emit_literal(c, "MPY", o.kind == O_ZERO ? 0 : o.val);
                        continue;
                    } /* NSECT*76 (U29) */
                    if ((ch == '&' || ch == '|') && R == R_A)
                    {
                        emit_literal(c, ch == '&' ? "AND" : "ORA", o.val);
                        continue;
                    }
                    err_op_r(c, R, at);
                    return;
                }
                if (o.kind == O_PTRSELF)
                {
                    /* A+"NP": the pointer's own word is a one-word operand of A, reached as the pointer is (ADD ,B NP
                     * for a DISP pointer, ADD LP in the SUBR, ADD I (GP outside), for + - /\ \/ * and a DOUBLE POINTER
                     * too. Any other register, or XOR, is ILL. OPERATION naming the pointer (measured: EA13,
                     * EQA01..EQA17) */
                    const char *m = R == R_A ? mem_mn(R, ch) : NULL;
                    if (!m)
                    {
                        err_op(c, c->sym[o.sym].name, at);
                        return;
                    }
                    emit_self(c, m, o.sym);
                    continue;
                }
                if (o.kind == O_ADDR)
                {
                    /* A-"BAK01": the address as a literal operand (measured: U03 SUB (BAK01). Only A takes it, and
                     * not an address that is subtracted: the LAST name is the element of the error (U09, U19, U27) */
                    const char *m = mem_mn(R, ch);
                    Img im;
                    const char *lastn = o.text;
                    const char *q;
                    int has_minus = 0;
                    (void)has_minus;
                    for (q = o.text; *q; q++)
                    {
                        if (*q == '+' || *q == '-')
                        {
                            lastn = q + 1;
                            if (*q == '-' && q != o.text)
                            {
                                char nm5[8];
                                size_t kk = 0;
                                while (q[1 + kk] && q[1 + kk] != '+' && q[1 + kk] != '-' && kk < 5)
                                {
                                    nm5[kk] = q[1 + kk];
                                    kk++;
                                }
                                nm5[kk] = 0;
                                if (find_sym(c, nm5) >= 0 &&
                                    c->sym[find_sym(c, nm5)].kind == SK_VAR &&
                                    c->sym[find_sym(c, nm5)].attr != AT_DISP)
                                {
                                    has_minus = 1;
                                        /* a DISP name may be subtracted (U36) */ /* "NAME-5" is allowed (U30) */
                                }
                            }
                        }
                    }
                    if (!m || R != R_A)
                    {
                        char en[8];
                        size_t k = 0;
                        while (lastn[k] && lastn[k] != '+' && lastn[k] != '-' && k < 5)
                        {
                            en[k] = lastn[k];
                            k++;
                        }
                        en[k] = 0;
                        /* the text of the address has the SYMBOL constants as numbers, but the error names the last name the
                         * quote looked up: T+"BWRTC-BRRDR" is -BRRDR-, not -0- (measured: ZN01..ZN07, J08) */
                        err_op(c, c->dexpr_name[0] ? c->dexpr_name : en, at);
                        return;
                    }
                    img_clear(&im);
                    img_put(&im, COL_MN, m);
                    img_put(&im, COL_PAREN, "(");
                    img_put(&im, COL_ARG, o.text);
                    img_out(c, &im);
                    continue;
                }
                if (o.kind == O_FLOAT)
                {
                    if (emit_float(c, R, ch, o.text) < 0)
                    {
                        err_op_r(c, R, at);
                        return;
                    }
                    continue;
                }
                if (o.kind == O_VAR || o.kind == O_ARRAY || o.kind == O_CHAIN)
                {
                    const char *m = mem_mn(R, ch);
                    if (!m)
                    {
                        err_op(c, o.name, at);
                        return;
                    }
                    if (o.kind == O_ARRAY)
                    {
                        load_index(c, &o);
                    }
                    chain_prelude(c, &o);
                    emit_var(c, m, o.sym, o.kind == O_CHAIN, 0);
                    continue;
                }
                err_op_r(c, R, at);
                return;
            }
        }
        return; /* any other operator is not part of an expression */
    }
}
