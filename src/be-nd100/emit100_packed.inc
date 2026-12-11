/*
 * emit100_packed.inc - packing by bits for the ND-100: a component of some bits of a
 * RECORD PACKED and an element of a BOOLEAN ARRAY PACKED (BITS). Part of emit100.c
 * (included there after emit100_idx.inc; it uses rec_comp, rec_x and rec_op of
 * emit100_rec.inc, index_to_x, index_16 and base_word of emit100_data.inc, and the items,
 * lists, eval() and the register memory of emit100.c).
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the linker's
 * LIST-BRF-CODE of the objects for tests/oracle100/PKM1 .. PKM9, PKN1 .. PKN6, PKO1 and
 * PKO2 (run tools/oracle/run-probes100.sh on a probe; the listing is NAME.CODE in the
 * output directory). "PKM1 502" below is the line with address 502 of PKM1.CODE. The
 * catalogue with the listing lines is docs/be-nd100/data-patterns.md section 3 ("DP 3.n"
 * below). NOTHING HERE WAS TAKEN FROM THE ND-500 BACK END: the ND-500 has instructions
 * that read and write a bit field (GETBF, PUTBF) and an addressing mode for a bit; the
 * ND-100 has neither, and PLANC-100 F shifts and rotates the pack word in A and D, uses
 * the one-bit instructions BSET, BSTA, BLDA and BSKP on A and T, and for an element of a
 * row of bits builds the instruction for the bit in T and runs it with EXR.
 *
 * WHERE THE BITS LIE is the front end's business (src/fe/layout.inc: layout_record,
 * bit_array_bytes): the pack word is ONE word, filled from its top bit (bit 15) down.
 * The two places come from src/fe/packed.inc (src/ir/ir.h says what their fields mean
 * for the ND-100):
 *   IRX_BITFIELD   a = the pack word (a one-word component as emit100_rec.inc knows
 *                  it, or a word of the stack element), value = the lowest bit of the
 *                  component counted from the bottom of the word, lo = its width, hi = 1
 *                  when it is read with its sign.
 *   IRX_BITELEM    a = the array (IRX_VAR whose value is the bytes to the word of index
 *                  0, or IRX_DESC for a parameter), b = the index.
 *
 * WHAT IS BUILT: both places read as a value and as the target of a plain store that is
 * a statement; a BOOLEAN component as a condition. WHAT IS REFUSED, each by name
 * (BUGS.md A2): see the Limit of each rule.
 *
 * THE INSTRUCTION WORDS. The one-bit instructions are written as ".word": nd100-as takes
 * no bit number but 0 for them ("bset one 15 dt" is "bit number out of bounds", tried
 * 2026-10-13). Three shifts are written as ".word" too: PLANC-100 F writes them with a
 * seventh bit in the count where nd100-as and the rest of PLANC-100 F's own code write
 * six - SAD ZIN SHR 4 is 156774B (nd100-as: 156674B), SHD ZIN SHR 14 is 156364B
 * (156264B), and the SHA ZIN SHR 17 behind EXR is 156561B where the same instruction
 * behind a component is 156461B (PKM7 547 against PKM3 533). This file writes the words
 * the real compiler wrote, each in the one place it wrote it, and relies on nothing else
 * (the same ground as WORD_SAD_SHR_16 in emit100.c, BUGS.md nd100 D5).
 *
 * THE REGISTER MEMORY (emit100_regs.inc). Every line here goes through insn() and ref(),
 * which forget A, T, the STZ memory and "X holds FREES" at every instruction they do not
 * know - and they know none of the new ones (SAD, SHD, STT, EXR, RADD .. DX, BLDA, the
 * ".word" lines). So after anything this file writes nothing is believed about A or T
 * beyond what regs_insn already says truly about LDA, LDT, SHA and STA. That is also
 * what PLANC-100 F does where it was measured: "f =: vc.c4 ; f =: g" loads f again
 * behind the store (PKO1 570-576), and a component is loaded again for every use (PKM1
 * 542-543: STA ,X 0 ; LDA ,X 0).
 * The memory of what X holds (emit100_rec.inc, rec_x_holds; emit100_idx.inc) reads
 * every line written and asks rec_keeps_x about it; pk_keeps_x below adds the new
 * instructions that cannot change X, and pk_may_change says what the new store
 * instruction STT stores into. Both state what the machine does, not what a probe
 * needed.
 */

/* The words PLANC-100 F writes (octal as its listing prints them). A one-bit instruction
 * is the base + 8 * the bit number (0 is the lowest bit of the register) + the register:
 * BSET ONE 170 DT is 174376B, BSET ZRO 70 DT 174076B, BSTA 70 DT 176276B, BSKP ONE 170
 * DA 175375B, BSKP ZRO 70 DA 175075B, BSTA 170 DA 176375B, BSET ZRO 170 DA 174175B (PKM3
 * 505, 510, 515; PKM4 524, 546; PKM6 673, 675). */
#define PK_BSET_ZRO         0174000
#define PK_BSET_ONE         0174200
#define PK_BSKP_ZRO         0175000
#define PK_BSKP_ONE         0175200
#define PK_BSTA             0176200
#define PK_REG_A            5
#define PK_REG_T            6
#define PK_SAD_ZIN_SHR_4    0156774 /* PKM6 505 */
#define PK_SHD_ZIN_SHR_12   0156364 /* PKM6 510: "SHD ZIN SHR 14" */
#define PK_SHA_ZIN_SHR_15_X 0156561 /* PKM7 547: "SHA ZIN SHR 17" behind EXR */
#define PK_SHA_0            0154400 /* PKM7 675: the word "SHA 0" */

static void pk_word(emitter *em, unsigned w)
{
    insn(em, ".word 0%o", w & 0xffffu);
}

/*
 * RULE: X is not changed by SAD, by STT, by BLDA 0 DA, nor by a one-bit instruction on A
 * or T written as ".word".
 * WHY: rec_x_holds and idx_x_holds read every line since X was loaded and give X up at
 * one rec_keeps_x does not name. PLANC-100 F keeps X over all of these: "5 =: va.a2 ; n
 * =: va.a5 ; -3 =: va.a3 ..." has ONE LDX * for seven statements (tests/oracle100 PKM1
 * 502-557), "TRUE =: va.a1 ; FALSE =: va.a4" one for both (PKM3 503-511).
 * EVIDENCE of the machine's own truth (ND-100 Reference Manual ND-06.014.2A, the
 * instruction descriptions): SAD shifts the double register A,D; STT stores T; BLDA
 * loads the one-bit register K; BSET, BSTA and BSKP name ONE register in their low three
 * bits, and X is 7 there - a word with 5 (A) or 6 (T) cannot change X.
 * LIMIT: only ".word" lines in the range of the one-bit instructions (174000B to
 * 177777B) whose register is not X, and the shift words 154000B to 157777B (SHT, SHD,
 * SHA, SAD: none shifts X). EXR and the RADD into X this file writes are NOT here: they
 * change X or run a word this function cannot see.
 */
static int pk_keeps_x(const char *op)
{
    unsigned w;
    if (starts(op, "sad ") || starts(op, "stt ") || starts(op, "blda 0 da"))
    {
        return 1;
    }
    if (!starts(op, ".word 0") || sscanf(op + 6, "%o", &w) != 1)
    {
        return 0;
    }
    if (w >= 0154000u && w <= 0157777u)
    {
        return 1;
    }
    return w >= 0174000u && w <= 0177777u && (w & 7u) != 7u;
}

