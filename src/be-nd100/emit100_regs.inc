/*
 * emit100_regs.inc - part of emit100.c: what PLANC-100 F remembers about its registers,
 * and where it writes its address words.
 *
 * Every rule here was measured on code the real PLANC-100 F wrote; the tables with the
 * probe name and the listing lines for every row are docs/be-nd100/byte-rules.md ("BR n"
 * below is a section of that file). The probes are tests/oracle100/RG*, PS*, PJ*, PT*,
 * PZ*, PD01, PF01, PX1, PL01 and N100A..D.
 *
 * THE ONE LIMIT THAT COMES BEFORE ALL OTHERS (the owner's): the register memory may only
 * leave out work whose result is already there. It must never change what a program
 * computes. So everything here FORGETS BY DEFAULT: a line made by any path this file does
 * not know (new_item) forgets A and T, and a register is kept only over the instructions
 * named in regs_insn and regs_ref, each of which cannot change it.
 *
 * Open, each in BUGS.md section "nd100": D9 (the corners of the list rule that
 * are not measured), D10 ("v + v" is RADD SA DA in the real compiler).
 */

/* ======================================================================================
 * 1. THE REGISTER MEMORY (BR 1)
 * ====================================================================================== */

static int starts(const char *s, const char *with)
{
    return strncmp(s, with, strlen(with)) == 0;
}

/* The data-element a word of a list is the address of ("Lv<n>"), or NULL. */
static const ir_var *content_var(const emitter *em, int content_index)
{
    const char *t = em->contents[content_index].text[0];
    if (em->contents[content_index].words != 1 || t[0] != 'L' || t[1] != 'v')
        return NULL;
    return &em->unit->vars[atoi(t + 2)];
}

/* A new routine starts with nothing known. Called for the first line of every routine. */
static void regs_reset(emitter *em)
{
    em->a_var = em->t_var = NULL;
    em->dead = 0;
    if (em->caplabs) {
        memset(em->lab_a, 0, em->caplabs * sizeof *em->lab_a);
        memset(em->lab_n, 0, em->caplabs * sizeof *em->lab_n);
    }
}

/*
 * RULE: after a whole instruction (one that needs no word of a list), A and T are known
 * to hold what they held before only if the instruction is in the two lists below.
 *
 * WHY: PLANC-100 F keeps using a value it left in A or T (BR 1.1, 1.6). Which
 * instructions it believes keep a register was not read from its code, so this is the
 * machine's own truth instead: an instruction is listed only if it cannot change the
 * register (ND-100 Reference Manual ND-06.014.2A, the instruction descriptions).
 *
 * LIMIT: never add an instruction to a list because a probe would match with it. A is
 * kept over STA (A is what was stored, wherever it went), LDT, SAT, SKP and COPY SA DT.
 * T is kept over a store into the stack element (STA ,B), over the instructions that
 * work on A alone, over RDIV ST (A,D divided by T: quotient in A, remainder in D) and
 * over a skip. T is NOT kept over a store through X: that word could be the data-element
 * T is a copy of.
 */
static void regs_insn(emitter *em, const ir_var *a, const ir_var *t, const char *op)
{
    static const char *const keeps_a[] = { "sta ", "ldt ", "sat ", "skp ", "copy sa dt" };
    static const char *const keeps_t[] = { "sta ,b", "lda ", "saa ", "aaa ", "add ", "sub ",
                                           "mpy ", "sha ", "rdiv st", ".word " WORD_SAD_SHR_16,
                                           "skp ", "copy cm1 ad1 sa da" };
    size_t i;
    em->a_var = em->t_var = NULL;
    for (i = 0; i < sizeof keeps_a / sizeof keeps_a[0]; i++)
        if (starts(op, keeps_a[i]))
            em->a_var = a;
    for (i = 0; i < sizeof keeps_t / sizeof keeps_t[0]; i++)
        if (starts(op, keeps_t[i]))
            em->t_var = t;
}

