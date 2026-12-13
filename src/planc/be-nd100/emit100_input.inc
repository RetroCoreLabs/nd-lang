/*
 * emit100_input.inc - INPUT(device, format, place) on the ND-100: the library routines 5INI4
 * (a number) and 5INBY (a text) of PLANC-1BANK, called the way PLANC-100 F calls them.
 * Included by emit100.c.
 *
 * WHAT THE REAL COMPILER WRITES (PLANC-100 F under SINTRAN on nd100x, linked by BRF-LINKER
 * with PLANC-1BANK; tests/oracle100 NIN1 to NIN4, the code is BRF-LINKER's LIST-BRF-CODE):
 *
 *   The head is the head of OUTPUT (output_head in emit100.c): the device at X+6, the
 *   format text as three words at X+7.
 *
 *   A number, "INPUT(1,'I4',n)" with n a 16-bit INTEGER of the module (NIN3 500-515):
 *       SAA 1 ; LDX ,B -176 ; STA ,X 6 ; SAA 1 ; SWAP CLD SA DD ; LDT * ; STF ,X 7
 *       JPL I (5INI4 ; JPL I (5ERET
 *       STA ,B -172                  A, the number of characters read, into a word of the frame
 *       LDX ,B -176 ; LDD ,X 12      the number read: the two words at X+12 (A high, D low)
 *       COPY SD DA ; STA I n         the low word into the INTEGER
 *   The word for A is taken even when the value is not used (NIN3, NIN4); it is the first
 *   free word behind the locals: -172 in a main program with no locals (NIN1, NIN3), -170
 *   in a routine whose locals take -172 and -171 (NIN4 475). A local INTEGER is stored with
 *   STA ,B (NIN4 501: STA ,B -172).
 *   "INPUT(1,'I8',n) =: got" (NIN1 506-516) is the same and then LDA ,B -172 ; STA I got.
 *
 *   A text, "INPUT(1,'A4',b)" with b a BYTES (NIN3 516-531, NIN2 520-536, NIN4 502-515): the
 *   three words of the BYTES at X+12 exactly as for OUTPUT of it (statement_output_text),
 *   then JPL I (5INBY ; JPL I (5ERET. A, the number of characters read, is used as it comes
 *   back: "INPUT(1,'A8',who) =: got" is ... JPL I (5ERET ; STA I got (NIN2 534-536).
 *
 * What the programs printed (the same on the real chain): NIN1 with "21" typed prints 42 and
 * 2; NIN2 with "ronny" prints "ronny   " and 5 (the rest of the BYTES is made blank); NIN3
 * and NIN4 with "1234abcd" read 1234 and "abcd" from the one line.
 *
 * A BOOLEAN of the module, "INPUT(1,L1,b)" (NIND 476-512): the head, JPL I (5INBO ; JPL I
 * (5ERET ; STA ,B t ; LDX ,B -176 ; LDA ,X 12 ; STA I b - one word at X+12, not two.
 * An INTEGER4 that is a local (NINE 461-475): ... STA ,B t ; LDX ,B -176 ; LDD ,X 12 ; STD ,B q.
 * A REAL that is a local (NINH 461-513): input_real, with LDF ,B g and STF ,B g.
 *
 * An element of an INTEGER ARRAY of the module, the index a constant or a data-element (NIN6
 * 521-522, 540-541): COPY SD DA ; LDX I i ; STA ,X I ia. An INTEGER4 of the module (NIN7
 * 604-605): LDD ,X 12 ; STD I q. A REAL8: input_real8 below.
 *
 * LIMIT: what was measured - a whole 16-bit INTEGER and a whole BYTES of the module or of
 * the frame, the element and the INTEGER4 above, the value only straight into a data-element
 * of the module. The front end
 * refuses the rest on the ND-100 (src/planc/fe/lower.c, lower_input; BUGS.md nd100 D46); what
 * reaches this file in another shape is refused here.
 */

/* 1: e is a whole data-element of the module, not a record and not imported (the address
 * word of the list is the place: STD I q, LDA (d)) */
static int input_module_var(const ir_expr *e)
{
    return e->kind == IRX_VAR && e->var != NULL && e->value == 0 && !e->var->is_record &&
           !e->var->external;
}

