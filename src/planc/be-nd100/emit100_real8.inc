/*
 * emit100_real8.inc - REAL8 of PLANC-100 F (BUGS.md B3, the ND-100 part). Included by emit100.c.
 *
 * WHAT A REAL8 IS ON THE ND-100 (measured, probe tests/oracle100 R8N01, the real object read
 * from the BRF-LINKER's code list): four words in memory, in the 55-bit form that 5RCVD makes
 * for OUTPUT of a REAL (src/planc/fe/realnum100.h nd100_real_wide: word 0 the sign, the exponent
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
 *                      for 5DSUB and 5DMUL; R8N02 for 5DDIV: "d / e", "f / d * e")
 *   OUTPUT(1,'F8.3',d) (10)  the head as for a REAL (X+6 to X+11), then LDA (d) ; STA ,X 12 ;
 *                      JPL I (5UTRE ; JPL I (5ERET: the library gets the address of d itself,
 *                      no 5RCVD
 *
 * The second slice (R8N02 to R8N11; docs/measurements/real8-nd100-2026-11-29.md section 4):
 * /, all six relations, a right operand worked out first, locals, elements of a REAL8 ARRAY
 * of the module, a record component, -d, ABS d and d ** k; each is copied where it is made.
 *
 * The third slice (R8N06, RD90, RD95; the measurement, section 6): a REAL8 parameter, in-value
 * and out-value are each the ADDRESS of the four words, one word; a call, a REAL ARRAY or REAL8
 * ARRAY parameter and a store used as a value beside the other floating type.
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
           e->var != NULL && !e->var->external && e->size == 8 && e->value == 0 &&
           !e->var->is_record && !e->var->is_array;
}

/* A REAL8 component of a record data-element of the module, at word w = value / 2 from 1 to
 * 127 (R8N08: p.x at word 1). */
static int r8_is_comp(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_VAR && e->real == IR_REAL_D && e->size == 8 &&
           e->var != NULL && !e->var->external && e->var->is_record && !e->var->is_array &&
           e->value > 0 && e->value % 2 == 0 && e->value / 2 <= 127 && !e->rec_nested;
}

/* A REAL8 component of a record inside a record of the module, "o . i . x" (ir.h,
 * rec_nested): the address is LDA (o) ; AAA i ; AAA x, one AAA for the word of each record
 * (R8N4H lines 16 and 17, INPUT and OUTPUT; both words above 0, the front end refuses the
 * rest). Taken by INPUT and OUTPUT only; its other uses were not measured. */
static int r8_is_comp2(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_VAR && e->real == IR_REAL_D && e->size == 8 &&
           e->var != NULL && !e->var->external && e->var->is_record && !e->var->is_array &&
           e->rec_nested && e->rec_inner > 0 && e->rec_inner % 2 == 0 &&
           e->rec_inner / 2 <= 127 && e->value > e->rec_inner && e->value % 2 == 0 &&
           (e->value - e->rec_inner) / 2 <= 127;
}

/* A REAL8 component at word 0 of a record data-element of the module: its address is the
 * record's own, LDA (p) with no AAA (R8N4F line 17 OUTPUT, R8N4I lines 12 and 13 INPUT and
 * OUTPUT). Taken by INPUT, OUTPUT and a literal stored into it (r8_store: R8N4X line 12,
 * R8N4U line 16); its other uses were not measured. */
static int r8_is_comp0(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_VAR && e->real == IR_REAL_D && e->size == 8 &&
           e->var != NULL && !e->var->external && e->var->is_record && !e->var->is_array &&
           e->value == 0 && e->shape == 0 && !e->rec_nested;
}

/* A REAL8 local of a routine: four words of the frame (R8N05). */
static int r8_is_local(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_LOCAL && e->real == IR_REAL_D && e->size == 8 &&
           e->shape == 0 && !e->addr_slot && !e->in_record;
}

/* A REAL8 place that is an operand as it is: a data-element of the module or a local. */
static int r8_is_place(const ir_expr *e)
{
    return r8_is_var(e) || r8_is_local(e);
}

/* An element of a REAL8 ARRAY of the module with the lowest index 0 and a 16-bit index
 * (R8N07). */
/* An element of a REAL8 ARRAY parameter with a constant index (r8_is_elem): its address is
 * the first word of the descriptor + 4k (tests/oracle100 RD90: "b(1) =: r" is LDA ,B -167 ;
 * AAA 4 ; JPL I (5DCVR). An index that is worked out (R8N15 line 12: "a(i + 1) =: d" is
 * LDA I i ; AAA 1 ; SHA 2 ; STA ,B t ; LDA ,B a ; ADD ,B t, as for an array of the module
 * with LDA ,B a in place of LDA (w)); a constant index outside 0 to 31 was not measured. */
static int r8_is_pelem(const ir_expr *e)
{
    int32_t k;
    const ir_expr *ix = e != NULL ? index_16(e->b) : NULL;
    return e != NULL && e->kind == IRX_ELEM && e->real == IR_REAL_D && e->size == 8 &&
           e->a != NULL && e->a->kind == IRX_DESC && e->a->var == NULL && ix != NULL &&
           (is_const(ix, &k) ? (k >= 0 && k <= 31) : !has_store(ix));
}

/* 1: the element e (r8_is_pelem) is of a REAL8 ARRAY declared in the routine, not of an array
 * parameter: its frame word is one of the routine's arrays (emit100_arrays.inc). Both are
 * reached through their frame word the same way (R8N30, R8N32); this tells them apart where
 * only one of the two was measured. */
static int r8_in_local_array(const emitter *em, const ir_expr *e)
{
    int i;
    for (i = 0; i < em->narr; i++)
    {
        if ((int32_t)em->arr[i]->offset == e->a->value)
        {
            return 1;
        }
    }
    return 0;
}

static int r8_is_elem(const ir_expr *e)
{
    if (r8_is_pelem(e))
    {
        return 1;
    }
    return e != NULL && e->kind == IRX_ELEM && e->real == IR_REAL_D && e->size == 8 &&
           e->a != NULL && e->a->kind == IRX_VAR && e->a->var != NULL && e->a->var->is_array &&
           !e->a->var->external && e->a->var->lower == 0 && e->a->value == 0 &&
           index_16(e->b) != NULL && !has_store(index_16(e->b));
}

/* An element whose index is a constant k with 4k in the range of AAA; *k gets it. */
static int r8_elem_const(const ir_expr *e, int32_t *k)
{
    return r8_is_elem(e) && is_const(index_16(e->b), k) && *k >= 0 && *k <= 31;
}

/* The address of an element into A (R8N07):
 *   w(0)   LDA (w)                        (line 12, the same word of the list as for w)
 *   w(k)   LDA (w) ; AAA 4k               (lines 12 to 14)
 *   w(i)   i in A ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t   (line 12) */
static void r8_elem_addr(emitter *em, const ir_expr *x)
{
    int32_t k;
    if (r8_is_pelem(x) && r8_elem_const(x, &k))
    {
        insn(em, "lda ,b %d", frame_at(em, x->a->value));
        if (k != 0)
        {
            insn(em, "aaa %d", (int)(4 * k));
        }
        em->a_var = NULL;
        return;
    }
    if (r8_elem_const(x, &k))
    {
        ref(em, "lda", address_of_x(em, x->a));
        if (k != 0)
        {
            insn(em, "aaa %d", (int)(4 * k));
        }
        em->a_var = NULL;
        return;
    }
    {
        int t;
        eval(em, index_16(x->b));
        insn(em, "sha 2");
        em->a_var = NULL;
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        if (r8_is_pelem(x))
        {
            insn(em, "lda ,b %d", frame_at(em, x->a->value)); /* R8N15 line 12 */
        }
        else
        {
            ref(em, "lda", address_of_x(em, x->a));
        }
        insn(em, "add ,b %d", t);
        temp_put(em);
        em->a_var = NULL;
    }
}

/* A REAL8 parameter or in-value of the routine: its word of the frame holds the ADDRESS of
 * the four words (R8N06: in "plus(x, y)" x + y is LDA ,B -171 ; LDX ,B -176 ; STA ,X 6 ; LDA
 * ,B -172 ; JPL I (5DADD; "twice" starts STA ,B -172 and @ + @ is LDA ,B -172 twice). */
static int r8_is_ref(const ir_expr *e)
{
    /* value 0 only: the whole REAL8 the word points at. A component of a record parameter
     * (value > 0) is r8_is_refcomp; R8N49 showed it needs AAA w behind LDA ,B a. */
    return e != NULL && e->kind == IRX_AT && e->real == IR_REAL_D && e->size == 8 &&
           e->a != NULL && e->a->kind == IRX_LOCAL && e->a->addr_slot && e->value == 0;
}

/* A REAL8 component at word w = value / 2 (1 to 127) of a record reached through the
 * address in a frame word (a record WRITE parameter): its address is LDA ,B a ; AAA w
 * (R8N49 line 10, INPUT into q.x at word 1). Taken by INPUT only (input_real8). */
static int r8_is_refcomp(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_AT && e->real == IR_REAL_D && e->size == 8 &&
           e->a != NULL && e->a->kind == IRX_LOCAL && e->a->addr_slot && e->value > 0 &&
           e->value % 2 == 0 && e->value / 2 <= 127;
}

/* q.x at word 0 of a record reached through the address in a frame word (a record WRITE
 * parameter): an r8_is_ref that the front end marks as a component (ir.h rec_comp). INPUT
 * and OUTPUT take it as r8_is_ref, the same code as for a whole REAL8 parameter (R8N4F); a
 * literal into it and it into a REAL8 of the module go as r8_is_refcomp, with no AAA
 * (R8N4R lines 11 and 12, R8N4U line 11). */
static int r8_is_refcomp0(const ir_expr *e)
{
    return r8_is_ref(e) && e->rec_comp;
}

/* A REAL8 component of a record that is a whole local of the routine (lower.c sets lo, the
 * frame offset of the record, and hi = 1 for that case only), at word 0 to 127 of it: its
 * address is COPY SB DA ; AAA r ; AAA w (R8N48 line 12), at word 0 COPY SB DA ; AAA r with
 * no second AAA (R8N4E lines 12 and 13). Taken by INPUT and OUTPUT only. */
