/*
 * emit100_pair.inc - part of emit100.c: an operator or a relation of 16-bit values where
 * one operand is an array element - both operands are DESCRIBED first.
 *
 * Read from the code the real PLANC-100 F wrote for tests/oracle100/EL5 (relations), EL6
 * and EL8 (+ - * / MOD), EL7 (the same with parameters and locals) and EL9 (an operand
 * that needs X or A while the other one's index stands there); the listing lines are in
 * docs/be-nd100/pair-patterns.md ("PP n"), copied there by tools/oracle/gendoc100.py. The
 * probes are made by tools/oracle/probes100/genp8.py.
 *
 * RULE - ONE ORDER FOR EVERY PAIR OF OPERANDS. It is the rule of a store into an element
 * (elem_store in emit100_data.inc; docs/be-nd100/store-patterns.md) and of 32-bit values
 * (docs/be-nd100/long-patterns.md section 8), for the two operands of an operator:
 *
 *   1. Each operand is described, the left one first. What is written for it:
 *        a constant, a data-element, a parameter, a local              nothing
 *        an element whose index is a constant or a data-element        nothing
 *        an element whose index is "data-element + or - a constant"    the index into X
 *        an element with any other index                               the index into A
 *        any other value                                               the value into A
 *   2. What a description left in A or X goes into a word of the stack element only at
 *      the moment an instruction is about to change that register: STA ,B t for A, STX ,B
 *      t for X (pair_hook, called for every line this back end writes).
 *   3. The LEFT operand is brought into A. What stands in A then gives way first: the
 *      index of the right element into a word (STA ,B t); a right VALUE into T for a
 *      relation (COPY SA DT), into a word for - / MOD. A constant or data-element is
 *      loaded; an element: its index into X (it stands there, or COPY SA DX, or LDX ,B t,
 *      or the load of the data-element) and LDA ,X I, or LDT base ; LBYT for BYTES - with
 *      STT ,B t in front of the LDT when the right value waits in T.
 *      + and * with a right VALUE and a left ELEMENT: the value stays in A and the
 *      element is the operand (ADD ,X I).
 *   4. The right operand is used. A word element: its index into X and the instruction
 *      itself, ADD / SUB / MPY ,X I, or LDT ,X I for a relation and a division. A BYTES
 *      element: its index into X, LDT base, the left value into a word (STA ,B t), LBYT,
 *      and then ADD ,B t / MPY ,B t / COPY CM2 SA DA ; ADD ,B t for "-", or COPY SA DT ;
 *      LDA ,B t for a relation and a division. The left value is NOT stored when it can
 *      be had again: a constant or data-element is loaded again (LDA I x, ADD I x), a
 *      value that already lies in a word is taken from there.
 *   The word a part was saved in is free again when the part is taken back; an index's
 *   word behind the LDT base or the instruction that used X. The next save takes the
 *   first free word (slot_get in emit100.c).
 *
 * WHY, some lines of each kind (the document has all of them):
 *   sb(i) >< sa(k)            LDX I i ; LDT * ; LBYT ; LDX I k ; LDT * ; STA ,B t ; LBYT ;
 *                             COPY SA DT ; LDA ,B t ; SKP DA UEQ ST          (EL5 642-653)
 *   sb(i) = sa(k + 1)         LDX I k ; AAX 1 ; STX ,B t ; LDX I i ; LDT * ; LBYT ; LDX ,B t ;
 *                             LDT * ; STA ,B t ; LBYT ; COPY SA DT ; LDA ,B t (EL5 674-707)
 *   sb(i - 1) >< sa(k * 2)    LDX I i ; AAX -1 ; LDA I k ; SHA 1 ; STA ,B t ; LDT * ; LBYT ;
 *                             LDX ,B t ; LDT * ; STA ,B t ; LBYT ...        (EL5 1141-1155)
 *   sb(i + j) > sa(k + 1)     LDA I i ; ADD I j ; LDX I k ; AAX 1 ; STX ,B t ; COPY SA DX ;
 *                             LDT * ; LBYT ; LDX ,B t ; LDT * ; STA ,B t ; LBYT ...
 *                                                                          (EL5 1300-1315)
 *   x = sb(i + j)             LDA I i ; ADD I j ; STA ,B t ; LDA I x ; LDX ,B t ; LDT * ; LBYT ;
 *                             COPY SA DT ; LDA I x ; SKP DA EQL ST          (EL5 2012-2023)
 *   sb(i) < x + 1             LDA I x ; AAA 1 ; COPY SA DT ; LDX I i ; STT ,B t ; LDT * ; LBYT ;
 *                             LDT ,B t ; SKP DA MLST ST                     (EL5 2112-2122)
 *   ia(i + j) >= ib(k + 1)    LDA I i ; ADD I j ; LDX I k ; AAX 1 ; STX ,B t ; COPY SA DX ;
 *                             LDA ,X I ; LDX ,B t ; LDT ,X I ; SKP DA GRE ST (EL5 2351-2362)
 *   x - ia(k + 1)             LDX I k ; AAX 1 ; LDA I x ; SUB ,X I : the index is described
 *                             BEFORE the data-element is loaded (EL8)
 *   ia(i - 1) + (x + 1)       LDX I i ; AAX -1 ; LDA I x ; AAA 1 ; ADD ,X I              (EL8)
 *   sb(i + j) - (x + 1)       LDA I i ; ADD I j ; STA ,B t1 ; LDA I x ; AAA 1 ; STA ,B t2 ;
 *                             LDX ,B t1 ; LDT * ; LBYT ; SUB ,B t2                       (EL6)
 *   sb(i) / sa(k)             LDX I i ; LDT * ; LBYT ; SWAP CLD SA DD ; LDX I k ; LDT * ; STA
 *                             ,B t ; LBYT ; COPY SA DT ; LDA ,B t ; RDIV ST              (EL6)
 * It was the first difference of the chat source CHATARR against the real object, "IF
 * inBuf(textAt + i - 1) >< myName(i - 1)" (BUGS.md nd100 D24).
 *
 * A REAL-COMPILER FAULT COPIED (BUGS.md nd100 D26; probe ELA; real-compiler-faults.md): a
 * division whose dividend can "be had again" and whose divisor is a BYTES element.
 * PLANC-100 F loads the dividend again behind the LBYT - "x / sb(i)" is LDA I x ; SAD SHR
 * 20 ; LDX I i ; LDT * ; LBYT ; COPY SA DT ; LDA I x ; RDIV ST - over the sign word the
 * widening had left in A, and the program prints 3 for 70 / 67 (the manual, RM 6288, gives
 * the quotient 1). Ours writes the same code and prints the same. A dividend that cannot be
 * had again waits in a word (STA ,B t ; LBYT ; COPY SA DT ; LDA ,B t), as PLANC-100 F
 * writes for "(x + 1) / sb(i)" (EL8).
 *
 * LIMIT: this path is taken only where pair_wanted says so - the right operand is an
 * element, or the left one is and the right one a value that has to be worked out - and
 * never when an operand holds a call or is a record component: those go the ways they
 * went before (binary and cond_jump in emit100.c). A right operand that is a constant or
 * a data-element needs no description and goes the old way too, which writes the same.
 * Every word taken is given back before the function returns, on the refused ways too.
 */

