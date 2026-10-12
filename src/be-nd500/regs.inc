/*
 * regs.inc - part of emit.c (included there, after the old expression code): THE REGISTER
 * MEMORY, and the expression code that works with it.
 *
 * WHAT THIS IS
 *   PLANC-500 G keeps part results in the registers W1..W4 and remembers which data-element
 *   each register holds, so that a load whose result is already there is left out. This file
 *   is that mechanism, built the way the real compiler does it - the same tables, the same
 *   rule for picking a register, the same places where things are forgotten - as it was READ
 *   in the real compiler's code (nd500/planc-500-g00.asm; the routine names are those of its
 *   link information) and MEASURED with probes. The full account, with every address, is
 *   docs/be-nd500/byte-differences.md section 6.
 *
 * THE TABLES (0800B6F0 "what it holds", 0800B720 "stamp", 0800B750 "in use"; 12 entries each)
 *   entry 0     the data-element last stored with the constant 0
 *   entry 1     the data-element last stored with the constant 1
 *   entry 3     what R was loaded from
 *   entry 4..7  W1..W4 (H1..H4 and BY1..BY4 are their low parts)
 *   (entry 2 was not seen in use; 8..11 are the floating registers - REAL is refused.)
 *   An entry holds ONE thing: a data-element, or a part result that is still needed.
 *
 * THE STAMP
 *   The real stamp is the number of code bytes written when the register was last given out
 *   or loaded (counter 0800B6E0, raised in XBRF 0801C644). Only the ORDER of stamps is ever
 *   used (GIREG compares them), so this file counts instructions written (emitter.pos):
 *   every instruction has at least one byte, so two stamps are equal, smaller or greater here
 *   exactly when they are there. A forgotten register has stamp 0 in both.
 *
 * THE OWNER'S LIMIT - read this before changing anything here
 *   The register memory may only leave out work whose result is already there. It must NEVER
 *   change what a program computes. So an entry "register n holds x" is only kept while the
 *   register really equals x in memory: EVERY write to x forgets it (write_note), a call and
 *   everything the old expression code does forgets everything (fence), and a label only
 *   keeps what holds on every way to it (label_define). Two places where PLANC-500 G's own
 *   memory gives a result the manual does not allow are NOT copied and stay on the open list
 *   of tests/bytes as written differences (BUGS.md C8):
 *     - probe BE08: after "BY1 =: u1" it takes the whole W1 for u1. Here a register counts as
 *       a narrow data-element widened only when the rest of it is known to be zero (zext).
 *     - probe RM07: "0 =: d; ++ d; d =: e" stores 0 into e - INCR does not forget entry 0.
 *       Here every write forgets.
 *
 * WHAT IS NOT BUILT YET
 *   Array elements, storage behind pointers, sets, text, lists, routine pointers, STANDARD
 *   and nested routines still go through the old code in emit.c, which works in register 1
 *   and always loads. It is fenced: before it runs every part result is saved into the frame
 *   and everything is forgotten, and after it everything is forgotten again. That is always
 *   correct and not always the real compiler's bytes (BUGS.md C8, C9, C10).
 */

#define E_ZERO  0
#define E_ONE   1
#define E_R     3
#define E_W1    4
#define E_W4    7
#define E_COUNT 8

enum { WH_NONE = 0, WH_ELEM, WH_VALUE };
enum { V_CONST = 0, V_MEM, V_REG };

typedef struct value value;

/* What an entry holds. A data-element is named as the intermediate form names it: the
 * ir_var and the bytes added (IRX_VAR), or var NULL and the frame offset (IRX_LOCAL). */
typedef struct {
    int           kind;
    const ir_var *var;
    long          at;
    int           size;
    value        *val;          /* WH_VALUE: the part result that lives in the register */
} what;

/* A value while an expression is worked out - the "operand" of the real compiler's tree. */
struct value {
    int            kind;        /* V_CONST; V_MEM: storage, used through `text`; V_REG: a part
                                   result in register `reg` */
    int            size;        /* 1, 2, 4 */
    long           k;           /* V_CONST */
    char           text[96];    /* V_MEM */
    int            reg;         /* V_REG: entry 4..7 */
    int            temp;        /* V_MEM: the frame temporary a part result was saved in, or -1 */
    const ir_expr *leaf;        /* V_MEM: the data-element (IRX_VAR, IRX_LOCAL), or NULL */
    int            noplain;     /* V_MEM with a leaf: the data-element stands for "x + 0" - a
                                   store of it goes through a register (eval, IRX_ADD) */
};

/* What is known at a label from the jumps to it (the record of 08014568). */
typedef struct {
    int  have;                  /* a jump to the label has been written */
    int  back;                  /* a jump from further down comes to it: nothing is known */
    what ent[E_COUNT];
    int  zext[E_COUNT];
} label_state;

struct regmem {
    what         ent[E_COUNT];
    long         stamp[E_COUNT];
    int          busy[E_COUNT];     /* 0800B750: may not be given out just now */
    int          zext[E_COUNT];     /* W1..W4: the register is zero above this many bytes
                                       (4: nothing known). Ours alone, see the head: BE08 */
    long         go_pos;            /* emitter.pos right behind the last GO (0800B6DC), or -1 */
    label_state *lab;               /* per label of the routine being written */
    int          nlab;
};

static struct regmem *rm_of(emitter *em)
{
    if (!em->rm) {
        em->rm = calloc(1, sizeof *em->rm);
        if (!em->rm) {
            fputs("nd500 back end: out of memory\n", stderr);
            abort();
        }
    }
    return em->rm;
}

static const char *regname(int size, int entry, char *buf, size_t cap)
{
    snprintf(buf, cap, "%s%d", ty(size), entry - E_W1 + 1);
    return buf;
}

/* ---- forgetting ---------------------------------------------------------------------- */

/* One entry and its stamp (the pair of W STZ that stands at 25 places of the real compiler,
 * e.g. 0801C221 / 0801C227). A register with stamp 0 is the first to be given out again:
 * probe RM02 line 10 (W1 is taken again after "5 =: b" made it forget b). */
static void forget(struct regmem *rm, int i)
{
    rm->ent[i].kind = WH_NONE;
    rm->ent[i].val = NULL;
    rm->stamp[i] = 0;
    rm->zext[i] = 4;
}

/* All three tables (GENTER 080135BC at the start of a routine; GENLDEF 0801A188 at a label
 * that no jump has named yet). */
static void forget_everything(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++) {
        forget(rm, i);
        rm->busy[i] = 0;
    }
}

static int is_place(const ir_expr *e)
{
    return e && (e->kind == IRX_VAR || e->kind == IRX_LOCAL);
}

static int holds_elem(const what *w, const ir_expr *p)
{
    return w->kind == WH_ELEM && w->var == (p->kind == IRX_VAR ? p->var : NULL) &&
           w->at == (long)p->value && w->size == (int)p->size;
}

/* Could a write to the place p change the data-element the entry names? The same storage,
 * or storage that overlaps it (a component and its record). A name from another module is
 * taken to overlap every other module-level name: it may be this module's own storage under
 * another name. */
static int touches(const what *w, const ir_expr *p)
{
    const ir_var *pv = p->kind == IRX_VAR ? p->var : NULL;
    if (w->kind != WH_ELEM || (w->var == NULL) != (pv == NULL))
        return 0;
    if (w->var != pv)
        return w->var->external || pv->external;
    return w->at < (long)p->value + (long)p->size && (long)p->value < w->at + w->size;
}

/*
 * A WRITE TO A DATA-ELEMENT FORGETS IT EVERYWHERE
 *
 * Rule: after any instruction that changes the place p, every entry that names p (or storage
 *   that overlaps it) is cleared - the registers, "last stored with 0", "last stored with 1"
 *   and R.
 * Why: PLANC-500 G does so in its store (GSTOR 080162F1-08016353 for a MOVE, 080164A6-080164CE
 *   for the other forms). Probe RM02: W1 held b, "5 =: b" (W MOVE), and the next "b =: e" is
 *   a W MOVE from memory.
 * Limit: PLANC-500 G does NOT do it for INCR, DECR and ADD2 on entries 0 and 1 (probe RM07:
 *   "0 =: d; ++ d; d =: e" is W STZ e, and the program prints 19 where the manual gives 20).
 *   That changes what the program computes, so it is not copied: this is called for every
 *   write. RM07 stays in tests/bytes/OPEN (BUGS.md C8). Never weaken this.
 */