/*
 * RULE: a list of address words is not written between BSKP and the jump behind it.
 * WHY: the jump is what the skip skips. pool_group (emit100_regs.inc, P5) keeps "skp"
 * and its jump together by the text of the line; BSKP is written here as ".word".
 * EVIDENCE: tests/oracle100 PKM5 - "IF vb.a4 THEN" where a list was due: LDA ,X 0 ; JMP *
 * 17 (round the list) ; the list ; BSKP ONE 70 DA ; JMP * 14 (listing 772-773, 1012-1013).
 * The list stands in FRONT of the skip, not between the skip and its jump.
 * LIMIT: the words 175000B to 175777B, which are BSKP with any condition and register.
 */
static int pk_is_skip(const char *op)
{
    unsigned w;
    return starts(op, ".word 0") && sscanf(op + 6, "%o", &w) == 1 && w >= 0175000u && w <= 0175777u;
}

/*
 * RULE: "STT" is a store. -1: `op` is no STT. Else 1 if the line may store into the
 * one-word place v, 0 if it cannot. `index`: asked by emit100_idx.inc (X holds the
 * data-element v as an index) - there a store through X plus a number or through an
 * address counts as "may", exactly as that file takes STA ,X k and STA I ,B d.
 * WHY: rec_may_change and idx_may_change know the stores by their text and STT was
 * never written before this file; without this line a bit stored through T would look
 * like no store at all.
 * LIMIT, as rec_may_change says for STA: "STT ,X k" is a store through X itself, into
 * a component of the record X points at, and does not change the pointer X was loaded
 * from (PKM5 613-634: "2 =: pp.a2 ; TRUE =: pp.a4 ; -4 =: pp.a3" has one LDX I pp); "STT
 * I ,B d" stores through the address in the frame word d, which is v itself or
 * something else; "STT ,B d" stores into the frame word d.
 */
static int pk_may_change(const emitter *em, const char *op, const ir_var *v, int index)
{
    if (!starts(op, "stt "))
    {
        return -1;
    }
    if (starts(op, "stt ,x "))
    {
        return index;
    }
    if (starts(op, "stt i ,b "))
    {
        return index ? 1 : frame_var(em, text_int(op + 9)) != v;
    }
    if (starts(op, "stt ,b "))
    {
        return frame_var(em, text_int(op + 7)) == v;
    }
    return 1;
}

/* For has_store() of emit100.c: reading a bit stores nothing; what its address or its
 * index is made of may. */
static int pk_has_store(const ir_expr *e)
{
    if (e->kind == IRX_BITFIELD)
    {
        return e->a != NULL && e->a->kind == IRX_AT ? rec_addr_has_store(e->a->a) : 0;
    }
    return has_store(e->b && e->b->kind == IRX_WIDEN ? e->b->a : e->b);
}

/* 1 if a call or a store stands anywhere in e. (has_store of emit100.c is no help here:
 * it does not count a call, and it calls a relation "not plain arithmetic".) */
static int pk_has_effect(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    if (e->kind == IRX_CALL || e->kind == IRX_STORE || e->kind == IRX_CHANGE)
    {
        return 1;
    }
    return pk_has_effect(e->a) || pk_has_effect(e->b);
}

/*
 * RULE: behind "TRUE =: a component of one bit" A is known to hold TRUE, and the next
 * TRUE that is needed in A is not loaded.
 * WHY, each measured (tests/oracle100 PKO3, PKM3, PKN6):
 *   - "TRUE =: va.a1 ; TRUE =: va.a4" is SAA 1 ; LDX * ; LDT ,X 0 ; BSET ONE 170 DT ; STT ,X
 *     0 ; BLDA 0 DA ; LDT ,X 0 ; BSTA 70 DT ; STT ,X 0 (PKO3 503-513; PKN6 506-516): the
 *     second TRUE has no SAA 1, and because its value is "in A" it goes the way of any
 *     value (BLDA, BSTA) and not BSET ONE;
 *   - "TRUE =: vb.a1 ; TRUE =: f" is ... STT ,X 0 ; STA I f (PKO3 514-521; PKM3 502-512,
 *     over a FALSE stored in between);
 *   - "TRUE =: vb.a4 ; FALSE =: va.a1 ; TRUE =: va.a4" is ... LDX * ; LDT ,X 0 ; BSET ZRO
 *     170 DT ; STT ,X 0 ; BLDA 0 DA ... (PKO3 531-545): kept over a FALSE store and LDX;
 *   - it is TRUE that is remembered, not the number 1: "TRUE =: va.a1 ; 1 =: n" has a
 *     second SAA 1 (PKO3 522-530), and "TRUE =: f ; TRUE =: va.a1" too (A is then known
 *     to hold f, PKO3 521-522);
 *   - behind the BLDA way A is NOT known to hold TRUE: "TRUE =: va.a1 ; TRUE =: va.a4 ;
 *     TRUE =: vb.a1" has SAA 1 for the third (PKO3 514).
 * HOW: nothing is kept in step. pk_true_item is the line "saa 1" that pk_field_store
 * wrote for a TRUE; A holds TRUE as long as every line written since is one that cannot
 * change A and that PLANC-100 F was seen to keep it over: LDX (of a record or a
 * pointer), LDT of the pack word, BSET on T, STT. Anything else - a label, a jump, a
 * store of A (A is then that data-element), BLDA (the measured end of it) - and it is
 * not known. A holds the word 1 whenever this says so: the lines named change X and T
 * only (ND-06.014.2A).
 * LIMIT: only a TRUE that is a BOOLEAN constant, set only by a store into a component of
 * one bit. Not measured and not used: TRUE stored into an element of a row of bits
 * behind it (pk_elem_store always writes SAA 1), TRUE as an argument or a RETURN value
 * behind it (eval's constant is not loaded there either: A holds the same word).
 */
static size_t pk_true_item;
static const ir_routine *pk_true_rt;

static int pk_a_is_true(const emitter *em, const ir_expr *e)
{
    size_t i;
    unsigned w;
    if (e == NULL || e->kind != IRX_CONST || !e->is_bool || e->size != 2 || (int16_t)e->value != 1)
    {
        return 0;
    }
    if (pk_true_rt == NULL || pk_true_rt != em->rt || pk_true_item >= em->nitems ||
        em->items[pk_true_item].kind != IT_INSN || strcmp(em->items[pk_true_item].op, "saa 1") != 0)
    {
        return 0;
    }
    for (i = pk_true_item + 1; i < em->nitems; i++)
    {
        const item *it = &em->items[i];
        if (it->kind == IT_BREAK)
        {
            continue;
        }
        if (it->kind == IT_REF && (strcmp(it->op, "ldx") == 0 || strcmp(it->op, "ldx i") == 0))
        {
            continue;
        }
        if (it->kind != IT_INSN)
        {
            return 0;
        }
        if (starts(it->op, "ldt ") || starts(it->op, "stt ") || starts(it->op, "ldx ,b "))
        {
            continue;
        }
        if (starts(it->op, ".word 0") && sscanf(it->op + 6, "%o", &w) == 1 && w >= 0174000u &&
            w <= 0174377u && (w & 7u) == PK_REG_T)
        {
            continue; /* BSET ZRO / BSET ONE on T */
        }
        return 0;
    }
    return 1;
}

/* ---- the pack word of a component ------------------------------------------------------ */

typedef struct
{
    int local; /* a word of the stack element (a record declared in the routine) */
    int d;     /* its B displacement */
    comp c;    /* else: the one-word component of emit100_rec.inc */
    int top;   /* the top bit of the component, 15 = the top bit of the word */
    int low;   /* its lowest bit */
    int width;
} pk_field;