static int r8_is_lcomp(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_LOCAL && e->real == IR_REAL_D && e->size == 8 &&
           e->in_record && e->hi == 1 && e->shape == 0 && !e->addr_slot &&
           e->value >= e->lo && (e->value - e->lo) % 2 == 0 && (e->value - e->lo) / 2 <= 127;
}

/* A 16-bit INTEGER local of the routine as it is (not a component, not a parameter's
 * address word): "LDA ,B j" (R8N46 line 9, R8N4L line 13). */
static int input_plain_local(const ir_expr *e)
{
    return e->kind == IRX_LOCAL && e->size == 2 && !e->real && !e->in_record && !e->addr_slot &&
           e->shape == 0;
}

/* x of an element of an ARRAY of records of the module: a REAL8 component at word w =
 * value / 2 (0 to 127); lower.c gives IRX_AT over IRX_ADDR of the element. Its address is
 * the address of the element as rec_addr_rec_elem makes it, then AAA w, no AAA at word 0
 * (5-word records):
 *     INPUT into ar(i).x, i an INTEGER of the module   LDA I i ; MPY (5 ; STA ,B t ;
 *                                                      LDA (ar) ; ADD ,B t ; AAA 1
 *                                                                          (R8N4A line 13)
 *     INPUT into ar(j).x, j an INTEGER local           LDA ,B j ; MPY (5 ; STA ,B t ;
 *                                                      LDA (ar) ; ADD ,B t ; AAA 1
 *                                                                          (R8N4L line 13)
 *     INPUT into ar(2).x                               LDA (ar) ; AAA 12 ; AAA 1
 *                                                                          (R8N4D line 11)
 *     OUTPUT of ar(2).x                                LDA (ar) ; AAA 12 ; AAA 1
 *                                                              (R8N4A line 14, R8N4D line 12)
 *     INPUT into and OUTPUT of ar(i).x, x at word 0    LDA I i ; MPY (5 ; STA ,B t ;
 *                                                      LDA (ar) ; ADD ,B t
 *                                                                    (R8N4M lines 13 and 14)
 * Returns 0 (not such a component), 1 (a constant index other than 0), 2 (an INTEGER of the
 * module) or 3 (an INTEGER local); *w gets the word. Which pairings of kind and word are
 * taken is what was measured: r8_aelem_in_ok, r8_aelem_out_ok. */
static int r8_aelem_kind(emitter *em, const ir_expr *p, int *w)
{
    relem re;
    const ir_expr *el;
    if (p == NULL || p->kind != IRX_AT || p->real != IR_REAL_D || p->size != 8 ||
        p->value < 0 || p->value % 2 != 0 || p->value / 2 > 127 || p->a == NULL ||
        p->a->kind != IRX_ADDR)
    {
        return 0;
    }
    el = p->a->a;
    if (el == NULL || el->kind != IRX_ELEM || el->size != 1 || el->a == NULL ||
        el->a->kind != IRX_VAR || el->a->var == NULL || !el->a->var->is_array ||
        el->a->var->external || el->a->var->elem_size < 2 || !rec_elem_parse(el, &re) ||
        re.frame || re.rs <= 1)
    {
        return 0;
    }
    *w = (int)(p->value / 2);
    if (re.cst)
    {
        return re.c != 0 ? 1 : 0;
    }
    if (is_global(em, re.idx))
    {
        return 2;
    }
    return input_plain_local(re.idx) ? 3 : 0;
}

/* The pairings measured for INPUT: kind 2 at words 1 and 0 (R8N4A, R8N4M), kind 3 at word 1
 * (R8N4L) and 0 (R8N4N line 14: LDA ,B -172 ; MPY (5 ; STA ,B -171 ; LDA (ar) ; ADD ,B -171),
 * kind 1 at word 1 (R8N4D) and 0 (R8N4N line 13: LDA (ar) ; AAA 12). */
static int r8_aelem_in_ok(emitter *em, const ir_expr *p)
{
    int w = 0;
    int k = r8_aelem_kind(em, p, &w);
    (void)w; /* every word measured */
    return k == 1 || k == 2 || k == 3;
}

/* The pairings measured for OUTPUT: kind 1 at word 1 (R8N4A, R8N4D) and 0 (R8N4N lines 15 and
 * 16: LDA (ar) ; AAA 12, LDA (ar) ; AAA 5), kind 2 at word 0 (R8N4M) and 1 (R8N4O line 14: LDA
 * I i ; MPY (5 ; STA ,B -172 ; LDA (ar) ; ADD ,B -172 ; AAA 1), kind 3 at word 1 (R8N4P line
 * 14: LDA ,B -172 ; MPY (5 ; STA ,B -171 ; LDA (ar) ; ADD ,B -171 ; AAA 1) and 0 (R8N4Q line 14:
 * the same without the AAA). */
static int r8_aelem_out_ok(emitter *em, const ir_expr *p)
{
    int w = 0;
    int k = r8_aelem_kind(em, p, &w);
    (void)w; /* every word measured */
    return k == 1 || k == 2 || k == 3;
}

/* The address of an r8_aelem_kind component into A: the element, then AAA w (none at word
 * 0). */
static void r8_aelem_addr(emitter *em, const ir_expr *p)
{
    rec_addr_rec_elem(em, p->a->a);
    if (p->value != 0)
    {
        insn(em, "aaa %d", (int)(p->value / 2));
    }
    em->a_var = NULL;
}

/* The address of an r8_is_refcomp or r8_is_lcomp component into A:
 *     q.x   LDA ,B -172 ; AAA 1                (R8N49 line 10 INPUT, R8N4G line 10 OUTPUT)
 *     r.x   COPY SB DA ; AAA -172 ; AAA 1      (R8N48 lines 12 and 13, INPUT and OUTPUT:
 *                                              two AAA, the start of the record first)
 *     r.x at word 0: COPY SB DA ; AAA -172     (R8N4E lines 12 and 13) */
static void r8_comp_addr(emitter *em, const ir_expr *e)
{
    if (r8_is_refcomp(e))
    {
        insn(em, "lda ,b %d", frame_at(em, e->a->value));
        insn(em, "aaa %d", (int)(e->value / 2));
    }
    else
    {
        insn(em, "copy sb da");
        insn(em, "aaa %d", frame_at(em, e->lo));
        if (e->value != e->lo)
        {
            insn(em, "aaa %d", (int)((e->value - e->lo) / 2));
        }
    }
    em->a_var = NULL;
}

/* The address of an r8_is_refcomp component q.x into A for a store of it: COPY SX DA ; AAA w
 * when X holds the address of q (behind a literal stored into q.x: R8N4S line 12, R8N4V
 * line 14), else LDA ,B q ; AAA w (R8N4T line 11, the first statement of the routine).
 * At word 0 (r8_is_refcomp0) the same with no AAA: COPY SX DA (R8N4R line 12), LDA ,B q
 * (R8N4U line 11). A whole REAL8 WRITE parameter x is not taken here: behind a literal
 * stored into it PLANC-100 F writes LDA ,B x, not COPY SX DA (R8N4W line 8). */
static void r8_refcomp_addr(emitter *em, const ir_expr *e)
{
    int px = frame_at(em, e->a->value);
    if (rec_x_holds(em, XK_VALUE, frame_var(em, px)))
    {
        insn(em, "copy sx da");
    }
    else
    {
        insn(em, "lda ,b %d", px);
    }
    if (e->value != 0)
    {
        insn(em, "aaa %d", (int)(e->value / 2));
    }
    em->a_var = NULL;
}

/* An operand whose address is put into A as it is: a place, an element, a component or a
 * parameter. */
static int r8_is_opnd(const ir_expr *e)
{
    return r8_is_place(e) || r8_is_elem(e) || r8_is_comp(e) || r8_is_ref(e);
}

/* 1: a call of a routine of the module is in e (it moves FREES; a call of the library does
 * not). */
static int r8_has_call(const ir_expr *e)
{
    int i;
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_CALL)
    {
        return 1;
    }
    if (r8_has_call(e->a) || r8_has_call(e->b) || r8_has_call(e->c))
    {
        return 1;
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (r8_has_call(e->args[i].e))
        {
            return 1;
        }
    }
    return 0;
}

/* 1: the in-value and the arguments of the call e are of the kinds the call of a routine
 * takes with REAL8 (call_check_arg in emit100_routines.inc): a REAL8 parameter an operand or
 * a value worked out, a REAL8 in-value an operand, and no REAL8 anywhere else but in a
 * REAL argument made from it (5DCVR, RD90). */
static int r8_call_parts_ok(const ir_expr *e)
{
    int i;
    if (e->a != NULL &&
        (e->callee != NULL && e->callee->in_size == 8
             ? !(r8_is_opnd(e->a) ||
                 /* worked out first: R8N19 line 25, R8N29 lines 29, 31; the check in
                  * emit100_routines.inc */
                 ((e->a->kind == IRX_ADD || e->a->kind == IRX_MUL) && r8_value_ok(e->a) &&
                  !r8_has_call(e->a) && e->nargs == 0) ||
                 (e->a->kind == IRX_NEG && r8_is_var(e->a->a) && e->nargs == 0))
             : r8_in(e->a)))
    {
        return 0;
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->e == NULL)
        {
            continue;
        }
        if (a->size == 8 && a->e->real == IR_REAL_D)
        {
            if (!r8_is_opnd(a->e) && !r8_value_ok(a->e))
            {
                return 0;
            }
        }
        else if (!(a->size == 6 && a->e->real == IR_REAL_F) && r8_in(a->e))
        {
            return 0;
        }
    }
    return 1;
}

/* A call of a routine of the module whose out-value is a REAL8: the address of its four
 * words comes back in A (R8N06: "plus(a, b) =: c" is ... JPL I (plus ; JPL I (5ERET ; STA ,B
 * -172 and the copy loop). */
