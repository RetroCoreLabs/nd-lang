/*
 * emit100_asm.inc - one instruction of a "$*" line (IRS_ASM, BUGS.md A1), included by
 * emit100.c.
 *
 * RULE: the instruction is written as the real compiler writes it; what the compiler knew
 * about A, T, X, the STZ memory and the pair A,D is forgotten behind it.
 *   - format 100: the finished word (src/planc/fe/asm100.inc made it) is written as ".word".
 *   - format 101: a memory reference with a PLANC name. A data-element of the module is
 *     reached through the word of the list that holds its address, the same word the
 *     ordinary statements use ("lda i"; with ",X" written "lda ,x i"); a local or a
 *     parameter of the routine is "lda ,b d", the word of its place in the frame, as in an
 *     ordinary statement (place_op).
 * WHY, with the evidence: tests/oracle100 IA01 ("$* LDA n; AAA 1; STA m": LDA I * to the
 *   word that STA I n of the line before uses), IB.. and IE.. (a local and a parameter:
 *   LDA ,B - 172), ID04 (",X" gives LDA ,X I *), IC01, IC02, IC10, IC11 (A: the load of n
 *   after the line is written again), IU01 and IU02 (T: RADD ST DA becomes LDA, ADD), IU03
 *   (the STZ memory), IU04 and IU05 (X: LDX ,B - 176 again).
 *   ",B" behind a data-element of the module: the same word with the B bit (00400B) added,
 *   the displacement still the distance from P to the word of the list ("lda i ,b Lp-.";
 *   IO25, IO27, IO38 to IO40, IZ01 to IZ22: all equal to the real objects).
 * LIMIT, refused by name here: JPL behind a name (see asm_line); a flag or "*" behind a
 *   local or a parameter (",B" on a local is measured, IX03, on a parameter not, and the two
 *   are not told apart here); an array or a part of a record (the front end gives only
 *   INTEGER data-elements).
 */

/* The mnemonic of a memory reference opcode (the table of src/planc/fe/asm100.inc). */
static const char *asm_mnemonic(int base)
{
    switch (base)
    {
    case 0000000:
        return "stz";
    case 0004000:
        return "sta";
    case 0010000:
        return "stt";
    case 0014000:
        return "stx";
    case 0020000:
        return "std";
    case 0024000:
        return "ldd";
    case 0030000:
        return "stf";
    case 0034000:
        return "ldf";
    case 0040000:
        return "min";
    case 0044000:
        return "lda";
    case 0050000:
        return "ldt";
    case 0054000:
        return "ldx";
    case 0060000:
        return "add";
    case 0064000:
        return "sub";
    case 0070000:
        return "and";
    case 0074000:
        return "ora";
    case 0100000:
        return "fad";
    case 0104000:
        return "fsb";
    case 0110000:
        return "fmu";
    case 0114000:
        return "fdv";
    case 0120000:
        return "mpy";
    case 0124000:
        return "jmp";
    case 0134000:
        return "jpl";
    default:
        return NULL;
    }
}

/* A, T, X, the STZ memory and the pair A,D hold nothing known (IC.., IU..). */
static void asm_forget(emitter *em)
{
    em->a_var = em->t_var = em->z_var = NULL;
    em->x_frees = 0;
    em->d_var = NULL;
    em->f_var = NULL;
}

static void asm_line(emitter *em, const ir_stmt *s)
{
    const char *mn;
    char op[36];
    const ir_expr *e = s->e;

    if (s->format == 100)
    {
        insn(em, ".word 0%o", (unsigned)s->label & 0xFFFFu);
        asm_forget(em);
        return;
    }
    mn = asm_mnemonic(s->label);
    if (s->format != 101 || mn == NULL || e == NULL)
    {
        refuse(em, "an inline assembly instruction of a form that was not measured");
        return;
    }
    if (s->label == 0134000)
    {
        /* tests/oracle100 JA23: "$* JPL n" shares the word of n with the STA I before it
         * (one word, LR 456); this back end's list puts a second word for a JPL (the list
         * rule treats it as a call), and every distance behind it is one off. Not built. */
        refuse(em, "an inline assembly JPL behind a PLANC name (the list of address words "
                   "writes the word twice, the real compiler once)");
        return;
    }
    if (is_local(em, e))
    {
        if (s->slot != 0)
        {
            /* ",B" alone on a LOCAL was measured (tests/oracle100 IX03: "$* LDA l,B" is
             * 044606B, LDA ,B -172, the ordinary word of l - its B bit is set already);
             * on a parameter it was not, and this back end cannot tell the two apart (both
             * are IRX_LOCAL), so it stays refused with the other flags. */
            refuse(em, "an inline assembly instruction with I, ,X, ,B or * in front of or "
                       "behind a local or a parameter (not measured)");
            return;
        }
        place_op(em, mn, e);
    }
    else if (is_global(em, e) && !e->var->is_array)
    {
        check_fit(em,
                  snprintf(op, sizeof op, "%s%s i%s", mn, (s->slot & 2u) != 0 ? " ,x" : "",
                           (s->slot & 4u) != 0 ? " ,b" : ""),
                  sizeof op);
        ref(em, op, address_of_x(em, e));
        if ((s->slot & 4u) != 0)
        {
            /* ",B": the real word is the one above with the B bit (00400B) added and the
             * same displacement, the distance from P to the word of the list (IO27:
             * 045417B at 500B, the STA I 20 at 477B before it reaches the same word 517B).
             * nd100-as takes the operand of ",b" as the displacement itself, so the
             * distance is written out: "lda i ,b Lp-." */
            em->items[em->nitems - 1].pdist = 1;
        }
    }
    else
    {
        refuse(em, "an inline assembly operand that is not an INTEGER data-element of the "
                   "module, a local or a parameter");
        return;
    }
    asm_forget(em);
}
