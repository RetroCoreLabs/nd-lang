/*
 * emit100_real8.inc - REAL8 of PLANC-100 F (BUGS.md B3, the ND-100 part). Included by emit100.c.
 *
 * WHAT A REAL8 IS ON THE ND-100 (measured, probe tests/oracle100 R8N01, the real object read
 * from the BRF-LINKER's code list): four words in memory, in the 55-bit form that 5RCVD makes
 * for OUTPUT of a REAL (src/fe/realnum100.h nd100_real_wide: word 0 the sign, the exponent
 * biased by 256 in bits 14 to 6 and the first mantissa bits, words 1 to 3 the rest). A
 * data-element of the module is four words ("AFL 4"). There are no REAL8 registers: every
 * operation is a call of the library, which is given ADDRESSES and gives back the ADDRESS of
 * four words of its own in A.
 *
 * The forms built, each copied from R8N01 (line numbers of the probe):
 *   1.5 =: d (7)       LDX (d) ; LDF lit ; STF ,X 0 ; LDA lit+3 ; STA ,X 3
 *                      the literal is ONE entry of the list, four words; LDF reads the first
 *                      three, LDA the fourth
 *   d =: e (8)         SAX 3 ; LDA ,X I (d) ; STA ,X I (e) ; AAX -2 ; JPC *-3
 *                      (the copy loop of a record, emit100_rec.inc rec_move)
 *   d + e =: d (9)     LDA (e) ; LDX ,B -176 ; STA ,X 6 ; LDA (d) ; JPL I (5DADD ; JPL I (5ERET ;
 *                      STA ,B t ; SAX 3 ; LDA ,X I ,B t ; STA ,X I (d) ; AAX -2 ; JPC *-3
 *                      the right operand's address goes to X+6, the left one's in A; the
 *                      result's address comes back in A and is kept in a word of the frame
 *                      for the copy. - * / are 5DSUB, 5DMUL, 5DDIV by the same rule (RD01
 *                      for 5DSUB and 5DMUL; 5DDIV by name in the library, not measured, so
 *                      it is refused)
 *   OUTPUT(1,'F8.3',d) (10)  the head as for a REAL (X+6 to X+11), then LDA (d) ; STA ,X 12 ;
 *                      JPL I (5UTRE ; JPL I (5ERET: the library gets the address of d itself,
 *                      no 5RCVD
 *
 * Everything else that touches a REAL8 is refused by name in r8_statement: no statement with a
 * REAL8 in it reaches the code of the 48-bit REAL (emit100_real.inc), which would treat the
 * four words as three.
 */

/* 1: a REAL8 value is in e or below it (operands, the arguments of a call). */
static int r8_in(const ir_expr *e)
{
    int i;
    if (e == NULL)
    {
        return 0;
    }
    if (e->real == IR_REAL_D)
    {
        return 1;
    }
    if (e->var != NULL && e->kind == IRX_VAR && e->var->size == 8 && e->real)
    {
        return 1;
    }
    if (r8_in(e->a) || r8_in(e->b) || r8_in(e->c))
    {
        return 1;
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (r8_in(e->args[i].e))
        {
            return 1;
        }
    }
    return 0;
}

/* A REAL8 data-element of the module, read or written as a whole (no component, no pointer). */
static int r8_is_var(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_VAR && e->real == IR_REAL_D && e->shape == 0 &&
           e->var != NULL && !e->var->external && e->size == 8;
}

/* A REAL8 literal with its four words (src/fe/lower.c coerce_real_const). */
static int r8_is_lit(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_CONST && e->real == IR_REAL_D && e->hi == 2 && e->has_wide;
}

/* The four words of d are copied from where the word `src_t` of the frame points (src_t != 0)
 * or from the data-element `src` (R8N01 line 8, line 9). */
static void r8_copy_loop(emitter *em, const ir_var *src, int src_t, const ir_var *dst)
{
    int l;
    insn(em, "sax 3");
    l = own_label(em);
    label(em, l);
    if (src_t)
    {
        insn(em, "lda ,x i ,b %d", src_t);
    }
    else
    {
        ref(em, "lda ,x i", address_of(em, src));
    }
    ref(em, "sta ,x i", address_of(em, dst));
    insn(em, "aax -2");
    jump(em, l);
    set_last_jax(em, "jpc"); /* written as JPC; rec_check sees to it that it is short */
    em->xk = XK_NONE;        /* the loop counted X down to -1 */
    em->x_frees = 0;
    em->a_var = NULL;
}

/* The address of a REAL8 data-element into A. */
static void r8_lda_addr(emitter *em, const ir_var *v)
{
    ref(em, "lda", address_of(em, v));
    em->a_var = NULL;
}