/* INPUT of a number into a 16-bit INTEGER. value = 1: A is left holding the number of
 * characters read (LDA ,B t, NIN1 515). */
static void input_int(emitter *em, const ir_stmt *s, int value)
{
    const ir_expr *place = s->e2;
    int t;
    int32_t k = 0;
    elem el;
    comp rc;
    int is_elem = 0;
    int is_comp = 0;
    int early = 0;  /* the index "i + c" into X before the count is saved (NING) */
    int t2 = 0;
    memset(&el, 0, sizeof el);
    memset(&rc, 0, sizeof rc);
    if (place != NULL && place->kind == IRX_ELEM && place->size == 2 && !value)
    {
        /* an element of a word array of the module, the index a constant or a data-element
         * of the module (NIN6 521-522: LDX I i ; STA ,X I ia; 540-541: SAX 1 ; STA ,X I ia) */
        if (!elem_of(em, place, &el))
        {
            return;
        }
        /* a data-element of the module plus or minus a small constant as the index
         * (NING 515-525): LDX I i ; AAX 1 behind 5ERET, then STA ,B t ; STX ,B t2 ; LDX ,B
         * -176 ; LDD ,X 12 ; COPY SD DA ; LDX ,B t2 ; STA ,X I ia */
        if (!el.bytes && !el.rec && !el.through_frame && el.idx != NULL &&
            (el.idx->kind == IRX_ADD || el.idx->kind == IRX_SUB) && el.idx->b != NULL &&
            is_const(el.idx->b, &k) && (int16_t)k >= -128 && (int16_t)k <= 127 &&
            is_global(em, el.idx->a))
        {
            early = 1;
        }
        else if (el.bytes || el.rec || el.through_frame ||
                 (!is_const(el.idx, &k) && !is_global(em, el.idx)))
        {
            refuse(em, "INPUT on the ND-100 into this kind of element (not measured, BUGS.md "
                       "nd100 D46)");
            return;
        }
        is_elem = 1;
    }
    else if (place != NULL && place->kind == IRX_VAR && place->var != NULL &&
             place->var->is_record && place->size == 2 && !value && !place->is_bool &&
             !place->real && rec_comp(em, place, &rc, 0) && rc.kind == RC_MODULE)
    {
        /* a one-word component of a record of the module (NINF 512-517): the number into A
         * as for a data-element, then LDX * r ; STA ,X k */
        is_comp = 1;
    }
    else if (place != NULL && place->is_bool && !(place->size == 2 && !value &&
                                                    input_module_var(place)))
    {
        refuse(em, "INPUT on the ND-100 into a BOOLEAN that is not a data-element of the "
                   "module (not measured, BUGS.md nd100 D46)");
        return;
    }
    else if (place == NULL ||
             !((place->size == 2 && (is_global(em, place) || is_local(em, place))) ||
               (place->size == 4 && !value && !place->real &&
                (input_module_var(place) || place->kind == IRX_LOCAL))))
    {
        refuse(em, "INPUT on the ND-100 into a place that is not a 16-bit data-element of the "
                   "module or of the routine, or an INTEGER4 of the module (not measured, "
                   "BUGS.md nd100 D46)");
        return;
    }
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, place->is_bool ? "5INBO" : "5INI4"));
    error_exit(em, s->handler); /* JPL I (5ERET, as behind 5UTI4 */
    if (em->why)
    {
        return;
    }
    /* A, the number of characters read, waits in the first free word behind the locals
     * (NIN1 510, NIN4 475), also when nobody uses it (NIN3 511) */
    if (early)
    {
        index_to_x(em, el.idx);
    }
    t = slot_get(em, 1);
    insn(em, "sta ,b %d", t);
    if (early)
    {
        t2 = slot_get(em, 1);
        insn(em, "stx ,b %d", t2);
    }
    need_x(em);                            /* the call lost X: LDX ,B -176 (NIN1 511) */
    if (place->is_bool)
    {
        insn(em, "lda ,x %d", X_PARAM + 4); /* the BOOLEAN read: one word (NIND 511) */
        ref(em, "sta i", address_of_x(em, place));
        slot_free(em, t);
        return;
    }
    insn(em, "ldd ,x %d", X_PARAM + 4);    /* the number read, two words at X+12 */
    if (place->size == 4)
    {
        /* an INTEGER4: both words, STD I q of the module (NIN7 604-605), STD ,B q of the
         * frame (NINE 475) */
        if (place->kind == IRX_LOCAL)
        {
            insn(em, "std ,b %d", frame_at(em, place->value));
        }
        else
        {
            ref(em, "std i", address_of_x(em, place));
        }
        slot_free(em, t);
        return;
    }
    insn(em, "copy sd da");                /* its low word into A */
    if (is_elem && early)
    {
        insn(em, "ldx ,b %d", t2);
        elem_op(em, "sta", &el);
        slot_free(em, t2);
    }
    else if (is_elem)
    {
        index_to_x(em, el.idx);
        elem_op(em, "sta", &el);
    }
    else if (is_comp)
    {
        rec_op(em, "sta", &rc);
    }
    else if (is_local(em, place))
    {
        place_op(em, "sta", place);        /* NIN4 501: STA ,B -172 */
    }
    else
    {
        ref(em, "sta i", address_of_x(em, place)); /* NIN1 514: STA I n */
    }
    if (value)
    {
        insn(em, "lda ,b %d", t);          /* NIN1 515: LDA ,B -172 */
    }
    slot_free(em, t);
}

