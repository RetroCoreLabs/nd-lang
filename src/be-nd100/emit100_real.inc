/*
 * emit100_real.inc - the REAL of PLANC-100 F (three words, the registers T, A and D).
 * Part of emit100.c (included there). BUGS.md B4; docs/measurements/real-nd100-2026-10-19.md.
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: tests/oracle100 RF01
 * to RF08 (and the later RF probes of the same file), the linker's LIST-BRF-CODE of their
 * objects ("RF06 514" is the line with address 514 of RF06.CODE).
 *
 * THE MACHINE. A REAL is three words. LDF loads T,A,D from three words, STF stores them;
 * FAD FSB FMU FDV take the number in T,A,D and the operand from three words, and leave the
 * result in T,A,D. All of them are one word, addressed like LDA (through a word of the list
 * "I", or from the stack element ",B"). The work is in memory-to-register form: there is no
 * register-to-register form, so a value that waits goes into three words of the stack element
 * (STF ,B d) and comes back as the operand (FAD ,B d).
 *
 * THE RULES (each is a measured line):
 *   - a REAL data-element is LDF I x, unless T,A,D is known to hold it (f_var; RF03 520: the
 *     `r + s =: t` behind `... =: s` is FAD r, and RF03 546: `r =: s` behind `... =: r` is
 *     only STF s)
 *   - a + b, a * b: b a data-element: the value a, then FAD b. a a data-element and b
 *     worked out: b, then FAD a (the operands change places; RF06 514-517). Both worked out:
 *     a, STF ,B t, b, FAD ,B t (RF06 535-551). Both data-elements and T,A,D holds b: FAD a
 *     (RF03 517)
 *   - a - b, a / b: b a data-element: a, then FSB b. b worked out and a a data-element: for
 *     - the unary minus of b and FAD a (RF06 523, 574-576), for / b, STF ,B t, LDF a, FDV
 *     ,B t (RF06 537-541). Both worked out, for /: a, STF ,B t1, b, STF ,B t2, LDF ,B t1,
 *     FDV ,B t2 (RF06 603-611)
 *   - the unary minus is SKP DT EQL ; BSET BCM 170 DT (the sign bit of T is turned unless
 *     the number is zero; RF03 540-541); ABS is BSET ZRO 170 DT (RF03 544)
 *   - a relation is the difference, then one skip: DT LST, GRE ST, LST ST, DT GRE, DT EQL,
 *     DT UEQ for < <= > >= = >< (RF04)
 *   - n CONVERT REAL is the integer in A and NLZ 20; r CONVERT INTEGER is DNZ -20 (RF02,
 *     RF07); the result goes into A
 *   - OUTPUT of a REAL: the head of every OUTPUT, the value in T,A,D, JPL 5RCVD (it turns the
 *     number into four words and leaves their address in X), the four words copied into the
 *     stack element, and JPL 5UTRE with the address of the copy at X+12B (RF08)
 *
 *   - a REAL LITERAL in code is three words in the list of address words, a word of its own
 *     every time it is used, addressed LDF * d, FAD * d (no I; RK01, RK02, RM01 to RM05). In
 *     every rule above it stands where a data-element stands as an operand (RM04, RM05: `0.5 -
 *     g * h` is -(g * h), FAD 0.5; `0.5 + h` behind `.. =: h` is only FAD 0.5)
 *   - a comparison with the literal 0.0 on the RIGHT looks at word 0 (the sign) alone: LDA of
 *     it (a value that is worked out first goes STF ,B t ; LDA ,B t) and the skip or jump on A
 *     of a comparison of an INTEGER with 0 (cond_skip_zero); with 0.0 on the left the general
 *     difference is made (RM03, RM08). A is loaded again every time (RM08)
 *
 * NOT BUILT, each refused with its own message (BUGS.md B4, nd100 D45): parameters, elements,
 * record components, INPUT, **, ++ and --, REAL8, a call or a store inside a REAL expression,
 * CONVERT from or to anything but a 16-bit INTEGER, arithmetic on two REAL literals (the real
 * compiler works it out at compile time, RM07), OUTPUT of a REAL literal (RM06), and the operand
 * shapes no probe has measured (named where they are refused).
 */

