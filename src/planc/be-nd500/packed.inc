/*
 * packed.inc - part of emit.c (included there, after regs.inc): THE CODE THAT REACHES
 * SINGLE BITS - a component of some bits of a RECORD PACKED (ir.h, IRX_BITFIELD) and an
 * element of a BOOLEAN ARRAY PACKED / BITS (IRX_BITELEM).
 *
 * WHERE THE BITS LIE is the front end's business (src/planc/fe/layout.inc: layout_record,
 * pack_width, bit_array_bytes). This file writes the instructions PLANC-500 G writes to
 * read and store them, as they were measured: docs/measurements/packed-2026-10-13.md
 * sections 6 and 7, probes tests/oracle/be PKR06 (records) and PKA01 (rows of bits).
 * "PKR06 536B" below is the instruction at address 536B of the real compiler's listing
 * of that probe (the listing prints its lines out of order; the address is the order).
 * "ND5 nnnn" is a line of the ND-500 Reference Manual ND-05.009.4.
 *
 * HOW IT FITS INTO THE REGISTER MEMORY (regs.inc)
 *   A place packed by bits is a value "in storage" (V_MEM with `place` set) until an
 *   instruction uses it - like an array element. What is special is how it is used:
 *     - a component of some bits can stand in NO instruction as an operand: it is
 *       always read into a register first (Wn GETBF), and the register is the operand;
 *     - an element of a row of bits can stand in the BI instructions only.
 *   regs.inc calls this file at the places where that matters (each call has the
 *   comment "packed.inc" there): eval, load_value, asm_place, can_move, the two places
 *   that write a MOVE, val_binary, val_jump and val_store.
 *
 * WHAT THE REGISTER MEMORY IS TOLD
 *   - Nothing packed by bits is ever remembered in a register: every read is written
 *     again. The real compiler does the same in every listing line there is (PKR06
 *     1411B and 1426B: W2 GETBF .. W2 PUTBF .. W3 GETBF of the same component).
 *   - A store into a component changes its pack word: every entry that names storage
 *     the four bytes of that word overlap is forgotten (store_note of the word), and a
 *     store through a pointer forgets what any store through a pointer forgets.
 *   - A store into an element of a row of bits forgets every entry of that array
 *     (bit_store_note); through a parameter, everything a pointer could reach.
 *   - The register that was read into holds a part result, zero above the bits read
 *     (ND5 5410: "the upper bits of the register are zero filled").
 */

static int packed_is(const ir_expr *e)
{
    return e && (e->kind == IRX_BITFIELD || e->kind == IRX_BITELEM);
}

/* The index of an element or the pointer of a component, when it is an operation: it is
 * worked out where the place is met, as for any place (regs.inc, place_inner - the rule
 * and the reason are there). A component's pointer belongs to its pack word, so that is
 * place_inner itself; an element's index goes into the same pool of the statement. */
static value *packed_inner(emitter *em, const ir_expr *p)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *x;
    value *v;

    if (p->kind == IRX_BITFIELD)
    {
        return place_inner(em, p->a);
    }
    x = p->b;
    /* A word of an array descriptor read by MININDEX / MAXINDEX (ir.h, shape 2) is not
     * loaded late: it is brought into its register where it is met, in front of the
     * register of the read - tests/oracle/be PKA02 165B "pt(a(MININDEX(a,1)))":
     * W3 := B.30B:S; BI WCONV IND(B.24B)(W3),W4. */
    if (x->kind == IRX_CONST || x->kind == IRX_VAR || (x->kind == IRX_LOCAL && x->shape != 2) ||
        x->kind == IRX_ELEM || x->kind == IRX_AT)
    {
        return NULL;
    }
    if (rm->npool >= (int)(sizeof rm->pool / sizeof rm->pool[0]))
    {
        limit_hit("too many indexed operands in one statement");
    }
    v = pool_next(rm); /* the last entry again when the pool is full */
    eval(em, x, v);
    return v;
}

/* A place packed by bits as a value that is still in storage. */
static void packed_value(emitter *em, const ir_expr *e, value *res)
{
    value *inner = packed_inner(em, e);
    memset(res, 0, sizeof *res);
    res->kind = V_MEM;
    res->size = (int)e->size;
    res->temp = -1;
    res->place = e;
    res->inner = inner;
    /* A component is an operand "with a base" in the real compiler's tree, like any
     * record component: it is MOVEd into a data-element (PKR06 741B: W MOVE W2,f) and
     * goes through its register into a parameter slot (1372B: W2 =: R.24B:S). An
     * element of a row of bits is not: it is converted straight into a parameter slot
     * (PKA01 637B: BI WCONV pa(W2),R.24B:S). See can_move in regs.inc. */
    res->based = e->kind == IRX_BITFIELD;
    res->bi = 1; /* packed_elem_read */
}

/* Is this array of an IRX_BITELEM a row of bits that is a component of a record (ir.h
 * shape 1; lower.c, packed_field_bit_elem) - of the module (IRX_VAR), of the frame
 * (IRX_LOCAL) or behind an address (IRX_AT)? Its address then goes into a word of the
 * frame (packed_elem_operand; probes tests/oracle/be PKU10, PKU33). */
static int row_in_record(const ir_expr *a)
{
    return a->shape == 1 &&
           (a->kind == IRX_VAR || a->kind == IRX_LOCAL || a->kind == IRX_AT);
}

/*
 * THE OPERAND OF ONE ELEMENT OF A ROW OF BITS: array(Wn)
 *
 * Rule: the index is brought into a register as the index of any array element is - the
 *   register that holds it already, else the one GIREG gives, a constant as a WORD - and
 *   the element is the operand "address of the byte of element 0" indexed by that
 *   register, in an instruction of the data type BI:
 *       array of the module        sym(Wn)
 *       array in the frame         B.d(Wn)
 *       array parameter            IND(B.d)(Wn)       through the descriptor's first word
 * Why: PLANC-500 G writes that.
 * Evidence: PKA01 357B "TRUE =: pa(3)": W1 := 3B; BI SET1 pa(W1) - a word load where a
 *   member of a set is loaded as a byte (regs.inc, bit_operand); 500B "TRUE =: pa(i)":
 *   W2 := i; 1224B to 1243B: W4 := j once for "TRUE =: pb(j); pt(pb(j))" - a
 *   data-element loaded as the index stays known in its register; 232B: BI STZ
 *   B.24B(W1); 157B: BI TEST IND(B.24B)(W1).
 * Limit: must be called at the place of the instruction that uses the operand (it
 *   loads a register). The index is taken to be inside the bounds, as everywhere.
 */
