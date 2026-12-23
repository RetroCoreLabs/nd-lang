/*
 * emit100_on.inc - ON ROUTINEERROR handlers for the ND-100, the word behind a call, and
 * the words of the stack element the front end made by itself. Part of emit100.c
 * (included there; it uses that file's items, the register memory and slot_get()).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 HN1 to HN7 (made by tools/oracle/probes100/genp10.py and genp11.py;
 * "HN2 564" is the line with address 564 of the linker's LIST-BRF-CODE of HN2). The
 * catalogue with the listing lines is docs/be-nd100/handler-patterns.md.
 *
 * WHAT A HANDLER LOOKS LIKE (HN1 503-514; RM 12268 for the two exits of a routine):
 *     JMP past                 the handler is code in line, with a jump round it
 *     COPY SL DX               its entry: it was reached with JPL, so L is the address
 *     STX ,B d                 to go back to - into the handler's own word of the stack
 *     STA ,B -173              element; the error value the callee left in A into ERRCODE
 *     ...                      the statements of the handler
 *     JMP I ,B d               ENDON: back to the word behind the call that failed
 *   past:
 * and from there to the end of the routine the word behind EVERY call is "JPL handler"
 * where it is "JPL I (5ERET" without one (error_exit). A callee that leaves by its error
 * exit comes back at that word (RM 12243) and so runs the handler; the statement that was
 * cut off then goes on with whatever A holds - "mayfail(7) =: loc" stores what the
 * handler left in A (HN1 prints 7 for it).
 *
 * WHICH HANDLER IS IN FORCE WHERE is decided by the front end, by the text alone
 * (src/planc/fe/lower.c, N_ON): behind an ENDON its handler, to the end of the routine - also
 * behind the ENDIF of an IF the ON stands in (HN2 "inif", 641-645: JPL to the handler of
 * the IF group) - and inside the body of a handler the one that was in force in front of
 * its ON: none in the first handler (HN2 514-515: JPL I (5ERET), the earlier one in a
 * later handler (HN2 563-564: JPL to the first). This file follows the statements in the
 * same order and keeps the same state (on_force), so that the library calls the
 * intermediate form has no `handler` for (5IMU, 5IDV, 5IMOD) get the right word; where the
 * front end does say it, the two must agree or the unit is refused (error_exit).
 *
 * WHAT IS NOT BUILT, each refused with its own message (BUGS.md nd100 D31, D32, D35):
 * a value that has to wait in a word of the stack element inside the body of a handler (in
 * the body of a FOR over a list it is built: EZM)
 * (on_wait_check); ON OVERFLOW and ON ASSERTFALSE (the front end refuses them for the
 * ND-100); RETURN and ERRETURN inside a handler (the front end refuses them; measured:
 * probe HN6); a routine inside a routine and FOR over a list of values, which are local
 * subroutines of the intermediate form too.
 */

/* ---- the words of the stack element, as the statements come ---------------------------- */

/*
 * RULE: PLANC-100 F has ONE list of words behind the parameters, the value word and the
 * locals. A value that has to wait takes the first free word of its size and gives it
 * back (slot_get in emit100.c). A word the front end made by itself (ir.h, ir_hidden:
 * the word of a handler, the limit of a FOR that is worked out once, the value of a
 * store into a whole BYTES) takes the first free SINGLE word at the statement that makes
 * it - or a new one behind all the others - and keeps it to the end of the routine.
 * WHY: the real compiler works in one pass and takes every word when it needs it.
 *   - "waits" of tests/oracle100 HN4: the local at -172; "(g + 1) - (h - 2)" in front of
 *     the first ON keeps its two values in -171 and -170 (listing 1005, 1010); the first
 *     handler then takes -171 (1016), the same expression behind it -170 and -167 (1026,
 *     1031), the second handler -170 (1045), the expression behind that -167 and -166.
 *   - "forlim" of HN7: i at -171, the limit of the first FOR at -170, the handler at
 *     -167, the limit of the FOR behind it at -166 (listing 721, 741, 753): a limit keeps
 *     its word after its loop.
 *   - "hist" of HN8: five words of parameter and locals; an index waits in -165 (523);
 *     the first ON takes -165 (550); the three words of an array part behind it are -164
 *     to -162 (562); the second ON takes -161 (577) - NOT a word of the free three - and
 *     the next array part has -164 again (611); the count word is 10.
 *   - "histOpen" of the chat server, the same shape with two single words in front: the
 *     handlers at -165 and -164, the three words at -163 both times (its real object,
 *     listing 16661, 16721).
 *   - FI1: the values of nine stores into BYTES, each in the first free word (-172, -171,
 *     -170, -167, -166), the loop counters behind (emit100_fill.inc).
 * So the place of such a word is NOT always the number the front end gave it (it numbers
 * them in the order of the text, straight behind the locals: -164 for the second handler
 * of HN8). This back end gives each one its place when its statement comes (on_take)
 * and every use of the word goes through frame_peek() in emit100.c.
 * LIMIT: the front end's list names the words it made and the statement each comes to
 * life at (`at`), in the order of the text; a word of the frame that is on no list
 * counts as a local (it lies in front of the first listed one) or, behind a listed one,
 * has no place: its first use is refused. A list whose statements never come is refused
 * at the end of the routine (on_routine_end). Only words of 16 bits (D35). The count
 * word behind 5ENTR / 5INIT is the most words in use at one time (on_words), which is
 * what a compiler that counts as it goes ends with.
 */
