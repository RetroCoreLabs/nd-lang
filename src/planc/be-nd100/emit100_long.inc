/*
 * emit100_long.inc - 32-bit values (INTEGER4, a RANGE that does not fit 16 bits) on the
 * ND-100. Part of emit100.c (included there; it uses that file's lines, lists, eval(),
 * and the records and elements of emit100_rec.inc and emit100_data.inc).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100 LA, LB, LC, LD, LE (measured in round
 * four) and LF, LG, LH, LJ, LK, LN, LQ (round five). "LQ 1077" is the line with address
 * 1077 of LQ.CODE. The catalogue with the listing lines is docs/be-nd100/long-patterns.md
 * ("LP n" below is a section of it).
 *
 * THE MACHINE'S PAIRS. A 32-bit value is two words, the high word first. It is worked on
 * in the register pair A,D (A high, D low); the second operand of an operator stands in
 * the pair L,T (L high, T low). There is no 32-bit add, so "+" is two instructions: RADD
 * ST DD (the low words) and RADD ADC SL DA (the high words and the carry).
 *
 * HOW THE REAL COMPILER TREATS AN OPERAND (LP 8; this is the model the code below is
 * built on, and every row of the tables in the document fits it). Each operand of an
 * operator is first only DESCRIBED, in the order written:
 *     a constant, a data-element, a record component, an element with a constant index
 *                      nothing is written for it yet
 *     an element with an index that has to be worked out
 *                      the index is worked out and doubled into A (LDA I i ; SHA 1)
 *     anything else    it is worked out, and its value stands in A,D
 * Then the operator says which operand goes where (the functions below). Whatever stands
 * in A or in A,D at the moment something else needs A is put into a word (an index: STA
 * ,B t) or two words (a value: STD ,B t) of the stack element FIRST, and taken from there
 * later: long_free_a.
 *
 * WHAT IS REMEMBERED (LP 9): the pair A,D is known to hold a 32-bit data-element after
 * its LDD or STD - one data-element, the last one - and a load of it is then left out. A
 * label, a call, a store through X and every instruction that is not listed in
 * long_regs_insn forget it. Like the register memory of emit100_regs.inc this may only
 * ever leave out a load whose value is already there.
 *
 * NOT BUILT, each refused with its own message (BUGS.md nd100 D20 has the list): a
 * component behind an address that is worked out; an element of a 32-bit array with two
 * dimensions, of an array declared in a routine, or with a constant index outside what
 * SAX holds; division and MOD without sign; relations without sign; ++ and -- as an
 * expression of 32 bits (as a statement: long_incr); a FOR with a 32-bit variable and a
 * limit that is worked out, an element or a component.
 * NOT, shifts, ABS and ** on 32-bit values are in emit100_shift.inc; the copy-back of a
 * WRITE parameter into an element or a component in emit100_back.inc.
 */

/* ---- what is a 32-bit value ----------------------------------------------------------- */

/* 1 and *v if e is a 32-bit constant: a constant, or the minus of one. PLANC-100 F
 * writes "-1 =: c4" as the pair 177777B 177777B (LA 1126-1127) and "b4 <= -3" as SAT -3
 * (LG 1012): the minus is taken at compile time. The value is worked out at the
 * machine's width of 32 bits and wraps there (uint32_t, not the host's int). */
static int long_const(const ir_expr *e, int32_t *v)
{
    if (e == NULL || e->size != 4)
    {
        return 0;
    }
    if (e->kind == IRX_CONST)
    {
        *v = e->value;
        return 1;
    }
    if (e->kind == IRX_NEG && e->a && e->a->kind == IRX_CONST && e->a->size == 4)
    {
        *v = (int32_t)(0u - (uint32_t)e->a->value);
        return 1;
    }
    return 0;
}

/* A 32-bit data-element of the module (an imported one too: the same instructions with a
 * REF group at the word, as for a 16-bit one) or two words of the stack element - a
 * parameter, the value words, a local. A 4-byte IRX_LOCAL with the front end's mark
 * addr_slot is ONE word that holds an address and is none (ir.h). */
static int long_is_place(const ir_expr *e)
{
    if (e == NULL || e->size != 4)
    {
        return 0;
    }
    if (e->kind == IRX_VAR)
    {
        return e->var != NULL && e->value == 0 && !e->var->is_record;
    }
    return e->kind == IRX_LOCAL && !e->addr_slot;
}

/* 1 if e is "++ a4" or "-- a4" of a plain 32-bit place (long_is_place). */
static int long_incr_place(const ir_expr *e)
{
    return e != NULL && (e->kind == IRX_INCR || e->kind == IRX_DECR) && e->size == 4 &&
           long_is_place(e->b);
}

/* The name the pair memory has for a 32-bit place, or NULL: the data-element, or the
 * stand-in for the first of its two words of the frame (emit100_regs.inc, frame_var). A
 * component of a record that is a local has none, as for 16 bits (emit100.c, place_var). */
static const ir_var *long_name(const emitter *em, const ir_expr *e)
{
    if (!long_is_place(e))
    {
        return NULL;
    }
    if (e->kind == IRX_VAR)
    {
        return e->var;
    }
    if (e->in_record || e->value % 2 != 0)
    {
        return NULL;
    }
    return frame_var(em, frame_peek(em, e->value));
}

/* 1 if e is "++ la(k)": an element of a 32-bit array of the module with a constant index
 * from 0 to 63 (the rule at long_gen, tests/oracle100 XI11). */
static int long_incr_elem(const ir_expr *e)
{
    const ir_expr *el = e->b;
    const ir_expr *idx;
    int32_t k;
    if (e->kind != IRX_INCR || el == NULL || el->kind != IRX_ELEM || el->size != 4 ||
        el->a == NULL || el->a->kind != IRX_VAR || el->a->var == NULL || !el->a->var->is_array ||
        el->a->var->external || el->a->var->is_record || el->a->value % 2 != 0)
    {
        return 0;
    }
    idx = index_16(el->b);
    return idx != NULL && is_const(idx, &k) && k >= 0 && k <= 63;
}

/* 1 if e is a VALUE of 32 bits - not an address, which is four bytes in the
 * intermediate form too and one word on the ND-100 (emit100_rec.inc has those) - or the
 * low word of one (IRX_NARROW). What long_eval() takes. */
static int long_is_value(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_NARROW)
    {
        return e->size == 2 && e->a != NULL && e->a->size == 4 && long_is_value(e->a);
    }
    if (e->size != 4)
    {
        return 0;
    }
    switch (e->kind)
    {
    case IRX_CONST:
    case IRX_ELEM:
    case IRX_AT:
    case IRX_NEG:
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_MOD:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
    case IRX_INV:
    case IRX_ABS:
    case IRX_SHIFT:
    case IRX_POW:
        return 1;
    case IRX_VAR:
        return e->var != NULL;
    case IRX_LOCAL:
        return !e->addr_slot;
    case IRX_WIDEN:
        return e->a != NULL && e->a->size == 2;
    case IRX_STORE:
        return e->b != NULL && e->b->size == 4 && e->a != NULL && long_is_value(e->a);
    case IRX_INCR:
    case IRX_DECR:
        return e->b != NULL && (long_is_place(e->b) || long_incr_elem(e));
    case IRX_CALL:
        return e->callee != NULL && e->callee->out_size == 4;
    default:
        return 0;
    }
}

/* 1 if e is a relation between 32-bit values (cond_jump in emit100.c asks). A relation
 * between two 16-bit values that the front end widened is NOT one: as_16() there takes
 * the widening off when both sides have a sign. */
static int long_is_rel(const ir_expr *e)
{
    const ir_expr *a;
    const ir_expr *b;
    int32_t v;
    if (e == NULL || e->kind != IRX_REL || e->a == NULL || e->b == NULL)
    {
        return 0;
    }
    a = e->a;
    b = e->b;
    if (a->size != 4 || b->size != 4 || !long_is_value(a) || !long_is_value(b))
    {
        return 0;
    }
    /* 16 bits on both sides: a widened value with a sign, or a constant that fits */
    if (a->kind == IRX_WIDEN && !a->a->nonneg && !a->a->is_bool &&
        ((b->kind == IRX_WIDEN && !b->a->nonneg && !b->a->is_bool) ||
         (long_const(b, &v) && v >= -32768 && v <= 32767)))
    {
        return 0;
    }
    return 1;
}

/* 1 if there is a store inside the 32-bit value e (has_store in emit100.c asks for the
 * low word of one). A call is none, as there. */
static int long_has_store(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->size == 2)
    {
        return has_store(e);
    }
    switch (e->kind)
    {
    case IRX_CONST:
    case IRX_VAR:
    case IRX_LOCAL:
    case IRX_CALL:
        return 0;
    case IRX_ELEM:
        return has_store(e);
    case IRX_AT:
        return rec_addr_has_store(e->a);
    case IRX_WIDEN:
    case IRX_NEG:
    case IRX_NARROW:
    case IRX_INV:
    case IRX_ABS:
        return long_has_store(e->a);
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_MOD:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
    case IRX_SHIFT:
    case IRX_POW:
        return long_has_store(e->a) || long_has_store(e->b);
    default:
        return 1;
    }
}

/* ---- the register memory for the pair -------------------------------------------------- */

/*
 * 1 if the whole instruction `op` - one of those this file writes on the pairs A,D and
 * L,T - cannot change the X register. The machine's own truth (ND-100 Reference Manual
 * ND-06.014.2A, the register operations): each of them names its target register, and
 * none names X. rec_keeps_x (emit100_rec.inc) and long_regs_insn ask.
 * WHY it matters: "add4(a4 + 1, b4 - 1)" is LDD I a4 ; RINC DD ; RADD ADC DA ; LDX ,B -176
 * ; STD ,X 6 ; SAT -1 ; COPY CM1 DL ; LDD I b4 ; RADD ST DD ; RADD ADC SL DA ; STD ,X 10 -
 * no second LDX (LK 710-722); "r1.c4 - r1.e4" is LDX * ; LDD ,X 3 ; COPY CM2 SD DT ; COPY
 * ADC CM1 SA DL ; LDD ,X 1 (LQ 2071-2111).
 */