/*
 * RULE: "LDA I v" and "STA I v" leave A known to hold the data-element v, and nothing
 * else: A is remembered as ONE data-element, the last one loaded or stored. "LDT I v"
 * leaves T known to hold v. A store into v makes T forget v.
 *
 * WHY, with the evidence (BR 1.1 - 1.6):
 *   - "5 =: a ; a =: b" is SAA 5, STA a, STA b (RG01 501-503): the store left a in A.
 *   - "a =: b ; a + 1 =: c" is LDA a, STA b, LDA a, AAA 1 (RG01 562-566): after the store
 *     A is b and no longer a - one data-element, not a set.
 *   - "DO WHILE a < 10 ... ENDDO ; a + 2 =: b" is LDA a, SAT 12, SKP, JMP out ... out:
 *     AAA 2 (RG08 613-623): a load is remembered too.
 *   - "5 =: a ; 5 =: b" loads the 5 twice (RG01 520-523): constants are not remembered.
 *   - "b / a =: c ; b / a =: d" has one LDT I a (RG09 505-514); "b / a =: c ; 5 =: a ;
 *     b / a =: d" has two (RG10 531-544): the store into a made T forget it.
 *
 * LIMIT: an instruction that takes a word of a list and is not named here forgets both
 * registers; a call (JPL) does. Do not make a second data-element "also in A": the real
 * compiler does not (RG02 546-551), and the bytes would differ.
 */
static void regs_ref(emitter *em, const ir_var *a, const ir_var *t, const char *op,
                     int content_index)
{
    const ir_var *v = content_var(em, content_index);
    em->a_var = em->t_var = NULL;
    if (strcmp(op, "lda i") == 0 && v) {
        em->a_var = v;
        em->t_var = t;
    } else if (strcmp(op, "sta i") == 0 && v) {
        em->a_var = v;
        em->t_var = t == v ? NULL : t;
    } else if (strcmp(op, "ldt i") == 0 && v) {
        em->a_var = a;
        em->t_var = v;
    } else if (strcmp(op, "ldt") == 0) {
        em->a_var = a;                  /* T := a constant or an address: A stays */
    } else if (strcmp(op, "lda") == 0 || starts(op, "add") || starts(op, "sub") ||
               starts(op, "mpy")) {
        em->t_var = t;                  /* A changed, T did not */
    }
}

static void regs_labels(emitter *em, int l)
{
    size_t need = (size_t)l + 1u, old = em->caplabs;
    if (need <= old)
        return;
    em->caplabs = need * 2u + 16u;
    em->lab_a = (const ir_var **)realloc((void *)em->lab_a, em->caplabs * sizeof *em->lab_a);
    em->lab_n = (int *)realloc(em->lab_n, em->caplabs * sizeof *em->lab_n);
    if (em->lab_a == NULL || em->lab_n == NULL) {
        fputs("plancbe100: out of memory\n", stderr);
        abort();
    }
    memset((void *)(em->lab_a + old), 0, (em->caplabs - old) * sizeof *em->lab_a);
    memset(em->lab_n + old, 0, (em->caplabs - old) * sizeof *em->lab_n);
}

/* A jump to label l was written with A known to hold `a`: the label will be reached with
 * that, among others. A jump changes no register. */
static void regs_jump(emitter *em, int l, const ir_var *a, const ir_var *t)
{
    em->a_var = a;
    em->t_var = t;
    if (l < 0)
        return;
    regs_labels(em, l);
    /* a jump in code that is never reached is counted and brings nothing known */
    if (em->lab_n[l] == 0 && !em->dead)
        em->lab_a[l] = a;
    else if (em->dead || em->lab_a[l] != a)
        em->lab_a[l] = NULL;
    em->lab_n[l]++;
}

/* 1 if every way to label l of the routine being built is a jump of the intermediate
 * form that stands BEFORE the label (so that regs_jump has seen them all when the label
 * comes). A label that a later statement jumps to (the start of a loop) is not; nor is
 * any label of a routine with local subroutines, whose ways in this file does not follow. */
