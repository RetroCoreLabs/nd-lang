/*
 * emit100_bits.inc - the word operators AND, OR and XOR between 16-bit values that are
 * no BOOLEANs. Part of emit100.c (included there; it uses that file's eval(), op_simple()
 * and through_temp(), and op_elem() of emit100_data.inc). BOOLEAN AND / OR are
 * emit100_data.inc, bits of a pack word emit100_packed.inc.
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 WO1 and WO2 (made by tools/oracle/probes100/genp12.py; "WO1 532" is the
 * line with address 532 of the linker's LIST-BRF-CODE of WO1). The catalogue with the
 * listing lines is docs/be-nd100/handler-patterns.md, section 3.
 *
 * AND and OR are the machine's AND and ORA with an operand in memory; a constant is ALWAYS
 * a word of the list - there is no form with the constant in the instruction, and nothing
 * is worked out by the compiler ("x AND -1" and "x AND 0" are AND * too, WO1 1202, 1205):
 *     x AND 127            LDA I x ; AND * (a word with 127)                (WO1 531-532)
 *     x AND m              LDA I x ; AND I m                                (WO1 567-570)
 *     x OR 7, x OR m       LDA I x ; ORA * ; LDA I x ; ORA I m              (WO1 606-607, 644-645)
 *     p AND q              LDA ,B p ; AND ,B q    parameters and locals     (WO1 465-466)
 *     (x + 1) AND m        LDA I x ; AAA 1 ; AND I m                        (WO1 770-772)
 *     x AND (m + 1)        LDA I m ; AAA 1 ; AND I x: the side that is worked out
 *                          first, like +                                    (WO1 1010-1012)
 *     7 AND x              SAA 7 ; AND I x                                  (WO1 1077-1100)
 *     (x + 1) OR (m - 1)   LDA I x ; AAA 1 ; STA ,B t ; LDA I m ; AAA -1 ; ORA ,B t
 *                                                                           (WO1 1030-1035)
 *     x AND ia(i)          LDA I x ; LDX I i ; AND ,X I ia                  (WO2 576-600)
 *     ia(i) AND m          LDX I i ; LDA ,X I ia ; AND I m                  (WO2 616-620)
 *     bs(i) AND 95         LDX I i ; LDT * ; LBYT ; AND *                   (WO2 636-641)
 * XOR has no form with an operand in memory: the right operand goes into T and the
 * machine's REXO ST DA (145065B) follows:
 *     x XOR 7              LDA I x ; SAT 7 ; REXO ST DA                     (WO1 663-665)
 *     x XOR 300, x XOR m   LDA I x ; LDT * ; REXO ; LDA I x ; LDT I m ; REXO  (WO1 703-705, 750-752)
 *     c XOR p              LDT ,B p ; REXO ST DA (c is in A)                (WO1 474-475)
 *     (x + 1) XOR (m - 1)  LDA I x ; AAA 1 ; STA ,B t ; LDA I m ; AAA -1 ; LDT ,B t ; REXO
 *                          ST DA                                            (WO1 1053-1061)
 *
 * AN ELEMENT AS AN OPERAND (round 2026-10-18, tests/oracle100 WO3 and XO01 to XO72; the
 * listing numbers are those of the XO probes; docs/measurements/and-or-xor-2026-10-18.md):
 * both operands are described first, by the rule of emit100_pair.inc, with AND / ORA in
 * place of ADD and REXO ST DA through T for XOR:
 *     x OR bs(i)           LDA I x ; LDX I i ; LDT * ; LBYT ; ORA I x : the left operand
 *                          is loaded, lost in the LBYT and taken from memory after it
 *                                                                           (XO01 560-564)
 *     (x + 1) OR bs(i)     ... AAA 1 ; LDX I i ; LDT * ; STA ,B t ; LBYT ; ORA ,B t (XO04)
 *     x AND bs(i + 1)      COPY SA DX ; AAX 1 ; LDA I x ; LDT * ; LBYT ; AND I x    (XO02)
 *     ia(j) OR bs(i)       the element first, then STA ,B t ; LBYT ; ORA ,B t       (XO07)
 *     bs(i) OR ia(j)       LBYT, then ORA ,X I ia                                   (XO08)
 *     x AND ia(i + 1)      LDX I i ; AAX 1 ; LDA I x ; AND ,X I ia                  (XO17)
 *     x XOR ia(i)          LDA I x ; LDX I i ; LDT ,X I ia ; REXO ST DA             (XO10)
 *     x XOR bs(i)          ... LBYT ; COPY SA DT ; LDA I x ; REXO ST DA             (XO09)
 *     ia(i) XOR (x + 1)    the value and the element change places: the value into A,
 *                          the element into T                              (XO33, XO34)
 *     x XOR (y + 1)        the right side into A, x into T: LDA I y ; AAA 1 ; LDT I x ;
 *                          REXO ST DA                                      (XO14, XO15)
 *     a AND b, a XOR b with b in A (STA just before) and a another data-element: a from
 *     memory (AND I a) or LDT I a ; no load of A                           (XC5, XO25)
 *     A CALL as the whole operand is worked out like a value: x AND f(1) is the call and
 *     AND I x; f(7) OR f(1) the call, STA ,B t, the call, ORA ,B t       (XO19 to XO21)
 * The value of an element XOR that is used as an ARGUMENT or in a condition leaves a
 * STT ,B t behind it (pair_t_wait in emit100_pair.inc, XO51, XO56, XO61, XO66).
 *
 * WHAT IS NOT BUILT, refused with a message (BUGS.md nd100 D33): a store inside an
 * operand, and a call inside a bigger operand or beside an element (the order is not
 * measured) - except a call inside a bigger operand beside a constant or a data-element of
 * the module, built from probes CB1 to CB8 (word_op); every word operator on 32-bit values is in emit100_long.inc.
 */