static void write_note(emitter *em, const ir_expr *p)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
        if (touches(&rm->ent[i], p))
            forget(rm, i);
}

static void remember(struct regmem *rm, int i, const ir_expr *p)
{
    rm->ent[i].kind = WH_ELEM;
    rm->ent[i].var = p->kind == IRX_VAR ? p->var : NULL;
    rm->ent[i].at = (long)p->value;
    rm->ent[i].size = (int)p->size;
    rm->ent[i].val = NULL;
}

/* The register that holds the data-element p: the first hit in W1..W4 (0801A4E8). */
static int find_elem(struct regmem *rm, const ir_expr *p)
{
    int i;
    for (i = E_W1; i <= E_W4; i++)
        if (holds_elem(&rm->ent[i], p))
            return i;
    return 0;
}

/* ---- frame temporaries of part results ------------------------------------------------ */

/* The lowest free word (probe GEN12 line 17: B.24B is used again after its value was used,
 * B.30B only while B.24B is taken). */
static int temp_take(emitter *em)
{
    int i;
    for (i = em->temp_floor; i < TEMP_SLOTS; i++)
        if (!em->slot[i]) {
            em->slot[i] = 1;
            if (i + 1 > em->max_temps)
                em->max_temps = i + 1;
            return (int)em->temp_base + 4 * i;
        }
    fputs("nd500 back end: too many temporaries in one statement\n", stderr);
    abort();
}

static void temp_free(emitter *em, int at)
{
    em->slot[(at - (int)em->temp_base) / 4] = 0;
}

/* ---- SAVRG and GIREG ------------------------------------------------------------------ */

/*
 * A REGISTER IS TAKEN AWAY FROM WHAT IT HOLDS (SAVRG, 0801C087)
 *
 * Rule: a part result that is still needed is first stored into a new temporary of the frame
 *   and is used from there afterwards; a data-element is just forgotten. Entry and stamp are
 *   cleared in both cases.
 * Why / evidence: read at 0801C087-0801C1FD (the store is written at 0801C1C9). Probe GEN12
 *   line 11: "W4 =: B.24B:S" when a fifth value is needed, and later "W1 := B.24B:S"; line
 *   15: "W1 =: B.24B:S" before the second CALL and "W1 + B.24B:S" after it.
 * Limit: the part result is stored in its own size; a narrow one was not measured.
 */
static void savrg(emitter *em, int i)
{
    struct regmem *rm = rm_of(em);
    char rn[16];
    if (rm->ent[i].kind == WH_VALUE && rm->ent[i].val) {
        value *v = rm->ent[i].val;
        int t = temp_take(em);
        out(em, "        %s =: b.%d\n", regname(v->size, i, rn, sizeof rn), t);
        v->kind = V_MEM;
        v->temp = t;
        v->leaf = NULL;
        snprintf(v->text, sizeof v->text, "b.%d", t);
    }
    forget(rm, i);
}

/*
 * WHICH REGISTER A NEW VALUE GETS (GIREG, 0801BFD5)
 *
 * Rule: of W1..W4 that are not marked in use, the one with the SMALLEST stamp - the one that
 *   was given out or loaded longest ago; of equal stamps the lowest number. What it held goes
 *   through SAVRG, then it is stamped with the present position.
 * Why / evidence: read at 0801BFD5-0801C036 (first loop: the first register not in use;
 *   second loop: "stamp < best", so a later register only wins with a strictly smaller
 *   stamp). Probes: GEN12 lines 9-14 (all four registers, and the order W1, W4, W3, W2 of
 *   line 13); RM06 (after W1..W4 were used in turn, the store "W1 =: f" renews W1 and the
 *   next value goes to W2).
 * Limit: a part result in the picked register is saved even when another register is free
 *   (GEN12 line 11) - that is the real compiler's rule, do not "improve" it.
 */
static int giveout(emitter *em)
{
    struct regmem *rm = rm_of(em);
    long best = em->pos;
    int i, pick = 0;
    for (i = E_W1; i <= E_W4; i++)
        if (!rm->busy[i]) {
            pick = i;
            break;
        }
    if (!pick) {
        fputs("nd500 back end: no register is free\n", stderr);
        abort();
    }
    for (i = E_W1; i <= E_W4; i++)
        if (rm->stamp[i] < best && !rm->busy[i]) {
            best = rm->stamp[i];
            pick = i;
        }
    savrg(em, pick);
    rm->stamp[pick] = em->pos;
    return pick;
}

/* ---- values --------------------------------------------------------------------------- */

static void val_const(value *v, long k)
{
    memset(v, 0, sizeof *v);
    v->kind = V_CONST;
    v->size = 4;
    v->k = k;
    v->temp = -1;
}

static void val_leaf(value *v, const ir_expr *e)
{
    memset(v, 0, sizeof *v);
    v->kind = V_MEM;
    v->size = (int)e->size;
    v->temp = -1;
    v->leaf = e;
    operand(e, v->text, sizeof v->text);
}

/* The register `r` now holds the part result v (the "entry := node" write that ends GADD,
 * 08016728 and its like; the stamp is not renewed there). */
static void take(emitter *em, value *v, int r, int size)
{
    struct regmem *rm = rm_of(em);
    memset(v, 0, sizeof *v);
    v->kind = V_REG;
    v->size = size;
    v->reg = r;
    v->temp = -1;
    rm->ent[r].kind = WH_VALUE;
    rm->ent[r].val = v;
}

static int in_register(emitter *em, const value *v)
{
    return v->kind == V_REG || (v->kind == V_MEM && v->leaf && find_elem(rm_of(em), v->leaf));
}

/*
 * A VALUE AS THE SOURCE OPERAND OF AN INSTRUCTION (ASSM, 0801AF75)
 *
 * Rule: a source operand that is in a register is written as that register; a part result
 *   is used up by it (its entry is cleared, the stamp stays); a data-element stays known.
 * Why / evidence: read at 0801B0CA-0801B123. Probes: RM06 line 15 "W2 + W4" (both operands
 *   were data-elements in registers), LEX22 line 8 "W1 =: R.44B:S", GEN14 line 28
 *   "W TEST W1".
 * Limit: the destination of a store, clear or address operation is never replaced (tables
 *   0800B040, 0800B058, 0800B0C8) - callers pass only sources.
 */
static const char *src_text(emitter *em, const value *v, char *buf, size_t cap)
{
    int r;
    if (v->kind == V_CONST)
        snprintf(buf, cap, "$%ld", v->k);
    else if (v->kind == V_REG)
        snprintf(buf, cap, "r%d", v->reg - E_W1 + 1);
    else if (v->leaf && (r = find_elem(rm_of(em), v->leaf)) != 0)
        snprintf(buf, cap, "r%d", r - E_W1 + 1);
    else
        snprintf(buf, cap, "%s", v->text);
    return buf;
}

/* The value has been used: a part result gives its register or its temporary back. */
static void consume(emitter *em, value *v)
{
    struct regmem *rm = rm_of(em);
    if (v->kind == V_REG && rm->ent[v->reg].kind == WH_VALUE && rm->ent[v->reg].val == v) {
        rm->ent[v->reg].kind = WH_NONE;
        rm->ent[v->reg].val = NULL;
    } else if (v->kind == V_MEM && v->temp >= 0) {
        temp_free(em, v->temp);
        v->temp = -1;
    }
}

/*
 * BRINGING A VALUE INTO A REGISTER (0801A5D7)
 *
 * Rule: a value that is already in a register stays there and only its stamp is renewed
 *   (0801A70F). Otherwise a register is given out (GIREG) - or the wanted one is taken - the
 *   load is written, and the entry becomes the data-element that was loaded; the stamp is
 *   set after the load is written.
 * Why / evidence: read at 0801A5D7-0801A71A. Probes: RM01 lines 8-9 (no load: W1 holds b,
 *   then c), GEN11 line 20 ("W4 AND a": W4 had been loaded with b at line 13), GEN05 line 28
 *   ("y RETURN" is only RET).
 * Limit: `wanted` is W1 for an in-value and an out-value. A value that sits in another
 *   register is then copied with "W1 := Wn"; that form was not seen in a listing. Whether
 *   equal constants are found in a register again is not known (GENCONST 08012C4E was not
 *   read): a constant is never looked up here, it is always loaded.
 * A narrow load fills the rest of the register with zeros (ND5 2718): zext says so.
 */