static int label_only_from_before(const emitter *em, int l)
{
    const ir_stmt *s;
    int            past = 0;
    if (em->rt == NULL)
        return 0;
    for (s = em->rt->body; s; s = s->next) {
        if (s->kind == IRS_SUB_ENTRY || s->kind == IRS_SUB_CALL || s->kind == IRS_SUB_RETURN ||
            s->kind == IRS_SUB_END || s->kind == IRS_FATAL)
            return 0;
        if (s->kind == IRS_LABEL && s->label == l)
            past = 1;
        else if (past && s->label == l &&
                 (s->kind == IRS_JUMP || s->kind == IRS_JUMP_IF || s->kind == IRS_JUMP_UNLESS ||
                  s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN))
            return 0;
    }
    return past;
}

/*
 * RULE: at a label A is known to hold v only if it holds v on EVERY way to the label -
 * every jump to it and the code in front of it. T is forgotten at every label.
 *
 * WHY, with the evidence (BR 1.7):
 *   - "IF a < b THEN 5 =: d ELSE 6 =: d ENDIF ; d + 1 =: c" ends ... STA d, JMP, SAA 6,
 *     STA d, AAA 1 (RG03 610-616): both ways leave d in A, and it is used.
 *   - "1 =: d ; IF d < b THEN 2 =: d ENDIF ; d + 1 =: c": AAA 1 again (RG08 505-515).
 *   - "IF a < b THEN 5 =: d ELSE 6 =: c ENDIF ; d + 1 =: c" loads d (RG08 532-545).
 *   - the first statement of a loop loads again (RG08 562-564): at the start of a loop
 *     the jump back has not been compiled yet, so nothing can be known.
 *   - "IF c < a THEN 2 =: d ENDIF ; b / a =: c" has LDT I a twice (RG10 561-571) although
 *     both ways leave a in T: T is not carried over a label.
 *
 * LIMIT: this is only right while every jump to the label went through jump(). A label
 * some later statement jumps to is given up (label_only_from_before), and pool_check
 * refuses the routine if a jump to a label was made by another path. Not measured: a
 * label of a GO statement; it is handled by the same rule, which is right for what the
 * program computes whatever the real compiler does there.
 */
static void regs_label(emitter *em, int l)
{
    const ir_var *a = NULL;
    int           seen, reached = 1;
    regs_labels(em, l);
    seen = em->lab_n[l];
    if (label_only_from_before(em, l)) {
        if (em->dead) {
            a = seen ? em->lab_a[l] : NULL;
            reached = seen > 0;
        } else
            a = seen == 0 || em->lab_a[l] == em->a_var ? em->a_var : NULL;
        em->lab_n[l] = -1 - seen;       /* joined here: pool_check counts the jumps */
    }
    em->dead = !reached;
    em->a_var = a;
    em->t_var = NULL;
}

/* The code after an unconditional jump is reached only through a label. */
static void regs_dead(emitter *em)
{
    em->dead = 1;
    em->a_var = em->t_var = NULL;
}

