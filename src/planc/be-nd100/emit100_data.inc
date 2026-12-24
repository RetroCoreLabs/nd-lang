/*
 * emit100_data.inc - BOOLEAN values and conditions, and arrays and BYTES, for the
 * ND-100. Part of emit100.c (included there after emit100_routines.inc; it uses that
 * file's items, lists, eval() and cond_jump()). The first half is BOOLEAN; the second,
 * with a head comment of its own, is ARRAYS AND BYTES.
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100/DB1 .. DB5 (run
 * tools/oracle/run-probes100.sh on a probe; the listing is NAME.CODE in the output
 * directory). "DB1 511" below is the line with address 511 of DB1.CODE. The catalogue with
 * the listing lines is docs/be-nd100/data-patterns.md ("DP n" below is a section of it).
 *
 * WHAT A BOOLEAN IS ON THE ND-100 (DP 1): one word, 1 for TRUE and 0 for FALSE. A BOOLEAN
 * data-element, parameter, in-value, out-value and local is loaded, stored and passed
 * like an INTEGER word (DB1 531-532: "p =: r" is LDA I p ; STA I r; DB4 522-523: "TRUE =:
 * f" into a WRITE parameter is SAA 1 ; STA ,B -172), so is_global() and is_local() in
 * emit100.c take a BOOLEAN place like any other one-word place. Only what is in this file
 * is special to a BOOLEAN.
 *
 * THE REGISTER MEMORY (emit100_regs.inc) is not told anything here: every line goes
 * through insn(), ref(), jump() and label(), which forget what they do not know, and a
 * label made here (own_label) is one the register memory never joins at, so A and T are
 * unknown behind it.
 *
 * NOT COVERED, each refused with its own message: XOR between BOOLEANs; AND / OR with a
 * constant operand; a call or a store among the operands of AND / OR that are worked out
 * as a value; a call inside the value of OUTPUT.
 */

/*
 * A label of this back end's own, beside the labels of the intermediate form.
 * Why: a relation worked out as a value needs two places to jump to that the front end
 * did not make (DB1 511-515).
 * Limit: the number comes after every label of the routine and after the label of its
 * entry (begin_routine), and the names count on through the routines of a module as
 * theirs do (finish_routine adds em->nlabels to the base).
 */
static int own_label(emitter *em)
{
    int64_t *la = (int64_t *)realloc(em->label_addr, ((size_t)em->nlabels + 2u) * sizeof *la);
    if (la == NULL)
    {
        /* out of memory: the unit is refused; the label number is still handed out and
         * the writes below are skipped */
        refuse(em, "out of memory");
        return em->nlabels++;
    }
    em->label_addr = la;
    la[em->nlabels] = 0;
    la[em->nlabels + 1] = 0;
    return em->nlabels++;
}

/* 1 if there is a call, a store or anything else that changes storage inside e. */
static int bool_has_effect(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    switch (e->kind)
    {
    case IRX_CONST:
    case IRX_VAR:
    case IRX_LOCAL:
        return 0;
    case IRX_REL:
    case IRX_SETREL: /* two one-word sets: set_cond_jump, emit100_set.inc */
    case IRX_AND:
    case IRX_OR:
    case IRX_BNOT:
    case IRX_WIDEN:
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_NEG:
        return bool_has_effect(e->a) || bool_has_effect(e->b);
    default:
        return 1;
    }
}

/*
 * The value of a BOOLEAN that is worked out - a relation, NOT, AND, OR - into A, as the
 * word 1 or 0. Returns 0 for every other kind of BOOLEAN (a constant, a place, a call, a
 * store): eval() in emit100.c does those as it does a one-word integer.
 *
 * A RELATION (DP 1.2): the jump of the condition, to the place where 0 is loaded.
 *     a < b =: p       LDA I a ; LDT I b ; SKP DA LST ST ; JMP *3 ; SAA 1 ; JMP *2 ; SAA 0 ;
 *                      STA I p                                          (DB1 510-516)
 *     a >< 0 =: q      LDA I a ; JAZ *3 ; SAA 1 ; JMP *2 ; SAA 0        (DB1 650-654)
 *     v > 0 RETURN     LDA ,B -172 ; SKP LST SA ; JMP *3 ; SAA 1 ; JMP *2 ; SAA 0
 *                                                                       (DB4 465-472)
 * NOT (DP 1.3): the value, then bit 0 of A is turned - "BSET BCM 0 DA", 174405B.
 *     NOT p =: r       LDA I p ; BSET BCM 0 DA ; STA I r                (DB2 563-565)
 *     NOT (a < b) =: r the relation as above, then BSET BCM 0 DA        (DB3 615-624):
 *                      as a VALUE the relation is not turned round, as a condition it is
 *                      (cond_bool).
 * AND, OR (DP 1.4): both sides are always worked out; the instruction is AND / ORA.
 *     p AND q =: r     LDA I p ; AND I q ; STA I r                      (DB2 512-513)
 *     p OR q =: r      LDA I p ; ORA I q ; STA I r                      (DB2 536-540)
 *     @ AND f =: loc   AND ,B -172 ; STA ,B -170        (@ is in A)     (DB4 511-513)
 *     p AND a < b      the relation ; AND I p         the right side first when the left
 *                                                     is a place        (DB3 650-657)
 *     p AND NOT q      LDA I q ; BSET BCM 0 DA ; AND I p                (DB3 720-722)
 *     a < b AND b < 9  the left relation ; STA ,B t ; the right relation ; AND ,B t
 *                                                                       (DB3 510-526)
 *     a > b OR b = 5   the same with ORA ,B t                           (DB3 552-571)
 * Limit: the three shapes above are the measured ones. A constant as an operand, XOR,
 * and a call or a store among the operands are refused: the order PLANC-100 works them
 * out in is not measured.
 */
static void label_fwd(emitter *em, int l); /* below, in front of cond_bool */

static int bool_value(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;
    const char *op;
    const ir_var *t;
    int lf;
    int lend;

    switch (e->kind)
    {
    case IRX_REL:
    case IRX_SETREL: /* two one-word sets: set_cond_jump, emit100_set.inc */
        lf = own_label(em);
        lend = own_label(em);
        cond_jump(em, e, lf, 0);
        t = em->t_var;
        insn(em, "saa 1");
        jump(em, lend);
        /* RULE: in front of the jump behind SAA 1 the limit of a list is 122, two words
         * less than 124, as in front of a skip and its jump.
         * WHY: probes with that jump 115 to 124 words past the call of 5INIT, the oldest
         * thing on the list (tests/oracle100 VJ115 to VJ124, "n > 3 =: f"): at 121 no
         * list stands in front of it, at 122, 123 and 124 the list does, with SAA 1 at
         * 121 to 123 and no list in front of SAA 1. PKQ1 ("n > 3 =: v.i2(n + 1)", the
         * jump at 120 in the final addresses) is the real object with this rule, which
         * counts in first-pass addresses (BUGS.md nd100 D53).
         * LIMIT: measured for a relation of 16-bit values as a value; the room asked for
         * may be the jump and the SAA 0 behind its label, the probes do not say which. */
        em->items[em->nitems - 1].ahead = 2;
        /* RULE: that jump puts NO word on the list (as the jumps inside a relation of
         * 32-bit values, pool_first): when a list stands in front of it, the next list is
         * measured from the first word put on it behind the jump.
         * WHY: with the list in front of that jump (as VJ123), 80 stores into a local
         * behind the relation and no list among them (tests/oracle100 VK1: a word for the
         * jump would give a list with nothing to write, JMP * 1, 124 words on); with
         * "n =: w" 0 to 3 stores behind the relation, the next list's jump stands 124
         * words past STA I w each time (VK2 to VK5: 676/1072, 700/1074, 702/1076,
         * 704/1100); PKQB, the list at 1312, 123 past LDT * at 1117 in the final
         * addresses (BUGS.md nd100 D54).
         * LIMIT: measured with the jump's target, SAA 0, one word on and no list between
         * them; the jump of an IF whose target came still keeps its word (P4, PF01). */
        em->items[em->nitems - 1].near = 1;
        regs_dead(em); /* SAA 0 is reached through its label only */
        /* RULE: the two labels of a relation as a value are joined like the label of an IF
         * (label_fwd below: every jump to them stands in front of them), so what X holds
         * on every way to them is known behind them.
         * WHY: "checkB('...', a = b, TRUE)" is ... LDX ,B -176 ; STF ,X 6 ; LDA I a ; LDT I b
         * ; SKP DA EQL ST ; JMP ; SAA 1 ; JMP ; SAA 0 ; STA ,X 11 - no second LDX behind
         * the labels (the chat test program CHATTST, its real object at 15254; BUGS.md
         * nd100 D37).
         * LIMIT: the jumps are the one of the comparison and the one behind SAA 1. */
        label_fwd(em, lf);
        insn(em, "saa 0");
        label_fwd(em, lend);
        /* RULE: what T was known to hold behind the comparison it is known to hold behind
         * the whole relation.
         * WHY: "a < b =: p ; a = b =: q" has no second LDT I b (DB1 510-520), and "a < b
         * AND b < 9 =: p" goes on with COPY ST DA for b (DB3 510-517): the real compiler
         * does not forget T at the two places this value jumps to, although it forgets T
         * at a label of the source (byte-rules.md 1.7).
         * LIMIT: between the comparison and here stand SAA 1, JMP and SAA 0 and nothing
         * else, on both ways; none of them changes T. A later change that puts anything
         * else between the two labels must drop this line. */
        em->t_var = t;
        return 1;
    case IRX_BNOT:
        eval(em, a);
        insn(em, "bset bcm 0 da");
        return 1;
    case IRX_AND:
    case IRX_OR:
        op = e->kind == IRX_AND ? "and" : "ora";
        if (pk_andor(em, e))
        { /* a bit of a RECORD PACKED or a BOOLEAN ARRAY PACKED: emit100_packed.inc
           * (tests/oracle100 PKR2, PKR3) */
            return 1;
        }
        if (a->kind == IRX_CONST || b->kind == IRX_CONST)
        {
            refuse(em, "AND or OR between a BOOLEAN and a constant, as a value");
            return 1;
        }
        if (bool_has_effect(a) || bool_has_effect(b))
        {
            refuse(em, "a call or a store among the operands of AND or OR, as a value");
            return 1;
        }
        if (is_place(em, b))
        {
            eval(em, a);
            op_simple(em, op, b);
        }
        else if (is_place(em, a))
        {
            eval(em, b);
            op_simple(em, op, a);
        }
        else
        {
            through_temp(em, op, a, b, NULL);
        }
        return 1;
    case IRX_XOR:
        /* RULE: XOR between two BOOLEAN data-elements is the XOR of two words
         * (emit100_bits.inc, word_xor): the left one in A, the right one into T, REXO ST DA.
         * WHY: "OUTPUT(1,'L',yes XOR yes)" is LDA I yes ; COPY SA DT ; REXO ST DA ; STA ,X 12
         * (PLANC-100 F, tutorial T0501); "p XOR q" LDA I p ; LDT I q ; REXO ST DA (SX06).
         * LIMIT: two places of the module without a store or a call; any other operand
         * (a relation, AND, OR, a call) was not measured. */
        if (is_place(em, a) && is_place(em, b) && !bool_has_effect(a) && !bool_has_effect(b) &&
            a->kind == IRX_VAR && b->kind == IRX_VAR)
        {
            if (place_var(em, a) == place_var(em, b))
            {
                eval(em, a); /* one place on both sides: T from A (T0501, SX06 "q XOR q") */
                insn(em, "copy sa dt");
                insn(em, "rexo st da");
                return 1;
            }
            word_xor(em, a, b);
            return 1;
        }
        refuse(em, "XOR between BOOLEANs that are not two data-elements of the module");
        return 1;
    case IRX_WIDEN:
        /* the front end widens a BOOLEAN for the ND-500's library (lower_output); on the
         * ND-100 it is the same word */
        if (a && a->is_bool)
        {
            eval(em, a);
            return 1;
        }
        return 0;
    default:
        return 0;
    }
}

