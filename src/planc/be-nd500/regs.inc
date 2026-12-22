/*
 * regs.inc - part of emit.c (included there): THE REGISTER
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
 *   entry 8..11 F1..F4, the floating registers of the 32-bit REAL (BUGS.md B3); they are
 *   given out among themselves by the same rule as W1..W4 (giveout_in)
 *   (entry 2 was not seen in use.)
 *   An entry holds ONE thing: a data-element, or a part result that is still needed.
 *
 * THE STAMP
 *   The real stamp is the number of code bytes written when the register was last given out
 *   or loaded (counter 0800B6E0, raised in XBRF 0801C644). Only the ORDER of stamps is ever
 *   used (GIREG compares them), so this file counts instructions written (emitter.pos):
 *   every instruction has at least one byte, so two stamps are equal, smaller or greater here
 *   exactly when they are there. A forgotten register has stamp 0 in both.
 *
 * THE OWNER'S RULE - read this before changing anything here
 *   Until 2026-10-13 the rule was: the register memory may only leave out work whose result
 *   is already there, and must never change what a program computes. The owner replaced it
 *   that day: ALWAYS COPY THE REAL COMPILER, and write down the difference with the manual -
 *   but only where a probe run on the real compiler proves what it does. So this memory
 *   forgets exactly where PLANC-500 G forgets: a plain write to x forgets x (write_note), a
 *   call forgets everything (call_clobber, call_done), a label only keeps what holds on
 *   every way to it (label_define). Places where PLANC-500 G's own memory gives a result
 *   the manual does not allow, each copied with its probes and its section of
 *   docs/be-nd500/byte-differences.md:
 *     - probe BE08 IS COPIED since card R1 (owner rule 2026-10-13, section 26 of
 *       byte-differences.md): after "BY1 =: u1" the register counts as u1, whole (val_store).
 *     - probe RM07 IS COPIED since card R5 (section 30): an operation in place does not
 *       forget "last stored with 0 / 1" (write_note_in_place).
 *     - probe PT01 IS COPIED since card R6 (section 31): a store through a pointer
 *       forgets nothing (store_note).
 *
 * WHAT IS NOT BUILT
 *   Since round fifteen there is no other code: the old expression and statement code of
 *   emit.c (the one that worked in register 1 between two fences) is gone. A statement
 *   val_statement does not write, and an expression eval does not write, stops the
 *   compile by name (limit_hit): it is a construct that is not built. The paragraphs
 *   below say which round built what; where they say "the old code's" they say what was
 *   so at the time.
 *   Since round four also built here: one member of a set - IN, INSERT, REMOVE
 *   (bit_operand); CASE as a jump through a table (val_statement, IRS_CASE); a register
 *   loaded with a constant as "not empty" (load_value); what a MOVE forgets and what a
 *   narrowing store leaves (val_store); which names of the module level can be the same
 *   storage (may_alias); a POINTER stored through a pointer (store_note, probe PL01 - a
 *   fault this file had itself). The set OPERATORS on sets of more than one word, text,
 *   lists and the rest named above are still the old code's.
 *   Since round five also built here: arrays, parts of arrays and the address of an
 *   element as parameters (array_param, desc_take, eval IRX_ADDR); the stamp the right
 *   operand of a compare keeps and the order the operands of X COMP2 are set up in
 *   (val_jump); what a RETURN without a value leaves in W1 (val_statement); the rest of
 *   the register after a narrow DIV4 (eval, IRX_MOD - with the manual and microcode lines
 *   it rests on). A part of an array in a call the old code writes is still the old
 *   code's.
 *   Since round six also built: the limit of a FOR, the selector of a CASE and the
 *   return address of a handler or of a FOR over a list take their word of the frame at
 *   their statement, from the temporaries of this file (hidden_take and the block "THE
 *   WORDS OF THE FRAME THE FRONT END MADE" in emit.c; temp_take asks for a size); a
 *   register stored into a parameter slot names that slot (param_store); a tested
 *   BOOLEAN part result gives its register back with its stamp (val_jump); a wanted
 *   register is not emptied first for an indexed operand (load_value); a wider element
 *   is loaded before the index of the destination (val_store).
 *   Since round seven also built (docs/be-nd500/byte-differences.md section 13): the
 *   fill of a BYTES (val_fill); a temporary of the frame in its true size at the frame
 *   counter (temp_new in emit.c); a call inside the value of a parameter or of OUTPUT,
 *   with FREES moved up around it (val_call, wrap_expr); a narrow in-value cut by the
 *   caller, and the routine taking the whole of W1 (val_call, routine_begin, and
 *   gen_call in emit.c) - with the one place where PLANC-500 G does not cut and ours
 *   does (probe TS05, a written difference).
 *   Since round nine also built (docs/be-nd500/byte-differences.md section 15), each
 *   read in the real compiler: records. A component of an element of an array of
 *   records and of a record inside a record, through BY RLADDR (is_rladdr; asm_place,
 *   IRX_AT); an array inside ANY record - of the module, a local, a record parameter,
 *   behind a pointer, in an element - through LADDR and a word of the frame (asm_place,
 *   IRX_ELEM; elem_form reads the second way the front end says such an element); a
 *   record stored into a record (val_copy, the block move 08015478); an address that
 *   is loaded by the instruction that needs it (addr_lazy, addr_load, eval_src). So
 *   "arrays inside records behind pointers" in the list above is no longer the old
 *   code's. What IS: STANDARD routines, routine pointers, routines inside a routine,
 *   MONITOR_CALL, NEW, DISPOSE, the list operators and FOR over a list, the set
 *   operators on sets of more than one word, an array of records that is a parameter
 *   or behind a pointer, an array pointer stored into another, and the addresses
 *   addr_known does not name.
 *   Since round ten also built (docs/be-nd500/byte-differences.md section 16): the
 *   statements and the calls of a routine declared inside a routine (val_call, "a call
 *   of a routine declared inside this one"; nested_statement in emit.c); ":=:" on a
 *   place that needs a register (eval, IRX_CHANGE); the store that ends a round of a FOR
 *   over a variable that is never negative, whose value is the whole register
 *   (val_store, ir.h shape 4); the start value of a FOR from a narrower data-element
 *   with sign (val_store). Everything else of the list above is still the old code's.
 */

#define E_ZERO 0
#define E_ONE  1
#define E_R    3
#define E_W1   4
#define E_W4   7
/* The floating registers are entries 8..11 of the same tables (0800B6F0 and its two companions
 * have 12 entries, see the head of this file). They are given out by the same rule as W1..W4,
 * among themselves: giveout_in(). F1..F4 (REAL, 32 bits, data type F) and D1..D4 (REAL8, 64
 * bits, data type D) are THE SAME FOUR ENTRIES: a D1 and an F1 are one register to the
 * allocator, with one stamp and one use flag (probes R8L12, R8A01, RD01: the F register that
 * D FCONR writes is the next one by the stamps that the D registers made; BUGS.md B3). */
#define E_F1    8
#define E_F4    11
#define E_D1    E_F1
#define E_D4    E_F4
#define E_COUNT 12
/* The number a register has in the text of an instruction: r1 is W1, F1 or D1, by the data
 * type of the instruction. */
#define ORD(r) ((r) >= E_F1 ? (r) - E_F1 + 1 : (r) - E_W1 + 1)
/* The first register of the file a value of floating class `cls` (ir.h IR_REAL_F, IR_REAL_D;
 * 0: an integer) lives in. */
#define REGFIRST(cls) ((cls) ? E_F1 : E_W1)

enum
{
    WH_NONE = 0,
    WH_ELEM,
    WH_VALUE,
    WH_ADDR, /* R only: the ADDRESS of the module record `var` */
    WH_CONST
}; /* a constant that was loaded; `at` tells one load from
                                   another. Never looked up (a constant is always loaded
                                   again, probe RM08) - it only makes the entry "not empty"
                                   where entries are compared: see load_value */
enum
{
    V_CONST = 0,
    V_MEM,
    V_REG
};

typedef struct value value;

/* What an entry holds. A data-element is named as the intermediate form names it: the
 * ir_var and the bytes added (IRX_VAR), or var NULL and the frame offset (IRX_LOCAL). */
typedef struct
{
    int kind;
    const ir_var *var;
    int64_t at;
    int size;
    int rec;         /* WH_ELEM, a place in the frame: it is a component of a
                                   record that is a local (store_note) */
    value *val;      /* WH_VALUE: the part result that lives in the register */
    const void *lit; /* WH_CONST: the enumeration literal that was loaded (ir.h,
                                   ir_expr.literal), or NULL for a number */
} what;

/* A value while an expression is worked out - the "operand" of the real compiler's tree. */
struct value
{
    int kind;             /* V_CONST; V_MEM: storage, used through `text`; V_REG: a part
                                   result in register `reg` */
    int size;             /* 1, 2, 4 */
    int64_t k;            /* V_CONST */
    char text[96];        /* V_MEM */
    int reg;              /* V_REG: entry 4..7 */
    int temp;             /* V_MEM: the frame temporary a part result was saved in, or -1 */
    const ir_expr *leaf;  /* V_MEM: the data-element (IRX_VAR, IRX_LOCAL), or NULL */
    const void *lit;      /* V_CONST: the enumeration literal it is (ir.h, literal) */
    int real;             /* a 32-bit REAL: V_REG in F1..F4, or V_MEM storage / temporary
                                   of data type F (BUGS.md B3). V_CONST: a REAL literal */
    int raw;              /* V_CONST with `real`: k is the float word, written as the
                                   4-byte constant $0xHHHHHHHH; else k is a whole number */
    const ir_expr *place; /* V_MEM: storage that needs a register to be reached (an
                                   array element, a record component through R or a
                                   pointer, IND). Its operand text is made - and its
                                   index or base loaded - only when the instruction that
                                   uses it is written: asm_place */
    value *inner;         /* V_MEM with a place: the index or the pointer of the
                                   place when that is an operation - worked out where the
                                   place is met, not where it is used (place_inner) */
    int based;            /* V_MEM: the operand "has a base" in PLANC-500 G's tree
                                   (offset E set): a record component, the word of a
                                   relation. Two such cannot stand in one MOVE (can_move) */
    int noplain;          /* V_MEM with a leaf: the data-element stands for "x + 0" - a
                                   store of it goes through a register (eval, IRX_ADD) */
    const ir_expr *node;  /* the node this value is the value of (set by eval), for the
                                   facts of a host program: savrg, IR_FACT_WORD */
    int bi;               /* packed.inc: an element of a row of bits is brought
                                   into a register with BIn := (1) or with BI WCONV
                                   array(Wm),Wn (0): packed_elem_read has the two cases */
};

/* What is known at a label from the jumps to it (the record of 08014568). */
typedef struct
{
    int have;   /* a jump to the label has been written */
    int back;   /* a jump from further down comes to it: nothing is known */
    int unused; /* the "no group" label of a CASE that no way leads to
                                   (val_statement, IRS_CASE): it is no label at all */
    what ent[E_COUNT];
    int zext[E_COUNT];
    int diff[E_COUNT]; /* see regmem.diff: set on ANY jump to the label */
    int kept[E_COUNT]; /* see regmem.kept: set on EVERY jump to the label */
    int native_w1;     /* see regmem.native_w1: set on EVERY jump to the label */
} label_state;

struct regmem
{
    const ir_expr *rowd_node; /* place_inner: the IRX_ROW_DESC whose descriptor was built
                                 already, and its word triple in the frame (probe QF10) */
    int rowd_slot;
    const ir_expr *row_ix_node; /* row_desc_build: the constant index of a row of words last
                                   loaded, the register it went into and that register's
                                   stamp then (probe K4P165) */
    int row_ix_reg;
    int64_t row_ix_stamp;
    int want_stz; /* eval asks val_jump to take the word of a relation that
                                   is a value and to write its X STZ where PLANC-500 G
                                   writes it (eval, "A RELATION AS A VALUE") */
    int stz_temp; /* the word val_jump took for that */
    const ir_expr *conv_pre_node; /* val_store: the conversion stored into a place that needs an index
                                       or a base: eval_real_convert works the index of the place
                                       (conv_pre_dst, into *conv_pre_din) out after its operand */
    const ir_expr *conv_pre_dst;
    value **conv_pre_din;
    int conv_pre_done;
    const ir_expr *conv_node; /* val_store: the F DCONV / D FCONR that is the value of a store ... */
    int conv_reg;             /* ... and the register that already holds the destination: it
                                   takes the converted value (eval_real_convert, RD82) */
    what ent[E_COUNT];
    ir_expr fill_own[E_COUNT]; /* fill_byte_value: the data-element a register's byte is kept
                                   in; it must outlive the call (bv points at it) */
    int64_t stamp[E_COUNT];
    int busy[E_COUNT]; /* 0800B750: may not be given out just now */
    int zext[E_COUNT]; /* W1..W4: the register is zero above this many bytes
                                       (4: nothing known). Ours alone, see the head: BE08 */
    int diff[E_COUNT]; /* W1..W4 that name a data-element: the register may
                                       hold another value than the data-element does (the
                                       mark of BE08). Only for the facts of a host compile
                                       (fact_read below; src/planc/ir/ir_facts.h) - it changes
                                       no instruction */
    int kept[E_COUNT]; /* the C back end was told what the register holds now
                                       (a KEEP fact): fact_keep */
    int native_w1;     /* W1 still holds what the last call left in it, which
                                       the C program has in planc_w1 itself (call_done) */
    int64_t go_pos;    /* emitter.pos right behind the last GO (0800B6DC), or -1 */
    label_state *lab;  /* per label of the routine being written */
    int nlab;
    int r_part;     /* R holds a PART RESULT of the statement being written:
                                       a pointer that was itself read through R
                                       ("R := R.0B", the second step of IND(IND(pp))).
                                       load_frees saves such an R into a word of the frame
                                       before it loads R for the parameter block. Set in
                                       asm_place, cleared by every other load of R
                                       (forget) and at the start of every statement
                                       (val_statement). BUGS.md C20 */
    value pool[64]; /* the inner parts of the places of one statement */
    int npool;
    int pin_want;       /* asm_place is called for a component with pin_index (ir.h): the index
                   * of its element is worked out once and its register kept (pin_reg) */
    int pin_reg;        /* the register that holds that index, or 0 */
    int pk_value_first; /* val_binary loads its left operand: a signed component of an element
                         * takes the register of the value BEFORE the index (PKV39) */
    int pin_left;       /* statements that may still use it (statement_begin) */
    struct
    { /* an element whose array is a component of a record
                                       reached through BY RLADDR has TWO inner parts: its
                                       index, and what the record's address needs. The
                                       second is kept here by the array's node
                                       (place_inner, asm_place); emptied with the pool */
        const ir_expr *base;
        value *val;
    } binner[16];
    int nbinner;
    int loading; /* the register GIREG has just given for a load
                                       whose operand is being put together, or 0
                                       (asm_place, "a record inside a record": there it
                                       loses its stamp) */
    struct
    { /* the CASE statements that are open: the limit byte
                                       and the table of each wait as assembly text for the
                                       label that ends it (val_statement, IRS_CASE) */
        int end;
        char *text;
        size_t len, cap;
        size_t limit_len; /* the bytes of `text` that are the line of the limit
                                       byte; 0: the CASE has none */
    } cases[64];
    int ncases;
    int desc_at[16]; /* the three-word temporaries of this routine in which
                                       the descriptor of a part of an array is built
                                       (desc_take): the frame offset of each */
    uint8_t desc_busy[16];
    uint8_t desc_held[16]; /* 1: taken for the rest of the routine, desc_keep leaves
                                       it taken (a REFERENCE array argument, desc_hold) */
    int ndesc;
    int in_frame;     /* the parameter block being filled is that of a
                                       routine declared inside this one: its slots are
                                       words of this frame, B.x, and R is not needed
                                       (val_call, "a call of a routine declared inside
                                       this one") */
    int64_t frees_up; /* not 0: a parameter block is part-built up to this
                                       offset, and the next call written moves FREES up
                                       over it (val_call, "a call inside the value of a
                                       parameter") */
};

/* packed.inc (included by emit.c behind this file): the code for a component of some
 * bits of a packed record and for an element of a row of bits. Each call below says
 * "packed.inc" where it stands. */
static int packed_is(const ir_expr *e);
static void packed_value(emitter *em, const ir_expr *e, value *res);
static int packed_load(emitter *em, value *v, int dst, int *zext);
static int packed_base_first(const value *v);
static void packed_load_first(emitter *em, value *v, int *dst, int *zext);
static const char *packed_operand(emitter *em, const ir_expr *p, value *inner, char *buf,
                                  size_t cap);
/* The size of the mnemonic buffer packed_move writes into (the callers' char[16]). */
#define PACKED_MOVE_MN 16
static const char *packed_move(emitter *em, const value *v, int size, char *src, size_t cap,
                               char *mn);
static int packed_binary(emitter *em, const value *right, int r, const char *op);
static int packed_jump(emitter *em, const ir_expr *e, const char *target, int when);
static void packed_store(emitter *em, const ir_expr *e, value *res);
static void packed_incr(emitter *em, const ir_expr *e, int used, value *res);
static int packed_change(emitter *em, const ir_expr *e, value *res);

static struct regmem *rm_of(emitter *em)
{
    if (!em->rm)
    {
        /* made once, at the start of nd500_emit; only that first call can come here */
        em->rm = calloc(1, sizeof *em->rm);
        if (!em->rm)
        {
            limit_memory();
        }
    }
    return em->rm;
}

/* The next entry of the pool of inner parts of one statement. When the pool is full (a
 * limit was hit, limit_indexed) the last entry is given again, so that nothing is written
 * past its end; the statement's code is wrong then and is thrown away (routine_text). */
static value *pool_next(struct regmem *rm)
{
    const int cap = (int)(sizeof rm->pool / sizeof rm->pool[0]);
    if (rm->npool >= cap)
    {
        return &rm->pool[cap - 1];
    }
    return &rm->pool[rm->npool++];
}

static const char *regname(int size, int entry, char *buf, size_t cap)
{
    if (entry >= E_F1)
    {
        snprintf(buf, cap, "%c%d", size == 8 ? 'd' : 'f', ORD(entry));
    }
    else
    {
        snprintf(buf, cap, "%s%d", ty(size), ORD(entry));
    }
    return buf;
}

/* The data type letter of an instruction on a value or place of this size: F for a 32-bit
 * REAL, else BY, H, W. */
static const char *tyr(int size, int real)
{
    return real == IR_REAL_D ? "d" : real ? "f" : ty(size);
}

/* ---- forgetting ---------------------------------------------------------------------- */

/* One entry and its stamp (the pair of W STZ that stands at 25 places of the real compiler,
 * e.g. 0801C221 / 0801C227). A register with stamp 0 is the first to be given out again:
 * probe RM02 line 10 (W1 is taken again after "5 =: b" made it forget b). */
static void forget(struct regmem *rm, int i)
{
    if (i == E_R)
    {
        rm->r_part = 0; /* R is loaded anew: see r_part */
    }
    rm->ent[i].kind = WH_NONE;
    rm->ent[i].val = NULL;
    rm->ent[i].lit = NULL;
    rm->stamp[i] = 0;
    rm->zext[i] = 4;
    rm->diff[i] = 0;
    rm->kept[i] = 0;
    if (i == E_W1)
    {
        rm->native_w1 = 0;
    }
}

/*
 * THE FACTS FOR A HOST PROGRAM (src/planc/ir/ir_facts.h; docs/host/register-memory-on-host.md)
 *
 * When `planc --emit c` runs this back end first (nd500_emit_facts), fact_sink is set and
 * the register memory says where its code gives another value than the plain meaning of
 * the intermediate form: KEEP - the value of a node went into a register; FROM - a read
 * was served from a register that may hold another value than its data-element. Nothing
 * here changes an instruction; with fact_sink NULL (every ND-500 compile) both do nothing.
 */
static void fact_keep(emitter *em, const ir_expr *node, int r, int size)
{
    struct regmem *rm = rm_of(em);
    if (r < E_W1 || r > E_W4)
    {
        return;
    }
    rm->kept[r] = 1;
    if (r == E_W1)
    {
        rm->native_w1 = 0;
    }
    ir_facts_add(fact_sink, node, IR_FACT_KEEP, r, size, NULL);
}

static void fact_read(emitter *em, const ir_expr *node, int r)
{
    struct regmem *rm = rm_of(em);
    if (!fact_sink || r < E_W1 || r > E_W4 || !rm->diff[r])
    {
        return;
    }
    if (rm->kept[r])
    {
        ir_facts_add(fact_sink, node, IR_FACT_FROM, r, 0, NULL);
    }
    else
    {
        ir_facts_add(fact_sink, node, IR_FACT_STOP, r, 0,
                     "a read the real compiler serves from a register whose value the host "
                     "back end was not told (docs/host/register-memory-on-host.md)");
    }
}

/* All three tables (GENTER 080135BC at the start of a routine; GENLDEF 0801A188 at a label
 * that no jump has named yet). */
static void forget_everything(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        forget(rm, i);
        rm->busy[i] = 0;
    }
}

/* A data-element that stands in an instruction as it is. A component of a record of the
 * module is not one: PLANC-500 G reaches it through R (ir.h, ir_expr.shape; asm_place). */
static int is_place(const ir_expr *e)
{
    return e && (e->kind == IRX_LOCAL || (e->kind == IRX_VAR && e->shape != 1));
}

/* An element of an array that is a component of a record reached through an address is
 * said twice in the intermediate form (ir.h, shape 3 on IRX_AT): this back end reads the
 * second way - an IRX_ELEM whose array is a component (asm_place, IRX_ELEM) - and never
 * the address arithmetic. */
static const ir_expr *elem_form(const ir_expr *e)
{
    return e && e->kind == IRX_AT && e->shape == 3 && e->c ? e->c : e;
}

/*
 * AN ADDRESS THAT PLANC-500 G PUTS INTO R WITH "BY RLADDR"
 *
 * Rule: the record a component is taken from is reached with R := its address, written
 *   as BY RLADDR operand, when the record is not a plain data-element and not one
 *   pointer:
 *     an element of an array of records     BY RLADDR array(Wn)       then R.offset
 *     a record that is a component of a     BY RLADDR R.offset        (R loaded with the
 *     record (of the module, behind a                                 outer record just
 *     pointer, a record parameter)                                    before)
 *     ... of a record that is a local       BY RLADDR B.offset
 *   Before the address is worked out R forgets what it held, and afterwards it holds
 *   nothing that is remembered: the next component loads R again, also with the same
 *   element or the same outer record.
 * Why: read in PLANC-500 G, the routine for the base of a component (080145D8 in
 *   nd500/planc-500-g00.asm). A base that is a leaf with a place in the frame is
 *   B.offset (0801462F-08014657); a base that is a leaf or one pointer has a key, the
 *   data-element, which is looked up in W1..W4 (0801A4E8 at 08014694) and in entry 3
 *   (080146C9) before R is loaded and entry 3 is set (080146F5). Every other base - an
 *   indexed one, a component (its own base at offset E is set, 0801462A), a pointer
 *   that is worked out - has the key 0 (08014689): SAVRG for R (080146D7), then the
 *   address of the base into R through 0801A71B with the operation 18 hex (080146EC),
 *   and entry 3 := 0.
 * Evidence: tests/oracle/be RC01 - line 22 "ra(i).ca + ra(i).cin.ib": W1 := i; W1 * 40B;
 *   W2 := i; W2 * 40B; BY RLADDR ra(W1); W3 := R.0B; BY RLADDR ra(W2); BY RLADDR R.10B;
 *   W3 + R.4B (the same element twice: R is set twice); lines 41 and 42 "5 =: r1.cin.ib;
 *   r1.cin.ia =: x": R := address of r1; BY RLADDR R.10B twice; line 45 "r1.cin.ia +
 *   r1.ca": R := r1; BY RLADDR R.10B; W3 := R.0B; R := r1; W3 + R.0B; lines 56 and 57
 *   (R := B.24B again for q.cin.ib although R held q); line 66 (BY RLADDR B.34B);
 *   RC02 line 65, two levels. tests/oracle/gen GEN22 lines 31 and 32, tests/oracle/be
 *   BE35 lines 35 to 39, tests/oracle/dcl AL01.
 * Limit: the array of records is one of the module or a local; one that is a parameter
 *   or behind a pointer is not measured and stays the old code's.
 */
static int is_rladdr(const ir_expr *x)
{
    const ir_expr *p;
    if (!x || x->kind != IRX_ADDR)
    {
        return 0;
    }
    p = x->a;
    if (p->kind == IRX_ELEM)
    {
        /* (an array of records that is a parameter: the address for index 0 is the first
         * word of its descriptor - BY RLADDR IND(B.24B)(W2), tests/oracle/be RAR2 line 10
         * and RAR4 lines 10 and 11) */
        return p->size == 1 &&
               (p->a->kind == IRX_VAR || p->a->kind == IRX_LOCAL ||
                (p->a->kind == IRX_DESC && !p->a->var)) &&
               p->a->shape == 0;
    }
    return x->rec_addr && ((p->kind == IRX_VAR && p->shape == 1) || p->kind == IRX_LOCAL ||
                           (p->kind == IRX_AT && p->shape == 1));
}

static int holds_elem(const what *w, const ir_expr *p)
{
    return w->kind == WH_ELEM && w->var == (p->kind == IRX_VAR ? p->var : NULL) &&
           w->at == (int64_t)p->value && w->size == (int)p->size;
}

/*
 * CAN TWO DATA-ELEMENTS OF THE MODULE LEVEL BE THE SAME STORAGE?
 *
 * Rule: two data-elements this module declares itself never are. A name from another
 *   module (IMPORT) can be the storage of another imported name, or of a data-element
 *   this module EXPORTS, exactly when the two have the same name for the loader (the
 *   first ten characters, or the ALIAS text - link_name in emit.c).
 * Why: an imported name is whatever the loader finds under its name; the only way one
 *   storage gets two names in one module is two declarations with the same loader name.
 *   Until round four an imported name was taken to overlap EVERY other name, so a store
 *   into an array of the module forgot the register that held an imported data-element:
 *   in the chat client "ext =: outBuf(0); lenMyName =: outBuf(1)" took W1 again for the
 *   second value where PLANC-500 G - which never asks this question - takes W3
 *   (CHAT, program 24B: its first difference).
 * Limit: a loader command that puts one name at the address of another (outside the
 *   source) is taken not to be used. PLANC-500 G assumes far more (it forgets by name
 *   only); this is the narrowest rule that is still true for every program the source
 *   alone describes.
 */
static int may_alias(const ir_var *a, const ir_var *b)
{
    char na[64];
    char nb[64];
    if (a == b)
    {
        return 1;
    }
    if ((!a->external && !a->exported) || (!b->external && !b->exported))
    {
        return 0; /* one that no other name reaches */
    }
    if (!a->external && !b->external)
    {
        return 0; /* two of the module's own */
    }
    return strcmp(link_name(a->name, a->alias, na, sizeof na),
                  link_name(b->name, b->alias, nb, sizeof nb)) == 0;
}

/* Could a write to the place p change the data-element the entry names? The same storage,
 * or storage that overlaps it (a component and its record), or another name of that
 * storage (may_alias). */
static int touches(const what *w, const ir_expr *p)
{
    const ir_var *pv = p->kind == IRX_VAR ? p->var : NULL;
    if (w->kind != WH_ELEM || (w->var == NULL) != (pv == NULL))
    {
        return 0;
    }
    if (w->var != pv)
    {
        return may_alias(w->var, pv);
    }
    return w->at < (int64_t)p->value + (int64_t)p->size && (int64_t)p->value < w->at + w->size;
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
 * Not for an operation IN PLACE: see write_note_in_place below.
 */
static void write_note(emitter *em, const ir_expr *p)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        if (touches(&rm->ent[i], p))
        {
            forget(rm, i);
        }
    }
}

/*
 * AN OPERATION IN PLACE DOES NOT FORGET "LAST STORED WITH 0" AND "LAST STORED WITH 1"
 *
 * Rule: after X INCR, X DECR, X ADD2, X SUB2, X MUL2 or X DIV2 on the data-element p the
 *   registers that hold p are cleared (and R), but the two entries "last stored with 0" and
 *   "last stored with 1" KEEP naming p. A later plain copy of p ("p =: e") is then W STZ e
 *   or W SET1 e - the content p had BEFORE the operation.
 * COPIED FROM PLANC-500 G, AGAINST THE MANUAL (owner's rule of 2026-10-13; card R5; BUGS.md
 *   C8): the manual's value of p is its new content. Until card R5 ours forgot the two
 *   entries too (write_note) and loaded p.
 * Evidence, every line run on PLANC-500 G (tests/oracle/be, listings in tests/bytes/golden):
 *   RM07   "0 =: d; ++ d; d =: e" is W STZ d; W INCR d; W STZ e - the program prints 19
 *          where the manual gives 20.
 *   RM07A  the same for 1 (W SET1 e), for "--", "d + 5 =: d" (W ADD2), "d - 3 =: d"
 *          (W SUB2), "d * 3 =: d" (W MUL2), "d / 2 =: d" (W DIV2) and two "++" in a row:
 *          prints 0 1 0 1 0 1 1 1 0, the manual gives 1 2 -1 0 5 -2 3 0 2.
 *   RM07B  a REGISTER that holds d is forgotten: "a + 1 =: d; ++ d; d =: e" is W1 =: d;
 *          W INCR d; W MOVE d,e (7, as the manual). And the stale entry is used by a plain
 *          copy only: "a + d" is W2 + d and "IF d = 0" is W TEST d, both from memory.
 *   RM07C  the same for a word of the frame (W STZ B.24B; W INCR B.24B; W STZ B.40B), for
 *          an add in place with a component as operand (W ADD2 g1,R.4B; W STZ e), for an
 *          INTEGER2 (H STZ; H INCR; H STZ) and for "++ g2 =: g3" whose value is used
 *          (R := address of g2; W2 := R.0B; W2 + 1B; W2 =: R.0B; then "g2 =: e" is W STZ e).
 * docs/be-nd500/byte-differences.md 30.
 */
static void write_note_in_place(emitter *em, const ir_expr *p)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        if (i != E_ZERO && i != E_ONE && touches(&rm->ent[i], p))
        {
            forget(rm, i);
        }
        else if (touches(&rm->ent[i], p))
        {
            rm->diff[i] = 1; /* the entry names p, p holds something else now:
                                           a copy written from it is a CONST fact */
        }
    }
}

/* A plain copy of `node` written as W STZ / W SET1 from entry E_ZERO or E_ONE: when the
 * data-element was changed in place since (diff), the C side takes the number, as the
 * real program does (RM07: "0 =: d; ++ d; d =: e" leaves 0 in e). */
static void fact_const(emitter *em, const ir_expr *node, int entry)
{
    if (fact_sink && rm_of(em)->diff[entry])
    {
        ir_facts_add(fact_sink, node, IR_FACT_CONST, entry, entry == E_ONE, NULL);
    }
}

static void remember(struct regmem *rm, int i, const ir_expr *p)
{
    rm->ent[i].kind = WH_ELEM;
    rm->ent[i].var = p->kind == IRX_VAR ? p->var : NULL;
    rm->ent[i].at = (int64_t)p->value;
    rm->ent[i].size = (int)p->size;
    rm->ent[i].rec = p->kind == IRX_LOCAL && p->shape == 1;
    rm->ent[i].val = NULL;
    /* named anew: what it holds is its data-element's value unless the caller says
     * otherwise (val_store, the mark of BE08), and the C side must be told again */
    rm->diff[i] = 0;
    rm->kept[i] = 0;
    if (i == E_W1)
    {
        rm->native_w1 = 0;
    }
}

/* The register that holds the data-element p: the first hit in W1..W4 (0801A4E8). */
static int find_elem(struct regmem *rm, const ir_expr *p)
{
    int i;
    for (i = REGFIRST(p->real); i <= REGFIRST(p->real) + 3; i++)
    {
        if (holds_elem(&rm->ent[i], p))
        {
            return i;
        }
    }
    return 0;
}

/* ---- frame temporaries of part results ------------------------------------------------ */

/* The lowest free word (probe GEN12 line 17: B.24B is used again after its value was used,
 * B.30B only while B.24B is taken) THAT WAS MADE FOR A VALUE OF THE SAME SIZE, else a
 * new word behind every word made so far. PLANC-500 G's pool routine (0800B6D1) goes
 * along its temporaries in the order they were made and takes the first that is free
 * and whose type has the wanted size (W COMP2 R.24, W2 at 0800B6F7); a free temporary of
 * another size is passed by. `size` is 1, 2 or 4 for a value, 8 for the string
 * descriptor of a fill (val_fill). A new one lies at the frame counter in its true size
 * (temp_new in emit.c; probe TS01 "halves": a halfword part result that waits over a
 * call is H1 =: B.44B, two bytes, and the next word lies at B.50B). */
static int temp_take(emitter *em, int size)
{
    int i;
    for (i = em->temp_floor; i < em->max_temps; i++)
    {
        if (!em->slot[i] && em->slot_size[i] == size)
        {
            break;
        }
    }
    if (i >= em->max_temps)
    {
        i = temp_new(em, size, 1); /* at the frame counter, in its true size */
    }
    em->slot[i] = 1;
    return (int)em->temp_base + (int)em->slot_at[i];
}

static void temp_free(emitter *em, int at)
{
    em->slot[temp_index(em, at)] = 0;
}

/*
 * THE THREE WORDS OF THE FRAME IN WHICH A DESCRIPTOR IS BUILT
 *
 * Rule: a temporary of three words is a thing of its own kind. It is made behind every
 *   word of the frame that has been used so far, never over a free one-word temporary;
 *   it is used again by the next descriptor of the routine once its BY BMOVE is written;
 *   and a one-word temporary never takes its words, also when it is free.
 * Why: PLANC-500 G's temporaries are symbols of the frame, each made once with its size
 *   and looked up again by kind (GENARRP 080172D3 asks for one with the numbers 3 and
 *   8). Seen in the listings; the routine that hands them out was not read.
 * Evidence: tests/oracle/be AP03 - routine "first" (a part result waited in B.40B in the
 *   statement before: the descriptor is B.44B to B.54B, not B.40B), "second" (the
 *   descriptor first, B.40B to B.50B, then the part result in B.54B), "both" (a part
 *   result saved at the CALL right behind the BY BMOVE goes to B.50B, behind the
 *   descriptor B.34B to B.44B, which is free by then); AP01 line 42 and routine "inner"
 *   (two parts in one call, and two calls in one statement, use the same three words).
 * Limit: two descriptors that must live at the same time were not measured (the second
 *   gets three new words here). Marked in em->slot with 2, which push_temp counts as
 *   taken and pop_temp and temp_take leave alone.
 */
static int desc_take(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    int k;
    for (i = 0; i < rm->ndesc; i++)
    {
        if (!rm->desc_busy[i] && temp_index(em, rm->desc_at[i]) >= em->temp_floor)
        {
            rm->desc_busy[i] = 1;
            return rm->desc_at[i];
        }
    }
    if (rm->ndesc >= (int)(sizeof rm->desc_at / sizeof rm->desc_at[0]))
    {
        limit_hit("more words of temporaries in one routine than the back end has room for");
        /* the table is full: the last entry is given again, so that nothing is written
         * past its end (the routine's text is thrown away, routine_text) */
        return rm->desc_at[rm->ndesc - 1];
    }
    k = temp_new(em, 12, 2); /* one temporary of twelve bytes */
    rm->desc_at[rm->ndesc] = (int)em->temp_base + (int)em->slot_at[k];
    rm->desc_busy[rm->ndesc] = 1;
    rm->desc_held[rm->ndesc] = 0;
    return rm->desc_at[rm->ndesc++];
}

static void desc_free(emitter *em, int at)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < rm->ndesc; i++)
    {
        if (rm->desc_at[i] == at)
        {
            rm->desc_busy[i] = 0;
        }
    }
}

/* The words of the descriptor temporaries stay theirs from statement to statement. */
static void desc_keep(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < rm->ndesc; i++)
    {
        rm->desc_busy[i] = rm->desc_held[i];
        em->slot[temp_index(em, rm->desc_at[i])] = 2;
    }
}

/* Three words of the frame taken for the rest of the routine: never given back, not even
 * at the next statement (the descriptor of a REFERENCE array argument, probe
 * tests/oracle/be AQ08). Always new words: one that was given back is not taken again,
 * as PLANC-500 G took new words for each of the five arrays of AQ08. */
static int desc_hold(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int k;
    if (rm->ndesc >= (int)(sizeof rm->desc_at / sizeof rm->desc_at[0]))
    {
        limit_hit("more words of temporaries in one routine than the back end has room for");
        return rm->desc_at[rm->ndesc - 1]; /* as in desc_take */
    }
    k = temp_new(em, 12, 2); /* one temporary of twelve bytes */
    rm->desc_at[rm->ndesc] = (int)em->temp_base + (int)em->slot_at[k];
    rm->desc_busy[rm->ndesc] = 1;
    rm->desc_held[rm->ndesc] = 1;
    return rm->desc_at[rm->ndesc++];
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
 * Limit: the part result is stored in its own size, into a temporary of that size
 *   (measured for a halfword in round seven: tests/oracle/be TS01 "halves" line 64,
 *   "fh(h) + fh(h + 1)": H1 =: B.44B before the second CALL, H1 + B.44B behind it; for a
 *   byte: "hhww" line 40, BY2 =: B.46B).
 */
static void savrg(emitter *em, int i)
{
    struct regmem *rm = rm_of(em);
    char rn[16];
    if (rm->ent[i].kind == WH_VALUE && rm->ent[i].val)
    {
        value *v = rm->ent[i].val;
        int t = temp_take(em, v->size);
        out(em, "        %s =: b.%d\n", regname(v->size, i, rn, sizeof rn), t);
        /* the host program keeps it in the same frame word (the offset is made the true
         * one in frame_rewrite, emit.c): a handler that takes the word for its own part
         * result overwrites it there too (FL04, byte-differences 32) */
        if (v->node)
        {
            ir_facts_add(fact_sink, v->node, IR_FACT_WORD, t, v->size, NULL);
        }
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
static int giveout_in(emitter *em, int first)
{
    struct regmem *rm = rm_of(em);
    int64_t best = em->pos;
    int i;
    int pick = 0;
    /* `first` is E_W1 or E_F1: the floating registers are given out by the same rule,
     * among themselves (BUGS.md B3: probe RL02 lines 6 to 9 take F1, F2, F1, F2 as the
     * stamp rule says) */
    for (i = first; i < first + limit_registers; i++)
    {
        if (!rm->busy[i])
        {
            pick = i;
            break;
        }
    }
    if (!pick)
    {
        limit_hit("no register is free for a part result");
        pick = first; /* a register of the right kind, so that no table is read out of
                         its range; the statement's code is wrong and is thrown away */
    }
    for (i = first; i <= first + 3; i++)
    {
        if (rm->stamp[i] < best && !rm->busy[i])
        {
            best = rm->stamp[i];
            pick = i;
        }
    }
    savrg(em, pick);
    rm->stamp[pick] = em->pos;
    return pick;
}

/* The integer registers W1..W4: what every caller before REAL meant. */
#define giveout(em) giveout_in((em), E_W1)

/* ---- values --------------------------------------------------------------------------- */

static void val_const(value *v, int64_t k)
{
    memset(v, 0, sizeof *v);
    v->kind = V_CONST;
    v->size = 4;
    v->k = k;
    v->temp = -1;
}

/* The register that holds the enumeration literal `lit` as loaded in `size` bytes, or 0
 * (src_text, load_value). */
static int find_lit(struct regmem *rm, const void *lit, int size)
{
    int i;
    for (i = E_W1; i <= E_W4; i++)
    {
        if (rm->ent[i].kind == WH_CONST && rm->ent[i].lit == lit && rm->ent[i].size == size)
        {
            return i;
        }
    }
    return 0;
}

static void val_leaf(value *v, const ir_expr *e)
{
    memset(v, 0, sizeof *v);
    v->kind = V_MEM;
    v->size = (int)e->size;
    v->temp = -1;
    v->leaf = e;
    v->real = e->real;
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
    v->real = r >= E_F1 ? (size == 8 ? IR_REAL_D : IR_REAL_F) : 0;
    v->temp = -1;
    rm->ent[r].kind = WH_VALUE;
    rm->ent[r].val = v;
    rm->diff[r] = 0;
    rm->kept[r] = 0;
    if (r == E_W1)
    {
        rm->native_w1 = 0;
    }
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
static const char *asm_place(emitter *em, const ir_expr *p, value *inner, char *buf, size_t cap);

static int addr_load(emitter *em, value *v, int wanted);
static void eval_src(emitter *em, const ir_expr *e, value *res);

static const char *src_text(emitter *em, const value *v, char *buf, size_t cap)
{
    int r = 0;
    if (v->kind == V_CONST && v->lit)
    {
        r = find_lit(rm_of(em), v->lit, v->size);
    }
    if (r != 0)
    {
        /*
         * AN ENUMERATION LITERAL THAT A REGISTER HOLDS IS THAT REGISTER
         *
         * Rule: a literal ("blue") that was loaded into a register and not overwritten is
         *   used from the register at its next use as a source operand: "blue =: v.pe"
         *   (W1 := 2B; W1 PUTBF ..) and then "IF c = blue" is W COMP2 c,W1. A number is
         *   never found again (RM08); only a literal has an identity (a symbol).
         * Evidence: probe tests/oracle/be PKU07 line 24 (real W COMP2 c,W1, program 44B).
         *   Behind a store into a DATA-ELEMENT ("blue =: c1 =: c2", probe NW03) the literal
         *   is loaded again: there is no register behind a W MOVE.
         * Limit: the size of the register's load and of the use must be the same; whether a
         *   literal loaded as a byte is found for a word use was not measured.
         */
        snprintf(buf, cap, "r%d", ORD(r));
    }
    else if (v->kind == V_CONST && v->raw)
    {
        if (v->real == IR_REAL_D)
        {
            /* the 8-byte constant of a D instruction: the instruction is written as bytes
             * (emit.c, raw_d8_line) */
            snprintf(buf, cap, "$d8:%016" PRIX64, (uint64_t)v->k);
        }
        else
        {
            /* the float word as the 4-byte constant of an F instruction (nd500-as writes a
             * constant of four bytes as it is, without the conversion of table 13) */
            /* (":w" keeps the word four bytes long: nd500-as writes 0xFFFFFFFF, the largest
             * negative number, as the 6-bit constant 3F otherwise - RL32, "-1.0 / 0.0") */
            snprintf(buf, cap, "$0x%08" PRIX32 "%s", (uint32_t)v->k,
                     (uint32_t)v->k >= UINT32_C(0xFFFF8000) ? ":w" : "");
        }
    }
    else if (v->kind == V_CONST)
    {
        snprintf(buf, cap, "$%" PRId64, v->k);
    }
    else if (v->kind == V_REG)
    {
        snprintf(buf, cap, "r%d", ORD(v->reg));
    }
    else if (v->place && v->place->kind == IRX_ADDR)
    {
        /* an address that waited (addr_lazy) can only be used from a register */
        snprintf(buf, cap, "r%d", addr_load(em, (value *)v, 0) - E_W1 + 1);
    }
    else if (v->place)
    {
        asm_place(em, v->place, v->inner, buf, cap); /* loads its index or base now */
    }
    else
    {
        r = v->leaf ? find_elem(rm_of(em), v->leaf) : 0;
        if (r != 0)
        {
            snprintf(buf, cap, "r%d", ORD(r));
            fact_read(em, v->leaf, r);
        }
        else
        {
            snprintf(buf, cap, "%s", v->text);
        }
    }
    return buf;
}

/* The value has been used: a part result gives its register or its temporary back. */
static void consume(emitter *em, value *v)
{
    struct regmem *rm = rm_of(em);
    if (v->kind == V_REG && rm->ent[v->reg].kind == WH_VALUE && rm->ent[v->reg].val == v)
    {
        rm->ent[v->reg].kind = WH_NONE;
        rm->ent[v->reg].val = NULL;
    }
    else if (v->kind == V_MEM && v->temp >= 0)
    {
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
/* 1 if the index or the pointer of the place v stands for lives in register `reg`: a
 * part result there, or a data-element that register holds (load_value, the test of
 * 0801A64F-0801A685). */
static int place_in_reg(struct regmem *rm, const value *v, int reg)
{
    const ir_expr *p = v->place;
    const ir_expr *x;
    if (v->inner && v->inner->kind == V_REG && v->inner->reg == reg)
    {
        return 1;
    }
    x = p->kind == IRX_ELEM || p->kind == IRX_BIT || p->kind == IRX_BITELEM ? p->b
        : p->kind == IRX_AT                                                 ? p->a
                                                                            : NULL;
    return x && (x->kind == IRX_LOCAL || x->kind == IRX_VAR) && find_elem(rm, x) == reg;
}

/* What the parts of load_value share. */
typedef struct
{
    char src[96];
    int r;
    int dst;
    int zext;
    int copied_diff;
} load_state;

/* load_value: the register the value goes into. */
static void load_pick_dst(emitter *em, value *v, int wanted, load_state *ls)
{
    struct regmem *rm = rm_of(em);

    if (wanted)
    {
        /*
         * A WANTED REGISTER IS NOT EMPTIED FIRST FOR AN INDEXED OPERAND
         *
         * Rule: when the value must come into one named register (the out-value of
         *   RETURN, the in-value of a call) and it is an array element or lies behind a
         *   pointer, the register keeps its entry and its stamp until the load is
         *   written, and it is not kept out of the way while the operand is put
         *   together - unless the index or the pointer itself lives in that register.
         *   So an index that must be loaded takes the register with the lowest stamp,
         *   which may be the wanted register itself.
         * Why: PLANC-500 G's load routine. For a wanted register it does not call
         *   GIREG (0801A60B), so nothing stamps the register or marks it in use; it
         *   calls SAVRG for it (0801A687, 0801A695) for a symbol and for every node
         *   that is not indexed (KIND 8) and not through a pointer (KIND 7) - and for
         *   those two only when the index (offset 12) or the pointer (offset E) is in
         *   that very register (0801A64F-0801A685); the stamp is written after the
         *   load (0801A70F). A register GIREG gave is stamped at once (0801C029),
         *   which is why the index goes to the NEXT register there.
         * Evidence: tests/oracle/be RM15 line 17, "wa(j) RETURN" with no register in
         *   use: W1 := j; W1 := wa(W1) (ours wrote W2 := j; W1 := wa(W2)), and line 22,
         *   "v(1) RETURN" of an array parameter: W1 := 1B; W1 := IND(B.24B)(W1); the
         *   chat server at 32175B. BE12 line 31, "b(k) RETURN" of a BYTE element, is
         *   W2 := k; BY1 := IND(B.24B)(W2): there the value is a conversion, which is
         *   loaded with no wanted register (GIREG gives W1, stamped) before RETURN asks
         *   for W1.
         * Limit: a part result that waits in the wanted register is still saved here
         *   first - the real routine would write over it, and no case of that was
         *   seen. Otherwise it only picks the register of the index.
         */
        ls->dst = wanted;
        if (ls->r || !(v->kind == V_MEM && v->place && v->temp < 0) ||
            place_in_reg(rm, v, wanted) || rm->ent[wanted].kind == WH_VALUE)
        {
            savrg(em, wanted);
        }
    }
    else if (!ls->r && !rm->pk_value_first && packed_base_first(v))
    {
        ls->dst = 0; /* given out inside packed_load_first, behind the index (PKR06) */
    }
    else
    {
        ls->dst = giveout_in(em, REGFIRST(v->real));
    }
}

/* load_value: the source operand is made and the load is written. */
static void load_write_source(emitter *em, value *v, int wanted, load_state *ls)
{
    struct regmem *rm = rm_of(em);
    char rn[16];

    /* The source operand is made AFTER the register is picked: the index of an array
     * element is loaded while the load instruction is put together, so it gets the NEXT
     * register and stands in front of the load (probe GEN08 line 12: W2 := 1B;
     * W1 := IND(B.24B)(W2); PT02 line 16: W3 := 1B; W2 := B.24B(W3)). The picked register
     * is kept out of that. A value SAVRG has just moved into the frame is read from
     * there (its text was changed). */
    /* (a wanted register: see the block above - not stamped, not kept out of the way) */
    if (wanted && !ls->r)
    {
        if (packed_load(em, v, ls->dst, &ls->zext))
        { /* packed.inc: it wrote the read itself */
            rm->stamp[ls->dst] = em->pos;
            return;
        }
        src_text(em, v, ls->src, sizeof ls->src);
        rm->stamp[ls->dst] = em->pos;
    }
    else if (wanted)
    {
        rm->stamp[ls->dst] = em->pos;
    }
    else if (!ls->r && !ls->dst)
    {
        packed_load_first(em, v, &ls->dst, &ls->zext); /* packed.inc: as above, register last */
        return;
    }
    else if (!ls->r && packed_load(em, v, ls->dst, &ls->zext)) /* packed.inc: as above */
    {
        return;
    }
    else if (!ls->r)
    {
        int was = rm->busy[ls->dst];
        rm->busy[ls->dst] = 1;
        rm->loading = ls->dst;
        src_text(em, v, ls->src, sizeof ls->src);
        rm->loading = 0;
        rm->busy[ls->dst] = was;
    }
    /* a constant is loaded as a word, unless the caller gave it the size of the place it
     * goes to (val_store, probe BE05 line 62) */
    out(em, "        %s := %s\n", regname(v->size, ls->dst, rn, sizeof rn), ls->src);
    if (v->size < 4)
    {
        ls->zext = v->size;
    }
}

/* load_value: what the tables hold after the load. */
static void load_finish(emitter *em, value *v, load_state *ls)
{
    struct regmem *rm = rm_of(em);

    if (v->kind == V_REG)
    {
        consume(em, v);
        take(em, v, ls->dst, v->size);
    }
    else if (v->kind == V_MEM && v->leaf && v->leaf->rec_addr)
    {
        take(em, v, ls->dst, v->size); /* an address: a part result, not the pointer */
    }
    else if (v->kind == V_MEM && v->leaf)
    {
        remember(rm, ls->dst, v->leaf);
        /* the register holds the value of this read: what the data-element held, or what
         * the register it was copied from held (copied_diff) */
        rm->diff[ls->dst] = ls->copied_diff;
        fact_keep(em, v->leaf, ls->dst, 4);
    }
    else if (v->kind == V_MEM)
    {
        int size = v->size;
        consume(em, v);
        take(em, v, ls->dst, size);
    }
    else
    {
        /*
         * A REGISTER THAT WAS LOADED WITH A CONSTANT IS NOT EMPTY
         *
         * Rule: after "Wn := constant" the entry of the register names that load. Nothing
         *   ever finds it there (a constant is loaded again at every use, probe RM08);
         *   but where two states of the registers are compared - at a label - the entry
         *   counts as something, so a register that held a constant at the jump and was
         *   emptied by a call on the way to the label is cleared WITH ITS STAMP there and
         *   is the first to be given out behind the label.
         * Why: PLANC-500 G's load routine writes the operand's symbol into the entry for
         *   every leaf (0801A6F1), and a constant is a leaf with a symbol of its own
         *   (kind 2, 08014527); GENLDEF clears entry and stamp of every register whose
         *   entry differs from the label's record (0801A11D-0801A144). With the entry
         *   left empty here the register kept the stamp the call gave it, and the next
         *   value went to W2 where the real compiler takes W1.
         * Evidence: tests/oracle/be SC04 lines 35 and 36 - "IF 250 IN ws THEN p(4) ENDIF;
         *   i + 1 INSERT s1": BY3 := 372B .. CALL .. then W1 := i (ours wrote W2 := i);
         *   SC03 lines 32 and 33, H1 := 442B behind such an IF.
         * Limit: only the comparison at labels uses it. It cannot change what a program
         *   computes: the entry is never taken for a value.
         */
        rm->ent[ls->dst].kind = WH_CONST;
        rm->ent[ls->dst].var = NULL;
        rm->ent[ls->dst].val = NULL;
        rm->ent[ls->dst].at = em->pos;
        rm->ent[ls->dst].lit = v->kind == V_CONST ? v->lit : NULL;
        rm->ent[ls->dst].size = v->size;
    }
    rm->zext[ls->dst] = ls->zext;
    rm->stamp[ls->dst] = em->pos;
    if (ls->dst == E_W1 && rm->ent[ls->dst].kind == WH_CONST)
    {
        rm->native_w1 = 0; /* (the other kinds went through remember or take) */
    }
}

static int load_value(emitter *em, value *v, int wanted)
{
    struct regmem *rm = rm_of(em);
    load_state ls;

    ls.r = 0;
    ls.zext = 4;
    ls.copied_diff = 0;

    if (v->kind == V_MEM && v->place && v->place->kind == IRX_ADDR)
    {
        return addr_load(em, v, wanted); /* an address that waited: addr_lazy */
    }
    if (v->kind == V_REG)
    {
        ls.r = v->reg;
    }
    else if (v->kind == V_MEM && v->leaf)
    {
        ls.r = find_elem(rm, v->leaf);
    }
    /* (the address of a record given as a pointer - ir.h, rec_addr - is brought into a
     * register of its own also when a register holds the pointer: tests/oracle/be BE26
     * line 56, "ADDR r1 =: rp; OUTPUT(1,'I8',sum(IND(rp)))": W2 =: rp; ..; W3 := W2;
     * R := B.10B; W3 =: R.24B. The address is a node of its own, addr_load.) */
    /* (with the register asked for by number and the pointer in that very register
     * nothing is written: a load of a register into itself is left out, ASSM
     * 0801B0D3 - "@ RETURN" with a record in-value is only RET, probe GEN08 line 24) */
    if (ls.r && (!wanted || ls.r == wanted) &&
        !(v->kind == V_MEM && v->leaf && v->leaf->rec_addr && !wanted))
    {
        rm->stamp[ls.r] = em->pos;
        if (v->kind == V_MEM && v->leaf)
        {
            fact_read(em, v->leaf, ls.r); /* the read is the register as it is */
        }
        return ls.r;
    }
    if (ls.r)
    {
        snprintf(ls.src, sizeof ls.src, "r%d", ORD(ls.r));
        ls.zext = rm->zext[ls.r];
        if (v->kind == V_MEM && v->leaf)
        {
            fact_read(em, v->leaf, ls.r); /* copied from the register that holds it */
            ls.copied_diff = rm->diff[ls.r];
        }
    }
    load_pick_dst(em, v, wanted, &ls);
    load_write_source(em, v, wanted, &ls);
    load_finish(em, v, &ls);
    return ls.dst;
}

static void eval(emitter *em, const ir_expr *e, value *res);

/* ---- labels and jumps ------------------------------------------------------------------ */

static int same_what(const what *a, const what *b)
{
    if (a->kind != b->kind)
    {
        return 0;
    }
    if (a->kind == WH_ELEM)
    {
        return a->var == b->var && a->at == b->at && a->size == b->size;
    }
    if (a->kind == WH_ADDR)
    {
        return a->var == b->var;
    }
    if (a->kind == WH_CONST)
    {
        return a->at == b->at; /* the same load, nothing in between took the register */
    }
    return a->kind == WH_NONE; /* a part result is never carried over a jump */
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
    {
        return;
    }
    for (i = 0; i < E_COUNT; i++)
    {
        what w = rm->ent[i];
        if (w.kind == WH_VALUE)
        {
            w.kind = WH_NONE;
            w.val = NULL;
        }
        if (!ls->have)
        {
            ls->ent[i] = w;
            ls->zext[i] = rm->zext[i];
            ls->diff[i] = rm->diff[i];
            ls->kept[i] = rm->kept[i];
        }
        else
        {
            if (!same_what(&ls->ent[i], &w))
            {
                ls->ent[i].kind = WH_NONE;
            }
            if (rm->zext[i] > ls->zext[i])
            {
                ls->zext[i] = rm->zext[i];
            }
            ls->diff[i] |= rm->diff[i];
            ls->kept[i] &= rm->kept[i];
        }
    }
    ls->native_w1 = ls->have ? ls->native_w1 & rm->native_w1 : rm->native_w1;
    ls->have = 1;
}

/* (label_poison stood here: "the old code wrote jumps to this label that jump_note did not
 * see: nothing is known". Its one caller was the set membership test, which the register
 * memory writes itself since round four - val_jump, IRX_BIT - so every jump to a label of
 * the intermediate form goes through jump_note now.) */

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
    if (!ls || !ls->have || ls->back)
    {
        forget_everything(em);
        rm->go_pos = -1;
        return;
    }
    for (i = 0; i < E_COUNT; i++)
    {
        what w = rm->ent[i];
        rm->busy[i] = 0;
        if (w.kind == WH_VALUE)
        {
            w.kind = WH_NONE;
        }
        if (!same_what(&ls->ent[i], &w))
        {
            forget(rm, i);
        }
        else
        {
            if (ls->zext[i] > rm->zext[i])
            {
                rm->zext[i] = ls->zext[i];
            }
            rm->diff[i] |= ls->diff[i];
            rm->kept[i] &= ls->kept[i];
        }
    }
    rm->native_w1 &= ls->native_w1;
    if (rm->go_pos == em->pos)
    {
        rm->go_pos = -1;
        rm->native_w1 = ls->native_w1;
        for (i = 0; i < E_COUNT; i++)
        {
            rm->ent[i] = ls->ent[i];
            rm->zext[i] = ls->zext[i];
            rm->diff[i] = ls->diff[i];
            rm->kept[i] = ls->kept[i];
            if (rm->ent[i].kind != WH_NONE)
            {
                rm->stamp[i] = em->pos;
            }
        }
    }
}

/* Marks the labels of the routine that a jump from further down reaches. */
static void label_scan(emitter *em, const ir_routine *rt)
{
    struct regmem *rm = rm_of(em);
    const ir_stmt *s;
    uint8_t *seen;
    int n = rt->nlabels > 0 ? rt->nlabels : 1;

    free(rm->lab);
    rm->lab = calloc((size_t)n, sizeof *rm->lab);
    seen = calloc((size_t)n, 1);
    if (!rm->lab || !seen)
    {
        free(seen);
        free(rm->lab);
        rm->lab = NULL;
        rm->nlab = 0;
        limit_memory(); /* no statement is written after this (make_body) */
        return;
    }
    rm->nlab = n;
    for (s = rt->body; s; s = s->next)
    {
        if (s->label < 0 || s->label >= n)
        {
            continue;
        }
        if (s->kind == IRS_LABEL || s->kind == IRS_SUB_ENTRY)
        {
            seen[s->label] = 1;
        }
        else if ((s->kind == IRS_JUMP || s->kind == IRS_INLINE_RETURN ||
                  s->kind == IRS_JUMP_IF || s->kind == IRS_JUMP_UNLESS ||
                  s->kind == IRS_LOOP_UP || s->kind == IRS_LOOP_DOWN || s->kind == IRS_ASM) &&
                 seen[s->label])
        {
            rm->lab[s->label].back = 1;
        }
    }
    free(seen);
}

static label_state *label_of(emitter *em, int label)
{
    struct regmem *rm = rm_of(em);
    return label >= 0 && label < rm->nlab ? &rm->lab[label] : NULL;
}

/* ---- places that need a register ------------------------------------------------------- */

static void eval(emitter *em, const ir_expr *e, value *res);
static void call_clobber(emitter *em);
static void call_done(emitter *em);

/*
 * STORAGE THAT NEEDS A REGISTER TO BE REACHED - how PLANC-500 G writes it as an operand
 *
 * Read in the real compiler (docs/be-nd500/byte-differences.md section 9): the operand
 * routines 0801ACCE (indexed), 0801AAFE (through a pointer), PACKS 0801B52C with the base
 * routine 080145D8 (a component of a record). Measured with the probes tests/oracle/be
 * PT01, PT02, and seen in GEN08, GEN34, USE02, BE26, DCL13.
 *
 * An array element a(i)
 *   The index is brought into a register - 0801A5D7(index, 0) at 0801AE18: the register it
 *   is in already, else the one GIREG gives - also when it is a constant (PT02 line 35:
 *   W3 := 1B; W2 + ia(W3)). The element is then the operand
 *       array of the module        sym(Wn)            (0801AE4E)
 *       array in the frame         B.d(Wn)            (0801A3A0)
 *       descriptor in the frame    IND(B.d)(Wn)       (0801A419: an array parameter)
 *       array pointer of the module   W MOVE ap,B.t first, then IND(B.t)(Wn)
 *                                  (0801AD6D-0801AE04: the address is taken BEFORE the
 *                                  index is loaded; the word B.t is free again at once)
 *       array inside a module record  Wm LADDR R.offset; Wm =: B.t, then IND(B.t)(Wn)
 *                                  (GEN22 line 21; ir.h shape 1 on the array)
 *   A data-element that was loaded as an index stays known in its register (PT02 lines 14
 *   and 15: W1 := k once for two statements); a part result is used up.
 *
 * A component of a record of the module, rec.x  (ir.h, shape 1)
 *   Always through R: R := address of the record, then R.offset - unless R still holds
 *   that address (entry 3 = the record, 080146C9). PT02 lines 22 to 24.
 *
 * A component through a pointer, p.x  (shape 1)
 *   p is a data-element that a register W1..W4 holds: that register is the base, Wn.offset,
 *   and its stamp is renewed (080146A1-080146BC; USE02 line 17: W MOVE 6B,W1.4B). With
 *   the offset 0 and p in the frame the operand is IND(B.p) (0801B565-0801B61E; USE02:
 *   W MOVE 5B,IND(B.30B)). Else R: R := p unless R holds p, then R.offset (BE26).
 *   p is worked out (not a data-element): R := value, and R is not remembered (08014709).
 *
 * IND(pointer) and a VAR parameter  (shape 0)
 *   The pointer is a word of the frame: IND(B.p), whatever the registers hold (0801AB95;
 *   GEN34 line 6). Else R := pointer - from the register that holds it, if one does
 *   (PT01 line 10: R := W1) - then R.0B, and R is forgotten (0801AC5F; PT01 line 14 loads
 *   R twice in one statement).
 *
 * Limit: asm_place loads registers and must be called at the place of the instruction that
 *   uses the operand - for a two-operand instruction in the order the real compiler takes
 *   them (see val_store). It never changes what is read or written, only through which
 *   register. An index out of the bounds of its array is taken not to happen (as the real
 *   compiler does): see store_note.
 */
static void base_record(emitter *em, const ir_var *var)
{
    struct regmem *rm = rm_of(em);
    ir_expr x;
    char name[96];
    if (rm->ent[E_R].kind == WH_ADDR && rm->ent[E_R].var == var)
    {
        return;
    }
    memset(&x, 0, sizeof x);
    x.kind = IRX_VAR;
    x.var = (ir_var *)var;
    sym_text(&x, name, sizeof name);
    out(em, "        r := $%s\n", name);
    forget(rm, E_R);
    rm->ent[E_R].kind = WH_ADDR;
    rm->ent[E_R].var = var;
}

/* Is the pointer of IRX_AT a plain data-element (a leaf of the real compiler's tree)? */
static int ptr_is_leaf(const ir_expr *p)
{
    return is_place(p->a) && p->a->size == 4 && p->a->shape == 0;
}

/*
 * THE INDEX OR POINTER OF A PLACE IS WORKED OUT WHERE THE PLACE IS MET
 *
 * Rule: when the index of an element, or the pointer of IND / of a component, is an
 *   operation ("r.h(k - 2)", "IND(p + 4)"), its code is written at once - where the place
 *   stands in the statement - and the result waits in its register (or, if that is taken
 *   away, in a word of the frame). Only a constant, a data-element or another place as
 *   index or pointer is loaded late, by asm_place.
 * Why: PLANC-500 G's tree walker (080116EF; a store at 08011965-08011A25, an indexed
 *   operand at 08011A2F) works out the source of a store, then the operations inside its
 *   destination, and only then calls the store routine, which loads a source that is a
 *   data-element. Done the other way round "k =: r.h(k - 2)" would load k for the store
 *   and then use that very register for k - 2: the wrong value would be stored.
 * Limit: the result lives in a pool of the statement (statement_begin empties it), because
 *   SAVRG must be able to find and change it.
 */
static void row_desc_build(emitter *em, const ir_expr *x, int t);

static value *place_inner(emitter *em, const ir_expr *p)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *x = p->kind == IRX_ELEM ? p->b : p->kind == IRX_AT ? p->a : NULL;
    value *v;
    /* An element of an array that is a component: what the record's address needs is
     * worked out first, then the index (tests/oracle/be RC02 line 68,
     * "ra(i).cv(j + 1) =: x": W2 := i; W2 * 21B; W3 := j; W3 + 1B; BY RLADDR ra(W2);
     * W4 LADDR R.4B; W4 =: B.50B; W MOVE IND(B.50B)(W3),x). */
    /*
     * AN INDEX ON A ROW OF AN ARRAY OF ARRAYS: THE ROW'S DESCRIPTOR FIRST
     *
     * Rule: for "t(2) (3)" (ir.h, IRX_ROW_DESC) the descriptor of the row is built before
     *   the register for the value is given out; the index of the element is loaded after
     *   it.
     * Evidence: PLANC-500 G, tests/oracle exp QF10 line 9 (W1 last used in line 8):
     *   W3 := 10B; W2 LADDR t(W3); W2 =: B.24B; W1 := 3B; W4 := IND(B.24B)(W1) - the value
     *   register W4 was given out before W1, which was older.
     */
    if (p->kind == IRX_ELEM && p->a->kind == IRX_ROW_DESC)
    {
        rm->rowd_slot = desc_take(em);
        row_desc_build(em, p->a->a, rm->rowd_slot);
        rm->rowd_node = p->a;
    }
    v = NULL;
    if (p->kind == IRX_ELEM && p->a->kind == IRX_AT)
    {
        v = place_inner(em, p->a);
    }
    if (v != NULL)
    {
        if (rm->nbinner >= (int)(sizeof rm->binner / sizeof rm->binner[0]))
        {
            limit_hit("more than 64 indexed operands with a worked-out index in one statement");
        }
        else
        {
            rm->binner[rm->nbinner].base = p->a;
            rm->binner[rm->nbinner++].val = v;
        }
    }
    /* Through BY RLADDR (is_rladdr): what needs code lies inside the place whose
     * address goes into R - the index of the array of records, or the pointer of the
     * outer record. */
    if (p->kind == IRX_AT && is_rladdr(x))
    {
        const ir_expr *q = x->a;
        if (q->kind == IRX_AT)
        {
            return place_inner(em, q);
        }
        if (q->kind != IRX_ELEM)
        {
            return NULL;
        }
        x = q->b;
    }
    if (!x || x->kind == IRX_CONST || x->kind == IRX_VAR ||
        (x->kind == IRX_LOCAL && x->shape != 2) || x->kind == IRX_ELEM || x->kind == IRX_AT ||
        (x->kind == IRX_ADDR && x->a->kind == IRX_VAR && x->a->shape != 1))
    {
        return NULL; /* (the last: an address constant, see asm_place) */
    }
    if (rm->npool >= limit_indexed)
    {
        limit_hit("more than 64 indexed operands with a worked-out index in one statement");
    }
    v = pool_next(rm);
    eval(em, x, v);
    return v;
}

/* asm_place: BY RLADDR with the index of an element in a register (q is the element). */
static void asm_rladdr_elem(emitter *em, const ir_expr *q, value *inner)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];
    value v;
    int r;

    /*
     * THE CONTROL VARIABLE OF A FOR IN AN ELEMENT: ONE REGISTER FOR THE INDEX
     *
     * Rule: for the component named by the FOR variable (pin_want, ir.h
     *   pin_index) the index of the element is loaded once, at the first BY
     *   RLADDR of the step at the end of the loop, and the same register is
     *   used by every later BY RLADDR of the step and of the compare behind
     *   it. Anywhere else each place loads its own index.
     * Evidence: tests/oracle/be PKV09, "FOR va(2).py IN 1:4": W3 := 4B; BY
     *   RLADDR va(W3); W2 GETBF; W2 + 1B; BY RLADDR va(W3); W2 PUTBF; BY RLADDR
     *   va(W3); W4 GETBF; H4 COMP 4B; IF <= GO. A plain statement does not
     *   share (PKV30: "va(2).py + 1 =: va(2).py" loads W4, then W1).
     * Limit: an index that is a constant or a data-element (no pool value).
     */
    if (rm->pin_want && !inner && rm->pin_reg)
    {
        r = rm->pin_reg;
        rm->stamp[r] = em->pos;
    }
    else
    {
        if (!inner)
        {
            eval(em, q->b, &v);
            inner = &v;
        }
        r = load_value(em, inner, 0);
        consume(em, inner);
        if (rm->pin_want && inner == &v)
        {
            rm->pin_reg = r;
            rm->pin_left = 1;
            rm->busy[r] = 1;
        }
    }
    if (q->a->kind == IRX_VAR)
    {
        sym_text(q->a, tmp, sizeof tmp);
    }
    else if (q->a->kind == IRX_DESC)
    {
        snprintf(tmp, sizeof tmp, "ind(b.%" PRId64 ")", (int64_t)q->a->value);
    }
    else
    {
        snprintf(tmp, sizeof tmp, "b.%" PRId64, (int64_t)q->a->value);
    }
    out(em, "        by rladdr %s(r%d)\n", tmp, r - E_W1 + 1);
}

/* asm_place: a component reached through BY RLADDR (is_rladdr). */
static const char *asm_at_rladdr(emitter *em, const ir_expr *p, value *inner, char *buf, size_t cap)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];

    /* R := the address of the record, with BY RLADDR (is_rladdr has the rule,
     * the reading and the probes). R forgets what it held BEFORE the operand is
     * put together, so an outer record is always loaded again. */
    const ir_expr *q = p->a->a;
    int was_loading = rm->loading;
    rm->loading = 0;
    forget(rm, E_R);
    /*
     * A RECORD INSIDE A RECORD: THE REGISTER THAT IS BEING LOADED LOSES ITS STAMP
     *
     * Rule: when the operand of a load is a component of a record that is
     *   itself a component, the register GIREG has just given for the load is
     *   no longer kept out of the way while the operand is put together: an
     *   index that must be loaded for it goes into that same register.
     * Why: PLANC-500 G. Measured; the place was read but not understood: for
     *   a record that is a component the address routine (0801A71B, node kind
     *   0) asks which register holds that node and sends it through SAVRG
     *   before it writes the operand (0801AACF-0801AAEB), which clears entry
     *   and stamp - how the register of the load comes to hold that node was
     *   not found.
     * Evidence: tests/oracle/be RC03 routine "nidx" - line 19, "p(ra(2).cin.ia)"
     *   as the first statement: W1 := 30B; BY RLADDR ra(W1); BY RLADDR R.4B;
     *   W1 := R.0B; line 20, "ra(2).cin.ia + 1 =: x" behind a call:
     *   W2 := 30B; ..; W2 := R.0B - where the component of the element
     *   itself has two registers (line 21, "ra(2).ca + 1 =: x": W4 := 30B;
     *   BY RLADDR ra(W4); W3 := R.0B) and a store has two (RC01 line 79:
     *   W3 := 14B; W4 := 100B; BY RLADDR ra(W4); BY RLADDR R.10B; W3 =: R.0B:
     *   there the store keeps its register in use).
     * Limit: which register an index gets cannot change what a program
     *   computes: the index is used up by BY RLADDR before the load is
     *   written. The register of the LADDR of an array keeps its stamp (RC02
     *   line 69, "w1.in1.cv(j) =: x": R := address of w1; BY RLADDR R.4B;
     *   W1 LADDR R.4B; W1 =: B.50B; W2 := j) - whether an index inside that
     *   chain would take it is not measured. Not measured either: a register
     *   a caller asked for by number.
     */
    if (was_loading && q->kind != IRX_ELEM)
    {
        rm->stamp[was_loading] = 0;
        rm->busy[was_loading] = 0;
    }
    if (q->kind == IRX_ELEM)
    {
        asm_rladdr_elem(em, q, inner);
    }
    else
    {
        asm_place(em, q, inner, tmp, sizeof tmp);
        out(em, "        by rladdr %s\n", tmp);
    }
    forget(rm, E_R);
    snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
    return buf;
}

/* asm_place: a component reached through a pointer that is a data-element. */
static const char *asm_at_leaf(emitter *em, const ir_expr *p, char *buf, size_t cap)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];
    int r;

    const ir_expr *a = p->a;
    r = find_elem(rm, a);
    if (r)
    {
        fact_read(em, a, r); /* the pointer as the register holds it */
    }
    if (p->shape != 1)
    { /* IND(pointer) */
        if (a->kind == IRX_LOCAL && p->value == 0)
        {
            snprintf(buf, cap, "ind(b.%" PRId64 ")", (int64_t)a->value);
            return buf;
        }
        if (r)
        {
            out(em, "        r := r%d\n", r - E_W1 + 1);
        }
        else
        {
            out(em, "        r := %s\n", operand(a, tmp, sizeof tmp));
        }
        forget(rm, E_R);
        snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
        return buf;
    }
    if (r)
    { /* the pointer is in Wn */
        rm->stamp[r] = em->pos;
        if (a->kind == IRX_LOCAL && p->value == 0)
        {
            snprintf(buf, cap, "ind(b.%" PRId64 ")", (int64_t)a->value);
        }
        else
        {
            snprintf(buf, cap, "r%d.%" PRId64, r - E_W1 + 1, (int64_t)p->value);
        }
        return buf;
    }
    if (!holds_elem(&rm->ent[E_R], a))
    {
        out(em, "        r := %s\n", operand(a, tmp, sizeof tmp));
        forget(rm, E_R);
        remember(rm, E_R, a);
    }
    snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
    return buf;
}

/* asm_place: a component reached through a pointer that is worked out. */
static const char *asm_at_pointer(emitter *em, const ir_expr *p, value *inner, char *buf,
                                  size_t cap)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];
    value v;

    /* the pointer is the address of a module data-element ("ADDR(x).c"): R := address
     * as a constant, and R is not remembered (probe DCL44 line 14: R := address;
     * H MOVE R.4B:S,..; then R := address again for the next statement) */
    if (!inner && p->a->kind == IRX_ADDR && p->a->a->kind == IRX_VAR && p->a->a->shape != 1)
    {
        sym_text(p->a->a, tmp, sizeof tmp);
        out(em, "        r := $%s\n", tmp);
        forget(rm, E_R);
        snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
        return buf;
    }
    /*
     * A POINTER THAT IS A COMPONENT OF A RECORD OF THE MODULE: R := RECORD AGAIN
     *
     * Rule: when the pointer of "rec.p.x" or "IND(rec.p)" is a component of a record of
     *   the module, the address of the record is loaded into R anew, even when R still
     *   holds it from an earlier statement; then R := R.offset of the pointer.
     * Why: that is the code PLANC-500 G writes; the routine that decides it was not read.
     * Evidence: tests/oracle/dcl FWD07 line 17 "xa.pb.vb + 1 =: n" behind line 16
     *   "ADDR(xb) =: xa.pb" (R := xa; W1 =: R.0B): R := xa; R := R.0B; W2 := R.0B.
     *   IND03 line 21 "IND(r.pc).v =: x" behind line 19, which stored through R = r:
     *   R := r; R := R.0B; W MOVE R.0B,x. In the same probe line 19 "IND(rp).pc =: r.pc"
     *   stores into r.pc with the R of line 17 kept: the component as a TARGET reuses R.
     * Limit: only the pointer of a component or of IND; a component that is not a
     *   pointer keeps using R as before (base_record).
     */
    if (!inner && p->a->kind == IRX_VAR && p->a->shape == 1)
    {
        forget(rm, E_R);
    }
    /*
     * A POINTER THAT IS A COMPONENT REACHED THROUGH A POINTER: R := THE FIRST POINTER AGAIN
     *
     * Rule: the same for "np.next.val": the pointer np is loaded into R anew, even when
     *   R holds it from the statement before; then R := R.offset of next.
     * Evidence: PLANC-500 G, tests/oracle/gen GEN23 line 18 "np.next.val =: x" behind
     *   line 17 "NIL =: np.next" (R := np; W STZ R.4B): R := np; R := R.4B;
     *   W MOVE R.0B,x.
     * Limit: one pointer component behind a pointer data-element was measured.
     */
    if (!inner && p->a->kind == IRX_AT)
    {
        forget(rm, E_R);
    }
    /* the pointer is worked out: R := value, nothing is remembered */
    if (!inner)
    {
        eval(em, p->a, &v);
        inner = &v;
    }
    src_text(em, inner, tmp, sizeof tmp);
    out(em, "        r := %s\n", tmp);
    consume(em, inner);
    forget(rm, E_R);
    /* a pointer read through R itself by IND(IND(pp)) ("R := R.0B"): R now holds a
     * part result of this statement (r_part; load_frees). NOT for a chain of record
     * components: "p(np.next.val)" is R := np; R := R.4B; W3 := R.0B; R := B.10B with
     * no store of R (tests/oracle/be BE18 line 60). The mixed forms - IND of a
     * component that is a pointer, a component behind IND(pp) - were not measured
     * and get no mark. */
    if (tmp[0] == 'r' && tmp[1] == '.' && p->shape != 1 && p->a->kind == IRX_AT && p->a->shape != 1)
    {
        rm->r_part = 1;
    }
    snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
    return buf;
}

/* asm_place: an element of an array. */
static const char *asm_elem(emitter *em, const ir_expr *p, value *inner, char *buf, size_t cap)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];
    value v;
    int r;

    const ir_expr *b = p->a;
    char base[96];
    int t = -1;
    if ((b->kind == IRX_VAR || b->kind == IRX_LOCAL || b->kind == IRX_AT) && b->shape == 1)
    {
        /*
         * AN ARRAY THAT IS A COMPONENT OF A RECORD
         *
         * Rule: the array is written as the component it is - R.offset behind
         *   R := record (or BY RLADDR ..), Wn.offset for a pointer a register
         *   holds, B.offset in a record that is a local - its address is taken
         *   with Wm LADDR into the register GIREG gives and stored into a word of
         *   the frame, and the element is reached through that word: IND(B.t)(Wn).
         *   The word is free again at once. The offset is that of the array's
         *   index 0, also when it lies in front of the record (below zero).
         * Why: PLANC-500 G (0801AD6D-0801AE04, 0801A915-0801A987).
         * Evidence: tests/oracle/gen GEN22 line 21 (a record of the module:
         *   W1 LADDR R.10B:S; W1 =: B.24B:S; W2 := 2B; W MOVE IND(B.24B)(W2),x) and
         *   line 27 (a pointer in W1: W2 LADDR W1.10B); tests/oracle/be BE35 line 19
         *   (a record parameter: R := B.24B; W2 LADDR R.30B; W2 =: B.40B), line 31 (a
         *   local record: W2 LADDR B.24B; W2 =: B.204B), line 37 (an element of an
         *   array of records: BY RLADDR B.70B(W4); W3 LADDR R.0B); RC01 lines 48 to
         *   52 (index 0 in front of the record: W1 LADDR R.37777777774B) and 55, 58
         *   (R is kept from one statement to the next: R := B.24B once).
         * Limit: an array of two dimensions inside a record is refused by the
         *   front end.
         */
        int ra;
        int k;
        char comp[96];
        value *binner = NULL;
        for (k = 0; k < rm->nbinner; k++)
        {
            if (rm->binner[k].base == b)
            {
                binner = rm->binner[k].val;
            }
        }
        /* The register of the LADDR is given out BEFORE the component is put
         * together (GIREG stamps it at once), so an index BY RLADDR needs takes the
         * next one: RC01 line 51, "ra(2).cv(j) =: y" with W3 the least lately used:
         * W4 := 100B; BY RLADDR ra(W4); W3 LADDR R.37777777774B. */
        ra = giveout(em);
        rm->busy[ra] = 1;
        asm_place(em, b, binner, comp, sizeof comp);
        rm->busy[ra] = 0;
        t = temp_take(em, 4);
        out(em, "        w%d laddr %s\n", ra - E_W1 + 1, comp);
        out(em, "        w%d =: b.%d\n", ra - E_W1 + 1, t);
        snprintf(base, sizeof base, "ind(b.%d)", t);
    }
    else if (b->kind == IRX_ROW_DESC)
    {
        /* one row of an array of arrays, "t(2) (3)" (ir.h, IRX_ROW_DESC): the row's
         * descriptor is built in a word triple of the frame and the element read through
         * its first word (PLANC-500 G, tests/oracle exp QF10: W MOVE 4B,B.34B;
         * W MOVE 1B,B.30B; W3 := 10B; W2 LADDR t(W3); W2 =: B.24B; W1 := 3B;
         * W4 := IND(B.24B)(W1)) */
        int d = rm->rowd_node == b ? rm->rowd_slot : -1;
        if (d < 0)
        {
            d = desc_take(em);
            row_desc_build(em, b->a, d);
        }
        rm->rowd_node = NULL;
        snprintf(base, sizeof base, "ind(b.%d)", d);
    }
    else if (b->kind == IRX_VAR)
    {
        sym_text(b, base, sizeof base);
    }
    else if (b->kind == IRX_LOCAL)
    {
        snprintf(base, sizeof base, "b.%" PRId64, (int64_t)b->value);
    }
    else if (!b->var)
    {
        snprintf(base, sizeof base, "ind(b.%" PRId64 ")", (int64_t)b->value);
    }
    else
    {
        t = temp_take(em, 4);
        sym_text(b, tmp, sizeof tmp);
        out(em, "        w move %s,b.%d\n", tmp, t);
        snprintf(base, sizeof base, "ind(b.%d)", t);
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

static const char *asm_place(emitter *em, const ir_expr *p, value *inner, char *buf, size_t cap)
{
    switch (p->kind)
    {
    case IRX_BITFIELD:
    case IRX_BITELEM:
        return packed_operand(em, p, inner, buf, cap); /* packed.inc */
    case IRX_VAR:
        if (p->shape != 1)
        {
            return operand(p, buf, cap);
        }
        base_record(em, p->var);
        snprintf(buf, cap, "r.%" PRId64, (int64_t)p->value);
        return buf;
    case IRX_AT:
        if (is_rladdr(p->a))
        {
            return asm_at_rladdr(em, p, inner, buf, cap);
        }
        if (ptr_is_leaf(p))
        {
            return asm_at_leaf(em, p, buf, cap);
        }
        return asm_at_pointer(em, p, inner, buf, cap);
    case IRX_ELEM:
        return asm_elem(em, p, inner, buf, cap);
    default:
        return operand(p, buf, cap);
    }
}

static void val_place(emitter *em, value *v, const ir_expr *e)
{
    value *inner = place_inner(em, e);
    memset(v, 0, sizeof *v);
    v->kind = V_MEM;
    v->size = (int)e->size;
    v->temp = -1;
    v->place = e;
    v->real = e->real;
    v->inner = inner;
    v->based = e->kind != IRX_ELEM && e->shape == 1;
}

/* An array element whose array lies at a known place and whose index is a constant, a
 * data-element or an operation: the only kind of element PLANC-500 G lets stand in a MOVE
 * (0801C244-0801C2AD and 0801C2B0-0801C354: KIND 8 with a KIND 0 base and a KIND 0 index).
 * An index that is an operation has been worked out by then and is such a node (probe BE10
 * line 35, "p(ia(i + 1))": W2 + 1B; R := B.10B; W MOVE ia(W2),R.24B:S); an index that is
 * itself an element, a component or IND is not. An array that is a component of a module
 * record counts as a source - it is then an operand "with a base" (GEN22 line 21 is a
 * MOVE) - and never as a destination (0801C377). */
static int simple_elem(const ir_expr *p, int as_dst)
{
    /* (an array that is a component of a record reached through an address - IRX_AT with
     * shape 1 - is a source too: tests/oracle/be RC01 line 55, "q.cv(k) =: x":
     * W MOVE IND(B.34B)(W2),x; lines 50 and 51) */
    return p->kind == IRX_ELEM &&
           (p->a->kind == IRX_VAR || p->a->kind == IRX_LOCAL ||
            (p->a->kind == IRX_AT && p->a->shape == 1)) &&
           (p->a->shape == 0 || !as_dst) && p->b->kind != IRX_ELEM && p->b->kind != IRX_AT &&
           !(p->b->kind == IRX_VAR && p->b->shape == 1);
}

/*
 * MAY A VALUE GO INTO A PLACE WITH ONE MOVE? (GSTOR 0801627F-080162EA and its test routine
 * 0801C234, read in full)
 *
 * Rule: yes when the source is not in a register and is a constant, a data-element, a word
 *   of the frame, a record component or a simple element (simple_elem); the destination is
 *   a data-element, a record component whose record is a data-element or one pointer that
 *   is a data-element, or a simple element - but
 *     - not two elements (0801C31B: W2 := ia(W4); W1 := j; W2 =: ia(W1), PT02 line 28),
 *     - not two operands "with a base": record components, the word of a relation, and a
 *       parameter slot as destination, which is a component of the next frame (0801C368;
 *       PT02 lines 23 to 26; DCL13 line 10: R := rec; W1 := R.4B; R := B.10B; W1 =: R.44B;
 *       BE07 line 91: W2 := B.24B; W2 =: R.44B for a relation),
 *     - never IND(pointer), an element through a descriptor or an array pointer (GEN08
 *       lines 12 and 27; PT01 line 10: W3 := 7B; R := W1; W3 =: R.0B).
 *   `dst` NULL is a parameter slot.
 * Limit: the two places must have the same size (the callers see to the size of a
 *   constant). What 0801C409 tests (one kind of storage that is never moved into) was not
 *   worked out and is not copied; no probe shows it.
 */
static int can_move(emitter *em, const value *v, const ir_expr *dst, int size)
{
    int sbased;
    int dbased;
    if (in_register(em, v) || v->noplain)
    {
        return 0;
    }
    /* an address is never moved: it is an address node (KIND 6), which GSTOR sends
     * through a register (0801627F; "the address of a record" below has the probes) */
    if (v->kind == V_MEM &&
        ((v->place && v->place->kind == IRX_ADDR) || (v->leaf && v->leaf->rec_addr)))
    {
        return 0;
    }
    if (v->kind == V_CONST)
    {
        sbased = 0;
    }
    else if (v->kind != V_MEM || v->size != size)
    {
        return 0;
    }
    else if (v->place)
    {
        if (packed_is(v->place))
        {
            /* packed.inc, packed_value: a component of some bits is an operand "with
             * a base"; an element of a row of bits of the module or of the frame is
             * not (and through a descriptor it is never moved, as any element) */
            if (v->place->kind == IRX_BITELEM && v->place->a->kind == IRX_DESC)
            {
                return 0;
            }
            sbased = v->based;
        }
        else if (v->place->kind == IRX_ELEM)
        {
            if (!simple_elem(v->place, 0))
            {
                return 0;
            }
            sbased = v->place->a->shape == 1;
        }
        else if (v->place->kind == IRX_AT && v->place->shape != 1)
        {
            return 0;
        }
        else
        {
            sbased = 1;
        }
    }
    else
    {
        sbased = v->based;
    }
    if (dst && dst->in_packed_rec && dst->size < 4)
    {
        return 0; /* a RECORD PACKED component is stored from a register */
    }
    if (!dst)
    {
        dbased = 1;
    }
    else if (is_place(dst))
    {
        dbased = dst->shape == 1;
    }
    else if (dst->kind == IRX_VAR)
    {
        dbased = 1;
    }
    else if (dst->kind == IRX_AT)
    {
        if (dst->shape != 1 || !ptr_is_leaf(dst))
        {
            return 0;
        }
        dbased = 1;
    }
    else if (dst->kind == IRX_ELEM)
    {
        if (!simple_elem(dst, 1) || (v->place && v->place->kind == IRX_ELEM))
        {
            return 0;
        }
        dbased = 0;
    }
    else
    {
        return 0;
    }
    return !(sbased && dbased);
}

/*
 * MAY A REAL BE CONVERTED INTO ITS PLACE WITH ONE INSTRUCTION? (F DCONV r,d and D FCONR d,r)
 *
 * Rule: yes when the source is a data-element, a word of the frame or a simple element and
 *   no register holds it, and the destination is a data-element, a word of the frame or a
 *   simple element - but not two elements: then the value goes through a register.
 * Evidence: PLANC-500 G, tests/oracle/real RD62 lines 11 and 12 (two data-elements) and
 *   RD82 (an element on either side: F DCONV v(W1),d; D FCONR d,v(W1); two elements:
 *   F DCONV v(W1),D4; D4 =: w(W1)). The same shape as can_move, whose sizes differ here.
 * Limit: what RD82 shows; a source that a register holds is not measured and goes through
 *   the register.
 */
static int conv_store_direct(emitter *em, const ir_expr *src, const ir_expr *dst)
{
    int src_elem = src->kind == IRX_ELEM;
    int dst_elem = dst->kind == IRX_ELEM;
    int sbased;
    int dbased;

    /* the source: a data-element or a word of the frame no register holds, a simple element,
     * or a component (a place "with a base": R or a pointer; can_move names the same sets) */
    if (src_elem)
    {
        if (!simple_elem(src, 0))
        {
            return 0;
        }
        sbased = src->a->shape == 1;
    }
    else if (is_place(src))
    {
        if (find_elem(rm_of(em), src) != 0)
        {
            return 0;
        }
        sbased = src->shape == 1;
    }
    else if (src->kind == IRX_VAR)
    {
        sbased = 1; /* a component of a record of the module */
    }
    else if (src->kind == IRX_AT && src->shape == 1)
    {
        sbased = 1; /* a component through a pointer, a record parameter or a rladdr (RC22) */
    }
    else
    {
        return 0;
    }
    if (dst_elem)
    {
        if (!simple_elem(dst, 1))
        {
            return 0;
        }
        dbased = 0;
    }
    else if (is_place(dst))
    {
        dbased = dst->shape == 1;
    }
    else if (dst->kind == IRX_VAR)
    {
        dbased = 1;
    }
    else if (dst->kind == IRX_AT && dst->shape == 1 && ptr_is_leaf(dst))
    {
        dbased = 1;
    }
    else
    {
        return 0;
    }
    return !(src_elem && dst_elem) && !(sbased && dbased);
}

/*
 * A WRITE INTO A PLACE: WHAT THE REGISTERS FORGET
 *
 * Rule:
 *   a data-element              write_note: every entry that names it or overlaps it;
 *   a component of a module record   the same (the component is part of the data-element);
 *   an array element            every entry that names storage of that same array of the
 *                               module; nothing else (the index is taken to be in bounds);
 *   through a pointer - IND(p), a WRITE parameter, p.x: NOTHING.
 * COPIED FROM PLANC-500 G, AGAINST THE MANUAL (owner's rule of 2026-10-13; card R6; BUGS.md
 *   C8): the real compiler's store clears only entries that name the place stored into
 *   (PACKS 0801B831-0801B846), and a place behind a pointer is no data-element an entry
 *   can name. So a register, and the entries "last stored with 0 / 1", go on naming a
 *   data-element that the store through the pointer has just changed, and the next read
 *   of that data-element gives its OLD content.
 * Evidence, every line run on PLANC-500 G (tests/oracle/be, listings in tests/bytes/golden):
 *   PT01   "ADDR a =: p; c + 1 =: a; 7 =: IND(p); a =: d" is W2 =: a; W3 := 7B; R := W1;
 *          W3 =: R.0B; W2 =: d - the program prints 4 and 4 where the new content is 7
 *          and 9.
 *   PT03   the same for a data-element last stored with 0 ("0 =: a; 7 =: IND(pa);
 *          a =: d" is W STZ d), for a WRITE parameter that is the data-element the
 *          register holds (W1 =: d), for a data-element of a routine whose address was
 *          taken (W2 =: B.30B), and with the stale register as an operand (W2 + 1B) and
 *          in a compare (W2 COMP 7B): prints 0 9 4 4 5 200 where the new content gives
 *          7 9 7 7 8 100. (The 9 is a component of a record: a component is never kept
 *          in a register entry, so it is read from memory.)
 *   GEN22  behind "9 =: IND(ip)" the index i is still taken from the register it was
 *          loaded into three statements before (W4 * 40B).
 *   PL01   a POINTER stored through a pointer to that pointer ("ADDR r2 =: IND(qq);
 *          q.f1 =: d"): q is still read through the old register (4 and 4, 6 and 6).
 *   And every probe that was the real object before stays it with nothing forgotten
 *   here: until card R6 this function forgot every data-element a register named, with
 *   four exceptions that had each been found on a probe where the real compiler kept the
 *   register (the routine's own pointers, R's memory of the next frame, whole
 *   data-elements at a record pointer, words of the frame). The exceptions were the rule.
 * docs/be-nd500/byte-differences.md 31.
 */
/*
 * A STORE THROUGH A POINTER MAY HAVE CHANGED ANY DATA-ELEMENT A REGISTER NAMES
 *
 * The real compiler forgets nothing there (card R6, byte-differences 31): a register and
 * the entries "last stored with 0 / 1" go on naming a data-element the store may just
 * have changed (PT01: "c + 1 =: a; 7 =: IND(p); a =: d" copies 4 from W2, a holds 7).
 * For the host's facts every entry that names a data-element is marked `diff`: a read
 * served from it is a FROM (or a CONST for the two entries), and the C side reads its
 * copy of the register - which equals the data-element when the pointer pointed
 * elsewhere, so marking too many changes no result. A register the C side was not told
 * about (kept 0: named after a frame word, routine_begin, the handler's error value, an
 * own temporary) gives a STOP if such a read comes. Changes no instruction.
 */
static void through_pointer_note(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        if (rm->ent[i].kind == WH_ELEM)
        {
            rm->diff[i] = 1;
        }
    }
}

static void store_note(emitter *em, const ir_expr *dst)
{
    struct regmem *rm = rm_of(em);
    int i;
    if (dst->kind == IRX_VAR || dst->kind == IRX_LOCAL)
    {
        write_note(em, dst);
        return;
    }
    /* an element of an array that is a component of a record reached through an address
     * is a store through that address: nothing is forgotten */
    if (dst->kind == IRX_ELEM && dst->a->kind == IRX_AT)
    {
        through_pointer_note(em);
        return;
    }
    if (dst->kind == IRX_ELEM)
    {
        if (dst->a->kind == IRX_VAR)
        {
            for (i = 0; i < E_COUNT; i++)
            {
                if (rm->ent[i].kind == WH_ELEM && rm->ent[i].var &&
                    may_alias(rm->ent[i].var, dst->a->var))
                {
                    forget(rm, i);
                }
            }
        }
        return;
    }
    /* through a pointer: nothing (the head of this function) */
    through_pointer_note(em);
}

/* ---- one bit of a set ------------------------------------------------------------------- */

/*
 * THE OPERAND OF ONE MEMBER OF A SET: set(Wn)
 *
 * Rule: the number of the member is brought into a register like the index of an array
 *   element - the register that holds it already, else the one GIREG gives - and the bit
 *   is the operand set(Wn) of a BI instruction. A member that is a CONSTANT number is
 *   loaded in the size the number has by itself - BYn := up to 255, Hn := up to 65535 -
 *   and a constant of an enumeration as a word, Wn :=.
 * Why: PLANC-500 G writes that. The old code always took register 2 and always loaded a
 *   word, so "5 INSERT s" was W2 := 5B where the real object has BY2 := 5B, and "d IN u"
 *   loaded d into W2 where the real compiler takes the least lately used register.
 * Evidence: tests/oracle/dcl DCL38 line 14 "5 INSERT s" (s a set of INTEGER RANGE (0:3)):
 *   BY2 := 5B; BI SET1 s(W2), and line 17 "7 IN s =: f": W STZ B.24B:S; BY3 := 7B;
 *   BI TEST s(W3); IF = GO; W SET1 B.24B:S; W MOVE B.24B:S,f. tests/oracle/be BE21 line 19
 *   "IF d IN u": W1 := d; BI TEST u(W1); line 43 "sat IN week" (an enumeration): W2 := 5B;
 *   lines 62 and 63 "d INSERT u; sun INSERT u": W2 := d; BI SET1 u(W2); W3 := 6B;
 *   BI SET1 u(W3); line 65 "d REMOVE u": the same with BI STZ; line 83 "10 IN rs" (a set
 *   of (0:20)): BY2 := 12B. SC02 line 15: BI TEST of a set constant, literal(W2). SC03
 *   lines 33 and 34, a set of (0:300): "290 INSERT ws" is H1 := 442B and "5 INSERT ws"
 *   BY2 := 5B - the size is the number's, not the set's; lines 20 to 23 "d INSERT u;
 *   d INSERT v; d REMOVE u; IF d IN v": W1 := d ONCE, then four BI instructions on (W1) -
 *   a data-element loaded as the member stays known in its register; line 28, a member
 *   of INTEGER RANGE (0:20): BY2 := k; line 36 "i + 1 INSERT s1": W1 := i; W1 + 1B;
 *   BI SET1 s1(W1).
 * Limit: the set lies at a known place (a data-element, a word of the frame, a constant
 *   without a name) - the front end makes nothing else (ir.h, IRX_BIT). A negative
 *   constant member, and one above 65535, is loaded as a word: not measured (no set has
 *   such a member).
 */
static void make_clean(emitter *em, int r, int from);

static const char *bit_operand(emitter *em, const ir_expr *e, char *buf, size_t cap)
{
    value v;
    char base[96];
    int r;

    if (e->b->kind == IRX_WIDEN && e->b->a->nonneg && is_place(e->b->a))
    {
        /* a narrow data-element that is never negative: loaded in its own size (the
         * load clears the rest of the register, ND5 2718) and known in that register
         * afterwards like any data-element - SC04 lines 28 to 30: BY2 := k once for
         * "k INSERT s1; k INSERT s2; IF k IN s1". A register that already counts as k
         * is only used when the rest of it is known to be zero (make_clean; the head of
         * the file, probe BE08). */
        val_leaf(&v, e->b->a);
        r = load_value(em, &v, 0);
        make_clean(em, r, (int)e->b->a->size);
    }
    else
    {
        eval(em, e->b, &v);
        /* (the member 0 is loaded as a word, W1 := 0B, where 3 is BY2 := 3B: probe
         * tests/oracle/be FS02 line 22, "0 INSERT s" beside "3 INSERT s") */
        if (v.kind == V_CONST && e->value != 4 && v.k >= 1 && v.k <= 65535)
        {
            v.size = v.k <= 255 ? 1 : 2;
        }
        r = load_value(em, &v, 0);
        consume(em, &v);
    }
    if (e->a->kind == IRX_VAR)
    {
        sym_text(e->a, base, sizeof base);
    }
    else
    {
        snprintf(base, sizeof base, "b.%" PRId64, (int64_t)e->a->value);
    }
    operand_fits(snprintf(buf, cap, "%s(r%d)", base, r - E_W1 + 1), cap);
    return buf;
}

/* A bit of the set (or of a row of bits) was written: every entry that names storage of
 * it is forgotten - for one of the module every entry of that data-element (and of
 * another name of the same storage, may_alias); for one in the frame the entry that names
 * the word at its place. That is all there can be: a register only ever holds a whole
 * data-element, and the one data-element that IS storage of a set is a set of one word,
 * which lies at exactly that place; no register holds a part of a longer set or of a row
 * of bits (their bytes are reached as elements, never as data-elements). The member is
 * taken to be one the set has, as an index is taken to be in bounds (store_note).
 * The owner's limit: an entry may only stay while the register equals the storage.
 * (Until the rule was narrowed to this, every entry of the frame from the set's place
 * upward was forgotten - also the control variable of a loop that lay behind a row of
 * bits, which PLANC-500 G keeps in its register: probe PKA03 line 29, W2 := m once.) */
static void bit_store_note(emitter *em, const ir_expr *set)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        const what *w = &rm->ent[i];
        if (w->kind != WH_ELEM)
        {
            continue;
        }
        if (set->kind == IRX_VAR)
        {
            if (w->var && may_alias(w->var, set->var))
            {
                forget(rm, i);
            }
        }
        else if (set->kind == IRX_AT)
        {
            /* a row of bits in a record behind an address (lower.c, packed_field_bit_elem)
             * is a store through a pointer: nothing is forgotten, every entry is marked
             * for the host (through_pointer_note, store_note's rule) - PLANC-500 G keeps
             * pv in W1 and n's register keeps its stamp (tests/oracle/be PKU33 lines 28 to
             * 31: W4 LADDR W1.1B, then W3 is given out, not W2) */
            through_pointer_note(em);
            return;
        }
        else if (!w->var &&
                 w->at < (int64_t)set->value + (set->shape == 1 && set->hi > 0 ? set->hi : 4) &&
                 (int64_t)set->value < w->at + w->size)
        {
            /* a row in a record of the frame (shape 1, lower.c packed_field_bit_elem)
             * changes only its own bytes, `hi` of them from `value`: PLANC-500 G keeps the
             * INTEGER m behind the record in W4 (tests/oracle/be PKU33 lines 19, 20: the next
             * value gets W1, the register given out longest ago) */
            forget(rm, i);
        }
    }
}

/* ---- expressions ----------------------------------------------------------------------- */

/* A constant that is an operand of an operation in one or two bytes is loaded in that size
 * and written as the number WITH SIGN that has those bits: 250 in a byte operation is -6
 * (probe BE38 line 21, "250 / u2": BY1 := -6B, the one-byte short form; line 31:
 * H3 := 1750B). The bits loaded are the same. Not for the value of a FOR, which is written
 * without sign (HST02 line 12: BY1 := 377B for 255) - see val_store. */
static void narrow_const(value *v, int size)
{
    if (v->kind != V_CONST || size >= 4 ||
        !(v->k >= (size == 1 ? -128 : -32768) && v->k <= (size == 1 ? 255 : 65535)))
    {
        return;
    }
    v->size = size;
    if (v->k > (size == 1 ? 127 : 32767))
    {
        v->k -= size == 1 ? 256 : 65536;
    }
}

/* Can the constant be written as a constant of an instruction of this size? */
static int fits(int64_t k, int size)
{
    return size == 4 || (size == 2 && k >= -32768 && k <= 65535) ||
           (size == 1 && k >= -128 && k <= 255);
}

/* The register is used as a value of more bytes than what was put into it (`from` bytes):
 * the rest must be zero. See the head (probe BE08). */
static void make_clean(emitter *em, int r, int from)
{
    struct regmem *rm = rm_of(em);
    if (from < 4 && rm->zext[r] > from)
    {
        out(em, "        w%d and $%d\n", r - E_W1 + 1, from == 1 ? 255 : 65535);
        rm->zext[r] = from;
        rm->diff[r] = 0; /* cut: it holds what its data-element holds */
        rm->kept[r] = 0; /* and the C side's copy is no longer it */
        if (r == E_W1)
        {
            rm->native_w1 = 0;
        }
    }
}

/* An operand of an operation of `size` bytes. A data-element of another size cannot stand in
 * the instruction (the machine is big-endian): it is loaded in its own size and the register
 * is used, as the old code did. */
static void val_operand(emitter *em, const ir_expr *e, int size, value *v)
{
    eval(em, e, v);
    if (v->kind == V_MEM && v->size != size)
    {
        int from = v->size;
        int r = load_value(em, v, 0);
        if (from < size)
        {
            make_clean(em, r, from);
        }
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
    value a;
    value b;
    value *pa = &a;
    value *pb = &b;
    char src[96];
    char rn[16];
    int r;
    int size = (int)e->size;
    int restamp = 0;

    val_operand(em, e->a, size, pa);
    val_operand(em, e->b, size, pb);
    if (commutes && in_register(em, pb))
    {
        pa = &b;
        pb = &a;
    }
    pa->bi = e->is_bool;    /* packed.inc */
    narrow_const(pa, size); /* H3 := 1750B; H3 / H2 (BE38 line 31) */
    /* the left operand of an operator: a signed component of an element is read with the
     * register of the value first (tests/oracle/be PKV39 line 20, PKV38 line 25), where
     * as a parameter or the left side of a compare the index comes first (PKR06, PKV38) */
    rm->pk_value_first = 1;
    r = load_value(em, pa, 0);
    rm->pk_value_first = 0;
    if (op[0] == '+' && pb->kind == V_MEM && pb->size < 4 &&
        ((pb->place && pb->place->in_packed_rec) || (pb->leaf && pb->leaf->in_packed_rec)))
    {
        /*
         * THE RIGHT OPERAND OF + IS A NARROW COMPONENT OF A RECORD PACKED
         *
         * Rule: a component of one or two whole bytes of a RECORD PACKED (ir.h,
         *   in_packed_rec) as the right operand of + is loaded into a register of its own
         *   behind the left one, and the add then stamps the register of its result (the
         *   ordinary add does not, see the head of this routine).
         * Evidence: PLANC-500 G, tests/oracle/dcl PKR04 line 134 "vd.d1 + vd.d2 + vd.d3 +
         *   vd.d4": BY1 := R.0B:S; BY2 := R.1B; BY1 + BY2; BY3 := R.2B; BY1 + BY3; line 174
         *   (INTEGER1 and INTEGER2 mixed): ...H1 := R.1B; H3 + H1; BY4 := R.3B; BY HCONV
         *   BY4,H2; H2 + H3; H1 := R.4B:S - W1 and not W3, which only a new stamp of W3 at
         *   "H3 + H1" gives. A component of four bytes stands in the add itself (be/BE11
         *   line 39: W3 + B.56B).
         * Limit: only + was measured; the routine of G that does this was not read.
         */
        int rb;
        rm->busy[r] = 1;
        rb = load_value(em, pb, 0);
        rm->busy[r] = 0;
        restamp = 1;
        take(em, pb, rb, pb->size);
    }
    if (op[0] == '+' && pb->kind == V_CONST && pb->k == 0)
    {
        /* "Wn + 0B" is never written (ASSM 0801B276-0801B28C: an add whose operand is the
         * constant 0 writes nothing). It comes here when the operands changed places:
         * "0 + h1" with h1 widened into a register - probe tests/oracle/be NW03 line 27:
         * H WCONV H3,W1; H1 =: h2. ("0 + a" with a in no register is W2 := 0B; W2 + a,
         * KF01 line 55: no change of places, so the 0 is the one that is loaded.) */
    }
    else if (!packed_binary(em, pb, r, op))
    { /* packed.inc: BIn AND array(Wn) */
        src_text(em, pb, src, sizeof src);
        out(em, "        %s %s %s\n", regname(size, r, rn, sizeof rn), op, src);
    }
    consume(em, pb);
    if (size > rm->zext[r])
    {
        rm->zext[r] = size;
    }
    /* "Wn AND constant" in a word leaves the register zero above the bytes of the
     * constant: what the instruction does (ND5, the logical operations), not a guess
     * about the register. It lets a value masked by the source ("value AND 127 =: b;
     * b MON2(dev)", the chat server at 466B) go on as a narrow in-value with no second
     * mask (val_call, "a narrow in-value is cut by the caller"). */
    if (size == 4 && strcmp(op, "and") == 0 && pb->kind == V_CONST && pb->k >= 0)
    {
        int z = pb->k <= 0xFF ? 1 : pb->k <= 0xFFFF ? 2 : 4;
        if (z < rm->zext[r])
        {
            rm->zext[r] = z;
        }
    }
    if (restamp)
    {
        rm->stamp[r] = em->pos;
    }
    take(em, res, r, size);
}

static void val_unary(emitter *em, const ir_expr *e, const char *op, int bit, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    char rn[16];
    int r;
    int size = (int)e->size;

    val_operand(em, e->a, size, &a);
    a.bi = bit; /* packed.inc */
    r = load_value(em, &a, 0);
    if (bit)
    {
        out(em, "        bi%d %s\n", r - E_W1 + 1, op); /* CP 5 line 18 */
    }
    else
    {
        out(em, "        %s %s\n", regname(size, r, rn, sizeof rn), op);
    }
    if (size > rm->zext[r])
    {
        rm->zext[r] = size;
    }
    take(em, res, r, size);
}

/* What the parts of val_store share. */
typedef struct
{
    value v;
    char dtext[96];
    char src[96];
    int by_register;
    const ir_expr *dst;
    int size;
    int leaf;
    int dst_in_reg;
    int real; /* the place is a 32-bit REAL: data type F */
    value *din;
} store_state;

/* val_store: the start value of a FOR from a narrower data-element with sign. Returns 1
 * when the store is written. */
static int store_for_start(emitter *em, const ir_expr *e, value *res, store_state *st)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;

    /*
     * THE START VALUE OF A FOR FROM A NARROWER DATA-ELEMENT WITH SIGN IS ONE CONVERSION
     * INTO THE VARIABLE
     *
     * Rule: in the store of a start value or list value of a FOR (ir.h, shape 1) a
     *   data-element that is narrower than the variable and has a sign is converted
     *   straight into the variable: H WCONV h1,i.
     * Why: PLANC-500 G - GSTOR moves a narrower source straight into the place when its
     *   type has a sign (080162B3-080162C2), which is the rule the constants of such a
     *   store follow below; an ordinary store "h1 =: w" has a conversion node of its own
     *   and goes through a register (tests/oracle/gen GEN13 line 11: H WCONV h1,W3;
     *   W3 =: w).
     * Evidence: tests/oracle/be FR05 line 27, "FOR i IN REVERSE 1:h1" (H WCONV h1,i;
     *   W COMP2 i,1B) and line 29, "FOR i IN h1:n" (H WCONV h1,i; W COMP2 i,n).
     * Limit: a variable that is a data-element, as measured. A narrower start value
     *   that is never negative is loaded narrow and stored wide by the code below (the
     *   form of a constant without sign there); that one is not measured.
     */
    if (!res && e->shape == 1 && leaf && e->a->kind == IRX_WIDEN && !e->a->a->nonneg &&
        is_place(e->a->a) && e->a->a->shape == 0 && (int)e->a->a->size < size)
    {
        val_leaf(&st->v, e->a->a);
        operand(dst, st->dtext, sizeof st->dtext);
        out(em, "        %s %sconv %s,%s\n", ty((int)e->a->a->size), ty(size),
            src_text(em, &st->v, st->src, sizeof st->src), st->dtext);
        store_note(em, dst);
        return 1;
    }
    return 0;
}

/* val_store: a wider source stored into a narrower place is loaded and cut first. */
static void store_cut_wide(emitter *em, store_state *st)
{
    const ir_expr *dst = st->dst;

    /*
     * A WIDER DATA-ELEMENT STORED INTO A NARROWER PLACE IS A PART RESULT
     *
     * Rule: "len =: ob(1)" with len a word and the element a byte loads len into a
     *   register and stores the low part - and from then on the register does NOT count
     *   as holding len: the next use of len reads memory again.
     * Why: in PLANC-500 G the value stored is a conversion of len, a node of its own;
     *   its routine ends with "entry := the node" (GENCNV, section 6 of
     *   docs/be-nd500/byte-differences.md), so the register names a part result, which
     *   is gone with the statement. The intermediate form has no node for this cut (the
     *   user of a wider value takes the low part), so the register kept the name here
     *   and a later statement used it: correct, and not the real bytes.
     * Evidence: a throw-away program on the real compiler, 2026-10-12 - "len =: ob(1);
     *   len =: n2" is W2 := len; W3 := 1B; BY2 =: ob(W3); W MOVE len,n2 (ours wrote
     *   W2 =: n2); "len =: h2; len =: n3" is W4 := len; H4 =: h2; W MOVE len,n3. The chat
     *   client, program 24B to 51B: W3 := lenMyName; W4 := 1B; BY3 =: outBuf(W4) and then
     *   W COMP2 i,lenMyName for the FOR that follows (ours compared with W3).
     * Limit: forgetting what a register holds cannot change what a program computes.
     *   When the place is a data-element the register holds THAT afterwards, as for
     *   every store (rule e below).
     */
    if (st->v.kind == V_MEM && st->v.leaf && !st->v.place && st->v.size > (int)dst->size)
    {
        int r0 = load_value(em, &st->v, 0);
        take(em, &st->v, r0, (int)dst->size);
    }
    /*
     * THE SAME FOR A WIDER ARRAY ELEMENT OR COMPONENT: IT IS LOADED BEFORE THE INDEX OF
     * THE DESTINATION IS WORKED OUT
     *
     * Rule: "wa(i) =: ob(at + 1)" with wa a word array and ob bytes loads wa(i) into a
     *   register first - its index too - and only then works out at + 1.
     * Why: the cut is a conversion node on the source side of the store, and the tree
     *   walker works the operations of a statement out in the order they stand
     *   (080116EF): source side first, then the index of the destination. A source of
     *   the same size has no such node and is only read when the store is written.
     * Evidence: tests/oracle/be RM15 line 28: W3 := i; W2 := wa(W3); W1 + 1B;
     *   BY2 =: ob(W1) (ours wrote W1 + 1B first); line 30 there, a byte element as
     *   source, has the other order (W4 + 2B; W1 := i; BY3 := ib(W1); BY3 =: ob(W4)) and
     *   matched before. The chat server at 21144B.
     * Limit: the order of two loads that do not depend on each other; the value that
     *   is stored is the same.
     */
    else if (st->v.kind == V_MEM && st->v.place && st->v.temp < 0 && st->v.size > (int)dst->size &&
             !packed_is(st->v.place))
    {
        int r0 = load_value(em, &st->v, 0);
        take(em, &st->v, r0, (int)dst->size);
    }
}

/* val_store: a data-element stored into itself writes nothing; any other store forgets the
 * registers that hold the place. Returns 1 when the store is done. */
static int store_same_place(emitter *em, value *res, store_state *st)
{
    const ir_expr *dst = st->dst;
    int leaf = st->leaf;
    struct regmem *rm = rm_of(em);
    int i;

    if (leaf)
    {
        operand(dst, st->dtext, sizeof st->dtext);
        if (st->v.kind == V_MEM && st->v.leaf && st->v.leaf->kind == dst->kind &&
            st->v.leaf->var == dst->var && st->v.leaf->value == dst->value &&
            st->v.leaf->size == dst->size)
        {
            if (res)
            {
                val_leaf(res, dst); /* a */
            }
            return 1;
        }
        for (i = E_W1; i <= E_D4; i++) /* b: the floating registers too */
        {
            if (touches(&rm->ent[i], dst))
            {
                forget(rm, i);
            }
        }
    }
    return 0;
}

/* val_store: the constant 0 or 1 (or a data-element known to hold it) is STZ or SET1 into the
 * place. Returns 1 when the store is written. */
static int store_stz_set1(emitter *em, store_state *st)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;
    value *din = st->din;
    struct regmem *rm = rm_of(em);

    int zero = (st->v.kind == V_CONST && st->v.k == 0) ||
               (st->v.kind == V_MEM && st->v.leaf && holds_elem(&rm->ent[E_ZERO], st->v.leaf));
    int one = (st->v.kind == V_CONST && st->v.k == 1) ||
              (st->v.kind == V_MEM && st->v.leaf && holds_elem(&rm->ent[E_ONE], st->v.leaf));
    if (st->real && st->v.kind == V_CONST && st->v.real)
    {
        /*
         * A REAL LITERAL: F STZ FOR ZERO, F MOVE FOR EVERYTHING ELSE, ONE TOO
         *
         * Rule: "0.0 =: r" is F STZ r; "1.0 =: r" is F MOVE 1B,r - there is no F SET1.
         * Evidence: tests/oracle/real RL14 (lines 6, 7), RL18 (-0.0 and the zero of a
         *   cut), RL24.
         * Limit: that a REAL zero does not count as "last stored with 0" for W stores is
         *   NOT measured; it is not remembered here.
         */
        if (st->v.k == 0 && !dst->in_packed_rec)
        {
            if (!leaf)
            {
                asm_place(em, dst, din, st->dtext, sizeof st->dtext);
            }
            out(em, "        %s stz %s\n", tyr(size, st->real), st->dtext);
            store_note(em, dst);
            return 1;
        }
        return 0;
    }
    if ((zero || one) && !dst->in_packed_rec)
    {
        /* c; a narrow component of a RECORD PACKED takes a register (PKR05 line 45) */
        /* STZ and SET1 are written into ANY kind of place: GSTOR tests no operand
         * shape for them (080161A2-080161EA, 08016210-08016259). Into a place that
         * is no data-element the entry "keeps the source" (0801645D): after a
         * constant it names no data-element any more - as in param_store. */
        if (!leaf)
        {
            asm_place(em, dst, din, st->dtext, sizeof st->dtext);
        }
        if (st->v.kind == V_MEM && st->v.leaf)
        {
            fact_const(em, st->v.leaf, zero ? E_ZERO : E_ONE);
        }
        out(em, "        %s %s %s\n", ty(size), zero ? "stz" : "set1", st->dtext);
        store_note(em, dst);
        if (leaf)
        {
            remember(rm, zero ? E_ZERO : E_ONE, dst);
        }
        else if (st->v.kind == V_CONST)
        {
            forget(rm, zero ? E_ZERO : E_ONE);
        }
        return 1;
    }
    return 0;
}

/* val_store: the start value of a FOR keeps the size a constant has by itself. Returns 1 when
 * the store is written. */
static int store_for_const(emitter *em, const ir_expr *e, store_state *st)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;
    value *din = st->din;

    /*
     * THE VALUE OF A FOR KEEPS THE SIZE A CONSTANT HAS BY ITSELF
     *
     * Rule: in the store of a start value or list value of a FOR (ir.h, shape 1) a
     *   constant has its own size - one byte for -128..255, two for -32768..65535 -
     *   and counts as "with sign" up to 127 / 32767. Narrower than the variable and
     *   with sign: one conversion into the variable, BY WCONV 2B,i. Narrower and
     *   without sign (128..255, 32768..65535): loaded narrow, stored wide,
     *   BY1 := 310B; W1 =: i. As wide as the variable or wider: the plain MOVE.
     * Why: PLANC-500 G - its parser builds this store from the constant as it was
     *   written, and GSTOR moves a narrower source straight into the place only when
     *   its type has a sign (080162B3-080162C2, table 0800B478).
     * Evidence: probes FR01 lines 16 to 20 and FR02 (all of: BY WCONV 177B,i;
     *   BY1 := 200B, W1 =: i; H WCONV 177577B,i; H1 := 116100B, W1 =: i; W MOVE
     *   +210560B,i; BY HCONV 5B,h1; BY1 := 310B, H1 =: h1; H MOVE 1750B,h1;
     *   BY MOVE 5B,b1), BE16 line 13, GEN18, JMP04 line 138.
     * Limit: the variable gets the same value in every form. 0 and 1 are STZ and SET1
     *   (rule c above; FR01 line 20, FR02 "BY SET1").
     */
    if (e->shape == 1 && st->v.kind == V_CONST)
    {
        int csize = st->v.k >= -128 && st->v.k <= 255       ? 1
                    : st->v.k >= -32768 && st->v.k <= 65535 ? 2
                                                            : 4;
        int sign = csize == 1 ? st->v.k <= 127 : csize == 2 ? st->v.k <= 32767 : 1;
        if (csize < size && sign)
        {
            if (!leaf)
            {
                asm_place(em, dst, din, st->dtext, sizeof st->dtext);
            }
            out(em, "        %s %sconv $%" PRId64 ",%s\n", ty(csize), ty(size), st->v.k, st->dtext);
            store_note(em, dst);
            return 1;
        }
        if (csize < size)
        {
            st->v.size = csize;
            st->by_register = 1;
        }
    }
    return 0;
}

/* val_store: the source stands in the instruction, one X MOVE into the place. Returns 1 when
 * the store is written. */
static int store_move_form(emitter *em, store_state *st)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;
    int dst_in_reg = st->dst_in_reg;
    value *din = st->din;
    struct regmem *rm = rm_of(em);
    char rn[16];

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
    if (!st->by_register && can_move(em, &st->v, dst, size))
    { /* d */
        /* The destination first: its index is loaded, and R for its base, before
         * the source operand is written (0801C38A-0801C3FD; probe PT02 line 27:
         * W4 := i; R := r1; W MOVE R.0B,ia(W4)). */
        if (!leaf)
        {
            asm_place(em, dst, din, st->dtext, sizeof st->dtext);
        }
        snprintf(rn, sizeof rn, "%s move", tyr(size, st->real));
        if (st->v.kind == V_CONST && !st->v.real && !fits(st->v.k, size))
        {
            snprintf(st->src, sizeof st->src, "$%" PRId64, st->v.k & (size == 1 ? 0xFF : 0xFFFF));
        }
        else /* packed.inc: BI WCONV for an element of a row of bits */
        {
            packed_move(em, &st->v, size, st->src, sizeof st->src, rn);
        }
        out(em, "        %s %s,%s\n", rn, st->src, st->dtext);
        consume(em, &st->v);
        store_note(em, dst);
        /*
         * A MOVE INTO A PLACE THAT NO REGISTER HOLDS FORGETS "LAST STORED WITH 0"
         *
         * Rule: after a store that was written as one MOVE, entry 0 is cleared when
         *   the destination was in none of the registers - whatever data-element the
         *   entry named.
         * Why: PLANC-500 G does so, by the way its loop is written (GSTOR
         *   080162F1-08016338): for each entry i from 0 to 11 it asks "which register
         *   holds the destination" (0801A4E8, which answers 0 for none) and clears
         *   entry i when the answer equals i - so with the answer 0 it clears entry
         *   0. Ours kept the entry and wrote W STZ where the real object has a MOVE.
         * Evidence: tests/oracle/be FR03 lines 14 to 16 - "0 =: n; 5 =: s; n =: t" is
         *   W STZ n; W MOVE 5B,s; W MOVE n,t - and lines 18 to 20 (the start value of
         *   a FOR the same way), against lines 9 and 10 with no MOVE between: W STZ i.
         *   BE09 line 103.
         * Limit: forgetting more than needed cannot change what a program computes.
         *   Entry 1 is not touched by this (the loop's test is for the answer 0).
         *   Done for the MOVE of a store and of a parameter; the STZ / SET1 and the
         *   register forms of a store end another way (0801645D) and are as before.
         */
        if (!dst_in_reg)
        {
            forget(rm, E_ZERO);
        }
        return 1;
    }
    return 0;
}

/* val_store: the source is brought into a register and stored from there; returns the
 * register. */
static int store_into_register(emitter *em, const ir_expr *e, store_state *st)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;
    value *din = st->din;
    struct regmem *rm = rm_of(em);
    char rn[16];
    int r;

    /* A constant that is stored as a value ("77 =: b1 =: h1") is loaded in the size of
     * the place: BY2 := 115B; BY2 =: b1 (probe BE05 line 62). A narrow load clears the
     * rest of the register (ND5 2718). */
    if (!st->by_register && st->v.kind == V_CONST && size < 4 && fits(st->v.k, size))
    {
        st->v.size = size;
    }
    r = load_value(em, &st->v, 0); /* e */
    if (st->v.kind != V_CONST && st->v.size < size)
    {
        make_clean(em, r, st->v.size);
    }
    /* the register holds the value of the source (a constant loaded in the size of the
     * place holds it cut to that size): the C side keeps a copy of it, for a later read
     * of the place that is served from the register (the mark below) */
    {
        int cut = st->v.kind == V_CONST && st->v.size < 4 ? st->v.size : 4;
        int was_diff = rm->diff[r];
        fact_keep(em, e->a, r, cut);
        rm->diff[r] = was_diff;
    }
    if (!leaf)
    {
        /* the value is in its register before the destination's index or base is
         * loaded (GEN08 line 27: W1 := 7B; W2 := 2B; W1 =: IND(B.24B)(W2); the register
         * is marked in use meanwhile, 08016435) */
        rm->busy[r] = 1;
        asm_place(em, dst, din, st->dtext, sizeof st->dtext);
        rm->busy[r] = 0;
    }
    out(em, "        %s =: %s\n", regname(size, r, rn, sizeof rn), st->dtext);
    store_note(em, dst);
    return r;
}

/* val_store: after a store into a data-element the register counts as holding it. */
static void store_leaf_held(emitter *em, value *res, store_state *st, int r)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    struct regmem *rm = rm_of(em);

    remember(rm, r, dst);
    /*
     * A REGISTER STORED INTO A NARROW DATA-ELEMENT THAT IS NEVER NEGATIVE COUNTS AS
     * HOLDING THE WHOLE VALUE OF IT (probe BE08, copied from the real compiler)
     *
     * Rule: after "BYn =: u" (or "Hn =: u") with u a one- or two-byte data-element
     *   that is never negative (INTEGER RANGE (0:255), (0:65535)), the register
     *   counts as holding u, and a later read of u that finds it there takes the
     *   WHOLE register: no AND, no cut. A data-element with a sign (INTEGER1,
     *   INTEGER2, RANGE (-100:100)) is read back with BY WCONV and is not held.
     * Why: PLANC-500 G marks the register with u at the store and a use of u that
     *   finds the mark uses the register as it is. The manual (ND-60.117.5, 5.1)
     *   says the value is cut to the receiving data-element at the store (so 300
     *   into a byte is 44); the real program keeps 300 in the register and passes it
     *   on - the difference is written in docs/be-nd500/byte-differences.md, section
     *   26. The mark goes away by the same rules as every other mark (a call, a
     *   write to u, a store of the register into another place, a changed register).
     * Evidence: tests/oracle/be BE08 and the probes of section 26 on PLANC-500 G:
     *   "w =: u1; u1 =: x" prints 300; the same with INTEGER1 prints 44 (BY WCONV
     *   BY2,W3); with RANGE (0:65535) and 70000 it prints 70000, with INTEGER2 4464;
     *   after a call, 44. The register is also used whole by "u1 + z" (W1 + z, 307).
     * Limit: zext = the size of u here, which is what makes make_clean and the
     *   in-value cut (val_call) leave the register alone - the same use the real
     *   compiler makes. Nothing else about u is claimed.
     */
    if (!res && size < 4 && dst->nonneg)
    {
        rm->zext[r] = size;
        /* the register keeps the WHOLE value, the data-element its low part: a read of
         * the data-element served from here gives another value than the data-element
         * (300 for 44, BE08). The C side was told the value above (fact_keep). */
        rm->diff[r] = 1;
    }
    rm->kept[r] = 1; /* remember cleared it; the content is the source's */
    if (res)
    {
        val_leaf(res, dst);
        res->based = dst->shape == 1;
    }
}

/* val_store: after a store into a place that needs a register the register holds nothing
 * of the data-element. */
static void store_part_result(emitter *em, store_state *st, int r)
{
    struct regmem *rm = rm_of(em);

    /*
     * A REGISTER STORED INTO A PLACE THAT NEEDS A REGISTER NO LONGER HOLDS ITS
     * DATA-ELEMENT IN THE NEXT STATEMENT
     *
     * Rule: after "Wn =: element", "Wn =: R.offset" or "Wn =: IND(..)" - a store
     *   into an array element, a component or through a pointer - register n does
     *   not count as holding the data-element it was loaded from or last stored
     *   into. Its stamp stays.
     * Why: PLANC-500 G. Measured, not read: round two had read the end of GSTOR
     *   (0801645D) as "the entry keeps what the load put there", and until round
     *   eight ours kept the name; round four found the same thing for a store
     *   that narrows and took the narrowing for the cause (the block at the head
     *   of this routine).
     * Evidence: tests/oracle/be RM16 - "f(v) =: st; st =: oa(n); st =: g;
     *   st RETURN" is W1 =: st; W2 := n; W1 =: oa(W2); W MOVE st,g; W1 := st, and
     *   the same with st =: r1.num, st =: gp.cnt and st =: IND(ip) (routines "cm",
     *   "cp", "id"), and "v + 1 =: g; g =: oa(n); g =: t" (routine "ch":
     *   W MOVE g,t). CO01 routines "hold1" to "hold4": behind an IF whose THEN part
     *   is such a store the register is not known (W COMP2 st,121B), behind a THEN
     *   part with only a MOVE or an INCR it is (W1 COMP 121B). The corpus program
     *   KEYPROB at 563B.
     * Limit: forgetting what a register holds cannot change what a program
     *   computes. Inside the same statement the value of the store is still the
     *   register (the branch above).
     */
    consume(em, &st->v); /* a part result is used up */
    if (rm->ent[r].kind == WH_ELEM)
    {
        rm->ent[r].kind = WH_NONE;
        rm->ent[r].var = NULL;
        rm->ent[r].val = NULL;
    }
}

/* val_store: what the register or the result holds after the store. */
static void store_finish(emitter *em, const ir_expr *e, value *res, store_state *st, int r)
{
    const ir_expr *dst = st->dst;
    int size = st->size;
    int leaf = st->leaf;
    struct regmem *rm = rm_of(em);

    if (leaf && dst->kind == IRX_LOCAL && dst->shape == 1)
    {
        /* A component of a record that is a LOCAL is a word of the frame, and a store
         * into it still leaves no name in the register - the rule of the block below
         * for a component reached through R (tests/oracle/be BE35 lines 33 and 34,
         * "lr.v(2) + lr.v(5) =: lr.a; p(lr.a)": W1 =: B.24B; W3 := B.24B; R := B.10B;
         * W3 =: R.24B - where a plain local would be W1 =: R.24B). */
        if (res)
        {
            take(em, res, r, size);
        }
        else
        {
            consume(em, &st->v);
            if (rm->ent[r].kind == WH_ELEM)
            {
                rm->ent[r].kind = WH_NONE;
                rm->ent[r].var = NULL;
                rm->ent[r].val = NULL;
            }
        }
    }
    else if (leaf && res && e->shape == 4)
    {
        /*
         * THE VALUE OF THE STORE THAT ENDS A ROUND OF A FOR IS THE WHOLE REGISTER
         *
         * Rule: after "BYn =: variable" at the end of a round of a FOR over a variable
         *   that is never negative (ir.h, shape 4 on IRX_STORE) the value of the store
         *   is the register as the add left it, four bytes; the compare that follows is
         *   made with it.
         * Why: PLANC-500 G compares the register (BY1 := u1; W1 + 1B; BY1 =: u1;
         *   H1 COMP 7B), and that is what makes a loop up to the highest value of the
         *   type end: lower_for_range in src/planc/fe/lower.c has the rule and the probes
         *   (tests/oracle/be FR02 line 24, FR05).
         * Limit: the register is a part result here and holds nothing after the
         *   compare. PLANC-500 G's own memory says it holds the variable; what it then
         *   does with that behind the loop was not measured, and ours reads the
         *   variable again.
         */
        take(em, res, r, 4);
        rm->zext[r] = 4;
    }
    else if (leaf)
    {
        store_leaf_held(em, res, st, r);
    }
    else if (res)
    {
        take(em, res, r, size); /* the value of the store: what the register holds */
    }
    else
    {
        store_part_result(em, st, r);
    }
}

/* A conversion between a REAL and a REAL8 stored from one place into another: the one
 * instruction F DCONV / D FCONR that writes into the destination. LEAF is true when the
 * destination is a plain data-element or frame word. */
static void store_conv_direct_emit(emitter *em, const ir_expr *e, const ir_expr *dst, int leaf)
{
    /*
     * A REAL INTO A REAL8 AND BACK, BETWEEN TWO PLACES: ONE CONVERSION INTO THE PLACE
     *
     * Rule: "r =: d" is F DCONV r,d and "d =: r" is D FCONR d,r - the conversion writes
     *   into memory, no register is given out. The places are data-elements, words of the
     *   frame or elements; the destination's index, if it is an element, is loaded first
     *   as for a MOVE. Two elements go through a register (F DCONV v(W1),D4; D4 =:
     *   w(W1)), as a MOVE of two elements does. An operation stored into the other class
     *   goes through a register: D FCONR D4,F1; F1 =: r, as for any value.
     * Evidence: tests/oracle/real RD62 lines 11 and 12 (DOM of the real run:
     *   FD 5C B8 C0 and FE 84 C0 B8), RD82 (the element forms and the two elements).
     * Limit: the places conv_store_direct names; the register memory is told as for a MOVE.
     */
    value sv;
    value *din = NULL;
    char sa[96];
    char dd[96];
    if (!leaf)
    {
        din = place_inner(em, dst);
    }
    val_operand(em, e->a->a, (int)e->a->a->size, &sv);
    src_text(em, &sv, sa, sizeof sa);
    if (leaf)
    {
        operand(dst, dd, sizeof dd);
    }
    else
    {
        asm_place(em, dst, din, dd, sizeof dd);
    }
    out(em, "        %s %s %s,%s\n", e->a->kind == IRX_FTOD ? "f" : "d",
        e->a->kind == IRX_FTOD ? "dconv" : "fconr", sa, dd);
    consume(em, &sv);
    store_note(em, dst);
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
    const ir_expr *dst = elem_form(e->b); /* ir.h, shape 3 on IRX_AT */
    store_state st;
    int r;

    st.dst = dst;
    st.size = (int)dst->size;
    st.leaf = is_place(dst);
    st.by_register = 0;
    st.dst_in_reg = 0;
    st.real = dst->real;
    st.din = NULL;
    if (packed_is(dst))
    { /* packed.inc: PUTBF, BI SET1, BICONV */
        packed_store(em, e, res);
        return;
    }
    if (store_for_start(em, e, res, &st))
    {
        return;
    }
    if (!res && (e->a->kind == IRX_FTOD || e->a->kind == IRX_DTOF) && e->a->shape == 1 &&
        conv_store_direct(em, e->a->a, dst))
    {
        store_conv_direct_emit(em, e, dst, st.leaf);
        return;
    }
    /* INPUT of a REAL8 into an element: the index first, then R, F DCONV (probe R8X05). */
    const int din_early = !st.leaf && e->shape == 8;
    const int conv_val = e->a->kind == IRX_FTOD || e->a->kind == IRX_DTOF;
    if (din_early)
    {
        st.din = place_inner(em, dst);
    }
    /* A conversion stored into a place that needs an index or a base: the operand of the
     * conversion first, then the index of the place, then the conversion itself, then R
     * and the store ("a + b =: ra(n).y" is F1 := a; F1 + b; W1 := n; W1 * 16; F DCONV F1,D2;
     * BY RLADDR ..; D2 =: R.8B - RC22; eval_real_convert takes the index at that point) */
    rm->conv_pre_done = 0;
    rm->conv_pre_node = conv_val && !st.leaf && !din_early ? e->a : NULL;
    rm->conv_pre_dst = dst;
    rm->conv_pre_din = &st.din;
    if ((e->a->kind == IRX_FTOD || e->a->kind == IRX_DTOF) && e->a->shape == 2 && st.leaf)
    {
        /* the destination is held by a register of the file the conversion writes */
        int h = find_elem(rm, dst);
        rm->conv_node = h >= E_F1 && !rm->busy[h] ? e->a : NULL;
        rm->conv_reg = rm->conv_node ? h : 0;
    }
    eval_src(em, e->a, &st.v); /* an address waits for its load: addr_load */
    rm->conv_node = NULL;
    rm->conv_pre_node = NULL;
    /*
     * "0 =: a(i) =: a(j)": THE SECOND STORE IS W STZ
     *
     * Rule: when the source of a store into an element is itself a store of the constant
     *   0 into an element, and the value of the outer store is not used, the outer store
     *   takes the constant 0 as its source: W STZ a(j) (rule c of GSTOR below), not the
     *   register the inner store wrote from.
     * Why: that is the code PLANC-500 G writes; the value of a store into a place that is
     *   no data-element is its source, not the place (the block "Into a place that is no
     *   data-element the entry keeps the source" in store_stz_set1).
     * Evidence: tests/oracle/exp QN10 line 15 "0 =: c(1) =: c(2)": W2 := 0B; W3 := 1B;
     *   W2 =: c(W3); W4 := 2B; W STZ c(W4). QV03 line 7 the same (W1 =: c(W2); W3 := 2B;
     *   W STZ c(W3)); line 8 "7 =: c(1) =: c(2)" stores the register both times (W4 =:),
     *   and line 9 "0 =: b =: k" (two data-elements) is W3 =: b; W3 =: k.
     * Limit: a word-sized INTEGER element as both targets and the constant 0 only; the
     *   constant 1 (SET1?) and an inner element under an outer data-element are not
     *   measured and keep the register.
     */
    if (!res && !st.leaf && st.size == 4 && !st.real && e->a->kind == IRX_STORE &&
        !is_place(elem_form(e->a->b)) && elem_form(e->a->b)->size == 4 &&
        e->a->a->kind == IRX_CONST && e->a->a->value == 0 && !e->a->a->real)
    {
        consume(em, &st.v);
        val_const(&st.v, 0);
    }
    /*
     * "2 =: b =: c(b)": THE INDEX IS READ AGAIN, NOT TAKEN FROM THE REGISTER STORED INTO b
     *
     * Rule: when the source of a store into an element is a store into a data-element, the
     *   register that holds the value does not count as holding that data-element while
     *   the place of the outer store is worked out: an index that names the data-element
     *   is loaded from memory into a register of its own.
     * Why: that is the code PLANC-500 G writes; the routine that decides it was not read.
     * Evidence: tests/oracle/exp QE21 line 8 "2 =: b =: c(b)": W4 := 2B; W4 =: b;
     *   W1 := b; W4 =: c(W1). QV03 line 11 "1 =: b =: c(b)" (W3 =: b; W4 := b; W3 =:
     *   c(W4)) and line 14 "3 =: k =: b =: c(b)" (W4 =: k; W4 =: b; W1 := b; W4 =: c(W1)).
     * Limit: only the register of the store's own value; what the register is taken to
     *   hold after the statement is then nothing of b (a reload, never a wrong value).
     */
    if (!res && !st.leaf && e->a->kind == IRX_STORE && is_place(elem_form(e->a->b)) &&
        st.v.kind == V_MEM && st.v.leaf && st.v.temp < 0 && find_elem(rm, st.v.leaf))
    {
        /* the value of the inner store is its destination, which a register holds: that
         * register becomes the value itself (a part result), and names nothing */
        int h = find_elem(rm, st.v.leaf);
        int sz = st.v.size;
        memset(&st.v, 0, sizeof st.v);
        st.v.kind = V_REG;
        st.v.reg = h;
        st.v.size = sz;
        st.v.temp = -1;
        rm->ent[h].kind = WH_VALUE;
        rm->ent[h].var = NULL;
        rm->ent[h].val = &st.v;
    }
    store_cut_wide(em, &st);
    if (!din_early && !rm->conv_pre_done)
    {
        st.din = st.leaf ? NULL : place_inner(em, dst); /* an index that is an operation: now */
    }
    st.dst_in_reg = st.leaf && find_elem(rm, dst) != 0; /* asked before b forgets it: see d */
    if (store_same_place(em, res, &st))
    {
        return;
    }
    if (!res && (e->shape != 2 || (st.v.kind == V_MEM && st.v.leaf && st.v.leaf->kind == IRX_VAR &&
                                   st.v.leaf->shape == 0 && st.v.leaf->size == 4 && !st.v.place)))
    {
        if (store_stz_set1(em, &st))
        {
            return;
        }
        if (store_for_const(em, e, &st))
        {
            return;
        }
        if (store_move_form(em, &st))
        {
            return;
        }
    }
    r = store_into_register(em, e, &st);
    store_finish(em, e, res, &st, r);
}

static int addr_elem_is_plain(const ir_expr *e);
static int addr_known(const ir_expr *e);
static const char *asm_place(emitter *em, const ir_expr *p, value *inner, char *buf, size_t cap);
static void val_place(emitter *em, value *v, const ir_expr *e);
static int val_copy(emitter *em, const ir_expr *e);

static int set_side_worked(const ir_expr *p);

/* Is the expression worked out here from start to end, with no call in it? Then it can be
 * worked out late - after R is loaded for a parameter block (probe DCL04 line 8). */
static int plain_expr(const ir_expr *e)
{
    if (!e)
    {
        return 0;
    }
    e = elem_form(e); /* ir.h, shape 3 on IRX_AT */
    switch (e->kind)
    {
    case IRX_CONST:
    case IRX_VAR:
    case IRX_LOCAL:
        return 1;
    case IRX_ELEM: /* an element, a component, IND: probes DCL15 line 8,   */
                   /* DCL13 line 10, PT02 line 35                          */
        return plain_expr(e->b) && (e->a->kind != IRX_AT || plain_expr(e->a));
    case IRX_AT:
        if (is_rladdr(e->a)) /* through BY RLADDR: what its place needs */
        {
            return e->a->a->kind == IRX_ELEM ? plain_expr(e->a->a->b) : plain_expr(e->a->a);
        }
        return plain_expr(e->a);
    case IRX_BITFIELD:           /* packed.inc: a component of some bits is read after R  */
        return plain_expr(e->a); /* is loaded for OUTPUT (tests/oracle/dcl PKR01 62B) */
    case IRX_BITELEM:
        return plain_expr(e->b);
    case IRX_SETREL: /* two places or sets worked out of places; the loop has no call (BE21, BE22, NH06) */
        return (!set_side_worked(e->a) || plain_expr(e->a)) && (!set_side_worked(e->b) || plain_expr(e->b));
    case IRX_TEXTREL: /* two descriptors and BY SCOPA; no call (TR01) */
        return 1;
    case IRX_REL: /* probe BE07 line 91 */
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_DIV:
    case IRX_MOD:
        return !e->no_sign && plain_expr(e->a) && plain_expr(e->b);
    case IRX_POW:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_SHIFT:
        return plain_expr(e->a) && plain_expr(e->b);
    case IRX_NEG:
    case IRX_ABS:
    case IRX_INV:
    case IRX_BNOT:
    case IRX_NARROW:
    case IRX_ITOR:
    case IRX_RTOI:
    case IRX_FTOD:
    case IRX_DTOF:
        return plain_expr(e->a);
    case IRX_WIDEN:
        return plain_expr(e->a);
    case IRX_STORE:
        return is_place(e->b) && plain_expr(e->a);
    case IRX_ADDR: /* the address of an element: tests/oracle/be AP02 line 34,
                                   the third parameter (W3 := 0B; BY3 LADDR s0(W3) stands
                                   behind the store of the second); of a record:
                                   tests/oracle/be BE27 line 23, "f(3, r1)": R := B.10B;
                                   W MOVE 3B,R.24B; W1 := address; W1 =: R.30B */
        return addr_known(e);
    default:
        return 0;
    }
}

static int call_is_plain(const ir_expr *e);
static int val_output(emitter *em, const ir_stmt *s);

/* An operand of a relation that is an arithmetic operation: its code is written before the
 * W STZ of a relation that is a value (see "A RELATION AS A VALUE" in eval; probe NS01). */
static int rel_operation(const ir_expr *x)
{
    switch (x->kind)
    {
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_MOD:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
    case IRX_SHIFT:
    case IRX_NEG:
    case IRX_FTOD: /* F DCONV before the W STZ of the relation: probes RD62 line 13, RD71 */
    case IRX_DTOF:
        return 1;
    default:
        return 0;
    }
}
static void val_call(emitter *em, const ir_expr *e, value *res);
static int std_call_plain(const ir_expr *e);
static void val_std_call(emitter *em, const ir_expr *e, value *res);
static int mon_call_plain(const ir_expr *e);
static void val_mon_call(emitter *em, const ir_expr *e);
static void val_list_in(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                        int when);

/* Is the expression one whose calls can each be written with FREES moved up around it
 * (val_call, "a call inside the value of a parameter")? Like plain_expr, and a call of an
 * ordinary routine may stand anywhere in it when its in-value, if it has one, is a
 * constant or a data-element, it has no WRITE parameter and it is not written inside a
 * routine declared in a routine - the forms that were measured (tests/oracle/be TS04,
 * BE01, BE28). */
static int wrap_expr(const ir_expr *e)
{
    int i;
    if (!e)
    {
        return 0;
    }
    if (plain_expr(e))
    {
        return 1;
    }
    e = elem_form(e); /* ir.h, shape 3 on IRX_AT */
    switch (e->kind)
    {
    case IRX_CALL:
        if (e->callee && e->callee->reference)
        {
            /* a REFERENCE routine: written between the two ADD2 too, its constant or worked
             * out argument stored into a word of this frame behind the first one (probe
             * tests/oracle/be AQ02 lines 16 to 18, "OUTPUT(1,'I4',byref(9))": W ADD2
             * B.10B,44B; W MOVE 11B,B.24B; CALL byref,1B,B.24B; IF K RET; W ADD2
             * B.10B,-44B). Measured with a data-element, a constant and v + w only. */
            if (!std_call_plain(e) || e->leave_slot || e->a)
            {
                return 0;
            }
            for (i = 0; i < e->nargs; i++)
            {
                if (!plain_expr(e->args[i].e))
                {
                    return 0;
                }
            }
            return 1;
        }
        /* (an in-value that is a constant or a data-element is loaded into W1 behind
         * the ADD2: BE01 line 53, "sub(fact(4), 4 twice)": W ADD2 B.10B,30B; W1 := 4B;
         * CALL; BE28 line 51 the same under a handler. One that is worked out is not
         * measured.) */
        /* (an in-value that is the address of a data-element or of a record in the
         * frame is loaded behind the ADD2 too: BE26 line 53, "OUTPUT(1,'I8',r1 inv(3))":
         * W ADD2 B.10B,44B; R := B.10B; W MOVE 3B,R.24B; W1 := address; CALL) */
        if (!call_is_plain(e) || e->callee->outer ||
            (e->a && e->a->kind != IRX_CONST && !is_place(e->a) &&
             !(e->a->kind == IRX_ADDR && addr_known(e->a) && e->a->a->kind != IRX_ELEM)) ||
            e->leave_slot)
        {
            return 0;
        }
        for (i = 0; i < e->nargs; i++)
        {
            const ir_arg *a = &e->args[i];
            if (a->mode == IRA_DESC)
            {
                continue; /* call_is_plain: nothing with a call in it */
            }
            if (a->mode != IRA_VALUE || !wrap_expr(a->e))
            {
                return 0;
            }
        }
        return 1;
    case IRX_ELEM:
        /* (the record an array lies in is only taken when it has no call in it) */
        return wrap_expr(e->b) && (e->a->kind != IRX_AT || plain_expr(e->a));
    case IRX_AT:
        if (is_rladdr(e->a))
        {
            return 0; /* (plain_expr said no: a call inside the record's place) */
        }
        return wrap_expr(e->a);
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
        return wrap_expr(e->a) && wrap_expr(e->b);
    case IRX_NEG:
    case IRX_ABS:
    case IRX_INV:
    case IRX_BNOT:
    case IRX_NARROW:
    case IRX_WIDEN:
        return wrap_expr(e->a);
    case IRX_REL:
        /* a relation as the value of a parameter, with calls in it: each call between
         * its two ADD2 like any other (tests/oracle/be CO01 lines 76 and 77:
         * "sb(1, f(2) = f(3))" - W SET1 R.24B; W ADD2 B.10B,30B; .. CALL f; ..
         * W ADD2 B.10B,-30B; W ADD2 B.10B,30B; .. CALL f; .. W ADD2 B.10B,-30B;
         * W STZ B.30B; W COMP2 B.24B,W1) */
        return wrap_expr(e->a) && wrap_expr(e->b);
    default:
        return 0;
    }
}

/*
 * "/" AND MOD ON NARROW VALUES THAT ARE NEVER NEGATIVE (Wn UDIV a,b,c - ND5 6395-6430: the
 * quotient goes to c, the remainder to register n)
 *
 * Rule: both operands are brought into registers in their own narrow size - a constant
 *   too - the left one first; then
 *       /     W<right> UDIV left,right,left     the quotient ends in the LEFT register
 *       MOD   W<left>  UDIV left,right,right    the remainder ends in the LEFT register
 *   and the left register holds the result.
 * Why / evidence: PLANC-500 G. Probes BE36 line 20 "v1 / 7": H1 := v1; H2 := 7B;
 *   W2 UDIV W1,W2,W1; HST01 line 105 "v1 MOD v2": .. W2 UDIV W2,W3,W3; W2 =: w; BE38,
 *   BE39. The old code always used registers 2 and 3 and put the result in register 1.
 * Limit: the registers are GIREG's; the routine of the real compiler (GDIV 080167BD, GMOD
 *   08016A37) was not read. The result is used as the whole register with no mask behind
 *   it, as before: BE39 - 300 / 0 on a (0:1000) operand prints -1 in the real program.
 */
static void val_udiv(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    value b;
    int size = (int)e->size;
    int ra;
    int rb;

    val_operand(em, e->a, size, &a);
    val_operand(em, e->b, size, &b);
    narrow_const(&a, size);
    narrow_const(&b, size);
    ra = load_value(em, &a, 0);
    rm->busy[ra] = 1;
    rb = load_value(em, &b, 0);
    rm->busy[ra] = 0;
    if (e->kind == IRX_DIV)
    {
        out(em, "        w%d udiv r%d,r%d,r%d\n", rb - E_W1 + 1, ra - E_W1 + 1, rb - E_W1 + 1,
            ra - E_W1 + 1);
    }
    else
    {
        out(em, "        w%d udiv r%d,r%d,r%d\n", ra - E_W1 + 1, ra - E_W1 + 1, rb - E_W1 + 1,
            rb - E_W1 + 1);
    }
    consume(em, &b);
    rm->ent[rb].kind = WH_NONE; /* it holds the other half of the divide now */
    rm->ent[rb].val = NULL;
    rm->zext[rb] = 4;
    rm->zext[ra] = size;
    take(em, res, ra, size);
}

/* ---- addresses -------------------------------------------------------------------------- */

/*
 * AN ADDRESS AS A VALUE: "ADDR place", A RECORD AS A PARAMETER, IN-VALUE OR OUT-VALUE
 *
 * Rule: an address is not worked out where it stands. It waits, and is brought into a
 *   register by the instruction that needs it - the store, the parameter, RETURN - in
 *   the register that is given out THEN (GIREG, or W1 for an in-value and for RETURN).
 *   It is never moved into its place. What needs code inside it - an index that is an
 *   operation - is worked out where the address stands, as for every place. The load:
 *     a data-element of the module         Wn := address (a word constant)
 *     a place in the frame                 Wn LADDR B.d; a whole record: BYn LADDR B.d
 *     a record inside a record of the      R := address of the outer record (unless R
 *     module                               holds it); BYn LADDR R.offset
 *     an element, index a constant or a    the index is loaded into register n itself:
 *     data-element                         Wn := index; Xn LADDR array(Wn)
 *     an element, index an operation       the index is in its register m already:
 *                                          Xn LADDR array(Wm)
 *   X is the size of an element: BY for an element of an array of records (the front end
 *   has multiplied the index by the size of a record, ir.h IRX_ADDR).
 * Why: in PLANC-500 G an address is a node of its own kind (KIND 6) that the store
 *   routine never moves (GSTOR 0801627F: "the source is not an address node") and that
 *   the load routine (0801A5D7) writes when it is asked for the value. The store has by
 *   then forgotten the register that held the DESTINATION, entry and stamp (GSTOR
 *   08016167), so that register is the first to be given out.
 * Evidence: tests/oracle/be RC01, routine "adr" - "ADDR(ra(2)) =: rp; i =: x;
 *   ADDR(ra(i)) =: rp; ADDR(ra(i + 1)) =: rp": W1 := 100B; BY1 LADDR ra(W1); W1 =: rp;
 *   W MOVE i,x; W2 := i; W2 * 40B; BY1 LADDR ra(W2); W1 =: rp; W3 := i; W3 + 1B;
 *   W3 * 40B; BY1 LADDR ra(W3); W1 =: rp - the address goes to W1 each time, the
 *   register that held rp, and not to the least lately used one (worked out where it
 *   stands it would be W3, then W4); routine "locs" lines 71 and 72 (a local array of
 *   records: BY2 LADDR B.24B(W1), then W2 := 40B; BY2 LADDR B.24B(W2)). RC02 - line 49
 *   "sum(lr)": BY2 LADDR B.30B:S; R := B.10B; W2 =: R.24B; line 51 "sum(r1)":
 *   W2 := address; line 55 "sum(ra(i))": W2 := i; W2 * 21B; BY3 LADDR ra(W2); line 57
 *   "sum(ra(2))": W2 := 42B; BY2 LADDR ra(W2); line 59 "sum(w1.in1)": R := address of
 *   w1; BY2 LADDR R.4B; line 70 "ADDR lr =: rp": BY4 LADDR B.24B. AP02 lines 34 to 40
 *   (elements of 1, 2 and 4 bytes), CO01 "adr", "adn", "adw" (an array parameter),
 *   GEN08 lines 34 and 36, PT02 line 21, BE26 ("r2 RETURN": W1 := address).
 * Limit: an element of a local array of two or four bytes, an index that is itself an
 *   element, a component or IND, an address through a pointer ("ADDR(p.x)") and the
 *   address of a component of a record that is no record itself are not measured:
 *   addr_known says no and they stay the old code's. A constant index into an array
 *   of records that is a parameter cannot be told from one into BYTES and gets the
 *   form of BYTES (addr_elem_is_plain).
 */
static int addr_known(const ir_expr *e)
{
    const ir_expr *p = e->a;
    /* (the address of a component of a record of the module that is one WORD and no
     * record itself: Wn LADDR R.offset behind R := address of the record - BUGS.md T12,
     * tests/oracle/be AD01 and the tutorial program T1206 line 13, "ADDR(corner.py) =: ip":
     * W1 LADDR R.4B; W1 =: ip. A component of another size was not measured.) */
    if (p->kind == IRX_VAR)
    {
        /* (a two-byte component: H3 LADDR R.10B behind R := the record - probe AE20; a
         * one-byte one: BY3 LADDR R.1B behind R := the record - tests/oracle/be PKU26
         * line 37, PKU27 line 27, the byte PLANC-500 G names for ADDR of a component of
         * some bits, src/planc/fe/packed.inc packed_addr_offset) */
        return p->shape != 1 || e->rec_addr || p->size == 4 || p->size == 2 || p->size == 1;
    }
    if (p->kind == IRX_LOCAL)
    {
        return 1;
    }
    /* a record inside a record behind one pointer: BYn LADDR Wm.offset, or R := pointer;
     * BYn LADDR R.offset (tests/oracle/be BE27 lines 44 and 46: BY3 LADDR W2.4B;
     * R := tp; BY2 LADDR R.4B) */
    if (p->kind == IRX_AT)
    {
        /* a component behind a pointer (AE17) or of an element of an array of records
         * (AE19): Xn LADDR Wm.offset / Xn LADDR R.offset behind BY RLADDR */
        if (e->rec_addr)
        {
            return p->shape == 1 && ptr_is_leaf(p);
        }
        if (p->size != 4 && p->size != 2)
        {
            return 0;
        }
        if (is_rladdr(p->a))
        {
            return p->a->a->kind == IRX_ELEM;
        }
        return ptr_is_leaf(p);
    }
    return addr_elem_is_plain(e);
}

static void addr_lazy(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    memset(res, 0, sizeof *res);
    res->kind = V_MEM;
    res->size = 4;
    res->temp = -1;
    res->place = e;
    if (e->a->kind == IRX_AT && !e->rec_addr && is_rladdr(e->a->a))
    {
        /* a component of an element of an array of records: an index that is an operation is
         * worked out where the address stands (place_inner), as for every place */
        res->inner = place_inner(em, e->a);
    }
    else if (e->a->kind == IRX_ELEM)
    {
        const ir_expr *x = e->a->b;
        /* (an index that is an element or a component is loaded into the register the
         * address goes to, as a data-element is: probes AE14, AE15 - W3 := ib(W4);
         * W3 LADDR ia(W3); an index that is an operation stays a part result in its own
         * register, AE16) */
        if (x->kind != IRX_CONST && !is_place(x) && x->kind != IRX_ELEM && x->kind != IRX_AT &&
            !(x->kind == IRX_VAR && x->shape == 1))
        {
            if (rm->npool >= limit_indexed)
            {
                limit_hit("more than 64 indexed operands with a worked-out index in one "
                          "statement");
            }
            res->inner = pool_next(rm);
            eval(em, x, res->inner);
        }
    }
}

/* The register the address goes to: the wanted one, emptied first, or the one GIREG
 * gives. */
static int addr_register(emitter *em, int wanted)
{
    if (!wanted)
    {
        return giveout(em);
    }
    savrg(em, wanted);
    return wanted;
}

/* The address of an element of an array into a register: LADDR array(index register). The
 * index is the one that waited in v->inner, or is worked out here. Returns the register. */
static int addr_load_elem(emitter *em, value *v, int wanted)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *p = v->place->a;
    char sa[96];
    char rn[16];
    int r;
    int q;

    value iv;
    value *in = v->inner;
    if (in)
    {
        q = load_value(em, in, 0);
        rm->busy[q] = 1;
        r = addr_register(em, wanted);
        rm->busy[q] = 0;
    }
    else
    {
        eval(em, p->b, &iv);
        in = &iv;
        r = addr_register(em, wanted);
        q = load_value(em, in, r);
    }
    if (p->a->kind == IRX_DESC) /* an array parameter: addr_elem_is_plain */
    {
        snprintf(sa, sizeof sa, "ind(b.%" PRId64 ")", (int64_t)p->a->value);
    }
    else if (p->a->kind == IRX_LOCAL)
    {
        snprintf(sa, sizeof sa, "b.%" PRId64, (int64_t)p->a->value);
    }
    else
    {
        sym_text(p->a, sa, sizeof sa);
    }
    out(em, "        %s laddr %s(r%d)\n", regname((int)p->size, r, rn, sizeof rn), sa,
        q - E_W1 + 1);
    consume(em, in);
    return r;
}

/* The address of a data-element of the module, as a number or by LADDR. Returns the register. */
static int addr_load_data(emitter *em, const ir_expr *p, int wanted)
{
    struct regmem *rm = rm_of(em);
    char sa[96];
    int r;

    /*
         * THE ADDRESS OF A DATA-ELEMENT OF THE MODULE: A NUMBER, OR LADDR WHEN A REGISTER
         * HOLDS THE DATA-ELEMENT
         *
         * Rule: "ADDR x" is Wn := the address as a number (five or six bytes). When one of
         *   W1..W4 holds x at that moment - x was just loaded or stored from it - the real
         *   compiler writes Wn LADDR x instead (one byte more), into a new register.
         *   The entries "last stored with 0 / 1" and R holding the address of the record
         *   do not count: the number is written.
         * Why: PLANC-500 G writes that; why it does was not read in its code.
         * Evidence (card R6), tests/oracle/be:
         *   PL02 line 27  "ADDR pa =: ppa" behind a call (nothing holds pa): W2 := number;
         *        line 30  "c + 1 =: a; ADDR a =: pb" (W2 holds a): W3 LADDR a;
         *        line 38  "ADDR b =: pb; c + 2 =: b; ADDR pb =: ppa" (W2 holds pb, a store
         *                 of another data-element in between): W4 LADDR pb;
         *        lines 32 and 34, a record and a record pointer behind a call: the number.
         *   PL03 lines 20 and 23  "0 =: a; ADDR a =: pa", "1 =: b; ADDR b =: pb": the number;
         *        line 26  "4 =: r1.f1; ADDR r1 =: q" (R holds the address of r1): the number.
         *   PL01 lines 24 and 26  "ADDR a =: pa; ADDR pa =: ppa": W1 := number; W1 =: pa;
         *        W2 LADDR pa - the two places that kept PL01 open beside the pointer rule.
         *   And the register that held x is FORGOTTEN (entry and stamp), after the new
         *   register was picked: PL01 line 24 picks W2 while W1 still holds pa, and line 25
         *   then gets W1 for the next address (stamp 0, the lowest number) although W3 and
         *   W4 were never used; PL02 line 39 ("c + 3 =: a") gets W2, the register that
         *   held pb, although W1 was stamped earlier (by the call).
         * Limit: the type of x makes no difference in these probes (INTEGER, a pointer).
         */
    int held = find_elem(rm, p);
    r = addr_register(em, wanted);
    sym_text(p, sa, sizeof sa);
    if (held)
    {
        out(em, "        w%d laddr %s\n", r - E_W1 + 1, sa);
        if (held != r)
        {
            forget(rm, held);
        }
    }
    else
    {
        out(em, "        w%d := $%s\n", r - E_W1 + 1, sa);
    }
    return r;
}

static int addr_load(emitter *em, value *v, int wanted)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *e = v->place;
    const ir_expr *p = e->a;
    char sa[96];
    int r;

    if (p->kind == IRX_ELEM)
    {
        r = addr_load_elem(em, v, wanted);
    }
    else if (p->kind == IRX_AT && !e->rec_addr && is_rladdr(p->a))
    {
        /* a component of an element of an array of records: the register of the address is
         * given out first, and the index that BY RLADDR needs is loaded into the SAME
         * register (it loses its stamp and is not kept out of the way - the rule of a record
         * inside a record, asm_place "THE REGISTER THAT IS BEING LOADED LOSES ITS STAMP").
         * Evidence: tests/oracle/be AE19: W3 := 24B; BY RLADDR ra(W3); W3 LADDR R.4B */
        if (v->inner)
        {
            /* an index that was worked out waits in its register: BY RLADDR uses it up, then
             * the register of the address is given out (tests/oracle/be AE22) */
            asm_place(em, p, v->inner, sa, sizeof sa);
            r = addr_register(em, wanted);
        }
        else
        {
            r = addr_register(em, wanted);
            rm->stamp[r] = 0;
            asm_place(em, p, NULL, sa, sizeof sa);
        }
        out(em, "        %s%d laddr %s\n", p->size == 2 ? "h" : "w", r - E_W1 + 1, sa);
    }
    else if (p->kind == IRX_AT)
    {
        r = addr_register(em, wanted);
        rm->busy[r] = 1;
        asm_place(em, p, NULL, sa, sizeof sa);
        rm->busy[r] = 0;
        /* BY for a record, W / H for a component of four / two bytes (addr_known) */
        out(em, "        %s%d laddr %s\n",
            e->rec_addr    ? "by"
            : p->size == 2 ? "h"
                           : "w",
            r - E_W1 + 1, sa);
    }
    else if (p->kind == IRX_LOCAL)
    {
        /*
         * THE REGISTER THAT HOLDS A WORD OF THE FRAME WHOSE ADDRESS IS TAKEN
         *
         * Rule: once the register of the address is given out, a register that holds the
         *   word is forgotten (stamp 0), so it is the first to be given out again.
         * Evidence: PLANC-500 G, tests/oracle exp QF09 lines 7-8, "ADDR (a + 1) =: p" then
         *   OUTPUT(1,'I8',IND p): W1 := a; W1 + 1B; W1 =: B.24B:S; W2 LADDR B.24B:S;
         *   W2 =: p; ... R := W2; W1 := R.0B:S - the load takes W1, which only a stamp of
         *   0 gives (giveout_in) while W3 and W4 are unused; and the LADDR itself takes W2,
         *   so W1 still counts as used when the register of the address is given out.
         * Limit: the routine of G that does this was not read. Forgetting the word at its
         *   LADDR, and not at the store into it, is chosen here; both give QF09's bytes and
         *   no other probe of tests/bytes/MATCH changes. Which of the two G does is NOT
         *   VALIDATED (docs/real-compiler-faults.md, QF09).
         */
        int i;
        r = addr_register(em, wanted);
        for (i = E_W1; i <= E_W1 + 3; i++)
        {
            const what *w = &rm->ent[i];
            if (i != r && w->kind == WH_ELEM && !w->var && w->at < p->value + p->size &&
                p->value < w->at + w->size)
            {
                forget(rm, i);
            }
        }
        /* BY for a whole record and for a one-byte component of a record of the frame
         * (tests/oracle/be PKU26 line 26: BY2 LADDR B.27B) */
        out(em, "        %s%d laddr b.%" PRId64 "\n",
            (e->rec_addr || (p->size == 1 && p->in_record)) ? "by" : "w", r - E_W1 + 1,
            (int64_t)p->value);
    }
    else if (p->shape == 1)
    {
        r = addr_register(em, wanted);
        base_record(em, p->var);
        /* BY for a record inside the record; W, H or BY for a component of four, two or
         * one bytes (addr_known; tests/oracle/be PKU26, PKU27) */
        out(em, "        %s%d laddr r.%" PRId64 "\n",
            (e->rec_addr || p->size == 1) ? "by"
            : p->size == 2 ? "h"
                           : "w",
            r - E_W1 + 1, (int64_t)p->value);
    }
    else
    {
        r = addr_load_data(em, p, wanted);
    }
    rm->zext[r] = 4;
    take(em, v, r, 4);
    rm->stamp[r] = em->pos;
    return r;
}

/* The value of a store, of a parameter or of RETURN: an address waits (addr_load). */
static void eval_src(emitter *em, const ir_expr *e, value *res)
{
    if (e->kind == IRX_ADDR && addr_known(e))
    {
        addr_lazy(em, e, res);
    }
    else
    {
        eval(em, e, res);
    }
}

/* ---- a record into a record -------------------------------------------------------------- */

/* The place of one side of IRX_COPY as this file reads it: an element of an array of
 * records is the element itself (the front end says "the record at the address of the
 * element"). */
static const ir_expr *block_form(const ir_expr *p)
{
    if (p->kind == IRX_AT && p->value == 0 && is_rladdr(p->a) && p->a->a->kind == IRX_ELEM)
    {
        return p->a->a;
    }
    return p;
}

/* The copy wrote `n` bytes at `dst`: every register that names storage it may have
 * written forgets it. PLANC-500 G forgets nothing here (its block move routine
 * 08015478 touches the tables only for "in use") - the owner's limit says ours must. */
static void block_note(emitter *em, const ir_expr *dst, int64_t n)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = 0; i < E_COUNT; i++)
    {
        const what *w = &rm->ent[i];
        if (w->kind != WH_ELEM)
        {
            continue;
        }
        if (i == E_R && !w->var && w->at == 8)
        {
            continue; /* where the next frame lies (load_frees) */
        }
        if (dst->kind == IRX_VAR || (dst->kind == IRX_ELEM && dst->a->kind == IRX_VAR))
        {
            const ir_var *dv = dst->kind == IRX_VAR ? dst->var : dst->a->var;
            if (w->var && may_alias(w->var, dv))
            {
                forget(rm, i);
            }
        }
        else if (dst->kind == IRX_LOCAL)
        {
            if (!w->var && w->at < (int64_t)dst->value + n && (int64_t)dst->value < w->at + w->size)
            {
                forget(rm, i);
            }
        }
        else if (dst->kind == IRX_ELEM)
        {
            if (!w->var)
            {
                forget(rm, i); /* an element of a local array: any local */
            }
        }
        else
        {
            forget(rm, i); /* through an address: anything */
        }
    }
}

/* The copies of a record whose source or target is an array pointer (descriptor): one BY BMOVE
 * with both sides named. Returns 1 when e was one of them. */
static int copy_desc_forms(emitter *em, const ir_expr *src, const ir_expr *dst)
{
    struct regmem *rm = rm_of(em);
    char stext[96];
    char dtext[96];

    if (src->kind == IRX_ADDR_ARR && src->a->kind == IRX_VAR && src->lo == 0 &&
        dst->kind == IRX_DESC && dst->var)
    {
        /* "ADDR array =: ap", lowest index 0 (probe AP04): R := address of ap; BY BMOVE
         * the pooled descriptor (address, 0, highest),R.0B,14B. No W register is given out
         * and none is stamped: the reads that follow take the registers they would have
         * taken without the statement (AP04 lines 20, 22, 24: W2 for the value, W3 for
         * the index, as after the three stores of another lowest index). */
        int n = em->descriptors++;
        sym_text(src->a, stext, sizeof stext);
        pool_desc(em, "vd_%d:   .long %s, %" PRId64 ", %" PRId64 "\n", n, stext, (int64_t)src->lo,
                  (int64_t)src->hi);
        sym_text(dst, dtext, sizeof dtext);
        out(em, "        r := $%s\n", dtext);
        out(em, "        by bmove vd_%d,r.0,$12\n", n);
        forget(rm, E_R); /* R now holds the address of ap: a later read of
                                         * the pointer loads it again (AP04 line 32) */
        block_note(em, dst, 12);
        return 1;
    }
    if (src->kind == IRX_DESC && src->var && dst->kind == IRX_DESC && dst->var)
    {
        /* "ap =: ap2", two array pointers of the module: BY BMOVE ap,ap2,14B with both
         * named. No register is given out and no stamp is touched: the old code wiped
         * every stamp behind it, and the next read took W1 where PLANC-500 G takes W2
         * with W3 for the index (BE20 line 35, "p(IND(ap2)(5))"). */
        sym_text(src, stext, sizeof stext);
        sym_text(dst, dtext, sizeof dtext);
        out(em, "        by bmove %s,%s,$12\n", stext, dtext);
        block_note(em, dst, 12);
        return 1;
    }
    if (src->kind == IRX_CONST && dst->kind == IRX_DESC && dst->var)
    {
        /* "NIL =: ap": ONE BY BMOVE 0B,ap,14B, source the constant, both sides named, no
         * register given out (probe BE20 line 52). Until round fourteen the old code wrote
         * it between the two fences. */
        sym_text(dst, dtext, sizeof dtext);
        out(em, "        by bmove $%" PRId64 ",%s,$12\n", (int64_t)src->value, dtext);
        block_note(em, dst, 12);
        return 1;
    }
    if (src->kind == IRX_DESC && !src->var && dst->kind == IRX_DESC && dst->var)
    {
        /* "NEW type (lo:hi) =: ap": BY BMOVE the three words built in the frame,ap,14B,
         * both named, no register given out and none stamped (probes OC02, OD01 to OD06:
         * the next read of the pointer takes the registers it would have taken without the
         * statement). Until round fourteen the old code wrote it between the two fences. */
        snprintf(stext, sizeof stext, "b.%" PRId64, (int64_t)src->value);
        sym_text(dst, dtext, sizeof dtext);
        out(em, "        by bmove %s,%s,$12\n", stext, dtext);
        block_note(em, dst, 12);
        return 1;
    }
    return 0;
}

/* The target of a record copy that is not moved directly: its address goes into the register r
 * (given out by the caller), and dtext names where the move writes. */
static void copy_dst_in_register(emitter *em, const ir_expr *dst, value *din, int r, char *dtext,
                                 size_t dtext_cap)
{
    struct regmem *rm = rm_of(em);
    char tmp[96];
    int dleaf = is_place(dst);

    rm->busy[r] = 1;
    if (dst->kind == IRX_VAR && dst->shape != 1)
    {
        sym_text(dst, tmp, sizeof tmp);
        out(em, "        w%d := $%s\n", r - E_W1 + 1, tmp);
    }
    else if (dst->kind == IRX_AT && dst->value == 0 && !is_rladdr(dst->a))
    {
        /* through a pointer: the pointer is the address */
        value pv;
        value *pp = din;
        if (!pp)
        {
            eval(em, dst->a, &pv);
            pp = &pv;
        }
        out(em, "        w%d := %s\n", r - E_W1 + 1, src_text(em, pp, tmp, sizeof tmp));
        consume(em, pp);
    }
    else
    {
        if (dleaf)
        {
            operand(dst, tmp, sizeof tmp);
        }
        else
        {
            asm_place(em, dst, din, tmp, sizeof tmp);
        }
        out(em, "        by%d laddr %s\n", r - E_W1 + 1, tmp);
    }
    snprintf(dtext, dtext_cap, "r%d.0", r - E_W1 + 1);
}

/*
 * A RECORD STORED INTO A RECORD: BY BMOVE source,destination,bytes
 *
 * Rule: the two sides are operands like those of any store, and the test that says
 *   whether a store may be ONE MOVE (can_move) says here whether the destination may
 *   stand in the instruction as it is. It may not when the source is reached through a
 *   pointer (IND(p), a record parameter, the record a call gave back), when two
 *   components would meet, and never when it is an element of an array: then its
 *   ADDRESS is brought into the register GIREG gives - Wn := address for a record of
 *   the module, BYn LADDR for one in the frame, for an element and for a component,
 *   Wn := pointer for IND(p) and a record parameter - and the destination is Wn.0B.
 *   That register is given out first; then the source operand is put together (R, an
 *   index), then the destination's if it stands as it is.
 * Why: read in PLANC-500 G - the block move routine 08015478, which GSTOR calls for a
 *   source of a record type (08016094). It takes the smaller of the two sizes
 *   (0801549F), asks the store test 0801C234 unless the destination is indexed
 *   (080154C3-080154D4), and when the answer is no: GIREG (080154D8), the address of
 *   the destination into that register with 0801A71B (080154F7), the operand byte
 *   "Wn.0" (08015509) and the register in use (0801550D) while the source is written
 *   by ASSM with the operation FD20 hex, BY BMOVE (080155EB); then the destination
 *   (08015602 or 0801562D) and the length as a constant (0801565C).
 * Evidence: tests/oracle/be RC02, routine "cops", lines 30 to 41 -
 *     r1 =: lr            BY BMOVE r1,B.24B,21B
 *     lr =: lr2           BY BMOVE B.24B,B.45B,21B
 *     IND(rp) =: lr       BY1 LADDR B.24B; R := rp; BY BMOVE R.0B,W1.0B,21B
 *     lr2 =: IND(rp)      W2 := rp; BY BMOVE B.45B,W2.0B,21B
 *     IND(rp) =: r2       W4 := address of r2; R := rp; BY BMOVE R.0B,W4.0B,21B
 *     ra(i) =: lr         W1 := i; W1 * 21B; BY BMOVE ra(W1),B.24B,21B
 *     lr =: ra(i)         W2 := i; W2 * 21B; BY3 LADDR ra(W2); BY BMOVE B.24B,W3.0B,21B
 *     ra(2) =: ra(3)      W1 := 63B; BY4 LADDR ra(W1); W2 := 42B; BY BMOVE ra(W2),W4.0B
 *     w1.in1 =: r2        R := address of w1; BY BMOVE R.4B,r2,21B
 *     r1 =: w1.in1        BY BMOVE r1,R.4B,21B
 *   and routine "pas", "q =: lr" with q a record parameter: BY1 LADDR B.30B;
 *   BY BMOVE IND(B.24B),W1.0B,21B; "q =: r2": W2 := address of r2. BE26 "s =: d"
 *   between two record parameters (W1 := B.24B; BY BMOVE IND(B.30B),W1.0B,11B) and
 *   "mk(7) =: lr2" (CALL; BY2 LADDR B.41B; R := W1; BY BMOVE R.0B,W2.0B,11B); BE35
 *   lines 40 and 42; GEN22 line 23.
 * Limit: an array pointer stored into another (twelve bytes, IRX_DESC) is not a record
 *   and stays the old code's. What the copy wrote is forgotten here (block_note),
 *   which PLANC-500 G does not do.
 */
static int val_copy(emitter *em, const ir_expr *e)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *src = block_form(e->a);
    const ir_expr *dst = block_form(e->b);
    value v;
    value *din = NULL;
    char stext[96];
    char dtext[96];
    int direct;
    int r = 0;
    int dleaf;

    if (copy_desc_forms(em, src, dst))
    {
        return 1;
    }
    if ((src->kind != IRX_VAR && src->kind != IRX_LOCAL && src->kind != IRX_ELEM &&
         src->kind != IRX_AT) ||
        (dst->kind != IRX_VAR && dst->kind != IRX_LOCAL && dst->kind != IRX_ELEM &&
         dst->kind != IRX_AT))
    {
        return 0;
    }
    if (is_place(src))
    {
        /* a record that lies at a known place: storage, and never "what a register
         * holds" - a register only ever holds one of its components */
        val_leaf(&v, src);
        v.leaf = NULL;
        v.based = src->shape == 1;
    }
    else
    {
        val_place(em, &v, src);
    }
    dleaf = is_place(dst);
    if (!dleaf)
    {
        din = place_inner(em, dst);
    }
    direct = dst->kind != IRX_ELEM && can_move(em, &v, dst, (int)src->size);
    if (!direct)
    {
        r = giveout(em);
        copy_dst_in_register(em, dst, din, r, dtext, sizeof dtext);
    }
    src_text(em, &v, stext, sizeof stext);
    if (direct)
    {
        if (dleaf)
        {
            operand(dst, dtext, sizeof dtext);
        }
        else
        {
            asm_place(em, dst, din, dtext, sizeof dtext);
        }
    }
    out(em, "        by bmove %s,%s,$%" PRId64 "\n", stext, dtext, (int64_t)e->value);
    consume(em, &v);
    if (r)
    {
        rm->busy[r] = 0;
        rm->ent[r].kind = WH_NONE; /* the address was used once; the stamp stays */
        rm->ent[r].val = NULL;
    }
    block_note(em, dst, (int64_t)e->value);
    return 1;
}

static void val_jump(emitter *em, const ir_expr *e, const char *target, label_state *ls, int when);

/* ---- sets: the byte loops of PLANC-500 G ------------------------------------------------ */

/*
 * THE BYTE LOOPS OF THE SET OPERATORS AND THE SET RELATIONS (BE21, BE22)
 *
 * Rule: the real compiler writes both with FIXED registers: the count of the loop is
 *   loaded into W2, the first set's byte into BY1, the second's into BY3, and the bytes
 *   are named as "set(W2)". No register is chosen by the stamps - the compare of
 *   "week = wend" is always
 *       W STZ flag; W STZ index; W2 := index; BY1 := a(W2); BY3 := b(W2); BY1 COMP BY3;
 *       IF >< GO end; D LOOPI index,3B,back; W SET1 flag
 *   and the operators AND / OR / XOR / NOT of sets of more than 4 bytes
 *       W STZ index; W2 := index; BY1 := a(W2); BY1 OR b(W2); BY1 =: temp(W2);
 *       D LOOPI index,7B,back
 *   (the result is moved on by the statement that uses it). The two other forms of
 *   the relation are written with the K flag - "><" and "<" and ">":
 *       W STZ flag; CLRK; W STZ index; ...; BY1 COMP BY3; IF = GO over; SETK; over: ..;
 *       D LOOPI index,3B,back; IF -K GO end; W SET1 flag
 *   and "<=" / "<" AND the second set into the first ("BY3 AND BY1") before the compare, ">="
 *   and ">" the other way ("BY1 AND BY3"). As the condition of an IF or a WHILE there is no
 *   flag: the "IF >< GO" of the compare and the "IF -K GO" behind the loop jump to the
 *   false label themselves.
 * Why: PLANC-500 G writes these with a routine of its own (the instruction texts are fixed,
 *   the registers numbered), not through the register memory: W2, then BY1, then BY3 in
 *   EVERY statement, whatever the stamps said before, and the flag value goes to the register
 *   the stamps give next (W4 after the three). The routine itself was not read; the rule
 *   rests on the probes.
 * Evidence: tests/oracle/be BE21 lines 49 to 67 (sets of four bytes, every relation) and
 *   BE22 lines 31 to 57 and 74 (sets of eight bytes: the operators and every relation),
 *   BE21 line 74 "IF u <= week AND wend >< week" (the jump form).
 * Limit: measured is the jump to the FALSE label ("when" = 0). A jump to the TRUE label
 *   (the left side of an OR) is written with the same loop and a jump over it - what the
 *   real compiler does there was not seen. The three registers are forgotten behind the
 *   code, their stamps come in the order W2, W1, W3; W4 and R are left alone.
 */
/*
 * A RECORD BEHIND AN ADDRESS AS A SIDE OF THE COMPARE LOOP (probes tests/oracle/be RK02, RK03)
 *
 * Rule: the side is IRX_AT over a word that holds an address. A record PARAMETER: the loop
 *   reads through that word as it is, BYn := IND(B.slot)(W2). A POINTER data-element of the
 *   module: the pointer is moved into a word of the frame (`tmp`) inside the loop, right in
 *   front of the load that needs it, and the load reads through that word:
 *       top: W MOVE pa,B.tmp ; W2 := B.idx ; BY1 := IND(B.tmp)(W2) ;
 *            W MOVE pb,B.tmp ; BY3 := IND(B.tmp)(W2)
 *   The move for the LEFT side comes before `W2 := idx`, the one for the RIGHT side before
 *   the load of BY3, and one word of the frame serves both.
 * Evidence: RK02 lines 16, 17, 19 and 20 (the last in an IF), RK03 lines 13 to 15.
 */
static int set_side_is_ptr(const ir_expr *p)
{
    return p->kind == IRX_AT && p->a->kind == IRX_VAR;
}

/*
 * A RECORD INSIDE A RECORD AS A SIDE OF THE COMPARE LOOP (probes RK10, RK11, RK13)
 *
 * Rule: the side is IRX_ADDR over the place of the inner record. In the loop, in front of the
 *   load that needs it, the address is taken and stored into a word of the frame, and the load
 *   reads through that word:
 *       R := o1 ; BY2 LADDR R.4B ; W2 =: B.tmp ; ... BY1 := IND(B.tmp)(W3)
 *   (a record of the frame: BY2 LADDR B.off without R; behind a pointer of the module:
 *   R := pointer first). With such a LEFT side the address goes through W2, the count is
 *   loaded into W3 and the value of the right side into BY4 (BY4 := b(W3)); a right side that
 *   is also such a record takes W2 again and the same word of the frame. With such a RIGHT
 *   side and a plain left side (count in W2) the address goes through W4 and the value into
 *   BY3.
 * Evidence: RK10 lines 19, 20, 22 (a record of the module), RK11 lines 18, 19, 21 (of the
 *   frame), RK13 lines 20, 21 (behind a pointer of the module).
 * Limit: beside a side that is an element or a record behind an address the registers were
 *   not measured (limit_hit in setrel_setup).
 */
static int set_side_is_addr(const ir_expr *p)
{
    return p->kind == IRX_ADDR;
}

/*
 * A RECORD INSIDE AN ELEMENT OF AN ARRAY OF RECORDS AS THE LEFT SIDE (probe RK19)
 *
 * Rule: the side is IRX_ADDR over IRX_AT (the component's offset) over IRX_ADDR over the
 *   element of an array of records of the module. The address is taken again inside the
 *   loop, at its head, in fixed registers: the offset of the element into W3, the element
 *   through BY RLADDR, the inner record through BY2 LADDR, stored into a word of the frame;
 *   the count then goes to W4 and the value of the right side to BY2:
 *       top: W3 := off ; BY RLADDR rb(W3) ; BY2 LADDR R.4B ; W2 =: B.tmp ; W4 := B.idx ;
 *            BY1 := IND(B.tmp)(W4) ; BY2 := a(W4) ; BY1 COMP BY2
 *   A data-element index is worked out before the flag is cleared (W2 := k; W2 * 14B),
 *   saved into a word of the frame once the flag is cleared, and the loop loads it with
 *   W3 := B.save - the rule of an element side (RK04 to RK06, RK12).
 * Evidence: RK19 line 19 (number index, `=`) and line 20 (data-element index, `><`).
 * Limit: measured with a record of the module on the other side (RK19, RK20), on both sides
 *   with a NUMBER index on the right (RK21), beside a record inside a record of the module
 *   (RK22: the element on the left, or on the right with a data-element index); setrel_setup
 *   stops every other mix with limit_hit.
 */
static const ir_expr *addr_side_elem(const ir_expr *p)
{
    const ir_expr *pl = p->kind == IRX_ADDR ? p->a : NULL;
    if (pl && pl->kind == IRX_AT && pl->shape == 1 && pl->a && pl->a->kind == IRX_ADDR && pl->a->a &&
        pl->a->a->kind == IRX_ELEM && pl->a->a->a->kind == IRX_VAR)
    {
        return pl->a->a;
    }
    return NULL;
}

/* A record inside a record of the module as a side (RK10, RK22: R := w ; BYn LADDR R.4B). */
static int set_side_is_modrec(const ir_expr *p)
{
    return p->kind == IRX_ADDR && p->a->kind == IRX_VAR;
}

/* Is the place of the inner record one of the measured kinds (see above)? */
static int addr_side_known(const ir_expr *p)
{
    const ir_expr *pl = p->a;
    if (pl->kind == IRX_VAR || pl->kind == IRX_LOCAL)
    {
        return 1;
    }
    if (addr_side_elem(p))
    {
        return 1;
    }
    return pl->kind == IRX_AT && pl->shape == 1 && (pl->a->kind == IRX_VAR || pl->a->kind == IRX_LOCAL) &&
           pl->a->size == 4;
}

static void set_side_load(emitter *em, const ir_expr *p, int tmp, int reg)
{
    char pt[96];
    char comp[96];
    if (set_side_is_ptr(p))
    {
        sym_text(p->a, pt, sizeof pt);
        out(em, "        w move %s,b.%d\n", pt, tmp);
    }
    else if (set_side_is_addr(p))
    {
        asm_place(em, p->a, NULL, comp, sizeof comp);
        out(em, "        by%d laddr %s\n", reg, comp);
        out(em, "        w%d =: b.%d\n", reg, tmp);
    }
}

static void set_text_at(const ir_expr *p, int tmp, int reg, char *buf, size_t cap);

static void set_text(const ir_expr *p, char *buf, size_t cap)
{
    set_text_at(p, 0, 2, buf, cap);
}

/* The operand of a side with the index in register `reg` (2 or 4). */
static void set_text_at(const ir_expr *p, int tmp, int reg, char *buf, size_t cap)
{
    char base[96];
    if (set_side_is_addr(p))
    {
        operand_fits(snprintf(buf, cap, "ind(b.%" PRId64 ")(r%d)", (int64_t)tmp, reg), cap);
        return;
    }
    if (p->kind == IRX_AT)
    {
        operand_fits(snprintf(buf, cap, "ind(b.%" PRId64 ")(r%d)",
                              set_side_is_ptr(p) ? (int64_t)tmp : (int64_t)p->a->value, reg),
                     cap);
        return;
    }
    if (p->kind == IRX_ELEM)
    {
        p = p->a; /* an element of an array of records: the array, the offset is in the register */
    }
    if (p->kind == IRX_VAR)
    {
        sym_text(p, base, sizeof base);
    }
    else
    {
        snprintf(base, sizeof base, "b.%" PRId64, (int64_t)p->value);
    }
    operand_fits(snprintf(buf, cap, "%s(r%d)", base, reg), cap);
}

/* W1..W3 are used by the loop: what they hold is saved or forgotten. A register marked in
 * use holds a side that was worked out first (setrel_setup) and is stored into its word of
 * the pool before the loop starts: it is left as it is. */
static void set_regs_free(emitter *em)
{
    struct regmem *rm = rm_of(em);
    int i;
    for (i = E_W1; i <= E_W1 + 2; i++)
    {
        if (rm->busy[i])
        {
            continue;
        }
        savrg(em, i);
        forget(rm, i);
        rm->busy[i] = 0;
    }
}

/* The stamp a register gets when the loop loads it (the position BEFORE the load, as
 * giveout does). `forget` clears a stamp, so the three are kept here and put back behind
 * the code: the registers hold nothing, but they were used after W4 was, and the value
 * that comes next goes to W4 (BE22: "w4 := b.14" behind every relation). */
static int64_t set_stamps[E_COUNT];

static void set_stamp(emitter *em, int reg)
{
    set_stamps[reg] = em->pos;
    rm_of(em)->stamp[reg] = em->pos; /* the load that follows moves the position on */
}

static void set_stamps_put_back(emitter *em, int first, int last)
{
    int i;
    for (i = first; i <= last; i++)
    {
        rm_of(em)->stamp[i] = set_stamps[i];
    }
}

/* IRX_SETOP as a statement. */
static void val_setop(emitter *em, const ir_expr *e)
{
    char ta[96];
    char tb[96];
    char td[96];
    char top[24];
    const char *op = e->value == 0 ? "and" : e->value == 1 ? "or" : "xor";

    set_regs_free(em);
    snprintf(top, sizeof top, "M%d", own_label(em));
    out(em, "        w stz b.%" PRId64 "\n", (int64_t)e->hi);
    set_stamp(em, E_W1 + 1);
    out(em, "%s:\n", top); /* the loop starts at the load of the count */
    out(em, "        w2 := b.%" PRId64 "\n", (int64_t)e->hi);
    set_stamp(em, E_W1);
    set_text(e->a, ta, sizeof ta);
    set_text(e->c, td, sizeof td);
    out(em, "        by1 := %s\n", ta);
    if (e->value == 3)
    {
        out(em, "        by1 inv\n");
    }
    else
    {
        set_text(e->b, tb, sizeof tb);
        out(em, "        by1 %s %s\n", op, tb);
    }
    out(em, "        by1 =: %s\n", td);
    out(em, "        w loopi b.%" PRId64 ",$%" PRId64 ",%s:h\n", (int64_t)e->hi, (int64_t)e->lo - 1,
        top);
    forget(rm_of(em), E_W1);
    forget(rm_of(em), E_W1 + 1);
    set_stamps_put_back(em, E_W1, E_W1 + 1);
    /* The word of the count is free again behind the loop: a second set operator of the same
     * source statement takes it for its own count (probes SQ14, SQ15, SQ24: "NOT d OR e =: f"
     * has the second count in the word of the first); the result stays taken. */
    {
        const ir_hidden *h;
        int i;
        for (h = em->rt->hidden, i = 0; h; h = h->next, i++)
        {
            if (h->kind == IRH_SET_TEMP && (int64_t)h->offset == (int64_t)e->hi &&
                em->hid_slot[i] >= 0)
            {
                em->slot[em->hid_slot[i]] = 0;
            }
        }
    }
}

/* What the parts of setrel_code share. */
typedef struct
{
    int flag;
    const char *target;
    label_state *ls;
    int when;
    int op;
    int kform;
    int sub;
    int idx;
    int tmp;
    int count_in_w2; /* W2 holds the count when the right side is read */
    int cnt;         /* the word register of the count: 2, or 3 behind an address on the left */
    int rv;          /* the byte register of the right side's value: 3, or 4 with cnt 3 */
    int var_idx;     /* a side is an element with a data-element index */
    value sv[2];
    int sv_tmp[2];
    char top[24];
    char mid[24];
    char end[24];
    char skip[24];
    const char *fail; /* where a byte that differs jumps to */
    ir_expr side[2];  /* the word of the pool of a side that was worked out (a, b) */
} setrel_state;

/* A side of a set relation that is not a place: a set of one word worked out by AND, OR,
 * XOR or NOT (src/planc/fe/lower.c, set_relation). */
static int set_side_worked(const ir_expr *p)
{
    return p->kind != IRX_VAR && p->kind != IRX_LOCAL && p->kind != IRX_AT && p->kind != IRX_ELEM &&
           p->kind != IRX_ADDR;
}

/*
 * A SIDE OF A SET RELATION THAT IS WORKED OUT FIRST (probes tests/oracle/be NH01 to NH06)
 *
 * Rule: a side that is not a place ("(odds OR evens) = odds") is worked out into a register
 *   before anything else, the left side first; the register is held. Then the flag is
 *   cleared and the word of the count is taken; then each held register is stored into a
 *   temporary of the pool of its own, taken as it is stored, in the order of the REGISTER
 *   NUMBERS (not of the sides), and only then is the count cleared. The loop reads the side
 *   from its word:
 *       W4 := odds ; W4 OR evens ; W1 := evens ; W1 OR odds
 *       W STZ flag ; W1 =: B.64B ; W4 =: B.70B ; W STZ B.60B (the count)
 *       W2 := B.60B ; BY1 := B.70B(W2) ; BY3 := B.64B(W2) ...
 *   and with the left side in W1, the right in W2: W1 =: B.74B ; W2 =: B.100B.
 * Evidence: NH06 lines 12 to 14 (flag B.54B, count B.60B, operands B.64B and B.70B); NH02
 *   line 13 (left W1 =: B.74B, right W2 =: B.100B);
 *   docs/measurements/set-relation-worked-side-2026-11-28.md (the same frame order with flag
 *   B.100B, count B.104B, operand B.110B).
 */
static void setrel_worked_store(emitter *em, ir_expr *e, setrel_state *ss, const int wr[2])
{
    struct regmem *rm = rm_of(em);
    int n;
    for (n = 0; n < 2; n++)
    {
        /* the lower register first; with one side worked out only that one */
        int k = (wr[0] && wr[1]) ? ((wr[0] < wr[1]) == (n == 0) ? 0 : 1) : (wr[0] ? 0 : 1);
        if (wr[k] && (n == 0 || (wr[0] && wr[1])))
        {
            int t = temp_take(em, 4);
            out(em, "        w%d =: b.%d\n", ORD(wr[k]), t);
            rm->busy[wr[k]] = 0;
            memset(&ss->side[k], 0, sizeof ss->side[k]);
            ss->side[k].kind = IRX_LOCAL;
            ss->side[k].size = 4;
            ss->side[k].value = t;
            if (k == 0)
            {
                e->a = &ss->side[0];
            }
            else
            {
                e->b = &ss->side[1];
            }
        }
    }
}

/* setrel_code: the labels, the indexes of the sides and the word of the count. */
static void setrel_setup(emitter *em, ir_expr *e, setrel_state *ss)
{
    int wr[2] = {0, 0};
    {
        const ir_expr *sd[2];
        int k;
        sd[0] = e->a;
        sd[1] = e->b;
        for (k = 0; k < 2; k++)
        {
            if (set_side_worked(sd[k]))
            {
                value v;
                eval(em, sd[k], &v);
                wr[k] = load_value(em, &v, 0);
                rm_of(em)->busy[wr[k]] = 1;
            }
        }
    }
    snprintf(ss->top, sizeof ss->top, "M%d", own_label(em));
    snprintf(ss->mid, sizeof ss->mid, "M%d", own_label(em));
    snprintf(ss->end, sizeof ss->end, "M%d", own_label(em));
    snprintf(ss->skip, sizeof ss->skip, "M%d", own_label(em));
    /*
     * AN ELEMENT OF AN ARRAY OF RECORDS AS A SIDE (probes tests/oracle/be RK04 to RK06)
     *
     * Rule: the offset of the element is part of the address of its first byte. A NUMBER
     *   index is the constant offset: the loop adds the count to it, `Wn := off; Wn + B.idx`.
     *   A data-element index is worked out BEFORE the flag is cleared (`W3 := k; W3 * 10B`),
     *   saved into a word of the frame once the flag is cleared and before the count is
     *   cleared, and the loop adds the count to that word, `Wn := B.save; Wn + B.idx`. The
     *   word of the count is taken before the saved offsets. The LEFT side uses W2 for it
     *   and so W2 no longer holds the count: a right side that is a plain record then loads
     *   the count into W4 and reads through W4; an element on the right uses `W4 := off;
     *   W4 + W2` when the count is still in W2 and `W4 + B.idx` when it is not.
     * Evidence: RK04 lines 17 to 19, RK05 lines 16, 17, 18 and 23, RK06 lines 15 to 17.
     * Limit: the < <= > >= forms with an element were not measured (limit_hit); ><, measured in RK12,
     *   element beside a pointer or parameter side were measured only where those probes
     *   show them; the other mixes stop here (limit_hit). The < <= > >= forms with an
     *   element were not measured.
     */
    {
        int ea = e->a->kind == IRX_ELEM;
        int eb = e->b->kind == IRX_ELEM;
        int va = ea && e->a->b->kind != IRX_CONST;
        int vb = eb && e->b->b->kind != IRX_CONST;
        int aa = set_side_is_addr(e->a);
        int ab = set_side_is_addr(e->b);
        /* The place of an inner record that was measured (RK10 to RK18): a record of the
         * module or of the frame, or behind a word that holds an address (a pointer of the
         * module or the frame, a record parameter). A record inside an element of an array
         * of records (RK19) takes other registers and is not built. */
        const ir_expr *xa = addr_side_elem(e->a);
        const ir_expr *xb = addr_side_elem(e->b);
        if ((aa && !addr_side_known(e->a)) || (ab && !addr_side_known(e->b)))
        {
            limit_hit("a record inside a place of this kind in a whole-record compare (not "
                      "measured)");
        }
        /* Measured beside such a side: a record of the module on the other side (RK19 with
         * the side on the left, RK20 on the right); the side on both sides with a NUMBER index
         * on the right (RK21); a record inside a record of the module on the other side,
         * with the element on the left or with a data-element index on the right (RK22). */
        if ((xa || xb) &&
            (ss->sub || !((xa && !xb && e->b->kind == IRX_VAR) || (xb && !xa && e->a->kind == IRX_VAR) ||
                          (xa && xb && xb->b->kind == IRX_CONST) || (xa && !xb && set_side_is_modrec(e->b)) ||
                          (xb && !xa && set_side_is_modrec(e->a) && xb->b->kind != IRX_CONST))))
        {
            limit_hit("a record inside an element of an array of records in a whole-record "
                      "compare, beside this other side (BUGS.md T8: not measured)");
        }
        if (xa && xa->b->kind != IRX_CONST)
        {
            va = 1;
        }
        if (xb && xb->b->kind != IRX_CONST)
        {
            vb = 1;
        }
        if ((ea || eb) && ss->sub)
        {
            limit_hit("two records compared with an element of an array of records beside "
                      "< <= > >= (BUGS.md T8: not measured)");
        }
        ss->var_idx = va || vb;
        if (!ss->var_idx)
        {
            set_regs_free(em);
        }
        if (va)
        {
            eval(em, xa ? xa->b : e->a->b, &ss->sv[0]);
        }
        if (vb)
        {
            eval(em, xb ? xb->b : e->b->b, &ss->sv[1]);
        }
    }
    if (ss->flag >= 0)
    {
        out(em, "        w stz b.%d\n", ss->flag);
        ss->fail = ss->end;
    }
    else
    {
        ss->fail = ss->when ? ss->skip : ss->target;
    }
    ss->idx = temp_take(em, 4);
    setrel_worked_store(em, e, ss, wr);
    if ((e->a->kind == IRX_ELEM && e->a->b->kind != IRX_CONST) ||
        (addr_side_elem(e->a) && addr_side_elem(e->a)->b->kind != IRX_CONST))
    {
        if (ss->sv[0].kind != V_REG)
        {
            limit_hit("a record element index that is not worked out into a register");
        }
        else
        {
            savrg(em, ss->sv[0].reg); /* .reg is a register only for V_REG */
            ss->sv_tmp[0] = ss->sv[0].temp;
        }
    }
    if ((e->b->kind == IRX_ELEM && e->b->b->kind != IRX_CONST) ||
        (addr_side_elem(e->b) && addr_side_elem(e->b)->b->kind != IRX_CONST))
    {
        if (ss->sv[1].kind != V_REG)
        {
            limit_hit("a record element index that is not worked out into a register");
        }
        else
        {
            savrg(em, ss->sv[1].reg);
            ss->sv_tmp[1] = ss->sv[1].temp;
        }
    }
    if (ss->var_idx)
    {
        set_regs_free(em); /* (the loop's registers are given up where the loop starts) */
    }
    if (ss->kform)
    {
        /* after the saved offsets of a data-element index, before the count is cleared
         * (RK12 line 16: W STZ flag; W2 =: B.34B; CLRK; W STZ count) */
        out(em, "        clrk\n");
    }
    out(em, "        w stz b.%d\n", ss->idx);
    set_stamp(em, E_W1 + 1);
    if (set_side_is_ptr(e->a) || set_side_is_ptr(e->b) || set_side_is_addr(e->a) ||
        set_side_is_addr(e->b))
    {
        ss->tmp = temp_take(em, 4); /* the word the pointer or address is put into, in the loop */
    }
}

static void setrel_loop_tail(emitter *em, const ir_expr *e, setrel_state *ss);

/* setrel_code: the loop over the bytes of the two sets. */
static void setrel_loop(emitter *em, const ir_expr *e, setrel_state *ss)
{
    struct regmem *rm = rm_of(em);
    char ta[96];
    char tb[96];

    out(em, "%s:\n", ss->top); /* the loop starts at the load of the count */
    /* The head of the loop is a label only the LOOPI from further down reaches: the real
     * compiler clears the register memory there (GENLDEF, label_define), R too - after
     * "a >< b" as the value of an OUTPUT parameter it loads R := B.10B again (probe
     * tests/oracle/be RQ02 line 14). Only R is cleared here: W1 to W3 are given up behind
     * the loop below; whether W4 and the entries "last stored with 0 / 1" go too is not
     * measured. */
    forget(rm, E_R);
    if (addr_side_elem(e->a))
    {
        /* RK19 lines 19 and 20 (see addr_side_elem) */
        const ir_expr *el = addr_side_elem(e->a);
        char at[96];
        if (el->b->kind == IRX_CONST)
        {
            out(em, "        w3 := $%" PRId64 "\n", (int64_t)el->b->value);
        }
        else
        {
            out(em, "        w3 := b.%d\n", ss->sv_tmp[0]);
        }
        set_stamp(em, E_W1 + 2);
        set_text_at(el, 0, 3, at, sizeof at);
        out(em, "        by rladdr %s\n", at);
        out(em, "        by2 laddr r.%" PRId64 "\n", (int64_t)e->a->a->value);
        out(em, "        w2 =: b.%d\n", ss->tmp);
        set_stamp(em, E_W1 + 1);
        forget(rm, E_R);
        ss->cnt = 4;
        ss->rv = 2;
        ss->count_in_w2 = 0;
        out(em, "        w4 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 3);
        set_text_at(e->a, ss->tmp, 4, ta, sizeof ta);
        out(em, "        by1 := %s\n", ta);
        if (addr_side_elem(e->b))
        {
            /* RK21 line 18 and 19: the same side on the right, with a NUMBER index; its
             * address is taken in W4 and BY3, stored into the same word of the frame, and the
             * count is loaded into W2:
             *     W4 := off ; BY RLADDR rb(W4) ; BY3 LADDR R.4B ; W3 =: B.tmp ;
             *     W2 := B.idx ; BY2 := IND(B.tmp)(W2) ; BY1 COMP BY2 */
            const ir_expr *er = addr_side_elem(e->b);
            out(em, "        w4 := $%" PRId64 "\n", (int64_t)er->b->value);
            set_stamp(em, E_W1 + 3);
            set_text_at(er, 0, 4, at, sizeof at);
            out(em, "        by rladdr %s\n", at);
            out(em, "        by3 laddr r.%" PRId64 "\n", (int64_t)e->b->a->value);
            out(em, "        w3 =: b.%d\n", ss->tmp);
            set_stamp(em, E_W1 + 2);
            forget(rm, E_R);
            out(em, "        w2 := b.%d\n", ss->idx);
            set_stamp(em, E_W1 + 1);
            set_text_at(e->b, ss->tmp, 2, tb, sizeof tb);
        }
        else if (set_side_is_modrec(e->b))
        {
            /* RK22 line 19: a record inside a record of the module on the right; its address
             * through R and BY3 into the same word of the frame, the count stays in W4:
             *     R := w ; BY3 LADDR R.4B ; W3 =: B.tmp ; BY2 := IND(B.tmp)(W4) ; BY1 COMP BY2 */
            set_side_load(em, e->b, ss->tmp, 3);
            set_stamp(em, E_W1 + 2);
            set_text_at(e->b, ss->tmp, 4, tb, sizeof tb);
        }
        else
        {
            set_text_at(e->b, ss->tmp, 4, tb, sizeof tb);
        }
        out(em, "        by2 := %s\n", tb);
        out(em, "        by1 comp r2\n");
        setrel_loop_tail(em, e, ss);
        return;
    }
    if (addr_side_elem(e->b) && set_side_is_modrec(e->a))
    {
        /* RK22 line 20: a record inside a record of the module on the left, a record inside
         * an element with a data-element index on the right:
         *     R := w ; BY2 LADDR R.4B ; W2 =: B.tmp ; W3 := B.idx ; BY1 := IND(B.tmp)(W3) ;
         *     W3 := B.save ; BY RLADDR rb(W3) ; BY2 LADDR R.4B ; W2 =: B.tmp ;
         *     W2 := B.idx ; BY4 := IND(B.tmp)(W2) ; BY1 COMP BY4 */
        const ir_expr *el = addr_side_elem(e->b);
        char at[96];
        set_side_load(em, e->a, ss->tmp, 2);
        set_stamp(em, E_W1 + 1);
        out(em, "        w3 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 2);
        set_text_at(e->a, ss->tmp, 3, ta, sizeof ta);
        out(em, "        by1 := %s\n", ta);
        out(em, "        w3 := b.%d\n", ss->sv_tmp[1]);
        set_text_at(el, 0, 3, at, sizeof at);
        out(em, "        by rladdr %s\n", at);
        out(em, "        by2 laddr r.%" PRId64 "\n", (int64_t)e->b->a->value);
        out(em, "        w2 =: b.%d\n", ss->tmp);
        forget(rm, E_R);
        out(em, "        w2 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 1);
        set_text_at(e->b, ss->tmp, 2, tb, sizeof tb);
        out(em, "        by4 := %s\n", tb);
        out(em, "        by1 comp r4\n");
        ss->cnt = 2;
        ss->rv = 4;
        ss->count_in_w2 = 0;
        setrel_loop_tail(em, e, ss);
        return;
    }
    if (addr_side_elem(e->b))
    {
        /* RK20 lines 18 and 19: a record of the module on the left, a record inside an
         * element on the right. The left byte is read first through W2; then the address
         * of the element and of the inner record is taken again in W2 and BY4 and stored
         * into a word of the frame, and the count is loaded into W3 for the right byte:
         *     W2 := B.idx ; BY1 := a(W2) ; W2 := off ; BY RLADDR rb(W2) ; BY4 LADDR R.4B ;
         *     W4 =: B.tmp ; W3 := B.idx ; BY3 := IND(B.tmp)(W3) ; BY1 COMP BY3 */
        const ir_expr *el = addr_side_elem(e->b);
        char at[96];
        out(em, "        w2 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 1);
        set_text_at(e->a, ss->tmp, 2, ta, sizeof ta);
        out(em, "        by1 := %s\n", ta);
        if (el->b->kind == IRX_CONST)
        {
            out(em, "        w2 := $%" PRId64 "\n", (int64_t)el->b->value);
        }
        else
        {
            out(em, "        w2 := b.%d\n", ss->sv_tmp[1]);
        }
        set_stamp(em, E_W1 + 1);
        set_text_at(el, 0, 2, at, sizeof at);
        out(em, "        by rladdr %s\n", at);
        out(em, "        by4 laddr r.%" PRId64 "\n", (int64_t)e->b->a->value);
        out(em, "        w4 =: b.%d\n", ss->tmp);
        set_stamp(em, E_W1 + 3);
        forget(rm, E_R);
        ss->cnt = 3;
        ss->rv = 3;
        ss->count_in_w2 = 0;
        out(em, "        w3 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 2);
        set_text_at(e->b, ss->tmp, 3, tb, sizeof tb);
        out(em, "        by3 := %s\n", tb);
        out(em, "        by1 comp r3\n");
        setrel_loop_tail(em, e, ss);
        return;
    }
    set_side_load(em, e->a, ss->tmp, 2);
    if (set_side_is_addr(e->a))
    {
        /* the address went through W2: the count is loaded into W3 (RK10 line 19) */
        set_stamp(em, E_W1 + 1);
        ss->cnt = 3;
        ss->rv = 4;
        ss->count_in_w2 = 0;
        out(em, "        w3 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 2);
    }
    else if (e->a->kind == IRX_ELEM)
    {
        if (e->a->b->kind == IRX_CONST)
        {
            out(em, "        w2 := $%" PRId64 "\n", (int64_t)e->a->b->value);
        }
        else
        {
            out(em, "        w2 := b.%d\n", ss->sv_tmp[0]);
        }
        set_stamp(em, E_W1);
        out(em, "        w2 + b.%d\n", ss->idx);
        ss->count_in_w2 = 0;
    }
    else
    {
        out(em, "        w2 := b.%d\n", ss->idx);
        set_stamp(em, E_W1);
    }
    set_text_at(e->a, ss->tmp, ss->cnt, ta, sizeof ta);
    out(em, "        by1 := %s\n", ta);
    set_stamp(em, E_W1 + 2);
    set_side_load(em, e->b, ss->tmp, set_side_is_addr(e->a) ? 2 : 4);
    if (set_side_is_addr(e->b) && !set_side_is_addr(e->a))
    {
        set_stamp(em, E_W1 + 3); /* W4 took the address (RK10 line 22) */
    }
    if (set_side_is_addr(e->a))
    {
        /* the count is in W3, the value of the right side goes to BY4 (RK10 lines 19, 20);
         * an element on the right takes W2, which is free again: W2 := offset; W2 + W3
         * (RK14, "o1.q = ra(2)") */
        set_stamp(em, E_W1 + 3);
        if (e->b->kind == IRX_ELEM)
        {
            if (e->b->b->kind == IRX_CONST)
            {
                out(em, "        w2 := $%" PRId64 "\n", (int64_t)e->b->b->value);
            }
            else
            {
                out(em, "        w2 := b.%d\n", ss->sv_tmp[1]); /* RK17 line 20 */
            }
            set_stamp(em, E_W1 + 1);
            out(em, "        w2 + r3\n");
            set_text_at(e->b, ss->tmp, 2, tb, sizeof tb);
        }
        else
        {
            set_text_at(e->b, ss->tmp, 3, tb, sizeof tb);
        }
    }
    else if (e->b->kind == IRX_ELEM)
    {
        if (e->b->b->kind == IRX_CONST)
        {
            out(em, "        w4 := $%" PRId64 "\n", (int64_t)e->b->b->value);
        }
        else
        {
            out(em, "        w4 := b.%d\n", ss->sv_tmp[1]);
        }
        set_stamp(em, E_W1 + 3);
        out(em, ss->count_in_w2 ? "        w4 + r2\n" : "        w4 + b.%d\n", ss->idx);
        set_text_at(e->b, ss->tmp, 4, tb, sizeof tb);
    }
    else if (!ss->count_in_w2 && set_side_is_addr(e->b))
    {
        /* W4 took the address: the count is loaded into W2 again (RK14, "ra(k) >< o1.q") */
        out(em, "        w2 := b.%d\n", ss->idx);
        set_stamp(em, E_W1);
        set_text_at(e->b, ss->tmp, 2, tb, sizeof tb);
    }
    else if (!ss->count_in_w2)
    {
        out(em, "        w4 := b.%d\n", ss->idx);
        set_stamp(em, E_W1 + 3);
        set_text_at(e->b, ss->tmp, 4, tb, sizeof tb);
    }
    else
    {
        set_text_at(e->b, ss->tmp, 2, tb, sizeof tb);
    }
    out(em, "        by%d := %s\n", ss->rv, tb);
    if (ss->sub && !ss->kform)
    {
        out(em, "        %s\n", ss->op == 2 ? "by3 and r1" : "by1 and r3");
    }
    out(em, "        by1 comp r%d\n", ss->rv);
    setrel_loop_tail(em, e, ss);
}

/* setrel_loop: from the jump behind the compare to the LOOPI. */
static void setrel_loop_tail(emitter *em, const ir_expr *e, setrel_state *ss)
{
    if (!ss->kform)
    {
        out(em, "        if >< go %s\n", ss->fail);
        if (ss->flag < 0 && !ss->when)
        {
            jump_note(em, ss->ls);
        }
    }
    else
    {
        out(em, "        if = go %s\n", ss->mid);
        out(em, "        setk\n");
        out(em, "%s:\n", ss->mid);
        if (ss->sub)
        {
            out(em, "        %s\n", ss->op == 3 ? "by3 and r1" : "by1 and r3");
            out(em, "        by1 comp r3\n");
            out(em, "        if >< go %s\n", ss->fail);
            if (ss->flag < 0 && !ss->when)
            {
                jump_note(em, ss->ls);
            }
        }
    }
    out(em, "        w loopi b.%d,$%" PRId64 ",%s:h\n", ss->idx, (int64_t)e->lo - 1, ss->top);
}

/* setrel_code: what the registers hold behind the loop, and the way out. */
static void setrel_exit(emitter *em, const ir_expr *e, setrel_state *ss)
{
    struct regmem *rm = rm_of(em);

    forget(rm, E_W1);
    forget(rm, E_W1 + 1);
    forget(rm, E_W1 + 2);
    if (set_side_is_addr(e->a) || set_side_is_addr(e->b))
    {
        forget(rm, E_R); /* the address of the inner record went through R */
    }
    if (e->a->kind == IRX_ELEM || e->b->kind == IRX_ELEM || set_side_is_addr(e->a) ||
        set_side_is_addr(e->b))
    {
        /* With an element or an inner record (RK10 to RK13: W1 := B.flag) */
        /* With an element on either side the next value goes to W1, never W4 (probes RK04
         * to RK06: every value form continues with "W1 := B.flag"): W4 was loaded in the
         * loop and W1 has the oldest stamp. */
        forget(rm, E_W1 + 3);
        set_stamps[E_W1] = 0;
        set_stamps_put_back(em, E_W1, E_W1 + 3);
    }
    else
    {
        /* W1, W2, W3 in that order: the value that comes after W4 goes to W1, then W2,
         * then W3 (docs/measurements/set-relation-worked-side-2026-11-28.md section 2: W4,
         * W1, W2, W3 behind a relation of two sets as a value; NH06 line 14: the second
         * worked-out side in W1).
         * The three stamps the loop left are given out again in that order. */
        int64_t st[3];
        int i;
        int j;
        for (i = 0; i < 3; i++)
        {
            st[i] = set_stamps[E_W1 + i];
        }
        for (i = 0; i < 3; i++)
        {
            for (j = i + 1; j < 3; j++)
            {
                if (st[j] < st[i])
                {
                    int64_t x = st[i];
                    st[i] = st[j];
                    st[j] = x;
                }
            }
        }
        for (i = 0; i < 3; i++)
        {
            set_stamps[E_W1 + i] = st[i];
        }
        set_stamps_put_back(em, E_W1, E_W1 + 2);
    }
    if (ss->flag >= 0)
    {
        if (ss->kform)
        {
            out(em, "        if -k go %s\n", ss->end);
        }
        out(em, "        w set1 b.%d\n", ss->flag);
        out(em, "%s:\n", ss->end);
        return;
    }
    /* the condition form: the loop ran to its end, so the sets passed the test */
    if (!ss->when)
    {
        if (ss->kform)
        {
            out(em, "        if -k go %s\n", ss->target);
            jump_note(em, ss->ls);
        }
        return;
    }
    if (ss->kform)
    {
        out(em, "        if -k go %s\n", ss->skip);
    }
    out(em, "        go %s\n", ss->target);
    jump_note(em, ss->ls);
    rm->go_pos = em->pos;
    out(em, "%s:\n", ss->skip);
}

/* IRX_SETREL: with flag >= 0 as a value in the word b.flag; with flag < 0 as a jump to
 * `target` when the relation is `when`. */
static void setrel_code(emitter *em, const ir_expr *e, int flag, const char *target,
                        label_state *ls, int when)
{
    setrel_state ss;
    ir_expr ec = *e; /* setrel_setup puts a side that was worked out into a word of the pool */

    ss.flag = flag;
    ss.target = target;
    ss.ls = ls;
    ss.when = when;
    ss.op = (int)e->value;
    ss.kform = ss.op == 1 || ss.op == 3 || ss.op == 5;
    ss.sub = ss.op >= 2;
    ss.tmp = 0;
    ss.count_in_w2 = 1;
    ss.cnt = 2;
    ss.rv = 3;
    ss.var_idx = 0;
    ss.sv_tmp[0] = 0;
    ss.sv_tmp[1] = 0;
    setrel_setup(em, &ec, &ss);
    setrel_loop(em, &ec, &ss);
    setrel_exit(em, &ec, &ss);
}

/*
 * "++" AND "--" ON A WHOLE-BYTE COMPONENT OF A RECORD PACKED (BE11, probe PKI01)
 *
 * Rule: an INTEGER1 or INTEGER2 component of a RECORD PACKED is not added to in place. The
 *   bytes are read as a field of the four bytes that hold them, one is added or taken
 *   away in the register, the field is written back and the register is made a whole
 *   value of the component's size again:
 *       R := address of the record
 *       Wn GETBF R.K,off,width        Wn + 1B  (or Wn - 1B)        Wn PUTBF R.K,off,width
 *       W SHA Wn,32-width             W SHA Wn,-(32-width)
 *   width is 8 or 16 (the bits of the component), K the first byte of the four-byte window
 *   and off the bit where the field starts, counted from the LOW end of the window. The
 *   window is the four bytes at the component, or the LAST four bytes of the record when
 *   the component lies nearer than four bytes to its end: off = (K + 4 - end of the
 *   component) * 8. The value of "++ x" is the register, the new content widened as its
 *   type says (the next use is BY WCONV BYn,Wm).
 * Why: PLANC-500 G writes that, also when the value is not used. A component of a whole word
 *   is W INCR in place; one of some bits (IRX_BITFIELD) is the same GETBF form since the
 *   packed round.
 * Evidence: tests/oracle/be PKI01 (record of INTEGER1, INTEGER, INTEGER1, INTEGER2, INTEGER1,
 *   nine bytes): q1 R.0B,30B,10B; q3 R.5B,30B,10B; q4 R.5B,10B,20B (SHA 20B); q5 R.5B,0B,10B;
 *   q2 W INCR R.1B. BE11 line 67.
 * Limit: only a SIGNED component of a record that is a data-element of the module and has
 *   at least four bytes. A component that is never negative, one of a local record or behind
 *   a pointer, and a shorter record were not measured and stop the compile.
 */
static void val_packed_incr(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *pl = e->b;
    ir_expr w;
    char text[96];
    int width = (int)pl->size * 8;
    int rec;
    int b;
    int k;
    int off;
    int r;
    const char *op = e->kind == IRX_INCR ? "+" : "-";

    if (!(pl->kind == IRX_VAR && pl->shape == 1 && pl->var && (pl->size == 1 || pl->size == 2)) ||
        pl->nonneg)
    {
        limit_hit("++ or -- on a component of a RECORD PACKED that is not a signed one-byte or "
                  "two-byte component of a record of the module (BUGS.md A2)");
        if (res)
        {
            val_const(res, 0); /* the caller reads a value; the statement is thrown away */
        }
        return; /* pl->var may be NULL here */
    }
    rec = (int)pl->var->size;
    b = (int)pl->value;
    if (rec < 4)
    {
        limit_hit("++ or -- on a component of a RECORD PACKED of less than four bytes");
        if (res)
        {
            val_const(res, 0);
        }
        return;
    }
    k = b;
    if (rec - k < 4)
    {
        k = rec - 4; /* the last four bytes of the record */
    }
    off = (k + 4 - (b + (int)pl->size)) * 8;
    w = *pl;
    w.value = k;
    w.in_packed_rec = 0;
    w.size = 4;
    asm_place(em, &w, NULL, text, sizeof text); /* R := address; R.K */
    r = giveout(em);
    out(em, "        w%d getbf %s,$%d,$%d\n", r - E_W1 + 1, text, off, width);
    out(em, "        w%d %s $1\n", r - E_W1 + 1, op);
    out(em, "        w%d putbf %s,$%d,$%d\n", r - E_W1 + 1, text, off, width);
    out(em, "        w sha r%d,$%d\n", r - E_W1 + 1, 32 - width);
    out(em, "        w sha r%d,$%d\n", r - E_W1 + 1, -(32 - width));
    store_note(em, pl); /* the bytes of the record changed */
    rm->zext[r] = 4;
    take(em, res, r, (int)pl->size);
}

/*
 * "++" AND "--" ON A PLAIN DATA-ELEMENT WHEN THE VALUE IS USED ("++ g =: h", "p(++ g)")
 *
 * Rule (as a statement, value not used, it is X INCR / X DECR in place: val_statement):
 *   a data-element of the MODULE   R := the address of g       (as a number)
 *                                  Xn := R.0B ; Xn + 1B ; Xn =: R.0B     (- 1B for "--")
 *     in the size of g (W, H or BY), Xn the register GIREG gives. When one of W1..W4
 *     holds g at that moment the address is loaded with W RLADDR g instead, and that
 *     register is forgotten before the new one is picked.
 *   a data-element of a ROUTINE (a local, a parameter)
 *                                  Xn := B.x ; Xn + 1B ; Xn =: B.x
 *     and when a register holds it, that register is used and no load is written.
 *   The register is the value of the expression. Behind it R is loaded again for the
 *   next such expression on the same data-element, the data-element is read from memory
 *   again, and its entries "last stored with 0 / 1" are kept as for every operation in
 *   place (write_note_in_place).
 * Why: PLANC-500 G writes that; why a data-element of the module goes through R was not
 *   read in its code.
 * Evidence, every line run on PLANC-500 G (BUGS.md C19; tests/oracle/be, listings in
 *   tests/bytes/golden):
 *   RM07D  "0 =: g2; ++ g2 =: g3; g2 =: e": R := address; W2 := R.0B; W2 + 1B;
 *          W2 =: R.0B; W2 =: g3; W STZ e.
 *   RM07E  "-- g1 =: h" (W1 - 1B); "++ g2 =: h; g2 =: e" (W MOVE g2,e: from memory);
 *          "++ g3 =: h; h =: e" (W2 =: e: the register holds h); "++ g4 + 1 =: h" (W2 + 1B
 *          twice); "p(++ g5)"; INTEGER2 "++ s1 =: s2" (H2 := R.0B; H2 + 1B; H2 =: R.0B);
 *          a data-element of a routine "++ l =: m" (W1 := B.24B; W1 + 1B; W1 =: B.24B;
 *          W1 =: B.30B) and "-- l =: m".
 *   RM07F  twice in a row on the same data-element (R := address both times); a register
 *          holds it ("c + 1 =: g2; ++ g2 =: h": W2 =: g2; W RLADDR g2; W2 := R.0B);
 *          INTEGER1 (BY2 := R.0B; BY2 + 1B); a range (0:255); "IF ++ g3 > 30" (W2 COMP 36B).
 *   RM07G  a data-element of a routine a register holds ("c + 1 =: l; ++ l =: m":
 *          W1 =: B.30B; W1 + 1B; W1 =: B.30B; W1 =: B.34B - no load); INTEGER2 and
 *          INTEGER1 of a routine (H2 := B.40B; BY2 := B.44B); a parameter.
 * Limit: a data-element of the module or of a routine that is no component and no
 *   element (those have their own forms: W INCR ia(W1), R.4B; GETBF for some bits).
 */
static void val_incr_plain(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *pl = e->b;
    const char *op = e->kind == IRX_INCR ? "+" : "-";
    char sym[96];
    char rn[16];
    int size = (int)pl->size;
    int held = find_elem(rm, pl);
    int r;

    if (pl->kind == IRX_LOCAL)
    {
        if (held)
        {
            r = held; /* RM07G line 15: the register that holds it */
        }
        else
        {
            r = giveout(em);
            out(em, "        %s := b.%" PRId64 "\n", regname(size, r, rn, sizeof rn),
                (int64_t)pl->value);
        }
        out(em, "        %s %s $1\n", regname(size, r, rn, sizeof rn), op);
        out(em, "        %s =: b.%" PRId64 "\n", regname(size, r, rn, sizeof rn),
            (int64_t)pl->value);
    }
    else
    {
        sym_text(pl, sym, sizeof sym);
        if (held)
        {
            out(em, "        w rladdr %s\n", sym); /* RM07F line 20 */
            forget(rm, held);
        }
        else
        {
            out(em, "        r := $%s\n", sym);
        }
        forget(rm, E_R); /* RM07F lines 15 and 16: R is loaded again */
        r = giveout(em);
        out(em, "        %s := r.0\n", regname(size, r, rn, sizeof rn));
        out(em, "        %s %s $1\n", regname(size, r, rn, sizeof rn), op);
        out(em, "        %s =: r.0\n", regname(size, r, rn, sizeof rn));
    }
    write_note_in_place(em, pl); /* the registers forget it; entries 0 and 1 stay */
    rm->zext[r] = 4;
    take(em, res, r, size);
}

static void val_textrel(emitter *em, const ir_expr *e, int t);
static void val_textrel_to(emitter *em, const ir_expr *e, int t, const char *target);

static void eval_node(emitter *em, const ir_expr *e, value *res);
static void row_desc_build(emitter *em, const ir_expr *x, int t);

/* The value of e, with the node it is the value of noted on it (value.node, for the
 * facts of a host program). */
static void eval(emitter *em, const ir_expr *e, value *res)
{
    eval_node(em, e, res);
    res->node = e;
    /* a part result in a register: the host's copy of the register is this value */
    if (res->kind == V_REG && res->reg >= E_W1 && res->reg <= E_W4 && fact_sink)
    {
        fact_keep(em, e, res->reg, 4);
    }
}

static void eval_const(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    int r;

    if (e->shape == 1 && e->size == 1)
    {
        /* "ABS set": a byte load into a register, not a constant in the instruction
         * (ir.h, IRX_CONST shape 1; probe BE21 line 70: BY2 := 7B; W2 =: i). The
         * register is the next one GIREG gives and the value is a narrow part result
         * like a byte read from memory. */
        char rn1[16];
        r = giveout(em);
        /* A number over 127 does not fit the signed byte the constant is typed in, so
         * the real compiler writes it as a halfword literal (BE22 line 66: ABS of a
         * set of 128 bits is BY2 := CE 00 80). nd500-as wrote CD 80 for it whatever
         * suffix the text had, until 2026-10-14; since then an explicit ":h" on a
         * constant stands (pcc-nd500, src/nd500-as/optable.c, decide_operand;
         * BUGS.md C16), so the suffix is written here. Measured for 128 only; the
         * other values from 128 to 255 follow the same reason (they do not fit the
         * signed byte) and were not run on the real compiler. */
        if (e->value > 127 && e->value <= 255)
        {
            out(em, "        %s := $%" PRId64 ":h\n", regname(1, r, rn1, sizeof rn1),
                (int64_t)e->value);
        }
        else
        {
            out(em, "        %s := $%" PRId64 "\n", regname(1, r, rn1, sizeof rn1),
                (int64_t)e->value);
        }
        rm->zext[r] = 1;
        take(em, res, r, 1);
        return;
    }
    if (e->real)
    {
        /* a REAL literal (ir.h, IRX_CONST with `real`; src/planc/fe/lower.c, new_real_const) */
        if (e->real == IR_REAL_D && e->hi)
        {
            /* the 8-byte constant of a REAL8: high word in `value`, low word in `lo` */
            val_const(res, (int64_t)(((uint64_t)(uint32_t)e->value << 32) | (uint32_t)e->lo));
        }
        else
        {
            val_const(res, e->hi ? (int64_t)(uint32_t)e->value : (int64_t)e->value);
        }
        res->real = e->real;
        res->size = e->real == IR_REAL_D ? 8 : 4;
        res->raw = e->hi != 0;
        return;
    }
    val_const(res, (int64_t)e->value);
    res->lit = e->literal;
    return;
}

static int eval_incr(emitter *em, const ir_expr *e, value *res)
{
    if (e->b->kind == IRX_BITFIELD)
    {
        packed_incr(em, e, 1, res); /* packed.inc: GETBF, + 1B, PUTBF */
        return 1;
    }
    if (e->b->in_packed_rec && e->b->size < 4)
    {
        val_packed_incr(em, e, res); /* the register is the value */
        return 1;
    }
    if ((e->b->kind == IRX_VAR || e->b->kind == IRX_LOCAL) && e->b->shape == 0)
    {
        val_incr_plain(em, e, res); /* a plain data-element, the value is used */
        return 1;
    }
    return 0;
}

static void eval_var(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    int r;
    char rn[16];
    int size = (int)e->size;

    if (e->kind == IRX_VAR && e->shape == 1)
    {
        val_place(em, res, e); /* a component of a module record: through R */
        return;
    }
    if (e->kind == IRX_LOCAL && e->shape == 2)
    {
        /* MININDEX / MAXINDEX of an array parameter: the word of the descriptor is
         * brought into a register where it is read and is a part result from then
         * on (GINDEX 08019362: Wn := word, entry := the node; probe GEN35 line 7:
         * W1 := B.30B:S; W1 =: B.44B:S for the start value MININDEX(v,1)) */
        r = giveout(em);
        out(em, "        %s := b.%" PRId64 "\n", regname(size, r, rn, sizeof rn),
            (int64_t)e->value);
        rm->zext[r] = size;
        take(em, res, r, size);
        return;
    }
    val_leaf(res, e);
    res->based = e->shape == 1; /* a component of a record in the frame */
    return;
}

static int eval_new(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;

    /*
     * NEW: THE ADDRESS IS PUT INTO A WORD OF THE FRAME RIGHT BEHIND THE CALL
     *
     * Rule: the size goes into W1 (a number of bytes that is worked out, or the size
     *   of the type as a constant: W1 := 10B; with IN array the descriptor of the
     *   array is copied into the parameter block first: R := B.10B; BY BMOVE
     *   descriptor,R.24B,14B), then CALL #DEMAND / #NEW and the error exit. The
     *   address that comes back in W1 is NOT used from the register: it is stored
     *   into a word of the frame at once (W1 =: B.24B) and the register forgotten,
     *   and the store that follows moves it from there (W MOVE B.24B,q).
     * Why: PLANC-500 G writes that. The old code left the address in W1 and stored it
     *   from there.
     * Evidence: tests/oracle/be BE19 lines 66 and 70 ("NEW node IN heap =: q": ..
     *   W1 := 10B; CALL #NEW; IF K RET; W1 =: B.24B; W MOVE B.24B,q) and BE20 line
     *   42 (CALL #DEMAND; IF K RET; W1 =: B.24B; W1 := lowest index; ..).
     * Limit: the size is a plain value (plain_expr) - a size with a call in it is
     *   not measured and stays the old code's (it is not given to this routine).
     */
    if (e->b && !plain_expr(e->b))
    {
        return 0;
    }
    if (e->b && e->b->kind == IRX_MUL && e->b->a->kind == IRX_CONST && e->b->b->kind == IRX_CONST)
    {
        /* NEW of an array whose bounds are constants: the count of members times the
         * size of one is NOT multiplied at compile time - W1 := count; W1 * size - and
         * it is written in W1 itself, whatever the stamps are (probe BE20 line 42:
         * W1 := 3B; W1 * 4B, where the stamps say W2). */
        val_const(&a, (int64_t)e->b->a->value);
        load_value(em, &a, E_W1);
        consume(em, &a);
        out(em, "        w1 * $%" PRId64 "\n", (int64_t)e->b->b->value);
        forget(rm, E_W1);
        rm->stamp[E_W1] = em->pos;
    }
    else if (e->b)
    {
        eval(em, e->b, &a);
        load_value(em, &a, E_W1);
        consume(em, &a);
    }
    else
    {
        if (e->a)
        {
            out(em, "        r := b.8\n");
            forget(rm, E_R);
            gen_descriptor(em, e->a, "r", 20);
        }
        val_const(&a, (int64_t)e->value);
        load_value(em, &a, E_W1);
        consume(em, &a);
    }
    call_clobber(em);
    out(em, "        call ndlib_%s,$0\n", e->b ? "DEMAND" : e->a ? "NEW" : "DEMAND");
    call_done(em);
    /*
     * NEW AND DISPOSE DO NOT CALL THE HANDLER IN FORCE
     *
     * Rule: behind CALL #NEW, CALL #DEMAND and CALL #DISPOSE stands IF K RET, also
     *   inside the reach of ON ROUTINEERROR, where every other call - a routine of
     *   the program, OUTPUT - is followed by IF -K GO; CALL handler.
     * Why: PLANC-500 G writes that. So a NEW that finds no room gives NIL and the
     *   program goes on (the tutorial program T1207 counts on it: it makes records
     *   until NEW gives NIL, and its handler never runs).
     * Evidence: tests/oracle/be ND01 (a handler in force): "NEW node IN heap" CALL
     *   #NEW; IF K RET - "NEW node" and "NEW INTEGER ARRAY (0:3)" CALL #DEMAND;
     *   IF K RET - "DISPOSE q" CALL #DISPOSE; IF K RET - and beside them "f(3) =: n"
     *   and OUTPUT with IF -K GO; CALL handler. tests/tutorial/ch12/T1207, listing
     *   line 19. Until 2026-10-13 ours called the handler here, and T1207 printed
     *   the handler's text for ever.
     * Limit: in a routine declared inside a routine (leave_slot) the form behind
     *   NEW was not measured and stays as it was.
     */
    after_call(em, 0, e->leave_slot);
    take(em, res, E_W1, 4);
    savrg(em, E_W1);
    return 1;
}

static void eval_add(emitter *em, const ir_expr *e, value *res)
{
    int r;
    int size = (int)e->size;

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
     * Where it disappears (round four, byte-differences.md 10.5): in ASSM,
     *   0801B276-0801B28C - an add whose operand is the constant 0 writes nothing.
     *   GADD (08016660) has no test of its own, so the LEFT operand is brought into
     *   a register as for every add, and the register then holds the add's result,
     *   a part result: "IF a + 0 < b" is W2 := a; W2 COMP b, "p(a + 0)" is
     *   W2 := a; R := B.10B; W2 =: R.24B, "ia(a + 0) =: w" is W2 := a;
     *   W MOVE ia(W2),w (probe NW02 lines 19 to 21). Until round eight ours kept a
     *   as storage in a compare (the `noplain` mark of round three covered the
     *   store and the conversion only).
     * Limit: leaving an add of 0 out cannot change what a program computes. An add
     *   of 0 to a value of one or two bytes does not come here: the front end
     *   makes it a word add (src/planc/fe/lower.c, binary; probe NW03).
     */
    if (e->b->kind == IRX_CONST && e->b->value == 0)
    {
        eval(em, e->a, res);
        if (res->kind != V_CONST)
        {
            r = load_value(em, res, 0);
            take(em, res, r, size);
        }
        return;
    }
    val_binary(em, e, "+", 1, res);
    return;
}

static void eval_mod_pow(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    value b;
    char sa[96];
    char sb[96];
    char rn[16];
    int r;
    int q;
    int size = (int)e->size;

    /* Xn DIV4 a,b,Xq: the remainder to register n, a / b to register q (ND5 6311-6330);
     * Xn IXI base,exponent (CP 4.2 lines 10 and 12). The register of the result is
     * given out first, then the one for the quotient (probe GEN11 lines 12 and 34:
     * W1 DIV4 a,b,W3 and W2 DIV4 a,5B,W4). */
    if (e->kind == IRX_MOD && e->no_sign)
    {
        val_udiv(em, e, res);
        return;
    }
    if (e->real)
    {
        /* a REAL base and a word exponent: Fn AXI base,exponent (probe RX01); the exponent
         * is an INTEGER operand of its own size, the result is in the next F register */
        val_operand(em, e->a, (int)e->size, &a);
        val_operand(em, e->b, 4, &b);
        r = giveout_in(em, REGFIRST(e->real));
        src_text(em, &a, sa, sizeof sa);
        src_text(em, &b, sb, sizeof sb);
        out(em, "        %s axi %s,%s\n", regname((int)e->size, r, rn, sizeof rn), sa, sb);
        consume(em, &a);
        consume(em, &b);
        take(em, res, r, (int)e->size);
        return;
    }
    val_operand(em, e->a, size, &a);
    val_operand(em, e->b, size, &b);
    r = giveout(em);
    q = 0;
    if (e->kind == IRX_MOD)
    {
        rm->busy[r] = 1;
        q = giveout(em);
        rm->busy[r] = 0;
    }
    src_text(em, &a, sa, sizeof sa);
    src_text(em, &b, sb, sizeof sb);
    if (e->kind == IRX_MOD)
    {
        out(em, "        %s div4 %s,%s,r%d\n", regname(size, r, rn, sizeof rn), sa, sb,
            q - E_W1 + 1);
    }
    else
    {
        out(em, "        %s ixi %s,%s\n", regname(size, r, rn, sizeof rn), sa, sb);
    }
    consume(em, &a);
    consume(em, &b);
    /*
     * AFTER A NARROW DIV4 THE REST OF THE REMAINDER'S REGISTER IS ZERO
     *
     * Rule: after "BYn DIV4" / "Hn DIV4" register n is zero above the one or two
     *   bytes of the remainder, so the remainder is used as the whole register with
     *   no "Wn AND mask" behind it. Nothing is assumed for IXI (not looked up).
     * Why: PLANC-500 G uses the whole register (tests/oracle/be BE36 line 44: H3 DIV4
     *   and then W3 as it stands). Whether that is right is a fact about the machine,
     *   and the emulator is not the authority for it. The authority, read in round
     *   five (docs/be-nd500/byte-differences.md 11.3 has the lines):
     *   - the ND-500 Reference Manual ND-05.009.4, 7.4 "Data in registers": "When
     *     using the integer registers for BIt, BYte and Halfword, the unused upper
     *     part of the register is always zero-filled rather than sign-extended when
     *     data is loaded to the register"; its DIV4 section (11.14) says only "The
     *     remainder is stored in the specified register";
     *   - the ND-5000 microcode MICRO-5800-B30 (the ND5000UC repository): DIV4BY
     *     002553 and DIV4HW 002557 end in DIV4_COMM, whose last word 027500 writes
     *     the remainder to the register with "ALU,XOR TYP,DR .. D,ALU,REG37" - one
     *     pass through the ALU with the type of the instruction, the same form the
     *     load LOADT 000206 writes its register with ("ALU,A TYP,DR .. D,ALU,REG37"),
     *     and the load is the case the manual gives as zero-filled;
     *   - the ND-5000 Microprogram Guide ND-05.022.1, 5.5: a BY/HW result that is
     *     sent back to an operand "must first pass through the ALU, with a proper
     *     type specification, to cut it down".
     * Limit: no sentence says "DIV4 clears the upper part" in so many words; it
     *   follows from the remainder being written by the same typed word as a load.
     *   The older ND-500 microcode (CONT-STORE-10611, word 001375) writes it in one
     *   typed pass too, but no ND-500 document was found that says what that
     *   hardware puts above the type width.
     */
    rm->zext[r] = e->kind == IRX_MOD ? size : 4;
    take(em, res, r, size);
    return;
}

static void eval_shift(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    value b;
    char sb[96];
    int r;
    int q;
    int size = (int)e->size;

    /*
     * SHIFT: X SHA Xn,count / X SHL Xn,count (CP 4.2 lines 13-15)
     *
     * Rule:
     *   1. Value and count are worked out in the order written, as the operands of
     *      every operation: what needs code is written at once, a constant or a
     *      data-element writes nothing yet.
     *   2. A count that is NARROWER than the value is first made as wide as the
     *      value, like the narrower operand of any operation: by sign with
     *      X YCONV count,Wn, a count that is never negative with a narrow load
     *      (BYn := count). That is code, so it stands in front of the load of a
     *      value that is a data-element.
     *   3. The value is loaded (a constant in the size of the shift, written with
     *      sign: BY1 := -6B for 250).
     *   4. The count: a data-element of ONE byte that no register holds stands in
     *      the instruction (BY SHA BY2,b2); a register that holds the count is
     *      named by its low byte; everything else - a wider data-element, an
     *      element - is loaded in its own size into a register of its own and
     *      stays known there (GEN11 line 13: W2 := a; W4 := b; W SHA W2,BY4 - and
     *      line 20 finds b in W4).
     * Why: PLANC-500 G writes that. The count operand of the instruction is a
     *   byte (ND5 5124, 5169), so only a byte can stand there as storage. Until
     *   round eight ours loaded every count in its own size and worked a count
     *   that is an operation out in front of the value's conversion.
     * Evidence: tests/oracle/be BE37 - line 33 "b1 SHIFT b2" (BY2 := b1;
     *   BY SHA BY2,b2), 29 "h1 SHIFT h2" (H2 := h1; H3 := h2; H SHA H2,BY3), 31
     *   "h1 SHIFT b2" (BY HCONV b2,H2; H3 := h1; H SHA H3,BY2), 35 and 37 (W), 45
     *   "v1 SHIFT u2" (BY2 := u2; H3 := v1; H SHL H3,BY2), 59 "h1 SHIFT (n + 7)"
     *   (H WCONV h1,W2; W3 := n; W3 + 7B; W SHA W2,BY3), 61 "h1 SHIFT (b2 + 8)"
     *   (BY2 := b2; BY2 + 10B; BY HCONV BY2,H3; H4 := h1; H SHA H4,BY3); BE38 lines
     *   69 to 79 (a constant value: BY2 := 1B; BY SHA BY2,u2); SH01 - line 29
     *   "250 SHIFT u2" (BY1 := -6B), 33 "b1 SHIFT ba(n)" (BY2 := b1; W4 := n;
     *   BY3 := ba(W4); BY SHA BY2,BY3: an element is loaded), 35 "a SHIFT ba(n)"
     *   (W3 := n; BY WCONV ba(W3),W2; W4 := a), 42 and 45 (a count a register
     *   holds), 47, 49, and routine "loc" (a local count, a parameter count).
     * Limit: GSHIFT of PLANC-500 G was not read; the rule is what those listings
     *   show. A count wider than the value does not come here: the front end has
     *   widened the value (ir.h, IRX_SHIFT).
     */
    const char *op = e->no_sign ? "shl" : "sha";
    if (e->b->kind == IRX_CONST)
    {
        val_operand(em, e->a, size, &a);
        r = load_value(em, &a, 0);
        out(em, "        %s %s r%d,$%" PRId64 "\n", ty(size), op, r - E_W1 + 1,
            (int64_t)e->b->value);
    }
    else
    {
        ir_expr wide;
        val_operand(em, e->a, size, &a); /* 1 */
        if ((int)e->b->size < size)
        { /* 2 */
            memset(&wide, 0, sizeof wide);
            wide.kind = IRX_WIDEN;
            wide.size = (uint8_t)size;
            wide.a = e->b;
            eval(em, &wide, &b);
        }
        else
        {
            eval(em, e->b, &b);
        }
        narrow_const(&a, size); /* 3 */
        r = load_value(em, &a, 0);
        if (b.kind == V_MEM && b.leaf && b.size == 1 && !in_register(em, &b))
        {
            out(em, "        %s %s r%d,%s\n", ty(size), op, r - E_W1 + 1, /* 4 */
                src_text(em, &b, sb, sizeof sb));
        }
        else
        {
            rm->busy[r] = 1;
            q = load_value(em, &b, 0);
            rm->busy[r] = 0;
            out(em, "        %s %s r%d,r%d\n", ty(size), op, r - E_W1 + 1, q - E_W1 + 1);
        }
        consume(em, &b);
    }
    if (size > rm->zext[r])
    {
        rm->zext[r] = size;
    }
    take(em, res, r, size);
    return;
}

static int eval_widen(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    char sa[96];
    int r;
    int size = (int)e->size;

    if (e->a->kind == IRX_STORE && e->a->b->kind == IRX_BIT)
    {
        return 0; /* the old code has a form of its own for this */
    }
    eval(em, e->a, &a);
    if (a.kind == V_CONST)
    {
        *res = a;
        return 1;
    }
    if (a.size == size)
    {
        /* to the same size: CONVERT of an enumeration value, a load into a register
         * (src/planc/fe/lower.c; tests/oracle/be CV01: W1 := d; W1 =: n) */
        r = load_value(em, &a, 0);
        take(em, res, r, size);
        return 1;
    }
    if (e->a->nonneg)
    {
        /* never negative: the narrow value is used as the whole register (CP 4.4,
         * probe GEN31: BY1 := u1; W1 =: w) - when the rest of the register is zero */
        int from = a.size;
        r = load_value(em, &a, 0);
        /* NOT for the value of a store into a narrow data-element that is never negative:
         * the register that was stored is handed on whole, as PLANC-500 G does
         * (tests/oracle/exp QE59: "v =: by =: iv" with v = 300 is W1 := v; BY1 =: by;
         * W1 =: iv and prints 300 for iv; the same register fault as BE08, see
         * the head of store_leaf_held). The host follows the manual and gives 44 (emit_c.c,
         * gen_widen; BUGS.md B12). */
        if (!(e->a->kind == IRX_STORE && e->a->b->kind != IRX_BITFIELD &&
              e->a->b->kind != IRX_BITELEM))
        {
            make_clean(em, r, from);
        }
        take(em, res, r, size);
        return 1;
    }
    /* by sign: X WCONV source,Wn into a register of its own (CP 4.4, GEN13 lines 11,
     * 18 and 19: H WCONV h1,W3; BY HCONV BY2,H4; H WCONV H4,W1) */
    r = giveout(em);
    if (a.kind == V_MEM &&
        ((a.place && a.place->in_packed_rec) ||
         (a.leaf && a.leaf->kind == IRX_LOCAL && a.size == 2 && (a.leaf->value & 1))))
    {
        /* a narrow component of a RECORD PACKED, or a halfword at an ODD place of the frame
         * (probe BE11 line 39: H1 := B.63B; H WCONV H1,W4), is loaded first and converted from
         * the register (ir.h, in_packed_rec; BE11: H1 := B.63B; H WCONV H1,W4): the
         * register of the result is given out first, the load takes the next one */
        int r0;
        rm->busy[r] = 1;
        r0 = load_value(em, &a, 0);
        rm->busy[r] = 0;
        take(em, &a, r0, a.size);
    }
    src_text(em, &a, sa, sizeof sa);
    out(em, "        %s %sconv %s,r%d\n", ty(a.size), ty(size), sa, r - E_W1 + 1);
    consume(em, &a);
    rm->zext[r] = 4;
    take(em, res, r, size);
    return 1;
}

/*
 * "i CONVERT REAL" AND "r CONVERT INTEGER"
 *
 * Rule: the operand is worked out, a register of the TARGET file is given out, and one
 *   conversion reads the operand where it is:  W FCONV i,F1  and  F WCONV r,W1. The
 *   source stays where it is (a data-element is not loaded first); the register holds a
 *   part result afterwards.
 * Why / evidence: PLANC-500 G, probes tests/oracle/gen GEN25 lines 23 and 24 (W FCONV
 *   .,F1 / F WCONV F1,W1) and tests/oracle/real RL01; PLAN.md B3.
 * Limit: a 4-byte INTEGER only, and no constant (the front end refuses the rest).
 */
static void eval_real_convert(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    /* the class of the register the result is in: the class of the result for a conversion
     * to a floating value, a W register for RTOI */
    const int to_cls = e->kind == IRX_RTOI ? 0 : e->real;
    /* the class of the operand: floating for RTOI, FTOD and DTOF, an integer for ITOR */
    const int from_cls = e->kind == IRX_ITOR ? 0 : e->a->real;
    value a;
    char sa[96];
    int r;

    int src_size;

    if (e->kind == IRX_DTOF && e->real == IR_REAL_D)
    {
        /* both sides REAL8: nothing to convert, the value is loaded (RD57 lines 18, 19) */
        eval(em, e->a, &a);
        r = load_value(em, &a, 0);
        take(em, res, r, (int)e->size);
        return;
    }
    eval(em, e->a, &a);
    if (rm->conv_pre_node == e)
    {
        /* the index of the place the converted value is stored into, after the operand and
         * before the conversion (RC22) */
        *rm->conv_pre_din = place_inner(em, rm->conv_pre_dst);
        rm->conv_pre_done = 1;
        rm->conv_pre_node = NULL;
    }
    if (rm->conv_node == e && rm->conv_reg)
    {
        /* the value of a store into a place that a register of this file holds: that
         * register takes it (RD82 statement "r * 2.0 =: d": F DCONV F3,D2 where D2 held d
         * and D4 was free) */
        r = rm->conv_reg;
        savrg(em, r);
        rm->stamp[r] = em->pos;
    }
    else
    {
        r = giveout_in(em, REGFIRST(to_cls));
    }
    rm->conv_node = NULL;
    src_text(em, &a, sa, sizeof sa);
    if (a.kind == V_CONST)
    {
        /* The size of a constant that is converted (probe RL11): 0 is a word, 1 to 255 a
         * byte (128 to 255 too, as the unsigned byte), 256 to 65535 a halfword, more a
         * word. Not the size the constant has beside an operand (const_size in the front
         * end): 0 and 128 to 255 differ. */
        src_size = a.k == 0 ? 4 : a.k <= 255 ? 1 : a.k <= 65535 ? 2 : 4;
    }
    else
    {
        src_size = a.size;
    }
    if (e->kind == IRX_ITOR)
    {
        /* W FCONV i,F1 and W DCONV i,D1 (probes RL10, RL11, R8L10, R8L11) */
        out(em, "        %s %sconv %s,r%d\n", ty(src_size), to_cls == IR_REAL_D ? "d" : "f", sa,
            ORD(r));
    }
    else if (e->kind == IRX_RTOI)
    {
        out(em, "        %s %sconv %s,r%d\n", from_cls == IR_REAL_D ? "d" : "f",
            ty((int)e->size), sa, ORD(r));
    }
    else if (e->kind == IRX_FTOD)
    {
        out(em, "        f dconv %s,r%d\n", sa, ORD(r)); /* probe RD62, R8L12 */
    }
    else
    {
        out(em, "        d fconr %s,r%d\n", sa, ORD(r)); /* probe RD01 line 21 */
    }
    consume(em, &a);
    rm->zext[r] = 4;
    take(em, res, r, (int)e->size);
}

/*
 * THE REGISTER THE LEFT VALUE OF ":=:" IS LOADED INTO WHEN NONE HOLDS IT
 *
 * Rule: when the left value is in no register and a register of the same file holds the place
 *   it is swapped with, the value is loaded into THAT register (the one the last store left
 *   naming the place). Otherwise the usual rule gives the register (0 here).
 * Evidence: PLANC-500 G, tests/oracle/real RX10 (INTEGER) and RX06, RX08, RX11 (REAL):
 *   "a =: b; a :=: b" is W1 := a; W SWAP b,W1 where W1 held b, not W2.
 * Limit: what the probes show.
 */
static int swap_hint(emitter *em, const value *a, const ir_expr *place)
{
    struct regmem *rm = rm_of(em);
    int h;

    if (a->kind == V_REG || (a->kind == V_MEM && a->leaf && find_elem(rm, a->leaf)) ||
        a->kind == V_CONST || !is_place(place))
    {
        return 0;
    }
    h = find_elem(rm, place);
    if (h == 0 || rm->busy[h] || (place->real ? h < E_F1 : h >= E_F1))
    {
        return 0;
    }
    return h;
}

static int eval_change(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;
    char sa[96];
    int r;

    if (e->b->kind == IRX_BITFIELD)
    {
        packed_change(em, e, res); /* packed.inc: GETBF, PUTBF */
        return 1;
    }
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
    /*
     * THE SAME ON A PLACE THAT NEEDS A REGISTER (round ten)
     *
     * Rule: the value is loaded first - with its own index, when it is an element -
     *   and then the operand of the place is put together, its index in the next
     *   register: Wv := value; Wi := index; X SWAP place(Wi),Wv.
     * Why / evidence: PLANC-500 G, tests/oracle/be BE10 line 82, "ia(1) :=: ia(5)":
     *   W3 := 1B; W2 := ia(W3); W4 := 5B; W SWAP ia(W4),W2 (W2 is given out for the
     *   value before its index is loaded, as for every load of an element). The old
     *   code wrote it in registers 1 and 2.
     * Limit: measured with constant indexes. An index of the place that is an
     *   operation is worked out behind the load of the value here (the order
     *   written); no listing shows that case. A component of some bits as the place
     *   is still the old code's.
     */
    {
        const ir_expr *pl = elem_form(e->b); /* ir.h, shape 3 on IRX_AT */
        if (!is_place(pl))
        {
            value *din;
            int was;
            if (packed_is(pl) || !(pl->kind == IRX_ELEM || pl->kind == IRX_AT ||
                                   (pl->kind == IRX_VAR && pl->shape == 1)))
            {
                return 0;
            }
            val_operand(em, e->a, (int)pl->size, &a);
            r = load_value(em, &a, 0);
            was = rm->busy[r];
            rm->busy[r] = 1;
            din = place_inner(em, pl);
            asm_place(em, pl, din, sa, sizeof sa);
            rm->busy[r] = was;
            out(em, "        %s swap %s,r%d\n", tyr((int)pl->size, pl->real), sa, ORD(r));
            store_note(em, pl);
            rm->zext[r] = 4;
            take(em, res, r, (int)pl->size);
            return 1;
        }
    }
    val_operand(em, e->a, (int)e->b->size, &a);
    r = load_value(em, &a, swap_hint(em, &a, e->b));
    out(em, "        %s swap %s,r%d\n", tyr((int)e->b->size, e->b->real),
        operand(e->b, sa, sizeof sa), ORD(r));
    write_note(em, e->b);
    rm->zext[r] = 4;
    take(em, res, r, (int)e->b->size);
    return 1;
}

static void eval_textrel_value(emitter *em, const ir_expr *e, value *res)
{
    value a;

    /* two BYTES compared as a whole, as a value (val_textrel); the value is the word
     * of the frame, as for a set relation below */
    int t = temp_take(em, 4);
    val_textrel(em, e, t);
    memset(res ? res : &a, 0, sizeof a);
    if (res)
    {
        res->kind = V_MEM;
        res->size = 4;
        res->temp = t;
        res->leaf = NULL;
        res->based = 1;
        snprintf(res->text, sizeof res->text, "b.%d", t);
    }
    else
    {
        temp_free(em, t);
    }
    return;
}

static void eval_setrel_value(emitter *em, const ir_expr *e, value *res)
{
    value a;

    /* a relation between two sets as a value: the word of the frame is taken first,
     * then the loop (setrel_code); the value is that word, as for IRX_REL below */
    int t = temp_take(em, 4);
    setrel_code(em, e, t, NULL, NULL, 0);
    memset(res ? res : &a, 0, sizeof a);
    if (res)
    {
        res->kind = V_MEM;
        res->size = 4;
        res->temp = t;
        res->leaf = NULL;
        res->based = 1; /* as a relation: see IRX_REL */
        snprintf(res->text, sizeof res->text, "b.%d", t);
    }
    else
    {
        temp_free(em, t);
    }
    return;
}

static void eval_rel_value(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    value a;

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
    /*
     * THE X STZ OF A RELATION THAT IS A VALUE STANDS BEHIND THE CODE OF ITS OPERANDS
     *
     * Rule: operands of the relation that need code (a call, an operation) are
     *   worked out first; then the word of the frame is taken and W STZ is written;
     *   then the compare.
     * Why: PLANC-500 G - GENRLOP writes the STZ at its start (080181BD), and the tree
     *   walker has worked out the operations inside the operands before it calls
     *   GENRLOP. So a part result that waits over a call inside the relation has the
     *   lower word and the relation's word lies behind it.
     * Evidence: tests/oracle/be CO01 routine "relp" - line 76, "sb(1, f(2) = f(3))":
     *   the two calls, W1 =: B.24B for the first result, then W STZ B.30B;
     *   W COMP2 B.24B,W1; line 77, "sb(2, f(n) < m)": the call, then W STZ B.24B;
     *   W1 COMP m; line 78 (no call: W STZ B.24B; W COMP2 n,m). First met in the
     *   corpus program CHATTST. Until round eight the STZ was written first.
     *   An operand that is an OPERATION without a call is the same: tests/oracle/be
     *   NS01 line 18, "b = a + 1" as a statement: W2 := a; W2 + 1B; W STZ B.24B;
     *   W COMP2 b,W2 (measured 2026-10-14; until then the STZ stood in front of it).
     * Limit: one relation (IRX_REL) with a call or an arithmetic operation in an
     *   operand. An element with a worked-out index, a set membership and the other
     *   BOOLEAN forms keep the STZ in front (not measured).
     */
    label_state over;
    char skip[24];
    int t;
    memset(&over, 0, sizeof over);
    snprintf(skip, sizeof skip, "M%d", own_label(em));
    if (e->kind == IRX_REL &&
        (!(plain_expr(e->a) && plain_expr(e->b)) || rel_operation(e->a) || rel_operation(e->b)))
    {
        rm->want_stz = 1;
        val_jump(em, e, skip, &over, 0);
        t = rm->stz_temp;
    }
    else
    {
        t = temp_take(em, 4);
        out(em, "        w stz b.%d\n", t);
        val_jump(em, e, skip, &over, 0);
    }
    out(em, "        w set1 b.%d\n", t);
    out(em, "%s:\n", skip);
    label_define(em, &over);
    memset(res ? res : &a, 0, sizeof a);
    if (res)
    {
        res->kind = V_MEM;
        res->size = 4;
        /* the word of a relation is NOT given back inside its statement (BE22 line 69:
         * the third relation of "i IN (1, 5, 9)" takes a new word, B.24B) */
        res->temp = -1;
        res->leaf = NULL;
        /* In the real compiler's tree this word keeps the left operand of the
         * relation at offset E (GENRLOP 08018E16-08018E2B writes only kind, symbol
         * and type), so it counts as an operand "with a base": it is MOVEd into a
         * data-element (GEN14 line 7) but goes through a register into a parameter
         * slot (BE07 line 91: W2 := B.24B:S; W2 =: R.44B:S). See can_move. */
        res->based = 1;
        snprintf(res->text, sizeof res->text, "b.%d", t);
    }
    else
    {
        temp_free(em, t);
    }
    return;
}

/* The kinds of eval_node that are leaves, places, addresses, calls and stores.
 * Returns 1 when the value is in *res, 0 when the kind is not written here. */
static int eval_node_leaf(emitter *em, const ir_expr *e, value *res)
{
    struct regmem *rm = rm_of(em);
    char sa[96];
    int r;

    switch (e->kind)
    {
    case IRX_CONST:
        eval_const(em, e, res);
        return 1;
    case IRX_COPY:
        if (val_copy(em, e)) /* a record into a record: BY BMOVE */
        {
            return 1;
        }
        return 0;
    case IRX_INCR:
    case IRX_DECR:
        return eval_incr(em, e, res);
    case IRX_VAR:
    case IRX_LOCAL:
        eval_var(em, e, res);
        return 1;
    case IRX_ROW_BOUND:
    {
        /* a bound of one row of an array of arrays (ir.h, IRX_ROW_BOUND): the row's
         * descriptor is built in a new word triple, then the bound is loaded into the next
         * register (PLANC-500 G, tests/oracle dcl K4P165: W MOVE 2B,B.34B; W STZ B.30B;
         * W2 := 3B; W1 LADDR m(W2); W1 =: B.24B; W3 := B.30B) */
        int t = desc_take(em);
        row_desc_build(em, e->a, t);
        r = giveout(em);
        out(em, "        w%d := b.%d\n", r - E_W1 + 1, t + 4 * (int)e->value);
        rm->zext[r] = 4;
        take(em, res, r, 4);
        return 1;
    }
    case IRX_ELEM:
    case IRX_AT:
        val_place(em, res, e); /* see "places that need a register" */
        return 1;
    case IRX_BITFIELD:
    case IRX_BITELEM:
        packed_value(em, e, res); /* packed.inc */
        return 1;
    case IRX_ADDR:
        /* An address (addr_load below has the rules and the probes). Here it is
         * wanted as a value at once - an operand of an operation; a store, a
         * parameter and RETURN take it late (eval_src). Addresses addr_known does
         * not name are the old code's. */
        if (!addr_known(e))
        {
            return 0;
        }
        addr_lazy(em, e, res);
        load_value(em, res, 0);
        return 1;
    case IRX_ADDR_RTN:
        /* "ADDR routine": the entry address into the register GIREG gives (BE19 line 60,
         * "ADDR p =: rp": W2 := address of p; W2 =: rp - W1 held the stamp of the call
         * in front of it) */
        r = giveout(em);
        out(em, "        w%d := $%s\n", r - E_W1 + 1, routine_name(em, e->callee, sa, sizeof sa));
        rm->zext[r] = 4;
        take(em, res, r, 4);
        return 1;
    case IRX_NEW:
        return eval_new(em, e, res);
    case IRX_STORE:
        if (e->b->kind == IRX_BIT)
        {
            return 0; /* INSERT / REMOVE on a set: the old code */
        }
        val_store(em, e, res);
        return 1;
    case IRX_IO_VALUE:
        /* the value of OUTPUT or INPUT: the statement is written here and its value is
         * W1 (ir.h; tests/oracle/be SU02, IN01, IN02 - CALL #UTI4; IF K RET; W1 =: n) */
        if (!val_output(em, e->io))
        {
            return 0;
        }
        take(em, res, E_W1, 4);
        return 1;
    case IRX_CALL:
        if (std_call_plain(e))
        {
            val_std_call(em, e, res);
            return 1;
        }
        if (!call_is_plain(e))
        {
            return 0;
        }
        if (e->keeps_in)
        {
            /* "i =: rtn =: j" (ir.h keeps_in; RM p.183): the call, its out-value dropped,
             * then the in-value read again into the next register - W2 := i, as W1 held
             * the in-value of the call (probes tests/oracle exp/QE30 line 10, QF05 line 11:
             * W1 := i; CALL rtn,0B; IF K RET; W2 := i; W2 =: j) */
            val_call(em, e, NULL);
            eval(em, e->a, res);
            load_value(em, res, 0);
            return 1;
        }
        val_call(em, e, res);
        return 1;
    case IRX_CHANGE:
        return eval_change(em, e, res);
    case IRX_MON_CALL:
        /* the value of a MONITOR_CALL is W1 after the IF K RET (lower.c
         * monitor_call_expr; tests/oracle exp QL06, dcl STL29: W1 =: n) */
        if (!mon_call_plain(e))
        {
            return 0;
        }
        val_mon_call(em, e);
        take(em, res, E_W1, 4);
        return 1;
    default:
        return 0;
    }
}

/* The kinds of eval_node that are operations on values: arithmetic, logic, shifts and
 * conversions. Returns 1 when the value is in *res, 0 when the kind is not written here. */
static int eval_node_arith(emitter *em, const ir_expr *e, value *res)
{
    value a;
    int r;
    int size = (int)e->size;

    switch (e->kind)
    {
    case IRX_ADD:
        eval_add(em, e, res);
        return 1;
    case IRX_SUB:
        val_binary(em, e, "-", 0, res);
        return 1;
    case IRX_MUL:
        val_binary(em, e, "*", e->shape != 1, res); /* shape 1: ir.h, IRX_MUL */
        return 1;
    case IRX_AND:
        val_binary(em, e, "and", 1, res);
        return 1;
    case IRX_OR:
        val_binary(em, e, "or", 1, res);
        return 1;
    case IRX_XOR:
        val_binary(em, e, "xor", 1, res);
        return 1;
    case IRX_DIV:
        if (e->no_sign)
        {
            val_udiv(em, e, res);
            return 1;
        }
        val_binary(em, e, "/", 0, res);
        return 1;
    case IRX_NEG:
        val_unary(em, e, "neg", 0, res);
        return 1; /* CP 4.2 */
    case IRX_ABS:
        val_unary(em, e, "abs", 0, res);
        return 1;
    case IRX_INV:
        val_unary(em, e, "inv", 0, res);
        return 1;
    case IRX_BNOT:
        val_unary(em, e, "inv", 1, res);
        return 1;
    case IRX_MOD:
    case IRX_POW:
        eval_mod_pow(em, e, res);
        return 1;
    case IRX_SHIFT:
        eval_shift(em, e, res);
        return 1;
    case IRX_WIDEN:
        return eval_widen(em, e, res);
    case IRX_ITOR:
    case IRX_RTOI:
    case IRX_FTOD:
    case IRX_DTOF:
        eval_real_convert(em, e, res);
        return 1;
    case IRX_NARROW:
        /* the low part of the register is the value (BE23: W2 := w, BY2 =: b1) */
        eval(em, e->a, &a);
        if (a.kind == V_CONST)
        {
            *res = a;
            return 1;
        }
        r = load_value(em, &a, 0);
        if (e->nonneg)
        {
            make_clean(em, r, size);
        }
        take(em, res, r, size);
        return 1;
    default:
        return 0;
    }
}

/* The kinds of eval_node that make a word of the frame from a relation. Returns 1 when
 * the value is in *res, 0 when the kind is not written here. */
static int eval_node_rel(emitter *em, const ir_expr *e, value *res)
{
    switch (e->kind)
    {
    case IRX_TEXTREL:
        eval_textrel_value(em, e, res);
        return 1;
    case IRX_SETREL:
        eval_setrel_value(em, e, res);
        return 1;
    case IRX_WORDBIT: /* BIT(word, bit) as a value: the same word of the frame, with
                           GETBI for the compare (ir.h; tests/oracle dcl QR11, QR14) */
    case IRX_BIT: /* "member IN set" as a value: the same word of the frame, with
                           BI TEST for the compare (tests/oracle/dcl DCL38 line 17;
                           tests/oracle/be BE21 lines 41 and 83) */
    case IRX_REL:
        eval_rel_value(em, e, res);
        return 1;
    default:
        return 0;
    }
}

static void eval_node(emitter *em, const ir_expr *e, value *res)
{
    e = elem_form(e); /* ir.h, shape 3 on IRX_AT */
    if (eval_node_leaf(em, e, res) || eval_node_arith(em, e, res) || eval_node_rel(em, e, res))
    {
        if (e->inline_go)
        {
            /* the value of an INLINE body's RETURN (ir.h inline_go): in its
             * register, then GO 2B, a jump to the next instruction (probes exp/QH05,
             * QH06 on PLANC-500 G: W1 + 1B; GO 2B; W1 =: n) */
            /* every INLINE body with an out-value: the value is brought into W1 first,
             * as a RETURN does (be/IL06 line 14: W3 + W2; W1 := W3; GO 2B; IL12 line 9:
             * W1 + 1B; GO 2B) */
            int next;
            if (res->kind != V_REG || res->reg != E_W1)
            {
                int r = load_value(em, res, E_W1);
                take(em, res, r, res->size);
            }
            next = own_label(em);
            out(em, "        go M%d\n", next);
            out(em, "M%d:\n", next);
            if (e->inline_end)
            {
                /*
                 * THE END OF THE INLINE CODE THE EARLY RETURNS JUMP TO (ir.h inline_end,
                 * IRS_INLINE_RETURN; lower.c, RETURN BEFORE THE END OF AN INLINE BODY)
                 *
                 * Rule: the label stands behind the GO 2B; at it the registers hold what
                 *   every way into it agrees on (label_define), and W1 holds the value of
                 *   the invocation on every way: it is the part result the statement goes
                 *   on with.
                 * Evidence: PLANC-500 G, be/IL14 "W1 := 11B; GO 6B; W1 + 1B; GO 2B; W1 =:
                 *   B.34B", IL20 "GO 6B; W1 := B.24B; GO 2B; W1 + 1B".
                 */
                int size = res->size;
                out(em, "L%d:\n", em->label_base + e->inline_end - 1);
                label_define(em, label_of(em, e->inline_end - 1));
                take(em, res, E_W1, size);
            }
        }
        return;
    }
    /*
     * AN EXPRESSION THE REGISTER MEMORY DOES NOT WRITE STOPS THE COMPILE
     *
     * Until round fourteen the old expression code (gen, in emit.c) wrote it between two
     * fences, in register 1 with every stamp lost. Not one probe of tests/oracle, no
     * corpus program and no probe of the run lists reached that place any more, so it is
     * a loud stop now: a program that needs it gets this message and no wrong bytes
     * (BUGS.md C12, round fourteen). An address that addr_known does not name, and the
     * NEW whose size has a call inside a value the register memory cannot work out, are
     * the ones that would come here.
     */
    limit_hit("an expression the register memory does not write (the old expression code "
              "was taken out in round fourteen, BUGS.md C12)");
    val_const(res, 0); /* the caller reads a value; the statement is thrown away */
}

/* ---- calls ----------------------------------------------------------------------------- */

/* R := B.10B - where the next frame will lie - unless R still holds it (entry 3; 080145D8.
 * Probe GEN05 line 40: no second "R := B.10B:S" after the copy back of line 39).
 *
 * R IS SAVED FIRST WHEN IT HOLDS A PART RESULT OF THE STATEMENT
 *
 * Rule: when R holds a pointer that was itself read through R (the second step of
 *   IND(IND(pp)): R := pp; R := R.0B) and the value behind it has been read, the real
 *   compiler stores R into a new word of the frame before it loads R for the parameter
 *   block:  R =: B.x ; R := B.10B.  Nothing reads that word again; it is free again at
 *   once (the next statement of the same kind takes the same word).
 * Why: PLANC-500 G writes that (the register R is saved like a register that holds a part
 *   result, SAVRG); the routine that does it was not read.
 * Evidence (BUGS.md C20), tests/oracle/be:
 *   PL04   "p(IND(IND(ppa)))": R := ppa; R := R.0B; W2 := R.0B; R =: B.24B; R := B.10B;
 *          W2 =: R.24B.
 *   PL05   the same in OUTPUT ("inoutput"), behind three pointers ("three": R := R.0B
 *          twice, one R =: B.24B), twice in one routine ("twopar": B.24B both times);
 *          and NOT when the value goes into a data-element or an operation and the
 *          parameter block is loaded by the NEXT statement ("tostore", "operand"), not
 *          for a store through two pointers ("through"), and not behind ONE pointer
 *          ("onepar": R := pb; W1 := R.0B; R := B.10B).
 * Limit: only in front of this load of R. Another load of R while R holds such a part
 *   result (a second pointer chain in the same statement) was not measured: nothing is
 *   saved there.
 */
static void load_frees(emitter *em)
{
    struct regmem *rm = rm_of(em);
    if (rm->in_frame) /* the slots are B.x: val_call */
    {
        return;
    }
    if (rm->ent[E_R].kind == WH_ELEM && !rm->ent[E_R].var && rm->ent[E_R].at == 8)
    {
        return;
    }
    if (rm->r_part)
    {
        int t = temp_take(em, 4);
        out(em, "        r =: b.%d\n", t);
        temp_free(em, t);
        rm->r_part = 0;
    }
    out(em, "        r := b.8\n");
    rm->ent[E_R].kind = WH_ELEM;
    rm->ent[E_R].var = NULL;
    rm->ent[E_R].at = 8;
    rm->ent[E_R].size = 4;
    rm->ent[E_R].rec = 0;
}

/* A value into a parameter slot: the store rules c, d and e of val_store with a
 * destination that is no data-element, so nothing new is remembered (0801645D: "the entry
 * keeps the source"). Probes: GEN05 line 44 (W STZ R.24B:S), LEX38 line 10 (STZ for a
 * data-element known to be 0), LEX22 line 8 (W1 =: R.44B:S), BE01 line 26 (W2 =: R.24B:S). */
static void param_store(emitter *em, value *v, int size, uint64_t offset)
{
    struct regmem *rm = rm_of(em);
    char src[96];
    char rn[16];
    int r;
    const char *pb = rm->in_frame ? "b" : "r"; /* val_call: a routine inside this one */
    /* (a REAL constant 0 is F STZ / D STZ into the slot and a REAL constant 1 is F MOVE $1, not
     * W SET1: RS31, "inner(0.0, 1.0)" and "inner(1.0, 2.0)") */
    int zero = (v->kind == V_CONST && v->k == 0) ||
               (v->kind == V_MEM && v->leaf && holds_elem(&rm->ent[E_ZERO], v->leaf));
    int one = (v->kind == V_CONST && !v->real && v->k == 1) ||
              (v->kind == V_MEM && v->leaf && holds_elem(&rm->ent[E_ONE], v->leaf));

    if (zero || one)
    {
        load_frees(em);
        if (v->kind == V_MEM && v->leaf)
        {
            fact_const(em, v->leaf, zero ? E_ZERO : E_ONE);
        }
        out(em, "        %s %s %s.%" PRIu64 "\n", v->kind == V_CONST ? tyr(size, v->real) : ty(size),
            zero ? "stz" : "set1", pb, offset);
        /* The entry "keeps the source" (0801645D): after a CONSTANT 0 or 1 was stored
         * this way the entry names that constant and no data-element any more. Probes
         * LEX13 and DCL67: "1 =: a; OUTPUT(1,'I8',a)" - the device 1 is W SET1 R.24B:S,
         * and a is then passed with W MOVE a,R.44B:S, not W SET1. With 0 =: a the same
         * statement passes a with W STZ (LEX38), because no constant 0 came between. */
        if (v->kind == V_CONST)
        {
            forget(rm, zero ? E_ZERO : E_ONE);
        }
    }
    else if ((v->kind != V_CONST || v->real || fits(v->k, size)) && can_move(em, v, NULL, size))
    {
        /* R is loaded first, then the index of an element that is the source (probe
         * DCL15 line 8: R := B.10B; ..; W1 := 3B; W MOVE ia(W1),R.44B:S) */
        load_frees(em); /* packed.inc: BI WCONV for an element of a row of bits */
        packed_move(em, v, size, src, sizeof src, rn);
        out(em, "        %s %s,%s.%" PRIu64 "\n", rn, src, pb, offset);
        forget(rm, E_ZERO); /* a MOVE into a place no register holds: val_store, d */
    }
    else
    {
        /* The value comes into a register first; if that took R (a record component),
         * R is loaded again for the slot (probe DCL13 line 10: R := rec; W1 := R.4B;
         * R := B.10B; W1 =: R.44B:S; BE19 line 30 has no R := B.10B in front). */
        v->bi = 0; /* packed.inc: into a parameter slot BI WCONV array(Wm),Wn */
        r = load_value(em, v, 0);
        if (v->kind != V_CONST && v->size < size)
        {
            make_clean(em, r, v->size);
        }
        load_frees(em);
        out(em, "        %s =: %s.%" PRIu64 "\n", regname(size, r, rn, sizeof rn), pb, offset);
        /*
         * A REGISTER STORED INTO A PARAMETER SLOT NAMES THAT SLOT AFTERWARDS
         *
         * Rule: after "Xn =: R.slot" the register no longer counts as holding the
         *   data-element it was holding; it is not empty either.
         * Why: PLANC-500 G's store ends by writing the DESTINATION into the entry of
         *   the register when the destination is a leaf with a symbol (GSTOR
         *   0801645D-080164CE, 080164A6), and a parameter slot is one. So the same
         *   data-element as the next parameter is moved from memory, and an operation
         *   on it loads it again into the next register.
         * Evidence: tests/oracle/be RM13 line 20, "a + 1 =: b; p3(b, b, b - 1)":
         *   W1 =: R.24B:S; W MOVE b,R.30B:S; W2 := b; W2 - 1B; W2 =: R.34B:S - and
         *   lines 23, 26 and 29 there. The chat server's "broadcast(length, i, i)" and
         *   the chat client at 20527B are the same.
         * Limit: this only makes ours load again what it could have taken from the
         *   register - it cannot change what a program computes. The slot itself is
         *   never looked up: the CALL that follows forgets every register.
         */
        if (rm->ent[r].kind == WH_ELEM)
        {
            rm->ent[r].kind = WH_CONST; /* not empty, and never taken for a value */
            rm->ent[r].var = NULL;
            rm->ent[r].val = NULL;
            rm->ent[r].at = em->pos;
        }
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
    for (i = E_W1; i <= E_D4; i++) /* the floating registers too */
    {
        savrg(em, i);
    }
    rm->stamp[E_W1] = em->pos;
}

static void call_done(emitter *em)
{
    struct regmem *rm = rm_of(em);
    forget(rm, E_ZERO);
    forget(rm, E_ONE);
    forget(rm, E_R);
    rm->native_w1 = 1; /* W1 is what the call left: the host has it too */
}

/* The pointer of a call through a routine pointer that needs code: an element of an array
 * of routine pointers whose index is a plain value ("IND(tbl(k - 1))(22)", probe OC03). */
static int ptr_elem_is_plain(const ir_expr *b)
{
    return b && b->kind == IRX_ELEM && b->size == 4 && b->a && b->a->kind == IRX_VAR &&
           b->a->shape == 0 && b->a->var && b->a->var->elem_size == 4 && plain_expr(b->b);
}

/* A bound of a part of an array, "ia(lo(1):lo(3))", that array_param writes: a plain value,
 * or a call val_call writes (probe OC04) - the bounds are worked out in front of the
 * parameter block, so a call there may only stand where no parameter is stored yet
 * (arg i of call e: no earlier argument that is stored); a call behind a stored
 * parameter would need FREES moved up, which was not measured for a bound. */
static int sub_bound_ok(const ir_expr *e, int i, const ir_expr *bound)
{
    int j;
    if (plain_expr(bound))
    {
        return 1;
    }
    if (bound->kind != IRX_CALL || !call_is_plain(bound))
    {
        return 0;
    }
    for (j = 0; j < i; j++)
    {
        if (e->args[j].mode != IRA_WRITE)
        {
            return 0;
        }
    }
    return 1;
}

/* Can val_call write this call? An ordinary routine of the module or of another module,
 * with values, WRITE parameters at known places and descriptors that are data. The other
 * kinds (STANDARD, through a pointer, a routine inside this one, a part of an array, a
 * local array) are the old gen_call's. */
/* A WRITE or READ WRITE argument that is a REAL of the other floating type than the
 * parameter (the slot is 8 bytes for a REAL8, 4 for a REAL; probe RD87). */
static int arg_mixed(const ir_arg *a)
{
    return (a->mode == IRA_WRITE || a->mode == IRA_READWRITE) && a->e && a->e->real &&
           a->e->real != (a->size == 8 ? IR_REAL_D : IR_REAL_F);
}

static int comp_array(const ir_expr *x);

static int call_is_plain(const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    int i;
    /* through a routine pointer that is a data-element: CALLG pointer,0B (BE19 line 61;
     * a pointer that needs code is the old code's) */
    if (!callee || callee->standard || e->nargs > 64 ||
        (e->b && !((is_place(e->b) && e->b->size == 4) || ptr_elem_is_plain(e->b))))
    {
        return 0;
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_REF)
        {
            return 0;
        }
        if (a->mode == IRA_DESC && !(a->e->kind == IRX_ADDR_STR || a->e->kind == IRX_DESC ||
                                     (a->e->kind == IRX_ADDR_ARR &&
                                      (a->e->a->kind == IRX_VAR || a->e->a->kind == IRX_LOCAL)) ||
                                     /* a BYTES component behind a pointer or of a record
                                      * parameter (dcl/PKR12 lines 25, 41: R := B.24B:S;
                                      * W1 LADDR R.3B / W3 LADDR W2.3B) */
                                     (comp_array(a->e) && plain_expr(a->e->a)) ||
                                     (a->e->kind == IRX_SUB_ARR && sub_bound_ok(e, i, a->e->b) &&
                                      sub_bound_ok(e, i, a->e->c))))
        {
            return 0;
        }
        /* a WRITE place that is a data-element, or an element or a component whose
         * index or pointer needs no call (probe TX02) */
        if ((a->mode == IRA_WRITE || a->mode == IRA_READWRITE) &&
            !((is_place(a->e) ||
               ((a->e->kind == IRX_VAR || a->e->kind == IRX_ELEM || a->e->kind == IRX_AT) &&
                plain_expr(a->e)) ||
               /* a component of some bits of a record of the module (probe PKU04), of a
                * record in the frame, behind a pointer or in an element of an array of
                * records whose index needs no call (probes PKV04 to PKV06) */
               (a->e->kind == IRX_BITFIELD && plain_expr(a->e))) &&
              (a->e->size == a->size || (arg_mixed(a) && is_place(a->e)) ||
               /* the INTEGER2 file number of OPEN (probe FI11) */
               (a->e->size == 2 && a->size == 4 && a->e->kind == IRX_VAR && !a->e->shape))))
        {
            return 0;
        }
    }
    return 1;
}

/* Is this "ADDR(a(i))" one that eval writes (IRX_ADDR there has the rule)? */
static int addr_elem_is_plain(const ir_expr *e)
{
    const ir_expr *el = e->a;
    /* (an element of an array of RECORDS is IRX_ELEM of size 1 with the index multiplied
     * by the front end - ir.h, IRX_ADDR; PLANC-500 G has another form for it, BY RLADDR,
     * probe tests/oracle/dcl AL01, BUGS.md C10 - so the array must be one of the module
     * whose elements have the size of this element) */
    /*
     * THE SAME FOR AN ELEMENT OF AN ARRAY PARAMETER: Xn LADDR IND(B.d)(Wn)
     *
     * Rule: "ADDR(v(i))" with v an array or BYTES parameter (its descriptor lies in the
     *   frame) and i a constant or a data-element: the index is loaded into the register
     *   the address will be in, and Xn LADDR IND(B.d)(Wn) is written with that one
     *   register.
     * Why / evidence: PLANC-500 G, probe tests/oracle/be CO01 - "adr" line 27
     *   (W1 := 0B; BY1 LADDR IND(B.24B)(W1)), "adn" line 30 (W1 := n;
     *   BY1 LADDR IND(B.24B)(W1)), "adw" line 33, an INTEGER ARRAY (W1 := 2B;
     *   W1 LADDR IND(B.24B)(W1)). First met in the corpus program CHATLIB (routine
     *   xrAddrOf), where the old code took register 2 for the index.
     * Limit: an index that is an operation, and so every element of an array of
     *   records that is a parameter (the front end has multiplied its index), stays the
     *   old code's - not measured. A constant index into an array of records that is a
     *   parameter cannot be told from one into BYTES here and gets this form: the
     *   address is the same, whether the bytes are PLANC-500 G's is not measured.
     */
    if (el->kind == IRX_ELEM && (el->size == 1 || el->size == 2 || el->size == 4) &&
        el->a->kind == IRX_DESC && !el->a->var &&
        (el->b->kind == IRX_CONST ||
         ((el->b->kind == IRX_VAR || el->b->kind == IRX_LOCAL) && el->b->shape == 0)))
    {
        return 1;
    }
    /* An element of an array of RECORDS of the module, or of a local array of records
     * or of bytes (IRX_ELEM of size 1; for records the front end has multiplied the
     * index): the same instruction with BY - tests/oracle/be RC01 lines 35 to 38 and
     * 71, 72 (BY1 LADDR ra(W1), BY2 LADDR B.24B(W1)), RC02 lines 55 and 57, GEN22
     * line 36, BE35. Round five had left these to the old code as "not measured". */
    if (el->kind == IRX_ELEM && el->size == 1 && el->a->shape == 0 &&
        ((el->a->kind == IRX_VAR && el->a->var) || el->a->kind == IRX_LOCAL) &&
        el->b->kind != IRX_ELEM && el->b->kind != IRX_AT &&
        !(el->b->kind == IRX_VAR && el->b->shape == 1) && plain_expr(el->b))
    {
        return 1;
    }
    /* An element of an array of WORDS of a routine with a constant index: the same
     * instruction with W and the frame place - tests/oracle/be AD03 line 21, "FOR lp IN la"
     * with la(1:3) a local INTEGER ARRAY: W4 := 1B; W4 LADDR B.20B(W4) and W1 := 3B;
     * W1 LADDR B.20B(W1). An index that is no constant and an element of two bytes were
     * not measured there. */
    /* An element of a local array of words or halfwords with a data-element index:
     * W2 := k; W2 LADDR B.20B(W2) and H2 LADDR B.22B(W2) (probes AE11 to AE13, equal) */
    if (el->kind == IRX_ELEM && (el->size == 4 || el->size == 2) && el->a->kind == IRX_LOCAL &&
        el->a->shape == 0 && (el->b->kind == IRX_CONST || (is_place(el->b) && el->b->shape == 0)))
    {
        return 1;
    }
    return el->kind == IRX_ELEM && (el->size == 1 || el->size == 2 || el->size == 4) &&
           el->a->kind == IRX_VAR && el->a->shape == 0 && el->a->var &&
           el->a->var->elem_size == el->size && plain_expr(el->b);
}

/* One bound of a part of an array goes into its word of the descriptor temporary
 * (array_param has the rule and the probes). */
static void bound_store(emitter *em, value *v, int at)
{
    char src[96];
    if (v->kind == V_CONST && v->k == 0)
    {
        out(em, "        w stz b.%d\n", at);
    }
    else
    {
        out(em, "        w move %s,b.%d\n", src_text(em, v, src, sizeof src), at);
    }
    consume(em, v);
}

/*
 * AN ARRAY AS A PARAMETER: WHERE ITS DESCRIPTOR COMES FROM
 *
 * Rule, by what the argument is - each in the turn of its parameter, behind the stores of
 *   the parameters before it:
 *   a text, an array parameter passed on, an array pointer, and a WHOLE array of the
 *   module whose lowest index is 0
 *       BY BMOVE descriptor,R.x,14B      (the descriptor is data, or lies in the frame)
 *   a WHOLE array of the module with another lowest index, and every local array
 *       Wn := address for index 0        (Wn LADDR B.d for a local one; GIREG's register)
 *       R := B.10B                       unless R holds it
 *       Wn =: R.x; lowest -> R.x+4; highest -> R.x+10B   the bounds as any store of a
 *                                        constant into a parameter: STZ, SET1, MOVE
 *   a PART of an array, "a(lo:hi)"
 *       a bound that is an operation is worked out into a register, lo before hi
 *       hi -> B.t+10B, then lo -> B.t+4  W STZ for the constant 0, else W MOVE - of a
 *                                        constant (1 too: W MOVE 1B), a data-element or
 *                                        the register of the bound
 *       Wn := address for index 0 of the WHOLE array; Wn =: B.t   (Wn := B.d, the first
 *                                        word of the descriptor, for an array parameter)
 *       R := B.10B                       unless R holds it
 *       BY BMOVE B.t,R.x,14B             B.t: desc_take
 * Why: PLANC-500 G (GENARRP 080171C4 builds the descriptor of a part; its code was read
 *   only as far as the temporary, 080172D3). Until round five ours kept a descriptor of
 *   every whole array in the data area, and built a part in front of the parameter block
 *   through register 1 with the old code - 16 places of the chat client and its stack
 *   demands.
 * Evidence: tests/oracle/be AP01 (parts: line 33 "tx(0:n - 1)" is W1 := n; W1 - 1B;
 *   W MOVE W1,B.34B; W STZ B.30B; W2 := address; W2 =: B.24B; BY BMOVE B.24B,R.34B,14B;
 *   line 34 two constants; line 35 two data-elements; line 37 the bounds 1; routine
 *   "inner", an array parameter: W1 := B.24B; W1 =: B.54B), AP03 line 36 (a bound of one
 *   byte: BY WCONV b1,W2 first, then W MOVE n,B.34B; W MOVE W2,B.30B), AP02 lines 28 to
 *   33 (whole arrays with the lowest index 1, 0, -2, 2, INTEGER and BYTES), BE12 line 49
 *   (a local array: W4 LADDR B.24B; R := B.10B; W4 =: R.24B; W SET1 R.30B;
 *   W MOVE 4B,R.34B).
 * Limit: WHY the lowest index 0 makes the difference for a whole array was not read; it
 *   is measured for 0, 1, 2 and -2. A bound with a call in it, and a part of an array in
 *   a call the old code writes, are still the old code's (call_is_plain). A part result
 *   that must be saved while a bound is worked out gets its word of the frame after the
 *   descriptor here; which comes first in PLANC-500 G was not measured.
 */
/*
 * A WHOLE BYTES THAT IS A COMPONENT OF A RECORD (ir.h, IRX_ADDR_ARR whose array is a
 * component: the front end's field_array_argument; BUGS.md T6)
 *
 * Rule: the address the descriptor needs - the place of index 0 - is taken with
 *       Wn LADDR place
 *   where the place is the component's as for any use of a component: R.k behind
 *   R := address of the record (a record of the module), Wm.k when Wm holds the pointer
 *   and R.k behind R := pointer when no register does, R.k behind BY RLADDR array(Wm) for
 *   an element of an array of records. (A record in the frame is B.k, the form a BYTES of
 *   the frame has: no code of its own here.) k is the offset of the component less its
 *   lowest index, so it lies below the component when the lowest index is above 0.
 * Why / evidence: PLANC-500 G, tests/oracle/be TM02 - "modrec" lines 20 to 22 (R := address
 *   of r1; W1 LADDR R.3B for one(1:6) at byte 4, W1 LADDR R.12B for zero(0:5) at byte 10),
 *   "ptrrec" line 32 (W2 LADDR W1.3B, W1 holds rp) and 33 (R := rp; W1 LADDR R.12B),
 *   "arrrec" lines 37 and 38 (W2 := 40B; BY RLADDR ra(W2); W1 LADDR R.3B - and with the
 *   index in a data-element W1 := k; W1 * 20B; BY RLADDR ra(W1); W2 LADDR R.12B).
 * The register: an index that needs code is worked out first; then the register of the
 *   LADDR is given out; then the place is set up - so a CONSTANT index, which is loaded
 *   when the place is set up, gets the register after it (TM02 "arrrec" line 37: W2 := 40B;
 *   BY RLADDR ra(W2); W1 LADDR R.3B - against line 38: W1 := k; W1 * 20B; BY RLADDR ra(W1);
 *   W2 LADDR R.12B).
 *   For the descriptor of a PARAMETER or of OUTPUT (array_param) the order is the other
 *   way: the place is set up first, the register a constant index was loaded into is
 *   free again with no stamp, and the LADDR then gets the register GIREG gives - the
 *   same one (TM02 "arrrec" line 39, OUTPUT(1,'A',ra(2).one): W1 := 40B; BY RLADDR ra(W1);
 *   W1 LADDR R.3B; W1 =: R.44B - and W2 for all three in the OUTPUT behind it). With an
 *   index that is worked out this order was not measured: its register is left as it is.
 */
static int comp_array(const ir_expr *x)
{
    return x->kind == IRX_ADDR_ARR &&
           ((x->a->kind == IRX_VAR && x->a->shape == 1) || x->a->kind == IRX_AT);
}

/* Wn LADDR place of index 0; returns the register. place_first: the order of a parameter
 * descriptor (the note above). */
static int comp_array_laddr(emitter *em, const ir_expr *x, int place_first)
{
    struct regmem *rm = rm_of(em);
    value *in = place_inner(em, x->a);
    char pl[96];
    int r;
    int i;
    if (place_first)
    {
        int64_t stamp[E_COUNT];
        for (i = E_W1; i <= E_W4; i++)
        {
            stamp[i] = rm->stamp[i];
        }
        asm_place(em, x->a, in, pl, sizeof pl);
        for (i = E_W1; i <= E_W4; i++)
        {
            if (rm->stamp[i] != stamp[i] && rm->ent[i].kind == WH_CONST)
            {
                forget(rm, i); /* the register of a constant index */
            }
        }
        r = giveout(em);
    }
    else
    {
        r = giveout(em);
        rm->busy[r] = 1;
        asm_place(em, x->a, in, pl, sizeof pl);
        rm->busy[r] = 0;
    }
    out(em, "        w%d laddr %s\n", r - E_W1 + 1, pl);
    return r;
}

/* Is this ONE ROW OF AN ARRAY OF BYTES, "town(i)" (ir.h, IRX_SUB_ARR whose `a` is the byte
 * element in front of the row; src/planc/fe/lower.c, bytes_row_argument; BUGS.md T15)? */
static int row_array(const ir_expr *x)
{
    return x->kind == IRX_SUB_ARR && x->a->kind == IRX_ELEM;
}

/*
 * THE DESCRIPTOR OF ONE ROW OF AN ARRAY OF BYTES, built in the twelve bytes at B.t
 *
 * Rule:
 *     an index that needs code      Wi := i; Wi * length of a row     (first)
 *     highest -> B.t+10B; lowest -> B.t+4B      (W MOVE, W STZ for 0)
 *     a constant index              Wi := i * length                  (here)
 *     BYj LADDR array(Wi); Wj =: B.t
 *   Wj is given out before a constant index is loaded, so the constant gets the register
 *   after it.
 * Evidence: PLANC-500 G, tests/oracle/be BR01 - line 12 (OUTPUT of town(i): W1 := i;
 *   W1 * 6B; W MOVE 6B,B.34B; W MOVE 1B,B.30B; BY2 LADDR town-7(W1); W2 =: B.24B), line 14
 *   (town(2): W MOVE 6B,B.34B; W MOVE 1B,B.30B; W2 := 14B; BY1 LADDR town-7(W2);
 *   W1 =: B.24B); BR02 lines 8 to 13 (a row of the frame: W MOVE 3B,B.50B; W STZ B.44B;
 *   W2 := 0B; BY1 LADDR B.24B(W2); W1 =: B.40B).
 */
static void row_desc_build(emitter *em, const ir_expr *x, int t)
{
    struct regmem *rm = rm_of(em);
    value *in;
    value lo;
    value hi;
    value reuse;
    char pl[96];
    int r;

    if (!plain_expr(x->a->b))
    {
        limit_hit("a row of an array of BYTES whose index needs a call (BUGS.md T15: not "
                  "measured)");
        return; /* no descriptor is built; the statement is thrown away */
    }
    in = place_inner(em, x->a);
    if (x->b->kind == IRX_CONST && x->c->kind == IRX_CONST)
    {
        val_const(&hi, (int64_t)x->c->value);
        val_const(&lo, (int64_t)x->b->value);
    }
    else
    {
        /*
         * A ROW OF A BYTES ARRAY PARAMETER: THE BOUNDS ARE READ FROM ITS DESCRIPTOR
         *
         * Rule: after the index (the length of a row times the first index) the lowest
         *   and the highest second index are loaded into the next two registers, lo
         *   before hi, and stored hi first: W2 := len; W2 * W1; W3 := lo; W4 := hi;
         *   W MOVE W4,B.t+10B; W MOVE W3,B.t+4; BY1 LADDR IND(B.24B)(W2); W1 =: B.t.
         * Evidence: PLANC-500 G, tests/oracle/be RW03 line 11, RW04 lines 11 to 13.
         */
        eval(em, x->b, &lo);
        load_value(em, &lo, 0);
        eval(em, x->c, &hi);
        load_value(em, &hi, 0);
    }
    bound_store(em, &hi, t + 8);
    bound_store(em, &lo, t + 4);
    r = giveout(em);
    rm->busy[r] = 1;
    /*
     * THE CONSTANT INDEX OF A ROW OF WORDS IS LOADED ONCE FOR BOTH BOUNDS
     *
     * Rule: for "i IN m(1)" (IRX_ROW_BOUND) the second descriptor of the same row takes the
     *   index from the register the first one loaded it into, while that register was not
     *   given out again since: no second Wn := 3B.
     * Evidence: PLANC-500 G, tests/oracle dcl K4P165: W2 := 3B; W1 LADDR m(W2) for the
     *   lowest index, W4 LADDR m(W2) for the highest, nothing loaded in front of it; the
     *   register for the highest bound that follows is W1, so the use of W2 counts as its
     *   newest use (load_value stamps it).
     * Limit: a constant index of a row of words; measured with that one probe only.
     */
    if (!in && x->a->size == 4 && x->a->b->kind == IRX_CONST && rm->row_ix_node == x->a->b &&
        rm->row_ix_reg && rm->stamp[rm->row_ix_reg] == rm->row_ix_stamp)
    {
        memset(&reuse, 0, sizeof reuse);
        reuse.kind = V_REG;
        reuse.size = 4;
        reuse.reg = rm->row_ix_reg;
        reuse.temp = -1;
        in = &reuse;
    }
    asm_place(em, x->a, in, pl, sizeof pl);
    rm->busy[r] = 0;
    if (x->a->size == 4 && x->a->b->kind == IRX_CONST)
    {
        /* the register the index is in: the "(rN)" that asm_elem wrote last */
        const char *ix = strrchr(pl, 'r');
        rm->row_ix_node = x->a->b;
        rm->row_ix_reg = ix && ix[1] >= '1' && ix[1] <= '4' ? E_W1 + (ix[1] - '1') : 0;
        rm->row_ix_stamp = rm->row_ix_reg ? rm->stamp[rm->row_ix_reg] : 0;
    }
    /* a row of BYTES: BYn LADDR; a row of words (IRX_ROW_BOUND, probe K4P165): Wn LADDR; a
     * row of halfwords: Hn LADDR (exp QV11 line 11: H1 LADDR h(W2)) */
    out(em, "        %s%d laddr %s\n", ty((int)x->a->size), r - E_W1 + 1, pl);
    out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
    rm->ent[r].kind = WH_CONST; /* not empty, and never taken for a value */
    rm->ent[r].var = NULL;
    rm->ent[r].val = NULL;
    rm->ent[r].at = em->pos;
    rm->zext[r] = 4;
    /* no new stamp: the register keeps the one GIREG gave it, older than the index loaded
     * behind it (exp QV11 line 10: W3 LADDR, W4 := 4B, and the next register given out is
     * W3; GEN21 line 39) */
}

/* A part of an array (IRX_SUB_ARR) as a parameter: the three descriptor words are built
 * in a temporary and moved to the parameter block. */
static void array_param_sub(emitter *em, const ir_expr *e, uint64_t offset)
{
    struct regmem *rm = rm_of(em);
    char name[96];
    int r;
    int t;

    value lo;
    value hi;
    /* The bounds are worked out BEFORE the three words of the descriptor are taken: a
     * result that waits over a second call has the first free word, the descriptor
     * comes behind it (probe OC04 line 23: lo(1) waits in B.24B, the descriptor is
     * B.30B). */
    eval(em, e->b, &lo);
    eval(em, e->c, &hi);
    t = desc_take(em);
    bound_store(em, &hi, t + 8);
    bound_store(em, &lo, t + 4);
    r = giveout(em);
    if (e->a->kind == IRX_DESC && e->a->var)
    {
        sym_text(e->a, name, sizeof name);
        out(em, "        w%d := %s\n", r - E_W1 + 1, name);
    }
    else if (e->a->kind == IRX_DESC)
    {
        out(em, "        w%d := b.%" PRId64 "\n", r - E_W1 + 1, (int64_t)e->a->value);
    }
    else if (e->a->kind == IRX_VAR)
    {
        sym_text(e->a, name, sizeof name);
        out(em, "        w%d := $%s\n", r - E_W1 + 1, name);
    }
    else
    {
        out(em, "        w%d laddr b.%" PRId64 "\n", r - E_W1 + 1, (int64_t)e->a->value);
    }
    out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
    rm->ent[r].kind = WH_CONST; /* not empty, and never taken for a value */
    rm->ent[r].var = NULL;
    rm->ent[r].val = NULL;
    rm->ent[r].at = em->pos;
    rm->zext[r] = 4;
    rm->stamp[r] = em->pos;
    load_frees(em);
    out(em, "        by bmove b.%d,%s.%" PRIu64 ",$12\n", t, rm->in_frame ? "b" : "r", offset);
    desc_free(em, t);
}

/* An array with its own bounds (IRX_ADDR_ARR: a local, a lowest index other than 0, a
 * second dimension or a component) as a parameter: the descriptor words are written
 * straight into the parameter block. */
static void array_param_addr(emitter *em, const ir_expr *e, uint64_t offset)
{
    struct regmem *rm = rm_of(em);
    char name[96];
    int r;

    value k;
    if (comp_array(e))
    {
        /* a BYTES component of a record: the three words are always written, also
         * with a lowest index of 0 (TM02 line 22: W2 LADDR R.12B; W2 =: R.44B;
         * W STZ R.50B; W MOVE 5B,R.54B) */
        r = comp_array_laddr(em, e, 1);
    }
    else
    {
        r = giveout(em);
        if (e->a->kind == IRX_VAR)
        {
            sym_text(e->a, name, sizeof name);
            out(em, "        w%d := $%s\n", r - E_W1 + 1, name);
        }
        else
        {
            out(em, "        w%d laddr b.%" PRId64 "\n", r - E_W1 + 1, (int64_t)e->a->value);
        }
    }
    rm->ent[r].kind = WH_CONST;
    rm->ent[r].var = NULL;
    rm->ent[r].val = NULL;
    rm->ent[r].at = em->pos;
    rm->zext[r] = 4;
    rm->stamp[r] = em->pos;
    load_frees(em);
    out(em, "        w%d =: %s.%" PRIu64 "\n", r - E_W1 + 1, rm->in_frame ? "b" : "r", offset);
    val_const(&k, (int64_t)e->lo);
    param_store(em, &k, 4, offset + 4);
    val_const(&k, (int64_t)e->hi);
    param_store(em, &k, 4, offset + 8);
    if (e->b)
    {
        /* a BYTES ARRAY of two dimensions: the length of a row, the lowest and the
         * highest second index (probes RW03 to RW07) */
        val_const(&k, (int64_t)e->c->value - (int64_t)e->b->value + 1);
        param_store(em, &k, 4, offset + 12);
        val_const(&k, (int64_t)e->b->value);
        param_store(em, &k, 4, offset + 16);
        val_const(&k, (int64_t)e->c->value);
        param_store(em, &k, 4, offset + 20);
    }
}

static void array_param(emitter *em, const ir_expr *e, uint64_t offset)
{
    struct regmem *rm = rm_of(em);
    int t;

    if (row_array(e))
    {
        /* one row of an array of BYTES (BUGS.md T15): its descriptor is built as for a
         * part and moved in (BR01 line 12: ...W2 =: B.24B; BY BMOVE B.24B,R.44B,14B) */
        t = desc_take(em);
        row_desc_build(em, e, t);
        load_frees(em);
        out(em, "        by bmove b.%d,%s.%" PRIu64 ",$12\n", t, rm->in_frame ? "b" : "r", offset);
        desc_free(em, t);
        return;
    }
    if (e->kind == IRX_SUB_ARR)
    {
        array_param_sub(em, e, offset);
        return;
    }
    if (e->kind == IRX_ADDR_ARR && (e->a->kind == IRX_LOCAL || e->lo != 0 || e->b || comp_array(e)))
    {
        array_param_addr(em, e, offset);
        return;
    }
    load_frees(em);
    gen_descriptor(em, e, rm->in_frame ? "b" : "r", (uint32_t)offset);
}

static void copy_back_slot(emitter *em, const ir_expr *p, uint32_t offset, int size, int in_frame);

/* What the parts of val_call share. */
typedef struct
{
    const ir_routine *callee;
    value arg[64];
    value in;
    char name[96];
    int have[64];
    int have_in;
    int copy_back;
    int in_turn;
    int filled;
    int in_frame;
    int in_addr;
    int64_t up;
} call_state;

/* val_call: FREES is moved up around a call inside a value; the order of the values. */
static void call_start(emitter *em, const ir_expr *e, call_state *cs)
{
    struct regmem *rm = rm_of(em);
    int i;

    /*
     * A CALL INSIDE THE VALUE OF A PARAMETER: FREES IS MOVED UP AROUND IT
     *
     * Rule: the parameters are filled in the order written. A call that is met while
     *   the value of a parameter is worked out, when parameters in front of it have
     *   been stored, is written between
     *       W ADD2 B.10B,offset        the offset of the slot whose value is worked out
     *       ...the whole inner call: its parameters, CALL, IF K RET...
     *       W ADD2 B.10B,-offset
     *   - each call of the value by itself, and a call inside a parameter of that call
     *   the same way again. R is loaded again behind each of the two (it held the old
     *   FREES). A call in the value of the FIRST parameter that is stored has nothing
     *   to step over and is written as it is.
     * Why: PLANC-500 G writes that; the callee's frame starts where FREES points, so the
     *   parameters already stored would be overwritten by the inner call's. Until round
     *   seven ours worked every value with a call out in front of the block and kept
     *   it in a word of the frame: the same result, other instructions and a bigger
     *   stack demand.
     * Evidence: tests/oracle/be TS04 - line 30 "s2(1, f(2) + 1)": W SET1 R.24B;
     *   W ADD2 B.10B,30B; R := B.10B; W MOVE 2B,R.24B; CALL; IF K RET; W ADD2 B.10B,-30B;
     *   W1 + 1B; R := B.10B; W1 =: R.30B; line 34 "s2(1, f(2) + f(3))" (each call has its
     *   own pair, and the first result is saved at the second CALL: W1 =: B.24B); line 36
     *   "s3(1, f(2), f(3))" (30B, then 34B); line 38 "s3(f(1), n, f(3))" (none for the
     *   first); line 40 "s2(1, s2(2, f(3)))" (a pair inside a pair); line 42 (30B behind
     *   a BYTE slot at 24B), line 44 (40B behind a descriptor), line 54 (OUTPUT: 44B).
     *   BE01 lines 46, 53, 55; the chat client's line 5715.
     * Limit: the routine of PLANC-500 G that writes the two ADD2 was not read (GCALL
     *   08019D12 itself only saves the registers, stamps W1 and writes the CALL). So
     *   only what TS04 shows is written this way (wrap_expr; a slot on a multiple of
     *   four; no WRITE parameter in front): every other value with a call in it is
     *   worked out in front of the block as before - correct, and not PLANC-500 G's
     *   bytes (BUGS.md C9). All the values of one call go the same way, so the order
     *   in which the values are worked out is always the order written.
     */
    rm->frees_up = 0;
    if (cs->up)
    {
        out(em, "        w add2 b.8,$%" PRId64 "\n", cs->up);
        forget(rm, E_R);
    }
    /*
     * A CALL OF A ROUTINE DECLARED INSIDE THIS ONE (CP 2.4)
     *
     * Rule: the same as any call, but the parameter slots are words of THIS frame: each
     *   value goes straight into B.x with the instruction a store of it would be (X STZ,
     *   X SET1, X MOVE, Xn =:), R is not loaded, and the CALL names the entry of the
     *   routine. Behind it IF K RET - or, when the caller is itself declared inside a
     *   routine, IF -K GO over; JUMPG B.slot: back through its own return address with
     *   the error flag still set (after_call).
     * Why: PLANC-500 G; such a routine runs in the frame of the routine around it. Until
     *   round ten the old code wrote these calls between two fences.
     * Evidence: tests/oracle/gen GEN07 line 16, "inner(3) RETURN": W MOVE 3B,B.44B;
     *   CALL; IF K RET; RET - and line 15 (no parameter). tests/oracle/be BE15 line 28,
     *   "add(1)" inside "twice": W SET1 B.74B; CALL; IF -K GO; JUMPG B.100B; line 33
     *   (W MOVE 12B,B.74B) and line 36, where a part result waits over the call
     *   (W4 =: B.110B; CALL; IF K RET; W1 + B.110B).
     * Limit: measured for constants as parameters. A value that is worked out, an array
     *   and a WRITE parameter go the same way with B for R, by this rule and not by a
     *   listing. A value with a call in it is worked out in front of all stores
     *   (wrap_expr takes no call of such a routine).
     */
    cs->in_frame = cs->callee->outer != NULL;
    rm->in_frame = 0;
    /*
     * A WRITE PARAMETER BEHIND THE VALUE WITH A CALL IN IT
     *
     * Rule: a WRITE parameter that comes AFTER the values with a call in them does not
     *   change the rule above: the value is still worked out in its turn with FREES moved
     *   up around its call. Nothing is stored for a WRITE parameter in front of the CALL
     *   (its value is copied out of the block behind it, copy_back), so it cannot be
     *   overwritten by the inner call. Only a WRITE parameter IN FRONT of such a value
     *   sends the values in front of the block, as before - that form was not measured.
     * Evidence: PLANC-500 G, tests/oracle/be FW01 line 21, "w(0, 0, ad(buf) FORCE ua, 0,
     *   n, wl) =: st" with the last parameter INTEGER WRITE: R := B.10B; W STZ R.24B;
     *   W STZ R.30B; W ADD2 B.10B,34B; R := B.10B; BY BMOVE B.24B,R.24B,14B; CALL ad;
     *   IF K RET; W ADD2 B.10B,-34B; R := B.10B; W1 =: R.34B; W STZ R.40B;
     *   W MOVE B.40B,R.44B; CALL w; IF K RET; R := B.10B; W MOVE R.50B,B.54B. The same
     *   form is ndchat CHATXMS line 66 (BUGS.md B30). Until then any WRITE parameter
     *   anywhere in the call sent the value in front of the block.
     */
    {
        int seen_write = 0;
        for (i = 0; i < e->nargs; i++)
        {
            const ir_arg *a = &e->args[i];
            if (a->mode == IRA_WRITE)
            {
                seen_write = 1;
            }
            else if ((a->mode == IRA_VALUE || a->mode == IRA_READWRITE) && a->e->kind != IRX_CONST &&
                     !is_place(a->e) && !plain_expr(a->e) &&
                     (seen_write || !wrap_expr(a->e) || a->offset % 4 != 0))
            {
                cs->in_turn = 0;
            }
        }
    }
}

/* val_call: the in-value and the values that have a call in them are worked out first. */
static void call_eval_values(emitter *em, const ir_expr *e, call_state *cs)
{
    int i;

    /* (an in-value that is an address waits for its turn, like the one above: probe
     * BE26 line 44, "t + sum(lr2) + (lr inv(2)) RETURN": .. W MOVE 2B,R.24B;
     * W1 =: B.60B; BY1 LADDR B.30B; CALL - the address is loaded straight into W1 when
     * the parameters are stored and the part result in W1 is saved; addr_load) */
    if (e->a && e->a->kind != IRX_CONST && !is_place(e->a) && !cs->in_addr &&
        !(e->a->kind == IRX_ADDR && addr_known(e->a)))
    {
        eval(em, e->a, &cs->in);
        cs->have_in = 1;
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        cs->have[i] = 0;
        /*
         * A PARAMETER VALUE WITH NO CALL IN IT IS WORKED OUT WHERE ITS TURN COMES
         *
         * Rule: only a value that has a call in it (or that the old code must write) is
         *   worked out in front of the parameter block. Every other value - a
         *   conversion, an operation, an element - is worked out when the parameters
         *   before it have been stored, and goes straight into its slot.
         * Why: PLANC-500 G fills the block in the order of the parameters. Ours worked
         *   out every value that was no constant and no data-element first, so the load
         *   of a narrow second parameter stood in front of R := B.10B.
         * Evidence: the chat server, program 1003B, "logPut(dev, b)" with b a byte:
         *   R := B.10B:S; W MOVE B.44B:S,R.24B:S; BY2 := B.100B; W2 =: R.30B:S. The same
         *   rule for the value of OUTPUT: probe DCL04 line 8 (val_output below).
         * Limit: a value with a call in it would overwrite the block that is being
         *   filled. PLANC-500 G moves FREES up around such a call (probes BE01, BE28,
         *   DCL30, TS04) and so does this routine since round seven for the forms that
         *   were measured - the block at the head of this routine, `in_turn`; any other
         *   value with a call in it stays in front (BUGS.md C9). A value that needs R
         *   for itself has R loaded again for its slot (param_store).
         */
        if (!cs->in_turn && (a->mode == IRA_VALUE || a->mode == IRA_READWRITE) &&
            a->e->kind != IRX_CONST && !is_place(a->e) && !plain_expr(a->e))
        {
            eval(em, a->e, &cs->arg[i]);
            cs->have[i] = 1;
        }
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
        {
            cs->copy_back = 1;
        }
    }
}

/* val_call: one store per parameter into the parameter block. */
static void call_store_params(emitter *em, const ir_expr *e, call_state *cs)
{
    struct regmem *rm = rm_of(em);
    int i;

    /* R is loaded where the first thing is put into the parameter block (load_frees,
     * called by param_store), not before. So a call with nothing but WRITE parameters
     * has no "R := B.10B" in front of it, only the one after it for the copy back (probes
     * BE02 line 29 "rw(g)" and GEN05 line 39: CALL; IF K RET; R := B.10B:S;
     * W MOVE R.24B:S,g), and a first parameter that needs R for itself loads R for the
     * block after it (BE19 line 30). */
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_DESC)
        {
            rm->in_frame = cs->in_frame;
            array_param(em, a->e, (uint64_t)a->offset);
            rm->in_frame = 0;
        }
        else if (a->mode == IRA_WRITE)
        {
            continue;
        }
        else
        {
            if (!cs->have[i])
            {
                /* a call in this value steps over the slots stored so far */
                const ir_expr *src = a->e;
                ir_expr cv;
                if (arg_mixed(a))
                {
                    /* READ WRITE of the other floating type: the value is converted into
                     * the slot's type first, F DCONV r,D1; D1 =: R.24B:S (RD87) */
                    memset(&cv, 0, sizeof cv);
                    cv.kind = a->size == 8 ? IRX_FTOD : IRX_DTOF;
                    cv.real = (uint8_t)(a->size == 8 ? IR_REAL_D : IR_REAL_F);
                    cv.size = (uint8_t)a->size;
                    cv.a = a->e;
                    src = &cv;
                }
                rm->frees_up = cs->filled && !cs->in_frame ? (int64_t)a->offset : 0;
                eval_src(em, src, &cs->arg[i]); /* an address waits: addr_load */
                rm->frees_up = 0;
            }
            rm->in_frame = cs->in_frame;
            param_store(em, &cs->arg[i], (int)a->size, (uint64_t)a->offset);
            rm->in_frame = 0;
        }
        cs->filled = 1;
    }
}

/* val_call: the in-value goes into W1. */
static void call_in_value(emitter *em, const ir_expr *e, call_state *cs)
{
    if (cs->in_addr)
    {
        savrg(em, E_W1);
        sym_text(e->a->a, cs->name, sizeof cs->name);
        out(em, "        w1 := $%s\n", cs->name);
        rm_of(em)->stamp[E_W1] = em->pos;
    }
    else if (e->a)
    {
        int s = (int)cs->callee->in_size;
        if (!cs->have_in)
        {
            eval_src(em, e->a, &cs->in); /* an address waits: addr_load */
        }
        /*
         * A NARROW IN-VALUE IS CUT BY THE CALLER, NOT BY THE ROUTINE
         *
         * Rule: an in-value of one or two bytes comes into W1 with the rest of the
         *   register zero. A data-element of that size is loaded narrow (BY1 := u1); a
         *   wider data-element is loaded whole into the register GIREG gives and its
         *   low part is then loaded into W1 (W2 := big; BY1 := BY2); a part result in
         *   another register the same way (BY2 := u1; BY2 + u2; BY1 := BY2). The routine
         *   called takes the whole of W1 for its in-value (routine_begin).
         * Why: PLANC-500 G does so on both sides - its routine with a narrow in-value
         *   that is never negative uses W1 as it comes (H1 + 1750B, probe BE06 line 17)
         *   and each of its callers loads W1 narrow. Until round seven ours passed the
         *   wide register and cleared the rest in the routine (W1 AND 377B): right
         *   between two routines of ours, and WRONG when ours called a routine the real
         *   compiler made with a wide value (a library): that routine does not cut.
         * Evidence: tests/oracle/be NW01 lines 34 to 38 - "p(u1 widen)": BY1 := u1;
         *   CALL; "p(big widen)": W2 := big; BY1 := BY2; CALL; "p((u1 + u2) widen)":
         *   BY2 := u1; BY2 + u2; BY1 := BY2; CALL - and in the routines "widen" and
         *   "same" no mask behind BY1 =: B.24B. BE06.
         *   A constant is cut when it is compiled and loaded narrow (TS05 "konst":
         *   "7 same" is BY1 := 7B, "300 same" is BY1 := 54B).
         * WHERE PLANC-500 G DOES NOT CUT, OURS DOES NOT EITHER (card Q1B, owner rule
         *   2026-10-13: copy the real compiler; probe tests/oracle/be TS05, MK05, MK06):
         *   when the value is in W1 already, PLANC-500 G writes no load and so no cut,
         *   and its routine gets the whole word as its narrow in-value. With m = 300
         *   and an in-value of INTEGER RANGE (0:255): "m same" gives 300, "(m + 1) same"
         *   gives 301, and "m =: b; b same" with a BYTE b (W1 := m; BY1 =: b; CALL - W1
         *   counts as holding b, the case of probe BE08) gives 300; MK06 (carriageRet
         *   300, BYTE in-value) prints 300. The manual (5.1) says 44, 44 and 45; the
         *   difference is written in docs/be-nd500/byte-differences.md section 24. No
         *   W1 AND 377B is written in front of the CALL. The chat client has one such
         *   place: "carriageRet =: b; b MON2(dev)" at 6200B.
         * Limit: every other way of calling (emit.c, gen_call: a routine pointer, a
         *   routine inside a routine) cuts too - a routine may only take the whole
         *   register because EVERY caller does this.
         */
        if (s < 4 && cs->in.kind == V_CONST)
        {
            cs->in.k &= s == 1 ? 0xFF : 0xFFFF;
            cs->in.size = s; /* BY1 := 54B */
            load_value(em, &cs->in, E_W1);
        }
        else if (s < 4 && cs->in.size > s)
        {
            int r = load_value(em, &cs->in, 0); /* the whole value, where GIREG puts it */
            consume(em, &cs->in);
            take(em, &cs->in, r, s); /* its low part, a part result */
            load_value(em, &cs->in, E_W1);
        }
        else
        {
            load_value(em, &cs->in, REGFIRST(cs->callee->in_real)); /* RP03 */
        }
        /* No W1 AND 377B here, whatever W1 holds (card Q1B; owner rule 2026-10-13: copy the
         * real compiler). The real compiler never cuts a value that is in W1 already
         * (probes MK05: 13 fits, MK06: 300 in a BYTE argument gives 300, not 44; the
         * manual, 5.1, says 44). Written in docs/be-nd500/byte-differences.md section 24. */
        consume(em, &cs->in);
    }
}

/* val_call: the CALL or CALLG instruction. */
static void call_instruction(emitter *em, const ir_expr *e, call_state *cs)
{
    struct regmem *rm = rm_of(em);

    if (e->b && !is_place(e->b))
    {
        /*
         * A CALL THROUGH A POINTER THAT NEEDS CODE: THE INDEX WAITS IN A WORD
         *
         * Rule: after the parameters are stored the index of the pointer's element is
         *   worked out into a register ("W3 := k; W3 - 1B"); the call then saves every
         *   register that holds a part result (W3 =: B.24B), the index is loaded again
         *   into the register GIREG gives (W2 := B.24B) and the call is
         *   CALLG table(W2),0B. A plain index (a constant, a data-element) is only
         *   loaded: W2 := k; CALLG table(W2),0B.
         * Why / evidence: PLANC-500 G, probe tests/oracle/be OC03 lines 17 to 19.
         */
        value *inner = place_inner(em, e->b);
        call_clobber(em);
        asm_place(em, e->b, inner, cs->name, sizeof cs->name);
        out(em, "        callg %s,$0\n", cs->name);
        {
            /* the index register was loaded AFTER the registers were saved: the routine
             * may change what it was loaded from, so no entry is kept; the stamp stays,
             * so the next value goes to the next register (probe OC03 line 18: W3 := k) */
            int q;
            for (q = E_W1; q <= E_W4; q++)
            {
                int64_t st = rm->stamp[q];
                forget(rm, q);
                rm->stamp[q] = st;
            }
        }
    }
    else
    {
        call_clobber(em);
        if (e->b)
        {
            out(em, "        callg %s,$0\n", operand(e->b, cs->name, sizeof cs->name));
        }
        else if (cs->in_frame)
        {
            out(em, "        call L%d,$0\n", em->label_base + cs->callee->sub_label);
        }
        else
        {
            out(em, "        call %s,$0\n",
                routine_name(em, cs->callee, cs->name, sizeof cs->name));
        }
    }
}

/* val_call: the out-value, FREES back and the copy back of the WRITE parameters. */
static void call_finish(emitter *em, const ir_expr *e, value *res, call_state *cs)
{
    struct regmem *rm = rm_of(em);
    int i;

    call_done(em);
    if (!(e->callee && e->callee->no_kret))
    {
        /* ROUTINE DOMAIN: no IF K RET after its call (probe dcl/K4P128 on PLANC-500 G:
         * CALL r,0B, then the next statement) */
        after_call(em, e->handler, e->leave_slot);
    }
    if (res)
    {
        take(em, res, REGFIRST(e->real), (int)e->size);
        if (e->real)
        {
            /* the floating out-value: F1 (D1) is stamped as W1 is for an integer one, so
             * the next floating register given out is the next one (probe RD90 lines 29
             * and 30: "f4 =: d" is CALL f4; F DCONV F1,D2, "f8 =: r" is D FCONR D1,F2) */
            rm->stamp[REGFIRST(e->real)] = em->pos;
        }
    }
    /*
     * THE OUT-VALUE OF A NARROW ROUTINE IS TRUSTED (card Q1B; owner rule 2026-10-13)
     *
     * Rule: the out-value of a routine whose type is narrow and never negative (BYTE,
     *   INTEGER RANGE (0:255) or (0:65535)) is taken for a register that is zero above
     *   the bytes of the type: no W1 AND 377B is written behind the call when the value
     *   is used as a word. The routine does not cut it either.
     * Evidence: the real PLANC-500 G writes no mask behind MON1 (CHAT 4740B, 37137B,
     *   37511B, CHATMON 3102B, CHATUI 6060B, TESTUI 6310B). The real library MON1 does
     *   give a clean byte (MK07: 65, 193, 13). A routine of the same module that works
     *   its value out wide gives the whole word: MK04, "dev + 1 RETURN" in a BYTE routine,
     *   rd(300) prints 301 (the manual, 5.1: 45). MK03: the value fits, same output.
     *   Written in docs/be-nd500/byte-differences.md section 24 and BUGS.md C8.
     */
    if (res && e->nonneg && e->callee && e->callee->out_size && e->callee->out_size < 4)
    {
        rm_of(em)->zext[E_W1] = e->callee->out_size;
    }
    if (cs->up)
    { /* FREES back: see the head of this routine */
        out(em, "        w add2 b.8,$-%" PRId64 "\n", cs->up);
        forget(rm, E_R);
        rm->frees_up = cs->up; /* for the next call of the same value */
    }
    if (cs->copy_back)
    {
        for (i = 0; i < e->nargs; i++)
        {
            const ir_arg *a = &e->args[i];
            if (a->mode != IRA_WRITE && a->mode != IRA_READWRITE)
            {
                continue;
            }
            if (arg_mixed(a))
            {
                /* the slot of the other floating type goes back with one conversion:
                 * R := B.10B; D FCONR R.24B:S,r  or  F DCONV R.24B:S,d (RD87) */
                char dst[96];
                if (!cs->in_frame)
                {
                    load_frees(em);
                }
                out(em, "        %s %s %s.%" PRIu64 ",%s\n", a->size == 8 ? "d" : "f",
                    a->size == 8 ? "fconr" : "dconv", cs->in_frame ? "b" : "r",
                    (uint64_t)a->offset, operand(a->e, dst, sizeof dst));
                write_note(em, a->e);
                continue;
            }
            if (a->e->size == 2 && a->size == 4 && a->e->kind == IRX_VAR && !a->e->shape &&
                !cs->in_frame)
            {
                /*
                 * A WRITE PARAMETER OF FOUR BYTES GOES BACK INTO A DATA-ELEMENT OF TWO
                 *
                 * Rule: R := B.10B; W HCONV R.24B:S,h - the slot is narrowed straight
                 *   into the data-element, no register.
                 * Evidence: PLANC-500 G, tests/oracle/file FI11, "OPEN(h,...)" with an
                 *   INTEGER2 h (listing 54B).
                 * Limit: a data-element of the module; the lowering lets only the file
                 *   standard routines through (lower_call_arg).
                 */
                char dst[96];
                load_frees(em);
                out(em, "        w hconv r.%" PRIu64 ",%s\n", (uint64_t)a->offset,
                    operand(a->e, dst, sizeof dst));
                write_note(em, a->e);
                continue;
            }
            copy_back_slot(em, a->e, a->offset, (int)a->size, cs->in_frame);
        }
    }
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
static void copy_back_slot(emitter *em, const ir_expr *p, uint32_t offset, int size, int in_frame);

static void val_call(emitter *em, const ir_expr *e, value *res)
{
    call_state cs;

    cs.callee = e->callee;
    cs.have_in = 0;
    cs.copy_back = 0;
    cs.in_turn = 1;
    cs.filled = 0;
    cs.up = rm_of(em)->frees_up;
    /* An in-value that is the address of a module data-element is loaded straight into
     * W1 where its turn comes, like a constant (probe GEN08 line 36, "r1 pin":
     * W1 := address; CALL) - not into another register first. */
    cs.in_addr = e->a && e->a->kind == IRX_ADDR && e->a->a->kind == IRX_VAR && e->a->a->shape != 1;
    call_start(em, e, &cs);
    call_eval_values(em, e, &cs);
    call_store_params(em, e, &cs);
    call_in_value(em, e, &cs);
    call_instruction(em, e, &cs);
    call_finish(em, e, res, &cs);
}

/* The copy back of one word of the parameter block (offset bytes from where the frame of
 * the callee lies, or of this frame when in_frame) into the place p: a WRITE parameter
 * behind its call (val_call), the number INPUT read (val_input). */
static void copy_back_slot(emitter *em, const ir_expr *p, uint32_t offset, int size, int in_frame)
{
    char dst[96];
    if (p->real == IR_REAL_D && size == 4 && !in_frame)
    {
        /*
         * INPUT of a REAL8: #INRE leaves a REAL (4 bytes) at R.44B, and the real compiler
         * converts it: F DCONV R.44B:S,D1; D1 =: place (probes R8X03 to R8X05).
         */
        ir_expr loc;
        ir_expr slot;
        ir_expr cv;
        ir_expr st;

        memset(&loc, 0, sizeof loc);
        loc.kind = IRX_LOCAL;
        loc.size = 4;
        loc.value = 8;
        memset(&slot, 0, sizeof slot);
        slot.kind = IRX_AT;
        slot.real = IR_REAL_F;
        slot.size = 4;
        slot.a = &loc;
        slot.shape = 1;
        slot.value = (int32_t)offset;
        memset(&cv, 0, sizeof cv);
        cv.kind = IRX_FTOD;
        cv.real = IR_REAL_D;
        cv.size = 8;
        cv.a = &slot;
        memset(&st, 0, sizeof st);
        st.kind = IRX_STORE;
        st.real = IR_REAL_D;
        st.size = 8;
        st.shape = 8; /* the index of the place before the conversion (ir.h, IRX_STORE) */
        st.a = &cv;
        st.b = (ir_expr *)p;
        val_store(em, &st, NULL);
        return;
    }
    if (!is_place(p) || p->shape == 1)
    {
        /* (a component of a record in the frame is IRX_LOCAL with shape 1: also stored
         * through a register - probe IN08 line 10, W2 := R.44B; W2 =: B.30B)
         * an element or a component: the slot is stored into it like any other
         * value that stands in memory behind R (probe TX02: W2 := 2B; R := B.10B;
         * W MOVE R.30B,ia(W2); and for a component W2 := R.30B; R := r1;
         * W2 =: R.4B). The slot is a place through the pointer word B.10B. */
        ir_expr loc;
        ir_expr slot;
        ir_expr st;
        memset(&loc, 0, sizeof loc);
        loc.kind = IRX_LOCAL;
        loc.size = 4;
        loc.value = 8;
        memset(&slot, 0, sizeof slot);
        slot.real = p->real;
        slot.size = (uint8_t)size;
        if (in_frame)
        {
            slot.kind = IRX_LOCAL;
            slot.value = (int32_t)offset;
        }
        else
        {
            slot.kind = IRX_AT;
            slot.a = &loc;
            slot.shape = 1; /* a place behind R, like a component */
            slot.value = (int32_t)offset;
        }
        memset(&st, 0, sizeof st);
        st.kind = IRX_STORE;
        st.real = p->real;
        st.size = (uint8_t)size;
        st.a = &slot;
        st.b = (ir_expr *)p;
        val_store(em, &st, NULL);
        return;
    }
    if (!in_frame)
    {
        load_frees(em); /* (an element is stored after its index: above) */
    }
    out(em, "        %s move %s.%" PRIu64 ",%s\n", tyr(size, p->real), in_frame ? "b" : "r",
        (uint64_t)offset, operand(p, dst, sizeof dst));
    write_note(em, p);
}

/* A value for a parameter of a STANDARD routine that has calls of ordinary routines in it,
 * written by the register memory: the calls are written like any call (val_call), and what
 * is built round them is arithmetic. The words of a STANDARD call are words of this frame,
 * so a call in a later parameter does not overwrite an earlier one (probe OE01). */
static int std_value_calls_ok(const ir_expr *x)
{
    if (!x)
    {
        return 0;
    }
    switch (x->kind)
    {
    case IRX_CALL:
        return !x->callee->standard && call_is_plain(x);
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
        return (std_value_calls_ok(x->a) || plain_expr(x->a)) &&
               (std_value_calls_ok(x->b) || plain_expr(x->b)) &&
               (std_value_calls_ok(x->a) || std_value_calls_ok(x->b));
    case IRX_NEG:
    case IRX_ABS:
    case IRX_INV:
    case IRX_WIDEN:
    case IRX_NARROW:
        return std_value_calls_ok(x->a);
    default:
        return 0;
    }
}

/* std_arg_plain: the forms of a parameter that are written as an address or a word of the
 * call's own (descriptor word, whole array, record address, component, element). 1 when the
 * parameter is one of them. */
static int std_arg_plain_form(const ir_arg *a, const ir_expr *x)
{
    /* the one word of an array parameter of a STANDARD routine, passed on (probe SA03) */
    if (x->kind == IRX_DESC && !x->var && a->mode == IRA_REF && a->size == 4)
    {
        return 1;
    }
    /* a whole array of the module or of the frame: the address for index 0 (probe SA01) */
    if (x->kind == IRX_ADDR_ARR && (x->a->kind == IRX_VAR || x->a->kind == IRX_LOCAL) &&
        x->a->shape != 1 && !comp_array(x) && a->size == 4)
    {
        return 1;
    }
    /* the address of a record of the module: W MOVE $address,B.x (BE29 line 41) */
    if (x->kind == IRX_ADDR && x->a->kind == IRX_VAR && x->a->shape != 1 && x->rec_addr &&
        a->size == 4)
    {
        return 1;
    }
    /* storage at a pointer that is a data-element, with no offset ("IND(ip)", a record
     * parameter): the pointer is moved into the word as it is (BE29 lines 38 and 45) */
    if (x->kind == IRX_AT && x->value == 0 && x->shape == 0 && is_place(x->a) && x->a->shape == 0 &&
        x->a->size == 4)
    {
        return 1;
    }
    /* a component of a record of the module, or of a record parameter: its address
     * through R (BE29 lines 40, 42) */
    if ((x->kind == IRX_VAR && x->shape == 1 && x->size == a->size) ||
        (x->kind == IRX_AT && x->shape == 1 && x->size == a->size && x->a->kind == IRX_LOCAL))
    {
        return 1;
    }
    /* a component of some bits: the address of a byte (std_arg, probes PKM01 to PKM11) */
    if (x->kind == IRX_BITFIELD && x->size == a->size && plain_expr(x))
    {
        return 1;
    }
    /* a component through a pointer that is a data-element ("st(rp.f2, g)", probe OC01
     * line 30): R := rp; W2 LADDR R.4B; W2 =: B.24B - the address goes through the
     * register GIREG gives, as for a record parameter */
    if (x->kind == IRX_AT && x->shape == 1 && x->size == a->size && ptr_is_leaf(x) &&
        x->a->kind != IRX_LOCAL)
    {
        return 1;
    }
    /* an element of an array parameter with a constant or data-element index */
    if (x->kind == IRX_ELEM && x->size == a->size && x->a->kind == IRX_DESC && !x->a->var &&
        (x->b->kind == IRX_CONST || (is_place(x->b) && x->b->shape == 0)))
    {
        return 1;
    }
    return 0;
}

/* Can val_std_call write this call? A STANDARD routine called by name, with parameters
 * that are data-elements, constants, an element whose address is known, or a plain
 * value (CP 3.5; the old gen_call keeps every other form). */
static int std_arg_plain(const ir_arg *a)
{
    const ir_expr *x = a->e;
    if (a->mode == IRA_DESC && x && x->kind == IRX_ADDR_ARR && a->size == 12)
    {
        /* an INTEGER ARRAY of a REFERENCE routine (lower_standard_arg has let only an
         * array of the module or of the frame through; probe AQ05) */
        return 1;
    }
    if (a->mode == IRA_DESC || !x)
    {
        return 0;
    }
    /* a REAL or REAL8 value (RS30): the address of a data-element or of a word of the frame, a
     * constant or a worked-out value in a word of its own class; the size of the value, not
     * the size of the parameter, decides (no conversion is made: "st8(a)" passes the address
     * of the REAL a). Elements, components and calls were not measured. */
    if (x->real && !(x->kind == IRX_AT && x->shape == 0))
    {
        if (x->kind == IRX_CONST)
        {
            return 1;
        }
        if ((x->kind == IRX_VAR || x->kind == IRX_LOCAL) && !x->shape)
        {
            return 1;
        }
        if (x->kind == IRX_VAR || x->kind == IRX_LOCAL || x->kind == IRX_ELEM ||
            x->kind == IRX_AT || x->kind == IRX_BITFIELD || x->kind == IRX_CALL)
        {
            return 0;
        }
        return plain_expr(x);
    }
    if (std_arg_plain_form(a, x))
    {
        return 1;
    }
    if (x->kind == IRX_CONST)
    {
        return (a->size == 4 || a->size == 2 || a->size == 1) &&
               (a->size == 4 || (x->value >= -128 && x->value <= (a->size == 1 ? 255 : 32767)));
    }
    if (is_operand(x, a->size))
    {
        return 1;
    }
    if ((x->kind == IRX_ELEM || x->kind == IRX_AT) && x->size == a->size)
    {
        ir_expr ad;
        memset(&ad, 0, sizeof ad);
        ad.kind = IRX_ADDR;
        ad.size = 4;
        ad.a = (ir_expr *)x;
        return addr_known(&ad);
    }
    if (x->kind == IRX_CALL && std_call_plain(x) && x->size == a->size)
    {
        return 1; /* sf(sf(3)): the inner value waits in a word (BE24 line 43) */
    }
    if (std_value_calls_ok(x) && x->size == a->size)
    {
        return 1; /* sf(dbl(k)), st(dbl(k) + 1, ..): calls of ordinary routines inside (OE01) */
    }
    return plain_expr(x);
}

static int std_call_plain(const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    int i;
    /* a REFERENCE routine inside a routine is called as any REFERENCE routine (probe
     * tests/oracle/be AQ07 line 12: W MOVE 3B,B.50B; CALL inner,1B,B.50B; IF K RET); a
     * STANDARD one inside a routine is refused in the front end */
    if (!callee || !callee->standard || (callee->outer && !callee->reference) || e->b ||
        e->nargs > 64)
    {
        return 0;
    }
    if (e->a && !(callee->reference && (e->a->kind == IRX_CONST || is_operand(e->a, 4))))
    {
        /* an in-value: measured only for a REFERENCE routine, a constant or a 4-byte
         * data-element (probe tests/oracle/be AQ03) */
        return 0;
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (!std_arg_plain(&e->args[i]))
        {
            return 0;
        }
    }
    return 1;
}

/* std_arg: a constant as a parameter, moved into a word of its own. */
static void std_arg_const(emitter *em, const ir_arg *a, char *src, size_t cap)
{
    const ir_expr *x = a->e;
    /* ALWAYS A MOVE, also for 0 and 1: "MONITOR_CALL(2B, 1, 67)" is W MOVE 1B,B.x
     * where a store of 1 into a data-element is SET1 (BE29 line 51; 0 was not
     * measured) */
    char cs[96];
    const int csz = x->real ? (int)x->size : (int)a->size; /* a REAL constant: its own size (RS30) */
    int t = temp_take(em, csz);

    if (x->real)
    {
        value cv;
        eval(em, x, &cv); /* the constant as an operand text: the word or the 8 bytes (raw) */
        src_text(em, &cv, cs, sizeof cs);
    }
    else
    {
        operand(x, cs, sizeof cs);
    }
    out(em, "        %s move %s,b.%d\n", tyr(csz, x->real), cs, t);
    forget(rm_of(em), E_ZERO);
    snprintf(src, cap, "b.%d", t);
}
/* std_arg: a constant, a descriptor word, an array or a record address as a parameter. */
static int std_arg_addr(emitter *em, const ir_arg *a, char *src, size_t cap, int *dtemp)
{
    const ir_expr *x = a->e;
    char dst[96];
    char rn[16];
    int t;
    int r;
    int done = 1;

    if (x->kind == IRX_CONST)
    {
        std_arg_const(em, a, src, cap);
    }

    else if (x->kind == IRX_DESC && !x->var && a->mode == IRA_REF)
    {
        /* the word of an array parameter, copied into a word of its own: W MOVE
         * B.24B,B.34B (probe SA03 line 13) */
        t = desc_take(em);
        if (dtemp)
        {
            *dtemp = t;
        }
        out(em, "        w move b.%" PRId64 ",b.%d\n", (int64_t)x->value, t);
        forget(rm_of(em), E_ZERO);
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else if (x->kind == IRX_ADDR_ARR && x->a->kind == IRX_VAR)
    {
        /* a whole array of the module as a parameter of a STANDARD routine: the address
         * for index 0 goes into the word as a constant, W MOVE $ia,B.x (probe SA01
         * line 22) */
        t = desc_take(em); /* three words, of which the first is used (ents, SA01) */
        if (dtemp)
        {
            *dtemp = t;
        }
        sym_text(x->a, dst, sizeof dst);
        out(em, "        w move $%s,b.%d\n", dst, t);
        forget(rm_of(em), E_ZERO);
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else if (x->kind == IRX_ADDR_ARR && x->a->kind == IRX_LOCAL)
    {
        /* a whole array of the frame: W4 LADDR B.20B; W4 =: B.40B (probe SA01 line 18) */
        r = giveout(em);
        out(em, "        %s laddr b.%" PRId64 "\n", regname(4, r, rn, sizeof rn),
            (int64_t)x->a->value);
        t = desc_take(em);
        if (dtemp)
        {
            *dtemp = t;
        }
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
        rm_of(em)->ent[r].kind = WH_NONE;
        rm_of(em)->ent[r].val = NULL;
        rm_of(em)->stamp[r] = em->pos;
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else if (x->kind == IRX_ADDR)
    {
        /* the address of a record of the module goes into the word as a constant:
         * W MOVE $address,B.x (BE29 line 41, "MONITOR_CALL(2B, dev, r1)") */
        t = temp_take(em, 4);
        sym_text(x->a, dst, sizeof dst);
        out(em, "        w move $%s,b.%d\n", dst, t);
        forget(rm_of(em), E_ZERO);
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else if (x->kind == IRX_AT && x->value == 0 && x->shape == 0 && is_place(x->a) &&
             x->a->shape == 0 && x->a->size == 4)
    {
        /* storage at a pointer that is a data-element: the address IS the pointer, so
         * the pointer is moved into the word as it is (BE29, "MONITOR_CALL(2B, dev,
         * IND(ip))": W MOVE ip,B.40; "MONITOR_CALL(2B, dev, r)" with r a record
         * parameter: W MOVE B.2C,B.40) */
        char ps[96];
        t = temp_take(em, 4);
        out(em, "        w move %s,b.%d\n", operand(x->a, ps, sizeof ps), t);
        forget(rm_of(em), E_ZERO);
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else
    {
        done = 0;
    }
    return done;
}

/* std_arg: a component of some bits as a parameter. */
static int std_arg_bits(emitter *em, const ir_arg *a, char *src, size_t cap)
{
    const ir_expr *x = a->e;
    char rn[16];
    int t;
    int r;
    int done = 1;

    if (x->kind == IRX_BITFIELD)
    {
        /*
         * A COMPONENT OF SOME BITS AS A MONITOR_CALL PARAMETER: THE ADDRESS OF THE
         * FIRST BYTE THAT STARTS AT OR BEHIND THE COMPONENT (a byte that is not the
         * component's)
         *
         * Rule: the address goes the way the address of any component of a record
         *   does (the register GIREG gives, then X LADDR place, then X =: B.t and
         *   IND(B.t) in the call), with the place R.K where K is the offset of the
         *   pack word plus ceil(s / 8), s the bit number of the component's first bit
         *   counted from the TOP of the pack word (32 - lowest bit - width). The
         *   register is the size of the component's type (BY, H or W).
         * Evidence: tests/oracle/be PKM10, 31 BOOLEAN components at s = 0 to 30:
         *   s 0 gives R.0B, s 1 to 8 R.1B, s 9 to 16 R.2B, s 17 to 24 R.3B, s 25 to
         *   30 R.4B; PKM11, widths 2 3 5 6 9 7 at s 0 2 5 10 16 25: R.0B R.1B R.1B
         *   R.2B R.2B R.4B; PKM01 to PKM08 for a record of the module, in the frame,
         *   behind a pointer (BY3 LADDR W1.1B) and in an element (W4 := 4B; BY RLADDR
         *   va(W4); BY3 LADDR R.1B).
         * A REAL-COMPILER FAULT, copied (docs/real-compiler-faults.md 2.23): the
         *   monitor reads the byte at that address, which is not where the bits are.
         * An element whose index is worked out (probes PKM12 n + 1, PKM13 n): the same
         *   address, the index register is taken first. A row of bits (BITELEM) is
         *   refused in the front end.
         */
        ir_expr pw = *x->a;
        char sa[96];
        int top = 32 - (int)x->value - (int)x->lo;
        pw.value += (top + 7) / 8;
        if (pw.kind == IRX_AT && is_rladdr(pw.a) && pw.a->a->kind == IRX_ELEM &&
            pw.a->a->b->kind != IRX_CONST)
        {
            /* an index that is worked out takes its register BEFORE the one of the
             * address (probes PKM12, PKM13: W3 := n + 1; W3 * 2B; BY RLADDR va(W3);
             * BY4 LADDR R.1B); a constant index takes the address register first
             * (PKM07: W4 := 4B; BY RLADDR va(W4); BY3 LADDR R.1B) */
            asm_place(em, &pw, NULL, sa, sizeof sa);
            r = giveout(em);
        }
        else
        {
            r = giveout(em);
            rm_of(em)->busy[r] = 1;
            if (pw.kind == IRX_VAR)
            {
                base_record(em, pw.var);
                snprintf(sa, sizeof sa, "r.%" PRId64, (int64_t)pw.value);
            }
            else
            {
                asm_place(em, &pw, NULL, sa, sizeof sa);
            }
            rm_of(em)->busy[r] = 0;
        }
        out(em, "        %s laddr %s\n", regname((int)x->size, r, rn, sizeof rn), sa);
        t = temp_take(em, 4);
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
        rm_of(em)->ent[r].kind = WH_NONE;
        rm_of(em)->ent[r].val = NULL;
        rm_of(em)->stamp[r] = em->pos;
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else
    {
        done = 0;
    }
    return done;
}

/* std_arg: a component of a record, or an operand that stands in the instruction. */
static int std_arg_comp(emitter *em, const ir_arg *a, char *src, size_t cap)
{
    const ir_expr *x = a->e;
    char rn[16];
    int t;
    int r;
    int done = 1;

    if ((x->kind == IRX_VAR && x->shape == 1) || (x->kind == IRX_AT && x->shape == 1))
    {
        /* a component of a record (of the module: R := address of the record,
         * remembered; of a record parameter: R := the address word): its ADDRESS is
         * taken into the register GIREG gives, W2 LADDR R.4B, and goes into a word
         * (BE29 lines 40 and 42) */
        char sa[96];
        r = giveout(em);
        rm_of(em)->busy[r] = 1;
        if (x->kind == IRX_VAR)
        {
            base_record(em, x->var);
            snprintf(sa, sizeof sa, "r.%" PRId64, (int64_t)x->value);
        }
        else
        {
            asm_place(em, x, NULL, sa, sizeof sa);
        }
        rm_of(em)->busy[r] = 0;
        out(em, "        %s laddr %s\n", regname((int)x->size, r, rn, sizeof rn), sa);
        t = temp_take(em, 4);
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
        rm_of(em)->ent[r].kind = WH_NONE;
        rm_of(em)->ent[r].val = NULL;
        rm_of(em)->stamp[r] = em->pos;
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else if (is_operand(x, x->real ? (int)x->size : (int)a->size))
    {
        operand(x, src, cap);
    }
    else
    {
        done = 0;
    }
    return done;
}

/* std_arg: an element whose address is taken into a word. */
static int std_arg_elem(emitter *em, const ir_arg *a, char *src, size_t cap)
{
    const ir_expr *x = a->e;
    char rn[16];
    int t;
    int r;
    value v;
    int done = 1;

    if ((x->kind == IRX_ELEM || x->kind == IRX_AT) && x->size == a->size)
    {
        ir_expr ad;
        memset(&ad, 0, sizeof ad);
        ad.kind = IRX_ADDR;
        ad.size = 4;
        ad.a = (ir_expr *)x;
        if (x->kind == IRX_ELEM && (x->b->kind == IRX_CONST || is_place(x->b)) &&
            x->a->kind != IRX_AT)
        {
            /*
             * THE REGISTER OF THE ADDRESS IS GIVEN OUT BEFORE THE INDEX IS LOADED
             *
             * Rule: for the address of an element that becomes a STANDARD parameter
             *   the register GIREG gives for the address comes first, and the index
             *   is loaded into the next one: W3 := 2B; W2 LADDR ia(W3).
             * Why / evidence: tests/oracle/be BE24 lines 41 and 43 (the real
             *   compiler) - the index in W3, the address in W2 after a call had
             *   stamped W1.
             * Limit: an index that is a constant or a data-element, an array of the
             *   module, a local or a descriptor. Whether the same order holds for
             *   the address of an element in any other place was not measured; the
             *   address of an element as the value of RETURN has the index in the
             *   wanted register itself (probe CO01).
             */
            char sa[96];
            value iv;
            int q;
            r = giveout(em);
            rm_of(em)->busy[r] = 1;
            eval(em, x->b, &iv);
            q = load_value(em, &iv, 0);
            rm_of(em)->busy[r] = 0;
            if (x->a->kind == IRX_DESC)
            {
                snprintf(sa, sizeof sa, "ind(b.%" PRId64 ")", (int64_t)x->a->value);
            }
            else if (x->a->kind == IRX_LOCAL)
            {
                snprintf(sa, sizeof sa, "b.%" PRId64, (int64_t)x->a->value);
            }
            else
            {
                sym_text(x->a, sa, sizeof sa);
            }
            out(em, "        %s laddr %s(r%d)\n", regname((int)x->size, r, rn, sizeof rn), sa,
                q - E_W1 + 1);
            consume(em, &iv);
            memset(&v, 0, sizeof v);
            take(em, &v, r, 4);
            rm_of(em)->zext[r] = 4;
        }
        else
        {
            eval(em, &ad, &v);
            r = load_value(em, &v, 0);
        }
        t = temp_take(em, 4);
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t);
        consume(em, &v);
        snprintf(src, cap, "ind(b.%d)", t);
    }
    else
    {
        done = 0;
    }
    return done;
}

/* std_arg: a value that is worked out. */
static void std_arg_value(emitter *em, const ir_arg *a, char *src, size_t cap, value *defer)
{
    const ir_expr *x = a->e;
    char rn[16];
    int t;
    int r;
    value v;

    if (defer)
    {
        /*
         * A VALUE THAT IS WORKED OUT STAYS IN ITS REGISTER UNTIL THE CALL
         *
         * Rule: the value of a parameter that needs code is not stored into its word at
         *   once; it stays a part result in its register while the next parameters are
         *   put together, and the call saves it (W1 =: B.30B) when it writes the CALL -
         *   so the word of a parameter behind it that was made at once (the address of
         *   an element: W3 LADDR ..; W3 =: B.24B) comes FIRST in the frame.
         * Why / evidence: PLANC-500 G, probe tests/oracle/be OE01 line 31,
         *   "st(dbl(k) + 1, ia(k * 2))": the address of ia(k * 2) goes to B.24B, the
         *   sum is saved at the CALL in B.30B.
         * Limit: the register may be taken by a later parameter's code first: then it
         *   is saved at that moment, as any part result is (giveout).
         */
        eval(em, x, defer);
        r = load_value(em, defer, 0);
        if (defer->size > (int)a->size && a->size < 4)
        {
            make_clean(em, r, (int)a->size);
            defer->size = (int)a->size;
        }
        src[0] = 0; /* the operand text is made behind the CALL's saves */
    }
    else
    {
        const int asz = x->real ? (int)x->size : (int)a->size; /* a REAL value: its own size */
        eval(em, x, &v);
        r = load_value(em, &v, 0);
        if (v.size > (int)a->size && a->size < 4)
        {
            make_clean(em, r, (int)a->size);
        }
        t = temp_take(em, asz);
        out(em, "        %s =: b.%d\n", regname(asz, r, rn, sizeof rn), t);
        consume(em, &v);
        snprintf(src, cap, "b.%d", t);
    }
}

static void std_arg(emitter *em, const ir_arg *a, char *src, size_t cap, value *defer, int *dtemp)
{
    if (std_arg_addr(em, a, src, cap, dtemp))
    {
        return;
    }
    if (std_arg_bits(em, a, src, cap))
    {
        return;
    }
    if (std_arg_comp(em, a, src, cap))
    {
        return;
    }
    if (std_arg_elem(em, a, src, cap))
    {
        return;
    }
    std_arg_value(em, a, src, cap, defer);
}

static void val_std_call(emitter *em, const ir_expr *e, value *res)
{
    const ir_routine *callee = e->callee;
    char ops[64 * 40];
    char src[96];
    char arg[64][96];
    value dv[64];
    int wait[64];
    int dt[64];
    size_t used = 0;
    int i;
    /* a REFERENCE call inside the value of a parameter: FREES is moved up around it as
     * around an ordinary call (call_start; probe tests/oracle/be AQ02 line 16). wrap_expr
     * lets only a REFERENCE call through, so for STANDARD this stays 0. */
    const int64_t up = callee->reference ? rm_of(em)->frees_up : 0;
    int words = e->nargs; /* addresses in the CALL: three for a REFERENCE array (AQ05) */
    ops[0] = 0;
    rm_of(em)->frees_up = 0;
    if (up)
    {
        out(em, "        w add2 b.8,$%" PRId64 "\n", up);
        forget(rm_of(em), E_R);
    }
    for (i = 0; i < e->nargs; i++)
    {
        dt[i] = 0;
        if (e->args[i].mode == IRA_DESC)
        {
            /* an INTEGER ARRAY of a REFERENCE routine: the three words of its descriptor
             * in this frame and three addresses in the CALL (probe tests/oracle/be AQ05
             * line 22: W1 := address; W1 =: B.24B; W SET1 B.30B; W MOVE 3B,B.34B;
             * CALL sum,3B,IND(B.24B),IND(B.30B),IND(B.34B)).
             * THE THREE WORDS ARE NEVER GIVEN BACK in this routine: every such argument
             * takes three new words, also in a later statement (AQ08: B.24B, B.40B, B.60B,
             * B.74B, B.110B for five arrays in four statements, while a one-word
             * temporary between them, B.54B, is used again). So no desc_free for them. */
            int t = desc_hold(em);
            rm_of(em)->in_frame = 1;
            array_param_addr(em, e->args[i].e, (uint64_t)t);
            rm_of(em)->in_frame = 0;
            snprintf(arg[i], sizeof arg[i], "ind(b.%d),ind(b.%d),ind(b.%d)", t, t + 4, t + 8);
            wait[i] = 0;
            words += 2;
            continue;
        }
        std_arg(em, &e->args[i], arg[i], sizeof arg[i], &dv[i], &dt[i]);
        wait[i] = arg[i][0] == 0; /* a value that waits in its register (std_arg) */
    }
    call_clobber(em); /* ... is saved here, into the next free word */
    if (e->a)
    {
        /* the in-value of a REFERENCE routine (std_call_plain: a constant or a data-element)
         * goes into W1 behind the parameters, just before the CALL (probe tests/oracle/be
         * AQ03 line 16, "w addin(3)": W MOVE 3B,B.24B; W1 := w; CALL addin,1B,B.24B) */
        value iv;
        eval(em, e->a, &iv);
        load_value(em, &iv, E_W1);
        consume(em, &iv);
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (wait[i])
        {
            snprintf(arg[i], sizeof arg[i], "%s", dv[i].text);
        }
        used += (size_t)snprintf(ops + used, sizeof ops - used, ",%s", arg[i]);
    }
    if (callee->outer)
    {
        /* a REFERENCE routine inside this one: CALL to its ENTD (probe tests/oracle/be AQ07
         * line 12, CALL #PCLC-27B,1B,B.50B to the ENTD at 36B), as val_call calls a
         * routine inside a routine */
        snprintf(src, sizeof src, "L%d", em->label_base + callee->sub_label);
    }
    else
    {
        routine_name(em, callee, src, sizeof src);
    }
    out(em, "        call %s,$%d%s\n", src, words, ops);
    call_done(em);
    if (callee->reference && !callee->no_kret)
    {
        /* (STANDARD REFERENCE: none, probes exp/QG17, QG18: CALL f,1B,B.24B; W1 =: n)
         * a REFERENCE routine: IF K RET after the call, as after an ordinary call (probe
         * tests/oracle/be AQ02 line 16: CALL byref,1B,w; IF K RET) */
        after_call(em, e->handler, e->leave_slot);
    }
    if (up)
    { /* FREES back, as in call_finish */
        out(em, "        w add2 b.8,$-%" PRId64 "\n", up);
        forget(rm_of(em), E_R);
        rm_of(em)->frees_up = up;
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (dt[i])
        {
            desc_free(em, dt[i]); /* the three words of an array argument */
        }
    }
    /* the words of the parameters stay taken to the end of the statement (the next
     * statement frees every taken mark, statement_begin): "p(sf(sf(3)))" needs two,
     * B.24B for the 3 and B.30B for the value of the inner call (BE24 line 43) */
    /* the routine may write through any address it was given: no register holds
     * anything now (call_clobber saved or forgot W1 to W4, call_done R and the
     * entries 0 and 1) */
    if (res && callee->out_size)
    {
        take(em, res, REGFIRST(callee->out_real), (int)callee->out_size);
    }
}

/* Can val_mon_call write this MONITOR_CALL? The number a constant or a data-element;
 * each parameter as for a STANDARD routine, or an array whose descriptor array_param
 * writes (BE29). */
static int mon_call_plain(const ir_expr *e)
{
    int i;
    if (!e->a)
    {
        return e->nargs == 0; /* the bare name: CALL #MON_P,0B (STJ29) */
    }
    if (e->nargs > 64 ||
        !(e->a->kind == IRX_CONST || is_operand(e->a, 4) ||
          (e->a->kind == IRX_BITFIELD && plain_expr(e->a))))
    {
        return 0;
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_DESC)
        {
            const ir_expr *x = a->e;
            if (!(x->kind == IRX_ADDR_STR || x->kind == IRX_DESC ||
                  (x->kind == IRX_ADDR_ARR && (x->a->kind == IRX_VAR || x->a->kind == IRX_LOCAL))))
            {
                return 0;
            }
        }
        else if (!std_arg_plain(a))
        {
            return 0;
        }
    }
    return 1;
}

/* The operand of the MONITOR_CALL number: a constant goes into a word of the frame, a
 * component of some bits through its address, anything else is the operand itself. */
static void mon_call_number(emitter *em, const ir_expr *e, char *src, size_t src_cap)
{
    int t;

    if (e->a->kind == IRX_CONST)
    {
        t = temp_take(em, 4);
        out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)e->a->value, t);
        snprintf(src, src_cap, "b.%d", t);
    }
    else if (e->a->kind == IRX_BITFIELD)
    {
        /* a component of some bits as the NUMBER: its address goes into the first word of
         * the block (B.24B) and the call passes IND(B.24B), the way a parameter of this
         * kind goes (probe PKM09: BY2 LADDR R.1B; W2 =: B.24B; .. CALL #MON_P,3B,IND(B.24B),..) */
        ir_arg na;
        value nv;
        memset(&na, 0, sizeof na);
        na.mode = IRA_REF;
        na.e = e->a;
        na.size = e->a->size;
        std_arg(em, &na, src, src_cap, &nv, NULL);
    }
    else
    {
        operand(e->a, src, src_cap);
    }
}

/* The three words of an array parameter of a MONITOR_CALL: new words of the frame. Returns
 * the offset of the first one. */
static int mon_call_array_arg(emitter *em, const ir_arg *a)
{
    int t;

    struct regmem *rm = rm_of(em);
    /* The three words of an array of MONITOR_CALL are NEW words of the frame at
             * every array and are never used again in the routine (BE29, "never": B.64B,
             * B.104B, B.120B, B.134B for four arrays; ENTS 104 against our 68 when they
             * were given back after the call). The single words of the other parameters
             * are given back as before. Marked 3, like a hidden word of the front end. */
    {
        int k = temp_new(em, 12, 3);
        t = (int)em->temp_base + (int)em->slot_at[k];
    }
    rm->in_frame = 1;
    array_param(em, a->e, (uint64_t)t);
    rm->in_frame = 0;
    return t;
}

/* The value of one parameter of a MONITOR_CALL, written as for a STANDARD routine. */
static void mon_call_value_arg(emitter *em, const ir_arg *a, int i, char *src, size_t src_cap,
                               value *dv_i)
{
    struct regmem *rm = rm_of(em);
    rm->frees_up = 0;
    if (a->e->kind != IRX_CONST && !is_place(a->e) && !plain_expr(a->e) && wrap_expr(a->e))
    {
        rm->frees_up = 20 + (4 * (int64_t)(i + 1));
    }
    /*
             * A VALUE THAT IS WORKED OUT STAYS IN ITS REGISTER UNTIL THE CALL
             *
             * Rule: as for a STANDARD call (std_arg, `defer`): the value of a parameter that
             *   needs code is not stored into its word at once; the CALL saves it into the
             *   next free word (call_clobber) - the CALL of the inner routine when there is
             *   one, else the CALL of #MON_P.
             * Evidence: tests/oracle/be OE03 "last", "MONITOR_CALL(267B, dev, ch + 1, g,
             *   dbl(n))": W1 := ch; W1 + 1B; then the ADD2, R := B.10B, the in-value of dbl,
             *   and the sum is saved by the CALL of dbl (W1 =: B.34B) - not in front of the
             *   ADD2. OE02 line 19 ("ch + 1" alone: W2 =: B.34B in front of the CALL) is
             *   the same rule.
             */
    std_arg(em, a, src, src_cap, dv_i, NULL);
    rm->frees_up = 0;
}

/*
 * MONITOR_CALL (CP 3.5 for the parameters, probe BE29)
 *
 *     W MOVE number,B.x                 a constant number goes into a word of the frame
 *     BY BMOVE descriptor,B.y,14B       for every array: its three words
 *     CALL #MON_P,count,B.x,operands    the number first, then one address per operand;
 *                                       an array is IND(B.y),IND(B.y+4),IND(B.y+10B)
 *     IF K RET                          or what stands there after any call
 * The parameters are written like those of a STANDARD routine (std_arg).
 * Evidence: tests/oracle/be BE29 and the chat client.
 */
static void val_mon_call(emitter *em, const ir_expr *e)
{
    char ops[64 * 60];
    char src[96];
    char piece[64][200];
    value dv[64];
    int wait[64];
    size_t used = 0;
    int i;
    int t;
    int count = 0;
    /* The operand list starts empty. The bare name (no number, no parameter) adds
     * nothing to it, and the list was then written unset: "call ndlib_MON_P,$0" followed by
     * whatever bytes were on the stack - jumps.c refused the line on one run and read past
     * the buffer into a crash on another (Windows CI, the unit test, run 50643226312). */
    ops[0] = '\0';
    if (e->a)
    {
        /* no number at all for the bare name: CALL #MON_P,0B (lower.c monitor_call_expr) */
        mon_call_number(em, e, src, sizeof src);
        used += (size_t)snprintf(ops + used, sizeof ops - used, ",%s", src);
        count = 1;
    }
    for (i = 0; i < e->nargs && i < 64; i++)
    {
        const ir_arg *a = &e->args[i];
        wait[i] = 0;
        piece[i][0] = 0;
        if (a->mode == IRA_DESC)
        {
            t = mon_call_array_arg(em, a);
            snprintf(piece[i], sizeof piece[i], ",ind(b.%d),ind(b.%d),ind(b.%d)", t, t + 4, t + 8);
            count += 3;
        }
        else
        {
            /*
             * A CALL INSIDE THE VALUE OF A MONITOR_CALL PARAMETER: FREES IS MOVED UP AROUND IT
             *
             * Rule: the same pair as for the value of a parameter of an ordinary call
             *       W ADD2 B.10B,offset .. the inner call .. W ADD2 B.10B,-offset
             *   with the offset of the slot the parameter has in the block of the CALL of
             *   #MON_P: the number of the monitor call is the slot at 24B, the first
             *   parameter's slot is 30B, and every parameter - also one that is passed as
             *   an address and has no word of its own - is the next four bytes: the j-th
             *   parameter is 24B + 4 * j (octal). The number of the monitor call is stored
             *   FIRST, so even the first parameter has something to step over (an ordinary
             *   call has none for the first parameter it stores).
             * Why: PLANC-500 G writes that. It is a plain NUMBER, not a word of the frame
             *   (the round fourteen note that called it "a frame word known only after
             *   frame_rewrite" was a misreading of the single probe OE02, where the
             *   offset 34B and the pool word B.34B are the same number by chance).
             * Evidence: tests/oracle/be OE02 line 20 (call as the 2nd parameter: 34B) and
             *   OE03 - "dbl(n), dev" 30B (first parameter), "dev, ia(k + 1), dbl(n)" 40B,
             *   "dev, ch + 1, g, dbl(n)" 44B (the 4th parameter although only two of the
             *   parameters have a word), "dev, dbl(n) + dbl(n + 1)" 34B twice (each call has
             *   its pair), "dev, dbl(dbl(n))" 34B once (the outer call has none: nothing
             *   is stored in front of it).
             * An ARRAY parameter (three words in the block) counts as ONE parameter in
             *   this number, like a single word: tests/oracle/be OE04 (card T7) -
             *   "ia, dbl(n)" 34B, "dev, ia, dbl(n)" 40B, "ia, msg, dbl(n)" 40B (two
             *   arrays, six words, and still the 3rd parameter), "ia, dev, dbl(n)" 40B,
             *   "dbl(n), ia" 30B. The three words of the array are copied (BY BMOVE) in
             *   front of the ADD2 when the array stands in front of the call, behind the
             *   second ADD2 when it stands behind.
             * Limit: only the values wrap_expr takes (the forms TS04 shows) are written
             *   this way; another value with a call stays as before.
             */
            mon_call_value_arg(em, a, i, src, sizeof src, &dv[i]);
            wait[i] = src[0] == 0;
            snprintf(piece[i], sizeof piece[i], ",%s", src);
            count++;
        }
    }
    call_clobber(em); /* a value that waits in a register is saved here */
    for (i = 0; i < e->nargs && i < 64; i++)
    {
        if (wait[i])
        {
            snprintf(piece[i], sizeof piece[i], ",%s", dv[i].text);
        }
        used += (size_t)snprintf(ops + used, sizeof ops - used, "%s", piece[i]);
    }
    out(em, "        call ndlib_MON_P,$%d%s\n", count, ops);
    call_done(em);
    after_call(em, e->handler, e->leave_slot);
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
/*
 * INPUT(device, format, place) - BUGS.md T1. The same block as OUTPUT without the value:
 *     R := B.10B; device -> R.24B; BY BMOVE format descriptor,R.30B,14B;
 *     a text: its descriptor -> R.44B, as for OUTPUT;   CALL #INI4 / #INBY; IF K RET
 *     a number: R := B.10B; W MOVE R.44B,place   - the copy back of a WRITE parameter
 * Evidence: tests/oracle/be IN01 lines 12 to 16 (an element: W2 := 2B; R := B.10B;
 *   W MOVE R.44B,a(W2)), IN02 lines 9 and 10 (a BYTES of the frame: W2 LADDR B.40B;
 *   W2 =: R.44B; W STZ R.50B; W MOVE 3B,R.54B). Written by val_output.
 */
static int val_output(emitter *em, const ir_stmt *s)
{
    int is_input =
        s->kind == IRS_INPUT_INT || s->kind == IRS_INPUT_TEXT || s->kind == IRS_INPUT_REAL;
    int is_text = s->kind == IRS_OUTPUT_TEXT || s->kind == IRS_INPUT_TEXT;
    int dev_early = !plain_expr(s->e);
    /* a value whose calls can be written with FREES moved up around them is worked out
     * in its turn, behind the format (val_call, "a call inside the value of a
     * parameter"; tests/oracle/be TS04 line 54, BE01 line 46: W ADD2 B.10B,44B) */
    int val_early = !is_input && !is_text && !plain_expr(s->e2) && !wrap_expr(s->e2);
    value dev;
    value val;

    if (is_input && !is_text && !plain_expr(s->e2))
    {
        return 0; /* a place whose address needs a call: not measured */
    }
    /* (a part of an array as the text is built where its turn comes, like the part of
     * an array that is a parameter - array_param; tests/oracle/be BE23 line 41,
     * "OUTPUT(1,'A',tx(2:5))": R := B.10B; W SET1 R.24B; BY BMOVE format,R.30B,14B;
     * W MOVE 5B,B.34B; W MOVE 2B,B.30B; W2 := address; W2 =: B.24B;
     * BY BMOVE B.24B,R.44B,14B) */
    if (is_text &&
        !(s->e2 && (s->e2->kind == IRX_ADDR_STR || s->e2->kind == IRX_DESC || comp_array(s->e2) ||
                    (s->e2->kind == IRX_ADDR_ARR &&
                     (s->e2->a->kind == IRX_VAR || s->e2->a->kind == IRX_LOCAL)) ||
                    (s->e2->kind == IRX_SUB_ARR && plain_expr(s->e2->b) && plain_expr(s->e2->c)))))
    {
        return 0;
    }
    if (dev_early)
    {
        eval(em, s->e, &dev);
    }
    if (val_early)
    {
        eval(em, s->e2, &val);
    }
    if (!dev_early)
    {
        eval(em, s->e, &dev);
    }
    param_store(em, &dev, 4, 20);
    load_frees(em);
    out(em, "        by bmove vd_%d,r.24,$12\n", string_descriptor(em, s->format));
    if (is_text &&
        (s->e2->kind == IRX_SUB_ARR || comp_array(s->e2) ||
         (s->e2->kind == IRX_ADDR_ARR &&
          (s->e2->a->kind == IRX_LOCAL || (s->e2->a->kind == IRX_VAR && s->e2->lo != 0)))))
    {
        /* a whole BYTES of the module whose lowest index is not 0 has no descriptor in
         * the data area here either: Wn := address for index 0; Wn =: R.44B; lowest ->
         * R.50B; highest -> R.54B, as for a parameter (array_param). Probes
         * tests/oracle/be TM01 line 66, "OUTPUT(1,'A4',t4)" with t4(1:4): W2 := address;
         * W2 =: R.44B; W SET1 R.50B; W MOVE 4B,R.54B; BE14 lines 54, 56 and 37. */
        array_param(em, s->e2, 36);
    }
    else if (is_text)
    {
        load_frees(em);
        gen_descriptor(em, s->e2, "r", 36);
    }
    else if (!is_input)
    {
        if (!val_early)
        {
            rm_of(em)->frees_up = plain_expr(s->e2) ? 0 : 36;
            eval(em, s->e2, &val);
            rm_of(em)->frees_up = 0;
        }
        /* a REAL8 value (behind $REAL-PRECISION 8 or more, RD56): D MOVE d,R.44B:S */
        param_store(em, &val, s->wide_real ? 8 : 4, 36);
    }
    call_clobber(em);
    out(em, "        call ndlib_%s,$0\n",
        s->kind == IRS_INPUT_INT     ? "INI4"
        : s->kind == IRS_INPUT_REAL  ? "INRE"
        : s->kind == IRS_INPUT_TEXT  ? "INBY"
        : is_text                    ? "UTBY"
        : s->kind == IRS_OUTPUT_BOOL ? "UTBO"
        : s->kind == IRS_OUTPUT_REAL ? "UTRE"
                                     : "UTI4");
    call_done(em);
    after_call(em, s->handler, s->leave_slot);
    if (s->kind == IRS_INPUT_INT || s->kind == IRS_INPUT_REAL)
    {
        /* the number read, from R.44B; behind $REAL-PRECISION 8 or more a REAL8 comes back
         * whole: D MOVE R.44B,place (RD74) */
        copy_back_slot(em, s->e2, 36, s->wide_real ? 8 : 4, 0);
    }
    return 1;
}

/* ---- conditions ------------------------------------------------------------------------ */

/* The LEFT operand of a compare has been used. A part result loses its register AND the
 * stamp of that register (GENRLOP 08018D09), so the register is the first to be given out
 * again: probe RM09 lines 17 to 20 - four compares in a row each convert into W2
 * (BY WCONV b1,W2; W TEST W2). (Until round five this was called for the right operand
 * too, with 08018D2E as its reason; that place is never reached for a part result - see
 * "the right operand of a compare keeps the stamp of its register" in val_jump.) */
static void compared(emitter *em, value *v)
{
    struct regmem *rm = rm_of(em);
    if (v->kind == V_REG && rm->ent[v->reg].kind == WH_VALUE && rm->ent[v->reg].val == v)
    {
        forget(rm, v->reg);
    }
    else
    {
        consume(em, v);
    }
}

/* What the parts of the compare in val_jump share. */
typedef struct
{
    value a;
    value b;
    int size;
    int want_stz;
    int b_done;
    int real; /* the operands are 32-bit REALs: F COMP / F COMP2 */
} rel_state;

/* val_jump: the left operand of a compare is worked out and loaded. */
static void rel_left(emitter *em, const ir_expr *e, rel_state *rs)
{
    struct regmem *rm = rm_of(em);
    int r;

    rs->size = e->a->kind == IRX_CONST ? (int)e->b->size : (int)e->a->size;
    rs->b_done = 0;
    rs->real = e->a->real;
    rs->want_stz = rm->want_stz;
    rm->want_stz = 0; /* (a relation inside an operand asks for itself) */
    val_operand(em, e->a, rs->size, &rs->a);
    if (rs->want_stz && ((plain_expr(e->b) && !rel_operation(e->b)) ||
                         (rs->size == 4 && e->b->kind == IRX_CONST && e->b->value == 0)))
    {
        rm->stz_temp = temp_take(em, 4); /* eval, "A RELATION AS A VALUE" */
        out(em, "        w stz b.%d\n", rm->stz_temp);
        rs->want_stz = 0;
    }
    if (rs->a.kind == V_MEM && packed_is(rs->a.place) && packed_is(e->b))
    {
        /* two places packed by bits: the index of the right one, when it is an
     * operation, is worked out BEFORE the left one is read (tests/oracle/be PKV33
     * line 22: W2 := i; W2 * 2B; W4 := 4B; BY RLADDR va(W4); W3 GETBF ..;
     * BY RLADDR va(W2); W1 GETBF ..; BY3 COMP BY1) */
        val_operand(em, e->b, rs->size, &rs->b);
        rs->b_done = 1;
    }
    if (rs->a.kind == V_MEM && rs->a.place &&
        ((rs->a.place->kind == IRX_AT && rs->a.place->shape != 1) || packed_is(rs->a.place)))
    {
        /* (packed.inc: a place packed by bits on the left is read first too -
     * tests/oracle/be PKR06 1136B: W2 GETBF ..; BY2 COMP 5B) */
        int from = rs->a.size;
        rm->pk_value_first = 1; /* the left side of a compare: as the left operand of an
                             * operator (val_binary; tests/oracle/be PKV38 line 22) */
        r = load_value(em, &rs->a, 0);
        rm->pk_value_first = 0;
        take(em, &rs->a, r, from);
    }
}

/* val_jump: the compare of two operands that stand as storage or in registers. */
static void rel_compare(emitter *em, const ir_expr *e, rel_state *rs)
{
    struct regmem *rm = rm_of(em);
    char sa[96];
    char sb[96];
    char rn[16];
    int r;
    int la;

    if (!rs->b_done)
    {
        val_operand(em, e->b, rs->size, &rs->b);
    }
    if (rs->want_stz)
    {
        rm->stz_temp = temp_take(em, 4);
        out(em, "        w stz b.%d\n", rm->stz_temp);
    }
    la = rs->a.kind == V_REG                 ? rs->a.reg
         : rs->a.kind == V_MEM && rs->a.leaf ? find_elem(rm, rs->a.leaf)
                                             : 0;
    if (la && rs->a.kind == V_MEM)
    {
        fact_read(em, rs->a.leaf, la); /* compared as the register holds it */
    }
    if (la)
    {
        if (rs->a.kind == V_REG)
        {
            rm->stamp[la] = em->pos;
        }
        rm->busy[la] = 1;
        src_text(em, &rs->b, sb, sizeof sb);
        rm->busy[la] = 0;
        out(em, "        %s comp %s\n", regname(rs->size, la, rn, sizeof rn), sb);
    }
    else
    {
        if (rs->b.kind == V_MEM && !in_register(em, &rs->b) &&
            ((rs->a.kind == V_MEM && rs->a.based && rs->b.based) ||
             (rs->b.place && rs->b.place->kind == IRX_AT && rs->b.place->shape != 1) ||
             (rs->b.place && rs->b.place->kind == IRX_ELEM &&
              (!simple_elem(rs->b.place, 0) || (rs->a.place && rs->a.place->kind == IRX_ELEM))) ||
             (rs->a.place && rs->a.place->kind == IRX_ELEM && !simple_elem(rs->a.place, 0))))
        {
            int from = rs->b.size;
            r = load_value(em, &rs->b, 0);
            take(em, &rs->b, r, from);
        }
        /*
         * THE RIGHT OPERAND OF X COMP2 IS SET UP FIRST
         *
         * Rule: when both operands stand as storage, the register the RIGHT one
         *   needs (the index of an element, R for a component) is loaded before
         *   the one the left operand needs.
         * Why: PLANC-500 G - the same order as for a MOVE, where the destination
         *   (the second operand of the tree node) is set up before the source
         *   (0801C38A-0801C3FD; the compare goes through the same test routine,
         *   0801C234, called at 08018CAF). Not read further than that.
         * Evidence: tests/oracle/be CP01 line 68 "IF ia(i) < r1.f2": R := r1;
         *   W2 := i; W COMP2 ia(W2),R.4B; line 69 "IF r1.f2 < ia(i)": W2 := i;
         *   R := r1; W COMP2 R.4B,ia(W2). Until round five ours set up the left
         *   operand first.
         * Limit: only the order of two loads; nothing a program computes.
         */
        src_text(em, &rs->b, sb, sizeof sb);
        src_text(em, &rs->a, sa, sizeof sa);
        out(em, "        %s comp2 %s,%s\n", tyr(rs->size, rs->real), sa, sb);
    }
    compared(em, &rs->a);
    /*
     * THE RIGHT OPERAND OF A COMPARE KEEPS THE STAMP OF ITS REGISTER
     *
     * Rule: a part result that stood as the RIGHT operand of a compare gives its
     *   register back (the entry is cleared) but the register keeps its stamp, so
     *   it is not the first to be given out again. The left operand loses entry
     *   and stamp (compared).
     * Why: PLANC-500 G clears the left register by its number, which it kept from
     *   the load (08018CF6-08018D0F). For the right operand it asks "which
     *   register holds this node" AFTER the compare is written (0801A4E8, called
     *   at 08018D1A) - and ASSM has by then cleared the entry of a part result it
     *   wrote as a register (0801B112-0801B123: the entry only, not the stamp),
     *   so the answer is "none" and the two clears at 08018D2E / 08018D34 are
     *   never reached for it. Read in nd500/planc-500-g00.asm.
     * Evidence: tests/oracle/be RM11 line 13 - "IF a - b < c + 1 THEN" is
     *   W1 := a; W1 - b; W2 := c; W2 + 1B; W1 COMP W2, and the value of the next
     *   statement goes to W1 and its index to W3 (W2 is the newest stamp). Until
     *   round five ours cleared the stamp of W2 too and took W2 for the index
     *   (the chat server at 6411B, and 30 more places there).
     * Limit: none for what a program computes - only which register is given out.
     */
    consume(em, &rs->b);
}

/* val_jump: a BOOLEAN value: W TEST and IF = GO / IF >< GO. */
static void val_jump_bool(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                          int when)
{
    value a;
    char sa[96];
    int r;

    eval(em, e, &a);
    if (a.kind == V_MEM && a.size == 4)
    {
        out(em, "        w test %s\n", src_text(em, &a, sa, sizeof sa));
    }
    else
    {
        r = load_value(em, &a, 0);
        out(em, "        w test r%d\n", r - E_W1 + 1);
    }
    /* A BOOLEAN part result that was tested loses its register AND the stamp of that
     * register, as the left operand of any compare does (compared, above): the next new
     * value goes to that register again. Measured, probe tests/oracle/be RM14 - "IF ok(a)
     * THEN c + 1 =: d" is CALL; IF K RET; W TEST W1; IF = GO; W1 := c; W1 + 1B (lines
     * 17, 22 and 28: in the THEN part, in the ELSE part and behind NOT); the chat client
     * at 13722B. Until round six only the entry was cleared here and the value went to
     * W2. Which routine of the real compiler writes this test was not read - the rule
     * rests on the probe. It only picks a register. */
    compared(em, &a);
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
    jump_note(em, ls);
}

/*
 * WHICH COMPARE (GENRLOP 08018891-08018CF8, read; probes RM09, GEN14, PT02)
 *
 * - the right operand is the constant 0, in a word: W TEST left, for all six
 *   relations (08018C2E-08018C7E; RM09 lines 14 to 16: "a >= 0" is W TEST a,
 *   IF < GO). The left operand is written as the register that holds it
 *   (W TEST W1);
 * - else the left operand is in a register - a part result, or a data-element a
 *   register holds: Xn COMP right (08018C87; RM09 line 10: W1 COMP c). IND(p) on
 *   the left is loaded first (08018AA9: every kind but a leaf and an element);
 * - else X COMP2 left,right; the right operand as the register that holds it
 *   (RM09 line 12: W COMP2 c,W2). The right one is loaded first when the two
 *   cannot both stand as storage (08018CBF, the test routine 0801C234).
 * Limit: a narrow compare with 0 keeps COMP2 - the front end widens the left
 *   operand of a relation with 0 for the ND-500 (src/planc/fe/lower.c, relation), so a
 *   narrow one only comes from a FOR head, which is not measured. Which pairs
 *   "cannot both stand as storage" in a compare is taken from the store rule
 *   (can_move: two elements, two operands with a base, IND, an element through a
 *   descriptor); for a compare that was not measured.
 */
static void val_jump_rel(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                         int when)
{
    struct regmem *rm = rm_of(em);
    rel_state rs;
    ir_cmp c = when ? e->cmp : opposite(e->cmp);
    char sa[96];

    rel_left(em, e, &rs);
    if (rs.size == 4 && e->b->kind == IRX_CONST && e->b->value == 0 && rs.a.kind != V_CONST)
    {
        if (rs.a.kind == V_REG)
        {
            rm->stamp[rs.a.reg] = em->pos;
        }
        out(em, "        w test %s\n", src_text(em, &rs.a, sa, sizeof sa));
        compared(em, &rs.a);
    }
    else
    {
        rel_compare(em, e, &rs);
    }
    out(em, "        if %s go %s\n", jump_if(c, e->no_sign), target);
    jump_note(em, ls);
}

/*
 * BIT(word, bit) IN A JUMP (ir.h, IRX_WORDBIT)
 *
 * Rule: a constant bit is the operand itself, Wn GETBI word,bit with Wn the register
 *   GIREG gives; a bit in a data-element is loaded as a word first, and the GETBI goes
 *   to the next register with that register as its bit operand. Then IF = GO when the
 *   bit is 0 (IF >< GO for the other way round).
 * Why: PLANC-500 G writes that.
 * Evidence: tests/oracle dcl QR14 "BIT(i,3) =: b": W STZ B.24B; W1 GETBI i,3B;
 *   IF = GO; W SET1 B.24B. dcl QR11 "BIT(i,n) =: b": W STZ B.24B; W1 := n;
 *   W2 GETBI i,BY1; IF = GO; W SET1 B.24B.
 * Limit: measured as a value only (the STZ / SET1 of eval_rel_value around it); in a
 *   condition (IF BIT(i,3) THEN) the same jump is written, which was not measured. The
 *   register of the GETBI holds the bit afterwards and names nothing.
 */
static void val_jump_wordbit(emitter *em, const ir_expr *e, const char *target, int when)
{
    struct regmem *rm = rm_of(em);
    char word[96];
    char bit[32];
    value v;
    int ri = 0;
    int r;

    if (e->b->kind == IRX_CONST)
    {
        snprintf(bit, sizeof bit, "$%" PRId64, (int64_t)e->b->value);
    }
    else
    {
        eval(em, e->b, &v);
        ri = load_value(em, &v, 0);
        snprintf(bit, sizeof bit, "r%d", ri - E_W1 + 1);
        rm->busy[ri] = 1;
    }
    r = giveout(em);
    if (ri)
    {
        rm->busy[ri] = 0;
    }
    asm_place(em, e->a, NULL, word, sizeof word);
    out(em, "        w%d getbi %s,%s\n", r - E_W1 + 1, word, bit);
    rm->stamp[r] = em->pos;
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
}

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
static void val_jump(emitter *em, const ir_expr *e, const char *target, label_state *ls, int when)
{
    struct regmem *rm = rm_of(em);
    char sa[96];
    char skip[24];

    if (!e)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        if ((e->value != 0) == (when != 0))
        {
            out(em, "        go %s\n", target);
            jump_note(em, ls);
            rm->go_pos = em->pos;
        }
        return;
    case IRX_BNOT:
        if (e->a->kind == IRX_SETREL)
        {
            /* NOT in front of a relation between sets is not folded into the jump: the
             * relation is worked out as a value into its flag word, the flag is loaded,
             * inverted and tested (probe tests/oracle/dcl SQ25 line 9: W STZ B.24B; the
             * loop; W SET1 B.24B; W4 := B.24B; BI4 INV; W TEST W4; IF = GO). A NOT in
             * front of any other relation is folded (the jump is turned round). */
            break;
        }
        val_jump(em, e->a, target, ls, !when);
        return;
    case IRX_AND:
    case IRX_OR:
        if (!e->is_bool)
        {
            break;
        }
        if ((e->kind == IRX_AND) == !when)
        {
            val_jump(em, e->a, target, ls, when);
            val_jump(em, e->b, target, ls, when);
        }
        else
        {
            label_state over;
            memset(&over, 0, sizeof over);
            snprintf(skip, sizeof skip, "M%d", own_label(em));
            val_jump(em, e->a, skip, &over, !when);
            val_jump(em, e->b, target, ls, when);
            out(em, "%s:\n", skip);
            label_define(em, &over);
        }
        return;
    case IRX_BITFIELD:
    case IRX_BITELEM:
        if (packed_jump(em, e, target, when))
        { /* packed.inc: BI TEST, BYn AND mask */
            jump_note(em, ls);
            return;
        }
        break;
    case IRX_SETREL:
        setrel_code(em, e, -1, target, ls, when); /* the loop with no flag word */
        return;
    case IRX_TEXTREL:
        /*
         * TWO BYTES COMPARED AS A WHOLE IN A CONDITION ("IF s = 'hello' THEN")
         *
         * Rule: the descriptors of the two sides as for the value (val_textrel), then
         *   W1 CLR; W2 CLR; BY SCOPA left,right,0B; IF <opposite> GO target - the same
         *   opposite as the value has (>< for =, = for ><, >= for <) - with no word of the
         *   frame and no W SET1.
         * Evidence: PLANC-500 G on probe gen/GEN28 line 14, "IF s = 'hello' THEN 1 =: a",
         *   BYTES s(0:4): W1 CLR; W2 CLR; BY SCOPA (descriptor of s),(descriptor of the
         *   text),0B; IF >< GO (past the THEN part); then the THEN part. Line 13 of the same
         *   probe is the value form (W STZ B.24B first), as in val_textrel.
         * Limit: only the jump taken when the relation is FALSE (the IF ... THEN form) was
         *   measured, and only for =. A jump taken when it is TRUE (OR, a NOT around it),
         *   and >< or < in a condition, stop by name: not measured.
         */
        if (when || e->value != IRC_EQ)
        {
            limit_hit("two BYTES compared as a whole in a condition, other than = with the "
                      "jump on false (BUGS.md T8: only that is measured)");
            return;
        }
        val_textrel_to(em, e, -1, target);
        jump_note(em, ls);
        return;
    case IRX_BIT:
        /* "member IN set": BI TEST set(Wn), and IF = GO when the bit is 0 - no member
         * (CP 9.2 lines 13-15; bit_operand has the rule for the register and the
         * probes). The old code did this between two fences in register 2. */
        out(em, "        bi test %s\n", bit_operand(em, e, sa, sizeof sa));
        out(em, "        if %s go %s\n", when ? "><" : "=", target);
        jump_note(em, ls);
        return;
    case IRX_WORDBIT:
        val_jump_wordbit(em, e, target, when);
        jump_note(em, ls);
        return;
    case IRX_REL:
        val_jump_rel(em, e, target, ls, when);
        return;
    case IRX_LIST_IN:
        if (plain_expr(e->a) && plain_expr(e->b))
        {
            val_list_in(em, e, target, ls, when);
            return;
        }
        break;
    default:
        break;
    }
    val_jump_bool(em, e, target, ls, when);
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
    while (rm->ncases > 0) /* none is open at the end of a routine */
    {
        free(rm->cases[--rm->ncases].text);
    }
    label_scan(em, rt);
    memset(em->slot, 0, sizeof em->slot);
    rm->ndesc = 0;
    em->pos++; /* the entry instruction */
    if (rt->in_slot >= 0 && !rt->is_main)
    {
        ir_expr slot;
        memset(&slot, 0, sizeof slot);
        slot.kind = IRX_LOCAL;
        slot.value = rt->in_slot;
        slot.size = rt->in_size;
        slot.real = rt->in_real;
        em->pos++; /* Xn =: B.slot */
        remember(rm, REGFIRST(rt->in_real), &slot);
        rm->stamp[REGFIRST(rt->in_real)] = em->pos;
        /* the caller cut a narrow in-value: the rest of W1 is zero (val_call, "a narrow
         * in-value is cut by the caller"; probe tests/oracle/be BE06 line 17: H1 + 1750B
         * right behind BY1 =: B.24B) */
        rm->zext[E_W1] = rt->in_size;
    }
}

/* A new statement (GENSTAT 08014319): the frame temporaries of part results are free
 * again and no part result lives on; what the registers hold of data-elements, and every
 * stamp, stays. */
static void statement_begin(emitter *em, int keep_temps)
{
    struct regmem *rm = rm_of(em);
    int i;
    /* the register of the index of a FOR variable in an element lives on into the one
     * statement behind the step, the compare (asm_place, pin_want) */
    if (rm->pin_reg && rm->pin_left > 0)
    {
        rm->pin_left--;
    }
    else
    {
        rm->pin_reg = 0;
    }
    for (i = 0; i < E_COUNT; i++)
    {
        rm->busy[i] = 0;
        if (rm->ent[i].kind == WH_VALUE)
        {
            rm->ent[i].kind = WH_NONE;
            rm->ent[i].val = NULL;
        }
    }
    if (rm->pin_reg)
    {
        rm->busy[rm->pin_reg] = 1;
    }
    rm->npool = 0;
    rm->nbinner = 0;
    if (!keep_temps)
    {
        /* a word marked 3 is never given back (hidden_take in emit.c); a statement that
         * uses what a set operator made keeps the pool (ir.h, keep_temps) */
        int k;
        for (k = 0; k < TEMP_SLOTS; k++)
        {
            if (em->slot[k] != 3)
            {
                em->slot[k] = 0;
            }
        }
    }
    desc_keep(em);
}

/* "a + 1 =: a", "a - 1 =: a", "a + x =: a" on a data-element: 1 INCR, 2 DECR, 3 ADD2, else
 * 0 - the shapes of "adding into a data-element in place" in gen_effect. */
static int in_place_form(const ir_expr *e)
{
    const ir_expr *x;
    if (!(e->kind == IRX_STORE && is_place(e->b) &&
          (e->a->kind == IRX_ADD || e->a->kind == IRX_SUB || e->a->kind == IRX_MUL ||
           (e->a->kind == IRX_DIV && !e->a->no_sign)) &&
          e->a->size == e->b->size && e->a->a->kind == e->b->kind && e->a->a->var == e->b->var &&
          e->a->a->value == e->b->value && e->a->a->size == e->b->size))
    {
        return 0;
    }
    if (e->a->not_in_place) /* SUCC x =: x, PRED x =: x (ir.h, not_in_place) */
    {
        return 0;
    }
    /* A PLACE that is a component of a record is never done in place - also when the
     * record is a local and the component so a word of the frame (tests/oracle/be RC03
     * lines 29 and 33, "lr.ca + 1 =: lr.ca; lr.ca + 2 =: lr.ca": W1 := B.24B; W1 + 1B;
     * W1 =: B.24B; W2 := B.24B; W2 + 2B; W2 =: B.24B); IP02 has the same for a record of
     * the module and behind a pointer, which are no data-elements here anyway. */
    if (e->b->kind == IRX_LOCAL && e->b->shape == 1)
    {
        return 0;
    }
    x = e->a->b;
    /*
     * THE OPERAND OF AN ADD OR SUBTRACT IN PLACE MAY BE A COMPONENT OF A RECORD
     *
     * Rule: "a + r.c =: a" and "a - p.c =: a", with a a data-element and the operand a
     *   component of a record of the module or behind a pointer that is a data-element,
     *   are X ADD2 a,R.offset / X SUB2 a,R.offset (R loaded first as for any component).
     *   An operand that is an array element or IND(pointer) is NOT done in place, and a
     *   PLACE that is a component, an element or IND is not either: load, operation,
     *   store.
     * Why / evidence: PLANC-500 G, probe tests/oracle/be IP02 - routine "opnd" lines 42
     *   to 44 and 47 (R := q; W ADD2 t,R.0B - R := address of r1; W ADD2 t,R.4B -
     *   W ADD2 a,R.4B - R := gp; W SUB2 a,R.0B), lines 45, 46 and 48 (an element and
     *   IND: W1 := a; W2 := i; W1 + ia(W2); W1 =: a), routines "comp", "ptr" and "elem"
     *   (the place a component, an element, IND: never in place). BE18 line 26
     *   ("t + c.val =: t": R := c; W ADD2 t,R.0B).
     * Limit: only + and - (a component as the operand of * and / in place was not
     *   measured), and the component must have the size of the place.
     */
    if (!is_operand(x, (int)e->b->size))
    {
        if (!((e->a->kind == IRX_ADD || e->a->kind == IRX_SUB) && x->size == e->b->size &&
              x->shape == 1 && (x->kind == IRX_VAR || (x->kind == IRX_AT && ptr_is_leaf(x)))))
        {
            return 0;
        }
        return e->a->kind == IRX_ADD ? 3 : 4;
    }
    /*
     * "a - x =: a", "a * x =: a", "a / x =: a" ARE DONE IN PLACE TOO: 4 SUB2, 5 MUL2, 6 DIV2
     *
     * Rule: when the LEFT operand of -, * or / is the data-element the result goes into,
     *   and the right operand is a constant or a data-element of the same size, the one
     *   instruction X SUB2 / X MUL2 / X DIV2 place,operand is written.
     * Why / evidence: PLANC-500 G, probe tests/oracle/be IP01 - "a - 5 =: a" W SUB2 a,5B
     *   (line 20), "a - b =: a" W SUB2 a,b (22), "a * 3 =: a" W MUL2 a,3B (26),
     *   "a * b =: a" W MUL2 a,b (28), "a / 2 =: a" W DIV2 a,2B (30), "h1 - 2 =: h1"
     *   H SUB2 (39), "b1 - 3 =: b1" BY SUB2 (43), and on a local of a routine "t - 32 =:
     *   t" W SUB2 B.40B:S,40B, "t * 2 =: t" W MUL2 (lines 12 and 13). Not in place:
     *   "b - a =: a", "2 + a =: a", "b + a =: a", "a + b + 1 =: a", "a AND 255 =: a",
     *   "a OR b =: a" (lines 24, 32, 34, 36, 45, 47) - register, operation, store.
     * Limit: MUL2 and DIV2 only on a word (narrow ones are not measured); DIV2 only for
     *   the divide with sign. The instructions do what load, operation, store did (ND5,
     *   the two-operand forms); the place is forgotten everywhere after them.
     */
    if (e->a->kind == IRX_MUL || e->a->kind == IRX_DIV)
    {
        return (e->b->size == 4 || e->b->real) ? (e->a->kind == IRX_MUL ? 5 : 6) : 0;
    }
    /* "s + 1.0 =: s" on a REAL is F ADD2 s,1B, not F INCR (probe RL29, RL22 line 29) */
    if (x->kind == IRX_CONST && x->value == 1 && !e->b->real)
    {
        return e->a->kind == IRX_ADD ? 1 : 2;
    }
    return e->a->kind == IRX_ADD ? 3 : 4;
}

/*
 * THE FILL OF A BYTES: "value =: bytes" (ir.h, IRX_FILL)
 *
 * Rule, in the order the code is written:
 *   1. The value.
 *      - a constant or a BYTE data-element: nothing yet;
 *      - a data-element of two or four bytes: it is loaded into a register (H1 := hh);
 *      - anything else (an element, an operation, the out-value of a call): it is
 *        worked out into a register and stored into a temporary of ITS size that is
 *        made new for this fill and never used again (BY2 =: B.41B, H1 =: B.30B,
 *        W1 =: B.30B). After a store of one byte the register counts as holding that
 *        temporary; after a wider one its low byte is a part result.
 *   2. Room for a string descriptor - a temporary of eight bytes, the first free one of
 *      that size, else a new one - whether the fill uses it or not. For BYTES of the
 *      frame the descriptor is built in it and a jump goes past the fill:
 *          Wn LADDR first byte; Wn =: B.d+4; W MOVE length,B.d; IF < GO past
 *      For BYTES of the module the descriptor is data (length, address) among the
 *      literals of the routine.
 *   3. W2 CLR - the fill starts at the element I2 names. What W2 held is given up by
 *      SAVRG: a part result (the low byte of a wider value) goes into a temporary of
 *      one byte that is free again at the next statement (BY2 =: B.46B), a
 *      data-element is forgotten.
 *   4. The value is brought into a register if it is in none (BY3 := B.46B, BY1 := by,
 *      BY3 := 110B) - GIREG's register, never W2 - and BYn SFILL descriptor is written.
 *   5. Behind the fill W1 to W4 are forgotten, with their stamps.
 * Why: PLANC-500 G writes that. Until round seven this was the old code: the value in
 *   register 1, no temporary of its own, the descriptor in two words of the old stack.
 * Evidence: tests/oracle/be BE33 (lines 21 to 34 and routine "pick"); TS01 - "plain" and
 *   "konst" (ENTS 40B: the eight bytes are made for a plain value too), "bbw" (bytes at
 *   B.40B, B.54B, B.64B, each new; the descriptor B.44B once), "hhww" (H1 =: B.30B;
 *   W2 CLR; BY1 SFILL - and with the value in W2: H2 =: B.44B; BY2 =: B.46B; W2 CLR;
 *   BY3 := B.46B; the word of line 41 at B.50B is NOT used again by line 42, the byte
 *   B.46B is), "calls", "locs" (the descriptor of two BYTES of the frame in the same
 *   eight bytes); TS03 - "regs" and "regm" (behind the fill four values take W1, W2,
 *   W3, W4 in that order), "known" (g + 1 =: s; by =: one; s =: g is W MOVE s,g: W1 is
 *   forgotten; and BY3 := by while W1 holds s and W2 is being cleared), "sizes"
 *   (W1 := n; W2 CLR; BY1 SFILL - W2 CLR; BY1 := B.34B for a BYTE local), "oper". The
 *   chat server at 3241B.
 * Limit: the routine of PLANC-500 G that writes the fill was not read - every step
 *   above is taken from the listings named, and the steps that make no code (what the
 *   register holds after step 1, that W2 is kept out of step 4, step 5) are what those
 *   listings need: TS01 "hhww" line 40 (the value goes to W2 right behind a fill that
 *   used W2, so W2's stamp was cleared; the reload behind W2 CLR goes to W3), TS03
 *   "known". Forgetting can never change what a program computes. A constant outside
 *   0 to 255 is cut as probe TX03 shows (step 1). The store into the
 *   BYTES forgets every entry that names storage inside it.
 */
static int text_side_built(const ir_expr *x);
static void text_side_build(emitter *em, const ir_expr *x, int d);
static int part_array(const ir_expr *x);
static int text_side_sub(emitter *em, const ir_expr *x, int d);

/*
 * ONE VALUE STORED INTO A WHOLE ARRAY OF HALFWORDS OR WORDS: "7 =: a" (BUGS.md T7)
 *
 * Rule: the descriptor of the array as for a move of whole arrays (text_side_build: the
 *   length in elements, the address of the first element; data for an array of the module
 *   with lowest index 0), IF < GO behind a descriptor that was built, then
 *       W2 CLR ; Xn := value ; Xn SFILL descriptor
 *   in the size of an element (W or H), Xn the register GIREG gives with W2 kept.
 * Evidence: PLANC-500 G, tests/oracle/be WM01 - line 30 "7 =: a", a(1:4): W ADD3 address
 *   for index 0,4B,B.30B; W MOVE 4B,B.24B; IF < GO; W2 CLR; W3 := 7B; W3 SFILL B.24B -
 *   line 32 "9 =: y", y(0:2): W2 CLR; W3 := 11B; W3 SFILL descriptor in the data - line 34
 *   "3 =: g", INTEGER2: H3 := 3B; H3 SFILL B.24B - line 18, an array of a routine:
 *   W1 LADDR B.20B; W ADD3 W1,4B,B.60B; W MOVE 3B,B.54B; IF < GO; W2 CLR; W3 := 5B;
 *   W3 SFILL B.54B.
 * Limit: the value is a constant. A value that is worked out or a data-element was not
 *   measured for these arrays and stops the compile by name.
 */
static int val_fill_wide(emitter *em, const ir_expr *e)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *val = e->a;
    const ir_expr *x = e->b;
    const ir_expr *arr = x->a;
    int esz = (int)arr->size;
    int in_frame = arr->kind != IRX_VAR;
    int64_t first = (int64_t)arr->value + ((int64_t)x->lo * esz);
    int64_t len = ((int64_t)x->hi - (int64_t)x->lo + 1) * esz;
    char dsc[96];
    char rn[16];
    char skip[24];
    value bv;
    int r;
    int d;
    int i;
    int taken = 0;

    if (val->kind != IRX_CONST)
    {
        limit_hit("a single value that is no constant stored into a whole array that is not "
                  "BYTES (BUGS.md T7: not measured)");
        return 1; /* taken: nothing is written for it */
    }
    skip[0] = 0;
    if (x->kind == IRX_SUB_ARR)
    {
        /*
         * A PART, "9 =: a(2:3)": its descriptor in twelve bytes of its own as for a move
         *   (text_side_sub), no eight bytes besides, IF < GO, then W2 CLR; Wn := value;
         *   Wn SFILL descriptor.
         * Evidence: PLANC-500 G, tests/oracle/exp QE31 line 7: W1 := 2B; W2 LADDR a(W1);
         *   W2 =: B.40B; W3 := 3B; W3 + -1B; W3 =: B.34B; IF < GO; W2 CLR; W4 := 11B;
         *   W4 SFILL B.34B - and INIT's frame ends at 50B, behind those twelve bytes.
         */
        if (!part_array(x) || x->a->kind != IRX_VAR)
        {
            limit_hit("a single value stored into a part that is not a part of an array of "
                      "the module with constant bounds (not measured)");
            return 1; /* x->b and x->c are read below as constant bounds */
        }
        first = (int64_t)arr->value + ((int64_t)x->b->value * esz);
        len = ((int64_t)x->c->value - (int64_t)x->b->value + 1) * esz;
        d = text_side_sub(em, x, temp_take(em, 12));
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        if < go %s\n", skip);
        snprintf(dsc, sizeof dsc, "b.%d", d);
    }
    else if ((d = temp_take(em, 8)), text_side_built(x))
    {
        text_side_build(em, x, d);
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        if < go %s\n", skip);
        snprintf(dsc, sizeof dsc, "b.%d", d);
    }
    else
    {
        text_descriptor(em, x, dsc, sizeof dsc, &taken);
    }
    savrg(em, E_W1 + 1);
    out(em, "        w2 clr\n");
    rm->busy[E_W1 + 1] = 1;
    val_const(&bv, (int64_t)val->value);
    bv.size = esz;
    r = load_value(em, &bv, 0);
    rm->busy[E_W1 + 1] = 0;
    out(em, "        %s sfill %s\n", regname(esz, r, rn, sizeof rn), dsc);
    consume(em, &bv);
    if (skip[0])
    {
        out(em, "%s:\n", skip);
    }
    for (i = 0; i < E_COUNT; i++)
    {
        const what *w = &rm->ent[i];
        int hit = i >= E_W1 && i <= E_W4;
        if (!hit && w->kind == WH_ELEM && (w->var == NULL) == in_frame)
        {
            hit = in_frame             ? w->at < first + len && first < w->at + w->size
                  : w->var != arr->var ? may_alias(w->var, arr->var)
                                       : w->at < first + len && first < w->at + w->size;
        }
        if (hit)
        {
            forget(rm, i);
        }
    }
    return 1;
}

/* The fill value of a byte-array fill as the one byte `bv` to load into a register: a
 * constant, a place, or the low byte of a computed value (kept in a temporary). */
static void fill_byte_value(emitter *em, const ir_expr *val, value *bv)
{
    struct regmem *rm = rm_of(em);
    value v;
    char rn[16];
    int r;

    if (val->kind == IRX_CONST)
    { /* 1 */
        /* A constant outside the byte is cut to its low 8 bits at compile time (probe
         * TX03: 300 is BY3 := 54B, 65535 is 377B, 70000 is 160B, -200 is 70B, -129 is
         * 177B); a value from -128 to 255 is kept as it is (-1B and -5B, 250, 200, 128).
         * -128 itself was not measured and is kept. */
        int64_t k = (int64_t)val->value;
        if (k < -128 || k > 255)
        {
            k &= 255;
        }
        val_const(bv, k);
        bv->size = 1;
    }
    else if (is_place(val) && val->size == 1)
    {
        val_leaf(bv, val);
    }
    else if (is_place(val))
    {
        val_leaf(&v, val);
        r = load_value(em, &v, 0);
        take(em, bv, r, 1); /* its low byte, a part result */
    }
    else
    {
        int k;
        eval(em, val, &v);
        r = load_value(em, &v, 0);
        k = temp_new(em, (int)val->size, 3);
        out(em, "        %s =: b.%d\n", regname((int)val->size, r, rn, sizeof rn),
            (int)em->temp_base + (int)em->slot_at[k]);
        consume(em, &v);
        rm->stamp[r] = em->pos;
        if (val->size == 1)
        {
            ir_expr *own = &rm->fill_own[r];

            memset(own, 0, sizeof *own);
            own->kind = IRX_LOCAL;
            own->size = 1;
            own->value = (int32_t)((int)em->temp_base + (int)em->slot_at[k]);
            remember(rm, r, own);
            rm->zext[r] = 4;
            val_leaf(bv, own);
        }
        else
        {
            take(em, bv, r, 1);
        }
    }
}

/* After a byte-array fill: forgets the registers W1 to W4 and every remembered element
 * that lies in the filled bytes (or may alias the filled array). */
static void fill_forget(struct regmem *rm, const ir_expr *arr, int64_t first, int64_t len,
                        int in_frame)
{
    int i;

    for (i = 0; i < E_COUNT; i++)
    {
        const what *w = &rm->ent[i];
        int hit = i >= E_W1 && i <= E_W4;
        if (!hit && w->kind == WH_ELEM && (w->var == NULL) == in_frame)
        {
            hit = in_frame             ? w->at < first + len && first < w->at + w->size
                  : w->var != arr->var ? may_alias(w->var, arr->var)
                                       : w->at < first + len && first < w->at + w->size;
        }
        if (hit)
        {
            forget(rm, i);
        }
    }
}

static int val_fill(emitter *em, const ir_expr *e)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *val = e->a;
    const ir_expr *arr = e->b->a;
    int64_t len = (int64_t)e->b->hi - (int64_t)e->b->lo + 1;
    int in_frame = arr->kind != IRX_VAR;
    value bv;
    char dsc[96];
    char rn[16];
    char skip[24];
    int r;
    int d;
    int taken = 0;

    if (arr->kind != IRX_VAR && arr->kind != IRX_LOCAL)
    {
        return 0;
    }
    if (arr->size != 1) /* an array of halfwords or words */
    {
        return val_fill_wide(em, e);
    }
    fill_byte_value(em, val, &bv);
    d = temp_take(em, 8); /* 2 */
    skip[0] = 0;
    if (in_frame)
    {
        int ra = giveout(em);
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        w%d laddr b.%" PRId64 "\n", ra - E_W1 + 1,
            (int64_t)arr->value + (int64_t)e->b->lo);
        out(em, "        w%d =: b.%d\n", ra - E_W1 + 1, d + 4);
        out(em, "        w move $%" PRId64 ",b.%d\n", len, d);
        out(em, "        if < go %s\n", skip);
        snprintf(dsc, sizeof dsc, "b.%d", d);
    }
    else
    {
        text_descriptor(em, e->b, dsc, sizeof dsc, &taken); /* data: takes no word */
    }
    savrg(em, E_W1 + 1); /* 3 */
    out(em, "        w2 clr\n");
    rm->busy[E_W1 + 1] = 1;
    r = load_value(em, &bv, 0); /* 4 */
    rm->busy[E_W1 + 1] = 0;
    out(em, "        %s sfill %s\n", regname(1, r, rn, sizeof rn), dsc);
    consume(em, &bv);
    if (skip[0])
    {
        out(em, "%s:\n", skip);
    }
    fill_forget(rm, arr, (int64_t)arr->value + (int64_t)e->b->lo, len, in_frame); /* 5 */
    return 1;
}

/*
 * A TEXT MOVE: "text =: bytes" (ir.h, IRX_TEXT_MOVE)
 *
 * Rule, in the order the code is written:
 *   1. The source. A string literal and BYTES of the module with lowest index 0 have
 *      their string descriptor (length, address) as data among the literals of the
 *      routine. Every other source gets a temporary of eight bytes - the first free one
 *      of that size, else a new one - and its descriptor is built there:
 *          BYTES of the frame, lowest index 0    Wn LADDR first byte; Wn =: B.d+4
 *          BYTES of the frame, another lowest    Wn LADDR place of index 0;
 *                                                W ADD3 Wn,lowest,B.d+4
 *          BYTES of the module, another lowest   W ADD3 address for index 0,lowest,B.d+4
 *      and then W MOVE length,B.d. Wn is the register GIREG gives.
 *   2. The target. It ALWAYS takes a temporary of eight bytes, also when its descriptor
 *      is data and the eight bytes stay unused. A descriptor that is built is built as
 *      in 1, and behind its W MOVE length,B.d stands IF < GO past the move.
 *   3. W1 CLR; W2 CLR; BY SMOVE source descriptor,target descriptor.
 *   4. Behind the move W1 to W4 are forgotten, with their stamps.
 * Why: PLANC-500 G writes that. Until round eight this was the old code: no eight bytes
 *   for a target of the module (so the stack demand was 8 bytes short: gen GEN03, the
 *   linker worker's LK05), no IF < GO, always register 2, and a data descriptor for
 *   every BYTES of the module.
 * Evidence: tests/oracle/be TM01 - "regs" line 17 (W1 LADDR B.34B; W1 =: B.44B;
 *   W MOVE 2B,B.40B; IF < GO; W1 CLR; W2 CLR; BY SMOVE literal,B.40B - and the four
 *   values of line 18 take W1, W2, W3, W4 in that order), "regm" line 23, "known" (line
 *   32, "s =: g" behind a move is W MOVE s,g; line 34: W2 LADDR while W1 holds s),
 *   "lows" lines 42 to 46 (every pair of sides with a lowest index of 1 and 2; the
 *   source at B.40B, the target at B.50B; no IF < GO behind a source and none for a
 *   target that is data), "words" (the eight bytes at B.44B behind a word at B.40B, and
 *   again for the next move). gen GEN03 lines 16 and 17 (INIT asks for 8 bytes more for
 *   'abc' =: s with s of the module; both moves use the same eight), GEN35 line 20,
 *   be BE14 (routine "loc" and the main program: 'ab' =: t with t(1:4) of the module is
 *   W ADD3 address,1B,B.18B; W MOVE 4B,B.14B; IF < GO).
 * Limit: the routine of PLANC-500 G that writes the move was not read; every step is
 *   taken from the listings named. Sides that are not a literal or a whole BYTES of the
 *   module or of the frame (a BYTES parameter, a part) are not measured and stay the
 *   old code's (returns 0). Forgetting can never change what a program computes. The
 *   store into the target forgets every entry that names storage inside it.
 */
/* A part of a BYTES of the module with constant bounds, "s(5:15)" (BUGS.md T6). */
static int part_array(const ir_expr *x)
{
    if (x->kind == IRX_SUB_ARR && x->a->kind == IRX_SUB_ARR)
    {
        /* a part of a part, "ia(1:3)(1:2)" (tests/oracle/dcl K4P411, K4P412) */
        return part_array(x->a) && x->b && x->b->kind == IRX_CONST && x->c &&
               x->c->kind == IRX_CONST;
    }
    return x->kind == IRX_SUB_ARR && x->a->kind == IRX_VAR && x->a->shape == 0 && x->b &&
           x->b->kind == IRX_CONST && x->c && x->c->kind == IRX_CONST;
}

/* The array data-element under a part (or a part of a part). */
static const ir_expr *part_root(const ir_expr *x)
{
    while (x->kind == IRX_SUB_ARR)
    {
        x = x->a;
    }
    return x;
}

/* A part whose descriptor takes its twelve bytes BEFORE the eight every built side takes
 * (a part of halfwords or words, or a part of a part): see val_text_move. */
static int part_twelve_first(const ir_expr *x)
{
    return x->kind == IRX_SUB_ARR && !row_array(x) &&
           (x->a->kind == IRX_SUB_ARR || part_root(x)->size != 1);
}

static int text_side_known(const ir_expr *x, int target)
{
    if (x->kind == IRX_ADDR_STR)
    {
        return !target;
    }
    if (row_array(x))
    {
        return 1; /* one row of an array of BYTES (BUGS.md T15) */
    }
    if (x->kind == IRX_SUB_ARR)
    {
        if (!part_array(x))
        {
            limit_hit("a part of a BYTES in a text move that is not a part of a BYTES of "
                      "the module with constant bounds (BUGS.md T6: not measured)");
            /* not known: the compile goes on after a limit (B37), and the callers refuse
             * the statement; "known" here built the side from bounds that are no
             * constants and crashed (tests/oracle100/TM25 line 8) */
            return 0;
        }
        return 1;
    }
    if (comp_array(x))
    {
        return 1; /* a BYTES component of a record (BUGS.md T6) */
    }
    return x->kind == IRX_ADDR_ARR && (x->a->kind == IRX_VAR || x->a->kind == IRX_LOCAL);
}

/* Is the descriptor of this side built in the frame (rule 1 above)? */
static int text_side_built(const ir_expr *x)
{
    if (x->kind == IRX_SUB_ARR)
    {
        return 1;
    }
    return x->kind == IRX_ADDR_ARR && (x->a->kind == IRX_LOCAL || x->lo != 0 || comp_array(x));
}

/*
 * ONE ROW OF AN ARRAY OF BYTES AS A SIDE OF A TEXT MOVE (BUGS.md T15)
 *
 * Rule: the row's descriptor is built in a temporary of twelve bytes (row_desc_build),
 *   then the eight bytes of the side are taken behind it and filled from it:
 *       W SUB3 B.t+10B,B.t+4B,B.d ; W ADD3 B.t+4B,B.t,B.d+4 ; W INCR B.d
 *   - the length is highest - lowest + 1, the address that of the lowest byte. Returns d.
 * Evidence: PLANC-500 G, tests/oracle/be BR01 - line 15, "town(3) =: s" as the source
 *   (W MOVE 6B,B.34B; W MOVE 1B,B.30B; W3 := 22B; BY2 LADDR town-7(W3); W2 =: B.24B;
 *   W SUB3 B.34B,B.30B,B.40B; W ADD3 B.30B,B.24B,B.44B; W INCR B.40B; then s at B.50B),
 *   line 17 as the target (IF < GO behind the W INCR); BR02 line 8 (B.40B and B.54B).
 *   The twelve bytes of a TARGET row are built before the source's descriptor, the eight
 *   after it: BR01 line 19, "s =: town(1)": W MOVE 6B,B.34B; W MOVE 1B,B.30B; W3 := 6B;
 *   BY2 LADDR town-7(W3); W2 =: B.24B; W ADD3 address of s,1B,B.44B; W MOVE 6B,B.40B;
 *   W SUB3 B.34B,B.30B,B.50B; ... A row on both sides was not measured.
 * row_side_finish takes the eight bytes and fills them from the twelve at B.t.
 */
/*
 * ONE ROW OF AN ARRAY OF HALFWORDS OR WORDS (BUGS.md B33): the address of the lowest element
 *   is the lowest index times the size of an element added to the address for index 0, in the
 *   register GIREG gives:
 *       W SUB3 B.t+10B,B.t+4B,B.d ; Wn := B.t+4B ; Wn MULAD size,B.t ; Wn =: B.d+4 ; W INCR B.d
 * Evidence: PLANC-500 G, tests/oracle/gen GEN21 line 39 (m(1) =: m(2): W SUB3 B.54B,B.50B,
 *   B.24B; W1 := B.50B; W1 MULAD 4B,B.44B; W1 =: B.30B; W INCR B.24B, then the same with W2
 *   at B.34B), exp QV11 line 11 (INTEGER2: W1 MULAD 2B,B.24B), QV10, QV12.
 */
static int row_side_finish(emitter *em, int t, int esz)
{
    struct regmem *rm = rm_of(em);
    int d = temp_take(em, 8);
    int r;
    out(em, "        w sub3 b.%d,b.%d,b.%d\n", t + 8, t + 4, d);
    if (esz == 1)
    {
        out(em, "        w add3 b.%d,b.%d,b.%d\n", t + 4, t, d + 4);
    }
    else
    {
        r = giveout(em);
        out(em, "        w%d := b.%d\n", r - E_W1 + 1, t + 4);
        out(em, "        w%d mulad $%d,b.%d\n", r - E_W1 + 1, esz, t);
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, d + 4);
        rm->ent[r].kind = WH_CONST; /* not empty, and never taken for a value */
        rm->ent[r].var = NULL;
        rm->ent[r].val = NULL;
        rm->ent[r].at = em->pos;
        rm->zext[r] = 4;
        rm->stamp[r] = em->pos;
    }
    out(em, "        w incr b.%d\n", d);
    desc_free(em, t);
    return d;
}

/* text_side_build: a part of a BYTES (IRX_SUB_ARR) with two constant bounds. */
static int text_side_sub(emitter *em, const ir_expr *x, int d)
{
    char sym[96];

    /*
     * A PART OF A BYTES AS A SIDE OF A TEXT MOVE: s(lowest:highest)
     *
     * Rule: three registers, each the one GIREG gives, and the length is worked out
     *   by the program:
     *     Wi := lowest
     *     BYj LADDR s(Wi) ; Wj =: B.d+4        the address of the first byte
     *     Wk := highest ; Wk + (1 - lowest) ; Wk =: B.d      the length
     *   (and IF < GO behind it for the target, as always).
     * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch08/T0805 -
     *   line 8, 'abracadabra' =: magic(5:15): W1 := 5B; BY2 LADDR magic(W1);
     *   W2 =: B.40B; W3 := 17B; W3 + -4B; W3 =: B.34B; IF < GO; W1 CLR; W2 CLR;
     *   BY SMOVE literal,B.34B - line 11, magic(9:13) =: word as the SOURCE:
     *   W2 := 11B; BY3 LADDR magic(W2); W3 =: B.40B; W4 := 15B; W4 + -10B;
     *   W4 =: B.34B, then the target's descriptor at B.50B.
     * Limit: a BYTES of the module, both bounds constants (part_array); anything
     *   else stops the compile by name in text_side_known.
     */
    /*
     * A PART OF AN ARRAY OF HALFWORDS OR WORDS: the same three steps, with H or W LADDR (the
     *   instruction scales the index by the size of an element), and no "+ 0" when the
     *   lowest index is 1.
     * Evidence: PLANC-500 G, tests/oracle/dcl K4P402 line 8, ia(1:3) =: ib(1:3): W1 := 1B;
     *   W2 LADDR ia(W1); W2 =: B.30B; W3 := 3B; W3 =: B.24B; then W4 := 1B; W1 LADDR ib(W4);
     *   W1 =: B.44B; W2 := 3B; W2 =: B.40B; IF < GO - exp QE50 line 6, b(3:4): W2 := 4B;
     *   W2 + -2B - gen GEN21 line 38. For BYTES the "+ 0" is left out too: K4P412 line 9,
     *   the outer part (1:2) of s(1:3)(1:2): W4 := 2B; W4 =: B.40B.
     *
     * A PART OF A PART, "ia(1:3)(1:2)": the inner part's descriptor (address for index 0,
     *   lowest, highest) is built in a temporary of twelve bytes B.t of its own, the highest
     *   index first; the outer part is then cut out of it through IND(B.t):
     *     W MOVE inner highest,B.t+10B ; W MOVE inner lowest,B.t+4
     *     Wn := address for index 0 ; Wn =: B.t
     *     Wi := lowest ; Xj LADDR IND(B.t)(Wi) ; Wj =: B.d+4 ; Wk := highest ... B.d
     *   The outer bounds are not checked against the inner ones.
     * Evidence: PLANC-500 G, tests/oracle/dcl K4P411 line 9 (W MOVE 3B,B.34B; W MOVE 1B,
     *   B.30B; W1 := address of ia; W1 =: B.24B; W2 := 1B; W3 LADDR IND(B.24B)(W2);
     *   W3 =: B.44B; W4 := 2B; W4 =: B.40B), K4P412 line 9 (the same with BY3 LADDR).
     */
    struct regmem *rm = rm_of(em);
    int64_t lo = (int64_t)x->b->value;
    int64_t hi = (int64_t)x->c->value;
    int esz = (int)part_root(x)->size;
    int ri;
    int rj;
    int rk;
    if (x->a->kind == IRX_SUB_ARR)
    {
        const ir_expr *in = x->a;
        int t = temp_take(em, 12);
        int rn;
        out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)in->c->value, t + 8);
        out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)in->b->value, t + 4);
        rn = giveout(em);
        sym_text(in->a, sym, sizeof sym);
        out(em, "        w%d := $%s\n", rn - E_W1 + 1, sym);
        out(em, "        w%d =: b.%d\n", rn - E_W1 + 1, t);
        snprintf(sym, sizeof sym, "ind(b.%d)", t);
    }
    else
    {
        sym_text(x->a, sym, sizeof sym);
    }
    if (d < 0)
    {
        d = temp_take(em, 12); /* after the inner part's twelve (K4P411) */
    }
    ri = giveout(em);
    out(em, "        w%d := $%" PRId64 "\n", ri - E_W1 + 1, lo);
    rm->busy[ri] = 1;
    rj = giveout(em);
    out(em, "        %s%d laddr %s(r%d)\n", ty(esz), rj - E_W1 + 1, sym, ri - E_W1 + 1);
    out(em, "        w%d =: b.%d\n", rj - E_W1 + 1, d + 4);
    rm->busy[rj] = 1;
    rk = giveout(em);
    rm->busy[ri] = rm->busy[rj] = 0;
    out(em, "        w%d := $%" PRId64 "\n", rk - E_W1 + 1, hi);
    if (lo != 1)
    {
        out(em, "        w%d + $%" PRId64 "\n", rk - E_W1 + 1, 1 - lo);
    }
    out(em, "        w%d =: b.%d\n", rk - E_W1 + 1, d);
    return d;
}

/* text_side_build: a BYTES component of a record. */
static void text_side_comp(emitter *em, const ir_expr *x, int d)
{
    /*
     * A BYTES COMPONENT OF A RECORD AS A SIDE OF A TEXT MOVE
     *
     * Rule: as a BYTES of the frame, with the component's place:
     *     lowest index 0        Wn LADDR place ; Wn =: B.d+4
     *     another lowest index  Wn LADDR place of index 0 ; W ADD3 Wn,lowest,B.d+4
     *   then W MOVE length,B.d (and IF < GO behind it for the target, as always).
     * Evidence: PLANC-500 G, tests/oracle/be TM02 - "modrec" line 20 ('abcdef' =:
     *   r1.one: R := address; W1 LADDR R.3B; W ADD3 W1,1B,B.30B; W MOVE 6B,B.24B;
     *   IF < GO; W1 CLR; W2 CLR; BY SMOVE literal,B.24B) and line 21 (r1.zero:
     *   W1 LADDR R.12B; W1 =: B.30B); "ptrrec", "arrrec" (comp_array has the
     *   places); "source" line 42 (r1.one =: whole: the component's descriptor at
     *   B.24B without IF < GO, the target's at B.34B with it).
     */
    int r = comp_array_laddr(em, x, 0);
    if (x->lo == 0)
    {
        out(em, "        w%d =: b.%d\n", r - E_W1 + 1, d + 4);
    }
    else
    {
        out(em, "        w add3 r%d,$%" PRId64 ",b.%d\n", r - E_W1 + 1, (int64_t)x->lo, d + 4);
    }
    out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)x->hi - (int64_t)x->lo + 1, d);
}

/* Builds the descriptor of one side in the eight bytes at B.d (rule 1 above). */
static void text_side_build(emitter *em, const ir_expr *x, int d)
{
    char sym[96];
    if (x->kind == IRX_SUB_ARR)
    {
        (void)text_side_sub(em, x, d);
        return;
    }
    if (comp_array(x))
    {
        text_side_comp(em, x, d);
        return;
    }
    /*
     * AN ARRAY OF HALFWORDS OR WORDS (BUGS.md T7): the same descriptor - the length counted
     * in ELEMENTS, the address that of the first element, so the lowest index is added in
     * BYTES (lowest * the size of an element).
     * Evidence: PLANC-500 G, tests/oracle/be WM01 - line 24 "a =: b" with INTEGER arrays
     *   (1:4): W ADD3 address for index 0,4B,B.30B; W MOVE 4B,B.24B and the same for b at
     *   B.40B and B.34B; line 28, INTEGER2 arrays (1:3): W ADD3 ..,2B,B.30B; W MOVE 3B,B.24B;
     *   line 19, arrays of a routine: W1 LADDR B.20B; W ADD3 W1,4B,B.60B; W MOVE 3B,B.54B.
     */
    if (x->a->kind == IRX_LOCAL)
    {
        int r = giveout(em);
        if (x->lo == 0)
        {
            out(em, "        w%d laddr b.%" PRId64 "\n", r - E_W1 + 1, (int64_t)x->a->value);
            out(em, "        w%d =: b.%d\n", r - E_W1 + 1, d + 4);
        }
        else
        {
            out(em, "        w%d laddr b.%" PRId64 "\n", r - E_W1 + 1, (int64_t)x->a->value);
            out(em, "        w add3 r%d,$%" PRId64 ",b.%d\n", r - E_W1 + 1,
                (int64_t)x->lo * (int64_t)x->a->size, d + 4);
        }
    }
    else
    {
        sym_text(x->a, sym, sizeof sym);
        out(em, "        w add3 $%s,$%" PRId64 ",b.%d\n", sym, (int64_t)x->lo * (int64_t)x->a->size,
            d + 4);
    }
    out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)x->hi - (int64_t)x->lo + 1, d);
}

/*
 * TWO BYTES COMPARED AS A WHOLE, AS A VALUE: "p = q", "p >< q", "p < q" (ir.h, IRX_TEXTREL;
 * BUGS.md T8)
 *
 * Rule:
 *     W STZ B.t                       the word of the result, taken first (a new word)
 *     the descriptor of each side     as for a text move: built in eight bytes of the frame
 *                                     (text_side_build), or in the data for a text and a
 *                                     BYTES of the module with lowest index 0
 *     W1 CLR ; W2 CLR
 *     BY SCOPA left,right,0B
 *     IF <opposite> GO past           >< for =, = for ><, >= for <
 *     W SET1 B.t
 *   past:
 *   The value is the word B.t. What the registers held is forgotten.
 * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch08/T0809 lines 7 to 10
 *   (OUTPUT(1,'L',p = q) and the others, BYTES p(1:5), q(1:5)): W STZ B.34B; W ADD3
 *   address of p for index 0,1B,B.30B; W MOVE 5B,B.24B; W ADD3 .. q ..,1B,B.44B; W MOVE 5B,
 *   B.40B; W1 CLR; W2 CLR; BY SCOPA B.24B,B.40B,0B; IF >< GO; W SET1 B.34B; W1 := B.34B -
 *   prints F T T T; probe tests/oracle/be TR01.
 * Limit: as a value only (in a condition it stops by name: not measured); =, ><, <.
 */
/* t >= 0: as a value into the word b.t (above). t < 0: in a condition - no word, the jump
 * goes to `target` when the relation is false (val_jump, IRX_TEXTREL). */
static void val_textrel_to(emitter *em, const ir_expr *e, int t, const char *target)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *side[2];
    char txt[2][96];
    char skip[24];
    int k;
    int i;
    int d;
    int taken = 0;

    side[0] = e->a;
    side[1] = e->b;
    if (t >= 0)
    {
        out(em, "        w stz b.%d\n", t);
    }
    for (k = 0; k < 2; k++)
    {
        if (!text_side_known(side[k], 0))
        {
            limit_hit("a side of a BYTES relation that is no BYTES of the module or of a "
                      "routine and no text (BUGS.md T8: not measured)");
            return; /* the relation is not written; the statement is thrown away */
        }
        if (text_side_built(side[k]))
        {
            d = temp_take(em, 8);
            text_side_build(em, side[k], d);
            snprintf(txt[k], sizeof txt[k], "b.%d", d);
        }
        else
        {
            text_descriptor(em, side[k], txt[k], sizeof txt[k], &taken);
        }
    }
    savrg(em, E_W1);
    savrg(em, E_W1 + 1);
    out(em, "        w1 clr\n");
    out(em, "        w2 clr\n");
    out(em, "        by scopa %s,%s,$0\n", txt[0], txt[1]);
    if (t < 0)
    {
        out(em, "        if %s go %s\n",
            e->value == IRC_EQ   ? "><"
            : e->value == IRC_NE ? "="
                                 : ">=",
            target);
    }
    else
    {
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        if %s go %s\n",
            e->value == IRC_EQ   ? "><"
            : e->value == IRC_NE ? "="
                                 : ">=",
            skip);
        out(em, "        w set1 b.%d\n", t);
        out(em, "%s:\n", skip);
    }
    for (i = E_W1; i <= E_W4; i++)
    {
        forget(rm, i);
    }
}

static void val_textrel(emitter *em, const ir_expr *e, int t)
{
    val_textrel_to(em, e, t, NULL);
}

/* The name of the source descriptor of a text move. */
static void text_move_src(emitter *em, const ir_expr *src, int src_row, int twelve, char *sa,
                          size_t sa_cap)
{
    int taken = 0;
    int d;

    if (row_array(src))
    { /* 1: its twelve bytes were built by val_text_move */
        snprintf(sa, sa_cap, "b.%d", row_side_finish(em, src_row, (int)src->a->size));
    }
    else if (part_twelve_first(src))
    {
        /* its twelve bytes only; the eight come behind the target's (val_text_move) */
        d = text_side_sub(em, src, src->a->kind == IRX_SUB_ARR ? -1 : temp_take(em, 12));
        snprintf(sa, sa_cap, "b.%d", d);
    }
    else if (text_side_built(src))
    {
        d = temp_take(em, 8);
        if (src->kind == IRX_SUB_ARR)
        {
            d = twelve; /* taken first (val_text_move) */
        }
        text_side_build(em, src, d);
        snprintf(sa, sa_cap, "b.%d", d);
    }
    else
    {
        text_descriptor(em, src, sa, sa_cap, &taken); /* data: takes no word */
    }
}

/* The sizes of the buffers text_move_dst writes into (the caller's char[96] and char[24]). */
#define TEXT_MOVE_SB 96
#define TEXT_MOVE_SKIP 24

/* The name of the target descriptor of a text move, and the label that skips the move when
 * the descriptor build left a condition. */
static void text_move_dst(emitter *em, const ir_expr *dst, int dst_row, int twelve, char *sb,
                          char *skip)
{
    const size_t sb_cap = TEXT_MOVE_SB;
    const size_t skip_cap = TEXT_MOVE_SKIP;
    int taken = 0;
    int d;

    skip[0] = 0;
    if (row_array(dst))
    { /* 2 */
        d = row_side_finish(em, dst_row, (int)dst->a->size);
        snprintf(skip, skip_cap, "M%d", own_label(em));
        out(em, "        if < go %s\n", skip);
        snprintf(sb, sb_cap, "b.%d", d);
    }
    else if (part_twelve_first(dst))
    {
        if (dst->a->kind == IRX_SUB_ARR)
        {
            limit_hit("a part of a part as the target of a move (not measured)");
            snprintf(sb, sb_cap, "b.0"); /* the caller writes the move with these */
            skip[0] = 0;
            return;
        }
        d = text_side_sub(em, dst, temp_take(em, 12));
        snprintf(skip, skip_cap, "M%d", own_label(em));
        out(em, "        if < go %s\n", skip);
        snprintf(sb, sb_cap, "b.%d", d);
    }
    else if (text_side_built(dst))
    {
        d = temp_take(em, 8);
        if (dst->kind == IRX_SUB_ARR)
        {
            d = twelve; /* taken first (val_text_move) */
        }
        text_side_build(em, dst, d);
        snprintf(skip, skip_cap, "M%d", own_label(em));
        out(em, "        if < go %s\n", skip);
        snprintf(sb, sb_cap, "b.%d", d);
    }
    else
    {
        (void)temp_take(em, 8); /* taken also when the descriptor is data (rule 2) */
        text_descriptor(em, dst, sb, sb_cap, &taken);
    }
}

/* The register entries a text move to dst makes stale. */
static void text_move_forget(emitter *em, const ir_expr *src, const ir_expr *dst)
{
    struct regmem *rm = rm_of(em);
    int64_t first;
    int64_t len;
    int i;

    first = (int64_t)dst->a->value + ((int64_t)dst->lo * (int64_t)dst->a->size); /* 4 */
    len = ((int64_t)dst->hi - (int64_t)dst->lo + 1) * (int64_t)dst->a->size;
    if (dst->kind == IRX_SUB_ARR)
    { /* a part: its bounds are the two constants, counted in elements */
        first = (int64_t)dst->a->value + ((int64_t)dst->b->value * (int64_t)dst->a->size);
        len = ((int64_t)dst->c->value - (int64_t)dst->b->value + 1) * (int64_t)dst->a->size;
    }
    /* a side that is a component of a record went through R: R is loaded again by the
     * next statement (TM02 "modrec" line 21: R := address of r1 once more) */
    if (comp_array(src) || comp_array(dst))
    {
        forget(rm, E_R);
    }
    for (i = 0; i < E_COUNT; i++)
    {
        const what *w = &rm->ent[i];
        int in_frame = dst->a->kind != IRX_VAR;
        int hit = i >= E_W1 && i <= E_W4;
        if (row_array(dst))
        {
            /* a row of an array of BYTES: which row is not known here, so every entry
             * that names the array (or, for one of the frame, any word of the frame) is
             * forgotten. Forgetting can never change what a program computes. */
            const ir_expr *arr = dst->a->a;
            if (!hit && w->kind == WH_ELEM)
            {
                hit = arr->kind == IRX_VAR ? w->var != NULL && may_alias(w->var, arr->var)
                                           : w->var == NULL;
            }
            if (hit)
            {
                forget(rm, i);
            }
            continue;
        }
        if (dst->a->kind == IRX_AT)
        {
            /* the target lies behind an address: a store through a pointer forgets no
             * data-element (store_note); the registers are forgotten as always */
            if (hit)
            {
                forget(rm, i);
            }
            continue;
        }
        if (!hit && w->kind == WH_ELEM && (w->var == NULL) == in_frame)
        {
            hit = in_frame                ? w->at < first + len && first < w->at + w->size
                  : w->var != dst->a->var ? may_alias(w->var, dst->a->var)
                                          : w->at < first + len && first < w->at + w->size;
        }
        if (hit)
        {
            forget(rm, i);
        }
    }
}

/*
 * A STORE BETWEEN ARRAYS OF TWO DIMENSIONS THROUGH #MOVF (ir.h, IRX_TEXT_MOVE shape 3;
 * BUGS.md B34)
 *
 * Rule, in the order the code is written:
 *   1. every side that is a plane of an array of three dimensions gets its descriptor of two
 *      dimensions built in a temporary of 24 bytes (the first free one of that size, else a
 *      new one), the source's first: the highest and lowest second index, the length of a
 *      row, the highest and lowest first index (B.t+24B down to B.t+4B, W MOVE / W STZ),
 *      then Wj LADDR array(Wi) with the constant index of the plane in Wi, Wj =: B.t;
 *   2. the parameter block (R := B.10B before the first word written into it): the source's
 *      descriptor at R.24B, the target's at R.54B - a built one with BY BMOVE B.t,R.x,30B, a
 *      whole array written word by word as for an array parameter of two dimensions;
 *   3. W1 := size of an element * 200000B + 2; CALL #MOVF,0B, and no IF K RET.
 * Evidence: PLANC-500 G, tests/oracle/dcl QL14 line 12; exp QV14 lines 11 to 15 (QV14 line 12,
 *   two whole arrays: W1 := address of x; R := B.10B; W1 =: R.24B; ...; line 13, two planes at
 *   B.24B and B.54B; line 15, INTEGER2: W1 := +400002B).
 * Limit: the meaning of the low half of W1 (2) was not read in the library: only arrays of
 *   two dimensions were measured, and the front end makes no other.
 */
static int val_plane_move(emitter *em, const ir_expr *e)
{
    struct regmem *rm = rm_of(em);
    const ir_expr *sd[2];
    int t[2];
    int k;

    sd[0] = e->a;
    sd[1] = e->b;
    for (k = 0; k < 2; k++)
    {
        t[k] = -1;
        if (sd[k]->a->kind == IRX_ELEM)
        {
            const ir_expr *x = sd[k];
            value bv;
            char pl[96];
            int r;
            t[k] = temp_take(em, 24);
            val_const(&bv, (int64_t)x->c->value);
            bound_store(em, &bv, t[k] + 20);
            val_const(&bv, (int64_t)x->b->value);
            bound_store(em, &bv, t[k] + 16);
            val_const(&bv, (int64_t)x->c->value - (int64_t)x->b->value + 1);
            bound_store(em, &bv, t[k] + 12);
            val_const(&bv, (int64_t)x->hi);
            bound_store(em, &bv, t[k] + 8);
            val_const(&bv, (int64_t)x->lo);
            bound_store(em, &bv, t[k] + 4);
            r = giveout(em);
            rm->busy[r] = 1;
            asm_place(em, x->a, NULL, pl, sizeof pl);
            rm->busy[r] = 0;
            out(em, "        %s%d laddr %s\n", ty((int)x->a->size), r - E_W1 + 1, pl);
            out(em, "        w%d =: b.%d\n", r - E_W1 + 1, t[k]);
            rm->ent[r].kind = WH_CONST; /* not empty, and never taken for a value */
            rm->ent[r].var = NULL;
            rm->ent[r].val = NULL;
            rm->ent[r].at = em->pos;
            rm->zext[r] = 4;
        }
    }
    for (k = 0; k < 2; k++)
    {
        uint64_t off = k == 0 ? 20 : 44; /* R.24B, R.54B */
        if (t[k] >= 0)
        {
            load_frees(em);
            out(em, "        by bmove b.%d,r.%" PRIu64 ",$24\n", t[k], off);
        }
        else
        {
            array_param_addr(em, sd[k], off);
        }
    }
    {
        /* #MOVF leaves no value, and the next register given out is W1 although W1 was
         * stamped by the call of the statement before (QL14 line 13: W1 := 4B after line 11
         * left W1 the newest; QV14 line 13: W1 := address of x): W1 is made the oldest.
         * Limit: the routine of PLANC-500 G that does this was not read. */
        call_clobber(em);
        out(em, "        w1 := $%d\n", ((int)e->a->a->size * 65536) + 2);
        out(em, "        call ndlib_MOVF,$0\n");
        call_done(em);
        forget(rm, E_W1);
        rm->stamp[E_W1] = 0;
    }
    return 1;
}

static int val_text_move(emitter *em, const ir_expr *e)
{
    const ir_expr *src = e->a;
    const ir_expr *dst = e->b;
    char sa[96];
    char sb[96];
    char skip[24];
    int dst_row = 0;
    int src_row = 0;
    int wrow;
    int early_src = 0;
    int early_dst = 0;

    skip[0] = 0;
    if (e->shape == 3)
    {
        return val_plane_move(em, e); /* arrays of two dimensions (BUGS.md B34) */
    }
    if (!text_side_known(src, 0) || !text_side_known(dst, 1))
    {
        return 0;
    }
    /*
     * THE WORDS OF THE FRAME OF A PART OF A BYTES: EIGHT THAT STAY UNUSED, AND TWELVE
     *
     * Rule: a side that is a part "s(lowest:highest)" takes the eight bytes every built
     *   side takes and does not use them; its descriptor is built in a temporary of
     *   TWELVE bytes of its own (the first free one of that size, else a new one):
     *   the length in its first word, the address in its second.
     * Evidence: PLANC-500 G, tests/oracle/be TM03 (INIT asks for 74B bytes): the whole
     *   BYTES of line 12 has its descriptor at B.24B; the part of line 13 at B.34B
     *   (W2 =: B.40B; W3 =: B.34B) although B.24B is free; line 15, a part as the source
     *   and a whole BYTES as the target: the part at B.34B again, the target at B.50B -
     *   not B.24B, which the source took and left unused; line 19, a part on both sides:
     *   B.34B and B.60B.
     */
    if (row_array(src) && row_array(dst) && (src->a->size == 1 || dst->a->size == 1))
    {
        limit_hit("a text move with a row of an array of BYTES on both sides (BUGS.md T15: "
                  "not measured)");
        return 1; /* taken: nothing is written for it */
    }
    /*
     * A ROW OF AN ARRAY OF HALFWORDS OR WORDS ON ONE SIDE OR BOTH (BUGS.md B33)
     *
     * Rule: every twelve bytes first, the source's then the target's, each built when it is
     *   taken (a row's descriptor, or a part of halfwords or words); then the eights, the
     *   source's then the target's (a row's filled from its twelve, a part's left unused);
     *   IF < GO past the move behind the last of them.
     * Evidence: PLANC-500 G, tests/oracle/gen GEN21 line 39 (row into row: twelves B.44B,
     *   B.60B, eights B.24B, B.34B); exp QV10 line 9 (ia(1:4) =: m(2): the part at B.24B, the
     *   row at B.40B, the part's unused eight B.54B, the row's B.64B, IF < GO), line 10 (row
     *   into row), line 11 (m(0) =: ia(2:5): row B.24B, part B.40B, the row's eight B.54B,
     *   IF < GO behind its W INCR); QV11 (INTEGER2), QV12 (a row named with a data-element).
     *   A row of BYTES (BUGS.md T15) keeps the order measured for it (BR01, BR02).
     */
    wrow = (row_array(src) && src->a->size != 1) || (row_array(dst) && dst->a->size != 1);
    if (wrow && row_array(src))
    {
        /* the twelve bytes a part takes (GEN21 line 39: B.44B and B.60B of line 38) */
        src_row = temp_take(em, 12);
        row_desc_build(em, src, src_row);
    }
    else if (wrow && part_twelve_first(src))
    {
        int d = text_side_sub(em, src, src->a->kind == IRX_SUB_ARR ? -1 : temp_take(em, 12));
        snprintf(sa, sizeof sa, "b.%d", d);
        early_src = 1;
    }
    if (row_array(dst))
    { /* its twelve bytes first (row_side_finish) */
        dst_row = wrow ? temp_take(em, 12) : desc_take(em);
        row_desc_build(em, dst, dst_row);
    }
    else if (wrow && part_twelve_first(dst))
    {
        int d;
        if (dst->a->kind == IRX_SUB_ARR)
        {
            limit_hit("a part of a part as the target of a move (not measured)");
            return 1; /* taken: nothing is written for it */
        }
        d = text_side_sub(em, dst, temp_take(em, 12));
        snprintf(sb, sizeof sb, "b.%d", d);
        early_dst = 1;
    }
    if (early_src)
    {
        (void)temp_take(em, 8); /* the part's eight, unused (QV10 line 9: B.54B) */
    }
    /*
     * THE TWELVE BYTES OF EVERY PART OF A BYTES ARE TAKEN BEFORE ANY EIGHT
     *
     * Rule: when a side is a part of a BYTES, s(lowest:highest), the twelve bytes of its
     *   descriptor are taken first - the source's, then the target's - and only then
     *   the eight bytes each side takes (the source's, then the target's).
     * Evidence: PLANC-500 G, tests/oracle/dcl K4P401, "s(1:3) =: t(1:3)" as the first
     *   move of the routine: the source's descriptor at B.24B, the target's at B.40B
     *   (twelve behind it), the eights behind those. tests/oracle/be TM03 lines 13, 15
     *   and 19 give the same places in this order as in the order eight-then-twelve
     *   per side that was here before (B.34B; B.34B and B.50B; B.34B and B.60B).
     */
    {
        int src12 = -1;
        int dst12 = -1;
        if (src->kind == IRX_SUB_ARR && !row_array(src) && !part_twelve_first(src) &&
            text_side_built(src))
        {
            src12 = temp_take(em, 12);
        }
        if (dst->kind == IRX_SUB_ARR && !row_array(dst) && !part_twelve_first(dst) &&
            text_side_built(dst))
        {
            dst12 = temp_take(em, 12);
        }
        if (row_array(src) && !wrow)
        { /* a row of BYTES: its twelve bytes here (BR01 line 15) */
            src_row = desc_take(em);
            row_desc_build(em, src, src_row);
        }
        if (!early_src)
        {
            text_move_src(em, src, src_row, src12, sa, sizeof sa);
        }
        if (early_dst)
        {
            /* the part's eight, unused; IF < GO behind the source's W INCR (QV10 line 11) */
            (void)temp_take(em, 8);
            snprintf(skip, sizeof skip, "M%d", own_label(em));
            out(em, "        if < go %s\n", skip);
        }
        else
        {
            text_move_dst(em, dst, dst_row, dst12, sb, skip);
        }
    }
    /*
     * A PART OF HALFWORDS OR WORDS, OR A PART OF A PART: its twelve bytes are taken first
     *   and the eight that every built side takes (and does not use) only behind the
     *   target's descriptor.
     * Evidence: PLANC-500 G - tests/oracle/dcl K4P402, QD42, exp QE50: the source's
     *   descriptor at B.24B, the target's at B.40B, and INIT's frame 74B (two times eight
     *   bytes behind B.54B); dcl K4P411, K4P412: inner part B.24B, outer B.40B, frame 74B;
     *   gen GEN21 line 38: B.44B and a new B.60B with the eights of B.24B and B.34B.
     */
    if (part_twelve_first(src) && !early_src)
    {
        (void)temp_take(em, 8);
    }
    if (part_twelve_first(dst) && !early_dst)
    {
        (void)temp_take(em, 8);
    }
    savrg(em, E_W1); /* 3 */
    savrg(em, E_W1 + 1);
    out(em, "        w1 clr\n");
    out(em, "        w2 clr\n");
    /* BY SMOVE for BYTES, H SMOVE and W SMOVE for arrays of halfwords and words
     * (tests/oracle/be WM01 lines 24, 26, 28 and 19) */
    out(em, "        %s smove %s,%s\n", ty((int)dst->a->size), sa, sb);
    if (skip[0])
    {
        out(em, "%s:\n", skip);
    }
    text_move_forget(em, src, dst);
    return 1;
}

/*
 * INSERT, APPEND AND REMOVE ON A LIST (RM 5986-6073; ir.h, IRX_LIST_*)
 *
 * Rule: W2 := the address of the head, W1 := the record pointer - both loaded again,
 *   whatever a register holds - and then
 *     INSERT   W TEST W1; IF = GO over; W MOVE W2.0B,W1.link; W1 =: W2.0B
 *     APPEND / REMOVE   W3 := link offset; CLRK; CALL #APPD / #REMV; IF K RET
 *   (or the handler's call, after_call). The address of the head goes first.
 * Why: PLANC-500 G writes that. The old code worked the head out in W1, saved it in a
 *   word of the frame and moved it to W2 afterwards.
 * Evidence: tests/oracle/be BE41 line 22 and BE42 line 22 (W2 := head; W1 := q; W3 := 4B;
 *   CLRK; CALL #REMV,0B; IF K RET), BE19 lines 37 and 40 (INSERT: W2 := head; W1 := q;
 *   IF = GO; W MOVE W2.0B,W1.4B; W1 =: W2.0B). In BE41 line 31 "ADDR n1 =: q; q APPEND"
 *   the real compiler loads q again although W1 =: q has just stored it: the statement
 *   starts with every register forgotten.
 * Limit: only operands with no call in them (plain_expr); returns 0 for the rest, which
 *   stay the old code's. What the registers hold behind the statement is forgotten: INSERT
 *   writes through W2, and the routines of the library change what they like.
 */
static int val_list(emitter *em, const ir_expr *e)
{
    value vb;
    value va;
    value vo;
    int i;
    if (!plain_expr(e->a) || !plain_expr(e->b))
    {
        return 0;
    }
    forget_everything(em);
    eval_src(em, e->b, &vb);
    load_value(em, &vb, E_W1 + 1);
    consume(em, &vb);
    rm_of(em)->busy[E_W1 + 1] = 1;
    eval_src(em, e->a, &va);
    load_value(em, &va, E_W1);
    consume(em, &va);
    rm_of(em)->busy[E_W1 + 1] = 0;
    if (e->kind == IRX_LIST_INSERT)
    {
        int n = own_label(em);
        /* no W TEST: the load of a data-element into W1 sets the condition (BE19 line
         * 37). Another source of the pointer was not measured and keeps the test. */
        if (!is_place(e->a))
        {
            out(em, "        w test r1\n");
        }
        out(em, "        if = go M%d\n", n);
        out(em, "        w move r2.0,r1.%" PRId64 "\n", (int64_t)e->value);
        out(em, "        w1 =: r2.0\n");
        out(em, "M%d:\n", n);
        forget_everything(em);
        return 1;
    }
    memset(&vo, 0, sizeof vo);
    vo.kind = V_CONST;
    vo.k = e->value;
    vo.size = 4;
    load_value(em, &vo, E_W1 + 2);
    consume(em, &vo);
    /* the registers are saved as before any call, but W1 is NOT stamped: the library
     * gives no out-value, and the next value of the program goes into W1 again (BE41
     * line 31: ADDR n2 =: q behind a q APPEND is W1 := address; W1 =: q) */
    for (i = E_W1; i <= E_W4; i++)
    {
        savrg(em, i);
    }
    out(em, "        clrk\n");
    out(em, "        call ndlib_%s,$0\n", e->kind == IRX_LIST_APPEND ? "APPD" : "REMV");
    call_done(em);
    /* "IF K RET" under a handler too: the two routines never take the error exit, and
     * PLANC-500 G does not write the handler's call there (BE41 line 22, in a routine
     * with ON ROUTINEERROR; ir.h, IRX_LIST_*) */
    after_call(em, 0, e->leave_slot);
    return 1;
}

/*
 * "p IN head:link" IN A CONDITION (lower.c in_pointer_range; ir.h, IRX_LIST_IN)
 *
 * Rule: W2 := the address of head (LADDR when a register holds head, as any ADDR),
 *   W1 := p, W3 := the link offset; CLRK; CALL #NIP,0B; IF K RET; W TEST W1; IF = GO.
 *   Each of W2, W1, W3 is emptied (SAVRG) just before it is loaded, in that order, so a
 *   value that is in the very register it goes to is loaded again, and one in another
 *   register is copied.
 * Evidence: PLANC-500 G, tests/oracle dcl K4P347 (W1 held h: W2 LADDR h), K4P350 (p
 *   in W4: W1 := W4), K4P353 (W1 held p after "h =: p": W2 := address, W1 := p loaded
 *   again from memory), exp QG19 (p in W3: W1 := W3, then W3 := 4B); the same reload in
 *   front of #APPD (tests/oracle be BE41 line 33: W1 := q right behind W1 =: q).
 * Limit: the emptying order is what these listings show; the routine of the real compiler
 *   that writes the call of #NIP was not read. A head held in W2 or W3 was not measured.
 */
static void val_list_in(emitter *em, const ir_expr *e, const char *target, label_state *ls,
                        int when)
{
    value vb;
    value va;
    value vo;
    savrg(em, E_W1 + 1);
    eval_src(em, e->b, &vb);
    load_value(em, &vb, E_W1 + 1);
    consume(em, &vb);
    rm_of(em)->busy[E_W1 + 1] = 1;
    savrg(em, E_W1);
    eval_src(em, e->a, &va);
    load_value(em, &va, E_W1);
    consume(em, &va);
    rm_of(em)->busy[E_W1 + 1] = 0;
    savrg(em, E_W1 + 2);
    memset(&vo, 0, sizeof vo);
    vo.kind = V_CONST;
    vo.k = e->value;
    vo.size = 4;
    load_value(em, &vo, E_W1 + 2);
    consume(em, &vo);
    call_clobber(em);
    out(em, "        clrk\n");
    out(em, "        call ndlib_NIP,$0\n");
    call_done(em);
    after_call(em, 0, e->leave_slot);
    out(em, "        w test r1\n");
    forget(rm_of(em), E_W1);
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
    jump_note(em, ls);
}

/* Writes the statement if it is one this file knows; returns 0 for one that is not built
 * (gen_statement_1 then stops the compile by name). */
/*
 * THE BOUNDS OF "NEW type (lo:hi)": WORKED OUT FIRST, THEN MOVED INTO THE DESCRIPTOR
 *
 * Rule: a bound that is no constant and no data-element is worked out first, the lowest
 *   before the highest, and each result that is in a register is stored into a new word
 *   of the pool (W1 =: B.40B) - nothing is stored into the descriptor yet. Then the lowest
 *   and the highest are moved into the descriptor words, each with MOVE from its source
 *   (a constant, a data-element or the saved word), also 0 and 1:
 *       call cnt(3); W1 =: B.40B; W MOVE 1B,B.30B; W MOVE B.40B,B.34B
 *   A result that waited over a second call was saved by that call (call_clobber), so it
 *   is not stored again. The words are not given back inside the statement: the result of
 *   the NEW call comes behind them.
 * Why / evidence: PLANC-500 G, probes tests/oracle/be OC02 (the highest has a call), OD01
 *   (both have), OD02 (the lowest), OD03 (a data-element lowest), OD04 (a call and an add),
 *   OD06 (an add in the lowest, no call), OD05 (constants 1 and 0: MOVE both times, and
 *   the three descriptor words of the first NEW are used again by the second).
 * Limit: measured for bounds that are constants, data-elements, calls, and one operation.
 *   The two statements are the lowest-store and the highest-store of lower_desc_store
 *   (ir.h, new_range); this routine writes both.
 */
static void val_new_range(emitter *em, const ir_expr *lo_st, const ir_expr *hi_st)
{
    value v[2];
    const ir_expr *st[2];
    char src[96];
    char dst[96];
    int i;

    st[0] = lo_st;
    st[1] = hi_st;
    for (i = 0; i < 2; i++)
    {
        eval(em, st[i]->a, &v[i]);
    }
    for (i = 0; i < 2; i++)
    {
        if (v[i].kind == V_REG)
        {
            savrg(em, v[i].reg); /* W1 =: B.40B; the value is now the word */
        }
    }
    for (i = 0; i < 2; i++)
    {
        out(em, "        w move %s,%s\n", src_text(em, &v[i], src, sizeof src),
            operand(st[i]->b, dst, sizeof dst));
        write_note(em, st[i]->b);
    }
}

/*
 * THE ENTRY, THE RETURN AND THE END OF A HANDLER OR OF THE BODY OF A FOR OVER A LIST
 *
 * Rule: both are local subroutines that live in the frame of the routine around them
 *   (ENTD; L =: B.slot ... CLRK; JUMPG B.slot). What the register memory knows of the
 *   registers is:
 *     entry   (handler or body)   every entry and every stamp is cleared: the text is
 *                                 reached from CALLs, never from the code in front;
 *                                 a handler then writes W1 =: B.x (the error value) and
 *                                 W1 holds that data-element, with NO stamp
 *     return  of a handler        nothing changes
 *     end     of a handler        nothing changes: the label behind it (the GO around the
 *                                 handler lands there) keeps what is the same at both
 *     return and end of a body    every entry and every stamp is cleared again (the body
 *                                 of a FOR over a list ends like a routine: GENFEND)
 *   The pool of temporaries is the one of the routine: a handler may use the words the
 *   code in front of it used (it is called only from the statements behind its ENDON),
 *   and the words it took for part results are FREE AGAIN for the code behind it - so a
 *   statement behind the handler keeps a part result in the very word the handler uses
 *   for its own, and when the handler runs in the middle of that statement it overwrites
 *   the part result. The body of a FOR over a list shares every word with the code in
 *   front of it and behind it (it is called only by the head of its own FOR).
 * COPIED FROM PLANC-500 G, AGAINST WHAT THE STATEMENT MEANS (owner's rule of 2026-10-13;
 *   card R7; BUGS.md C9): tests/oracle/be FL04 - handler "f(m) + f(m + 2) =: t", behind it
 *   "f(m + 10) + bad(7) =: s" with bad leaving through its error exit: both part results
 *   are W1 =: B.44B, the real program prints 14 for s where 14 + 10 is 24. FL05 - a
 *   handler with two part results one after the other, a statement with two behind it,
 *   and a routine with two handlers: every part result of the first routine is B.44B,
 *   the second handler's return address is L =: B.44B and its part result B.50B, as is
 *   the part result of the statement behind it; the real program prints 28 18 78 31 10
 *   12. Until card R7 ours kept the words a handler took away from the code behind it
 *   (a mark "handler_high") and printed 24 for FL04.
 *   docs/be-nd500/byte-differences.md 32.
 * Why: PLANC-500 G has one pool for a whole routine (0800B6D1) and no fence: its tables are
 *   cleared at the entry of a local subroutine by the real compiler itself. The addresses
 *   earlier rounds read for this belong to the HANDLER and to the FOR over a list, NOT to a
 *   routine declared inside a routine (read again in round seventeen, card T2, section
 *   22.5 of docs/be-nd500/byte-differences.md): 0801444D and 08014456 lie in the entry of
 *   a handler (080143C4 to 08014461; it stores through ASSM and sets the entry of W1
 *   without touching the table of stamps 0800B720; it also writes ENTD, from its own
 *   copy of the bytes 9C FD C0 at 0800BF08); GENFEND 08019D01 (the end of the body of a
 *   FOR) and the label GENLDEF 0801A0F9 are run by the probes with a FOR over a list or a
 *   handler (BE16, FL01, BE15 line 68) and by no probe that has only a routine inside a
 *   routine (GEN07: 0 hits of each).
 *   The entry of a ROUTINE INSIDE A ROUTINE is the routine at 08013F40: it clears 0800B6F0
 *   and 0800B720 itself, sets the flag 0800B6BC and writes the records for ENTD and
 *   L =: (bytes 9C FD C0 at 0800BEE0). Its return is 08014035 (CLRK; JUMPG) and its end
 *   08014139. Handler and FOR over a list never run these three (0 hits in BE16, FL01).
 *   The addresses read in the disassembly of the compiler (nd500/planc-500-g00.asm): 08013F40
 *   ents #36; 08013F4A and 08013F50 w stz 0800B6F0 and 0800B720 (loop of 11, 08013F56);
 *   08013F5A w set1 0800B6BC; 08014035 ents #32; 08014139 ents #20. The bytes 9C FD C0 lie
 *   at 0800BEE0 and 0800BF08 of the data part of nd500/planc-500-g00.dom (file offset
 *   0x27000 + the address).
 *   Round fifteen MOVED the behaviour of the old statement code into the register memory
 *   unchanged - the 258 probes and the corpus give the same bytes - and the rules above are
 *   what the listings below show.
 * Evidence: tests/oracle/be FL01 "hand", FL02 "lst" and "hlimit" (line 17: W1 := m;
 *   W1 + 1B; W1 =: B.50B), FL03 "lstp", BE16 "tmp" (lines 32 to 35: behind a handler the
 *   four sums of the RETURN take W2, W3, W4 and then W1), HST02.
 * Limit: no RETURN with a value stands in a handler or in the body of a FOR over a list
 *   in any probe or corpus program; it stops the compile by name. Before round fifteen
 *   these three statements were written between two fences by the old statement code;
 *   the text and the tables are the same as then (the 253 probes and the chat programs
 *   give the same bytes).
 */
static int for_list_slot(const emitter *em, uint32_t slot);

/* val_sub: the entry of a handler or of the body of a FOR over a list. */
static void val_sub_entry(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    char a[96];
    int i;
    int kind;

    if (em->sub_depth >= (int)sizeof em->sub_kind)
    {
        limit_routine("more local subroutines inside each other than the back end has "
                      "room for");
        return;
    }
    for (i = E_W1; i <= E_W4; i++)
    {
        savrg(em, i);
    }
    forget_everything(em);
    kind = s->e ? 1 : for_list_slot(em, s->slot) ? 2 : 0;
    em->sub_kind[em->sub_depth++] = (uint8_t)kind;
    if (s->e && !em->handler_depth)
    {
        em->handler_depth = em->sub_depth;
    }
    else if (kind != 2)
    {
        em->temp_floor = em->max_temps;
    }
    out(em, "L%d:\n", em->label_base + s->label);
    out(em, "        entd\n");
    out(em, "        l =: b.%" PRIu64 "\n", (uint64_t)s->slot);
    if (s->e)
    { /* W1 =: B.14B, the error value (CP 6.7) */
        out(em, "        w1 =: %s\n", operand(s->e, a, sizeof a));
        if (is_place(s->e))
        {
            remember(rm, E_W1, s->e);
        }
        /* the host's copy of W1 is the error value here (emit_c.c, IRS_SUB_ENTRY) */
        ir_facts_add(fact_sink, s, IR_FACT_KEEP, E_W1, 4, NULL);
        rm->kept[E_W1] = 1;
    }
}

/* val_sub: the return of a handler or of the body of a FOR over a list. */
static void val_sub_return(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    int i;
    int kind;

    if (s->e)
    {
        limit_hit("a value returned from a handler or from the body of a FOR over a "
                  "list is not built");
    }
    if (em->sub_depth <= 0)
    {
        limit_hit("a return of a local subroutine that has no entry");
        return; /* there is no entry of sub_kind to read */
    }
    kind = em->sub_kind[em->sub_depth - 1];
    if (kind != 1)
    {
        for (i = E_W1; i <= E_W4; i++)
        {
            savrg(em, i);
        }
        forget_everything(em);
    }
    else if (fact_sink)
    {
        /* A handler returns with the registers as it leaves them, and the statement it
         * served goes on with W1 as the value of the call that failed (FL04). The host
         * takes its copy of W1 - or stops by name when W1 was not followed. */
        if (rm->kept[E_W1])
        {
            ir_facts_add(fact_sink, s, IR_FACT_FROM, E_W1, 0, NULL);
        }
        else if (rm->native_w1)
            ; /* what the last call left: planc_w1 has it */
        else
        {
            ir_facts_add(fact_sink, s, IR_FACT_STOP, E_W1, 0,
                         "a handler that leaves a value in W1 the host back end was not "
                         "told (docs/host/register-memory-on-host.md)");
        }
    }
    if (s->label)
    {
        out(em, "        clrk\n"); /* CP 2.4 */
    }
    out(em, "        jumpg b.%" PRIu64 "\n", (uint64_t)s->slot);
}

/* val_sub: the end of a handler or of the body of a FOR over a list. */
static void val_sub_end(emitter *em)
{
    int i;
    int kind;

    if (em->sub_depth <= 0)
    {
        limit_hit("the end of a local subroutine that has no entry");
        return; /* there is no entry of sub_kind to read */
    }
    kind = em->sub_kind[em->sub_depth - 1];
    if (kind != 1)
    {
        for (i = E_W1; i <= E_W4; i++)
        {
            savrg(em, i);
        }
        forget_everything(em);
    }
    if (em->handler_depth && em->handler_depth == em->sub_depth)
    {
        em->handler_depth = 0; /* its words are free for the code behind it (the head) */
    }
    else if (kind != 2)
    {
        em->temp_floor = em->max_temps;
    }
    em->sub_depth--;
}

static int val_sub(emitter *em, const ir_stmt *s)
{
    switch (s->kind)
    {
    case IRS_SUB_ENTRY:
        val_sub_entry(em, s);
        return 1;
    case IRS_SUB_RETURN:
        val_sub_return(em, s);
        return 1;
    case IRS_SUB_END:
        val_sub_end(em);
        return 1;
    default:
        return 0;
    }
}

static int val_eval_early(emitter *em, const ir_stmt *s)
{
    char a[96];
    char b[96];
    value v;

    if (!s->e)
    {
        return 1;
    }
    /*
     * A CONSTANT AS A STATEMENT WRITES NOTHING
     *
     * Rule: an expression that is a constant and stores nothing ("12" on a line of its
     *   own) gives the warning EXPRESSION DOES NOT STORE A VALUE and no code at all.
     * Why / evidence: tests/oracle/pre MAC25 line 11 (a macro that leaves "12" in front
     *   of "3 =: a"): the real listing has OUTPUT's IF K RET at 56B and the next
     *   instruction, W MOVE 3B, at 57B. Before round fifteen the old statement code
     *   loaded the constant into W1 here.
     * Limit: only a constant; another expression that stores nothing never reaches
     *   this back end (the front end drops it: DCL25, DCL33, STO05 and others).
     */
    if (s->e->kind == IRX_CONST)
    {
        return 1;
    }
    if (s->e->kind == IRX_STORE && s->e->new_range == 2)
    {
        return 1; /* written with the lowest bound (val_new_range) */
    }
    if (s->e->kind == IRX_STORE && s->e->new_range == 1 && s->next && s->next->e &&
        s->next->e->kind == IRX_STORE && s->next->e->new_range == 2)
    {
        val_new_range(em, s->e, s->next->e);
        return 1;
    }
    if (s->e->kind == IRX_STORE && s->e->shape == 0 && s->e->b->kind == IRX_AT &&
        s->e->b->from_using && (s->e->a->kind == IRX_ADD || s->e->a->kind == IRX_SUB) &&
        s->e->a->size == s->e->b->size && s->e->a->a->kind == IRX_AT &&
        s->e->a->a->a->kind == s->e->b->a->kind && s->e->a->a->a->var == s->e->b->a->var &&
        s->e->a->a->a->value == s->e->b->a->value && s->e->a->a->value == s->e->b->value &&
        s->e->a->a->size == s->e->b->size && s->e->a->a->from_using &&
        s->e->a->b->size == s->e->b->size &&
        (s->e->a->b->kind == IRX_CONST || is_operand(s->e->a->b, (int)s->e->b->size)) &&
        s->e->b->size == 4 && s->e->b->shape == 1 && ptr_is_leaf(s->e->b))
    {
        /*
         * A COMPONENT NAMED ALONE INSIDE USING IS ADDED TO IN PLACE
         *
         * Rule: "num + 100 =: num" inside USING is R := hidden pointer; W ADD2 R.0B,144B
         *   (and SUB2 for -). The same component written "gp.num + 100 =: gp.num"
         *   is loaded, added to and stored.
         * Why / evidence: PLANC-500 G, probe tests/oracle/exp USE06 line 16 against
         *   tests/oracle/be IP02 and RC03. The real compiler treats the name of a
         *   USING as the place itself where it treats "pointer.component" as a
         *   component of a record.
         * Limit: a word, an operand that is a constant or a data-element of the
         *   same size, + and - only (as the in-place add of a data-element); the
         *   place is forgotten everywhere after it (store_note).
         */
        const ir_expr *pl = s->e->b;
        asm_place(em, pl, place_inner(em, pl), a, sizeof a);
        eval(em, s->e->a->b, &v);
        out(em, "        w %s %s,%s\n", s->e->a->kind == IRX_ADD ? "add2" : "sub2", a,
            src_text(em, &v, b, sizeof b));
        consume(em, &v);
        store_note(em, pl);
        return 1;
    }
    return -1;
}

static int val_eval_store(emitter *em, const ir_stmt *s)
{
    char a[96];
    char b[96];
    value v;
    int form;

    if (s->e->kind == IRX_STORE && s->e->b->kind != IRX_BIT)
    {
        form = in_place_form(s->e);
        if (form)
        {
            /* X INCR / X DECR / X ADD2 on the place (see gen_effect). The place is
             * written: the registers forget it, the entries "last stored with 0" and
             * "last stored with 1" do not - as the real compiler
             * (write_note_in_place, probes RM07 and RM07A to RM07C). */
            operand(s->e->b, a, sizeof a);
            if (form >= 3)
            {
                /* The place is forgotten BEFORE the operand is read: "r + r =: r" with r
                 * in a register is F ADD2 r,r from memory, not Fn (probes tests/oracle/real
                 * RL02 line 14 for a REAL and RL06 line 8 for an INTEGER; the operand
                 * "s" of "r + s =: r" is still taken from its register, RL04 line 7).
                 * write_note_in_place is called again below, which changes nothing. */
                write_note_in_place(em, s->e->b);
                eval(em, s->e->a->b, &v);
                out(em, "        %s %s %s,%s\n", tyr((int)s->e->b->size, s->e->b->real),
                    form == 3   ? "add2"
                    : form == 4 ? "sub2"
                    : form == 5 ? "mul2"
                                : "div2",
                    a, src_text(em, &v, b, sizeof b));
            }
            else
            {
                out(em, "        %s %s %s\n", tyr((int)s->e->b->size, s->e->b->real),
                    form == 1 ? "incr" : "decr", a);
            }
            write_note_in_place(em, s->e->b);
            return 1;
        }
        val_store(em, s->e, NULL);
        if (s->e->b->forget_r)
        {
            forget(rm_of(em), E_R); /* ir.h, forget_r (probe AP04) */
        }
        return 1;
    }
    return -1;
}

static int val_eval_bits_calls(emitter *em, const ir_stmt *s)
{
    char a[96];
    value v;

    if (s->e->kind == IRX_STORE && s->e->b->kind == IRX_BIT && s->e->a->kind == IRX_CONST)
    {
        /* "member INSERT set" / "member REMOVE set": BI SET1 set(Wn) / BI STZ set(Wn)
         * (CP 9.2 lines 23 and 24; bit_operand has the rule and the probes). The set
         * is written: bit_store_note. */
        out(em, "        bi %s %s\n", s->e->a->value ? "set1" : "stz",
            bit_operand(em, s->e->b, a, sizeof a));
        bit_store_note(em, s->e->b->a);
        return 1;
    }
    if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && s->e->b->kind == IRX_BITFIELD)
    {
        packed_incr(em, s->e, 0, &v); /* GETBF, + 1B, PUTBF; the value is unused */
        consume(em, &v);
        return 1;
    }
    if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && s->e->b->in_packed_rec &&
        s->e->b->size < 4)
    {
        val_packed_incr(em, s->e, &v); /* GETBF, + 1B, PUTBF, SHA SHA */
        consume(em, &v);
        return 1;
    }
    if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && s->e->b->kind != IRX_BIT)
    {
        /* also on an element or a component (probe PT02 lines 30 and 32:
         * W INCR ia(W1), W INCR R.4B:S) */
        const ir_expr *pl = elem_form(s->e->b); /* ir.h, shape 3 on IRX_AT */
        asm_place(em, pl, place_inner(em, pl), a, sizeof a);
        out(em, "        %s %s %s\n", tyr((int)pl->size, pl->real),
            s->e->kind == IRX_INCR ? "incr" : "decr", a);
        /* a plain data-element keeps its entries "last stored with 0 / 1"
         * (write_note_in_place); an element or a component is noted as any store */
        if (pl->kind == IRX_VAR || pl->kind == IRX_LOCAL)
        {
            write_note_in_place(em, pl);
        }
        else
        {
            store_note(em, pl);
        }
        return 1;
    }
    if (s->e->kind == IRX_CALL && call_is_plain(s->e))
    {
        val_call(em, s->e, NULL);
        return 1;
    }
    if (s->e->kind == IRX_CALL && std_call_plain(s->e))
    {
        val_std_call(em, s->e, NULL);
        return 1;
    }
    if (s->e->kind == IRX_MON_CALL && mon_call_plain(s->e))
    {
        val_mon_call(em, s->e);
        return 1;
    }
    return -1;
}

static int val_eval_rest(emitter *em, const ir_stmt *s)
{
    value v;

    if (s->e->kind == IRX_CHANGE &&
        (is_place(s->e->b) || s->e->b->kind == IRX_BITFIELD ||
         (!packed_is(elem_form(s->e->b)) &&
          (elem_form(s->e->b)->kind == IRX_ELEM || elem_form(s->e->b)->kind == IRX_AT ||
           (s->e->b->kind == IRX_VAR && s->e->b->shape == 1)))))
    {
        eval(em, s->e, &v); /* see IRX_CHANGE in eval */
        consume(em, &v);
        return 1;
    }
    if (s->e->kind == IRX_SETOP)
    {
        val_setop(em, s->e); /* AND, OR, XOR, NOT of sets of more than a word */
        return 1;
    }
    if (s->e->kind == IRX_COPY)
    {
        return val_copy(em, s->e); /* a record into a record; 0: the old code writes it */
    }
    if (s->e->kind == IRX_DISPOSE && plain_expr(s->e->a))
    {
        /* W1 := pointer; CALL #DISPOSE,0B; IF K RET (BE19 line 69). The pointer is
         * loaded into W1 whatever a register holds, like the in-value of a call. */
        eval_src(em, s->e->a, &v);
        /*
         * DISPOSE LOADS W1 ALSO WHEN W1 HOLDS THE POINTER
         *
         * Rule: W1 := pointer is written in front of CALL #DISPOSE even when W1 already
         *   holds the pointer: what W1 is known to hold is forgotten first.
         * Evidence: PLANC-500 G, tests/oracle/exp QH16 ("ADDR n =: q; DISPOSE q": W1 =: q
         *   then W1 := q) and QV07 ("q =: p" is W1 =: p with no load - W1 is known to
         *   hold q - and "DISPOSE q" behind it is W1 := q again).
         * Limit: with the pointer in another register than W1 the copy from that
         *   register is written (load_value); that case was not measured.
         */
        forget(rm_of(em), E_W1);
        load_value(em, &v, E_W1);
        consume(em, &v);
        call_clobber(em);
        out(em, "        call ndlib_DISPOSE,$0\n");
        call_done(em);
        /* IF K RET also while a handler is in force: the handler is NOT called for
         * DISPOSE (the note at the call of #NEW in eval; tests/oracle/be ND01 lines
         * 30 and 31) */
        after_call(em, 0, s->e->leave_slot);
        return 1;
    }
    if (s->e->kind == IRX_LIST_INSERT || s->e->kind == IRX_LIST_APPEND ||
        s->e->kind == IRX_LIST_REMOVE)
    {
        return val_list(em, s->e);
    }
    if (s->e->kind == IRX_FILL)
    {
        return val_fill(em, s->e);
    }
    if (s->e->kind == IRX_TEXT_MOVE)
    {
        return val_text_move(em, s->e);
    }
    if (plain_expr(s->e))
    {
        /*
         * AN EXPRESSION THAT STORES NOTHING IS WORKED OUT AND DROPPED
         *
         * Rule: "a + 1" or "b = a + 1" as a statement (the warning EXPRESSION DOES NOT
         *   STORE A VALUE) is worked out as any value is, and the result is left
         *   where it ends: W1 := a; W1 + 1 - a relation in a word of the frame
         *   (W STZ B.t; W COMP2; IF GO; W SET1 B.t).
         * Evidence: PLANC-500 G, tests/oracle/be NS01 (the tutorial program T0309)
         *   lines 10 to 12 in a routine (W1 := v; W1 * 2B - W2 := k; W2 - v - W STZ
         *   B.34B; W COMP2 v,k; IF = GO; W SET1 B.34B) and 17, 18 in the main program.
         * Limit: an expression with no call in it (plain_expr); one with a call stops
         *   by name below (not measured).
         */
        eval(em, s->e, &v);
        consume(em, &v);
        return 1;
    }
    return 0;
}

static int val_eval(emitter *em, const ir_stmt *s)
{
    int res;

    res = val_eval_early(em, s);
    if (res >= 0)
    {
        return res;
    }
    res = val_eval_store(em, s);
    if (res >= 0)
    {
        return res;
    }
    res = val_eval_bits_calls(em, s);
    if (res >= 0)
    {
        return res;
    }
    return val_eval_rest(em, s);
}

/* A number outside -128 to 127 in a place that a typed word writes to ("w add2 $500,d_N"):
 * PLANC-500 G writes a constant of three bytes to 16 bits and five beyond, whatever the
 * type letter (probes ASP57, ASP59, ASP65; the words: jumps.c nd500_written_places);
 * nd500-as sizes an unmarked constant by the type, so ":h" or ":w" is put behind it. */
static void asm_size_written_constants(char *line, size_t cap)
{
    char out_line[2048]; /* as long as the line of val_asm_stmt */
    size_t at = 0;
    size_t i = 0;
    int mask = nd500_written_places(line);
    int k = 0;
    int words = 0;

    if (!mask)
    {
        return;
    }
    /* copy the two words (type letter and word) as they stand */
    while (line[i] == ' ')
    {
        out_line[at++] = line[i++];
    }
    while (line[i] && words < 2 && at + 1 < sizeof out_line)
    {
        if (line[i] == ' ' && (i == 0 || line[i - 1] != ' '))
        {
            words++;
        }
        out_line[at++] = line[i++];
    }
    while (line[i] && at + 4 < sizeof out_line)
    {
        size_t b = i;
        size_t e;
        int depth = 0;
        while (line[i] && (line[i] != ',' || depth))
        {
            depth += line[i] == '(' ? 1 : line[i] == ')' ? -1 : 0;
            i++;
        }
        e = i;
        if (e - b + at + 4 >= sizeof out_line)
        {
            return; /* no room: the line stays as it is, unsized */
        }
        memcpy(out_line + at, line + b, e - b);
        at += e - b;
        if ((mask >> k) & 1 && line[b] == '$')
        {
            char *end = NULL;
            long v = strtol(line + b + 1, &end, 10);
            if (end == line + e && end != line + b + 1 && (v < -128 || v > 127))
            {
                memcpy(out_line + at, v >= -32768 && v <= 32767 ? ":h" : ":w", 2);
                at += 2;
            }
        }
        if (line[i] == ',')
        {
            out_line[at++] = line[i++];
        }
        k++;
    }
    out_line[at] = 0;
    if (at < cap)
    {
        memcpy(line, out_line, at + 1);
    }
}

static int val_asm_stmt(emitter *em, const ir_stmt *s)
{
    char a[96];

    /*
     * ONE INSTRUCTION OF AN INLINE ASSEMBLY LINE ($*, BUGS.md A1)
     *
     * Rule: written as it stands (s->text, src/planc/fe/asm500.inc): a data-element as an
     *   operand as any is (d_N for one of the module, B.offset for a parameter or a
     *   local), a number as a constant ($n), a label as L<n>. What the registers held
     *   is forgotten behind it: the line changes registers behind the compiler's back.
     *   A label the instruction jumps to is told that nothing is known (no jump of
     *   the intermediate form reaches it that could say more).
     * Evidence: PLANC-500 G, tests/oracle/pre ASM1 ("$* W1 := n; W1 + 1; W1 =: m",
     *   module data-elements, prints 21; the tutorial program T1605) and ASM3 (a
     *   parameter and a local: W1 := B.24B:S); ASM6 to ASM64 for the other forms
     *   (docs/measurements/inline-asm500-2026-10-19.md). All are the real object.
     * Limit: the forms parse_asm takes (src/planc/fe/parse.c); a place that is no
     *   data-element of a word stops here by name.
     */
    char line[2048]; /* a POLY of forty data-elements (ir.h IR_ASM_MORE) */
    size_t at = 0;
    const char *tx = s->text;
    for (; *tx; tx++)
    {
        if (at + sizeof a + 2 >= sizeof line)
        {
            limit_hit("an inline assembly instruction too long for the line buffer (BUGS.md A1)");
            break; /* the line is written as far as it goes; the statement is thrown away */
        }
        if (tx[0] == '%' && tx[1] >= '1' && tx[1] <= '9')
        {
            /* "%1" to "%4": e to e4; "%5" on: more[0] on, POLY only, up to "%40" (ir.h
             * IR_ASM_MORE, probes ASP109, ASP117, ASP122). The number ends at a comma or the
             * end of the text (asm500.inc a5_word_text). */
            unsigned k = (unsigned)(tx[1] - '0');
            const ir_expr *o;
            if (tx[2] >= '0' && tx[2] <= '9')
            {
                k = k * 10 + (unsigned)(tx[2] - '0');
                tx++;
            }
            o = k == 1   ? s->e
                : k == 2 ? s->e2
                : k == 3 ? s->e3
                : k == 4 ? s->e4
                : k - 5 < s->nmore ? s->more[k - 5]
                                   : NULL;
            if (!o || !is_place(o))
            {
                limit_hit("an inline assembly operand that is not a data-element (BUGS.md A1)");
                tx++; /* o may be NULL: no operand is written */
                continue;
            }
            operand(o, a, sizeof a);
            at += (size_t)snprintf(line + at, sizeof line - at, "%s", a);
            tx++;
        }
        else if (tx[0] == '%' && tx[1] == 'L')
        {
            at += (size_t)snprintf(line + at, sizeof line - at, "L%d", em->label_base + s->label);
            tx++;
        }
        else
        {
            line[at++] = *tx;
        }
    }
    line[at] = 0;
    asm_size_written_constants(line, sizeof line);
    {
        /* a long constant where a string word, BLADDR or RLADDR writes: as bytes
         * (emit.c raw_long_written_line, probe ASP71), and the 1987 words (probe ASP51) */
        rawbuf raw;
        const char *bytes = raw_long_written_line(line, &raw);
        int bad = 0;
        if (!bytes)
        {
            /* RPHS n, CALL n,m, ENTD ...: the words of one name (emit.c raw_plain_line,
             * probes ASP139, ASP140) */
            bytes = raw_plain_line(line, &raw, &bad);
            if (bad)
            {
                limit_hit("an operand of an inline assembly word of one name (RPHS, CALL, "
                          "ENTD ...) of a kind that was not measured (BUGS.md A1)");
            }
        }
        if (bytes)
        {
            out(em, "%s", bytes);
        }
        else
        {
            out(em, "        %s\n", line);
        }
    }
    forget_everything(em);
    if (s->label >= 0)
    {
        jump_note(em, label_of(em, s->label));
    }
    return 1;
}

static void val_case_tables(emitter *em, const ir_stmt *s, int n_lim, int n_tab)
{
    struct regmem *m = rm_of(em);
    char line[64];
    int i;

    /* the limit and the table wait for the label that ends the CASE */
    if (m->ncases >= limit_case_depth)
    {
        if (m->ncases >= (int)(sizeof m->cases / sizeof m->cases[0]))
        {
            /* no entry is left: the CASE could not be closed, so the rest of the routine
             * is not written */
            limit_routine("more than 64 CASE statements inside each other");
            return;
        }
        limit_hit("more than 64 CASE statements inside each other");
    }
    m->cases[m->ncases].end = (int)s->slot;
    m->cases[m->ncases].text = NULL;
    m->cases[m->ncases].len = m->cases[m->ncases].cap = 0;
    m->cases[m->ncases].limit_len = 0;
    if (n_lim >= 0)
    {
        snprintf(line, sizeof line, "vd_%d:   .byte %" PRId64 "\n", n_lim, (int64_t)s->e2->value);
        grow(&m->cases[m->ncases].text, &m->cases[m->ncases].len, &m->cases[m->ncases].cap, line,
             strlen(line));
        m->cases[m->ncases].limit_len = strlen(line);
    }
    for (i = 0; i < s->ntable; i++)
    { /* eight addresses to a line */
        if (i == 0)
        {
            snprintf(line, sizeof line, "vd_%d:   .long L%d", n_tab, em->label_base + s->table[i]);
        }
        else if (i % 8 == 0)
        {
            snprintf(line, sizeof line, "\n        .long L%d", em->label_base + s->table[i]);
        }
        else
        {
            snprintf(line, sizeof line, ", L%d", em->label_base + s->table[i]);
        }
        grow(&m->cases[m->ncases].text, &m->cases[m->ncases].len, &m->cases[m->ncases].cap, line,
             strlen(line));
    }
    grow(&m->cases[m->ncases].text, &m->cases[m->ncases].len, &m->cases[m->ncases].cap, "\n", 1);
    m->ncases++;
}

/*
 * CASE: ONE JUMP THROUGH A TABLE IN THE DATA AREA (CP 6.3; ir.h, IRS_CASE)
 *
 * Rule:
 *   selector of an enumeration     Wn := sel; JUMPG table(Wn)
 *   selector a one-byte number     BY COMP2 sel,limit; IF >> GO other;
 *                                  BYn := sel; JUMPG table(Wn)
 *     and when a register holds the selector already (it was just worked out
 *     and stored into its word of the frame): BYn COMP limit; IF >> GO other;
 *     JUMPG table(Wn).
 *   The limit - the highest value that has a group - is one BYTE in the data
 *   area, not a constant in the instruction. The table is one program address
 *   per value from 0 up. The limit byte, zero bytes to a multiple of four and the
 *   table are literals of the routine and lie where the ENDCASE stands in the
 *   order of the statements: behind the literals of the groups, and the table of
 *   a CASE inside a group in front of the outer one. The register is the one the
 *   ordinary load gives (GIREG). Behind the JUMPG nothing is known (GENJPL
 *   08019BFB clears every entry and stamp).
 * Why: PLANC-500 G writes that (CASE parser 08009752-08009B26; the selector is
 *   loaded through 0801436D, which calls the load routine 0801A5D7 with no wanted
 *   register). This emitter compared the selector with every value in turn: the
 *   same group is picked, with other bytes and no table in the data.
 * Evidence: tests/oracle/be CS02 line 9 (program 62B: BY COMP2 B.24B:S,limit;
 *   IF >> GO; BY2 := B.24B:S; JUMPG table(W2) - W1 held b; data 2324B: the byte 2,
 *   three zero bytes, three addresses) and line 21 (BY1); CS01 line 71
 *   ("CASE ra(a)": W4 := a; BY3 := ra(W4); BY3 =: B.24B:S; BY3 COMP limit;
 *   IF >> GO; JUMPG table(W3)); tests/oracle/gen GEN16 line 38 and be CS07 (an
 *   enumeration: W1 := c; JUMPG table(W1)); CS03 (where the tables lie among the
 *   literals).
 * What is ours alone, for the owner's limit:
 *   - A value without a group reaches the label `other` through the TABLE, with
 *     the selector's register loaded - after the IF >> GO told that label what
 *     the registers hold. So the label is told again at the JUMPG (jump_note
 *     keeps only what is the same at both). Whether PLANC-500 G does that was not
 *     read; without it a register the selector was loaded into would be taken
 *     for what it held before.
 * THE SELECTOR IS NOT CUT (card Q1B; owner rule 2026-10-13: copy the real compiler)
 *   Rule: no W AND 377B stands in front of the JUMPG. The compare above looks at
 *   the BYTE; the jump uses the WHOLE register. Evidence: probe MK01 (the value
 *   fits: 10 12 112 99 99, no mask in the real object) and MK02 (selector 257:
 *   the real program prints 11, then jumps through a word outside the table to
 *   address 0 and stops; the manual, 6.3, says the CASE is skipped or takes
 *   ELSE). A difference from the manual, written in
 *   docs/be-nd500/byte-differences.md section 24 and BUGS.md C8. In the chat
 *   client: 2146B and 2774B.
 * Limit: a selector of another size is never given to this place (lower_case).
 *   BYn COMP for a selector that a register holds follows the compare rule
 *   (GENRLOP, val_jump) and is measured only for the stored word of CS01.
 */
static int val_case_stmt(emitter *em, const ir_stmt *s)
{
    struct regmem *m = rm_of(em);
    value sel;
    char lim[24];
    char tab[24];
    char rn[16];
    int size = (int)s->e->size;
    int r;
    int i;
    int n_lim = -1;
    int n_tab;
    int other_used = 0;
    label_state *other = label_of(em, s->label);

    val_leaf(&sel, s->e);
    if (s->e2)
    {
        n_lim = em->descriptors++;
        snprintf(lim, sizeof lim, "vd_%d", n_lim);
        r = find_elem(m, s->e);
        if (r)
        {
            fact_read(em, s->e, r); /* the selector as the register holds it */
        }
        if (r)
        {
            out(em, "        %s comp %s\n", regname(size, r, rn, sizeof rn), lim);
        }
        else
        {
            out(em, "        %s comp2 %s,%s\n", ty(size), sel.text, lim);
        }
        out(em, "        if >> go L%d\n", em->label_base + s->label);
        jump_note(em, other);
        other_used = 1;
    }
    n_tab = em->descriptors++;
    snprintf(tab, sizeof tab, "vd_%d", n_tab);
    r = load_value(em, &sel, 0);
    out(em, "        jumpg %s(r%d)\n", tab, r - E_W1 + 1);
    for (i = 0; i < s->ntable; i++)
    {
        if (s->table[i] == s->label)
        {
            other_used = 1;
        }
    }
    if (other_used)
    {
        jump_note(em, other); /* reached through the table too: see above */
    }
    else if (other)
    {
        other->unused = 1; /* no way leads to it: IRS_LABEL */
    }
    forget_everything(em);
    val_case_tables(em, s, n_lim, n_tab);
    return 1;
}

static int val_label_stmt(emitter *em, const ir_stmt *s);

/* A label marked slot = 1 whose code in front ends in a GO (val_label_stmt): the label is
 * defined as any other, then the label behind it is told what the registers hold at it, as
 * code that falls into that label from this one alone. */
static int val_label_stmt_after_go(emitter *em, const ir_stmt *s)
{
    ir_stmt plain = *s;
    int done;
    plain.slot = 0;
    done = val_label_stmt(em, &plain);
    jump_note(em, label_of(em, s->next->label));
    return done;
}

static int val_label_stmt(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);

    /*
     * A LABEL MARKED slot = 1 TELLS THE LABEL BEHIND IT WHAT THE REGISTERS HOLD
     *
     * Rule: at a label the front end marks (ir.h, IRS_LABEL slot 1) the label that
     *   follows it directly gets the state of the registers, as if a jump to it stood
     *   here. That is the jump the front end made at the end of the last group of an IF
     *   without ELSE and behind the loop instruction of a FOR without EXITWHILE until
     *   the ND-100 worker took it out (BUGS.md nd100 D7); it was marked slot = 1 and
     *   never written.
     * Why: PLANC-500 G calls its jump routine there (08019B79 GENJUMP, which tells the
     *   label what the registers hold) and writes no instruction for it. Without the
     *   note the label is "reached from nowhere above" and everything is forgotten
     *   there (label_define).
     * Evidence: the bytes of 26 probes that matched before the front end changed (GEN14,
     *   RM09, SC01, ..., CHATSV), 2026-10-12, round thirteen.
     */
    /* Code that ends in a GO falls into nothing: then there is nothing to tell the label
     * behind (be/IL14 call 1 on PLANC-500 G: "IF t > 9 THEN 9 RETURN ENDIF" in an INLINE
     * body, the THEN ends in "W1 := 11B; GO 6B", and behind the ENDIF W1 still holds t:
     * "W1 + 1B"). A GO that is written tells its label what the registers hold all the
     * same (val_jump_stmt; IL17: "GO 22B; GO 10B", and t is read again behind the ENDIF).
     * The label behind is then reached only from this one, and gets what this one has
     * (at the end, label_define_after). */
    if (s->slot == 1 && s->next && s->next->kind == IRS_LABEL)
    {
        if (rm->go_pos != em->pos)
        {
            jump_note(em, label_of(em, s->next->label));
        }
        else
        {
            return val_label_stmt_after_go(em, s);
        }
    }
    out(em, "L%d:\n", em->label_base + s->label);
    /* the label that ends a CASE: its limit byte and table go into the data here
     * (IRS_CASE above) */
    if (rm->ncases && rm->cases[rm->ncases - 1].end == s->label)
    {
        size_t lim;
        rm->ncases--;
        /*
         * THE LIMIT BYTE OF A CASE STANDS WHERE THE DATA COUNTER STANDS
         *
         * Rule: the limit byte is written like a text - with no zero bytes in
         *   front of it; the zero bytes to a multiple of four come behind it, in
         *   front of the table.
         * Why: PLANC-500 G writes it so. Until round six it went in with the
         *   table, behind the alignment, which gave the real bytes only where the
         *   counter stood on a multiple of four already.
         * Evidence: tests/oracle/be FL02 "casesel" (the array ra ends at 3127B:
         *   BY2 COMP 3127B, the table at 3130B) and FL03 "casen" (limit 3125B,
         *   table 3130B); CS01 to CS04 and CS07 match with both orders.
         * Limit: the label of an ENDCASE has no other literal of its own, so
         *   "text first, then the aligned things" (pool_flush) is the whole order.
         */
        lim = rm->cases[rm->ncases].limit_len;
        if (lim)
        {
            grow(&em->pend_text, &em->pend_text_len, &em->pend_text_cap, rm->cases[rm->ncases].text,
                 lim);
        }
        grow(&em->pend_desc, &em->pend_desc_len, &em->pend_desc_cap,
             rm->cases[rm->ncases].text + lim, rm->cases[rm->ncases].len - lim);
        free(rm->cases[rm->ncases].text);
        rm->cases[rm->ncases].text = NULL;
    }
    /* the label for "no group" of a CASE that no way leads to (an enumeration with a
     * group for every value): PLANC-500 G then goes on behind the last group's GO
     * with what the groups left in the registers (tests/oracle/be CS07, routine h:
     * "d =: e" behind the ENDCASE is W1 =: e). Code that only falls into a label
     * needs nothing forgotten. */
    if (label_of(em, s->label) && label_of(em, s->label)->unused)
    {
        return 1;
    }
    /*
     * A LABEL OF THE SOURCE FORGETS EVERY REGISTER
     *
     * Rule: at a label written in the source ("out : statement"; ir.h, source_label) every
     *   register is forgotten, whatever the jumps to it and the code that falls into it
     *   left there. A label the front end makes (IF, FOR, CASE) keeps what all ways into
     *   it agree on (label_define).
     * Why: PLANC-500 G does so. Without the rule ours kept W1 as the address a USING had
     *   put there and loaded v1.f into W2 behind the label; G loads it into W1.
     * Evidence: G's listings of three probes, each "R := v1; W1 := R.0B" at the label where
     *   W1 still held the address of v1 from "USING v1": exp/QJ12 (GO out from inside the
     *   USING), exp/QV08 (GO out from an IF behind the ENDUSING), exp/QV09 (the label with no
     *   GO to it at all). Without a label G keeps the register past ENDUSING (exp/USE02,
     *   line 23: W3, as W1 and W2 still hold v1 and v2).
     */
    if (s->source_label)
    {
        forget_everything(em);
        rm->go_pos = -1;
        return 1;
    }
    label_define(em, label_of(em, s->label));
    return 1;
}

static int val_jump_stmt(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);

    if (s->slot == 1)
    {
        /*
         * NO GO TO THE LABEL THAT FOLLOWS DIRECTLY
         *
         * Rule: the jump the front end makes at the end of the last group of an IF
         *   without ELSE, and behind the loop instruction of a FOR, is not written.
         * Why: PLANC-500 G writes none (CP 6.1, probe GEN15 lines 6-8 for the IF;
         *   probes JMP04 line 24 and GEN27 line 95 for the FOR: W LOOPI, then RET).
         *   Ours wrote "go" to the next instruction (BUGS.md D7).
         * Limit: only a jump the front end marks slot = 1 (src/planc/ir/ir.h, IRS_JUMP):
         *   nothing but labels lies between it and its label, so leaving it out
         *   changes nothing the program does. The label is still told what the
         *   registers hold here, as code that falls into it.
         */
        jump_note(em, label_of(em, s->label));
        return 1;
    }
    out(em, "        go L%d\n", em->label_base + s->label); /* CP 6.2 */
    jump_note(em, label_of(em, s->label));
    rm->go_pos = em->pos;
    return 1;
}

/*
 * A RETURN BEFORE THE END OF AN INLINE BODY (ir.h IRS_INLINE_RETURN; lower.c, RETURN BEFORE
 * THE END OF AN INLINE BODY)
 *
 * Rule: the value is worked out and brought into W1, as the RETURN that ends the body does
 *   (eval_node, inline_go), then GO to the end of the inline code; the label is told what
 *   the registers hold here, as at any GO. No value (no out-value): the GO alone.
 * Evidence: PLANC-500 G, be/IL14 "W1 := 11B; GO 6B", IL17 call 2 "W2 - 5B; W1 := W2; GO 20B",
 *   IL18 "W1 := B.44B; W1 - 1B; GO 12B", IL19 "GO 42B".
 */
static int val_inline_return_stmt(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    value v;
    if (s->e)
    {
        eval(em, s->e, &v);
        if (v.kind != V_REG || v.reg != E_W1)
        {
            int r = load_value(em, &v, E_W1);
            take(em, &v, r, v.size);
        }
    }
    out(em, "        go L%d\n", em->label_base + s->label);
    jump_note(em, label_of(em, s->label)); /* a part result is not carried (jump_note) */
    if (s->e && rm->ent[E_W1].kind == WH_VALUE && rm->ent[E_W1].val == &v)
    {
        /* the value is used up by the jump: the entry is cleared, the stamp stays, as for
         * any source operand (ASSM). G gives the next value W2, not W1: be/IL17 call 1
         * behind the ELSE "W2 := B.24B; W2 + 1B" */
        rm->ent[E_W1].kind = WH_NONE;
        rm->ent[E_W1].val = NULL;
    }
    rm->go_pos = em->pos;
    return 1;
}

static int val_return_stmt(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    value v;

    /* the value is forced into W1, then W1 is forgotten (GENERET; probes BE01 line 25
     * "W1 := 1B; RET", GEN05 line 28: nothing but RET when W1 holds the value) */
    if (s->e)
    {
        eval_src(em, s->e, &v); /* an address waits: addr_load ("r2 RETURN") */
        /* a constant out-value of a narrow routine is loaded narrow (probe BE40 line
         * 20, "7 RETURN" in a routine that gives two bytes: H1 := 7B) */
        if (s->kind == IRS_RETURN && em->rt->out_size)
        {
            narrow_const(&v, em->rt->out_size);
        }
        load_value(em, &v, REGFIRST(em->rt->out_real));
        consume(em, &v);
        rm->ent[REGFIRST(em->rt->out_real)].kind = WH_NONE;
        rm->ent[REGFIRST(em->rt->out_real)].val = NULL;
    }
    /* A RETURN WITHOUT A VALUE leaves what W1 holds: the routine for it (08013C39)
     * touches no table; only the one with a value (GENERET 08013CBA) loads W1 and
     * clears its entry (08013CDE). So at the ENDIF behind "IF .. THEN RETURN ENDIF" a
     * data-element W1 held at the jump is still held: the chat client, program
     * 21171B to 21204B (routine winGo) - W1 := w; W TEST winUsed(W1); IF >< GO; RET;
     * W1 COMP curWin - and tests/oracle/be RM12 line 15. Until round five ours
     * cleared W1 here always and wrote W COMP2 w,curWin. */
    if (s->kind == IRS_ERRETURN && s->slot)
    {
        /* in a routine inside a routine: K set, back through its own return address
         * (probes exp/QM15, QO05 on PLANC-500 G: W1 := 5B; SETK; JUMPG B.24B) */
        out(em, "        setk\n");
        out(em, "        jumpg b.%" PRIu64 "\n", (uint64_t)s->slot);
    }
    else if (s->kind == IRS_ERRETURN && em->rt->is_main)
    {
        /* in the main program after INISTACK (the front end refuses it without): the old
         * top of stack back, then RETK, as in a routine with a stack of its own (probe
         * exp/QF20 on PLANC-500 G: W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK) */
        out(em, "        r := b.0\n");
        out(em, "        r := r.8\n");
        out(em, "        tos := r.0\n");
        out(em, "        retk\n");
    }
    else if (s->kind == IRS_ERRETURN)
    {
        leave(em, "retk"); /* CP 2.2 */
    }
    else if (em->rt->is_main) /* the program ends (probe BE23; CP 2.1) */
    {
        out(em, "        call 0xf8000000,$0\n");
    }
    else
    {
        leave(em, "ret");
    }
    return 1;
}

static int val_sub_call_stmt(emitter *em, const ir_stmt *s)
{
    int i;

    /*
     * THE CALL OF A LOCAL SUBROUTINE DOES NOT STAMP W1
     *
     * Rule: the registers are saved (a part result goes into the frame) and forgotten,
     *   R and the two entries 0 and 1 too, and W1 gets NO stamp - unlike the CALL of
     *   a routine (call_clobber). The next value goes to W1.
     * Why / evidence: tests/oracle/be HST02 line 18, "FOR n IN -1,-30,..": behind each
     *   CALL of the body of the loop the constant is loaded into BY1 (BY1 := 200B);
     *   with the stamp of a routine call it went to BY2.
     * Limit: only the call of the body of a FOR over a list and of a handler (the
     *   statements IRS_SUB_CALL makes); until round fourteen this was the old code
     *   between two fences, which did the same.
     */
    for (i = E_W1; i <= E_W4; i++)
    {
        savrg(em, i);
    }
    out(em, "        call L%d,$0\n", em->label_base + s->label); /* CP 6.5 */
    call_done(em);
    return 1;
}

static int val_statement(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    char a[96];
    char b[96];

    rm->r_part = 0; /* a part result in R does not outlive its statement
                                           (load_frees; tests/oracle/be PL05 "tostore") */
    switch (s->kind)
    {
    case IRS_EVAL:
        return val_eval(em, s);
    case IRS_OUTPUT_INT:
    case IRS_OUTPUT_BOOL:
    case IRS_OUTPUT_REAL:
    case IRS_OUTPUT_TEXT:
    case IRS_INPUT_INT:
    case IRS_INPUT_REAL:
    case IRS_INPUT_TEXT:
        return val_output(em, s);
    case IRS_ASM:
        return val_asm_stmt(em, s);
    case IRS_CASE:
        return val_case_stmt(em, s);
    case IRS_LABEL:
        return val_label_stmt(em, s);
    case IRS_JUMP:
        return val_jump_stmt(em, s);
    case IRS_INLINE_RETURN:
        return val_inline_return_stmt(em, s);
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
        return val_return_stmt(em, s);
    case IRS_SUB_CALL:
        return val_sub_call_stmt(em, s);
    case IRS_SUB_ENTRY:
    case IRS_SUB_RETURN:
    case IRS_SUB_END:
        return val_sub(em, s);
    case IRS_FATAL:
        /* CALL handler,0B or CALL #FATA,0B (CP 6.6, 6.7 line 26), with what every call
         * does to the registers (call_clobber, call_done): W1 is stamped, so the next
         * value goes to W2 - probe BE13 line 44: W2 := a; W2 + 1B behind the label that
         * follows the call. */
        call_clobber(em);
        if (s->handler)
        {
            out(em, "        call L%d,$0\n", em->label_base + s->handler - 1);
        }
        else
        {
            out(em, "        call ndlib_FATA,$0\n");
        }
        call_done(em);
        return 1;
    case IRS_INDEX_TRAP:
        /* $OPTION ARRAY-INDEX-CHECK ON, an index outside its bounds: PLANC-500 G writes
         * W1 LIND W1,1B,0B (tests/oracle dcl K4P197, K4P227, K4P228, pre OPT1; the tests
         * in front of it are IRS_JUMP_IF / IRS_JUMP of the front end). */
        out(em, "        w1 lind r1,$1,$0\n");
        return 1;
    default:
        return 0;
    }
}
