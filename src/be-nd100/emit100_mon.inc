/*
 * emit100_mon.inc - MONITOR_CALL for the ND-100. Part of emit100.c (included there; it
 * uses that file's items, eval(), the words for values that wait, desc_arg() of
 * emit100_data.inc and rec_addr_eval() of emit100_rec.inc).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 MC1 and MC2 (made by tools/oracle/probes100/genp10.py and genp11.py;
 * "MC2 664" is the line with address 664 of the linker's LIST-BRF-CODE of MC2). The
 * catalogue with the listing lines is docs/be-nd100/handler-patterns.md, section 2.
 *
 * WHAT A MONITOR CALL IS (RM 8750): a call of the routine 5MON_P of the SINTRAN III
 * Monitor Call Package (MON-CALL-1B-A00:BRF, loaded in front of the runtime), which gets
 * the ADDRESS of every operand as a parameter, the call number first. The parameters are
 * written into the new stack element like those of any call: the number's address at X
 * + 6, the operands behind it.
 *     MONITOR_CALL(2B, 1, ch)      SAA 2 ; STA ,B -172 ; COPY SB DA ; AAA -172 ; LDX ,B
 *                                  -176 ; STA ,X 6 ; SAA 1 ; STA ,B -171 ; COPY SB DA ; AAA
 *                                  -171 ; STA ,X 7 ; LDA * (the address of ch) ; STA ,X 10
 *                                  ; JPL I (5MON_P ; JPL I (5ERET           (MC1 505-523)
 * What is handed over for each kind of operand:
 *     the number, a constant       the number into A (SAA, or LDA * through a word of
 *                                  the list when it does not fit: 221B, MC2 664), into
 *                                  a word of the stack element, and that word's address
 *     a constant operand           the same: "300" is LDA * ; STA ,B -164 ; COPY SB DA ;
 *                                  AAA -164                                 (MC2 626-632)
 *     a value that is worked out   the same with the value in A: "ch + 1" is LDA I ch ;
 *                                  AAA 1 ; STA ,B -170 ; COPY SB DA ; AAA -170 (MC1 537-544)
 *     a data-element of the module its address word, LDA * - 16 bits (MC1 520) and 32
 *                                  bits alike (s4, n4: MC2 676-701)
 *     a parameter or a local       COPY SB DA ; AAA d - of 16 bits (MC2 562-572) and of
 *                                  32 bits, its first word (l4: MC2 605-607)
 *     an element of a word array   the address for index 0 and the index: LDA * ; AAA 2
 *     with a constant index        (ia(2): MC2 623-625)
 *     BYTES or an array            the THREE words of its descriptor, like an argument
 *                                  of a call: SAA 77 ; SWAP CLD SA DD ; LDT * ; STF ,X 7
 *                                  for nm(0:63), and the next operand at X + 12B
 *                                  (MC2 672-677)
 * A name gives the code of its number ('OutByte' is 2B: MC1 524-546; the front end reads
 * the name out of the MON-CALL-NAMES file). The words taken for the number and for
 * constants and values are words for values that wait: they are given back behind the
 * call (the next MONITOR_CALL takes the same ones, MC1 506 and 525). With a handler in
 * force the word behind the call is JPL to it (MC2 702-703; emit100_on.inc).
 *
 * WHAT IS NOT BUILT, each refused with its own message (BUGS.md nd100 D28): a number that
 * is no constant, a 32-bit constant or value as an operand, a BYTES element or an element
 * with an index that is no constant, an element of a 32-bit array, a record, an imported
 * data-element, a call inside an operand - none of them measured.
 */

/* 1 if the expression holds a call somewhere. */
static int mon_has_call(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_CALL)
    {
        return 1;
    }
    return mon_has_call(e->a) || mon_has_call(e->b) || mon_has_call(e->c);
}

/* A 16-bit constant into A, as eval() does it for IRX_CONST. */
static void mon_const(emitter *em, int32_t v)
{
    v = (int16_t)v;
    if (v >= -128 && v <= 127)
    {
        insn(em, "saa %d", (int)v);
    }
    else
    {
        ref(em, "lda", constant_word(em, v));
    }
}

/* What A holds goes into a new word of the stack element, and the address of that word
 * becomes parameter word k of the new stack element: STA ,B t ; COPY SB DA ; AAA t ; [LDX
 * ,B -176 ;] STA ,X k (MC1 506-512). */