/*
 * A condition that is not one relation: jump to `l` if it holds (`when` = 1) or if it
 * does not (`when` = 0). Called by cond_jump() in emit100.c.
 *
 * A BOOLEAN PLACE OR CALL (DP 1.5): the value into A and a jump on A.
 *     IF p THEN            LDA I p ; JAZ else                           (DB1 533-534)
 *     IF NOT q THEN        LDA I q ; JAF past                           (DB1 601-602)
 *     DO WHILE p           LDA I p ; JAZ out                            (DB3 1050-1051)
 *     IF pos(a) THEN       the call ; JPL I (5ERET ; JAZ else           (DB4 1000-1002)
 *     a >= b =: p ; IF p   ... STA I p ; JAZ      no load: A holds p    (DB1 630-631)
 * It is written as the skip on A with its jump, which pool_shorten (emit100_regs.inc)
 * makes one instruction when the jump is short - the same two forms as an integer
 * compared with 0.
 * NOT (DP 1.6): the condition under it with the jump turned round; nothing is worked out
 * for the NOT itself.
 *     IF NOT (a < b)       LDA I a ; LDT I b ; SKP DA GRE ST ; JMP else (DB2 763-766)
 * AND, OR (DP 1.7): the right side is not worked out when the left side settles it.
 *     IF p AND q           LDA I p ; JAZ else ; LDA I q ; JAZ else      (DB2 610-613)
 *     IF p OR q            LDA I p ; JAF then ; LDA I q ; JAZ else      (DB2 635-640)
 *     IF a < b AND b < 9   ... SKP DA LST ST ; JMP else ; ... SKP DA LST ST ; JMP else
 *                                                                       (DB2 701-710)
 *     IF a > b OR b = 5    ... SKP DT GRE SA ; JMP then ; ... SKP DA EQL ST ; JMP else
 *                                                                       (DB2 732-741)
 *     IF p AND q OR r      LDA I p ; JAZ x ; LDA I q ; JAF then ; x: LDA I r ; JAZ else
 *                                                                       (DB3 773-1000)
 *     IF NOT p OR NOT q    LDA I p ; JAZ then ; LDA I q ; JAF else      (DB3 1022-1025)
 * Limit: the long form of the jump on a BOOLEAN (the target more than 127 words away)
 * is the skip "SKP DA UEQ" / "SKP DA EQL" with JMP I, as for an integer compared with 0
 * (emit100.c, cond_jump). For a BOOLEAN "SKP DA EQL ; JMP I" was measured (IF NOT p with
 * a long group, DB6 661-662); "SKP DA UEQ ; JMP I" was measured for an integer only
 * (PZ3) and is written for a BOOLEAN on that ground.
 */
/*
 * A label of this back end's own that every jump to stands IN FRONT OF: the label behind
 * the first half of an AND or OR in a condition. It is joined like the label of an IF
 * (regs_label): what A and X hold on every way to it is known behind it.
 * WHY: "IF st >< 0 AND (st < 11 OR st > 16) THEN showStatus('...', st)" behind a call
 * that copied WRITE parameters back is ... LDA ,B st ; STA I ; JAZ out ; SAT 1 ; SKP DA
 * GRE ST ; JMP then ; SAT 6 ; SKP DT LST SA ; JMP out ; then: SAA 6 ; SWAP CLD SA DD ; LDT
 * * ; STF ,X 6 with no LDX ,B -176: X still holds FREES behind the label "then" (the
 * chat source CHATMON, showAnswer; its real object at 3510-3513; tests/oracle100 RM2).
 * LIMIT: only for a label made here whose jumps all come from the code written between
 * its making and this call; pool_check refuses the unit if a later jump goes to it. A
 * label a loop jumps back to is put down with label().
 */
static void label_fwd(emitter *em, int l)
{
    em->fwd_label = l + 1;
    label(em, l);
    em->fwd_label = 0;
}

static void cond_bool(emitter *em, const ir_expr *e, int l, int when)
{
    int skip;

    if (em->why)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_BNOT:
        cond_jump(em, e->a, l, !when);
        return;
    case IRX_AND:
        if (!when)
        { /* not both: either one that fails goes to l */
            cond_jump(em, e->a, l, 0);
            cond_jump(em, e->b, l, 0);
        }
        else
        {
            skip = own_label(em);
            cond_jump(em, e->a, skip, 0);
            cond_jump(em, e->b, l, 1);
            label_fwd(em, skip);
        }
        return;
    case IRX_OR:
        if (when)
        {
            cond_jump(em, e->a, l, 1);
            cond_jump(em, e->b, l, 1);
        }
        else
        {
            skip = own_label(em);
            cond_jump(em, e->a, skip, 1);
            cond_jump(em, e->b, l, 0);
            label_fwd(em, skip);
        }
        return;
    case IRX_WIDEN:
        if (e->a && e->a->is_bool)
        {
            cond_bool(em, e->a, l, when);
            return;
        }
        break;
    case IRX_BIT:
        /* "IF member IN set": A is 1 or 0 behind set_in, the jump as below (SU03) */
        set_in(em, e);
        if (em->why)
        {
            return;
        }
        insn(em, "%s", when ? "skp da eql" : "skp da ueq");
        jump(em, l);
        set_last_jax(em, when ? "jaf" : "jaz");
        return;
    case IRX_VAR:
    case IRX_LOCAL:
    case IRX_CALL:
    case IRX_AT:
    case IRX_ELEM:
        /* a BOOLEAN component of a record is a place too: "IF r2.cc" is LDX * ; LDA ,X 2
         * ; JAZ (DR1 661-663; emit100_rec.inc) */
        /* and so is an element of a BOOLEAN ARRAY: "IF fa(j)" is LDX I j ; LDA ,X I ; JAZ
         * (DM1 1006-1010) */
        if (!e->is_bool || e->size != 2 ||
            (e->kind != IRX_CALL && e->kind != IRX_ELEM && !is_place(em, e) &&
             !rec_is_operand(em, e)))
        {
            break;
        }
        eval(em, e);
        /* the skip is taken when no jump is to be made: A is not 0 for "jump if FALSE",
         * A is 0 for "jump if TRUE" */
        insn(em, "%s", when ? "skp da eql" : "skp da ueq");
        jump(em, l);
        set_last_jax(em, when ? "jaf" : "jaz");
        return;
    default:
        break;
    }
    refuse(em, "this kind of condition (XOR, a store, a part of a data-element)");
}

/*
 * OUTPUT of a BOOLEAN (DP 1.8): the device and the format as for every OUTPUT
 * (output_head), the value as ONE word at X+12B, and the library routine 5UTBO.
 *     OUTPUT(1,'B5',p)     SAA 1 ; LDX ,B -176 ; STA ,X 6 ; SAA 1 ; SWAP CLD SA DD ;
 *                          LDT * ; STF ,X 7 ; LDA I p ; STA ,X 12 ; JPL I (5UTBO ;
 *                          JPL I (5ERET                                 (DB5 501-513)
 *     OUTPUT(1,'B5',TRUE)  ... SAA 1 ; STA ,X 12 ...                    (DB5 536-537)
 * Limit: measured for a data-element and a constant. A value with a call in it is
 * refused (for a number the call moves FREES, BE01 745-777; for a BOOLEAN that was not
 * measured).
 */
static void output_bool(emitter *em, const ir_stmt *s)
{
    const ir_expr *v = s->e2;

    while (v && v->kind == IRX_WIDEN && v->a && v->a->is_bool)
    {
        v = v->a;
    }
    if (v == NULL || !v->is_bool)
    {
        refuse(em, "OUTPUT of this kind of BOOLEAN");
        return;
    }
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    if (bool_has_effect(v))
    {
        /* RULE: a BOOLEAN with a call in it is worked out as the number of an OUTPUT is:
         * the call moves FREES past the four words already written (X+6 to X+11) and back,
         * then X is loaded with FREES again and the word goes to X+12B.
         * WHY: "OUTPUT(1,'L',even(10))" is ... STF ,X 7 ; COPY SX DA ; AAA 12 ; STA ,B -176
         * ; SAA 12 ; LDX ,B -176 ; STA ,X 6 ; JPL I (even ; JPL I ; STA ,B -172 ; LDA ,B
         * -176 ; AAA -12 ; STA ,B -176 ; LDA ,B -172 ; LDX ,B -176 ; STA ,X 12 ; JPL I
         * (5UTBO (PLANC-100 F, tutorial T1007, measured 2026-12-23); the number's rule is
         * statement_output_int (BE01 745-777).
         * LIMIT: the other values bool_has_effect names (a bit of a packed array, XOR, a
         * component) are worked out by eval as they are anywhere else. */
        em->block_at = X_PARAM + 4;
        eval(em, v);
        em->block_at = 0;
        need_x(em);
    }
    else if (v->kind == IRX_CONST)
    {
        insn(em, "saa %d", v->value != 0); /* the constant may say 4 bytes: one word */
    }
    else
    {
        eval(em, v);
    }
    insn(em, "sta ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5UTBO"));
    /* under a handler: JPL to it (tests/oracle100 HN7, listing 616-617; emit100_on.inc) */
    error_exit(em, s->handler);
}

/* ======================================================================================
 * ARRAYS AND BYTES (docs/be-nd100/data-patterns.md section 2, "DP 2.n")
 * ======================================================================================
 *
 * Read from the code the real PLANC-100 F wrote for tests/oracle100/DA1, DA2, DA3, DA7
 * and DA8.
 *
 * AN ELEMENT IS REACHED THROUGH X (DP 2.1). The index goes into the X register and the
 * instruction is "indexed and indirect" through a word that holds the address the array
 * would have for index 0:
 *     ia(3) =: x           SAX 3 ; LDA ,X I * (address of ia - 1) ; STA I x    (DA1 512-514)
 * so the lowest index costs nothing: it is in the address word. An array parameter is the
 * same through the first word of its descriptor in the stack element:
 *     v(k) RETURN          LDX ,B -167 ; LDA ,X I ,B -172                      (DA3 512-513)
 * A BYTES ELEMENT (DP 2.2) is read with LBYT and written with SBYT: X the index, T the
 * word address for index 0, the byte in A (two bytes to a word, the first in the high
 * byte). LBYT gives a word from 0 to 255.
 *     s(3) =: ch           SAX 3 ; LDT * (address of s) ; LBYT ; STA I ch      (DA2 507-512)
 *     #A =: s(1)           SAA 101 ; SAX 1 ; LDT * ; SBYT                      (DA2 600-603)
 *     b(k) RETURN          LDX ,B -167 ; LDT ,B -172 ; LBYT                    (DA3 533-535)
 * NO BOUNDS ARE CHECKED (DP 2.5): "6 =: i ; 7 =: ia(i)" with ia(1:5) writes the word
 * behind the array (probe DA4 prints 7 for the data-element declared after it).
 *
 * NOT COVERED, each refused with its own message: an array declared inside a routine
 * (PLANC-100 keeps it behind a word of the stack element: DP 2.6, BUGS.md nd100 D13);
 * arrays of records and of 32-bit elements (BUGS.md nd100 D15); BYTES whose lowest index
 * is negative and odd (DP 2.7, D13; an odd one above 0 is built: bytes_index0); the shapes
 * of a store that were not in a probe (elem_store).
 * Arrays of the other one-word elements and two dimensions are done since
 * emit100_rec.inc (docs/be-nd100/record-patterns.md 2).
 *
 * THE REGISTER MEMORY: every line here goes through insn() and ref(). X is loaded with
 * the index by instructions the memory does not know (SAX, LDX I, AAX, COPY SA DX), so
 * it forgets that X held FREES. What the real compiler remembers about X holding an
 * INDEX from the statement before (DA9 525-527: no second LDX I i) is not built: BUGS.md
 * nd100 D14.
 */

/* What an IRX_ELEM stands for on the ND-100. */
typedef struct
{
    int through_frame;  /* 1: the address word is word `d` of the stack element
                                       (an array parameter); 0: a word of a list */
    int d;              /* the B displacement of that word */
    const ir_var *ptr;  /* not NULL: an element through this array pointer of the module (IND(ap)(i)):
                           the first word of its descriptor is the address for index 0, read
                           with LDX I / LDT I (ptr_elem_x, bytes_base; tests/oracle100 SW03) */
    int word;           /* the content index of the address word */
    int bytes;          /* 1: a BYTES element (LBYT / SBYT); 0: a word */
    const ir_expr *idx; /* the index as a 16-bit value */
    int rec;            /* 1: an array that is a component of a record of the module (E2): `word`
                           is the address of the RECORD and `rk` the words from it to where
                           index 0 of the array would lie */
    int rk;
    int rsrc;            /* rec: where the address of the RECORD comes from (RS_*) */
    const ir_var *rvar;  /* RS_GPTR: the pointer of the module */
    int rd;              /* RS_FPTR: the B displacement of the pointer or record parameter word;
                           RS_LOCAL: the B displacement of the start of the record */
    const ir_expr *ridx; /* RS_VELEM: the index of the record in the array, 16 bits */
    int rrs;             /* RS_VELEM: the words of one record */
    int rvar_idx;        /* RS_VELEM: the index inside the record is a data-element of the
                            module (DRQ1 1424-1452), not a constant */
    int rframe;          /* RS_RELEM, RS_VELEM: the array of records is declared in a routine:
                            its address for index 0 is the frame word rdesc, not `word` */
    int rdesc;
} elem;

/* Where the address of the record of an array inside a record comes from (elem.rsrc): the
 * set-up differs only in how X (or T) first gets that address (tests/oracle100 DRD3). */
