/*
 * emit100_fill.inc - "value =: BYTES data-element" for the ND-100: every element of the
 * BYTES gets the low byte of the value. Part of emit100.c (included there; it uses that
 * file's items, eval(), temp_get() and own_label() of emit100_data.inc).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probe
 * tests/oracle100 FI1 (made by tools/oracle/probes100/genp12.py; "FI1 520" is the line
 * with address 520 of the linker's LIST-BRF-CODE of FI1). The catalogue with the listing
 * lines is docs/be-nd100/handler-patterns.md, section 4.
 *
 * RULE: the store is a loop over the indexes of the BYTES, from its lowest to its
 * highest, written in line: a counter in a word of the stack element, the value loaded
 * and stored with SBYT in every round.
 *     72 =: five               STZ ,B k                   the counter := 0, the lowest index
 *     (five(0:4))        top:  LDX ,B k ; SAT 4 ; SKP DT GRE SX ; JMP out
 *                              SAA 110 ; LDT * (five) ; SBYT
 *                              COPY AD1 SX DA ; STA ,B k ; JMP top
 *                        out:                                           (FI1 766-1000)
 *     x =: one                 the same with LDA I x in the loop        (FI1 642-654)
 *     buf(i) =: one            the value first: LDX ; LDT * ; LBYT ; STA ,B v - then the
 *                              loop with LDA ,B v in it                 (FI1 513-531)
 * The program prints C, D, E, K, H, KK, HHHHH, CCCCC and L for the nine stores of FI1:
 * every element gets the value, as on the ND-500 (where it is one instruction, SFILL).
 * WHY the value's word is not made here: PLANC-100 F never uses that word again (the next
 * such statement takes the next word, FI1 516, 553, 607), so it is a word of the kind the
 * front end makes, in the order of the text (ir.h, IRH_FILL_VALUE; lower.c works the
 * value out into it with a store of its own). What comes here is the loop, with a
 * constant, a data-element or that word as the value. The counter is a word for a value
 * that waits: it is given back behind the loop (FI1: -167 for four stores in a row).
 * RULE: the loop takes TWO words while it lasts, the counter and the word behind it,
 * which no instruction of the loop names.
 * WHY: the count word behind 5INIT is 2 for a program whose only statement that needs a
 * word is "72 =: one" (tests/oracle100 FI2: the counter at -172, count word 2), and 3
 * with a value that is worked out (FI3: the value at -172, the counter at -171); in FI1
 * it is 7 with the last counter at -165, the sixth word. What the real compiler keeps
 * the second word for was not found out (the limit of the loop, which is a constant
 * here, is a guess); it is taken and given back so that the count word is the real one.
 * BUILT SINCE 2026-10-18 (probes XB01 to XB24, all the real object):
 *   - a lowest index other than 0: the counter starts with SAA lo ; STA ,B k (XB01, XB07);
 *   - a highest index above 127: LDT * (a word with it) in place of SAT (XB02, XB12);
 *   - a constant outside -128 to 127: LDA * (a word with it), in front of the base (XB05,
 *     XB09, XB13); the constant 0 is written AFTER the base, LDT * ; SAA 0 (XB08);
 *   - a 32-bit value: its low word is made first, COPY SD DA ; STA ,B v (lower.c; XB06,
 *     XB17), one that is worked out first into a pair of its own, STD ,B p ; COPY SD DA
 *     ; STA ,B v (XB21).
 * LIMIT, each refused with its own message (BUGS.md nd100 D34): BYTES of the module with a
 * lowest index from -128 to 127, a constant of 16 bits, a BYTES declared in a routine
 * (D13); a BYTES parameter is a message of the real compiler (XB03: ILLEGAL DATA TYPE
 * "S"), the front end refuses it.
 */
/* T := the word address for index 0 of the BYTES the store goes into. */
static void fill_base(emitter *em, const ir_expr *dst, int local)
{
    if (local)
    {
        insn(em, "ldt ,b %d", frame_at(em, dst->a->value));
        return;
    }
    ref(em, "ldt", base_word_eq(em, dst->a->var, bytes_index0(dst->a->value), dst->a->equiv));
}

