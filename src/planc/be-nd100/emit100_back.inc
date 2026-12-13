/*
 * emit100_back.inc - the copy-back of a WRITE parameter into an array element or a record
 * component. Part of emit100.c (included there, after emit100_long.inc: it uses elem_of,
 * index_form, index_to_x, elem_op, rec_comp, rec_op and the pair functions long_gen,
 * long_hold, long_free_a). The call itself is call_routine in emit100_routines.inc.
 */

/*
 * A WRITE parameter whose argument is an element of an array or a component of a record:
 * the word (or the two words) of the new stack element is copied back with the store of
 * an element. Measured in tests/oracle100 XW01 to XW18 and LS (the listing numbers are
 * those of the probes).
 *     wr(ia(2))        LDX ,B -176 ; LDA ,X 6 ; SAX 2 ; STA ,X I ia                    (XW01)
 *     wr(ia(i))        LDX ,B -176 ; LDA ,X 6 ; LDX I i ; STA ,X I ia                  (XW02)
 *     wr(ia(i + 1))    the index first: LDX I i ; AAX 1 ; STX ,B t ; LDX ,B -176 ; LDA ,X 6 ;
 *                      LDX ,B t ; STA ,X I ia                                         (XW15)
 *     wr(bs(2))        LDX ,B -176 ; LDA ,X 6 ; SAX 2 ; LDT * ; SBYT                  (XW16)
 *     wr(q(1))         through the descriptor of an array parameter: STA ,X I ,B d    (XW17)
 *     wr(r1.ca)        LDX ,B -176 ; LDA ,X 6 ; LDX * ; STA ,X 0                      (XW18)
 *     wr(la(1))        LDX ,B -176 ; LDD ,X 6 ; SAX 2 ; STD ,X I la                   (XW03)
 *     wr(la(i))        the doubled index first: LDA I i ; SHA 1 ; STA ,B t ; LDX ,B -176 ;
 *                      LDD ,X 6 ; LDX ,B t ; STD ,X I la                              (XW04)
 *     wr(r1.cx)        LDX ,B -176 ; LDD ,X 6 ; LDX * ; STD ,X 1                       (XW05)
 * THE STRANGE WORD: behind the store into an element or a component, when another
 * parameter is copied back after it, the value is also put into a word of the stack
 * element (STA ,B t, STD ,B t for 32 bits) that nothing reads: "wr(ia(1), ia(2))" is ...
 * STA ,X I ia ; STA ,B -172 ; LDX ,B -176 ; LDA ,X 7 ; SAX 2 ; STA ,X I ia (XW07). The
 * last one has no such store; a plain data-element never has (XW08). The words stay in
 * use to the end of the copy-back (XW11: -172, then -171).
 * LIMIT: the index of a word array is a constant, a data-element, a local, or one of
 * these plus or minus a constant; an index that has to be worked out into A is built
 * for a 32-bit element only (XW04); a BYTES element with a plain index and no parameter
 * after it; a component of a record of the module or behind a pointer.
 */
static int back_ok(const emitter *em, const ir_arg *a)
{
    const ir_expr *e = a->e;
    (void)em;
    if (e == NULL)
    {
        return 0;
    }
    return e->kind == IRX_ELEM || e->kind == IRX_AT ||
           (e->kind == IRX_VAR && e->var != NULL && e->var->is_record);
}

/* The copy-back of the argument a: `more` is 1 when another parameter is copied back
 * behind it. *spills counts the words kept (the caller gives them back). `nested_d`: not
 * 0 for a parameter of a routine inside a routine, which lies in the frame round it at
 * ,B nested_d and not in a new stack element (EYO: LDD ,B -170 ; SAX 4 ; STD ,X I la).
 * Measured for a 32-bit element with a constant index and nothing copied back behind it
 * only; the rest is refused. */
