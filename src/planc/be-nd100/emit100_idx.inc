/*
 * emit100_idx.inc - X as an index is remembered from one use to the next. Part of
 * emit100.c (included there behind emit100_rec.inc, whose way of asking "does X still
 * hold it" this file follows; index_to_x of emit100_data.inc and loop_step of
 * emit100_routines.inc ask idx_x_holds).
 *
 * RULE: after "LDX I i" (or "LDX ,B d", or "COPY SA DX" with A known to hold i) X is
 * known to hold the one-word data-element i, and the next element with the index i has
 * no load of X; an index "i + c" is then "AAX c" alone - after which X holds nothing
 * known.
 *
 * WHY (the real PLANC-100 F; docs/be-nd100/data-patterns.md 2.10):
 *   - "ia(j) =: iz(i) ; iz(i) + 1 =: iz(i)" has ONE "LDX I i" for three uses, over the
 *     store through X into the element (tests/oracle100 DA9, listing 525-531);
 *   - "#B =: s(i) ; s(i + 1) =: x" goes on with AAX 1 (DA9 551-554);
 *   - "tl / 256 =: buf(at) ; tl MOD 256 =: buf(at + 1)" is ... LDX I at ; LDT * ; SBYT ;
 *     ... ; AAX 1 ; LDT * ; SBYT: kept over SBYT and over the whole division of the second
 *     statement (EM2 527-541);
 *   - "0 =: buf(at + 1) ; #C =: buf(at + 2)" loads X again for the second: after AAX the
 *     index is not known (EM2 606-613);
 *   - the end of a FOR whose last statement used the control variable as an index has
 *     no "LDX I i": "FOR i IN 0:4 DO i * 3 =: ia(i) ENDFOR" is ... LDX I i ; STA ,X I ia ;
 *     COPY AD1 SX DA ; STA I i (EL1 547-552);
 *   - given up at a store into the data-element and at a call, kept over an IF (EL1
 *     567-620).
 *
 * HOW: like emit100_rec.inc's memory of X, nothing is kept in step. The question is
 * answered by reading every line written since the load: each must be an instruction
 * that cannot change X (rec_keeps_x - the machine's truth), or a jump that is no call, or
 * a label that is only reached from lines behind the load (so not the top of a loop), and
 * none may store into the data-element. So X is loaded again after a call, after a
 * label of a loop, after a store into i, and after any line this back end does not know.
 *
 * LIMIT - what gives the memory up beside a change of X:
 *   - a store into i itself (STA I i, STA ,B d, a double or triple store that covers its
 *     word), and a store through an address that is not a plain data-element (STA I ,B
 *     d through a pointer or a WRITE parameter, STA I through a word this back end
 *     cannot name): it could be i;
 *   - NOT a store into an array element (STA ,X I, SBYT): measured above. With an index
 *     outside the bounds such a store can hit i itself; the program is then outside what
 *     the manual defines (nothing checks an index, data-patterns.md 2.5), and the real
 *     compiler keeps X there too.
 * Not measured: an element whose own index is an element ("ia(ib(i))" loads X twice,
 * the second load is not a data-element) - never remembered here.
 */

enum
{
    XK_INDEX = XK_VALUE + 1
}; /* emitter.xk: X holds the data-element xk_var */

