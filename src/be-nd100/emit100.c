/*
 * emit100.c - the ND-100 back end: the intermediate form to assembly text for nd100-as.
 *
 * The object goes through nd100-as, then src/brf (aout2brf) and is loaded by the real
 * BRF-LINKER with the real library PLANC-1BANK (docs/be-nd100/design.md).
 *
 * EVERY INSTRUCTION SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE. "PT n" is
 * a section of docs/be-nd100/emitter-patterns.md, which shows the listing lines; the
 * probes are tests/oracle100/HELLO, N100A, N100B, N100C, N100D. Where the real compiler has
 * a shorter form that depends on what it remembers to be in a register (it does not load A
 * again when A still holds the value), this back end writes the full form; that is the
 * same instruction sequence the real compiler writes when it remembers nothing.
 *
 * WHAT IS COVERED - everything else is refused with a message, nothing is left out
 * silently:
 *   data     module-level data-elements that have a place (src/fe/layout.inc, the ND-100
 *            row), with their start values; all in one area with the code, data first
 *            (PT 1: a one-bank program)
 *   code     the main program with INISTACK; stores into INTEGER data-elements of the
 *            module; + - * / and the unary minus on 16-bit values; IF and DO / WHILE
 *            through the relations = >< < > <= >=; GO; OUTPUT of a 16-bit integer or an
 *            integer constant, and of a text (a literal or a BYTES data-element)
 *
 * REFUSED, each with its own message: routines, parameters, locals; 32-bit arithmetic;
 * arrays other than the stack and BYTES in OUTPUT; BOOLEAN values, AND / OR; FOR, CASE;
 * EXPORT and IMPORT; ON handlers; everything else of ir.h.
 *
 * THE LIMITS, each open in BUGS.md, section "nd100":
 *   D1  THE BYTES ARE THE REAL COMPILER'S ONLY WHERE IT REMEMBERS NOTHING. PLANC-100 F
 *       keeps track of what is in A and X and leaves out a load when the value is still
 *       there (N100A 502-505: "300 =: b" then "a + b =: c" is LDA, STA, ADD, STA), it has
 *       forms of its own for a comparison with 0 (N100B 1152-1215: JAP, JAN, JAZ, JAF),
 *       it uses an address word again while it is in reach, and it places its lists by a
 *       rule that is not worked out (emitter-patterns.md 10). This back end always
 *       loads, always compares through T, and gives every list its words in the order
 *       of first use. Programs are the same in what they do and print (test e2e_nd100)
 *       and differ in their bytes; only HELLO is byte for byte the real program. A later
 *       change must not "fix" one probe by its name or shape: the register memory has to
 *       be built as the real compiler has it, statement by statement, against the
 *       listings.
 *   D2  routines, parameters and locals are refused: the frame the front end lays out
 *       (lower.c, FRAME_HEAD) is the ND-500's.
 *   D3  the eight zero words in front of the main program are written because the real
 *       compiler writes them; what uses them is not known.
 *
 * HOW THE TEXT IS LAID OUT. Every instruction of this subset is one word. An instruction
 * reaches a data-element, a library routine or a constant that does not fit the
 * instruction only through a word nearby (PT 2): "lda i Lp3" with "Lp3: .word Lv1" at most
 * 127 words further on. The real compiler collects those words after the routine and,
 * when the routine is too long for that, in the middle with a jump round them (PT 9). This
 * back end does the same: the words wait in a list and are written out
 *   - at the end of the main program, after the call of 5QUIT, and
 *   - between two statements, with "jmp" round them, when the oldest one waiting would
 *     be out of reach by the next place between two statements.
 * A jump whose target is more than 127 words away goes through such a word too:
 * "jmp i Lp7" (PT 9). The layout is worked out with every instruction's address known, and
 * checked at the end; a single statement too long for the reach is refused.
 *
 * NAMES IN THE TEXT. Lv<n> a data-element, Lp<n> a word of a list, Ll<n> a label of the
 * intermediate form, Lk<n> the end of a list in the middle, Lt<n> a text. nd100-as keeps
 * names that start with L out of the symbol table. A name of the library is written with
 * an underscore in front (_5INIT): nd100-as cannot read a name that starts with a digit,
 * and aout2brf takes the underscore off (design.md 4.1).
 */
#include "emit100.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The stack element of a routine, from the B register (RM Appendix D 0.2; PT 3):
 * FREES at B-176B; the first word the routine may use for itself at B-172B. */
#define B_FREES   (-126)        /* -176B */
#define B_FIRST   (-122)        /* -172B */
/* A new stack element starts where FREES points; its word 6 is the first parameter, the
 * callee's B-172B (PT 5). */
#define X_PARAM   6
/* The reach of an instruction's displacement: -128 .. 127 words from the instruction. */
#define REACH     127

/* "SAD SHR 20": the double register A,D shifted 16 places right with the sign, which
 * leaves A in D and fills A with its sign (PT 6). The real compiler's word is 154760B.
 * nd100-as writes "sad shr 16" as 154660B: it keeps six bits of the count, the real word
 * has a seventh bit set (the old assemblers work SHR out as 200B minus the count). The ND-100
 * Reference Manual gives the count six bits (ND-06.014.2A line 4860), so the two words
 * should do the same; this back end writes the real compiler's word and relies on
 * nothing. Not measured: whether a real machine treats the two words alike. A later
 * change must not write "sad shr 16" until that is measured or nd100-as gives 154760B
 * (BUGS.md nd100 D5). */
#define WORD_SAD_SHR_16 "0154760"