/* Fills `p` for the component e (IRX_BITFIELD). Returns 0 and refuses what is not built. */
static int pk_field_of(emitter *em, const ir_expr *e, pk_field *p)
{
    memset(p, 0, sizeof *p);
    p->low = (int)e->value;
    p->width = (int)e->lo;
    p->top = p->low + p->width - 1;
    if (e->size != 2 || e->a == NULL || e->a->size != 2 || p->width < 1 || p->top > 15 ||
        p->low < 0)
    {
        refuse(em, "a component of some bits that does not lie in one 16-bit pack word");
        return 0;
    }
    if (is_local(em, e->a))
    {
        p->local = 1;
        p->d = frame_at(em, e->a->value);
        return em->why == NULL;
    }
    if (!rec_comp(em, e->a, &p->c, 0) || p->c.kind == RC_WORKED)
    {
        /* an element of an array of records, the record a routine gave back, a record
         * inside a record of the stack element: PLANC-100 F works the address out
         * first - none of them was measured with a component of some bits */
        refuse(em, "a component of some bits in a record whose address has to be worked "
                   "out (an array of records, a record a routine returns): not measured "
                   "(BUGS.md A2)");
        return 0;
    }
    return 1;
}

/* X := the address of the record, when the pack word is reached through X and X is not
 * known to hold it (rec_x). Nothing for a word of the stack element and for the first
 * word behind a record parameter, which PLANC-100 F takes "I ,B d" without X (PKM5
 * 503-505: LDA ,B -171 ; SAD SHR 3 ; LDA I ,B -172). */
static void pk_x(emitter *em, const pk_field *p)
{
    if (!p->local && !(p->c.kind == RC_FPTR && p->c.k == 0))
    {
        rec_x(em, &p->c);
    }
}

/* "op" (lda, sta, ldt, stt) on the pack word. */
static void pk_op(emitter *em, const char *op, const pk_field *p)
{
    if (p->local)
    {
        insn(em, "%s ,b %d", op, p->d);
    }
    else
    {
        rec_op(em, op, &p->c);
    }
}

/*
 * A COMPONENT OF SOME BITS READ (DP 3.2)
 *
 * Rule: the pack word into A; shifted left until the component's top bit is bit 15
 *   (nothing when it is there); shifted right by 16 - width, with zeros ("SHA ZIN SHR")
 *   or, for a component read with its sign, with the sign ("SHA SHR").
 * Why: that is the code PLANC-100 F writes; the ND-100 has no instruction that takes a
 *   field out of a word.
 * Evidence (va: BOOLEAN a1, (0:7) a2, (-8:7) a3, BOOLEAN a4, (0:15) a5, (0:7) a6):
 *     va.a2 =: n     LDA ,X 0 ; SHA 1 ; SHA ZIN SHR 15            (PKM2 534-537)
 *     va.a3 =: n     LDA ,X 0 ; SHA 4 ; SHA SHR 14                (PKM2 555-560)
 *     va.a6 =: n     LDA ,X 0 ; SHA 15 ; SHA ZIN SHR 15           (PKM2 617-622)
 *     va.a1 =: f     LDA ,X 0 ; SHA ZIN SHR 17    a BOOLEAN the same  (PKM3 532-534)
 *     va.a4 =: f     LDA ,X 0 ; SHA 10 ; SHA ZIN SHR 17           (PKM3 535-540)
 *     vc.c6 =: n     LDA ,X 2 ; SHA SHR 10     INTEGER1 in the top byte (PKN5 707-710)
 *     vc.c1 =: n     LDA ,X 0 ; SHA ZIN SHR 10   8 bits on a byte: shifts, not LBYT
 *                                                                 (PKN5 571-572)
 *     r.a2 (r a record parameter)   LDA I ,B -172 ; SHA 1 ; SHA ZIN SHR 15   (PKM5 465-467)
 *     lr.a2 (lr declared in the routine)   LDA ,B -170 ; SHA 1 ; ...      (PKM5 546-550)
 *   The word is loaded for every read, also straight behind a store into it (PKM1
 *   542-543) and when A holds it (PKM4 637-642: two LDA ,X 0 for "va.a1 AND va.a4").
 * Limit: what pk_field_of takes.
 */
static void pk_field_load(emitter *em, const ir_expr *e)
{
    pk_field p;
    if (!pk_field_of(em, e, &p))
    {
        return;
    }
    pk_op(em, "lda", &p);
    if (p.top != 15)
    {
        insn(em, "sha %d", 15 - p.top);
    }
    insn(em, e->hi ? "sha -%d" : "sha zin -%d", 16 - p.width);
}

