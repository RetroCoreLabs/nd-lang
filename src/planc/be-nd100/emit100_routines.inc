/*
 * emit100_routines.inc - routines, parameters, locals and calls for the ND-100. Part of
 * emit100.c (included there; it uses that file's items, lists and eval()).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100/BE01, BE02, BE04, N100E, N100F, N100G
 * and N100H (run tools/oracle/run-probes100.sh on a probe; the listing is
 * oracle-out/nd100/NAME/NAME.CODE). "E 1104" below is the line with address 1104 of
 * N100E.CODE, "F 643" of N100F.CODE, "H 546" of N100H.CODE, "BE01 572" of BE01.CODE, and
 * so on. The catalogue with the listing lines is docs/be-nd100/routine-patterns.md.
 *
 * THE STACK ELEMENT (the frame). B points 200B words past its start; word w of the
 * element is "B - 200B + w". Words 0..5 are LINK, PREVB, FREES, EOS, SYS, ERRCODE (RM
 * 12199-12208). From word 6 on: the parameters, one word for the in-value and/or the
 * out-value, the locals - that order is laid out by the front end (src/planc/fe/lower.c, "THE
 * FRAME PER MACHINE"), which gives byte offsets from the start of the element - and then
 * the words this back end takes for values that wait (temp_get in emit100.c).
 *
 * WHAT A ROUTINE LOOKS LIKE (BE01 460-471):
 *     COPY AD1 SL DX          the entry point
 *     JPL I (5ENTR
 *     n                       the number of words after the head that the routine uses
 *     [STA ,B in]             a routine with an in-value: A into its word
 *     ...
 *     JPL I (5LEAV            RETURN and ENDROUTINE; an out-value is in A
 *     JPL I (5ERET            ERRETURN; the error value is in A
 * then its address words and, after those, its texts. The routines stand in the order of
 * the source, straight after the data; the eight zero words stand only in front of the
 * main program (BE01 616).
 *
 * 32-BIT VALUES as parameter, in-value, out-value and local are two words and go
 * through the pair A,D: emit100_long.inc; the places are marked in call_routine,
 * routine_return and emit_routine below.
 *
 * WHAT IS NOT COVERED, and refused with a message (array and BYTES parameters are
 * written by desc_arg in emit100_data.inc, record parameters and record values as one
 * word, their address: emit100_rec.inc): a 32-bit WRITE parameter that is an element
 * or a record component (BUGS.md nd100 D20);
 * STANDARD,
 * EXPORT, IMPORT; INISTACK in a routine that is not the main program; routines inside
 * routines; ON handlers; calls through routine pointers.
 *
 * WHAT IS REMEMBERED (BUGS.md nd100 D1, closed): the real compiler remembers what A, T
 * and X hold from one statement to the next and leaves loads out. That is the register
 * memory of emit100_regs.inc, which knows the words of the frame (frame_var) and X
 * (regs_x); this file only asks it (need_x) and never keeps a state of its own.
 */

/* ---- places in the frame ---------------------------------------------------------- */

/* A one-word parameter, in-value word or local of the routine, the whole of it. A
 * BOOLEAN is one (tests/oracle100 DB4, listing 511-513: "@ AND f =: loc" is STA ,B -171 ;
 * AND ,B -172 ; STA ,B -170; emit100_data.inc). */
static int is_local(const emitter *em, const ir_expr *e)
{
    (void)em;
    return e->kind == IRX_LOCAL && e->size == 2;
}

/* The B displacement of a byte offset of the frame: word w is B - 200B + w (BE01 r3: the
 * parameters at offsets 12, 14, 16 are ,B -172B, -171B, -170B). */
static int frame_at(emitter *em, int64_t offset)
{
    int d = frame_peek(em, offset);
    /* ERRCODE, word 5 of the head, is read like a local inside a handler: "ERRCODE =: h"
     * is LDA ,B -173 ; STA I h (tests/oracle100 HN1, listing 512-513; emit100_on.inc). No
     * other word of the head is a place of the intermediate form. A word the front end
     * made lies where this back end put it (frame_peek in emit100.c). */
    if (d == FRAME_NONE)
    {
        refuse(em, "a place in the frame that the B register does not reach (more than 250 "
                   "words of parameters and locals), or a word the front end made that no "
                   "statement has made yet");
        return B_FIRST;
    }
    return d;
}

/* op on a one-word place: a data-element of the module through its address word ("LDA I *
 * n", PT 2), a place of the frame with "LDA ,B d" (BE01 604). op is lda, sta, stz, add,
 * sub, mpy, ldt or ldx. */
static void place_op(emitter *em, const char *op, const ir_expr *x)
{
    char opi[36];
    if (is_local(em, x))
    {
        insn(em, "%s ,b %d", op, frame_at(em, x->value));
        return;
    }
    if (!is_global(em, x))
    {
        refuse(em, "this kind of data-element (imported, or a part of one)");
        return;
    }
    check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
    ref(em, opi, address_of_x(em, x));
}

static int is_place(const emitter *em, const ir_expr *e)
{
    return is_global(em, e) || is_local(em, e);
}

/* ---- X and FREES ------------------------------------------------------------------ */

/*
 * X := FREES before the first word of a new stack element is written, and not again while
 * X still holds it.
 * Why: the caller writes the parameters straight into the place where the callee's stack
 * element will be, which is where FREES points ("LDX ,B -176 ; STA ,X 6", BE01 570-571);
 * the second and third parameter of the same call follow with no LDX (BE01 674-702).
 * After a call X is loaded again (BE01 1127-1131), so a call forgets it.
 * X is kept across statements (BE02 615-621: the OUTPUT after "rw(g)" has no LDX): x_frees
 * belongs to the register memory (emit100_regs.inc, regs_x), which sets it at the LDX and
 * clears it at a call, a store into FREES and everything it does not know.
 * Limit: anything new that changes X or FREES must go through insn() / ref(), or set
 * x_frees to 0 itself.
 */
static void need_x(emitter *em)
{
    if (em->x_frees)
    {
        return;
    }
    /* RULE: when A is known to hold FREES, X is loaded from A: COPY SA DX (146157B).
     * WHY: "OUTPUT(1,'I6',r1(0))" is ... COPY SX DA ; AAA 12 ; STA ,B -176 ; COPY SA DX ;
     * STZ ,X 6 (PE2 1115-1121): A was stored into FREES and nothing changed it since.
     * With a value loaded in between it is LDX ,B -176 (BE01 754-760).
     * LIMIT: a_var names FREES only straight after its store or load (emit100_regs.inc,
     * frame_var and regs_insn), so X gets the value LDX would load. */
    if (em->a_var != NULL && em->a_var == frame_var(em, B_FREES))
    {
        insn(em, "copy sa dx");
    }
    else
    {
        insn(em, "ldx ,b %d", B_FREES); /* regs_insn: X is now known to hold FREES */
    }
}

/*
 * FREES := FREES + n: room is kept for the words of a new stack element that are already
 * written while a call inside one of its arguments builds an element of its own.
 * Why: the inner call writes at FREES too. Measured (BE01 754-756 and 767-771, E 1533-1546):
 *     COPY SX DA ; AAA n ; STA ,B -176        before the inner call (X holds FREES)
 *     LDA ,B -176 ; AAA -n ; STA ,B -176      after it (X is lost in the call)
 * and with X still holding FREES after the call, because a WRITE parameter was copied
 * back through it, "COPY SX DA ; AAA -n ; STA ,B -176" (F 1141-1143); and with nothing
 * written yet, so that X was never loaded, "LDA ,B -176 ; AAA 7 ; STA ,B -176" before the
 * inner call (H 565-567: "wv(h, one(3))", h a WRITE parameter). So "A := FREES" comes
 * from X when X holds it and from the frame when not.
 * n is the X index of the argument that the inner call stands in: 7 for the second
 * parameter (E 1534), 10B for the third also when the second is a WRITE parameter and
 * nothing was written for it (F 643), 12B for the number of OUTPUT (BE01 755). For the
 * first argument (index 6) FREES is not moved (BE01 1106-1114, H 1060-1074).
 * After it X no longer holds FREES.
 */
static void frees_add(emitter *em, int n)
{
    /* RULE: no load of FREES when A is known to hold it - behind the "STA ,B -176" of the
     * restore after a call.
     * WHY: "f(a(buf)) = g(b(nm))" is ... LDA ,B -176 ; AAA -11 ; STA ,B -176 ; AAA 11 ;
     * STA ,B -176 before the next call's arguments (the chat test program CHATTST, real
     * object at 15424-15427; BUGS.md nd100 D37).
     * LIMIT: a_var names the word of FREES only straight behind a store into it
     * (regs_insn). */
    if (em->a_var != NULL && em->a_var == frame_var(em, B_FREES))
    {
        /* A holds FREES: nothing to load */
    }
    else if (em->x_frees)
    {
        insn(em, "copy sx da");
    }
    else
    {
        insn(em, "lda ,b %d", B_FREES);
    }
    insn(em, "aaa %d", n);
    insn(em, "sta ,b %d", B_FREES);
    em->x_frees = 0;
}

/* The word that holds the entry address of a routine of this module ("LR 461"). */
static int routine_word(emitter *em, const ir_routine *rt)
{
    char w[28];
    /* an imported routine: its name, a REF group at the word - "addone(gw) =: k" is ...
     * JPL I * with REF ADDONE there (tests/oracle100 MA1, listing 535 and 675;
     * emit100_mod.inc) */
    if (rt->external && rt->library && rt->alias != NULL)
    {
        /* a routine of PLANC-1BANK the front end calls by itself: its symbol, a REF
         * group at the word ("REF 5OPFI", "REF 5CLFI": tests/oracle100 FO2, real
         * object 521 and 612) */
        return library(em, rt->alias);
    }
    if (rt->external)
    {
        char nm[MOD_NAME_MAX + 2];
        if (mod_name(em, rt->name, rt->alias, nm) == NULL)
        {
            return content_of(em, "0", NULL); /* refused: the text is never written */
        }
        if (mod_same_before(em, rt) > 0)
        {
            /* a second imported routine alike in seven characters: a word of its own with
             * the same REF (emit100_mod.inc mod_two_imported_routines; NS71, NS74). The
             * key 1000 + n is no equivalence number (those are 1 to 255). */
            return content_of_name(em, nm, 1000 + mod_same_before(em, rt));
        }
        return content_of(em, nm, NULL);
    }
    check_fit(em, snprintf(w, sizeof w, "Lr%d", (int)(rt - em->unit->routines)), sizeof w);
    return content_of(em, w, NULL);
}

/* ---- a call ----------------------------------------------------------------------- */

/*
 * A call of a routine of this module. The out-value, if the routine has one, is in A
 * afterwards. `used`: 0 for a call that is a statement of its own - its out-value is not
 * wanted.
 *
 * The order, each step measured:
 *  1. If the call stands inside an argument of another call, and that argument is not
 *     the first one: FREES is moved past the words in front of it (frees_add).
 *  2. The in-value. One that is more than a constant or a data-element is worked out
 *     FIRST and, if arguments are written after it, waits in a word of the frame
 *     (E 1171-1177: "(n + 1) inv(n)" is LDA n ; AAA 1 ; STA ,B -170 ; LDA n ; LDX ;
 *     STA ,X 6 ; LDA ,B -170 ; JPL). A constant or a data-element is loaded LAST
 *     (BE01 1020-1045: "5 addto(6)" is SAA 6 ; LDX ; STA ,X 6 ; SAA 5 ; JPL;
 *     E 1122-1127: "g inv(h + 1)" loads g after the argument).
 *  3. The arguments in the order written. Parameter k of the callee is word 6 + k of
 *     the new element: value into A, "LDX ,B -176" if X does not hold FREES, "STA ,X
 *     6+k" (BE01 566-571). The constant 0 is "STZ ,X 6+k" with nothing loaded (BE04
 *     532-533, E 1662-1666). For a WRITE parameter nothing is written; for READ WRITE
 *     the value is written like any other (BE02 633-635).
 *  4. "JPL I *n" through a word with the entry address (BE02 535: rrw is 37 words
 *     back and is still called through a word). A routine that calls ITSELF: "JPL *d"
 *     straight to its entry when that is in reach (BE01 572), through a word when not
 *     (E 1047 with "LR 614" at 1053).
 *  5. "JPL I (5ERET". The callee's normal exit skips this word; its error exit runs it
 *     and so leaves this routine through ITS error exit (RM 12268; BE04: an ERRETURN
 *     with no handler goes up to the runtime, which ends the program).
 *  6. WRITE and READ WRITE parameters are copied back: "LDX ,B -176 ; LDA ,X 6+k ;
 *     STA place" for each (BE02 615-617, 667-673). An out-value is put into a word of
 *     the frame first (BE02 725-732: STA ,B -171 ... LDA ,B -171) - also when the
 *     call is a statement of its own and nobody wants the value; it is then not
 *     loaded again (H 544-551: "both(g)" is JPL ; JPL ; STA ,B -171 ; LDX ; LDA ,X 6 ;
 *     STA I g, and the next statement follows).
 *  7. FREES is moved back if step 1 moved it; the out-value waits in a word of the
 *     frame meanwhile (BE01 766-772). After a copy-back the move comes after it
 *     (N100F 1133-1144).
 *
 * Limits: one-word values only. ON ROUTINEERROR handlers are refused (the word after the
 * call would be a jump to the handler, RM 12268 - not measured).
 */