static int r8_call_ok(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_CALL && e->callee != NULL && e->b == NULL &&
           !e->callee->standard && e->callee->outer == NULL && e->callee->out_size == 8 &&
           e->callee->out_real == IR_REAL_D && r8_call_parts_ok(e);
}

/* A REAL8 literal with its four words (src/planc/fe/lower.c coerce_real_const). */
static int r8_is_lit(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_CONST && e->real == IR_REAL_D && e->hi == 2 && e->has_wide;
}

/* The four words of d are copied from where the word `src_t` of the frame points (src_t != 0)
 * or from the data-element `src` (R8N01 line 8, line 9). */
static void r8_copy_loop(emitter *em, const ir_expr *src, int src_t, const ir_expr *dst, int dst_t)
{
    int l;
    size_t first_line;
    insn(em, "sax 3");
    l = own_label(em);
    label(em, l);
    /* RULE: the four words of the loop (LDA, STA, AAX, JPC) are not parted by a list: in
     * front of its LDA the limit of P5 (emit100_regs.inc, pool_first) is 120, four words
     * less than 124. WHY: the LDA of "v(1) =: e" 117 to 122 words past the call of 5INIT,
     * the oldest word of the list: at 119 the list comes behind the loop, at 120, 121 and
     * 122 it stands in front of the LDA (tests/oracle100 R8N24, R8N23, R8N22, R8N21; R8N20
     * at 123). The SAX 3 in front of it is measured like any instruction (R8N23: SAX 3 at
     * 119, no list in front of it). LIMIT: the copy loops of records (emit100_rec.inc) were
     * not measured at the edge of a list and keep the plain limit. */
    first_line = em->nitems;
    if (src_t)
    {
        insn(em, "lda ,x i ,b %d", src_t);
    }
    else
    {
        ref(em, "lda ,x i", address_of_x(em, src));
    }
    if (dst_t)
    {
        insn(em, "sta ,x i ,b %d", dst_t); /* R8N07 line 13 */
    }
    else
    {
        ref(em, "sta ,x i", address_of_x(em, dst));
    }
    if (first_line < em->nitems)
    {
        em->items[first_line].ahead = 4;
    }
    insn(em, "aax -2");
    jump(em, l);
    set_last_jax(em, "jpc"); /* written as JPC; rec_check sees to it that it is short */
    em->xk = XK_NONE;        /* the loop counted X down to -1 */
    em->x_frees = 0;
    em->a_var = NULL;
}

/* The address of a REAL8 data-element into A. */
static void r8_lda_addr(emitter *em, const ir_expr *v)
{
    ref(em, "lda", address_of_x(em, v));
    em->a_var = NULL;
}

/* The address of an r8_is_comp2 component into A: LDA (o) ; AAA i ; AAA x (R8N4H). */
static void r8_comp2_addr(emitter *em, const ir_expr *v)
{
    ref(em, "lda", address_of_x(em, v));
    insn(em, "aaa %d", (int)(v->rec_inner / 2));
    insn(em, "aaa %d", (int)((v->value - v->rec_inner) / 2));
    em->a_var = NULL;
}

/* A REAL data-element stored into another one, used as the value of a REAL8 (tests/oracle100
 * RD95: "show8(r =: s)" is LDF I (r ; STF I (s ; JPL I (5RCVD ; JPL I (5ERET and the value
 * kept; "r =: s RETURN" in a routine with a REAL8 out-value the same). Other places were not
 * measured. */
static int r8_real_store_value(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_STORE && e->real == IR_REAL_F && e->a != NULL &&
           e->b != NULL && e->a->kind == IRX_VAR && e->b->kind == IRX_VAR &&
           real_is_place(e->a) && real_is_place(e->b) && e->a->var != e->b->var;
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
    case IRX_DIV:
        /* each operand a data-element, a local or a value worked out first (RD01 line 15:
         * "f * d - e"; R8N04: a right operand worked out; R8N05: locals) */
        return (r8_is_opnd(e->a) || r8_value_ok(e->a)) && (r8_is_opnd(e->b) || r8_value_ok(e->b));
    case IRX_POW:
        /* d ** k, d a data-element, k an INTEGER of 16 bits (R8N10 lines 12, 15) */
        /* of a local too: COPY SB DA ; AAA a in place of LDA (d) (R8N12 line 15) */
        /* of a parameter: LDA ,B x (R8N15 line 8) */
        /* of a component, and of w(i) with i worked out (R8N16 lines 27, 29); of w(k) (R8N18
         * line 22) */
        return (r8_is_place(e->a) || r8_is_ref(e->a) || r8_is_comp(e->a) ||
                (r8_is_elem(e->a) && !r8_is_pelem(e->a))) &&
               e->b != NULL && e->b->size == 2 &&
               !e->b->real &&
               !has_store(e->b);
    case IRX_ITOR:
        /* n CONVERT REAL8, n of 16 bits (RD01 lines 11, 12) */
        return e->a != NULL && e->a->size == 2 && !e->a->real && !has_store(e->a);
    case IRX_FTOD:
        /* r CONVERT REAL8 (RD01 line 22); a REAL call made a REAL8 (RD90: "f4 =: d" is JPL
         * I (f4 ; JPL I (5ERET ; JPL I (5RCVD ; JPL I (5ERET) */
        return e->a != NULL && e->a->real == IR_REAL_F &&
               (!real_has_store(e->a) || r8_real_store_value(e->a));
    case IRX_CALL:
        return r8_call_ok(e);
    default:
        return 0;
    }
}

static void r8_value(emitter *em, const ir_expr *e);
static void r8_forget(emitter *em);

/* A value worked out by the library (its address in A) is copied into four words of the frame
 * (COPY SA DX ; LDF ,X 0 ; STF ,B s ; LDA ,X 3 ; STA ,B s+3; RD01 line 15). Returns s. */
static int r8_value_kept(emitter *em, const ir_expr *e)
{
    int s;
    r8_value(em, e);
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
    return s;
}

/* The address of an operand into A: a data-element LDA (d), a value kept in the frame
 * COPY SB DA ; AAA s. */
static void r8_operand_addr(emitter *em, const ir_expr *x, int s)
{
    if (s == 0 && r8_is_local(x))
    {
        s = frame_at(em, x->value); /* R8N05 lines 8, 9, 10 */
    }
    if (s != 0)
    {
        insn(em, "copy sb da");
        insn(em, "aaa %d", s);
        em->a_var = NULL;
    }
    else if (r8_is_ref(x))
    {
        insn(em, "lda ,b %d", frame_at(em, x->a->value)); /* the word holds the address (R8N06) */
        em->a_var = NULL;
    }
    else if (r8_is_comp(x))
    {
        ref(em, "lda", address_of_x(em, x)); /* LDA (p) ; AAA w (R8N08 lines 14, 15) */
        insn(em, "aaa %d", (int)(x->value / 2));
        em->a_var = NULL;
    }
    else if (r8_is_elem(x))
    {
        r8_elem_addr(em, x);
    }
    else
    {
        r8_lda_addr(em, x);
    }
}

/* The two operands of a library call (5DADD 5DSUB 5DMUL 5DDIV 5DCMP): a left operand that is
 * worked out first, then a right one that is worked out (each kept in four words of the
 * frame, the second in the next free four words), then the right operand's address to X+6
 * and the left one's in A (R8N01 line 9; RD01 line 15; R8N04 lines 11, 14, 16, 17:
 * "d - (e * f)" is e * f, kept at s, COPY SB DA ; AAA s ; LDX ,B -176 ; STA ,X 6 ; LDA (d) ;
 * JPL I (5DSUB). *sa and *sb are the frame words of the values kept (0: none). */
static void r8_operands(emitter *em, const ir_expr *a, const ir_expr *b, int *sa, int *sb)
{
    *sa = 0;
    *sb = 0;
    if (!r8_is_opnd(a))
    {
        *sa = r8_value_kept(em, a);
    }
    if (!r8_is_opnd(b))
    {
        *sb = r8_value_kept(em, b);
    }
    r8_operand_addr(em, b, *sb);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM);
    r8_operand_addr(em, a, *sa);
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
    int t = 0;
    if (em->why)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_CALL:
        call_routine(em, e, 1); /* the address comes back in A (R8N06) */
        r8_forget(em);
        return;
    case IRX_ITOR:
        eval(em, e->a);
        insn(em, ".word " WORD_SAD_SHR_16);
        em->a_var = NULL;
        ref(em, "jpl i", library(em, "5ICVD"));
        error_exit(em, e->handler);
        em->a_var = NULL;
        return;
    case IRX_FTOD:
        if (r8_real_store_value(e->a))
        {
            real_store(em, e->a); /* the value stays in T,A,D (RD95) */
        }
        else
        {
            real_eval(em, e->a);
        }
        ref(em, "jpl i", library(em, "5RCVD"));
        error_exit(em, e->handler);
        em->a_var = NULL;
        em->t_var = NULL;
        em->f_var = NULL;
        return;
    case IRX_POW:
        /* d ** k (R8N10 lines 12, 15): k in A (SAA 2; or nothing when A holds n), LDX ,B -176 ;
         * STA ,X 6 - the value, not an address - then LDA (d) ; JPL I (5DXI ; JPL I (5ERET.
         * Of a component p.x at word w: LDA (p) ; AAA w in place of LDA (d) (R8N16 line 29).
         * Of w(i): the index first, i ; SHA 2 ; STA ,B t, then k to X+6, then LDA (w) ; ADD
         * ,B t (R8N16 line 27). Of w(k): k to X+6 first, then LDA (w) ; AAA 4k (R8N18 line 22:
         * "w(1) ** 2" is SAA 2 ; LDX ,B -176 ; STA ,X 6 ; LDA (w) ; AAA 4 ; JPL I (5DXI) */
        if (r8_is_elem(e->a) && !r8_is_pelem(e->a) && !is_const(index_16(e->a->b), &(int32_t){0}))
        {
            int t;
            eval(em, index_16(e->a->b));
            insn(em, "sha 2");
            em->a_var = NULL;
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            eval(em, e->b);
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM);
            ref(em, "lda", address_of_x(em, e->a->a));
            insn(em, "add ,b %d", t);
            temp_put(em);
            em->a_var = NULL;
        }
        else
        {
            eval(em, e->b);
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM);
            r8_operand_addr(em, e->a, 0);
        }
        ref(em, "jpl i", library(em, "5DXI"));
        error_exit(em, e->handler);
        r8_forget(em);
        return;
    case IRX_ADD:
        lib = "5DADD";
        break;
    case IRX_SUB:
        lib = "5DSUB";
        break;
    case IRX_DIV:
        lib = "5DDIV"; /* R8N02 lines 9 and 11 */
        break;
    default: /* IRX_MUL, by r8_value_ok */
        lib = "5DMUL";
        break;
    }
    r8_operands(em, e->a, e->b, &s, &t);
    ref(em, "jpl i", library(em, lib));
    error_exit(em, e->handler);
    if (s != 0)
    {
        slot_free(em, s);
    }
    if (t != 0)
    {
        slot_free(em, t);
    }
    em->a_var = NULL;
    em->t_var = NULL;
    em->f_var = NULL;
}