static const char *packed_elem_operand(emitter *em, const ir_expr *p, value *inner, char *buf,
                                       size_t cap)
{
    char base[96];
    value v;
    int r;
    int t = -1;

    if (row_in_record(p->a))
    {
        /* A row of bits that is a component of a record of the module (ir.h shape 1,
         * lower.c packed_field_bit_elem): its address with Wm LADDR into the register
         * GIREG gives, stored into a word of the frame, the bit reached through that
         * word - as for an array in a record (regs.inc, "AN ARRAY THAT IS A COMPONENT OF
         * A RECORD"). The word is free again once the index is loaded. Probe
         * tests/oracle/be PKU10 53B: R := address of v; W1 LADDR R.1B; W1 =: B.24B:S;
         * W2 := 3B; BI SET1 IND(B.24B)(W2); 402B: the next free word, B.30B, while the
         * value waits in B.24B. */
        struct regmem *rm = rm_of(em);
        char comp[96];
        int ra = giveout(em);
        rm->busy[ra] = 1;
        asm_place(em, p->a, NULL, comp, sizeof comp);
        rm->busy[ra] = 0;
        t = temp_take(em, 4);
        out(em, "        w%d laddr %s\n", ra - E_W1 + 1, comp);
        out(em, "        w%d =: b.%d\n", ra - E_W1 + 1, t);
        snprintf(base, sizeof base, "ind(b.%d)", t);
    }
    else if (p->a->kind == IRX_VAR)
    {
        sym_text(p->a, base, sizeof base);
    }
    else if (p->a->kind == IRX_LOCAL)
    {
        snprintf(base, sizeof base, "b.%" PRId64, (int64_t)p->a->value);
    }
    else
    {
        snprintf(base, sizeof base, "ind(b.%" PRId64 ")", (int64_t)p->a->value);
    }
    if (!inner)
    {
        eval(em, p->b, &v);
        inner = &v;
    }
    r = load_value(em, inner, 0);
    consume(em, inner);
    if (t >= 0)
    {
        temp_free(em, t);
    }
    operand_fits(snprintf(buf, cap, "%s(r%d)", base, r - E_W1 + 1), cap);
    return buf;
}

/*
 * READING A COMPONENT OF SOME BITS INTO A REGISTER
 *
 * Rule: Wn GETBF word,lowest-bit,width - for a width of one bit Wn GETBI word,bit. A
 *   component whose type has a negative bound is then widened by its sign in the same
 *   register with two shifts: W SHA Wn,32-width (the component's top bit becomes the
 *   sign bit of the word) and W SHA Wn,-(32-width) (shifted back, the sign filling).
 *   "word" is the pack word, written as a 4-byte record component at that offset would
 *   be (R.0B:S, B.24B:S, W2.0B: asm_place).
 * Why: PLANC-500 G writes that. GETBF fills the register with zeros above the bits it
 *   read (ND5 5410), so a component that is never negative needs nothing more; SHA
 *   shifts with the sign (ND5 5169).
 * Evidence: PKR06 536B "v.py =: n": W2 GETBF R.0B:S,34B,3B; 735B "v.pz =: f": W2 GETBI
 *   R.0B:S,37B; 631B "v.ps =: n" with ps RANGE (-8:7), 4 bits: W3 GETBF R.0B:S,30B,4B;
 *   W SHA W3,34B; W SHA W3,-34B; 252B: W2 GETBF B.24B:S,34B,3B (a record in the frame);
 *   1652B: W3 GETBF W2.0B,34B,3B (through a pointer a register holds).
 * Limit: `r` is the register the caller picked and marked in use. The word operand is
 *   made here - R or an index is loaded in front of the read. A one-bit component with
 *   a negative bound (RANGE (-1:0)) gets GETBI and the two shifts by 31: the read of
 *   such a one was not measured (PKR02 only stores into it); the shifts are what its
 *   type needs to read -1, as the wider ones are measured.
 */
/* The instructions of the read once its pack word `word` is made: GETBF or GETBI into
 * register r, and the two shifts that sign-extend a signed component. */
static void packed_field_emit(emitter *em, const ir_expr *p, const char *word, int r)
{
    struct regmem *rm = rm_of(em);
    int n = r - E_W1 + 1;
    int width = (int)p->lo;

    if (width == 1)
    {
        out(em, "        w%d getbi %s,$%" PRId64 "\n", n, word, (int64_t)p->value);
    }
    else
    {
        out(em, "        w%d getbf %s,$%" PRId64 ",$%d\n", n, word, (int64_t)p->value, width);
    }
    if (p->hi)
    {
        out(em, "        w sha r%d,$%d\n", n, 32 - width);
        out(em, "        w sha r%d,$%d\n", n, -(32 - width));
        rm->zext[r] = 4;
    }
    else
    {
        rm->zext[r] = width <= 8 ? 1 : width <= 16 ? 2 : 4;
    }
}

/* asm_place for the record of the component bf; a component marked pin_index (ir.h) keeps
 * the register of its element's index (asm_place, pin_want) */
static const char *packed_place_asm(emitter *em, const ir_expr *bf, value *inner, char *buf,
                                    size_t cap)
{
    struct regmem *rm = rm_of(em);
    const char *text;

    rm->pin_want = bf->kind == IRX_BITFIELD && bf->pin_index;
    text = asm_place(em, bf->a, inner, buf, cap);
    rm->pin_want = 0;
    return text;
}

static void packed_field_read(emitter *em, const ir_expr *p, value *inner, int r)
{
    char word[96];

    packed_place_asm(em, p, inner, word, sizeof word);
    packed_field_emit(em, p, word, r);
}