/* A REAL data-element of the module, or three words of the stack element (a local), the whole
 * of it. */
static int real_is_place(const ir_expr *e)
{
    if (e == NULL || !e->real || e->size != 6)
    {
        return 0;
    }
    if (e->kind == IRX_VAR)
    {
        return e->var != NULL && e->value == 0 && !e->var->is_record;
    }
    return e->kind == IRX_LOCAL && !e->addr_slot && !e->in_record && e->value % 2 == 0;
}

/* A REAL literal: three words in the list of address words (lower.c, new_real_const_100). */
static int real_is_lit(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_CONST && e->real && e->size == 6;
}

/* A literal is zero in all its three words. */
static int real_lit_zero(const ir_expr *e)
{
    return e->value == 0 && e->hi == 0;
}

/* An operand that is read from memory: a place or a literal. */
static int real_is_mem(const ir_expr *e)
{
    return real_is_place(e) || real_is_lit(e);
}

/* The entry of the list of address words that holds the three words of a literal. */
static int real_lit_word(emitter *em, const ir_expr *e)
{
    char w0[28];
    char w1[28];
    char w2[28];
    uint32_t v = (uint32_t)e->value;
    check_fit(em, snprintf(w0, sizeof w0, "%u", (unsigned)(v >> 16)), sizeof w0);
    check_fit(em, snprintf(w1, sizeof w1, "%u", (unsigned)(v & 0xffffu)), sizeof w1);
    check_fit(em, snprintf(w2, sizeof w2, "%u", (unsigned)((uint32_t)e->hi & 0xffffu)),
              sizeof w2);
    return content_of3(em, w0, w1, w2);
}

/* The name the memory of T,A,D has for a place: the data-element, or the stand-in for the first
 * of the three words of the frame (emit100_regs.inc, frame_var). */
static const ir_var *real_name(const emitter *em, const ir_expr *e)
{
    if (e->kind == IRX_VAR)
    {
        return e->var;
    }
    return frame_var(em, frame_peek(em, e->value));
}

/* A call of a routine with a REAL out-value that the call code of emit100_routines.inc can
 * make from T,A,D: no routine pointer, no STANDARD routine, no routine inside a routine, and
 * every argument and the in-value of a kind that stands in the stack element without a call
 * (RH02; call_check_arg is the check for the parameters, this one keeps calls out of them). */
static int real_call_ok(const ir_expr *e)
{
    int i;
    if (e->kind != IRX_CALL || !e->real || e->size != 6 || e->callee == NULL || e->b != NULL ||
        e->callee->standard || e->callee->outer != NULL || e->callee->out_size != 6)
    {
        return 0;
    }
    if (e->a != NULL && (e->a->real ? !real_no_call(e->a) : has_store(e->a)))
    {
        return 0;
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->e == NULL)
        {
            return 0;
        }
        if (a->mode == IRA_VALUE && (a->e->real ? !real_no_call(a->e) : has_store(a->e)))
        {
            return 0;
        }
    }
    return 1;
}

/* 1 if a REAL expression holds a call or a store (not built). */
static int real_has_store(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    switch (e->kind)
    {
    case IRX_CALL:
        return !real_call_ok(e);
    case IRX_CONST:
        return !real_is_lit(e);
    case IRX_VAR:
    case IRX_LOCAL:
        return !real_is_place(e);
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
        return real_has_store(e->a) || real_has_store(e->b);
    case IRX_NEG:
    case IRX_ABS:
        return real_has_store(e->a);
    case IRX_ITOR:
        return has_store(e->a);
    default:
        return 1;
    }
}

/* 1 if a REAL expression has no call and no store in it. */
static int real_no_call(const ir_expr *e)
{
    if (e == NULL || e->kind == IRX_CALL)
    {
        return 0;
    }
    switch (e->kind)
    {
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
        return real_no_call(e->a) && real_no_call(e->b);
    case IRX_NEG:
    case IRX_ABS:
        return real_no_call(e->a);
    default:
        return !real_has_store(e);
    }
}