/*
 * A VALUE STORED INTO A COMPONENT OF SOME BITS (DP 3.3)
 *
 * Rule, more than one bit wide: the value in A; X := the record if it is not there;
 *   SAD SHR width (the low `width` bits of the value go to the top of D); A := the pack
 *   word; SHA ROT until the component's top bit is bit 15 (nothing when it is there);
 *   SAD width (the old bits fall out of A, the new ones come in from D at the bottom);
 *   SHA ROT by the number of the component's lowest bit (nothing for 0); the word is
 *   stored. The three counts add up to 16, so every other bit is back in its place.
 *   The constant 0: no value and no SAD SHR, and "SHA width" (zeros come in) in place of
 *   SAD width.
 * Rule, 8 bits that are one byte of the word, any value but the constant 0: a byte store.
 *   T := the address of the record (COPY SX DT behind the X of the record; LDT ,B d for
 *   a record parameter), X := the number of the byte counted from the start of the
 *   record, SBYT. X is then no longer the record, and the next component loads it again.
 * Rule, ONE bit: the constant 1 (TRUE): SAA 1 ; T := the pack word ; BSET ONE bit DT ;
 *   STT. The constant 0 (FALSE): T := the word ; BSET ZRO bit DT ; STT - nothing is
 *   loaded into A. Anything else: the value in A ; X := the record ; BLDA 0 DA (the
 *   lowest bit of the value into K) ; T := the word ; BSTA bit DT ; STT.
 * Why: that is the code PLANC-100 F writes.
 * Evidence:
 *     5 =: va.a2     SAA 5 ; LDX * ; SAD SHR 3 ; LDA ,X 0 ; SHA ROT 1 ; SAD 3 ; SHA ROT 14 ;
 *                    STA ,X 0                                     (PKM1 501-510)
 *     n =: va.a6     LDA I n ; SAD SHR 3 ; LDA ,X 0 ; SHA ROT 15 ; SAD 3 ; STA ,X 0
 *                                                                 (PKM1 527-534)
 *     4000 =: vc.c3  LDA * ; LDX * ; SAD SHR 14 ; LDA ,X 1 ; SAD 14 ; SHA ROT 4 ; STA ,X 1
 *                    (12 bits from the top of the word)           (PKN5 521-527)
 *     0 =: va.a2     LDA ,X 0 ; SHA ROT 1 ; SHA 3 ; SHA ROT 14 ; STA ,X 0   (PKM1 543-547)
 *     0 =: vc.c1     LDX * ; LDA ,X 0 ; SHA 10 ; SHA ROT 10 ; STA ,X 0   8 bits on a byte
 *                    with the constant 0: the shifts, not SBYT    (PKO1 656-662)
 *     v =: r.a2      LDA ,B v ; SAD SHR 3 ; LDA I ,B -172 ; SHA ROT 1 ; SAD 3 ; SHA ROT 14 ;
 *                    STA I ,B -172      r a record parameter      (PKM5 503-511)
 *     v =: r.c3      LDA ,B v ; LDX ,B -172 ; SAD SHR 14 ; LDA ,X 1 ; ... its second word
 *                                                                 (PKO1 471-477)
 *     v =: lr.a2     LDA ,B v ; SAD SHR 3 ; LDA ,B -170 ; ... ; STA ,B -170   (PKM5 524-532)
 *     1 =: vc.c1     SAA 1 ; LDX * ; COPY SX DT ; SAX 0 ; SBYT    (PKN5 507-513)
 *     n =: vc.c7     LDA I n ; LDX * ; COPY SX DT ; SAX 5 ; SBYT  the low byte of the
 *                    third word                                   (PKN5 546-552)
 *     7 =: pp.c2     SAA 7 ; LDX I pp ; COPY SX DT ; SAX 1 ; SBYT (PKO1 674-700)
 *     v =: r.c2      LDA ,B v ; LDT ,B -172 ; SAX 1 ; SBYT        (PKO1 500-503)
 *     TRUE =: va.a1  SAA 1 ; LDX * ; LDT ,X 0 ; BSET ONE 170 DT ; STT ,X 0   (PKM3 502-506)
 *     FALSE =: va.a4 LDT ,X 0 ; BSET ZRO 70 DT ; STT ,X 0         (PKM3 507-511)
 *     f =: va.a4     BLDA 0 DA ; LDT ,X 0 ; BSTA 70 DT ; STT ,X 0   (f is in A; PKM3 513-516)
 *     f =: vc.c4     LDX * ; BLDA 0 DA ; LDT ,X 1 ; BSTA 30 DT ; STT ,X 1   X is loaded in
 *                    front of BLDA                                (PKO1 570-574)
 *     n > 3 =: va.a1 the relation as a value (SAA 1 / SAA 0) ; BLDA 0 DA ; LDT ,X 0 ; BSTA
 *                    170 DT ; STT ,X 0                            (PKM3 517-531)
 *     1 =: vc.c5     SAA 1 ; LDX * ; LDT ,X 1 ; BSET ONE 20 DT ; STT ,X 1   a RANGE (0:1)
 *                    is stored like a BOOLEAN                     (PKO1 603-607)
 *     -1 =: vc.c6    SAA -1 ; LDX * ; BLDA 0 DA ; LDT ,X 1 ; BSTA 10 DT ; STT ,X 1   another
 *                    constant goes the long way                   (PKO1 630-635)
 *     TRUE =: r.a4   SAA 1 ; LDT I ,B -172 ; BSET ONE 70 DT ; STT I ,B -172   (PKM5 512-515)
 *     TRUE =: lr.a1  SAA 1 ; LDT ,B -170 ; BSET ONE 170 DT ; STT ,B -170      (PKM5 533-536)
 * Limit:
 *   - the store must be a statement (pk_statement): what A holds behind it is the pack
 *     word or the value, and what PLANC-100 F does with a store used as a value was not
 *     measured;
 *   - a call in the value: not measured, refused;
 *   - the byte store into a record declared in the routine: COPY SB DT ; AAT d ; SAX
 *     0 or 1 ; SBYT, d the word's displacement (PKR1 462-524, three words; PKP1 575-601);
 *   - a TRUE that A is known to hold is not loaded and goes the way of "anything
 *     else": pk_a_is_true above.
 */
static void pk_field_store(emitter *em, const ir_expr *st)
{
    const ir_expr *e = st->b;
    const ir_expr *val = st->a;
    pk_field p;
    int32_t v = 0;
    int is_c = is_const(val, &v);

    if (!pk_field_of(em, e, &p))
    {
        return;
    }
    if (pk_has_effect(val))
    {
        refuse(em, "a call or a store in the value stored into a component of some bits: "
                   "not measured (BUGS.md A2)");
        return;
    }
    if (p.width == 1)
    {
        if (is_c && (int16_t)v == 1 && !pk_a_is_true(em, val))
        {
            insn(em, "saa 1");
            if (val->is_bool)
            { /* pk_a_is_true: A holds TRUE from here on */
                pk_true_item = em->nitems - 1;
                pk_true_rt = em->rt;
            }
            pk_x(em, &p);
            pk_op(em, "ldt", &p);
            pk_word(em, PK_BSET_ONE + (8u * (unsigned)p.low) + PK_REG_T);
        }
        else if (is_c && (int16_t)v == 0)
        {
            pk_op(em, "ldt", &p);
            pk_word(em, PK_BSET_ZRO + (8u * (unsigned)p.low) + PK_REG_T);
        }
        else
        {
            eval(em, val); /* nothing for a TRUE that A holds: pk_a_is_true */
            if (em->why)
            {
                return;
            }
            pk_x(em, &p);
            insn(em, "blda 0 da");
            pk_op(em, "ldt", &p);
            pk_word(em, PK_BSTA + (8u * (unsigned)p.low) + PK_REG_T);
        }
        pk_op(em, "stt", &p);
        return;
    }
    if (is_c && (int16_t)v == 0)
    {
        pk_op(em, "lda", &p);
        if (p.top != 15)
        {
            insn(em, "sha rot %d", 15 - p.top);
        }
        insn(em, "sha %d", p.width);
        if (p.low != 0)
        {
            insn(em, "sha rot %d", p.low);
        }
        pk_op(em, "sta", &p);
        return;
    }
    eval(em, val);
    if (em->why)
    {
        return;
    }
    if (p.width == 8 && p.low % 8 == 0)
    {
        int byte;
        if (p.local)
        {
            /* RULE: T := B plus the displacement of the word the byte lies in, X := 0 for
             * the high byte, 1 for the low one, SBYT.
             * WHY: "v =: lr.b1" .. "v + 5 =: lr.b6" over three words of a record of the
             * stack element: COPY SB DT ; AAT -167 ; SAX 0 ; SBYT, then AAT -167 ; SAX 1,
             * AAT -166 ; SAX 0, ... AAT -165 ; SAX 1 (tests/oracle100 PKR1, code
             * 462-524); PKP1 575-601 the same for the first word.
             * LIMIT: AAT takes a displacement of 8 bits; a word of the stack element is
             * reached ",B d", so d always fits. */
            insn(em, "copy sb dt");
            insn(em, "aat %d", p.d);
            insn(em, "sax %d", p.low == 0);
            insn(em, "sbyt");
            return;
        }
        byte = (2 * p.c.k) + (p.low == 0);
        if (byte > 127)
        {
            refuse(em, "a component of 8 bits more than 127 bytes into a RECORD PACKED");
            return;
        }
        if (p.c.kind == RC_FPTR)
        {
            insn(em, "ldt ,b %d", p.c.d);
        }
        else
        {
            rec_x(em, &p.c);
            insn(em, "copy sx dt");
        }
        insn(em, "sax %d", byte);
        insn(em, "sbyt");
        return;
    }
    pk_x(em, &p);
    insn(em, "sad -%d", p.width);
    pk_op(em, "lda", &p);
    if (p.top != 15)
    {
        insn(em, "sha rot %d", 15 - p.top);
    }
    insn(em, "sad %d", p.width);
    if (p.low != 0)
    {
        insn(em, "sha rot %d", p.low);
    }
    pk_op(em, "sta", &p);
}