static int long_keeps_x(const char *op)
{
    static const char *const keeps[] = {"copy sd dt",
                                        "copy sa dl",
                                        "copy cm1 ad1 sd dt",
                                        "copy adc cm1 sa dl",
                                        "copy cm1 ad1 sd dd",
                                        "copy adc cm1 sa da",
                                        "radd st dd",
                                        "radd adc sl da",
                                        "rand st dd",
                                        "rand sl da",
                                        "rora st dd",
                                        "rora sl da",
                                        "rexo st dd",
                                        "rexo sl da",
                                        "radd adc da",
                                        "rinc dd",
                                        "copy dl",
                                        "copy cm1 dl",
                                        "copy sd da",
                                        "ldd ,b ",
                                        "ldd ,x ",
                                        "std ,b ",
                                        /* NOT of a 32-bit value: no X is loaded behind it
                                         * (tests/oracle100 XX2, XX61) */
                                        "copy cm1 sa da",
                                        "copy cm1 sd dd"};
    size_t i;
    for (i = 0; i < sizeof keeps / sizeof keeps[0]; i++)
    {
        if (starts(op, keeps[i]))
        {
            return 1;
        }
    }
    return 0;
}

/*
 * RULE: behind "LDD ,B d" and "STD ,B d" the pair A,D is known to hold the two words at
 * B + d, when those are a parameter, the value words or a local; it stays known over a
 * skip, SAT, COPY DL, COPY CM1 DL, LDX ,B and STZ ,X, and over nothing else.
 * WHY (LP 9): "a4 =: m4 ; m4 =: n4 ; m4 + 1 =: x4" is LDD I a4 ; STD ,B m4 ; STD ,B n4 ;
 * LDD ,B m4 ; RINC DD (LQ 3054-3060): after the second store the pair is n4, one
 * data-element. Kept over the skips of a relation and over SAT / COPY DL: "DO ... b4 - 1
 * =: b4 ; WHILE b4 > 3" is ... STD I b4 ; SAT 3 ; COPY DL ; SKP DL GRE SA (LG 1601-1604),
 * "DO WHILE b4 < c4 ; b4 + 1 =: b4" has RINC DD straight behind the five words of the
 * relation (LG 1550-1555). Kept over LDX ,B -176: "a4 =: c4 ; b4 * c4" is LDD I a4 ; STD
 * I c4 ; LDX ,B -176 ; STD ,X 6 (LN 1156-1161). NOT kept over a store through X: "a4 *
 * a4" is LDD I a4 ; LDX ,B -176 ; STD ,X 6 ; LDD I a4 (LH 1145-1150). Not kept over the
 * move into L,T: "@ + @" is STD ,B @ ; COPY SD DT ; COPY SA DL ; LDD ,B @ (LK 547-553).
 * Kept over STZ ,X: "3 =: a4 ; a4 ** 0" is LDD * ; STD I a4 ; LDX ,B -176 ; STZ ,X 6 ; JPL I
 * (5DIXDI with no load of a4 (tests/oracle100 XM5, listing 546-550).
 * LIMIT: the six kept instructions cannot change A or D (ND-06.014.2A); a word for a
 * value that waits has no name (frame_var), so the pair is never known to hold one. Do
 * not add an instruction to the list because a probe would match with it.
 */
static void long_regs_insn(emitter *em, const char *op)
{
    static const char *const keeps_d[] = {"skp ",        "sat ",     "copy dl",
                                          "copy cm1 dl", "ldx ,b ", "stz ,x "};
    size_t i;
    int d;
    for (i = 0; i < sizeof keeps_d / sizeof keeps_d[0]; i++)
    {
        if (starts(op, keeps_d[i]))
        {
            em->d_var = em->d_before;
        }
    }
    if (frame_op(op, "ldd", &d) || frame_op(op, "std", &d))
    {
        em->d_var = frame_var(em, d);
    }
    /* X is kept over the instructions on the pairs (regs_x in emit100_regs.inc) */
    if (long_keeps_x(op))
    {
        em->x_frees = em->x_before;
    }
}

/*
 * RULE: behind "LDD I v" and "STD I v" the pair A,D is known to hold the 32-bit
 * data-element v of the module - one data-element, the last one loaded or stored.
 * WHY (LP 9): "100000 =: a4 ; a4 =: b4 ; a4 + 1 =: c4" is LDD * ; STD I a4 ; STD I b4 ;
 * LDD I a4 ; RINC DD (LN 510-516): the first store left a4 in the pair, the second made
 * it b4. "a4 + b4 =: c4 ; c4 + 1 =: d4" goes on with RINC DD (LN 560-561). A constant is
 * not remembered: "0 =: a4 ; 0 =: b4" loads the pair twice (LN 1307-1312).
 * STD I cannot change X (ND-06.014.2A), and the real compiler keeps X over it: the copy
 * back of two WRITE parameters is LDX ,B -176 ; LDD ,X 6 ; STD I ; LDD ,X 10 ; STD I and
 * the OUTPUT behind it has no LDX (LE 627-635).
 * LIMIT: content_var names a data-element only for the word with its own address; every
 * other instruction through a word of a list forgets the pair (new_item).
 */
static void long_regs_ref(emitter *em, const char *op, int content_index)
{
    if (strcmp(op, "ldd i") == 0 || strcmp(op, "std i") == 0)
    {
        em->d_var = content_var(em, content_index);
    }
    if (strcmp(op, "std i") == 0)
    {
        em->x_frees = em->x_before;
    }
}

/* ---- operands --------------------------------------------------------------------------- */

typedef enum
{
    LK_CONST,
    LK_PLACE,
    LK_COMP,
    LK_ELEM,
    LK_REG,
    LK_TEMP
} long_kind;

/* One operand, described (the head of this file). */
typedef struct lop
{
    long_kind kind;
    const ir_expr *e; /* LK_PLACE, LK_COMP, LK_ELEM: the place */
    int32_t value;    /* LK_CONST */
    comp c;           /* LK_COMP (emit100_rec.inc) */
    elem el;          /* LK_ELEM (emit100_data.inc) */
    int ix;           /* LK_ELEM: 0 a constant index, X is `xv`; 1 the doubled index
                               stands in A; 2 it waits in the word at B + t */
    int xv;
    int t; /* LK_TEMP: the pair waits at B + t; LK_ELEM with ix 2 */
} lop;

static void long_work(emitter *em, const ir_expr *e);
static void long_store(emitter *em, const ir_expr *e);
static void long_incr(emitter *em, const ir_expr *e);

/* The word with a constant pair, the high word first (LA 677-703: 100000 is 1B 103240B,
 * 5 is 0 5). A pair is a word of its own every time it is used (ref_kind: K_ONE). */
static int long_pair(emitter *em, int32_t v)
{
    char hi[28];
    char lo[28];
    check_fit(em, snprintf(hi, sizeof hi, "%u", (unsigned)((uint32_t)v >> 16)), sizeof hi);
    check_fit(em, snprintf(lo, sizeof lo, "%u", (unsigned)((uint32_t)v & 0xffffu)), sizeof lo);
    return content_of(em, hi, lo);
}

/* "ldd" or "std" on a 32-bit place: LDD I * n through the word with its address (LA 513),
 * LDD ,B d for two words of the stack element (LE 474). */
static void long_place_op(emitter *em, const char *op, const ir_expr *e)
{
    char opi[36];
    if (e->kind == IRX_LOCAL)
    {
        insn(em, "%s ,b %d", op, frame_at(em, e->value));
        return;
    }
    check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
    ref(em, opi, address_of_x(em, e));
}

/*
 * RULE: what stands in A (the doubled index of an element) or in A,D (a value that was
 * worked out) is put into the stack element before A is used for anything else: STA ,B t
 * for the index, STD ,B t for the value. It is written at the moment the other thing is
 * about to be loaded or worked out - not earlier.
 * WHY: "(a4 + 1) - (b4 - 2)" is LDD I a4 ; RINC DD ; RADD ADC DA ; SAT -2 ; COPY CM1 DL ;
 * STD ,B -172 ; LDD I b4 (LA 1052-1060): the constant of the right side goes into L,T
 * first, which needs no A, and the left side is saved only in front of the LDD. "(a4 +
 * b4) - 5" has no save at all (LQ 653-664). "r1.c4 + la(i)" is LDA I i ; SHA 1 ; STA ,B
 * -164 ; LDX * ; LDD ,X 1 (LQ 1077-1103): the index is saved in front of the LDX that
 * starts the load of the other operand.
 * LIMIT: one thing lives in A at a time (em->lpend); whoever makes a value that has to
 * outlive the next operand names it there (long_hold).
 */
static void long_free_a(emitter *em)
{
    lop *p = em->lpend;
    em->lpend = NULL;
    if (p == NULL)
    {
        return;
    }
    if (p->kind == LK_REG)
    {
        p->t = slot_get(em, 2);
        insn(em, "std ,b %d", p->t);
        p->kind = LK_TEMP;
    }
    else if (p->kind == LK_ELEM && p->ix == 1)
    {
        p->t = slot_get(em, 1);
        insn(em, "sta ,b %d", p->t);
        p->ix = 2;
    }
}

/* 1 if the operand lives in A or A,D now and would be lost by another use of A. */
static int long_live(const lop *d)
{
    return d->kind == LK_REG || (d->kind == LK_ELEM && d->ix == 1);
}

static void long_hold(emitter *em, lop *d)
{
    if (long_live(d))
    {
        em->lpend = d;
    }
}

/* An element of a 32-bit array: the address word and the index as emit100_data.inc has
 * them for a word array (elem_of reads the size, the base and the index only). */