enum
{
    RS_MODULE, /* a record of the module: LDX * word          */
    RS_GPTR,   /* behind a pointer of the module: LDX I ptr   */
    RS_FPTR,   /* behind a pointer or a record parameter in the stack element: LDX ,B d */
    RS_LOCAL,  /* a record that is a local: COPY SB DX ; AAX d */
    RS_RELEM,  /* an element of an array of records of the module, constant index: LDX * word ;
                  AAX rd (words from the address for index 0), each AAX left out when 0 */
    RS_VELEM   /* the same with an index that is worked out (ridx, rrs words to a record):
                  reca_velem_x */
};
/* emit100_rec.inc: for the address of an element of an array of records of the module (E1):
 * 0 if it is not one, 1 with a constant index (*words from the address for index 0), 2 with
 * an index that is worked out (*idx as a 16-bit value, *rs the words of one record); and its
 * array and the bytes from its start to the address for index 0 */
static int reca_relem(const ir_expr *addr, const ir_var **var, int64_t *off, int *words,
                      const ir_expr **idx, int *rs);
/* 1 if the IRX_ELEM `e` lies in an element of an array of records whose index is worked out */
static int reca_is_velem(const ir_expr *e);
static int rec_ptr(const emitter *em, const ir_expr *e, const ir_var **gv, int *d);

/* emit100_rec.inc, included further down: an array or BYTES that is a component of a
 * record of the module (E2) */
static int reca_is_word_elem(const ir_expr *e);
static int reca_is_bytes_elem(const ir_expr *e);
static int reca_operand(const emitter *em, const ir_expr *e);
static void reca_load(emitter *em, const elem *el);
static void reca_op(emitter *em, const char *op, const elem *el);
static void reca_store(emitter *em, const ir_expr *value, const elem *el);

/*
 * The index of an element as a 16-bit value. The front end hands every index over as a
 * 4-byte value (the index register of the ND-500 is 32 bits): a constant, or a 16-bit
 * value widened. X on the ND-100 is 16 bits and the address is worked out in 16 bits, so
 * the widening is taken off again; whether it was by sign or with zeros makes no
 * difference to the low 16 bits.
 * Limit: an index that was worked out in 32 bits (two dimensions: first * length +
 * second; two constants, BUGS.md A16) is not a 16-bit value and is refused.
 */
static const ir_expr *index_16(const ir_expr *idx)
{
    if (idx == NULL)
    {
        return NULL;
    }
    if (idx->kind == IRX_CONST || idx->size == 2)
    {
        return idx;
    }
    if (idx->kind == IRX_WIDEN && idx->a && idx->a->size == 2)
    {
        return idx->a;
    }
    return NULL;
}

/* A BYTES element under the widening the front end puts on every read of one (lower.c,
 * N_INDEX): the element, or NULL. */
static const ir_expr *byte_elem(const ir_expr *e)
{
    if (e->kind == IRX_WIDEN && e->size == 2 && e->a && e->a->kind == IRX_ELEM && e->a->size == 1)
    {
        return e->a;
    }
    return NULL;
}

/* The word that holds the address index 0 of a module array would have: `off` bytes
 * from the start of the data-element, an even number. `equiv`: the name it is used
 * through (ir.h, ir_expr.equiv) - an equivalence has a word of its own, as PLANC-100 F
 * does it (content_of_name; tests/oracle100 DA3D "flat = cube"). */
static int base_word(emitter *em, const ir_var *var, int64_t off)
{
    return base_word_eq(em, var, off, 0);
}

static int base_word_eq(emitter *em, const ir_var *var, int64_t off, int equiv)
{
    char w[28];
    /* RULE: the address for index 0 of an IMPORTED array is its name, with nothing
     * added.
     * WHY: the module that exports the array puts the entry where index 0 would lie
     * (emit100_mod.inc, mod_entry_shift), and a REF group cannot carry a number:
     * "hi10(11)" with hi10(10:12) imported is SAX 13 ; LDA ,X I * with REF HI10 at the
     * word (tests/oracle100 MD1, listing 545-546, 701).
     * LIMIT: every caller hands over the bytes to index 0 for an array and 0 for a
     * whole record; anything else has no address word here and is refused. */
    if (var->external)
    {
        if (!var->is_array && off != 0)
        {
            refuse(em, "a part of an imported data-element that is no array");
            return content_of(em, "0", NULL);
        }
        return mod_address_of(em, var);
    }
    if (off == 0)
    {
        check_fit(em, snprintf(w, sizeof w, "Lv%d", (int)(var - em->unit->vars)), sizeof w);
    }
    else
    {
        check_fit(em, snprintf(w, sizeof w, "Lv%d%+" PRId64, (int)(var - em->unit->vars), off / 2),
                  sizeof w);
    }
    if (equiv != 0)
    {
        return content_of_name(em, w, equiv);
    }
    return content_of(em, w, NULL);
}

/*
 * RULE: the word address for index 0 of a BYTES data-element whose index 0 lies an ODD
 * number of bytes in front of its first element is the word that byte lies in, counted
 * with the one unused byte the data-element has in front: half of (the distance + 1).
 * Returns the distance to use, an even number of bytes; `off` is what the front end
 * hands over (0 or less).
 * WHY: the byte of index k is byte k counted from that word (LBYT / SBYT), so BYTES with
 * an odd lowest index starts with an unused byte - "b1(1:4)" is three words and its
 * address word is LR 457, the first of them; "b3(3:3)" is the word 466 reached through
 * LR 465 (tests/oracle100 DA6, listing 457-466; DA10 has the same with two dimensions).
 * The front end gives such a data-element the extra byte (fe_bytes_pad in
 * src/planc/fe/layout.inc).
 * LIMIT: BYTES of the module with a lowest index above 0; the callers refuse a positive
 * odd distance (a negative odd lowest index, which is a warning of PLANC-100 F).
 */
static int64_t bytes_index0(int64_t off)
{
    return off % 2 != 0 ? off + 1 : off;
}

/* Fills `el` for an element of an array or BYTES inside a record that is behind a pointer, a
 * record parameter, an element of an array of records or in the frame (E2b, E7). Returns 0
 * and refuses for what is not built. */
static int elem_of_in_record(emitter *em, const ir_expr *base, elem *el)
{
    /* an array or BYTES inside a record that is behind a pointer, a record parameter
         * or in the frame (E2b, probe DRD3): the same set-up as for a record of the module,
         * the address of the record coming from the pointer, the parameter word or B.
         * `rel`: bytes from the start of the record to where index 0 would lie. */
    int64_t rel = base->kind == IRX_LOCAL ? (int64_t)base->value - base->lo : base->value;
    int64_t at = el->bytes ? bytes_index0(rel) : rel;
    const ir_var *gv = NULL;
    int d = 0;
    if (at % 2 != 0 || at / 2 < -128 || at / 2 > 127)
    {
        refuse(em, "an array inside a record whose address for index 0 is not a whole "
                   "word, or is more than 127 words from the record (not measured)");
        return 0;
    }
    el->rec = 1;
    el->rk = (int)(at / 2);
    if (base->kind == IRX_LOCAL)
    {
        el->rsrc = RS_LOCAL;
        el->rd = frame_at(em, base->lo);
        return em->why == NULL;
    }
    switch (rec_ptr(em, base->a, &gv, &d))
    {
    case 1:
        el->rsrc = RS_GPTR;
        el->rvar = gv;
        break;
    case 2:
        el->rsrc = RS_FPTR;
        el->rd = d;
        break;
    default:
    {
        const ir_var *av = NULL;
        int64_t aoff = 0;
        int words = 0;
        int32_t icv = 0;
        int rs = 0;
        const ir_expr *ridx = NULL;
        int how = reca_relem(base->a, &av, &aoff, &words, &ridx, &rs);
        if (how == 0)
        {
            refuse(em, "an array inside a record behind an address that is worked out "
                       "(a call): not built (BUGS.md nd100 D15)");
            return 0;
        }
        if (av == NULL)
        {
            el->rframe = 1; /* declared in a routine (E7) */
            el->rdesc = frame_at(em, aoff);
        }
        else
        {
            el->word = base_word(em, av, aoff);
        }
        if (how == 1)
        {
            /* DRD4 and DRQ2: LDX * (the array) ; AAX words of the element ; AAX the
                 * words to the inner array ; AAX the inner index */
            el->rsrc = RS_RELEM;
            el->rd = words;
            break;
        }
        /* an index that is worked out: DRD4, DRQ1, words with a constant inner index
             * only; BYTES, a variable inner index and the operand forms were measured
             * (DRQ1) and are not built */
        if (rs >= 2 && !is_const(el->idx, &icv) && is_global(em, el->idx))
        {
            /* a data-element of the module as the index inside the record: measured for a
             * word load and a BYTES store (DRQ1 1424-1452); reca_velem_load and
             * reca_velem_store refuse the other two */
            el->rsrc = RS_VELEM;
            el->rrs = rs;
            el->ridx = ridx;
            el->rvar_idx = 1;
            break;
        }
        if (!is_const(el->idx, &icv) || (int16_t)icv < -128 || (int16_t)icv > 127 ||
            (el->bytes && (int16_t)icv == 0 && !em->text_whole) || rs < 1 ||
            (rs == 1 && el->bytes))
        {
            refuse(em, "an index inside the record that is neither a constant (not 0 for BYTES) "
                       "nor a data-element of the module, of an array inside an element of an "
                       "array of records whose index is worked out (not measured; BUGS.md "
                       "nd100 D15)");
            return 0;
        }
        el->rsrc = RS_VELEM;
        el->rrs = rs;
        el->ridx = ridx;
        break;
    }
    }
    return em->why == NULL;
}

/* Fills `el` for the element e (IRX_ELEM). Returns 0 and refuses for what is not built. */
static int elem_of(emitter *em, const ir_expr *e, elem *el)
{
    const ir_expr *base = e->a;

    memset(el, 0, sizeof *el);
    if (e->size != 1 && e->size != 2)
    {
        refuse(em, "an array whose elements are not INTEGER or BYTE");
        return 0;
    }
    el->bytes = e->size == 1;
    el->idx = index_16(e->b);
    /* two dimensions: the index is "first * length + second" in four bytes; as a 16-bit
     * value it is what PLANC-100 works out (emit100_rec.inc, rec_16; DM1 604-610) */
    if (el->idx == NULL)
    {
        el->idx = rec_16(em, e->b);
    }
    if (el->idx == NULL || base == NULL)
    {
        refuse(em, "an index that is not a 16-bit value (an array with two dimensions, or "
                   "an index of two constants)");
        return 0;
    }
    if (base->kind == IRX_DESC && base->var == NULL)
    {
        el->through_frame = 1;
        el->d = frame_at(em, base->value);
        return em->why == NULL;
    }
    if (base->kind == IRX_DESC)
    {
        /* through an array pointer of the module (IND(ap)(i)): the measured index forms
         * only - a constant from -128 to 127, and for a word element also a one-word
         * data-element of the module (tests/oracle100 SW03; ptr_elem_x) */
        int32_t c;
        int ok = is_const(el->idx, &c) && (int16_t)c >= -128 && (int16_t)c <= 127;
        if (!el->bytes && !ok)
        {
            ok = is_global(em, el->idx) && !el->idx->var->external;
        }
        if (base->var->external || base->value != 0 || !ok)
        {
            refuse(em, "an element through an array pointer with this index or this pointer "
                       "(not measured: an imported pointer, one inside a record, an index "
                       "that is worked out, BUGS.md nd100 D55)");
            return 0;
        }
        el->ptr = base->var;
        return em->why == NULL;
    }
    if ((base->kind == IRX_AT || base->kind == IRX_LOCAL) && base->shape == 1 &&
        (base->kind == IRX_AT || base->in_record))
    {
        return elem_of_in_record(em, base, el);
    }
    if (base->kind == IRX_LOCAL)
    {
        /* DP 2.6: a word of the stack element holds its address, the elements lie behind
         * the words for waiting values - measured (DA5), not built */
        refuse(em, "an array declared inside a routine (BUGS.md nd100 D13)");
        return 0;
    }
    if (base->kind == IRX_VAR && base->var != NULL && base->var->is_record &&
        !base->var->is_array && !base->var->external)
    {
        /* an array or BYTES inside a record of the module (E2, probes DR4, DRD1, DRD2,
         * DRD6, DRD7): the address word is the record's, the array lies `rk` words on */
        /* BYTES with an odd lowest index have the one unused byte in front, as a data-
         * element of the module has (bytes_index0; DRD10: ob(1:4) after one word is AAT 1) */
        int64_t at = el->bytes ? bytes_index0(base->value) : base->value;
        if (at % 2 != 0 || at / 2 < -128 || at / 2 > 127)
        {
            refuse(em, "an array inside a record whose address for index 0 is not a whole "
                       "word, or is more than 127 words from the record (not measured)");
            return 0;
        }
        el->rec = 1;
        el->rk = (int)(at / 2);
        el->word = base_word_eq(em, base->var, 0, base->equiv);
        return em->why == NULL;
    }
    if (base->kind != IRX_VAR || base->var == NULL || !base->var->is_array)
    {
        refuse(em, "an element of this kind of array (inside a record that is not a record "
                   "of the module)");
        return 0;
    }
    /* base->value: bytes from the start of the array to where index 0 would lie. The
     * address word holds a WORD address: for a word array that is value / 2; for BYTES
     * the byte of index k is byte k of the area that starts at that word, so the value
     * must be even (DP 2.7: an odd lowest index puts an unused byte in front). */
    if (base->value % 2 != 0 && !el->bytes)
    {
        refuse(em, "an element of an array of words whose address for index 0 is not a whole word");
        return 0;
    }
    el->word = base_word_eq(em, base->var, bytes_index0(base->value), base->equiv);
    return 1;
}