/* "value =: d": the value worked out (its address in A), then kept in a word of the frame
 * and copied (R8N01 line 9, RD01 lines 11 to 15, 22). */
static void r8_value_store(emitter *em, const ir_expr *v, const ir_expr *dst)
{
    int t;
    r8_value(em, v);
    if (em->why)
    {
        return;
    }
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    r8_copy_loop(em, NULL, t, dst, 0);
    temp_put(em);
}

/* "LDF lit": the first three words of a REAL8 literal, one entry of four words in the list;
 * returns the entry for the LDA of the fourth (r8_lda_lit4). */
static int r8_ldf_lit(emitter *em, const ir_expr *lit, size_t *first)
{
    char w[4][28];
    int k;
    int pool;
    for (k = 0; k < 4; k++)
    {
        check_fit(em, snprintf(w[k], sizeof w[k], "%u", (unsigned)lit->wide[k]), sizeof w[k]);
    }
    pool = content_of4(em, w[0], w[1], w[2], w[3]);
    ref(em, "ldf", pool);
    *first = em->nitems - 1;
    return pool;
}

/* "LDA lit+3": the fourth word of the entry r8_ldf_lit used. */
static void r8_lda_lit4(emitter *em, int pool, size_t first)
{
    ref(em, "lda", pool);
    em->items[em->nitems - 1].share = (int)first + 1;
    em->items[em->nitems - 1].half = 3;
}

static void r8_forget(emitter *em)
{
    em->xk = XK_NONE;
    em->x_frees = 0;
    em->a_var = NULL;
    em->t_var = NULL;
    em->f_var = NULL;
}

/* 1: v is -x or ABS x with x a REAL8 whose sign change was measured: a data-element (R8N10), a
 * local (R8N12), a parameter (R8N13), an element of an array of the module, or a component
 * of a record of the module (R8N16). */
static int r8_negabs_ok(const ir_expr *v)
{
    return v != NULL && (v->kind == IRX_NEG || v->kind == IRX_ABS) &&
           (r8_is_var(v->a) || r8_is_local(v->a) || r8_is_ref(v->a) ||
            (r8_is_elem(v->a) && !r8_is_pelem(v->a)) || r8_is_comp(v->a));
}

/* -x or ABS x (r8_negabs_ok said yes) into four words s of the frame; returns s.
 *   -d, ABS d (R8N10 lines 8, 10): LDX (d) ; LDD ,X 0, the sign turned (SKP DA EQL ; BSET BCM
 *       170 DA) or cleared (BSET ZRO 170 DA), STD ,B s ; LDD ,X 2 ; STD ,B s+2. The sign is
 *       left alone when word 0 is zero (a zero REAL8), as for the REAL (RF03 540).
 *   of a local b (R8N12 line 11): LDD ,B b ; ... ; LDD ,B b+2 in place of LDX (d) ; LDD ,X 0
 *       ; ... ; LDD ,X 2
 *   of a parameter x (R8N13 lines 12, 14): LDX ,B x ; LDD ,X 0 ; ... ; LDD ,X 2
 *   of w(i) (R8N16 line 17): i in A ; SHA 2 ; LDX (w) ; RADD SA DX ; LDD ,X 0 ; ... ; LDD ,X 2
 *   of w(k) (R8N16 lines 20, 21): LDX (w) ; AAX 4k ; LDD ,X 0 ; ... ; LDD ,X 2
 *   of p.x at word w (R8N16 lines 23, 25): the real compiler does the two differently.
 *       -p.x is LDX (p) ; LDD ,X w ; ... ; LDD ,X w+2, ABS p.x is LDX (p) ; AAX w ; LDD ,X 0
 *       ; ... ; LDD ,X 2 (docs/measurements/real8-nd100-2026-11-29.md section 8). */
static int r8_negabs(emitter *em, const ir_expr *v)
{
    const ir_expr *x = v->a;
    int vl = r8_is_local(x) ? frame_at(em, x->value) : 0;
    int w0 = 0; /* the word of ,X that LDD reads first */
    int32_t k = 0;
    int t = slot_get(em, 4);
    if (vl != 0)
    {
        insn(em, "ldd ,b %d", vl);
    }
    else
    {
        if (r8_is_ref(x))
        {
            insn(em, "ldx ,b %d", frame_at(em, x->a->value));
        }
        else if (r8_is_comp(x))
        {
            ref(em, "ldx", address_of_x(em, x));
            if (v->kind == IRX_NEG)
            {
                w0 = (int)(x->value / 2);
            }
            else
            {
                insn(em, "aax %d", (int)(x->value / 2));
            }
        }
        else if (r8_elem_const(x, &k))
        {
            ref(em, "ldx", address_of_x(em, x->a));
            if (k != 0)
            {
                insn(em, "aax %d", (int)(4 * k));
            }
        }
        else if (r8_is_elem(x))
        {
            eval(em, index_16(x->b));
            insn(em, "sha 2");
            ref(em, "ldx", address_of_x(em, x->a));
            insn(em, "radd sa dx");
        }
        else
        {
            ref(em, "ldx", address_of_x(em, x));
        }
        insn(em, "ldd ,x %d", w0);
    }
    if (v->kind == IRX_NEG)
    {
        insn(em, "skp da eql");
        insn(em, "bset bcm 120 da");
    }
    else
    {
        insn(em, "bset zro 120 da");
    }
    insn(em, "std ,b %d", t);
    if (vl != 0)
    {
        insn(em, "ldd ,b %d", vl + 2);
    }
    else
    {
        insn(em, "ldd ,x %d", w0 + 2);
    }
    insn(em, "std ,b %d", t + 2);
    em->a_var = NULL;
    return t;
}

/* "v =: w(x)" (R8N07):
 *   a literal into w(0)   as into a data-element: LDX (w) ; LDF lit ; STF ,X 0 ; ... (line 9)
 *   a literal into w(i)   i in A ; SHA 2 ; LDX (w) ; RADD SA DX ; LDF lit ; STF ,X 0 ; LDA
 *                         lit+3 ; STA ,X 3 (line 11)
 *   a value into w(k)     the value, STA ,B t ; LDA (w) ; AAA 4k ; STA ,B t2, the copy loop
 *                         from ,X I ,B t to ,X I ,B t2 (line 12)
 * The other forms were not measured. */