static int long_elem(emitter *em, const ir_expr *e, elem *el)
{
    ir_expr as_word = *e;
    as_word.size = 2;
    /* two dimensions: elem_of works "first * length + second" out in 16 bits (rec_16), the
     * doubling is done by the caller as for one dimension (LX6) */
    if (index_16(e->b) == NULL && !index_two_dims(e->b))
    {
        refuse(em, "an element of a 32-bit array with an index of this kind (not measured)");
        return 0;
    }
    return elem_of(em, &as_word, el);
}

/*
 * Describes the operand e (the head of this file). Writes code only for an index that
 * has to be worked out and for a value that has to be worked out.
 *
 * AN ELEMENT OF A 32-BIT ARRAY (LP 6) is two words: the index is DOUBLED.
 *     la(1)        SAX 2 ; LDD ,X I *          a constant index: X is twice the index, and
 *                                              index 0 is SAX 0 (LE 662; LK 1336)
 *     la(i)        LDA I i ; SHA 1 ; COPY SA DX ; LDD ,X I *            (LK 1254-1257)
 *     la(i + 1)    LDA I i ; AAA 1 ; SHA 1 ; ...                        (LK 1221-1223)
 *     arr(k)       ... LDD ,X I ,B -172        an array parameter       (LK 611-613)
 * The index is always worked out in A: X is not loaded straight from the data-element
 * as for a word array, because it has to be doubled.
 */
static void long_gen(emitter *em, const ir_expr *e, lop *d)
{
    int32_t v;

    memset(d, 0, sizeof *d);
    d->e = e;
    if (em->why)
    {
        return;
    }
    if (long_const(e, &v))
    {
        d->kind = LK_CONST;
        d->value = v;
        return;
    }
    if (long_is_place(e))
    {
        d->kind = LK_PLACE;
        return;
    }
    if (e->kind == IRX_VAR || e->kind == IRX_AT)
    {
        if (!rec_comp(em, e, &d->c, 1) || d->c.kind == RC_WORKED || d->c.k > 126)
        {
            refuse(em, "a 32-bit component of this kind of record (imported, behind an "
                       "address that is worked out, or more than 126 words into it)");
            return;
        }
        d->kind = LK_COMP;
        return;
    }
    if (e->kind == IRX_ELEM)
    {
        if (!long_elem(em, e, &d->el))
        {
            return;
        }
        d->kind = LK_ELEM;
        if (is_const(d->el.idx, &v))
        {
            /* twice the index, worked out at the ND-100's 16 bits */
            int16_t x = (int16_t)((uint16_t)v * 2u);
            if (x < -128 || x > 127)
            {
                refuse(em, "an element of a 32-bit array with a constant index beyond 63 "
                           "(not measured: SAX does not hold twice the index)");
                return;
            }
            d->ix = 0;
            d->xv = x;
            return;
        }
        /* RULE: "++ i" or "-- i" (a one-word data-element of the module) as the index is the
         * ++ as a value, then as any worked-out index: LDA I i ; AAA 1 (-1) ; STA I i ; SHA 1,
         * and from there as for "la(i)" - COPY SA DX for a value, the index waiting in
         * STA ,B t while the value is worked out for a store into the element.
         * WHY: PLANC-100 F, measured 2026-12-24 (tests/oracle100, real objects): `la(++ i) =:
         * c4` LDA I i ; AAA 1 ; STA I i ; SHA 1 ; COPY SA DX ; LDD ,X I la ; STD I c4 (XP03,
         * XP08 with j); `la(-- i)` AAA -1 (XP07); `la(++ i) + b4` the same, then COPY SD DT ;
         * COPY SA DL ; LDD I b4 ; RADD ST DD ; RADD ADC SL DA (XP16); `c4 =: la(++ i)` ...
         * SHA 1 ; STA ,B -172 ; LDD I c4 ; LDX ,B -172 ; STD ,X I la (XP09, XP17, XP18).
         * LIMIT: only the ++ or -- of a module data-element as the whole index; any other
         * store or call inside the index was not measured. */
        if (has_store(d->el.idx))
        {
            int keep = em->incr_ok;
            if (!index_incr(em, d->el.idx))
            {
                refuse(em, "a store inside the index of an element of a 32-bit array");
                return;
            }
            long_free_a(em);
            em->incr_ok = 1;
            eval(em, d->el.idx);
            em->incr_ok = keep;
            insn(em, "sha 1");
            d->ix = 1;
            return;
        }
        long_free_a(em);
        eval(em, d->el.idx);
        insn(em, "sha 1");
        d->ix = 1;
        return;
    }
    /* RULE: the value of a store into a plain data-element is that data-element: when
     * something else needs A,D before it is used, nothing is saved, and it is loaded
     * from its place again.
     * WHY: "a4 =: b4 =: la(i)" is LDD I a4 ; STD I b4 ; LDA I i ; SHA 1 ; STA ,B t ; LDD I
     * b4 ; LDX ,B t ; STD ,X I (tests/oracle100 LR, listing 1560-1567) - no STD ,B for
     * the pair, where a value that was worked out waits in two words (LK 1237).
     * LIMIT: while the pair is known to hold the data-element nothing is loaded
     * (long_in_ad), so "5 =: a4 =: b4" stays LDD * ; STD I ; STD I (LN 534-536). */
    if (e->kind == IRX_STORE && e->b != NULL && long_is_place(e->b))
    {
        long_store(em, e);
        d->kind = LK_PLACE;
        d->e = e->b;
        return;
    }
    /* RULE: "++ a4" and "-- a4" as a VALUE is the statement (long_incr) and the value is the
     * data-element, in A,D at once: "++ a4 =: b4" is LDD I a4 ; RINC DD ; RADD ADC DA ; STD I
     * a4 ; STD I b4 (tests/oracle100 XI01, XI03, XI06, XI14).
     * LIMIT: a plain 32-bit data-element; inside an operator it is a store (long_has_store)
     * and the operators refuse it: the order of XI04, XI08, XI13 is not built. */
    /* RULE: "++ la(k)" of an element of a 32-bit array of the module with a constant index:
     * the address of the element in X (the word with the address of the array, AAX 2k),
     * the pair changed there; the value stays in A,D: "++ la(2) =: c4" is LDX * ; AAX 4 ;
     * LDD ,X 0 ; RINC DD ; RADD ADC DA ; STD ,X 0 ; STD I c4 (PLANC-100 F, tests/oracle100
     * XI11), the form of incr_elem in emit100.c for words.
     * LIMIT: ++ only, an index from 0 to 63; "--", an index that is worked out and every
     * other place were not measured. */
    if (long_incr_elem(e) && em->incr_ok)
    {
        int32_t k;
        if (is_const(index_16(e->b->b), &k))
        {
            em->incr_ok = 0;
            long_free_a(em);
            ref(em, "ldx", base_word_eq(em, e->b->a->var, e->b->a->value, e->b->a->equiv));
            if (k != 0)
            {
                insn(em, "aax %d", (int)(2 * k));
            }
            insn(em, "ldd ,x 0");
            insn(em, "rinc dd");
            insn(em, "radd adc da");
            insn(em, "std ,x 0");
            d->kind = LK_REG;
            return;
        }
    }
    if ((e->kind == IRX_INCR || e->kind == IRX_DECR) && long_is_place(e->b))
    {
        if (!em->incr_ok)
        {
            refuse(em, "++ or -- as a value in this place (only the shapes of tests/oracle100 "
                       "XI01 to XI23 that were measured are built: incr_site)");
            return;
        }
        em->incr_ok--; /* "++ a4 + ++ b4": two (incr_site) */
        long_incr(em, e);
        d->kind = LK_PLACE;
        d->e = e->b;
        return;
    }
    em->product_temp = 0;
    long_work(em, e);
    d->kind = LK_REG;
    if (em->product_temp != 0)
    {
        d->kind = LK_TEMP;
        d->t = em->product_temp;
        em->product_temp = 0;
    }
}

/* 1 if the operand is in A,D now without anything written: it was worked out there, or
 * it is the data-element the pair is known to hold (long_regs_insn, long_regs_ref). */
static int long_in_ad(const emitter *em, const lop *d)
{
    if (d->kind == LK_REG)
    {
        return 1;
    }
    return d->kind == LK_PLACE && long_name(em, d->e) != NULL && em->d_var == long_name(em, d->e);
}

/*
 * The operand into A,D (LP 1, 6). Whatever else lives in A is saved first (long_free_a).
 *     a constant           LDD * (a pair of words: also 0, 5 and -1 - there is no SAA and
 *                          no STZ for a pair)                           (LA 507, 722, 1126)
 *     a data-element       LDD I * / LDD ,B d; nothing when the pair is known to hold it
 *     a record component   LDX to the record unless X holds it ; LDD ,X k    (LK 1131-1133)
 *     an element           SAX c / COPY SA DX / LDX ,B t ; LDD ,X I
 *     a value that waited  LDD ,B t
 */
static void long_load(emitter *em, lop *d)
{
    if (em->why)
    {
        return;
    }
    if (em->lpend == d)
    {
        em->lpend = NULL;
    }
    switch (d->kind)
    {
    case LK_REG:
        return;
    case LK_CONST:
        long_free_a(em);
        ref(em, "ldd", long_pair(em, d->value));
        break;
    case LK_PLACE:
        if (long_in_ad(em, d))
        {
            break;
        }
        long_free_a(em);
        long_place_op(em, "ldd", d->e);
        break;
    case LK_COMP:
        long_free_a(em);
        rec_op(em, "ldd", &d->c);
        break;
    case LK_ELEM:
        if (d->ix == 1)
        {
            insn(em, "copy sa dx");
        }
        else
        {
            long_free_a(em);
            if (d->ix == 0)
            {
                insn(em, "sax %d", d->xv);
            }
            else
            {
                insn(em, "ldx ,b %d", d->t);
                slot_free(em, d->t);
            }
        }
        elem_op(em, "ldd", &d->el);
        break;
    case LK_TEMP:
        long_free_a(em);
        insn(em, "ldd ,b %d", d->t);
        slot_free(em, d->t);
        break;
    default: /* every kind of operand is handled above */
        break;
    }
    d->kind = LK_REG;
}