/* ======================================================================================
 * 2. THE LISTS OF ADDRESS WORDS (BR 2)
 * ======================================================================================
 *
 * WHAT THE REAL COMPILER DOES, as far as it was measured. It builds a routine with every
 * address counted, and while it does so it keeps a list of the words that instructions
 * need nearby (an instruction reaches 127 words forward and 128 back). Afterwards it
 * shortens the code in two ways without moving anything else: a comparison with 0 whose
 * jump is short becomes one instruction (JAP, JAN, JAZ, JAF), and a word kept for a jump
 * that turned out short is taken away. So the places where it wrote its lists are the
 * places that were right BEFORE the shortening. That is why this file lays a routine out
 * twice: pool_first with the first addresses and all the decisions, pool_last with the
 * addresses that are written.
 *
 * The rules of the first pass:
 *   P1  a word joins the list when the first instruction that needs it is made. A
 *       constant, a constant pair and a text each get a word of their own every time
 *       (PL01 672, 675: the constant 300 twice); the address of a data-element is one
 *       word for all its users.
 *   P2  an instruction uses a word already written if that is at most 127 words back
 *       (N100A 1072: -127; 1075: 128 back, not used).
 *   P3  a CALL (JPL I) puts its word on the list even when it uses an older one behind
 *       it, and at the list such a word is written only if an instruction before it
 *       needs it; that instruction is moved to the newest word it can reach (N100A 715,
 *       1075, 1106, 1205; N100D 716: not written; BE06 764: counts as the oldest though
 *       it is not written).
 *   P4  a jump forward puts a word for its target on the list. If the target comes before
 *       the list is written the word is never written, but it keeps its place as the
 *       oldest (N100D 1123 -> the list at 1317), and a list with nothing to write is
 *       still its jump, JMP * 1 (PF01 1071). If the list is written first, the word
 *       is written; when the target then comes within 127 words the jump is short and
 *       the word is taken away (N100B 652; PJ120 663), else the jump goes through it
 *       (N100D 1267, PT6, PZ1).
 *   P5  before every instruction: if the instruction is 124 words or more past the place
 *       where the OLDEST word of the list was put on it, the list is written there, with
 *       a jump round it (N100A 666, 1104; PL01 667; PD01 1067; PX1 1070). A skip and its
 *       jump, and a call and the call of the error exit behind it, are not parted: in
 *       front of those the limit is 122 (N100B 664, N100D 1314 and 2005, BE05 1141,
 *       PS121, PS123, PJ122, PD01 665).
 *   P6  a label belongs to the instruction behind it: a list written there stands in
 *       front of the label (PJ120 666-674).
 */

/* The first pass counts in addresses of its own. */
enum { K_ONE, K_VAR, K_CALL, K_JUMP, K_BACK };

#define POOL_LIMIT  124     /* P5 */
#define POOL_GROUP  2       /* P5: a skip and its jump, a call and its error exit */

static int entry_words(const emitter *em, const entry *en);

static int ref_kind(const emitter *em, const item *it)
{
    const char *t = em->contents[it->n].text[0];
    if (starts(it->op, "jpl"))
        return K_CALL;
    if (em->contents[it->n].words == 1 && !(t[0] >= '0' && t[0] <= '9') && t[0] != '-')
        return K_VAR;                   /* the address of something: one word for all */
    return K_ONE;                       /* a number: a word of its own every time */
}

static int new_entry(emitter *em, int kind, int content_index, int lab, long at, int user)
{
    entry *en;
    em->entries = (entry *)grow(em->entries, &em->capentries, em->nentries + 1,
                                sizeof *em->entries);
    en = &em->entries[em->nentries];
    memset(en, 0, sizeof *en);
    en->kind = kind;
    en->content = content_index;
    en->label = lab;
    en->created = at;
    en->user = user;
    en->after_item = -2;                /* not in a list yet */
    en->skip_label = -1;
    return (int)em->nentries++;
}

/* P5: is line i the first of two that may not be parted? */
static int pool_group(const emitter *em, size_t i)
{
    const item *it = &em->items[i], *next;
    size_t      j = i + 1;
    while (j < em->nitems && em->items[j].kind == IT_BREAK)
        j++;
    if (j >= em->nitems)
        return 0;
    next = &em->items[j];
    if (it->kind == IT_INSN && starts(it->op, "skp") && next->kind == IT_JUMP)
        return 1;
    if (((it->kind == IT_REF && starts(it->op, "jpl")) || (it->kind == IT_JUMP && it->call)) &&
        next->kind == IT_REF && starts(next->op, "jpl"))
        return 1;
    return 0;
}

typedef struct {
    long   lc;                  /* the address of the next line, first pass */
    size_t first;               /* entries[first..] are on the list */
    long  *label1;              /* first-pass address of every label */
    char  *defined;
} pass1;

/* P3, P4, P5: the list is written in front of line `before` (-1: at the end of the
 * routine, where no jump round it is needed). */
