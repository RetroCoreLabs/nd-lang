/*
 * emit100_set.inc - a member of a set on the ND-100: IN as a condition, INSERT and REMOVE.
 * Part of emit100.c (included there; it uses that file's eval(), ref(), insn(), jump(),
 * address_of() and constant_word(), and the instruction words of emit100_packed.inc).
 *
 * A SET on the ND-100 is a row of bits in the data area: 1 to 16 members one word, 17 to
 * 32 two, then 4, 8 and 16 words (src/planc/fe/lower.c, set_shape_lw). Member n is bit
 * n MOD 16 counted from the top of word n / 16. The start value is that image and the
 * store of a whole set is the copy of a record of that many words (emit100_rec.inc,
 * rec_copy); both are the front end's.
 *
 * EVERY SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE: the probes
 * tests/oracle100 SU03 (IN) and SU04 (INSERT, REMOVE), sets of one, two and eight words,
 * a member in a data-element of the module and a constant member ("SU03 512" is the line
 * with address 512 of the linker's listing of SU03).
 *
 * As in emit100_packed.inc the machine has no instruction that takes the number of a bit
 * from a register, so PLANC-100 F makes the instruction in T and runs it with EXR ST. The
 * words of the list (the mask, "SAD 0", "SHA 0", the BSET words) are NUMBERS: every use
 * gets a word of its own (emit100_regs.inc, K_ONE), as SU03 has the 17 and the SAD 0 once
 * for every IF. Nothing here is believed about A, T or X afterwards: insn() and ref()
 * forget them at every instruction they do not know.
 */

#define SET_SAD_0           0154600 /* SU03 676: the word "SAD 0" */
#define SET_SHA_ZIN_SHR_4   0156574 /* SU03 632: "SHA ZIN SHR 4", the word PLANC-100 F wrote */

/* The set of an IRX_BIT: a data-element of the module, whole. Returns its words, 0 (and
 * refuses) for anything else. */
static int set_value_word(const ir_expr *s)
{
    return s != NULL && s->size == 2 &&
           (s->kind == IRX_AND || s->kind == IRX_OR || s->kind == IRX_XOR || s->kind == IRX_INV);
}

static int set_words(emitter *em, const ir_expr *bit)
{
    const ir_expr *s = bit->a;
    if (set_value_word(s) && bit->b != NULL && bit->b->size == 2 &&
        (bit->b->kind == IRX_CONST || bit->b->kind == IRX_VAR || bit->b->kind == IRX_LOCAL))
    {
        return 1; /* a one-word set worked out (lower.c, set_word100_op): set_in */
    }
    if (s == NULL || s->kind != IRX_VAR || s->var == NULL || s->value != 0 || s->equiv != 0 ||
        s->var->size % 2 != 0 || s->var->size == 0)
    {
        refuse(em, "a member of a set that is not a whole data-element of the module "
                   "(the ND-100, not measured)");
        return 0;
    }
    /* RULE: a member that is worked out (no store, no call in it) is worked out into A
     * where a member in a data-element is loaded, and the rest is the same: "t(i) INSERT
     * seen" (a BYTES element) is LDX I i ; LDT * ; LBYT ; LDX * ; SAD ZIN SHR 4 ; ...
     * (PLANC-100 F, tutorial T1305, a set of sixteen words; measured 2026-12-23).
     * LIMIT: a member with a store or a call in it was not measured. */
    if (bit->b == NULL || bit->b->size != 2 ||
        (bit->b->kind != IRX_CONST && bit->b->kind != IRX_VAR && bit->b->kind != IRX_LOCAL &&
         (has_store(bit->b) || mon_has_call(bit->b))))
    {
        refuse(em, "a member of a set that is not a constant or a data-element (the "
                   "ND-100, not measured)");
        return 0;
    }
    return (int)(s->var->size / 2);
}

/*
 * "member IN set" AS A CONDITION
 *
 * Rule: the member into A, then for a set of one or two words
 *     AND * (15, or 31 for two words) ; ADD * ("SAD 0") ; COPY SA DT ;
 *     LDA I set (LDD I set for two words) ; EXR ST ; SHA ZIN SHR 17
 *   and for a longer set
 *     LDX * (the address of the set) ; SAT 17 ; RAND SA DT ; SHA ZIN SHR 4 ; RADD SA DX ;
 *     LDA * ("SHA 0") ; RADD SA DT ; LDA ,X 0 ; EXR ST ; SHA ZIN SHR 17
 *   and A is 1 or 0: the jump as for any BOOLEAN in A.
 * Why: PLANC-100 F, SU03: "IF d IN w" (one word) 512-521, "IF wed IN w" 535 (SAA 2 in
 *   front), "IF i IN a" (two words) 560-567, "IF 17 IN a" 603, "IF i IN c" (eight words)
 *   626-641, "IF 40 IN c" 655.
 * Limit: set_words; sets of one, two, eight and sixteen (T1305) words were measured, four
 *   words are refused by name.
 */