static void r8_store_elem(emitter *em, const ir_expr *v, const ir_expr *p)
{
    /* Set to 0 so GCC -O3 does not report "may be used uninitialized": k is only read when
     * r8_elem_const returned true, and then it has always been written. */
    int32_t k = 0;
    int32_t k2 = 0;
    int is_k = r8_elem_const(p, &k);
    if (r8_is_pelem(p))
    {
        int pa = frame_at(em, p->a->value);
        if (r8_is_lit(v))
        {
            /* a literal into a(k) or a(i), a a REAL8 ARRAY parameter (R8N17 lines 15, 16): as
             * into w(k) and w(i) with LDX ,B a in place of LDX (w): LDX ,B a ; AAX 4k, or i ;
             * SHA 2 ; LDX ,B a ; RADD SA DX; then LDF lit ; STF ,X 0 ; LDA lit+3 ; STA ,X 3.
             * Into a(0) the same with no AAX (R8N28 line 8). */
            size_t first;
            int pool;
            if (is_k)
            {
                insn(em, "ldx ,b %d", pa);
                if (k != 0)
                {
                    insn(em, "aax %d", (int)(4 * k));
                }
            }
            else
            {
                eval(em, index_16(p->b));
                insn(em, "sha 2");
                insn(em, "ldx ,b %d", pa);
                insn(em, "radd sa dx");
            }
            pool = r8_ldf_lit(em, v, &first);
            insn(em, "stf ,x 0");
            r8_lda_lit4(em, pool, first);
            insn(em, "sta ,x 3");
            r8_forget(em);
            return;
        }
        if (r8_is_var(v))
        {
            /* "d =: a(0)" (R8N17 line 17): LDA ,B a ; STA ,B t, the copy loop from ,X I (d)
             * to ,X I ,B t. Into a(1) LDA ,B a ; AAA 4 (R8N28 line 9), into a(i) LDA I i ; SHA
             * 2 ; STA ,B t ; LDA ,B a ; ADD ,B t (R8N28 line 10), then STA ,B t and the loop:
             * r8_elem_addr. */
            int t;
            r8_elem_addr(em, p);
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            r8_copy_loop(em, v, 0, NULL, t);
            temp_put(em);
            return;
        }
        if (r8_is_local(v) && is_k && k != 0 && r8_in_local_array(em, p))
        {
            /* "e =: m(2)", e a REAL8 local, m a REAL8 ARRAY declared in the routine (R8N32
             * line 23): LDX ,B m ; AAX 4k ; LDF ,B e ; STF ,X 0 ; LDA ,B e+3 ; STA ,X 3.
             * Into m(0) and m(i), and into an element of an array parameter, were not
             * measured. */
            int vl = frame_at(em, v->value);
            insn(em, "ldx ,b %d", pa);
            insn(em, "aax %d", (int)(4 * k));
            insn(em, "ldf ,b %d", vl);
            insn(em, "stf ,x 0");
            insn(em, "lda ,b %d", vl + 3);
            insn(em, "sta ,x 3");
            r8_forget(em);
            return;
        }
        refuse(em, "a store into an element of a REAL8 ARRAY parameter on the ND-100 (not "
                   "measured, BUGS.md B3)");
        return;
    }
    if (r8_is_lit(v))
    {
        size_t first;
        int pool;
        if (is_k)
        {
            ref(em, "ldx", address_of_x(em, p->a));
            if (k != 0)
            {
                insn(em, "aax %d", (int)(4 * k)); /* RD90 line 35: "0.75 =: w(1)" */
            }
        }
        else
        {
            eval(em, index_16(p->b));
            insn(em, "sha 2");
            ref(em, "ldx", address_of_x(em, p->a));
            insn(em, "radd sa dx");
        }
        pool = r8_ldf_lit(em, v, &first);
        insn(em, "stf ,x 0");
        r8_lda_lit4(em, pool, first);
        insn(em, "sta ,x 3");
        r8_forget(em);
        return;
    }
    if (r8_value_ok(v) && !is_k)
    {
        /* d + e =: w(i) (R8N12 line 23): the value kept in four words s of the frame, the
         * address of the element (i ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t) into the word t
         * again, COPY SB DA ; AAA s ; STA ,B t2, the copy loop from ,X I ,B t2 to ,X I ,B t */
        int s8 = r8_value_kept(em, v);
        int t;
        int t2;
        if (em->why)
        {
            return;
        }
        r8_elem_addr(em, p);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        insn(em, "copy sb da");
        insn(em, "aaa %d", s8);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        r8_copy_loop(em, NULL, t2, NULL, t);
        temp_put(em);
        temp_put(em);
        slot_free(em, s8);
        return;
    }
    if (r8_value_ok(v) && is_k && k != 0)
    {
        int t;
        int t2;
        r8_value(em, v);
        if (em->why)
        {
            return;
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_elem_addr(em, p);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        r8_copy_loop(em, NULL, t, NULL, t2);
        temp_put(em);
        temp_put(em);
        return;
    }
    if (r8_negabs_ok(v) && is_k)
    {
        /* ABS d =: w(1) (R8N16 line 19): the value in four words s (r8_negabs), LDX (w) ; AAX
         * 4k ; LDF ,B s ; STF ,X 0 ; LDA ,B s+3 ; STA ,X 3. Into w(i) was not measured. */
        int t = r8_negabs(em, v);
        ref(em, "ldx", address_of_x(em, p->a));
        if (k != 0)
        {
            insn(em, "aax %d", (int)(4 * k));
        }
        insn(em, "ldf ,b %d", t);
        insn(em, "stf ,x 0");
        insn(em, "lda ,b %d", t + 3);
        insn(em, "sta ,x 3");
        slot_free(em, t);
        r8_forget(em);
        return;
    }
    if ((v->kind == IRX_NEG || v->kind == IRX_ABS) && r8_is_var(v->a) && !is_k)
    {
        /* "-d =: w(i)" (R8N18 line 16): the value in four words s (r8_negabs), then i ; SHA 2 ;
         * LDX (w) ; RADD SA DX ; LDF ,B s ; STF ,X 0 ; LDA ,B s+3 ; STA ,X 3. "ABS e =: w(i)"
         * the same with BSET ZRO 170 DA (R8N28 line 29). Other operands into w(i) were not
         * measured. */
        int t = r8_negabs(em, v);
        eval(em, index_16(p->b));
        insn(em, "sha 2");
        ref(em, "ldx", address_of_x(em, p->a));
        insn(em, "radd sa dx");
        insn(em, "ldf ,b %d", t);
        insn(em, "stf ,x 0");
        insn(em, "lda ,b %d", t + 3);
        insn(em, "sta ,x 3");
        slot_free(em, t);
        r8_forget(em);
        return;
    }
    if (r8_is_var(v) && !is_k)
    {
        /* "d =: w(i)" (R8N20 line 11): LDA I i ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t ; STA
         * ,B t, the copy loop from ,X I (d) to ,X I ,B t. */
        int t;
        r8_elem_addr(em, p);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, v, 0, NULL, t);
        temp_put(em);
        return;
    }
    if (r8_elem_const(v, &k2) && !r8_is_pelem(v) &&
        ((is_k && v->a->var == p->a->var) || (!is_k && v->a->var != p->a->var)))
    {
        /* "w(2) =: w(3)" (R8N18 line 26): the address of the place first, LDA (w) ; AAA 4k ;
         * STA ,B t, then the one of the value, LDA (w) ; AAA 4k2 ; STA ,B t2, the copy loop
         * from ,X I ,B t2 to ,X I ,B t. "w(2) =: v(i)" (R8N20 line 14) the same, v(i) into t
         * (LDA I i ; SHA 2 ; STA ,B t ; LDA (v) ; ADD ,B t ; STA ,B t). w(k) into v(k2) of
         * another array was not measured. */
        int t;
        int t2;
        r8_elem_addr(em, p);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_elem_addr(em, v);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        r8_copy_loop(em, NULL, t2, NULL, t);
        temp_put(em);
        temp_put(em);
        return;
    }
    if (r8_is_elem(v) && !r8_is_pelem(v) && !r8_elem_const(v, &k2) && is_k && k != 0 &&
        v->a->var != p->a->var)
    {
        /* "w(i) =: v(1)" (R8N20 line 17): the index of the value first, LDA I i ; SHA 2 ; STA
         * ,B t, then the place, LDA (v) ; AAA 4 ; STA ,B t2, then the value, LDA (w) ; ADD ,B
         * t ; STA ,B t, the copy loop from ,X I ,B t to ,X I ,B t2. Into v(0) or a(k) of an
         * array parameter was not measured. */
        int t;
        int t2;
        eval(em, index_16(v->b));
        insn(em, "sha 2");
        em->a_var = NULL;
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_elem_addr(em, p);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        ref(em, "lda", address_of_x(em, v->a));
        insn(em, "add ,b %d", t);
        em->a_var = NULL;
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, NULL, t, NULL, t2);
        temp_put(em);
        temp_put(em);
        return;
    }
    refuse(em, "this form of REAL8 on the ND-100 (not measured, BUGS.md B3)");
}

/* "v =: p", p a data-element of the module or a local:
 *   a literal into a data-element  LDX (d) ; LDF lit ; STF ,X 0 ; LDA lit+3 ; STA ,X 3 (R8N01 7)
 *   a literal into a local         LDF lit ; STF ,B s ; LDA lit+3 ; STA ,B s+3 (R8N05 7)
 *   a data-element into one        the copy loop (R8N01 8)
 *   a local into a data-element    LDX (d) ; LDF ,B s ; STF ,X 0 ; LDA ,B s+3 ; STA ,X 3
 *                                  (R8N05 11)
 *   a value into a data-element    the value, STA ,B t, the copy loop from ,X I ,B t (R8N01 9)
 *   a value into a local           the value, COPY SA DX ; LDF ,X 0 ; STF ,B s ; LDA ,X 3 ;
 *                                  STA ,B s+3 (R8N05 8, 9) */