static void on_take(emitter *em, const ir_hidden *h)
{
    int d;
    if ((h->size != 2 && h->size != 4) || h->offset % 2u != 0)
    {
        refuse(em, "a word of the stack element the front end made that is not one word "
                   "or two (BUGS.md nd100 D35)");
        return;
    }
    if (em->nhmap >= (int)(sizeof em->hmap / sizeof em->hmap[0]))
    {
        refuse(em, "more than 64 handlers, limits and values of stores into BYTES in one "
                   "routine");
        return;
    }
    /* the first free single word, for a pair the first free pair; never given back. A
     * pair is a value of two words that waits, so the rule of slot_get is the one for
     * values (a pair never goes into single words). WHERE a pair goes when a free single
     * word lies in front of the first free pair was not measured: XB21 has the first
     * statement of the routine (the pair at -172, the single at -170). */
    /* The return address of the body of a FOR over a list is ONE word, the first free one,
     * though the front end makes it 4 bytes for both layouts (lower.c, for_over_list):
     * FL1 STX ,B -170 behind the local i at -171; FL2 -167 and -166 for two FORs behind
     * the locals i, j; FL3 and EZ7 -165 behind the words of the inner routine (-170, -167,
     * -166) - real PLANC-100 F, tests/oracle100. */
    if (h->kind == IRH_FOR_LIST)
    {
        /* the word of a FOR over a list inside the body of another: the next free word
         * (EZH: -166 behind the outer -167), so the check of on_wait_check is not for it */
        int open = em->for_list;
        em->for_list = 0;
        d = slot_get(em, 1);
        em->for_list = open;
    }
    else
    {
        d = slot_get(em, h->size == 4 ? 2 : 1);
    }
    if (em->why)
    {
        return;
    }
    em->hmap[em->nhmap].offset = h->offset;
    em->hmap[em->nhmap].d = d;
    em->nhmap++;
}

/* A new routine: no handler in force, and the stack element as the source declares it.
 * Called by set_routine (emit100_routines.inc), which has set frame_words to every word
 * the front end laid out. */
static void on_reset(emitter *em)
{
    uint32_t top;
    em->on_force = 0;
    em->assert_force = 0;
    em->ovf_force = 0;
    em->on_depth = 0;
    em->for_list = 0;
    em->max_frame = 0;
    em->nhmap = 0;
    em->hid = em->rt->hidden;
    top = em->hid != NULL ? em->hid->before : em->rt->frame_size;
    if (top % 2u != 0 || top < 2u * (uint32_t)X_PARAM)
    {
        refuse(em, "a routine whose frame is not whole words");
        return;
    }
    em->frame_words = (int)(top / 2u) - X_PARAM; /* parameters, value word, locals */
    em->pool_base = em->frame_words;
    em->max_frame = em->frame_words;
}

/* RULE: a word the front end made for a statement of a routine inside this one (the
 * body word of a FOR over a list inside the inner routine, EYC) is taken while that inner
 * routine is written - it stands in front of this routine (emit_sub) - and is passed over
 * when the routine round it, or another inner routine, is written.
 * WHY: EYC, real PLANC-100 F: the inner routine's return word is -170 and the body word of
 * its FOR over a list -167, the first free word behind the inner routine's words, as a
 * value that waits there takes it (pool_base, emit_sub); the outer routine has no word
 * for it.
 * LIMIT: one level; a word of a statement of a routine inside an inner routine is passed
 * over at both levels and its first use is refused (no place). */
static int hid_elsewhere(const emitter *em, const ir_stmt *at)
{
    const ir_stmt *s;
    for (s = em->rt->body; s != NULL; s = s->next)
    {
        const ir_stmt *end;
        const ir_stmt *t;
        const ir_routine *r = sub_region(em, em->rt, s, &end);
        if (r == NULL)
        {
            continue;
        }
        for (t = s; t != NULL && t != end->next; t = t->next)
        {
            if (t == at)
            {
                return r != em->sub;
            }
        }
        s = end;
    }
    return 0;
}