static void set_in(emitter *em, const ir_expr *e)
{
    int n = set_words(em, e);
    if (n == 0)
    {
        return;
    }
    if (n != 1 && n != 2 && n != 8 && n != 16) /* sixteen: T1305, the form of eight */
    {
        refuse(em, "IN on a set of four words (the ND-100, not measured)");
        return;
    }
    if (set_value_word(e->a))
    {
        /* RULE: a one-word set worked out ("d IN (early OR middle)") is worked out first
         * and waits in a word of the stack element; the member is then done as above and
         * the set is loaded from that word: LDA I early ; ORA I middle ; STA ,B t ; LDA I d
         * ; AND * 15 ; ADD * ; COPY SA DT ; LDA ,B t ; EXR ST ; SHA ZIN SHR 17.
         * WHY: PLANC-100 F, tutorial T1311 (measured 2026-12-23).
         * LIMIT: AND, OR, XOR, NOT of one-word set data-elements of the module (lower.c). */
        int t;
        eval(em, e->a);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        eval(em, e->b);
        ref(em, "and", constant_word(em, 15));
        ref(em, "add", constant_word(em, SET_SAD_0));
        insn(em, "copy sa dt");
        insn(em, "lda ,b %d", t);
        temp_put(em);
        insn(em, "exr st");
        pk_word(em, PK_SHA_ZIN_SHR_15_X);
        return;
    }
    eval(em, e->b);
    if (em->why)
    {
        return;
    }
    if (n <= 2)
    {
        ref(em, "and", constant_word(em, n == 1 ? 15 : 31));
        ref(em, "add", constant_word(em, SET_SAD_0));
        insn(em, "copy sa dt");
        ref(em, n == 1 ? "lda i" : "ldd i", address_of(em, e->a->var));
    }
    else
    {
        ref(em, "ldx", address_of(em, e->a->var));
        insn(em, "sat 15");
        insn(em, "rand sa dt");
        pk_word(em, SET_SHA_ZIN_SHR_4);
        insn(em, "radd sa dx");
        ref(em, "lda", constant_word(em, PK_SHA_0));
        insn(em, "radd sa dt");
        insn(em, "lda ,x 0");
    }
    insn(em, "exr st");
    pk_word(em, PK_SHA_ZIN_SHR_15_X);
}

/*
 * "member INSERT set" AND "member REMOVE set"
 *
 * Rule: a constant member k: LDX * (the address of the set) ; LDA ,X (k / 16) ;
 *   BSET ONE (or ZRO) (15 - k MOD 16) DA ; STA ,X (k / 16). Any other member, for every
 *   size of set: the member into A ; LDX * ; SAD ZIN SHR 4 ; RADD SA DX ; SHD ZIN SHR 14 ;
 *   SHD 3 ; LDT * ("BSET ONE 170 DA" or "BSET ZRO 170 DA") ; RSUB SD DT ; LDA ,X 0 ;
 *   EXR ST ; STA ,X 0.
 * Why: PLANC-100 F, SU04: "d INSERT w" 512-524, "wed INSERT w" 525-530, "d REMOVE w"
 *   531-543, "sat REMOVE w" 544-547, "17 INSERT a" 563-566 (LDA ,X 1 ; BSET ONE 160 DA),
 *   "40 INSERT c" 621-624 (,X 2), "99 REMOVE c" 640-643 (,X 6), the members in a
 *   data-element for two and eight words 550-562, 606-620, 625-637.
 * Limit: set_words.
 */