static void r8_store(emitter *em, const ir_expr *v, const ir_expr *p)
{
    int pl = r8_is_local(p) ? frame_at(em, p->value) : 0;
    int32_t k;
    if ((r8_is_refcomp(p) || r8_is_refcomp0(p)) && r8_is_var(v))
    {
        /* "c =: q.x", c a REAL8 of the module, q a record WRITE parameter, as the first
         * statement of the routine: LDA ,B q ; AAA w (none at word 0) ; STA ,B t, the copy
         * loop from ,X I (c) to ,X I ,B t (R8N4Z lines 16 and 19, x at word 0 and 1). With X
         * holding the address of q (behind a literal into q.x) the address is COPY SX DA (AAA
         * w) as for q.x into c (R8N5B lines 17 and 21; r8_refcomp_addr). */
        int t;
        r8_refcomp_addr(em, p);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, v, 0, NULL, t);
        temp_put(em);
        return;
    }
    if ((r8_is_refcomp(v) || r8_is_refcomp0(v)) && pl != 0)
    {
        /* "q.x =: l", l a REAL8 local, q a record WRITE parameter, as the first statement
         * of the routine: LDX ,B q ; LDF ,X w ; STF ,B l ; LDA ,X w+3 ; STA ,B l+3 (R8N4Y
         * lines 17 and 22, x at word 0 and 1). With X holding the address of q (behind a
         * literal into q.x) the same with no LDX (R8N5A lines 18 and 24). */
        int px = frame_at(em, v->a->value);
        int w = (int)(v->value / 2);
        if (!rec_x_holds(em, XK_VALUE, frame_var(em, px)))
        {
            insn(em, "ldx ,b %d", px);
        }
        insn(em, "ldf ,x %d", w);
        insn(em, "stf ,b %d", pl);
        insn(em, "lda ,x %d", w + 3);
        insn(em, "sta ,b %d", pl + 3);
        r8_forget(em);
        return;
    }
    if ((r8_is_refcomp(p) || r8_is_refcomp0(p)) && r8_is_local(v))
    {
        /* "l =: q.x", l a REAL8 local, q a record WRITE parameter, X not holding q: LDX ,B q ;
         * LDF ,B l ; STF ,X w ; LDA ,B l+3 ; STA ,X w+3 (R8N5C lines 18 and 23, x at word 0
         * and 1). With X holding the address of q it was not measured; what X holds behind
         * the store was not measured either, so it is forgotten. */
        int px = frame_at(em, p->a->value);
        int vl = frame_at(em, v->value);
        int w = (int)(p->value / 2);
        if (rec_x_holds(em, XK_VALUE, frame_var(em, px)))
        {
            refuse(em, "a REAL8 local into q.x behind a store that left the address of q in X "
                       "on the ND-100 (not measured, BUGS.md nd100 D46)");
            return;
        }
        insn(em, "ldx ,b %d", px);
        insn(em, "ldf ,b %d", vl);
        insn(em, "stf ,x %d", w);
        insn(em, "lda ,b %d", vl + 3);
        insn(em, "sta ,x %d", w + 3);
        r8_forget(em);
        return;
    }
    if ((r8_is_refcomp(p) || r8_is_refcomp0(p)) && v->kind == IRX_ADD && r8_value_ok(v))
    {
        /* "c + e =: q.x", q a record WRITE parameter: the sum (5DADD), STA ,B t, the address
         * of q.x (LDA ,B q ; AAA w, none at word 0), STA ,B t2, the copy loop from ,X I ,B t
         * to ,X I ,B t2 (R8N5C lines 26 and 29, x at word 0 and 1) - as into a component of a
         * record of the module (R8N14 line 20). Other operations were not measured. */
        int t;
        int t2;
        r8_value(em, v);
        if (em->why)
        {
            return;
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_refcomp_addr(em, p);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        r8_copy_loop(em, NULL, t, NULL, t2);
        temp_put(em);
        temp_put(em);
        return;
    }
    if ((r8_is_refcomp(p) || r8_is_refcomp0(p)) && r8_is_lit(v))
    {
        /* a literal into q.x, q a record WRITE parameter, x at word w above 0 (R8N4S line 11):
         * LDX ,B q ; LDF lit ; STF ,X w ; LDA lit+3 ; STA ,X w+3. X keeps the address of the
         * record: a second literal into q.x behind "7 =: q.k" (STA I ,B q) has no LDX
         * (R8N4V lines 11-13), and "q.x =: c" behind it starts with COPY SX DA (R8N4S line
         * 12, R8N4V line 14; r8_refcomp_addr). At word 0 (r8_is_refcomp0) the same with STF
         * ,X 0 ; STA ,X 3, X kept (R8N4R lines 11 and 12). Other values into q.x were not
         * measured. */
        size_t first;
        int pool;
        int px = frame_at(em, p->a->value);
        const ir_var *fv = frame_var(em, px);
        int w = (int)(p->value / 2);
        if (!rec_x_holds(em, XK_VALUE, fv))
        {
            insn(em, "ldx ,b %d", px);
            rec_x_is(em, XK_VALUE, fv);
        }
        pool = r8_ldf_lit(em, v, &first);
        insn(em, "stf ,x %d", w);
        r8_lda_lit4(em, pool, first);
        insn(em, "sta ,x %d", w + 3);
        /* r8_forget without the X memory: X still holds the address of the record */
        em->x_frees = 0;
        em->a_var = NULL;
        em->t_var = NULL;
        em->f_var = NULL;
        return;
    }
    if (r8_is_ref(p))
    {
        /* a literal into a REAL8 WRITE parameter x (R8N14 line 11): LDX ,B x ; LDF lit ; STF
         * ,X 0 ; LDA lit+3 ; STA ,X 3 - as into a data-element, X from the word of the
         * parameter. */
        size_t first;
        int pool;
        int px = frame_at(em, p->a->value);
        if (p->rec_comp)
        {
            refuse(em, "a store of this value into a REAL8 component at word 0 of a record "
                       "parameter on the ND-100 (not measured, BUGS.md nd100 D46)");
            return;
        }
        if (r8_is_var(v) || (v->kind == IRX_ADD && r8_value_ok(v)))
        {
            /* "d =: x" (R8N17 line 9): LDA (d) ; STA ,B t, the copy loop from ,X I ,B t to ,X
             * I ,B x. "d + e =: x" (R8N17 line 12): the sum (5DADD), STA ,B t and the same
             * loop. Other values (-, *, /, a call, an element...) were not measured. */
            int t;
            if (r8_is_var(v))
            {
                r8_lda_addr(em, v);
            }
            else
            {
                r8_value(em, v);
                if (em->why)
                {
                    return;
                }
            }
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            r8_copy_loop(em, NULL, t, NULL, px);
            temp_put(em);
            return;
        }
        if (v->kind == IRX_NEG && r8_is_var(v->a))
        {
            /* "-d =: x" (R8N28 line 13): the value in four words s (r8_negabs), COPY SB DA ;
             * AAA s ; STA ,B t, the copy loop from ,X I ,B t to ,X I ,B x. ABS and - of
             * other operands were not measured. */
            int s = r8_negabs(em, v);
            int t;
            insn(em, "copy sb da");
            insn(em, "aaa %d", s);
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            r8_copy_loop(em, NULL, t, NULL, px);
            temp_put(em);
            slot_free(em, s);
            return;
        }
        if (!r8_is_lit(v))
        {
            refuse(em, "a store of this value into a REAL8 parameter on the ND-100 (not "
                       "measured, BUGS.md B3)");
            return;
        }
        insn(em, "ldx ,b %d", px);
        pool = r8_ldf_lit(em, v, &first);
        insn(em, "stf ,x 0");
        r8_lda_lit4(em, pool, first);
        insn(em, "sta ,x 3");
        r8_forget(em);
        return;
    }
    if (r8_is_elem(p))
    {
        r8_store_elem(em, v, p);
        return;
    }
    if (r8_is_comp0(p) && r8_is_lit(v))
    {
        /* a literal into p.x at word 0 of a record of the module (R8N4U line 16, X held from
         * "3 =: p.k" the line before; R8N4X line 12, the first store, LDX (p) first): as at
         * word w above 0 with STF ,X 0 ; STA ,X 3. Other values were not measured. */
        comp c;
        size_t first;
        int pool;
        memset(&c, 0, sizeof c);
        c.kind = RC_MODULE;
        c.var = p->var;
        rec_x(em, &c);
        pool = r8_ldf_lit(em, v, &first);
        insn(em, "stf ,x 0");
        r8_lda_lit4(em, pool, first);
        insn(em, "sta ,x 3");
        r8_forget(em);
        return;
    }
    if (r8_is_comp(p))
    {
        /* 1.75 =: p.x (R8N08 line 13): X the address of p (no LDX when X holds it from the
         * line before, rec_x), LDF lit ; STF ,X w ; LDA lit+3 ; STA ,X w+3. A value worked
         * out into a component was not measured. */
        comp c;
        size_t first;
        int pool;
        int w = (int)(p->value / 2);
        if (r8_value_ok(v) && !r8_is_lit(v))
        {
            /* "d + p.v =: p.v" (R8N14 line 20): the value, STA ,B t ; LDA (p) ; AAA w ; STA ,B
             * t2, the copy loop from ,X I ,B t to ,X I ,B t2 - as for an element (R8N12) */
            int t;
            int t2;
            r8_value(em, v);
            if (em->why)
            {
                return;
            }
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
            r8_operand_addr(em, p, 0);
            t2 = temp_get(em);
            insn(em, "sta ,b %d", t2);
            r8_copy_loop(em, NULL, t, NULL, t2);
            temp_put(em);
            temp_put(em);
            return;
        }
        if (v->kind == IRX_NEG && r8_is_var(v->a))
        {
            /* "-d =: p.x" (R8N18 line 19): the value in four words s (r8_negabs), LDX (p) ;
             * LDF ,B s ; STF ,X w ; LDA ,B s+3 ; STA ,X w+3. ABS and other operands into a
             * component were not measured. */
            int t = r8_negabs(em, v);
            memset(&c, 0, sizeof c);
            c.kind = RC_MODULE;
            c.var = p->var;
            rec_x(em, &c);
            insn(em, "ldf ,b %d", t);
            insn(em, "stf ,x %d", w);
            insn(em, "lda ,b %d", t + 3);
            insn(em, "sta ,x %d", w + 3);
            slot_free(em, t);
            r8_forget(em);
            return;
        }
        if (!r8_is_lit(v))
        {
            refuse(em, "this form of REAL8 on the ND-100 (not measured, BUGS.md B3)");
            return;
        }
        memset(&c, 0, sizeof c);
        c.kind = RC_MODULE;
        c.var = p->var;
        rec_x(em, &c);
        pool = r8_ldf_lit(em, v, &first);
        insn(em, "stf ,x %d", w);
        r8_lda_lit4(em, pool, first);
        insn(em, "sta ,x %d", w + 3);
        r8_forget(em);
        return;
    }
    if (r8_is_pelem(v) && pl != 0 &&
        (r8_elem_const(v, &k) ||
         (index_16(v->b)->kind == IRX_VAR && index_16(v->b)->var != NULL &&
          !index_16(v->b)->var->is_array && !index_16(v->b)->var->is_record &&
          !index_16(v->b)->var->external)))
    {
        /* an element of a REAL8 ARRAY declared in the routine or of a REAL8 ARRAY parameter
         * into a REAL8 local s (R8N31 line 13, R8N32 lines 9, 12, 20, 24): X the address of
         * the element - LDX ,B a ; AAX 4k (no AAX for k = 0), or for an index that is an
         * INTEGER of the module LDA I i ; SHA 2 ; LDX ,B a ; RADD SA DX - then LDF ,X 0 ; STF
         * ,B s ; LDA ,X 3 ; STA ,B s+3. Other indexes were not measured. */
        int pa = frame_at(em, v->a->value);
        if (r8_elem_const(v, &k))
        {
            insn(em, "ldx ,b %d", pa);
            if (k != 0)
            {
                insn(em, "aax %d", (int)(4 * k));
            }
        }
        else
        {
            eval(em, index_16(v->b));
            insn(em, "sha 2");
            insn(em, "ldx ,b %d", pa);
            insn(em, "radd sa dx");
        }
        insn(em, "ldf ,x 0");
        insn(em, "stf ,b %d", pl);
        insn(em, "lda ,x 3");
        insn(em, "sta ,b %d", pl + 3);
        r8_forget(em);
        return;
    }
    if ((r8_elem_const(v, &k) || r8_is_pelem(v) || r8_is_comp(v) || r8_is_elem(v)) && pl == 0)
    {
        /* w(i + 1) =: d (R8N18 line 25): i + 1 ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t ; STA ,B
         * t and the loop. A plain w(i) the same: "w(i) =: e" is LDA I i ; SHA 2 ; STA ,B t ;
         * LDA (w) ; ADD ,B t ; STA ,B t and the loop (R8N20 line 12). */
        /* w(1) =: d (R8N07 line 14): LDA (w) ; AAA 4 ; STA ,B t, the copy loop from ,X I ,B t.
         * A component the same: "p.v =: d" is LDA (p) ; AAA 1 ; STA ,B t and the loop (R8N14
         * line 18) */
        int t;
        if (r8_is_comp(v))
        {
            r8_operand_addr(em, v, 0);
        }
        else
        {
            r8_elem_addr(em, v);
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, NULL, t, p, 0);
        temp_put(em);
        return;
    }
    if (r8_is_ref(v) && !v->rec_comp && r8_is_var(p))
    {
        /* "x =: c", x a whole REAL8 WRITE parameter, c a REAL8 of the module: LDA ,B x ; STA
         * ,B t, the copy loop from ,X I ,B t (R8N4W line 6, the first statement; line 8 behind
         * "2.5 =: x" the same LDA ,B x - not COPY SX DA as for q.x, section 19 of the real8
         * measurement). Into a local and in an operation were not measured. */
        int t;
        insn(em, "lda ,b %d", frame_at(em, v->a->value));
        em->a_var = NULL;
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, NULL, t, p, 0);
        temp_put(em);
        return;
    }
    if ((r8_is_refcomp(v) || r8_is_refcomp0(v)) && pl == 0)
    {
        /* "q.x =: c", q a record WRITE parameter, x at word w above 0, c a REAL8 of the
         * module: the address of q.x (r8_refcomp_addr), STA ,B t, the copy loop from ,X I ,B
         * t (R8N4T line 11, R8N4S line 12, R8N4V line 14; at word 0 R8N4U line 11, R8N4R line
         * 12). Into a local was not measured. */
        int t;
        r8_refcomp_addr(em, v);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        r8_copy_loop(em, NULL, t, p, 0);
        temp_put(em);
        return;
    }
    if (r8_is_lit(v))
    {
        size_t first;
        int pool;
        if (pl == 0)
        {
            ref(em, "ldx", address_of_x(em, p));
        }
        pool = r8_ldf_lit(em, v, &first);
        if (pl == 0)
        {
            insn(em, "stf ,x 0");
        }
        else
        {
            insn(em, "stf ,b %d", pl);
        }
        r8_lda_lit4(em, pool, first);
        if (pl == 0)
        {
            insn(em, "sta ,x 3");
        }
        else
        {
            insn(em, "sta ,b %d", pl + 3);
        }
        r8_forget(em);
        return;
    }
    if (r8_is_var(v) && pl == 0)
    {
        if (v->var == p->var)
        {
            refuse(em, "a REAL8 stored into itself on the ND-100 (not measured)");
            return;
        }
        r8_copy_loop(em, v, 0, p, 0);
        return;
    }
    if (r8_negabs_ok(v) && pl == 0)
    {
        int t = r8_negabs(em, v);
        ref(em, "ldx", address_of_x(em, p));
        insn(em, "ldf ,b %d", t);
        insn(em, "stf ,x 0");
        insn(em, "lda ,b %d", t + 3);
        insn(em, "sta ,x 3");
        slot_free(em, t);
        r8_forget(em);
        return;
    }
    if (r8_is_var(v) && pl != 0)
    {
        /* "a =: e", a a REAL8 of the module, e a REAL8 local: LDX (a) ; LDF ,X 0 ; STF ,B e ;
         * LDA ,X 3 ; STA ,B e+3 - in a routine (R8N37 line 7) and in a routine inside a
         * routine (R8N34 line 9: e its own local; R8N35 line 8: e a local of the routine
         * round it, which shares the frame) */
        ref(em, "ldx", address_of_x(em, v));
        insn(em, "ldf ,x 0");
        insn(em, "stf ,b %d", pl);
        insn(em, "lda ,x 3");
        insn(em, "sta ,b %d", pl + 3);
        r8_forget(em);
        return;
    }
    if (r8_is_local(v) && pl != 0 && v->value != p->value)
    {
        /* a =: b, both locals (R8N12 line 10): LDF ,B a ; STF ,B b ; LDA ,B a+3 ; STA ,B b+3 */
        int vl = frame_at(em, v->value);
        insn(em, "ldf ,b %d", vl);
        insn(em, "stf ,b %d", pl);
        insn(em, "lda ,b %d", vl + 3);
        insn(em, "sta ,b %d", pl + 3);
        r8_forget(em);
        return;
    }
    if (r8_is_local(v) && pl == 0)
    {
        int vl = frame_at(em, v->value);
        ref(em, "ldx", address_of_x(em, p));
        insn(em, "ldf ,b %d", vl);
        insn(em, "stf ,x 0");
        insn(em, "lda ,b %d", vl + 3);
        insn(em, "sta ,x 3");
        r8_forget(em);
        return;
    }
    if (r8_value_ok(v))
    {
        if (pl == 0)
        {
            r8_value_store(em, v, p);
            return;
        }
        r8_value(em, v);
        if (em->why)
        {
            return;
        }
        insn(em, "copy sa dx");
        insn(em, "ldf ,x 0");
        insn(em, "stf ,b %d", pl);
        insn(em, "lda ,x 3");
        insn(em, "sta ,b %d", pl + 3);
        r8_forget(em);
        return;
    }
    refuse(em, "this form of REAL8 on the ND-100 (not measured, BUGS.md B3)");
}