static void pool_write(emitter *em, pass1 *p, int before)
{
    size_t k, j;
    long   at = p->lc + (before >= 0 ? 1 : 0);
    int    any = 0;

    for (k = p->first; k < em->nentries; k++) {
        entry *en = &em->entries[k];
        int    write = 1;
        if (en->kind == K_JUMP)
            write = !p->defined[en->label];         /* P4: the target is not there yet */
        else if (en->kind == K_CALL) {
            write = 0;                              /* P3: only for an instruction in reach */
            for (j = 0; j < em->nitems; j++) {
                item *it = &em->items[j];
                if (it->kind == IT_REF && it->forward && it->placed && it->n == en->content &&
                    starts(it->op, "jpl") && at - it->addr1 <= REACH) {
                    write = 1;
                    it->entry = (int)k;             /* moved to the newest word in reach */
                }
            }
        }
        en->after_item = before;
        en->skip_label = em->nskips;
        en->written = write;
        if (!write)
            continue;
        en->addr1 = at;
        at += entry_words(em, en);
        any = 1;
        if (en->kind == K_VAR || en->kind == K_CALL) {
            em->contents[en->content].placed1 = en->addr1;
            em->contents[en->content].placed_entry = (int)k + 1;
        } else if (en->kind == K_JUMP) {
            em->items[en->user].is_long = 1;        /* until the target says otherwise */
            em->items[en->user].entry = (int)k;
        }
    }
    p->first = em->nentries;
    if (any) {
        p->lc = at;
        em->nskips++;
    } else if (before >= 0) {
        /* P4: a list with no word to write is still its jump, to the next word: 124001B
         * JMP * 1 (PF01 1071, 124 words after the jump of an IF whose target came long
         * ago) */
        em->items[before].lone = 1 + em->nskips++;
        p->lc++;
    }
}

/* P4, P6: label l stands at the first-pass address p->lc. */
static void pool_label(emitter *em, pass1 *p, int l)
{
    size_t k;
    p->label1[l] = p->lc;
    p->defined[l] = 1;
    for (k = 0; k < em->nentries; k++) {
        entry *en = &em->entries[k];
        item  *jp;
        if (en->kind != K_JUMP || en->label != l || en->resolved)
            continue;
        en->resolved = 1;
        jp = &em->items[en->user];
        if (k >= p->first) {                        /* still on the list: a short jump */
            jp->is_long = 0;
            jp->entry = -1;
        } else if (en->written && p->lc - jp->addr1 <= REACH) {
            en->dropped = 1;                        /* written, and not needed after all */
            jp->is_long = 0;
            jp->entry = -1;
        }
    }
}