/* 1 if the index can be put into X without the A register (index_to_x). */
/* 1 if idx is "++ i" or "-- i" of a one-word data-element of the module (index_to_x). */
static int index_incr(const emitter *em, const ir_expr *idx)
{
    return idx != NULL && (idx->kind == IRX_INCR || idx->kind == IRX_DECR) && idx->size == 2 &&
           idx->b != NULL && idx->b->size == 2 && is_global(em, idx->b);
}

static int index_keeps_a(const emitter *em, const ir_expr *idx)
{
    int32_t v;
    if (is_const(idx, &v) || is_place(em, idx) || index_incr(em, idx))
    {
        return 1;
    }
    if ((idx->kind == IRX_ADD || idx->kind == IRX_SUB) && is_const(idx->b, &v) &&
        (is_place(em, idx->a) || (idx->a->kind == IRX_ELEM && index_keeps_a(em, idx->a))))
    {
        v = idx->kind == IRX_ADD ? (int16_t)v : -(int16_t)v;
        return v >= -128 && v <= 127;
    }
    if (idx->kind == IRX_ELEM && idx->size == 2 && index_16(idx->b) && idx->a &&
        (idx->a->kind == IRX_VAR || idx->a->kind == IRX_DESC))
    {
        return index_keeps_a(em, index_16(idx->b));
    }
    return 0;
}

static void elem_op(emitter *em, const char *op, const elem *el);

/*
 * The index into X (DP 2.3). The forms, each measured:
 *     a constant from -128 to 127      SAX c                                (DA1 512)
 *     another constant                 LDX * (a word with the constant)     (DA7 1313)
 *     a data-element or parameter      LDX I i / LDX ,B d                   (DA1 553)
 *        ... that A is known to hold   COPY SA DX                           (DA1 531-533)
 *     data-element + or - a constant   LDX I i ; AAX c                      (DA1 563-564)
 *     an element of a word array       its own index into X ; LDX ,X I *    (DA1 741-744)
 *        (+ or - a constant behind it: AAX c, DA1 743)
 *     anything else                    the value into A ; COPY SA DX        (DA7 1172-1174)
 * The first six leave A as it is; the last one needs A, and the callers see to what
 * waits there (index_keeps_a).
 * Limit: "data-element + data-element" goes by the last form, as measured (DA7
 * 1213-1215: LDA I i ; ADD I j ; COPY SA DX).
 */
static void pair_hook(emitter *em, const char *op); /* emit100_pair.inc */

static void index_to_x(emitter *em, const ir_expr *idx)
{
    int32_t v = 0;
    elem inner;

    if (em->why)
    {
        return;
    }
    if (is_const(idx, &v))
    {
        if ((int16_t)v >= -128 && (int16_t)v <= 127)
        {
            insn(em, "sax %d", (int16_t)v);
        }
        else
        {
            ref(em, "ldx", constant_word(em, v));
        }
        return;
    }
    if (is_global(em, idx))
    {
        /* nothing when X is known to hold the data-element: emit100_idx.inc (DA9
         * 525-531: one LDX I i for three uses) */
        if (idx_x_holds(em, idx->var))
        {
            return;
        }
        /* RULE: the index of an element that waits in X is saved (STX ,B t) BEFORE the
         * way into X of this index is chosen; the store forgets A, so A is no longer
         * "the data-element" and the load is LDX, not COPY SA DX (below, and for a word
         * of the frame). WHY: "IF a(i - 1) >< b(i - 1)" with a BYTES pair is COPY SA DX ;
         * AAX -1 ; STX ,B t ; LDX ,B i ; AAX -1 ; STX ,B u (the chat client CHAT, real
         * object at 44237-44244; BUGS.md nd100 D42 place 4). LIMIT: the pair of
         * emit100_pair.inc is the one that leaves an index waiting in X. */
        pair_hook(em, "ldx i");
        if (em->a_var == idx->var)
        {
            insn(em, "copy sa dx");
        }
        else
        {
            ref(em, "ldx i", address_of_x(em, idx));
        }
        idx_x_is(em, idx->var);
        return;
    }
    if (is_local(em, idx))
    {
        int d = frame_at(em, idx->value);
        const ir_var *fv = idx->in_record ? NULL : frame_var(em, d);
        if (fv != NULL && idx_x_holds(em, fv)) /* emit100_idx.inc */
        {
            return;
        }
        pair_hook(em, "ldx ,b"); /* the save comes first, see above */
        if (em->a_var != NULL && em->a_var == frame_var(em, d))
        {
            insn(em, "copy sa dx"); /* DA8 1366-1367: b(@) */
        }
        else
        {
            insn(em, "ldx ,b %d", d);
        }
        if (fv != NULL)
        {
            idx_x_is(em, fv);
        }
        return;
    }
    if ((idx->kind == IRX_ADD || idx->kind == IRX_SUB) && index_keeps_a(em, idx))
    {
        (void)is_const(idx->b, &v);
        index_to_x(em, idx->a);
        insn(em, "aax %d", idx->kind == IRX_ADD ? (int16_t)v : -(int16_t)v);
        return;
    }
    if (idx->kind == IRX_ELEM && index_keeps_a(em, idx))
    {
        if (!elem_of(em, idx, &inner))
        {
            return;
        }
        index_to_x(em, inner.idx);
        elem_op(em, "ldx", &inner);
        return;
    }
    /* RULE: "++ i" or "-- i" of a one-word data-element of the module as the index of an
     * element of a word array is worked out in X: LDX I i ; AAX 1 (or AAX -1) ; STX I i,
     * and A is left as it is.
     * WHY: PLANC-100 F, measured 2026-12-23 (tests/oracle100, real objects): `ia(++ i) =:
     * k` is LDX I i ; AAX 1 ; STX I i ; LDA ,X I ia ; STA I k (XI10, XP05); `ia(-- i) =: k`
     * the same with AAX -1 (XP01); `ia(++ i) + 5 =: k` ... LDA ,X I ia ; AAA 5 (XP02);
     * `99 =: ia(++ i)` LDX I i ; AAX 1 ; STX I i ; SAA 143 ; STA ,X I ia (XP04).
     * LIMIT: one such index in the statement (incr_site); two of them (XP06) and the index
     * of a 32-bit array (XP03, the ++ in A, then SHA 1) go other ways and are refused. */
    if (index_incr(em, idx))
    {
        ref(em, "ldx i", address_of_x(em, idx->b));
        insn(em, "aax %d", idx->kind == IRX_INCR ? 1 : -1);
        ref(em, "stx i", address_of_x(em, idx->b));
        return;
    }
    eval(em, idx);
    insn(em, "copy sa dx");
}

/* "op" on the word element `el` with the index already in X: "LDA ,X I * n" through a
 * word of a list, "LDA ,X I ,B d" through the descriptor of an array parameter. */
static void elem_op(emitter *em, const char *op, const elem *el)
{
    char opi[36];
    if (el->rec)
    {
        /* a word of an array inside a record is reached through reca_x, never as an
         * element of a list: whoever gets here (an index that is such an element, the
         * 32-bit paths) was not measured */
        refuse(em, "a word of an array inside a record here (not measured)");
        return;
    }
    if (el->ptr != NULL)
    {
        /* a word through an array pointer is reached by ptr_elem_x, never with the index
         * alone in X: the other users of elements were not measured with it */
        refuse(em, "a word element through an array pointer here (not measured, BUGS.md "
                   "nd100 D55)");
        return;
    }
    if (el->through_frame)
    {
        insn(em, "%s ,x i ,b %d", op, el->d);
    }
    else
    {
        check_fit(em, snprintf(opi, sizeof opi, "%s ,x i", op), sizeof opi);
        ref(em, opi, el->word);
    }
}

/*
 * "ia(++ i) + ia(++ j)", "ia(++ i) - ia(-- j)": both operands of + or - a word element of an
 * array of the module whose index is "++ x" or "-- x" of a one-word data-element of the
 * module. Returns 0 (nothing written) for any other form.
 * RULE: each index in turn into X (LDX I x ; AAX +-1 ; STX I x) and saved in its own word of
 * the stack element, the left one first; then the left one into X, LDA the element, the
 * right one into X, ADD or SUB the element:
 *     LDX I i ; AAX 1 ; STX I i ; STX ,B t1 ; LDX I j ; AAX 1 ; STX I j ; STX ,B t2 ;
 *     LDX ,B t1 ; LDA ,X I ia ; LDX ,B t2 ; ADD ,X I ia
 * WHY: PLANC-100 F, measured 2026-12-24 (tests/oracle100, real objects): XP06 (`ia(++ i) +
 * ia(++ j)`), XP15 (`ia(++ j) + ia(++ i)`, the order of the source), XP10 (`ia(++ i) - ia(--
 * j)`: AAX -1, SUB), t1 = -172 and t2 = -171.
 * LIMIT: + and - only, both operands of this form; one such element beside another operand
 * was not measured and stays refused (binary_early).
 */
static int incr_index_pair(emitter *em, const ir_expr *e)
{
    elem ea;
    elem eb;
    int ta;
    int tb;
    if (e->size != 2 || (e->kind != IRX_ADD && e->kind != IRX_SUB) || e->a == NULL ||
        e->b == NULL || e->a->kind != IRX_ELEM || e->b->kind != IRX_ELEM || e->a->size != 2 ||
        e->b->size != 2 || !index_incr(em, index_16(e->a->b)) ||
        !index_incr(em, index_16(e->b->b)))
    {
        return 0;
    }
    if (!elem_of(em, e->a, &ea) || !elem_of(em, e->b, &eb))
    {
        return 1; /* refused there */
    }
    if (ea.bytes || eb.bytes || ea.rec || eb.rec || ea.ptr != NULL || eb.ptr != NULL ||
        ea.through_frame || eb.through_frame)
    {
        refuse(em, "two elements with ++ or -- as the index, not both word elements of arrays "
                   "of the module (not measured)");
        return 1;
    }
    ta = temp_get(em);
    index_to_x(em, ea.idx);
    insn(em, "stx ,b %d", ta);
    tb = temp_get(em);
    index_to_x(em, eb.idx);
    insn(em, "stx ,b %d", tb);
    insn(em, "ldx ,b %d", ta);
    elem_op(em, "lda", &ea);
    insn(em, "ldx ,b %d", tb);
    elem_op(em, e->kind == IRX_ADD ? "add" : "sub", &eb);
    temp_put(em);
    temp_put(em);
    return 1;
}

/* X (T) := the address for index 0 of the array of records an element lies in: a word of a
 * list, or the word of the frame of an array declared in a routine (E7, LX3) */
static void reca_arr_x(emitter *em, const elem *el)
{
    if (el->rframe)
    {
        insn(em, "ldx ,b %d", el->rdesc);
        return;
    }
    ref(em, "ldx", el->word);
}

static void reca_arr_t(emitter *em, const elem *el)
{
    if (el->rframe)
    {
        insn(em, "ldt ,b %d", el->rdesc);
        return;
    }
    ref(em, "ldt", el->word);
}

/* X := the address of the RECORD an array inside a record lies in (el->rec). A record of the
 * module: a word of a list with its address; behind a pointer: the pointer; a record
 * parameter: its word of the frame; a record that is a local: B plus its place. All
 * measured in tests/oracle100 DRD3 (the AAX of the place in the frame stands before the
 * AAX of the words to the array, each left out when 0 - the place never is). */
static void reca_start_x(emitter *em, const elem *el)
{
    switch (el->rsrc)
    {
    case RS_GPTR:
        ref(em, "ldx i", address_of(em, el->rvar));
        break;
    case RS_FPTR:
        insn(em, "ldx ,b %d", el->rd);
        break;
    case RS_LOCAL:
        insn(em, "copy sb dx");
        insn(em, "aax %d", el->rd);
        break;
    case RS_RELEM:
        reca_arr_x(em, el);
        if (el->rd != 0)
        {
            insn(em, "aax %d", el->rd);
        }
        break;
    default:
        ref(em, "ldx", el->word);
        break;
    }
}