static void hid_pass_over(emitter *em)
{
    while (em->hid != NULL && hid_elsewhere(em, em->hid->at))
    {
        em->hid = em->hid->next;
    }
}

/* In front of every statement: the words the front end made for this statement get
 * their places. */
static void on_statement_start(emitter *em, const ir_stmt *s)
{
    hid_pass_over(em);
    if (em->hid == NULL || em->hid->at != s)
    {
        return;
    }
    if (em->ntstack != 0)
    {
        /* cannot happen: a statement starts with no value waiting */
        refuse(em, "a word of the stack element made while a value waits (a fault of the "
                   "ND-100 back end)");
        return;
    }
    while (em->hid != NULL && em->hid->at == s && !em->why)
    {
        on_take(em, em->hid);
        em->hid = em->hid->next;
    }
}

/* The end of a routine's statements: every word the front end made must have come. */
static void on_routine_end(emitter *em)
{
    hid_pass_over(em);
    if (em->hid != NULL && !em->why)
    {
        refuse(em, "a word of the stack element whose statement never came (a fault of "
                   "the ND-100 back end)");
    }
}

/* The count word behind the call of 5ENTR / 5INIT: every word after the head that the
 * routine uses at one time - parameters, value word, locals, the words of handlers and
 * limits, waiting values (BE01: r3 4; HN1 "guard": 4 with the handler's word). */
static int on_words(const emitter *em)
{
    /* the elements of the arrays declared in the routine lie behind all of those words
     * (emit100_arrays.inc) */
    return arr_base(em) + em->arr_words;
}

/*
 * RULE: nothing may wait in a word of the stack element inside the body of a handler; a
 * handler that needs one is refused.
 * WHY: PLANC-100 F gives the body of a handler the same words as the statements round
 * it: in "share" of tests/oracle100 HN7 the handler's "(g + 3) - (h - 4)" keeps its
 * values in -170 and -167 (listing 535, 540), and so does the statement "(g + 1) -
 * mayfail(p)" behind it (547, 555). When the call fails while g + 1 waits in -170, the
 * handler writes g + 3 over it, and the probe prints 16 where 11 - (-3) is 14. The manual
 * makes a handler a group of statements that is run when a call fails (RM 7549, section
 * 6.8); nothing there lets it change a value another statement is in the middle of
 * working out. So the real compiler's code is wrong there and is not copied; what it
 * should be instead (words of the handler's own) is not built.
 * LIMIT: every value that waits goes through slot_get(), which asks here. The handlers
 * of the chat sources need none. BUGS.md nd100 D32.
 */
static void on_wait_check(emitter *em)
{
    if (em->on_depth)
    {
        refuse(em, "a value that has to wait in a word of the stack element inside a "
                   "handler (BUGS.md nd100 D32)");
    }
    /* A value that waits inside the body of a FOR over a list takes the first free word as
     * anywhere else; the body's return word was taken before it and is never given back,
     * so the values come behind it. Real PLANC-100 F, tests/oracle100: EZM (a routine)
     * keeps the return address in -170 and i + 3, y - 4 in -167 and -166 (EZM.CODE
     * 475-506); EZL (main program, T0604's shape) and EZN (an inner range whose end
     * n - i waits) give the same object as ours (e2e_nd100 must list). */
}

/* ---- the word behind a call ------------------------------------------------------------ */

/*
 * RULE: the word behind a call is "JPL I (5ERET" when no handler is in force and "JPL"
 * straight to the handler when one is: for a call of a routine, for the library routines
 * of OUTPUT (5UTI4, 5UTBY, 5UTBO), of the 32-bit operators (5IMU, 5IDV, 5IMOD) and for
 * 5MON_P. NOT for 5MOVE: behind the call of 5MOVE stands JPL I (5ERET with a handler in
 * force too (emit100_move.inc does not come here).
 * WHY, each from a listing: a routine - JPL I * 16 ; JPL * -15 (HN1 520-521); 5UTI4 (HN3
 * 657-660), 5UTBY (HN3 674-675), 5UTBO (HN7 616-617), 5IMU and 5IDV (HN3 716-717,
 * 725-726), 5IMOD (HN7 624-625), 5MON_P (MC2 702-703); 5MOVE with JPL I (5ERET behind it
 * under the same handler (HN3 710-711, the words at 760 and 761). A handler more than
 * 128 words back is reached through a word with its address, JPL I (HN5 767 and 773),
 * which the lists of emit100_regs.inc make for any jump back that is too long.
 * LIMIT: `handler` is what the front end says (ir_expr.handler, ir_stmt.handler: 1 + the
 * label) or, for a call the intermediate form has no handler for, on_force; when the two
 * differ the unit is refused, never written with one of them.
 */