/* A,D into L,T; `minus`: its negative (LP 2).
 *     COPY SD DT ; COPY SA DL                  146116B 146154B          (LA 531-532)
 *     COPY CM2 SD DT ; COPY ADC CM1 SA DL      146716B 147354B          (LA 553-554)
 * nd100-as has another word for "cm2" (BUGS.md nd100 D6); "cm1 ad1" is the real word. */
static void long_to_lt(emitter *em, int minus)
{
    if (minus)
    {
        insn(em, "copy cm1 ad1 sd dt");
        insn(em, "copy adc cm1 sa dl");
    }
    else
    {
        insn(em, "copy sd dt");
        insn(em, "copy sa dl");
    }
}

/* A constant from -127 to 127 into L,T without A: SAT c, and L := 0 (COPY DL, 146104B)
 * or L := -1 (COPY CM1 DL, 146304B) by its sign (LB 1123-1124: SAT 5 ; COPY DL; LA
 * 613-614: SAT -1 ; COPY CM1 DL). The callers keep to -127 .. 127: PLANC-100 F loads -128
 * and 128 as a pair though SAT holds -128 ("b4 > -128", "-128 + a4": LR 2007, 1074). */
static void long_small_lt(emitter *em, int v)
{
    insn(em, "sat %d", v);
    insn(em, v < 0 ? "copy cm1 dl" : "copy dl");
}

/* A,D := A,D + L,T (LA 534-535). */
static void long_add_lt(emitter *em)
{
    insn(em, "radd st dd");
    insn(em, "radd adc sl da");
}

/*
 * RULE: "value + constant" adds the constant from the list without L: LDT * (the LOW
 * word of the pair) ; RADD ST DD ; RADD ADC DA (the carry into A, 147005B), and then ADD
 * * (the HIGH word of the same pair) when that is not 0. "+ 1" is RINC DD ; RADD ADC DA.
 * WHY: "a4 + 5" is LDD I a4 ; LDT * 172 ; RADD ST DD ; RADD ADC DA with the pair 0 5 at
 * 706-707 and the LDT aimed at 707 (LF 514-517); "a4 + 127", "+ 128", "+ 300", "+ 32768",
 * "+ 65535" the same (LF 534-637); "a4 + 65536" has ADD * 53 behind it, the pair 1 0 at
 * 733-734 (LF 654-660); "a4 + 70000" (LA 634-640); "a4 + (-5)" LDT ; RADD ; RADD ; ADD -
 * the high word is 177777B (LQ 1416-1422); "a4 + 1" RINC DD ; RADD ADC DA (LA 574-576).
 * LIMIT: the value is in A,D already. "+ 0" was not in a probe and goes the general way
 * (LDT of a pair 0 0). The two instructions share ONE pair: item.half and item.share
 * (emit100.c; pool_first in emit100_regs.inc).
 */
static void long_const_add(emitter *em, int32_t v)
{
    int pair;
    size_t first;
    if (v == 1)
    {
        insn(em, "rinc dd");
        insn(em, "radd adc da");
        return;
    }
    pair = long_pair(em, v);
    ref(em, "ldt", pair);
    first = em->nitems - 1;
    em->items[first].half = 1;
    insn(em, "radd st dd");
    insn(em, "radd adc da");
    if (((uint32_t)v >> 16) != 0u)
    {
        ref(em, "add", pair);
        em->items[em->nitems - 1].share = (int)first + 1;
    }
}

/*
 * RULE: the value of "++ a4" or "-- a4" on the LEFT of + or - is the pair in A,D, and it
 * waits in two words of the stack element (STD ,B t) while the right side is worked out;
 * it is not read again from a4.
 * WHY: PLANC-100 F, measured 2026-12-23 (tests/oracle100, real objects): `++ a4 + ++ b4 =:
 * c4` is LDD I a4 ; RINC DD ; RADD ADC DA ; STD I a4 ; STD ,B -172 ; LDD I b4 ; RINC DD ;
 * RADD ADC DA ; STD I b4 ; COPY SD DT ; COPY SA DL ; LDD ,B -172 ; RADD ST DD ; RADD ADC SL
 * DA ; STD I c4 (XP11); `-- a4 + ++ b4` (XI13) and `-- a4 - ++ b4` (XP12, the minus into
 * L,T) the same; in `++ a4 + -- b4` the save stands behind the SAT -1 ; COPY CM1 DL of
 * the -- (XP13), as long_free_a has it.
 * LIMIT: the left side a ++ or -- and the right side one too (incr_site); "++ a4 + b4"
 * was not measured.
 */
static void long_incr_left(const ir_expr *x, lop *a)
{
    if (long_incr_place(x) && a->kind == LK_PLACE)
    {
        a->kind = LK_REG;
    }
}

/*
 * a + b (LP 2). The first operand goes into L,T, the second into A,D, and the two are
 * added. Which is "the first":
 *   - a constant on the right is added from the list (long_const_add);
 *   - when the left side is a plain data-element (of the module or of the stack
 *     element) or a constant and the right side is neither of those, the two change
 *     places - so a constant on the left of something that is worked out is added from
 *     the list like one on the right;
 *   - an operand that already stands in A,D goes into L,T from there, and the other one
 *     is loaded.
 * WHY, each row a measurement:
 *     a4 + b4          LDD I a4 ; COPY SD DT ; COPY SA DL ; LDD I b4 ; RADD ; RADD
 *                                                                       (LA 530-535)
 *     m4 + a4, a4 + m4, m4 + n4 (locals)   the same, the left one first (LQ 1330-1401)
 *     5 + a4           SAT 5 ; COPY DL ; LDD I a4                       (LF 1066-1072)
 *     127 + a4         SAT 127 ; COPY DL ...; 128 + a4, -128 + a4, -129 + a4 are LDD *
 *                      (the constant) ; COPY SD DT ; COPY SA DL ; LDD I a4: SAT only from
 *                      -127 to 127                                      (LR 1031-1124)
 *     70000 + a4       LDD * ; COPY SD DT ; COPY SA DL ; LDD I a4       (LF 1107-1114)
 *     5 + (a4 + b4)    the sum ; LDT * ; RADD ST DD ; RADD ADC DA       (LR 565-575)
 *     70000 + (a4 + b4)    the same with ADD * behind it                (LR 612-623)
 *     5 + la(i)        LDA I i ; SHA 1 ; COPY SA DX ; LDD ,X I ; LDT * ; RADD ST DD ;
 *                      RADD ADC DA                                      (LR 1535-1543)
 *     r1.c4 + (a4 + 1) the sum from A,D into L,T ; LDX * ; LDD ,X 1     (LR 667-677)
 *     la(i) + same(b4) the index waits over the call                    (LR 714-732)
 *     (a4 + 1) + la(i) the sum waits (STD ,B t1), the index waits (STA ,B t2), LDD ,B t1
 *                      ; to L,T ; LDX ,B t2 ; LDD ,X I                  (LR 777-1014)
 *     - a4 + b4        ... the minus ; COPY SD DT ; COPY SA DL ; LDD I b4   (LF 1266-1275)
 *     a4 + w, w + a4   LDA I w ; SAD SHR 20 ; COPY SD DT ; COPY SA DL ; LDD I a4
 *                                                                       (LD 523-531, 546-554)
 *     a4 + r1.c4, r1.c4 + a4    LDX * ; LDD ,X 1 ; to L,T ; LDD I a4    (LQ 1200-1231)
 *     a4 + la(1), la(1) + a4    SAX 2 ; LDD ,X I ; to L,T ; LDD I a4    (LQ 1262-1313)
 *     a4 + la(i), la(i) + a4, m4 + la(i)   the element first            (LQ 1126-1161, 2011)
 *     s + arr(k)       the element first, then LDD ,B s                 (LK 607-620)
 *     a4 + same(b4), same(b4) + a4   the call ; to L,T ; LDD I a4       (LQ 1650-1735)
 *     a4 * b4 + d4, d4 + a4 * b4     the product ; to L,T ; LDD I d4    (LH 620-661)
 *     r1.c4 + la(i)    LDA I i ; SHA 1 ; STA ,B t ; LDX * ; LDD ,X 1 ; to L,T ; LDX ,B t ;
 *                      LDD ,X I - no change of places, the index waits  (LQ 1077-1110)
 *     la(1) + la(i)    the same with SAX 2 ; LDD ,X I                   (LE 673-705)
 *     lz(i) + lz(0)    LDA I i ; SHA 1 ; COPY SA DX ; LDD ,X I ; to L,T ; SAX 0 ; LDD ,X I
 *                                                                       (LK 1346-1357)
 *     la(i) + la(i + 1)    both indexes wait                            (LQ 2036-2053)
 *     rp.e4 + rp.c4    LDD ,X 4 ; to L,T ; LDD ,X 1                     (LK 1157-1162)
 *     (a4 + 1) + (b4 + 2)  the left side waits (STD ,B t), the right side goes from A,D
 *                      into L,T, LDD ,B t                               (LQ 620-636)
 *     (a4 + b4) + d4   the sum from A,D into L,T ; LDD I d4             (LQ 1050-1061)
 *     a4 =: c4 ; b4 + c4   c4 is in A,D: COPY SD DT ; COPY SA DL ; LDD I b4   (LN 624-632)
 *     @ + @            STD ,B @ ; COPY SD DT ; COPY SA DL ; LDD ,B @    (LK 547-555)
 * LIMIT: + gives the same value with the sides changed over. "Plain data-element" for
 * the change of places is exactly long_is_place: measured against a record component,
 * an element, a widened 16-bit value, a call and a product on the right.
 */