static int load_value(emitter *em, value *v, int wanted)
{
    struct regmem *rm = rm_of(em);
    char src[96], rn[16];
    int r = 0, dst, zext = 4;

    if (v->kind == V_REG)
        r = v->reg;
    else if (v->kind == V_MEM && v->leaf)
        r = find_elem(rm, v->leaf);
    if (r && (!wanted || r == wanted)) {
        rm->stamp[r] = em->pos;
        return r;
    }
    if (r) {
        snprintf(src, sizeof src, "r%d", r - E_W1 + 1);
        zext = rm->zext[r];
    } else if (v->kind == V_CONST)
        snprintf(src, sizeof src, "$%ld", v->k);
    else
        snprintf(src, sizeof src, "%s", v->text);
    if (wanted) {
        savrg(em, wanted);
        dst = wanted;
    } else
        dst = giveout(em);
    /* SAVRG may have saved this very value into the frame: then it is loaded from there */
    if (v->kind == V_MEM && !r)
        snprintf(src, sizeof src, "%s", v->text);
    /* a constant is loaded as a word, unless the caller gave it the size of the place it
     * goes to (val_store, probe BE05 line 62) */
    out(em, "        %s := %s\n", regname(v->size, dst, rn, sizeof rn), src);
    if (v->size < 4)
        zext = v->size;
    if (v->kind == V_REG) {
        consume(em, v);
        take(em, v, dst, v->size);
    } else if (v->kind == V_MEM && v->leaf)
        remember(rm, dst, v->leaf);
    else if (v->kind == V_MEM) {
        int size = v->size;
        consume(em, v);
        take(em, v, dst, size);
    }
    rm->zext[dst] = zext;
    rm->stamp[dst] = em->pos;
    return dst;
}

/* ---- the old code, fenced -------------------------------------------------------------- */

/* Before the old expression code runs (it works in register 1, uses 2 to 4 and R as it
 * likes and knows nothing of the tables): every part result is saved into the frame and
 * everything is forgotten. See "what is not built yet" at the head. */
static void fence(emitter *em)
{
    int i;
    for (i = E_W1; i <= E_W4; i++)
        savrg(em, i);
    forget_everything(em);
}

static void eval(emitter *em, const ir_expr *e, value *res);

static void eval_old(emitter *em, const ir_expr *e, value *res)
{
    fence(em);
    gen(em, e);
    forget_everything(em);
    if (res) {
        take(em, res, E_W1, (int)e->size);
        rm_of(em)->stamp[E_W1] = em->pos;
        /* The old code leaves a narrow value in register 1 the way the real compiler's
         * program has it, and a widening of it uses the whole register as it is (probe
         * BE39: 300 / 0 on a (0:1000) operand prints -1 in the real program, so no mask
         * may be put behind it). */
        rm_of(em)->zext[E_W1] = (int)e->size;
    }
}

/* ---- labels and jumps ------------------------------------------------------------------ */

static int same_what(const what *a, const what *b)
{
    if (a->kind != b->kind)
        return 0;
    if (a->kind == WH_ELEM)
        return a->var == b->var && a->at == b->at && a->size == b->size;
    return a->kind == WH_NONE;      /* a part result is never carried over a jump */
}

/*
 * A JUMP TELLS ITS LABEL WHAT THE REGISTERS HOLD (08014568, called from GENJUMP 08019B79
 * and from the relation jump of GENRLOP 08018DE1)
 *
 * Rule: the first jump to a label that is not yet defined copies the entries onto the label;
 *   every later jump clears those copied entries that differ from the entries at that jump.
 * Why / evidence: read at 08014568-080145D7. Probe RM03: W1 holds b at "IF a = 0", the THEN
 *   part changes W1, and at ELSE "b =: d" is again "W1 =: d".
 * Limit: a part result is never copied (none lives over a statement, GENSTAT 08014319). A
 *   label that a jump from further down reaches (`back`) gets nothing - see label_define.
 */
static void jump_note(emitter *em, label_state *ls)
{
    struct regmem *rm = rm_of(em);
    int i;
    if (!ls || ls->back)
        return;
    for (i = 0; i < E_COUNT; i++) {
        what w = rm->ent[i];
        if (w.kind == WH_VALUE) {
            w.kind = WH_NONE;
            w.val = NULL;
        }
        if (!ls->have) {
            ls->ent[i] = w;
            ls->zext[i] = rm->zext[i];
        } else {
            if (!same_what(&ls->ent[i], &w))
                ls->ent[i].kind = WH_NONE;
            if (rm->zext[i] > ls->zext[i])
                ls->zext[i] = rm->zext[i];
        }
    }
    ls->have = 1;
}

/* The old code wrote jumps to this label that jump_note did not see: nothing is known. */
static void label_poison(label_state *ls)
{
    int i;
    if (!ls)
        return;
    for (i = 0; i < E_COUNT; i++)
        ls->ent[i].kind = WH_NONE;
    ls->have = 1;
}

/*
 * WHAT IS KNOWN AT A LABEL (GENLDEF, 0801A0F9)
 *
 * Rule: - no jump has named the label yet (it is only reached from further down - the head
 *         of a loop): all three tables are cleared;
 *       - else every entry that differs from the label's copy is cleared, with its stamp;
 *       - and if the label stands right behind an unconditional GO (nothing falls into it)
 *         the label's copy is taken whole and its entries are stamped with the position.
 * Why / evidence: read at 0801A0F9-0801A1A2 ("position = position of the last GO":
 *   0800B6D8 against 0800B6DC, set at 08019BA1 only). Probes: RM03 (ELSE takes the state of
 *   the IF; after ENDIF "b =: e" is a W MOVE), RM04 (nothing is known inside a loop), GEN30
 *   lines 12 and 14.
 * Limit: a label that jumps reach both from above and from further down is cleared here
 *   (`back`, found by label_scan before the routine is written). What PLANC-500 G does with
 *   such a label was not measured; clearing is always right. A RET in front of a label does
 *   not count as "nothing falls into it", as in the real compiler - that only clears more.
 */
static void label_define(emitter *em, label_state *ls)
{
    struct regmem *rm = rm_of(em);
    int i;
    if (!ls || !ls->have || ls->back) {
        forget_everything(em);
        rm->go_pos = -1;
        return;
    }
    for (i = 0; i < E_COUNT; i++) {
        what w = rm->ent[i];
        rm->busy[i] = 0;
        if (w.kind == WH_VALUE)
            w.kind = WH_NONE;
        if (!same_what(&ls->ent[i], &w))
            forget(rm, i);
        else if (ls->zext[i] > rm->zext[i])
            rm->zext[i] = ls->zext[i];
    }
    if (rm->go_pos == em->pos) {
        rm->go_pos = -1;
        for (i = 0; i < E_COUNT; i++) {
            rm->ent[i] = ls->ent[i];
            rm->zext[i] = ls->zext[i];
            if (rm->ent[i].kind != WH_NONE)
                rm->stamp[i] = em->pos;
        }
    }
}

/* Marks the labels of the routine that a jump from further down reaches. */
static void label_scan(emitter *em, const ir_routine *rt)
{
    struct regmem *rm = rm_of(em);
    const ir_stmt *s;
    unsigned char *seen;
    int n = rt->nlabels > 0 ? rt->nlabels : 1;

    free(rm->lab);
    rm->lab = calloc((size_t)n, sizeof *rm->lab);
    seen = calloc((size_t)n, 1);
    if (!rm->lab || !seen) {
        fputs("nd500 back end: out of memory\n", stderr);
        abort();
    }
    rm->nlab = n;
    for (s = rt->body; s; s = s->next) {
        if (s->label < 0 || s->label >= n)
            continue;
        if (s->kind == IRS_LABEL || s->kind == IRS_SUB_ENTRY)
            seen[s->label] = 1;
        else if ((s->kind == IRS_JUMP || s->kind == IRS_JUMP_IF || s->kind == IRS_JUMP_UNLESS ||
                  s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN) && seen[s->label])
            rm->lab[s->label].back = 1;
    }
    free(seen);
}