/* The first pass: every line gets its first address, every instruction its word. */
static void pool_first(emitter *em, long start)
{
    pass1  p;
    size_t i, k, c;
    size_t *wait;               /* the labels in front of the next instruction (P6) */
    size_t nwait = 0;

    em->nentries = 0;
    em->nskips = 0;
    for (c = 0; c < em->ncontents; c++)
        em->contents[c].placed_entry = 0;
    p.lc = start;
    p.first = 0;
    p.label1 = (long *)calloc((size_t)em->nlabels + 2u, sizeof *p.label1);
    p.defined = (char *)calloc((size_t)em->nlabels + 2u, 1);
    wait = (size_t *)calloc(em->nitems + 1u, sizeof *wait);
    if (p.label1 == NULL || p.defined == NULL || wait == NULL) {
        fputs("plancbe100: out of memory\n", stderr);
        abort();
    }
    for (i = 0; i < em->nitems; i++) {
        em->items[i].entry = -1;
        em->items[i].is_long = 0;
        em->items[i].forward = 0;
        em->items[i].placed = 0;
        em->items[i].gone = 0;
        em->items[i].lone = 0;
    }
    for (i = 0; i < em->nitems; i++) {
        item *it = &em->items[i];
        if (it->kind == IT_BREAK)
            continue;
        if (it->kind == IT_LABEL) {
            wait[nwait++] = i;
            continue;
        }
        /* P5 */
        if (p.first < em->nentries &&
            p.lc - em->entries[p.first].created >=
                POOL_LIMIT - (pool_group(em, i) ? POOL_GROUP : 0)) {
            pool_write(em, &p, (int)(nwait ? wait[0] : i));
        }
        for (k = 0; k < nwait; k++)                 /* P6 */
            pool_label(em, &p, em->items[wait[k]].n);
        nwait = 0;
        it->addr1 = p.lc;
        it->placed = 1;
        if (it->kind == IT_REF) {
            int      kind = ref_kind(em, it);
            content *co = &em->contents[it->n];
            int      pend = -1;
            if (kind != K_ONE)
                for (k = p.first; k < em->nentries; k++)
                    if (em->entries[k].kind == kind && em->entries[k].content == it->n)
                        pend = (int)k;
            if (kind == K_ONE || (kind == K_CALL && pend < 0))
                pend = new_entry(em, kind, it->n, -1, p.lc, (int)i);    /* P1, P3 */
            if (kind != K_ONE && co->placed_entry && p.lc - co->placed1 <= REACH)
                it->entry = co->placed_entry - 1;                      /* P2 */
            else {
                if (pend < 0)
                    pend = new_entry(em, kind, it->n, -1, p.lc, (int)i);   /* P1 */
                it->entry = pend;
                it->forward = 1;
            }
        } else if (it->kind == IT_JUMP) {
            if (!p.defined[it->n])
                it->entry = new_entry(em, K_JUMP, -1, it->n, p.lc, (int)i);     /* P4 */
            else if (p.label1[it->n] - p.lc < -128) {
                /* a jump back that is too long goes through a word with the address of
                 * its target (N100D 2343); two such jumps to one target share the word
                 * while it is on the list */
                int pend = -1;
                for (k = p.first; k < em->nentries; k++)
                    if (em->entries[k].kind == K_BACK && em->entries[k].label == it->n)
                        pend = (int)k;
                if (pend < 0)
                    pend = new_entry(em, K_BACK, -1, it->n, p.lc, (int)i);
                it->entry = pend;
                it->is_long = 1;
            }
        }
        p.lc++;
    }
    for (k = 0; k < nwait; k++)
        pool_label(em, &p, em->items[wait[k]].n);
    pool_write(em, &p, -1);
    free(p.label1);
    free(p.defined);
    free(wait);
}

/*
 * RULE: a comparison with 0 whose jump is short is one instruction, a jump on A.
 *
 * WHY: the real compiler writes "SKP <relation with 0> ; JMP" when the jump is long
 * (PZ1 504: SKP DA LST ; JMP I) and JAP, JAN, JAZ or JAF when it is short (N100B
 * 1153-1215), and the places of its lists are those of the two-word form (PJ120..123,
 * N100D 1102 - BR 2.5). So the two words are made first and one is taken away here.
 * There is no jump on A for "greater than 0" and "0 or less": those stay SKP + JMP
 * (N100B 1157, 1204).
 *
 * LIMIT: only for a jump that is short in the first pass; the line in front of the jump
 * must be the skip that was made with it.
 */
static void pool_shorten(emitter *em)
{
    size_t i;
    for (i = 1; i < em->nitems; i++) {
        item *it = &em->items[i];
        if (it->kind == IT_JUMP && it->jax[0] && !it->is_long &&
            em->items[i - 1].kind == IT_INSN && starts(em->items[i - 1].op, "skp"))
            em->items[i - 1].gone = 1;
    }
}

/* The second pass: the addresses that are written. Lists stand where the first pass put
 * them; the words taken away since are left out. */