static void call_standard(emitter *em, const ir_expr *e, int used);

/* One argument of a call of a STANDARD routine: its address (or the address of a word that
 * holds the value) into the word of the new stack element. Returns 0 when it was refused. */
static int std_arg_one(emitter *em, const ir_arg *a)
{
    int32_t v;

    const ir_expr *x = a->e;
    int k = (int)(a->offset / 2u);
    if (a->mode != IRA_REF || x == NULL || a->offset % 2u != 0 || k < X_PARAM || k > 126)
    {
        refuse(em, "this kind of argument of a STANDARD routine (an array, BUGS.md nd100 "
                   "D2)");
        return 0;
    }
    if (x->kind == IRX_ADDR_ARR || x->kind == IRX_DESC)
    {
        /* an array or BYTES: the three words of its descriptor, as for any routine
             * (desc_arg, emit100_data.inc); the callee reads the first one, and the next
             * argument is written over the second (NSM, NSN, NSO) */
        desc_arg(em, x, k);
    }
    else if (x->kind == IRX_ADDR && rec_is_address(x, 1))
    {
        /* a record: its address (NSL, NSQ) */
        rec_addr_eval(em, x);
        need_x(em);
        insn(em, "sta ,x %d", k);
    }
    else if (is_const(x, &v))
    {
        if (v < -32768 || v > 65535 || x->size != 2)
        {
            refuse(em, "a 32-bit constant as an argument of a STANDARD routine");
            return 0;
        }
        mon_const(em, v);
        mon_word(em, k);
    }
    else if (x->kind == IRX_VAR || x->kind == IRX_LOCAL || x->kind == IRX_ELEM || x->kind == IRX_AT)
    {
        /* a place: its address, by the code of ADDR (emit100_rec.inc) */
        if (x->kind == IRX_AT)
        {
            /* the word of the frame holds the address already (a parameter of a
                 * STANDARD routine passed on, NS9) */
            rec_addr_eval(em, x->a);
        }
        else
        {
            ir_expr addr;
            memset(&addr, 0, sizeof addr);
            addr.kind = IRX_ADDR;
            addr.size = 4;
            addr.a = (ir_expr *)x; /* only read */
            rec_addr_eval(em, &addr);
        }
        need_x(em);
        insn(em, "sta ,x %d", k);
    }
    else if (x->kind == IRX_CALL && x->callee != NULL && x->callee->standard &&
             x->callee->out_size == 2 && k > X_PARAM)
    {
        /* a STANDARD call in a later argument: its value waits in a word of the frame
             * while FREES goes back, and that word is the argument - no load (NSY 541-550) */
        int t;
        em->block_at = k;
        em->std_depth++;
        call_standard(em, x, 2);
        em->std_depth--;
        em->block_at = 0;
        t = em->call_kept;
        em->call_kept = 0;
        insn(em, "copy sb da");
        insn(em, "aaa %d", t);
        need_x(em);
        insn(em, "sta ,x %d", k);
    }
    else if (x->size == 2 && !has_store(x))
    {
        em->block_at = k;
        em->std_depth++;
        eval(em, x);
        em->std_depth--;
        em->block_at = 0;
        mon_word(em, k);
    }
    else
    {
        refuse(em, "this kind of argument of a STANDARD routine (a store or a call in "
                   "it, BUGS.md nd100 D2)");
        return 0;
    }
    return 1;
}

/*
 * A call of a STANDARD routine (probes NS1 to NSL; docs/be-nd100/routine-patterns.md 13).
 * Every argument goes into the new stack element as an ADDRESS, one word each:
 *     a data-element of the module   LDA * (its address word) [; AAA n] ; STA ,X k
 *     a word of the frame            COPY SB DA ; AAA d ; STA ,X k          (NS4, NS5)
 *     a parameter passed on          LDA ,B d ; STA ,X k                    (NS9)
 *     a constant or a value          its value into a word of the frame, then the address
 *                                    of that word                          (NS1, NS6)
 * (the same words as a MONITOR_CALL parameter, mon_word / rec_addr_eval), then
 *     LDA ,B -176 ; AAA 6 ; SAT n ; LDX * (the routine) ; JPL I * (5CALL)
 * with n the number of parameters, and NO word behind the call. The out-value is in A.
 * LIMIT, refused by name: an in-value, a handler in force, a call inside a routine inside
 * a routine, a STANDARD call inside a later argument of another call, an array or a part
 * of an array, a value with a call in it behind the first argument.
 */
static void call_standard(emitter *em, const ir_expr *e, int used)
{
    const ir_routine *callee = e->callee;
    int ntstack_in = em->ntstack;
    int outer_at = em->block_at;
    int bump = 0;
    int save;
    int out_temp = 0;
    int i;

    if (used == 2)
    {
        em->call_kept = 0; /* set at the end if the value waits in a word of its own */
    }
    if (em->why)
    {
        return;
    }
    if (e->a != NULL || e->handler != 0 || e->leave_slot || em->sub != NULL || callee->in_size != 0)
    {
        refuse(em, "a call of a STANDARD routine with an in-value, with a handler in force or "
                   "inside a routine inside a routine (not measured, BUGS.md nd100 D2)");
        return;
    }
    /* A call inside a later argument of another call moves FREES past the words already
     * written, as any call does (frees_add; NSX, NSY: COPY SX DA ; AAA 7 ; STA ,B -176
     * before the arguments, LDA ,B -176 ; AAA -7 ; STA ,B -176 behind the call, the value
     * of an out-value waiting in a word of the frame meanwhile). */
    if (outer_at > X_PARAM)
    {
        bump = outer_at;
        frees_add(em, bump);
    }
    em->block_at = 0;
    for (i = 0; i < e->nargs && !em->why; i++)
    {
        const ir_arg *a = &e->args[i];
        if (!std_arg_one(em, a))
        {
            return;
        }
    }
    if (em->why)
    {
        return;
    }
    insn(em, "lda ,b %d", B_FREES);
    insn(em, "aaa %d", X_PARAM);
    insn(em, "sat %d", e->nargs);
    ref(em, "ldx", routine_word(em, callee));
    ref(em, "jpl i", library(em, "5CALL"));
    em->x_frees = 0;
    /* RULE: the words of an inner STANDARD call stay taken while the outer one is built.
     * WHY: NSH, st(sf(3), g): the 3 waits in -172 and the value of sf(3) in -171, not -172
     * again (real object 520-541). LIMIT: measured with one inner call; the words are
     * given back when the outermost call is done. */
    if (em->std_depth == 0)
    {
        while (em->ntstack > ntstack_in)
        {
            temp_put(em);
        }
    }
    /* the out-value waits in a word of the frame while FREES goes back (NSX 535-541) */
    save = callee->out_size != 0 && bump != 0;
    if (save)
    {
        out_temp = temp_get(em);
        insn(em, "sta ,b %d", out_temp);
    }
    if (bump)
    {
        frees_add(em, -bump);
    }
    if (save)
    {
        if (used == 1)
        {
            insn(em, "lda ,b %d", out_temp);
        }
        if (used == 2)
        {
            em->call_kept = out_temp; /* the caller takes the word and gives it back */
        }
        else
        {
            temp_put(em);
        }
    }
    em->block_at = outer_at;
}

/* What the steps of call_routine() hand to each other. */
typedef struct
{
    int outer_at; /* block_at when the call began */
    int bump;     /* the FREES that is moved round the call */
    int stored;   /* arguments written into the new stack element */
    int nback;    /* WRITE parameters to copy back */
    int last_back;
    int back_t[16];
    int nback_t;
    int in_temp;
    int in_waits;
    int in_last;
    int out_temp;
    int save; /* the out-value waits in a word while the parameters are copied back */
    int r8_kept[8]; /* the four words of a REAL8 argument worked out, given back after the call */
    int nr8;
} call_state;

/* The checks in front of a call; returns 1 when the call is done or refused.
 * Split out of call_routine(); the code is unchanged. */
static int call_prelim(emitter *em, const ir_expr *e, int used)
{
    const ir_routine *callee = e->callee;
    const ir_expr *in = e->a;
    int nested;

    if (callee == NULL)
    {
        refuse(em, "a call through a routine pointer");
        return 1;
    }
    /* A CALL THROUGH A ROUTINE POINTER (probes NP1, NP6; docs/be-nd100/routine-patterns.md
     * section 11): the arguments as for any routine, then X := the pointer and "JPL ,X 0",
     * and the word "JPL I (5ERET" behind it:
     *     IND(rp)(42)      SAA 52 ; LDX ,B -176 ; STA ,X 6 ; LDX I rp ; JPL ,X 0 ; JPL I (5ERET
     * LIMIT: a routine without an out-value. PLANC-100 F writes WRONG code where the value
     * of such a call is used: in "IND(fp)(21) =: g" the call is made after the statement
     * with whatever A holds, and the store takes the ARGUMENT (probes NP2, NP4, NP5, NP7
     * print 21, 22, 4 and 4 where the manual gives 42, 43, 8 and 7; BUGS.md nd100 D44). Ours
     * does not copy that and does not write another meaning: it is refused. */
    /* RULE: the value of a pointer call that is itself an argument of a call (OUTPUT is one)
     * is the ordinary call: the arguments, LDX ptr ; JPL ,X 0 ; JPL I (5ERET, the value in A.
     * WHY: PLANC-100 F gives the right value there: NP6 `IND(rp)(IND(fp)(5))` prints 10,
     * NV05 `setg(IND(fp)(4))` 8, NV04 `OUTPUT(1,'I7',IND(fp)(7))` 14, T1204 (measured
     * 2026-12-23, real objects in tests/nd100-golden).
     * LIMIT: only the whole argument; a pointer call inside a worked-out argument is not
     * measured and stays refused. */
    int as_arg = em->ptr_arg;
    em->ptr_arg = 0;
    if (e->b != NULL && e->nargs == 2 && em->ptr_two && used == 1)
    {
        as_arg = 1; /* two parameters in a store: the ordinary value (statement_incr_flag) */
        em->ptr_two = 0;
    }
    if (e->b != NULL && callee->out_size != 0 && !(e->arg_in_a && used == 0) &&
        !(as_arg && used == 1))
    {
        refuse(em, "the value of a call through a routine pointer (PLANC-100 F writes wrong "
                   "code for it, BUGS.md nd100 D44)");
        return 1;
    }
    if (e->b != NULL && (callee->standard || e->a != NULL || em->sub != NULL))
    {
        refuse(em, "a call through a routine pointer to a STANDARD routine, with an in-value "
                   "or inside a routine inside a routine (not measured, BUGS.md nd100 D2)");
        return 1;
    }
    if (callee->standard)
    {
        call_standard(em, e, used);
        return 1;
    }
    if (e->leave_slot && (em->sub == NULL || e->leave_slot != em->sub->sub_slot))
    {
        refuse(em, "a call inside a routine that is declared inside another one (BUGS.md "
                   "nd100 D2)");
        return 1;
    }
    /* A ROUTINE INSIDE A ROUTINE (probes NA1 to NAC, tests/oracle100; docs/be-nd100/
     * routine-patterns.md section 10): it has no stack element of its own. Its parameters
     * and its value word lie in the frame of the routine round it, so an argument is
     * written with "STA ,B d" and not through X, and a WRITE parameter is copied back with
     * "LDA ,B d". Everything else of the call is the ordinary one: the in-value last, the
     * call through an address word, "JPL I (5ERET" behind it, the out-value in A, and the
     * FREES that is moved while an argument that is a call stands behind a first one
     * (NAB: COPY SX DA ; AAA 7 ; STA ,B -176 round the call inside the second argument of
     * an ordinary routine). */
    nested = callee->outer != NULL;
    if (nested && callee->outer != em->rt)
    {
        refuse(em, "a call of a routine that is declared inside another routine than the "
                   "one that calls it (BUGS.md nd100 D2)");
        return 1;
    }
    /* a record in-value is its address, one word (emit100_rec.inc, rec_is_address) */
    /* 32-BIT VALUES (emit100_long.inc; docs/be-nd100/long-patterns.md 6): an INTEGER4
     * parameter is two words of the new stack element, written with STD ,X k; a 32-bit
     * in-value and out-value are in A,D; a WRITE parameter is copied back with LDD ,X k
     * ; STD. The steps below are the same ones with the pair:
     *     add4(g4, 5)      LDD I g4 ; LDX ,B -176 ; STD ,X 6 ; LDD * ; STD ,X 10 ; JPL I ;
     *                      JPL I (5ERET                                 (LE 557-566)
     *     add4(0, b4)      LDD * (0 0) ; ... STD ,X 6: no STZ for a pair    (LK 1005-1007)
     *     h4 twice         LDD I h4 ; JPL I                             (LE 603-604)
     *     (a4 + 1) twice   the sum ; JPL I                              (LK 741-744)
     *     a4 low(3)        SAA 3 ; LDX ; STA ,X 6 ; LDD I a4 ; JPL I    (LK 762-766)
     *     same(v)          LDA I v ; SAD SHR 20 ; LDX ; STD ,X 6        (LQ 3032-3035)
     *     wr(g4, h4)       LDD I h4 ; LDX ; STD ,X 10 ; JPL ; JPL ; LDX ,B -176 ; LDD ,X 6
     *                      ; STD I g4 ; LDD ,X 10 ; STD I h4            (LE 622-633)
     *     add4(a4 twice, add4(b4, 1))   the out-value of the inner call waits in two
     *                      words while FREES goes back: STD ,B t ; LDA ,B -176 ; AAA -10 ;
     *                      STA ,B -176 ; LDD ,B t ; LDX ,B -176 ; STD ,X 10 (LK 1033-1113) */
    /* A REAL in-value or out-value (emit100_real.inc; RH02): three words, in T,A,D. */
    if ((callee->in_size == 6 || callee->out_size == 6) && nested)
    {
        refuse(em, "a REAL in-value or out-value of a routine inside a routine (not measured, "
                   "BUGS.md nd100 D45)");
        return 1;
    }
    /* A REAL8 in-value or out-value (emit100_real8.inc; R8N06): the address of the four
     * words, in A. An in-value that is worked out first was not measured. */
    if ((callee->in_size == 8 || callee->out_size == 8) && nested)
    {
        refuse(em, "a REAL8 in-value or out-value of a routine inside a routine (not measured, "
                   "BUGS.md B3)");
        return 1;
    }
    /* "(a + b) twice" (R8N19 line 25): the sum kept in four words s, then COPY SB DA ; AAA s ;
     * JPL I (twice. "(a * b) twice" the same with 5DMUL (R8N29 line 29); "(-a) twice" is the
     * value in four words s (r8_negabs) and COPY SB DA ; AAA s, no copy (R8N29 line 31).
     * Other values, and a worked-out in-value beside parameters, were not measured. */
    if (in != NULL && callee->in_size == 8 &&
        !(callee->in_real == IR_REAL_D &&
          (r8_is_opnd(in) ||
           ((in->kind == IRX_ADD || in->kind == IRX_MUL) && r8_value_ok(in) &&
            !r8_has_call(in) && e->nargs == 0) ||
           (in->kind == IRX_NEG && r8_is_var(in->a) && e->nargs == 0))))
    {
        refuse(em, "a REAL8 in-value that is worked out first (not measured, BUGS.md B3)");
        return 1;
    }
    if ((callee->out_size != 0 && callee->out_size != 2 && callee->out_size != 4 &&
         !(callee->out_size == 6 && callee->out_real) &&
         !(callee->out_size == 8 && callee->out_real == IR_REAL_D)) ||
        (in != NULL && callee->in_size == 6 &&
         !(callee->in_real && in->real && in->size == 6 && real_no_call(in))) ||
        (in != NULL && callee->in_size == 4 && !(in->size == 4 && long_is_value(in))) ||
        (in != NULL && callee->in_size != 4 && callee->in_size != 6 && callee->in_size != 8 &&
         (callee->in_size != 2 || (in->size != 2 && !rec_is_address(in, 1)))))
    {
        refuse(em, "a call with an in-value or out-value that is not one word, a 32-bit "
                   "value or a REAL (a REAL in-value with a call in it is not measured)");
        return 1;
    }
    return 0;
}