static label_state *label_of(emitter *em, int label)
{
    struct regmem *rm = rm_of(em);
    return label >= 0 && label < rm->nlab ? &rm->lab[label] : NULL;
}

/* ---- expressions ----------------------------------------------------------------------- */

/* Can the constant be written as a constant of an instruction of this size? */
static int fits(long k, int size)
{
    return size == 4 || (size == 2 && k >= -32768 && k <= 65535) ||
           (size == 1 && k >= -128 && k <= 255);
}

/* The register is used as a value of more bytes than what was put into it (`from` bytes):
 * the rest must be zero. See the head (probe BE08). */
static void make_clean(emitter *em, int r, int from)
{
    struct regmem *rm = rm_of(em);
    if (from < 4 && rm->zext[r] > from) {
        out(em, "        w%d and $%d\n", r - E_W1 + 1, from == 1 ? 255 : 65535);
        rm->zext[r] = from;
    }
}

/* An operand of an operation of `size` bytes. A data-element of another size cannot stand in
 * the instruction (the machine is big-endian): it is loaded in its own size and the register
 * is used, as the old code did. */
static void val_operand(emitter *em, const ir_expr *e, int size, value *v)
{
    eval(em, e, v);
    if (v->kind == V_MEM && v->size != size) {
        int from = v->size;
        int r = load_value(em, v, 0);
        if (from < size)
            make_clean(em, r, from);
        take(em, v, r, from < size ? from : size);
    }
}

/*
 * AN OPERATION WITH TWO OPERANDS (GADD, 08016660)
 *
 * Rule: operands that need code are worked out first, left then right; a plain operand
 *   (constant, data-element) writes nothing until it is used. Then, for + * AND OR XOR: if
 *   the RIGHT operand is in a register the two change places. The left one is brought into
 *   a register (no load if it is there already - then that register is used and what it held
 *   is gone), and "Wn op right" is written. The register now holds the result.
 * Why / evidence: read in GADD 08016660-0801672F; the other operators end with the same
 *   table write (their bodies were not read - inferred). Probes: GEN12 line 9 "W2 * W1",
 *   line 13 (for "-" the left operand is loaded after the right one is worked out, no
 *   change of places), line 16 "W1 + a" after the call; EXP01 line 9 "2+a" is
 *   "W1 := 2B; W1 + a"; RM02 line 13; RM06 line 15.
 * Limit: - and / never change places. The result is not stamped (0801672F), only the load.
 */
static void val_binary(emitter *em, const ir_expr *e, const char *op, int commutes, value *res)
{
    struct regmem *rm = rm_of(em);
    value a, b, *pa = &a, *pb = &b;
    char src[96], rn[16];
    int r, size = (int)e->size;

    val_operand(em, e->a, size, pa);
    val_operand(em, e->b, size, pb);
    if (commutes && in_register(em, pb)) {
        pa = &b;
        pb = &a;
    }
    r = load_value(em, pa, 0);
    src_text(em, pb, src, sizeof src);
    out(em, "        %s %s %s\n", regname(size, r, rn, sizeof rn), op, src);
    consume(em, pb);
    if (size > rm->zext[r])
        rm->zext[r] = size;
    take(em, res, r, size);
}

static void val_unary(emitter *em, const ir_expr *e, const char *op, int bit, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    char rn[16];
    int r, size = (int)e->size;

    val_operand(em, e->a, size, &a);
    r = load_value(em, &a, 0);
    if (bit)
        out(em, "        bi%d %s\n", r - E_W1 + 1, op);              /* CP 5 line 18 */
    else
        out(em, "        %s %s\n", regname(size, r, rn, sizeof rn), op);
    if (size > rm->zext[r])
        rm->zext[r] = size;
    take(em, res, r, size);
}

/*
 * A STORE INTO A DATA-ELEMENT (GSTOR, 08015FE1)
 *
 * Rule, in the order of the real compiler:
 *   a. the same data-element on both sides: nothing is written;
 *   b. the register that holds the destination forgets it (08016167);
 *   c. the source is the constant 0, or the data-element that entry 0 names: X STZ dst, and
 *      entry 0 becomes dst (080161AF). The same with 1, entry 1 and X SET1 (0801621D);
 *   d. else, the source is not in a register: one X MOVE source,dst, and every entry that
 *      names dst is cleared (080162F1-08016353);
 *   e. else the source is brought into a register and "Xn =: dst" is written; the register
 *      now holds dst and every other entry that names dst is cleared (0801645D-080164CE).
 * Why / evidence: read in GSTOR. Probes: RM01 (e: "W1 =: c", then W1 holds c and no longer
 *   b), RM02 (d forgets), LEX38 line 10 and RM07 lines 9-11 (c), GEN30 line 10 (d), CP 4.1.
 * Limit: c and d are only taken when the value of the store is not used afterwards; a store
 *   that is a value goes through a register ("9 =: a =: b" is W2 := 11B; W2 =: a; W2 =: b,
 *   EXP01 line 14). The value of a store is its destination - which the register then
 *   holds. Entries 0 and 1 are forgotten on EVERY write to their data-element here
 *   (write_note), which the real compiler does not do for INCR: see there.
 */
static void val_store(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *dst = e->b;
    char dtext[96], src[96], rn[16];
    int size = (int)dst->size, r, i;
    value v;

    eval(em, e->a, &v);
    operand(dst, dtext, sizeof dtext);
    if (v.kind == V_MEM && v.leaf && v.leaf->kind == dst->kind && v.leaf->var == dst->var &&
        v.leaf->value == dst->value && v.leaf->size == dst->size) {
        if (res)
            val_leaf(res, dst);                                         /* a */
        return;
    }
    for (i = E_W1; i <= E_W4; i++)                                      /* b */
        if (touches(&rm->ent[i], dst))
            forget(rm, i);
    if (!res) {
        int zero = (v.kind == V_CONST && v.k == 0) ||
                   (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ZERO], v.leaf));
        int one = (v.kind == V_CONST && v.k == 1) ||
                  (v.kind == V_MEM && v.leaf && holds_elem(&rm->ent[E_ONE], v.leaf));
        if (zero || one) {                                              /* c */
            out(em, "        %s %s %s\n", ty(size), zero ? "stz" : "set1", dtext);
            write_note(em, dst);
            remember(rm, zero ? E_ZERO : E_ONE, dst);
            return;
        }
        /*
         * A CONSTANT THAT DOES NOT FIT THE PLACE IS CUT WHEN IT IS COMPILED
         *
         * Rule: "300 =: r" with r one byte is BY MOVE 54B,r - the low byte of 300; with
         *   two bytes "70000 =: i" is H MOVE 10560B,i.
         * Why: PLANC-500 G writes that. Ours loaded the whole constant into a register
         *   and stored its low part - the same byte in memory, other instructions, and
         *   the register then counted as holding the data-element.
         * Evidence: probes DCL38 line 12 (BY MOVE 54B), MAC20 line 9 (H MOVE 10560B).
         * Limit: the place gets exactly the bytes the register store put there (the low
         *   bytes), so nothing a program computes changes. A constant that is cut to 0 or
         *   1 is still written as a MOVE here: STZ / SET1 for such a one is not measured.
         */
        if (v.kind == V_CONST && !fits(v.k, size)) {
            out(em, "        %s move $%ld,%s\n", ty(size),
                v.k & (size == 1 ? 0xFFL : 0xFFFFL), dtext);
            write_note(em, dst);
            return;
        }
        if ((v.kind == V_CONST && fits(v.k, size)) ||
            (v.kind == V_MEM && v.size == size && !v.noplain && !in_register(em, &v))) { /* d */
            out(em, "        %s move %s,%s\n", ty(size), src_text(em, &v, src, sizeof src), dtext);
            consume(em, &v);
            write_note(em, dst);
            return;
        }
    }
    /* A constant that is stored as a value ("77 =: b1 =: h1") is loaded in the size of
     * the place: BY2 := 115B; BY2 =: b1 (probe BE05 line 62). A narrow load clears the
     * rest of the register (ND5 2718). */
    if (v.kind == V_CONST && size < 4 && fits(v.k, size))
        v.size = size;
    r = load_value(em, &v, 0);                                          /* e */
    if (v.kind != V_CONST && v.size < size)
        make_clean(em, r, v.size);
    out(em, "        %s =: %s\n", regname(size, r, rn, sizeof rn), dtext);
    write_note(em, dst);
    remember(rm, r, dst);
    if (res)
        val_leaf(res, dst);
}