static void long_add(emitter *em, const ir_expr *e)
{
    const ir_expr *x = e->a;
    const ir_expr *y = e->b;
    lop a;
    lop b;
    int32_t v;

    if ((long_is_place(x) || long_const(x, &v)) && !long_is_place(y) && !long_const(y, &v))
    {
        x = e->b;
        y = e->a;
    }
    long_gen(em, x, &a);
    long_incr_left(x, &a);
    long_hold(em, &a);
    long_gen(em, y, &b);
    if (em->why)
    {
        return;
    }
    if (b.kind == LK_CONST)
    {
        long_load(em, &a);
        long_const_add(em, b.value);
        return;
    }
    if (long_in_ad(em, &b))
    {
        long_load(em, &b);
        long_to_lt(em, 0);
        long_load(em, &a);
    }
    else
    {
        long_hold(em, &b);
        if (a.kind == LK_CONST && a.value >= -127 && a.value <= 127)
        {
            long_small_lt(em, (int)a.value);
        }
        else
        {
            long_load(em, &a);
            long_to_lt(em, 0);
        }
        long_load(em, &b);
    }
    long_add_lt(em);
}

/*
 * a AND b, a OR b, a XOR b between 32-bit values (D20, D33; tests/oracle100 LW1, LW2).
 * The two halves are worked out separately: the LEFT side goes into L,T, the right side
 * into A,D - a constant too, as a PAIR from the list (LDD *), small or not - and
 *     AND   RAND ST DD ; RAND SL DA        (144461B, 144445B)
 *     OR    RORA ST DD ; RORA SL DA        (145461B, 145445B)
 *     XOR   REXO ST DD ; REXO SL DA        (145061B, 145045B)
 * leave the result in A,D. Where the operands are: the same rule as a + b (long_add) -
 * the one that stands in A,D already goes into L,T from there and the other is loaded.
 *     t4 AND 255 =: k4      (t4 in A,D, just stored) COPY SD DT ; COPY SA DL ; LDD * ; RAND ;
 *                           RAND ; STD I k4                              (LW1 506-513)
 *     (t4 AND bv) = 0       LDD I t4 ; to L,T ; LDD * ; RAND ; RAND ; SKP DA UEQ ; SKP DD
 *                           EQL ; JMP                                    (LW1 527-537)
 *     a4 AND b4 =: c4       (b4 in A,D) to L,T ; LDD I a4 ; RAND ; RAND ; STD I c4   (LW2 506-513)
 *     a4 OR 3, a4 XOR b4    LDD I a4 ; to L,T ; LDD * (the pair 0 3) ; RORA ; RORA  (LW2 527-535)
 *     a4 OR b4 OR 1         (a4 OR b4) to L,T ; LDD * (0 1) ; RORA ; RORA     (LW2 615-627)
 * LIMIT: places, constants and what is worked out in A,D on both sides, as measured.
 * No swap of the sides for a constant on the left ("3 OR a4" goes as written, not
 * measured), and no small constant through SAT / COPY DL as + has it (not measured).
 */
static void long_bitop(emitter *em, const ir_expr *e)
{
    lop a;
    lop b;
    const char *op = e->kind == IRX_AND ? "rand" : e->kind == IRX_OR ? "rora" : "rexo";

    long_gen(em, e->a, &a);
    long_hold(em, &a);
    long_gen(em, e->b, &b);
    if (em->why)
    {
        return;
    }
    if (long_in_ad(em, &b))
    {
        long_load(em, &b);
        long_to_lt(em, 0);
        long_load(em, &a);
    }
    else
    {
        long_hold(em, &b);
        long_load(em, &a);
        long_to_lt(em, 0);
        long_load(em, &b);
    }
    insn(em, "%s st dd", op);
    insn(em, "%s sl da", op);
}

/*
 * a - b (LP 2): the NEGATIVE of the right side goes into L,T, the left side into A,D,
 * and the two are added. No change of places.
 *     a4 - b4          LDD I b4 ; COPY CM2 SD DT ; COPY ADC CM1 SA DL ; LDD I a4 ; RADD ;
 *                      RADD                                             (LA 552-557)
 *     a4 - 5           SAT -5 ; COPY CM1 DL ; LDD I a4 ; RADD ; RADD    (LF 675, 736-741)
 *     a4 - 127         SAT -127 ; COPY CM1 DL ...                       (LQ 1437-1443)
 *     a4 - (-5)        SAT 5 ; COPY DL ...                              (LQ 1473-1477)
 *     a4 - 128, - 129, - 300, - 70000   LDD * (the constant) ; COPY CM2 SD DT ; COPY ADC
 *                      CM1 SA DL ; LDD I a4                             (LF 756-1052)
 *     5 - a4, 70000 - a4   LDD I a4 ; the minus into L,T ; LDD * (the constant)
 *                                                                       (LF 1131-1136, 1203)
 *     a4 + b4 - i4     the sum ; STD ,B t ; LDD I i4 ; the minus into L,T ; LDD ,B t
 *                                                                       (LA 772-1006)
 *     b4 - (a4 + i4)   the sum ; the minus into L,T ; LDD I b4          (LA 1023-1035)
 *     (a4 + b4) - 5    the sum ; SAT -5 ; COPY CM1 DL ; RADD ; RADD     (LQ 653-664)
 *     la(i) - b4       LDA I i ; SHA 1 ; STA ,B t ; LDD I b4 ; the minus ; LDX ,B t ; LDD
 *                      ,X I                                             (LQ 1535-1546)
 *     b4 - la(i)       ... COPY SA DX ; LDD ,X I ; the minus ; LDD I b4 (LQ 1563-1573)
 *     a4 =: c4 ; b4 - c4   STD I c4 ; the minus from A,D ; LDD I b4     (LN 673-722)
 * LIMIT: the constant is negated at compile time only from -127 to 127, as measured: 128
 * is loaded as a pair although SAT holds -128. "- 0" was not in a probe; it is SAT 0 ;
 * COPY DL by the rule of long_small_lt.
 */
static void long_sub(emitter *em, const ir_expr *e)
{
    lop a;
    lop b;

    long_gen(em, e->a, &a);
    long_incr_left(e->a, &a);
    long_hold(em, &a);
    long_gen(em, e->b, &b);
    if (em->why)
    {
        return;
    }
    if (b.kind == LK_CONST && b.value >= -127 && b.value <= 127)
    {
        long_small_lt(em, (int)-b.value);
    }
    else
    {
        long_load(em, &b);
        long_to_lt(em, 1);
    }
    long_load(em, &a);
    long_add_lt(em);
}

/*
 * a * b, a / b, a MOD b (LP 4): calls of the library routines 5IMU, 5IDV and 5IMOD. The
 * RIGHT operand is a two-word parameter at words 6 and 7 of the new stack element (STD
 * ,X 6), the LEFT operand an in-value in A,D; the result comes back in A,D, and the word
 * after the call is the error exit like after any call.
 *     a4 * b4          LDD I b4 ; LDX ,B -176 ; STD ,X 6 ; LDD I a4 ; JPL I (5IMU ; JPL I
 *                      (5ERET                                           (LC 507-513)
 *     a4 * 3, a4 * 2   LDD * (the constant) ; LDX ; STD ,X 6 ; LDD I a4 ...   no shift
 *                                                                       (LC 574-601)
 *     3 * a4           LDD I a4 ; LDX ; STD ,X 6 ; LDD * (3)            (LH 1062-1067)
 *     (a4 + 1) * b4    the sum ; STD ,B t ; LDD I b4 ; LDX ; STD ,X 6 ; LDD ,B t
 *                                                                       (LH 516-527)
 *     a4 * (b4 + 1)    the sum ; LDX ; STD ,X 6 ; LDD I a4              (LH 544-553)
 *     a4 * w, w * a4   the widened w like any value worked out          (LJ 1012-1044)
 *     la(i) * b4       LDA I i ; SHA 1 ; STA ,B t ; LDD I b4 ; LDX ,B -176 ; STD ,X 6 ;
 *                      LDX ,B t ; LDD ,X I                              (LQ 2152-2161)
 *     a4 =: c4 ; b4 * c4   STD I c4 ; LDX ,B -176 ; STD ,X 6 ; LDD I b4 (LN 1156-1162)
 * EMULATE THE MECHANISM: nothing is worked out here in another way - no shift for a
 * power of two, no folding; the routine of the real library is called with the registers
 * and the parameter PLANC-100 F gives it. What 5IDV does with a divisor of 0 is in LP 4.
 * INSIDE AN ARGUMENT that is not the first one (the number of an OUTPUT too) FREES is
 * moved past the words already written, as for any call there (emit100_routines.inc,
 * frees_add), and the result waits in two words while FREES goes back:
 *     add4(a4, a4 * b4)    LDD I a4 ; LDX ,B -176 ; STD ,X 6 ; COPY SX DA ; AAA 10 ; STA ,B
 *                      -176 ; LDD I b4 ; LDX ,B -176 ; STD ,X 6 ; LDD I a4 ; JPL I (5IMU ;
 *                      JPL I (5ERET ; STD ,B t ; LDA ,B -176 ; AAA -10 ; STA ,B -176 ; LDD
 *                      ,B t ; LDX ,B -176 ; STD ,X 10                   (LR 1270-1312)
 *     OUTPUT(1,'I11',a4 * b4)  the same with AAA 12                     (LR 1611-1632)
 *     add4(a4 * b4, b4)    the first argument: FREES is not moved       (LR 1331-1342)
 * LIMIT: division and MOD "without sign" (ir.h, no_sign) were not measured for 32 bits
 * and are refused.
 */