static void error_exit(emitter *em, int handler)
{
    item *it;
    if (em->why)
    {
        return;
    }
    if (handler != em->on_force)
    {
        refuse(em, "a call whose handler is not the one in force by the order of the "
                   "statements (a fault of the ND-100 back end)");
        return;
    }
    if (handler == 0 && em->sub != NULL)
    {
        /* inside a routine inside a routine the word behind a call is a jump through the
         * return address of that routine, which is the word "JPL I (5ERET" behind the
         * call of the routine round it: an error leaves both and goes on up (NAD 477,
         * NAN 475: JMP I ,B -170) */
        insn(em, "jmp i ,b %d", frame_at(em, (int64_t)em->sub->sub_slot));
        return;
    }
    if (handler == 0)
    {
        ref(em, "jpl i", library(em, "5ERET"));
        return;
    }
    it = new_item(em, IT_JUMP); /* new_item: every register is forgotten */
    it->n = handler - 1;
    it->call = 1;
    it->errw = 1; /* pool_group: one group with the call in front */
}

/* ---- ON OVERFLOW ------------------------------------------------------------------------ */

/*
 * RULE: with an ON OVERFLOW handler in force, the instruction of an operator of the source
 * that can overflow is followed by "BSKP ZRO SSQ ; JPL handler" (175040B and a JPL to the
 * handler); behind the RDIV of a division "BSKP ONE SSZ" (175230B) comes first. The
 * operators: + - * / on INTEGER (ADD, SUB, AAA, MPY, SHA for a product with 2, RDIV ST) and
 * + and - on INTEGER4 (RADD ADC SL DA, the last instruction of both). No test behind MOD,
 * a minus sign, ABS, SHIFT, ** or an INTEGER4 *, / and MOD (the library routine; only its
 * error exit stands behind it, as it does without a handler), and none behind the
 * statements of the handler itself. The handler is in force from its ENDON to the end of the
 * routine, and in the body of a handler that comes later (a ROUTINEERROR handler after it).
 * WHY: tests/oracle100 OV1 to OVG, OVD, OVE, OVF, OVH to OVQ (docs/be-nd100/handler-
 * patterns.md 1.8; measurements/on-overflow-nd100-2026-10-19.md): the handler runs when
 * the test says so and the statement goes on with what the handler left in A (OV1 prints
 * 1000 for g). A handler out of reach of JPL (OVH, 70 statements on) is JPL I through a
 * word of the list, as for a call.
 * LIMIT: the test is written behind the LAST instruction of the operator, so only for the
 * forms that were measured: ADD, SUB, MPY, AAA, SHA (a product), RDIV ST, and RADD ADC SL
 * DA. Any other last instruction (RADD SA DA, COPY AD1, an element form not measured, a
 * division by a power of two) refuses the unit by name: nothing is written that was not
 * measured. Called from eval and long_work for ADD, SUB, MUL, DIV and MOD.
 */
static void ovf_test(emitter *em, int div)
{
    item *it;
    if (div)
    {
        insn(em, ".word 0175230"); /* BSKP ONE SSZ */
    }
    insn(em, ".word 0175040"); /* BSKP ZRO SSQ; pk_is_skip keeps it with the jump */
    it = new_item(em, IT_JUMP);
    it->n = em->ovf_force - 1;
    it->call = 1;
}

static void ovf_after(emitter *em, const ir_expr *e, int wide)
{
    const item *last;
    if (em->why || !em->ovf_force || e->kind == IRX_MOD)
    {
        return;
    }
    if (em->nitems == 0)
    {
        return;
    }
    last = &em->items[em->nitems - 1];
    if (wide)
    {
        /* INTEGER4: the sum and the difference end in RADD ADC SL DA; the product,
         * quotient and remainder end in the call of the library and its error exit */
        if (e->kind == IRX_ADD || e->kind == IRX_SUB)
        {
            if (last->kind == IT_INSN && strcmp(last->op, "radd adc sl da") == 0)
            {
                ovf_test(em, 0);
                return;
            }
        }
        else if (last->kind == IT_JUMP || (last->kind == IT_REF && starts(last->op, "jpl")))
        {
            return;
        }
        refuse(em, "an INTEGER4 operator of this form under ON OVERFLOW (not measured)");
        return;
    }
    if ((last->kind == IT_INSN || last->kind == IT_REF) &&
        (starts(last->op, "add") || starts(last->op, "sub") || starts(last->op, "mpy") ||
         starts(last->op, "aaa") || (e->kind == IRX_MUL && starts(last->op, "sha"))))
    {
        ovf_test(em, 0);
        return;
    }
    if (e->kind == IRX_DIV && last->kind == IT_INSN && strcmp(last->op, "rdiv st") == 0)
    {
        ovf_test(em, 1);
        return;
    }
    refuse(em, "an operator of this form under ON OVERFLOW (not measured; BUGS.md nd100 D31)");
}