/* a XOR b into A: REXO ST DA with the right operand in T (or SAT for a small constant). */
static void word_xor(emitter *em, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    /* RULE: "a XOR b" with b known to be in A and a another data-element: a goes into T,
         * A is not loaded - XOR commutes, and this is the rule of AND / OR below.
         * WHY: "2 =: y ; x XOR y XOR 5 =: i" is SAA 2 ; STA I y ; LDT I x ; REXO ST DA ; SAT
         * 5 ; REXO ST DA ; STA I i (XO25, listing 553-556). */
    if (place_var(em, a) != NULL && place_var(em, b) != NULL && em->a_var == place_var(em, b) &&
        place_var(em, a) != place_var(em, b))
    {
        op_simple(em, "ldt", a);
    }
    else if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        eval(em, a);
        insn(em, "sat %d", (int16_t)v);
    }
    else if (is_simple(em, b))
    {
        eval(em, a);
        op_simple(em, "ldt", b);
    }
    else if (is_simple(em, a) && !is_elem_operand(em, b) && !bytes_operand(em, b) &&
             byte_elem(b) == NULL && b->kind != IRX_ELEM)
    {
        /* RULE: "a XOR b" with a constant or data-element a and b worked out: b is worked
             * out into A and a goes into T (SAT a, or LDT through its word).
             * WHY: "x XOR (y + 1)" is LDA I y ; AAA 1 ; LDT I x ; REXO ST DA and "5 XOR (y +
             * 1)" the same with SAT 5 (XO14, XO15). */
        int32_t k;
        eval(em, b);
        if (is_const(a, &k) && (int16_t)k >= -128 && (int16_t)k <= 127)
        {
            insn(em, "sat %d", (int16_t)k);
        }
        else
        {
            op_simple(em, "ldt", a);
        }
    }
    else if (!is_simple(em, a) && !is_elem_operand(em, b) && !bytes_operand(em, b) &&
             byte_elem(b) == NULL && b->kind != IRX_ELEM)
    {
        int t;
        eval(em, a);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        eval(em, b);
        insn(em, "ldt ,b %d", t);
        temp_put(em);
    }
    else
    {
        refuse(em, "XOR with this kind of right operand (an array element, or a value "
                   "that is worked out beside a constant or a data-element: BUGS.md "
                   "nd100 D33)");
        return;
    }
    insn(em, "rexo st da");
}

/* a AND b and a OR b into A (the operand b may already be in A). */
static void word_and_or(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b)
{
    const char *op = e->kind == IRX_AND ? "and" : "ora";
    /* RULE: "a AND b" and "a OR b" with b known to be in A and a another data-element
         * (or word of the frame) take a from memory: AND I a, ORA I a - no load. The rule
         * of "a + b" in binary().
         * WHY: "5 =: i ; 7 =: j ; NOT (i AND j) =: k" is SAA 5 ; STA I i ; SAA 7 ; STA I j
         * ; AND I i ; COPY CM1 SA DA ; STA I k (tests/oracle100 XC5, listing 550). */
    if (place_var(em, a) != NULL && place_var(em, b) != NULL && em->a_var == place_var(em, b) &&
        place_var(em, a) != place_var(em, b))
    {
        op_simple(em, op, a);
        return;
    }
    if (is_simple(em, b))
    {
        eval(em, a);
        op_simple(em, op, b); /* a constant: a word of the list, always */
    }
    else if (byte_elem(b) != NULL || (b->kind == IRX_ELEM && !is_elem_operand(em, b)))
    {
        refuse(em, "AND or OR with a BYTES element, or an element whose index has to "
                   "be worked out, as the right operand (BUGS.md nd100 D33)");
    }
    else if (is_elem_operand(em, b) && is_simple(em, a))
    {
        eval(em, a);
        op_elem(em, op, b); /* x AND ia(i) */
    }
    else if (is_elem_operand(em, b))
    {
        refuse(em, "AND or OR between a value that is worked out and an array element "
                   "(BUGS.md nd100 D33)");
    }
    else if (is_simple(em, a))
    {
        eval(em, b);
        op_simple(em, op, a); /* x AND (m + 1): the right side first */
    }
    else if (byte_elem(a) != NULL || a->kind == IRX_ELEM)
    {
        refuse(em, "AND or OR between an array element and a value that is worked out "
                   "(BUGS.md nd100 D33)");
    }
    else
    {
        through_temp(em, op, a, b, NULL);
    }
}

