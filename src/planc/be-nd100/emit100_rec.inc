/*
 * emit100_rec.inc - records and pointers for the ND-100: components of a record of the
 * module, of a record behind a pointer and of a record parameter; ADDR, IND and NIL;
 * record parameters, in-values and out-values; a record stored into a record; an index
 * of two dimensions; the address of an array element. Part of emit100.c (included there
 * after emit100_data.inc; it uses that file's own_label, elem_of and index_to_x and the
 * items, lists, eval() and the register memory of emit100.c).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100/DR1 .. DR7, DM1 and DF1 (run
 * tools/oracle/run-probes100.sh on a probe; the listing is NAME.CODE in the output
 * directory). "DR1 513" below is the line with address 513 of DR1.CODE. The catalogue
 * with the listing lines is docs/be-nd100/record-patterns.md ("RP n" below is a section
 * of it). Nothing here was taken from the ND-500 back end.
 *
 * WHAT A RECORD IS ON THE ND-100 (RP 1.1): its components one after the other, each laid
 * out like a data-element of its own - a whole word for INTEGER1, BOOLEAN and BYTE too.
 * A pointer is one word, the address of a word; NIL is 0 (DR2 644: "NIL =: rq" is STZ I).
 *
 * A COMPONENT IS REACHED THROUGH X (RP 1.2 - 1.4). X gets the address of the record and
 * the instruction takes "X + the number of the component's word":
 *     7 =: r1.ca           SAA 7 ; LDX * (a word with the address of r1) ; STA ,X 0
 *                                                                           (DR1 512-514)
 *     5 =: rp.ca           SAA 5 ; LDX I * (the pointer rp) ; STA ,X 0      (DR2 512-514)
 *     p.cb =: k            LDX ,B -172 ; LDA ,X 1     p a pointer or record parameter
 *                                                                           (DR5 520-521)
 *     p.ca =: m            LDA I ,B -172              the FIRST word behind a pointer
 *                          that lies in the stack element: indirect through that word,
 *                          X is not used - also when X holds the pointer    (DR5 523)
 * A component of a record that is a LOCAL of a routine is a plain word of the stack
 * element (DR3 526-535); that needs nothing from this file.
 *
 * X IS REMEMBERED (RP 1.6): the real compiler does not load X again while it holds the
 * same record or pointer - see rec_x_holds.
 *
 * ARRAYS OF RECORDS OF THE MODULE are built (E1; docs/measurements/record-arrays-nd100-
 * 2026-10-18.md; rec_elem_parse, rec_velem_*, the 'E' side of rec_copy).
 *
 * NOT COVERED, each refused with its own message (BUGS.md nd100 D15): arrays or BYTES
 * inside a record (measured: RP 3.2, 3.3, DR4); the address of an array element of words
 * whose index is no constant; a record stored into a record in the pairings no probe had
 * (rec_copy); a text moved into BYTES (5MOVE, measured: RP 3.4).
 *
 * THE REGISTER MEMORY (emit100_regs.inc): every line here goes through insn(), ref(),
 * jump() and label(), which forget what they do not know. This file keeps ONE thing of
 * its own, what X holds (rec_x_holds), and proves it again at every use by reading the
 * lines written since - so it too forgets by default.
 */

/* ---- a 16-bit view of what the front end hands over in four bytes --------------------- */

/*
 * RULE: an address, and an index of two dimensions, are worked out in ONE word.
 * WHY: the intermediate form gives every address and every index as a 4-byte value (the
 * ND-500 has 32-bit addresses and a 32-bit index register; lower.c, index_place and
 * record_address). On the ND-100 a pointer is one word and X is 16 bits: "m(i,j)" with
 * m(0:2,0:3) is LDA I i ; SHA 2 ; ADD I j ; COPY SA DX ; LDA ,X I (DM1 604-610) and
 * "m(1,2)" is SAX 6 (DM1 557) - the constant index is worked out by the compiler.
 * HOW: rec_16 gives a tree of 16-bit nodes for a 4-byte tree of +, - and * over
 * constants and 16-bit values that were widened. The low 16 bits of a sum, a
 * difference and a product do not depend on the width they are worked out in, so
 * nothing a program computes changes. Two constants are worked out here AT 16 BITS
 * (int16_t, not the host's int): the ND-100's word.
 * LIMIT: a division, a shift or anything else in four bytes is not a 16-bit value and
 * gives NULL (the caller refuses). The nodes live in a table that is emptied when the
 * next routine starts; a routine that needs more than REC_NODES of them is refused.
 */
#define REC_NODES 4096
static ir_expr rec_nodes[REC_NODES];
static int rec_nnodes;
static const ir_routine *rec_nodes_rt;

static ir_expr *rec_node(emitter *em, const ir_expr *like)
{
    ir_expr *n;
    if (rec_nodes_rt != em->rt)
    {
        rec_nodes_rt = em->rt;
        rec_nnodes = 0;
    }
    if (rec_nnodes >= REC_NODES)
    {
        refuse(em, "a routine with more index and address arithmetic than the ND-100 back "
                   "end has room for");
        return NULL;
    }
    n = &rec_nodes[rec_nnodes++];
    *n = *like;
    n->size = 2;
    return n;
}

static const ir_expr *rec_16(emitter *em, const ir_expr *e)
{
    const ir_expr *a;
    const ir_expr *b;
    ir_expr *n;

    if (e == NULL)
    {
        return NULL;
    }
    if (e->size == 2)
    {
        return e;
    }
    if (e->size != 4)
    {
        return NULL;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        n = rec_node(em, e);
        if (n)
        {
            n->value = (int16_t)e->value; /* the ND-100's word */
        }
        return n;
    case IRX_WIDEN:
        return e->a && e->a->size == 2 ? e->a : NULL;
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
        a = rec_16(em, e->a);
        b = rec_16(em, e->b);
        if (a == NULL || b == NULL)
        {
            return NULL;
        }
        n = rec_node(em, e);
        if (n == NULL)
        {
            return NULL;
        }
        if (a->kind == IRX_CONST && b->kind == IRX_CONST)
        {
            /* worked out at 16 bits, wrapping as the machine's word does */
            uint16_t x = (uint16_t)a->value;
            uint16_t y = (uint16_t)b->value;
            uint16_t r = e->kind == IRX_ADD   ? (uint16_t)(x + y)
                         : e->kind == IRX_SUB ? (uint16_t)(x - y)
                                              : (uint16_t)(x * y);
            n->kind = IRX_CONST;
            n->value = (int16_t)r;
            n->a = n->b = NULL;
            return n;
        }
        n->a = (ir_expr *)a;
        n->b = (ir_expr *)b;
        n->nonneg = 0;
        return n;
    default:
        return NULL;
    }
}

/*
 * What an ADDRESS is when it is a pointer that lies in storage: 1 and *gv for a pointer
 * that is a data-element of the module, 2 and *d (its B displacement) for one that is a
 * word of the stack element, 0 for anything else (an address that is worked out: IRX_ADDR,
 * a call - rec_addr_eval does those).
 * The front end widens a pointer to four bytes wherever it is used as an address; the
 * word of a record parameter or of a record in-value it calls a 4-byte IRX_LOCAL. On the
 * ND-100 both are one word (the address column of the table in src/planc/fe/layout.inc; DR3
 * 526-530: v at B -172, the record r at B -171).
 */
static int rec_ptr(const emitter *em, const ir_expr *e, const ir_var **gv, int *d)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_WIDEN && e->size == 4 && e->a && e->a->size == 2)
    {
        e = e->a;
    }
    if (e->kind == IRX_VAR && is_global(em, e))
    {
        *gv = e->var;
        return 1;
    }
    /* a word of the stack element: a 16-bit pointer, or a slot the front end marks as
     * holding an address (ir.h, addr_slot). A 4-byte IRX_LOCAL without the mark is an
     * INTEGER4 - two words, no address - and is never taken for one. */
    if (e->kind == IRX_LOCAL && (e->size == 2 || e->addr_slot) && e->value % 2 == 0 &&
        e->value / 2 >= X_PARAM && frame_peek(em, e->value) != FRAME_NONE)
    {
        *d = frame_peek(em, e->value); /* emit100.c: where the word lies */
        return 2;
    }
    return 0;
}

/* ---- what X is known to hold ---------------------------------------------------------- */

enum
{
    XK_NONE,
    XK_ADDR,
    XK_VALUE
};

/* 1 if the whole instruction `op` cannot change the X register. The machine's own truth
 * (ND-100 Reference Manual ND-06.014.2A, the instruction descriptions): loads of A, T and
 * D, stores, arithmetic and logic on A and T, skips, and the copies between registers
 * whose target is not X. */
static int rec_keeps_x(const char *op)
{
    static const char *const keeps[] = {
        "sta ", "stz ", "std ", "stf ", "lda ", "ldt ", "ldd ", "ldf ", "saa ", "sat ", "aaa ",
        "aat ", "add ", "sub ", "mpy ", "and ", "ora ", "sha ", "sht ", "rdiv st",
        (".word " WORD_SAD_SHR_16), "skp ", "copy sa dt", "copy st da", "copy cm1 ad1 sa da",
        "swap cld sa dd", "copy sa dd", "copy sx da", "copy ad1 sx da", "radd sa da", "rsub sa da",
        "radd st da", "rsub st da", "copy ad1 st da", "copy sb da", "radd sx da", "bset bcm 0 da",
        "lbyt", "sbyt",
        /* COPY SB DT: B to T, the address of a record that is a local (DRP5) */
        "copy sb dt",
        /* COPY SD DA, the remainder of a division into A (MOD, emit100.c): D to A */
        "copy sd da"};
    size_t i;
    for (i = 0; i < sizeof keeps / sizeof keeps[0]; i++)
    {
        if (starts(op, keeps[i]))
        {
            return 1;
        }
    }
    if (pk_keeps_x(op)) /* the bit instructions: emit100_packed.inc */
    {
        return 1;
    }
    /* the instructions on the pairs A,D and L,T: emit100_long.inc */
    return long_keeps_x(op);
}

/* 1 if the line `it` may store into the one-word place `v` (a data-element of the module
 * or a word of the stack element), or stores through a pointer other than the frame word
 * `v` itself - see rec_x_holds, XK_VALUE. */
