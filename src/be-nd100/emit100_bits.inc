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
 * WHAT IS NOT BUILT, refused with a message (BUGS.md nd100 D33): a BYTES element as the
 * RIGHT operand ("x OR bs(i)" is LDA I x ; LDX I i ; LDT * ; LBYT ; ORA I x, WO2 657-663:
 * the left operand is loaded, lost in the LBYT and taken from memory after it - measured,
 * not built); XOR with a right operand that is an element or has to be worked out while
 * the left one is a constant or a data-element (not measured); a store or a call inside
 * an operand (the order is not measured); NOT of a 16-bit value (not measured); every
 * word operator on 32-bit values (D20).
 */

/* a AND b, a OR b, a XOR b into A. */
static void word_op(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;
    int32_t v;

    if (a == NULL || b == NULL || a->size != 2 || b->size != 2)
    {
        refuse(em, "AND, OR or XOR between values that are not 16 bits (BUGS.md nd100 D33)");
        return;
    }
    if (has_store(a) || has_store(b) || mon_has_call(a) || mon_has_call(b))
    {
        refuse(em, "a store or a call inside AND, OR or XOR (the order the real compiler "
                   "works the operands out in is not measured: BUGS.md nd100 D33)");
        return;
    }
    if (e->kind == IRX_XOR)
    {
        if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
        {
            eval(em, a);
            insn(em, "sat %d", (int16_t)v);
        }
        else if (is_simple(em, b))
        {
            eval(em, a);
            op_simple(em, "ldt", b);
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
        return;
    }
    {
        const char *op = e->kind == IRX_AND ? "and" : "ora";
        /* RULE: "a AND b" and "a OR b" with b known to be in A and a another data-element
         * (or word of the frame) take a from memory: AND I a, ORA I a - no load. The rule
         * of "a + b" in binary().
         * WHY: "5 =: i ; 7 =: j ; NOT (i AND j) =: k" is SAA 5 ; STA I i ; SAA 7 ; STA I j
         * ; AND I i ; COPY CM1 SA DA ; STA I k (tests/oracle100 XC5, listing 550). */
        if (place_var(em, a) != NULL && place_var(em, b) != NULL &&
            em->a_var == place_var(em, b) && place_var(em, a) != place_var(em, b))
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
}