/* 1: e is a REAL8 value that r8_value can work out (its address comes back in A). */
static int r8_value_ok(const ir_expr *e)
{
    if (e == NULL || e->real != IR_REAL_D)
    {
        return 0;
    }
    switch (e->kind)
    {
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
        /* the left operand a data-element or a value worked out, the right a data-element
         * (RD01 line 15: "f * d - e"); a worked-out right operand is not measured */
        return (r8_is_var(e->a) || r8_value_ok(e->a)) && r8_is_var(e->b);
    case IRX_ITOR:
        /* n CONVERT REAL8, n of 16 bits (RD01 lines 11, 12) */
        return e->a != NULL && e->a->size == 2 && !e->a->real && !has_store(e->a);
    case IRX_FTOD:
        /* r CONVERT REAL8 (RD01 line 22) */
        return e->a != NULL && e->a->real == IR_REAL_F && !real_has_store(e->a);
    default:
        return 0;
    }
}

/* A REAL8 value worked out by the library: the address of its four words comes back in A
 * (r8_value_ok said yes).
 *   a op b      the right operand's address to X+6, the left one's in A, JPL I (5DADD,
 *               (5DSUB, (5DMUL (R8N01 line 9, RD01 lines 13, 15). A left operand that is
 *               worked out first: its four words are copied from the library's into four
 *               words of the frame (COPY SA DX ; LDF ,X 0 ; STF ,B s ; LDA ,X 3 ; STA ,B s+3),
 *               and A is given their address (COPY SB DA ; AAA s) - RD01 line 15
 *   n CONVERT REAL8   n in A, SAD SHR 20 (A,D: the 32-bit value), JPL I (5ICVD (RD01 11, 12)
 *   r CONVERT REAL8   r in T,A,D, JPL I (5RCVD - the same routine OUTPUT of a REAL calls
 *               (RD01 line 22) */
static void r8_value(emitter *em, const ir_expr *e)
{
    const char *lib;
    int s = 0;
    if (em->why)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_ITOR:
        eval(em, e->a);
        insn(em, ".word " WORD_SAD_SHR_16);
        em->a_var = NULL;
        ref(em, "jpl i", library(em, "5ICVD"));
        error_exit(em, e->handler);
        em->a_var = NULL;
        return;
    case IRX_FTOD:
        real_eval(em, e->a);
        ref(em, "jpl i", library(em, "5RCVD"));
        error_exit(em, e->handler);
        em->a_var = NULL;
        em->t_var = NULL;
        em->f_var = NULL;
        return;
    case IRX_ADD:
        lib = "5DADD";
        break;
    case IRX_SUB:
        lib = "5DSUB";
        break;
    default: /* IRX_MUL, by r8_value_ok */
        lib = "5DMUL";
        break;
    }
    if (!r8_is_var(e->a))
    {
        r8_value(em, e->a);
        s = slot_get(em, 4);
        insn(em, "copy sa dx");
        insn(em, "ldf ,x 0");
        insn(em, "stf ,b %d", s);
        insn(em, "lda ,x 3");
        insn(em, "sta ,b %d", s + 3);
        em->xk = XK_NONE;
        em->x_frees = 0;
        em->a_var = NULL;
        em->t_var = NULL;
        em->f_var = NULL;
    }
    r8_lda_addr(em, e->b->var);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM);
    if (s != 0)
    {
        insn(em, "copy sb da");
        insn(em, "aaa %d", s);
        em->a_var = NULL;
    }
    else
    {
        r8_lda_addr(em, e->a->var);
    }
    ref(em, "jpl i", library(em, lib));
    error_exit(em, e->handler);
    if (s != 0)
    {
        slot_free(em, s);
    }
    em->a_var = NULL;
    em->t_var = NULL;
    em->f_var = NULL;
}

/* "value =: d": the value worked out (its address in A), then kept in a word of the frame
 * and copied (R8N01 line 9, RD01 lines 11 to 15, 22). */
static void r8_value_store(emitter *em, const ir_expr *v, const ir_var *dst)
{
    int t;
    r8_value(em, v);
    if (em->why)
    {
        return;
    }
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    r8_copy_loop(em, NULL, t, dst);
    temp_put(em);
}

/* A relation between two REAL8 data-elements: LDA (b) ; X+6 ; LDA (a) ; JPL I (5DCMP ; JPL I
 * (5ERET, then the jump on A as on an INTEGER compared with 0 (RD01 line 17: "IF d < e" is
 * ... 5DCMP ; ERET ; JAP over the THEN part). */
static int r8_cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    /* only "<" was measured: what 5DCMP leaves in A for equal operands is not known */
    if (e == NULL || e->kind != IRX_REL || e->cmp != IRC_LT || !r8_is_var(e->a) || !r8_is_var(e->b))
    {
        return 0;
    }
    r8_lda_addr(em, e->b->var);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM);
    r8_lda_addr(em, e->a->var);
    ref(em, "jpl i", library(em, "5DCMP"));
    error_exit(em, e->handler);
    em->a_var = NULL;
    em->t_var = NULL;
    em->f_var = NULL;
    cond_skip_zero(em, skip_relation(e, when), l);
    return 1;
}