enum
{
    PK_PLAIN,
    PK_ELEM,
    PK_VALUE
};
enum
{
    PW_NONE,
    PW_A,
    PW_X,
    PW_SAVED,
    PW_T,
    PW_TSAVED
};
/* pair_op (PO_REL, PO_ADD, PO_SUB, PO_MUL, PO_DIV: the operator of the pair) is declared in
 * emit100.c, in front of binary and cond_jump, which ask pair_wanted. */

/* One operand of a pair. */
typedef struct part100
{
    int kind;         /* PK_PLAIN, PK_ELEM, PK_VALUE */
    const ir_expr *e; /* the operand as a 16-bit value */
    elem el;          /* PK_ELEM */
    int form;         /* PK_ELEM: the form of its index (index_form) */
    int where;        /* where its index (PK_ELEM) or its value (PK_VALUE) stands */
    int t;            /* PW_SAVED, PW_TSAVED: the word, a B displacement */
    int copy;         /* PK_VALUE in A while the word `t` holds it too */
} part100;

static int pair_first_is(const char *op, const char *const *names, size_t n)
{
    size_t i;
    size_t len = 0;
    while (op[len] != 0 && op[len] != ' ')
    {
        len++;
    }
    for (i = 0; i < n; i++)
    {
        if (strlen(names[i]) == len && strncmp(op, names[i], len) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* 1 if the instruction cannot change A (ND-100 Reference Manual ND-06.014.2A): stores,
 * loads of T and X, the skips, the two copies out of A. Anything not named counts as
 * changing A: a save too many costs a word, a save too few would lose a value. */
static int pair_keeps_a(const char *op)
{
    static const char *const keep[] = {"sta", "stz", "stx", "stt", "std", "stf",  "ldt",
                                       "ldx", "sat", "sax", "aax", "skp", "sbyt", "sht"};
    return pair_first_is(op, keep, sizeof keep / sizeof keep[0]) || starts(op, "copy sa dt") ||
           starts(op, "copy sa dx");
}

/* 1 if the instruction cannot change X: the same care the other way round. */
static int pair_keeps_x(const char *op)
{
    static const char *const keep[] = {
        "sta", "stz", "stx", "stt", "std", "stf", "lda", "ldt", "ldd",  "ldf",  "saa", "sat", "aaa",
        "aat", "add", "sub", "mpy", "and", "ora", "sha", "skp", "lbyt", "sbyt", "sht", "rdiv"};
    size_t n = strlen(op);
    if (pair_first_is(op, keep, sizeof keep / sizeof keep[0]) ||
        strcmp(op, ".word " WORD_SAD_SHR_16) == 0)
    {
        return 1;
    }
    /* an instruction between registers ("copy sa dt", "radd st da", "copy ad1 sx da")
     * whose target, the last word, is not X; a SWAP changes its source too */
    if (starts(op, "copy ") || starts(op, "radd ") || starts(op, "rsub "))
    {
        return !(n >= 3 && strcmp(op + n - 3, " dx") == 0);
    }
    if (starts(op, "swap "))
    {
        return strstr(op, " sx") == NULL && strstr(op, " dx") == NULL;
    }
    return 0;
}

static void pair_flush_a(emitter *em)
{
    part100 *p = em->pend_a;
    if (p == NULL)
    {
        return;
    }
    em->pend_a = NULL;
    p->t = slot_get(em, 1);
    p->where = PW_SAVED;
    insn(em, "sta ,b %d", p->t);
}

static void pair_flush_x(emitter *em)
{
    part100 *p = em->pend_x;
    if (p == NULL)
    {
        return;
    }
    em->pend_x = NULL;
    p->t = slot_get(em, 1);
    p->where = PW_SAVED;
    insn(em, "stx ,b %d", p->t);
}

/* 1 if the instruction cannot change T. Anything not named counts as changing T. */
static int pair_keeps_t(const char *op)
{
    static const char *const keep[] = {"sta",  "stz",  "stx",  "stt", "std",  "stf",  "lda", "ldx",
                                       "ldd",  "saa",  "aaa",  "aax", "sax",  "add",  "sub", "mpy",
                                       "and",  "ora",  "sha",  "skp", "lbyt", "sbyt", "rdiv"};
    size_t n = strlen(op);
    if (pair_first_is(op, keep, sizeof keep / sizeof keep[0]) ||
        strcmp(op, ".word " WORD_SAD_SHR_16) == 0)
    {
        return 1;
    }
    /* an instruction between registers whose target, the last word, is not T */
    if (starts(op, "copy ") || starts(op, "radd ") || starts(op, "rsub ") ||
        starts(op, "rexo ") || starts(op, "rand ") || starts(op, "rora "))
    {
        return !(n >= 3 && strcmp(op + n - 3, " dt") == 0);
    }
    return 0;
}

/*
 * T that waits. RULE: the value of an array element that an XOR or a division took into T
 * (LDT ,X I, or COPY SA DT behind the LBYT of a BYTES element) is kept as "waiting in T"
 * until the end of the statement: the first line behind it that may change T (a call, SAT,
 * LDT) is preceded by STT ,B t. Nothing is written when no such line comes in the
 * statement.
 * WHY: "OUTPUT(1,'I7',x XOR ia(2))" is ... LDA I x ; SAX 2 ; LDT ,X I ia ; REXO ST DA ; SAD
 * SHR 20 ; LDX ,B -176 ; STD ,X 12 ; STT ,B -172 ; JPL I (5UTI4 (XO51 563-573); the same
 * with a BYTES element (XO56), as an argument (XO61), inside a condition ("IF (x XOR ia(2))
 * > 5" is REXO ST DA ; STT ,B -172 ; SAT 5, XO66) and for "x / ia(2)" (XO62). Stored into a
 * data-element or an element there is no STT (XO10, XO65), and none when T was loaded from a
 * data-element ("p XOR y": XO55) or when the element was the left operand (XO64).
 * LIMIT: the division only with a word element as divisor; a relation with an element on the
 * right does not wait this way here (not measured).
 */
static void pair_t_wait(emitter *em)
{
    em->pend_t = 1;
}

static void pair_t_drop(emitter *em)
{
    if (em->pend_t_slot != 0)
    {
        slot_free(em, em->pend_t_slot);
        em->pend_t_slot = 0;
    }
    em->pend_t = 0;
}

/* Called for every line in front of its making (insn, ref, jump and label in emit100.c):
 * the part that waits in A or in X is saved if the line may change that register. `op`
 * is the instruction, NULL for a jump, a label and anything unknown. */
static void pair_hook(emitter *em, const char *op)
{
    if (em->pend_t && op != NULL && !pair_keeps_t(op))
    {
        em->pend_t = 0;
        em->pend_t_slot = slot_get(em, 1);
        insn(em, "stt ,b %d", em->pend_t_slot);
    }
    if (em->pend_a != NULL && (op == NULL || !pair_keeps_a(op)))
    {
        pair_flush_a(em);
    }
    if (em->pend_x != NULL && (op == NULL || !pair_keeps_x(op)))
    {
        pair_flush_x(em);
    }
}

/* For a store into an element (elem_store in emit100_data.inc): the index of the VALUE
 * stands in X while the index of the place is worked out. pair_hold_x says so; the hook
 * saves it with STX when a line is about to change X. pair_held_x ends that: 0 - it
 * still stands in X; 1 - it was saved, and *t is its word (to be given back with
 * slot_free). One at a time: elem_store does not come here again before it has asked. */
static part100 pair_held;

static void pair_hold_x(emitter *em)
{
    memset(&pair_held, 0, sizeof pair_held);
    pair_held.kind = PK_ELEM;
    pair_held.where = PW_X;
    em->pend_x = &pair_held;
}

static int pair_held_x(emitter *em, int *t)
{
    if (em->pend_x == &pair_held)
    {
        em->pend_x = NULL;
    }
    if (pair_held.where != PW_SAVED)
    {
        return 0;
    }
    *t = pair_held.t;
    return 1;
}

static int pair_has_call(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_CALL)
    {
        return 1;
    }
    return pair_has_call(e->a) || pair_has_call(e->b);
}

/* What kind of operand e is. Asks without refusing anything. */
static int pair_kind_of(const emitter *em, const ir_expr *e)
{
    int32_t v;
    if ((e->size == 2 && is_const(e, &v)) || is_place(em, e))
    {
        return PK_PLAIN;
    }
    if (!rec_is_operand(em, e) && elem_value(e) != NULL)
    {
        return PK_ELEM;
    }
    return PK_VALUE;
}

/* 1 if "a op b" goes by the rule of this file (see LIMIT in the head comment). */
static int pair_wanted(const emitter *em, pair_op op, const ir_expr *a, const ir_expr *b)
{
    int ka;
    int kb;
    if (a == NULL || b == NULL || a->size != 2 || b->size != 2)
    {
        return 0;
    }
    if (rec_is_operand(em, a) || rec_is_operand(em, b))
    {
        return 0;
    }
    /* RULE: a call inside the RIGHT operand goes by the rule for "element OP value" with a
     * word element on the left, OP any of + * - / MOD and the relations: the value is worked
     * out first, with the call, and the element is loaded last (step 3 of the head comment).
     * ROUND TWELVE (D43 item 5; probes ED1 to ED5): "p(1) - (...call...)", "p(3) / inc1(..)",
     * "p(3) MOD inc1(..)", "IF p(1) < inc1(..)" and "IF p(1) = inc1(..)" are the same
     * pattern as + and *: the call's value into a word (STA ,B t), SAX k ; LDA ,X I p, then
     * LDT ,B t and the operation (ED2: ... STA ,B -166 ; SAX 3 ; LDA ,X I p ; LDT ,B -166 ;
     * RDIV ST).
     * WHY: "p(1) + (p(2) * q(3) + inc1(p(3))) + s" is ... LDA ,X I p ; STA ,B w ; ... LBYT ;
     * MPY ,B w ; STA ,B w ; ... JPL I (inc1 ; JPL I (5ERET ; ADD ,B w ; SAX 1 ; ADD I ,X p ;
     * ADD ,B s: p(1) is NOT worked out first and kept waiting (tests/oracle100 LVU, real
     * object and program file; BUGS.md nd100 D39) - ours kept it in a word of its own, one
     * word more in the frame, and took the next word for the product.
     * LIMIT: an element on the left (word arrays measured: LVU, ED1 to ED5; a BYTES element
     * with * and + : ED6, ED7), a value with the call inside on the right; a plain left
     * operand with a call on the right, every call in the left operand and every call in
     * an element's index go the way they went before. */
    if (pair_has_call(b) && !(pair_kind_of(em, a) == PK_ELEM && pair_kind_of(em, b) == PK_VALUE))
    {
        return 0;
    }
    /* RULE: a CALL as the whole left operand goes by the rule too: its value waits in A
     * while the right operand is described, and is saved in a word only in front of the
     * LBYT of a BYTES element.
     * WHY: "IF upper(lineBuf(ti)) >< word(ki) THEN" with word a BYTES parameter is ...
     * JPL I ; JPL I (the call) ; LDX ,B -116 ; LDT ,B -122 ; STA ,B -112 ; LBYT ; COPY SA
     * DT ; LDA ,B -112 ; SKP DA UEQ ST (the monitor program CHATMON, its real object at
     * 6043; BUGS.md nd100 D37) - the right operand is described BEFORE A is saved.
     * LIMIT: only a call that is the whole left operand; a call inside the left element's
     * index or in the right operand goes the old way. Measured with a BYTES element on the
     * right and the relation >< (a word element and the other operators: not measured). */
    if (pair_has_call(a) && a->kind != IRX_CALL)
    {
        return 0;
    }
    ka = pair_kind_of(em, a);
    kb = pair_kind_of(em, b);
    /* RULE: "x + element" and "x * element" with a constant or data-element on the left
     * are worked out as "element + x", "element * x" (binary in emit100.c: is_simple(a)).
     * WHY: "x + ia(k * 2)" is LDA I k ; SHA 1 ; COPY SA DX ; LDA ,X I ; ADD I x and "x *
     * sb(i + j)" ... LBYT ; MPY I x (tests/oracle100 EL8), where "x - ia(k * 2)" keeps
     * its order: LDA I k ; SHA 1 ; STA ,B t ; LDA I x ; LDX ,B t ; SUB ,X I. */
    if ((op == PO_ADD || op == PO_MUL) && ka == PK_PLAIN)
    {
        return 0;
    }
    /* RULE: XOR has no operand in memory; the right operand goes into T (pair_xor). Only an
     * element on the right was measured; "element XOR value" is not built (the word
     * operators keep their old refusal for it, emit100_bits.inc). */
    if (op == PO_XOR)
    {
        return kb == PK_ELEM;
    }
    return kb == PK_ELEM || (ka == PK_ELEM && kb == PK_VALUE);
}

/* Step 1 of the rule: the operand is described. */
static void pair_describe(emitter *em, part100 *p, const ir_expr *e)
{
    memset(p, 0, sizeof *p);
    p->e = e;
    p->kind = pair_kind_of(em, e);
    p->where = PW_NONE;
    if (p->kind == PK_ELEM)
    {
        if (!elem_of(em, elem_value(e), &p->el))
        {
            return;
        }
        p->form = index_form(em, p->el.idx);
        if (p->form == 1)
        {
            index_to_x(em, p->el.idx);
            p->where = PW_X;
            em->pend_x = p;
        }
        else if (p->form == 2)
        {
            eval(em, p->el.idx);
            p->where = PW_A;
            em->pend_a = p;
        }
    }
    else if (p->kind == PK_VALUE)
    {
        eval(em, e);
        p->where = PW_A;
        em->pend_a = p;
    }
}

/* The index of the element p into X, from wherever its description left it. The word it
 * was saved in is given back by pair_index_done. */
static void pair_index_x(emitter *em, part100 *p)
{
    switch (p->where)
    {
    case PW_X:
        em->pend_x = NULL; /* it stands there */
        break;
    case PW_A:
        em->pend_a = NULL;
        insn(em, "copy sa dx"); /* the hook saves what waits in X */
        break;
    case PW_SAVED:
        insn(em, "ldx ,b %d", p->t);
        break;
    default:
        index_to_x(em, p->el.idx);
        break;
    }
}

static void pair_index_done(emitter *em, part100 *p)
{
    if (p->where == PW_SAVED)
    {
        slot_free(em, p->t);
    }
    p->where = PW_NONE;
}

/* Step 3: the left operand into A. */
static void pair_left(emitter *em, pair_op op, part100 *l, part100 *r)
{
    /* what stands in A gives way first: the right operand, or a part of an operator
     * outside this one (never the left operand itself) */
    if (em->pend_a == r && r->kind == PK_VALUE && op == PO_REL)
    {
        em->pend_a = NULL;
        insn(em, "copy sa dt");
        r->where = PW_T;
    }
    else if (em->pend_a != NULL && em->pend_a != l)
    {
        pair_flush_a(em);
    }
    switch (l->kind)
    {
    case PK_PLAIN:
        eval(em, l->e);
        break;
    case PK_VALUE:
        if (l->where == PW_SAVED)
        {
            insn(em, "lda ,b %d", l->t);
            l->copy = 1;
        }
        em->pend_a = NULL; /* it is the value the operator works on now */
        break;
    default:
        pair_index_x(em, l);
        if (l->el.bytes)
        {
            if (r->where == PW_T)
            {
                r->t = slot_get(em, 1);
                r->where = PW_TSAVED;
                insn(em, "stt ,b %d", r->t);
            }
            bytes_base(em, &l->el);
            pair_index_done(em, l);
            insn(em, "lbyt");
        }
        else
        {
            elem_op(em, "lda", &l->el);
            pair_index_done(em, l);
        }
        break;
    }
}

/* The instruction of an operator that has the operand in memory: "-" after the minus of the
 * element is an ADD (pair_bytes_arith), a division and a relation have none. */
static const char *pair_op_name(pair_op op)
{
    switch (op)
    {
    case PO_MUL:
        return "mpy";
    case PO_AND:
        return "and";
    case PO_OR:
        return "ora";
    default:
        return "add";
    }
}

/* A := A <op> the BYTES element p, whose index is described: X, the base into T, A into
 * a word unless `again` or `copy` says how to have it back, LBYT, the operation. `acc`
 * is the operand that stands in A. */
static void pair_bytes_arith(emitter *em, pair_op op, part100 *p, part100 *acc)
{
    int t = 0;
    int saved = 0;
    pair_index_x(em, p);
    bytes_base(em, &p->el);
    pair_index_done(em, p);
    if (acc->kind != PK_PLAIN && !acc->copy)
    {
        t = slot_get(em, 1);
        saved = 1;
        insn(em, "sta ,b %d", t);
    }
    insn(em, "lbyt");
    if (op == PO_SUB)
    {
        insn(em, "copy cm1 ad1 sa da"); /* COPY CM2 SA DA: emit100.c, IRX_NEG */
    }
    if (acc->kind == PK_PLAIN)
    {
        /* only "-", AND and OR come here with a constant or data-element in A (pair_wanted): minus
         * the element, plus the left operand - "5 - sb(i)" ends LBYT ; COPY CM2 SA DA ; AAA
         * 5, "x - sb(i)" ... ADD I x (tests/oracle100 EL8, EL6) */
        int32_t v;
        if (op == PO_AND || op == PO_OR)
        {
            /* the left operand is had again from memory: "x OR bs(i)" is LDA I x ; LDX I i
             * ; LDT * ; LBYT ; ORA I x (WO3, XO01; a constant is a word of the list) */
            op_simple(em, pair_op_name(op), acc->e);
        }
        else if (is_const(acc->e, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
        {
            insn(em, "aaa %d", (int16_t)v);
        }
        else
        {
            op_simple(em, "add", acc->e);
        }
    }
    else
    {
        insn(em, "%s ,b %d", pair_op_name(op), saved ? t : acc->t);
    }
    if (saved)
    {
        slot_free(em, t);
    }
}

/* The right operand r into T with the left value kept in A (a relation, a division).
 * `again`: the left operand may be loaded again behind the LBYT of a BYTES element. */
static void pair_right_to_t(emitter *em, part100 *l, part100 *r, int again)
{
    if (r->kind == PK_VALUE)
    {
        if (r->where == PW_TSAVED || r->where == PW_SAVED)
        {
            insn(em, "ldt ,b %d", r->t);
            slot_free(em, r->t);
        }
        r->where = PW_NONE;
        return;
    }
    pair_index_x(em, r);
    if (!r->el.bytes)
    {
        elem_op(em, "ldt", &r->el);
        pair_index_done(em, r);
        return;
    }
    bytes_base(em, &r->el);
    pair_index_done(em, r);
    if (again && l->kind == PK_PLAIN)
    {
        insn(em, "lbyt");
        insn(em, "copy sa dt");
        eval(em, l->e);
    }
    else if (again && l->copy)
    {
        insn(em, "lbyt");
        insn(em, "copy sa dt");
        insn(em, "lda ,b %d", l->t);
    }
    else
    {
        int t = slot_get(em, 1);
        insn(em, "sta ,b %d", t);
        insn(em, "lbyt");
        insn(em, "copy sa dt");
        insn(em, "lda ,b %d", t);
        slot_free(em, t);
    }
}

static void pair_end(emitter *em, part100 *l, part100 *r)
{
    /* no part of this pair waits behind it (a part of an operator outside it may);
     * the words still held go back (a refused way comes here with some) */
    if (em->pend_a == l || em->pend_a == r)
    {
        em->pend_a = NULL;
    }
    if (em->pend_x == l || em->pend_x == r)
    {
        em->pend_x = NULL;
    }
    if (l->where == PW_SAVED || l->where == PW_TSAVED || l->copy)
    {
        slot_free(em, l->t);
    }
    if (r->where == PW_SAVED || r->where == PW_TSAVED)
    {
        slot_free(em, r->t);
    }
}

/* A relation "a ? b": afterwards a is in A and b in T. Only for pair_wanted(PO_REL). */
static void pair_rel(emitter *em, const ir_expr *a, const ir_expr *b)
{
    part100 l;
    part100 r;
    pair_describe(em, &l, a);
    if (!em->why)
    {
        pair_describe(em, &r, b);
    }
    else
    {
        memset(&r, 0, sizeof r);
    }
    if (!em->why)
    {
        pair_left(em, PO_REL, &l, &r);
        pair_right_to_t(em, &l, &r, 1);
    }
    pair_end(em, &l, &r);
}

/* A := a op b for + - *, and for / and MOD the dividend widened in A,D (`widen` is the
 * instruction that does it) and the divisor in T; the caller writes RDIV ST. Only for
 * pair_wanted. */
static void pair_arith(emitter *em, pair_op op, const ir_expr *a, const ir_expr *b,
                       const char *widen)
{
    part100 l;
    part100 r;
    pair_describe(em, &l, a);
    if (!em->why)
    {
        pair_describe(em, &r, b);
    }
    else
    {
        memset(&r, 0, sizeof r);
    }
    if (em->why)
    {
        pair_end(em, &l, &r);
        return;
    }
    if ((op == PO_ADD || op == PO_MUL || op == PO_AND || op == PO_OR) && r.kind == PK_VALUE &&
        l.kind == PK_ELEM)
    {
        /* the value stays in A, the element is the operand (step 3 of the rule) */
        const char *name = pair_op_name(op);
        em->pend_a = NULL;
        r.where = PW_NONE;
        if (l.el.bytes)
        {
            pair_bytes_arith(em, op, &l, &r);
        }
        else
        {
            pair_index_x(em, &l);
            elem_op(em, name, &l.el);
            pair_index_done(em, &l);
        }
        pair_end(em, &l, &r);
        return;
    }
    pair_left(em, op, &l, &r);
    if (op == PO_DIV)
    {
        insn(em, "%s", widen);
        /* BUGS.md nd100 D26: A is the high word of the dividend now, but PLANC-100 F
         * loads the left operand again behind the LBYT all the same (ELA) */
        pair_right_to_t(em, &l, &r, 1);
    }
    else if (r.kind == PK_VALUE)
    {
        /* only "-": the value waits in a word (pair_left) */
        insn(em, "sub ,b %d", r.t);
        slot_free(em, r.t);
        r.where = PW_NONE;
    }
    else if (r.el.bytes)
    {
        pair_bytes_arith(em, op, &r, &l);
    }
    else
    {
        pair_index_x(em, &r);
        elem_op(em, op == PO_SUB ? "sub" : pair_op_name(op), &r.el);
        pair_index_done(em, &r);
    }
    pair_end(em, &l, &r);
}

/* A := a XOR b with an element on the right: the machine has no XOR with an operand in
 * memory, so the right operand goes into T and REXO ST DA follows. The left operand is
 * loaded again behind the LBYT of a BYTES element (pair_right_to_t).
 *     x XOR ia(i)     LDA I x ; LDX I i ; LDT ,X I ia ; REXO ST DA              (XO10 556-561)
 *     x XOR bs(i)     LDA I x ; LDX I i ; LDT * ; LBYT ; COPY SA DT ; LDA I x ; REXO ST DA
 *                                                                               (XO09 560-566)
 * Only for pair_wanted(PO_XOR). */
static void pair_xor(emitter *em, const ir_expr *a, const ir_expr *b)
{
    part100 l;
    part100 r;
    pair_describe(em, &l, a);
    if (!em->why)
    {
        pair_describe(em, &r, b);
    }
    else
    {
        memset(&r, 0, sizeof r);
    }
    if (!em->why)
    {
        pair_left(em, PO_XOR, &l, &r);
        pair_right_to_t(em, &l, &r, 1);
        insn(em, "rexo st da");
        pair_t_wait(em); /* the element waits in T, see pair_t_wait */
    }
    pair_end(em, &l, &r);
}