typedef enum { IT_INSN, IT_REF, IT_JUMP, IT_LABEL, IT_BREAK, IT_FRAME } item_kind;

/* One line of the routine being built. Every kind but IT_LABEL and IT_BREAK is one word. */
typedef struct {
    item_kind kind;
    char      op[36];       /* IT_INSN: the whole instruction; IT_REF: what stands in front
                               of the operand ("lda i") */
    int       n;            /* IT_REF: index into contents; IT_JUMP, IT_LABEL: the label */
    int       is_long;      /* IT_JUMP: goes through a word of a list */
    int       call;         /* IT_JUMP: 1 = "jpl", a routine that calls itself; the label
                               is the routine's entry (emit100_routines.inc, call_routine) */
    int       entry;        /* IT_REF and long IT_JUMP: the placed word it uses */
    long      addr;
} item;

/* What a word of a list holds: one or two ".word" operands. */
typedef struct {
    char text[2][28];
    int  words;
} content;

/* A word (or pair) of a list, placed. */
typedef struct {
    int  content;           /* index into contents, or -1 - label: a jump target */
    int  label;
    long first_ref;         /* address of the first instruction that uses it */
    long addr;              /* where it is written */
    int  after_item;        /* written in front of this item (a break), or -1: at the end */
    int  skip_label;        /* the Lk label of the list it is in, -1 at the end */
} entry;

typedef struct {
    const ir_unit *unit;
    const char    *why;     /* set once: why the unit is refused */

    char   *out;            /* the text */
    size_t  len, cap;

    item    *items;
    size_t   nitems, capitems;
    content *contents;
    size_t   ncontents, capcontents;
    entry   *entries;
    size_t   nentries, capentries;
    long    *label_addr;
    int      nlabels;

    int      temps, max_temps;  /* frame words in use above B-172B, and the most ever */
    int      ntexts;            /* texts written after the routine */
    int      nskips;
    int      next_entry_name;

    /* routines (emit100_routines.inc) */
    const ir_routine *rt;       /* the routine being built (the main program too) */
    int      frame_words;       /* words of its parameters, value word and locals: the
                                   words for values that wait come after them */
    int      self_label;        /* the label that stands at its entry; -1 in the main
                                   program */
    int      x_frees;           /* 1: X holds FREES (need_x); cleared at every statement */
    int      block_at;          /* while an argument of a call is worked out: the X index
                                   of that argument in the new stack element; else 0 */
    int      lp_base, ll_base, lk_base;  /* added to the numbers in the names Lp, Ll, Lk:
                                   the names of the routines before this one */
    size_t   first_text;        /* texts[first_text..] belong to this routine */
} emitter;

static void refuse(emitter *em, const char *why)
{
    if (em->why == NULL)
        em->why = why;
}

static void *grow(void *p, size_t *cap, size_t need, size_t elem)
{
    if (need <= *cap)
        return p;
    *cap = need * 2 + 16;
    p = realloc(p, *cap * elem);
    if (p == NULL) {
        fputs("plancbe100: out of memory\n", stderr);
        abort();
    }
    return p;
}

static void out(emitter *em, const char *fmt, ...)
{
    va_list ap;
    int     n;
    em->out = (char *)grow(em->out, &em->cap, em->len + 256, 1);
    va_start(ap, fmt);
    n = vsnprintf(em->out + em->len, 256, fmt, ap);
    va_end(ap);
    if (n > 0)
        em->len += (size_t)(n < 256 ? n : 255);
}

/* ---- building the list of lines ------------------------------------------------------- */

static item *new_item(emitter *em, item_kind kind)
{
    item *it;
    em->items = (item *)grow(em->items, &em->capitems, em->nitems + 1, sizeof *em->items);
    it = &em->items[em->nitems++];
    memset(it, 0, sizeof *it);
    it->kind = kind;
    it->entry = -1;
    return it;
}

static void insn(emitter *em, const char *fmt, ...)
{
    item   *it = new_item(em, IT_INSN);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(it->op, sizeof it->op, fmt, ap);
    va_end(ap);
}

static int content_of(emitter *em, const char *w0, const char *w1)
{
    size_t   i;
    content *c;
    for (i = 0; i < em->ncontents; i++)
        if (strcmp(em->contents[i].text[0], w0) == 0 &&
            em->contents[i].words == (w1 ? 2 : 1) &&
            (w1 == NULL || strcmp(em->contents[i].text[1], w1) == 0))
            return (int)i;
    em->contents = (content *)grow(em->contents, &em->capcontents, em->ncontents + 1,
                                   sizeof *em->contents);
    c = &em->contents[em->ncontents];
    memset(c, 0, sizeof *c);
    snprintf(c->text[0], sizeof c->text[0], "%s", w0);
    if (w1)
        snprintf(c->text[1], sizeof c->text[1], "%s", w1);
    c->words = w1 ? 2 : 1;
    return (int)em->ncontents++;
}

/* An instruction whose operand is a word of a list: op + that word's label. */
static void ref(emitter *em, const char *op, int content_index)
{
    item *it = new_item(em, IT_REF);
    snprintf(it->op, sizeof it->op, "%s", op);
    it->n = content_index;
}

static void jump(emitter *em, int label)
{
    new_item(em, IT_JUMP)->n = label;
}

static void label(emitter *em, int l)
{
    new_item(em, IT_LABEL)->n = l;
}

/* ---- operands ------------------------------------------------------------------------- */