/* INPUT of a text into a whole BYTES: the call of OUTPUT of that BYTES with 5INBY in the
 * place of 5UTBY. A holds the number of characters read behind it. */
static void input_text(emitter *em, const ir_stmt *s)
{
    const ir_expr *t = s->e2;
    /* the measured shapes: a BYTES of the module (NIN3: b(0:3); NIN2: who(1:8)) and a BYTES
     * of the frame (NIN4: c(0:3)). Not a record component, not imported, not a parameter. */
    if (t == NULL || t->kind != IRX_ADDR_ARR || t->a == NULL ||
        !((t->a->kind == IRX_VAR && t->a->var && !t->a->var->is_record &&
           !t->a->var->external) ||
          (t->a->kind == IRX_DESC && t->a->var == NULL)))
    {
        refuse(em, "INPUT on the ND-100 into this kind of BYTES (not measured, BUGS.md nd100 "
                   "D46)");
        return;
    }
    em->text_lib = "5INBY";
    statement_output_text(em, s);
    em->text_lib = NULL;
}

/* The value of INPUT, as the value stored by "INPUT(...) =: v" (statement_eval sets
 * io_value_ok for that shape only): the statement is written and A holds the number of
 * characters read. */
static void input_value(emitter *em, const ir_expr *e)
{
    if (!em->io_value_ok || e->io == NULL)
    {
        refuse(em, "the value of INPUT on the ND-100 anywhere but stored straight into a "
                   "data-element of the module (not measured, BUGS.md nd100 D46)");
        return;
    }
    em->io_value_ok = 0;
    if (e->io->kind == IRS_INPUT_INT)
    {
        input_int(em, e->io, 1);
    }
    else if (e->io->kind == IRS_INPUT_TEXT)
    {
        input_text(em, e->io); /* A as 5INBY gives it back (NIN2 536) */
    }
    else
    {
        refuse(em, "the value of OUTPUT on the ND-100 (not measured)");
    }
}