static int rec_may_change(const emitter *em, const item *it, const ir_var *v)
{
    int d;
    int n;
    if (it->kind == IT_REF)
    {
        if (starts(it->op, "sta ,x i") || starts(it->op, "stz ,x i"))
        {
            return 1;
        }
        if (strcmp(it->op, "sta i") == 0 || strcmp(it->op, "stz i") == 0 ||
            strcmp(it->op, "std i") == 0 || strcmp(it->op, "stf i") == 0)
        {
            return content_var(em, it->n) == NULL || content_var(em, it->n) == v;
        }
        return 0;
    }
    if (it->kind != IT_INSN)
    {
        return 0;
    }
    if (pk_may_change(em, it->op, v, 0) >= 0) /* STT, a bit stored: emit100_packed.inc */
    {
        return pk_may_change(em, it->op, v, 0);
    }
    if (starts(it->op, "sta i ,b ") || starts(it->op, "stz i ,b "))
    {
        return frame_var(em, text_int(it->op + 9)) != v;
    }
    if (starts(it->op, "sta ,x i") || starts(it->op, "stz ,x i"))
    {
        return 1;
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

/*
 * RULE (RP 1.6): X is known to hold the address of a record of the module (XK_ADDR), or
 * the value of a pointer that is a data-element of the module or a word of the stack
 * element (XK_VALUE), from the instruction that loaded it until something that may
 * change X - and then no "LDX" is written for the next component.
 *
 * WHY: "7 =: r1.ca ; x =: r1.ce ; r1.ca =: x" is SAA 7 ; LDX * ; STA ,X 0 ; LDA I x ; STA
 * ,X 4 ; LDA ,X 0 ; STA I x - one LDX (DR1 512-520). "5 =: rp.ca ; 6 =: rp.cc ; rp.cc =:
 * x" has one LDX I rp (DR2 512-520). After an OUTPUT (a call) X is loaded again (DR1
 * 535). Over an IF it is kept: "IF r1.ca > 0 THEN 1 =: r1.cb ENDIF ; r1.cc =: x" is LDX *
 * ; LDA ,X 0 ; SKP LST SA ; JMP ; SAA 1 ; STA ,X 1 ; LDA ,X 2 (DR5 737-745). A store
 * through the pointer itself keeps it: "0 =: p.ca ; 0 =: p.cb" is STZ I ,B -172 ; STZ ,X
 * 1 with X loaded eleven lines before (DR5 520-535).
 *
 * HOW: nothing is kept in step with the lines as they are made. The question "does X
 * still hold it" is answered by reading every line written since the load: each must be
 * an instruction that cannot change X (rec_keeps_x - the machine's truth, not a list of
 * what a probe needed), or a jump that is no call, or a label that can only be reached
 * from lines behind the load. Anything else - a call, a load of X, a line this file does
 * not know - and X is not known. So new code anywhere in the back end makes this memory
 * forget unless it is an instruction that provably leaves X alone.
 *
 * LIMIT, XK_VALUE: X holds what the pointer held when X was loaded; it is given up at a
 * store into the pointer, at a store through any OTHER address that is not a plain
 * data-element (it could be the pointer itself, reached through a pointer to it), and
 * NOT at a store through the pointer itself ("STA ,X k" with X this pointer, "STA I ,B
 * d" with d its word): the word stored into is a component of the record the pointer
 * points at, which is no pointer data-element in a program without FORCE - and that is
 * what the real compiler writes (DR5 534-535).
 * Not measured: X over a loop (the label of a loop is reached from below, so X is not
 * known there - the same rule as for A, byte-rules.md 1.7).
 */
/* 1 if the line is the call that ends a routine or the program: "JPL I (5LEAV" (RETURN) or
 * "JPL I (5QUIT" (RETURN in the main program).
 * RULE: such a call leaves what X is known to hold as it was, like the rest of the register
 * memory (routine_return in emit100_routines.inc: 5LEAV never comes back to the word
 * behind its call, so nothing known there is ever used on that way).
 * WHY: "IF memberUsed(i) >< 0 THEN IF ... THEN ... ENDIF ENDIF" inside a FOR whose body
 * ends "RETURN" in an earlier IF is ... LDX ,B i ; LDA ,X I ... ; SAA 0 ; JPL I (5LEAV ;
 * and the end of the loop is RADD AD1 CLD SX DA with NO second load of X (the chat server,
 * the loop of the routine behind reapDead, real object at 26313; BUGS.md nd100 D36).
 * LIMIT: the memory at the label behind it is still joined with every jump to it
 * (rec_scan), which can only forget more. */
static int rec_leave_call(const emitter *em, const item *it)
{
    const char *w;
    if (it->kind != IT_REF || strcmp(it->op, "jpl i") != 0)
    {
        return 0;
    }
    w = em->contents[it->n].text[0];
    return strcmp(w, "_5LEAV") == 0 || strcmp(w, "_5QUIT") == 0;
}

/* 1 if the line is a jump that is always taken: a jump that no skip stands in front of
 * and that is no jump on A or call. */
static int rec_jump_always(const emitter *em, size_t i)
{
    const item *it = &em->items[i];
    size_t k = i;
    if (it->kind != IT_JUMP || it->call || it->jax[0] || it->jax[2] == 'c')
    {
        return 0;
    }
    while (k > 0 && em->items[k - 1].kind == IT_BREAK)
    {
        k--;
    }
    return !(k > 0 && em->items[k - 1].kind == IT_INSN && starts(em->items[k - 1].op, "skp"));
}

/* 1 if the label of the intermediate form can only be reached from lines in front of it
 * (a loop head and the labels of local subroutines are not: label_only_from_before) */
static int rec_label_above(const emitter *em, int l)
{
    if (em->rt != NULL && l < em->rt->nlabels && !label_only_from_before(em, l))
    {
        return 0;
    }
    return l != em->self_label;
}

typedef int (*rec_loses_fn)(const emitter *, const item *, const ir_var *);
static int rec_state_at(const emitter *em, size_t pos, int kind, const ir_var *v,
                        rec_loses_fn loses);

/*
 * THE SCAN BEHIND "X STILL HOLDS v": reads every line from the load of X (item `from`)
 * up to (not including) item `end` and says whether X holds v there. `loses` (may be NULL)
 * is asked of every line that is reached and says "this line may change v itself".
 *
 * RULE: the code behind a jump that is always taken is not reached until a label, and a
 * label takes what X held at the jumps that lead to it - at all of them, and at the
 * code in front of it if that is reached. It does not take what the unreached code in
 * between would have left, and a jump that stands in front of a LATER load of X still
 * brought what X held at that jump.
 * WHY: "IF a THEN <calls> ELSE <uses i as an index> ENDIF" where the label of the ELSE
 * part is reached by the skip's jump only: the real compiler has no second "LDX" there
 * (the chat server, routine peerTick, real object at 33235: "JPL I ; JPL I ; JMP" and
 * then, at the label of the next branch, "LDA ,X I" with no LDX although X was loaded
 * again, with the same index, after the jump to that label was written). It is the
 * finding of PLANC-500 G, "a label right behind an unconditional jump takes the record
 * whole" (docs/be-nd100/byte-rules.md 4); BUGS.md nd100 D36.
 * LIMIT: a label reached from below (a loop) gives X up, as before. Code behind a RETURN
 * is reached as before (rec_leave_call). Measured with X as an index of a word of the
 * frame; the same rule is used for the address of a record and a pointer (one memory of
 * X in the real compiler).
 */
static int rec_scan(const emitter *em, size_t from, size_t end, int kind, const ir_var *v,
                    rec_loses_fn loses)
{
    size_t i;
    int live = 1;
    int dead = 0;
    char *jst = NULL; /* per line after `from`: 1 in code not reached, 2 a jump
                                   taken with X known, 3 a jump taken with X unknown */
    if (end > em->nitems)
    {
        end = em->nitems;
    }
    for (i = from + 1; i < end; i++)
    {
        const item *it = &em->items[i];
        int ok = 1; /* this line leaves X as it was */
        switch (it->kind)
        {
        case IT_BREAK:
            continue;
        case IT_INSN:
            ok = rec_keeps_x(it->op);
            break;
        case IT_REF:
            ok = starts(it->op, "lda") || starts(it->op, "sta") || starts(it->op, "ldt") ||
                 starts(it->op, "stz") || starts(it->op, "add") || starts(it->op, "sub") ||
                 starts(it->op, "mpy") || starts(it->op, "ldd") || starts(it->op, "std") ||
                 starts(it->op, "ldf") || starts(it->op, "stf") || starts(it->op, "and") ||
                 starts(it->op, "ora") || rec_leave_call(em, it);
            break;
        case IT_JUMP:
            ok = !(it->call || it->jax[2] == 'c'); /* a call; JPC counts X */
            if (!it->call)
            {
                if (jst == NULL)
                {
                    jst = (char *)calloc(end - from + 1, 1);
                }
                if (jst != NULL)
                {
                    jst[i - from] = dead ? 1 : live ? 2 : 3;
                }
            }
            break;
        case IT_LABEL:
        {
            int in_all = 1;
            int reached = !dead;
            size_t j;
            if (!rec_label_above(em, it->n))
            {
                live = 0;
                dead = 0;
                continue;
            }
            for (j = 0; j < i; j++)
            {
                const item *jp = &em->items[j];
                int st;
                if (jp->kind != IT_JUMP || jp->call || jp->n != it->n)
                {
                    continue;
                }
                if (j > from)
                {
                    st = jst != NULL ? jst[j - from] : 1;
                }
                else
                {
                    st = rec_state_at(em, j, kind, v, loses) ? 2 : 3;
                }
                if (st == 2)
                {
                    reached = 1;
                }
                else if (st == 3)
                {
                    in_all = 0;
                    reached = 1;
                }
            }
            live = (dead ? 1 : live) && in_all && reached;
            dead = 0;
            continue;
        }
        default:
            ok = 0;
            break;
        }
        if (dead)
        {
            continue; /* not reached */
        }
        if (!ok || (loses != NULL && loses(em, it, v)))
        {
            live = 0;
        }
        if (rec_jump_always(em, i))
        {
            dead = 1;
        }
    }
    free(jst);
    return live;
}

/* 1 if X holds `v` of `kind` in front of item `pos`: the last load of X in front of it was
 * of v and nothing since has changed that (rec_scan). The loads are in em->xl. */
static int rec_state_at(const emitter *em, size_t pos, int kind, const ir_var *v,
                        rec_loses_fn loses)
{
    size_t k;
    for (k = em->nxl; k > 0; k--)
    {
        if (em->xl[k - 1].item < pos)
        {
            break;
        }
    }
    if (k == 0 || em->xl[k - 1].kind != kind || em->xl[k - 1].var != v)
    {
        return 0;
    }
    return rec_scan(em, em->xl[k - 1].item, pos, kind, v, loses);
}

static int rec_loses_value(const emitter *em, const item *it, const ir_var *v)
{
    return rec_may_change(em, it, v);
}

static int rec_x_holds(const emitter *em, int kind, const ir_var *v)
{
    if (v == NULL || em->xk != kind || em->xk_var != v || em->xk_rt != em->rt ||
        em->xk_item >= em->nitems)
    {
        return 0;
    }
    return rec_scan(em, em->xk_item, em->nitems, kind, v,
                    kind == XK_VALUE ? rec_loses_value : NULL);
}

/* 1 if X is known to hold what the pointer data-element v holds (XK_VALUE); for
 * dispose_statement (emit100.c): "77 =: p3.px ; DISPOSE p3" is SAA 115 ; LDX I p3 ; STA ,X 0
 * ; COPY SX DA ; JPL I (5DISPOS (PLANC-100 F, tutorial T1202 1136-1142). Measured there only:
 * other loads of a pointer that X holds keep LDA I. */
static int rec_ptr_in_x(const emitter *em, const ir_var *v)
{
    return rec_x_holds(em, XK_VALUE, v);
}

/* The line just written loaded X with `kind` of `v`. */
static void rec_x_is(emitter *em, int kind, const ir_var *v)
{
    em->xk = kind;
    em->xk_var = v;
    em->xk_item = em->nitems - 1;
    em->xk_rt = em->rt;
    /* every load of X is kept, for the jumps that were written between two of them
     * (rec_state_at; emptied behind each routine, finish_routine) */
    if (em->nxl == em->capxl)
    {
        size_t newcap = em->capxl ? 2 * em->capxl : 64;
        struct xload *bigger = (struct xload *)realloc(em->xl, newcap * sizeof *em->xl);
        if (bigger == NULL)
        {
            refuse(em, "out of memory");
            return;
        }
        em->xl = bigger;
        em->capxl = newcap;
    }
    em->xl[em->nxl].item = em->xk_item;
    em->xl[em->nxl].kind = kind;
    em->xl[em->nxl].var = v;
    em->nxl++;
}

/* ---- components ------------------------------------------------------------------------ */

enum
{
    RC_MODULE = 1, /* a record of the module: X := its address, "LDX * n"         */
    RC_GPTR,       /* behind a pointer of the module: X := the pointer, "LDX I * n" */
    RC_FPTR,       /* behind a pointer in the stack element: "LDX ,B d"; its first
                           word is "I ,B d" without X                                  */
    RC_WORKED,     /* behind an address that is worked out into A: COPY SA DX     */
    RC_ELEM,       /* an element of an array of records of the module, constant index:
                           LDX * base ; AAX n (rec_elem)                            */
    RC_NESTED      /* a component of a record inside a record of the module (ir.h
                           rec_nested): LDX * n ; AAX i, `d` the word of the inner record */
};

/*
 * An element of an array of records of the module (E1; probes DR4, DRA1 to DRA5, DRB1,
 * DRB2, DRC1, DRC2; docs/be-nd100/record-patterns.md 3.1). The front end gives it as the
 * IRX_ELEM of BYTES (size 1) over the array, its index the byte offset: a constant, or
 * "index * bytes of one record". The word of the list holds the address for index 0
 * (lowest index times the record taken off), so a constant index is "AAX n" with n = index
 * times the words of one record - not the lowest index taken off.
 */
typedef struct
{
    const ir_var *var;  /* the array */
    int64_t off;        /* bytes from its start to the address for index 0 (base_word) */
    int rs;             /* the words of one record */
    int cst;            /* 1: the index is a constant */
    int c;              /* cst: words from the address for index 0, -128 to 127 */
    const ir_expr *idx; /* !cst: the index as a 16-bit value (index_16) */
    int frame;          /* 1: the array is declared in a routine (E7): `var` is NULL and `off` is
                          the frame offset of the word that holds the address for index 0 */
} relem;

/* X := the address for index 0 of the array of records `r`: a word of a list ("LDX * n"), or
 * the word of the frame of an array declared in a routine ("LDX ,B d", tests/oracle100 LX3) */
static void relem_ldx(emitter *em, const relem *r)
{
    if (r->frame)
    {
        insn(em, "ldx ,b %d", frame_at(em, r->off));
        return;
    }
    ref(em, "ldx", base_word(em, r->var, r->off));
}

typedef struct
{
    int kind;
    const ir_var *var;   /* RC_MODULE: the record; RC_GPTR: the pointer */
    int d;               /* RC_FPTR: the B displacement of the pointer */
    int k;               /* the word of the component, from the start of the record */
    const ir_expr *addr; /* RC_WORKED: the address */
    int velem;           /* RC_WORKED: an element of an array of records, index worked out */
    relem re;            /* RC_ELEM, and RC_WORKED with velem */
} comp;

/*
 * 1 if el is the IRX_ELEM of an array of records of the module (pure: writes nothing, so
 * the questions rec_is_operand and rec_comp ask can use it). Fills r. An index that is
 * neither a constant within AAX's reach nor "16-bit value * bytes of one record" is not
 * recognised (0): the callers refuse it by name.
 * ir_var.elem_size is what tells a record array from BYTES (1): 2 bytes or more.
 */
static int rec_elem_parse(const ir_expr *el, relem *r)
{
    const ir_var *v;
    int32_t n;
    int found_const;

    memset(r, 0, sizeof *r);
    if (el != NULL && el->kind == IRX_ELEM && el->size == 1 && el->a != NULL &&
        el->a->kind == IRX_DESC && el->a->var == NULL && el->b != NULL)
    {
        /* an array of records declared in a routine (E7): the word of the frame; the bytes of
         * a record are the constant factor of an index that is worked out */
        r->frame = 1;
        r->off = el->a->value;
        v = NULL;
    }
    else if (el == NULL || el->kind != IRX_ELEM || el->size != 1 || el->a == NULL ||
             el->a->kind != IRX_VAR || el->a->var == NULL || el->b == NULL)
    {
        return 0;
    }
    else
    {
        v = el->a->var;
        if (!v->is_array || v->external || v->elem_size < 2 || v->elem_size % 2 != 0 ||
            el->a->value % 2 != 0)
        {
            return 0;
        }
        r->var = v;
        r->off = el->a->value;
        r->rs = (int)(v->elem_size / 2);
    }
    /* A constant index reaches here as the product of two constants (lower.c, record_where
     * leaves "index * bytes of a record" unfolded for this layout) or as one constant: the
     * bytes from the address for index 0, worked out at 16 bits, the ND-100's word. */
    if (el->b->kind == IRX_MUL && el->b->a != NULL && el->b->b != NULL &&
        el->b->a->kind == IRX_CONST && el->b->b->kind == IRX_CONST)
    {
        n = (int32_t)(int16_t)((uint16_t)el->b->a->value * (uint16_t)el->b->b->value);
        found_const = 1;
    }
    else
    {
        found_const = is_const(el->b, &n);
    }
    if (found_const)
    {
        if (n % 2 != 0 || n / 2 < -128 || n / 2 > 127)
        {
            return 0;
        }
        r->cst = 1;
        r->c = n / 2;
        return 1;
    }
    if (el->b->kind == IRX_MUL && el->b->b != NULL && is_const(el->b->b, &n) &&
        (v != NULL ? n == (int32_t)v->elem_size : (n >= 2 && n % 2 == 0)))
    {
        if (v == NULL)
        {
            r->rs = n / 2;
        }
        r->idx = index_16(el->b->a);
        return r->idx != NULL;
    }
    return 0;
}

/* 1 if the address `addr` (the address of a component, as the front end gives it) is that of
 * an element of an array of records, recognised or not. */
static int rec_is_elem_addr(const ir_expr *addr)
{
    return addr != NULL && addr->kind == IRX_ADDR && addr->a != NULL && addr->a->kind == IRX_ELEM &&
           addr->a->size == 1 && addr->a->a != NULL &&
           ((addr->a->a->kind == IRX_VAR && addr->a->a->var != NULL && addr->a->a->var->is_array &&
             addr->a->a->var->elem_size >= 2) ||
            (addr->a->a->kind == IRX_DESC && addr->a->a->var == NULL)); /* E7 */
}

/* For elem_of (emit100_data.inc): 1 if `addr` is the address of an element of an array of
 * records of the module with a CONSTANT index (rec_elem_parse), and then the array, the bytes
 * from its start to the address for index 0, and the words from that address to the element
 * (the AAX of E1). */
static int reca_relem(const ir_expr *addr, const ir_var **var, int64_t *off, int *words,
                      const ir_expr **idx, int *rs)
{
    relem r;
    if (!rec_is_elem_addr(addr) || !rec_elem_parse(addr->a, &r))
    {
        return 0;
    }
    *var = r.var;
    *off = r.off;
    *rs = r.rs;
    if (r.cst)
    {
        *words = r.c;
        return 1;
    }
    *idx = r.idx;
    return 2;
}

/* 1 if e is a component of an element of an array of records whose index is worked out
 * (pure; emit100.c binary() asks) */
static int rec_velem_operand(const ir_expr *e)
{
    relem r;
    return e != NULL && e->kind == IRX_AT && e->size == 2 && rec_is_elem_addr(e->a) &&
           rec_elem_parse(e->a->a, &r) && !r.cst;
}

/* 1 if e is a one-word component of a record this file reaches through X, and what it
 * is. Refuses nothing: the caller says what it could not do. `whole`: 1 to take a place
 * of any size (a whole record for rec_copy), 0 for a one-word component. */
static int rec_comp(const emitter *em, const ir_expr *e, comp *c, int whole)
{
    memset(c, 0, sizeof *c);
    if (e == NULL || (!whole && e->size != 2) || e->value % 2 != 0 || e->value < 0 ||
        e->value / 2 > 127)
    {
        return 0;
    }
    c->k = (int)(e->value / 2);
    if (e->kind == IRX_VAR)
    {
        /* An imported record too: PLANC-100 F reaches its components the same way with a
         * REF group at the word (measured 2026-10-12: docs/be-nd100/module-patterns.md 4.3;
         * tests/oracle100 MR1+MR2, the real object and program file; BUGS.md nd100 D17). */
        if (e->var == NULL || !e->var->is_record)
        {
            return 0;
        }
        c->kind = RC_MODULE;
        c->var = e->var;
        if (e->rec_nested)
        {
            /* "o . i . x" (lower.c field_place): a one-word component, or a 32-bit one for
             * the pair paths (emit100_long.inc: ECHOUD line 93 "0 =: myaddr.sin_addr.in_l1"
             * is LDD * ; LDX * ; AAX 2 ; STD ,X 0 in PLANC-100 F); other sizes were not
             * measured */
            if ((whole && e->size != 4) || e->rec_inner < 0 || e->rec_inner % 2 != 0 || e->rec_inner / 2 > 127)
            {
                return 0;
            }
            c->kind = RC_NESTED;
            c->d = (int)(e->rec_inner / 2);
            c->k = (int)((e->value - e->rec_inner) / 2);
        }
        return 1;
    }
    if (e->kind != IRX_AT || e->a == NULL)
    {
        return 0;
    }
    switch (rec_ptr(em, e->a, &c->var, &c->d))
    {
    case 1:
        c->kind = RC_GPTR;
        break;
    case 2:
        c->kind = RC_FPTR;
        break;
    default:
        c->kind = RC_WORKED;
        c->addr = e->a;
        /* an element of an array of records: one-word components only (a whole record
         * is rec_side's, the wider ones of emit100_long.inc were not measured) */
        if (!whole && e->size == 2 && rec_is_elem_addr(e->a) && rec_elem_parse(e->a->a, &c->re))
        {
            if (c->re.cst)
            {
                c->kind = RC_ELEM;
            }
            else
            {
                c->velem = 1;
            }
        }
        else if (whole && e->size == 4 && rec_is_elem_addr(e->a) &&
                 rec_elem_parse(e->a->a, &c->re) && c->re.cst)
        {
            /* a 32-bit component of an element with a constant index (E7, LX5: LDD value ;
             * LDX ,B ptr ; AAX 3 ; STD ,X 1) */
            c->kind = RC_ELEM;
        }
        break;
    }
    return 1;
}

/* 1 if e is a component that can be the operand of an instruction while A holds
 * something else: X is loaded without A (RP 1.3).
 *     r1.ca + r2.ca        LDX * ; LDA ,X 0 ; LDX * ; ADD ,X 0              (DR1 612-615)
 *     x - r1.ca            LDA I x ; LDX * ; SUB ,X 0                       (DR5 642-644)
 *     x / r1.ca            LDA I x ; SAD SHR 20 ; LDX * ; LDT ,X 0 ; RDIV ST (DR5 662-666)
 *     IF x < r1.ca         LDA I x ; LDX * ; LDT ,X 0 ; SKP DA LST ST       (DR5 674-677)
 *     (x + 1) * r1.cb      LDA I x ; AAA 1 ; LDX * ; MPY ,X 1               (DR5 764-767)
 *     v - p.ca             LDA ,B -171 ; SUB I ,B -172                      (DR5 552-553)
 */
static int rec_is_operand(const emitter *em, const ir_expr *e)
{
    comp c;
    if (e == NULL || (e->kind != IRX_VAR && e->kind != IRX_AT))
    {
        return 0;
    }
    return rec_comp(em, e, &c, 0) && c.kind != RC_WORKED;
}

static void rec_addr_eval(emitter *em, const ir_expr *e);
static int routine_word(emitter *em, const ir_routine *rt); /* emit100_routines.inc */

/* X := the address of the record of `c`, unless X is known to hold it (rec_x_holds).
 *     RC_MODULE   LDX * n                                                   (DR1 513)
 *     RC_GPTR     LDX I * n; COPY SA DX when A is known to hold the pointer:
 *                 "rp =: rq ; rq.cc =: y" is LDA I rp ; STA I rq ; COPY SA DX ; LDA ,X 2
 *                                                                           (DR2 623-626)
 *     RC_FPTR     LDX ,B d; COPY SA DX when A is known to hold that word: a routine with
 *                 a record in-value starts STA ,B -172 ; COPY SA DX ; LDA ,X 1
 *                                                                           (DR3 562-564)
 * A is left as it is by all three. */
static void rec_x(emitter *em, const comp *c)
{
    const ir_var *v;
    switch (c->kind)
    {
    case RC_MODULE:
        if (rec_x_holds(em, XK_ADDR, c->var))
        {
            return;
        }
        ref(em, "ldx", address_of(em, c->var));
        rec_x_is(em, XK_ADDR, c->var);
        return;
    case RC_GPTR:
        if (rec_x_holds(em, XK_VALUE, c->var))
        {
            return;
        }
        if (em->a_var == c->var)
        {
            insn(em, "copy sa dx");
        }
        else
        {
            ref(em, "ldx i", address_of(em, c->var));
        }
        rec_x_is(em, XK_VALUE, c->var);
        return;
    case RC_FPTR:
        v = frame_var(em, c->d);
        if (rec_x_holds(em, XK_VALUE, v))
        {
            return;
        }
        if (em->a_var != NULL && em->a_var == v)
        {
            insn(em, "copy sa dx");
        }
        else
        {
            insn(em, "ldx ,b %d", c->d);
        }
        rec_x_is(em, XK_VALUE, v);
        return;
    case RC_ELEM:
        /* RULE: X is loaded again for every use - the real compiler does not remember it
         * (DRA1 514-531: LDX * ; AAX 6 ; STA ,X 1 ; LDX * ; AAX 6 ; LDA ,X 1 with the same
         * element twice), and an index of 0 writes no AAX (DRB2 540-541: a2(0).pb is LDX *
         * ; LDA ,X 1). X is not recorded as holding anything (rec_x_is) for that reason. */
        relem_ldx(em, &c->re);
        if (c->re.c != 0)
        {
            insn(em, "aax %d", c->re.c);
        }
        return;
    case RC_NESTED:
        /* RULE: X := the address of the record of the module, then AAX the word of the
         * inner record (none at word 0); X is loaded again for every use and is not
         * recorded as holding anything.
         * WHY: PLANC-100 F, tests/oracle100 RLY9 (r1.s.v with s at word 2: LDX * ; AAX 2 ;
         * LDA ,X 0, r1.s.w LDX * ; AAX 2 ; LDA ,X 1; 11 =: r2.s.v SAA 13 ; LDX * ; AAX 2 ;
         * STA ,X 0), RLY10, RLZ3 (s at word 3, both sides of a sum and a store), RLZ1 (s
         * at word 0: LDX * ; STA ,X 0, then LDX * again for the plain r1.c behind it).
         * LIMIT: one inner level, a record of the module (lower.c refuses the rest). */
        ref(em, "ldx", address_of(em, c->var));
        if (c->d != 0)
        {
            insn(em, "aax %d", c->d);
        }
        return;
    default:
        return;
    }
}

/* "op" (lda, sta, stz, add, sub, mpy, ldt, and, ora, ldd, std, ldf, stf) on the component
 * `c`, which is not RC_WORKED. The first word behind a pointer of the stack element is
 * taken indirect through that word, X or no X (DR5 520-535: LDX ,B -172 ; LDA ,X 1 ; ...
 * LDA I ,B -172 ; ... STZ I ,B -172 ; STZ ,X 1), and so are the two and three words of a
 * small record there (LDD I ,B -171, LDF I ,B -170: DR7 531-533). */
static void rec_op(emitter *em, const char *op, const comp *c)
{
    if (c->kind == RC_FPTR && c->k == 0)
    {
        insn(em, "%s i ,b %d", op, c->d);
        return;
    }
    rec_x(em, c);
    insn(em, "%s ,x %d", op, c->k);
}

/* op with the component e as its operand; A is left alone until the operation. Only for
 * rec_is_operand(e). Called by op_elem (emit100_data.inc). */
static void rec_operand(emitter *em, const char *op, const ir_expr *e)
{
    comp c;
    if (!rec_comp(em, e, &c, 0) || c.kind == RC_WORKED)
    {
        refuse(em, "this kind of record component as an operand");
        return;
    }
    rec_op(em, op, &c);
}

/*
 * A component of the record that a pointer COMPONENT points at: "r.pc.v", "rp.pc.v",
 * "IND(r.pc).v", "IND(rp.pc).v" (probes DP4 to DP8). The pointer component is loaded
 * straight into X, no A:
 *     r.pc.v =: x         LDX * r ; LDX ,X k(pc) ; LDA ,X k(v) ; STA I x       (DP5 512-515)
 *     rp.pc.v =: x        LDX I rp ; LDX ,X k(pc) ; LDA ,X k(v)                (DP6 512-514)
 *     x =: rp.pc.v        LDA I x ; LDX I rp ; LDX ,X k(pc) ; STA ,X k(v)      (DP7 512-515)
 * Returns 1 and the pointer component in *ic when `addr` (the address of the record, as the
 * front end gives it, under a widening) is such a component of a record of the module or
 * behind a pointer of the module. */
static int rec_chain(const emitter *em, const ir_expr *addr, comp *ic)
{
    const ir_expr *in = addr != NULL && addr->kind == IRX_WIDEN ? addr->a : addr;
    if (in == NULL || in->size != 2 || (in->kind != IRX_AT && in->kind != IRX_VAR))
    {
        return 0;
    }
    if (!rec_comp(em, in, ic, 0))
    {
        return 0;
    }
    return ic->kind == RC_MODULE || ic->kind == RC_GPTR;
}

/* X := the record the pointer component `ic` points at */
static void rec_chain_x(emitter *em, const comp *ic)
{
    /* RULE: the record or pointer of the first step is ALWAYS loaded, never taken from X
     * (X held the record: DP5 reloads it) and never from A (A held the pointer: DP6 has LDX I
     * rp, not COPY SA DX).
     * WHY: DP5 512-513, DP6 512-513 against the single-step forms of DR1 and DR2, which
     * do use both.
     * LIMIT: measured with one earlier use of the record or pointer each. */
    if (ic->kind == RC_MODULE)
    {
        ref(em, "ldx", address_of(em, ic->var));
    }
    else
    {
        ref(em, "ldx i", address_of(em, ic->var));
    }
    insn(em, "ldx ,x %d", ic->k);
}

/*
 * ELEMENTS OF AN ARRAY OF RECORDS WITH AN INDEX THAT IS WORKED OUT (E1; DRA2, DRA3, DRB1,
 * DRB2, DRC1, DRC2). The index times the words of one record goes into A, the address
 * word into X, and the product is added to X from A or from T:
 *     ra(i).cc =: x        LDA I i ; MPY * 3 ; LDX * ra ; RADD SA DX ; LDA ,X 2 ; STA I x
 *     ra(i - 1).ca        LDA I i ; AAA -1 ; MPY * 3 ; ...                       (DRA3)
 *     a2(i).pb            LDA I i ; SHA 1 ; ...        a power of two is a shift, 2 4 8
 *     a5(i).me            LDA I i ; MPY * 5 ; ...      any other size is MPY (3 5 6)
 *     a1(i).za (1 word)   LDT I i ; LDX * ; RADD ST DX ; LDA ,X 0   no product, T      (DRB1)
 * A STORE: the product waits in a word of the stack element, the value is brought into A
 * behind it, and T takes the product back:
 *     x =: ra(i).ca        LDA I i ; MPY * 3 ; STA ,B t ; LDA I x ; LDT ,B t ; LDX * ;
 *                          RADD ST DX ; STA ,X 0                            (DRA2, DRC1)
 *     x + 1 =: ra(i).cc    LDA I x ; AAA 1 ; STA ,B t1 ; LDA I i ; MPY * 3 ; STA ,B t2 ;
 *                          LDA ,B t1 ; LDT ,B t2 ; LDX * ; RADD ST DX ; STA ,X 2   (DRA2)
 *     5 =: a1(i).za        SAA 5 ; LDT I i ; LDX * ; RADD ST DX ; STA ,X 0   1 word (DRC2)
 * A value that is a constant (0 too: SAA 0, never STZ), a data-element or a component
 * reached without A is "simple" and is loaded after the product; a sum, difference or
 * product is "worked out": it goes first and waits. Anything else was not measured and is
 * refused.
 */
static void rec_scale(emitter *em, int rs)
{
    int n = 0;
    while ((1 << n) < rs)
    {
        n++;
    }
    if ((1 << n) == rs)
    {
        if (n > 3)
        {
            refuse(em, "an array of records of more than 8 words to a record (not measured, "
                       "BUGS.md nd100 D15)");
            return;
        }
        insn(em, "sha %d", n);
    }
    else
    {
        ref(em, "mpy", constant_word(em, rs));
    }
}

/* The index of the element `r` into A and multiplied (rs words), or - for a record of one
 * word - into T. Returns 0 and refuses what was not measured. */
static int rec_velem_index(emitter *em, const relem *r)
{
    if (r->rs == 1)
    {
        if (!is_place(em, r->idx))
        {
            refuse(em, "an array of one-word records whose index is worked out (not measured, "
                       "BUGS.md nd100 D15)");
            return 0;
        }
        op_simple(em, "ldt", r->idx);
        return 1;
    }
    eval(em, r->idx);
    rec_scale(em, r->rs);
    return em->why == NULL;
}

/* X := the address of the element: the address word, then the product from A (the index
 * stands in A: a load) or from T (a store, and a record of one word) */
static void rec_velem_x(emitter *em, const relem *r, int from_t)
{
    relem_ldx(em, r);
    insn(em, from_t ? "radd st dx" : "radd sa dx");
}

static void rec_velem_load(emitter *em, const comp *c)
{
    if (!rec_velem_index(em, &c->re))
    {
        return;
    }
    rec_velem_x(em, &c->re, c->re.rs == 1);
    insn(em, "lda ,x %d", c->k);
}

/*
 * TWO COMPONENTS OF ELEMENTS OF AN ARRAY OF RECORDS, BOTH WITH A WORKED-OUT INDEX, ADDED
 *
 * Rule: "a(i).cb + a(i - 1).ca" works both indexes out first, the left one, then the right
 *   one, each multiplied and saved in a word of the stack element; then T takes the left
 *   one, X the address, LDA the component, and the same for the right one with ADD:
 *       LDA ,B i ; SHA 1 ; STA ,B t1 ; LDA ,B i ; AAA -1 ; SHA 1 ; STA ,B t2 ;
 *       LDT ,B t1 ; LDX ,B a ; RADD ST DX ; LDA ,X 1 ;
 *       LDT ,B t2 ; LDX ,B a ; RADD ST DX ; ADD ,X 0
 * Evidence: PLANC-100 F, tests/oracle100 LRA6 line 11 (a an array of records of two words
 *   that is a parameter, real code 471-522) and LRA5 line 14 ("ga(i,j).ca + ra(i,j).cb",
 *   ga of the module, ra of the routine: the same, with LDX of the word of the list for ga).
 *   The same line goes on with a sum on the left: "... + ra(1,j).ca" is the sum saved,
 *   STA ,B t1, the index into t2, then LDA ,B t1 ; LDT ,B t2 ; LDX ,B ra ; RADD ST DX ;
 *   ADD ,X 0 (LRA5 real code 567-600).
 *   "a(i,j).ca - a(i,j).cb" is the same with SUB ,X in place of ADD ,X (tests/oracle100
 *   LRA8 line 18, real code 573-614). LRA8 also holds two routines with an array of one
 *   name and one row length: each routine has its own word of the list for the length
 *   (MPY * 47 from 467 and from 550 reach 536 and 617), as the lists of ours are kept.
 * Limit: "+" and "-", records of more than one word; on the left an element as above, and
 *   for "+" also a sum, difference or product. Every other pair is refused by binary_early.
 */
static int rec_velem_pair(emitter *em, int kind, const ir_expr *a, const ir_expr *b)
{
    comp ca;
    comp cb;
    int t1;
    int t2;
    int left_elem;
    if ((kind != IRX_ADD && kind != IRX_SUB) || !rec_comp(em, b, &cb, 0) || !cb.velem ||
        cb.re.rs == 1)
    {
        return 0;
    }
    left_elem = rec_comp(em, a, &ca, 0) && ca.velem;
    if (kind == IRX_SUB && !left_elem)
    {
        return 0; /* a sum minus an element: not measured */
    }
    if (left_elem ? ca.re.rs == 1
                  : (a == NULL || a->size != 2 || has_store(a) ||
                     (a->kind != IRX_ADD && a->kind != IRX_SUB && a->kind != IRX_MUL)))
    {
        return 0;
    }
    if (left_elem ? !rec_velem_index(em, &ca.re) : (eval(em, a), em->why != NULL))
    {
        return 1;
    }
    t1 = temp_get(em);
    insn(em, "sta ,b %d", t1);
    if (rec_velem_index(em, &cb.re))
    {
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        if (left_elem)
        {
            insn(em, "ldt ,b %d", t1);
            rec_velem_x(em, &ca.re, 1);
            insn(em, "lda ,x %d", ca.k);
        }
        else
        {
            insn(em, "lda ,b %d", t1);
        }
        insn(em, "ldt ,b %d", t2);
        rec_velem_x(em, &cb.re, 1);
        insn(em, kind == IRX_SUB ? "sub ,x %d" : "add ,x %d", cb.k);
        temp_put(em);
    }
    temp_put(em);
    return 1;
}

/* 1 if the value of a store can be loaded after the index of the place (a constant, a
 * data-element, a component reached without A); 0 for a sum, difference or product that
 * waits; -1 for anything else. */
static int rec_velem_value(const emitter *em, const ir_expr *v)
{
    int32_t n;
    if (v == NULL || v->size != 2 || has_store(v))
    {
        return -1;
    }
    if (is_const(v, &n) || is_place(em, v) || rec_is_operand(em, v))
    {
        return 1;
    }
    if (v->kind == IRX_ADD || v->kind == IRX_SUB || v->kind == IRX_MUL)
    {
        return 0;
    }
    return -1;
}

/* RULE: behind a store into an element of an array of records A is still known to hold the
 * data-element that was stored - no second load of it (DRB1 637-643: "x =: a4(i).qc ; x =:
 * a1(i).za" has LDA I x once). WHY: measured there; the register memory forgets A at every
 * "sta ,x" (regs_insn) because the call arguments need that. LIMIT: a data-element value
 * only; nothing is measured for a constant or a worked-out value, A is unknown then. */
static void rec_velem_keeps_a(emitter *em, const ir_expr *value)
{
    /* A word of the frame (a parameter, a local) is loaded again: "n =: ra(n - 1).cb ;
     * ra(n + 1).cb =: x" with ra declared in the routine is ... STA ,X 1 ; LDA ,B n ; AAA 1
     * (tests/oracle100 LXR1). Measured for a record array of a routine; the same rule holds
     * for an array inside a record (DRP6). */
    if (is_global(em, value) && place_var(em, value) != NULL)
    {
        em->a_var = place_var(em, value);
    }
}

static void rec_velem_store(emitter *em, const ir_expr *st, const comp *c)
{
    const ir_expr *value = st->a;
    int simple = rec_velem_value(em, value);
    int t1 = 0;
    int t2 = 0;

    if (simple < 0)
    {
        refuse(em, "this value stored into an element of an array of records (BUGS.md nd100 "
                   "D15)");
        return;
    }
    if (c->re.rs == 1)
    {
        /* no product: the value first, then T takes the index (DRC2 515-521) */
        eval(em, value);
        if (!em->why && rec_velem_index(em, &c->re))
        {
            rec_velem_x(em, &c->re, 1);
            insn(em, "sta ,x %d", c->k);
            rec_velem_keeps_a(em, value);
        }
        return;
    }
    if (!simple)
    {
        eval(em, value);
        t1 = temp_get(em);
        insn(em, "sta ,b %d", t1);
    }
    if (!em->why && rec_velem_index(em, &c->re))
    {
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        if (simple)
        {
            eval(em, value);
        }
        else
        {
            insn(em, "lda ,b %d", t1);
        }
        insn(em, "ldt ,b %d", t2);
        rec_velem_x(em, &c->re, 1);
        insn(em, "sta ,x %d", c->k);
        rec_velem_keeps_a(em, value);
        temp_put(em);
    }
    if (!simple)
    {
        temp_put(em);
    }
}

/*
 * AN ARRAY OR BYTES INSIDE A RECORD OF THE MODULE (E2; BUGS.md nd100 D15; probes DR4,
 * DRD1, DRD2, DRD6, DRD7; docs/measurements/record-arrays-nd100-2026-10-18.md section 7).
 * The front end gives the element as the IRX_ELEM of the record data-element, its `value`
 * the bytes from the record to where index 0 would lie (elem_of fills elem.rec, elem.rk).
 *
 * BYTES go the way of the BYTES of the module, with the base in T as the record and the
 * words to the BYTES added: bytes_base is "LDT * rec ; AAT k" (no AAT for 0).
 *
 * A WORD ELEMENT is reached through X, the address of the record first, the index after:
 *     constant     LDX * rec ; AAX k ; AAX index         no AAX for 0 (DR4 760-761)
 *     data-element LDT I i ; LDX * rec ; AAX k ; RADD ST DX                 (DRD1, DRD6)
 *     i + or - c   LDX I i ; AAX c ; STX ,B t ; LDT ,B t ; LDX * rec ; AAX k ; RADD ST DX
 *                                                                        (DRD1 605-612)
 *     lda          ...  LDA ,X 0     (the component is the element: no displacement)
 * Nothing in these writes A, so a value waiting in A (an operator's left side) stays
 * there: ADD ,X 0, SUB ,X 0, LDT ,X 0 follow the same set-up (DRD6). A STORE: the value
 * first and then the set-up, except for "i + or - c" where the index is described into X
 * FIRST, then the value is loaded, then X is saved (DRD6 565-575). The constant 0 is
 * STZ ,X 0 for every index (DRD6); behind a store of a data-element A still holds it
 * (rec_velem_keeps_a). Other indexes (worked out in A, an element) were not measured and
 * are refused.
 */
/* 1 if `base` (the array of an IRX_ELEM) is the place of an array inside a record: a record of
 * the module, or - shape 1, E2b - a record reached through an address (IRX_AT) or a record
 * that is a local (IRX_LOCAL with in_record). Pure; elem_of says which address kinds are
 * built. */
static int reca_base(const ir_expr *base)
{
    if (base == NULL)
    {
        return 0;
    }
    if (base->kind == IRX_VAR)
    {
        return base->var != NULL && base->var->is_record && !base->var->is_array &&
               !base->var->external;
    }
    if (base->kind == IRX_AT)
    {
        return base->shape == 1;
    }
    return base->kind == IRX_LOCAL && base->shape == 1 && base->in_record;
}

static int reca_is_velem(const ir_expr *e)
{
    const ir_var *av = NULL;
    int64_t aoff = 0;
    int words = 0;
    int rs = 0;
    const ir_expr *ridx = NULL;
    return e != NULL && e->kind == IRX_ELEM && e->a != NULL && e->a->kind == IRX_AT &&
           reca_relem(e->a->a, &av, &aoff, &words, &ridx, &rs) == 2;
}

static int reca_is_word_elem(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_ELEM && e->size == 2 && reca_base(e->a);
}

static int reca_is_bytes_elem(const ir_expr *e)
{
    return e != NULL && e->kind == IRX_ELEM && e->size == 1 && reca_base(e->a);
}

/* How the index of a word element is described: 0 a constant (AAX), 1 a data-element (T),
 * 2 a data-element plus or minus a constant (X, saved into T), -1 anything else. */
static int reca_form(const emitter *em, const ir_expr *idx, int32_t *c)
{
    int32_t v;
    if (idx == NULL)
    {
        return -1;
    }
    if (is_const(idx, &v))
    {
        *c = (int16_t)v;
        return *c >= -128 && *c <= 127 ? 0 : -1;
    }
    if (is_place(em, idx))
    {
        return 1;
    }
    if ((idx->kind == IRX_ADD || idx->kind == IRX_SUB) && is_const(idx->b, &v) &&
        is_place(em, idx->a))
    {
        v = idx->kind == IRX_ADD ? (int16_t)v : -(int16_t)v;
        return v >= -128 && v <= 127 ? 2 : -1;
    }
    return -1;
}

/* 1 if the word element e can be the operand of an instruction while A holds something
 * else (the set-up writes X and T only). */
static int reca_operand(const emitter *em, const ir_expr *e)
{
    int32_t c = 0;
    const ir_expr *idx = index_16(e->b);
    if (e->a->kind == IRX_AT)
    {
        /* in an element of an array of records whose index is worked out the index is
         * worked out in A: the element is no operand while A holds something (DRQ1) */
        const ir_var *av = NULL;
        int64_t aoff = 0;
        int words = 0;
        int rs = 0;
        const ir_expr *ridx = NULL;
        if (reca_relem(e->a->a, &av, &aoff, &words, &ridx, &rs) == 2)
        {
            return 0;
        }
    }
    return idx != NULL && e->a->value % 2 == 0 && reca_form(em, idx, &c) >= 0;
}

/*
 * A WORD OF AN ARRAY INSIDE AN ELEMENT OF AN ARRAY OF RECORDS, THE INDEX OF THE ELEMENT WORKED
 * OUT, the index inside the record a constant (E2b; DRQ1, DRD4). The same as a component of such
 * an element (rec_velem_store: the index times the words of a record, the value waiting in a
 * word of the stack element), with the two AAX of the array in the record and the index added
 * to X after RADD ST DX:
 *     x =: ar(i).bi(3)    LDA I i ; MPY * 8 ; STA ,B t ; LDA I x ; LDT ,B t ; LDX * ; RADD ST DX ;
 *                         AAX 3 ; AAX 3 ; STA ,X 0
 *     x + 1 =: ar(i).bi(2) LDA I x ; AAA 1 ; STA ,B t1 ; (index) STA ,B t2 ; LDA ,B t1 ; LDT ,B t2 ; ...
 *     ar(i).bi(1) =: x    LDA I i ; MPY * 8 ; STA ,B t ; LDT ,B t ; LDX * ; RADD ST DX ; AAX 3 ;
 *                         AAX 1 ; LDA ,X 0     (a LOAD saves the product too, unlike a component)
 *     0 =: ar(i).bi(2)    LDA I i ; MPY * 8 ; LDX * ; RADD SA DX ; AAX 3 ; AAX 2 ; STZ ,X 0
 * Limit: a record of two words or more; the index inside the record a constant of -128 to 127.
 */
/* The place after the product (index of the record times its words) is in the word `t` of the
 * stack element, or in A (from_a).
 *     word    [LDT ,B t] ; LDX * array ; RADD ST DX (RADD SA DX from A) ; AAX words in the record ;
 *             AAX inner index
 *     BYTES   SAX inner index ; LDT * array ; LDX ,B t (COPY SA DX from A) ; RADD SX DT ;
 *             AAT words in the record ; SAX inner index        (DRQ1 1075-1121, DRD4 616-630)
 * Each AAX / AAT is left out when its number is 0.
 * The index inside the record a data-element of the module (el->rvar_idx; DRQ1, real code
 * 1424-1452): the word form adds it through T after the AAX of the words in the record,
 * "LDT I j ; AAX 3 ; RADD ST DX", and the BYTES form has "LDX I j" in place of each "SAX c". */
static void reca_velem_set(emitter *em, const elem *el, int t, int from_a)
{
    int32_t c = 0;
    (void)is_const(el->idx, &c);
    c = (int16_t)c;
    if (el->bytes)
    {
        if (el->rvar_idx)
        {
            op_simple(em, "ldx", el->idx);
        }
        else
        {
            insn(em, "sax %d", (int)c);
        }
        reca_arr_t(em, el);
        if (!from_a)
        {
            insn(em, "ldx ,b %d", t);
        }
        else
        {
            insn(em, "copy sa dx");
        }
        insn(em, "radd sx dt");
        if (el->rk != 0)
        {
            insn(em, "aat %d", el->rk);
        }
        if (el->rvar_idx)
        {
            op_simple(em, "ldx", el->idx);
        }
        else
        {
            insn(em, "sax %d", (int)c);
        }
        return;
    }
    if (!from_a)
    {
        insn(em, "ldt ,b %d", t);
    }
    reca_arr_x(em, el);
    insn(em, !from_a ? "radd st dx" : "radd sa dx");
    if (el->rvar_idx)
    {
        op_simple(em, "ldt", el->idx);
        if (el->rk != 0)
        {
            insn(em, "aax %d", el->rk);
        }
        insn(em, "radd st dx");
        return;
    }
    if (el->rk != 0)
    {
        insn(em, "aax %d", el->rk);
    }
    if (c != 0)
    {
        insn(em, "aax %d", (int)c);
    }
}

static int reca_velem_index(emitter *em, const elem *el)
{
    if (el->rrs == 1)
    {
        /* a record of one word: only the load was measured (DRU3, reca_velem_load) */
        refuse(em, "an array inside an element of an array of one-word records whose index is "
                   "worked out, other than a word loaded (not measured; BUGS.md nd100 D15)");
        return 0;
    }
    eval(em, el->ridx);
    rec_scale(em, el->rrs);
    return em->why == NULL;
}

static void reca_velem_load(emitter *em, const elem *el)
{
    int t;
    int32_t c = 0;
    if (el->rrs == 1 && !el->bytes && !el->rvar_idx && is_place(em, el->ridx) &&
        is_const(el->idx, &c))
    {
        /* a record of one word: the index of the element is the number of words, into T as
         * for a component of such a record (rec_velem_index), no product and no word of the
         * stack element: "ar(i).w(0) =: x" is LDT I i ; LDX * ar ; RADD ST DX ; LDA ,X 0
         * (tests/oracle100 DRU3, real code 510-513). An AAX for the words to the inner array
         * and for the inner index, each left out when 0 (both 0 in DRU3: not measured
         * otherwise, but the form of reca_velem_set). */
        op_simple(em, "ldt", el->ridx);
        reca_arr_x(em, el);
        insn(em, "radd st dx");
        if (el->rk != 0)
        {
            insn(em, "aax %d", el->rk);
        }
        if ((int16_t)c != 0)
        {
            insn(em, "aax %d", (int16_t)c);
        }
        insn(em, "lda ,x 0");
        return;
    }
    if (!reca_velem_index(em, el))
    {
        return;
    }
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    if (el->rvar_idx && !el->bytes)
    {
        /* PLANC-100 F loads the inner index into T once for nothing before the product is
         * taken back: "ar(i).bi(j) =: x" is LDA I i ; MPY * ; STA ,B t ; LDT I j ; LDT ,B t ;
         * LDX * ; RADD ST DX ; LDT I j ; AAX 3 ; RADD ST DX ; LDA ,X 0 (DRQ1 1424-1436;
         * docs/real-compiler-faults.md 2.29). A BYTES load has no such load: "ar(i).bs(j)
         * =: x" is LDA I i ; MPY * ; STA ,B t ; LDX I j ; LDT * ; LDX ,B t ; RADD SX DT ;
         * AAT 1 ; LDX I j ; LBYT (DRU1 607-620) - the form of reca_velem_set. */
        op_simple(em, "ldt", el->idx);
    }
    reca_velem_set(em, el, t, 0);
    temp_put(em);
    insn(em, el->bytes ? "lbyt" : "lda ,x 0");
}

/*
 * A WORD OF AN ARRAY INSIDE AN ELEMENT OF AN ARRAY OF RECORDS WHOSE INDEX IS WORKED OUT, AS AN
 * OPERAND of +, -, * or / beside a value that has to be worked out (E2b; tests/oracle100 DRU2,
 * DRU5, DRU6, DRU7). The product of the index (the index times the words of a record) always
 * waits in a word of the stack element; the element is the operand through X where it can be.
 *  element on the right: the value into a word t1, the product into t2, A loaded back, the
 *  element the operand:
 *     (n + 1) + ar(i).bi(2)   LDA I n ; AAA 1 ; STA ,B t1 ; LDA I i ; SHA 2 ; STA ,B t2 ;
 *                             LDA ,B t1 ; LDT ,B t2 ; LDX * ar ; RADD ST DX ; AAX 2 ; ADD ,X 0
 *                             (DRU2 524-537); "-" SUB ,X 0 (DRU5 524-537); "*" MPY ,X 0
 *                             (DRU2 555-570)
 *     (n + 2) / ar(i).bi(2)   ... LDA ,B t1 ; SAD SHR 20 ; LDT ,B t2 ; LDX * ; RADD ST DX ;
 *                             AAX 2 ; LDT ,X 0 ; RDIV ST (DRU5 555-572)
 *     an inner index that is a data-element: LDA ,B t1 ; LDT I j ; LDT ,B t2 ; LDX * ;
 *                             RADD ST DX ; LDT I j ; RADD ST DX ; ADD ,X 0 (DRU7 527-544; the
 *                             first LDT I j is for nothing, real-compiler-faults.md 2.29)
 *  element on the left: the product into t1 first, then the other value:
 *     ar(i).bi(2) + (n + 1)   LDA I i ; SHA 2 ; STA ,B t1 ; LDA I n ; AAA 1 ; LDT ,B t1 ;
 *                             LDX * ; RADD ST DX ; AAX 2 ; ADD ,X 0 (DRU6 524-535); "*" MPY
 *                             ,X 0 (553-564)
 *     ar(i).bi(2) - (n - 1)   LDA I i ; SHA 2 ; STA ,B t1 ; LDA I n ; AAA -1 ; STA ,B t2 ;
 *                             LDT ,B t1 ; LDX * ; RADD ST DX ; AAX 2 ; LDA ,X 0 ; SUB ,B t2
 *                             (DRU6 602-615)
 *  a relation (kind RECA_REL), the element on the right: the code of "-" up to the element,
 *  which goes into T for the SKP:
 *     IF (n - 30) > ar(i).bi(3)  ... LDA ,B t1 ; LDT ,B t2 ; LDX * ; RADD ST DX ; AAX 3 ;
 *                             LDT ,X 0 ; SKP IF DT LST SA (DRU7 562-585)
 * Not measured, and refused: the element on the left of "/" or of a relation, MOD, a BYTES
 * element.
 * Returns 1 when it wrote the code (or refused), 0 when neither operand is such an element.
 */
static int reca_velem_binop(emitter *em, int kind, const ir_expr *a, const ir_expr *b)
{
    elem el;
    int t1;
    int t2;
    int right = b != NULL && b->size == 2 && reca_is_velem(b);
    int left = a != NULL && a->size == 2 && reca_is_velem(a);
    const char *op = kind == IRX_ADD ? "add" : kind == IRX_SUB ? "sub" : "mpy";
    if (right == left || (kind != IRX_ADD && kind != IRX_SUB && kind != IRX_MUL &&
                          kind != IRX_DIV && kind != RECA_REL))
    {
        return 0;
    }
    if (!elem_of(em, right ? b : a, &el))
    {
        return 1;
    }
    if (el.rsrc != RS_VELEM || el.bytes || (left && (kind == IRX_DIV || kind == RECA_REL)) ||
        el.rrs == 1)
    {
        refuse(em, "this element of an array inside an element of an array of records as an "
                   "operand (not measured; BUGS.md nd100 D48)");
        return 1;
    }
    if (left)
    {
        if (!reca_velem_index(em, &el))
        {
            return 1;
        }
        t1 = temp_get(em);
        insn(em, "sta ,b %d", t1);
        eval(em, b);
        if (kind == IRX_SUB)
        {
            t2 = temp_get(em);
            insn(em, "sta ,b %d", t2);
        }
        if (el.rvar_idx)
        {
            op_simple(em, "ldt", el.idx); /* not measured here: the form of the load */
        }
        reca_velem_set(em, &el, t1, 0);
        if (kind == IRX_SUB)
        {
            insn(em, "lda ,x 0");
            insn(em, "sub ,b %d", t2);
            temp_put(em);
        }
        else
        {
            insn(em, "%s ,x 0", op);
        }
        temp_put(em);
        return 1;
    }
    eval(em, a);
    t1 = temp_get(em);
    insn(em, "sta ,b %d", t1);
    if (!em->why && reca_velem_index(em, &el))
    {
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        insn(em, "lda ,b %d", t1);
        if (kind == IRX_DIV)
        {
            insn(em, ".word " WORD_SAD_SHR_16);
        }
        if (el.rvar_idx)
        {
            op_simple(em, "ldt", el.idx);
        }
        reca_velem_set(em, &el, t2, 0);
        if (kind == IRX_DIV || kind == RECA_REL)
        {
            insn(em, "ldt ,x 0");
            if (kind == IRX_DIV)
            {
                insn(em, "rdiv st");
            }
        }
        else
        {
            insn(em, "%s ,x 0", op);
        }
        temp_put(em);
    }
    temp_put(em);
    return 1;
}

static void reca_velem_store(emitter *em, const ir_expr *value, const elem *el)
{
    int32_t v = 0;
    /* a constant stored into BYTES is not a word-sized node: it is simple all the same */
    int simple = is_const(value, &v) ? 1 : rec_velem_value(em, value);
    int t1 = 0;
    int t2 = 0;

    if (!el->bytes && !el->rvar_idx && value->kind == IRX_ELEM && value->size == 2 && value->a &&
        value->a->kind == IRX_AT)
    {
        /* a word of an array inside an element of an array of records stored into another,
         * both elements with an index worked out, both inner indexes constants: both
         * products first, each into a word of the stack element, then the load and the
         * store: "ar(i).bi(1) =: ar(i).bi(3)" is LDA I i ; MPY * ; STA ,B t1 ; LDA I i ;
         * MPY * ; STA ,B t2 ; LDT ,B t1 ; LDX * ; RADD ST DX ; AAX 3 ; AAX 1 ; LDA ,X 0 ;
         * LDT ,B t2 ; LDX * ; RADD ST DX ; AAX 3 ; AAX 3 ; STA ,X 0 (tests/oracle100 DRQ1,
         * real code 1517-1540) */
        elem src;
        if (!elem_of(em, value, &src))
        {
            return;
        }
        if (src.rsrc == RS_VELEM && !src.bytes && !src.rvar_idx)
        {
            if (!reca_velem_index(em, &src))
            {
                return;
            }
            t1 = temp_get(em);
            insn(em, "sta ,b %d", t1);
            if (reca_velem_index(em, el))
            {
                t2 = temp_get(em);
                insn(em, "sta ,b %d", t2);
                reca_velem_set(em, &src, t1, 0);
                insn(em, "lda ,x 0");
                reca_velem_set(em, el, t2, 0);
                insn(em, "sta ,x 0");
                temp_put(em);
            }
            temp_put(em);
            return;
        }
    }
    if (simple < 0)
    {
        refuse(em, "this value stored into an array inside an element of an array of records "
                   "(BUGS.md nd100 D15)");
        return;
    }
    if (el->rvar_idx && !is_global(em, value))
    {
        /* measured: a data-element of the module stored into BYTES (DRQ1 1440-1452) and into
         * a word (DRU1 532-545) */
        refuse(em, "a store into an array inside an element of an array of records, both "
                   "indexes data-elements, of a value that is no data-element of the module "
                   "(not measured; BUGS.md nd100 D15)");
        return;
    }
    if (is_const(value, &v) && (int16_t)v == 0)
    {
        if (reca_velem_index(em, el))
        {
            reca_velem_set(em, el, 0, 1);
            if (el->bytes)
            {
                insn(em, "saa 0");
                insn(em, "sbyt");
            }
            else
            {
                insn(em, "stz ,x 0");
            }
        }
        return;
    }
    if (!simple)
    {
        eval(em, value);
        t1 = temp_get(em);
        insn(em, "sta ,b %d", t1);
    }
    if (!em->why && reca_velem_index(em, el))
    {
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        if (is_const(value, &v))
        {
            /* a constant stored into BYTES is a node of one byte, which eval refuses */
            if ((int16_t)v >= -128 && (int16_t)v <= 127)
            {
                insn(em, "saa %d", (int16_t)v);
            }
            else
            {
                ref(em, "lda", constant_word(em, v));
            }
        }
        else if (simple)
        {
            eval(em, value);
        }
        else
        {
            insn(em, "lda ,b %d", t1);
        }
        if (el->rvar_idx && !el->bytes)
        {
            /* the inner index into T once for nothing, as for a load: "x =: ar(i).bi(j)" is
             * LDA I i ; MPY * ; STA ,B t ; LDA I x ; LDT I j ; LDT ,B t ; LDX * ; RADD ST DX ;
             * LDT I j ; AAX 3 ; RADD ST DX ; STA ,X 0 (DRU1 532-545; docs/real-compiler-
             * faults.md 2.29) */
            op_simple(em, "ldt", el->idx);
        }
        reca_velem_set(em, el, t2, 0);
        insn(em, el->bytes ? "sbyt" : "sta ,x 0");
        /* behind the store A still holds a data-element of the module that was stored (DRQ3:
         * "x =: ar(i).bi(3) ; x + 1 =: ar(i).bi(2)" has LDA I x once), as for a component */
        if (is_global(em, value) && !el->bytes) /* BYTES: A is loaded again (DRQ4) */
        {
            rec_velem_keeps_a(em, value);
        }
        temp_put(em);
    }
    if (!simple)
    {
        temp_put(em);
    }
}

/* X := the address of the element of `el`. `held`: the index of form 2 is already in X. */
static void reca_x(emitter *em, const elem *el, int held)
{
    int32_t c = 0;
    int form = reca_form(em, el->idx, &c);
    int t;

    if (form < 0)
    {
        refuse(em, "an index of an array inside a record that is worked out in A or is an "
                   "element (not measured, BUGS.md nd100 D15)");
        return;
    }
    if (form == 0)
    {
        reca_start_x(em, el);
        if (el->rk != 0)
        {
            insn(em, "aax %d", el->rk);
        }
        if (c != 0)
        {
            insn(em, "aax %d", (int)c);
        }
        return;
    }
    if (form == 1)
    {
        op_simple(em, "ldt", el->idx);
    }
    else
    {
        if (!held)
        {
            index_to_x(em, el->idx);
        }
        t = temp_get(em);
        insn(em, "stx ,b %d", t);
        insn(em, "ldt ,b %d", t);
        temp_put(em);
    }
    reca_start_x(em, el);
    if (el->rk != 0)
    {
        insn(em, "aax %d", el->rk);
    }
    insn(em, "radd st dx");
}

static void reca_load(emitter *em, const elem *el)
{
    if (em->pend_a != NULL)
    {
        refuse(em, "a word of an array inside a record while an operand waits (not measured)");
        return;
    }
    if (el->rsrc == RS_VELEM)
    {
        reca_velem_load(em, el);
        return;
    }
    reca_x(em, el, 0);
    insn(em, "lda ,x 0");
}

static void reca_op(emitter *em, const char *op, const elem *el)
{
    if (el->rsrc == RS_VELEM)
    {
        refuse(em, "an array inside an element of an array of records, the index of the element "
                   "worked out, as an operand (measured in DRQ1, not built; BUGS.md nd100 D15)");
        return;
    }
    reca_x(em, el, 0);
    insn(em, "%s ,x 0", op);
}

/* value =: element. Called by elem_store, which has refused a call or a store in the value. */
static void reca_store(emitter *em, const ir_expr *value, const elem *el)
{
    int32_t v = 0;
    int32_t c = 0;
    int form = reca_form(em, el->idx, &c);
    int plain = is_const(value, &v) || is_place(em, value);

    if (el->rsrc == RS_VELEM)
    {
        reca_velem_store(em, value, el);
        return;
    }
    if (form < 0)
    {
        refuse(em, "an index of an array inside a record that is worked out in A or is an "
                   "element (not measured, BUGS.md nd100 D15)");
        return;
    }
    if (is_const(value, &v) && (int16_t)v == 0)
    {
        reca_x(em, el, 0);
        insn(em, "stz ,x 0");
        return;
    }
    if (form == 2 && reca_is_word_elem(value))
    {
        /* DRD9 600-617: both indexes are described first and each waits in a word of the
         * stack element ("LDX I i ; AAX 1 ; STX ,B t1 ; LDX I i ; AAX -1 ; STX ,B t2"), then
         * the source is reached from t1 and loaded, the place from t2 and stored */
        elem src;
        int t1;
        int t2;
        if (!elem_of(em, value, &src))
        {
            return;
        }
        if (reca_form(em, src.idx, &c) != 2)
        {
            refuse(em, "an element of an array inside a record stored into one with an index "
                       "'data-element +/- constant' (only that pair was measured; BUGS.md "
                       "nd100 D15)");
            return;
        }
        t1 = temp_get(em);
        t2 = temp_get(em);
        index_to_x(em, src.idx);
        insn(em, "stx ,b %d", t1);
        index_to_x(em, el->idx);
        insn(em, "stx ,b %d", t2);
        insn(em, "ldt ,b %d", t1);
        reca_start_x(em, &src);
        if (src.rk != 0)
        {
            insn(em, "aax %d", src.rk);
        }
        insn(em, "radd st dx");
        insn(em, "lda ,x 0");
        insn(em, "ldt ,b %d", t2);
        reca_start_x(em, el);
        if (el->rk != 0)
        {
            insn(em, "aax %d", el->rk);
        }
        insn(em, "radd st dx");
        insn(em, "sta ,x 0");
        temp_put(em);
        temp_put(em);
        return;
    }
    if (form == 2 && plain)
    {
        index_to_x(em, el->idx); /* described first, then the value, then X is saved */
    }
    if (is_const(value, &v))
    {
        if ((int16_t)v >= -128 && (int16_t)v <= 127)
        {
            insn(em, "saa %d", (int16_t)v);
        }
        else
        {
            ref(em, "lda", constant_word(em, v));
        }
    }
    else
    {
        eval(em, value);
    }
    if (em->why)
    {
        return;
    }
    reca_x(em, el, form == 2 && plain);
    insn(em, "sta ,x 0");
    /* RULE: behind the store A is known to hold a data-element of the MODULE that was stored;
     * a word of the frame (a parameter, a local) is loaded again. WHY: "v =: r.bi(2) ; v + 1
     * =: r.bs(1)" with v a parameter is ... STA ,X 0 ; LDA ,B v ; AAA 1 (tests/oracle100
     * DRD3 517-520, DRP6), and the same with the record in the module and with a pointer. */
    /* In an element of an array of records A is NOT known to hold it: "x =: ar(2).bi(i - 1) ;
     * x + ar(2).bi(j) =: x" is ... STA ,X 0 ... LDA ,X 0 ; ADD I x (tests/oracle100 DRQ2,
     * where ours had ADD ,X 0 with no load of x). Not measured: a second store of x. */
    if (is_global(em, value) && el->rsrc != RS_RELEM)
    {
        rec_velem_keeps_a(em, value);
    }
}

/* The value of the component e into A. A component behind an address that is worked out
 * (the record a routine gave back): the address into A, COPY SA DX, LDA ,X k - the form
 * of the record in-value (DR3 563-564); for a call it was measured with a whole record
 * (rec_copy), not with one component. */
static void rec_load(emitter *em, const ir_expr *e)
{
    comp c;
    if (!rec_comp(em, e, &c, 0))
    {
        refuse(em, "this kind of record component (not a whole word, or more than 127 "
                   "words into the record)");
        return;
    }
    if (c.kind == RC_WORKED)
    {
        comp ic;
        if (c.velem)
        {
            rec_velem_load(em, &c);
            return;
        }
        if (rec_is_elem_addr(c.addr))
        {
            refuse(em, "this element of an array of records (an index not measured, or a "
                       "component of more than one word; BUGS.md nd100 D15)");
            return;
        }
        if (rec_chain(em, c.addr, &ic))
        {
            rec_chain_x(em, &ic);
            insn(em, "lda ,x %d", c.k);
            return;
        }
        if (c.addr->kind == IRX_WIDEN && c.addr->a && c.addr->a->size == 2)
        {
            /* a pointer that is itself a 16-bit value from somewhere else - an element
             * of an array of pointers: "IND(pa(i)) + 1" is LDX I i ; LDX ,X I * pa ; LDA
             * ,X 0 ; AAA 1 (DM1 1032-1035). The forms are those of an index
             * (emit100_data.inc, index_to_x). */
            index_to_x(em, c.addr->a);
        }
        else
        {
            rec_addr_eval(em, c.addr);
            if (em->why)
            {
                return;
            }
            insn(em, "copy sa dx");
        }
        insn(em, "lda ,x %d", c.k);
        return;
    }
    rec_op(em, "lda", &c);
}

/* The address of an element of an array of records into A (E1, DR4 651-655, DRC2 554-573). */
static void rec_addr_rec_elem(emitter *em, const ir_expr *a)
{
    relem re;

    /* An element of an array of records (E1, DR4 651-655, DRC2 554-573):
             *     ADDR(ra(2))     LDA * (address for index 0) ; AAA 6   (index times words)
             *     ADDR(ra(i))     LDA I i ; MPY * 3 ; STA ,B t ; LDA * ; ADD ,B t
             *     ADDR(a2(i + 9)) the index worked out, SHA 1 for 2 words, then the same
             *     ADDR(a1(i))     LDA * ; ADD I i        a record of ONE word: no product
             * Index 0 (AAA 0), a record of more than 8 words that is a power of two and an
             * index worked out for a one-word record were not measured. */
    if (!rec_elem_parse(a, &re) || re.frame || (re.cst && re.c == 0) ||
        (!re.cst && re.rs == 1 && !is_place(em, re.idx)))
    {
        refuse(em, "the address of this element of an array of records (index 0, or "
                   "an index not measured; BUGS.md nd100 D15)");
        return;
    }
    if (re.cst)
    {
        ref(em, "lda", base_word(em, re.var, re.off));
        insn(em, "aaa %d", re.c);
        return;
    }
    if (re.rs == 1)
    {
        ref(em, "lda", base_word(em, re.var, re.off));
        op_simple(em, "add", re.idx);
        return;
    }
    if (rec_velem_index(em, &re))
    {
        int t = temp_get(em);
        insn(em, "sta ,b %d", t);
        ref(em, "lda", base_word(em, re.var, re.off));
        insn(em, "add ,b %d", t);
        temp_put(em);
    }
}

/* The address of an array element into A (RP 4.2, E1): a constant index of a word or BYTES
 * array, an element of an array of records, an index of a word array that is worked out. */
static void rec_addr_elem(emitter *em, const ir_expr *a)
{
    /* The address of an array element with a CONSTANT index (RP 4.2):
         *     ADDR(ia(2))      LDA * (the address ia would have for index 0) ; AAA 2
         *                                                                   (DF1 656-657)
         *     ADDR(s(2))       SAT 2 ; SHT SHR 1 ; LDA * (the address of s) ; RADD ST DA
         *                      - a BYTES element: the address of the WORD the byte lies
         *                      in. The index goes into T, is halved there (154077B) and
         *                      added to the word address; the compiler does not work the
         *                      constant out itself: index 0 is SAT 0 ; SHT SHR 1 too
         *                                                                   (DF1 536-541, 570-573)
         *     ADDR(buf(0))     SAT 0 ; SHT SHR 1 ; LDA ,B -172 ; RADD ST DA    buf a BYTES
         *                      parameter                                    (DF1 500-503)
         * So ADDR(s(2)) and ADDR(s(3)) are the same address (the probe prints 1 for
         * both differences from ADDR(s(0))).
         * Limit - refused, not measured: an index that is no constant from -128 to 127;
         * index 0 of a word array (whether AAA 0 is written); an array of records. */
    elem el;
    int32_t ci;
    if (a->size == 1 && a->a != NULL && a->a->kind == IRX_VAR && a->a->var != NULL &&
        a->a->var->is_array && a->a->var->elem_size >= 2)
    {
        rec_addr_rec_elem(em, a);
        return;
    }
    if (!elem_of(em, a, &el))
    {
        return;
    }
    {
        /* An element of an array of records declared in a routine (E7), a constant index:
         *     ADDR(ra(2))     LDA ,B (the frame word: the address for index 0) ; AAA 4
         * (index times words; probe LRA1, real code 472-473). Index 0 and an index that is
         * worked out were not measured: refused. */
        relem re;
        if (el.through_frame && a->b != NULL && a->b->kind == IRX_MUL &&
            rec_elem_parse(a, &re) && re.frame)
        {
            /* the index of a record arrives as "index * bytes of a record", unfolded
             * (rec_elem_parse); a BYTES parameter (DF1) has a plain index and goes on below */
            if (!re.cst || re.c == 0)
            {
                refuse(em, "the address of an element of an array of records in a routine, "
                           "index 0 or worked out (not measured, BUGS.md nd100 D15)");
                return;
            }
            insn(em, "lda ,b %d", el.d);
            insn(em, "aaa %d", re.c);
            return;
        }
    }
    if (!el.bytes && !el.through_frame && !el.rec && !is_const(el.idx, &ci))
    {
        /* The address of a word-array element of the module, the index worked out (an
             * argument of a STANDARD routine, NS8):
             *     ar(h)        LDA * (the address word) ; ADD I h
             *     ar(h + 1)    LDX I h ; AAX 1 ; LDA * (the address word) ; RADD SX DA
             * LIMIT: the index is a data-element of the module, or one plus or minus a
             * constant; anything else was not measured and is refused. */
        const ir_expr *ix = el.idx;
        if (is_place(em, ix))
        {
            ref(em, "lda", el.word);
            op_simple(em, "add", ix);
            return;
        }
        if ((ix->kind == IRX_ADD || ix->kind == IRX_SUB) && is_place(em, ix->a) &&
            is_const(ix->b, &ci) && (int16_t)ci >= -128 && (int16_t)ci <= 127)
        {
            index_to_x(em, ix);
            ref(em, "lda", el.word);
            insn(em, "radd sx da");
            return;
        }
        refuse(em, "the address of an array element whose index is worked out in a way "
                   "that was not measured (BUGS.md nd100 D15)");
        return;
    }
    /* RULE: index 0 of a word array of the module whose lowest index is 0 is the address
     * word alone, no AAA 0: ADDR(ia(0)) is LDA * (probe CA1, real code 507); the same word
     * is the MONITOR_CALL parameter tb(0), LDA * ; STA ,X 11 (probe CA2, real code 530-531;
     * the screen library's SetBreak and SetEcho).
     * LIMIT: a lowest index other than 0, an array of a routine or a parameter, an array in
     * a record: not measured, refused below. */
    if (is_const(el.idx, &ci) && (int16_t)ci == 0 && !el.bytes && !el.through_frame &&
        !el.rec && a->a != NULL && a->a->kind == IRX_VAR && a->a->var != NULL &&
        a->a->var->lower == 0)
    {
        ref(em, "lda", el.word);
        return;
    }
    if (!is_const(el.idx, &ci) || (int16_t)ci < -128 || (int16_t)ci > 127 ||
        (!el.bytes && (int16_t)ci == 0))
    {
        refuse(em, "the address of an array element whose index is not a constant, "
                   "or index 0 of a word array (BUGS.md nd100 D15)");
        return;
    }
    if (el.bytes)
    {
        insn(em, "sat %d", (int16_t)ci);
        insn(em, "sht -1");
    }
    if (el.through_frame)
    {
        insn(em, "lda ,b %d", el.d);
    }
    else
    {
        ref(em, "lda", el.word);
    }
    if (el.bytes)
    {
        insn(em, "radd st da");
    }
    else
    {
        insn(em, "aaa %d", (int16_t)ci);
    }
    return;
}

/*
 * An ADDRESS into A, as one word (RP 1.4).
 *     ADDR(r1) =: rp       LDA * (a word with the address of r1) ; STA I rp (DR2 510-511)
 *     ADDR(r1.cc) =: ip    LDA * (the address of r1) ; AAA 2 ; STA I ip     (DR2 771-773)
 *     lr RETURN            COPY SB DA ; AAA -170     the address of a record that is a
 *                          local: B + its displacement                      (DR3 552-553)
 *     viap(rp)             LDA I rp          a pointer is passed like any word
 *     r1 inr               LDA * (the address of r1) ; JPL I                (DR3 1030-1031)
 * Limit: the address of an array element (an array of records: LDA I i ; MPY * 3 ; STA
 * ,B t ; LDA * ; ADD ,B t, DR4 651-655) and of a component behind a pointer are measured
 * or not, but not built: refused.
 */
static void rec_addr_eval(emitter *em, const ir_expr *e)
{
    const ir_expr *a;
    const ir_var *gv = NULL;
    int d = 0;
    int32_t v;

    if (em->why)
    {
        return;
    }
    switch (rec_ptr(em, e, &gv, &d))
    {
    case 1:
        eval(em, e->kind == IRX_WIDEN ? e->a : e);
        return;
    case 2:
        /* the rule of eval(), IRX_LOCAL: no load when A is known to hold that word */
        if (!(em->a_var != NULL && em->a_var == frame_var(em, d)))
        {
            insn(em, "lda ,b %d", d);
        }
        return;
    default:
        break;
    }
    if (is_const(e, &v) && (int16_t)v == 0)
    {
        insn(em, "saa 0"); /* NIL */
        return;
    }
    if (e->size == 2 || (e->kind == IRX_WIDEN && e->a && e->a->size == 2))
    {
        eval(em, e->size == 2 ? e : e->a);
        return;
    }
    if (e->kind == IRX_CALL)
    {
        call_routine(em, e, 1);
        return;
    }
    /* "ADDR routine" is the word with the entry address of the routine: "ADDR setg =: rp" is
     * LDA * ; STA I rp, the word being "LR" of the routine (NP1 534-535) */
    if (e->kind == IRX_ADDR_RTN)
    {
        ref(em, "lda", routine_word(em, e->callee));
        return;
    }
    a = e->kind == IRX_ADDR ? e->a : NULL;
    /* ADDR of an imported data-element too: LDA * with a REF group at the word, as for its
     * components (rec_comp; tests/oracle100 MR1+MR2; BUGS.md nd100 D17) */
    if (a != NULL && a->kind == IRX_VAR && a->var && a->value % 2 == 0 && a->value >= 0 &&
        a->value / 2 <= 127)
    {
        ref(em, "lda", address_of_x(em, a));
        if (a->value != 0)
        {
            insn(em, "aaa %d", (int)(a->value / 2));
        }
        return;
    }
    if (a != NULL && a->kind == IRX_LOCAL)
    {
        insn(em, "copy sb da");
        insn(em, "aaa %d", frame_at(em, a->value));
        return;
    }
    if (a != NULL && a->kind == IRX_ELEM)
    {
        rec_addr_elem(em, a);
        return;
    }
    refuse(em, "the address of this (an array element, a component behind a pointer, an "
               "imported data-element) (BUGS.md nd100 D15)");
}

/* 1 if e is a value of four bytes in the intermediate form that is ONE word on the
 * ND-100, an address: what a record parameter, a record in-value, a record out-value and
 * ADDR hand over (lower.c, record_address). `slot_is_address`: the value goes into a slot
 * of ONE word (a parameter, an in-value or an out-value of 2 bytes). Then a 16-bit value
 * the front end widened is that value again, and a call of a routine whose out-value is
 * one word gives that word. A 4-byte IRX_LOCAL is an address only with the front end's
 * mark (ir.h, addr_slot): without it it is an INTEGER4, whose low word is NOT its first
 * word, and it stays refused. */
static int rec_is_address(const ir_expr *e, int slot_is_address)
{
    if (e == NULL || e->size != 4)
    {
        return 0;
    }
    if (e->kind == IRX_ADDR || e->kind == IRX_ADDR_RTN)
    {
        return 1;
    }
    if (!slot_is_address)
    {
        return 0;
    }
    return (e->kind == IRX_LOCAL && e->addr_slot) ||
           (e->kind == IRX_CALL && e->callee && e->callee->out_size == 2) ||
           (e->kind == IRX_WIDEN && e->a && e->a->size == 2);
}

/* ---- a record stored into a record ---------------------------------------------------- */

/* One side of a record copy. */
typedef struct
{
    int kind; /* 'M' a record of the module, 'L' a record that is a local,
                           'X' behind X (a pointer, loaded by rec_x or from A)          */
    int word; /* 'M': the content index of the word with its address */
    int d;    /* 'L': the B displacement of its first word */
    comp c;   /* 'X' */
    relem re; /* 'E': an element of an array of records, constant index (E1);
                 'V': the same with an index that is worked out (rec_copy_velem) */
    int ext;  /* 'M': the record is IMPORTed (its word is a REF group) */
} side;

static int rec_side(emitter *em, const ir_expr *e, side *s)
{
    memset(s, 0, sizeof *s);
    /* a whole record of the module; a record inside a record was not measured */
    /* a set of the module, whole, is copied as a record of as many words is: "w1 =: w2"
     * LDA I ; STA I, two words LDD I ; STD I, eight words SAX 7 ; LDA ,X I * ; STA ,X I * ;
     * AAX -2 ; JPC * -3 (PLANC-100 F, tests/oracle100 SU02 523-533). The front end makes
     * IRX_COPY of a data-element that is no record for a set only (lower_set_store). */
    if (e->kind == IRX_VAR && e->var && !e->var->external && e->value == 0 &&
        (e->var->is_record || (!e->var->is_array && e->size == 1)))
    {
        s->kind = 'M';
        s->word = base_word_eq(em, e->var, e->value, e->equiv);
        return 1;
    }
    /* an IMPORTed record, whole: the same loads and stores through the word the linker fills
     * with its address, "origin =: dots(i)" is LDD I * with REF ORIGIN at the word (PLANC-100
     * F, tutorial T1402 511, 620). Measured for one, two and three words only (rec_copy). */
    if (e->kind == IRX_VAR && e->var && e->var->external && e->value == 0 && e->var->is_record &&
        !e->var->is_array)
    {
        s->kind = 'M';
        s->ext = 1;
        s->word = base_word_eq(em, e->var, 0, e->equiv);
        return 1;
    }
    if (e->kind == IRX_LOCAL)
    {
        s->kind = 'L';
        s->d = frame_at(em, e->value);
        return em->why == NULL;
    }
    if (e->kind == IRX_AT && e->value == 0 && rec_is_elem_addr(e->a) &&
        rec_elem_parse(e->a->a, &s->re) && s->re.cst && s->re.c != 0)
    {
        /* a whole element of an array of records, constant index (E1, DRC3); of an array
         * declared in a routine too (E7, LRA2: rec_small) */
        s->kind = 'E';
        return 1;
    }
    if (e->kind == IRX_AT && e->value == 0 && rec_is_elem_addr(e->a) &&
        rec_elem_parse(e->a->a, &s->re) && !s->re.cst && !s->re.frame)
    {
        /* a whole element of an array of records of the module, the index worked out (SW01) */
        s->kind = 'V';
        return 1;
    }
    if (e->kind == IRX_AT && rec_comp(em, e, &s->c, 1))
    {
        s->kind = 'X';
        return 1;
    }
    return 0;
}

/* One load or one store of 1, 2 or 3 words ("lda/ldd/ldf", "sta/std/stf") at word k of
 * a side that is a record of the module or a local. */
static void rec_move(emitter *em, const char *op, const side *s, int k)
{
    char opi[36];
    if (s->kind == 'M')
    {
        check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
        ref(em, opi, s->word);
    }
    else
    {
        insn(em, "%s ,b %d", op, s->d + k);
    }
}

/* The same for any side when the record is one, two or three words: a record behind a
 * pointer through X, or indirect through the pointer's word of the stack element
 * (rec_op). Returns 0 and refuses for a shape that was not measured. `store`: 1 for the
 * target. */
static int rec_small(emitter *em, const char *op, const side *s, int store)
{
    char opi[36];
    if (s->kind == 'E')
    {
        /* SAX (index times words) ; LDA / LDD / LDF ,X I * (address for index 0); the store
         * the same (DRC3 532-535, 547-560, 564-575) */
        insn(em, "sax %d", s->re.c);
        if (s->re.frame)
        {
            /* the array declared in a routine: the address for index 0 is a word of the
             * frame, so the load and the store are B-relative, indirect, indexed: "ra(1) =:
             * ra(3)" of a two-word record is SAX 2 ; LDD I ,B ,X -170 ; SAX 6 ; STD I ,B ,X
             * -170 (tests/oracle100 LRA2 476-501) */
            insn(em, "%s ,b i ,x %d", op, frame_at(em, s->re.off));
            return 1;
        }
        check_fit(em, snprintf(opi, sizeof opi, "%s ,x i", op), sizeof opi);
        ref(em, opi, base_word(em, s->re.var, s->re.off));
        return 1;
    }
    if (s->kind != 'X')
    {
        rec_move(em, op, s, 0);
        return 1;
    }
    if (s->c.kind == RC_WORKED)
    {
        if (store)
        {
            refuse(em, "a record stored through an address that is worked out (BUGS.md "
                       "nd100 D15)");
            return 0;
        }
        if (rec_is_elem_addr(s->c.addr))
        {
            refuse(em, "a record inside an element of an array of records, stored as a whole "
                       "(not measured, BUGS.md nd100 D15)");
            return 0;
        }
        rec_addr_eval(em, s->c.addr);
        if (em->why)
        {
            return 0;
        }
        insn(em, "copy sa dx");
        insn(em, "%s ,x %d", op, s->c.k);
        return 1;
    }
    if (s->c.kind == RC_FPTR && s->c.k != 0)
    {
        refuse(em, "a record inside a record behind a parameter, stored as a whole "
                   "(BUGS.md nd100 D15)");
        return 0;
    }
    rec_op(em, op, &s->c);
    return 1;
}

/*
 * A WHOLE RECORD STORED INTO OR OUT OF AN ELEMENT OF AN ARRAY OF RECORDS OF THE MODULE WHOSE
 * INDEX IS WORKED OUT ('V' side of rec_copy), n words.
 * Rule (the base word holds the address for index 0, so ",X I *" reaches the element):
 *   s1 =: a1(i)  (1 word)   LDA I s1 ; LDX I i ; STA ,X I a1               the index a place
 *   s2 =: a2(i)  (2 words)  LDA I i ; SHA 1 ; STA ,B t ; LDD I s2 ; LDX ,B t ; STD ,X I a2
 *   s3 =: a3(i)  (3 words)  ... MPY * 3 ... LDF I s3 ... STF ,X I a3       (product: rec_scale)
 *   s2 =: a2(i + 1)         LDA I i ; AAA 1 ; SHA 1 ; ...                  the index worked out
 *   s4 =: a4(i)  (4 words)  LDA I i ; SHA 2 ; STA ,B t ; LDA * a4 ; ADD ,B t ; STA ,B t ;
 *                           SAX 3 ; LDA ,X I * s4 ; STA ,X I ,B t ; AAX -2 ; JPC * -3
 *   a2(i) =: t2             LDA I i ; SHA 1 ; COPY SA DX ; LDD ,X I a2 ; STD I t2   (3: LDF/STF)
 *   a2(i) =: a2(j)          LDA I i ; SHA 1 ; STA ,B t1 ; LDA I j ; SHA 1 ; STA ,B t2 ;
 *                           LDX ,B t1 ; LDD ,X I a2 ; LDX ,B t2 ; STD ,X I a2
 *   origin =: dots(i)       origin IMPORTed: LDD I * with REF ORIGIN at the word
 * The other side is a whole record of the module (or IMPORTed, up to three words), or for two
 * and three words a second such element.
 * Evidence: PLANC-100 F, tests/oracle100 SW01 (real code 610-674) and tutorial T1402 (506-513).
 * Limit, refused by name: any other pairing; the element as the source for one word or four
 * words or more; the element as the target of a loop from an IMPORTed record or an element;
 * a one-word element whose index is not a place; an array declared in a routine.
 */
static void rec_copy_velem(emitter *em, const side *s, const side *d, int n)
{
    static const char *const ld[] = {"", "lda", "ldd", "ldf"};
    static const char *const st[] = {"", "sta", "std", "stf"};
    char op[36];
    int t1;
    int t2;
    int l;

    if (s->kind == 'V' && d->kind == 'V')
    {
        if (n < 2 || n > 3)
        {
            refuse(em, "an element of an array of records stored into another, index worked "
                       "out, of one word or four words or more (not measured, BUGS.md nd100 D15)");
            return;
        }
        if (!rec_velem_index(em, &s->re))
        {
            return;
        }
        t1 = temp_get(em);
        insn(em, "sta ,b %d", t1);
        if (rec_velem_index(em, &d->re))
        {
            t2 = temp_get(em);
            insn(em, "sta ,b %d", t2);
            insn(em, "ldx ,b %d", t1);
            check_fit(em, snprintf(op, sizeof op, "%s ,x i", ld[n]), sizeof op);
            ref(em, op, base_word(em, s->re.var, s->re.off));
            insn(em, "ldx ,b %d", t2);
            check_fit(em, snprintf(op, sizeof op, "%s ,x i", st[n]), sizeof op);
            ref(em, op, base_word(em, d->re.var, d->re.off));
            temp_put(em);
        }
        temp_put(em);
        return;
    }
    if (s->kind == 'V')
    {
        if (d->kind != 'M' || n < 2 || n > 3)
        {
            refuse(em, "an element of an array of records, index worked out, stored as a whole "
                       "into this kind of place (not measured, BUGS.md nd100 D15)");
            return;
        }
        if (!rec_velem_index(em, &s->re))
        {
            return;
        }
        insn(em, "copy sa dx");
        check_fit(em, snprintf(op, sizeof op, "%s ,x i", ld[n]), sizeof op);
        ref(em, op, base_word(em, s->re.var, s->re.off));
        rec_move(em, st[n], d, 0);
        return;
    }
    if (s->kind != 'M' || (n > 3 && s->ext) || n > 128)
    {
        refuse(em, "this kind of record stored into an element of an array of records whose "
                   "index is worked out (not measured, BUGS.md nd100 D15)");
        return;
    }
    if (n == 1)
    {
        if (!is_place(em, d->re.idx))
        {
            refuse(em, "an array of one-word records whose index is worked out (not measured, "
                       "BUGS.md nd100 D15)");
            return;
        }
        rec_move(em, "lda", s, 0);
        /* LDX I i, and X is then known to hold i (emit100_idx.inc): the next "s2 =: a2(i)"
         * loads i with COPY SX DA (SW01 613) */
        index_to_x(em, d->re.idx);
        ref(em, "sta ,x i", base_word(em, d->re.var, d->re.off));
        return;
    }
    if (!rec_velem_index(em, &d->re))
    {
        return;
    }
    t1 = temp_get(em);
    insn(em, "sta ,b %d", t1);
    if (n <= 3)
    {
        rec_move(em, ld[n], s, 0);
        insn(em, "ldx ,b %d", t1);
        check_fit(em, snprintf(op, sizeof op, "%s ,x i", st[n]), sizeof op);
        ref(em, op, base_word(em, d->re.var, d->re.off));
        temp_put(em);
        return;
    }
    /* four words or more: the address of the element into the word of the stack element,
     * then the loop of rec_copy with the target taken from there */
    ref(em, "lda", base_word(em, d->re.var, d->re.off));
    insn(em, "add ,b %d", t1);
    insn(em, "sta ,b %d", t1);
    insn(em, "sax %d", n - 1);
    l = own_label(em);
    label(em, l);
    ref(em, "lda ,x i", s->word);
    insn(em, "sta ,x i ,b %d", t1);
    insn(em, "aax -2");
    jump(em, l);
    set_last_jax(em, "jpc"); /* written as "jpc" by print_routine; rec_check keeps it short */
    temp_put(em);
    em->xk = XK_NONE; /* the loop counted X down to -1 */
}

/*
 * "source =: target" between two records of the same type: IRX_COPY, e->value bytes
 * from the place e->a to the place e->b (RP 1.7).
 *
 * ONE, TWO OR THREE WORDS go through the registers A / A,D / T,A,D with one load and one
 * store, each side in its own form:
 *     p1 =: q1   (1 word)  LDA I p1 ; STA I q1                              (DR6 657-660)
 *     p2 =: q2   (2 words) LDD I p2 ; STD I q2                              (DR6 661-662)
 *     r1 =: r2   (3 words) LDF I r1 ; STF I r2                              (DR2 1015-1016)
 *     IND(rp) =: r2        LDX I rp ; LDF ,X 0 ; STF I r2                   (DR2 1036-1040)
 *     IND(pp) =: IND(pq)   LDX I pp ; LDF ,X 0 ; LDX I pq ; STF ,X 0        (DR7 762-765)
 *     mk(7) =: r2          JPL ; JPL ; COPY SA DX ; LDF ,X 0 ; STF I r2     (DR3 762-766)
 *     mk2(8) =: q2         JPL ; JPL ; COPY SA DX ; LDD ,X 0 ; STD I q2     (DR6 1004-1010)
 *     s1 =: l1   s1 a record parameter, l1 a local: LDA I ,B -172 ; STA ,B -165
 *     s2 =: l2             LDD I ,B -171 ; STD ,B -164
 *     s3 =: l3             LDF I ,B -170 ; STF ,B -162
 *     l3 =: d3             LDF ,B -162 ; STF I ,B -167                      (DR7 527-536)
 * FOUR OR FIVE WORDS between a record parameter and a local record: X gets the
 * parameter, three words go with LDF / STF and the rest with LDA / STA or LDD / STD:
 *     s =: lr    (4 words) LDX ,B -172 ; LDF ,X 0 ; STF ,B -170 ; LDA ,X 3 ; STA ,B -165
 *     lr =: d              LDX ,B -171 ; LDF ,B -170 ; STF ,X 0 ; LDA ,B -165 ; STA ,X 3
 *                                                                           (DR6 567-600)
 *     sx =: l5   (5 words) LDX ,B -172 ; LDF ,X 0 ; STF ,B -167 ; LDD ,X 3 ; STD ,B -164
 *     l5 =: dx             LDX ,B -171 ; LDF ,B -167 ; STF ,X 0 ; LDD ,B -164 ; STD ,X 3
 *                                                                           (DR7 572-603)
 * FOUR WORDS OR MORE between two records of the module: a loop over X, from the last
 * word down - JPC adds 1 to X and jumps while X is not negative, so with AAX -2 in front
 * X goes down by one each round:
 *     p4 =: q4   (4 words) SAX 3 ; LDA ,X I * p4 ; STA ,X I * q4 ; AAX -2 ; JPC * -3
 *                                                                           (DR6 663-667)
 *     p9 =: q9   (22 words) SAX 25 ; the same                               (DR6 675-701)
 * and with one side behind a pointer of the module, the pointer first goes into a word
 * of the stack element and the loop takes it from there:
 *     IND(pp) =: q4        LDA I pp ; STA ,B -172 ; SAX 3 ; LDA ,X I ,B -172 ; STA ,X I *
 *                          q4 ; AAX -2 ; JPC * -3                           (DR6 736-744)
 *     q4 =: IND(pp)        LDA I pp ; STA ,B -172 ; SAX 3 ; LDA ,X I * q4 ; STA ,X I ,B
 *                          -172 ; AAX -2 ; JPC * -3                         (DR6 745-753)
 * Limit - refused, because no probe had it: four words or more in any other pairing
 * (two locals, a parameter and a record of the module, two pointers, the record a
 * routine gave back); six words or more with a parameter or a local; a loop of more than
 * 128 words; a record inside a record behind a parameter.
 */
static void rec_copy(emitter *em, const ir_expr *e)
{
    static const char *const ld[] = {"", "lda", "ldd", "ldf"};
    static const char *const st[] = {"", "sta", "std", "stf"};
    side s;
    side d;
    int64_t n = e->value / 2;
    int t = 0;
    int l;
    int src_t = 0;
    int dst_t = 0;

    /* RULE: a set constant stored into a set data-element (one or two words) is loaded
     * through a word with its address and stored: "smalls (2, 4, 10:12) =: picked" is LDD I
     * * ; STD I picked, the empty set "smalls () =: picked" the same with two zero words.
     * The constant's words lie behind the routine's list of address words, as a text does
     * (lower.c lower_set_store: the image is a string of the unit).
     * WHY: PLANC-100 F, tutorial T1303 (the words 024070B 0 and 0 0 at the end of the unit,
     * reached through words the linker fills, AFR); one word: SX08.
     * LIMIT: one and two words; a longer constant was not measured. */
    if (e->a != NULL && e->a->kind == IRX_ADDR_STR && (e->value == 2 || e->value == 4))
    {
        const ir_string *str = &em->unit->strings[e->a->value];
        if (!rec_side(em, e->b, &d) || d.kind == 'V' || d.ext)
        {
            if (!em->why)
            {
                refuse(em, "a set constant stored into this kind of place (the ND-100)");
            }
            return;
        }
        ref(em, e->value == 2 ? "lda i" : "ldd i", text_word(em, str->text, str->len));
        (void)rec_small(em, st[n], &d, 1);
        return;
    }
    if (e->value <= 0 || e->value % 2 != 0 || !rec_side(em, e->a, &s) || !rec_side(em, e->b, &d))
    {
        if (!em->why)
        {
            refuse(em, "this kind of record stored into a record (BUGS.md nd100 D15)");
        }
        return;
    }
    if (s.kind == 'V' || d.kind == 'V')
    {
        rec_copy_velem(em, &s, &d, (int)n);
        return;
    }
    if (n > 3 && (s.ext || d.ext))
    {
        refuse(em, "an imported record of four words or more stored as a whole (not measured, "
                   "BUGS.md nd100 D15)");
        return;
    }
    if (n <= 3)
    {
        if (rec_small(em, ld[n], &s, 0))
        {
            (void)rec_small(em, st[n], &d, 1);
        }
        return;
    }
    if (n <= 5 && ((s.kind == 'X' && s.c.kind == RC_FPTR && s.c.k == 0 && d.kind == 'L') ||
                   (s.kind == 'L' && d.kind == 'X' && d.c.kind == RC_FPTR && d.c.k == 0)))
    {
        const side *x = s.kind == 'X' ? &s : &d;
        rec_x(em, &x->c);
        if (s.kind == 'X')
        {
            insn(em, "ldf ,x 0");
        }
        else
        {
            rec_move(em, "ldf", &s, 0);
        }
        if (d.kind == 'X')
        {
            insn(em, "stf ,x 0");
        }
        else
        {
            rec_move(em, "stf", &d, 0);
        }
        if (s.kind == 'X')
        {
            insn(em, "%s ,x 3", ld[n - 3]);
        }
        else
        {
            rec_move(em, ld[n - 3], &s, 3);
        }
        if (d.kind == 'X')
        {
            insn(em, "%s ,x 3", st[n - 3]);
        }
        else
        {
            rec_move(em, st[n - 3], &d, 3);
        }
        return;
    }
    if (n > 128 || s.kind == 'L' || d.kind == 'L' || s.kind == 'E' || d.kind == 'E' ||
        (s.kind == 'X' && d.kind == 'X') || (s.kind == 'X' && s.c.kind != RC_GPTR) ||
        (d.kind == 'X' && d.c.kind != RC_GPTR) || (s.kind == 'X' && s.c.k != 0) ||
        (d.kind == 'X' && d.c.k != 0))
    {
        refuse(em, "a record of four words or more stored into a record in a shape that "
                   "is not measured (BUGS.md nd100 D15)");
        return;
    }
    if (s.kind == 'X' || d.kind == 'X')
    {
        const side *x = s.kind == 'X' ? &s : &d;
        if (em->a_var != x->c.var)
        {
            ref(em, "lda i", address_of(em, x->c.var));
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        src_t = s.kind == 'X';
        dst_t = d.kind == 'X';
    }
    insn(em, "sax %d", (int)n - 1);
    l = own_label(em);
    label(em, l);
    if (src_t)
    {
        insn(em, "lda ,x i ,b %d", t);
    }
    else
    {
        ref(em, "lda ,x i", s.word);
    }
    if (dst_t)
    {
        insn(em, "sta ,x i ,b %d", t);
    }
    else
    {
        ref(em, "sta ,x i", d.word);
    }
    insn(em, "aax -2");
    jump(em, l);
    /* print_routine writes this jump as "jpc" (emit100.c); rec_check sees to it that it
     * is short */
    set_last_jax(em, "jpc");
    if (src_t || dst_t)
    {
        temp_put(em);
    }
    em->xk = XK_NONE; /* the loop counted X down to -1 */
}

/* After the routine is laid out: the JPC of a copy loop must be a short jump back - JPC
 * has no long form. A list of address words written inside the loop cannot push it out
 * of reach (a list is at most 124 words), so this is a check that fires on a defect of
 * this back end, never on a program. Called by settle() in emit100.c. */
static void rec_check(emitter *em)
{
    size_t i;
    for (i = 0; i < em->nitems; i++)
    {
        if (em->items[i].kind == IT_JUMP && em->items[i].jax[2] == 'c' && em->items[i].is_long)
        {
            refuse(em, "a copy loop whose jump back does not reach (a defect of the ND-100 "
                       "back end)");
        }
    }
}

/* ---- the hooks ------------------------------------------------------------------------ */

/*
 * Called at the top of eval() (emit100.c): the kinds of expression this file knows, into
 * A. Returns 1 if it was one of them.
 *   - an address (IRX_ADDR)
 *   - a component read as a value
 *   - a store into a component: the value first, then X, then the store -
 *         x =: rp.ca       LDA I x ; LDX I rp ; STA ,X 0                    (DR5 1056-1060)
 *         x + 1 =: r1.ca =: r1.ce   LDA I x ; AAA 1 ; LDX * ; STA ,X 0 ; STA ,X 4
 *                                                                           (DR1 750-754)
 *     Behind the store A is NOT known to hold the component: "r1.ca + r2.ca =: r1.ce ;
 *     r1.ce =: x" is ... STA ,X 4 ; LDA ,X 4 (DR1 617-620) - regs_insn forgets A at a
 *     store through X, which is that.
 */
/*
 * A WORD OF AN ARRAY INSIDE A RECORD THAT IS INSIDE A RECORD BEHIND A POINTER (E2b; tests/
 * oracle100 DRU4). The front end gives "p.inner.arr(k)" as the word at
 *     AT 0 ( (WIDEN p + C) + k * 2 )
 * with C the bytes from the record p points at to index 0 of the array - not as an element
 * whose record is behind p. PLANC-100 F has for it the code of an array that lies straight
 * in a record behind a pointer (reca_x, RS_GPTR and RS_FPTR; DRD3):
 *     5 =: p.inner.arr(2)       SAA 5 ; LDX I p ; AAX 1 ; AAX 2 ; STA ,X 0     (DRU4 510-514)
 *     p.inner.arr(i) =: x       LDT I i ; LDX I p ; AAX 1 ; RADD ST DX ; LDA ,X 0 (515-520)
 *     x + 1 =: p.inner.arr(3)   LDA I x ; AAA 1 ; LDX I p ; AAX 1 ; AAX 3 ; STA ,X 0 (537-543)
 * so this fills an `elem` of that kind and the code of emit100_data.inc does the rest.
 * Returns 1 for such a word, 0 for anything else (nothing written).
 */
static int rec_ptr_arr(const emitter *em, const ir_expr *e, elem *el)
{
    const ir_expr *sum;
    const ir_expr *scaled;
    const ir_var *gv = NULL;
    int d = 0;
    int how;
    if (e == NULL || e->kind != IRX_AT || e->size != 2 || e->value % 2 != 0 || e->a == NULL ||
        e->a->kind != IRX_ADD)
    {
        return 0;
    }
    sum = e->a->a;
    scaled = e->a->b;
    if (sum == NULL || scaled == NULL || sum->kind != IRX_ADD || sum->b == NULL ||
        sum->b->kind != IRX_CONST || sum->b->value % 2 != 0 || scaled->kind != IRX_MUL ||
        scaled->b == NULL || scaled->b->kind != IRX_CONST || scaled->b->value != 2)
    {
        return 0;
    }
    how = rec_ptr(em, sum->a, &gv, &d);
    if (how == 0 || index_16(scaled->a) == NULL ||
        (sum->b->value + e->value) / 2 < -128 || (sum->b->value + e->value) / 2 > 127)
    {
        return 0;
    }
    memset(el, 0, sizeof *el);
    el->idx = index_16(scaled->a);
    el->rec = 1;
    el->rk = (int)((sum->b->value + e->value) / 2);
    el->rsrc = how == 1 ? RS_GPTR : RS_FPTR;
    el->rvar = gv;
    el->rd = d;
    return 1;
}

static int rec_eval(emitter *em, const ir_expr *e)
{
    comp c;
    elem pel;

    if (e->kind == IRX_ADDR || e->kind == IRX_ADDR_RTN)
    {
        rec_addr_eval(em, e);
        return 1;
    }
    if (rec_ptr_arr(em, e, &pel))
    {
        reca_load(em, &pel); /* p.inner.arr(i) (DRU4) */
        return 1;
    }
    if (e->kind == IRX_STORE && e->b && rec_ptr_arr(em, e->b, &pel) && !has_store(e->a))
    {
        reca_store(em, e->a, &pel); /* x + 1 =: p.inner.arr(3) (DRU4) */
        return 1;
    }
    if ((e->kind == IRX_AT || (e->kind == IRX_VAR && e->var && e->var->is_record)) && e->size == 2)
    {
        rec_load(em, e);
        return 1;
    }
    if (e->kind == IRX_STORE && e->b &&
        (e->b->kind == IRX_AT || (e->b->kind == IRX_VAR && e->b->var && e->b->var->is_record)) &&
        e->b->size == 2)
    {
        if (rec_comp(em, e->b, &c, 0) && c.kind == RC_WORKED && c.addr->kind == IRX_WIDEN &&
            c.addr->a && c.addr->a->size == 2 && index_keeps_a(em, c.addr->a))
        {
            /* behind a pointer that goes into X without A, an element of an array of
             * pointers: "9 =: IND(pa(i))" is SAA 11 ; LDX I i ; LDX ,X I * pa ; STA ,X 0
             * (DR7 1101-1104) */
            eval(em, e->a);
            if (!em->why)
            {
                index_to_x(em, c.addr->a);
                insn(em, "sta ,x %d", c.k);
            }
            return 1;
        }
        if (rec_comp(em, e->b, &c, 0) && c.kind == RC_WORKED && c.velem)
        {
            rec_velem_store(em, e, &c);
            return 1;
        }
        if (rec_comp(em, e->b, &c, 0) && c.kind == RC_WORKED && rec_is_elem_addr(c.addr))
        {
            refuse(em, "a store into this element of an array of records (an index not "
                       "measured; BUGS.md nd100 D15)");
            return 1;
        }
        if (rec_comp(em, e->b, &c, 0) && c.kind == RC_WORKED)
        {
            comp ic;
            if (rec_chain(em, c.addr, &ic))
            { /* x =: rp.pc.v (DP7) */
                eval(em, e->a);
                if (!em->why)
                {
                    rec_chain_x(em, &ic);
                    insn(em, "sta ,x %d", c.k);
                }
                return 1;
            }
        }
        if (!rec_comp(em, e->b, &c, 0) || c.kind == RC_WORKED)
        {
            refuse(em, "a store into this kind of record component (behind an address "
                       "that is worked out, or more than 127 words into the record)");
            return 1;
        }
        eval(em, e->a);
        if (!em->why)
        {
            rec_op(em, "sta", &c);
        }
        return 1;
    }
    return 0;
}

/*
 * Called by statement() (emit100.c) for an expression that is a statement of its own.
 * Returns 1 if it was done here.
 *   - "0 =: component" and "NIL =: component": STZ, nothing loaded -
 *         0 =: r1.cb       LDX * ; STZ ,X 1                                 (DR1 636-637)
 *         0 =: rp.ca       LDX I rp ; STZ ,X 0                              (DR2 1013-1014)
 *         0 =: p.ca        STZ I ,B -172                                    (DR5 534)
 *         0 =: p3.a3 =: p3.b3   LDX * ; STZ ,X 0 ; STZ ,X 1    the places in the order
 *                               written                                     (DR7 751-753)
 *     Limit: only as a statement of its own.
 *   - a record stored into a record (rec_copy)
 */
/* 1 if e is "0 =: place" or "0 =: place =: place ..." where every place is one word and
 * at least one is a record component this file reaches (the chains of plain places are
 * store_zero's, emit100_routines.inc). *has: a component was seen. */
static int rec_zero_chain(const emitter *em, const ir_expr *e, int *has)
{
    comp c;
    int32_t v;
    if (e->kind != IRX_STORE || e->b == NULL || e->b->size != 2)
    {
        return 0;
    }
    if (e->b->kind == IRX_AT || (e->b->kind == IRX_VAR && e->b->var && e->b->var->is_record))
    {
        /* an element of an array of records is stored with SAA 0 ; LDX ; AAX ; STA, not STZ
         * (DRB2 534-537: "0 =: a3(2).cb") - not a chain of STZ */
        if (!rec_comp(em, e->b, &c, 0) || c.kind == RC_WORKED || c.kind == RC_ELEM)
        {
            return 0;
        }
        *has = 1;
    }
    else if (!is_place(em, e->b))
    {
        return 0;
    }
    if (is_const(e->a, &v))
    {
        return (int16_t)v == 0;
    }
    return rec_zero_chain(em, e->a, has);
}

static void rec_zero_write(emitter *em, const ir_expr *e)
{
    comp c;
    if (e->a->kind == IRX_STORE)
    {
        rec_zero_write(em, e->a);
    }
    if (rec_comp(em, e->b, &c, 0) && c.kind != RC_WORKED)
    {
        rec_op(em, "stz", &c);
    }
    else
    {
        place_op(em, "stz", e->b);
    }
}

static int rec_statement(emitter *em, const ir_expr *e)
{
    int has = 0;

    if (e->kind == IRX_COPY)
    {
        rec_copy(em, e);
        return 1;
    }
    if (rec_zero_chain(em, e, &has) && has)
    {
        rec_zero_write(em, e);
        return 1;
    }
    return 0;
}

/* 1 if there is a store or a call inside an index of two dimensions (has_store in
 * emit100.c asks): the 4-byte tree of +, - and * the front end makes, down to the 16-bit
 * values under the widenings. */
static int rec_index_has_store(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->size == 2)
    {
        return has_store(e);
    }
    switch (e->kind)
    {
    case IRX_CONST:
        return 0;
    case IRX_WIDEN:
        return rec_index_has_store(e->a);
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
        return rec_index_has_store(e->a) || rec_index_has_store(e->b);
    default:
        return 1;
    }
}

/* 1 if there is a store inside the address a component is reached through (has_store in
 * emit100.c asks). A pointer that lies in storage, the address of a data-element and a
 * call are none (a call is no store there: its place among the operands is measured). */
static int rec_addr_has_store(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_WIDEN)
    {
        return has_store(e->a);
    }
    if (e->kind == IRX_LOCAL || e->kind == IRX_VAR || e->kind == IRX_CONST || e->kind == IRX_CALL)
    {
        return 0;
    }
    if (e->kind == IRX_ADDR_RTN)
    {
        return 0;
    }
    if (e->kind == IRX_ADDR && e->a && (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL))
    {
        return 0;
    }
    if (e->kind == IRX_ADDR && e->a && e->a->kind == IRX_ELEM)
    {
        return has_store(e->a);
    }
    return 1;
}