static void long_muldiv(emitter *em, const ir_expr *e)
{
    lop a;
    lop b;
    int outer_at = em->block_at;
    int bump = 0;
    int late_bump;
    int t;

    if ((e->kind == IRX_DIV || e->kind == IRX_MOD) && e->no_sign)
    {
        refuse(em, "a 32-bit division or MOD of values that are never negative (not "
                   "measured on PLANC-100)");
        return;
    }
    /* RULE: inside an argument that is not the first, a left operand that has to be worked
     * out (the widened j of "j * 70000") is worked out BEFORE FREES moves; a place, a
     * constant or an element of an array (not measured, so as it was) after it.
     * WHY: add4(i * 70000, j * 70000) is ... LDX ,B -176 ; STD ,X 6 ; LDA ,B j ; SAD SHR 20 ;
     * STD ,B t ; COPY SX DA ; AAA 10 ; STA ,B -176 ; LDD * 70000 ... (tests/oracle100 QS48).
     * LIMIT: a left operand that is a sum or another call is not measured here. */
    late_bump = outer_at > X_PARAM && !long_is_place(e->a) && e->a->kind != IRX_CONST &&
                e->a->kind != IRX_ELEM;
    if (outer_at > X_PARAM && !late_bump)
    {
        long_free_a(em);
        bump = outer_at;
        frees_add(em, bump);
    }
    em->block_at = 0;
    long_gen(em, e->a, &a);
    long_hold(em, &a);
    if (late_bump)
    {
        long_free_a(em);
        bump = outer_at;
        frees_add(em, bump);
    }
    long_gen(em, e->b, &b);
    if (em->why)
    {
        return;
    }
    long_load(em, &b);
    need_x(em);
    insn(em, "std ,x %d", X_PARAM);
    if (a.kind == LK_TEMP)
    {
        /* The left operand waited in a pair of words: PLANC-100 F keeps that pair taken to the
         * end of the statement, the result and the index of a target element go to the next
         * words ("i * 70000 =: q(i)": the pair at -157, the product at -155, the index at
         * -153; tests/oracle100 QS01 to QS32, the same for 5IDV and 5IMOD). A pair that
         * held an index or a sum of another operator is free at its load, as before. */
        if (em->ndeferred >= (int)(sizeof em->deferred / sizeof em->deferred[0]))
        {
            refuse(em, "more than 8 pairs kept to the end of a statement");
            return;
        }
        long_free_a(em);
        insn(em, "ldd ,b %d", a.t);
        em->deferred[em->ndeferred++] = a.t;
        a.kind = LK_REG;
    }
    else
    {
        long_load(em, &a);
    }
    ref(em, "jpl i",
        library(em, e->kind == IRX_MUL   ? "5IMU"
                    : e->kind == IRX_DIV ? "5IDV"
                                         : "5IMOD"));
    /* under a handler the word is JPL to it, like behind any call: "a4 * b4" is JPL I
     * (5IMU ; JPL * -61, "a4 / b4" the same, "a4 MOD b4" too (tests/oracle100 HN3, listing
     * 716-717, 725-726; HN7 624-625; emit100_on.inc) */
    error_exit(em, em->on_force);
    em->x_frees = 0;
    if (bump)
    {
        /* RULE: the product waits in its pair; the consumer loads it (long_load, kind
         * LK_TEMP) and nothing is loaded here. WHY: "OUTPUT(1,'I11',i * 70000 + j * 70000)"
         * is STD ,B t1 for the first product, FREES back, then the second product the same
         * with t2, and then LDD ,B t1 ; COPY SD DT ; COPY SA DL ; LDD ,B t2 ; RADD ; RADD -
         * no reload of the pair after FREES (tests/oracle100 QS43, QS44, QS48). */
        t = slot_get(em, 2);
        insn(em, "std ,b %d", t);
        frees_add(em, -bump);
        em->product_temp = t;
    }
    em->block_at = outer_at;
}

/*
 * A store of a 32-bit value: e is IRX_STORE, e->a the value, e->b the place (LP 1, 6).
 * The value is left in A,D.
 *     a4 =: c4             LDD I a4 ; STD I c4                          (LA 513-514)
 *     100000 =: a4         LDD * ; STD I a4       also 0 and -1: no STZ (LA 507-510, 722)
 *     5 =: a4 =: b4        LDD * ; STD I ; STD I                        (LN 534-536)
 *     a4 =: r1.c4          LDD I a4 ; LDX * ; STD ,X 1                  (LK 1130-1132)
 *     b4 =: rp.c4          LDD I b4 ; LDX I rp ; STD ,X 1               (LK 1201-1203)
 *     g4 =: la(1)          LDD I g4 ; SAX 2 ; STD ,X I *                (LE 661-663)
 *     h4 =: la(i)          LDA I i ; SHA 1 ; STA ,B t ; LDD I h4 ; LDX ,B t ; STD ,X I
 *                          - the index FIRST when nothing has to be worked out for the
 *                          value                                        (LE 664-672)
 *     lz(0) =: lz(i)       LDA I i ; SHA 1 ; STA ,B t ; SAX 0 ; LDD ,X I ; LDX ,B t ; STD
 *                          ,X I                                         (LK 1340-1346)
 *     0 =: la(i)           ... STA ,B t ; LDD * ; LDX ,B t ; STD ,X I   (LQ 2560-2565)
 *     la(i + 1) + 1 =: la(i)   the value ; STD ,B t1 ; LDA I i ; SHA 1 ; STA ,B t2 ; LDD
 *                          ,B t1 ; LDX ,B t2 ; STD ,X I - a value that is worked out
 *                          comes first and waits                        (LK 1230-1245)
 *     la(1) + la(i) =: la(3)   ... RADD ADC SL DA ; SAX 6 ; STD ,X I    (LE 704-707)
 * That is the order of the operands: the value is described (and worked out if it has to
 * be), then the index of the place, then the value goes into A,D.
 */
static void long_store(emitter *em, const ir_expr *e)
{
    const ir_expr *place = e->b;
    lop v;
    lop p;

    long_gen(em, e->a, &v);
    if (em->why)
    {
        return;
    }
    if (long_is_place(place))
    {
        long_load(em, &v);
        long_place_op(em, "std", place);
        return;
    }
    long_hold(em, &v);
    long_gen(em, place, &p);
    if (em->why)
    {
        return;
    }
    if (p.kind == LK_COMP)
    {
        long_load(em, &v);
        rec_op(em, "std", &p.c);
        return;
    }
    if (p.kind != LK_ELEM)
    {
        refuse(em, "a store of a 32-bit value into this kind of place");
        return;
    }
    long_hold(em, &p);
    long_load(em, &v);
    if (em->lpend == &p)
    {
        em->lpend = NULL;
    }
    if (p.ix == 0)
    {
        insn(em, "sax %d", p.xv);
    }
    else if (p.ix == 1)
    {
        insn(em, "copy sa dx"); /* cannot be: loading the value saved the index */
    }
    else
    {
        insn(em, "ldx ,b %d", p.t);
        slot_free(em, p.t);
    }
    elem_op(em, "std", &p.el);
}

/*
 * A 32-bit value that has to be worked out, into A,D (the "anything else" of long_gen).
 *     - a4             the value ; COPY CM2 SD DD ; COPY ADC CM1 SA DA      (LA 655-657)
 *     w (16 bits, with sign) as 32 bits      the value into A ; SAD SHR 20  (LD 504-506)
 *     u (16 bits, never negative)            the value into A ; SWAP CLD SA DD (LD 571-573)
 *     w * w =: a4      the multiplication in 16 bits, then SAD SHR 20: -300 * -300
 *                      prints 24464 (LD 753-756) - the front end says so (IRX_WIDEN)
 *     a call           the out-value is in A,D (LE 565-567)
 */
static void long_work(emitter *em, const ir_expr *e)
{
    lop d;

    if (em->why)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_ADD:
        long_add(em, e);
        break;
    case IRX_SUB:
        long_sub(em, e);
        break;
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
        long_bitop(em, e);
        break;
    case IRX_MUL:
    case IRX_DIV:
    case IRX_MOD:
        long_muldiv(em, e);
        break;
    case IRX_INV: /* emit100_shift.inc */
        long_inv(em, e);
        break;
    case IRX_ABS:
        long_abs(em, e);
        break;
    case IRX_SHIFT:
        long_shift(em, e);
        break;
    case IRX_POW:
        long_pow(em, e);
        break;
    case IRX_NEG:
        long_gen(em, e->a, &d);
        long_load(em, &d);
        insn(em, "copy cm1 ad1 sd dd"); /* 146711B: COPY CM2 SD DD */
        insn(em, "copy adc cm1 sa da"); /* 147355B */
        break;
    case IRX_WIDEN:
        if (e->a == NULL || e->a->size != 2)
        {
            refuse(em, "a value of one byte made 32 bits");
            return;
        }
        long_free_a(em);
        eval(em, e->a);
        if (e->a->nonneg || e->a->is_bool)
        {
            insn(em, "swap cld sa dd");
        }
        else
        {
            insn(em, ".word " WORD_SAD_SHR_16);
        }
        break;
    case IRX_STORE:
        long_store(em, e);
        break;
    case IRX_CALL:
        long_free_a(em);
        call_routine(em, e, 1);
        break;
    default:
        refuse(em, "an operator on 32-bit values the ND-100 back end does not make code "
                   "for (++ and --: not measured)");
    }
    ovf_after(em, e, 1); /* ON OVERFLOW: emit100_on.inc */
}

/* A 32-bit value into A,D, or the low word of one into A ("a4 CONVERT INTEGER": the
 * value, COPY SD DA - LD 633-636; LJ 523-524). Called by emit100.c and
 * emit100_routines.inc wherever a pair is wanted. */
static void long_eval(emitter *em, const ir_expr *e)
{
    lop d;

    if (em->why)
    {
        return;
    }
    long_free_a(em); /* whatever an operator outside this value left in A */
    if (e->kind == IRX_NARROW)
    {
        long_gen(em, e->a, &d);
        long_load(em, &d);
        insn(em, "copy sd da");
    }
    else
    {
        long_gen(em, e, &d);
        long_load(em, &d);
    }
}

/* A store of a 32-bit value as a STATEMENT: the store and nothing after it. The value of the
 * store is not wanted, so the place is not loaded again. RULE: PLANC-100 F writes the STD
 * only - for a component of a record that is a local too (tests/oracle100 LXC: "70000 + n =:
 * r.cl" ends at STD ,B). long_eval loaded the place after the store when the pair memory had
 * no name for it, which a component of a local record has not. */