/* ---- the handler ------------------------------------------------------------------------ */

/*
 * RULE: behind the jump round a handler nothing is known of any register - not A, T, X
 * or the data-element last set to 0.
 * WHY: tests/oracle100 HN4. "p =: g ; ON ... ENDON ; g + 1 =: h" loads g again behind the
 * handler (listing 513-514, 525: LDA I g) where the same two statements without the ON
 * have AAA 1 and no load; "wr(g) ; ON ... ENDON ; mayfail(3)" loads X again (621, 635: LDX
 * ,B -176); "0 =: g ; ON ... ENDON ; g =: h" is LDA I g ; STA I h, no STZ (573, 604); T is
 * forgotten at every label anyway (541-556).
 * LIMIT: the label behind a handler has ONE way in, this jump; the memory is made empty
 * for that way, and regs_label then joins nothing else.
 * Returns 1 if s was the jump round a handler and was written.
 */
static int on_jump_round(emitter *em, const ir_stmt *s)
{
    if (s->next == NULL || s->next->kind != IRS_SUB_ENTRY || s->next->e == NULL)
    {
        return 0;
    }
    jump(em, s->label);
    regs_dead(em);
    if (!regs_labels(em, s->label))
    {
        return 1; /* out of memory: the unit is refused */
    }
    em->lab_a[s->label] = NULL;
    em->lab_x[s->label] = 0;
    return 1;
}

/*
 * The entry of a handler (IRS_SUB_ENTRY with the place of ERRCODE in `e`).
 * RULE: COPY SL DX ; STX ,B d ; STA ,B -173 - and behind it A is known to hold ERRCODE and
 * nothing else is known.
 * WHY: HN1 504-506, and every handler of HN2 to HN7; "ERRCODE =: h" as the first
 * statement is STA I h with no load (HN3 515-516), "ERRCODE + 1 =: h" AAA 1 ; STA I h (HN4
 * 661-663); a call as the first statement loads X (HN4 710-711: SAA 2 ; LDX ,B -176). An
 * empty handler is the three lines and its JMP I (HN3 613-616).
 * LIMIT: the handler's word is the one the front end names (`slot`), at the place this
 * back end gave it when the statement came: the first single word free at the ON
 * (on_take). The label of the
 * entry is reached by JPL only and never joined with anything (regs_label is not called
 * for it).
 */
static void on_entry(emitter *em, const ir_stmt *s)
{
    int d;
    if (em->on_depth)
    {
        refuse(em, "ON ... ENDON inside another ON ... ENDON");
        return;
    }
    if (s->e->kind != IRX_LOCAL || s->e->size != 2 || s->e->value != 2 * (128 + (B_FIRST - 1)))
    {
        refuse(em, "a handler whose error value does not go into ERRCODE, word 5 of the "
                   "stack element");
        return;
    }
    d = frame_at(em, (int64_t)s->slot); /* where on_take put the handler's word */
    if (em->why)
    {
        return;
    }
    if (em->pend_a != NULL || em->pend_x != NULL)
    {
        pair_hook(em, NULL); /* emit100_pair.inc: nothing waits over a label */
    }
    new_item(em, IT_LABEL)->n = s->label;
    em->dead = 0; /* reached, by the JPL behind a call */
    insn(em, "copy sl dx");
    insn(em, "stx ,b %d", d);
    insn(em, "sta ,b %d", B_FIRST - 1); /* regs_insn: A is now known to hold ERRCODE */
    em->on_depth = s->label + 1;
    em->on_assert = s->handler == 1; /* ir.h: 1 for an ON ASSERTFALSE handler */
    em->on_ovf = s->handler == 2;    /* 2 for an ON OVERFLOW handler */
}