/* The conversions between a 16-bit INTEGER and a REAL, for has_store(): they store nothing
 * when their operand does not. */
static int real_conv_has_store(const ir_expr *e)
{
    if (e->kind == IRX_ITOR)
    {
        return has_store(e->a);
    }
    return real_has_store(e->a);
}

/* What T,A,D is known to hold after a line (the register memory of emit100_regs.inc, for the
 * three words): the data-element behind LDF I and STF I, nothing behind anything else. */
static void real_regs_ref(emitter *em, const char *op, int content_index)
{
    if (strcmp(op, "ldf i") == 0 || strcmp(op, "stf i") == 0)
    {
        em->f_var = content_var(em, content_index);
    }
}

/* The same for a word of the frame: LDF ,B d and STF ,B d leave T,A,D holding that REAL. */
static void real_regs_insn(emitter *em, const char *op)
{
    int d;
    if (frame_op(op, "ldf", &d) || frame_op(op, "stf", &d))
    {
        em->f_var = frame_var(em, d);
    }
}

/* op with a REAL data-element: LDF I x, FAD I x, ... */
static void real_op(emitter *em, const char *op, const ir_expr *x)
{
    char opi[36];
    if (x->kind == IRX_CONST)
    {
        ref(em, op, real_lit_word(em, x)); /* LDF * d, FAD * d: no I (RK01, RK02) */
        return;
    }
    if (x->kind == IRX_LOCAL)
    {
        insn(em, "%s ,b %d", op, frame_at(em, x->value));
        return;
    }
    check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
    ref(em, opi, address_of(em, x->var));
}

static void real_eval(emitter *em, const ir_expr *e);
static int real_call_kept(emitter *em, const ir_expr *c);

/* The value of `x` in T,A,D, kept for later in three words of the stack element. Returns
 * the displacement. */
static int real_wait(emitter *em, const ir_expr *x)
{
    int d;
    if (x->kind == IRX_CALL)
    {
        /* a call that saved its value while the WRITE parameters were copied back already
         * waits in three words: they are the waiting words (RN03: `w1(g, h) + w1(h, g)` has
         * no LDF ,B t ; STF ,B t between the two calls) */
        d = real_call_kept(em, x);
        if (d != 0)
        {
            return d;
        }
    }
    else
    {
        real_eval(em, x);
    }
    d = slot_get(em, 3);
    insn(em, "stf ,b %d", d);
    return d;
}

/* A call whose value may stay in the three words it was saved in while the WRITE parameters
 * were copied back: returns that displacement (the value is NOT in T,A,D; the caller gives the
 * words back with slot_free), or 0 (the value is in T,A,D). RN02: `w1(g, h) + g` is
 * `STF ,B t ; LDX ; LDF ,X 6 ; STF I g ; FAD ,B t`: the copy back left g in T,A,D. */
static int real_call_kept(emitter *em, const ir_expr *c)
{
    call_routine(em, c, 3);
    return em->why ? 0 : em->call_kept;
}