/*
 * A SIGNED COMPONENT OF AN ELEMENT OF AN ARRAY OF RECORDS: THE INDEX COMES FIRST
 *
 * Rule: for the read of a SIGNED component of some bits (the one with the two SHA behind
 *   it) of an element of an array of records ("p(arr(3).ps)") the index of the element is
 *   loaded for BY RLADDR first, and the register of the read is given out behind it:
 *       W3 := 11B; BY RLADDR arr(W3); W4 GETBF R.0B,30B,4B; W SHA ..; W SHA ..
 *   An UNSIGNED component of such an element has the register first and the index in the
 *   next one: "p(arr(1).py)" is W2 GETBF behind W3 := 3B (the same listing, line 102).
 * Why / evidence: PLANC-500 G, probe tests/oracle/be PKR06 line 101 (listing 2454B) and
 *   102. Why the two differ was not read in the real compiler (PACKS, 0801B52C); the
 *   rule is what the two lines show - the conversion behind the signed read picks its
 *   own register in between.
 * Limit: measured for a constant index of an element of a record of the module, one
 *   signed and one unsigned component; an index that is an operation is worked out
 *   earlier (place_inner) and not measured here.
 */
static int packed_place_base_first(const ir_expr *p)
{
    const ir_expr *at;

    if (!p || p->kind != IRX_BITFIELD || !p->hi)
    {
        return 0;
    }
    at = p->a;
    return at && at->kind == IRX_AT && is_rladdr(at->a) && at->a->a->kind == IRX_ELEM;
}

/* Is p a component (signed or not) of an element of an array of records? */
static int packed_place_is_elem(const ir_expr *p)
{
    const ir_expr *at;

    if (!p || p->kind != IRX_BITFIELD)
    {
        return 0;
    }
    at = p->a;
    return at && at->kind == IRX_AT && is_rladdr(at->a) && at->a->a->kind == IRX_ELEM;
}

static int packed_base_first(const value *v)
{
    return v->kind == V_MEM && packed_place_base_first(v->place);
}

static void packed_load_first(emitter *em, value *v, int *dst, int *zext)
{
    struct regmem *rm = rm_of(em);
    char word[96];
    int r;

    packed_place_asm(em, v->place, v->inner, word, sizeof word);
    r = giveout(em);
    packed_field_emit(em, v->place, word, r);
    *dst = r;
    *zext = rm->zext[r];
}

/* An element of a row of bits is read into register n.
 *   on its way into a parameter slot (value.bi 0, set in param_store):
 *                                                BI WCONV array(Wm),Wn
 *   anywhere else (value.bi 1):                  BIn := array(Wm)
 * Evidence: tests/oracle/be PKA01 763B "pa(3) AND pa(i)": W3 := 3B; BI2 := pa(W3); 1036B
 *   "NOT pa(i)": BI2 := pa(W3); BI2 INV. PKA02 211B "a(MAXINDEX(a,1)) =: f" with a a
 *   parameter: W2 := B.34B:S; BI3 := IND(B.24B)(W2); W3 =: f. PKA02 165B
 *   "pt(a(MININDEX(a,1)))": W3 := B.30B:S; BI WCONV IND(B.24B)(W3),W4; R := B.10B:S;
 *   W4 =: R.24B:S. Why the real compiler has two forms was not read in its code; the
 *   two measured places are copied and every other place gets BIn :=.
 * Both leave 0 or 1 in the register (ND5 9329: the result is zero if the bit is
 * cleared and one if it is set). */
static void packed_elem_read(emitter *em, const char *op, int n, int bi)
{
    if (bi)
    {
        out(em, "        bi%d := %s\n", n, op);
    }
    else
    {
        out(em, "        bi wconv %s,r%d\n", op, n);
    }
}

/* regs.inc, load_value: the value v goes into the register `dst` the caller has picked.
 * Returns 0 if v is no place packed by bits; else the read is written here and *zext
 * says above how many bytes the register is zero.
 *   a component        packed_field_read
 *   an element         packed_elem_read - the index is loaded in front, into the next
 *                      register (PKA01 763B) */
static int packed_load(emitter *em, value *v, int dst, int *zext)
{
    struct regmem *rm = rm_of(em);
    char op[96];
    int was;

    if (v->kind != V_MEM || !packed_is(v->place))
    {
        return 0;
    }
    was = rm->busy[dst];
    rm->busy[dst] = 1;
    if (v->place->kind == IRX_BITFIELD)
    {
        packed_field_read(em, v->place, v->inner, dst);
        *zext = rm->zext[dst];
    }
    else
    {
        packed_elem_operand(em, v->place, v->inner, op, sizeof op);
        packed_elem_read(em, op, dst - E_W1 + 1, v->bi);
        *zext = 1;
    }
    rm->busy[dst] = was;
    return 1;
}

/* regs.inc, asm_place: a place packed by bits as the SOURCE operand of an instruction
 * of an integer type. Neither kind can stand there, so it is read into the register
 * GIREG gives and the register is the operand - PKR06 274B "lr.py + lr.ps": W2 GETBF ..;
 * W3 GETBF ..; W SHA W3,34B; W SHA W3,-34B; BY2 + BY3 (the right operand is read into
 * the next register where it is used); 646B: BY WCONV BY3,W2 (the register for the
 * conversion's result was picked first, then the component was read into W3). For an
 * element that is BIn := array(Wm) (packed_elem_read); the places that have a BI
 * instruction for it ask packed_bi_src first. */
static const char *packed_operand(emitter *em, const ir_expr *p, value *inner, char *buf,
                                  size_t cap)
{
    struct regmem *rm = rm_of(em);
    char op[96];
    int r;

    if (packed_place_base_first(p) || packed_place_is_elem(p))
    {
        /* the index of the element first, the register of the read behind it (PKR06; for an
         * unsigned component as the operand of an instruction: PKV33, see
         * packed_place_is_elem) */
        packed_place_asm(em, p, inner, op, sizeof op);
        r = giveout(em);
        packed_field_emit(em, p, op, r);
        rm->stamp[r] = em->pos;
        snprintf(buf, cap, "r%d", r - E_W1 + 1);
        return buf;
    }
    r = giveout(em);
    rm->busy[r] = 1;
    if (p->kind == IRX_BITFIELD)
    {
        packed_field_read(em, p, inner, r);
    }
    else
    {
        packed_elem_operand(em, p, inner, op, sizeof op);
        packed_elem_read(em, op, r - E_W1 + 1, 1);
        rm->zext[r] = 1;
    }
    rm->busy[r] = 0;
    rm->stamp[r] = em->pos;
    snprintf(buf, cap, "r%d", r - E_W1 + 1);
    return buf;
}