/* The check of one argument; returns 1 when it is refused.
 * Split out of call_routine(); the code is unchanged. */
/* 1: a is a REAL8 argument (one word, its address: call_check_arg) */
static int r8_arg(const ir_arg *a)
{
    return a->size == 8 && a->e != NULL && a->e->real == IR_REAL_D;
}

static int call_check_arg(emitter *em, const ir_arg *a, int nested, call_state *st)
{
    /* A REAL8 parameter: ONE word of the new stack element, the address of the four words
     * (R8N06: "plus(a, b)" is LDA (a) ; LDX ,B -176 ; STA ,X 6 ; LDA (b) ; STA ,X 7). A value
     * worked out is kept in four words of the frame first (RD90: "show8(f4)"). */
    if (a->size == 8 && a->e != NULL && a->e->real == IR_REAL_D)
    {
        /* a WRITE parameter (R8N14: "put8(d)" is LDA (d) ; LDX ,B -176 ; STA ,X 6 ; JPL I
         * (put8, the same as a value parameter, and nothing is copied back: the routine
         * writes the four words of d through the address) - measured for a data-element of
         * the module; a local and w(k) the same (R8N19 lines 18, 29: "put8(l)" is COPY SB DA
         * ; AAA l ; LDX ,B -176 ; STA ,X 6; "put8(w(1))" is LDA (w) ; AAA 4 ; LDX ,B -176 ;
         * STA ,X 6). w(i) and a component the same (R8N29 lines 23, 26: "put8(w(i))" is LDA I
         * i ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t ; LDX ,B -176 ; STA ,X 6, "put8(p.x)" LDA
         * (p) ; AAA 1 ; LDX ,B -176 ; STA ,X 6). Other WRITE arguments were not measured. */
        if (nested ||
            !(a->mode == IRA_VALUE ||
              (a->mode == IRA_WRITE &&
               (r8_is_var(a->e) || r8_is_local(a->e) || r8_is_comp(a->e) ||
                (r8_is_elem(a->e) && !r8_is_pelem(a->e))))) ||
            a->offset % 2u != 0 ||
            a->offset / 2u < (uint32_t)X_PARAM || a->offset / 2u > 127u ||
            !(r8_is_opnd(a->e) ||
              (r8_value_ok(a->e) && (st->stored == 0 || !r8_has_call(a->e)))))
        {
            refuse(em, "a REAL8 parameter of this kind on the ND-100 (not measured, BUGS.md B3)");
            return 1;
        }
        st->stored++;
        return 0;
    }
    /* A REAL parameter: three words of the new stack element, written with STF ,X k from T,A,D
     * and, for a WRITE parameter, read back with LDF ,X k (RH02). */
    if (a->size == 6 && a->e != NULL && a->e->real)
    {
        if (nested || a->offset % 2u != 0 || a->offset / 2u < (uint32_t)X_PARAM ||
            a->offset / 2u > 125u)
        {
            refuse(em, "a REAL parameter of a routine inside a routine, or not in the stack "
                       "element (not measured, BUGS.md nd100 D45)");
            return 1;
        }
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
        {
            if (!real_is_place(a->e))
            {
                refuse(em, "a REAL WRITE parameter that is not a data-element or a local (not "
                           "measured, BUGS.md nd100 D45)");
                return 1;
            }
            st->nback++;
        }
        else if (a->mode != IRA_VALUE ||
                 (!real_no_call(a->e) &&
                  !(a->e->kind == IRX_DTOF && r8_dtof_ok(a->e) && st->stored == 0) &&
                  !(a->e->kind == IRX_CALL && real_call_ok(a->e) && st->stored == 0)))
        {
            /* (a REAL call as the first argument: RD95 "show4(g4)" is JPL I (g4 ; JPL I
             * (5ERET ; LDX ,B -176 ; STF ,X 6) */
            /* (a REAL8 made a REAL with a call in it, as the first argument: RD90
             * "show4(f8)" is JPL I (f8 ; JPL I (5ERET ; JPL I (5DCVR ; JPL I (5ERET ; LDX ,B
             * -176 ; STF ,X 6) */
            refuse(em, "a REAL parameter with a call in it (not measured, BUGS.md nd100 D45)");
            return 1;
        }
        if (a->mode != IRA_WRITE)
        {
            st->stored++;
        }
        return 0;
    }
    /* an array or BYTES parameter of a routine inside a routine: the three words of the
     * descriptor go into the frame with STF ,B d (NR1, NR5), a text the same (EZ3:
     * "show('abc')" is SAA 2 ; SWAP CLD SA DD ; LDT * (the text) ; STF ,B -170); a part
     * of an array was not measured */
    if (nested && a->mode == IRA_DESC && (a->e == NULL || a->e->kind == IRX_SUB_ARR))
    {
        refuse(em, "a part of an array as a parameter of a routine inside a "
                   "routine (not measured, BUGS.md nd100 D2)");
        return 1;
    }
    if (nested && a->mode == IRA_VALUE && a->size == 4 && a->e != NULL && a->e->size == 4 &&
        long_is_value(a->e))
    {
        /* a 32-bit value parameter: STD ,B d into the frame round it (NR8) */
    }
    else if (nested && a->mode == IRA_READWRITE && a->size == 4 && a->e != NULL &&
             a->e->size == 4 && long_is_place(a->e))
    {
        /* a 32-bit READ WRITE parameter whose argument is a data-element: the value in
         * front of the call as for a value parameter, LDD I l ; STD ,B -170, and back
         * behind it as for a WRITE one, LDD ,B -170 ; STD I l (EYM an INTEGER4 of the
         * module, EYN a local of the routine round it). Other arguments were not
         * measured. */
    }
    else if (nested && a->mode == IRA_READWRITE && a->size == 4 && a->e != NULL &&
             a->e->size == 4 && back_ok(em, a))
    {
        /* a 32-bit READ WRITE parameter whose argument is an element or a component: in
         * front of the call its value, LDA I j ; SHA 1 ; COPY SA DX ; LDD ,X I la ; STD ,B
         * -170 (EXI la(j)) or LDX (r) ; LDD ,X 1 ; STD ,B -170 (EXJ r.l), and back behind it
         * as for a WRITE one (back_store, which refuses the kinds of index and record that
         * were not measured); counted below with the other 32-bit parameters */
    }
    else if (nested && a->mode == IRA_READWRITE && a->size == 4)
    {
        refuse(em, "a 32-bit READ WRITE parameter of a routine inside a routine whose "
                   "argument is not a data-element (not measured, BUGS.md nd100 D2)");
        return 1;
    }
    else if (nested && a->mode == IRA_WRITE && a->size == 4 && a->e != NULL &&
             a->e->size == 4 && long_is_place(a->e))
    {
        /* a 32-bit WRITE parameter whose argument is a data-element: nothing in front of
         * the call, LDD ,B d ; STD I l behind it (EZ2). Other arguments and READ WRITE were
         * not measured. */
        st->nback++;
        return 0;
    }
    else if (nested && a->mode == IRA_WRITE && a->size == 4 && a->e != NULL &&
             a->e->size == 4 && back_ok(em, a))
    {
        /* a 32-bit WRITE parameter whose argument is an element of an INTEGER4 ARRAY or a
         * component: nothing in front of the call, LDD ,B -170 ; SAX 4 ; STD ,X I la behind
         * it (EYO la(2)), LDD ,B -170 ; LDX (r) ; STD ,X 1 (EXH r.l); back_store refuses the
         * kinds of index and of record that were not measured */
        st->nback++;
        return 0;
    }
    else if (nested && a->mode == IRA_WRITE && a->size == 4)
    {
        refuse(em, "a 32-bit WRITE parameter of a routine inside a routine whose argument is "
                   "not a data-element or an element (not measured, BUGS.md nd100 D2)");
        return 1;
    }
    else if (nested && a->mode != IRA_DESC &&
             (a->size != 2 || a->e == NULL ||
              (a->e->size != 2 && !(a->mode == IRA_VALUE && rec_is_address(a->e, 1)))))
    {
        refuse(em, "a 32-bit or text parameter of a routine inside a routine (not "
                   "measured, BUGS.md nd100 D2)");
        return 1;
    }
    if (a->mode == IRA_DESC)
    {
        /* an array, BYTES or a text: three words, written by desc_arg()
         * (emit100_data.inc; tests/oracle100 DA3 647-654), which refuses the kinds
         * that are not built */
        /* a REAL ARRAY ARRAY: six words, written by desc2_arg (tests/oracle100 RQ10) */
        int two = a->size == 12 && !nested && a->e != NULL && a->e->kind == IRX_ADDR_ARR &&
                  a->e->b != NULL;
        if ((a->size != 6 && !two) || a->offset % 2u != 0 ||
            a->offset / 2u < (uint32_t)X_PARAM || a->offset / 2u > (two ? 122u : 125u))
        {
            refuse(em, "an array parameter that is not three words of the stack element");
            return 1;
        }
        st->stored++;
        return 0;
    }
    /* a 32-bit parameter: two words (emit100_long.inc). A WRITE one is a data-element,
     * or an element or a component (emit100_back.inc: the store of A,D into the
     * stack element that nothing reads, LS 2720-2727, is built there). */
    if (a->mode != IRA_REF && a->size == 4 && a->offset % 2u == 0 &&
        a->offset / 2u >= (uint32_t)X_PARAM && a->offset / 2u <= 126u && a->e != NULL &&
        a->e->size == 4 && long_is_value(a->e))
    {
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
        {
            if (!long_is_place(a->e) && !back_ok(em, a))
            {
                refuse(em, "a 32-bit WRITE parameter that is not a data-element, an "
                           "element or a component of the kinds measured");
                return 1;
            }
            st->nback++;
        }
        if (a->mode != IRA_WRITE)
        {
            st->stored++;
        }
        return 0;
    }
    /* RULE: an INTEGER4 data-element as an argument of an INTEGER WRITE parameter is
     * taken without a message, and the word is copied back WIDENED into both words:
     * LDX ,B -176 ; LDA ,X 6 ; SAD SHR 20 ; STD I l (probe TY09, real object at 530-535;
     * for an INTEGER2 argument it is LDA ,X 6 ; STA I h, TY07; BUGS.md nd100 D4).
     * LIMIT: WRITE only, the argument a data-element of the module or of the routine
     * (long_is_place); READ WRITE would load the low word first, which was not measured. */
    if (a->mode == IRA_WRITE && a->size == 2 && a->offset % 2u == 0 &&
        a->offset / 2u >= (uint32_t)X_PARAM && a->offset / 2u <= 127u && a->e != NULL &&
        a->e->size == 4 && long_is_place(a->e))
    {
        st->nback++;
        return 0;
    }
    /* RULE: an INTEGER4 value as the argument of an INTEGER value parameter is taken
     * without a message and the LOW word is passed: the value is made in A,D as any 32-bit
     * value (LDD I q when the pair does not hold it already), then COPY SD DA (A := D) and
     * the one-word store LDX ,B -176 ; STA ,X k (call_args).
     * WHY: probes I4P1 to I4P6 (behind a store of a constant, loaded from memory, behind
     * a product, q + 1, a local, two calls in a row) and BE05 line 100, the real objects
     * (146115 COPY SD DA in each; BUGS.md nd100 D50).
     * LIMIT: not inside a routine inside a routine (not measured). */
    if (a->mode == IRA_VALUE && a->size == 2 && a->offset % 2u == 0 &&
        a->offset / 2u >= (uint32_t)X_PARAM && a->offset / 2u <= 127u && a->e != NULL &&
        a->e->size == 4 && !a->e->real && !rec_is_address(a->e, 1) && long_is_value(a->e) &&
        !nested)
    {
        st->stored++;
        return 0;
    }
    /* a record parameter and a pointer got from ADDR are one word, an address, which
     * the intermediate form hands over in four bytes (emit100_rec.inc) */
    if (a->mode == IRA_REF || a->size != 2 || a->offset % 2u != 0 ||
        a->offset / 2u < (uint32_t)X_PARAM || a->offset / 2u > 127u || a->e == NULL ||
        (a->e->size != 2 && !(a->mode == IRA_VALUE && rec_is_address(a->e, 1))))
    {
        refuse(em, "a parameter that is not one word");
        return 1;
    }
    if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
    {
        if (!is_place(em, a->e) && !back_ok(em, a))
        {
            refuse(em, "a WRITE parameter that is not a 16-bit data-element, an element "
                       "or a component of the kinds measured");
            return 1;
        }
        st->nback++;
    }
    if (a->mode != IRA_WRITE)
    {
        st->stored++;
    }
    return 0;
}