/* a op b for + and *: the instruction `op` is "fad" or "fmu". */
static void real_commutative(emitter *em, const char *op, const ir_expr *a, const ir_expr *b)
{
    if ((a->kind == IRX_CALL && real_is_mem(b)) || (b->kind == IRX_CALL && real_is_mem(a)))
    {
        /* one side is a call and the other is read from memory: if the value of the call waits
         * in a word of the stack element, T,A,D holds whatever the copy back stored last; if
         * that is the other side, the operation takes the waiting words (RN02), else the value
         * is loaded and the operation takes the other side */
        const ir_expr *c = a->kind == IRX_CALL ? a : b;
        const ir_expr *m = a->kind == IRX_CALL ? b : a;
        int t = real_call_kept(em, c);
        if (t == 0)
        {
            real_op(em, op, m);
        }
        else
        {
            if (c != a)
            {
                real_eval(em, m); /* `h + w1(g, h)`: LDF I h ; FAD ,B t (RN03), no load when T,A,D
                                   * holds m (`g + w1(g, h)`) */
                insn(em, "%s ,b %d", op, t);
            }
            else if (real_is_place(m) && em->f_var != NULL && em->f_var == real_name(em, m))
            {
                insn(em, "%s ,b %d", op, t); /* `w1(g, h) + g`: T,A,D holds g (RN02) */
            }
            else
            {
                insn(em, "ldf ,b %d", t); /* `w1(g, h) + h`: the waiting value, then h (RN03) */
                real_op(em, op, m);
            }
            slot_free(em, t);
        }
        return;
    }
    if (real_is_mem(b))
    {
        if (real_is_lit(a) && real_is_place(b) && em->f_var != NULL &&
            em->f_var == real_name(em, b))
        {
            real_op(em, op, a); /* RK01 `1.5 + g` behind `.. =: g`: FAD * 1.5 */
            return;
        }
        if (real_is_place(a) && real_is_place(b) && em->f_var != NULL &&
            em->f_var == real_name(em, b) && em->f_var != real_name(em, a))
        {
            real_op(em, op, a); /* RF03 517: T,A,D holds b, the operands change places */
            return;
        }
        real_eval(em, a);
        real_op(em, op, b);
        return;
    }
    if (real_is_mem(a))
    {
        real_eval(em, b); /* RF06 514-517: s * t, then FAD r */
        real_op(em, op, a);
        return;
    }
    {
        int d = real_wait(em, a); /* RF06 535-551 */
        int t = b->kind == IRX_CALL ? real_call_kept(em, b) : 0;
        if (t != 0)
        {
            insn(em, "ldf ,b %d", d); /* RN03: `w1(g, h) + w1(h, g)` is LDF ,B t1 ; FAD ,B t2 */
            insn(em, "%s ,b %d", op, t);
            slot_free(em, t);
        }
        else
        {
            if (b->kind != IRX_CALL)
            {
                real_eval(em, b);
            }
            insn(em, "%s ,b %d", op, d);
        }
        slot_free(em, d);
    }
}