/* Is v an element of a row of bits that an instruction of the data type BI can take as
 * it is? Then its operand text is written into buf (the index is loaded) and 1 comes
 * back. `keep`: a register that must not be given out meanwhile, or 0. */
static int packed_bi_src(emitter *em, const value *v, int keep, char *buf, size_t cap)
{
    struct regmem *rm = rm_of(em);
    int was = 0;

    if (v->kind != V_MEM || !v->place || v->place->kind != IRX_BITELEM)
    {
        return 0;
    }
    if (keep)
    {
        was = rm->busy[keep];
        rm->busy[keep] = 1;
    }
    packed_elem_operand(em, v->place, v->inner, buf, cap);
    if (keep)
    {
        rm->busy[keep] = was;
    }
    return 1;
}

/*
 * regs.inc, the two places that write "X MOVE source,place" (val_store rule d and
 * param_store): the mnemonic and the source operand.
 *
 * Rule: an element of a row of bits goes into a BOOLEAN place with BI WCONV
 *   array(Wn),place - one instruction, no register for the value. Everything else is
 *   the X MOVE it was (a component of some bits is read into a register first, and
 *   that register is the source: W MOVE W2,f).
 * Why / evidence: PLANC-500 G. PKA01 571B "pa(i) =: f": W4 := i; BI WCONV pa(W4),f;
 *   637B "pt(pa(3))": R := B.10B:S; W2 := 3B; BI WCONV pa(W2),R.24B:S. PKR06 735B
 *   "v.pz =: f": W2 GETBI R.0B:S,37B; W MOVE W2,f.
 * Limit: the place is a BOOLEAN, four bytes (the front end stores a BOOLEAN into
 *   nothing else); `size` is only used for the MOVE. `mn` has room for PACKED_MOVE_MN
 *   bytes (the caller's char[16]).
 */
static const char *packed_move(emitter *em, const value *v, int size, char *src, size_t cap,
                               char *mn)
{
    if (packed_bi_src(em, v, 0, src, cap))
    {
        snprintf(mn, PACKED_MOVE_MN, "bi wconv");
    }
    else
    {
        src_text(em, v, src, cap);
        snprintf(mn, PACKED_MOVE_MN, "%s move", tyr(size, v->real));
    }
    return mn;
}

/*
 * regs.inc, val_binary: "BIn AND array(Wn)" - the right operand of AND, OR and XOR is an
 * element of a row of bits.
 *
 * Rule: the instruction is written in the data type BI on the register of the left
 *   operand, with the element as its operand.
 * Why / evidence: PLANC-500 G, PKA01 761B "pa(3) AND pa(i) =: f": W3 := 3B; BI2 :=
 *   pa(W3); W4 := i; BI2 AND pa(W4); W2 =: f.
 * OR and XOR are written the same way: tests/oracle/be PKU06 ("f OR pa(3) =: f",
 *   "f XOR pa(n - 2) =: f") is the real compiler's object byte for byte with ours
 *   (tests/bytes/MATCH).
 * Limit: any other operator returns 0 and the element is read into a register of its
 *   own (packed_operand). Returns 1 when it wrote the instruction.
 */
static int packed_binary(emitter *em, const value *right, int r, const char *op)
{
    char src[96];

    if (strcmp(op, "and") != 0 && strcmp(op, "or") != 0 && strcmp(op, "xor") != 0)
    {
        return 0;
    }
    if (!packed_bi_src(em, right, r, src, sizeof src))
    {
        return 0;
    }
    out(em, "        bi%d %s %s\n", r - E_W1 + 1, op, src);
    return 1;
}

/*
 * regs.inc, val_jump: A PLACE PACKED BY BITS AS A CONDITION
 *
 * Rule:
 *   an element of a row of bits     BI TEST array(Wn); IF = GO when it is FALSE
 *   a BOOLEAN component of one bit  BYn := the BYTE the bit lies in; BYn AND mask;
 *                                   IF = GO when it is FALSE. The byte is the one at
 *                                   (31 - bit) / 8 from the start of the pack word and
 *                                   the mask has the bit (31 - bit) MOD 8 counted from
 *                                   the top of that byte.
 *   Returns 0 for anything else: the value is then read like any value (GETBF) and
 *   tested by the caller.
 * Why: PLANC-500 G writes that - not GETBI and a test.
 * Evidence: PKA01 701B "IF pa(i) THEN": W2 := i; BI TEST pa(W2); IF = GO; 733B
 *   "IF NOT pa(4)": IF >< GO. PKR06 1033B "IF v.pz THEN" (bit 37B): BY2 := R.0B:S;
 *   BY2 AND 200B; IF = GO; 1065B "IF NOT v.pq THEN" (bit 15B): BY2 := R.2B;
 *   BY2 AND 40B; IF >< GO.
 * Limit: the byte is read with the same access the pack word has (through R, in the
 *   frame, through a pointer). The register holds the masked byte afterwards and
 *   names nothing. Only a BOOLEAN component: "IF v.py = 5" is W2 GETBF; BY2 COMP 5B
 *   (1136B), which the general code writes.
 */
static int packed_jump(emitter *em, const ir_expr *e, const char *target, int when)
{
    struct regmem *rm = rm_of(em);
    value *inner;
    char op[96];
    ir_expr byte;
    int r;
    int n;
    int from_top;

    if (e->kind == IRX_BITELEM)
    {
        inner = packed_inner(em, e);
        packed_elem_operand(em, e, inner, op, sizeof op);
        out(em, "        bi test %s\n", op);
        out(em, "        if %s go %s\n", when ? "><" : "=", target);
        return 1;
    }
    if (e->kind != IRX_BITFIELD || !e->is_bool || e->lo != 1)
    {
        return 0;
    }
    inner = packed_inner(em, e);
    from_top = 31 - (int)e->value;
    byte = *e->a;
    byte.size = 1;
    byte.value += from_top / 8;
    r = giveout(em);
    n = r - E_W1 + 1;
    rm->busy[r] = 1;
    asm_place(em, &byte, inner, op, sizeof op);
    rm->busy[r] = 0;
    out(em, "        by%d := %s\n", n, op);
    out(em, "        by%d and $%d\n", n, 0x80 >> (from_top % 8));
    rm->zext[r] = 1;
    rm->stamp[r] = em->pos;
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
    return 1;
}

