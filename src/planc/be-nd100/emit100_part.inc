/*
 * emit100_part.inc - a part of an array, "name(lo:hi)", as an argument of a call, for the
 * ND-100. Part of emit100.c (included there; desc_arg() of emit100_data.inc comes here
 * for IRX_SUB_ARR).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probe
 * tests/oracle100 SA1 (made by tools/oracle/probes100/genp12.py; "SA1 621" is the line
 * with address 621 of the linker's LIST-BRF-CODE of SA1). The catalogue with the listing
 * lines is docs/be-nd100/handler-patterns.md, section 5.
 *
 * RULE: the argument is the descriptor of the whole array with the bounds written -
 * address for index 0, lowest index, highest index (RM 5003) - and PLANC-100 F makes it
 * in the registers T, A, D, stores it into THREE words of the stack element with STF,
 * loads it back with LDF and stores it into the new stack element:
 *     len(bs(0:10))        SAA 12 ; SWAP CLD SA DD ; LDT * ; STF ,B -172 ; LDF ,B -172 ;
 *                          LDX ,B -176 ; STF ,X 6                           (SA1 621-627)
 *     bs(0:n - 1)          LDA I n ; AAA -1 ; SWAP CLD SA DD ; LDT * ; ...   (SA1 647-656)
 *     bs(0:n)              LDA I n ; SWAP CLD SA DD ; LDT * ; ...            (SA1 676-704)
 *     bs(lo:n - 1)         LDA I n ; AAA -1 ; COPY SA DD ; LDA I lo ; LDT * ; ... the
 *                          highest index first, into D; then the lowest      (SA1 724-734)
 *     bs(lo + 1:15)        LDA I lo ; AAA 1 ; STA ,B -167 ; SAA 17 ; COPY SA DD ; LDA ,B
 *                          -167 ; LDT * ; STF ,B -172 ; ... a lowest index that has to
 *                          be worked out comes FIRST and waits in a word behind the
 *                          three                                             (SA1 1024-1036)
 *     bs(2:300)            LDA * (300) ; COPY SA DD ; SAA 2 ; LDT * ; ...    (SA1 1056-1065)
 *     ia(2:4)              SAA 4 ; COPY SA DD ; SAA 2 ; LDT * ; ...  a word array the
 *                          same                                              (SA1 1142-1151)
 *     s(0:k), s a BYTES    LDA ,B k ; SWAP CLD SA DD ; LDT ,B -172 ; STF ,B -165 ; LDF ,B
 *     parameter            -165 ; LDX ,B -176 ; STF ,X 6: the address word of the
 *                          parameter's own descriptor                        (SA1 555-563)
 *     b1(1:n - 2), b1(1:6) LDA I n ; AAA -2 ; COPY SA DD ; SAA 1 ; LDT * ; ...  (SA1 1232-1240)
 * A second part in the same call takes the same three words and X is not loaded again
 * (SA1 1105-1122). The three words are words for values that wait: given back behind
 * the argument.
 * LIMIT, each refused with its own message (BUGS.md nd100 D13): one dimension; bounds
 * of 16 bits without a store or a call in them (the order was not measured); a lowest
 * index that is a constant from -128 to 127, a data-element or worked out; a part as an
 * operand of MONITOR_CALL or as the text of OUTPUT (not measured: emit100_mon.inc and
 * statement() refuse them).
 */

/* A bound as a 16-bit value: the front end hands it over in four bytes (ir.h,
 * IRX_SUB_ARR), a constant or a 16-bit value made wider; the word of the descriptor is
 * its low 16 bits either way. NULL: not such a value. */
static const ir_expr *part_16(const ir_expr *e)
{
    if (e == NULL)
    {
        return NULL;
    }
    if (e->kind == IRX_CONST || e->size == 2)
    {
        return e;
    }
    if (e->kind == IRX_WIDEN && e->a != NULL && e->a->size == 2 && !e->a->is_bool)
    {
        return e->a;
    }
    return NULL;
}

