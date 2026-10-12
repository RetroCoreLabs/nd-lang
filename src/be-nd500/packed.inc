/*
 * packed.inc - part of emit.c (included there, after regs.inc): THE CODE THAT REACHES
 * SINGLE BITS - a component of some bits of a RECORD PACKED (ir.h, IRX_BITFIELD) and an
 * element of a BOOLEAN ARRAY PACKED / BITS (IRX_BITELEM).
 *
 * WHERE THE BITS LIE is the front end's business (src/fe/layout.inc: layout_record,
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
 *   that write a MOVE, val_binary, val_jump and val_store. The old expression code of
 *   emit.c (gen) hands both kinds to packed_gen.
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
        return place_inner(em, p->a);
    x = p->b;
    /* A word of an array descriptor read by MININDEX / MAXINDEX (ir.h, shape 2) is not
     * loaded late: it is brought into its register where it is met, in front of the
     * register of the read - tests/oracle/be PKA02 165B "pt(a(MININDEX(a,1)))":
     * W3 := B.30B:S; BI WCONV IND(B.24B)(W3),W4. */
    if (x->kind == IRX_CONST || x->kind == IRX_VAR ||
        (x->kind == IRX_LOCAL && x->shape != 2) || x->kind == IRX_ELEM || x->kind == IRX_AT)
        return NULL;
    if (rm->npool >= (int)(sizeof rm->pool / sizeof rm->pool[0])) {
        fputs("nd500 back end: too many indexed operands in one statement\n", stderr);
        abort();
    }
    v = &rm->pool[rm->npool++];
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
    res->bi = 1;                        /* packed_elem_read */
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

    if (p->a->kind == IRX_VAR)
        sym_text(p->a, base, sizeof base);
    else if (p->a->kind == IRX_LOCAL)
        snprintf(base, sizeof base, "b.%ld", (long)p->a->value);
    else
        snprintf(base, sizeof base, "ind(b.%ld)", (long)p->a->value);
    if (!inner) {
        eval(em, p->b, &v);
        inner = &v;
    }
    r = load_value(em, inner, 0);
    consume(em, inner);
    snprintf(buf, cap, "%s(r%d)", base, r - E_W1 + 1);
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
    int n = r - E_W1 + 1, width = (int)p->lo;

    if (width == 1)
        out(em, "        w%d getbi %s,$%ld\n", n, word, (long)p->value);
    else
        out(em, "        w%d getbf %s,$%ld,$%d\n", n, word, (long)p->value, width);
    if (p->hi) {
        out(em, "        w sha r%d,$%d\n", n, 32 - width);
        out(em, "        w sha r%d,$%d\n", n, -(32 - width));
        rm->zext[r] = 4;
    } else
        rm->zext[r] = width <= 8 ? 1 : width <= 16 ? 2 : 4;
}