/* emit100_routines.inc, included further down */
static int  is_local(const emitter *em, const ir_expr *e);
static int  is_place(const emitter *em, const ir_expr *e);
static void place_op(emitter *em, const char *op, const ir_expr *x);
static void need_x(emitter *em);
static void call_routine(emitter *em, const ir_expr *e, int used);
static void both_wait(emitter *em, const ir_expr *a, const ir_expr *b, const char *op,
                      const char *between);
static int  store_zero(emitter *em, const ir_expr *e);
static void routine_return(emitter *em, const ir_stmt *s);
static void routine_erreturn(emitter *em, const ir_stmt *s);

static int is_const(const ir_expr *e, int32_t *v)
{
    if (e->kind != IRX_CONST)
        return 0;
    *v = e->value;
    return 1;
}

/* A 16-bit data-element of the module, the whole of it. */
static int is_global(const emitter *em, const ir_expr *e)
{
    (void)em;
    return e->kind == IRX_VAR && e->size == 2 && e->var && !e->var->external &&
           e->value == 0 && !e->is_bool;
}

static int is_simple(const emitter *em, const ir_expr *e)
{
    int32_t v;
    return (e->size == 2 && is_const(e, &v)) || is_global(em, e) || is_local(em, e);
}

/* The word that holds the address of a data-element (PT 2: "LR 456"). */
static int address_of(emitter *em, const ir_var *v)
{
    char w[28];
    snprintf(w, sizeof w, "Lv%d", (int)(v - em->unit->vars));
    return content_of(em, w, NULL);
}

static int constant_word(emitter *em, int32_t v)
{
    char w[28];
    snprintf(w, sizeof w, "%u", (unsigned)(v & 0xffff));
    return content_of(em, w, NULL);
}

static int library(emitter *em, const char *name)
{
    char w[28];
    snprintf(w, sizeof w, "_%s", name);
    return content_of(em, w, NULL);
}

static int has_store(const ir_expr *e)
{
    if (e == NULL)
        return 0;
    /* A call is no store here: where a call stands among the operands of an operator
     * was measured (BE01 1327-1337 "h - fact(3)", 1354-1372 "fact(3) - fact(4)", 566-574
     * "n * fact(n-1)"; E 474-507, 1217-1262, 1316-1366), and binary() and cond_jump()
     * write that order. The arguments of a call are worked out one after the other
     * inside the call. For IRX_CALL e->a is the in-value and e->b is NULL. */
    if (e->kind != IRX_CONST && e->kind != IRX_VAR && e->kind != IRX_ADD &&
        e->kind != IRX_SUB && e->kind != IRX_MUL && e->kind != IRX_DIV && e->kind != IRX_NEG &&
        e->kind != IRX_LOCAL && e->kind != IRX_CALL)
        return 1;                   /* a store, anything not plain arithmetic */
    return has_store(e->a) || has_store(e->b);
}

/* A word of the frame for a value that has to wait (PT 4: "STA ,B - 172"). */
static int temp_get(emitter *em)
{
    int t = em->temps++;
    if (em->temps > em->max_temps)
        em->max_temps = em->temps;
    /* after the parameters, the value word and the locals of the routine (BE01 r3: the
     * three parameters at -172B..-170B, the waiting value at -167B) */
    return B_FIRST + em->frame_words + t;
}

static void temp_put(emitter *em)
{
    em->temps--;
}

/* op with a simple operand: a constant through a word of the list, a data-element through
 * its address word. */
static void op_simple(emitter *em, const char *op, const ir_expr *x)
{
    int32_t v;
    char    opi[36];
    if (is_const(x, &v)) {
        ref(em, op, constant_word(em, v));
        return;
    }
    if (is_local(em, x)) {              /* BE01 530: SUB ,B -171 */
        place_op(em, op, x);
        return;
    }
    snprintf(opi, sizeof opi, "%s i", op);
    ref(em, opi, address_of(em, x->var));
}

static void eval(emitter *em, const ir_expr *e);

/* a op b with b not simple (PT 4). Commutative: a waits in the frame, b is worked out, the
 * operation takes the frame word. Not commutative: b waits, a is worked out. */
static void through_temp(emitter *em, const char *op, const ir_expr *first,
                         const ir_expr *second, const char *between)
{
    int t;
    eval(em, first);
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    eval(em, second);
    if (between)
        insn(em, "%s", between);
    insn(em, "%s ,b %d", op, t);
    temp_put(em);
}