/* INPUT of a number into a REAL8 (NIN8 501-513, the code is BRF-LINKER's LIST-BRF-CODE): the
 * head of OUTPUT, then the ADDRESS of the REAL8 at X+12 and the library routine 5INRE, which
 * writes the four words itself:
 *     SAA 1 ; LDX ,B -176 ; STA ,X 6 ; SAA 4 ; SWAP CLD SA DD ; LDT * ; STF ,X 7
 *     LDA (d) ; STA ,X 12 ; JPL I (5INRE ; JPL I (5ERET
 * Nothing is stored behind the call (no word for A, as 5INI4 has). With "000012.625" typed
 * at 'F10.3' the program prints 12.625 (NIN8.out). The address in A, by the place
 * (tests/oracle100, typed text 000012.625, each prints 12.625):
 *     a data-element of the module   LDA (d)                                  (NIN8)
 *     a REAL8 local of a routine     COPY SB DA ; AAA -172                    (R8N33 line 6)
 *     w(1), w a REAL8 ARRAY of the   LDA (w) ; AAA 4 - the word of w is the   (R8N36 line 7)
 *       module, lowest index 1         address of w(0)
 *     a REAL8 WRITE parameter        LDA ,B -172 - the word holds the address (R8N38 line 6)
 *     w(i), i an INTEGER of the      LDA I i ; SHA 2 ; STA ,B t ; LDA (w) ;   (R8N39 line 9)
 *       module                         ADD ,B t
 *     a REAL8 value parameter        LDA ,B -172, as the WRITE parameter      (R8N40 line 6)
 *     a(1), a REAL8 ARRAY parameter  LDA ,B -172 ; AAA 4                      (R8N41 line 6)
 *     a(i), i an INTEGER of the      LDA I i ; SHA 2 ; STA ,B t ; LDA ,B -172 (R8N42 line 7)
 *       module                         ; ADD ,B t
 *     m(1), m(i), m a REAL8 ARRAY    the same through m's frame word           (R8N43 line 6,
 *       declared in the routine                                                R8N44 line 7)
 *     p.x, a component at word 1 of  LDA (p) ; AAA 1                          (R8N45 line 12)
 *       a record of the module
 *     p.y, the same at word 5         LDA (p) ; AAA 5                          (R8N4B line 13)
 *     w(j), j an INTEGER local        LDA ,B j ; SHA 2 ; STA ,B t ; LDA (w) ;  (R8N46 line 9)
 *                                       ADD ,B t
 *     w(i + 1), i of the module       LDA I i ; AAA 1 ; SHA 2 ; STA ,B t ;     (R8N47 line 9)
 *                                       LDA (w) ; ADD ,B t
 *     r.x, r a record local, x at     COPY SB DA ; AAA -172 ; AAA 1 - the      (R8N48 line 12)
 *       word 1                          start of the record, then the word
 *     r.x, x at word 0                COPY SB DA ; AAA -172                    (R8N4E line 12)
 *     q.x, q a record WRITE           LDA ,B -172 ; AAA 1 - the frame word     (R8N49 line 10)
 *       parameter, x at word 1          holds the record's address
 *     q.x, x at word 0                LDA ,B -172, as a REAL8 parameter        (R8N4F line 10)
 *     p.x, x at word 0 of a record    LDA (p)                                  (R8N4I line 12)
 *       of the module
 *     w(n), n an INTEGER value        LDA ,B -172 ; SHA 2 ; STA ,B t ; LDA (w) (R8N4C line 6)
 *       parameter                       ; ADD ,B t - as w(j)
 *     w(l), l an INTEGER4 of the      LDD I l ; COPY SD DA ; SHA 2 ; STA ,B t  (R8N4K line 9)
 *       module                          ; LDA (w) ; ADD ,B t
 *     ar(i).x, ar(j).x, ar(2).x,      r8_aelem_in_ok (emit100_real8.inc)       (R8N4A, R8N4L,
 *       elements of an ARRAY of                                                 R8N4D, R8N4M)
 *       records of the module
 * LIMIT: those forms only; other index forms (a call, a parameter array's element with
 * another index), a record inside a record are refused by name (BUGS.md nd100 D46, B3). A
 * REAL: input_real below. */

/* w(l), w a REAL8 ARRAY of the module with one dimension and l an INTEGER4 data-element of
 * the module: the front end gives the index as the 4-byte data-element itself. Its address
 * (R8N4K line 9): LDD I l ; COPY SD DA ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t - the low
 * word of l, then as w(i). */
static int input_r8_long_elem(const ir_expr *p)
{
    const ir_expr *ix = p->b;
    return p->kind == IRX_ELEM && p->real == IR_REAL_D && p->size == 8 && p->a != NULL &&
           p->a->kind == IRX_VAR && p->a->var != NULL && p->a->var->is_array &&
           !p->a->var->external && !p->a->var->is_record && p->a->value % 2 == 0 && ix != NULL &&
           ix->kind == IRX_VAR && ix->size == 4 && !ix->real && ix->shape == 0 &&
           ix->value == 0 && ix->var != NULL && !ix->var->is_record && !ix->var->is_array;
}