/* Everything a store through an address the compiler cannot follow may have changed:
 * every data-element an entry names (the owner's limit at the head of regs.inc). Used
 * for a store into a row of bits that is a parameter. */
static void packed_forget_elements(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        if (rm->ent[i].kind == WH_ELEM && !(i == E_R && !rm->ent[i].var && rm->ent[i].at == 8))
        {
            forget(rm, i);
        }
    }
}

/* A store into a component of some bits: PUTBF / PUTBI of the value register, and when the
 * store is used as a value, the register is that value (see the head comment). */
static void packed_store_bits(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *dst = e->b;
    const ir_expr *src = e->a;
    char op[96];
    value v;
    value *din;
    int r;
    int size = (int)dst->size;

    /* "n =: v.py" with n a word: the front end cuts n to the byte of the type
         * (IRX_NARROW); the real compiler loads the word and lets PUTBF take the low
         * bits (PKR06 417B: W1 := n). The same bits are stored. */
    int cut = src->kind == IRX_NARROW || (int)src->size > size;
    if (src->kind == IRX_NARROW)
    {
        src = src->a;
    }
    eval(em, src, &v);
    din = packed_inner(em, dst);
    if (v.kind == V_CONST && size < 4 && fits(v.k, size))
    {
        v.size = size;
    }
    /*
     * TRUE OR FALSE THAT A REGISTER HOLDS IS THE SOURCE OF THE NEXT PUTBI OF IT, ONCE
     *
     * Rule: TRUE or FALSE that a register was loaded with is taken from that register
     *   (which is stamped as used) for a later store of the same literal into a component
     *   of some bits; after that use the register no longer counts as the literal (the
     *   store after it loads the literal again, into another register).
     * Evidence: PLANC-500 G, tests/oracle/dcl PKR13 lines 14 to 23: TRUE =: va.a1 is
     *   W1 := 1B; W1 PUTBI; TRUE =: va.a2 W1 PUTBI (no load); TRUE =: vb.a1 W2 := 1B again;
     *   FALSE twice: W3 := 0B, then W3 PUTBI; TRUE =: va.a3 four statements behind the
     *   load of W2 takes W2; TRUE =: vb.a2 after it loads W3 := 1B. PKR04 lines 116, 117.
     * Limit: only for the store into a component of some bits, and only TRUE and FALSE
     *   (an enumeration literal was not measured here); a number is never found
     *   (PKR13 lines 19, 20: BY4 := 1B, then BY1 := 1B; RM08).
     */
    r = (v.kind == V_CONST && v.lit && src->is_bool) ? find_lit(rm, v.lit, v.size) : 0;
    if (r != 0)
    {
        rm->ent[r].kind = WH_NONE;
        rm->ent[r].lit = NULL;
        rm->stamp[r] = em->pos; /* the use is its newest: PKR13 line 23 then takes W3 */
    }
    else
    {
        r = load_value(em, &v, 0);
    }
    rm->busy[r] = 1;
    packed_place_asm(em, dst, din, op, sizeof op);
    rm->busy[r] = 0;
    if (dst->lo == 1)
    {
        out(em, "        w%d putbi %s,$%" PRId64 "\n", r - E_W1 + 1, op, (int64_t)dst->value);
    }
    else
    {
        out(em, "        w%d putbf %s,$%" PRId64 ",$%" PRId64 "\n", r - E_W1 + 1, op,
            (int64_t)dst->value, (int64_t)dst->lo);
    }
    store_note(em, dst->a);
    /* A register whose value was CUT to the component's type no longer counts as
         * the data-element it was loaded from: PKR06 417B "n =: v.py" (a word into a
         * byte type) is W1 := n; W1 PUTBF .., and 504B "n > 3" three statements later
         * is W COMP2 n,3B - from memory. Without a cut it still does: PKR07 1215B
         * "f =: v.pz; NOT f =: v.pz" is W2 := f; W2 PUTBI ..; BI2 INV; W2 PUTBI .. - no
         * second load of f. The stamp stays in both cases. */
    if (cut)
    {
        rm->ent[r].kind = WH_NONE;
        rm->ent[r].val = NULL;
    }
    if (res)
    {
        /*
             * THE VALUE OF A STORE INTO A COMPONENT OF SOME BITS, WHEN IT IS USED
             * ("m =: v.py =: n")
             *
             * Rule (COPIED FROM PLANC-500 G, owner's rule of 2026-10-13): the register
             *   that was stored is the value of the store, UNCUT. Nothing is written
             *   behind the PUTBF. The register then counts as a value of the component's
             *   type: one that is never negative is used whole (W1 =: n), one with a sign
             *   is widened from its byte by whoever takes it (BY WCONV BY2,W3; W3 =: n).
             * Evidence: tests/oracle/be PKU08 on PLANC-500 G - "13 =: m; m =: v.py =: n"
             *   with py RANGE (0:7) is W1 := m; W1 PUTBF R.0B:S,34B,3B; W1 =: n (listing
             *   62B to 103B) and prints 13 for n where the component holds 5; with 300
             *   it prints 300 and 4. With ps RANGE (-8:7): W2 PUTBF ..; BY WCONV BY2,W3;
             *   W3 =: n (276B to 307B), prints -3 and -3.
             * DIFFERENCE WITH THE MANUAL (docs/be-nd500/byte-differences.md 27): RM 6148
             *   says the conversion to the receiving data-element, with truncation, takes
             *   place before the store, and RM 6163 that the store does not change the
             *   resulting value - so the manual's value is the CUT one (5 and 4). Until
             *   card R2 ours cut the register (Wn AND mask, or the two W SHA) and printed
             *   5 and 4; now it prints 13 and 300 as the real program does.
             * Limit: measured for a component of 3 and of 4 bits of a record of the
             *   module, the value a plain data-element, the taker a store into a word.
             *   The register names no data-element afterwards.
             */
        int width = (int)dst->lo;
        if (dst->hi)
        {
            rm->zext[r] = 4;
        }
        else
        {
            rm->zext[r] = width <= 8 ? 1 : width <= 16 ? 2 : 4;
        }
        rm->ent[r].kind = WH_NONE;
        rm->ent[r].val = NULL;
        take(em, res, r, size);
    }
    else if (!cut)
    {
        consume(em, &v);
    }
}