static void pool_last(emitter *em, long start)
{
    size_t i, k;
    long   addr = start;
    int    before;

    for (k = 0; k < em->nentries; k++)
        em->entries[k].addr = 0;
    for (i = 0; i <= em->nitems; i++) {
        long first = -1;
        int  wrote = 0, kept = 0;
        before = i < em->nitems ? (int)i : -1;
        for (k = 0; k < em->nentries; k++) {
            entry *en = &em->entries[k];
            if (en->after_item != before || !en->written)
                continue;
            wrote = 1;
            if (en->dropped)
                continue;
            if (!kept && before >= 0)
                addr++;                             /* the jump round the list */
            kept = 1;
            if (first < 0)
                first = addr;
            en->addr = addr;
            addr += entry_words(em, en);
        }
        if (wrote && !kept && before >= 0)
            refuse(em, "a list of address words that held nothing but the word of a jump "
                       "that turned out short (what the real compiler writes there is not "
                       "measured: BUGS.md nd100 D9)");
        if (i == em->nitems)
            break;
        if (em->items[i].lone)
            addr++;                                 /* the jump of a list with no word */
        em->items[i].addr = addr;
        if (em->items[i].kind == IT_LABEL)
            em->label_addr[em->items[i].n] = addr;
        else if (em->items[i].kind != IT_BREAK && !em->items[i].gone)
            addr++;
    }
}

/* Every displacement is checked on the addresses that are written, and every label the
 * register memory was joined at (regs_label) must have had all its jumps seen. Nothing
 * out of reach is ever written: the unit is refused. */
static void pool_check(emitter *em)
{
    size_t i, k;
    for (i = 0; i < em->nitems && !em->why; i++) {
        const item *it = &em->items[i];
        long        d = 0;
        if (it->kind == IT_REF || (it->kind == IT_JUMP && it->is_long)) {
            if (it->entry < 0 || !em->entries[it->entry].written ||
                em->entries[it->entry].dropped) {
                refuse(em, "an instruction whose address word was not written (a fault of "
                           "the ND-100 back end)");
                return;
            }
            d = em->entries[it->entry].addr - it->addr;
        } else if (it->kind == IT_JUMP)
            d = em->label_addr[it->n] - it->addr;
        if (d < -128 || d > REACH)
            refuse(em, "a statement so long that its address words are out of the "
                       "reach of its instructions (127 words)");
    }
    for (k = 0; k < em->caplabs && !em->why; k++)
        if (em->lab_n[k] < 0) {
            int jumps = 0, label_at = -1;
            for (i = 0; i < em->nitems; i++) {
                const item *it = &em->items[i];
                if (it->kind == IT_LABEL && it->n == (int)k)
                    label_at = (int)i;
                else if (it->kind == IT_JUMP && !it->call && it->n == (int)k) {
                    if (label_at >= 0)
                        jumps = -1000000;           /* a jump back to it */
                    jumps++;
                }
            }
            if (jumps < 0 || jumps > -1 - em->lab_n[k])
                refuse(em, "a label that is reached by a jump the register memory did not "
                           "see (a fault of the ND-100 back end)");
        }
}

static void pool_print(emitter *em, int before)
{
    size_t k;
    int    skip = -1;
    if (before >= 0 && em->items[before].lone) {
        skip = em->items[before].lone - 1;
        out(em, "\tjmp Lk%d\n", skip + em->lk_base);
    }
    for (k = 0; k < em->nentries; k++) {
        const entry *en = &em->entries[k];
        if (en->after_item != before || !en->written || en->dropped)
            continue;
        if (before >= 0 && skip < 0) {
            skip = en->skip_label;
            out(em, "\tjmp Lk%d\n", skip + em->lk_base);
        }
        if (en->content < 0)
            out(em, "Lp%d:\t.word Ll%d\n", (int)k + em->lp_base, en->label + em->ll_base);
        else {
            const content *c = &em->contents[en->content];
            out(em, "Lp%d:\t.word %s\n", (int)k + em->lp_base, c->text[0]);
            if (c->words == 2)
                out(em, "\t.word %s\n", c->text[1]);
        }
    }
    if (skip >= 0)
        out(em, "Lk%d:\n", skip + em->lk_base);
}
