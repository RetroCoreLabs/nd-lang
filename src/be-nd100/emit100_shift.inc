/*
 * emit100_shift.inc - NOT (every bit turned), ABS, SHIFT and ** on 16-bit and on 32-bit
 * values. Part of emit100.c (included there, after emit100_long.inc: it uses eval(), the
 * pair functions long_gen / long_hold / long_load / long_free_a, slot_get, need_x,
 * frees_add and error_exit).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE (probes XN, XS, XA
 * and XP of tests/oracle100, the linker's LIST-BRF-CODE of the real object; the numbers
 * in brackets are listing addresses). Measurements: docs/measurements/shift-abs-pow-2026-10-18.md.
 *
 * NOT (IRX_INV) turns every bit with the machine's COPY CM1:
 *     NOT i =: j       SAA 5 ; STA i ; COPY CM1 SA DA ; STA j                 (XN01 510)
 *     NOT a4 =: b4     LDD I a4 ; COPY CM1 SA DA ; COPY CM1 SD DD ; STD I b4  (XN07 550-551)
 *   The 32-bit one turns A first, then D. Nothing else: no mask, no folding.
 *
 * ABS (IRX_ABS) is a jump over the minus:
 *     ABS i            LDA I i ; JAP * 2 ; COPY CM2 SA DA                     (XA01 510-511)
 *     ABS a4           LDD I a4 ; JAP * 3 ; COPY CM2 SD DD ; COPY ADC CM1 SA DA  (XA05 510-512)
 *   The minus is the one of IRX_NEG, written with the same words (146755B for 16 bits;
 *   146711B and 147355B for 32 bits).
 *
 * SHIFT (IRX_SHIFT). The machine's shift instruction has a 6-bit count field (bits 0 to 5,
 * a right shift is the count taken as a 6-bit number with sign) and the real compiler
 * uses ONLY those six bits of the count, with no test:
 *     a constant count c   the instruction with field c AND 63: SHA 154400B + f for 16
 *                          bits, SAD 154600B + f for 32 bits, SHA ZIN 156400B + f for a
 *                          16-bit value that is never negative (zeros come in from the
 *                          left). Count 0 is written (SHA 0); 32 is the field 40B (SHR 40B
 *                          = a right shift by 32); 64 is field 0; -33 is field 37B (a left
 *                          shift by 31); 300 is field 54B (XS01 to XS29).
 *     any other count      the count is worked out into A (its low word for a 32-bit
 *                          count: COPY SD DA), then
 *                              AND (the word 77B) ; ADD (the word 154400B, 154600B or
 *                              156400B) ; COPY SA DT ; <the left side into A or A,D> ;
 *                              EXR ST
 *                          - the count word is made into the instruction in T and
 *                          EXECUTED (XS30 and the next). Both words are words of the list
 *                          of address words, one new word every time (a number).
 *     the order            the COUNT first, then the left side - except that a left side
 *                          that has to be worked out is worked out and put into a word of
 *                          the stack element before the count (STA ,B t / STD ,B t), and
 *                          taken back after it:
 *                              i SHIFT j        count ; AND ; ADD ; COPY SA DT ; LDA I i ; EXR ST
 *                              (i+1) SHIFT j    LDA I i ; AAA 1 ; STA ,B t ; count ... ; LDA ,B t
 *                              la(i) SHIFT j    the doubled index into A and then STA ,B t,
 *                                               count ..., LDX ,B t ; LDD ,X I ; EXR ST
 *     the spill            when the count is not a plain data-element, a local or a
 *                          constant - it was worked out, is an element, is a call, or is
 *                          32 bits - the instruction word is also put into a word of the
 *                          stack element (STA ,B t) behind COPY SA DT, and nothing reads
 *                          it. The word is taken like every word for a waiting value
 *                          (slot_get) and given back after the EXR (XS34, XS36, XS40).
 *   The size of the result is the size of the LEFT side whatever the count is: i SHIFT a4
 *   is a 16-bit shift, widened after (lower.c, shift).
 *
 * ** (IRX_POW) calls a library routine, the EXPONENT as the one parameter word 6 of the
 * new stack element (like the right operand of 5IMU) and the base in A or in A,D:
 *     base 16 bits         5IXI       result in A
 *     base 32 bits         5DIXDI     result in A,D
 *   The exponent is ONE word for both: a 32-bit exponent is stored as its low word
 *   (COPY SD DA), a constant 0 is STZ ,X 6, any other is worked out into A.
 *     i ** j          (j in A) LDX ,B -176 ; STA ,X 6 ; LDA I i ; JPL I (5IXI ; JPL I (5ERET
 *     (i+1) ** 2      LDA I i ; AAA 1 ; STA ,B t ; SAA 2 ; LDX ,B -176 ; STA ,X 6 ; LDA ,B t ; JPL ...
 *     a4 ** 3         SAA 3 ; LDX ,B -176 ; STA ,X 6 ; LDD I a4 ; JPL I (5DIXDI ; JPL I (5ERET
 *     i ** 0          LDX ,B -176 ; STZ ,X 6 ; LDA I i ; JPL ...
 *     2 ** a4         the constant 2 is a 16-bit base: COPY SD DA ; LDX ; STA ,X 6 ; SAA 2 ; JPL
 *                     I (5IXI ; SAD SHR 20 (widened for the store into a 32-bit place)
 *   Like 5IMU the call is a call: inside an argument that is not the first FREES is moved
 *   past the words already written (frees_add), the result waits while it is moved back.
 *
 * NOT BUILT, refused by name: a BYTES element or a value that is not a plain element on
 * the left of a SHIFT with a count that is worked out; a store inside an operand; a 32-bit
 * exponent as a constant; an operand of one byte.
 */