/* Step 2: the in-value.
 * Split out of call_routine(); the code is unchanged. */
static void call_in_value(emitter *em, const ir_expr *e, call_state *st)
{
    const ir_routine *callee = e->callee;
    const ir_expr *in = e->a;

    if (in != NULL && callee->in_size == 8)
    {
        st->in_last = 1; /* a REAL8: its address last, "a twice" is LDA (a) ; JPL I (R8N06) */
    }
    else if (in != NULL && callee->in_size == 6)
    {
        /* a REAL in-value: a data-element or a literal is loaded last, anything else is
         * worked out first and waits in three words if arguments follow (RH02: `g f2` is LDF I
         * g ; JPL I f2) */
        if (real_is_mem(in))
        {
            st->in_last = 1;
        }
        else
        {
            real_eval(em, in);
            if (st->stored)
            {
                st->in_temp = slot_get(em, 3);
                st->in_waits = 1;
                insn(em, "stf ,b %d", st->in_temp);
            }
        }
    }
    else if (in != NULL && callee->in_size == 4)
    {
        /* a 32-bit in-value: a constant or a data-element is loaded last, anything else
         * is worked out first and waits in two words if arguments follow */
        int32_t cv;
        if (long_const(in, &cv) || long_is_place(in))
        {
            st->in_last = 1;
        }
        else
        {
            long_eval(em, in);
            if (st->stored)
            {
                st->in_temp = slot_get(em, 2);
                st->in_waits = 1;
                insn(em, "std ,b %d", st->in_temp);
            }
        }
    }
    else if (in != NULL)
    {
        if (is_simple(em, in) || rec_is_address(in, 1))
        {
            st->in_last = 1; /* "r1 inr" is LDA * ; JPL I (DR3 1030-1031) */
        }
        else
        {
            eval(em, in);
            if (st->stored)
            {
                st->in_temp = temp_get(em);
                st->in_waits = 1;
                insn(em, "sta ,b %d", st->in_temp);
            }
        }
    }
}

/* Step 3: the arguments.
 * Split out of call_routine(); the code is unchanged. */
static void call_args(emitter *em, const ir_expr *e, call_state *st)
{
    int nested = e->callee->outer != NULL;
    int32_t v;
    int i;

    st->stored = 0;
    for (i = 0; i < e->nargs && !em->why; i++)
    {
        const ir_arg *a = &e->args[i];
        int k = (int)(a->offset / 2u);
        if (a->mode == IRA_WRITE && !r8_arg(a))
        {
            continue; /* a REAL8 WRITE parameter is given its address, as a value one (R8N14) */
        }
        if (a->mode == IRA_DESC)
        { /* three words: emit100_data.inc */
            em->desc_b = nested ? frame_at(em, (int64_t)a->offset) : 0;
            desc_arg(em, a->e, k);
            em->desc_b = 0;
            st->stored++;
            continue;
        }
        if (a->size == 8 && a->e != NULL && a->e->real == IR_REAL_D)
        {
            /* the address of the four words (R8N06; RD90: a value worked out is kept in four
             * words of the frame, COPY SA DX ; LDF ,X 0 ; STF ,B s ; LDA ,X 3 ; STA ,B s+3 ;
             * COPY SB DA ; AAA s ; LDX ,B -176 ; STA ,X 6) */
            em->block_at = k;
            if (r8_is_opnd(a->e))
            {
                r8_operand_addr(em, a->e, 0);
            }
            else
            {
                int s8 = r8_value_kept(em, a->e);
                insn(em, "copy sb da");
                insn(em, "aaa %d", s8);
                em->a_var = NULL;
                if (st->nr8 < (int)(sizeof st->r8_kept / sizeof st->r8_kept[0]))
                {
                    st->r8_kept[st->nr8++] = s8;
                }
            }
            em->block_at = 0;
            need_x(em);
            insn(em, "sta ,x %d", k);
            st->stored++;
            continue;
        }
        if (a->size == 6 && a->e != NULL && a->e->real)
        { /* three words: T,A,D into the stack element (emit100_real.inc; RH02) */
            em->block_at = k;
            real_eval(em, a->e);
            em->block_at = 0;
            need_x(em);
            insn(em, "stf ,x %d", k);
            st->stored++;
            continue;
        }
        if (a->size == 2 && a->mode == IRA_VALUE && a->e != NULL && a->e->size == 4 &&
            !a->e->real && !rec_is_address(a->e, 1) && !nested)
        {
            /* the low word of a 32-bit value (call_check_arg, BUGS.md nd100 D50) */
            em->block_at = k;
            long_eval(em, a->e);
            em->block_at = 0;
            insn(em, "copy sd da");
            em->a_var = NULL;
            need_x(em);
            insn(em, "sta ,x %d", k);
            st->stored++;
            continue;
        }
        if (a->size == 4)
        { /* two words: emit100_long.inc */
            em->block_at = nested ? 0 : k;
            long_eval(em, a->e);
            em->block_at = 0;
            if (nested)
            {
                insn(em, "std ,b %d", frame_at(em, (int64_t)a->offset));
            }
            else
            {
                need_x(em);
                insn(em, "std ,x %d", k);
            }
            st->stored++;
            continue;
        }
        if (e->arg_in_a && i == 0)
        {
            /* the value A holds, left by the store in front (lower.c ptr_value_store100;
             * NP2: SAA 25 ; STA I g ; LDX ,B -176 ; STA ,X 6 ; LDX I fp ; JPL ,X 0) */
            need_x(em);
            insn(em, "sta ,x %d", k);
        }
        else if ((is_const(a->e, &v) && (int16_t)v == 0) ||
                 (is_place(em, a->e) && em->z_var != NULL && em->z_var == place_var(em, a->e) &&
             em->a_var != em->z_var))
        {
            /* the constant 0, or a data-element that STZ just set to 0: "0 =: a ; v(a)"
             * is STZ I a ; LDX ,B -176 ; STZ ,X 6 (RZ01; regs_z) */
            if (nested)
            {
                insn(em, "stz ,b %d", frame_at(em, (int64_t)a->offset));
            }
            else
            {
                need_x(em);
                insn(em, "stz ,x %d", k);
            }
        }
        else
        {
            em->block_at = nested ? 0 : k;
            if (rec_is_address(a->e, 1)) /* "suma(r1)" is LDA * ; LDX ,B -176 ; STA ,X */
            {
                rec_addr_eval(em, a->e); /* 6 (DR3 616-620; emit100_rec.inc)           */
            }
            else
            {
                em->ptr_arg = a->e != NULL && a->e->kind == IRX_CALL && a->e->b != NULL;
                eval(em, a->e);
                em->ptr_arg = 0;
            }
            em->block_at = 0;
            if (nested)
            {
                insn(em, "sta ,b %d", frame_at(em, (int64_t)a->offset));
            }
            else
            {
                need_x(em);
                insn(em, "sta ,x %d", k);
            }
        }
        st->stored++;
    }
}

/* Step 2, the end of it.
 * Split out of call_routine(); the code is unchanged. */
static void call_in_end(emitter *em, const ir_expr *e, call_state *st)
{
    const ir_routine *callee = e->callee;
    const ir_expr *in = e->a;

    if (st->in_waits && callee->in_size == 6)
    {
        insn(em, "ldf ,b %d", st->in_temp);
        slot_free(em, st->in_temp);
    }
    else if (st->in_waits && callee->in_size == 4)
    {
        insn(em, "ldd ,b %d", st->in_temp);
        slot_free(em, st->in_temp);
    }
    else if (st->in_waits)
    {
        insn(em, "lda ,b %d", st->in_temp);
        temp_put(em);
    }
    else if (st->in_last)
    {
        if (callee->in_size == 8 && in->kind == IRX_NEG && r8_is_var(in->a))
        {
            /* "(-a) twice" (R8N29 line 31): the value in four words s, COPY SB DA ; AAA s */
            int s = r8_negabs(em, in);
            r8_operand_addr(em, in, s);
            slot_free(em, s);
        }
        else if (callee->in_size == 8 && !r8_is_opnd(in))
        {
            /* a worked-out in-value (R8N19 line 25): kept in four words s, COPY SB DA ; AAA s */
            int s = r8_value_kept(em, in);
            r8_operand_addr(em, in, s);
            slot_free(em, s);
        }
        else if (callee->in_size == 8)
        {
            r8_operand_addr(em, in, 0);
        }
        else if (callee->in_size == 6)
        {
            real_eval(em, in);
        }
        else if (callee->in_size == 4)
        {
            long_eval(em, in);
        }
        else if (rec_is_address(in, 1))
        {
            rec_addr_eval(em, in);
        }
        else
        {
            eval(em, in);
        }
    }
}

/* Steps 4 and 5: the jump; returns 1 when it is refused.
 * Split out of call_routine(); the code is unchanged. */