static void back_store(emitter *em, const ir_arg *a, int more, int *spill_t, int *nspill,
                       int nested_d)
{
    const ir_expr *e = a->e;
    int n = (int)(a->offset / 2u);
    int wide = a->size == 4;
    int32_t v;
    int t;

    if (*nspill >= 15)
    {
        refuse(em, "more than 15 parameters copied back into elements in one call");
        return;
    }
    if (wide)
    {
        lop p;
        long_gen(em, e, &p);
        if (em->why)
        {
            return;
        }
        /* measured in a routine inside a routine: an element with a constant index (EYO),
         * with an INTEGER of the module as index (EXG: LDA I j ; SHA 1 ; STA ,B t ; LDD ,B
         * -170 ; LDX ,B t ; STD ,X I la) and a component of a record of the module (EXH: LDD
         * ,B -170 ; LDX (r) ; STD ,X 1), each the last parameter copied back */
        if (nested_d != 0 &&
            (more || !((p.kind == LK_ELEM &&
                        (p.ix == 0 || (e->kind == IRX_ELEM && is_global(em, index_16(e->b))))) ||
                       (p.kind == LK_COMP && p.c.kind == RC_MODULE))))
        {
            refuse(em, "a 32-bit WRITE parameter of a routine inside a routine whose argument "
                       "is not an element or a component, or with another parameter copied "
                       "back behind it (not measured, BUGS.md nd100 D2)");
            return;
        }
        long_hold(em, &p);
        long_free_a(em); /* a doubled index in A waits in a word: STA ,B t */
        if (nested_d != 0)
        {
            insn(em, "ldd ,b %d", nested_d);
        }
        else
        {
            need_x(em);
            insn(em, "ldd ,x %d", n);
        }
        if (p.kind == LK_ELEM)
        {
            if (p.ix == 0)
            {
                insn(em, "sax %d", p.xv);
            }
            else
            {
                insn(em, "ldx ,b %d", p.t);
                slot_free(em, p.t);
            }
            elem_op(em, "std", &p.el);
        }
        else if (p.kind == LK_COMP)
        {
            rec_op(em, "std", &p.c);
        }
        else
        {
            refuse(em, "a 32-bit WRITE parameter of this kind of argument (not measured)");
            return;
        }
        if (more)
        {
            t = slot_get(em, 2);
            insn(em, "std ,b %d", t);
            spill_t[(*nspill)++] = t;
        }
        return;
    }
    if (nested_d != 0)
    {
        refuse(em, "a one-word WRITE parameter of a routine inside a routine whose argument "
                   "is an element or a component (not measured)");
        return;
    }
    if (e->kind == IRX_ELEM)
    {
        elem el;
        int form;
        if (!elem_of(em, e, &el))
        {
            return;
        }
        form = index_form(em, el.idx);
        if (form == 2 || (form == 0 && !(is_const(el.idx, &v) || is_place(em, el.idx))) ||
            (form == 1 && el.bytes) || (el.bytes && more))
        {
            refuse(em, "a WRITE parameter that is an element with this kind of index, or a "
                       "BYTES element before another parameter (not measured)");
            return;
        }
        if (form == 1)
        {
            int ti;
            index_to_x(em, el.idx);
            ti = temp_get(em);
            insn(em, "stx ,b %d", ti);
            need_x(em);
            insn(em, "lda ,x %d", n);
            insn(em, "ldx ,b %d", ti);
            temp_put(em);
        }
        else
        {
            need_x(em);
            insn(em, "lda ,x %d", n);
            index_to_x(em, el.idx);
        }
        if (el.bytes)
        {
            bytes_base(em, &el);
            insn(em, "sbyt");
        }
        else
        {
            elem_op(em, "sta", &el);
        }
    }
    else
    {
        comp c;
        if (!rec_comp(em, e, &c, 0) || c.kind == RC_WORKED)
        {
            refuse(em, "a WRITE parameter that is a component of this kind of record "
                       "(not measured)");
            return;
        }
        need_x(em);
        insn(em, "lda ,x %d", n);
        rec_op(em, "sta", &c);
    }
    if (more)
    {
        t = slot_get(em, 1);
        insn(em, "sta ,b %d", t);
        spill_t[(*nspill)++] = t;
    }
}