static void binary(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a, *b = e->b;
    int32_t        v;

    if (has_store(a) || has_store(b)) {
        refuse(em, "a store or a call inside an arithmetic expression (the order the real "
                   "compiler works the operands out in is not measured)");
        return;
    }
    switch (e->kind) {
    case IRX_ADD:
        if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127) {
            eval(em, a);
            insn(em, "aaa %d", (int16_t)v);                 /* PT 4: a + 5, a + 127 */
        } else if (is_simple(em, b)) {
            eval(em, a);
            op_simple(em, "add", b);                        /* a + b, a + 128 */
        } else if (is_simple(em, a)) {
            eval(em, b);
            op_simple(em, "add", a);                        /* a + b * 2 */
        } else
            through_temp(em, "add", a, b, NULL);            /* (a + 1) + (b - 2) */
        break;
    case IRX_SUB:
        if (is_const(b, &v) && -(int16_t)v >= -128 && -(int16_t)v <= 127) {
            eval(em, a);
            insn(em, "aaa %d", -(int16_t)v);                /* b - 5, a - 128 */
        } else if (is_simple(em, b)) {
            eval(em, a);
            op_simple(em, "sub", b);                        /* b - a, a - 129 */
        } else if (is_simple(em, a))
            through_temp(em, "sub", b, a, NULL);            /* a - (b - 5) */
        else
            both_wait(em, a, b, "sub", NULL);               /* (g + 1) - (h - 2) */
        break;
    case IRX_MUL:
        if (is_const(b, &v) && (v == 2 || v == 4 || v == 8)) {
            eval(em, a);
            insn(em, "sha %d", v == 2 ? 1 : v == 4 ? 2 : 3);    /* a * 2, * 4, * 8 */
        } else if (is_simple(em, b)) {
            eval(em, a);
            op_simple(em, "mpy", b);                        /* a * b, a * 9 */
        } else if (is_simple(em, a)) {
            eval(em, b);
            op_simple(em, "mpy", a);                        /* a * (b - 1) */
        } else
            through_temp(em, "mpy", a, b, NULL);            /* (a + b) * (b - a) */
        break;
    case IRX_DIV:
        if (e->no_sign) {
            refuse(em, "a division without sign");
            return;
        }
        /* PT 4: the dividend in A, widened into A,D; the divisor in T; RDIV ST */
        if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127) {
            eval(em, a);
            insn(em, ".word " WORD_SAD_SHR_16);
            insn(em, "sat %d", (int16_t)v);                 /* b / 9, b / -7 */
        } else if (is_simple(em, b)) {
            eval(em, a);
            insn(em, ".word " WORD_SAD_SHR_16);
            op_simple(em, "ldt", b);                        /* b / a */
        } else if (is_simple(em, a)) {
            through_temp(em, "ldt", b, a, ".word " WORD_SAD_SHR_16);    /* b / (a - 9) */
        } else {
            both_wait(em, a, b, "ldt", ".word " WORD_SAD_SHR_16);       /* (h + 1) / (n - 1) */
        }
        insn(em, "rdiv st");
        break;
    default:
        refuse(em, "an operator the ND-100 back end does not make code for yet");
    }
}

/* The value of a 16-bit expression into the A register. */
static void eval(emitter *em, const ir_expr *e)
{
    int32_t v;

    if (em->why)
        return;
    if (e->size != 2) {
        refuse(em, e->size == 4 ? "arithmetic on 32-bit values (INTEGER4, a wide RANGE)"
                                : "a value of one byte");
        return;
    }
    if (e->is_bool) {
        refuse(em, "a BOOLEAN value");
        return;
    }
    switch (e->kind) {
    case IRX_CONST:
        v = (int16_t)e->value;
        if (v >= -128 && v <= 127)
            insn(em, "saa %d", v);                          /* PT 4: 7, -5, 127, -128 */
        else
            ref(em, "lda", constant_word(em, v));           /* 300, -1000, 128, -129 */
        break;
    case IRX_VAR:
        if (!is_global(em, e)) {
            refuse(em, "this kind of data-element (imported, or a part of one)");
            return;
        }
        ref(em, "lda i", address_of(em, e->var));           /* PT 2 */
        break;
    case IRX_NEG:
        eval(em, e->a);
        /* PT 4: COPY CM2 SA DA, 146755B. nd100-as gives "cm2" another value (it writes
         * 147355B); "cm1 ad1" is the same word 146755B (probe N100A, "- a =: c";
         * BUGS.md nd100 D6). Do not write "cm2" here. */
        insn(em, "copy cm1 ad1 sa da");
        break;
    case IRX_ADD: case IRX_SUB: case IRX_MUL: case IRX_DIV:
        binary(em, e);
        break;
    case IRX_STORE:
        eval(em, e->a);
        if (is_local(em, e->b)) {
            place_op(em, "sta", e->b);                      /* BE01 605: STA ,B -170 */
            break;
        }
        if (!is_global(em, e->b)) {
            refuse(em, "a store into anything but a 16-bit data-element of the module or "
                       "of the routine");
            return;
        }
        ref(em, "sta i", address_of(em, e->b->var));        /* PT 2: STA I * n */
        break;
    case IRX_LOCAL:
        place_op(em, "lda", e);                             /* BE01 604: LDA ,B -172 */
        break;
    case IRX_CALL:
        call_routine(em, e, 1);
        break;
    case IRX_ELEM:
        refuse(em, "an array element");
        break;
    default:
        refuse(em, "an expression the ND-100 back end does not make code for yet");
    }
}

/* A 16-bit value that the front end widened to four bytes for a comparison: comparing the
 * two 16-bit values with their signs gives the same answer as comparing them widened by
 * sign. Returns the 16-bit expression, or NULL. */
static const ir_expr *as_16(const ir_expr *e)
{
    if (e->size == 2)
        return e;
    if (e->kind == IRX_WIDEN && e->a->size == 2 && !e->a->nonneg && !e->a->is_bool)
        return e->a;
    return NULL;
}

/* Jump to `l` if the condition holds (`when` = 1) or if it does not (`when` = 0). PT 7:
 *     LDA ... ; SAT n / LDT ... ; SKP <the condition under which NO jump is made> ; JMP l */