static void long_statement(emitter *em, const ir_expr *e)
{
    if (em->why)
    {
        return;
    }
    long_free_a(em); /* whatever an operator outside this value left in A */
    long_store(em, e);
}

/* ---- relations -------------------------------------------------------------------------- */

/* Works the two sides out and brings them into A,D and L,T; returns 1 for a comparison with 0,
 * -1 when refused. Split out of long_cond_jump(); the code is unchanged. */
static int long_rel_operands(emitter *em, const ir_expr *e)
{
    lop a;
    lop b;
    int zero;

    em->lpend = NULL;
    long_gen(em, e->a, &a);
    long_hold(em, &a);
    long_gen(em, e->b, &b);
    if (em->why)
    {
        return -1;
    }
    zero = b.kind == LK_CONST && b.value == 0;
    if (zero)
    {
        /* nothing into L,T */
    }
    else if (b.kind == LK_CONST && b.value >= -127 && b.value <= 127)
    {
        long_small_lt(em, (int)b.value);
    }
    else
    {
        long_load(em, &b);
        long_to_lt(em, 0);
    }
    long_load(em, &a);
    em->lpend = NULL;
    if (em->why)
    {
        return -1;
    }
    return zero;
}

/* The skips of a relation between 32-bit values.
 * Split out of long_cond_jump(); the code is unchanged. */
static void long_skips(ir_cmp stay, int zero, const char **first, const char **second,
                       const char **third, const char **jax)
{
    switch (stay)
    {
    case IRC_NE:
        *first = zero ? "skp da eql" : "skp da eql sl";
        *second = NULL;
        *third = zero ? "skp dd ueq" : "skp dd ueq st";
        *jax = "jaf";
        break;
    case IRC_LT:
        *first = zero ? "skp da gre" : "skp da gre sl";
        *second = zero ? "skp da ueq" : "skp da ueq sl";
        *third = zero ? "skp dd mlst" : "skp dd mlst st";
        *jax = "jan";
        break;
    case IRC_GT:
        *first = zero ? "skp gre sa" : "skp dl gre sa";
        *second = zero ? "skp da ueq" : "skp da ueq sl";
        *third = zero ? "skp mlst sd" : "skp dt mlst sd";
        break;
    case IRC_LE:
        *first = zero ? "skp da gre" : "skp da gre sl";
        *second = zero ? "skp da ueq" : "skp da ueq sl";
        *third = zero ? "skp mgre sd" : "skp dt mgre sd";
        *jax = "jan";
        break;
    default: /* IRC_GE */
        *first = zero ? "skp gre sa" : "skp dl gre sa";
        *second = zero ? "skp da ueq" : "skp da ueq sl";
        *third = zero ? "skp dd mgre" : "skp dd mgre st";
        break;
    }
}

/* The first skip and its jump.
 * Split out of long_cond_jump(); the code is unchanged. */
static void long_first_skip(emitter *em, const char *first, int zero, int usign, const char *jax,
                            int t_label)
{
    /* RULE: with 0 on the right the first skip on A and its jump are ONE instruction
 * from the start, JAN T or JAF T - not a skip and a jump that are made one
 * afterwards, as the comparison of a 16-bit value with 0 is.
 * WHY: the lists of address words stand where they stand with ONE word counted
 * for it: in LG the first list is written in front of 676, 124 words past the
 * call of 5INIT at 502, with "a4 >< 0" (JAF, 602) and "a4 <= 0" (JAN, 627) in
 * between; counted as two words each it would stand two words earlier (the
 * 16-bit rule is pool_shorten in emit100_regs.inc).
 * LIMIT: T is three words on, or one list further; always in reach. */
    if (zero && jax[0])
    {
        jump(em, t_label);
        set_last_jax(em, jax);
        em->items[em->nitems - 1].on_a = 1;
    }
    else
    {
        if (usign && strcmp(first, "skp da gre sl") == 0)
        {
            first = "skp da mgre sl"; /* 141445B */
        }
        else if (usign && strcmp(first, "skp dl gre sa") == 0)
        {
            first = "skp dl mgre sa"; /* 141454B */
        }
        else if (usign && strcmp(first, "skp gre sa") == 0)
        {
            first = "skp mgre sa"; /* 141450B */
        }
        insn(em, "%s", first);
        jump(em, t_label);
    }
}

/*
 * Jump to `l` if the relation between two 32-bit values holds (`when` = 1) or if it does
 * not (`when` = 0) (LP 3). The right side goes into L,T, the left side into A,D; then the
 * HIGH words are compared with sign and the LOW words without (MLST, MGRE). With F the
 * place to jump to when the relation "stay" does not hold and T the instruction behind
 * the last jump:
 *     =    SKP DA UEQ SL ; SKP DD EQL ST ; JMP F                        (LB 511-513)
 *     ><   SKP DA EQL SL ; JMP T ; SKP DD UEQ ST ; JMP F                (LB 541-544)
 *     <    SKP DA GRE SL ; JMP T ; SKP DA UEQ SL ; SKP DD MLST ST ; JMP F   (LB 572-576)
 *     >    SKP DL GRE SA ; JMP T ; SKP DA UEQ SL ; SKP DT MLST SD ; JMP F   (LB 624-630)
 *     <=   SKP DA GRE SL ; JMP T ; SKP DA UEQ SL ; SKP DT MGRE SD ; JMP F   (LB 656-662)
 *     >=   SKP DL GRE SA ; JMP T ; SKP DA UEQ SL ; SKP DD MGRE ST ; JMP F   (LB 727-733)
 * A jump when the relation HOLDS is the jump of the opposite relation, as for 16 bits:
 * "IF a4 < b4 OR v = 1" starts with the five words of >= (LG 1047-1053), "IF NOT (a4 <
 * b4)" the same (LG 1223-1227).
 * WITH THE CONSTANT 0 ON THE RIGHT nothing goes into L,T and the skips have no second
 * register; the first skip and its jump are one jump on A where the ND-100 has one:
 *     = 0  SKP DA UEQ ; SKP DD EQL ; JMP F                              (LB 756-760)
 *     >< 0 JAF T ; SKP DD UEQ ; JMP F                                   (LG 602-604)
 *     < 0  JAN T ; SKP DA UEQ ; SKP DD MLST ; JMP F                     (LB 1032-1035)
 *     > 0  SKP GRE SA ; JMP T ; SKP DA UEQ ; SKP MLST SD ; JMP F        (LB 1003-1007)
 *     <= 0 JAN T ; SKP DA UEQ ; SKP MGRE SD ; JMP F                     (LG 627-632)
 *     >= 0 SKP GRE SA ; JMP T ; SKP DA UEQ ; SKP DD MGRE ; JMP F        (LG 655-661)
 * The operands:
 *     a4 < b4          LDD I b4 ; COPY SD DT ; COPY SA DL ; LDD I a4    (LB 566-571)
 *     b4 = 5, b4 <= -3 SAT 5 ; COPY DL / SAT -3 ; COPY CM1 DL ; LDD I b4    (LB 1123-1125)
 *     b4 > 300, b4 > -200, a4 >= 70000   LDD * ; COPY SD DT ; COPY SA DL ; LDD I
 *                                                                       (LG 547-552)
 *     0 < a4           LDD I a4 ; to L,T ; LDD * (0 0): only on the right is 0 special
 *                                                                       (LG 730-733)
 *     a4 + b4 > c4     the sum ; STD ,B t ; LDD I c4 ; to L,T ; LDD ,B t    (LG 1313-1325)
 *     a4 > b4 + c4     the sum ; to L,T ; LDD I a4                      (LG 1364-1374)
 *     a4 + b4 > 5      the sum ; SAT 5 ; COPY DL ; the skips            (LQ 2225-2240)
 *     la(i) > b4       LDA I i ; SHA 1 ; STA ,B t ; LDD I b4 ; to L,T ; LDX ,B t ; LDD ,X I
 *                                                                       (LQ 2365-2374)
 *     a4 =: c4 ; IF b4 > c4    STD I c4 ; COPY SD DT ; COPY SA DL ; LDD I b4 (LN 772-776)
 * WHAT IS KNOWN BEHIND IT: the skips and jumps change no register, so the pair A,D is
 * known to hold the left side behind the relation if it was known in front of the first
 * skip ("DO WHILE b4 < c4 ; b4 + 1 =: b4" goes on with RINC DD, LG 1550-1555).
 * LIMIT: T is a label of this back end that only the one or two jumps of this relation
 * reach. Relations "without sign" between 32-bit values (ir.h, no_sign) were not
 * measured and are refused. A constant on the right goes into L,T with SAT from -127 to
 * 127: "b4 > 127" is SAT 127 ; COPY DL, "b4 > 128", "b4 > -128" and "b4 > -129" load a
 * pair (LR 1724-1726, 1755, 2007, 2041).
 */