/*
 * A BOOLEAN COMPONENT AS A CONDITION (DP 3.4)
 *
 * Rule: the pack word into A, a skip on the bit, the jump. "Jump when it does not hold":
 *   BSKP ONE bit DA (skip the jump when the bit is 1); "jump when it holds": BSKP ZRO.
 *   A jump of more than 127 words is the same skip and JMP I through a word of a list.
 * Why: PLANC-100 F writes no value for the bit here (as a VALUE it shifts, pk_field_load).
 * Evidence:
 *     IF va.a1 THEN         LDA ,X 0 ; BSKP ONE 170 DA ; JMP past       (PKM4 523-525)
 *     IF NOT va.a4 THEN     LDA ,X 0 ; BSKP ZRO 70 DA ; JMP past        (PKM4 545-547)
 *     IF va.a1 AND va.a4    LDA ,X 0 ; BSKP ONE 170 DA ; JMP else ; LDA ,X 0 ; BSKP ONE 70
 *                           DA ; JMP else        the word is loaded twice  (PKM4 637-644)
 *     IF pp.a4 THEN         LDX I pp ; LDA ,X 0 ; BSKP ONE 70 DA ; JMP  (PKM5 676-701)
 *     IF lr.a1 THEN         LDA ,B -170 ; BSKP ONE 170 DA ; JMP         (PKM5 557-561)
 *     the long jump         LDA ,X 0 ; BSKP ONE 170 DA ; JMP I *        (PKN6 555-560);
 *                           LDA ,X 0 ; BSKP ZRO 70 DA ; JMP I *         (PKN6 1023-1026)
 * Limit: a component that is a BOOLEAN of one bit. Every other component in a condition
 *   stands in a relation and is read as a value ("IF va.a2 = 5": LDA ,X 0 ; SHA 1 ; SHA
 *   ZIN SHR 15 ; SAT 5 ; SKP DA EQL ST, PKM4 567-573; "IF va.a3 < 0": ... SHA SHR 14 ; JAP,
 *   PKM4 614-617).
 *
 * AN ELEMENT OF A ROW OF BITS AS A CONDITION: its value (pk_elem_load) and the jump on
 *   A of any BOOLEAN place - "IF pa(3) THEN" is ... EXR ST ; SHA ZIN SHR 17 ; JAZ (PKM7
 *   643-655), "IF NOT pa(4)" ... JAF (PKM7 747-761).
 */
static int pk_cond(emitter *em, const ir_expr *e, int l, int when)
{
    pk_field p;
    if (e->kind == IRX_BITELEM)
    {
        eval(em, e);
        if (em->why)
        {
            return 1;
        }
        /* the skip on A and its jump, which pool_shorten makes JAZ / JAF when the jump
         * is short: the lines of cond_bool (emit100_data.inc) for a BOOLEAN place */
        insn(em, "%s", when ? "skp da eql" : "skp da ueq");
        jump(em, l);
        set_last_jax(em, when ? "jaf" : "jaz");
        return 1;
    }
    if (e->kind != IRX_BITFIELD)
    {
        return 0;
    }
    if (!e->is_bool || e->lo != 1)
    {
        refuse(em, "a component of some bits that is no BOOLEAN, as a condition");
        return 1;
    }
    if (!pk_field_of(em, e, &p))
    {
        return 1;
    }
    pk_op(em, "lda", &p);
    pk_word(em, (when ? PK_BSKP_ZRO : PK_BSKP_ONE) + (8u * (unsigned)p.low) + PK_REG_A);
    jump(em, l);
    return 1;
}

/* ---- an element of a row of bits ------------------------------------------------------ */

typedef struct
{
    const ir_expr *idx; /* the index as a 16-bit value */
    int through_frame;  /* a parameter: the address word is ",B d" */
    int d;
    int word; /* else: the word of a list with the address for index 0 */
    int rec_words; /* a row inside a record of the module: `word` holds the address of the
                    * record, and the row's word of index 0 lies these words further */
} pk_elem;

/* Which way the index goes into A (pk_index). */
enum
{
    PKI_PLAIN, /* a constant or a one-word place: loaded straight into A */
    PKI_X,     /* place + or - a constant: through X, then COPY SX DA */
    PKI_WORKED
}; /* anything else: worked out in A */

static int pk_index_kind(const emitter *em, const ir_expr *idx)
{
    int32_t v;
    if (is_const(idx, &v) || is_place(em, idx))
    {
        return PKI_PLAIN;
    }
    if ((idx->kind == IRX_ADD || idx->kind == IRX_SUB) && is_const(idx->b, &v) &&
        is_place(em, idx->a) && index_keeps_a(em, idx))
    {
        return PKI_X;
    }
    return PKI_WORKED;
}

/* Fills `el` for the element e (IRX_BITELEM). Returns 0 and refuses what is not built. */
static int pk_elem_of(emitter *em, const ir_expr *e, pk_elem *el)
{
    const ir_expr *base = e->a;

    memset(el, 0, sizeof *el);
    el->idx = index_16(e->b);
    if (el->idx == NULL || base == NULL || e->size != 2)
    {
        refuse(em, "an element of a BOOLEAN ARRAY PACKED whose index is not a 16-bit "
                   "value");
        return 0;
    }
    if (el->idx->kind == IRX_ELEM || el->idx->kind == IRX_BITELEM ||
        el->idx->kind == IRX_BITFIELD || el->idx->kind == IRX_AT || pk_has_effect(el->idx))
    {
        /* an index that needs X or a call on its way: where PLANC-100 F keeps what
         * waits meanwhile was not measured */
        refuse(em, "an element of a BOOLEAN ARRAY PACKED whose index is an array element, "
                   "a record component or a call: not measured (BUGS.md A2)");
        return 0;
    }
    if (base->kind == IRX_DESC && base->var == NULL)
    {
        el->through_frame = 1;
        el->d = frame_at(em, base->value);
        return em->why == NULL;
    }
    if (base->kind != IRX_VAR || base->var == NULL || base->value % 2 != 0)
    {
        refuse(em, "an element of this kind of BOOLEAN ARRAY PACKED (declared in a "
                   "routine: BUGS.md nd100 D13)");
        return 0;
    }
    if (base->shape == 1)
    {
        /* a row inside a record of the module (src/fe/lower.c, packed_field_bit_elem):
         * the word with the address of the record, then AAX (pk_address) - PLANC-100 F,
         * tests/oracle100 PKQ1 "v.i2(3)": LDX * (the word LR v, the same word for every
         * use) ; AAX 1. At the start of the record no AAX (PKQ7); an imported record
         * the same with a word REF V (PKQ8 with PKQ9, listing 1055) */
        if (base->value < 0)
        {
            refuse(em, "an element of a BOOLEAN ARRAY PACKED in a record, in front of the "
                       "record: not measured (BUGS.md A2)");
            return 0;
        }
        el->word = base_word(em, base->var, 0);
        el->rec_words = (int)(base->value / 2);
        return em->why == NULL;
    }
    el->word = base_word_eq(em, base->var, base->value, base->equiv);
    return em->why == NULL;
}

/*
 * THE INDEX OF AN ELEMENT OF A ROW OF BITS GOES INTO A (DP 3.5)
 *
 * Rule: a constant or a one-word place is loaded into A like any value (nothing when
 *   A is known to hold the place); "place + or - a constant" is worked out in X (LDX ;
 *   AAX) and copied, COPY SX DA; anything else is worked out in A.
 * Why: PLANC-100 F splits the index in A,D (pk_address); the forms of the index are
 *   those of an array index (emit100_data.inc, index_to_x) with A as the last stop.
 * Evidence:
 *     pa(3)        SAA 3                                          (PKM7 536)
 *     pa(200)      LDA * (a word with 200)                        (PKO2 566)
 *     pa(i)        LDA I i ; nothing behind "5 =: i"              (PKM7 564; PKO2 520-522)
 *     a(k)         LDA ,B -167      k a parameter                 (PKM8 466)
 *     pa(i + 2)    LDX I i ; AAX 2 ; COPY SX DA                   (PKM7 612-614)
 *     pa(i * 2)    LDA I i ; SHA 1                                (PKO2 601-602)
 * Limit: pk_elem_of refuses an index that is an array element, a record component or a
 *   call. `x_done`: the caller has put a PKI_X index into X already.
 */