static int call_jump(emitter *em, const ir_expr *e)
{
    const ir_routine *callee = e->callee;

    if (e->b != NULL)
    {
        const ir_expr *ptr = e->b->kind == IRX_WIDEN ? e->b->a : e->b;
        if (ptr->size == 2 && is_place(em, ptr))
        {
            place_op(em, "ldx", ptr); /* LDX I rp */
        }
        else if (ptr->size == 2 && !has_store(ptr))
        {
            eval(em, ptr);
            insn(em, "copy sa dx");
        }
        else
        {
            refuse(em, "this kind of routine pointer (not measured, BUGS.md nd100 D2)");
            return 1;
        }
        insn(em, "jpl ,x 0");
    }
    else if (callee == em->rt && em->sub == NULL)
    {
        /* (inside an inner routine em->rt is the routine ROUND it: its call of the outer
         * routine goes through the address word like the call of any other routine, NR3) */
        item *it = new_item(em, IT_JUMP);
        it->n = em->self_label;
        it->call = 1;
    }
    else
    {
        ref(em, "jpl i", routine_word(em, callee));
    }
    /* the word behind the call: JPL I (5ERET, or JPL to the handler in force
     * (emit100_on.inc, error_exit; tests/oracle100 HN1, listing 520-521) */
    error_exit(em, e->handler);
    em->x_frees = 0;
    return 0;
}

/* Steps 6 and 7: the out-value and the WRITE parameters.
 * Split out of call_routine(); the code is unchanged. */
static void call_copy_back(emitter *em, const ir_expr *e, call_state *st)
{
    const ir_routine *callee = e->callee;
    int nested = callee->outer != NULL;
    int i;

    st->save = callee->out_size != 0 && (st->nback != 0 || st->bump != 0);
    if (st->save && callee->out_size == 8)
    {
        refuse(em, "a REAL8 out-value with WRITE parameters or inside an argument (not "
                   "measured, BUGS.md B3)");
        return;
    }
    if (st->save && callee->out_size == 6)
    {
        st->out_temp = slot_get(em, 3);
        insn(em, "stf ,b %d", st->out_temp);
    }
    else if (st->save && callee->out_size == 4)
    {
        st->out_temp = slot_get(em, 2);
        insn(em, "std ,b %d", st->out_temp);
    }
    else if (st->save)
    {
        st->out_temp = temp_get(em);
        insn(em, "sta ,b %d", st->out_temp);
    }
    for (i = 0; i < e->nargs; i++)
    {
        if ((e->args[i].mode == IRA_WRITE || e->args[i].mode == IRA_READWRITE) &&
            !r8_arg(&e->args[i]))
        {
            st->last_back = i;
        }
    }
    for (i = 0; i < e->nargs && !em->why; i++)
    {
        const ir_arg *a = &e->args[i];
        if ((a->mode != IRA_WRITE && a->mode != IRA_READWRITE) || r8_arg(a))
        {
            /* a REAL8 WRITE parameter is passed by its address and is not copied back
             * (R8N14: nothing behind JPL I (put8 ; JPL I (5ERET) */
            continue;
        }
        if (nested && a->size == 4 && !long_is_place(a->e))
        { /* EYO: an element, LDD ,B -170 ; SAX 4 ; STD ,X I la (emit100_back.inc) */
            back_store(em, a, i != st->last_back, st->back_t, &st->nback_t,
                       frame_at(em, (int64_t)a->offset));
            continue;
        }
        if (nested && a->size == 4)
        { /* EZ2: LDD ,B -170 ; STD I l (call_check_arg took a data-element only) */
            insn(em, "ldd ,b %d", frame_at(em, (int64_t)a->offset));
            long_place_op(em, "std", a->e);
            continue;
        }
        if (nested)
        { /* NA3: LDA ,B p ; STA I loc */
            insn(em, "lda ,b %d", frame_at(em, (int64_t)a->offset));
            place_op(em, "sta", a->e);
            continue;
        }
        if (a->size == 6 && a->e->real)
        { /* RH02: LDX ,B -176 ; LDF ,X 6 ; STF I h (call_check_arg took only a REAL place) */
            need_x(em);
            insn(em, "ldf ,x %d", (int)(a->offset / 2u));
            real_op(em, "stf", a->e);
            continue;
        }
        if (!(a->size == 4 ? long_is_place(a->e) : is_place(em, a->e)) &&
            !(a->size == 2 && a->e->size == 4 && long_is_place(a->e)))
        {
            /* an element or a component: emit100_back.inc */
            back_store(em, a, i != st->last_back, st->back_t, &st->nback_t, 0);
            continue;
        }
        need_x(em);
        if (a->size == 4)
        { /* LE 627-633: LDD ,X 6 ; STD I g4 */
            insn(em, "ldd ,x %d", (int)(a->offset / 2u));
            long_place_op(em, "std", a->e);
            continue;
        }
        if (a->size == 2 && a->e->size == 4)
        { /* TY09: the word, widened, into both words */
            insn(em, "lda ,x %d", (int)(a->offset / 2u));
            insn(em, ".word " WORD_SAD_SHR_16);
            long_place_op(em, "std", a->e);
            continue;
        }
        insn(em, "lda ,x %d", (int)(a->offset / 2u));
        place_op(em, "sta", a->e);
    }
    while (st->nback_t > 0)
    {
        slot_free(em, st->back_t[--st->nback_t]); /* the words behind the stores into elements */
    }
}

/* The end of a call: FREES back, the out-value.
 * Split out of call_routine(); the code is unchanged. */
static void call_finish(emitter *em, const ir_routine *callee, call_state *st, int used)
{
    if (st->bump)
    {
        frees_add(em, -st->bump);
    }
    if (st->save && callee->out_size == 6 && used == 3)
    {
        /* the caller takes the three words the value waits in and gives them back
         * (real_call_kept in emit100_real.inc) */
        em->call_kept = st->out_temp;
    }
    else if (st->save && callee->out_size == 6)
    {
        if (used)
        {
            insn(em, "ldf ,b %d", st->out_temp);
        }
        slot_free(em, st->out_temp);
    }
    else if (st->save && callee->out_size == 4)
    {
        if (used)
        {
            insn(em, "ldd ,b %d", st->out_temp);
        }
        slot_free(em, st->out_temp);
    }
    else if (st->save)
    {
        if (used == 1)
        {
            insn(em, "lda ,b %d", st->out_temp);
        }
        /* used == 2: the caller takes the word the value waits in and gives it back */
        if (used == 2)
        {
            em->call_kept = st->out_temp;
        }
        else
        {
            temp_put(em);
        }
    }
}

static void call_routine(emitter *em, const ir_expr *e, int used)
{
    const ir_routine *callee = e->callee;
    call_state st;
    int i;
    int nested;

    memset(&st, 0, sizeof st);
    st.outer_at = em->block_at;
    st.last_back = -1;
    if (used == 2 || used == 3)
    {
        em->call_kept = 0; /* set at the end if the value waits in a word of its own */
    }
    if (em->why)
    {
        return;
    }
    if (call_prelim(em, e, used))
    {
        return;
    }
    nested = callee->outer != NULL;
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (call_check_arg(em, a, nested, &st))
        {
            return;
        }
    }

    /* 1 */
    if (st.outer_at > X_PARAM)
    {
        st.bump = st.outer_at;
        frees_add(em, st.bump);
    }
    em->block_at = 0;

    /* 2 */
    call_in_value(em, e, &st);

    /* 3 */
    call_args(em, e, &st);
    if (em->why)
    {
        return;
    }

    /* 2, the end of it */
    call_in_end(em, e, &st);

    /* 4, 5 */
    if (call_jump(em, e))
    {
        return;
    }
    while (st.nr8 > 0)
    {
        slot_free(em, st.r8_kept[--st.nr8]);
    }

    /* 6, 7 */
    call_copy_back(em, e, &st);
    call_finish(em, callee, &st, used);
    em->block_at = st.outer_at;
}

/* ---- two values that both have to wait --------------------------------------------- */

/*
 * "a - b" and "a / b" when neither side is a constant or a data-element: a is worked out
 * and waits, b is worked out and waits, then a comes back and the operation takes b.
 * Why: that is the order PLANC-100 writes, with or without calls in it (E 1404-1413: "(g
 * + 1) - (h - 2)" is LDA I g ; AAA 1 ; STA ,B -170 ; LDA I h ; AAA -2 ; STA ,B -167 ; LDA
 * ,B -170 ; SUB ,B -167. E 1431-1442: "(h + 1) / (n - 1)" the same with SAD SHR 20 ; LDT
 * ,B -167 ; RDIV ST. E 1217-1231 and BE01 1354-1371 with calls on both sides).
 * `between`: an instruction that stands between the load of a and the operation.
 * Limit: + and * do not come here - they are worked out with one word, a waiting and the
 * operation taking it (PT 4).
 */
static void both_wait(emitter *em, const ir_expr *a, const ir_expr *b, const char *op,
                      const char *between)
{
    int t1;
    int t2;
    eval(em, a);
    t1 = temp_get(em);
    insn(em, "sta ,b %d", t1);
    eval(em, b);
    t2 = temp_get(em);
    insn(em, "sta ,b %d", t2);
    insn(em, "lda ,b %d", t1);
    if (between)
    {
        insn(em, "%s", between);
    }
    insn(em, "%s ,b %d", op, t2);
    temp_put(em);
    temp_put(em);
}

/* ---- statements of a routine ------------------------------------------------------- */

/* 1 if e is "0 =: place" or "0 =: place =: place ..." with one-word places. */
static int is_zero_store(const emitter *em, const ir_expr *e)
{
    int32_t v;
    if (e->kind != IRX_STORE || e->size != 2 || !is_place(em, e->b))
    {
        return 0;
    }
    if (is_const(e->a, &v))
    {
        return (int16_t)v == 0;
    }
    /* RULE: a data-element that was just set to 0 with STZ is stored as STZ.
     * WHY: "0 =: a ; a =: b" is STZ I a ; STZ I b, and "0 =: a ; a =: b ; b =: c" three
     * STZ (RZ01; byte-rules.md 1.11; emit100_regs.inc, regs_z).
     * LIMIT: z_var names a data-element only between its STZ and the next store into
     * it, call or label, so the value stored is 0 either way. */
    if (is_place(em, e->a))
    {
        return em->z_var != NULL && em->z_var == place_var(em, e->a) && em->a_var != em->z_var;
    }
    return is_zero_store(em, e->a);
}

/*
 * "0 =: place" as a statement of its own is "STZ place": nothing is loaded.
 * Why: E 1074-1075, "0 =: g" is STZ I *170 and "0 =: m" (a local) is STZ ,B -172; H
 * 727-730, "0 =: g =: h" is STZ I ; STZ I, the places in the order written.
 * Returns 1 if the statement was that.
 * Limit: only a statement. "0 RETURN" is SAA 0 (E 621); a 0 as an argument is STZ ,X
 * (call_routine); a 0 stored inside a larger expression goes the ordinary way.
 */
static int store_zero(emitter *em, const ir_expr *e)
{
    if (!is_zero_store(em, e))
    {
        return 0;
    }
    if (e->a->kind == IRX_STORE)
    {
        store_zero(em, e->a);
    }
    place_op(em, "stz", e->b);
    return 1;
}

/* A value the front end made four bytes wide for a statement that takes a number: a
 * constant, or a 16-bit value widened by sign. Into A. */
static void eval_16_of_4(emitter *em, const ir_expr *e, const char *what)
{
    int32_t v;
    if (is_const(e, &v) && v >= -32768 && v <= 32767)
    {
        if (v >= -128 && v <= 127)
        {
            insn(em, "saa %d", (int)v);
        }
        else
        {
            ref(em, "lda", constant_word(em, v));
        }
        return;
    }
    if (as_16(e) == NULL)
    {
        refuse(em, what);
        return;
    }
    eval(em, as_16(e));
}

/*
 * The end of a round of FOR over a range (IRS_LOOP_UP, IRS_LOOP_DOWN): the control
 * variable goes one on, and the loop runs again unless the value it HAD was the limit.
 * Why: that is PLANC-100's loop (N100I 534-541, "FOR i IN 1:10"):
 *     LDX I i ; COPY AD1 SX DA ; STA I i ; SAT 12 ; SKP DX EQL ST ; JMP top
 * and with REVERSE (N100I 1011-1017): LDX I i ; COPY SX DA ; AAA -1 ; STA I i ; SAT 1 ;
 * SKP DX EQL ST ; JMP top. So after a loop that ran to its end the variable is one past
 * the limit (the probe prints 11 after 1:10 and 0 after REVERSE 1:10).
 * The limit: a constant in "SAT n" or through a word, a data-element with LDT - read
 * again at every round (N100I 610: LDT I n) - or the frame word the front end worked it
 * out into (N100I 750: LDT ,B -172).
 * ir.h words the statement as "add 1; if it is now <= the limit jump": the same rounds
 * whenever the loop is entered with start <= limit, which the test in front of the loop
 * (N100I 577-601, from lower_for_range) and the compiler's own check of constant bounds
 * see to. What the real compiler writes is the test for EQUAL, so that is written.
 * Limit: the control variable must be a one-word data-element of the module or of the
 * routine. FOR over a list of values or over an array is a local subroutine in the
 * intermediate form and is refused.
 */