static void cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    const ir_expr *a, *b;
    int32_t        v;
    ir_cmp         stay;            /* the relation under which the jump is skipped */

    if (em->why)
        return;
    if (is_const(e, &v)) {                                  /* WHILE FALSE: JMP */
        if ((v != 0) == (when != 0))
            jump(em, l);
        return;
    }
    if (e->kind != IRX_REL) {
        refuse(em, "a condition that is not one relation (a BOOLEAN data-element, AND, OR, "
                   "NOT)");
        return;
    }
    if (e->no_sign) {
        refuse(em, "a relation between values without sign");
        return;
    }
    a = as_16(e->a);
    b = as_16(e->b);
    if (a == NULL || (b == NULL && !(is_const(e->b, &v) && v >= -32768 && v <= 32767))) {
        refuse(em, "a relation between values that are not 16-bit integers");
        return;
    }
    if (has_store(a) || has_store(b ? b : e->b)) {
        refuse(em, "a store or a call inside a relation");
        return;
    }
    if (is_const(e->b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127) {
        eval(em, a);
        insn(em, "sat %d", (int16_t)v);                     /* a = 7, a = -5 */
    } else if (is_const(e->b, &v)) {
        eval(em, a);
        ref(em, "ldt", constant_word(em, v));               /* b >= 300 */
    } else if (is_global(em, b)) {
        eval(em, a);
        ref(em, "ldt i", address_of(em, b->var));           /* a < b */
    } else if (is_local(em, b)) {
        eval(em, a);
        place_op(em, "ldt", b);                             /* BE01 560-561: LDT ,B -171 */
    } else if (is_simple(em, a)) {
        /* n > one(3), with n a data-element or a constant and the right side worked
         * out: the right side goes from A to T and the left side is loaded, no word of
         * the frame is taken (E 1472-1510: JPL ; JPL ; COPY SA DT ; LDA ,B -171 ; SKP DT
         * LST SA; N100H 670-674: "3 > one(3)" is JPL ; JPL ; COPY SA DT ; SAA 3 ; SKP). */
        eval(em, b);
        insn(em, "copy sa dt");
        eval(em, a);
    } else {
        /* a + 1 = b - 292: the left side waits in the frame, the right side goes from A
         * to T, the left side comes back into A */
        int t;
        eval(em, a);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        eval(em, b);
        insn(em, "copy sa dt");
        insn(em, "lda ,b %d", t);
        temp_put(em);
    }
    stay = e->cmp;
    if (when) {                     /* jump if it holds: stay if the opposite holds */
        switch (e->cmp) {
        case IRC_EQ: stay = IRC_NE; break;
        case IRC_NE: stay = IRC_EQ; break;
        case IRC_LT: stay = IRC_GE; break;
        case IRC_GE: stay = IRC_LT; break;
        case IRC_GT: stay = IRC_LE; break;
        default:     stay = IRC_GT; break;
        }
    }
    switch (stay) {                                         /* PT 7, all six measured */
    case IRC_EQ: insn(em, "skp da eql st"); break;          /* 140065B */
    case IRC_NE: insn(em, "skp da ueq st"); break;          /* 142065B */
    case IRC_LT: insn(em, "skp da lst st"); break;          /* 143065B  A <  T */
    case IRC_GE: insn(em, "skp da gre st"); break;          /* 141065B  A >= T */
    case IRC_GT: insn(em, "skp dt lst sa"); break;          /* 143056B  T <  A */
    default:     insn(em, "skp dt gre sa"); break;          /* 141056B  T >= A */
    }
    jump(em, l);
}

/* The words of a text, two characters to a word, the first in the high byte, a zero byte
 * to fill the last word (PT 8: 'A12' is 40461B 31000B). Returns its number. */
typedef struct { const char *text; uint32_t len; } text_ref;

static text_ref *texts;
static size_t    ntexts, captexts;

static int text_word(emitter *em, const char *text, uint32_t len)
{
    char w[28];
    texts = (text_ref *)grow(texts, &captexts, ntexts + 1, sizeof *texts);
    texts[ntexts].text = text;
    texts[ntexts].len = len;
    snprintf(w, sizeof w, "Lt%d", (int)ntexts);
    ntexts++;
    em->ntexts = (int)ntexts;
    return content_of(em, w, NULL);
}

/* The start of every OUTPUT (PT 8): the device into the first parameter word of the new
 * stack element, the format text as the second parameter - three words: address, lowest
 * index 0, highest index. */
static void output_head(emitter *em, const ir_stmt *s)
{
    const ir_string *fmt = &em->unit->strings[s->format];
    const ir_expr   *dev = s->e;
    int32_t          v;

    if (s->handler || s->leave_slot) {
        refuse(em, "OUTPUT under an ON ROUTINEERROR handler or inside a routine in a routine");
        return;
    }
    if (fmt->len == 0 || fmt->len > 128) {
        refuse(em, "an OUTPUT format that is empty or longer than 128 characters");
        return;
    }
    if (is_const(dev, &v) && v >= -128 && v <= 127)
        insn(em, "saa %d", v);                              /* SAA 1 */
    else if (as_16(dev) && !has_store(as_16(dev)))
        eval(em, as_16(dev));
    else {
        refuse(em, "this device number in OUTPUT");
        return;
    }
    insn(em, "ldx ,b %d", B_FREES);                         /* X := FREES */
    insn(em, "sta ,x %d", X_PARAM);
    insn(em, "saa %d", (int)fmt->len - 1);                  /* the highest index */
    insn(em, "swap cld sa dd");                             /* into D; A := 0 */
    ref(em, "ldt", text_word(em, fmt->text, fmt->len));     /* the address into T */
    insn(em, "stf ,x %d", X_PARAM + 1);                     /* T, A, D: three words */
}