static void pk_index(emitter *em, const pk_elem *el, int x_done)
{
    int32_t v;
    if (pk_index_kind(em, el->idx) == PKI_X)
    {
        if (!x_done)
        {
            index_to_x(em, el->idx);
        }
        insn(em, "copy sx da");
    }
    else if (is_const(el->idx, &v))
    {
        /* the front end hands a constant index over in four bytes; it is a 16-bit
         * number here, loaded as eval() loads a constant (PT 4) */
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
        eval(em, el->idx);
    }
}

/*
 * THE ADDRESS OF THE WORD AND THE NUMBER OF THE BIT (DP 3.5)
 *
 * Rule: with the index in A:
 *     SAD ZIN SHR 4       A := index / 16, the top four bits of D := index MOD 16
 *     LDX base            the address of the word element 0 lies in: "LDX *" a word of
 *                         a list for an array of the module, "LDX ,B d" the first word
 *                         of the descriptor of a parameter
 *     RADD SA DX          X := the address of the word of the element
 *     SHD ZIN SHR 14      D := index MOD 16
 *   and then, to store:   SHD 3 ; LDT * (the word "BSTA 170 DA" or "BSET ZRO 170 DA") ;
 *                         RSUB SD DT - T is that instruction for bit 15 - (index MOD 16)
 *                         of A, the element counted from the top of the word;
 *   to read:              LDT * (the word "SHA 0") ; RADD SD DT - T is "SHA (index MOD
 *                         16)", the shift that brings the element to the top bit.
 * Why: the ND-100 has no instruction that takes the number of a bit from a register, so
 *   PLANC-100 F makes the instruction and runs it with EXR ST. The word of the list is
 *   a NUMBER, and every use gets a word of its own (emit100_regs.inc, K_ONE): PKM6 has
 *   nine such words at 673 to 704 and 756 for nine statements.
 * Evidence: tests/oracle100 PKM6 502-516 ("TRUE =: pa(3)"), PKM7 536-547 ("pa(3) =: f"),
 *   PKM8 466-477 (a parameter: LDX ,B -172), PKM9 (the bytes printed: element i is bit i
 *   MOD 16 from the top of word i / 16, counted from the word of index 0).
 * Limit: the shift of the index is "ZIN", zeros from the left, so an index below 0
 *   gives a word far above the array - PLANC-100 F warns at the declaration of such an
 *   array ("NEGATIVE BOUND ILLEGAL", first run of PKM9) and so does not define it.
 */
static void pk_address_rest(emitter *em, const pk_elem *el, unsigned insn_word);

static void pk_address(emitter *em, const pk_elem *el, unsigned insn_word)
{
    pk_word(em, PK_SAD_ZIN_SHR_4);
    pk_address_rest(em, el, insn_word);
}

/* pk_address behind SAD ZIN SHR 4: what follows LDX base. Split out for pk_elem_copy,
 * which puts STX in between (tests/oracle100 PKR4 523). */
static void pk_address_rest(emitter *em, const pk_elem *el, unsigned insn_word)
{
    if (el->through_frame)
    {
        insn(em, "ldx ,b %d", el->d);
    }
    else
    {
        ref(em, "ldx", el->word);
        if (el->rec_words != 0)
        {
            /* a row inside a record: PKQ1 700-701, LDX * ; AAX 1 (pk_elem_of) */
            insn(em, "aax %d", el->rec_words);
        }
    }
    insn(em, "radd sa dx");
    pk_word(em, PK_SHD_ZIN_SHR_12);
    if (insn_word != PK_SHA_0)
    {
        insn(em, "shd 3");
    }
    ref(em, "ldt", constant_word(em, (int32_t)insn_word));
    insn(em, insn_word != PK_SHA_0 ? "rsub sd dt" : "radd sd dt");
}

/*
 * AN ELEMENT OF A ROW OF BITS READ (DP 3.6)
 *
 * Rule: the index into A (pk_index); the address and "SHA n" in T (pk_address); the
 *   word into A; EXR ST shifts the element to the top bit; SHA ZIN SHR 17 (156561B)
 *   leaves 1 or 0.
 * Evidence:
 *     pa(3) =: f     SAA 3 ; SAD ZIN SHR 4 ; LDX * ; RADD SA DX ; SHD ZIN SHR 14 ; LDT * ;
 *                    RADD SD DT ; LDA ,X 0 ; EXR ST ; SHA ZIN SHR 17 ; STA I f
 *                                                                 (PKM7 536-550)
 *     IF a(k)        LDA ,B -167 ; SAD ZIN SHR 4 ; LDX ,B -172 ; ...   (PKM8 466-500)
 * Limit: what pk_elem_of takes.
 */
static void pk_elem_load(emitter *em, const ir_expr *e)
{
    pk_elem el;
    if (!pk_elem_of(em, e, &el))
    {
        return;
    }
    pk_index(em, &el, 0);
    if (em->why)
    {
        return;
    }
    pk_address(em, &el, PK_SHA_0);
    insn(em, "lda ,x 0");
    insn(em, "exr st");
    pk_word(em, PK_SHA_ZIN_SHR_15_X);
}

/* 1 if the value is "plain": made of constants, one-word places and the operators that
 * need neither X nor a call - what a relation such as "i > 4" is. */
static int pk_plain(const emitter *em, const ir_expr *e)
{
    if (e == NULL)
    {
        return 1;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        return 1;
    case IRX_VAR:
    case IRX_LOCAL:
        return is_place(em, e);
    case IRX_REL:
        /* RULE: a relation of a 32-bit or REAL data-element of the module and a constant
         * is plain as well: the relation as a value (SAA 1 / SAA 0, bool_value) is worked
         * out first, then BLDA 0 DA ; STA ,B t and the index, as for "n > 3".
         * WHY: PLANC-100 F, tests/oracle100 PKQ4 "l > 3 =: pa(n)" (INTEGER4 l, listing
         * 755-1004) and PKQ5 "r > 1.0 =: pa(n)" (REAL r, listing 746-771); with an index
         * through X ("pa(n + 1)") the same as PKO2: PKQ4 1005-1036, PKQ5 772-1017.
         * LIMIT: only that place against a constant was measured. */
        if (e->a != NULL && e->a->kind == IRX_VAR && e->a->var != NULL &&
            !e->a->var->external && e->a->size > 2 && e->a->value == 0 && e->b != NULL &&
            e->b->kind == IRX_CONST)
        {
            return 1;
        }
        return pk_plain(em, e->a) && pk_plain(em, e->b);
    case IRX_AND:
    case IRX_OR:
    case IRX_BNOT:
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_NEG:
        return pk_plain(em, e->a) && pk_plain(em, e->b);
    default:
        return 0;
    }
}