/*
 * FOR OVER A LIST OF VALUES (lower.c, for_over_list: the values stored and the body called
 * one by one, a jump round the body, the body as a local subroutine).
 * RULE, each line from real PLANC-100 F (tests/oracle100 EZA, EZB, EZC, EZ7): for every
 * value of the list the store into the control variable, then JPL to the body ("SAA 1 ;
 * STA ,B -171 ; JPL * 10", "LDA ,B -172 ; STA ,B -171 ; JPL * 2"); behind the last JMP
 * past the body; the body is COPY SL DX ; STX ,B d, its statements, JMP I ,B d. d is one
 * word, the first free one at the FOR (on_take). A call in the body has JPL I (5ERET
 * behind it as anywhere in the routine (EZ7 516).
 * The same in the main program (EZD: i a local of main, d the word behind it), with an
 * INTEGER of the module as the control variable (EZE: SAA 1 ; STA I i ; JPL), with an
 * INTEGER of the module or a local plus a constant as a list item (EZF: LDA I x ; STA ,B
 * -171 ; JPL and LDA ,B -172 ; AAA 1 ; STA ,B -171 ; JPL), and one FOR over a list in the
 * body of another (EZH: the inner one all inside the outer body, its word d the next free
 * one, -166 behind the outer -167; the inner JMP I ,B -166 straight before the outer JMP I
 * ,B -167).
 * A range in the list is a loop of its own round the JPL (EZG: "SAA 3 ; STA ,B -171 ; LDT
 * ,B -172 ; SKP DT GRE SA ; JMP after ; top: JPL body ; LDX ,B -171 ; COPY AD1 SX DA ; STA
 * ,B -171 ; LDT ,B -172 ; SKP DX EQL ST ; JMP top ; after:"), the code of a FOR over a range
 * with the JPL as its body; first (EZI, two constants, a value behind), two of them (EZJ,
 * an INTEGER of the module as control variable), behind a value with a local as the low
 * end (EZK, the range empty), an INTEGER of the module as the low end and a high end worked
 * out into a word of the frame (EZO "m:n+1", EZP "2:m-1"). A value that waits inside the body
 * takes the first free word behind the body's return word (EZM, on_wait_check).
 * Also built (BUGS.md nd100 D2, 2026-12-13): a high end an INTEGER of the module alone
 * (EZQ, EZT), the sum of two such words (EZU) or a call with no parameters (EYB); items one
 * of those plus, minus or times a constant or another of them (EZR, EZS, EYE); the control
 * variable as its own item, no store (EYD, EYF, EYG; for_self_item in emit100.c); a FOR over
 * a list in a routine inside a routine (EYC) and a handler in its body (EYH, EYL); a high
 * end that is a product of two such words (EXA, EXB) or a call with constant or 16-bit local
 * or parameter arguments (EXC, EXD).
 * LIMIT, each refused by name: a low end other than a constant, a 16-bit local or parameter
 * or an INTEGER of the module; a high end or an item of another worked-out form (a call
 * with other arguments, a 32-bit value); a set, a control variable that is not a 16-bit local,
 * parameter or INTEGER of the module, a FOR over a list in a handler (not measured).
 */
/* A 16-bit constant, local or parameter, or INTEGER of the module: the operands the
 * measured worked-out items and range ends of a FOR over a list are made of. */
static int for_simple_word(const emitter *em, const ir_expr *x)
{
    return x != NULL && x->size == 2 &&
           (x->kind == IRX_CONST || x->kind == IRX_LOCAL || is_global(em, x));
}

/* A call as the high end of a range in a FOR over a list: no parameters (EYB), or 16-bit
 * value parameters each a constant or a 16-bit local or parameter (EXC f(2), EXD f(n)).
 * An INTEGER of the module, a worked-out argument or another kind of parameter as an
 * argument was not measured. */
static int for_call_args_ok(const emitter *em, const ir_expr *call)
{
    int i;
    (void)em;
    for (i = 0; i < call->nargs; i++)
    {
        const ir_expr *x = call->args[i].e;
        if (call->args[i].mode != IRA_VALUE || call->args[i].size != 2 || x == NULL ||
            x->size != 2 || x->real ||
            (x->kind != IRX_CONST &&
             (x->kind != IRX_LOCAL || x->addr_slot || x->in_record || x->shape != 0)))
        {
            return 0;
        }
    }
    return 1;
}