/* the shift instruction words with count 0 (ND-06.014.2A; XS probes) */
#define W_SHA     0154400u
#define W_SAD     0154600u
#define W_SHA_ZIN 0156400u

/* The shift instruction `base` with the count c: its 6-bit field is c AND 63. Written as
 * the assembler's text where that is one word the real compiler also writes (a field
 * from 0 to 31 is a left shift, from 33 to 63 a right shift by 64 - field), else as the
 * word itself. A right shift is written with a negative count ("sha -3"), never as
 * "sha shr 3": nd100-as since b4539ab (its fix 6) writes SHR n as 200B minus n, with bit 6
 * set, as ND's assemblers do, while the real PLANC-100 objects hold the plain 6-bit
 * negative count here (e2e_nd100: DF1, PKM1 to PKM5, XS1 ... 154077B, not 154177B). */
static void shift_const(emitter *em, uint32_t base, int32_t c)
{
    unsigned f = (unsigned)((uint32_t)c & 63u);
    const char *name = base == W_SHA ? "sha" : base == W_SAD ? "sad" : "sha zin";
    if (f <= 31u)
    {
        insn(em, "%s %u", name, f);
    }
    else if (f != 32u)
    {
        insn(em, "%s -%u", name, 64u - f);
    }
    else
    {
        insn(em, ".word 0%o", base | f);
    }
}

/*
 * The count b into the instruction word in T: b into A (the low word of a 32-bit one),
 * AND 77B, ADD the instruction with count 0, COPY SA DT. Returns the word the instruction
 * was also put into (the "spill"), or 0 when the count is a plain 16-bit data-element,
 * local or constant (see the head of this file).
 */
static int shift_count(emitter *em, const ir_expr *b, uint32_t base)
{
    int t = 0;
    eval(em, b);
    ref(em, "and", constant_word(em, 63));
    ref(em, "add", constant_word(em, (int32_t)base));
    insn(em, "copy sa dt");
    if (!(b->size == 2 && is_simple(em, b)))
    {
        t = slot_get(em, 1);
        insn(em, "sta ,b %d", t);
    }
    return t;
}

/* ---- NOT and ABS ---------------------------------------------------------------------- */

/* NOT of a 16-bit value into A. */
static void word_inv(emitter *em, const ir_expr *e)
{
    eval(em, e->a);
    insn(em, "copy cm1 sa da"); /* 146355B */
}

/* "JAP * n" over the minus: a jump on A that is never a skip and a jump, to a label that
 * is a few words on. A and the pair are unknown at the label; X is what it was: the minus
 * changes no X, and the real compiler writes no LDX behind it ("r2(1, ABS i)" is LDA I i ;
 * JAP * 2 ; COPY CM2 SA DA ; STA ,X 7 - tests/oracle100 XX73, XX4). abs_jump returns the
 * label, abs_label puts it down. */
static int abs_jump(emitter *em)
{
    int l = own_label(em);
    jump(em, l);
    set_last_jax(em, "jap");
    em->items[em->nitems - 1].on_a = 1;
    em->items[em->nitems - 1].near = 1; /* no word of a list is kept for it */
    return l;
}

static void abs_label(emitter *em, int l, int x_known)
{
    label(em, l);
    em->x_frees = x_known;
}

/* ABS of a 16-bit value into A. */
static void word_abs(emitter *em, const ir_expr *e)
{
    int l;
    int x_known;
    eval(em, e->a);
    x_known = em->x_frees;
    l = abs_jump(em);
    /* 146755B, as in IRX_NEG: nd100-as writes "cm2" as another word */
    insn(em, "copy cm1 ad1 sa da");
    abs_label(em, l, x_known);
}

/* ---- SHIFT ---------------------------------------------------------------------------- */