static void set_insert(emitter *em, const ir_expr *st)
{
    const ir_expr *bit = st->b;
    int one = st->a->value != 0;
    int32_t k;
    int n = set_words(em, bit);
    if (n == 0)
    {
        return;
    }
    if (is_const(bit->b, &k))
    {
        if (k < 0 || k >= n * 16)
        {
            refuse(em, "INSERT or REMOVE of a constant member outside the set (the "
                       "ND-100, not measured)");
            return;
        }
        ref(em, "ldx", address_of(em, bit->a->var));
        insn(em, "lda ,x %d", (int)(k / 16));
        pk_word(em, (unsigned)((one ? PK_BSET_ONE : PK_BSET_ZRO) + 8 * (15 - k % 16) +
                               PK_REG_A));
        insn(em, "sta ,x %d", (int)(k / 16));
        return;
    }
    eval(em, bit->b);
    if (em->why)
    {
        return;
    }
    ref(em, "ldx", address_of(em, bit->a->var));
    pk_word(em, PK_SAD_ZIN_SHR_4);
    insn(em, "radd sa dx");
    pk_word(em, PK_SHD_ZIN_SHR_12);
    insn(em, "shd 3");
    ref(em, "ldt",
        constant_word(em, (int32_t)((one ? PK_BSET_ONE : PK_BSET_ZRO) + 8 * 15 + PK_REG_A)));
    insn(em, "rsub sd dt");
    insn(em, "lda ,x 0");
    insn(em, "exr st");
    insn(em, "sta ,x 0");
}

/* A statement that is INSERT or REMOVE: 1 when it is one (written or refused). */
static int set_statement(emitter *em, const ir_expr *e)
{
    if (e->kind != IRX_STORE || e->b == NULL || e->b->kind != IRX_BIT || e->a == NULL ||
        e->a->kind != IRX_CONST)
    {
        return 0;
    }
    set_insert(em, e);
    return 1;
}

/*
 * A relation between two sets of one word (IRX_SETREL, lo 2, hi the number of members):
 * jump to l when it does not hold. The words that hold no member are shifted out of both
 * first (members at the top: SHR 16 - members), then:
 *     a = b     LDA I a ; LDT I b ; SHA ZIN SHR s ; SHT ZIN SHR s ; SKP DA EQL ST ; JMP l
 *     a >< b    ... SKP DA UEQ ST ; JMP l
 *     a <= b    ... RAND SA DT ; SKP DA EQL ST ; JMP l      (T := a AND b; a is then T)
 *     a > b     ... SKP DA UEQ ST ; JMP l ; RAND ST DA ; SKP DA EQL ST ; JMP l
 *     a < b     ... SKP DA UEQ ST ; JMP l ; RAND SA DT ; SKP DA EQL ST ; JMP l   (SX08)
 *     a >= b    ... RAND ST DA ; SKP DA EQL ST ; JMP l                          (SX08)
 * WHY: PLANC-100 F, tutorial T1302 (sets of seven days, s = 9: SHA ZIN SHR 11B 156467B,
 * SHT ZIN SHR 11B 156067B), the relations as values in OUTPUT (measured 2026-12-23).
 * LIMIT: two set data-elements of the module of 1 to 15 members, as a value (the jump when
 * the relation does not hold); 16 members and the relation as the condition of
 * an IF were not measured and are refused.
 */
static void set_cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    unsigned s;
    if (when != 0 || e->lo != 2 || e->hi < 1 || e->hi > 15 || e->a == NULL || e->b == NULL ||
        e->a->kind != IRX_VAR || e->b->kind != IRX_VAR || e->a->size != 2 || e->b->size != 2 ||
        e->value < 0 || e->value > 5)
    {
        refuse(em, "this relation between sets on the ND-100 (only a relation of two "
                   "one-word sets of the module, as a value, was measured)");
        return;
    }
    s = (unsigned)(16 - e->hi);
    op_simple(em, "lda", e->a);
    if (e->a->var == e->b->var && e->a->value == e->b->value)
    {
        insn(em, "copy sa dt"); /* one set on both sides: "w >= w" (SX08) */
    }
    else
    {
        op_simple(em, "ldt", e->b);
    }
    pk_word(em, 0156400u + (64u - s)); /* SHA ZIN SHR s */
    pk_word(em, 0156000u + (64u - s)); /* SHT ZIN SHR s */
    switch (e->value)
    {
    case 0:
        insn(em, "skp da eql st");
        break;
    case 1:
        insn(em, "skp da ueq st");
        break;
    case 2:
        insn(em, "rand sa dt");
        insn(em, "skp da eql st");
        break;
    case 3: /* a < b: not equal, and a AND b is a (SX08) */
        insn(em, "skp da ueq st");
        jump(em, l);
        insn(em, "rand sa dt");
        insn(em, "skp da eql st");
        break;
    case 4: /* a >= b: a AND b is b (SX08) */
        insn(em, "rand st da");
        insn(em, "skp da eql st");
        break;
    default:
        insn(em, "skp da ueq st");
        jump(em, l);
        insn(em, "rand st da");
        insn(em, "skp da eql st");
        break;
    }
    jump(em, l);
}