/* T := the same (BYTES inside a record, and the indexes that wait in T) */
static void reca_start_t(emitter *em, const elem *el)
{
    switch (el->rsrc)
    {
    case RS_GPTR:
        ref(em, "ldt i", address_of(em, el->rvar));
        break;
    case RS_FPTR:
        insn(em, "ldt ,b %d", el->rd);
        break;
    case RS_LOCAL:
        insn(em, "copy sb dt");
        insn(em, "aat %d", el->rd);
        break;
    case RS_RELEM:
        reca_arr_t(em, el);
        if (el->rd != 0)
        {
            insn(em, "aat %d", el->rd);
        }
        break;
    default:
        ref(em, "ldt", el->word);
        break;
    }
}

/* T := the word address for index 0 of the BYTES `el`: "LDT * n" through a word of a
 * list (DA2 510), "LDT ,B d" for a BYTES parameter (DA3 534). */
static void bytes_base(emitter *em, const elem *el)
{
    if (el->rec)
    {
        /* BYTES inside a record: T := the address of the record, AAT the words to the
         * BYTES; no AAT for 0 (DR4 703-704, DRD2 511-513, DRD7 520-521) */
        reca_start_t(em, el);
        if (el->rk != 0)
        {
            insn(em, "aat %d", el->rk);
        }
        return;
    }
    if (el->ptr != NULL)
    {
        /* through a BYTES POINTER of the module: its first word, "SAX 1 ; LDT I bq ; LBYT"
         * (tests/oracle100 SW03) */
        ref(em, "ldt i", address_of(em, el->ptr));
        return;
    }
    if (el->through_frame)
    {
        insn(em, "ldt ,b %d", el->d);
    }
    else
    {
        ref(em, "ldt", el->word);
    }
}

/*
 * RULE: a word element through an array pointer of the module, IND(ap)(i): X := the first
 * word of the pointer's descriptor (the address for index 0) and the index added to it; the
 * element is then ",X 0". A constant index is AAX (none for 0), a data-element that A holds
 * RADD SA DX, any other data-element is loaded into T first and RADD ST DX.
 * WHY: PLANC-100 F, tests/oracle100 SW03 (real object in tests/nd100-golden):
 *     IND(ap)(2)              LDX I ap ; AAX 2 ; LDA ,X 0
 *     IND(ap)(0)              LDX I ap ; LDA ,X 0
 *     3 =: i ; IND(ap)(i)     SAA 3 ; STA I i ; LDX I ap ; RADD SA DX ; LDA ,X 0
 *     IND(ap)(i) =: x         LDT I i ; LDX I ap ; RADD ST DX ; LDA ,X 0 ; STA I x
 *     7 =: IND(ap)(i)         SAA 7 ; LDT I i ; LDX I ap ; RADD ST DX ; STA ,X 0
 *     x =: IND(ap)(1)         LDA I x ; LDX I ap ; AAX 1 ; STA ,X 0
 * LIMIT: the index forms of elem_of; A is not changed here.
 */
static void ptr_elem_x(emitter *em, const elem *el)
{
    int32_t c;
    if (is_const(el->idx, &c))
    {
        ref(em, "ldx i", address_of(em, el->ptr));
        if ((int16_t)c != 0)
        {
            insn(em, "aax %d", (int16_t)c);
        }
        return;
    }
    if (em->a_var == el->idx->var)
    {
        ref(em, "ldx i", address_of(em, el->ptr));
        insn(em, "radd sa dx");
        return;
    }
    ref(em, "ldt i", address_of_x(em, el->idx));
    ref(em, "ldx i", address_of(em, el->ptr));
    insn(em, "radd st dx");
}

/* T := the address of the BYTES `arr` (the array of an IRX_ADDR_ARR) when they lie inside a
 * record behind a pointer, a record parameter, in a local record or in an element of an array
 * of records (E2b; DRT1): the address of the record, then AAT the words to the BYTES. The
 * same as bytes_base for an element, found by asking elem_of for the element with index 0.
 * Returns 0 after a refusal. */
static int reca_text_t(emitter *em, const ir_expr *arr)
{
    ir_expr zero;
    ir_expr fake;
    elem el;

    memset(&zero, 0, sizeof zero);
    memset(&fake, 0, sizeof fake);
    zero.kind = IRX_CONST;
    zero.size = 2;
    fake.kind = IRX_ELEM;
    fake.size = 1;
    fake.a = (ir_expr *)arr;
    fake.b = &zero;
    em->text_whole = 1;
    if (!elem_of(em, &fake, &el))
    {
        em->text_whole = 0;
        return 0;
    }
    em->text_whole = 0;
    if (el.rsrc == RS_VELEM)
    {
        /* in an element of an array of records whose index is worked out, the product is in
         * the word em->text_t (velem_text_prep): LDT * (the array) ; LDX ,B t ; RADD SX DT ;
         * AAT words to the BYTES (tests/oracle100 DRT2, real code 537-542 and 564-567) */
        if (em->text_t == 0)
        {
            refuse(em, "whole BYTES inside an element of an array of records whose index is "
                       "worked out, the product not worked out first (an internal error)");
            return 0;
        }
        reca_arr_t(em, &el);
        insn(em, "ldx ,b %d", em->text_t);
        insn(em, "radd sx dt");
        if (el.rk != 0)
        {
            insn(em, "aat %d", el.rk);
        }
        return em->why == NULL;
    }
    bytes_base(em, &el);
    return em->why == NULL;
}

static void rec_scale(emitter *em, int rs); /* emit100_rec.inc */

/* 1 when e (an IRX_ADDR_ARR) is the whole BYTES inside an element of an array of records whose
 * index is worked out; *ridx and *rs are then the index of the record and the words of one. */
static int velem_text(const ir_expr *e, const ir_expr **ridx, int *rs)
{
    const ir_var *av = NULL;
    int64_t aoff = 0;
    int words = 0;
    return e != NULL && e->kind == IRX_ADDR_ARR && e->a && e->a->kind == IRX_AT &&
           e->a->shape == 1 && e->lo == 0 &&
           reca_relem(e->a->a, &av, &aoff, &words, ridx, rs) == 2;
}

/* The product of the index of the record and its words into a new word of the stack element,
 * for the whole BYTES e of velem_text: "LDA I i ; MPY * ; STA ,B t" (DRT2 557-561; with A known
 * to hold i the LDA is left out, 526-527). Returns the word, or 0 when e is not such BYTES or
 * after a refusal; the caller gives the word back with temp_put. */
static int velem_text_prep(emitter *em, const ir_expr *e)
{
    const ir_expr *ridx = NULL;
    int rs = 0;
    int t;
    if (!velem_text(e, &ridx, &rs))
    {
        return 0;
    }
    eval(em, ridx);
    rec_scale(em, rs);
    if (em->why)
    {
        return 0;
    }
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    return t;
}

/*
 * The value of an element into A (DP 2.1, 2.2): the index into X, then "LDA ,X I" for a
 * word, "LDT base ; LBYT" for a byte.
 * e is IRX_ELEM: of 2 bytes, or of 1 byte (a BYTES element, which the front end widens
 * to a word wherever it is read: eval() comes here for the element under the widening).
 */
static int index_form(const emitter *em, const ir_expr *idx);

static void elem_load(emitter *em, const ir_expr *e)
{
    elem el;
    if (!elem_of(em, e, &el))
    {
        return;
    }
    if (el.rec && (!el.bytes || el.rsrc == RS_VELEM))
    {
        /* a word of an array inside a record: emit100_rec.inc, reca_load */
        reca_load(em, &el);
        return;
    }
    if (el.ptr != NULL && em->pend_a != NULL)
    {
        refuse(em, "an element through an array pointer while another operand waits in A "
                   "(not measured, BUGS.md nd100 D55)");
        return;
    }
    if (el.ptr != NULL && !el.bytes)
    {
        ptr_elem_x(em, &el); /* SW03 */
        insn(em, "lda ,x 0");
        return;
    }
    if (em->pend_a != NULL)
    {
        /* RULE: when an operand of an operator outside this element waits in A (its
         * index or its value: emit100_pair.inc), it goes into its word BEFORE the element
         * is loaded - behind the index when that is described into X ("data-element +
         * or - a constant"), in front of it otherwise - and not only in front of the LBYT.
         * WHY: "sb(i + j) + sa(k + 1) * 2" is LDA I i ; ADD I j ; LDX I k ; AAX 1 ; STA ,B
         * t ; LDT * ; LBYT ; SHA 1 ; LDX ,B t ... (tests/oracle100 EL9, listing 1124-1132: the
         * STA stands in front of the LDT), and "sb(i) < sa(k * 2)" LDA I k ; SHA 1 ; STA
         * ,B t ; LDX I i ; LDT * ; LBYT (EL5 731-736).
         * LIMIT: only while something waits (pend_a); every other load is as before. */
        if (index_form(em, el.idx) == 1)
        {
            index_to_x(em, el.idx);
            pair_flush_a(em);
        }
        else
        {
            pair_flush_a(em);
            index_to_x(em, el.idx);
        }
    }
    else
    {
        index_to_x(em, el.idx);
    }
    if (el.bytes)
    {
        bytes_base(em, &el);
        insn(em, "lbyt");
    }
    else
    {
        elem_op(em, "lda", &el);
    }
}

/*
 * The left side of a relation, an element, when the right side is known to be in A (cond_jump
 * in emit100.c, the branch "the right side of a relation that is known to be in A"): the right
 * side goes from A to T and the element is loaded. Returns 0 (nothing written) for a left side
 * that is not a word element or a BYTES element of the module or of a parameter whose index
 * does not need A.
 * RULE: the order is "index into X, COPY SA DT, the element" when the index is "data-element
 * +/- a constant" (index_form 1), and "COPY SA DT, index into X, the element" for any other.
 * With a BYTES element the base goes into T (LDT) and overwrites the right side, which is
 * loaded again behind the LBYT; the COPY SA DT is written all the same.
 * WHY (ROUND TWELVE, D43 item 7; real objects of tests/oracle100 EF1 to EF7):
 *   IF bs(i) >< w   (module BYTES)
 *       STA ,B w ; COPY SA DT ; LDX ,B i ; LDT * ; LBYT ; LDT ,B w ; SKP DA UEQ ST
 *   IF p(i + 1) >< w (word array)
 *       STA ,B w ; LDX ,B i ; AAX 1 ; COPY SA DT ; LDA ,X I p ; SKP DA UEQ ST
 * and a BYTES element of the ROUTINE has no COPY SA DT: its base is in a word of the frame
 * (EF5), it goes the old way.
 * LIMIT: as measured by those probes; the right side is a one-word place (the caller checks).
 */
static int rel_left_elem(emitter *em, const ir_expr *a, const ir_expr *b)
{
    elem el;
    int byt = bytes_operand(em, a);
    if (em->why)
    {
        return 0;
    }
    if (!byt && !(a->kind == IRX_ELEM && !rec_is_operand(em, a) && is_elem_operand(em, a)))
    {
        return 0;
    }
    if (reca_is_word_elem(byt ? byte_elem(a) : a) || reca_is_bytes_elem(byt ? byte_elem(a) : a))
    {
        /* the left side is a word of an array inside a record and the right side stands
         * in A: the order was not measured, and the index of the left side goes through
         * T, where this path would have put the right side */
        refuse(em, "a word of an array inside a record on the left of a relation whose "
                   "right side is in A (not measured)");
        return 1;
    }
    if (!elem_of(em, byt ? byte_elem(a) : a, &el))
    {
        return 1;
    }
    if (index_form(em, el.idx) == 1)
    {
        index_to_x(em, el.idx);
        insn(em, "copy sa dt");
    }
    else
    {
        insn(em, "copy sa dt");
        index_to_x(em, el.idx);
    }
    if (byt)
    {
        bytes_base(em, &el);
        insn(em, "lbyt");
        op_simple(em, "ldt", b); /* the base has overwritten T: the right side again */
    }
    else
    {
        elem_op(em, "lda", &el);
    }
    return 1;
}

/*
 * 1 if e is a WORD element whose index does not need A: such an element can be the right
 * side of an operator while A holds the left side (DP 2.8).
 *     ia(i) + iz(4)        LDX I i ; LDA ,X I ia ; SAX 4 ; ADD ,X I iz      (DA1 603-606)
 *     x - ia(i)            LDA I x ; LDX I i ; SUB ,X I ia                  (DA7 1375-1377)
 *     x / ia(i)            LDA I x ; SAD SHR 20 ; LDX I i ; LDT ,X I ia ; RDIV ST
 *                                                                           (DA7 1435-1441)
 *     IF ia(i) > iz(4)     LDX I i ; LDA ,X I ia ; SAX 4 ; LDT ,X I iz ; SKP DT LST SA
 *                                                                           (DA1 762-766)
 * A BYTES element never is: LBYT needs A (DA5 513-516 keeps the left side in a word of
 * the stack element meanwhile - not built).
 */
