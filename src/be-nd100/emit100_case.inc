/*
 * emit100_case.inc - CASE as one jump through a table, for the ND-100. Part of emit100.c
 * (included there; it uses insn(), ref(), jump(), the texts and the register memory).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 CSA to CSF and the chat client's two CASE statements ("CSA 464" below is
 * the line with address 464 of the linker's LIST-BRF-CODE of CSA; the catalogue is
 * docs/be-nd100/case-patterns.md).
 *
 * WHAT PLANC-100 F DOES, for a selector that is a RANGE (CSA 462-473, CSB 463-473):
 *     LDA ,B sel                 the selector in A (nothing, when A holds it already)
 *     SAT top                    T := the highest value the type can hold, as a power of
 *                                two less one; "LDT * (a word with 255)" above 127
 *     SKP DT MGRE SA             T >= A, magnitude (a negative selector is large)
 *     JMP else                   to the ELSE group
 *     SKP DA MGRE                A >= 0, magnitude (always true; written all the same)
 *     JMP else
 *     COPY SA DX                 X := A
 *     LDX ,X I * table           X := table(X): a word of the list holds the address of
 *     JMP ,X 0                   the table, which lies behind the texts of the CASE
 * and for a selector that is an ENUMERATION (CSC 464-466):
 *     LDX ,B sel ; LDX ,X I * table ; JMP ,X 0       (nothing is compared)
 * THE TABLE has one word per value the type has - a range takes the bits its highest value
 * needs (0:255 and 0:128 are 256 words, 0:100 is 128, 0:8 and 1:9 are 16, 0:0 and 0:1 are
 * 2; CSF), an enumeration one per member - holding the address of the group of that
 * value, or of the ELSE group. It stands behind the texts of the groups, where the
 * ENDCASE is: CSD has the texts of the first CASE, its table, the texts of the second,
 * its table (735-756, 757, 1357).
 * A selector of type INTEGER (probes CW6, CW7, CX1 to CZM; case-patterns.md section 5): the
 * limit is always LDT * 255, the compare is SKP DT GRE SA + JMP + JAN when the value can be
 * negative and the magnitude form above when it cannot, the table has 256 words. A constant
 * selector (CU1 to CV8; section 6): SAX or LDX * of the value, no compare; outside 0 to 255 a
 * JMP to the ELSE group first.
 * LIMIT: a selector that is a place of one word, a value worked out, or a constant, with an
 * ELSE group; the front end refuses the rest (lower.c, lower_case). Values that lie
 * outside the table are refused there too, except a single INCASE value of an INTEGER kind.
 */

static void index_to_x(emitter *em, const ir_expr *idx); /* emit100_data.inc */

/* 1 if the selector is a word of the frame that the front end made for it (the selector
 * was worked out: IRH_CASE_SELECTOR, placed by on_take in emit100_on.inc). */
static int case_word_made(const emitter *em, const ir_expr *sel)
{
    int i;
    for (i = 0; i < em->nhmap; i++)
    {
        if ((int64_t)em->hmap[i].offset == sel->value)
        {
            return 1;
        }
    }
    return 0;
}