/* Is the expression worked out here from start to end, with no call in it? Then it can be
 * worked out late - after R is loaded for a parameter block (probe DCL04 line 8). */
static int plain_expr(const ir_expr *e)
{
    if (!e)
        return 0;
    switch (e->kind) {
    case IRX_CONST: case IRX_VAR: case IRX_LOCAL:
        return 1;
    case IRX_ADD: case IRX_SUB: case IRX_MUL: case IRX_AND: case IRX_OR: case IRX_XOR:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_DIV: case IRX_MOD:
        return !e->no_sign && plain_expr(e->a) && plain_expr(e->b);
    case IRX_POW:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_SHIFT:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_NEG: case IRX_ABS: case IRX_INV: case IRX_BNOT: case IRX_NARROW:
        return plain_expr(e->a);
    case IRX_WIDEN:
        return e->a->kind != IRX_ELEM && e->a->kind != IRX_AT && plain_expr(e->a);
    case IRX_STORE:
        return is_place(e->b) && plain_expr(e->a);
    default:
        return 0;
    }
}

static int call_is_plain(const ir_expr *e);
static void val_call(emitter *em, const ir_expr *e, value *res);
static void val_jump(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                     int when);

static void eval(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a, b;
    char sa[96], sb[96], rn[16];
    int r, q, size = (int)e->size;

    switch (e->kind) {
    case IRX_CONST:
        val_const(res, (long)e->value);
        return;
    case IRX_VAR:
    case IRX_LOCAL:
        val_leaf(res, e);
        return;
    case IRX_ADD:
        /*
         * "x + 0" WRITES NO ADD
         *
         * Rule: an add whose RIGHT operand is the constant 0 (written so, or worked out
         *   from constants: "a + (3 - 3)") is not written; its value is the left operand.
         *   When that is a data-element, a store of it still goes through a register.
         * Why / evidence: PLANC-500 G. Probes KF01 line 53 "a + 0 =: w" and KF07 line 35
         *   "a + (3 - 3) =: w": W2 := a; W2 =: w (no add, and not W MOVE a,w); KF09 line
         *   19 "h1 + (3 - 3) =: w": H WCONV h1,W2; W2 =: w (the conversion reads h1
         *   itself). "0 + a" is W2 := 0B; W2 + a, "a - 0" is W2 - 0B, "a * 1", "a OR 0",
         *   "0 * a" are all written (KF01 lines 55-59, KF07 lines 27-31): only this one
         *   form is left out.
         * Limit: where in PLANC-500 G the add disappears was not read; `noplain` copies
         *   the two measured shapes (a store, a conversion) and nothing else. Leaving an
         *   add of 0 out cannot change what a program computes.
         */
        if (e->b->kind == IRX_CONST && e->b->value == 0) {
            eval(em, e->a, res);
            if (res->kind == V_MEM && res->leaf)
                res->noplain = 1;
            return;
        }
        val_binary(em, e, "+", 1, res);
        return;
    case IRX_SUB: val_binary(em, e, "-", 0, res); return;
    case IRX_MUL: val_binary(em, e, "*", 1, res); return;
    case IRX_AND: val_binary(em, e, "and", 1, res); return;
    case IRX_OR:  val_binary(em, e, "or", 1, res); return;
    case IRX_XOR: val_binary(em, e, "xor", 1, res); return;
    case IRX_DIV:
        if (e->no_sign)
            break;
        val_binary(em, e, "/", 0, res);
        return;
    case IRX_NEG: val_unary(em, e, "neg", 0, res); return;                   /* CP 4.2 */
    case IRX_ABS: val_unary(em, e, "abs", 0, res); return;
    case IRX_INV: val_unary(em, e, "inv", 0, res); return;
    case IRX_BNOT: val_unary(em, e, "inv", 1, res); return;
    case IRX_MOD:
    case IRX_POW:
        /* Xn DIV4 a,b,Xq: the remainder to register n, a / b to register q (ND5 6311-6330);
         * Xn IXI base,exponent (CP 4.2 lines 10 and 12). The register of the result is
         * given out first, then the one for the quotient (probe GEN11 lines 12 and 34:
         * W1 DIV4 a,b,W3 and W2 DIV4 a,5B,W4). */
        if (e->kind == IRX_MOD && e->no_sign)
            break;
        val_operand(em, e->a, size, &a);
        val_operand(em, e->b, size, &b);
        r = giveout(em);
        q = 0;
        if (e->kind == IRX_MOD) {
            rm->busy[r] = 1;
            q = giveout(em);
            rm->busy[r] = 0;
        }
        src_text(em, &a, sa, sizeof sa);
        src_text(em, &b, sb, sizeof sb);
        if (e->kind == IRX_MOD)
            out(em, "        %s div4 %s,%s,r%d\n", regname(size, r, rn, sizeof rn), sa, sb,
                q - E_W1 + 1);
        else
            out(em, "        %s ixi %s,%s\n", regname(size, r, rn, sizeof rn), sa, sb);
        consume(em, &a);
        consume(em, &b);
        rm->zext[r] = 4;
        take(em, res, r, size);
        return;
    case IRX_SHIFT: {
        /* X SHA Xn,count / X SHL Xn,count (CP 4.2 lines 13-15, probe BE37). A count that
         * is not a constant is brought into a register of its own, in its own size, and
         * stays known there (GEN11 line 13: W2 := a; W4 := b; W SHA W2,BY4 - and line 20
         * finds b in W4). */
        const char *op = e->no_sign ? "shl" : "sha";
        if (e->b->kind == IRX_CONST) {
            val_operand(em, e->a, size, &a);
            r = load_value(em, &a, 0);
            out(em, "        %s %s r%d,$%ld\n", ty(size), op, r - E_W1 + 1, (long)e->b->value);
        } else {
            if (is_place(e->b)) {
                val_operand(em, e->a, size, &a);
                eval(em, e->b, &b);
            } else {
                eval(em, e->b, &b);
                val_operand(em, e->a, size, &a);
            }
            r = load_value(em, &a, 0);
            rm->busy[r] = 1;
            q = load_value(em, &b, 0);
            rm->busy[r] = 0;
            out(em, "        %s %s r%d,r%d\n", ty(size), op, r - E_W1 + 1, q - E_W1 + 1);
            consume(em, &b);
        }
        if (size > rm->zext[r])
            rm->zext[r] = size;
        take(em, res, r, size);
        return;
    }
    case IRX_WIDEN:
        if (e->a->kind == IRX_ELEM || e->a->kind == IRX_AT ||
            (e->a->kind == IRX_STORE && !is_place(e->a->b)))
            break;              /* the old code has forms of its own for these */
        eval(em, e->a, &a);
        if (a.kind == V_CONST) {
            *res = a;
            return;
        }
        if (e->a->nonneg) {
            /* never negative: the narrow value is used as the whole register (CP 4.4,
             * probe GEN31: BY1 := u1; W1 =: w) - when the rest of the register is zero */
            int from = a.size;
            r = load_value(em, &a, 0);
            make_clean(em, r, from);
            take(em, res, r, size);
            return;
        }
        /* by sign: X WCONV source,Wn into a register of its own (CP 4.4, GEN13 lines 11,
         * 18 and 19: H WCONV h1,W3; BY HCONV BY2,H4; H WCONV H4,W1) */
        r = giveout(em);
        src_text(em, &a, sa, sizeof sa);
        out(em, "        %s %sconv %s,r%d\n", ty(a.size), ty(size), sa, r - E_W1 + 1);
        consume(em, &a);
        rm->zext[r] = 4;
        take(em, res, r, size);
        return;
    case IRX_NARROW:
        /* the low part of the register is the value (BE23: W2 := w, BY2 =: b1) */
        eval(em, e->a, &a);
        if (a.kind == V_CONST) {
            *res = a;
            return;
        }
        r = load_value(em, &a, 0);
        if (e->nonneg)
            make_clean(em, r, size);
        take(em, res, r, size);
        return;
    case IRX_STORE:
        if (!is_place(e->b))
            break;
        val_store(em, e, res);
        return;
    case IRX_CALL:
        if (!call_is_plain(e))
            break;
        val_call(em, e, res);
        return;
    case IRX_CHANGE:
        /*
         * "value :=: place" (X SWAP place,Xn - CP 4.2)
         *
         * Rule: the value is brought into a register like any operand (GIREG picks it),
         *   X SWAP place,Xn is written, and the register then holds what the place held -
         *   a part result. The place is written: it is forgotten everywhere.
         * Why / evidence: probes GEN10 line 29 "a :=: b" (W2 := a; W SWAP b,W2 - W1 had
         *   the newer stamp), EXP01 line 18 and LEX42 line 21 (W2 := i; W SWAP j,W2;
         *   W2 =: i), GEN13 (H SWAP h2,H1). The old code always used register 1.
         * Limit: only a place that needs no register (a data-element); GSWAP 08016506
         *   was not read. A value that the tables say is in a register is used from
         *   there, and that register no longer holds the data-element afterwards.
         */
        if (!is_place(e->b))
            break;
        val_operand(em, e->a, (int)e->b->size, &a);
        r = load_value(em, &a, 0);
        out(em, "        %s swap %s,r%d\n", ty((int)e->b->size), operand(e->b, sa, sizeof sa),
            r - E_W1 + 1);
        write_note(em, e->b);
        rm->zext[r] = 4;
        take(em, res, r, (int)e->b->size);
        return;
    case IRX_REL: {
        /*
         * A RELATION AS A VALUE
         *
         * Rule: a word of the frame is set to 0, the relation jumps over "set it to 1"
         *   when it does not hold, and the word is the value - storage, not a register:
         *       W STZ B.t; compare; IF not-rel GO over; W SET1 B.t; over:
         * Why: PLANC-500 G writes that, and uses the word as a plain operand afterwards
         *   ("a = b =: f" ends with W MOVE B.24B:S,f; "x > 0 RETURN" with
         *   W1 := B.34B:S). The old code loaded the word into W1 at once, so the store
         *   was W1 =: f and a later use found the value in W1 where the real program
         *   reads memory.
         * Evidence: probe GEN14 lines 7-15 (every relation, W MOVE B.24B:S,f behind
         *   each), GEN31 line 23, BE07 line 13 (the RETURN).
         * Limit: the word is the lowest free temporary of the statement, as for a part
         *   result (temp_take). Whether the real compiler's STZ and SET1 here go through
         *   its store routine (and so change "last stored with 0 / 1") was not read; here
         *   they change nothing in the tables, which keeps everything that was known true.
         *   A set membership as a value is still the old code's.
         */
        label_state over;
        char skip[24];
        int t = temp_take(em);
        memset(&over, 0, sizeof over);
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        w stz b.%d\n", t);
        val_jump(em, e, skip, &over, 0);
        out(em, "        w set1 b.%d\n", t);
        out(em, "%s:\n", skip);
        label_define(em, &over);
        memset(res ? res : &a, 0, sizeof a);
        if (res) {
            res->kind = V_MEM;
            res->size = 4;
            res->temp = t;
            res->leaf = NULL;
            snprintf(res->text, sizeof res->text, "b.%d", t);
        } else
            temp_free(em, t);
        return;
    }
    default:
        break;
    }
    eval_old(em, e, res);
}