static void statement(emitter *em, const ir_stmt *s)
{
    int32_t v;

    /* nothing is remembered from the statement before (BUGS.md nd100 D1) */
    em->x_frees = 0;
    em->block_at = 0;
    switch (s->kind) {
    case IRS_EVAL:
        if (s->e->kind == IRX_CALL) {                       /* a call as a statement */
            call_routine(em, s->e, 0);
            break;
        }
        if (s->e->kind != IRX_STORE) {
            refuse(em, "a statement that is not a store or a call");
            return;
        }
        if (store_zero(em, s->e))                           /* 0 =: place is STZ */
            break;
        eval(em, s->e);
        break;
    case IRS_LABEL:
        label(em, s->label);
        break;
    case IRS_JUMP:
        /* slot = 1 (ir.h): the jump at the end of the last group of an IF without ELSE,
         * which goes to the label that follows. PLANC-100 F does not write it (BE04
         * 462-465: "IF p = 0 THEN RETURN ENDIF" is LDA ; JAF ; JPL I and then the next
         * statement). With an ELSE the jump is written, even behind a RETURN (N100E
         * 565-566). */
        if (s->slot == 1)
            break;
        jump(em, s->label);
        break;
    case IRS_JUMP_UNLESS:
        cond_jump(em, s->e, s->label, 0);
        break;
    case IRS_JUMP_IF:
        cond_jump(em, s->e, s->label, 1);
        break;
    case IRS_OUTPUT_INT:
        /* PT 8: 5UTI4 takes the number as two words, at X+10 and X+11 */
        output_head(em, s);
        if (em->why)
            return;
        if (is_const(s->e2, &v)) {
            char hi[28], lo[28];                            /* LDD * n: a constant pair */
            snprintf(hi, sizeof hi, "%u", (unsigned)((uint32_t)v >> 16));
            snprintf(lo, sizeof lo, "%u", (unsigned)((uint32_t)v & 0xffffu));
            ref(em, "ldd", content_of(em, hi, lo));
        } else if (s->e2->kind == IRX_WIDEN && s->e2->size == 4 && s->e2->a->size == 2 &&
                   !s->e2->a->nonneg && !s->e2->a->is_bool && !has_store(s->e2->a)) {
            /* The number is the argument at X+10 of an element that has four words
             * written: a call inside it moves FREES past them and loses X (BE01
             * 745-777; frees_add and need_x in emit100_routines.inc). */
            em->x_frees = 1;
            em->block_at = X_PARAM + 4;
            eval(em, s->e2->a);
            em->block_at = 0;
            insn(em, ".word " WORD_SAD_SHR_16);             /* the sign into A, A into D */
            need_x(em);                                     /* BE01 773-775 */
        } else {
            refuse(em, "OUTPUT of this kind of number (32-bit, without sign, or with a "
                       "store or a call in it)");
            return;
        }
        insn(em, "std ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTI4"));
        ref(em, "jpl i", library(em, "5ERET"));             /* PT 5: the error exit */
        break;
    case IRS_OUTPUT_TEXT: {
        /* PT 8: 5UTBY takes the text as three words at X+10: address, 0, highest index */
        const ir_expr *t = s->e2;
        int            word;
        uint32_t       high;
        output_head(em, s);
        if (em->why)
            return;
        if (t->kind == IRX_ADDR_STR) {
            const ir_string *str = &em->unit->strings[t->value];
            if (str->len == 0) {
                refuse(em, "OUTPUT of an empty text");
                return;
            }
            word = text_word(em, str->text, str->len);
            high = str->len - 1;
        } else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_VAR && t->a->var &&
                   !t->a->var->external && t->a->value == 0 && t->lo == 0 && t->hi >= 0) {
            word = address_of(em, t->a->var);
            high = (uint32_t)t->hi;
        } else {
            refuse(em, "OUTPUT of this kind of text (a part of an array, a parameter, or a "
                       "BYTES that does not start at index 0)");
            return;
        }
        if (high > 127) {
            refuse(em, "OUTPUT of a text longer than 128 characters");
            return;
        }
        insn(em, "saa %d", (int)high);
        insn(em, "swap cld sa dd");
        ref(em, "ldt", word);
        insn(em, "stf ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, "5UTBY"));
        ref(em, "jpl i", library(em, "5ERET"));
        break;
    }
    case IRS_RETURN:
        if (em->rt && !em->rt->is_main) {
            routine_return(em, s);
            break;
        }
        if (s->e) {
            refuse(em, "RETURN with a value");
            return;
        }
        ref(em, "jpl i", library(em, "5QUIT"));             /* PT 3: the program ends */
        break;
    case IRS_OUTPUT_BOOL:
        refuse(em, "OUTPUT of a BOOLEAN");
        break;
    case IRS_LOOP_UP: case IRS_LOOP_DOWN:
        refuse(em, "FOR");
        break;
    case IRS_ERRETURN:
        routine_erreturn(em, s);
        break;
    case IRS_SUB_ENTRY: case IRS_SUB_CALL: case IRS_SUB_RETURN: case IRS_SUB_END:
        refuse(em, "a handler, a routine inside a routine or a FOR over a list of values");
        break;
    default:
        refuse(em, "a statement the ND-100 back end does not make code for yet");
    }
}

/* ---- layout --------------------------------------------------------------------------- */

static int entry_words(const emitter *em, const entry *en)
{
    return en->content < 0 ? 1 : em->contents[en->content].words;
}

/* Gives every line its address and every list word its place, for the jumps marked long
 * so far. `start`: the address of the first line. */