/*
 * A VALUE STORED INTO AN ELEMENT OF A ROW OF BITS (DP 3.7)
 *
 * Rule: the value goes into the one-bit register K (BLDA 0 DA: the lowest bit of A),
 *   the index into A, and the instruction run by EXR ST is "BSTA bit DA", which puts K
 *   into the word in A; the word is stored. The constant FALSE loads nothing and runs
 *   "BSET ZRO bit DA". The constant TRUE is always SAA 1 ; BLDA 0 DA.
 * The order of value and index, each as measured:
 *     the value            the index     the code
 *     TRUE                 plain         SAA 1 ; BLDA 0 DA ; the index        (PKM6 502-504)
 *     TRUE                 through X     the index in X ; SAA 1 ; BLDA 0 DA ; COPY SX DA
 *                                                                             (PKP1 506-512)
 *     TRUE                 worked out    the index ; STA ,B t ; SAA 1 ; BLDA 0 DA ; LDA ,B t
 *                                                                             (PKM6 662-667)
 *     FALSE                any           the index                  (PKM6 534; PKM8 530-532;
 *                                                                    PKO2 633-635)
 *     a place              plain         the place ; BLDA 0 DA ; the index    (PKM6 620-621)
 *     a place              through X     the index in X ; the place ; BLDA 0 DA ; COPY SX
 *                                        DA                                   (PKO2 615-620)
 *     a place              worked out    the index ; STA ,B t ; the place ; BLDA 0 DA ; LDA
 *                                        ,B t                                 (PKO2 647-654)
 *     worked out (plain)   a place       the value ; BLDA 0 DA ; STA ,B t ; the index
 *                                                                             (PKO2 726-737)
 *     worked out (plain)   through X     the value ; the index in X ; BLDA 0 DA ; STA ,B t ;
 *                                        COPY SX DA                           (PKM6 634-647)
 *   then pk_address, LDA ,X 0 ; EXR ST ; STA ,X 0.
 *   ("STA ,B t" behind BLDA is a word of the stack element that is written and never
 *   read: PLANC-100 F saves the value it worked out before it takes A for the index.)
 * Why: that is the code PLANC-100 F writes.
 *     a relation           constant      the value ; BLDA 0 DA ; STA ,B t ; the index
 *                                                                             (PKR5 503-527)
 *     a relation           worked out    the value ; STA ,B t ; the index ; STA ,B t2 ;
 *                                        LDA ,B t ; BLDA 0 DA ; LDA ,B t2     (PKR5 556-605)
 *     an element (index i) through X     pk_elem_copy                         (PKR4)
 * Limit, each refused by name (BUGS.md A21):
 *   - another value that is worked out with a constant index or an index that is worked
 *     out: not measured;
 *   - an element with another index than in PKR4, an array element, a record component
 *     or a call as the value;
 *   - the store must be a statement (pk_statement).
 */
/*
 * AN ELEMENT STORED INTO AN ELEMENT WITH THE INDEX THROUGH X (DP 3.9)
 *
 * Rule: the index of the element stored into goes into X (LDX ; AAX); the index of the
 *   element read into A and SAD ZIN SHR 4; X is saved in a word t of the stack element
 *   (STX ,B t) in front of the LDX that takes it; the rest of the read; BLDA 0 DA ; STA
 *   ,B t+1 (written, never read); LDA ,B t, and the store as for an index in A.
 * Why: that is the code PLANC-100 F writes.
 * Evidence:
 *     pa(i) =: pa(i + 1)   LDX I i ; AAX 1 ; LDA I i ; SAD ZIN SHR 4 ; STX ,B -172 ; LDX *
 *                          ; RADD SA DX ; SHD ZIN SHR 14 ; LDT * ; RADD SD DT ; LDA ,X 0 ;
 *                          EXR ST ; SHA ZIN SHR 17 ; BLDA 0 DA ; STA ,B -171 ; LDA ,B -172
 *                          ; SAD ZIN SHR 4 ; LDX * ; ... ; EXR ST ; STA ,X 0
 *                                                               (PKR4 517-550)
 *     pa(i) =: pa(i - 2)   the same with AAX -2                 (PKR4 577-630)
 * Limit: the element read has a data-element as its index and lies in a row of the
 *   module, as in PKR4; others are refused by name (pk_elem_store). 1: done.
 */
static int pk_elem_copy(emitter *em, const pk_elem *el, const ir_expr *val)
{
    pk_elem ev;
    int32_t v;
    int t;
    int t2;

    if (val->kind != IRX_BITELEM || pk_index_kind(em, el->idx) != PKI_X)
    {
        return 0;
    }
    if (!pk_elem_of(em, val, &ev))
    {
        return 1;
    }
    if (ev.through_frame || ev.rec_words != 0 || is_const(ev.idx, &v) ||
        !is_place(em, ev.idx) || el->through_frame || el->rec_words != 0)
    {
        refuse(em, "an element stored into an element of a BOOLEAN ARRAY PACKED: only a "
                   "row of the module, the element read with a data-element as its index, "
                   "is measured (BUGS.md A21)");
        return 1;
    }
    index_to_x(em, el->idx);
    pk_index(em, &ev, 0);
    if (em->why)
    {
        return 1;
    }
    pk_word(em, PK_SAD_ZIN_SHR_4);
    t = temp_get(em);
    insn(em, "stx ,b %d", t);
    pk_address_rest(em, &ev, PK_SHA_0);
    insn(em, "lda ,x 0");
    insn(em, "exr st");
    pk_word(em, PK_SHA_ZIN_SHR_15_X);
    insn(em, "blda 0 da");
    t2 = temp_get(em);
    insn(em, "sta ,b %d", t2);
    insn(em, "lda ,b %d", t);
    temp_put(em);
    temp_put(em);
    return 1;
}

static void pk_elem_store(emitter *em, const ir_expr *st)
{
    const ir_expr *val = st->a;
    pk_elem el;
    int32_t v = 0;
    int is_c = is_const(val, &v);
    int kind;
    int t;
    unsigned run = PK_BSTA + (8u * 15u) + PK_REG_A; /* "BSTA 170 DA" */

    if (!pk_elem_of(em, st->b, &el))
    {
        return;
    }
    kind = pk_index_kind(em, el.idx);
    if (val->kind == IRX_BITELEM)
    {
        if (!pk_elem_copy(em, &el, val))
        {
            refuse(em, "an element stored into an element of a BOOLEAN ARRAY PACKED whose "
                       "index is not \"data-element + or - a constant\": not measured "
                       "(BUGS.md A21)");
        }
        if (em->why)
        {
            return;
        }
    }
    else if (is_c && (int16_t)v == 0)
    {
        pk_index(em, &el, 0);
        run = PK_BSET_ZRO + (8u * 15u) + PK_REG_A; /* "BSET ZRO 170 DA" */
    }
    else if ((is_c && (int16_t)v == 1) || is_place(em, val))
    {
        t = 0;
        if (kind == PKI_X)
        {
            /* RULE: what A is known to hold it still holds behind the index in X.
             * WHY: "pa(i * 2) =: f ; f =: pa(i + 1)" is ... STA I f ; LDX I i ; AAX 1 ; BLDA
             * 0 DA ; COPY SX DA (tests/oracle100 PKO2, listing 614-620): no LDA I f. The
             * register memory forgets A at "LDX I" and at AAX because it does not know
             * them (emit100_regs.inc); neither can change A (ND-06.014.2A: LDX loads X,
             * AAX adds to X).
             * LIMIT: only over the lines index_to_x writes for an index of the kind
             * PKI_X - LDX I * / LDX ,B d / COPY SA DX, then AAX - and only A. */
            const ir_var *a = em->a_var;
            index_to_x(em, el.idx);
            em->a_var = a;
        }
        else if (kind == PKI_WORKED)
        {
            eval(em, el.idx);
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
        }
        eval(em, val);
        insn(em, "blda 0 da");
        if (kind == PKI_WORKED)
        {
            insn(em, "lda ,b %d", t);
            temp_put(em);
        }
        else
        {
            pk_index(em, &el, 1);
        }
    }
    else if (!is_c && pk_plain(em, val) && kind != PKI_WORKED &&
             (!is_const(el.idx, &v) || val->kind == IRX_REL))
    {
        /* a constant index: "n > 3 =: pa(2)" is the relation ; BLDA 0 DA ; STA ,B -172 ;
         * SAA 2 ; ... (tests/oracle100 PKR5 503-527), measured for a relation only */
        eval(em, val);
        if (kind == PKI_X)
        {
            index_to_x(em, el.idx);
        }
        insn(em, "blda 0 da");
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        pk_index(em, &el, 1);
        temp_put(em);
    }
    else if (val->kind == IRX_REL && pk_plain(em, val) && kind == PKI_WORKED)
    {
        /* RULE: a relation stored into an element whose index is worked out: the relation,
         * STA ,B t ; the index, STA ,B t2 ; LDA ,B t ; BLDA 0 DA ; LDA ,B t2.
         * WHY: "n > 3 =: pa(i * 2)" is LDA I n ; SAT 3 ; SKP DT LST SA ; JMP ; SAA 1 ; JMP ;
         * SAA 0 ; STA ,B -172 ; LDA I i ; SHA 1 ; STA ,B -171 ; LDA ,B -172 ; BLDA 0 DA ;
         * LDA ,B -171 ; SAD ZIN SHR 4 ; ... (tests/oracle100 PKR5 556-605).
         * LIMIT: measured for a relation of a data-element and a constant only. */
        int t2;
        eval(em, val);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        eval(em, el.idx);
        t2 = temp_get(em);
        insn(em, "sta ,b %d", t2);
        insn(em, "lda ,b %d", t);
        insn(em, "blda 0 da");
        insn(em, "lda ,b %d", t2);
        temp_put(em);
        temp_put(em);
    }
    else
    {
        refuse(em, "this value stored into an element of a BOOLEAN ARRAY PACKED: only "
                   "TRUE, FALSE, a BOOLEAN data-element, or a relation with an index that "
                   "is a data-element (+ or - a constant) are measured (BUGS.md A2)");
        return;
    }
    if (em->why)
    {
        return;
    }
    pk_address(em, &el, run);
    insn(em, "lda ,x 0");
    insn(em, "exr st");
    insn(em, "sta ,x 0");
}