static int is_elem_operand(const emitter *em, const ir_expr *e)
{
    const ir_expr *idx;
    if (rec_is_operand(em, e)) /* a record component: emit100_rec.inc */
    {
        return 1;
    }
    if (e->kind != IRX_ELEM || e->size != 2 || e->a == NULL)
    {
        return 0;
    }
    if (reca_is_word_elem(e))
    {
        return reca_operand(em, e); /* emit100_rec.inc */
    }
    if (!((e->a->kind == IRX_VAR && e->a->var && e->a->var->is_array && e->a->value % 2 == 0) ||
          (e->a->kind == IRX_DESC && e->a->var == NULL)))
    {
        return 0;
    }
    idx = index_16(e->b);
    return idx != NULL && index_keeps_a(em, idx);
}

/* 1 if e is a BYTES element read as a word (under the front end's widening) whose index
 * goes into X without A: the right side of "value + element" in binary() (emit100.c),
 * where the rule and its evidence stand. */
static int bytes_operand(const emitter *em, const ir_expr *e)
{
    const ir_expr *b = byte_elem(e);
    const ir_expr *idx;
    if (b == NULL || b->a == NULL)
    {
        return 0;
    }
    if (!((b->a->kind == IRX_VAR && b->a->var && b->a->var->is_array &&
           (b->a->value % 2 == 0 || b->a->value < 0)) ||  /* odd: bytes_index0 */
          (reca_is_bytes_elem(b) && !reca_is_velem(b)) || /* BYTES inside a record */
          (b->a->kind == IRX_DESC && b->a->var == NULL)))
    {
        /* through a BYTES POINTER of the module with a constant index: "IND(ap)(2) +
         * IND(bq)(1)" is ... LDA ,X 0 ; SAX 1 ; LDT I bq ; STA ,B t ; LBYT ; ADD ,B t
         * (tests/oracle100 SW03; add_bytes_elem) */
        int32_t c;
        idx = index_16(b->b);
        return b->a->kind == IRX_DESC && b->a->var != NULL && idx != NULL && is_const(idx, &c);
    }
    idx = index_16(b->b);
    return idx != NULL && index_keeps_a(em, idx);
}

/* A := A + the BYTES element e (bytes_operand): the index into X, the base into T, A
 * into a word of the stack element, LBYT, ADD that word. */
static void add_bytes_elem(emitter *em, const ir_expr *e)
{
    elem el;
    int t;
    if (!elem_of(em, byte_elem(e), &el))
    {
        return;
    }
    index_to_x(em, el.idx);
    bytes_base(em, &el);
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    insn(em, "lbyt");
    insn(em, "add ,b %d", t);
    temp_put(em);
}

/*
 * The right side of a relation, a BYTES element (bytes_operand), while the left side is in A:
 * the index into X, the base into T, the left side into a word of the stack element, LBYT;
 * the caller goes on with COPY SA DT and LDA of that word.
 *     IF sb(i) >< sa(2)   LDX I i ; LDT * ; LBYT ; SAX 2 ; LDT * ; STA ,B t ; LBYT ;
 *                         COPY SA DT ; LDA ,B t ; SKP DA UEQ ST
 *                         (plain BYTES: tests/oracle100 DRD8 520-531, also = and <; BYTES
 *                         inside a record: DRD7 717-741)
 * Returns the word taken (given back by the caller with temp_put), or 0 with a refusal.
 */
static int bytes_rel_right(emitter *em, const ir_expr *e)
{
    elem el;
    int t;
    if (!elem_of(em, byte_elem(e), &el))
    {
        return 0;
    }
    index_to_x(em, el.idx);
    bytes_base(em, &el);
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    insn(em, "lbyt");
    return t;
}

/* op (add, sub, mpy, ldt) with the element e as its operand; A is left alone until the
 * operation. Only for is_elem_operand(e). */
static void op_elem(emitter *em, const char *op, const ir_expr *e)
{
    elem el;
    if (rec_is_operand(em, e))
    { /* a record component: emit100_rec.inc */
        rec_operand(em, op, e);
        return;
    }
    if (!elem_of(em, e, &el))
    {
        return;
    }
    if (el.rec)
    {
        reca_op(em, op, &el); /* emit100_rec.inc */
        return;
    }
    index_to_x(em, el.idx);
    elem_op(em, op, &el);
}

/*
 * A store into an element: st is IRX_STORE with st->b an IRX_ELEM (DP 2.9).
 *
 * A WORD element:
 *     5 =: ia(i)           SAA 5 ; LDX I i ; STA ,X I ia     value, index, store (DA1 552-554)
 *     x + 1 =: ia(j - 1)   LDA I x ; AAA 1 ; LDX I j ; AAX -1 ; STA ,X I    (DA1 655-661)
 *     0 =: iz(i)           LDX I i ; STZ ,X I iz             nothing loaded (DA1 717-720)
 *     x + 1 =: ia(i * 2)   LDA I x ; AAA 1 ; STA ,B t1 ; LDA I i ; SHA 1 ; STA ,B t2 ;
 *                          LDA ,B t1 ; LDX ,B t2 ; STA ,X I ia              (DA7 1234-1244)
 *                          - the value waits, the index waits, both come back
 * A BYTES element:
 *     #A =: s(1)           SAA 101 ; SAX 1 ; LDT * s ; SBYT                 (DA2 600-603)
 *     ch =: s(0)           LDA I ch ; SAX 0 ; LDT * s ; SBYT                (DA2 574-577)
 *     0 =: t(3)            SAX 3 ; LDT * t ; SAA 0 ; SBYT    the 0 comes LAST (DA2 643-646)
 *     x =: s(i + j)        LDA I i ; ADD I j ; STA ,B t ; LDA I x ; LDX ,B t ; LDT * s ;
 *                          SBYT       a plain value is loaded after the index (DA7 1625-1633)
 * These shapes and the ones that were refused until 2026-10-13 (the constant 0, a plain
 * value or a BYTES element with an index that needs A; an element stored into an
 * element) all follow from ONE rule, in the block below. A value with a call or a store
 * in it is still refused (where FREES and X stand then was not measured).
 */
/*
 * RULE - HOW A STORE INTO AN ELEMENT IS ORDERED: each part is first only DESCRIBED, in
 * the order written - the value, then the index of the place - and what a description
 * leaves in A or X is put into a word of the stack element at the moment something else
 * needs that register (STA ,B t for A, STX ,B t for X) and taken from there later (LDX
 * ,B t, LDA ,B t). It is the model of docs/be-nd100/long-patterns.md section 8, for
 * 16-bit values.
 *   what is written when a part is described:
 *     a constant, a data-element, an element or an index that is a constant or a
 *     data-element                                         nothing
 *     an index "data-element + or - a constant"            the index into X: LDX ; AAX
 *     any other index                                      the index into A
 *     any other value                                      the value into A
 *   then the value is brought into A (a constant or data-element: loaded; an element:
 *   its index into X - COPY SA DX when it stands in A - and LDA ,X I or LDT ; LBYT),
 *   then the index of the place into X, then STA ,X I or LDT ; SBYT.
 * WHY (tests/oracle100 EL3 for BYTES, EL4 for word arrays, EL2; the same orders in both):
 *     #A =: sa(i + j)          LDA I i ; ADD I j ; STA ,B t ; SAA 101 ; LDX ,B t ; LDT * ;
 *                              SBYT                                       (EL3 622-630)
 *     sb(i + j) =: sa(i)       LDA I i ; ADD I j ; COPY SA DX ; LDT * ; LBYT ; LDX I i ;
 *                              LDT * ; SBYT                               (EL3 660-667)
 *     sb(i + j) =: sa(k - 1)   ... ADD I j ; LDX I k ; AAX -1 ; STX ,B t ; COPY SA DX ; LDT * ;
 *                              LBYT ; LDX ,B t ; LDT * ; SBYT             (EL3 670-702)
 *     sb(i + j) =: sa(i * 5)   LDA I i ; ADD I j ; STA ,B t1 ; LDA I i ; MPY * ; STA ,B t2 ;
 *                              LDX ,B t1 ; LDT * ; LBYT ; LDX ,B t2 ; LDT * ; SBYT
 *                                                                         (EL3 703-716)
 *     sb(i - 1) =: sa(i + 11)  LDX I i ; AAX -1 ; STX ,B t1 ; LDX I i ; AAX 13 ; STX ,B t2 ;
 *                              LDX ,B t1 ; LDT * ; LBYT ; LDX ,B t2 ; LDT * ; SBYT
 *                                                                         (EL3 734-763)
 *     sb(j) =: sa(j + k + 8)   LDA I j ; ADD I k ; AAA 10 ; STA ,B t ; LDX I j ; LDT * ; LBYT ;
 *                              LDX ,B t ; LDT * ; SBYT                    (EL3 1000-1011)
 *     x + 70 =: sa(j + k + 9)  LDA I x ; AAA 106 ; STA ,B t1 ; LDA I j ; ADD I k ; AAA 11 ;
 *                              STA ,B t2 ; LDA ,B t1 ; LDX ,B t2 ; LDT * ; SBYT
 *                                                                         (EL3 1012-1024)
 *     sb(i) =: ia(i + 10)      LDX I i ; AAX 12 ; STX ,B t ; LDX I i ; LDT * ; LBYT ; LDX ,B
 *                              t ; STA ,X I                               (EL4 663-672)
 *   and every shape of the block above (DA1, DA2, DA7, EM2) comes out of the same rule.
 *   The byte copy loops of the chat sources stopped here ("operName(n) =: outBuf(2 + n)"
 *   in CHATMON), and CHATARR had the value in front of the index where the real object
 *   has the index saved with STX (BUGS.md nd100 D13, D24).
 * THE CONSTANT 0 is apart: the index into X by whatever form it has (COPY SA DX for one
 *   that is worked out) and then STZ ,X I, or LDT ; SAA 0 ; SBYT for BYTES - "0 =: sa(i +
 *   k)" is LDA I i ; ADD I k ; COPY SA DX ; LDT * ; SAA 0 ; SBYT (EL3 631-636), "0 =: ia(i +
 *   j)" LDA ; ADD ; COPY SA DX ; STZ ,X I (EL4 577-602).
 * LIMIT: refused, because no probe had it - a call or a store in the value. (An element
 *   whose index is "data-element + or - a constant" stored into an element whose index
 *   needs A is built since probe ELB: the block at `vi == W_X` below.) An index that is
 *   itself an element ("ia(ib(i))") counts as one that is loaded where it is used, as it did
 *   before this rule was written (not measured with a plain value). The words taken are given back before the function returns.
 */
enum
{
    W_NONE,
    W_A,
    W_X,
    W_SAVED
}; /* where a described part stands */

/* 0: the index is loaded where it is used (a constant, a data-element, an element);
 * 1: "data-element + or - a constant", worked out into X when it is described;
 * 2: anything else, worked out into A. */
static int index_form(const emitter *em, const ir_expr *idx)
{
    if (!index_keeps_a(em, idx))
    {
        return 2;
    }
    /* "++ i" as the index is worked out into X like "i + 1" (index_to_x; XP04: `99 =:
     * ia(++ i)` is LDX I i ; AAX 1 ; STX I i ; SAA 143 ; STA ,X I ia) */
    return idx->kind == IRX_ADD || idx->kind == IRX_SUB || index_incr(em, idx) ? 1 : 0;
}

/* The element a value is, when it is one this file reaches through X (a word element,
 * or a BYTES element under the front end's widening, of an array of the module or an
 * array parameter, with a 16-bit index); else NULL - then the value is worked out as a
 * whole. Asks without refusing anything. */
/* 1 if the index that comes in four bytes can be worked out in 16 bits (rec_16 in
 * emit100_rec.inc makes it: two dimensions, "first * length + second"). Asks only. */
static int index_two_dims(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->size == 2 || (e->size == 4 && e->kind == IRX_CONST))
    {
        return 1;
    }
    if (e->size != 4)
    {
        return 0;
    }
    if (e->kind == IRX_WIDEN)
    {
        return e->a != NULL && e->a->size == 2;
    }
    if (e->kind == IRX_ADD || e->kind == IRX_SUB || e->kind == IRX_MUL)
    {
        return index_two_dims(e->a) && index_two_dims(e->b);
    }
    return 0;
}

static const ir_expr *elem_value(const ir_expr *value)
{
    const ir_expr *e = byte_elem(value);
    if (e == NULL && value->kind == IRX_ELEM && value->size == 2)
    {
        e = value;
    }
    /* an element of two dimensions is an element like any other: its index is a value
     * that is worked out - "c2(1, 1) + c2(3, 4) + c2(i, j)" ends STA ,B t1 ; LDA I i ; SHA
     * 2 ; ADD I j ; STA ,B t2 ; LDA ,B t1 ; LDX ,B t2 ; LDT * ; LBYT ; ADD ,B t1
     * (tests/oracle100 DA10, listing 720-731) */
    if (e == NULL || e->a == NULL || (index_16(e->b) == NULL && !index_two_dims(e->b)))
    {
        return NULL;
    }
    if (e->a->kind == IRX_DESC && e->a->var == NULL)
    {
        return e;
    }
    if (e->a->kind == IRX_VAR && e->a->var && e->a->var->is_array &&
        (e->a->value % 2 == 0 || (e->size == 1 && e->a->value < 0))) /* bytes_index0 */
    {
        return e;
    }
    return NULL;
}