/*
 * regs.inc, val_store: A STORE INTO A PLACE PACKED BY BITS
 *
 * A component of some bits:
 *   Rule: the value is brought into a register - a constant in the size of the
 *     component's type (BYn, Hn; a BOOLEAN as a word), anything else as it is, without
 *     cutting it down first - then the pack word's operand is made (R is loaded), then
 *     Wn PUTBF word,lowest-bit,width - for one bit Wn PUTBI word,bit.
 *   Why: PLANC-500 G writes that; PUTBF stores the low `width` bits of the register
 *     (ND5 5437), PUTBI its lowest bit (ND5 5286), so nothing has to be cut.
 *   Evidence: PKR06 417B "n =: v.py": W1 := n; R := address of v; W1 PUTBF
 *     R.0B:S,34B,3B; 447B "b1 =: v.ps": BY2 := b1; W2 PUTBF R.0B:S,30B,4B; 470B
 *     "f =: v.pz": W3 := f; W3 PUTBI R.0B:S,37B; 502B "n > 3 =: v.pq": the relation
 *     into a word of the frame, W4 := B.24B:S; W4 PUTBI R.0B:S,15B; 525B "777 =: v.pw":
 *     H1 := 1411B; W1 PUTBF R.0B:S,16B,12B; 207B "5 =: lr.py": BY1 := 5B; W1 PUTBF
 *     B.24B:S,34B,3B; 216B "TRUE =: lr.pq": W2 := 1B; W2 PUTBI B.24B:S,15B; 232B
 *     "-7 =: lr.ps": BY4 := -7B; 1624B "2 =: pp.py": BY3 := 2B; W3 PUTBF W2.0B,34B,3B;
 *     1411B "v.py + 1 =: v.py": W2 GETBF ..; BY2 + 1B; W2 PUTBF ...
 *
 * An element of a row of bits:
 *   Rule: the constant TRUE, or a data-element the register memory knows was last
 *     stored with 1: BI SET1 array(Wn). FALSE the same with BI STZ. Any other value:
 *     W BICONV value,array(Wn) - the bit is set when the word is not 0 (ND5 9329).
 *   Evidence: PKA01 357B "TRUE =: pa(3)": W1 := 3B; BI SET1 pa(W1); 412B "FALSE =:
 *     pa(8)": BI STZ; 515B to 525B "TRUE =: f; f =: pa(i + 1)": W SET1 f; W2 + 1B;
 *     BI SET1 pa(W2) - f is known to hold 1; 534B "i > 9 =: pa(i + 2)": the relation
 *     into B.24B:S; W3 := i; W3 + 2B; W BICONV B.24B:S,pa(W3); 205B: BI SET1
 *     IND(B.24B)(W1) in the routine that got the array.
 *
 * What the register memory is told: see the head of this file.
 * Limit: the value of such a store, when the store is itself used as a value
 *   ("5 =: v.py =: n"): for a component of some bits see the comment at that place in
 *   the function (the uncut register, as PLANC-500 G writes it - a difference with the
 *   manual, probe PKU08). For an element of a row of bits it is the register that
 *   was stored (a BOOLEAN: 0 or 1 either way).
 */
static void packed_store(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *dst = e->b;
    const ir_expr *src = e->a;
    char op[96];
    char st[96];
    value v;
    value *din;
    int r;

    if (dst->kind == IRX_BITFIELD)
    {
        packed_store_bits(em, e, res);
        return;
    }
    eval(em, src, &v);
    din = packed_inner(em, dst);
    if (!res)
    {
        int zero = (v.kind == V_CONST && v.k == 0) ||
                   (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ZERO], v.leaf));
        int one = (v.kind == V_CONST && v.k == 1) ||
                  (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ONE], v.leaf));
        if (zero || one)
        {
            packed_elem_operand(em, dst, din, op, sizeof op);
            out(em, "        bi %s %s\n", one ? "set1" : "stz", op);
            goto written;
        }
    }
    if (row_in_record(dst->a))
    {
        /* A row of bits inside a record (lower.c, packed_field_bit_elem), any other
         * value: the value into a register first, then the address of the row into a
         * word of the frame (packed_elem_operand), then BIn =: - not W BICONV. Probe
         * tests/oracle/be PKU10 353B to 416B, "n > 3 =: v.i2(n + 1)": the relation in
         * B.24B:S; W2 := n; W2 + 1B; W3 := B.24B:S; R := address of v; W4 LADDR R.1B;
         * W4 =: B.30B:S; BI3 =: IND(B.30B)(W2). Limit: the store used as a value was
         * not measured. */
        if (res)
        {
            limit_hit("a store into an element of a BOOLEAN ARRAY PACKED inside a record used "
                      "as a value (not measured)");
            val_const(res, 0); /* the caller reads a value; the statement is thrown away */
            return;
        }
        r = load_value(em, &v, 0);
        if (v.kind != V_CONST && v.size < 4)
        {
            make_clean(em, r, v.size);
        }
        rm->busy[r] = 1;
        packed_elem_operand(em, dst, din, op, sizeof op);
        rm->busy[r] = 0;
        out(em, "        bi%d =: %s\n", r - E_W1 + 1, op);
        consume(em, &v);
        goto written;
    }
    if (res || v.kind == V_CONST || v.size != 4 || (v.kind == V_MEM && packed_is(v.place)))
    {
        /* the value is needed afterwards, or cannot stand in a W instruction as it is:
         * through a register */
        r = load_value(em, &v, 0);
        if (v.kind != V_CONST && v.size < 4)
        {
            make_clean(em, r, v.size);
        }
        rm->busy[r] = 1;
        packed_elem_operand(em, dst, din, op, sizeof op);
        rm->busy[r] = 0;
        out(em, "        w biconv r%d,%s\n", r - E_W1 + 1, op);
        if (res)
        {
            take(em, res, r, 4);
        }
        else
        {
            consume(em, &v);
        }
    }
    else
    {
        /* the destination first - its index is loaded - then the source operand, as
         * for a MOVE (regs.inc, val_store rule d) */
        packed_elem_operand(em, dst, din, op, sizeof op);
        src_text(em, &v, st, sizeof st);
        out(em, "        w biconv %s,%s\n", st, op);
        consume(em, &v);
    }
written:
    if (dst->a->kind == IRX_DESC)
    {
        packed_forget_elements(em);
    }
    else
    {
        bit_store_note(em, dst->a);
    }
}

