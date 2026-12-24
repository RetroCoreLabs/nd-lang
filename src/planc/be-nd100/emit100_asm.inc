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
 *   JPL behind a data-element of the module: the word of the list is the one the other
 *   words use, not a word of its own as for a call (JA25: "20 =: n; $* JPL n" is STA I * 4,
 *   JPL I * 3, both to the word at 504B; IR01, IZ23). The item is marked `asm_data`, and
 *   ref_kind (emit100_regs.inc) takes it as the address of a data-element.
 *   A conditional jump behind a data-element (format 101, the label JAP to JXN): the word
 *   with I ORed in and the distance to the word of the list (IR01: JAP n 131012B). I ORed
 *   into the condition bits is the word of another jump (JAP|I is JAZ, JAN|I JAF, JPC|I
 *   JXZ, JNC|I JXN), so the word is written with that name, a jump to the word of the list.
 *   I and ,X behind a local or a parameter: added to the word of its place in the frame;
 *   ,B and "*" change nothing (IX01 "LDA l,X" 046606B, IX02 "LDA I l" 045606B, IX03 "LDA
 *   l,B" and IX04 "LDA * l" 044606B, the ordinary word; a parameter the same, AXT1).
 *   Format 102: a CONSTANT behind LDA or STA, the word without I to the word of the list
 *   that holds its value - the word an ordinary statement loads a named constant from
 *   (named_word; AXTE "STA k" 004020B, AXTG "LDA k" with k = 128 044021B).
 * LIMIT: an array or a part of a record (the front end gives only scalars of the module and
 *   one-word INTEGER locals and parameters).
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
    /* the conditional jumps with I ORed in (see the head comment) */
    case 0130000:
    case 0131000:
        return "jaz";
    case 0130400:
    case 0131400:
        return "jaf";
    case 0132000:
    case 0133000:
        return "jxz";
    case 0132400:
    case 0133400:
        return "jxn";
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
    int is_jump;

    if (s->format == 100)
    {
        insn(em, ".word 0%o", (unsigned)s->label & 0xFFFFu);
        asm_forget(em);
        return;
    }
    if (s->format == 103)
    {
        /* a routine name behind LDA or STA: JMP I to the word with its entry address, the
         * word a call of it uses (asm100.inc a1_mem; IO24, AU03, AU04) */
        if (e == NULL || e->kind != IRX_ADDR_RTN || e->callee == NULL)
        {
            refuse(em, "an inline assembly instruction of a form that was not measured");
            return;
        }
        if (e->callee->is_main)
        {
            /* the program: the word holds the address of its entry, the label the MAIN
             * group names (IO24: LR 470; the name as mod_name makes it) */
            char nm[MOD_NAME_MAX + 2];
            if (mod_name(em, e->callee->name, NULL, nm) == NULL)
            {
                return;
            }
            ref(em, s->label == 0134000 ? "jpl i" : "jmp i", content_of(em, nm, NULL));
        }
        else
        {
            ref(em, s->label == 0134000 ? "jpl i" : "jmp i", routine_word(em, e->callee));
            /* the word is the one the calls of the routine use (AU08: "dbl(3) =: m" then
             * "$* LDA dbl", JPL I and JMP I to one word with LR of dbl), and two such lines
             * share it (AU11) */
            em->items[em->nitems - 1].asm_call = 1;
        }
        asm_forget(em);
        return;
    }
    mn = asm_mnemonic(s->label);
    if ((s->format != 101 && s->format != 102) || mn == NULL || e == NULL)
    {
        refuse(em, "an inline assembly instruction of a form that was not measured");
        return;
    }
    is_jump = s->label >= 0130000 && s->label <= 0133400;
    if (s->format == 102)
    {
        /* a CONSTANT behind LDA or STA (asm100.inc a1_mem_constant) */
        if (e->kind != IRX_CONST || (s->label != 0044000 && s->label != 0004000))
        {
            refuse(em, "an inline assembly instruction of a form that was not measured");
            return;
        }
        ref(em, mn, named_word(em, e, (int16_t)e->value));
        asm_forget(em);
        return;
    }
    if (is_local(em, e))
    {
        if (is_jump)
        {
            refuse(em, "an inline assembly jump behind a local or a parameter (not measured)");
            return;
        }
        /* I and ,X are added to the word of the place; ,B and "*" change nothing (IX01 to
         * IX04, AXT1) */
        check_fit(em,
                  snprintf(op, sizeof op, "%s%s%s", mn, (s->slot & 1u) != 0 ? " i" : "",
                           (s->slot & 2u) != 0 ? " ,x" : ""),
                  sizeof op);
        place_op(em, op, e);
    }
    else if (e->kind == IRX_VAR && e->var != NULL && e->value == 0 && !e->var->is_record &&
             !e->var->is_array)
    {
        /* any scalar of the module, of one word or more (is_global takes one-word ones
         * only): the word of its address (IE08, IE09, AXTC) */
        check_fit(em,
                  snprintf(op, sizeof op, "%s%s%s%s", mn, (s->slot & 2u) != 0 ? " ,x" : "",
                           is_jump ? "" : " i", (s->slot & 4u) != 0 ? " ,b" : ""),
                  sizeof op);
        ref(em, op, address_of_x(em, e));
        if (s->label == 0134000)
        {
            em->items[em->nitems - 1].asm_data = 1; /* JA25: the word of the list is shared */
        }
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