/* ---- calls ----------------------------------------------------------------------------- */

/* R := B.10B - where the next frame will lie - unless R still holds it (entry 3; 080145D8.
 * Probe GEN05 line 40: no second "R := B.10B:S" after the copy back of line 39). */
static void load_frees(emitter *em)
{
    struct regmem *rm = rm_of(em);
    if (rm->ent[E_R].kind == WH_ELEM && !rm->ent[E_R].var && rm->ent[E_R].at == 8)
        return;
    out(em, "        r := b.8\n");
    rm->ent[E_R].kind = WH_ELEM;
    rm->ent[E_R].var = NULL;
    rm->ent[E_R].at = 8;
    rm->ent[E_R].size = 4;
}

/* A value into a parameter slot: the store rules c, d and e of val_store with a
 * destination that is no data-element, so nothing new is remembered (0801645D: "the entry
 * keeps the source"). Probes: GEN05 line 44 (W STZ R.24B:S), LEX38 line 10 (STZ for a
 * data-element known to be 0), LEX22 line 8 (W1 =: R.44B:S), BE01 line 26 (W2 =: R.24B:S). */
static void param_store(emitter *em, value *v, int size, const char *dst)
{
    struct regmem *rm = rm_of(em);
    char src[96], rn[16];
    int r;
    int zero = (v->kind == V_CONST && v->k == 0) ||
               (v->kind == V_MEM && v->leaf && holds_elem(&rm->ent[E_ZERO], v->leaf));
    int one = (v->kind == V_CONST && v->k == 1) ||
              (v->kind == V_MEM && v->leaf && holds_elem(&rm->ent[E_ONE], v->leaf));

    if (zero || one) {
        out(em, "        %s %s %s\n", ty(size), zero ? "stz" : "set1", dst);
        /* The entry "keeps the source" (0801645D): after a CONSTANT 0 or 1 was stored
         * this way the entry names that constant and no data-element any more. Probes
         * LEX13 and DCL67: "1 =: a; OUTPUT(1,'I8',a)" - the device 1 is W SET1 R.24B:S,
         * and a is then passed with W MOVE a,R.44B:S, not W SET1. With 0 =: a the same
         * statement passes a with W STZ (LEX38), because no constant 0 came between. */
        if (v->kind == V_CONST)
            forget(rm, zero ? E_ZERO : E_ONE);
    } else if ((v->kind == V_CONST && fits(v->k, size)) ||
             (v->kind == V_MEM && v->size == size && !v->noplain && !in_register(em, v)))
        out(em, "        %s move %s,%s\n", ty(size), src_text(em, v, src, sizeof src), dst);
    else {
        r = load_value(em, v, 0);
        if (v->kind != V_CONST && v->size < size)
            make_clean(em, r, v->size);
        out(em, "        %s =: %s\n", regname(size, r, rn, sizeof rn), dst);
    }
    consume(em, v);
}

/*
 * WHAT A CALL DOES TO THE REGISTERS (GCALL, 08019D12)
 *
 * Rule: just before the CALL every register goes through SAVRG - a part result that is
 *   needed after the call is stored into the frame, everything else is forgotten - and W1
 *   is stamped (it will hold the out-value). After the call "last stored with 0", "last
 *   stored with 1" and R are forgotten too.
 * Why / evidence: read at 08019D12-08019D41 (registers and the stamp of W1). Probes: GEN12
 *   line 15 (W1 =: B.24B:S before the second CALL), RM05 (after a call "b =: c" is a W MOVE,
 *   the next value goes to W2, and "g =: d" is a W MOVE although g was stored with 0),
 *   GEN05 lines 37-38 (R is loaded again after a call).
 * Limit: WHERE the real compiler forgets entries 0 and 3 at a call was not found (GCALL does
 *   not touch them); that they are forgotten is measured, for entry 1 it is not measured and
 *   is done here because the routine called may store into any data-element. Never remove
 *   it.
 */
static void call_clobber(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = E_W1; i <= E_W4; i++)
        savrg(em, i);
    rm->stamp[E_W1] = em->pos;
}

static void call_done(emitter *em)
{
    struct regmem *rm = rm_of(em);
    forget(rm, E_ZERO);
    forget(rm, E_ONE);
    forget(rm, E_R);
}

/* Can val_call write this call? An ordinary routine of the module or of another module,
 * with values, WRITE parameters at known places and descriptors that are data. The other
 * kinds (STANDARD, through a pointer, a routine inside this one, a part of an array, a
 * local array) are the old gen_call's. */
static int call_is_plain(const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    int i;
    if (!callee || callee->standard || e->b || callee->outer || e->nargs > 64)
        return 0;
    for (i = 0; i < e->nargs; i++) {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_REF)
            return 0;
        if (a->mode == IRA_DESC &&
            !(a->e->kind == IRX_ADDR_STR || a->e->kind == IRX_DESC ||
              (a->e->kind == IRX_ADDR_ARR && a->e->a->kind == IRX_VAR)))
            return 0;
        if ((a->mode == IRA_WRITE || a->mode == IRA_READWRITE) &&
            !(is_place(a->e) && a->e->size == a->size))
            return 0;
    }
    return 1;
}