/* SHIFT of a 16-bit value into A. */
static void word_shift(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;
    uint32_t base = e->no_sign ? W_SHA_ZIN : W_SHA;
    int32_t v;
    int ta = 0;
    int tc;

    if (has_store(a) || has_store(b))
    {
        refuse(em, "a store inside SHIFT (the order the real compiler works the operands "
                   "out in is not measured)");
        return;
    }
    if (is_const(b, &v))
    {
        eval(em, a);
        shift_const(em, base, v);
        return;
    }
    /* RULE: a left side that is a constant, a data-element or an element of a word array
     * whose index needs no A is loaded LAST, behind the count: "ia(2) SHIFT j" is
     * count ; COPY SA DT ; SAX 2 ; LDA ,X I ia ; EXR ST, "ia(i) SHIFT j" LDX I i ; LDA
     * ,X I (XXA1, XXA2). Anything else that is worked out waits in a word. */
    if (!is_simple(em, a) && !is_elem_operand(em, a))
    {
        if (a->kind == IRX_ELEM || byte_elem(a) != NULL || rec_is_operand(em, a))
        {
            refuse(em, "SHIFT of an array element (BYTES, or an index that is worked out) "
                       "by a count that is worked out (not measured)");
            return;
        }
        eval(em, a);
        ta = temp_get(em);
        insn(em, "sta ,b %d", ta);
    }
    tc = shift_count(em, b, base);
    if (ta)
    {
        insn(em, "lda ,b %d", ta);
    }
    else
    {
        eval(em, a);
    }
    insn(em, "exr st");
    if (tc)
    {
        slot_free(em, tc);
    }
    if (ta)
    {
        temp_put(em);
    }
}

/* SHIFT of a 32-bit value into A,D. */
static void long_shift(emitter *em, const ir_expr *e)
{
    lop a;
    int32_t v;
    int tc;

    if (has_store(e->b) || long_has_store(e->a))
    {
        refuse(em, "a store inside SHIFT (the order the real compiler works the operands "
                   "out in is not measured)");
        return;
    }
    long_gen(em, e->a, &a);
    if (is_const(e->b, &v))
    {
        long_load(em, &a);
        shift_const(em, W_SAD, v);
        return;
    }
    long_hold(em, &a);
    long_free_a(em);
    tc = shift_count(em, e->b, W_SAD);
    long_load(em, &a);
    insn(em, "exr st");
    if (tc)
    {
        slot_free(em, tc);
    }
}

/* ---- NOT and ABS on 32 bits ------------------------------------------------------------ */

static void long_inv(emitter *em, const ir_expr *e)
{
    lop d;
    long_gen(em, e->a, &d);
    long_load(em, &d);
    insn(em, "copy cm1 sa da"); /* 146355B: A first */
    insn(em, "copy cm1 sd dd"); /* 146311B */
}

static void long_abs(emitter *em, const ir_expr *e)
{
    lop d;
    int l;
    int x_known;
    long_gen(em, e->a, &d);
    long_load(em, &d);
    x_known = em->x_frees;
    l = abs_jump(em);
    insn(em, "copy cm1 ad1 sd dd"); /* 146711B: COPY CM2 SD DD */
    insn(em, "copy adc cm1 sa da"); /* 147355B */
    abs_label(em, l, x_known);
}

/* ---- ** -------------------------------------------------------------------------------- */

/* The exponent into word 6 of the new stack element (0 as STZ). */
static void pow_exponent(emitter *em, const ir_expr *b, int wide, int zero)
{
    if (zero)
    {
        need_x(em);
        insn(em, "stz ,x %d", X_PARAM);
    }
    else
    {
        if (wide)
        {
            long_free_a(em);
        }
        eval(em, b);
        need_x(em);
        insn(em, "sta ,x %d", X_PARAM);
    }
}

/* The base into A (A,D when wide): from the held value, the word that waited, the described
 * element or by eval. */
static void pow_load_base(emitter *em, const ir_expr *e, int wide, lop *a, int ta,
                          part100 *base_part)
{
    int base_described = base_part->where != PW_NONE;

    if (wide)
    {
        long_load(em, a);
    }
    else if (ta)
    {
        insn(em, "lda ,b %d", ta);
        temp_put(em);
    }
    else if (base_described)
    {
        /* the index from wherever the description left it, then the element */
        pair_index_x(em, base_part);
        if (base_part->el.bytes)
        {
            bytes_base(em, &base_part->el);
            insn(em, "lbyt");
        }
        else
        {
            elem_op(em, "lda", &base_part->el);
        }
        pair_index_done(em, base_part);
    }
    else
    {
        eval(em, e->a);
    }
}