/*
 * "++" AND "--" ON A COMPONENT OF SOME BITS (probe PKU01)
 *
 * Rule: the pack word is reached as for a read (R := address of the record, kept when it
 *   is there already), the register is the one GIREG gives, and the component is changed
 *   in that register, as a WORD:
 *       Wn GETBF R.K,bit,width      Wn + 1B  (or Wn - 1B)      Wn PUTBF R.K,bit,width
 *   A component with a sign (a range with a negative bound) gets the two shifts that read
 *   it, behind the PUTBF:    W SHA Wn,32-width     W SHA Wn,-(32-width)
 *   The same code stands when the value is not used. The register is the value of the
 *   expression. R still holds the record behind it: the next read of a component loads no
 *   R (PKU01 line 24: "W3 GETBF R.0B:S,34B,3B" right behind the ++).
 * Why / evidence: PLANC-500 G, tests/oracle/be PKU01 - "++ v.py" 70B to 103B, "-- v.py"
 *   124B to 161B (W2 then W3: the first register is stamped), "++ v.ps" (RANGE (-8:7)) 217B
 *   to 237B, "++ v.py =: n" 305B to 323B (W2 =: n), "-- v.ps =: n" 342B to 402B (the two
 *   shifts, then BY WCONV BY2,W3 and W3 =: n).
 * COPIED FROM PLANC-500 G, AGAINST THE MANUAL (owner's rule of 2026-10-13; card R2): when
 *   the value of "++" is USED and the component is one without a sign, the real compiler
 *   hands the uncut register on: "++ v.py =: n" is W2 GETBF; W2 + 1B; W2 PUTBF; W2 =: n
 *   (PKU01 305B to 323B), so with py = 7 n is 8 where the component holds 0 (the same as the
 *   value of a store into a component, probe PKU08). The manual's value of "++ x" is the
 *   new content of x. Ours writes what the real compiler writes; until card R2 it cut the
 *   register (Wn AND mask). With a sign the real code is cut already (the two shifts).
 *   docs/be-nd500/byte-differences.md 27.
 * Round D6 (2026-10-18): the same code for a record in the frame (PKV01, "B.24B:S"), behind
 *   a pointer (PKV02, "W1.0B" or "R.0B") and for an element of an array of records (PKV03,
 *   index first, then the register of the read, ONE "BY RLADDR" for the whole), and for a
 *   component of ONE BIT (PKV25 to PKV28: GETBF / PUTBF with width 1, not GETBI).
 * Limit: the value of a one-bit component is the uncut register as for any other width. An
 *   element whose index is worked out was not measured.
 */
static void packed_incr(emitter *em, const ir_expr *e, int used, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *pl = e->b;
    const char *op = e->kind == IRX_INCR ? "+" : "-";
    value *din;
    char word[96];
    int r;
    int n;
    int width = (int)pl->lo;

    if (pl->kind != IRX_BITFIELD)
    {
        limit_hit("++ or -- on a place that is not a component of some bits (BUGS.md A2)");
        if (res)
        {
            val_const(res, 0);
        }
        return; /* the code below reads pl as some bits */
    }
    din = packed_inner(em, pl);
    asm_place(em, pl->a, din, word, sizeof word); /* R := address; R.K */
    r = giveout(em);
    n = r - E_W1 + 1;
    out(em, "        w%d getbf %s,$%" PRId64 ",$%d\n", n, word, (int64_t)pl->value, width);
    out(em, "        w%d %s $1\n", n, op);
    out(em, "        w%d putbf %s,$%" PRId64 ",$%d\n", n, word, (int64_t)pl->value, width);
    if (pl->hi)
    {
        out(em, "        w sha r%d,$%d\n", n, 32 - width);
        out(em, "        w sha r%d,$%d\n", n, -(32 - width));
        rm->zext[r] = 4;
    }
    else if (used)
    {
        /* no cut: the uncut register is the value (see the head comment, card R2) */
        rm->zext[r] = width <= 8 ? 1 : width <= 16 ? 2 : 4;
    }
    else
    {
        rm->zext[r] = 4;
    }
    store_note(em, pl->a); /* the pack word changed */
    take(em, res, r, (int)pl->size);
}

/* The register for the new value of ":=: component": a data-element is loaded first (not for
 * one bit), a constant is kept for later. Returns the register or 0; was is the busy flag
 * the register had. */
static int packed_change_value(emitter *em, value *v, int width, int size, int *was)
{
    struct regmem *rm = rm_of(em);
    int rv = 0;

    if (v->kind != V_CONST)
    {
        if (width > 1)
        {
            rv = load_value(em, v, 0);
        }
    }
    else if (size < 4 && fits(v->k, size))
    {
        v->size = size;
    }
    if (rv)
    {
        *was = rm->busy[rv];
        rm->busy[rv] = 1;
    }
    else
    {
        *was = 0;
    }
    return rv;
}

/* The PUTBF (PUTBI for one bit) of ":=: component", the release of the value register and the
 * note that the pack word changed. */
static void packed_change_put(emitter *em, const ir_expr *pl, const char *word, int rv, int was,
                              value *v)
{
    struct regmem *rm = rm_of(em);
    int width = (int)pl->lo;

    if (width == 1) /* one bit: PUTBI (PKU23 107B), as in packed_store */
    {
        out(em, "        w%d putbi %s,$%" PRId64 "\n", rv - E_W1 + 1, word, (int64_t)pl->value);
    }
    else
    {
        out(em, "        w%d putbf %s,$%" PRId64 ",$%d\n", rv - E_W1 + 1, word, (int64_t)pl->value,
            width);
    }
    if (was == 0 && rv)
    {
        rm->busy[rv] = 0;
    }
    store_note(em, pl->a); /* the pack word changed */
    consume(em, v);
}