/*
 * A CALL OF A ROUTINE (CP 3.1, 3.2; probes GEN05, GEN12 lines 15-18, BE01 line 26)
 *
 *     the in-value and the parameters that need code are worked out, in the order written
 *     R := B.10B                 unless R holds it
 *     one store per parameter    X STZ / X SET1 / X MOVE / Xn =: R.x (param_store)
 *     W1 := in-value
 *     part results that are needed afterwards go into the frame (call_clobber)
 *     CALL routine,0B; IF K RET
 *     the out-value is in W1
 *     R := B.10B; X MOVE R.x,place   for every WRITE / READ WRITE parameter
 *
 * Limit: the order "in-value first" is the old code's and was not measured against a call
 *   that has both an in-value that needs code and parameters that need code.
 */
static void val_call(emitter *em, const ir_expr *e, value *res)
{
    const ir_routine *callee = e->callee;
    value arg[64], in;
    char dst[96], name[96];
    int have[64], have_in = 0, i, copy_back = 0;

    if (e->a && e->a->kind != IRX_CONST && !is_place(e->a)) {
        eval(em, e->a, &in);
        have_in = 1;
    }
    for (i = 0; i < e->nargs; i++) {
        const ir_arg *a = &e->args[i];
        have[i] = 0;
        if ((a->mode == IRA_VALUE || a->mode == IRA_READWRITE) && a->e->kind != IRX_CONST &&
            !is_place(a->e)) {
            eval(em, a->e, &arg[i]);
            have[i] = 1;
        }
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
            copy_back = 1;
    }
    /* R is loaded only when something is put into the parameter block before the call.
     * A call with nothing but WRITE parameters has no "R := B.10B" in front of it, only
     * the one after it for the copy back (probes BE02 line 29 "rw(g)" and GEN05 line 39:
     * CALL; IF K RET; R := B.10B:S; W MOVE R.24B:S,g). */
    for (i = 0; i < e->nargs; i++)
        if (e->args[i].mode != IRA_WRITE)
            break;
    if (i < e->nargs)
        load_frees(em);
    for (i = 0; i < e->nargs; i++) {
        const ir_arg *a = &e->args[i];
        snprintf(dst, sizeof dst, "r.%lu", (unsigned long)a->offset);
        if (a->mode == IRA_DESC)
            gen_descriptor(em, a->e, "r", a->offset);
        else if (a->mode == IRA_WRITE)
            continue;
        else {
            if (!have[i])
                eval(em, a->e, &arg[i]);
            param_store(em, &arg[i], (int)a->size, dst);
        }
    }
    if (e->a) {
        if (!have_in)
            eval(em, e->a, &in);
        load_value(em, &in, E_W1);
        consume(em, &in);
    }
    call_clobber(em);
    out(em, "        call %s,$0\n", routine_name(em, callee, name, sizeof name));
    call_done(em);
    after_call(em, e->handler, e->leave_slot);
    if (res)
        take(em, res, E_W1, (int)e->size);
    if (copy_back) {
        load_frees(em);
        for (i = 0; i < e->nargs; i++) {
            const ir_arg *a = &e->args[i];
            if (a->mode != IRA_WRITE && a->mode != IRA_READWRITE)
                continue;
            out(em, "        %s move r.%lu,%s\n", ty((int)a->size), (unsigned long)a->offset,
                operand(a->e, dst, sizeof dst));
            write_note(em, a->e);
        }
    }
}

/*
 * OUTPUT(device, format, value) - CP 8
 *
 *     R := B.10B; device -> R.24B; BY BMOVE format descriptor,R.30B,14B; value -> R.44B;
 *     CALL #UTI4 / #UTBO / #UTBY; IF K RET
 * A value with no call in it is worked out where its turn comes, after the format (probe
 * DCL04 line 8: H WCONV t1,W1 stands between the BY BMOVE and W1 =: R.44B:S). A value with
 * a call in it, or one the old code must write, is worked out before R is loaded: a call
 * would overwrite the parameter block. Returns 0 when the statement is the old code's.
 */
static int val_output(emitter *em, const ir_stmt *s)
{
    int is_text = s->kind == IRS_OUTPUT_TEXT;
    int dev_early = !plain_expr(s->e), val_early = !is_text && !plain_expr(s->e2);
    value dev, val;

    if (is_text && !(s->e2 && (s->e2->kind == IRX_ADDR_STR || s->e2->kind == IRX_DESC ||
                               (s->e2->kind == IRX_ADDR_ARR && s->e2->a->kind == IRX_VAR))))
        return 0;
    if (dev_early)
        eval(em, s->e, &dev);
    if (val_early)
        eval(em, s->e2, &val);
    load_frees(em);
    if (!dev_early)
        eval(em, s->e, &dev);
    param_store(em, &dev, 4, "r.20");
    out(em, "        by bmove vd_%d,r.24,$12\n", string_descriptor(em, s->format));
    if (is_text)
        gen_descriptor(em, s->e2, "r", 36);
    else {
        if (!val_early)
            eval(em, s->e2, &val);
        param_store(em, &val, 4, "r.36");
    }
    call_clobber(em);
    out(em, "        call ndlib_%s,$0\n",
        is_text ? "UTBY" : s->kind == IRS_OUTPUT_BOOL ? "UTBO" : "UTI4");
    call_done(em);
    after_call(em, s->handler, s->leave_slot);
    return 1;
}

/* ---- conditions ------------------------------------------------------------------------ */

/*
 * A JUMP ON A BOOLEAN (GENRLOP 08018193 for a relation)
 *
 * The forms are those of the old gen_jump (CP 5, CP 6.1), with two things added: an operand
 * that is in a register is written as that register (ASSM, see src_text; GEN14 line 28
 * "W TEST W1"), and every jump tells its label what the registers hold (jump_note). A part
 * result that was compared is used up (08018CFE-08018D34).
 * Limit: GENRLOP before its tail was not read. "X COMP2 Wn,operand" for a data-element that
 *   is in a register follows from the operand rule and was not seen in a listing. A set
 *   membership test is the old code's.
 */
static void val_jump(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                     int when)
{
    struct regmem *rm = rm_of(em);
    value a, b;
    char sa[96], sb[96], rn[16], skip[24];
    int r;

    if (!e)
        return;
    switch (e->kind) {
    case IRX_CONST:
        if ((e->value != 0) == (when != 0)) {
            out(em, "        go %s\n", target);
            jump_note(em, ls);
            rm->go_pos = em->pos;
        }
        return;
    case IRX_BNOT:
        val_jump(em, e->a, target, ls, !when);
        return;
    case IRX_AND:
    case IRX_OR:
        if (!e->is_bool)
            break;
        if ((e->kind == IRX_AND) == !when) {
            val_jump(em, e->a, target, ls, when);
            val_jump(em, e->b, target, ls, when);
        } else {
            label_state over;
            memset(&over, 0, sizeof over);
            snprintf(skip, sizeof skip, "M%d", own_label(em));
            val_jump(em, e->a, skip, &over, !when);
            val_jump(em, e->b, target, ls, when);
            out(em, "%s:\n", skip);
            label_define(em, &over);
        }
        return;
    case IRX_BIT:
        fence(em);
        gen_jump(em, e, target, when);
        forget_everything(em);
        label_poison(ls);
        return;
    case IRX_REL: {
        int size = e->a->kind == IRX_CONST ? (int)e->b->size : (int)e->a->size;
        ir_cmp c = when ? e->cmp : opposite(e->cmp);
        if (size == 4 && (e->cmp == IRC_EQ || e->cmp == IRC_NE || e->cmp == IRC_GT ||
                          e->cmp == IRC_LT) && e->b->kind == IRX_CONST &&
            e->b->value == 0 && is_place(e->a) && e->a->size == 4) {
            /* W TEST a: see "comparing a word with zero" in the old gen_jump. Measured
             * for = and >< there, for > in GEN14 line 14 ("a > 0": W TEST a, IF <= GO)
             * and for < in JMP05 line 53 ("WHILE a < 0": W TEST a). >= and <= with zero
             * are not measured and keep COMP2. */
            val_leaf(&a, e->a);
            out(em, "        w test %s\n", src_text(em, &a, sa, sizeof sa));
        } else {
            val_operand(em, e->a, size, &a);
            val_operand(em, e->b, size, &b);
            if (a.kind == V_REG) {
                r = a.reg;
                rm->stamp[r] = em->pos;
                out(em, "        %s comp %s\n", regname(size, r, rn, sizeof rn),
                    src_text(em, &b, sb, sizeof sb));
            } else {
                src_text(em, &a, sa, sizeof sa);
                src_text(em, &b, sb, sizeof sb);
                out(em, "        %s comp2 %s,%s\n", ty(size), sa, sb);
            }
            consume(em, &a);
            consume(em, &b);
        }
        out(em, "        if %s go %s\n", jump_if(c, e->no_sign), target);
        jump_note(em, ls);
        return;
    }
    default:
        break;
    }
    /* a BOOLEAN value: W TEST and IF = GO / IF >< GO (CP 5, lines 28 and 29) */
    eval(em, e, &a);
    if (a.kind == V_MEM && a.size == 4)
        out(em, "        w test %s\n", src_text(em, &a, sa, sizeof sa));
    else {
        r = load_value(em, &a, 0);
        out(em, "        w test r%d\n", r - E_W1 + 1);
    }
    consume(em, &a);
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
    jump_note(em, ls);
}

