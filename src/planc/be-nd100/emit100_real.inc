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
 *   - PARAMETERS, in-values and out-values are three words written with STF ,X k and read with
 *     LDF ,X k; a call is an operand, and the value of a call with WRITE parameters waits in
 *     three words while they are copied back (RH02, RN01 to RN04; real_call_kept)
 *   - an element of a REAL ARRAY of the module: X is three times the index (SAX 3k, or LDA I n ;
 *     MPY * 3 ; COPY SA DX), then LDF ,X I ra (RH03, RQ01, RQ02; real_elem_prep)
 *   - g ** n as the whole value stored: 5RCVD, 5DXI, 5DCVR (RP01, RP05; real_pow)
 *   - + - * / with a ** on one side or both, as the whole value stored, made in the four-word
 *     form: 5RCVD, 5DXI, 5DADD / 5DSUB / 5DMUL / 5DDIV, 5DCVR (RP06, RP08 to RP11; real_wide_op)
 *   - arithmetic on two REAL literals is folded by the front end (src/planc/fe/realnum100.c
 *     nd100_real_fold; RM07, RK02, RM60) and reaches this file as a literal
 *
 * NOT BUILT, each refused with its own message (BUGS.md B4, nd100 D45): the index forms of a
 * REAL ARRAY ARRAY parameter that RQ10, RQ13, RQ15 and RQ16 did not measure, record components, ++ and -- (a fault of PLANC-100 F, 1.46), a store inside
 * a REAL expression, CONVERT from or to anything but a 16-bit INTEGER, ** deeper inside an
 * expression than one operand of the whole value stored (RP06, RP08 to RP11), and the operand shapes no probe has measured (named
 * where they are refused).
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

/* An element of a REAL ARRAY of the module with a one-dimensional index of 16 bits (RH03). An
 * element is three words, so the index into X is three times the index. */
static int real_is_elem(const ir_expr *e)
{
    int32_t k;
    if (e != NULL && e->kind == IRX_ELEM && e->real && e->size == 6 && e->a != NULL &&
        e->a->kind == IRX_DESC && e->a->var == NULL && index_16(e->b) != NULL &&
        is_const(index_16(e->b), &k))
    {
        /* an element of a REAL ARRAY parameter with a constant index: SAX 3k ; LDF ,X I ,B d,
         * d the first word of the descriptor (tests/oracle100 RD90: "a(1) =: d" is SAX 3 ;
         * LDF ,X I ,B -172 ; JPL I (5RCVD). A worked-out index: real_is_elem below (RQ05, RQ07). */
        return 1;
    }
    if (e != NULL && e->kind == IRX_ELEM && e->real && e->size == 6 && e->a != NULL &&
        e->a->kind == IRX_DESC && e->a->var == NULL && index_16(e->b) != NULL)
    {
        /* an element of a REAL ARRAY parameter (RQ05) or of a REAL ARRAY declared in a
         * routine (RQ04), whose frame word holds the address for index 0, with an index that
         * is worked out: LDA I n ; MPY * 3 ; COPY SA DX ; LDF ,X I ,B -172 (RQ04 507-512) */
        return 1;
    }
    if (e != NULL && e->kind == IRX_ELEM && e->real && e->size == 6 && e->a != NULL &&
        e->a->kind == IRX_DESC && e->a->var == NULL && index_two_dims(e->b))
    {
        /* two dimensions through the frame word: a REAL ARRAY ARRAY declared in a routine
         * (RQ09: lm(1,2) is SAX 22 ; LDF ,X I ,B -172, lm(i,j) is LDA I i ; SHA 2 ; ADD I j ;
         * MPY * 3 ; COPY SA DX ; LDF ,X I ,B -172, as rm of the module in RQ03) */
        return 1;
    }
    /* an element of a REAL ARRAY of the module: one dimension with a 16-bit index (RH03), or
     * two dimensions, "first * length + second" worked out in 16 bits (RQ03: rm(i,j) is LDA I
     * i ; SHA 2 ; ADD I j ; MPY * 3 ; COPY SA DX ; LDF ,X I rm) */
    return e != NULL && e->kind == IRX_ELEM && e->real && e->size == 6 && e->a != NULL &&
           e->a->kind == IRX_VAR && e->a->var != NULL && e->a->var->is_array &&
           e->a->value % 6 == 0 && (index_16(e->b) != NULL || index_two_dims(e->b));
}

/* A four-byte index of two dimensions made of constants only, worked out at 16 bits as rec_16
 * (emit100_rec.inc) works it out: RQ03 `rm(1,2)` of rm(0:2,0:3) is SAX 22 (1 * 4 + 2, three
 * words each). Returns 0 when a part is not a constant. */
static int real_two_dims_const(const ir_expr *e, int32_t *k)
{
    int32_t x;
    int32_t y;
    uint16_t r;
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_CONST)
    {
        *k = (int16_t)e->value;
        return 1;
    }
    if ((e->kind != IRX_ADD && e->kind != IRX_SUB && e->kind != IRX_MUL) || e->size != 4 ||
        !real_two_dims_const(e->a, &x) || !real_two_dims_const(e->b, &y))
    {
        return 0;
    }
    r = e->kind == IRX_ADD   ? (uint16_t)((uint16_t)x + (uint16_t)y)
        : e->kind == IRX_SUB ? (uint16_t)((uint16_t)x - (uint16_t)y)
                             : (uint16_t)((uint16_t)x * (uint16_t)y);
    *k = (int16_t)r;
    return 1;
}

/* 1 if a four-byte index of two dimensions holds a call or a store in one of its 16-bit
 * parts (index_two_dims says which shapes there are). */
static int real_two_dims_store(const ir_expr *e)
{
    if (e == NULL || e->kind == IRX_CONST)
    {
        return 0;
    }
    if (e->size == 2)
    {
        return has_store(e);
    }
    if (e->kind == IRX_WIDEN)
    {
        return has_store(e->a);
    }
    return real_two_dims_store(e->a) || real_two_dims_store(e->b);
}

/* The constant index of an element, or 0 when it is worked out. */
static int real_elem_const(const ir_expr *e, int32_t *k)
{
    const ir_expr *i = index_16(e->b);
    if (i == NULL)
    {
        return real_two_dims_const(e->b, k); /* two dimensions (RQ03) */
    }
    return is_const(i, k);
}