/* Gives FREES back after the call of 5IXI / 5DIXDI; the result waits in a word meanwhile. */
static void pow_release(emitter *em, int wide, int bump)
{
    int tr;

    if (bump)
    {
        if (wide)
        {
            tr = slot_get(em, 2);
            insn(em, "std ,b %d", tr);
            frees_add(em, -bump);
            insn(em, "ldd ,b %d", tr);
            slot_free(em, tr);
        }
        else
        {
            tr = temp_get(em);
            insn(em, "sta ,b %d", tr);
            frees_add(em, -bump);
            insn(em, "lda ,b %d", tr);
            temp_put(em);
        }
    }
}

/*
 * The exponent into word 6 of the new stack element, the base into A or A,D, the call.
 * `wide`: the base is 32 bits (5DIXDI, the result in A,D), else 16 (5IXI, A).
 */
static void pow_call(emitter *em, const ir_expr *e, int wide)
{
    const ir_expr *b = e->b;
    int32_t v;
    lop a;
    int ta = 0;
    int outer_at = em->block_at;
    int bump = 0;
    int zero;
    part100 base_part;

    base_part.where = PW_NONE; /* "not described" until pair_describe says otherwise */
    if (has_store(b) || (wide ? long_has_store(e->a) : has_store(e->a)))
    {
        refuse(em, "a store inside ** (the order the real compiler works the operands out "
                   "in is not measured)");
        return;
    }
    if (is_const(b, &v) && b->size != 2)
    {
        refuse(em, "** with an exponent beyond 16 bits (not measured)");
        return;
    }
    zero = is_const(b, &v) && v == 0;
    if (outer_at > X_PARAM)
    {
        if (wide)
        {
            long_free_a(em);
        }
        bump = outer_at;
        frees_add(em, bump);
    }
    em->block_at = 0;
    if (wide)
    {
        long_gen(em, e->a, &a);
        long_hold(em, &a);
    }
    else if (pair_kind_of(em, e->a) == PK_ELEM)
    {
        /*
         * THE BASE IS AN ARRAY ELEMENT (word, or BYTES under the widening). RULE: it is
         * described first, as the operand of a pair is (emit100_pair.inc step 1): an index
         * "data-element +- constant" goes into X (it waits there), any other worked-out
         * index into A (it waits there); the exponent follows, and the hook saves what waits
         * in the first line that changes that register (STX ,B t / STA ,B t). The element
         * is loaded last, from X, loaded again from its word. An index that is a constant,
         * a data-element or an element is described by nothing: the exponent comes first
         * and the whole element after it (the old order of this function).
         * WHY (PLANC-100 F; tests/oracle100 XXA3, XQ01 to XQ22):
         *   ia(i + 1) ** j      LDX I i ; AAX 1 ; LDA I j ; STX ,B t ; LDX ,B -176 ; STA ,X 6 ;
         *                       LDX ,B t ; LDA ,X I ia ; JPL I (5IXI                (XQ01)
         *   ia(i + 1) ** ia(i)  LDX I i ; AAX 1 ; STX ,B t ; LDX I i ; LDA ,X I ia ; LDX ,B -176
         *                       ; STA ,X 6 ; LDX ,B t ; LDA ,X I ia ...             (XQ12)
         *   ia(i + j) ** 2      LDA I i ; ADD I j ; STA ,B t ; SAA 2 ; LDX ,B -176 ; STA ,X 6 ;
         *                       LDX ,B t ; LDA ,X I ia ...                          (XQ05)
         *   bs(i + 1) ** 2      ... SAA 2 ; STX ,B t ; LDX ,B -176 ; STA ,X 6 ; LDX ,B t ;
         *                       LDT * ; LBYT ...                                    (XQ10)
         *   bs(i) ** 2          SAA 2 ; LDX ,B -176 ; STA ,X 6 ; LDX I i ; LDT * ; LBYT (XQ17)
         * LIMIT: an array of the module or an array parameter with a 16-bit index; the
         * 32-bit base is the other branch.
         */
        pair_describe(em, &base_part, e->a);
        if (em->why)
        {
            return;
        }
    }
    else if (!is_simple(em, e->a) && !is_elem_operand(em, e->a))
    {
        eval(em, e->a);
        ta = temp_get(em);
        insn(em, "sta ,b %d", ta);
    }
    pow_exponent(em, b, wide, zero);
    pow_load_base(em, e, wide, &a, ta, &base_part);
    ref(em, "jpl i", library(em, wide ? "5DIXDI" : "5IXI"));
    error_exit(em, em->on_force);
    em->x_frees = 0;
    pow_release(em, wide, bump);
    em->block_at = outer_at;
}

static void word_pow(emitter *em, const ir_expr *e)
{
    pow_call(em, e, 0);
}

static void long_pow(emitter *em, const ir_expr *e)
{
    pow_call(em, e, 1);
}