static void lay_out(emitter *em, long start)
{
    size_t i, k;
    long   addr = start;
    size_t first_pending = 0;       /* entries[first_pending..] wait to be written */

    em->nentries = 0;
    em->nskips = 0;
    for (i = 0; i < em->nitems; i++) {
        item *it = &em->items[i];
        it->addr = addr;
        it->entry = -1;
        switch (it->kind) {
        case IT_LABEL:
            em->label_addr[it->n] = addr;
            break;
        case IT_BREAK:
            if (first_pending < em->nentries) {
                /* Would the oldest waiting word still be in reach at the next break? Count
                 * the lines up to there, the words that wait, the words those lines may
                 * add (two each at most) and the jump round the list. */
                long   span = 0, waiting = 0, may_add = 0;
                size_t j;
                for (j = i + 1; j < em->nitems && em->items[j].kind != IT_BREAK; j++)
                    if (em->items[j].kind != IT_LABEL) {
                        span++;
                        if (em->items[j].kind == IT_REF || em->items[j].kind == IT_JUMP)
                            may_add += 2;
                    }
                for (k = first_pending; k < em->nentries; k++)
                    waiting += entry_words(em, &em->entries[k]);
                if (addr + span + 1 + waiting + may_add - em->entries[first_pending].first_ref >
                    REACH) {
                    int skip = em->nskips++;
                    addr++;                             /* the jump round the list */
                    for (k = first_pending; k < em->nentries; k++) {
                        em->entries[k].addr = addr;
                        em->entries[k].after_item = (int)i;
                        em->entries[k].skip_label = skip;
                        addr += entry_words(em, &em->entries[k]);
                    }
                    first_pending = em->nentries;
                }
            }
            break;
        case IT_REF:
        case IT_JUMP:
            if (it->kind == IT_REF || it->is_long) {
                int want_content = it->kind == IT_REF ? it->n : -1;
                int want_label = it->kind == IT_REF ? -1 : it->n;
                for (k = first_pending; k < em->nentries; k++)
                    if (em->entries[k].content == want_content &&
                        em->entries[k].label == want_label)
                        break;
                if (k == em->nentries) {
                    entry *en;
                    em->entries = (entry *)grow(em->entries, &em->capentries, em->nentries + 1,
                                                sizeof *em->entries);
                    en = &em->entries[em->nentries++];
                    en->content = want_content;
                    en->label = want_label;
                    en->first_ref = addr;
                    en->addr = -1;
                    en->after_item = -1;
                    en->skip_label = -1;
                }
                it->entry = (int)k;
            }
            addr++;
            break;
        default:                    /* IT_INSN, IT_FRAME */
            addr++;
            break;
        }
    }
    for (k = first_pending; k < em->nentries; k++) {    /* the list at the end */
        em->entries[k].addr = addr;
        addr += entry_words(em, &em->entries[k]);
    }
}

/* Lays the routine out until no jump has to change its form, then checks every reach. */
static void settle(emitter *em, long start)
{
    size_t i;
    int    changed;

    do {
        changed = 0;
        lay_out(em, start);
        for (i = 0; i < em->nitems; i++) {
            item *it = &em->items[i];
            long  d;
            if (it->kind != IT_JUMP || it->is_long)
                continue;
            d = em->label_addr[it->n] - it->addr;
            if (d < -128 || d > REACH) {
                it->is_long = 1;                        /* PT 9: JMP I * n */
                changed = 1;
            }
        }
    } while (changed);
    for (i = 0; i < em->nitems; i++) {
        const item *it = &em->items[i];
        if (it->entry >= 0) {
            long d = em->entries[it->entry].addr - it->addr;
            if (d < -128 || d > REACH) {
                refuse(em, "a statement so long that its address words are out of the "
                           "reach of its instructions (127 words)");
                return;
            }
        }
    }
}