/* What the steps of elem_store() hand to each other. */
typedef struct
{
    const ir_expr *value;
    const ir_expr *src;
    elem el;
    elem sel;
    int32_t v;
    int constant;
    int plain;
    int taken;
    /* the index of the value, when it is an element */
    int vi;
    int vi_t;
    int vi_slot; /* vi_t was taken by the hook of emit100_pair.inc */
    /* a value that is worked out */
    int va;
    int va_t;
    /* the index of the place */
    int pi;
    int pi_t;
} estore;
/* The place and the value are looked at; returns 1 when the store is done or refused.
 * Split out of elem_store(); the code is unchanged. */
static int elem_store_head(emitter *em, const ir_expr *st, estore *es)
{
    if (!elem_of(em, st->b, &es->el))
    {
        return 1;
    }
    if (es->el.ptr != NULL)
    {
        /* through an array pointer: the value into A, then X (ptr_elem_x) and STA ,X 0 -
         * "7 =: IND(ap)(i)", "x =: IND(ap)(1)" (tests/oracle100 SW03). Measured values: a
         * constant other than 0 and a one-word data-element of the module. */
        int32_t c;
        int cst = is_const(es->value, &c);
        if (es->el.bytes || (cst && (int16_t)c == 0) ||
            !(cst || is_global(em, es->value)))
        {
            refuse(em, "this store into an element through an array pointer (not measured: "
                       "BYTES, the constant 0, a value that is worked out; BUGS.md nd100 D55)");
            return 1;
        }
        eval(em, es->value);
        ptr_elem_x(em, &es->el);
        insn(em, "sta ,x 0");
        return 1;
    }
    /* RULE: a 32-bit value with a call in it (the product of 5IMU, the quotient of 5IDV)
     * stored into a word element is worked out first, COPY SD DA, and the index - a
     * constant or a variable - is loaded into X after it: "b * i =: ia(i)" is SAD SHR 20 ;
     * LDX ,B t ; STD ,X 6 ; LDD ,B b ; JPL I (5IMU ; JPL I (5ERET ; COPY SD DA ; LDX ,B i ;
     * STA ,X I ,B ia (tests/oracle100 QS11, QS12, QS29; the real object in
     * tests/nd100-golden).
     * LIMIT: an index that is worked out (needs A) and a value with a store in it are not
     * measured and stay refused. */
    if (has_store(es->value) &&
        !(long_is_value(es->value) && !es->el.bytes && !es->el.rec &&
          (is_const(es->el.idx, &es->v) || is_place(em, es->el.idx))))
    {
        refuse(em, "a call or a store in the value stored into an array element");
        return 1;
    }
    memset(&es->sel, 0, sizeof es->sel);
    if (es->el.rec && (!es->el.bytes || es->el.rsrc == RS_VELEM))
    {
        /* a word of an array inside a record: emit100_rec.inc */
        reca_store(em, es->value, &es->el);
        return 1;
    }
    es->constant = is_const(es->value, &es->v);
    if (es->constant && (int16_t)es->v == 0)
    {
        /* the constant 0: see the block above */
        index_to_x(em, es->el.idx);
        if (es->el.bytes)
        {
            bytes_base(em, &es->el);
            insn(em, "saa 0");
            insn(em, "sbyt");
        }
        else
        {
            elem_op(em, "stz", &es->el);
        }
        return 1;
    }
    es->plain = es->constant || is_place(em, es->value);
    if (!es->plain && !rec_is_operand(em, es->value))
    {
        es->src = elem_value(es->value);
    }
    return 0;
}

/* The value is described; returns 1 when it is refused.
 * Split out of elem_store(); the code is unchanged. */
static int elem_store_value(emitter *em, estore *es)
{
    int form;

    if (es->src != NULL)
    {
        if (!elem_of(em, es->src, &es->sel))
        {
            return 1;
        }
        form = index_form(em, es->sel.idx);
        if (form == 1)
        {
            index_to_x(em, es->sel.idx);
            es->vi = W_X;
        }
        else if (form == 2)
        {
            eval(em, es->sel.idx);
            es->vi = W_A;
        }
    }
    else if (!es->plain)
    {
        eval(em, es->value);
        es->va = W_A;
    }
    return 0;
}

/* The index of the place is described.
 * Split out of elem_store(); the code is unchanged. */
static void elem_store_index(emitter *em, estore *es)
{
    int form;

    form = index_form(em, es->el.idx);
    if (form == 1)
    {
        if (es->vi == W_X)
        {
            es->vi_t = temp_get(em);
            es->taken++;
            insn(em, "stx ,b %d", es->vi_t);
            es->vi = W_SAVED;
        }
        index_to_x(em, es->el.idx);
        es->pi = W_X;
    }
    else if (form == 2)
    {
        if (es->vi == W_X)
        {
            /* RULE: the index of the value stays in X while the index of the place is
             * worked out, and is saved with STX only if working that out needs X.
             * WHY: "sb(i - 1) =: sa(i * 5)" is LDX I i ; AAX -1 ; LDA I i ; MPY * ; STA ,B t ;
             * LDT * ; LBYT ; LDX ,B t ; LDT * ; SBYT, and "sb(i - 1) =: sa(ia(k) * 2)" LDX I i
             * ; AAX -1 ; STX ,B t1 ; LDX I k ; LDA ,X I ; SHA 1 ; STA ,B t2 ; LDX ,B t1 ; LDT * ;
             * LBYT ; LDX ,B t2 ; LDT * ; SBYT (tests/oracle100 ELB; the chat source CHATVT
             * has the first). It is step 2 of the rule of emit100_pair.inc.
             * LIMIT: the save is made by the hook there, in front of the first line
             * that may change X; the word is given back at the end of this function. */
            pair_hold_x(em);
            eval(em, es->el.idx);
            if (pair_held_x(em, &es->vi_t))
            {
                es->vi = W_SAVED;
                es->vi_slot = 1;
            }
            es->pi = W_A;
        }
        if (es->vi == W_A)
        {
            es->vi_t = temp_get(em);
            es->taken++;
            insn(em, "sta ,b %d", es->vi_t);
            es->vi = W_SAVED;
        }
        if (es->va == W_A)
        {
            es->va_t = temp_get(em);
            es->taken++;
            insn(em, "sta ,b %d", es->va_t);
            es->va = W_SAVED;
        }
        if (es->pi != W_A) /* not worked out above, with the value's index in X */
        {
            eval(em, es->el.idx);
        }
        es->pi = W_A;
    }
}

/* The value into A; what stands in its way goes into a word of the stack element.
 * Split out of elem_store(); the code is unchanged. */
static void elem_store_load(emitter *em, estore *es)
{
    if (es->plain || es->src != NULL || es->va == W_SAVED)
    {
        if (es->pi == W_A || (es->pi == W_X && es->src != NULL))
        {
            es->pi_t = temp_get(em);
            es->taken++;
            insn(em, es->pi == W_A ? "sta ,b %d" : "stx ,b %d", es->pi_t);
            es->pi = W_SAVED;
        }
    }
    if (es->constant)
    {
        /* the constant may say one byte (a BYTES element): it is loaded as a word of
         * the ND-100, and SBYT takes the low byte */
        if ((int16_t)es->v >= -128 && (int16_t)es->v <= 127)
        {
            insn(em, "saa %d", (int16_t)es->v);
        }
        else
        {
            ref(em, "lda", constant_word(em, es->v));
        }
    }
    else if (es->plain)
    {
        eval(em, es->value);
    }
    else if (es->src != NULL)
    {
        if (es->vi == W_A)
        {
            insn(em, "copy sa dx");
        }
        else if (es->vi == W_SAVED)
        {
            insn(em, "ldx ,b %d", es->vi_t);
        }
        else if (es->vi == W_NONE)
        {
            index_to_x(em, es->sel.idx);
        }
        if (es->sel.bytes)
        {
            bytes_base(em, &es->sel);
            insn(em, "lbyt");
        }
        else
        {
            elem_op(em, "lda", &es->sel);
        }
    }
    else if (es->va == W_SAVED)
    {
        insn(em, "lda ,b %d", es->va_t);
    }
}

/* The index of the place into X, and the store.
 * Split out of elem_store(); the code is unchanged. */
static void elem_store_put(emitter *em, estore *es)
{
    if (es->pi == W_SAVED)
    {
        insn(em, "ldx ,b %d", es->pi_t);
    }
    else if (es->pi == W_NONE)
    {
        index_to_x(em, es->el.idx);
    }
    if (es->el.bytes)
    {
        bytes_base(em, &es->el);
        insn(em, "sbyt");
    }
    else
    {
        elem_op(em, "sta", &es->el);
    }
    while (es->taken-- > 0)
    {
        temp_put(em);
    }
    if (es->vi_slot)
    {
        slot_free(em, es->vi_t);
    }
}

static void elem_store(emitter *em, const ir_expr *st)
{
    estore es;

    memset(&es, 0, sizeof es);
    es.value = st->a;
    es.vi = W_NONE;
    es.va = W_NONE;
    es.pi = W_NONE;
    if (elem_store_head(em, st, &es))
    {
        return;
    }

    /* the value is described */
    if (elem_store_value(em, &es))
    {
        return;
    }

    /* the index of the place is described */
    elem_store_index(em, &es);

    /* the value into A; what stands in its way goes into a word of the stack element */
    elem_store_load(em, &es);

    /* the index of the place into X, and the store */
    elem_store_put(em, &es);
}

/*
 * An array, BYTES or a text as an argument: the three words of its descriptor - the
 * address index 0 would have, the lowest index, the highest index - into words k, k+1,
 * k+2 of the new stack element with ONE "STF ,X k" (T, A, D) (DP 2.4).
 *     lo(ia)   ia(1:5)     SAA 5 ; COPY SA DD ; SAA 1 ; LDT * ; LDX ,B -176 ; STF ,X 6
 *                                                                           (DA3 647-654)
 *     at(s, 2) s(0:9)      SAA 11 ; SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X 6
 *                          - a lowest index of 0: SWAP CLD puts the highest into D and
 *                          clears A                                         (DA3 1002-1006)
 *     hi(big)  (0:299)     LDA * (a word with 299) ; SWAP CLD SA DD ...     (DA8 1414-1420)
 *     lo(neg)  (-3:3)      SAA 3 ; COPY SA DD ; SAA -3 ; LDT * ...          (DA8 1440-1445)
 *     blen('hello')        SAA 4 ; SWAP CLD SA DD ; LDT * (the text) ...    (DA3 1123-1127)
 *     el(v, 2) v a parameter: LDF ,B -172 ; LDX ,B -176 ; STF ,X 6          (DA3 614-616)
 *     at(2, s) behind another argument: no second LDX                       (DA8 1536-1544)
 * Limit: a part of an array "name(lo:hi)" and an array declared inside a routine are
 * refused; so is BYTES whose lowest index is negative and odd (elem_of), and a lowest
 * index that does not fit SAA (not measured).
 */
/* The last instruction of an array argument: STF ,X k into the new stack element, or, for
 * a routine inside a routine, STF ,B d into the frame of the routine round it (desc_b;
 * NR1: LDT * ; STF ,B -167). */
static void desc_store(emitter *em, int k)
{
    if (em->desc_ptr != NULL)
    {
        /* into an array pointer of the module: STF I ap (SW03) */
        ref(em, "stf i", address_of(em, em->desc_ptr));
        return;
    }
    if (em->desc_b != 0)
    {
        insn(em, "stf ,b %d", em->desc_b);
        return;
    }
    need_x(em);
    insn(em, "stf ,x %d", k);
}

/* What desc_arg finds out about an array argument: its bounds and where its address word is. */
typedef struct
{
    int32_t lo;
    int32_t hi;
    int word;          /* the address word for index 0 (a word of the module) */
    int rec_words;     /* BYTES inside a record: the words from the record to the BYTES */
    int local_d;       /* an array declared in the routine: its word of the frame */
    int local;         /* 1 for such an array */
    int rec_other;     /* BYTES inside a record that is not a data-element of the module */
    const ir_var *arr; /* the array, for the word with its highest index */
} desc_info;

/* Sorts the argument e (an array, BYTES or a text) into the cases of desc_arg and fills
 * `di`. Returns 0 and refuses for what is not built. */