static void fill_bytes(emitter *em, const ir_expr *e)
{
    const ir_expr *v = e->a;
    const ir_expr *dst = e->b;
    int32_t c = 0;
    int k;
    int top;
    int out_l;

    if (em->why)
    {
        return;
    }
    /* A BYTES declared in a routine or in the main program is reached through the word of the
     * frame that holds the address for index 0 (lower.c, array_argument: IRX_DESC): its base
     * is LDT ,B word where a BYTES of the module has LDT * (XB04, XB40 to XB52). */
    int local = dst != NULL && dst->kind == IRX_ADDR_ARR && dst->a != NULL &&
                dst->a->kind == IRX_DESC && dst->a->var == NULL;

    if (v == NULL || dst == NULL || dst->kind != IRX_ADDR_ARR || dst->a == NULL ||
        !(local || (dst->a->kind == IRX_VAR && dst->a->var != NULL && !dst->a->var->external &&
                    dst->a->size == 1)) ||
        dst->lo < -128 || dst->lo > 127 || dst->hi < dst->lo)
    {
        refuse(em, "a value stored into a whole BYTES that is not a BYTES of the module or "
                   "of the routine with a lowest index from -128 to 127 (BUGS.md nd100 D34)");
        return;
    }
    if (is_const(v, &c))
    {
        if ((int32_t)c < -32768 || (int32_t)c > 65535)
        {
            refuse(em, "a constant beyond 16 bits stored into a whole BYTES (not measured, "
                       "BUGS.md nd100 D34)");
            return;
        }
    }
    else if (!is_place(em, v))
    {
        refuse(em, "a value stored into a whole BYTES that the front end did not work out "
                   "into a word (a fault of the ND-100 back end)");
        return;
    }
    k = temp_get(em);
    (void)temp_get(em); /* the word behind the counter: see the head */
    /* RULE: the counter starts at the LOWEST index: STZ for 0, else SAA lo ; STA.
     * WHY: "65 =: b1" with b1(1:5) is SAA 1 ; STA ,B k and "69 =: five" with five(3:8) SAA 3
     * ; STA ,B k (tests/oracle100 XB01, XB07). */
    if (dst->lo == 0)
    {
        insn(em, "stz ,b %d", k);
    }
    else
    {
        insn(em, "saa %d", (int)dst->lo);
        insn(em, "sta ,b %d", k);
    }
    top = own_label(em);
    out_l = own_label(em);
    label(em, top); /* a label of a loop: nothing is known behind it */
    insn(em, "ldx ,b %d", k);
    /* RULE: the highest index is SAT up to 127 and a word of the list above it ("LDT *").
     * WHY: five(0:127) is SAT 177 (XB11), five(0:128) and big(0:199) LDT * (XB12, XB02). */
    if (dst->hi <= 127)
    {
        insn(em, "sat %d", (int)dst->hi);
    }
    else
    {
        ref(em, "ldt", constant_word(em, dst->hi));
    }
    insn(em, "skp dt gre sx");
    jump(em, out_l);
    /* RULE: a constant from -128 to 127 is SAA c, but 0 is written AFTER the base: LDT * ;
     * SAA 0 ; SBYT (XB08). Any other constant is a word of the list, LDA * (XB09: 255, XB13:
     * 128), loaded in front of the base like SAA. */
    if (is_const(v, &c) && (int16_t)c == 0)
    {
        fill_base(em, dst, local);
        insn(em, "saa 0");
    }
    else
    {
        if (is_const(v, &c) && (int16_t)c >= -128 && (int16_t)c <= 127)
        {
            insn(em, "saa %d", (int)(int16_t)c);
        }
        else if (is_const(v, &c))
        {
            ref(em, "lda", constant_word(em, c));
        }
        else
        {
            eval(em, v); /* LDA I x, LDA ,B v: nothing is known here */
        }
        fill_base(em, dst, local);
    }
    insn(em, "sbyt");
    insn(em, "copy ad1 sx da");
    insn(em, "sta ,b %d", k);
    jump(em, top);
    regs_dead(em);
    label(em, out_l);
    temp_put(em);
    temp_put(em);
}