/* A statement with a REAL8 in it: returns 1 when it was taken here (code made, or refused by
 * name), 0 when it has no REAL8. */
static int r8_statement(emitter *em, const ir_stmt *s)
{
    const ir_expr *e = s->e;
    if (!r8_in(s->e) && !r8_in(s->e2) && !r8_in(s->e3) && !r8_in(s->e4))
    {
        return 0;
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_STORE && r8_is_var(e->b))
    {
        const ir_var *d = e->b->var;
        if (r8_is_lit(e->a))
        {
            /* R8N01 line 7 */
            char w[4][28];
            int k;
            int pool;
            size_t first;
            for (k = 0; k < 4; k++)
            {
                check_fit(em, snprintf(w[k], sizeof w[k], "%u", (unsigned)e->a->wide[k]),
                          sizeof w[k]);
            }
            ref(em, "ldx", address_of(em, d));
            pool = content_of4(em, w[0], w[1], w[2], w[3]);
            ref(em, "ldf", pool);
            first = em->nitems - 1;
            insn(em, "stf ,x 0");
            ref(em, "lda", pool);
            em->items[em->nitems - 1].share = (int)first + 1;
            em->items[em->nitems - 1].half = 3;
            insn(em, "sta ,x 3");
            em->xk = XK_NONE;
            em->x_frees = 0;
            em->a_var = NULL;
            em->t_var = NULL;
            em->f_var = NULL;
            return 1;
        }
        if (r8_is_var(e->a))
        {
            /* R8N01 line 8 */
            if (e->a->var == d)
            {
                refuse(em, "a REAL8 stored into itself on the ND-100 (not measured)");
                return 1;
            }
            r8_copy_loop(em, e->a->var, 0, d);
            return 1;
        }
        if (r8_value_ok(e->a))
        {
            r8_value_store(em, e->a, d);
            return 1;
        }
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_STORE && e->b != NULL &&
        e->b->kind == IRX_VAR && e->b->shape == 0 && e->b->var != NULL && !e->b->var->external &&
        e->a != NULL && r8_is_var(e->a->a))
    {
        if (e->b->real == IR_REAL_F && e->a->kind == IRX_DTOF)
        {
            /* d CONVERT REAL =: r (RD01 line 23): LDA (d) ; JPL I (5DCVR ; JPL I (5ERET ; STF
             * I (r: the REAL comes back in T,A,D */
            r8_lda_addr(em, e->a->a->var);
            ref(em, "jpl i", library(em, "5DCVR"));
            error_exit(em, e->a->handler);
            em->a_var = NULL;
            em->t_var = NULL;
            em->f_var = NULL;
            real_op(em, "stf", e->b);
            return 1;
        }
        if (!e->b->real && e->b->size == 2 && e->a->kind == IRX_RTOI && e->a->size == 2)
        {
            /* d CONVERT INTEGER =: n (RD01 line 18): LDA (d) ; JPL I (5DCVI ; JPL I (5ERET ;
             * COPY SD DA ; STA I (n: the 32-bit INTEGER comes back in A,D, the low word is
             * stored */
            r8_lda_addr(em, e->a->a->var);
            ref(em, "jpl i", library(em, "5DCVI"));
            error_exit(em, e->a->handler);
            em->a_var = NULL;
            em->t_var = NULL;
            em->f_var = NULL;
            insn(em, "copy sd da");
            em->a_var = NULL;
            ref(em, "sta i", address_of(em, e->b->var));
            return 1;
        }
    }
    if ((s->kind == IRS_JUMP_UNLESS || s->kind == IRS_JUMP_IF) &&
        r8_cond_jump(em, e, s->label, s->kind == IRS_JUMP_IF))
    {
        return 1;
    }
    if (s->kind == IRS_OUTPUT_REAL && !r8_in(s->e) &&
        (r8_is_var(s->e2) ||
         (s->e2 != NULL && s->e2->kind == IRX_DTOF && r8_is_var(s->e2->a))))
    {
        /* R8N01 line 10. The front end puts the conversion to a REAL in front of the value,
         * as PLANC-500 G converts it (D FCONR); PLANC-100 F gives 5UTRE the four words
         * themselves: the conversion is not made. */
        const ir_expr *v = s->e2->kind == IRX_DTOF ? s->e2->a : s->e2;
        output_head(em, s);
        if (em->why)
        {
            return 1;
        }
        ref(em, "lda", address_of(em, v->var));
        em->a_var = NULL;
        need_x(em);
        insn(em, "sta ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTRE"));
        error_exit(em, s->handler);
        return 1;
    }
    refuse(em, "this form of REAL8 on the ND-100 (not measured, BUGS.md B3)");
    return 1;
}