/* A relation between two REAL8 data-elements:LDA (b) ; X+6 ; LDA (a) ; JPL I (5DCMP ; JPL I
 * (5ERET, then the jump on A as on an INTEGER compared with 0 (RD01 line 17: "IF d < e" is
 * ... 5DCMP ; ERET ; JAP over the THEN part). Every relation is that jump on A (R8N03: = is
 * JAF, >< JAZ, <= SKP GRE SA ; JMP, > SKP LST SA ; JMP, >= JAN, < JAP over the THEN part;
 * the program prints ADEHI, so A is 0 for equal operands, negative when the left one is the
 * smaller). Operands worked out first as for + (R8N04 line 17). */
static int r8_cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    int sa;
    int sb;
    if (e == NULL || e->kind != IRX_REL ||
        !(r8_is_opnd(e->a) || r8_value_ok(e->a)) || !(r8_is_opnd(e->b) || r8_value_ok(e->b)))
    {
        return 0;
    }
    r8_operands(em, e->a, e->b, &sa, &sb);
    ref(em, "jpl i", library(em, "5DCMP"));
    error_exit(em, e->handler);
    if (sa != 0)
    {
        slot_free(em, sa);
    }
    if (sb != 0)
    {
        slot_free(em, sb);
    }
    em->a_var = NULL;
    em->t_var = NULL;
    em->f_var = NULL;
    cond_skip_zero(em, skip_relation(e, when), l);
    return 1;
}

/* A REAL8 data-element stored into another one, used as the value of a REAL (tests/oracle100
 * RD95: "show4(d =: e)" is the copy loop from d to e, then LDA (e) ; JPL I (5DCVR ; JPL I
 * (5ERET; "d =: e =: r" and "d =: e RETURN" the same). Other places were not measured. */
static int r8_store_value(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_STORE && e->real == IR_REAL_D && r8_is_var(e->a) &&
           r8_is_var(e->b) && e->a->var != e->b->var;
}

/* 1: e is "x CONVERT REAL" (or the conversion the front end puts in front of a REAL8 where a
 * REAL is wanted) of an operand or a value worked out. */
static int r8_dtof_ok(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_DTOF && e->a != NULL && e->a->real == IR_REAL_D &&
           (r8_is_opnd(e->a) || r8_value_ok(e->a) || r8_store_value(e->a));
}

/* A REAL8 made a REAL: its address in A, JPL I (5DCVR ; JPL I (5ERET; the REAL comes back
 * in T,A,D (RD01 line 23 for a data-element; RD90: "b(1) =: r" with b a REAL8 ARRAY
 * parameter is LDA ,B -167 ; AAA 4 ; JPL I (5DCVR ; JPL I (5ERET ; STF I (r, "f8 =: r" is JPL
 * I (f8 ; JPL I (5ERET ; JPL I (5DCVR ; JPL I (5ERET ; STF I (r). */
static void r8_dtof(emitter *em, const ir_expr *e)
{
    if (r8_store_value(e->a))
    {
        r8_store(em, e->a->a, e->a->b);
        r8_lda_addr(em, e->a->b);
    }
    else if (r8_is_opnd(e->a))
    {
        r8_operand_addr(em, e->a, 0);
    }
    else
    {
        r8_value(em, e->a);
    }
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, "5DCVR"));
    error_exit(em, e->handler);
    r8_forget(em);
}

/* The value of RETURN in a routine with a REAL8 out-value: its four words go into four words
 * of the frame and their address into A (R8N06: "x + y RETURN" is ... JPL I (5DADD ; JPL I
 * (5ERET ; COPY SA DX ; LDF ,X 0 ; STF ,B s ; LDA ,X 3 ; STA ,B s+3 ; COPY SB DA ; AAA s ; JPL
 * I (5LEAV). A literal (RD90: "2.5 RETURN") is LDD lit ; STD ,B s ; LDD lit+2 ; STD ,B s+2 ;
 * COPY SB DA ; AAA s - two LDD of the one entry of four words, where a literal stored into a
 * local is LDF ; STF ; LDA ; STA (R8N05). Other values were not measured. */