/* a AND b, a OR b, a XOR b into A. */
static void word_op(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;

    if (a == NULL || b == NULL || a->size != 2 || b->size != 2)
    {
        refuse(em, "AND, OR or XOR between values that are not 16 bits (BUGS.md nd100 D33)");
        return;
    }
    /* A call is the whole of an operand that is worked out like any other value: "x AND
     * f(1)" is the call, AND I x; "f(1) AND x" the call, AND I x; "f(7) OR f(1)" the call, STA
     * ,B t, the call, ORA ,B t (XO19 to XO21). A call inside a bigger operand, or beside
     * an array element, is not measured.
     * RULE: a call inside a bigger operand, with a constant or a data-element of the module
     * as the other operand, is that operand worked out into A first and then the operator
     * with the other from memory, as for any worked-out operand beside a simple one:
     * "(f(6) SHIFT -8) AND 377B" is the call ; SHA SHR 10 ; AND * ; "(f(6) + 1) AND 377B"
     * the call ; AAA 1 ; AND *; "y OR (f(6) SHIFT -8)" the call ; SHA SHR 10 ; ORA I y;
     * "(f(6) SHIFT -8) XOR 377B" the call ; SHA SHR 10 ; LDT * ; REXO ST DA.
     * WHY: tests/oracle100 SH1 to SH8 (listing 532-534 in each; SH3 a store into an
     * element, SH4 and SH5 a comparison). LIMIT: a local or parameter as the other operand
     * and a call inside both operands are not measured and stay refused. */
    int call_in_a = mon_has_call(a) && a->kind != IRX_CALL;
    int call_in_b = mon_has_call(b) && b->kind != IRX_CALL;
    int32_t kv;
    int call_beside_simple =
        (call_in_a && !mon_has_call(b) && (is_const(b, &kv) || is_global(em, b))) ||
        (call_in_b && !mon_has_call(a) && (is_const(a, &kv) || is_global(em, a)));
    if (has_store(a) || has_store(b) || ((call_in_a || call_in_b) && !call_beside_simple) ||
        ((mon_has_call(a) || mon_has_call(b)) && (a->kind == IRX_ELEM || b->kind == IRX_ELEM ||
                                                  byte_elem(a) != NULL || byte_elem(b) != NULL)))
    {
        refuse(em, "a store inside AND, OR or XOR, or a call inside a bigger operand or "
                   "beside an array element (not measured: BUGS.md nd100 D33)");
        return;
    }
    /* RULE: an element on the right (or an element on the left and a value that is worked
     * out on the right, for AND and OR) goes by the rule of emit100_pair.inc, as for + and
     * *: both operands are described first (XO01 to XO10, XO17).
     * WHY and LIMIT: pair_wanted, pair_arith, pair_xor. */
    {
        pair_op po = e->kind == IRX_AND ? PO_AND : e->kind == IRX_OR ? PO_OR : PO_XOR;
        /* RULE: "element XOR value" is worked out as "value XOR element" (XOR commutes): the
         * value into A, the element into T.
         * WHY: "ia(i) XOR (x + 1)" is LDA I x ; AAA 1 ; LDX I i ; LDT ,X I ia ; REXO ST DA
         * (XO33) and "bs(i) XOR (x + 1)" the same with LBYT in the shape of "(x + 1) XOR
         * bs(i)" (XO34, XO32). AND and OR are not turned round (XO30, XO31). */
        if (po == PO_XOR && pair_kind_of(em, a) == PK_ELEM && pair_kind_of(em, b) == PK_VALUE)
        {
            const ir_expr *t = a;
            a = b;
            b = t;
        }
        if (pair_wanted(em, po, a, b))
        {
            if (po == PO_XOR)
            {
                pair_xor(em, a, b);
            }
            else
            {
                pair_arith(em, po, a, b, NULL);
            }
            return;
        }
    }
    if (e->kind == IRX_XOR)
    {
        word_xor(em, a, b);
        return;
    }
    {
        word_and_or(em, e, a, b);
    }
}