static void part_arg(emitter *em, const ir_expr *e, int k)
{
    const ir_expr *lo = part_16(e->b);
    const ir_expr *hi = part_16(e->c);
    int32_t lov = 0;
    int32_t hiv = 0;
    int lo_const;
    int hi_const;
    int t3;
    int tl = 0;
    int lo_waits = 0;
    int word = -1;
    int through = 0;
    int d = 0;

    if (em->why)
    {
        return;
    }
    if (lo == NULL || hi == NULL || e->a == NULL)
    {
        refuse(em, "a part of an array whose bounds are not 16-bit values");
        return;
    }
    if (has_store(lo) || has_store(hi) || mon_has_call(lo) || mon_has_call(hi))
    {
        refuse(em, "a part of an array with a store or a call in a bound (BUGS.md nd100 "
                   "D13)");
        return;
    }
    if (e->a->kind == IRX_VAR && e->a->var != NULL &&
        (e->a->value % 2 == 0 || (e->a->size == 1 && e->a->value < 0)))
    {
        /* the word with the address for index 0, as for the whole array (desc_arg) */
        word = base_word_eq(em, e->a->var, bytes_index0(e->a->value), e->a->equiv);
    }
    else if (e->a->kind == IRX_DESC && e->a->var == NULL)
    {
        through = 1; /* a parameter: the first word of its descriptor */
        d = frame_at(em, e->a->value);
    }
    else
    {
        refuse(em, "a part of this kind of array as an argument (an array declared inside "
                   "a routine: BUGS.md nd100 D13)");
        return;
    }
    lo_const = is_const(lo, &lov);
    hi_const = is_const(hi, &hiv);
    if (lo_const && ((int16_t)lov < -128 || (int16_t)lov > 127))
    {
        refuse(em, "a part of an array whose lowest index is a constant that is not from "
                   "-128 to 127 (not measured)");
        return;
    }
    if (em->why)
    {
        return;
    }
    /*
     * RULE: the order the three words and the word of a waiting lowest index are taken in
     * depends on the highest index. Highest a constant: the three words first, the lowest
     * index in the word behind them (SA1 1024-1036: STA ,B -167 behind STF ,B -172; PB05).
     * Highest worked out: the lowest index first, the three words behind it.
     * WHY: PLANC-100 F, tests/oracle100 PB01 to PB04 and PB06 (2026-12-24) and TESTUI
     * paintRun (lines 732-733): with the first free word P, the sum of the lowest index is
     * at P and the three words at P + 1 - PB01 ,B -172 / -171, PB02 -170 / -167, PB03 and
     * TESTUI -164 / -163, PB04 -165 / -164, PB06 -167 / -166.
     * LIMIT: a highest index that is a data-element or a parameter beside a waiting
     * lowest index was not measured; it keeps the order of the constant.
     */
    if (!lo_const && !is_simple(em, lo) && !hi_const && !is_simple(em, hi))
    {
        eval(em, lo);
        tl = temp_get(em);
        insn(em, "sta ,b %d", tl);
        lo_waits = 1;
    }
    t3 = slot_get(em, 3);
    if (!lo_waits && !lo_const && !is_simple(em, lo))
    {
        eval(em, lo);
        tl = temp_get(em);
        insn(em, "sta ,b %d", tl);
        lo_waits = 1;
    }
    if (hi_const)
    {
        mon_const(em, hiv); /* SAA, or LDA * through a word of the list */
    }
    else
    {
        eval(em, hi);
    }
    if (lo_const && (int16_t)lov == 0)
    {
        insn(em, "swap cld sa dd"); /* A into D; A := 0, the lowest index */
    }
    else
    {
        insn(em, "copy sa dd");
        if (lo_const)
        {
            insn(em, "saa %d", (int)(int16_t)lov);
        }
        else if (lo_waits)
        {
            insn(em, "lda ,b %d", tl);
        }
        else
        {
            eval(em, lo);
        }
    }
    if (through)
    {
        insn(em, "ldt ,b %d", d);
    }
    else
    {
        ref(em, "ldt", word);
    }
    insn(em, "stf ,b %d", t3);
    insn(em, "ldf ,b %d", t3);
    need_x(em);
    insn(em, "stf ,x %d", k);
    if (lo_waits)
    {
        temp_put(em);
    }
    slot_free(em, t3);
}
