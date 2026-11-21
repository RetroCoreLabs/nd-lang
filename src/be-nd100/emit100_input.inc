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
 * LIMIT: what was measured - a whole 16-bit INTEGER and a whole BYTES of the module or of
 * the frame, the value only straight into a data-element of the module. The front end
 * refuses the rest on the ND-100 (src/fe/lower.c, lower_input; BUGS.md nd100 D46); what
 * reaches this file in another shape is refused here.
 */

/* INPUT of a number into a 16-bit INTEGER. value = 1: A is left holding the number of
 * characters read (LDA ,B t, NIN1 515). */
static void input_int(emitter *em, const ir_stmt *s, int value)
{
    const ir_expr *place = s->e2;
    int t;
    if (place == NULL || (!is_global(em, place) && !is_local(em, place)))
    {
        refuse(em, "INPUT on the ND-100 into a place that is not a 16-bit data-element of the "
                   "module or of the routine (not measured, BUGS.md nd100 D46)");
        return;
    }
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, "5INI4"));
    error_exit(em, s->handler); /* JPL I (5ERET, as behind 5UTI4 */
    if (em->why)
    {
        return;
    }
    /* A, the number of characters read, waits in the first free word behind the locals
     * (NIN1 510, NIN4 475), also when nobody uses it (NIN3 511) */
    t = slot_get(em, 1);
    insn(em, "sta ,b %d", t);
    need_x(em);                            /* the call lost X: LDX ,B -176 (NIN1 511) */
    insn(em, "ldd ,x %d", X_PARAM + 4);    /* the number read, two words at X+12 */
    insn(em, "copy sd da");                /* its low word into A */
    if (is_local(em, place))
    {
        place_op(em, "sta", place);        /* NIN4 501: STA ,B -172 */
    }
    else
    {
        ref(em, "sta i", address_of(em, place->var)); /* NIN1 514: STA I n */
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