/* The code of the jump through the table. `s` is the IRS_CASE statement. */
static void case_code(emitter *em, const ir_stmt *s)
{
    const ir_expr *sel = s->e;
    char name[28];
    case_table *bigger;
    int i;
    int last = -1;
    int32_t cv = 0;
    int is_constant;

    if (em->why)
    {
        return;
    }
    if (em->ncase_pend >= (int)(sizeof em->case_pend / sizeof em->case_pend[0]))
    {
        refuse(em, "more than 8 CASE statements inside each other");
        return;
    }
    is_constant = sel != NULL && s->e2 != NULL && is_const(sel, &cv);
    if (is_constant)
    {
        /* RULE: a constant selector. A value outside 0 to 255 is judged here: "JMP else" first,
         * and the code that follows is written all the same. The value goes into X by SAX when
         * it lies in -128 to 127, else by LDX of a word of the list; nothing is loaded into A
         * and the table is of 256 words as always. WHY: CU1 to CU9, CUB, CV1 to CV8, CX7, CYT
         * (case-patterns.md section 6). */
        if (cv < 0 || cv > 255)
        {
            jump(em, s->label);
            regs_dead(em);
        }
        if (cv >= -128 && cv <= 127)
        {
            insn(em, "sax %d", (int)cv);
        }
        else
        {
            ref(em, "ldx", constant_word(em, cv));
        }
    }
    else if (sel == NULL || !is_place(em, sel))
    {
        refuse(em, "a CASE whose selector is not a one-word data-element, local or parameter");
        return;
    }
    if (is_constant)
    {
        /* the value is in X already */
    }
    else if (s->e2 == NULL)
    {
        /* an enumeration: the selector straight into X (CSC 464) */
        if (!is_local(em, sel) || case_word_made(em, sel))
        {
            /* RULE: a selector that was worked out and stored into a word the front end
             * made is in A still: COPY SA DX, as any index is (index_to_x). WHY: CW1 to CW3,
             * CW2 502-505: ... STA ,B -172 ; COPY SA DX ; LDX ,X I * table ; JMP ,X 0. */
            /* ROUND TWELVE (probe ES1): an enumeration data-element of the module goes into
             * X as every index does (index_to_x): COPY SA DX when A holds it, else LDX I. */
            index_to_x(em, sel);
            if (em->why)
            {
                return;
            }
        }
        else
        {
            insn(em, "ldx ,b %d", frame_at(em, sel->value));
        }
    }
    else
    {
        int32_t top = s->e2->value;
        eval(em, sel);
        if (em->why)
        {
            return;
        }
        if (top <= 127)
        {
            insn(em, "sat %d", (int)top);
        }
        else
        {
            ref(em, "ldt", constant_word(em, top));
        }
        if (s->case_signed)
        {
            /* RULE: a selector that is an INTEGER that can be negative: T >= A signed, then
             * the sign of A: "SKP DT GRE SA ; JMP else ; SKP DA GRE ; JMP else", which the
             * short jump makes JAN (cond_skip_zero, "A >= 0"). WHY: CX1 501-507, CY1 507-513,
             * CZ9 505-511 (docs/be-nd100/case-patterns.md section 5). */
            insn(em, "skp dt gre sa");
            jump(em, s->label);
            cond_skip_zero(em, IRC_GE, s->label);
        }
        else
        {
            insn(em, "skp dt mgre sa");
            jump(em, s->label);
            insn(em, "skp da mgre");
            jump(em, s->label);
        }
        insn(em, "copy sa dx");
    }
    bigger = (case_table *)grow(em, ctabs, &capctabs, nctabs + 1, sizeof *ctabs);
    if (bigger == NULL)
    {
        return; /* out of memory: the unit is refused */
    }
    ctabs = bigger;
    check_fit(em, snprintf(name, sizeof name, "Lb%d", (int)nctabs), sizeof name);
    ref(em, "ldx ,x i", content_of(em, name, NULL));
    insn(em, "jmp ,x 0");
    /* every group the table names is reached from here with nothing known; the code
     * behind the jump is reached by no way of its own */
    for (i = 0; i < s->ntable; i++)
    {
        if (s->table[i] == last)
        {
            continue;
        }
        regs_jump(em, s->table[i], NULL, NULL);
        last = s->table[i];
    }
    /* The ELSE label is reached from here with nothing known - unless the selector is an
     * enumeration and no value of the table leads to it: a CASE with a group for every value
     * and no ELSE (ROUND TWELVE, probes ES1 and ES2, BUGS.md nd100 D41). Then nothing jumps to
     * the label and the code behind the ENDCASE knows what all groups left in A: "r RETURN"
     * behind groups that each end with STA ,B r is JPL I (5LEAV with no LDA (ES2 476). */
    {
        int reached = s->e2 != NULL;
        for (i = 0; i < s->ntable; i++)
        {
            if (s->table[i] == s->label)
            {
                reached = 1;
            }
        }
        if (reached)
        {
            regs_jump(em, s->label, NULL, NULL);
        }
    }
    regs_dead(em);
    em->case_pend[em->ncase_pend++] = s;
    em->case_skip = s->chain_end; /* the compares of the other targets: not written */
    ctabs[nctabs].nlabels = s->ntable;
    ctabs[nctabs].labels = (int *)s->table;
    em->case_tab[em->ncase_pend - 1] = (int)nctabs;
    nctabs++;
}

/* The ENDCASE label has come: the table is written here, behind the texts of the groups. */
static void case_end_label(emitter *em, int l)
{
    int i;
    text_ref *bigger;
    for (i = em->ncase_pend - 1; i >= 0; i--)
    {
        if ((int)em->case_pend[i]->slot == l)
        {
            break;
        }
    }
    if (i < 0)
    {
        return;
    }
    bigger = (text_ref *)grow(em, texts, &captexts, ntexts + 1, sizeof *texts);
    if (bigger == NULL)
    {
        return; /* out of memory: the unit is refused */
    }
    texts = bigger;
    texts[ntexts].text = NULL;
    texts[ntexts].len = (uint32_t)ctabs[em->case_tab[i]].nlabels;
    texts[ntexts].table = em->case_tab[i] + 1;
    ntexts++;
    em->ntexts = (int)ntexts;
    for (; i + 1 < em->ncase_pend; i++)
    {
        em->case_pend[i] = em->case_pend[i + 1];
        em->case_tab[i] = em->case_tab[i + 1];
    }
    em->ncase_pend--;
}
