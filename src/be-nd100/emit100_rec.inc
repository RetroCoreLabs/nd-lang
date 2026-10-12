/*
 * emit100_rec.inc - records and pointers for the ND-100: components of a record of the
 * module, of a record behind a pointer and of a record parameter; ADDR, IND and NIL;
 * record parameters, in-values and out-values; a record stored into a record; and an
 * index of two dimensions. Part of emit100.c (included there after emit100_data.inc; it
 * uses that file's own_label and the items, lists, eval() and the register memory of
 * emit100.c).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100/DR1 .. DR6 and DM1 (run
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
 * NOT COVERED, each refused with its own message (BUGS.md nd100 D15): arrays of records
 * and arrays or BYTES inside a record (measured: RP 3, DR4); the address of an array
 * element; a record inside a record behind a pointer; a record stored into a record in
 * the shapes no probe had (rec_copy); a text moved into BYTES (5MOVE, measured: RP 3.4).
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
static ir_expr           rec_nodes[REC_NODES];
static int               rec_nnodes;
static const ir_routine *rec_nodes_rt;

static ir_expr *rec_node(emitter *em, const ir_expr *like)
{
    ir_expr *n;
    if (rec_nodes_rt != em->rt) {
        rec_nodes_rt = em->rt;
        rec_nnodes = 0;
    }
    if (rec_nnodes >= REC_NODES) {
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
    const ir_expr *a, *b;
    ir_expr       *n;

    if (e == NULL)
        return NULL;
    if (e->size == 2)
        return e;
    if (e->size != 4)
        return NULL;
    switch (e->kind) {
    case IRX_CONST:
        n = rec_node(em, e);
        if (n)
            n->value = (int16_t)e->value;       /* the ND-100's word */
        return n;
    case IRX_WIDEN:
        return e->a && e->a->size == 2 ? e->a : NULL;
    case IRX_ADD: case IRX_SUB: case IRX_MUL:
        a = rec_16(em, e->a);
        b = rec_16(em, e->b);
        if (a == NULL || b == NULL)
            return NULL;
        n = rec_node(em, e);
        if (n == NULL)
            return NULL;
        if (a->kind == IRX_CONST && b->kind == IRX_CONST) {
            /* worked out at 16 bits, wrapping as the machine's word does */
            uint16_t x = (uint16_t)a->value, y = (uint16_t)b->value;
            uint16_t r = e->kind == IRX_ADD ? (uint16_t)(x + y)
                       : e->kind == IRX_SUB ? (uint16_t)(x - y) : (uint16_t)(x * y);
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
 * ND-100 both are one word (the address column of the table in src/fe/layout.inc; DR3
 * 526-530: v at B -172, the record r at B -171).
 */
static int rec_ptr(const emitter *em, const ir_expr *e, const ir_var **gv, int *d)
{
    if (e == NULL)
        return 0;
    if (e->kind == IRX_WIDEN && e->size == 4 && e->a && e->a->size == 2)
        e = e->a;
    if (e->kind == IRX_VAR && is_global(em, e)) {
        *gv = e->var;
        return 1;
    }
    if (e->kind == IRX_LOCAL && e->value % 2 == 0 && e->value / 2 >= X_PARAM &&
        e->value / 2 - 128 <= 127) {
        *d = (int)(e->value / 2) - 128;
        return 2;
    }
    return 0;
}

/* ---- what X is known to hold ---------------------------------------------------------- */

enum { XK_NONE, XK_ADDR, XK_VALUE };

/* 1 if the whole instruction `op` cannot change the X register. The machine's own truth
 * (ND-100 Reference Manual ND-06.014.2A, the instruction descriptions): loads of A, T and
 * D, stores, arithmetic and logic on A and T, skips, and the copies between registers
 * whose target is not X. */
static int rec_keeps_x(const char *op)
{
    static const char *const keeps[] = {
        "sta ", "stz ", "std ", "stf ", "lda ", "ldt ", "ldd ", "ldf ", "saa ", "sat ",
        "aaa ", "aat ", "add ", "sub ", "mpy ", "and ", "ora ", "sha ", "rdiv st",
        ".word " WORD_SAD_SHR_16, "skp ", "copy sa dt", "copy st da", "copy cm1 ad1 sa da",
        "swap cld sa dd", "copy sa dd", "copy sx da", "copy ad1 sx da", "radd sa da",
        "rsub sa da", "radd st da", "rsub st da", "copy ad1 st da", "copy sb da",
        "bset bcm 0 da", "lbyt", "sbyt"
    };
    size_t i;
    for (i = 0; i < sizeof keeps / sizeof keeps[0]; i++)
        if (starts(op, keeps[i]))
            return 1;
    return 0;
}

/* 1 if the line `it` may store into the one-word place `v` (a data-element of the module
 * or a word of the stack element), or stores through a pointer other than the frame word
 * `v` itself - see rec_x_holds, XK_VALUE. */
static int rec_may_change(const emitter *em, const item *it, const ir_var *v)
{
    int d, n;
    if (it->kind == IT_REF) {
        if (starts(it->op, "sta ,x i") || starts(it->op, "stz ,x i"))
            return 1;
        if (strcmp(it->op, "sta i") == 0 || strcmp(it->op, "stz i") == 0 ||
            strcmp(it->op, "std i") == 0 || strcmp(it->op, "stf i") == 0)
            return content_var(em, it->n) == NULL || content_var(em, it->n) == v;
        return 0;
    }
    if (it->kind != IT_INSN)
        return 0;
    if (starts(it->op, "sta i ,b ") || starts(it->op, "stz i ,b "))
        return frame_var(em, atoi(it->op + 9)) != v;
    if (starts(it->op, "sta ,x i") || starts(it->op, "stz ,x i"))
        return 1;
    n = starts(it->op, "stf ,b ") ? 3 : starts(it->op, "std ,b ") ? 2 :
        starts(it->op, "sta ,b ") || starts(it->op, "stz ,b ") ? 1 : 0;
    if (n == 0)
        return 0;
    for (d = atoi(it->op + 7); n > 0; n--, d++)
        if (frame_var(em, d) == v)
            return 1;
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
static int rec_label_behind(const emitter *em, int l, size_t from)
{
    size_t i;
    /* a label of the intermediate form that a later statement jumps to (a loop) */
    if (em->rt != NULL && l < em->rt->nlabels && !label_only_from_before(em, l))
        return 0;
    if (l == em->self_label)
        return 0;
    for (i = 0; i <= from && i < em->nitems; i++)
        if (em->items[i].kind == IT_JUMP && em->items[i].n == l)
            return 0;
    return 1;
}

static int rec_x_holds(const emitter *em, int kind, const ir_var *v)
{
    size_t i;
    if (v == NULL || em->xk != kind || em->xk_var != v || em->xk_rt != em->rt ||
        em->xk_item >= em->nitems)
        return 0;
    for (i = em->xk_item + 1; i < em->nitems; i++) {
        const item *it = &em->items[i];
        switch (it->kind) {
        case IT_BREAK:
            break;
        case IT_INSN:
            if (!rec_keeps_x(it->op))
                return 0;
            break;
        case IT_REF:
            if (!(starts(it->op, "lda") || starts(it->op, "sta") || starts(it->op, "ldt") ||
                  starts(it->op, "stz") || starts(it->op, "add") || starts(it->op, "sub") ||
                  starts(it->op, "mpy") || starts(it->op, "ldd") || starts(it->op, "std") ||
                  starts(it->op, "ldf") || starts(it->op, "stf") || starts(it->op, "and") ||
                  starts(it->op, "ora")))
                return 0;
            break;
        case IT_JUMP:
            if (it->call || it->jax[2] == 'c')      /* a call; JPC counts X */
                return 0;
            break;
        case IT_LABEL:
            if (!rec_label_behind(em, it->n, em->xk_item))
                return 0;
            break;
        default:
            return 0;
        }
        if (kind == XK_VALUE && rec_may_change(em, it, v))
            return 0;
    }
    return 1;
}

/* The line just written loaded X with `kind` of `v`. */
static void rec_x_is(emitter *em, int kind, const ir_var *v)
{
    em->xk = kind;
    em->xk_var = v;
    em->xk_item = em->nitems - 1;
    em->xk_rt = em->rt;
}

/* ---- components ------------------------------------------------------------------------ */

enum { RC_MODULE = 1,   /* a record of the module: X := its address, "LDX * n"         */
       RC_GPTR,         /* behind a pointer of the module: X := the pointer, "LDX I * n" */
       RC_FPTR,         /* behind a pointer in the stack element: "LDX ,B d"; its first
                           word is "I ,B d" without X                                  */
       RC_WORKED };     /* behind an address that is worked out into A: COPY SA DX     */

typedef struct {
    int            kind;
    const ir_var  *var;     /* RC_MODULE: the record; RC_GPTR: the pointer */
    int            d;       /* RC_FPTR: the B displacement of the pointer */
    int            k;       /* the word of the component, from the start of the record */
    const ir_expr *addr;    /* RC_WORKED: the address */
} comp;

/* 1 if e is a one-word component of a record this file reaches through X, and what it
 * is. Refuses nothing: the caller says what it could not do. `whole`: 1 to take a place
 * of any size (a whole record for rec_copy), 0 for a one-word component. */
static int rec_comp(const emitter *em, const ir_expr *e, comp *c, int whole)
{
    memset(c, 0, sizeof *c);
    if (e == NULL || (!whole && e->size != 2) || e->value % 2 != 0 || e->value < 0 ||
        e->value / 2 > 127)
        return 0;
    c->k = (int)(e->value / 2);
    if (e->kind == IRX_VAR) {
        if (e->var == NULL || e->var->external || !e->var->is_record)
            return 0;
        c->kind = RC_MODULE;
        c->var = e->var;
        return 1;
    }
    if (e->kind != IRX_AT || e->a == NULL)
        return 0;
    switch (rec_ptr(em, e->a, &c->var, &c->d)) {
    case 1:  c->kind = RC_GPTR; break;
    case 2:  c->kind = RC_FPTR; break;
    default: c->kind = RC_WORKED; c->addr = e->a; break;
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
        return 0;
    return rec_comp(em, e, &c, 0) && c.kind != RC_WORKED;
}

static void rec_addr_eval(emitter *em, const ir_expr *e);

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
    switch (c->kind) {
    case RC_MODULE:
        if (rec_x_holds(em, XK_ADDR, c->var))
            return;
        ref(em, "ldx", address_of(em, c->var));
        rec_x_is(em, XK_ADDR, c->var);
        return;
    case RC_GPTR:
        if (rec_x_holds(em, XK_VALUE, c->var))
            return;
        if (em->a_var == c->var)
            insn(em, "copy sa dx");
        else
            ref(em, "ldx i", address_of(em, c->var));
        rec_x_is(em, XK_VALUE, c->var);
        return;
    case RC_FPTR:
        v = frame_var(em, c->d);
        if (rec_x_holds(em, XK_VALUE, v))
            return;
        if (em->a_var != NULL && em->a_var == v)
            insn(em, "copy sa dx");
        else
            insn(em, "ldx ,b %d", c->d);
        rec_x_is(em, XK_VALUE, v);
        return;
    default:
        return;
    }
}

/* "op" (lda, sta, stz, add, sub, mpy, ldt, and, ora, ldd, std, ldf, stf) on the component
 * `c`, which is not RC_WORKED. The first word behind a pointer of the stack element is
 * taken indirect through that word, X or no X (DR5 520-535: LDX ,B -172 ; LDA ,X 1 ; ...
 * LDA I ,B -172 ; ... STZ I ,B -172 ; STZ ,X 1). Measured for the one-word instructions;
 * a record of two or three words behind such a pointer is taken through X (rec_copy). */
static void rec_op(emitter *em, const char *op, const comp *c)
{
    if (c->kind == RC_FPTR && c->k == 0 && op[2] != 'd' && op[2] != 'f') {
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
    if (!rec_comp(em, e, &c, 0) || c.kind == RC_WORKED) {
        refuse(em, "this kind of record component as an operand");
        return;
    }
    rec_op(em, op, &c);
}

/* The value of the component e into A. A component behind an address that is worked out
 * (the record a routine gave back): the address into A, COPY SA DX, LDA ,X k - the form
 * of the record in-value (DR3 563-564); for a call it was measured with a whole record
 * (rec_copy), not with one component. */
static void rec_load(emitter *em, const ir_expr *e)
{
    comp c;
    if (!rec_comp(em, e, &c, 0)) {
        refuse(em, "this kind of record component (not a whole word, or more than 127 "
                   "words into the record)");
        return;
    }
    if (c.kind == RC_WORKED) {
        if (c.addr->kind == IRX_WIDEN && c.addr->a && c.addr->a->size == 2)
            /* a pointer that is itself a 16-bit value from somewhere else - an element
             * of an array of pointers: "IND(pa(i)) + 1" is LDX I i ; LDX ,X I * pa ; LDA
             * ,X 0 ; AAA 1 (DM1 1032-1035). The forms are those of an index
             * (emit100_data.inc, index_to_x). */
            index_to_x(em, c.addr->a);
        else {
            rec_addr_eval(em, c.addr);
            if (em->why)
                return;
            insn(em, "copy sa dx");
        }
        insn(em, "lda ,x %d", c.k);
        return;
    }
    rec_op(em, "lda", &c);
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
    const ir_var  *gv = NULL;
    int            d = 0;
    int32_t        v;

    if (em->why)
        return;
    switch (rec_ptr(em, e, &gv, &d)) {
    case 1:
        eval(em, e->kind == IRX_WIDEN ? e->a : e);
        return;
    case 2:
        /* the rule of eval(), IRX_LOCAL: no load when A is known to hold that word */
        if (!(em->a_var != NULL && em->a_var == frame_var(em, d)))
            insn(em, "lda ,b %d", d);
        return;
    default:
        break;
    }
    if (is_const(e, &v) && (int16_t)v == 0) {
        insn(em, "saa 0");                      /* NIL */
        return;
    }
    if (e->size == 2 || (e->kind == IRX_WIDEN && e->a && e->a->size == 2)) {
        eval(em, e->size == 2 ? e : e->a);
        return;
    }
    if (e->kind == IRX_CALL) {
        call_routine(em, e, 1);
        return;
    }
    a = e->kind == IRX_ADDR ? e->a : NULL;
    if (a != NULL && a->kind == IRX_VAR && a->var && !a->var->external && a->value % 2 == 0 &&
        a->value >= 0 && a->value / 2 <= 127) {
        ref(em, "lda", address_of(em, a->var));
        if (a->value != 0)
            insn(em, "aaa %d", (int)(a->value / 2));
        return;
    }
    if (a != NULL && a->kind == IRX_LOCAL) {
        insn(em, "copy sb da");
        insn(em, "aaa %d", frame_at(em, a->value));
        return;
    }
    refuse(em, "the address of this (an array element, a component behind a pointer, an "
               "imported data-element) (BUGS.md nd100 D15)");
}

/* 1 if e is a value of four bytes in the intermediate form that is ONE word on the
 * ND-100, an address: what a record parameter, a record in-value, a record out-value and
 * ADDR hand over (lower.c, record_address). A 4-byte IRX_LOCAL is one only where the
 * caller knows the slot is an address; `slot_is_address` says so. */
static int rec_is_address(const ir_expr *e, int slot_is_address)
{
    if (e == NULL || e->size != 4)
        return 0;
    if (e->kind == IRX_ADDR)
        return 1;
    if (!slot_is_address)
        return 0;
    return e->kind == IRX_LOCAL || e->kind == IRX_CALL ||
           (e->kind == IRX_WIDEN && e->a && e->a->size == 2);
}

/* ---- a record stored into a record ---------------------------------------------------- */

/* One side of a record copy. */
typedef struct {
    int  kind;          /* 'M' a record of the module, 'L' a record that is a local,
                           'X' behind X (a pointer, loaded by rec_x or from A)          */
    int  word;          /* 'M': the content index of the word with its address */
    int  d;             /* 'L': the B displacement of its first word */
    comp c;             /* 'X' */
} side;

static int rec_side(emitter *em, const ir_expr *e, side *s)
{
    memset(s, 0, sizeof *s);
    if (e->kind == IRX_VAR && e->var && !e->var->external && e->value % 2 == 0) {
        s->kind = 'M';
        s->word = base_word(em, e->var, e->value);
        return 1;
    }
    if (e->kind == IRX_LOCAL) {
        s->kind = 'L';
        s->d = frame_at(em, e->value);
        return em->why == NULL;
    }
    if (e->kind == IRX_AT && rec_comp(em, e, &s->c, 1)) {
        s->kind = 'X';
        return 1;
    }
    return 0;
}

/* n words (1, 2 or 3) with one load or one store: "lda/ldd/ldf", "sta/std/stf". */
static void rec_move(emitter *em, const char *op, const side *s, int k)
{
    char opi[36];
    if (s->kind == 'M') {
        snprintf(opi, sizeof opi, "%s i", op);
        ref(em, opi, s->word);
    } else if (s->kind == 'L')
        insn(em, "%s ,b %d", op, s->d + k);
    else
        insn(em, "%s ,x %d", op, s->c.k + k);
}

/*
 * "source =: target" between two records of the same type: IRX_COPY, e->value bytes
 * from the place e->a to the place e->b (RP 1.7).
 *
 * ONE, TWO OR THREE WORDS go through the registers A / A,D / T,A,D with one load and one
 * store:
 *     p1 =: q1   (1 word)  LDA I p1 ; STA I q1                              (DR6 657-660)
 *     p2 =: q2   (2 words) LDD I p2 ; STD I q2                              (DR6 661-662)
 *     r1 =: r2   (3 words) LDF I r1 ; STF I r2                              (DR2 1015-1016)
 *     IND(rp) =: r2        LDX I rp ; LDF ,X 0 ; STF I r2                   (DR2 1036-1040)
 *     mk(7) =: r2          JPL ; JPL ; COPY SA DX ; LDF ,X 0 ; STF I r2     (DR3 762-766)
 *     mk2(8) =: q2         JPL ; JPL ; COPY SA DX ; LDD ,X 0 ; STD I q2     (DR6 1004-1010)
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
 * FOUR WORDS between a record parameter and a local record: three words and one word:
 *     s =: lr              LDX ,B -172 ; LDF ,X 0 ; STF ,B -170 ; LDA ,X 3 ; STA ,B -165
 *                                                                           (DR6 567-573)
 *     lr =: d              LDX ,B -171 ; LDF ,B -170 ; STF ,X 0 ; LDA ,B -165 ; STA ,X 3
 *                                                                           (DR6 574-600)
 * Limit - refused, because no probe had it: both sides behind pointers; five words or
 * more with a side that is a local or behind a parameter; four words or more from the
 * record a routine gave back; a loop of more than 128 words. The first word of a record
 * behind a pointer of the stack element is taken through X here (LDF ,X 0), as measured
 * for four words and for the record a routine gave back.
 */
static void rec_copy(emitter *em, const ir_expr *e)
{
    static const char *const ld[] = { "", "lda", "ldd", "ldf" };
    static const char *const st[] = { "", "sta", "std", "stf" };
    side s, d;
    long n = e->value / 2;
    int  t = 0, l, src_t = 0, dst_t = 0;

    if (e->value <= 0 || e->value % 2 != 0 || !rec_side(em, e->a, &s) ||
        !rec_side(em, e->b, &d)) {
        if (!em->why)
            refuse(em, "this kind of record stored into a record (BUGS.md nd100 D15)");
        return;
    }
    if (s.kind == 'X' && d.kind == 'X') {
        refuse(em, "a record behind a pointer stored into a record behind a pointer "
                   "(BUGS.md nd100 D15)");
        return;
    }
    if (n <= 3 || (n == 4 && (s.kind == 'L' || d.kind == 'L') &&
                   (s.kind != 'X' || s.c.kind == RC_FPTR) &&
                   (d.kind != 'X' || d.c.kind == RC_FPTR) && s.kind != 'M' && d.kind != 'M')) {
        const side *x = s.kind == 'X' ? &s : d.kind == 'X' ? &d : NULL;
        if (x != NULL) {
            if (x->c.kind == RC_WORKED) {
                if (x != &s) {
                    refuse(em, "a record stored through an address that is worked out "
                               "(BUGS.md nd100 D15)");
                    return;
                }
                rec_addr_eval(em, x->c.addr);
                if (em->why)
                    return;
                insn(em, "copy sa dx");
            } else
                rec_x(em, &x->c);
        }
        rec_move(em, ld[n > 3 ? 3 : n], &s, 0);
        rec_move(em, st[n > 3 ? 3 : n], &d, 0);
        if (n == 4) {
            rec_move(em, "lda", &s, 3);
            rec_move(em, "sta", &d, 3);
        }
        return;
    }
    if (n > 128 || s.kind == 'L' || d.kind == 'L' ||
        (s.kind == 'X' && s.c.kind != RC_GPTR) || (d.kind == 'X' && d.c.kind != RC_GPTR) ||
        (s.kind == 'X' && s.c.k != 0) || (d.kind == 'X' && d.c.k != 0)) {
        refuse(em, "a record of four words or more stored into a record in a shape that "
                   "is not measured (BUGS.md nd100 D15)");
        return;
    }
    if (s.kind == 'X' || d.kind == 'X') {
        const side *x = s.kind == 'X' ? &s : &d;
        if (em->a_var != x->c.var)
            ref(em, "lda i", address_of(em, x->c.var));
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        src_t = s.kind == 'X';
        dst_t = d.kind == 'X';
    }
    insn(em, "sax %d", (int)n - 1);
    l = own_label(em);
    label(em, l);
    if (src_t)
        insn(em, "lda ,x i ,b %d", t);
    else
        ref(em, "lda ,x i", s.word);
    if (dst_t)
        insn(em, "sta ,x i ,b %d", t);
    else
        ref(em, "sta ,x i", d.word);
    insn(em, "aax -2");
    jump(em, l);
    /* print_routine writes this jump as "jpc" (emit100.c); rec_check sees to it that it
     * is short */
    snprintf(em->items[em->nitems - 1].jax, sizeof em->items[0].jax, "jpc");
    if (src_t || dst_t)
        temp_put(em);
    em->xk = XK_NONE;           /* the loop counted X down to -1 */
}

/* After the routine is laid out: the JPC of a copy loop must be a short jump back - JPC
 * has no long form. A list of address words written inside the loop cannot push it out
 * of reach (a list is at most 124 words), so this is a check that fires on a defect of
 * this back end, never on a program. Called by settle() in emit100.c. */
static void rec_check(emitter *em)
{
    size_t i;
    for (i = 0; i < em->nitems; i++)
        if (em->items[i].kind == IT_JUMP && em->items[i].jax[2] == 'c' &&
            em->items[i].is_long)
            refuse(em, "a copy loop whose jump back does not reach (a defect of the ND-100 "
                       "back end)");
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
static int rec_eval(emitter *em, const ir_expr *e)
{
    comp c;

    if (e->kind == IRX_ADDR) {
        rec_addr_eval(em, e);
        return 1;
    }
    if ((e->kind == IRX_AT || (e->kind == IRX_VAR && e->var && e->var->is_record)) &&
        e->size == 2) {
        rec_load(em, e);
        return 1;
    }
    if (e->kind == IRX_STORE && e->b &&
        (e->b->kind == IRX_AT || (e->b->kind == IRX_VAR && e->b->var && e->b->var->is_record)) &&
        e->b->size == 2) {
        if (!rec_comp(em, e->b, &c, 0) || c.kind == RC_WORKED) {
            refuse(em, "a store into this kind of record component (behind an address "
                       "that is worked out, or more than 127 words into the record)");
            return 1;
        }
        eval(em, e->a);
        if (!em->why)
            rec_op(em, "sta", &c);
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
 *     Limit: only as a statement of its own and only one store; "0 =: a =: b" with
 *     components goes the ordinary way (SAA 0 ; STA ; STA), which was not measured.
 *   - a record stored into a record (rec_copy)
 */
static int rec_statement(emitter *em, const ir_expr *e)
{
    comp    c;
    int32_t v;

    if (e->kind == IRX_COPY) {
        rec_copy(em, e);
        return 1;
    }
    if (e->kind == IRX_STORE && e->b && is_const(e->a, &v) && (int16_t)v == 0 &&
        e->b->size == 2 &&
        (e->b->kind == IRX_AT || (e->b->kind == IRX_VAR && e->b->var && e->b->var->is_record)) &&
        rec_comp(em, e->b, &c, 0) && c.kind != RC_WORKED) {
        rec_op(em, "stz", &c);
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
        return 0;
    if (e->size == 2)
        return has_store(e);
    switch (e->kind) {
    case IRX_CONST:
        return 0;
    case IRX_WIDEN:
        return rec_index_has_store(e->a);
    case IRX_ADD: case IRX_SUB: case IRX_MUL:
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
        return 0;
    if (e->kind == IRX_WIDEN)
        return has_store(e->a);
    if (e->kind == IRX_LOCAL || e->kind == IRX_VAR || e->kind == IRX_CONST ||
        e->kind == IRX_CALL)
        return 0;
    if (e->kind == IRX_ADDR && e->a && (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL))
        return 0;
    return 1;
}