static int for_value_ok(const emitter *em, const ir_stmt *call)
{
    const ir_stmt *t;
    const ir_stmt *before = NULL;
    const ir_stmt *back1 = NULL; /* the statement in front of `before` */
    const ir_stmt *back2 = NULL; /* and the one in front of that */
    const ir_stmt *back3 = NULL; /* and the one in front of that */
    const ir_expr *st;
    for (t = em->rt->body; t != NULL && t != call; t = t->next)
    {
        back3 = back2;
        back2 = back1;
        back1 = before;
        before = t;
    }
    if (t == NULL || before == NULL)
    {
        return 0;
    }
    /* FOR over a set of an enumeration (lower.c, for_round_body): the call stands behind the
     * IN test of the control variable, a 16-bit data-element, in a set data-element of the
     * module: ... SHA ZIN SHR 17 ; JAZ * 2 ; JPL body (tutorial T1306) */
    if (before->kind == IRS_JUMP_UNLESS && before->e != NULL && before->e->kind == IRX_BIT &&
        before->e->a != NULL && before->e->a->kind == IRX_VAR && before->e->b != NULL &&
        before->e->b->size == 2 &&
        (before->e->b->kind == IRX_LOCAL || is_global(em, before->e->b)))
    {
        return 1;
    }
    if (before->kind == IRS_LABEL)
    {
        /* a range in the list (EZG, EZI, EZJ, EZK): the call is the whole body of the loop
         * of the range, between its top label and the step (lower.c, for_round_body); the
         * start store, the first test and the step are those of a FOR over a range. Measured
         * bounds: a constant or a 16-bit local or parameter at each end; anything else is
         * refused (not measured). */
        const ir_stmt *start = back1 != NULL && back1->kind == IRS_JUMP_IF ? back2 : back1;
        const ir_stmt *step = call->next;
        /* a high end that is worked out goes into a word of the frame behind the start
         * store, in front of the first test (EZO "m:n+1": LDA I m ; STA ,B -171 ; LDA ,B
         * -172 ; AAA 1 ; STA ,B -170; EZP "2:m-1" the same with -172) - the code of a FOR
         * over a range; the start store is the one in front of it */
        if (start == back2 && start != NULL && start->kind == IRS_EVAL && start->e != NULL &&
            start->e->kind == IRX_STORE && step != NULL && step->e2 != NULL &&
            step->e2->kind == IRX_LOCAL && start->e->b != NULL &&
            start->e->b->kind == IRX_LOCAL && start->e->b->value == step->e2->value)
        {
            /* measured: a local or an INTEGER of the module plus or minus a constant (EZO
             * n+1, EZP m-1); any other worked-out end (a call, a product) is refused */
            const ir_expr *hi = start->e->a;
            /* and plus another of them (EZU m+k: LDA I m ; ADD I k ; STA ,B -172 ; COPY SA
             * DT, the low end loaded again behind it) */
            /* or a call of a routine with no in-value and no parameters (EYB 1:f: JPL I f ;
             * JPL I (5ERET ; STA ,B -172 ; COPY SA DT, the low end loaded again) */
            /* or such a call with 16-bit parameters each a constant or a 16-bit local or
             * parameter (EXC 1:f(2) in main, EXD 1:f(n) in a routine) */
            if (hi != NULL && hi->size == 2 && hi->kind == IRX_CALL && hi->callee != NULL &&
                hi->a == NULL && for_call_args_ok(em, hi))
            {
                hi = NULL; /* measured; the checks of the step below still apply */
            }
            /* or a product of two of them (EXA m*k of the module, EXB n*2 a parameter
             * times a constant) */
            else if (hi == NULL || hi->size != 2 ||
                (hi->kind != IRX_ADD && hi->kind != IRX_SUB && hi->kind != IRX_MUL) ||
                !for_simple_word(em, hi->a) || !for_simple_word(em, hi->b) ||
                hi->a->kind == IRX_CONST || (hi->b->kind != IRX_CONST && hi->kind == IRX_SUB))
            {
                return 0;
            }
            start = back3;
        }
        if (step == NULL || step->kind != IRS_LOOP_UP || step->label != before->label ||
            step->e == NULL || step->e2 == NULL || step->e->size != 2 ||
            !(step->e->kind == IRX_LOCAL || is_global(em, step->e)) || step->e2->size != 2 ||
            /* the high end an INTEGER of the module alone: LDT I m in each test (EZQ, EZT) */
            !(step->e2->kind == IRX_CONST || step->e2->kind == IRX_LOCAL ||
              is_global(em, step->e2)) ||
            start == NULL ||
            start->kind != IRS_EVAL || start->e == NULL || start->e->kind != IRX_STORE ||
            start->e->a == NULL || start->e->a->size != 2)
        {
            return 0;
        }
        /* the low end an INTEGER of the module: LDA I m ; STA ,B -171 (EZO 471-472) */
        return start->e->a->kind == IRX_CONST || start->e->a->kind == IRX_LOCAL ||
               is_global(em, start->e->a);
    }
    if (before->kind != IRS_EVAL || before->e == NULL)
    {
        return 0;
    }
    st = before->e;
    if (st->kind != IRX_STORE || st->b == NULL || st->a == NULL ||
        !(st->b->kind == IRX_LOCAL || is_global(em, st->b)) || st->b->size != 2 ||
        st->a->size != 2)
    {
        return 0;
    }
    /* EZA a constant and a local; EZF an INTEGER of the module and a local plus a constant;
     * EZR an INTEGER of the module plus a constant (LDA I x ; AAA 2) and a parameter minus
     * one (LDA ,B -172 ; AAA -1); EZS a parameter times a constant (LDA ,B -172 ; MPY to
     * the constant's word); EYE two INTEGERs of the module multiplied and subtracted
     * (MPY I m, the other still in A; LDA I k ; SUB I m). Other worked-out items are
     * refused (not measured). */
    if (st->a->kind == IRX_CONST || st->a->kind == IRX_LOCAL || is_global(em, st->a))
    {
        return 1;
    }
    return (st->a->kind == IRX_ADD || st->a->kind == IRX_SUB || st->a->kind == IRX_MUL) &&
           st->a->a != NULL && st->a->a->kind != IRX_CONST && for_simple_word(em, st->a->a) &&
           for_simple_word(em, st->a->b);
}