/*
 * "value :=: component" ON A COMPONENT OF SOME BITS (probe PKU02)
 *
 * Rule: the expression puts the value into the component and gives back what the component
 *   held BEFORE (ir.h, IRX_CHANGE; RM 6219). The old content is read first into a register
 *   of its own and the new value is written over it, both through the same pack word:
 *     the value is a data-element:   Wv := n                (loaded first, whole)
 *                                    Wo GETBF R.K,bit,width ; Wv PUTBF R.K,bit,width
 *     the value is a constant:       Wo GETBF R.K,bit,width ; BYv := c ; Wv PUTBF R.K,bit,width
 *   Wo is the value of the expression (a part result). It is read even when the value is
 *   not used ("n :=: v.py" as a statement leaves the old content in a register that
 *   nothing stores), and "n :=: v.py" leaves n as it was - the exchange of two places is
 *   "i :=: j =: i" (RM 6219).
 * Why / evidence: PLANC-500 G, tests/oracle/be PKU02 - "n :=: v.py" 77B to 115B (W2 := n;
 *   W3 GETBF; W2 PUTBF), "2 :=: v.py =: m" 165B to 211B (W2 GETBF; BY3 := 2B; W3 PUTBF;
 *   W2 =: m); the program prints 6 6 6 2. (BUGS.md A2 and PLAN.md said until round fifteen
 *   that the real code "does not exchange" and that this would be a written difference:
 *   that was a misreading of the meaning of ":=:". The real compiler and the manual agree.)
 *   A component WITH a sign: the two shifts follow the GETBF, in front of the new value's
 *   store, as for any read (PKU12 77B "n :=: v.ps": W2 := n; W3 GETBF; W SHA W3,34B;
 *   W SHA W3,-34B; W2 PUTBF; 165B "2 :=: v.ps =: m": W2 GETBF; two W SHA; BY3 := 2B;
 *   W3 PUTBF; BY WCONV BY2,W4; W4 =: m).
 * Round twenty-two (card T6), all four probes the real object byte for byte:
 *   PKU20 a record declared in a routine, PKU21 a record behind a pointer: the same code as
 *   for a record of the module (R is loaded by asm_place as for any read); PKU22 an element
 *   of an array of records: see the block in the function; PKU23 a component of ONE BIT:
 *   W2 GETBI R.K,bit; W3 := f (or W3 := 1B); W3 PUTBI R.K,bit - the old content is read
 *   first and the new value is loaded behind it, also when it is a data-element.
 * Limit: an element of an array of records whose index is worked out, and a record reached
 *   by BY RLADDR that is not an element, stop the compile by name (not measured).
 */
static int packed_change(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *pl = e->b;
    const ir_expr *src = e->a;
    value v;
    value *din;
    char word[96];
    int rv;
    int ro;
    int size = (int)pl->size;
    int width = (int)pl->lo;
    int was;

    if (pl->kind != IRX_BITFIELD)
    {
        limit_hit(":=: on a place that is not a component of some bits (BUGS.md A2)");
        if (res)
        {
            val_const(res, 0);
        }
        return 1; /* taken: the code below reads pl as some bits */
    }
    int cut = src->kind == IRX_NARROW || (int)src->size > size;
    if (src->kind == IRX_NARROW)
    {
        src = src->a; /* PUTBF takes the low bits of the whole word */
    }
    din = packed_inner(em, pl);
    eval(em, src, &v);
    /* ONE BIT: the old content is read first and the new value is loaded behind it, a
     * data-element as a constant (PKU23 75B "f :=: v.pq": W2 GETBI; W3 := f; W3 PUTBI) */
    rv = packed_change_value(em, &v, width, size, &was);
    /*
     * A COMPONENT IN AN ELEMENT OF AN ARRAY OF RECORDS (probe PKU22; the other places that
     * are not a record of the module - a local record, a record behind a pointer - are
     * PKU20 and PKU21 and need nothing more)
     *
     * Rule: the register that takes the old content is given BEFORE the index of the
     *   element is loaded, and the whole place - the index (as it is, when a register holds
     *   it already) and BY RLADDR - is written again in front of the PUTBF.
     * Evidence: PKU22 on PLANC-500 G, 102B "n :=: va(2).py": W3 := n; W1 := 4B; BY RLADDR
     *   va(W1); W4 GETBF; BY RLADDR va(W1); W3 PUTBF - value W3, index W1, old content W4;
     *   213B "2 :=: va(2).py =: m": W3 := 4B; BY RLADDR va(W3); W2 GETBF; BY4 := 2B; BY RLADDR
     *   va(W3); W4 PUTBF - old content W2, index W3, value W4. Ours gave the index first and
     *   did not write the second BY RLADDR (R was believed to hold the address).
     * Limit: an index that is worked out (an operation) stops the compile by name: it was
     *   not measured.
     */
    int again = pl->a->kind == IRX_AT && is_rladdr(pl->a->a);
    value idx;
    int ir = 0;
    if (again && (din || pl->a->a->a->kind != IRX_ELEM))
    {
        limit_hit(":=: on a component of a record reached by BY RLADDR other than an element "
                  "with a plain index (BUGS.md A2, not measured)");
        if (res)
        {
            val_const(res, 0);
        }
        return 1;
    }
    ro = giveout(em);
    rm->busy[ro] = 1;
    if (again)
    {
        /* the index is loaded once, into the register it gets here, and used by both
         * BY RLADDR (a constant is never looked up in a register, load_value) */
        value iv;
        eval(em, pl->a->a->a->b, &iv);
        ir = load_value(em, &iv, 0);
        take(em, &idx, ir, 4);
        din = &idx;
    }
    asm_place(em, pl->a, din, word, sizeof word); /* R := address; R.K */
    rm->busy[ro] = 0;
    if (again)
    {
        rm->busy[ir] = 1;
    }
    /* GETBF, and for a component with a sign the two W SHA behind it (PKU12 112B, 116B) */
    packed_field_emit(em, pl, word, ro);
    rm->busy[ro] = 1;
    if (!rv)
    {
        rv = load_value(em, &v, 0); /* a constant: loaded behind the read */
    }
    if (again)
    {
        asm_place(em, pl->a, &idx, word, sizeof word); /* the address again, as the real one */
        rm->busy[ir] = 0;
    }
    rm->busy[ro] = 0;
    packed_change_put(em, pl, word, rv, was, &v);
    if (cut)
    {
        /* a value cut to the component's type no longer counts as the data-element it was
         * loaded from (as in packed_store, PKR06 417B): the next read of n is a MOVE from
         * memory (PKU02 117B: W MOVE n,R.24B, where the register held n) */
        rm->ent[rv].kind = WH_NONE;
        rm->ent[rv].val = NULL;
    }
    take(em, res, ro, size);
    return 1;
}