static void input_r8_long_elem_addr(emitter *em, const ir_expr *p)
{
    int t;
    int word = base_word_eq(em, p->a->var, bytes_index0(p->a->value), p->a->equiv);
    long_eval(em, p->b);
    insn(em, "copy sd da");
    insn(em, "sha 2");
    em->a_var = NULL;
    em->d_var = NULL;
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    ref(em, "lda", word);
    insn(em, "add ,b %d", t);
    temp_put(em);
    em->a_var = NULL;
}

static int input_real8_place_ok(emitter *em, const ir_expr *p)
{
    if (input_module_var(p) || r8_is_local(p))
    {
        return 1; /* NIN8, R8N33 */
    }
    if (r8_is_ref(p))
    {
        /* R8N38 a WRITE parameter, R8N40 a value parameter, R8N4F q.x at word 0 of a record
         * WRITE parameter: LDA ,B -172 */
        return 1;
    }
    if (r8_is_pelem(p))
    {
        /* an element of a REAL8 ARRAY parameter or of one declared in the routine, through
         * its frame word: a(1) LDA ,B -172 ; AAA 4 (R8N41, m(1) R8N43), a(i) LDA I i ; SHA 2 ;
         * STA ,B t ; LDA ,B -172 ; ADD ,B t (R8N42, m(i) R8N44); i an INTEGER of the module
         * only, as for w(i) */
        int32_t k;
        const ir_expr *ix = index_16(p->b);
        return is_const(ix, &k) || is_global(em, ix);
    }
    if (r8_is_comp2(p))
    {
        return 1; /* o.i.x, a record inside a record of the module: LDA (o) ; AAA 1 ; AAA 1 (R8N4H) */
    }
    if (r8_is_comp(p) || r8_is_comp0(p))
    {
        return 1; /* p.x of a record of the module: LDA (p) ; AAA 1 (R8N45), LDA (p) (R8N4I) */
    }
    if (r8_is_refcomp(p))
    {
        return 1; /* q.x of a record WRITE parameter: LDA ,B -172 ; AAA 1 (R8N49) */
    }
    if (r8_is_lcomp(p))
    {
        return 1; /* r.x of a record local: COPY SB DA ; AAA -172 ; AAA 1 (R8N48, R8N4E) */
    }
    if (r8_aelem_in_ok(em, p))
    {
        return 1; /* ar(i).x: the address of ar(i), then AAA w (R8N4A, R8N4D, R8N4L, R8N4M) */
    }
    if (r8_melem(p))
    {
        int32_t k;
        const ir_expr *ix = index_16(p->b);
        /* R8N36 w(1), R8N39 w(i), R8N46 w(j) with j an INTEGER local (LDA ,B j), R8N4C w(n)
         * with n a value parameter, R8N47 w(i + 1) (LDA I i ; AAA 1) */
        /* R8N4J w(f(2)), f a routine of the module with one INTEGER value parameter and an
         * INTEGER out-value, its argument a constant */
        if (ix->kind == IRX_CALL)
        {
            return ix->callee != NULL && !ix->callee->standard && !ix->callee->external &&
                   ix->a == NULL && ix->b == NULL && ix->handler == 0 && ix->nargs == 1 &&
                   ix->args[0].e != NULL && is_const(ix->args[0].e, &k);
        }
        return (is_const(ix, &k) && k >= 0 && k <= 31) || is_global(em, ix) ||
               input_plain_local(ix) ||
               (ix->kind == IRX_ADD && is_global(em, ix->a) && is_const(ix->b, &k));
    }
    return input_r8_long_elem(p); /* R8N4K w(l), l an INTEGER4 of the module */
}