/* ---- statements ------------------------------------------------------------------------ */

/* The start of a routine's code (GENTER 080135BC: all three tables are cleared). The
 * in-value is in W1 and is stored into its slot by the entry code, so W1 holds that slot
 * (probes BE01 line 17, GEN05 line 20: "@ * 2" is "W1 * 2B"). */
static void routine_begin(emitter *em, const ir_routine *rt)
{
    struct regmem *rm = rm_of(em);
    forget_everything(em);
    rm->go_pos = -1;
    label_scan(em, rt);
    memset(em->slot, 0, sizeof em->slot);
    em->pos++;                                  /* the entry instruction */
    if (rt->in_slot >= 0 && !rt->is_main) {
        ir_expr slot;
        memset(&slot, 0, sizeof slot);
        slot.kind = IRX_LOCAL;
        slot.value = rt->in_slot;
        slot.size = rt->in_size;
        em->pos++;                              /* Xn =: B.slot */
        remember(rm, E_W1, &slot);
        rm->stamp[E_W1] = em->pos;
    }
}

/* A new statement (GENSTAT 08014319): the frame temporaries of part results are free
 * again and no part result lives on; what the registers hold of data-elements, and every
 * stamp, stays. */
static void statement_begin(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++) {
        rm->busy[i] = 0;
        if (rm->ent[i].kind == WH_VALUE) {
            rm->ent[i].kind = WH_NONE;
            rm->ent[i].val = NULL;
        }
    }
    memset(em->slot, 0, sizeof em->slot);
}

/* "a + 1 =: a", "a - 1 =: a", "a + x =: a" on a data-element: 1 INCR, 2 DECR, 3 ADD2, else
 * 0 - the shapes of "adding into a data-element in place" in gen_effect. */
static int in_place_form(const ir_expr *e)
{
    const ir_expr *x;
    if (!(e->kind == IRX_STORE && is_place(e->b) &&
          (e->a->kind == IRX_ADD || e->a->kind == IRX_SUB) && e->a->size == e->b->size &&
          e->a->a->kind == e->b->kind && e->a->a->var == e->b->var &&
          e->a->a->value == e->b->value && e->a->a->size == e->b->size &&
          is_operand(e->a->b, (int)e->b->size)))
        return 0;
    x = e->a->b;
    if (x->kind == IRX_CONST && x->value == 1)
        return e->a->kind == IRX_ADD ? 1 : 2;
    return e->a->kind == IRX_ADD ? 3 : 0;
}

/* Writes the statement if it is one this file knows; returns 0 for the old code's. */
static int val_statement(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    char a[96], b[96];
    value v;
    int form;

    switch (s->kind) {
    case IRS_EVAL:
        if (!s->e)
            return 1;
        if (s->e->kind == IRX_STORE && is_place(s->e->b)) {
            form = in_place_form(s->e);
            if (form) {
                /* X INCR / X DECR / X ADD2 on the place (see gen_effect). The place is
                 * written: it is forgotten everywhere, entries 0 and 1 too - which the
                 * real compiler does not do (write_note, probe RM07). */
                operand(s->e->b, a, sizeof a);
                if (form == 3) {
                    eval(em, s->e->a->b, &v);
                    out(em, "        %s add2 %s,%s\n", ty((int)s->e->b->size), a,
                        src_text(em, &v, b, sizeof b));
                } else
                    out(em, "        %s %s %s\n", ty((int)s->e->b->size),
                        form == 1 ? "incr" : "decr", a);
                write_note(em, s->e->b);
                return 1;
            }
            val_store(em, s->e, NULL);
            return 1;
        }
        if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && is_place(s->e->b)) {
            out(em, "        %s %s %s\n", ty((int)s->e->b->size),
                s->e->kind == IRX_INCR ? "incr" : "decr", operand(s->e->b, a, sizeof a));
            write_note(em, s->e->b);
            return 1;
        }
        if (s->e->kind == IRX_CALL && call_is_plain(s->e)) {
            val_call(em, s->e, NULL);
            return 1;
        }
        if (s->e->kind == IRX_CHANGE && is_place(s->e->b)) {
            eval(em, s->e, &v);         /* see IRX_CHANGE in eval */
            consume(em, &v);
            return 1;
        }
        return 0;
    case IRS_OUTPUT_INT:
    case IRS_OUTPUT_BOOL:
    case IRS_OUTPUT_TEXT:
        return val_output(em, s);
    case IRS_LABEL:
        out(em, "L%d:\n", em->label_base + s->label);
        label_define(em, label_of(em, s->label));
        return 1;
    case IRS_JUMP:
        if (s->slot == 1) {
            /*
             * NO GO TO THE LABEL THAT FOLLOWS DIRECTLY
             *
             * Rule: the jump the front end makes at the end of the last group of an IF
             *   without ELSE, and behind the loop instruction of a FOR, is not written.
             * Why: PLANC-500 G writes none (CP 6.1, probe GEN15 lines 6-8 for the IF;
             *   probes JMP04 line 24 and GEN27 line 95 for the FOR: W LOOPI, then RET).
             *   Ours wrote "go" to the next instruction (BUGS.md D7).
             * Limit: only a jump the front end marks slot = 1 (src/ir/ir.h, IRS_JUMP):
             *   nothing but labels lies between it and its label, so leaving it out
             *   changes nothing the program does. The label is still told what the
             *   registers hold here, as code that falls into it.
             */
            jump_note(em, label_of(em, s->label));
            return 1;
        }
        out(em, "        go L%d\n", em->label_base + s->label);          /* CP 6.2 */
        jump_note(em, label_of(em, s->label));
        rm->go_pos = em->pos;
        return 1;
    case IRS_JUMP_UNLESS:
    case IRS_JUMP_IF:
        snprintf(a, sizeof a, "L%d", em->label_base + s->label);
        val_jump(em, s->e, a, label_of(em, s->label), s->kind == IRS_JUMP_IF);
        return 1;
    case IRS_LOOP_UP:
    case IRS_LOOP_DOWN:
        /* X LOOPI index,limit,back / X LOOPD (CP 6.5). The index is written: it is
         * forgotten (GENLOOP 08018E70 forgets the register that holds it). */
        out(em, "        %s %s %s,%s,L%d:h\n", ty(s->e->size),
            s->kind == IRS_LOOP_UP ? "loopi" : "loopd", operand(s->e, a, sizeof a),
            operand(s->e2, b, sizeof b), em->label_base + s->label);
        write_note(em, s->e);
        return 1;
    case IRS_RETURN:
    case IRS_ERRETURN:
        /* the value is forced into W1, then W1 is forgotten (GENERET; probes BE01 line 25
         * "W1 := 1B; RET", GEN05 line 28: nothing but RET when W1 holds the value) */
        if (s->e) {
            eval(em, s->e, &v);
            load_value(em, &v, E_W1);
            consume(em, &v);
        }
        rm->ent[E_W1].kind = WH_NONE;
        rm->ent[E_W1].val = NULL;
        if (s->kind == IRS_ERRETURN)
            leave(em, "retk");                                           /* CP 2.2 */
        else if (em->rt->is_main)       /* the program ends (probe BE23; CP 2.1) */
            out(em, "        call 0xf8000000,$0\n");
        else
            leave(em, "ret");
        return 1;
    default:
        return 0;
    }
}