/* An operand that is read from memory: a place, a literal, or an element with a constant index
 * (the index goes into X without touching T,A,D). */
static int real_is_mem(const ir_expr *e)
{
    int32_t k;
    return real_is_place(e) || real_is_lit(e) || (real_is_elem(e) && real_elem_const(e, &k));
}

/* The index of an element into X, three times it (RH03):
 *     ra(1)        SAX 3                                   (a constant, -128 to 127 words)
 *     ra(n)        LDA I n ; MPY * 3 ; COPY SA DX          (A is used: nothing may wait there)
 * `el` is filled for elem_op. `keep_in_a`: the three times the index stays in A (a variable index;
 * a store waits it in a word of the stack element). Returns 0 after a refusal. */
static int real_elem_prep(emitter *em, const ir_expr *e, elem *el, int keep_in_a)
{
    ir_expr as_word = *e;
    int32_t k;
    as_word.size = 2;
    if (!elem_of(em, &as_word, el))
    {
        return 0;
    }
    /* a worked-out index through a frame word is the same three times the index into X (RQ04
     * 507-512, RQ05 501-507) */
    if (el->rec || el->bytes)
    {
        refuse(em, "an element of a REAL array of this kind (BUGS.md nd100 D45)");
        return 0;
    }
    if (is_const(el->idx, &k))
    {
        int32_t x = (int32_t)(int16_t)((uint16_t)k * 3u);
        if (x < -128 || x > 127)
        {
            refuse(em, "an element of a REAL array with a constant index beyond 42 (not "
                       "measured, BUGS.md nd100 D45)");
            return 0;
        }
        insn(em, "sax %d", (int)x);
        return 1;
    }
    /* two dimensions: "first * length + second" into A as for an INTEGER element (DM1 604-610),
     * then MPY * 3 (RQ03: LDA I i ; SHA 2 ; ADD I j ; MPY * 3) */
    if ((!is_simple(em, el->idx) && index_16(e->b) != NULL) || has_store(el->idx))
    {
        refuse(em, "an element of a REAL array with an index that is worked out (not measured, "
                   "BUGS.md nd100 D45)");
        return 0;
    }
    eval(em, el->idx);
    ref(em, "mpy", constant_word(em, 3));
    if (!keep_in_a)
    {
        insn(em, "copy sa dx");
    }
    return 1;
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
    case IRX_POW:
        return !e->real || e->size != 6 || real_has_store(e->a) || has_store(e->b);
    case IRX_ELEM:
        return !real_is_elem(e) || (index_16(e->b) != NULL ? has_store(index_16(e->b))
                                                           : real_two_dims_store(e->b));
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
    case IRX_DTOF:
        return !r8_dtof_ok(e); /* a REAL8 made a REAL: 5DCVR (emit100_real8.inc) */
    default:
        return 1;
    }
}