/* a - b and a / b; a relation is the difference (RF09 553-562, 572-583). */
static void real_ordered(emitter *em, ir_expr_kind kind, const ir_expr *a, const ir_expr *b)
{
    const char *op = kind == IRX_SUB ? "fsb" : "fdv";
    if (a->kind == IRX_CALL && real_is_mem(b))
    {
        int t = real_call_kept(em, a);
        if (t == 0)
        {
            real_op(em, op, b);
        }
        else
        {
            if (kind == IRX_SUB && real_is_place(b) && em->f_var != NULL &&
                em->f_var == real_name(em, b))
            {
                insn(em, "skp dt eql"); /* T,A,D holds b: -b, then the waiting a */
                insn(em, "bset bcm 120 dt");
                insn(em, "fad ,b %d", t);
            }
            else
            {
                insn(em, "ldf ,b %d", t);
                real_op(em, op, b);
            }
            slot_free(em, t);
        }
        return;
    }
    if (b->kind == IRX_CALL && real_is_mem(a))
    {
        int t = real_call_kept(em, b);
        if (t == 0 && kind == IRX_SUB)
        {
            insn(em, "skp dt eql"); /* RF06 520-523: -b, then FAD a */
            insn(em, "bset bcm 120 dt");
            real_op(em, "fad", a);
        }
        else if (t == 0)
        {
            int d = slot_get(em, 3); /* RF06 535-541: b waits, a is loaded, FDV ,B t */
            insn(em, "stf ,b %d", d);
            real_eval(em, a);
            insn(em, "fdv ,b %d", d);
            slot_free(em, d);
        }
        else
        {
            /* the value waits: a is loaded (not when T,A,D holds it) and the operation takes
             * the waiting b (RN03: `h - w1(g, h)` is LDF I h ; FSB ,B t) */
            real_eval(em, a);
            insn(em, "%s ,b %d", op, t);
            slot_free(em, t);
        }
        return;
    }
    if (kind == IRX_SUB && real_is_mem(a) && real_is_place(b) && em->f_var != NULL &&
        em->f_var == real_name(em, b) && (real_is_lit(a) || em->f_var != real_name(em, a)))
    {
        /* RH05 520-523, RH06 520-522, RM05: T,A,D holds b, so a - b is -b, then FAD a (a may be
         * a literal); the same for a relation. A division with b in T,A,D is the plain LDF a,
         * FDV b (RH06 526-527). */
        insn(em, "skp dt eql");
        insn(em, "bset bcm 120 dt");
        real_op(em, "fad", a);
        return;
    }
    if (real_is_mem(b))
    {
        real_eval(em, a);
        real_op(em, op, b);
        return;
    }
    if (kind == IRX_SUB)
    {
        if (real_is_mem(a))
        {
            real_eval(em, b); /* RF06 520-523: -(s * t), then FAD r */
            insn(em, "skp dt eql");
            insn(em, "bset bcm 120 dt");
            real_op(em, "fad", a);
            return;
        }
        {
            int d = real_wait(em, a); /* RF09 516-525: a, STF ,B t, -b, FAD ,B t */
            int t = b->kind == IRX_CALL ? real_call_kept(em, b) : 0;
            if (t != 0)
            {
                insn(em, "ldf ,b %d", d); /* RN04: `w1(g, h) - w1(h, g)` is LDF ,B t1 ; FSB ,B t2 */
                insn(em, "fsb ,b %d", t);
                slot_free(em, t);
            }
            else
            {
                if (b->kind != IRX_CALL)
                {
                    real_eval(em, b);
                }
                insn(em, "skp dt eql");
                insn(em, "bset bcm 120 dt");
                insn(em, "fad ,b %d", d);
            }
            slot_free(em, d);
        }
        return;
    }
    if (real_is_mem(a))
    {
        int d = real_wait(em, b); /* RF06 535-541 */
        real_eval(em, a);
        insn(em, "fdv ,b %d", d);
        slot_free(em, d);
        return;
    }
    {
        int d1 = real_wait(em, a); /* RF06 603-611 */
        int d2 = real_wait(em, b);
        insn(em, "ldf ,b %d", d1);
        insn(em, "fdv ,b %d", d2);
        slot_free(em, d2);
        slot_free(em, d1);
    }
}

/* The value of a REAL expression into T,A,D. */
static void real_eval(emitter *em, const ir_expr *e)
{
    if (em->why)
    {
        return;
    }
    if (real_has_store(e))
    {
        refuse(em, "a call or a store inside a REAL expression");
        return;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        real_op(em, "ldf", e);
        break;
    case IRX_CALL:
        call_routine(em, e, 1); /* the value comes back in T,A,D (RH02) */
        break;
    case IRX_VAR:
    case IRX_LOCAL:
        if (em->f_var == NULL || em->f_var != real_name(em, e))
        {
            real_op(em, "ldf", e);
        }
        break;
    case IRX_ADD:
        real_commutative(em, "fad", e->a, e->b);
        break;
    case IRX_MUL:
        real_commutative(em, "fmu", e->a, e->b);
        break;
    case IRX_SUB:
    case IRX_DIV:
        real_ordered(em, e->kind, e->a, e->b);
        break;
    case IRX_NEG:
        real_eval(em, e->a);
        insn(em, "skp dt eql"); /* RF03 540-541: the sign of a zero stays */
        insn(em, "bset bcm 120 dt");
        break;
    case IRX_ABS:
        real_eval(em, e->a);
        insn(em, "bset zro 120 dt"); /* RF03 544 */
        break;
    case IRX_ITOR:
        eval(em, e->a);
        insn(em, "nlz 16"); /* NLZ 20 octal (RF02 507) */
        break;
    default:
        refuse(em, "this kind of REAL value");
    }
}

/* A REAL stored into a data-element, used as a statement or as a value (the value stays in
 * T,A,D). */