static void for_entry(emitter *em, const ir_stmt *s)
{
    int d;
    if (em->on_depth)
    {
        refuse(em, "a FOR over a list of values in a handler (not measured)");
        return;
    }
    d = frame_at(em, (int64_t)s->slot); /* where on_take put the word */
    if (em->why)
    {
        return;
    }
    if (em->pend_a != NULL || em->pend_x != NULL)
    {
        pair_hook(em, NULL); /* emit100_pair.inc: nothing waits over a label */
    }
    new_item(em, IT_LABEL)->n = s->label; /* reached by the JPL of each value only */
    em->dead = 0;
    insn(em, "copy sl dx");
    insn(em, "stx ,b %d", d);
    em->for_list++; /* one more body open (EZH: two) */
}

/* A statement of a local subroutine: those of a handler and of a FOR over a list. */
static void on_statement(emitter *em, const ir_stmt *s)
{
    item *it;
    switch (s->kind)
    {
    case IRS_SUB_ENTRY:
        if (s->e == NULL)
        {
            for_entry(em, s);
            return;
        }
        /* ON ... ENDON in the body of a FOR over a list: the ordinary handler, its word
         * the next free one behind the body's word (EYH 514-522: COPY SL DX ; STX ,B -167
         * behind the body's STX ,B -170) */
        on_entry(em, s);
        return;
    case IRS_SUB_CALL:
        /* a value of a FOR over a list: JPL to the body, which comes back to the word
         * behind it (EZA 466, 471, 474) */
        if (em->on_depth || !for_value_ok(em, s))
        {
            refuse(em, "a FOR over a list with an item that is not a constant or a 16-bit "
                       "data-element of the frame, a range with ends of a form that was not "
                       "measured (BUGS.md nd100 D2), or a control variable that is not a "
                       "16-bit local (not measured)");
            return;
        }
        if (em->pend_a != NULL || em->pend_x != NULL || em->pend_t)
        {
            pair_hook(em, NULL); /* emit100_pair.inc: nothing waits over a call */
        }
        it = new_item(em, IT_JUMP); /* new_item: every register is forgotten */
        it->n = s->label;
        it->call = 1;
        return;
    case IRS_SUB_RETURN:
        if (em->for_list && s->e == NULL && !em->on_depth)
        {
            /* the end of the body: JMP I ,B d (EZA 503, EZB 503 and 522); the ENDON of a
             * handler inside the body is the one below (EYH) */
            insn(em, "jmp i ,b %d", frame_at(em, (int64_t)s->slot));
            regs_dead(em);
            return;
        }
        /* ENDON: JMP I ,B d, back to the word behind the call that failed (HN1 514). What
         * follows is reached through a label only. */
        if (!em->on_depth || s->e != NULL)
        {
            refuse(em, "a routine inside a routine or a FOR over a list of values");
            return;
        }
        insn(em, "jmp i ,b %d", frame_at(em, (int64_t)s->slot));
        regs_dead(em);
        return;
    case IRS_SUB_END:
        if (em->for_list && !em->on_depth)
        {
            em->for_list--;
            return;
        }
        /* from here on this handler is the one in force (the head of this file) */
        if (!em->on_depth)
        {
            refuse(em, "a routine inside a routine or a FOR over a list of values");
            return;
        }
        if (em->on_assert)
        {
            em->assert_force = em->on_depth; /* an ASSERT calls it; no call does */
        }
        else if (em->on_ovf)
        {
            em->ovf_force = em->on_depth; /* the operators call it (ovf_after) */
        }
        else
        {
            em->on_force = em->on_depth;
        }
        em->on_depth = 0;
        em->on_assert = 0;
        em->on_ovf = 0;
        return;
    default:
        refuse(em, "a routine inside a routine or a FOR over a list of values");
    }
}