/* 1 if a REAL expression has no call and no store in it. */
static int real_no_call(const ir_expr *e)
{
    if (e == NULL || e->kind == IRX_CALL || e->kind == IRX_POW)
    {
        return 0; /* ** is a call of the library as well */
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
    case IRX_DTOF:
        return r8_dtof_ok(e) && !r8_has_call(e->a);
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
    else if (strcmp(op, "stf ,x i") == 0)
    {
        /* a store into an element changes no register: T,A,D still holds what it held (RQ01: `g
         * =: ra(1)` is LDF I g ; SAX 3 ; STF ,X I ra, and `g + h` behind it is only FAD I h) */
        em->f_var = em->f_before;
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
    else if (starts(op, "sax ") || strcmp(op, "ldx ,b") == 0 || starts(op, "ldx ,b "))
    {
        em->f_var = em->f_before; /* SAX and LDX change X alone (RQ01) */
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
    if (x->kind == IRX_ELEM)
    {
        elem el;
        if (real_elem_prep(em, x, &el, 0))
        {
            elem_op(em, op, &el); /* SAX 3 ; FAD ,X I ra (RH03) */
        }
        return;
    }
    if (x->kind == IRX_LOCAL)
    {
        insn(em, "%s ,b %d", op, frame_at(em, x->value));
        return;
    }
    check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
    ref(em, opi, address_of_x(em, x));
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

/* Two elements of REAL arrays, both with an index that is worked out: both indexes first, each
 * waiting in a word, then the loads (RQ01): `ra(n) * ra(m)` is LDA I n ; MPY * 3 ; STA ,B t1 ;
 * LDA I m ; MPY * 3 ; STA ,B t2 ; LDX ,B t1 ; LDF ,X I ra ; LDX ,B t2 ; FMU ,X I ra. Returns 1
 * when it did them. */
static int real_two_elems(emitter *em, const char *op, const ir_expr *a, const ir_expr *b)
{
    int32_t k;
    elem ea;
    elem eb;
    int t1;
    int t2;
    if (!real_is_elem(a) || !real_is_elem(b) || real_elem_const(a, &k) || real_elem_const(b, &k))
    {
        return 0;
    }
    if (real_elem_prep(em, a, &ea, 1))
    {
        t1 = temp_get(em);
        insn(em, "sta ,b %d", t1);
        if (real_elem_prep(em, b, &eb, 1))
        {
            t2 = temp_get(em);
            insn(em, "sta ,b %d", t2);
            insn(em, "ldx ,b %d", t1);
            elem_op(em, "ldf", &ea);
            insn(em, "ldx ,b %d", t2);
            temp_put(em);
            temp_put(em);
            elem_op(em, op, &eb);
        }
    }
    return 1;
}

/* An element with a constant index on the left and one with an index that is worked out on the
 * right, both of a REAL ARRAY reached through a frame word: the worked-out index first,
 * waiting in a word, then the left element, then the right (RQ05 501-507: `v(1) + v(n)` is
 * LDA I n ; MPY * 3 ; STA ,B t ; SAX 3 ; LDF ,X I ,B -172 ; LDX ,B t ; FAD ,X I ,B -172; RQ07
 * `v(0) + v(m)`; RQ06 `la(1) + la(n)` of an array declared in a routine). The same for * - /
 * (RQ11 `v(1) * v(n)`, `v(1) - v(n)`, `v(1) / v(n)`) and in an array of the module (RQ12
 * `ra(1) + ra(n)`, `ra(1) * ra(n)`: SAX 3 ; LDF ,X I ra ; LDX ,B t ; FAD ,X I ra).
 * Two arrays of the module are the same, each element through its own array (RQ19 541-547
 * `ra(1) + rb(n)`: LDA I n ; MPY * 3 ; STA ,B -172 ; SAX 3 ; LDF ,X I ra ; LDX ,B -172 ;
 * FAD ,X I rb).
 * LIMIT: measured with both elements of the same array of one dimension, or of two arrays of
 * the module of one dimension; two other arrays or two dimensions are refused. Returns 1 when
 * it did it (or refused). */
static int real_const_and_worked(emitter *em, const char *op, const ir_expr *a, const ir_expr *b)
{
    int32_t k;
    elem ea;
    elem eb;
    int t;
    if (!real_is_elem(a) || !real_is_elem(b) || !real_elem_const(a, &k) ||
        real_elem_const(b, &k))
    {
        return 0;
    }
    if (index_16(a->b) == NULL || index_16(b->b) == NULL ||
        !((a->a->kind == b->a->kind && a->a->var == b->a->var && a->a->value == b->a->value) ||
          (a->a->kind == IRX_VAR && b->a->kind == IRX_VAR)))
    {
        refuse(em, "an element of a REAL array with a constant index beside one with an index "
                   "that is worked out, of two arrays or of two dimensions (not measured, "
                   "BUGS.md nd100 D45)");
        return 1;
    }
    if (real_elem_prep(em, b, &eb, 1))
    {
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        if (real_elem_prep(em, a, &ea, 0))
        {
            elem_op(em, "ldf", &ea);
            insn(em, "ldx ,b %d", t);
            elem_op(em, op, &eb);
        }
        temp_put(em);
    }
    return 1;
}

/* a op b for + and *: the instruction `op` is "fad" or "fmu". */
static void real_commutative(emitter *em, const char *op, const ir_expr *a, const ir_expr *b)
{
    if (real_two_elems(em, op, a, b))
    {
        return;
    }
    if (real_const_and_worked(em, op, a, b))
    {
        return;
    }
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
        if (real_is_place(b) && real_is_mem(a) && em->f_var != NULL &&
            em->f_var == real_name(em, b) && (!real_is_place(a) || em->f_var != real_name(em, a)))
        {
            /* RF03 517: T,A,D holds b, the operands change places; also for a literal (RK01
             * `1.5 + g` behind `.. =: g`) and an element (RQ01 `ra(1) + h`: SAX 3 ; FAD ,X I) */
            real_op(em, op, a);
            return;
        }
        if (real_is_elem(b) && (real_is_place(a) || real_is_lit(a)))
        {
            /* RQ01: `h + ra(1)` is SAX 3 ; LDF ,X I ra ; FAD I h: the element first */
            real_eval(em, b);
            real_op(em, op, a);
            return;
        }
        real_eval(em, a);
        real_op(em, op, b);
        return;
    }
    if (real_is_mem(a))
    {
        if (real_is_elem(a))
        {
            refuse(em, "an element of a REAL array beside a value that is worked out (not "
                       "measured, BUGS.md nd100 D45)");
            return;
        }
        real_eval(em, b); /* RF06 514-517: s * t, then FAD r */
        real_op(em, op, a);
        return;
    }
    if (real_is_elem(a) || real_is_elem(b))
    {
        refuse(em, "two elements of a REAL array, or one beside a value that is worked out, in "
                   "this place (not measured, BUGS.md nd100 D45)");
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
    if (real_two_elems(em, op, a, b))
    {
        return;
    }
    if (real_const_and_worked(em, op, a, b))
    {
        return; /* RQ11 `v(1) - v(n)`, `v(1) / v(n)` */
    }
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
        em->f_var == real_name(em, b) && (!real_is_place(a) || em->f_var != real_name(em, a)))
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
    if (real_is_elem(b) && (real_is_place(a) || real_is_lit(a)))
    {
        /* RQ01: `g < ra(n)` (the difference g - ra(n)): the index is worked out first and waits
         * in a word, a is loaded, X is loaded from the word and the operation takes the element:
         * LDA I n ; MPY * 3 ; STA ,B t ; LDF I g ; LDX ,B t ; FSB ,X I ra */
        elem el;
        int t;
        if (!real_elem_prep(em, b, &el, 1))
        {
            return;
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        real_eval(em, a);
        insn(em, "ldx ,b %d", t);
        temp_put(em);
        elem_op(em, op, &el);
        return;
    }
    if (real_is_elem(a) || real_is_elem(b))
    {
        refuse(em, "an element of a REAL array in a - or / beside a value that is worked out "
                   "(not measured, BUGS.md nd100 D45)");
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

/* The exponent of ** that was measured: a 16-bit constant, a data-element or a local, or one of
 * them plus or minus a constant (RP01: 2, n, 0, n + 1). */
static int real_pow_exponent_ok(const emitter *em, const ir_expr *b)
{
    int32_t v;
    if (is_simple(em, b) || (is_const(b, &v) && b->size == 2))
    {
        return 1;
    }
    return (b->kind == IRX_ADD || b->kind == IRX_SUB) && b->size == 2 && is_simple(em, b->a) &&
           is_const(b->b, &v);
}

/* The four words the compiler made for a REAL literal (the OUTPUT form, RM06) copied from the
 * list into a new slot of four words with two LDD: LDD * w ; STD ,B d ; LDD * w+2 ; STD ,B d+2
 * (RM63 513-516; a literal beside a ** in a relation, RP22 526-531). Returns d, 0 refused. */
static int lit_to_slot(emitter *em, const ir_expr *lit)
{
    char w[4][28];
    int k;
    int pool;
    int d;
    size_t first;

    if (!lit->has_wide)
    {
        refuse(em, "a REAL literal outside the range derived in the four-word form (BUGS.md "
                   "nd100 D45)");
        return 0;
    }
    for (k = 0; k < 4; k++)
    {
        check_fit(em, snprintf(w[k], sizeof w[k], "%u", (unsigned)lit->wide[k]), sizeof w[k]);
    }
    pool = content_of4(em, w[0], w[1], w[2], w[3]);
    d = slot_get(em, 4);
    ref(em, "ldd", pool);
    first = em->nitems - 1;
    insn(em, "std ,b %d", d);
    ref(em, "ldd", pool);
    em->items[em->nitems - 1].share = (int)first + 1;
    em->items[em->nitems - 1].half = 2;
    insn(em, "std ,b %d", d + 2);
    return d;
}

/*
 * A REAL literal as the base of ** (RM63): no 5RCVD; the exponent is stored first, then the
 * literal goes to a new slot (lit_to_slot):
 *     SAA k ; LDX ,B -176 ; STA ,X 6 ; LDD * w ; STD ,B d ; LDD * w+2 ; STD ,B d+2
 * (RM63 510-516 `2.0 ** 3`, 553-561 `1.5 ** 2 + h`). An exponent that is a data-element of the
 * module is the same with LDA I n in place of SAA k (RM65 510-516 `2.0 ** n`, 553-561
 * `1.5 ** n + h`). The exponent 0 is LDX ,B -176 ; STZ ,X 6, not folded (RM66 500-501
 * `2.0 ** 0`). A local and a worked-out exponent are worked out into A as for a base that is
 * a data-element (RM67 465-470 `2.0 ** k`: SAA 3 ; STA ,B -172 left k in A, no load; RM68
 * 501-505 `2.0 ** (n + 1)`: SAA 2 ; STA I n ; AAA 1). Returns the slot, 0 refused.
 * LIMIT: the exponent forms of real_pow_exponent_ok.
 */
static int pow_lit_base(emitter *em, const ir_expr *e)
{
    int32_t v;
    int zero = is_const(e->b, &v) && v == 0;

    if (!e->a->has_wide || !real_pow_exponent_ok(em, e->b))
    {
        refuse(em, "** on a REAL literal with this exponent or a literal outside the range "
                   "derived (not measured, BUGS.md nd100 D45)");
        return 0;
    }
    pow_exponent(em, e->b, 0, zero);
    return lit_to_slot(em, e->a);
}

/*
 * g ** n (RP01, RP05; the library does it in the four-word form of OUTPUT):
 *     LDF I g ; JPL I 5RCVD ; JPL I 5ERET ; COPY SA DX ; LDF ,X 0 ; STF ,B t ; LDA ,X 3 ;
 *     STA ,B t+3 ; SAA 2 ; LDX ,B -176 ; STA ,X 6 ; COPY SB DA ; AAA t ; JPL I 5DXI ; JPL I 5ERET
 *     JPL I 5DCVR ; JPL I 5ERET                                  (the value is in T,A,D)
 * The exponent is worked out into A after the four words are copied (n is LDA I n, n + 1 is LDA
 * I n ; AAA 1), except the constant 0, which is stored first: LDX ,B -176 ; STZ ,X 6 ; COPY SA
 * DX ; ... (the STZ does not need A, which holds the address from 5RCVD).
 * LIMIT: a base that is a REAL expression without a call, a 16-bit exponent of the forms above;
 * inside an argument of a call (FREES moved) it is refused.
 */
static void real_pow(emitter *em, const ir_expr *e)
{
    int32_t v;
    int d;
    int zero = is_const(e->b, &v) && v == 0;
    int whole = em->pow_ok;
    em->pow_ok = 0;
    /* RP05: in `(h + 1.0) ** 2 * h` the result of 5DXI stays in the four-word form and the
     * product is made there (5RCVD of h, then the double routines): only a ** that is the
     * whole value stored ends with 5DCVR as built here */
    if (!whole || em->block_at > X_PARAM || !real_no_call(e->a) ||
        !real_pow_exponent_ok(em, e->b))
    {
        refuse(em, "** on a REAL here (not the whole value stored, an argument of a call, a call "
                   "in the base, or an exponent not measured, BUGS.md nd100 D45)");
        return;
    }
    if (real_is_lit(e->a))
    {
        d = pow_lit_base(em, e); /* RM63 */
        if (d == 0)
        {
            return;
        }
        insn(em, "copy sb da");
        insn(em, "aaa %d", d);
        ref(em, "jpl i", library(em, "5DXI"));
        error_exit(em, em->on_force);
        ref(em, "jpl i", library(em, "5DCVR"));
        error_exit(em, em->on_force);
        em->x_frees = 0;
        slot_free(em, d);
        return;
    }
    real_eval(em, e->a);
    ref(em, "jpl i", library(em, "5RCVD"));
    error_exit(em, em->on_force);
    if (zero)
    {
        need_x(em);
        insn(em, "stz ,x %d", X_PARAM);
    }
    d = slot_get(em, 4);
    insn(em, "copy sa dx");
    insn(em, "ldf ,x 0");
    insn(em, "stf ,b %d", d);
    insn(em, "lda ,x 3");
    insn(em, "sta ,b %d", d + 3);
    if (!zero)
    {
        pow_exponent(em, e->b, 0, 0);
    }
    insn(em, "copy sb da");
    insn(em, "aaa %d", d);
    ref(em, "jpl i", library(em, "5DXI"));
    error_exit(em, em->on_force);
    ref(em, "jpl i", library(em, "5DCVR"));
    error_exit(em, em->on_force);
    em->x_frees = 0;
    slot_free(em, d);
}

/* The four words at A (behind 5RCVD or 5DXI) copied into a new slot of four words of the frame
 * (RP06 513-517): COPY SA DX ; LDF ,X 0 ; STF ,B d ; LDA ,X 3 ; STA ,B d+3. Returns d. */
static int wide_to_slot(emitter *em)
{
    int d = slot_get(em, 4);
    insn(em, "copy sa dx");
    insn(em, "ldf ,x 0");
    insn(em, "stf ,b %d", d);
    insn(em, "lda ,x 3");
    insn(em, "sta ,b %d", d + 3);
    em->x_frees = 0;
    return d;
}

/* One operand of a product in the four-word form (RP06), into a new slot: a ** is 5RCVD of the
 * base, the exponent, 5DXI and the result copied (RP06 510-533); any other REAL value is worked
 * out into T,A,D, then 5RCVD and the copy (RP06 534-543). Returns the slot, 0 refused. */
static int wide_operand(emitter *em, const ir_expr *e, int *base)
{
    int d;
    int32_t v;
    if (e->kind == IRX_POW)
    {
        if (!real_no_call(e->a) || !real_pow_exponent_ok(em, e->b) ||
            (is_const(e->b, &v) && v == 0))
        {
            refuse(em, "** on a REAL inside a product with a call in the base or an exponent not "
                       "measured (BUGS.md nd100 D45)");
            return 0;
        }
        if (real_is_lit(e->a))
        {
            d = pow_lit_base(em, e); /* RM63: the exponent is already stored */
            if (d == 0)
            {
                return 0;
            }
            *base = d;
        }
        else
        {
            real_eval(em, e->a);
            ref(em, "jpl i", library(em, "5RCVD"));
            error_exit(em, em->on_force);
            d = wide_to_slot(em);
            /* the base slot is given back with the others at the end of the product (RP06:
             * the result goes to the next slot, -166, not into the base slot) */
            *base = d;
            pow_exponent(em, e->b, 0, 0);
        }
        insn(em, "copy sb da");
        insn(em, "aaa %d", d);
        ref(em, "jpl i", library(em, "5DXI"));
        error_exit(em, em->on_force);
        return em->why ? 0 : wide_to_slot(em);
    }
    real_eval(em, e);
    ref(em, "jpl i", library(em, "5RCVD"));
    error_exit(em, em->on_force);
    return em->why ? 0 : wide_to_slot(em);
}

/* The slots of one operation in the four-word form, given back together at its end. */
typedef struct
{
    int slot[16];
    int n;
} wide_slots;

static void wide_keep(emitter *em, wide_slots *ws, int d)
{
    if (ws->n >= (int)(sizeof ws->slot / sizeof ws->slot[0]))
    {
        refuse(em, "more than 16 slots in one REAL operation in the four-word form");
        return;
    }
    ws->slot[ws->n++] = d;
}

static int real_is_wide(const ir_expr *e);

/* The operation e in the four-word form, up to and with the call of lib: the address of the
 * four words of the result is in A. A left operand that is itself such an operation is worked
 * out first the same way and its result copied into a new slot (RP12 `(h ** 2 + h) * h`: the
 * slots -172 base and -166 result of h ** 2, -162 for h, 5DADD, -156 for the sum, -152 for h,
 * 5DMUL). Returns 0 when refused. */
static int wide_part(emitter *em, const ir_expr *e, wide_slots *ws)
{
    int l;
    int r;
    int base = 0;
    const char *lib = e->kind == IRX_ADD   ? "5DADD"
                      : e->kind == IRX_SUB ? "5DSUB"
                      : e->kind == IRX_MUL ? "5DMUL"
                                           : "5DDIV";
    if ((e->a->kind != IRX_POW && !real_is_wide(e->a) && !real_no_call(e->a)) ||
        (e->b->kind != IRX_POW && !real_is_wide(e->b) && !real_no_call(e->b)) ||
        (real_is_wide(e->b) && !real_is_place(e->a)))
    {
        refuse(em, "** on a REAL inside an expression here (a call beside it, or an operation "
                   "with a ** as the right operand: not measured, BUGS.md nd100 D45)");
        return 0;
    }
    if (real_is_wide(e->a))
    {
        if (!wide_part(em, e->a, ws))
        {
            return 0;
        }
        l = wide_to_slot(em);
    }
    else
    {
        l = wide_operand(em, e->a, &base);
        if (base != 0)
        {
            wide_keep(em, ws, base);
        }
    }
    if (em->why || l == 0)
    {
        return 0;
    }
    wide_keep(em, ws, l);
    base = 0;
    if (real_is_wide(e->b))
    {
        /* RP21 `h * (h ** 2 + h)`: the left data-element goes to its slot first (-172), then
         * the right operation is worked out the same way (-166 base, -162 result of h ** 2,
         * -156 for h, 5DADD) and its result copied into a new slot (-152); 5DMUL. Only a
         * data-element as the left operand is measured. */
        if (!wide_part(em, e->b, ws))
        {
            return 0;
        }
        r = wide_to_slot(em);
    }
    else
    {
        r = wide_operand(em, e->b, &base);
    }
    if (base != 0)
    {
        wide_keep(em, ws, base);
    }
    if (em->why || r == 0)
    {
        return 0;
    }
    wide_keep(em, ws, r);
    insn(em, "copy sb da");
    insn(em, "aaa %d", r);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM);
    insn(em, "copy sb da");
    insn(em, "aaa %d", l);
    ref(em, "jpl i", library(em, lib));
    error_exit(em, em->on_force);
    return em->why ? 0 : 1;
}

/*
 * A product, sum, difference or quotient with a ** on one side or on both (RP06, RP08 to RP11;
 * real-compiler-faults.md 2.32): PLANC-100 F does not turn the result of 5DXI back into a REAL
 * but works out the operation in the four-word form. Each operand, left first, goes into a slot
 * of four words (wide_operand: a ** takes a slot for its base and one for its result); then
 *     COPY SB DA ; AAA right ; LDX ,B -176 ; STA ,X 6 ; COPY SB DA ; AAA left ; JPL I lib ;
 *     JPL I 5ERET ; JPL I 5DCVR ; JPL I 5ERET                     (the value is in T,A,D)
 * with lib 5DMUL for * (RP06 510-556, 575-645), 5DADD for + (RP08 504-555: `h ** 2 + h` and
 * `h + h ** 2`), 5DSUB for - (RP09), 5DDIV for / (RP10), and two ** (RP11 504-571: the slots
 * -172 base and -166 result of the left, -162 and -156 of the right). The slots are given back
 * at the end, none is used twice inside the operation. A left operand that is itself such an
 * operation stays in the four-word form (RP12, wide_part).
 * LIMIT: only as the whole value stored (em->wide_ok); such an operation as the right operand,
 * and inside an argument of a call, refused.
 */
static void real_wide_op(emitter *em, const ir_expr *e)
{
    wide_slots ws;
    int i;
    int whole = em->wide_ok;
    em->wide_ok = 0;
    ws.n = 0;
    if (!whole || em->block_at > X_PARAM)
    {
        refuse(em, "** on a REAL inside an expression here (not the whole value stored: not "
                   "measured, BUGS.md nd100 D45)");
        return;
    }
    if (wide_part(em, e, &ws))
    {
        ref(em, "jpl i", library(em, "5DCVR"));
        error_exit(em, em->on_force);
        em->x_frees = 0;
    }
    for (i = 0; i < ws.n; i++)
    {
        slot_free(em, ws.slot[i]);
    }
}

/* 1 if e is + - * / with a ** as one of its two operands, or with such an operation as one of
 * its operands (real_wide_op; left RP12, right RP21). */
static int real_is_wide(const ir_expr *e)
{
    return (e->kind == IRX_ADD || e->kind == IRX_SUB || e->kind == IRX_MUL ||
            e->kind == IRX_DIV) &&
           (e->a->kind == IRX_POW || e->b->kind == IRX_POW || real_is_wide(e->a) ||
            real_is_wide(e->b));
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
    case IRX_ELEM:
        real_op(em, "ldf", e); /* SAX 3 ; LDF ,X I ra, or LDA I n ; MPY * 3 ; COPY SA DX ; LDF ,X I
                                * ra (RH03) */
        break;
    case IRX_CALL:
        call_routine(em, e, 1); /* the value comes back in T,A,D (RH02) */
        break;
    case IRX_POW:
        real_pow(em, e);
        break;
    case IRX_VAR:
    case IRX_LOCAL:
        if (em->f_var == NULL || em->f_var != real_name(em, e))
        {
            real_op(em, "ldf", e);
        }
        break;
    case IRX_ADD:
        if (real_is_wide(e))
        {
            real_wide_op(em, e); /* RP08: the sum in the four-word form */
            break;
        }
        real_commutative(em, "fad", e->a, e->b);
        break;
    case IRX_MUL:
        if (real_is_wide(e))
        {
            real_wide_op(em, e); /* RP06: the product in the four-word form */
            break;
        }
        real_commutative(em, "fmu", e->a, e->b);
        break;
    case IRX_SUB:
    case IRX_DIV:
        if (real_is_wide(e))
        {
            /* RP09, RP10: the difference and the quotient in the four-word form */
            real_wide_op(em, e);
            break;
        }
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
    case IRX_DTOF:
        r8_dtof(em, e); /* emit100_real8.inc: the address of the four words, 5DCVR (RD90) */
        break;
    default:
        refuse(em, "this kind of REAL value");
    }
}

/* A REAL stored into a data-element, used as a statement or as a value (the value stays in
 * T,A,D). */
static void real_store_elem(emitter *em, const ir_expr *st)
{
    int32_t k;
    elem el;
    if (st->a->kind == IRX_STORE)
    {
        refuse(em, "a REAL stored into an element and another place (not measured, BUGS.md "
                   "nd100 D45)");
        return;
    }
    if (real_elem_const(st->b, &k))
    {
        /* the value first, then the index: `n CONVERT REAL =: ra(1)` is LDA I n ; NLZ 20 ;
         * SAX 3 ; STF ,X I ra (RH03) */
        real_eval(em, st->a);
        if (real_elem_prep(em, st->b, &el, 0))
        {
            elem_op(em, "stf", &el);
        }
        return;
    }
    {
        const ir_expr *v = st->a;
        int t;
        elem el2;
        if (real_is_place(v) ||
            (real_is_lit(v) && st->b->a->kind == IRX_DESC && index_16(st->b->b) == NULL))
        {
            /* a variable index is worked out first and waits: `g =: ra(n)` is LDA I n ; MPY * 3
             * ; STA ,B t ; LDF I g ; LDX ,B t ; STF ,X I ra (RH03). A literal the same with LDF
             * * w, measured for two dimensions through a frame word only: `2.5 =: v(2,1)` of a
             * REAL ARRAY ARRAY parameter is LDA ,B -167 ; SHA 1 ; AAA 1 ; MPY * 3 ; STA ,B t ;
             * LDF * w ; LDX ,B t ; STF ,X I ,B -172 (tests/oracle100 RQ16) */
            if (!real_elem_prep(em, st->b, &el, 1))
            {
                return;
            }
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            real_eval(em, v);
            insn(em, "ldx ,b %d", t);
            temp_put(em);
            elem_op(em, "stf", &el);
        }
        else if (real_is_elem(v) && !real_elem_const(v, &k))
        {
            /* both indexes first, each waits: `ra(m) =: ra(n)` is LDA I m ; MPY * 3 ; STA ,B t1
             * ; LDA I n ; MPY * 3 ; STA ,B t2 ; LDX ,B t1 ; LDF ,X I ra ; LDX ,B t2 ; STF ,X I ra
             * (RQ01) */
            int t2;
            if (!real_elem_prep(em, v, &el2, 1))
            {
                return;
            }
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            if (!real_elem_prep(em, st->b, &el, 1))
            {
                return;
            }
            t2 = temp_get(em);
            insn(em, "sta ,b %d", t2);
            insn(em, "ldx ,b %d", t);
            elem_op(em, "ldf", &el2);
            insn(em, "ldx ,b %d", t2);
            temp_put(em);
            temp_put(em);
            elem_op(em, "stf", &el);
        }
        else if (!real_is_mem(v) && !real_is_elem(v) && v->kind != IRX_CALL)
        {
            /* a value that is worked out is worked out first and waits in three words: `g + h =:
             * ra(n)` is LDF I g ; FAD I h ; STF ,B t ; LDA I n ; MPY * 3 ; STA ,B u ; LDF ,B t ;
             * LDX ,B u ; STF ,X I ra (RQ01) */
            int d = real_wait(em, v);
            if (!real_elem_prep(em, st->b, &el, 1))
            {
                return;
            }
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            insn(em, "ldf ,b %d", d);
            insn(em, "ldx ,b %d", t);
            temp_put(em);
            slot_free(em, d);
            elem_op(em, "stf", &el);
        }
        else
        {
            refuse(em, "a REAL stored into an element with a variable index from this kind of "
                       "value (not measured, BUGS.md nd100 D45)");
        }
    }
}

static void real_store(emitter *em, const ir_expr *st)
{
    if (real_is_elem(st->b))
    {
        real_store_elem(em, st);
        return;
    }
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
        em->pow_ok = st->a->kind == IRX_POW;
        em->wide_ok = real_is_wide(st->a);
        real_eval(em, st->a);
        em->pow_ok = 0;
        em->wide_ok = 0;
    }
    real_op(em, "stf", st->b);
}

/* A relation with a ** of a REAL on one side and a REAL data-element on the other (RP14 to
 * RP20): both sides go to the four-word form, the left first (wide_operand: a ** takes a slot
 * for its base and one for its result), then
 *     COPY SB DA ; AAA right ; LDX ,B -176 ; STA ,X 6 ; COPY SB DA ; AAA left ; JPL I 5DCMP ;
 *     JPL I 5ERET
 * and the test on A as for a comparison with 0 (cond_skip_zero): JAF for = (RP15), JAZ for ><
 * (RP16), JAP for < (RP17, and RP20 `g < h ** 2`: g -172, base -166, result -162), JAN for >=
 * (RP19), SKP LST SA ; JMP for > (RP14 522-557), SKP GRE SA ; JMP for <= (RP18).
 * A ** on both sides is the same, each ** a slot for its base and one for its result (RP23
 * 504-567 `h ** 2 < g ** 2`: -172, -166, then -162, -156).
 * A literal on the other side is copied into its slot with two LDD (lit_to_slot) only where its
 * address is wanted, after the ** is worked out: on the right just before COPY SB DA ; AAA right
 * (RP22 526-541 `h ** 2 > 2.0`: base -172, result -166, literal -162); on the left after the
 * address of the right is stored, COPY SB DA ; AAA right ; LDX ,B -176 ; STA ,X 6 ; LDD * w ;
 * STD ,B d ; LDD * w+2 ; STD ,B d+2 ; COPY SB DA ; AAA d ; JPL I 5DCMP (RP22 567-623
 * `3.0 < h ** 2`).
 * On the right of a ** a value that is worked out goes to the four-word form as a data-element
 * does: worked out into T,A,D, then 5RCVD and its slot (RP29 555-565 `h ** 2 > ra(1)`: SAX 3 ;
 * LDF ,X I ra ; JPL I 5RCVD ...; RP30 555-565 `h ** 2 > g + h`: LDF I g ; FAD I h ; JPL I
 * 5RCVD ...), the rest as RP14.
 * LIMIT: a data-element, a literal or a ** on the other side; on the right of the ** also an
 * element of a REAL array with a constant index and the sum of two data-elements; any other
 * value beside the ** is not measured. */
static void real_pow_relation(emitter *em, const ir_expr *e, ir_cmp stay, int l)
{
    wide_slots ws;
    int i;
    int base = 0;
    int left = 0;
    int right = 0;
    int32_t k;
    const ir_expr *other = e->a->kind == IRX_POW ? e->b : e->a;
    int right_worked = other == e->b &&
                       ((real_is_elem(other) && other->a->kind != IRX_DESC &&
                         real_elem_const(other, &k) && index_16(other->b) != NULL) ||
                        (other->kind == IRX_ADD && other->real && real_is_place(other->a) &&
                         real_is_place(other->b)));
    ws.n = 0;
    if ((!real_is_place(other) && !real_is_lit(other) && other->kind != IRX_POW &&
         !right_worked) ||
        em->block_at > X_PARAM)
    {
        refuse(em, "** on a REAL in a relation beside this kind of value (not measured, BUGS.md "
                   "nd100 D45)");
        return;
    }
    if (real_is_lit(e->a))
    {
        /* RP22 `3.0 < h ** 2`: the ** first, its address stored, then the literal */
        right = wide_operand(em, e->b, &base);
        if (base != 0)
        {
            wide_keep(em, &ws, base);
        }
        if (right != 0 && !em->why)
        {
            wide_keep(em, &ws, right);
            insn(em, "copy sb da");
            insn(em, "aaa %d", right);
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM);
            left = lit_to_slot(em, e->a);
            if (left != 0)
            {
                wide_keep(em, &ws, left);
                insn(em, "copy sb da");
                insn(em, "aaa %d", left);
            }
        }
    }
    else
    {
        left = wide_operand(em, e->a, &base);
        if (base != 0)
        {
            wide_keep(em, &ws, base);
        }
        if (left != 0)
        {
            wide_keep(em, &ws, left);
            base = 0;
            if (em->why)
            {
                right = 0;
            }
            else if (real_is_lit(e->b))
            {
                right = lit_to_slot(em, e->b); /* RP22 `h ** 2 > 2.0` */
            }
            else
            {
                right = wide_operand(em, e->b, &base);
            }
            if (base != 0)
            {
                wide_keep(em, &ws, base);
            }
            if (right != 0)
            {
                wide_keep(em, &ws, right);
            }
        }
        if (!em->why && left != 0 && right != 0)
        {
            insn(em, "copy sb da");
            insn(em, "aaa %d", right);
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM);
            insn(em, "copy sb da");
            insn(em, "aaa %d", left);
        }
    }
    if (!em->why && left != 0 && right != 0)
    {
        ref(em, "jpl i", library(em, "5DCMP"));
        error_exit(em, em->on_force);
        em->x_frees = 0;
        cond_skip_zero(em, stay, l);
    }
    for (i = 0; i < ws.n; i++)
    {
        slot_free(em, ws.slot[i]);
    }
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
    if (real_is_lit(e->b) && real_lit_zero(e->b) && real_is_elem(e->a))
    {
        /* RQ02: the sign word of the element is loaded into A. A constant index: SAX 3 ; LDA ,X
         * I ra. An index that is worked out waits in a word: LDA I n ; MPY * 3 ; STA ,B t ; LDX
         * ,B t ; LDA ,X I ra. Then the skip or jump on A. */
        int32_t k;
        elem el;
        if (real_elem_const(e->a, &k))
        {
            if (real_elem_prep(em, e->a, &el, 0))
            {
                elem_op(em, "lda", &el);
            }
        }
        else if (real_elem_prep(em, e->a, &el, 1))
        {
            int t = temp_get(em);
            insn(em, "sta ,b %d", t);
            insn(em, "ldx ,b %d", t);
            temp_put(em);
            elem_op(em, "lda", &el);
        }
        if (!em->why)
        {
            cond_skip_zero(em, stay, l);
        }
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
                ref(em, "lda i", address_of_x(em, e->a));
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
    if (e->a->kind == IRX_POW || e->b->kind == IRX_POW)
    {
        real_pow_relation(em, e, stay, l);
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
        /* RM06: the compiler makes the four words of 5RCVD itself and copies them from the
         * list with two LDD; nothing is called before 5UTRE */
        char w[4][28];
        int k;
        int pool;
        size_t first;

        if (!s->e2->has_wide)
        {
            refuse(em, "OUTPUT of a REAL literal outside the range derived (BUGS.md nd100 D45)");
            return;
        }
        for (k = 0; k < 4; k++)
        {
            check_fit(em, snprintf(w[k], sizeof w[k], "%u", (unsigned)s->e2->wide[k]), sizeof w[k]);
        }
        pool = content_of4(em, w[0], w[1], w[2], w[3]);
        d = slot_get(em, 4);
        ref(em, "ldd", pool);
        first = em->nitems - 1;
        insn(em, "std ,b %d", d);
        ref(em, "ldd", pool);
        em->items[em->nitems - 1].share = (int)first + 1;
        em->items[em->nitems - 1].half = 2;
        insn(em, "std ,b %d", d + 2);
        insn(em, "copy sb da");
        insn(em, "aaa %d", d);
        need_x(em);
        insn(em, "sta ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTRE"));
        error_exit(em, s->handler);
        slot_free(em, d);
        return;
    }
    if (s->e2->kind == IRX_POW)
    {
        /* RP13 `OUTPUT(1,'F8.3',h ** 2)`: no 5DCVR, the result of 5DXI goes to 5UTRE as it is.
         * The base goes to a slot by 5RCVD; FREES is moved past the device and the format
         * (AAA 12) while the exponent is stored and 5DXI called, and moved back after:
         *     LDF I h ; JPL I 5RCVD ; JPL I 5ERET ; COPY SA DX ; LDF ,X 0 ; STF ,B d ;
         *     LDA ,X 3 ; STA ,B d+3 ; LDA ,B -176 ; AAA 12 ; STA ,B -176 ; SAA 2 ;
         *     LDX ,B -176 ; STA ,X 6 ; COPY SB DA ; AAA d ; JPL I 5DXI ; JPL I 5ERET ;
         *     (the result to a slot r) ; LDA ,B -176 ; AAA -12 ; STA ,B -176 ;
         *     COPY SB DA ; AAA r ; LDX ,B -176 ; STA ,X 12 ; JPL I 5UTRE (RP13 517-556)
         * An exponent that is a data-element of the module is LDA I n in place of SAA k
         * (RP24 527 `h ** n`); a base that is worked out is worked out into T,A,D before
         * 5RCVD, as for a stored ** (RP25 500-512 `(h + 1.0) ** 2`: LDF I h ; FAD * lit).
         * An exponent that is an INTEGER local is LDA ,B k after the move of FREES (RP26
         * 510 `h ** k`), n + 1 is LDA I n ; AAA 1 (RP28 527-530 `h ** (n + 1)`).
         * A literal base: no 5RCVD; FREES moved first, then the exponent and the literal's
         * four words as pow_lit_base makes them (RP27 507-522 `2.0 ** n`: COPY SX DA ;
         * AAA 12 ; STA ,B -176 ; LDA I n ; LDX ,B -176 ; STA ,X 6 ; LDD * w ; STD ,B d ;
         * LDD * w+2 ; STD ,B d+2 ; COPY SB DA ; AAA d ; JPL I 5DXI), the rest as above.
         * The other exponents of a literal base are put into A the same way after the move
         * of FREES: a local LDA ,B k (RP33 475 `2.0 ** k`), n + 1 LDA I n ; AAA 1 (RP34
         * 512-513 `2.0 ** (n + 1)`), a constant SAA k (RP35 507 `2.0 ** 3`).
         * The exponent 0 is stored with STZ after the move of FREES, X taken from A, which
         * holds FREES (need_x): COPY SA DX ; STZ ,X 6 (RP36 507-510 `2.0 ** 0`, a literal
         * base; RP37 524-525 `h ** 0`, after the copy of the four words of 5RCVD). It is
         * not folded: 5DXI is called as for any other exponent.
         * A call in the base is made with FREES moved past the device and the format, as
         * any call in the value of OUTPUT (block_at): COPY SX DA ; AAA 12 ; STA ,B -176 ;
         * LDF * lit ; LDX ,B -176 ; STF ,X 6 ; JPL I dbl ; (the result to a slot, FREES
         * moved back, the result loaded again) ; JPL I 5RCVD ... (RP38 514-531
         * `dbl(1.5) ** 2`), the rest as for any other base.
         * LIMIT: an exponent that is a constant, a 16-bit data-element of the module, a 16-bit
         * local, or a data-element of the module plus or minus a constant; any other
         * exponent is refused. A call in the base was measured with a call of one REAL
         * argument as the whole base only (RP38); a call inside a worked-out base is refused. */
        int32_t v;
        int r;
        const ir_expr *b = s->e2->b;
        int lit = real_is_lit(s->e2->a);
        if ((!real_no_call(s->e2->a) && s->e2->a->kind != IRX_CALL) || b->size != 2 ||
            !(is_const(b, &v) || is_global(em, b) ||
              (b->kind == IRX_LOCAL && is_simple(em, b) && !b->addr_slot && !b->in_record) ||
              ((b->kind == IRX_ADD || b->kind == IRX_SUB) && is_global(em, b->a) &&
               b->a->size == 2 && is_const(b->b, &v))) ||
            (lit && !s->e2->a->has_wide))
        {
            refuse(em, "OUTPUT of a REAL ** with this base or exponent (not measured, BUGS.md "
                       "nd100 D45)");
            return;
        }
        if (lit)
        {
            frees_add(em, X_PARAM + 4);
            d = pow_lit_base(em, s->e2); /* RP27 */
            if (d == 0)
            {
                return;
            }
        }
        else
        {
            em->block_at = X_PARAM + 4; /* RP38: a call in the base */
            real_eval(em, s->e2->a);
            em->block_at = 0;
            ref(em, "jpl i", library(em, "5RCVD"));
            error_exit(em, s->handler);
            d = wide_to_slot(em);
            frees_add(em, X_PARAM + 4);
            pow_exponent(em, b, 0, is_const(b, &v) && v == 0); /* RP37: 0 is STZ */
        }
        insn(em, "copy sb da");
        insn(em, "aaa %d", d);
        ref(em, "jpl i", library(em, "5DXI"));
        error_exit(em, s->handler);
        r = wide_to_slot(em);
        frees_add(em, -(X_PARAM + 4));
        insn(em, "copy sb da");
        insn(em, "aaa %d", r);
        need_x(em);
        insn(em, "sta ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTRE"));
        error_exit(em, s->handler);
        slot_free(em, r);
        slot_free(em, d);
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