static int desc_classify(emitter *em, const ir_expr *e, desc_info *di)
{
    int32_t lo = 0;
    int32_t hi = 0;
    int word = -1;
    int rec_words = 0;
    int local_d = 0;
    int local = 0;
    int rec_other = 0;
    const ir_var *arr = NULL;

    if (e != NULL && e->kind == IRX_ADDR_STR)
    {
        const ir_string *str = &em->unit->strings[e->value];
        /* an empty text is the bounds 0 and -1 like any other text: "hi('')" is SAA -1 ;
         * SWAP CLD SA DD ; LDT * (the text) ; STF ,X 6 and MAXINDEX is -1 (tests/oracle100
         * ET1; the chat user interface CHATUI passes '' to bytdis) */
        lo = 0;
        hi = (int32_t)str->len - 1;
        word = text_word(em, str->text, str->len);
    }
    else if (e != NULL && e->kind == IRX_ADDR_ARR && e->a && e->a->kind == IRX_DESC &&
             e->a->var == NULL)
    {
        /* an array or BYTES declared in the routine or in the main program: the address
         * for index 0 is in a word of the stack element, loaded with LDT ,B, and the
         * bounds are the declared ones - "at(txta, 1)" with txta(0:2) is SAA 2 ; SWAP CLD
         * SA DD ; LDT ,B -172 ; LDX ,B -176 ; STF ,X 6 (tests/oracle100 LA2, listing
         * 563-571; LV2 for a lowest index above 0) */
        lo = e->lo;
        hi = e->hi;
        local = 1;
        local_d = frame_at(em, e->a->value);
    }
    else if (e != NULL && e->kind == IRX_ADDR_ARR && e->a &&
             (e->a->kind == IRX_AT || (e->a->kind == IRX_LOCAL && e->a->in_record)) &&
             e->a->shape == 1 && e->lo == 0)
    {
        /* BYTES inside a record behind a pointer, a record parameter, a local record or an
         * element of an array of records (E2b, tests/oracle100 DRT1): the same descriptor,
         * T from the pointer, the parameter word, B or the array, then AAT the words to the
         * BYTES */
        lo = e->lo;
        hi = e->hi;
        rec_other = 1;
    }
    else if (e != NULL && e->kind == IRX_ADDR_ARR && e->a && e->a->kind == IRX_VAR && e->a->var &&
             e->a->var->is_record && !e->a->var->is_array && !e->a->var->external &&
             e->a->value % 2 == 0)
    {
        /* BYTES inside a record of the module as a text or the target of a text move
         * (DRD5, DR4): the bounds are the declared ones, T := the address of the RECORD and
         * AAT the words to the BYTES: "'abcde' =: b1.bs" with bs(0:4) one word in is SAA 4 ;
         * SWAP CLD SA DD ; LDT * ; AAT 1 ; STF ,X 11 */
        lo = e->lo;
        hi = e->hi;
        word = base_word_eq(em, e->a->var, 0, e->a->equiv);
        rec_words = (int)(e->a->value / 2);
    }
    else if (e != NULL && e->kind == IRX_ADDR_ARR && e->a && e->a->kind == IRX_VAR && e->a->var &&
             (e->a->value % 2 == 0 || e->a->value < 0 || e->a->var->is_array))
    { /* NB4 */
        /* an imported array the same, with REF at the word: "usearr(tab)" with
         * tab(2:6) imported is SAA 6 ; COPY SA DD ; SAA 2 ; LDT * ; LDX ,B -176 ; STF ,X 6
         * with REF TAB (tests/oracle100 MB1, listing 523-530) */
        /* BYTES with an odd lowest index: the word index 0 lies in (bytes_index0) -
         * "at(b1, 4)" with b1(1:4) is SAA 4 ; COPY SA DD ; SAA 1 ; LDT * with the first
         * word of b1 at the word (tests/oracle100 DA10) */
        lo = e->lo;
        hi = e->hi;
        word = base_word_eq(em, e->a->var, bytes_index0(e->a->value), e->a->equiv);
        arr = e->a->var;
    }
    else
    {
        refuse(em, "this kind of array as an argument (a part of an array, an array "
                   "declared inside a routine, BYTES with an odd lowest index)");
        return 0;
    }
    di->lo = lo;
    di->hi = hi;
    di->word = word;
    di->rec_words = rec_words;
    di->local_d = local_d;
    di->local = local;
    di->rec_other = rec_other;
    di->arr = arr;
    return 1;
}

/* The code of an array argument once its bounds and address word are known: the high bound,
 * the low bound, the address into T and the STF. */
static void desc_emit(emitter *em, const ir_expr *e, int k, const desc_info *di)
{
    int32_t lo = di->lo;
    int32_t hi = di->hi;
    int word = di->word;
    int rec_words = di->rec_words;
    int local_d = di->local_d;
    int local = di->local;
    int rec_other = di->rec_other;
    const ir_var *arr = di->arr;
    int own_t = 0;

    if (rec_other && em->text_t == 0)
    {
        /* whole BYTES in an element of an array of records whose index is worked out, as an
         * argument (OUTPUT): the product first, then the bounds (DRT2 557-571) */
        own_t = velem_text_prep(em, e->a == NULL ? NULL : e);
        if (em->why)
        {
            return;
        }
        em->text_t = own_t;
    }
    /* the bounds are 16-bit numbers on the ND-100: worked out here at that width */
    if ((int16_t)hi >= -128 && (int16_t)hi <= 127)
    {
        insn(em, "saa %d", (int16_t)hi);
    }
    else
    {
        ref(em, "lda", arr ? bound_word(em, arr, hi) : constant_word(em, hi));
    }
    if (lo == 0)
    {
        insn(em, "swap cld sa dd");
    }
    else
    {
        if ((int16_t)lo < -128 || (int16_t)lo > 127)
        {
            refuse(em, "an array argument whose lowest index is not from -128 to 127 (not "
                       "measured)");
            return;
        }
        insn(em, "copy sa dd");
        insn(em, "saa %d", (int16_t)lo);
    }
    if (rec_other)
    {
        int ok = reca_text_t(em, e->a);
        if (own_t != 0)
        {
            temp_put(em);
            em->text_t = 0;
        }
        if (!ok)
        {
            return;
        }
    }
    else if (local)
    {
        insn(em, "ldt ,b %d", local_d);
    }
    else
    {
        ref(em, "ldt", word);
        if (rec_words != 0)
        {
            insn(em, "aat %d", rec_words);
        }
    }
    desc_store(em, k);
}

/* A REAL ARRAY ARRAY of the module as an argument: the six words address for (0,0), lowest
 * and highest first index, length of a row, lowest and highest second index, as two STF of
 * three words. The first three as for an array of one dimension (desc_emit); then the second
 * dimension's bounds into A and D the same way and the length into T with SAT:
 *     rm(0:2,0:3)  SAA 2 ; SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X 6 ;
 *                  SAA 3 ; SWAP CLD SA DD ; SAT 4 ; STF ,X 11       (tests/oracle100 RQ10)
 *     rm(1:3,1:4)  SAA 3 ; COPY SA DD ; SAA 1 ; LDT * ; LDX ,B -176 ; STF ,X 6 ;
 *                  SAA 4 ; COPY SA DD ; SAA 1 ; SAT 4 ; STF ,X 11   (RQ13)
 * The address word is the one the elements are reached through (RQ13: rm - 15 words).
 * LIMIT: an array of the module in this module only; bounds and length from -128 to 127. An
 * array declared in a routine, an imported one or a parameter passed on was not measured. */
static void desc2_arg(emitter *em, const ir_expr *e, int k)
{
    desc_info di;
    int32_t lo2;
    int32_t hi2;
    int32_t len;

    if (e->a == NULL || e->a->kind != IRX_VAR || e->a->var == NULL || !e->a->var->is_array ||
        e->a->var->external || e->a->equiv != 0 || e->b == NULL || e->c == NULL ||
        !is_const(e->b, &lo2) || !is_const(e->c, &hi2))
    {
        refuse(em, "this kind of array as an array parameter of two dimensions (only a REAL "
                   "ARRAY ARRAY of the module is measured, BUGS.md nd100 D45)");
        return;
    }
    len = hi2 - lo2 + 1;
    if (e->lo < -128 || e->lo > 127 || e->hi < -128 || e->hi > 127 || lo2 < -128 ||
        lo2 > 127 || hi2 < -128 || hi2 > 127 || len < -128 || len > 127)
    {
        refuse(em, "an array parameter of two dimensions with a bound or a length that is not "
                   "from -128 to 127 (not measured, BUGS.md nd100 D45)");
        return;
    }
    memset(&di, 0, sizeof di);
    di.lo = e->lo;
    di.hi = e->hi;
    di.word = base_word_eq(em, e->a->var, e->a->value, 0);
    di.arr = e->a->var;
    desc_emit(em, e, k, &di);
    if (em->why)
    {
        return;
    }
    insn(em, "saa %d", (int)hi2);
    if (lo2 == 0)
    {
        insn(em, "swap cld sa dd");
    }
    else
    {
        insn(em, "copy sa dd");
        insn(em, "saa %d", (int)lo2);
    }
    insn(em, "sat %d", (int)len);
    em->a_var = em->t_var = NULL;
    desc_store(em, k + 3);
}

static void desc_arg(emitter *em, const ir_expr *e, int k)
{
    desc_info di;

    if (em->why)
    {
        return;
    }
    if (e != NULL && e->kind == IRX_ADDR_ARR && e->b != NULL)
    {
        desc2_arg(em, e, k);
        return;
    }
    if (e != NULL && e->kind == IRX_DESC && e->var == NULL)
    {
        insn(em, "ldf ,b %d", frame_at(em, e->value));
        desc_store(em, k);
        return;
    }
    if (e != NULL && e->kind == IRX_SUB_ARR)
    { /* a part, "name(lo:hi)": emit100_part.inc */
        part_arg(em, e, k);
        return;
    }
    if (!desc_classify(em, e, &di))
    {
        return;
    }
    desc_emit(em, e, k, &di);
}

/*
 * RULE: "ADDR array =: ap" with ap an array pointer (or BYTES POINTER) of the module is the
 * array's three words made as for an array argument (desc_emit: the highest index, the lowest,
 * the address for index 0 into T) and ONE "STF I ap" - the lowest index 0 too, with SWAP CLD.
 * WHY: PLANC-100 F, tests/oracle100 SW03 (real object in tests/nd100-golden): "ADDR ia =: ap"
 * with ia(1:4) is SAA 4 ; COPY SA DD ; SAA 1 ; LDT * ia ; STF I ap; "ADDR tx =: bq" with tx(0:5)
 * and "ADDR iz =: ap" with iz(0:3) SAA 5 ; SWAP CLD SA DD ; LDT * tx ; STF I bq.
 * LIMIT: a pointer of the module that is not imported and not inside a record, and an array
 * the argument code takes (desc_classify); one pointer copied into another, an array
 * pointer of a routine, and an imported pointer were not measured: refused.
 * Returns 1 when e was such a store (written or refused), 0 when it is not one.
 */
static int desc_ptr_store(emitter *em, const ir_expr *e)
{
    if (e->kind != IRX_COPY || e->b == NULL || e->b->kind != IRX_DESC)
    {
        return 0;
    }
    if (e->b->var == NULL || e->b->var->external || e->b->value != 0 || e->a == NULL ||
        e->a->kind != IRX_ADDR_ARR || e->a->b != NULL)
    {
        refuse(em, "this store into an array pointer (only ADDR of an array into a pointer of "
                   "the module is measured, tests/oracle100 SW03)");
        return 1;
    }
    em->desc_ptr = e->b->var;
    desc_arg(em, e->a, 0);
    em->desc_ptr = NULL;
    em->a_var = em->t_var = NULL;
    return 1;
}

/*
 * RULE: "value :=: element" with a value that is worked out, as a statement: the value into A
 * and into a word of the stack element, the element's old content (index into X) into a second
 * word, the value back into A and stored through the X that still holds the index, then the
 * old content into A. Both words are taken at once.
 * WHY: PLANC-100 F, "j + 1 :=: ia(4)" behind "2 =: j" is AAA 1 ; STA ,B t ; SAX 4 ; LDA ,X I
 * ia ; STA ,B u ; LDA ,B t ; STA ,X I ia ; LDA ,B u, and the count word behind 5INIT is 2
 * (tests/oracle100 SW06, real code 505-514; real object in tests/nd100-golden).
 * LIMIT: a word element of an array of the module or of an array parameter whose index goes
 * into X without A (is_elem_operand); measured with one value (a data-element plus a constant).
 */
static void change_worked(emitter *em, const ir_expr *e)
{
    elem el;
    int t;
    int u;

    if (!elem_of(em, e->b, &el))
    {
        return;
    }
    if (el.rec || el.bytes || el.ptr != NULL)
    {
        refuse(em, "\":=:\" of a value worked out into this kind of element (not measured on "
                   "the ND-100, BUGS.md nd100 D55)");
        return;
    }
    eval(em, e->a);
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    index_to_x(em, el.idx);
    elem_op(em, "lda", &el);
    u = temp_get(em);
    insn(em, "sta ,b %d", u);
    insn(em, "lda ,b %d", t);
    elem_op(em, "sta", &el);
    insn(em, "lda ,b %d", u);
    temp_put(em);
    temp_put(em);
}