/* 1 if the line may store into the one-word place v. */
static int idx_may_change(const emitter *em, const item *it, const ir_var *v)
{
    int d;
    int n;
    if (it->kind == IT_REF)
    {
        if (it->pdist)
        {
            return 1; /* ",b" behind a name in a "$*" line: through B, any place */
        }
        if (strcmp(it->op, "sta i") == 0 || strcmp(it->op, "stz i") == 0 ||
            strcmp(it->op, "std i") == 0 || strcmp(it->op, "stf i") == 0)
        {
            return content_var(em, it->n) == NULL || content_var(em, it->n) == v;
        }
        return 0; /* "sta ,x i": into an array element - see LIMIT */
    }
    if (it->kind != IT_INSN)
    {
        return 0;
    }
    if (pk_may_change(em, it->op, v, 1) >= 0) /* STT, a bit stored: emit100_packed.inc */
    {
        return pk_may_change(em, it->op, v, 1);
    }
    if (starts(it->op, "sta i ,b ") || starts(it->op, "stz i ,b ") || starts(it->op, "std i ,b ") ||
        starts(it->op, "stf i ,b "))
    {
        return 1; /* through an address in the stack element */
    }
    if (starts(it->op, "sta ,x i") || starts(it->op, "stz ,x i"))
    {
        return 0; /* into an element of an array parameter - see LIMIT */
    }
    if (starts(it->op, "sta ,x ") || starts(it->op, "stz ,x ") || starts(it->op, "std ,x ") ||
        starts(it->op, "stf ,x "))
    {
        return 1; /* through X plus a number: not an element store */
    }
    n = starts(it->op, "stf ,b ")                                ? 3
        : starts(it->op, "std ,b ")                              ? 2
        : starts(it->op, "sta ,b ") || starts(it->op, "stz ,b ") ? 1
                                                                 : 0;
    if (n == 0)
    {
        return 0;
    }
    for (d = text_int(it->op + 7); n > 0; n--, d++)
    {
        if (frame_var(em, d) == v)
        {
            return 1;
        }
    }
    return 0;
}

/* The line gives the memory up: it may store into v, or loads v from X (the rule below). */
static int idx_loses(const emitter *em, const item *it, const ir_var *v)
{
    /* RULE: once the data-element was loaded from X into A (COPY SX DA, eval() in
     * emit100.c), X is no longer taken to hold it: the next use as an index
     * loads X again.
     * WHY: "#. =: sa(i) ; i + 65 =: sb(i)" is ... LDX I i ; LDT * ; SBYT ; COPY SX DA
     * ; AAA 101 ; LDX I i ; LDT * ; SBYT (tests/oracle100 EL3, listing 561-570):
     * the machine's X still holds i at the second LDX, the real compiler loads
     * it all the same. Why it does is not known.
     * LIMIT: only makes this back end know less. COPY AD1 SX DA (v + 1) stands in
     * front of a store into v in every probe, which gives the memory up anyway. */
    if (it->kind == IT_INSN && strcmp(it->op, "copy sx da") == 0)
    {
        return 1;
    }
    return idx_may_change(em, it, v);
}

/* 1 if X is known to hold the data-element v (the rule at the top). */
static int idx_x_holds(const emitter *em, const ir_var *v)
{
    size_t k;
    if (v == NULL || em->xk_rt != em->rt)
    {
        return 0;
    }
    if (em->xk == XK_INDEX && em->xk_var == v && em->xk_item < em->nitems)
    {
        return rec_scan(em, em->xk_item, em->nitems, XK_INDEX, v, idx_loses); /* emit100_rec.inc */
    }
    /* RULE: the load of X that counts is not always the LAST one: a label behind an
     * unconditional jump takes what X held at the jumps that lead to it (rec_scan), and a
     * later load of X that stands in code reached only from there, a loop, does not
     * matter. So the last load of v itself is scanned, and the scan decides.
     * WHY: "p" loaded into X for an element, "IF ... THEN <a loop that loads X with
     * another index> ELSE a + p ENDIF" has "LDA ,B a ; RADD SX DA" at the ELSE label with
     * no load of p (the chat client CHAT, real object at 44025: the jump to the label was
     * written with X holding p, a loop with another index stands in between; BUGS.md
     * nd100 D42 place 3).
     * LIMIT: measured by that one place; only for an index that is a word of the frame
     * or a data-element, like the rule at the top. */
    for (k = em->nxl; k > 0; k--)
    {
        if (em->xl[k - 1].kind == XK_INDEX && em->xl[k - 1].var == v)
        {
            if (em->xl[k - 1].item >= em->nitems)
            {
                return 0;
            }
            return rec_scan(em, em->xl[k - 1].item, em->nitems, XK_INDEX, v, idx_loses);
        }
    }
    return 0;
}

/* The line just written loaded X with the data-element v. */
static void idx_x_is(emitter *em, const ir_var *v)
{
    rec_x_is(em, XK_INDEX, v);
}