static void r8_return(emitter *em, const ir_expr *e)
{
    int s;
    if (r8_is_var(e) || r8_is_ref(e))
    {
        /* a data-element or a parameter: only its address into A, no copy (R8N13: "d
         * RETURN" is LDA (d) ; JPL I (5LEAV, "x RETURN" LDA ,B -172 ; JPL I (5LEAV) */
        r8_operand_addr(em, e, 0);
        r8_forget(em);
        em->d_var = NULL;
        return;
    }
    if (r8_is_lit(e))
    {
        char w[4][28];
        int k;
        int pool;
        size_t first;
        for (k = 0; k < 4; k++)
        {
            check_fit(em, snprintf(w[k], sizeof w[k], "%u", (unsigned)e->wide[k]), sizeof w[k]);
        }
        s = slot_get(em, 4);
        pool = content_of4(em, w[0], w[1], w[2], w[3]);
        ref(em, "ldd", pool);
        first = em->nitems - 1;
        insn(em, "std ,b %d", s);
        ref(em, "ldd", pool);
        em->items[em->nitems - 1].share = (int)first + 1;
        em->items[em->nitems - 1].half = 2;
        insn(em, "std ,b %d", s + 2);
    }
    else if (r8_value_ok(e))
    {
        s = r8_value_kept(em, e);
    }
    else
    {
        refuse(em, "RETURN of this REAL8 value on the ND-100 (not measured, BUGS.md B3)");
        return;
    }
    if (em->why)
    {
        return;
    }
    insn(em, "copy sb da");
    insn(em, "aaa %d", s);
    slot_free(em, s);
    r8_forget(em);
    em->d_var = NULL;
}

/* 1: p is an element of a REAL8 ARRAY of the module with one dimension, not imported, its
 * address for index 0 a whole word (any lowest index: R8N36 and R8N39 have 1) */
static int r8_melem(const ir_expr *p)
{
    return p->kind == IRX_ELEM && p->real == IR_REAL_D && p->size == 8 && p->a != NULL &&
           p->a->kind == IRX_VAR && p->a->var != NULL && p->a->var->is_array &&
           !p->a->var->external && !p->a->var->is_record && p->a->value % 2 == 0 &&
           index_16(p->b) != NULL;
}

/* The address of w(k) or w(i) into A, w a REAL8 ARRAY of the module (r8_melem).
 * The word of the list is the address of w(0) (R8N36: w(1:3) at 456, the word holds 452), the
 * same word for every element (R8N39: INPUT into w(i) and OUTPUT of w(2) share it):
 *     w(k)   LDA (w) ; AAA 4k                              (R8N36 line 7, k = 1)
 *     w(i)   LDA I i ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t  (R8N39 line 9) */
static void r8_melem_addr(emitter *em, const ir_expr *p)
{
    int32_t k;
    const ir_expr *ix = index_16(p->b);
    int word = base_word_eq(em, p->a->var, bytes_index0(p->a->value), p->a->equiv);
    if (is_const(ix, &k))
    {
        ref(em, "lda", word);
        if (k != 0)
        {
            insn(em, "aaa %d", (int)(4 * k));
        }
    }
    else
    {
        int t;
        eval(em, ix);
        insn(em, "sha 2");
        em->a_var = NULL;
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        ref(em, "lda", word);
        insn(em, "add ,b %d", t);
        temp_put(em);
    }
    em->a_var = NULL;
}

/* A statement with a REAL8 in it: returns 1 when it was taken here (code made, or refused by
 * name), 0 when it has no REAL8 or is left to the code of a call or of RETURN, which take
 * the REAL8 forms built here (call_check_arg, routine_return). */
static int r8_statement(emitter *em, const ir_stmt *s)
{
    const ir_expr *e = s->e;
    if (!r8_in(s->e) && !r8_in(s->e2) && !r8_in(s->e3) && !r8_in(s->e4))
    {
        return 0;
    }
    if (s->kind == IRS_INPUT_REAL)
    {
        input_real8(em, s); /* emit100_input.inc */
        return 1;
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_CALL && e->callee != NULL &&
        e->b == NULL && !e->callee->standard && r8_call_parts_ok(e) &&
        (e->callee->out_real != IR_REAL_D || e->callee->out_size == 8))
    {
        return 0; /* "show(a)" (R8N06) */
    }
    if (s->kind == IRS_RETURN && e != NULL && em->sub == NULL && em->rt->out_size == 8 &&
        em->rt->out_real == IR_REAL_D &&
        (r8_is_lit(e) || r8_value_ok(e) || r8_is_var(e) || r8_is_ref(e)))
    {
        return 0; /* routine_return: r8_return */
    }
    if (s->kind == IRS_RETURN && em->sub == NULL && em->rt->out_size == 6 &&
        em->rt->out_real == IR_REAL_F && r8_dtof_ok(e))
    {
        return 0; /* routine_return: real_eval, r8_dtof (RD95: "d =: e RETURN") */
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_STORE &&
        (r8_is_opnd(e->b) || (r8_is_refcomp(e->b) && r8_is_lit(e->a)) || /* R8N4S line 11 */
         (r8_is_refcomp(e->b) && r8_is_var(e->a)) ||                      /* R8N4Z line 19 */
         (r8_is_refcomp(e->b) && r8_is_local(e->a)) ||                    /* R8N5C line 23 */
         (r8_is_refcomp(e->b) && e->a != NULL && e->a->kind == IRX_ADD &&
          r8_value_ok(e->a)) || /* R8N5C line 29 */
         (r8_is_comp0(e->b) && r8_is_lit(e->a))))                         /* R8N4X line 12 */
    {
        r8_store(em, e->a, e->b);
        return 1;
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_STORE && e->b != NULL &&
        e->b->kind == IRX_VAR && e->b->shape == 0 && e->b->var != NULL && !e->b->var->external &&
        e->b->real == IR_REAL_F && r8_dtof_ok(e->a))
    {
        /* d CONVERT REAL =: r (RD01 line 23): LDA (d) ; JPL I (5DCVR ; JPL I (5ERET ; STF
         * I (r: the REAL comes back in T,A,D. Of a call, an element of a parameter: RD90. */
        r8_dtof(em, e->a);
        if (!em->why)
        {
            real_op(em, "stf", e->b);
        }
        return 1;
    }
    if (s->kind == IRS_EVAL && e != NULL && e->kind == IRX_STORE && e->b != NULL &&
        e->b->kind == IRX_VAR && e->b->shape == 0 && e->b->var != NULL && !e->b->var->external &&
        e->a != NULL && r8_is_var(e->a->a))
    {
        if (!e->b->real && e->b->size == 2 && e->a->kind == IRX_RTOI && e->a->size == 2)
        {
            /* d CONVERT INTEGER =: n (RD01 line 18): LDA (d) ; JPL I (5DCVI ; JPL I (5ERET ;
             * COPY SD DA ; STA I (n: the 32-bit INTEGER comes back in A,D, the low word is
             * stored */
            r8_lda_addr(em, e->a->a);
            ref(em, "jpl i", library(em, "5DCVI"));
            error_exit(em, e->a->handler);
            em->a_var = NULL;
            em->t_var = NULL;
            em->f_var = NULL;
            insn(em, "copy sd da");
            em->a_var = NULL;
            ref(em, "sta i", address_of_x(em, e->b));
            return 1;
        }
    }
    if ((s->kind == IRS_JUMP_UNLESS || s->kind == IRS_JUMP_IF) &&
        r8_cond_jump(em, e, s->label, s->kind == IRS_JUMP_IF))
    {
        return 1;
    }
    if (s->kind == IRS_OUTPUT_REAL && !r8_in(s->e) &&
        (r8_is_opnd(s->e2) ||
         (s->e2 != NULL && s->e2->kind == IRX_DTOF && r8_is_opnd(s->e2->a))))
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
        r8_operand_addr(em, v, 0); /* a local: COPY SB DA ; AAA s (R8N05 line 10) */
        need_x(em);
        insn(em, "sta ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTRE"));
        error_exit(em, s->handler);
        return 1;
    }
    if (s->kind == IRS_OUTPUT_REAL && !r8_in(s->e) && s->e2 != NULL)
    {
        /* OUTPUT of w(k), w a REAL8 ARRAY of the module with lowest index 1: LDA (w) ; AAA 4k ;
         * STA ,X 12 ; JPL I (5UTRE (R8N36 line 8 w(1), R8N39 line 10 w(2)). A variable index
         * was not measured here. */
        const ir_expr *v = s->e2->kind == IRX_DTOF ? s->e2->a : s->e2;
        int32_t k;
        /* OUTPUT of r.x, r a record local: COPY SB DA ; AAA -172 ; AAA 1 ; STA ,X 12 (R8N48
         * line 13), at word 0 no second AAA (R8N4E line 13); of q.x, q a record WRITE
         * parameter: LDA ,B -172 ; AAA 1 (R8N4G line 10); of p.x at word 0 of a record of
         * the module: LDA (p) (R8N4F line 17, R8N4I line 13); of ar(2).x and ar(i).x:
         * r8_aelem_out_ok. */
        if (v != NULL && (r8_is_lcomp(v) || r8_is_refcomp(v) || r8_is_comp0(v) ||
                          r8_is_comp2(v) || r8_aelem_out_ok(em, v)))
        {
            output_head(em, s);
            if (em->why)
            {
                return 1;
            }
            if (r8_is_lcomp(v) || r8_is_refcomp(v))
            {
                r8_comp_addr(em, v);
            }
            else if (r8_is_comp0(v))
            {
                r8_lda_addr(em, v);
            }
            else if (r8_is_comp2(v))
            {
                r8_comp2_addr(em, v); /* R8N4H line 17 */
            }
            else
            {
                r8_aelem_addr(em, v);
            }
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM + 4);
            ref(em, "jpl i", library(em, "5UTRE"));
            error_exit(em, s->handler);
            return 1;
        }
        if (v != NULL && r8_melem(v) && is_const(index_16(v->b), &k) && k >= 0 && k <= 31)
        {
            output_head(em, s);
            if (em->why)
            {
                return 1;
            }
            r8_melem_addr(em, v);
            need_x(em);
            insn(em, "sta ,x %d", X_PARAM + 4);
            ref(em, "jpl i", library(em, "5UTRE"));
            error_exit(em, s->handler);
            return 1;
        }
    }
    refuse(em, "this form of REAL8 on the ND-100 (not measured, BUGS.md B3)");
    return 1;
}