static void input_real8(emitter *em, const ir_stmt *s)
{
    const ir_expr *place = s->e2;
    if (place == NULL || place->real != IR_REAL_D || !input_real8_place_ok(em, place))
    {
        refuse(em, "INPUT on the ND-100 into this kind of REAL8 (not measured, BUGS.md nd100 "
                   "D46)");
        return;
    }
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    if (r8_melem(place) && index_16(place->b)->kind == IRX_CALL)
    {
        /* w(f(2)) (R8N4J line 10): the call moves FREES past the words the head wrote, as a
         * call in the number of OUTPUT does (block_at; frees_add): COPY SX DA ; AAA 12 ; STA
         * ,B -176 ; the call ; STA ,B -172 ; LDA ,B -176 ; AAA -12 ; STA ,B -176 ; LDA ,B
         * -172, then as w(i) */
        em->block_at = X_PARAM + 4;
        r8_melem_addr(em, place);
        em->block_at = 0;
    }
    else if (r8_melem(place))
    {
        r8_melem_addr(em, place);
    }
    else if (input_r8_long_elem(place))
    {
        input_r8_long_elem_addr(em, place); /* R8N4K line 9 */
    }
    else if (r8_aelem_in_ok(em, place))
    {
        r8_aelem_addr(em, place); /* R8N4A, R8N4D, R8N4L, R8N4M line 13 */
    }
    else if (r8_is_comp0(place))
    {
        r8_lda_addr(em, place); /* R8N4I line 12 */
    }
    else if (r8_is_comp2(place))
    {
        r8_comp2_addr(em, place); /* R8N4H line 16 */
    }
    else if (r8_is_refcomp(place) || r8_is_lcomp(place))
    {
        r8_comp_addr(em, place); /* R8N49 line 10, R8N48 line 12 */
    }
    else
    {
        r8_operand_addr(em, place, 0);
    }
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5INRE"));
    error_exit(em, s->handler);
}

/* INPUT of a number into a REAL data-element of the module (NIN5 503-535, NIN9, NINA; the code
 * is BRF-LINKER's LIST-BRF-CODE). The REAL is first made a REAL8 in the stack element exactly
 * as for OUTPUT of it (statement_output_real), 5INRE reads into those four words, and the
 * REAL8 is made a REAL again and stored:
 *     SAA 1 ; LDX ,B -176 ; STA ,X 6 ; SAA 3 ; SWAP CLD SA DD ; LDT * ; STF ,X 7
 *     LDF I g ; JPL I (5RCVD ; JPL I (5ERET
 *     COPY SA DX ; LDF ,X 0 ; STF ,B -172 ; LDA ,X 3 ; STA ,B -167
 *     COPY SB DA ; AAA -172 ; LDX ,B -176 ; STA ,X 12 ; JPL I (5INRE ; JPL I (5ERET
 *     STA ,B -166                  A, the number of characters read, behind the four words
 *     LDX ,B -176 ; LDA ,X 12 ; JPL I (5DCVR ; JPL I (5ERET ; STF I g
 * The old value of g is read and made a REAL8 although 5INRE writes over it. An INPUT of a
 * REAL leaves nothing of its line for the next INPUT: the next one waits for a new line
 * (NINB; docs/real-compiler-faults.md). With "0012.500" and "+1.25000E+01" typed as two
 * lines NIN5 prints 12.500 twice.
 * LIMIT: a REAL of the module only; a local, an element, a component and the value of INPUT
 * are refused by name (BUGS.md nd100 D46). */
static void input_real(emitter *em, const ir_stmt *s)
{
    const ir_expr *place = s->e2;
    int d;
    int t;
    if (place == NULL || place->real != IR_REAL_F || place->size != 6 ||
        !(input_module_var(place) || place->kind == IRX_LOCAL))
    {
        refuse(em, "INPUT on the ND-100 into a REAL that is not a data-element of the module "
                   "(not measured, BUGS.md nd100 D46)");
        return;
    }
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    em->block_at = X_PARAM + 4;
    real_eval(em, place);
    em->block_at = 0;
    ref(em, "jpl i", library(em, "5RCVD"));
    error_exit(em, s->handler);
    d = slot_get(em, 4);
    insn(em, "copy sa dx");
    insn(em, "ldf ,x 0");
    insn(em, "stf ,b %d", d);
    insn(em, "lda ,x 3");
    insn(em, "sta ,b %d", d + 3);
    insn(em, "copy sb da");
    insn(em, "aaa %d", d);
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5INRE"));
    error_exit(em, s->handler);
    if (em->why)
    {
        return;
    }
    t = slot_get(em, 1);
    insn(em, "sta ,b %d", t);
    need_x(em);
    insn(em, "lda ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5DCVR"));
    error_exit(em, s->handler);
    if (place->kind == IRX_LOCAL)
    {
        insn(em, "stf ,b %d", frame_at(em, place->value)); /* NINH 513: STF ,B -172 */
    }
    else
    {
        ref(em, "stf i", address_of_x(em, place));
    }
    slot_free(em, t);
    slot_free(em, d);
}