static void long_cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    ir_cmp stay;
    int zero;
    int t_label = -1;
    int usign;
    const ir_var *d_known;
    const ir_var *z_known;
    int x_known;
    const char *first;
    const char *second;
    const char *third;
    const char *jax = "";
    size_t first_line;

    if (em->why)
    {
        return;
    }
    if (e->no_sign)
    {
        refuse(em, "a relation between 32-bit values that the front end marks as without "
                   "sign (not measured on PLANC-100)");
        return;
    }
    /* RULE: when one side is a 32-bit value of a type that is never negative (a RANGE
     * from 0 up that does not fit 16 bits), the HIGH words are compared without sign
     * too: MGRE in the first skip in place of GRE.
     * WHY: "r4 > q4" with two INTEGER RANGE (0:100000) is ... SKP DL MGRE SA ; JMP T ; SKP
     * DA UEQ SL ; SKP DT MLST SD ; JMP F (tests/oracle100 LT, listing 1047-1053); "r4 >
     * a4" with a4 an INTEGER4 the same (1101): one such operand is enough; "r4 < 5" SKP
     * DA MGRE SL (1172). A 16-bit value that is never negative and was widened does NOT
     * do this: "u > a4" is SKP DL GRE SA (LJ 1265).
     * "r4 <= q4" and "r4 >= q4" the same (LU 1175, 1227). With 0 on the right: "r4 > 0"
     * and "r4 >= 0" are SKP MGRE SA (LU 1307, 1377); "r4 < 0" and "r4 <= 0" keep the jump
     * on the sign of A, JAN (LU 1346, 1426) - the real compiler's code, though such a
     * value is never below 0.
     * LIMIT: the mark comes from the front end (lower.c, scalar_of: set for a 32-bit
     * range from 0 up when the layout is the ND-100's); a value that was worked out has
     * none, so "r4 + 1 > q4" is without sign because of q4 (LU 1542). */
    usign = (e->a->nonneg && e->a->kind != IRX_CONST && e->a->kind != IRX_WIDEN) ||
            (e->b->nonneg && e->b->kind != IRX_CONST && e->b->kind != IRX_WIDEN);
    stay = skip_relation(e, when);
    zero = long_rel_operands(em, e);
    if (zero < 0)
    {
        return;
    }

    d_known = em->d_var;
    z_known = em->z_var;
    x_known = em->x_frees;
    first_line = em->nitems;
    if (stay == IRC_EQ)
    {
        insn(em, zero ? "skp da ueq" : "skp da ueq sl");
        insn(em, zero ? "skp dd eql" : "skp dd eql st");
        jump(em, l);
    }
    else
    {
        t_label = own_label(em);
        long_skips(stay, zero, &first, &second, &third, &jax);
        long_first_skip(em, first, zero, usign, jax, t_label);
        em->items[em->nitems - 1].near = 1; /* no word of a list: pool_first */
        if (second)
        {
            insn(em, "%s", second);
        }
        insn(em, "%s", third);
        jump(em, l);
        label(em, t_label);
        /* behind T the registers are what they were in front of the first skip: only
         * skips and jumps stand between, on both ways to T */
        em->d_var = d_known;
        em->z_var = z_known;
        em->x_frees = x_known;
        em->dead = 0;
    }
    /* five words must be free in front of the next list: pool_first, P5 */
    if (first_line < em->nitems)
    {
        em->items[first_line].ahead = 5;
    }
}

/*
 * The end of a round of a FOR whose control variable has 32 bits (IRS_LOOP_UP, IRS_LOOP_DOWN;
 * tests/oracle100 XF01 to XF12). The variable is compared with the limit BEFORE it goes one
 * on - the loop ends when they are equal - the other way round from the 16-bit loop:
 *     limit into L,T       SAT c ; COPY DL (c from 0 to 127), SAT -c ; COPY CM1 DL (below 0),
 *                          a bigger constant LDD * (a pair) ; COPY SD DT ; COPY SA DL, a
 *                          32-bit data-element LDD I b4 ; COPY SD DT ; COPY SA DL
 *     the variable         LDD I k4
 *     SKP DD EQL ST ; JMP inc ; SKP DA UEQ SL ; JMP out
 *     inc:  RINC DD ; RADD ADC DA            (REVERSE: SAT -1 ; RADD ST DD ; RADD ADC DA ;
 *                                             AAA -1)
 *           STD I k4 ; JMP top
 *     out:
 * (XF01 565-577, XF05 565-601, XF06 561-574, XF10 601-614, XF11 575-611.) The two inner
 * jumps are a few words long and keep no word of a list (near, as in long_cond_jump).
 * LIMIT: a limit that is a constant or a 32-bit data-element; a 16-bit data-element as limit
 * makes the real compiler write the add-and-compare form (XF03): lower.c then asks for ++
 * (long_incr) and a relation, and this function is not used.
 */
static void long_loop_step(emitter *em, const ir_stmt *s, int down)
{
    lop v;
    lop lim;
    int32_t c;
    int l_inc;
    int l_out;

    if (is_const(s->e2, &c))
    {
        if (c >= -127 && c <= 127)
        {
            long_small_lt(em, (int)c);
        }
        else
        {
            ref(em, "ldd", long_pair(em, c));
            long_to_lt(em, 0);
        }
    }
    else if (long_is_place(s->e2))
    {
        long_gen(em, s->e2, &lim);
        long_load(em, &lim);
        long_to_lt(em, 0);
    }
    else
    {
        refuse(em, "FOR with a 32-bit control variable and a limit that is not a constant or a "
                   "32-bit data-element (not measured)");
        return;
    }
    long_gen(em, s->e, &v);
    long_load(em, &v);
    l_inc = own_label(em);
    l_out = own_label(em);
    insn(em, "skp dd eql st");
    jump(em, l_inc);
    em->items[em->nitems - 1].near = 1;
    insn(em, "skp da ueq sl");
    jump(em, l_out);
    em->items[em->nitems - 1].near = 1;
    label(em, l_inc);
    if (down)
    {
        insn(em, "sat -1");
        insn(em, "radd st dd");
        insn(em, "radd adc da");
        insn(em, "aaa -1");
    }
    else
    {
        insn(em, "rinc dd");
        insn(em, "radd adc da");
    }
    long_place_op(em, "std", s->e);
    jump(em, s->label);
    label(em, l_out);
    em->a_var = NULL;
}

/*
 * "++ k4" and "-- k4" as a statement, for a 32-bit data-element of the module or of the
 * frame: the add of a FOR whose limit is a 16-bit data-element (lower.c).
 *     LDD I k4 ; RINC DD ; RADD ADC DA ; STD I k4         (XF03 601-604, XF25)
 * and down  SAT -1 ; COPY CM1 DL ; LDD I k4 ; RADD ST DD ; RADD ADC SL DA ; STD I k4  (XF26,
 * XF27; the pair known in A,D has no LDD).
 * LIMIT: only as a statement; the value of the expression is not used.
 */
static void long_incr(emitter *em, const ir_expr *e)
{
    lop v;
    long_gen(em, e->b, &v);
    if (e->kind == IRX_INCR)
    {
        long_free_a(em); /* what waits in A,D is saved in front of the LDD (XP11) */
        long_load(em, &v);
        insn(em, "rinc dd");
        insn(em, "radd adc da");
    }
    else
    {
        /* the minus one of "a4 - 1": SAT -1 ; COPY CM1 DL, then the variable, then the add
         * (XF26: SAT -1 ; COPY CM1 DL ; RADD ST DD ; RADD ADC SL DA ; STD I) - not the
         * "SAT -1 ; RADD ST DD ; RADD ADC DA ; AAA -1" of the loop that counts down */
        long_small_lt(em, -1);
        long_free_a(em); /* behind the SAT -1 ; COPY CM1 DL, in front of the LDD (XP13) */
        long_load(em, &v);
        long_add_lt(em);
    }
    long_place_op(em, "std", e->b);
}

/*
 * "++ la(k)", "-- la(i)" as a statement, la a 32-bit array of the module.
 * RULE: the address of the element into X, the pair changed there with LDD ,X 0 ... STD ,X 0.
 * The index a constant 0..63: LDX * (the address word) ; AAX 2k. The index a 16-bit
 * data-element of the module: LDA I i ; SHA 1 ; LDX * ; RADD SA DX. ++ is RINC DD ; RADD ADC
 * DA; -- is SAT -1 ; COPY CM1 DL ; RADD ST DD ; RADD ADC SL DA, after the LDD.
 * WHY: PLANC-100 F, tests/oracle100 XI18 (`++ la(2)`: LDX * ; AAX 4 ; LDD ,X 0 ; RINC DD ;
 * RADD ADC DA ; STD ,X 0, the same as the value form of XI11) and XI20 (`-- la(i)`: LDA I i ;
 * SHA 1 ; LDX * ; RADD SA DX ; LDD ,X 0 ; SAT -1 ; COPY CM1 DL ; RADD ST DD ; RADD ADC SL DA ;
 * STD ,X 0), measured 2026-12-23.
 * LIMIT: those two index forms only; -- with a constant index and ++ with a data-element
 * index are the same parts put together, not measured one by one.
 */
static int long_incr_elem_statement(emitter *em, const ir_expr *e)
{
    const ir_expr *el;
    const ir_expr *idx;
    int32_t k = 0;
    int is_k;
    if ((e->kind != IRX_INCR && e->kind != IRX_DECR) || e->size != 4)
    {
        return 0;
    }
    el = e->b;
    if (el == NULL || el->kind != IRX_ELEM || el->size != 4 || el->a == NULL ||
        el->a->kind != IRX_VAR || el->a->var == NULL || !el->a->var->is_array ||
        el->a->var->external || el->a->var->is_record || el->a->value % 2 != 0)
    {
        return 0;
    }
    idx = index_16(el->b);
    if (idx == NULL)
    {
        return 0;
    }
    is_k = is_const(idx, &k);
    if (is_k ? (k < 0 || k > 63) : !(idx->size == 2 && is_global(em, idx)))
    {
        return 0;
    }
    if (!is_k)
    {
        eval(em, idx);
        insn(em, "sha 1");
    }
    ref(em, "ldx", base_word_eq(em, el->a->var, el->a->value, el->a->equiv));
    if (!is_k)
    {
        insn(em, "radd sa dx");
    }
    else if (k != 0)
    {
        insn(em, "aax %d", (int)(2 * k));
    }
    insn(em, "ldd ,x 0");
    if (e->kind == IRX_INCR)
    {
        insn(em, "rinc dd");
        insn(em, "radd adc da");
    }
    else
    {
        insn(em, "sat -1");
        insn(em, "copy cm1 dl");
        insn(em, "radd st dd");
        insn(em, "radd adc sl da");
    }
    insn(em, "std ,x 0");
    em->a_var = em->t_var = NULL;
    return 1;
}