static void mon_word(emitter *em, int k)
{
    int t = temp_get(em);
    insn(em, "sta ,b %d", t);
    insn(em, "copy sb da");
    insn(em, "aaa %d", t);
    need_x(em);
    insn(em, "sta ,x %d", k);
}

static void mon_call(emitter *em, const ir_expr *e)
{
    int32_t v;
    int k = X_PARAM;
    int taken = 0;
    int i;

    if (em->why)
    {
        return;
    }
    /* Inside a routine declared in a routine the call is the same; only the word behind
     * it is JMP I ,B d through that routine's return address (error_exit), and the
     * parameter of the inner routine is a word of the frame: COPY SB DA ; AAA d (EZ5
     * 475-524, real PLANC-100 F, loaded with MON-CALL-1B-A00). */
    if (e->leave_slot && (em->sub == NULL || e->leave_slot != em->sub->sub_slot))
    {
        refuse(em, "MONITOR_CALL inside a routine declared inside another one, where an "
                   "ordinary call is refused too (BUGS.md nd100 D2)");
        return;
    }
    if (e->a == NULL || !is_const(e->a, &v) || v < 0 || v > 32767)
    {
        refuse(em, "MONITOR_CALL with a number that is not a constant (BUGS.md nd100 D28)");
        return;
    }
    mon_const(em, v);
    mon_word(em, k++);
    taken++;
    for (i = 0; i < e->nargs && !em->why; i++)
    {
        const ir_arg *a = &e->args[i];
        const ir_expr *x = a->e;
        if (a->mode == IRA_DESC)
        {
            /* BYTES, an array or a text: the three words of the descriptor, written by
             * the code of an argument of a call (emit100_data.inc) */
            if (x != NULL && x->kind == IRX_SUB_ARR)
            {
                refuse(em, "a part of an array as a MONITOR_CALL parameter (not measured: "
                           "BUGS.md nd100 D28)");
                return;
            }
            desc_arg(em, x, k);
            k += 3;
            continue;
        }
        if (a->mode != IRA_REF || x == NULL)
        {
            refuse(em, "this kind of MONITOR_CALL parameter (BUGS.md nd100 D28)");
            return;
        }
        if (is_const(x, &v))
        {
            if (v < -32768 || v > 65535)
            {
                refuse(em, "a 32-bit constant as a MONITOR_CALL parameter (BUGS.md nd100 "
                           "D28)");
                return;
            }
            mon_const(em, v);
            mon_word(em, k++);
            taken++;
        }
        else if (((x->kind == IRX_VAR && x->var != NULL && !x->var->is_record) ||
                  x->kind == IRX_LOCAL) &&
                 (x->size == 2 || x->size == 4))
        {
            /* a data-element of 16 or 32 bits: its address, the first word (LDA * for
             * one of the module, COPY SB DA ; AAA d for a word of the stack element -
             * the code of ADDR, emit100_rec.inc) */
            ir_expr addr;
            memset(&addr, 0, sizeof addr);
            addr.kind = IRX_ADDR;
            addr.size = 4;
            addr.a = (ir_expr *)x; /* only read */
            rec_addr_eval(em, &addr);
            need_x(em);
            insn(em, "sta ,x %d", k++);
        }
        else if (x->kind == IRX_ELEM && x->size == 2)
        {
            /* an element of a word array with a constant index: LDA * ; AAA index (the
             * code of ADDR of an element, which refuses every other index) */
            ir_expr addr;
            memset(&addr, 0, sizeof addr);
            addr.kind = IRX_ADDR;
            addr.size = 4;
            addr.a = (ir_expr *)x; /* only read */
            rec_addr_eval(em, &addr);
            need_x(em);
            insn(em, "sta ,x %d", k++);
        }
        else if (x->size == 2 && !has_store(x) && !mon_has_call(x))
        {
            /* a value worked out in 16 bits */
            eval(em, x);
            mon_word(em, k++);
            taken++;
        }
        else
        {
            refuse(em, "this kind of MONITOR_CALL parameter (a BYTES element, a record, a "
                       "32-bit value, a store or a call in it: BUGS.md nd100 D28)");
            return;
        }
    }
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, "5MON_P"));
    error_exit(em, e->handler); /* JPL I (5ERET, or JPL to the handler in force */
    em->x_frees = 0;
    while (taken-- > 0)
    {
        temp_put(em);
    }
}