static void packed_field_read(emitter *em, const ir_expr *p, value *inner, int r)
{
    char word[96];

    asm_place(em, p->a, inner, word, sizeof word);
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
        return 0;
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

    asm_place(em, v->place->a, v->inner, word, sizeof word);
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
        out(em, "        bi%d := %s\n", n, op);
    else
        out(em, "        bi wconv %s,r%d\n", op, n);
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
        return 0;
    was = rm->busy[dst];
    rm->busy[dst] = 1;
    if (v->place->kind == IRX_BITFIELD) {
        packed_field_read(em, v->place, v->inner, dst);
        *zext = rm->zext[dst];
    } else {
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

    if (packed_place_base_first(p)) {
        /* the index of the element first, the register of the read behind it (PKR06) */
        asm_place(em, p->a, inner, op, sizeof op);
        r = giveout(em);
        packed_field_emit(em, p, op, r);
        rm->stamp[r] = em->pos;
        snprintf(buf, cap, "r%d", r - E_W1 + 1);
        return buf;
    }
    r = giveout(em);
    rm->busy[r] = 1;
    if (p->kind == IRX_BITFIELD)
        packed_field_read(em, p, inner, r);
    else {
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
        return 0;
    if (keep) {
        was = rm->busy[keep];
        rm->busy[keep] = 1;
    }
    packed_elem_operand(em, v->place, v->inner, buf, cap);
    if (keep)
        rm->busy[keep] = was;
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
 *   nothing else); `size` is only used for the MOVE.
 */
static const char *packed_move(emitter *em, const value *v, int size, char *src, size_t cap,
                               char *mn, size_t mcap)
{
    if (packed_bi_src(em, v, 0, src, cap))
        snprintf(mn, mcap, "bi wconv");
    else {
        src_text(em, v, src, cap);
        snprintf(mn, mcap, "%s move", ty(size));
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
        return 0;
    if (!packed_bi_src(em, right, r, src, sizeof src))
        return 0;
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
    int r, n, from_top;

    if (e->kind == IRX_BITELEM) {
        inner = packed_inner(em, e);
        packed_elem_operand(em, e, inner, op, sizeof op);
        out(em, "        bi test %s\n", op);
        out(em, "        if %s go %s\n", when ? "><" : "=", target);
        return 1;
    }
    if (e->kind != IRX_BITFIELD || !e->is_bool || e->lo != 1)
        return 0;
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
        if (rm->ent[i].kind == WH_ELEM && !(i == E_R && !rm->ent[i].var && rm->ent[i].at == 8))
            forget(rm, i);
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
 *   the function (the register is cut to the component - a written difference from
 *   PLANC-500 G, probe PKU08). For an element of a row of bits it is the register that
 *   was stored (a BOOLEAN: 0 or 1 either way).
 */
static void packed_store(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *dst = e->b, *src = e->a;
    char op[96], st[96];
    value v, *din;
    int r, size = (int)dst->size;

    if (dst->kind == IRX_BITFIELD) {
        /* "n =: v.py" with n a word: the front end cuts n to the byte of the type
         * (IRX_NARROW); the real compiler loads the word and lets PUTBF take the low
         * bits (PKR06 417B: W1 := n). The same bits are stored. */
        int cut = src->kind == IRX_NARROW || (int)src->size > size;
        if (src->kind == IRX_NARROW)
            src = src->a;
        eval(em, src, &v);
        din = packed_inner(em, dst);
        if (v.kind == V_CONST && size < 4 && fits(v.k, size))
            v.size = size;
        r = load_value(em, &v, 0);
        rm->busy[r] = 1;
        asm_place(em, dst->a, din, op, sizeof op);
        rm->busy[r] = 0;
        if (dst->lo == 1)
            out(em, "        w%d putbi %s,$%ld\n", r - E_W1 + 1, op, (long)dst->value);
        else
            out(em, "        w%d putbf %s,$%ld,$%ld\n", r - E_W1 + 1, op, (long)dst->value,
                (long)dst->lo);
        store_note(em, dst->a);
        /* A register whose value was CUT to the component's type no longer counts as
         * the data-element it was loaded from: PKR06 417B "n =: v.py" (a word into a
         * byte type) is W1 := n; W1 PUTBF .., and 504B "n > 3" three statements later
         * is W COMP2 n,3B - from memory. Without a cut it still does: PKR07 1215B
         * "f =: v.pz; NOT f =: v.pz" is W2 := f; W2 PUTBI ..; BI2 INV; W2 PUTBI .. - no
         * second load of f. The stamp stays in both cases. */
        if (cut) {
            rm->ent[r].kind = WH_NONE;
            rm->ent[r].val = NULL;
        }
        if (res) {
            /*
             * THE VALUE OF A STORE INTO A COMPONENT OF SOME BITS, WHEN IT IS USED
             * ("m =: v.py =: n")
             *
             * Rule: after the PUTBF the register is cut to what the component now holds
             *   - Wn AND mask for a component that is never negative, the two shifts
             *   W SHA Wn,32-width ; W SHA Wn,-(32-width) for one with a sign - and that
             *   is the value of the store.
             * Why: the value of a store into a place too small for the value is the value
             *   as it was cut to the place (RM 6148: the conversion to the receiving
             *   data-element, with truncation, takes place before the store; RM 6163:
             *   the store does not change the resulting value) - the reading the owner
             *   decided for bytes (probe BE08). PLANC-500 G does NOT cut: it stores the
             *   whole register on.
             * Evidence: tests/oracle/be PKU08 on PLANC-500 G - "13 =: m; m =: v.py =: n"
             *   with py RANGE (0:7) is W1 := m; W1 PUTBF R.0B:S,34B,3B; W1 =: n (listing
             *   62B to 103B) and prints 13 for n where the component holds 5; with 300
             *   it prints 300 and 4. With ps RANGE (-8:7): W2 PUTBF ..; BY WCONV BY2,W3;
             *   W3 =: n (276B to 307B). The two shifts behind a PUTBF are the real
             *   compiler's own for "++ component" with a sign (PKU01 226B to 237B).
             * Limit: a WRITTEN DIFFERENCE from PLANC-500 G - ours prints 5 and 4 where
             *   the real program prints 13 and 300 (BUGS.md A2; PKU08 is in no
             *   run-and-compare list). The register names no data-element afterwards.
             */
            int n = r - E_W1 + 1, width = (int)dst->lo;
            if (dst->hi) {
                out(em, "        w sha r%d,$%d\n", n, 32 - width);
                out(em, "        w sha r%d,$%d\n", n, -(32 - width));
                rm->zext[r] = 4;
            } else {
                out(em, "        w%d and $%ld\n", n, (long)((1ul << width) - 1ul));
                rm->zext[r] = width <= 8 ? 1 : width <= 16 ? 2 : 4;
            }
            rm->ent[r].kind = WH_NONE;
            rm->ent[r].val = NULL;
            take(em, res, r, size);
        } else if (!cut)
            consume(em, &v);
        return;
    }
    eval(em, src, &v);
    din = packed_inner(em, dst);
    if (!res) {
        int zero = (v.kind == V_CONST && v.k == 0) ||
                   (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ZERO], v.leaf));
        int one = (v.kind == V_CONST && v.k == 1) ||
                  (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ONE], v.leaf));
        if (zero || one) {
            packed_elem_operand(em, dst, din, op, sizeof op);
            out(em, "        bi %s %s\n", one ? "set1" : "stz", op);
            goto written;
        }
    }
    if (res || v.kind == V_CONST || v.size != 4 || (v.kind == V_MEM && packed_is(v.place))) {
        /* the value is needed afterwards, or cannot stand in a W instruction as it is:
         * through a register */
        r = load_value(em, &v, 0);
        if (v.kind != V_CONST && v.size < 4)
            make_clean(em, r, v.size);
        rm->busy[r] = 1;
        packed_elem_operand(em, dst, din, op, sizeof op);
        rm->busy[r] = 0;
        out(em, "        w biconv r%d,%s\n", r - E_W1 + 1, op);
        if (res)
            take(em, res, r, 4);
        else
            consume(em, &v);
    } else {
        /* the destination first - its index is loaded - then the source operand, as
         * for a MOVE (regs.inc, val_store rule d) */
        packed_elem_operand(em, dst, din, op, sizeof op);
        src_text(em, &v, st, sizeof st);
        out(em, "        w biconv %s,%s\n", st, op);
        consume(em, &v);
    }
written:
    if (dst->a->kind == IRX_DESC)
        packed_forget_elements(em);
    else
        bit_store_note(em, dst->a);
}

/*
 * emit.c, gen() - THE OLD EXPRESSION CODE meets a place packed by bits (inside a
 * statement the register memory does not write: text, sets, STANDARD routines ...).
 *
 * Rule: the read or the store is written by the code above and its value is brought
 *   into register 1, where the old code expects every value.
 * Why: the old code runs between two fences (regs.inc, fence): nothing is known of the
 *   registers before it and nothing after it, and it may use every register inside one
 *   step. So the register memory is emptied here, used for this one read or store, and
 *   emptied again; the temporaries of the frame are shared by both (regs.inc,
 *   temp_take).
 * Limit: the instructions are the measured ones; which REGISTER they use inside such a
 *   statement was not measured (the real compiler has one code generator, not two).
 *   Returns 0 when e is neither.
 */
static int packed_gen(emitter *em, const ir_expr *e)
{
    value v;

    if (!e || !(packed_is(e) || (e->kind == IRX_STORE && packed_is(e->b))))
        return 0;
    fence(em);
    if (e->kind == IRX_STORE)
        packed_store(em, e, &v);
    else
        packed_value(em, e, &v);
    load_value(em, &v, E_W1);
    consume(em, &v);
    fence(em);
    return 1;
}