static void real_store(emitter *em, const ir_expr *st)
{
    if (!real_is_place(st->b))
    {
        refuse(em, "a store into this kind of REAL place");
        return;
    }
    if (real_is_place(st->a) && st->a->kind == st->b->kind && st->a->var == st->b->var &&
        st->a->value == st->b->value)
    {
        refuse(em, "a REAL stored into itself (not measured)");
        return;
    }
    if (st->a->kind == IRX_STORE)
    {
        real_store(em, st->a); /* a =: b =: c: the value stays in T,A,D (RF06 622-624) */
    }
    else
    {
        real_eval(em, st->a);
    }
    real_op(em, "stf", st->b);
}

/* A relation between two REALs: the difference, then the skip that stands over the jump.
 * `stay` is the relation under which the jump is NOT made (cond_skip_rel's rule). */
static void real_cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    ir_cmp stay = skip_relation(e, when);
    const char *skip;
    switch (stay)
    {
    case IRC_LT:
        skip = "skp dt lst";
        break;
    case IRC_LE:
        skip = "skp gre st";
        break;
    case IRC_GT:
        skip = "skp lst st";
        break;
    case IRC_GE:
        skip = "skp dt gre";
        break;
    case IRC_EQ:
        skip = "skp dt eql";
        break;
    default:
        skip = "skp dt ueq";
        break;
    }
    if (real_has_store(e->a) || real_has_store(e->b))
    {
        refuse(em, "a call or a store inside a REAL expression");
        return;
    }
    if (real_is_lit(e->b) && real_lit_zero(e->b))
    {
        /* RM03: a comparison with 0.0 on the right looks at the first word alone, the one with
         * the sign, like a comparison of an INTEGER with 0 (cond_skip_zero): the word is loaded
         * into A (a value that is worked out is first stored in three words of the stack
         * element) and the skip or the jump on A follows */
        if (real_is_place(e->a))
        {
            if (e->a->kind == IRX_LOCAL)
            {
                insn(em, "lda ,b %d", frame_at(em, e->a->value));
            }
            else
            {
                ref(em, "lda i", address_of(em, e->a->var));
            }
        }
        else
        {
            int d = e->a->kind == IRX_CALL ? real_call_kept(em, e->a) : 0;
            if (d == 0)
            {
                if (e->a->kind != IRX_CALL)
                {
                    real_eval(em, e->a);
                }
                d = slot_get(em, 3);
                insn(em, "stf ,b %d", d);
            }
            /* a call that saved its value already waits in three words (RN03: `w1(g, h) <
             * 0.0` is ... STF I g ; LDA ,B -172) */
            insn(em, "lda ,b %d", d);
            slot_free(em, d);
        }
        cond_skip_zero(em, stay, l);
        return;
    }
    real_ordered(em, IRX_SUB, e->a, e->b);
    insn(em, "%s", skip);
    jump(em, l);
}

/* OUTPUT(device, format, real). */
static void statement_output_real(emitter *em, const ir_stmt *s)
{
    int d;
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    if (real_has_store(s->e2))
    {
        refuse(em, "OUTPUT of a REAL with a call or a store in it");
        return;
    }
    if (real_is_lit(s->e2))
    {
        refuse(em, "OUTPUT of a REAL literal (not measured, BUGS.md nd100 D45)");
        return;
    }
    /* the head has written the device and the format (X+6 to X+11): a call inside the value
     * moves FREES past them, like an argument at X+10 (RN01) */
    em->block_at = X_PARAM + 4;
    real_eval(em, s->e2);
    em->block_at = 0;
    ref(em, "jpl i", library(em, "5RCVD"));
    error_exit(em, s->handler);
    /* 5RCVD leaves the address of four words in A (RF08 534-544): they are copied into the
     * stack element and 5UTRE is given the address of the copy */
    d = slot_get(em, 4);
    insn(em, "copy sa dx");
    insn(em, "ldf ,x 0");
    insn(em, "stf ,b %d", d);
    insn(em, "lda ,x 3");
    insn(em, "sta ,b %d", d + 3);
    insn(em, "copy sb da");
    insn(em, "aaa %d", d);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5UTRE"));
    error_exit(em, s->handler);
    slot_free(em, d);
}