/*
 * A BIT AS AN OPERAND OF AND / OR AS A VALUE (DP 3.9)
 *
 * Rule, by the kinds of the two operands (f a BOOLEAN data-element of the module):
 *   a bit AND f       the bit's value ; AND I f (ORA I f)
 *   f AND a component the value of f ; X := the record ; STA ,B t ; the component's value ;
 *                     AND ,B t
 *   an element AND an element   the left value ; STA ,B t ; STA ,B t+1 ; the right value ;
 *                     AND ,B t   - the left side goes into two words of the stack element,
 *                     only the first is read
 * Why: that is the code PLANC-100 F writes.
 * Evidence:
 *     vc.c4 AND f =: g    LDA ,X 0 ; SHA 10 ; SHA ZIN SHR 17 ; AND I f   (PKR2 507-512)
 *     vc.c4 OR f =: g     LDX * ; LDA ,X 0 ; SHA 10 ; SHA ZIN SHR 17 ; ORA I f
 *                                                                        (PKR2 553-557)
 *     f AND vc.c4 =: g    LDA I f ; LDX * ; STA ,B -172 ; LDA ,X 0 ; SHA 10 ; SHA ZIN SHR
 *                         17 ; AND ,B -172                               (PKR2 527-535)
 *     f OR vc.c4 =: g     the same with ORA ,B -172                      (PKR2 574-602)
 *     pa(4) AND f =: f    pa(4) ; AND I f                                (PKR3 643-655)
 *     pa(3) AND pa(i)     pa(3) ; STA ,B -172 ; STA ,B -171 ; pa(i) ; AND ,B -172
 *                                                                        (PKR3 535-563)
 *     pa(i) OR pa(4)      pa(i) ; STA ,B -172 ; STA ,B -171 ; pa(4) ; ORA ,B -172
 *                                                                        (PKR3 600-626)
 * Limit, refused by name: f AND an element, a component AND an element or a component,
 *   a bit AND anything that is not a data-element of the module or such a bit, f AND a
 *   component that is not in a record of the module (only that was measured). 1: done.
 */
static int pk_is_bits(const ir_expr *e); /* below */

static int pk_andor(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;
    const char *op = e->kind == IRX_AND ? "and" : "ora";
    int t;

    if (!pk_is_bits(a) && !pk_is_bits(b))
    {
        return 0;
    }
    if (pk_is_bits(a) && b->kind == IRX_VAR && is_place(em, b))
    {
        eval(em, a);
        if (em->why == NULL)
        {
            op_simple(em, op, b);
        }
        return 1;
    }
    if (a->kind == IRX_BITELEM && b->kind == IRX_BITELEM)
    {
        eval(em, a);
        if (em->why)
        {
            return 1;
        }
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        insn(em, "sta ,b %d", temp_get(em));
        eval(em, b);
        insn(em, "%s ,b %d", op, t);
        temp_put(em);
        temp_put(em);
        return 1;
    }
    if (a->kind == IRX_VAR && is_place(em, a) && b->kind == IRX_BITFIELD)
    {
        pk_field p;
        if (!pk_field_of(em, b, &p))
        {
            return 1;
        }
        if (p.local || p.c.kind != RC_MODULE)
        {
            refuse(em, "a BOOLEAN AND / OR a component of some bits in a record that is not "
                       "of the module, as a value: not measured (BUGS.md A21)");
            return 1;
        }
        eval(em, a);
        rec_x(em, &p.c);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        pk_field_load(em, b);
        insn(em, "%s ,b %d", op, t);
        temp_put(em);
        return 1;
    }
    refuse(em, "AND or OR between these operands, one of them a bit of a RECORD PACKED or "
               "a BOOLEAN ARRAY PACKED, as a value: not measured (BUGS.md A21)");
    return 1;
}

/* ---- the three doors from emit100.c --------------------------------------------------- */

/* The top expression of the statement being compiled, when it is a store into a place
 * of this file: only such a store is built (the Limit of pk_field_store). */
static const ir_expr *pk_top;

static int pk_is_bits(const ir_expr *e)
{
    return e != NULL && (e->kind == IRX_BITFIELD || e->kind == IRX_BITELEM);
}

/* Called by statement() for an expression that is a statement. 1: done here. */
static int pk_statement(emitter *em, const ir_expr *e)
{
    if (e == NULL || e->kind != IRX_STORE || !pk_is_bits(e->b))
    {
        return 0;
    }
    pk_top = e;
    eval(em, e);
    pk_top = NULL;
    return 1;
}

/* Called first by eval(). 1: e was one of the places of this file, or a store into one. */
static int pk_eval(emitter *em, const ir_expr *e)
{
    if (e->kind == IRX_BITFIELD)
    {
        pk_field_load(em, e);
        return 1;
    }
    if (e->kind == IRX_BITELEM)
    {
        pk_elem_load(em, e);
        return 1;
    }
    if (e->kind != IRX_STORE || !pk_is_bits(e->b))
    {
        return 0;
    }
    if (e != pk_top)
    {
        refuse(em, "a store into a component of some bits or an element of a BOOLEAN "
                   "ARRAY PACKED used as a value: not measured (BUGS.md A2)");
        return 1;
    }
    pk_top = NULL; /* a store inside the value is not the statement */
    if (e->b->kind == IRX_BITFIELD)
    {
        pk_field_store(em, e);
    }
    else
    {
        pk_elem_store(em, e);
    }
    return 1;
}