static void loop_step(emitter *em, const ir_stmt *s, int down)
{
    int32_t v;
    if (s->e != NULL && s->e2 != NULL && s->e->size == 4 && long_is_place(s->e))
    {
        long_loop_step(em, s, down); /* emit100_long.inc */
        return;
    }
    if (s->e == NULL || s->e2 == NULL || !is_place(em, s->e))
    {
        refuse(em, "FOR with a control variable that is not a 16-bit or 32-bit data-element");
        return;
    }
    /* no load when X is known to hold the control variable: the last statement of the
     * loop used it as an index (emit100_idx.inc; "i * 3 =: garr(i)" then COPY AD1 SX DA ;
     * STA I i, tests/oracle100 EL1) */
    if (!(place_var(em, s->e) != NULL && idx_x_holds(em, place_var(em, s->e))))
    {
        /* RULE: X is made from A when A is known to hold the control variable, as for an
         * index (index_to_x): "FOR i ... DO i =: q(0) ENDFOR" with q an array of the
         * routine ends with STA ,X I ,B q ; COPY SA DX ; COPY AD1 SX DA (tests/oracle100
         * DQ3, LVT; BUGS.md nd100 D39). A stays known there because the control variable
         * survives a store through X (regs_insn, ctl_var).
         * LIMIT: measured with A known after such a store; the other ways A can hold the
         * variable at the step (a load as the last statement) go the same way here and
         * were not measured: "LDA i" is not the last thing a body ends with in any probe. */
        if (place_var(em, s->e) != NULL && em->a_var == place_var(em, s->e))
        {
            insn(em, "copy sa dx");
        }
        else if (place_var(em, s->e) != NULL && em->t_var == place_var(em, s->e))
        {
            /* RULE: X is made from T when T is known to hold the control variable and A
             * does not: COPY ST DX (146167B).
             * WHY: "WHILE n MOD d >< 0" as the last test of the body of "FOR d IN 2:n-1"
             * is LDA I n ; SAD SHR 20 ; LDT I d ; RDIV ST ; COPY SD DA ; JAZ, and the
             * step behind it COPY ST DX ; COPY AD1 SX DA ; STA I d (tests/oracle100 EZL,
             * listing 535-545; RDIV leaves T as it was).
             * LIMIT: measured with T loaded as the divisor of MOD; T known by any other
             * rule of emit100_regs.inc goes the same way here and was not measured. */
            insn(em, "copy st dx");
        }
        else
        {
            place_op(em, "ldx", s->e);
        }
    }
    if (down)
    {
        insn(em, "copy sx da");
        insn(em, "aaa -1");
    }
    else
    {
        insn(em, "copy ad1 sx da");
    }
    place_op(em, "sta", s->e);
    if (is_const(s->e2, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        insn(em, "sat %d", (int16_t)v);
    }
    else if (is_const(s->e2, &v))
    {
        ref(em, "ldt", constant_word(em, v));
    }
    else if (is_place(em, s->e2))
    {
        place_op(em, "ldt", s->e2);
    }
    else
    {
        refuse(em, "FOR with a limit that is not a 16-bit value");
        return;
    }
    insn(em, "skp dx eql st");
    jump(em, s->label);
    /* RULE: A is not known behind the end of a FOR, though the step left the control
     * variable in it.
     * WHY: "FOR i IN 0:n DO n =: r ENDFOR ; i =: r" is ... STA ,B i ; LDT ; SKP DX EQL
     * ST ; JMP ; LDA ,B i ; STA ,B r - the control variable is loaded again (tests/
     * oracle100 DQ13; DQ14 with "i + 1 =: r", the same; BUGS.md nd100 D39).
     * LIMIT: A only; what T holds behind a loop was not measured. */
    em->a_var = NULL;
}

/* RETURN in a routine that is not the main program: the out-value into A, "JPL I (5LEAV"
 * (BE01 527-531: "p - q RETURN" is LDA ,B -172 ; SUB ,B -171 ; JPL I). */
static void routine_return(emitter *em, const ir_stmt *s)
{
    /* the size of the out-value: a routine inside a routine has its own (emit_sub) */
    const unsigned out_size = em->sub != NULL ? em->sub->out_size : em->rt->out_size;
    if (s->e)
    {
        /* a record out-value is the address of the record, one word: "lr RETURN" is COPY
         * SB DA ; AAA -170 ; JPL I (5LEAV (DR3 552-554; emit100_rec.inc) */
        /* a 32-bit out-value is in A,D: "t RETURN" is LDD ,B t ; JPL I (5LEAV (LE 502-503),
         * "0 RETURN" LDD * (0 0) ; JPL I (LQ 514-515; emit100_long.inc) */
        if (out_size == 4 && s->e->size == 4 && long_is_value(s->e))
        {
            long_eval(em, s->e);
        }
        else if (out_size == 8 && s->e->real == IR_REAL_D && em->sub == NULL)
        {
            r8_return(em, s->e); /* the address of four words of the frame (emit100_real8.inc) */
        }
        else if (out_size == 6 && s->e->real && s->e->size == 6 && em->sub == NULL)
        {
            /* a REAL out-value is in T,A,D: "a * a RETURN" is LDF ,B -172 ; FMU ,B -172 ; JPL I
             * (5LEAV (RH02) */
            real_eval(em, s->e);
        }
        else if (out_size != 2 || (s->e->size != 2 && !rec_is_address(s->e, 1)))
        {
            refuse(em, "RETURN of a value that is not one word or a 32-bit value");
            return;
        }
        else if (rec_is_address(s->e, 1))
        {
            rec_addr_eval(em, s->e);
        }
        else
        {
            eval(em, s->e);
        }
    }
    /* RULE: the call of 5LEAV leaves the register memory as it was.
     * WHY: "IF p = 0 THEN RETURN ENDIF ; p + 1 =: g" is LDA ,B p ; JAF ; JPL I (5LEAV ;
     * AAA 1 (RL03; BE04 461-464): A is still p behind the RETURN. With a value in the
     * way it is not: "IF n <= 1 THEN 1 RETURN ENDIF ; n * ..." loads n again behind SAA 1
     * ; JPL I (5LEAV (BE01 562-565; N100E 620-622). So the real compiler does not treat
     * this JPL as a call that forgets, and joins at the label as everywhere else. The
     * value of a RETURN makes A unknown even when no instruction is written for it: "IF n
     * = 0 THEN n RETURN ENDIF ; n =: x" is LDA ,B n ; JAF ; JPL I (5LEAV ; LDA ,B n (PR2
     * 463-466). An ERRETURN forgets like a call: "IF p = 0 THEN p ERRETURN ENDIF ; p + 1"
     * loads p again (RL05), which is what the JPL I of routine_erreturn does by itself.
     * LIMIT: 5LEAV never comes back to the word behind its call (RM 12243), so nothing
     * that is known there is ever used on that way; at the label it is joined with the
     * jumps, which can only forget more. */
    {
        const ir_var *ra = em->a_var;
        const ir_var *rt = em->t_var;
        const ir_var *rz = em->z_var;
        const ir_var *rd = em->d_var;
        int rx = em->x_frees;
        if (s->kind == IRS_SUB_RETURN)
        {
            /* the end of a routine inside a routine: X := the return address kept in
             * the frame, back to the word after the call + 1 (NA2 464-465: LDX ,B -170 ;
             * JMP ,X 1). The registers are treated as behind the call of 5LEAV (the rule
             * above) - what is known behind this jump is measured only by NAA, which has
             * a SAA 0 behind it. */
            insn(em, "ldx ,b %d", frame_at(em, (int64_t)s->slot));
            insn(em, "jmp ,x 1");
            em->a_var = s->e ? NULL : ra;
            em->t_var = rt;
            em->z_var = rz;
            em->x_frees = 0;
            em->d_var = s->e ? NULL : rd;
            return;
        }
        ref(em, "jpl i", library(em, "5LEAV"));
        em->a_var = s->e ? NULL : ra;
        em->t_var = rt;
        em->z_var = rz;
        em->x_frees = rx;
        /* the pair A,D by the same rule (emit100_long.inc): kept behind a RETURN without
         * a value, unknown behind one with a value */
        em->d_var = s->e ? NULL : rd;
    }
}

/* ERRETURN: the error value into A, "JPL I (5ERET" (N100F 526-527: "9 ERRETURN" is SAA 11
 * ; JPL I; BE04 462-465 with a parameter as the value). 5ERET puts the value into ERRCODE
 * of the caller's stack element and comes back at the word after the caller's JPL (RM
 * 12243, 12268). */
static void routine_erreturn(emitter *em, const ir_stmt *s)
{
    if (em->rt->is_main || s->e == NULL)
    {
        refuse(em, "ERRETURN in the main program or without a value");
        return;
    }
    eval_16_of_4(em, s->e, "ERRETURN of a value that is not a 16-bit integer");
    if (em->sub != NULL)
    {
        /* inside a routine inside a routine (EZ4: "p ERRETURN" is JMP I ,B -171): through
         * the return word to the caller's own JPL I (5ERET), the word the ordinary return
         * JMP ,X 1 steps over */
        insn(em, "jmp i ,b %d", frame_at(em, (int64_t)em->sub->sub_slot));
        return;
    }
    ref(em, "jpl i", library(em, "5ERET"));
}

/*
 * Can control come to the end of the routine's statements?
 * Why it matters: the real compiler writes "JPL I (5LEAV" for ENDROUTINE only when it
 * can. BE01 "sub" ends with the JPL of its RETURN and nothing more (531). E 561-570: "IF a
 * > b THEN a RETURN ELSE b RETURN ENDIF" as the last statement has no JPL after it - and
 * the jump round the ELSE part, which is never run, IS written and points at the first
 * address word behind the code. BE04 462-465: "IF p = 0 THEN RETURN ENDIF ; p ERRETURN"
 * ends with the ERRETURN.
 * The rule here: a statement is reached by running into it or by a jump that is itself
 * reached. Nothing else is left out on the strength of this: code that is never run is
 * written as the real compiler writes it.
 * Limit: measured for RETURN and ERRETURN at the end and for IF with ELSE. A loop with no
 * way out but a RETURN inside was not measured; this rule says its end is not reached.
 */
static const ir_stmt *sub_skip(const emitter *em, const ir_routine *rt, const ir_stmt *s);

/* The walk over the statements from `first` up to (not including) `stop`; NULL: to the end.
 * The code of a routine inside a routine is left out (sub_skip): it stands in front of
 * this routine and is run by a call. */
static int end_walk(emitter *em, const ir_routine *rt, const ir_stmt *first, const ir_stmt *stop)
{
    char *reached = (char *)calloc((size_t)rt->nlabels + 1u, 1);
    const ir_stmt *s;
    int live = 1;
    int changed;

    if (reached == NULL)
    {
        refuse(em, "out of memory");
        return 1;
    }
    do
    {
        changed = 0;
        live = 1;
        for (s = first; s != stop; s = s->next)
        {
            const ir_stmt *skip = sub_skip(em, rt, s);
            if (skip != NULL)
            {
                s = skip;
                continue;
            }
            switch (s->kind)
            {
            case IRS_LABEL:
                if (reached[s->label])
                {
                    live = 1;
                }
                break;
            case IRS_JUMP:
            case IRS_JUMP_IF:
            case IRS_JUMP_UNLESS:
            case IRS_LOOP_UP:
            case IRS_LOOP_DOWN:
                if (live && !reached[s->label])
                {
                    reached[s->label] = 1;
                    changed = 1;
                }
                if (s->kind == IRS_JUMP)
                {
                    live = 0;
                }
                break;
            case IRS_RETURN:
            case IRS_ERRETURN:
                live = 0;
                break;
            /* a handler (emit100_on.inc): control never runs into it, it is jumped
             * round (ir.h, IRS_SUB_ENTRY); its body is run after a call that failed, and
             * its end goes back to that call - never on to the code behind the ENDON */
            /* the body of a FOR over a list (IRS_SUB_ENTRY with no `e`; a routine inside
             * the routine was left out by sub_skip) is the same: reached by the JPL of
             * each value, its end goes back behind that JPL (emit100_on.inc, for_entry) */
            case IRS_SUB_ENTRY:
                live = 1;
                break;
            case IRS_SUB_RETURN:
                live = 0;
                break;
            case IRS_SUB_END:
                break;
            case IRS_SUB_CALL:
                break; /* the body comes back to the word behind the call */
            default:
                break;
            }
        }
    } while (changed);
    free(reached);
    return live;
}

static int end_reached(emitter *em, const ir_routine *rt)
{
    return end_walk(em, rt, rt->body, NULL);
}

/* ---- a routine inside a routine ----------------------------------------------------- */

/*
 * WHAT THE REAL COMPILER WRITES (probes NA1 to NAC; the listings are in
 * docs/be-nd100/routine-patterns.md section 10):
 *   - the inner routine is a LOCAL SUBROUTINE with no stack element of its own. It stands
 *     IN FRONT OF the routine round it (and, for one in the main program, in front of the
 *     eight zero words), in the order of the source, with the words its own code needs
 *     (constants, addresses of data-elements) in a list of its own behind it (NA6: "STZ *
 *     3" behind the second inner routine, the address words of the call behind the outer
 *     one);
 *   - entry: COPY SL DX ; STX ,B t. t is a word of the OUTER frame, the first free one
 *     behind the parameters, the value word and the locals written so far; the
 *     parameters of the inner routine, its value word and its locals follow in the
 *     same frame (the front end lays them out);
 *   - exit, RETURN and ENDROUTINE: the out-value in A, LDX ,B t ; JMP ,X 1. The caller
 *     reached it with JPL, so L holds the word of the caller's "JPL I (5ERET" and X + 1
 *     skips it, as 5LEAV does;
 *   - the end of the routine is written only when control can reach it (NAA: no second
 *     return behind "0 RETURN").
 * The front end gives the inner routine as a jump round it, the SUB_ENTRY ... SUB_RETURN
 * ... SUB_END statements and the label of the jump; the back end writes the jump and the
 * label of neither.
 * LIMIT: one level, no handler and no array declared in the routine round it, no
 * ERRETURN and no call inside the inner routine (the front end's leave_slot, not
 * measured).
 */

/* The nested routine record of the SUB_ENTRY `sub_entry`, or NULL when it is not one (a
 * handler has a place for ERRCODE in `e`; a FOR over a list has `e` NULL and no record) */
static const ir_routine *sub_routine_of(const emitter *em, const ir_routine *rt,
                                        const ir_stmt *sub_entry)
{
    size_t i;
    if (sub_entry == NULL || sub_entry->kind != IRS_SUB_ENTRY || sub_entry->e != NULL)
    {
        return NULL;
    }
    for (i = 0; i < em->unit->nroutines; i++)
    {
        if (em->unit->routines[i].outer == rt &&
            em->unit->routines[i].sub_label == sub_entry->label)
        {
            return &em->unit->routines[i];
        }
    }
    return NULL;
}

/* `s` is the jump in front of the code of a routine inside the routine `rt`: returns the
 * routine record, and in *end the SUB_END that closes it. */
static const ir_routine *sub_region(const emitter *em, const ir_routine *rt, const ir_stmt *s,
                                    const ir_stmt **end)
{
    const ir_routine *sub;
    const ir_stmt *t;
    int depth = 0;
    if (s->kind != IRS_JUMP || s->next == NULL)
    {
        return NULL;
    }
    sub = sub_routine_of(em, rt, s->next);
    if (sub == NULL)
    {
        return NULL;
    }
    for (t = s->next; t != NULL; t = t->next)
    {
        if (t->kind == IRS_SUB_ENTRY)
        {
            depth++;
        }
        else if (t->kind == IRS_SUB_END && --depth == 0)
        {
            *end = t;
            return sub;
        }
    }
    return NULL;
}

/* If the statement `s` starts the code of a routine inside the routine `rt`, the last
 * statement that belongs to it (the label the jump round it goes to), else NULL. */
static const ir_stmt *sub_skip(const emitter *em, const ir_routine *rt, const ir_stmt *s)
{
    const ir_stmt *end;
    if (sub_region(em, rt, s, &end) == NULL)
    {
        return NULL;
    }
    if (end->next != NULL && end->next->kind == IRS_LABEL && end->next->label == s->label)
    {
        return end->next;
    }
    return end;
}

/* ---- one routine -------------------------------------------------------------------- */

/*
 * RULE: in a two-bank program (ir_unit.two_bank) the texts of a routine - the words of
 * its strings and of its OUTPUT formats - go into the data area, behind what is there
 * already, and take no words of the program area (routine_end).
 * WHY: PLANC-100 F writes them in data mode behind the routine: the format word 044464
 * of TB1 three times (LF in DMO, at data words 464 to 466), the strings 'abcdef',
 * '1234', 'QRST' and the formats of TB4 (data words 464 to 474); the words of the code
 * that reach them are LRD (tests/oracle100 TB1, TB4, the real listings).
 * LIMIT: the table of a CASE (a word for each value, with the address of code) was not
 * measured in a two-bank program and is refused there.
 */
static void print_texts(emitter *em)
{
    size_t i;
    int in_data = 0;
    for (i = em->first_text; i < ntexts; i++)
    {
        uint32_t k;
        if (em->unit->two_bank && texts[i].table)
        {
            refuse(em, "the table of a CASE in a two-bank program ($SEPARATE-DATA ON; not "
                       "measured)");
            return;
        }
        if (em->unit->two_bank && !in_data)
        {
            out(em, "\t.data\n");
            in_data = 1;
        }
        if (texts[i].table)
        {
            /* the table of a CASE: the address of the group of each value (emit100_case.inc) */
            const case_table *ct = &ctabs[texts[i].table - 1];
            out(em, "Lb%d:\n", texts[i].table - 1);
            for (k = 0; k < texts[i].len; k++)
            {
                out(em, "\t.word Ll%d\n", ct->labels[k] + em->ll_base);
            }
            continue;
        }
        out(em, "Lt%d:\n", (int)i);
        for (k = 0; k < texts[i].len; k += 2)
        {
            unsigned hi = (unsigned char)texts[i].text[k];
            unsigned lo = k + 1 < texts[i].len ? (unsigned char)texts[i].text[k + 1] : 0u;
            out(em, "\t.word 0x%04x\n", (hi << 8) | lo);
        }
    }
    if (in_data)
    {
        out(em, "\t.text\n");
    }
}

/* The address after the routine that was just laid out: its lines, its address words and
 * its texts. */
static int64_t routine_end(const emitter *em, int64_t start)
{
    int64_t end = start;
    size_t i;
    for (i = 0; i < em->nitems; i++)
    {
        if (em->items[i].kind != IT_LABEL && em->items[i].kind != IT_BREAK &&
            em->items[i].addr + 1 > end)
        {
            end = em->items[i].addr + 1;
        }
    }
    for (i = 0; i < em->nentries; i++)
    {
        if (em->entries[i].addr + entry_words(em, &em->entries[i]) > end)
        {
            end = em->entries[i].addr + entry_words(em, &em->entries[i]);
        }
    }
    for (i = em->first_text; i < ntexts && !em->unit->two_bank; i++)
    {
        end += texts[i].table ? (int64_t)texts[i].len : ((int64_t)texts[i].len + 1) / 2;
    }
    return end;
}

/* Sets the emitter up for a routine (the main program too): which routine it is and how
 * many words of parameters, value word and locals stand in front of the words for values
 * that wait. Returns 0 and refuses if the frame is not whole words. */
static int set_routine(emitter *em, const ir_routine *rt)
{
    if (rt->frame_size < 2u * (uint32_t)X_PARAM || rt->frame_size % 2u != 0)
    {
        refuse(em, "a routine whose frame is not whole words");
        return 0;
    }
    em->rt = rt;
    em->frame_words = (int)(rt->frame_size / 2u) - X_PARAM;
    em->temps = em->max_temps = 0;
    em->ntslots = em->ntstack = 0; /* the words for values that wait (slot_get) */
    em->ndeferred = 0;
    on_reset(em);                  /* emit100_on.inc: the handlers, and frame_words
                                           as it is in front of the first statement */
    arrays_reset(em);              /* emit100_arrays.inc: the arrays of the routine */
    em->ncase_pend = 0;            /* emit100_case.inc */
    em->case_skip = NULL;
    em->lpend = NULL; /* emit100_long.inc */
    em->d_var = em->d_before = NULL;
    em->f_var = em->f_before = NULL;
    em->x_frees = 0;
    em->block_at = 0;
    em->self_label = -1;
    return 1;
}

/* Clears what belongs to the routine just printed. The names Lp, Ll and Lk of the next
 * routine start after this one's (the three bases), so that every name is there once in
 * the text. */
static void finish_routine(emitter *em)
{
    em->lp_base += (int)em->nentries;
    em->ll_base += em->nlabels;
    em->lk_base += em->nskips;
    em->nitems = 0;
    em->nxl = 0;
    em->ncontents = 0;
    em->nentries = 0;
    em->nskips = 0;
    em->nlabels = 0;
    em->first_text = ntexts;
    free(em->label_addr);
    em->label_addr = NULL;
}

static int begin_routine(emitter *em, const ir_routine *rt)
{
    if (!set_routine(em, rt))
    {
        return 0;
    }
    em->self_label = rt->nlabels; /* one label more than the routine has: its entry */
    em->nlabels = rt->nlabels + 1;
    free(em->label_addr);
    em->label_addr = (int64_t *)calloc((size_t)rt->nlabels + 2u, sizeof *em->label_addr);
    if (em->label_addr == NULL)
    {
        refuse(em, "out of memory");
        return 0;
    }
    return 1;
}

/* The code of one routine inside the routine `rt`, at address `start`: entry, statements,
 * the return, then its own list of words and its texts. Returns the address after it. The
 * entry label is the "Lr" name of the routine's record: the call of the routine round it
 * goes through a word with that name (routine_word), as for any routine. */
static int64_t emit_sub(emitter *em, const ir_routine *rt, const ir_routine *sub,
                        const ir_stmt *sub_entry, const ir_stmt *end, int64_t start)
{
    const ir_stmt *s;
    const ir_stmt *last = NULL;

    const ir_hidden *h;
    for (h = rt->hidden; h != NULL; h = h->next)
    {
        /* the value of a store into BYTES (EZ9), a handler (EZ6), a FOR over a list (EZ7,
         * EZC) and the limit of a FOR over a range (EYI: "1:n+1" into -166, the first free
         * word behind the inner routine's -170 and -167) and a CASE selector (EYJ "n + 1"
         * into -167 behind -171 and -170) in the routine round it are built; the other
         * words were not measured */
        if (h->kind != IRH_FILL_VALUE && h->kind != IRH_HANDLER && h->kind != IRH_FOR_LIST &&
            h->kind != IRH_FOR_LIMIT && h->kind != IRH_CASE_SELECTOR)
        {
            break;
        }
    }
    if (h != NULL)
    {
        refuse(em, "a routine inside a routine that has a word of the frame of this kind "
                   "worked out once (not measured, BUGS.md nd100 D2)");
        return start;
    }
    /* An array declared in the routine round it is built the ordinary way (EZ8: "loc(1:3)"
     * declared in front of the inner routine, its address word at -171, the inner
     * routine's return word at -170, COPY SB DA ; AAA -165 ; AAA -1 ; STA ,B -171, the
     * count word 10). LIMIT: an array declared behind the inner routine was not measured. */
    if ((sub->in_size != 0 && sub->in_size != 2 && sub->in_size != 4) ||
        (sub->out_size != 0 && sub->out_size != 2 && sub->out_size != 4))
    {
        refuse(em, "a routine inside a routine with an in-value that is not one word or an "
                   "out-value that is not one word or 32 bits (not measured, BUGS.md nd100 D2)");
        return start;
    }
    /* RULE: a routine inside this inner routine is written in front of it, the innermost
     * first, each a local subroutine of the same outermost frame.
     * WHY: NR4 (outer, mid inside it, inner inside mid): inner at 474 with its return word
     * -171, mid at 504 with its return word -172, outer at 513; mid calls inner with "JPL I
     * inner ; JMP I ,B -172", and the word of that call is in the list behind mid (512). */
    for (s = sub_entry->next; s != end && !em->why; s = s->next)
    {
        const ir_stmt *iend;
        const ir_routine *inner = sub_region(em, rt, s, &iend);
        if (inner != NULL)
        {
            start = emit_sub(em, rt, inner, s->next, iend, start);
            s = iend;
        }
    }
    if (em->why)
    {
        return start;
    }
    if (!begin_routine(em, rt))
    {
        return start;
    }
    /* RULE: the words an inner routine uses for values that wait are not given back, and
     * everything the front end laid out behind that inner routine moves up by them.
     * WHY: NAE: the inner routine's (m + 1) * (m - 1) waits in -165 and the outer
     * routine's (n + 2) * inner(n + 3) in -164, not in -165 again; the count word is 7.
     * NAP: the second inner routine's return word is -164, behind the first one's waiting
     * word -165, and its waiting word is -161 behind its own three words. So the real
     * compiler lays the frame out as it goes and a waiting word is a word of the frame
     * from then on.
     * HOW: this inner routine's waiting words start behind the words the front end gave it
     * and behind the waiting words of the inner routines before it (pool_base); when it is
     * finished, every offset of the front end's frame from the end of its words on moves
     * up by the number of waiting words it used (em->shift, frame_peek).
     * LIMIT: measured with one and two inner routines (NAE, NAP); a local of the outer
     * routine declared behind an inner routine is moved the same way, not measured. */
    /* RULE: a word the front end made for a statement of this inner routine (the body
     * word of a FOR over a list, EYC) is not one of its words: it is taken as a value that
     * waits is, the first free word behind the inner routine's own words (-167 behind the
     * return word -170; hid_elsewhere in emit100_on.inc), so the words start at the
     * `before` of the first such word.
     * LIMIT: when the front end gave such words, anything laid out behind the inner
     * routine (a later inner routine, a word of the routine round it) is refused: where
     * the real compiler puts it was not measured. */
    {
        uint32_t top = sub->frame_size;
        for (h = rt->hidden; h != NULL; h = h->next)
        {
            for (s = sub_entry->next; s != end && s != NULL; s = s->next)
            {
                if (s == h->at)
                {
                    break;
                }
            }
            if (s == h->at && h->before < top)
            {
                top = h->before;
            }
        }
        if (top != sub->frame_size && rt->frame_size > sub->frame_size)
        {
            refuse(em, "a word of the frame laid out behind a routine inside a routine that "
                       "has a FOR over a list (not measured, BUGS.md nd100 D2)");
            return start;
        }
        em->pool_base = (int)(top / 2u) - X_PARAM + em->sub_cum;
    }
    em->max_frame = em->pool_base;
    em->sub = sub;
    insn(em, "copy sl dx");
    insn(em, "stx ,b %d", frame_at(em, (int64_t)sub_entry->slot));
    if (sub->in_slot >= 0) /* NA9: the in-value into its word, STA ,B -167 */
    {
        /* EZ1: a 32-bit in-value is the pair A,D: STD ,B -170 */
        insn(em, sub->in_size == 4 ? "std ,b %d" : "sta ,b %d", frame_at(em, sub->in_slot));
    }
    for (s = sub_entry->next; s != end; s = s->next)
    {
        if (s->kind == IRS_SUB_RETURN && s->next == end)
        {
            last = s;
        }
    }
    for (s = sub_entry->next; s != end && !em->why; s = s->next)
    {
        const ir_stmt *skip = sub_skip(em, rt, s);
        if (skip != NULL)
        { /* a routine inside this one: written in front of it, above */
            s = skip;
            continue;
        }
        if (s == last)
        {
            /* the return the front end puts at the end: written only when control can
             * reach it (NAA) */
            if (!end_walk(em, rt, sub_entry->next, last))
            {
                break;
            }
        }
        new_item(em, IT_BREAK);
        statement(em, s);
    }
    if (em->why)
    {
        em->sub = NULL;
        return start;
    }
    if (em->max_frame > em->pool_base && em->nshift < (int)(sizeof em->shift / sizeof em->shift[0]))
    {
        em->shift[em->nshift].from = (int64_t)sub->frame_size;
        em->shift[em->nshift].words = em->max_frame - em->pool_base;
        em->nshift++;
        em->sub_cum += em->max_frame - em->pool_base;
    }
    settle(em, start);
    if (em->why)
    {
        em->sub = NULL;
        return start;
    }
    out(em, "Lr%d:\t\t\t# %s (inside %s)\n", (int)(sub - em->unit->routines),
        sub->name ? sub->name : "", rt->name ? rt->name : "");
    print_routine(em);
    print_texts(em);
    start = routine_end(em, start);
    em->sub = NULL;
    finish_routine(em);
    return start;
}

/* Every routine inside `rt`, in the order of the source, in front of `rt`'s own code. */
static int64_t emit_subs(emitter *em, const ir_routine *rt, int64_t start)
{
    const ir_stmt *s;
    const ir_stmt *end;
    em->nshift = 0;
    em->sub_cum = 0;
    for (s = rt->body; s && !em->why; s = s->next)
    {
        const ir_routine *sub = sub_region(em, rt, s, &end);
        if (sub == NULL)
        {
            continue;
        }
        start = emit_sub(em, rt, sub, s->next, end, start);
        s = end;
    }
    return start;
}

/* The head of a routine: 5ENTR, or 5INIT with the stack of its own and the copy of the
 * parameters (probes NI1 to NI4). */
static void routine_head(emitter *em, const ir_routine *rt)
{
    if (rt->stack != NULL)
    {
        /* A ROUTINE WITH A STACK OF ITS OWN (probes NI1 to NI4; routine-patterns.md section
         * 12): 5INIT in place of 5ENTR, and behind it the same five words as the main program
         * has - the count, the address of the array, its length in words, two zeros. The
         * parameters and the value word were written by the caller into the element that
         * 5INIT leaves behind: they are copied from there, and an in-value, which is in A
         * at the entry, waits in word 4 of the head meanwhile:
         *     STA ,B -174 ; LDX ,B -177 ; LDX ,X -176 ; LDA ,X 6 ; STA ,B -172 ; ... ;
         *     LDA ,B -174 ; STA ,B (the in-value word)                         (NI3 633-645)
         * With no parameters and no value word nothing is copied (NI1). */
        int words = (int)(rt->param_bytes / 2u);
        int w;
        if (em->dbg_src != NULL)
        {
            em->dbg_pending = rt->stack_line; /* -g: 5INIT and its words are the code of INISTACK */
        }
        ref(em, "jpl i", library(em, "5INIT"));
        new_item(em, IT_FRAME);
        insn(em, ".word Lv%d", (int)(rt->stack - em->unit->vars));
        insn(em, ".word %" PRIu64, (uint64_t)(rt->stack->size / 2u));
        insn(em, ".word 0");
        insn(em, ".word 0");
        if (rt->in_slot >= 0)
        {
            insn(em, "sta ,b %d", B_FIRST - 2);
        }
        if (words > 0)
        {
            insn(em, "ldx ,b %d", B_FREES - 1); /* PREVB, -177: the element of the caller */
            insn(em, "ldx ,x %d", B_FREES);     /* its FREES, -176: where the caller wrote */
            for (w = 0; w < words; w++)
            {
                insn(em, "lda ,x %d", X_PARAM + w);
                insn(em, "sta ,b %d", B_FIRST + w);
            }
        }
        if (rt->in_slot >= 0)
        {
            insn(em, "lda ,b %d", B_FIRST - 2);
            insn(em, "sta ,b %d", frame_at(em, rt->in_slot));
        }
    }
    else
    {
        ref(em, "jpl i", library(em, "5ENTR"));
        new_item(em, IT_FRAME);
    }
}

/* The in-value of a routine and the entry code of its arrays. Returns 0 when it was refused. */
static int routine_in_value(emitter *em, const ir_routine *rt)
{
    if (rt->stack != NULL)
    {
        ; /* the head is written above */
    }
    else if (em->narr > 0 && rt->in_slot >= 0)
    {
        /* RULE: with arrays declared in the routine the in-value waits in word 4 of the
         * head, B - 174B, while the entry code of the arrays uses A, and goes to its own
         * word behind it.
         * WHY: tests/oracle100 LVR 462-471: STA ,B -174 ; COPY SB DA ; AAA ... STA ,B
         * array ; LDA ,B -174 ; STA ,B -171 (the in-value word).
         * LIMIT: a one-word in-value; a 32-bit one is not measured and is refused. */
        if (rt->in_size != 2)
        {
            refuse(em, "a 32-bit in-value in a routine with arrays declared inside it (not "
                       "measured)");
            return 0;
        }
        insn(em, "sta ,b %d", B_FIRST - 2);
        array_entry(em);
        insn(em, "lda ,b %d", B_FIRST - 2);
        insn(em, "sta ,b %d", frame_at(em, rt->in_slot));
    }
    else
    {
        if (rt->in_slot >= 0 && rt->in_size == 6)
        {
            /* a REAL in-value: T,A,D into its three words; `@` is then known to be in T,A,D
             * (RH02: `@ + @` is STF ,B -172 ; FAD ,B -172) */
            insn(em, "stf ,b %d", frame_at(em, rt->in_slot));
        }
        else if (rt->in_slot >= 0 && rt->in_size == 4)
        {
            /* a 32-bit in-value: A,D into its two words - "twice" starts STD ,B -172 and
             * goes on with the pair known to hold @ (LE 511-512; emit100_long.inc) */
            insn(em, "std ,b %d", frame_at(em, rt->in_slot));
        }
        else if (rt->in_slot >= 0)
        {
            insn(em, "sta ,b %d", frame_at(em, rt->in_slot)); /* BE01 537: STA ,B -172 */
        }
        array_entry(em); /* the arrays of the routine (emit100_arrays.inc) */
    }
    return 1;
}

/* The statements of a routine, except the routines inside it, which are written in front. */
static void routine_statements(emitter *em, const ir_routine *rt)
{
    const ir_stmt *s;

    for (s = rt->body; s && !em->why; s = s->next)
    {
        const ir_stmt *skip = sub_skip(em, rt, s);
        if (skip != NULL)
        { /* a routine inside this one: written in front of it */
            s = skip;
            continue;
        }
        new_item(em, IT_BREAK);
        statement(em, s);
    }
}

/* One routine that is not the main program, at address `start`. Returns the address
 * after it. The shape is at the top of this file. */
static int64_t emit_routine(emitter *em, const ir_routine *rt, int64_t start)
{
    if (rt->external) /* IMPORT: no code here (emit100_mod.inc) */
    {
        return start;
    }
    if (rt->standard && (rt->stack != NULL || rt->in_size != 0 || em->sub != NULL))
    {
        refuse(em, "a STANDARD routine with INISTACK or an in-value (not measured, BUGS.md "
                   "nd100 D2)");
        return start;
    }
    if (rt->stack != NULL &&
        (rt->stack->external || !rt->stack->is_array || rt->stack->lower != 0 ||
         rt->stack->elem_size != 2 || rt->param_bytes % 2u != 0 || rt->arrays != NULL ||
         rt->in_size >= 4 || em->sub != NULL))
    {
        refuse(em, "INISTACK in a routine with an array that is not an INTEGER ARRAY of this "
                   "module starting at index 0, with arrays declared in it, with a 32-bit "
                   "or REAL in-value, or with a routine inside it (not measured, BUGS.md "
                   "nd100 D2)");
        return start;
    }
    if ((rt->in_size != 0 && rt->in_size != 2 && rt->in_size != 4 &&
         !(rt->in_size == 6 && rt->in_real) && !(rt->in_size == 8 && rt->in_real == IR_REAL_D)) ||
        (rt->out_size != 0 && rt->out_size != 2 && rt->out_size != 4 &&
         !(rt->out_size == 6 && rt->out_real) &&
         !(rt->out_size == 8 && rt->out_real == IR_REAL_D)))
    {
        refuse(em, "a routine with an in-value or out-value that is not one word, a 32-bit "
                   "value or a REAL");
        return start;
    }
    start = emit_subs(em, rt, start); /* in front of this routine */
    if (em->why)
    {
        return start;
    }
    if (!begin_routine(em, rt))
    {
        return start;
    }
    if (em->sub_cum > 0)
    { /* behind the words the inner routines used (NAE) */
        em->pool_base += em->sub_cum;
        em->max_frame = em->pool_base;
    }

    label(em, em->self_label);
    /* RULE: a STANDARD routine is entered with COPY SL DX, not COPY AD1 SL DX: the caller
     * writes no word behind the call (NS1 460-461, docs/be-nd100/routine-patterns.md 13). */
    insn(em, rt->standard ? "copy sl dx" : "copy ad1 sl dx");
    routine_head(em, rt);
    if (!routine_in_value(em, rt))
    {
        return start;
    }
    routine_statements(em, rt);
    pair_t_drop(em); /* no T that waits goes over the end of the body */
    if (!em->why && end_reached(em, rt))
    {
        new_item(em, IT_BREAK);
        ref(em, "jpl i", library(em, "5LEAV"));
    }
    on_routine_end(em); /* emit100_on.inc: every word the front end made has come */
    if (em->why)
    {
        return start;
    }
    settle(em, start);
    if (em->why)
    {
        return start;
    }
    /* EXPORT: an ENTR group with the name at the first word of the routine
     * (tests/oracle100 MA2, listing 14, 24, 37: ENTR ADDONE in front of COPY AD1 SL DX;
     * emit100_mod.inc) */
    if (rt->exported)
    {
        mod_export(em, rt->name, rt->alias, 0);
        if (em->why)
        {
            return start;
        }
    }
    out(em, "Lr%d:\t\t\t# %s\n", (int)(rt - em->unit->routines), rt->name ? rt->name : "");
    print_routine(em);
    {
        char label[24];
        snprintf(label, sizeof label, "Lr%d", (int)(rt - em->unit->routines));
        dbg_routine(em, rt, label);
    }
    print_texts(em);
    start = routine_end(em, start);
    finish_routine(em);
    return start;
}