static void print_entries(emitter *em, int after_item)
{
    size_t k;
    int    skip = -1;
    for (k = 0; k < em->nentries; k++) {
        const entry *en = &em->entries[k];
        if (en->after_item != after_item)
            continue;
        if (en->skip_label >= 0 && skip < 0) {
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

static void print_routine(emitter *em)
{
    size_t i;
    for (i = 0; i < em->nitems; i++) {
        const item *it = &em->items[i];
        switch (it->kind) {
        case IT_INSN:  out(em, "\t%s\n", it->op); break;
        /* the word behind the call of 5INIT / 5ENTR: every word after the head that the
         * routine uses - parameters, value word, locals, waiting values (BE01: r3 4) */
        case IT_FRAME: out(em, "\t.word %d\n", em->frame_words + em->max_temps); break;
        case IT_REF:   out(em, "\t%s Lp%d\n", it->op, it->entry + em->lp_base); break;
        case IT_LABEL: out(em, "Ll%d:\n", it->n + em->ll_base); break;
        case IT_BREAK: print_entries(em, (int)i); break;
        case IT_JUMP:
            if (it->is_long)
                out(em, "\t%s i Lp%d\n", it->call ? "jpl" : "jmp", it->entry + em->lp_base);
            else
                out(em, "\t%s Ll%d\n", it->call ? "jpl" : "jmp", it->n + em->ll_base);
            break;
        }
    }
    print_entries(em, -1);
}

/* ---- routines, parameters, locals, calls ---------------------------------------------- */

#include "emit100_routines.inc"

/* ---- the module ----------------------------------------------------------------------- */

/* A name as BRF can hold it: 1 to 7 capital letters and digits. */
static int brf_name_ok(const char *name)
{
    size_t n = strlen(name), i;
    if (n == 0 || n > 7)
        return 0;
    for (i = 0; i < n; i++)
        if (!((name[i] >= 'A' && name[i] <= 'Z') || (name[i] >= '0' && name[i] <= '9')))
            return 0;
    return 1;
}

/* The data-elements, in the order of their places (PT 1). Returns the number of words. */
static long emit_data(emitter *em)
{
    const ir_unit *u = em->unit;
    size_t i;
    long   at = 0;                  /* words written */

    for (i = 0; i < u->nvars; i++) {
        const ir_var *v = &u->vars[i];
        long words = ((long)v->size + 1) / 2, k;
        if (v->external || v->exported) {
            refuse(em, "EXPORT or IMPORT of a data-element");
            return at;
        }
        if (v->offset % 2u != 0 || (long)(v->offset / 2u) < at) {
            refuse(em, "a data-element that does not start on a word of its own");
            return at;
        }
        if ((long)(v->offset / 2u) > at) {
            out(em, "\t.space %ld\n", (long)(v->offset / 2u) - at);
            at = (long)(v->offset / 2u);
        }
        out(em, "Lv%d:\t\t\t# %s\n", (int)i, v->name ? v->name : "");
        if (v->init == NULL)
            out(em, "\t.space %ld\n", words);
        else
            for (k = 0; k < words; k++) {
                unsigned hi = v->init[2 * k];
                unsigned lo = (uint32_t)(2 * k + 1) < v->size ? v->init[2 * k + 1] : 0u;
                out(em, "\t.word 0x%04x\n", (hi << 8) | lo);
            }
        at += words;
    }
    return at;
}

static void emit_main(emitter *em, const ir_routine *rt, long start)
{
    const ir_stmt *s;

    if (rt->stack == NULL) {
        refuse(em, "a main program without INISTACK");
        return;
    }
    if (rt->stack->external || !rt->stack->is_array || rt->stack->lower != 0 ||
        rt->stack->elem_size != 2) {
        refuse(em, "an INISTACK array that is not an INTEGER ARRAY of this module starting "
                   "at index 0");
        return;
    }
    if (!brf_name_ok(rt->name)) {
        refuse(em, "a program name that is not 1 to 7 letters and digits (how PLANC-100 "
                   "cuts a longer name for the loader is not measured)");
        return;
    }
    em->nlabels = rt->nlabels;
    em->label_addr = (long *)calloc((size_t)rt->nlabels + 1u, sizeof *em->label_addr);
    if (em->label_addr == NULL) {
        refuse(em, "out of memory");
        return;
    }

    /* PT 3: SAX 0, the call of 5INIT, and the five words 5INIT reads behind the call: the
     * number of frame words the program uses, the address of the stack array, its length
     * in words, and two zero words. */
    insn(em, "sax 0");
    ref(em, "jpl i", library(em, "5INIT"));
    new_item(em, IT_FRAME);
    insn(em, ".word Lv%d", (int)(rt->stack - em->unit->vars));
    insn(em, ".word %lu", (unsigned long)(rt->stack->size / 2u));
    insn(em, ".word 0");
    insn(em, ".word 0");
    for (s = rt->body; s && !em->why; s = s->next) {
        new_item(em, IT_BREAK);
        statement(em, s);
    }
    new_item(em, IT_BREAK);
    ref(em, "jpl i", library(em, "5QUIT"));                 /* PT 3: the end of the program */
    if (em->why)
        return;
    settle(em, start);
    if (em->why)
        return;

    out(em, "\t.globl %s\n", rt->name);
    /* which global name is the start address of the program: the stab 2AH (N_MAIN).
     * aout2brf writes a MAIN group for it, the others would be ENTR groups. */
    out(em, "\t.stabs \"%s\",0x2a,0,0,0\n", rt->name);
    out(em, "%s:\n", rt->name);
    print_routine(em);
    print_texts(em);            /* the texts of the main program; those of a routine stand
                                   after that routine (N100E 550-555) */
}

char *nd100_emit(const ir_unit *unit, size_t *len, const char **why)
{
    emitter           em;
    const ir_routine *main_rt = NULL;
    size_t            i;
    long              data_words;

    memset(&em, 0, sizeof em);
    em.unit = unit;
    ntexts = 0;
    if (unit->next) {
        refuse(&em, "more than one module in a source file");
    }
    for (i = 0; i < unit->nroutines && !em.why; i++) {
        const ir_routine *r = &unit->routines[i];
        if (r->is_main && main_rt == NULL)
            main_rt = r;
        else if (r->is_main)
            refuse(&em, "more than one main program");
        else if (main_rt != NULL && !r->outer)
            /* measured: the routines, the eight zero words, the main program (BE01).
             * Where a routine written after the main program goes was not measured. */
            refuse(&em, "a routine after the main program");
    }
    if (!em.why && main_rt == NULL)
        refuse(&em, "a module without a main program");

    out(&em, "# module %s: ND-100 code for nd100-as, written by plancc\n", unit->module);
    out(&em, "\t.text\n");
    data_words = em.why ? 0 : emit_data(&em);
    /* the routines in the order of the source, straight after the data (BE01 460). A
     * routine inside a routine has no code of its own (ir.h, `outer`). */
    for (i = 0; i < unit->nroutines && !em.why; i++) {
        const ir_routine *r = &unit->routines[i];
        if (!r->is_main && !r->outer)
            data_words = emit_routine(&em, r, data_words);
    }
    if (!em.why)
        set_routine(&em, main_rt);
    if (!em.why) {
        /* PT 3: eight zero words stand in front of the main program in every object the
         * real compiler wrote (an AFL 10 group). What uses them is not known
         * (design.md, open points); they are written because the real compiler writes
         * them. */
        out(&em, "\t.space 8\n");
        emit_main(&em, main_rt, data_words + 8);
    }
    free(em.items);
    free(em.contents);
    free(em.entries);
    free(em.label_addr);
    free(texts);
    texts = NULL;
    ntexts = captexts = 0;
    if (em.why) {
        free(em.out);
        if (why)
            *why = em.why;
        return NULL;
    }
    if (len)
        *len = em.len;
    return em.out;
}
