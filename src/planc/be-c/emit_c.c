/*
 * emit_c.c - the host back end: the intermediate form (src/planc/ir/ir.h) to plain C99.
 *
 * Design: docs/host/design.md. The short form:
 *
 *   - The program keeps the ND-500's view of storage. All data lies in one address space
 *     that the runtime owns (planc_mem); a PLANC address is a 4-byte offset into it. A
 *     data-element is read and written with planc_ld1/2/4 and planc_st1/2/4, which keep
 *     the ND-500's byte order (the most significant byte first). No PLANC data-element is
 *     a C variable.
 *   - A routine is a C function "void f(uint32_t pb)". pb is the frame of the caller (the
 *     B register at the CALL). The function makes its own frame on the PLANC stack the
 *     way ENTS does and keeps its address in the C variable B. Parameters, the value
 *     slot and locals are at the offsets the front end laid out (IRX_LOCAL).
 *   - The registers a PLANC program can see across a call are globals of the runtime:
 *     planc_w1 (in-value, out-value, error value), planc_k (the flag K: set by an error
 *     exit, tested after a call), planc_tos. Everything else of an expression lives in C
 *     temporaries t[n] of the function.
 *   - This file follows src/planc/be-nd500/emit.c step by step: the same order of working out
 *     operands, the same moment at which storage is read, the same size of every
 *     operation. Where emit.c writes an instruction, this file writes the C statement
 *     that does what the ND-500 Reference Manual says the instruction does. "ND5 n" is a
 *     line of that manual (ND-05.009.4), "CP n" a section of
 *     docs/be-nd500/code-patterns.md, "HM n" a section of docs/host/measurements.md.
 *
 * HOW A VALUE IS HELD
 *   gen() gives the text of a C expression of type uint32_t that stands for register 1
 *   after the ND-500 code for the expression: the value in the low `size` bytes. A narrow
 *   load and every narrow register operation leave the rest of the register zero (ND5
 *   2718, 4183, 4636, 4680, 4758, 5006); a constant is loaded as a whole word; IRX_NARROW
 *   of a value with a sign leaves the upper bytes as they were. uint32_t is right for
 *   every one of them: an ND-500 integer register is 32 bits.
 *
 * RULES A LATER CHANGE MUST KEEP (each is a decision of the owner or a measured fact)
 *   - The ND-500's memory picture and integer sizes, on every host: one byte array, most
 *     significant byte first, 4-byte addresses that are offsets, and no host type that
 *     touches PLANC data (decided 2026-10-12; docs/host/design.md 1). Do not turn a
 *     data-element into a C variable "because it is faster": equivalence, FORCE, records,
 *     BYTES over other data and the parameters of monitor calls all read the bytes.
 *   - No trap is enabled in a PLANC program linked the usual way, so nothing here may
 *     stop on overflow, on a divide by zero or on a shift count that is too big: the
 *     runtime routine gives the value the machine leaves
 *     (docs/measurements/nd500-traps-2026-10-11.md; src/planc/runtime/planc_arith.c).
 *   - This file chooses nothing about sign or size. Which divide a `/` gets, whether a
 *     SHIFT is logical and in which size an operator works were measured on the real
 *     compiler and are decided in src/planc/fe/lower.c (`divide`, `shift`, `const_size`;
 *     docs/measurements/backend-2026-10-11.md 1.2, 1.4, 1.23, 1.24). They arrive here as
 *     ir_expr.size and ir_expr.no_sign and are only carried out. Some of them differ from
 *     the manual (40000 / 200 is 65409 for a (0:65535) and a (0:255) operand); that is
 *     what the real compiler does and it must not be "put right" here.
 *   - A construct this file cannot do properly is refused by name (refuse()); it never
 *     writes C that gives a likely value. The list is docs/host/design.md 8.
 *
 * WHAT IS NOT COVERED
 *   - REAL is carried by the float word of the ND-500 in a uint32_t, and every operation on
 *     it is a call of the runtime's own float arithmetic (src/planc/runtime/planc_real.c); a host
 *     float is never used (BUGS.md B3, B4). A REAL8 (and REAL PRECISION of 7 or more) is
 *     the 64-bit double of the ND-500 in a uint64_t (dt[n], planc_ld8/planc_st8), with the
 *     D routines of the same file (planc_d_*): + - * /, NEG, ABS, the relations, INCR,
 *     DECR, W/H/BY DCONV, D WCONV, F DCONV, D FCONR, and OUTPUT through D FCONR.
 *     A REAL8 in-value and out-value go in planc_d1 (D1), a REAL8 parameter in its 8-byte
 *     slot. `r ** n` on a REAL or REAL8: planc_f_axi / planc_d_axi (the manual-settled
 *     cases; the rest stops the program by name). INPUT into a REAL8 (F DCONV of the REAL,
 *     or the eight bytes behind
 *     $REAL-PRECISION) and OUTPUT of the eight bytes behind $REAL-PRECISION are built.
 *     Refused by name: a REAL8 read
 *     served from a register; INPUT of a REAL typed without a point stops the program
 *     (src/planc/runtime/planc_real_in.c, BUGS.md H21).
 *   - --target 100: the driver refuses "--emit c" with it, because the offsets and sizes
 *     this file gets would be the ND-100's (src/planc/driver/planc.c).
 *   - Not built or run on Windows, macOS, ARM or a big-endian host (design.md 9).
 */
#include "emit_c.h"

#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A short piece of C text: an expression.
 * LIMIT: mk() below writes into these 128 bytes; a text of 128 characters or more is cut,
 * mk() notes it (mk_cut) and the unit is refused ("an expression longer than 127
 * characters of C"), so cut C never leaves this file. The texts made today are an
 * address, a load, a compare of two of those or a temporary, and none comes near that
 * length - but a C name is built from a PLANC name of up to 95 characters (cname,
 * fn_name), and nothing ties the two sizes together. out() checks its own 1024 bytes and
 * refuses too. No document says where 128 came from. */
typedef struct
{
    char s[128];
} txt;

typedef struct
{
    char *text; /* the text being written */
    size_t len;
    size_t cap;
    const ir_unit *unit;
    int module;                /* number of the module in the file, from 0 */
    const ir_routine *rt;      /* the routine being written */
    int temps;                 /* C temporaries t[n] used so far in this function */
    int dtemps;                /* C temporaries dt[n] (uint64_t) for REAL8 values, the D
                                  registers: a 64-bit double does not fit t[n] */
    int own_labels;            /* labels made here: their numbers start at nlabels */
    unsigned char *label_used; /* one byte per label: a goto names it */
    size_t label_cap;
    int resumes; /* places a local subroutine can come back to */
    int uses_dispatch;
    /* words in the frame after what the front end laid out: storage for values whose
     * ADDRESS is passed (a STANDARD routine, a monitor call) - as in emit.c */
    uint32_t ftemp_base;
    int ftemps;
    int max_ftemps;
    int ftemp_floor;
    const char *why; /* the first construct that was refused, or NULL */
    /* The facts of the ND-500 back end's register memory (src/planc/ir/ir_facts.h,
     * docs/host/register-memory-on-host.md), or NULL when the program needs none: no
     * read of the program is served from a register that may hold another value than its
     * data-element. With facts every function has the copies rg[4..7] of W1..W4. */
    ir_facts *facts;
    uint32_t word_end; /* the number of fw words this function needs: one past
                                       the highest frame word (in words) a WORD fact put a
                                       waiting value into, or 0 */
    /* -g (c_emit_lines): the two file names of the #line lines, each already written as
     * a C string with its quotes; NULL without -g, and then no #line is written */
    const char *line_source; /* the PLANC source file */
    const char *line_c;      /* the C file itself */
    uint32_t line_last;      /* the source line of the last line mark in the body, 0: none */
    size_t nl_pos;           /* the newlines of text[0 .. nl_pos) are counted ... */
    size_t nl_count;         /* ... and there are this many */
    int dbg_locals;          /* -g: the routine being written has the pointer LOCALS */
    int dbg_data;            /* -g: the module being written has the pointer DATA */
    /* inline assembly (gen_asm): bit n-1 set when Wn was written by an instruction of the
     * run of $* instructions being written (a run ends at any other statement); asm_cmp 1
     * when the run has set the condition by COMP2 or TEST */
    unsigned asm_known;
    int asm_cmp;
} cg;

/* ---- the register memory of the real compiler (ir_facts.h) ---------------------------
 *
 * A host program prints what the real ND-500 program prints (PLAN.md Q21). Where the
 * real compiler serves a read from a register that holds another value than the
 * data-element - the mark of probe BE08: "w =: u1; u1 =: w" keeps 300 in W1 and stores
 * 44 into u1, and the read of u1 is W1 - the ND-500 back end says so with a FROM fact,
 * and says with KEEP facts what went into each register. The C program keeps a copy of
 * W1..W4, rg[4] to rg[7], assigned where a KEEP stands, and a FROM read takes the copy.
 * The rules live in src/planc/be-nd500/regs.inc only. */
static const ir_fact *fact_of(cg *g, const void *e, int kind)
{
    return g->facts ? ir_facts_find(g->facts, e, kind) : NULL;
}

static void refuse(cg *g, const char *what);

static char refusal[256];

/* 1 when mk() had to cut a text; out() and c_emit_facts turn it into a refusal */
static int mk_cut;

/* Notes that the unit holds something this file cannot do properly. Only the FIRST
 * reason is kept; the caller that refused goes on and writes some C text (often "0u") so
 * that the walk can finish, and c_emit throws the whole text away at the end when `why`
 * is set. So no text made after a refusal is ever handed out - do not add a way out of
 * c_emit that returns the text without looking at `why`. The driver prints the reason
 * (planc.c) and the gate counts a refused program as a failure (tests/host/e2e_host.c). */
static void refuse(cg *g, const char *what)
{
    if (!g->why)
    {
        snprintf(refusal, sizeof refusal, "the host back end does not compile %s yet", what);
        g->why = refusal;
    }
}

static void grow(cg *g, const char *s, size_t n)
{
    if (g->len + n + 1 > g->cap)
    {
        size_t want = (g->len + n + 1) * 2;
        char *bigger = (char *)realloc(g->text, want);
        if (!bigger)
        {
            /* the text so far stays where it is; c_emit throws it away because `why` is set */
            refuse(g, "out of memory");
            return;
        }
        g->text = bigger;
        g->cap = want;
    }
    memcpy(g->text + g->len, s, n);
    g->len += n;
    g->text[g->len] = 0;
}

static void out(cg *g, const char *fmt, ...)
{
    char line[1024];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof line)
    {
        refuse(g, "a statement this long");
        return;
    }
    if (mk_cut) /* a piece of this line (or an earlier one) was cut by mk() */
    {
        refuse(g, "an expression longer than 127 characters of C");
    }
    grow(g, line, (size_t)n);
}

static txt mk(const char *fmt, ...)
{
    txt t;
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(t.s, sizeof t.s, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof t.s)
    {
        mk_cut = 1;
    }
    return t;
}

/* ---- names -------------------------------------------------------------------------- */

/* A PLANC name as part of a C name: letters, digits and '_' stay, anything else is '_'.
 * LIMIT: two names that differ only in such a character become the same C name, and a
 * name longer than the buffer is cut. Neither is tested for. Which characters a name
 * can hold by the time it gets here is the front end's business (src/planc/fe/parse.c: only
 * the first ten characters of a PLANC name count, RM 3801, probe LEX06). */
static const char *cname(const char *name, char *buf, size_t cap)
{
    size_t i;
    for (i = 0; name[i] && i + 1 < cap; i++)
    {
        char c = name[i];
        int ok =
            (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        buf[i] = ok ? c : '_';
    }
    buf[i] = 0;
    return buf;
}

/* The C function of a routine. One that other modules reach (EXPORT) or that lies in
 * another module (IMPORT) has the name every module agrees on: planc_p_NAME
 * (docs/host/design.md 7; a data-element is planc_x_NAME, see c_emit).
 * The name is used as the intermediate form gives it. The real compiler cuts an external
 * name at 10 characters in the object file (`BLANKSCREE`; PLAN.md "the final files must
 * match"). This file does no cutting of its own: if two exported names of one program
 * are the same in their first 10 characters, the real linker sees one name and the C
 * linker sees whatever the front end handed over. Not tested with a probe. */
static const char *fn_name(cg *g, const ir_routine *r, char *buf, size_t cap)
{
    char n[96];
    cname(r->name, n, sizeof n);
    if (r->external || r->exported)
    {
        snprintf(buf, cap, "planc_p_%s", n);
    }
    else
    {
        snprintf(buf, cap, "p%d_%s", g->module, n);
    }
    return buf;
}

/* ---- labels ------------------------------------------------------------------------- */

static void mark_label(cg *g, int id)
{
    if ((size_t)id >= g->label_cap)
    {
        size_t want = ((size_t)id + 64) * 2;
        unsigned char *bigger = (unsigned char *)realloc(g->label_used, want);
        if (!bigger)
        {
            /* a label that is not marked is dropped, and c_emit throws the text away */
            refuse(g, "out of memory");
            return;
        }
        g->label_used = bigger;
        memset(g->label_used + g->label_cap, 0, want - g->label_cap);
        g->label_cap = want;
    }
    g->label_used[id] = 1;
}

/* A label of the intermediate form has its own number; one made here comes after them.
 * A C compiler warns about a label no goto names, so a label is first written as a line
 * that starts with the byte 1 and is turned into "Jn:;" - or dropped - when the function
 * is complete and it is known whether a goto names it. */
static int own_label(cg *g)
{
    return g->rt->nlabels + g->own_labels++;
}

static void go(cg *g, int id)
{
    mark_label(g, id);
    out(g, "    goto J%d;\n", id);
}

static void define_label(cg *g, int id)
{
    out(g, "\001%d\n", id);
}

/* ---- sizes and temporaries ---------------------------------------------------------- */

static txt new_temp(cg *g)
{
    return mk("t[%d]", g->temps++);
}

/* A temporary for the value of `e`: dt[n], a uint64_t, when `e` is a REAL8 (the D registers
 * of the ND-500 hold the 64-bit double, 7.2.6: 55 significant bits, so it is kept as its raw
 * 64 bits and never as a host double of 53), else t[n]. */
static txt temp_of(cg *g, const ir_expr *e)
{
    if (e && e->real == IR_REAL_D)
    {
        return mk("dt[%d]", g->dtemps++);
    }
    return new_temp(g);
}

/* The runtime routine of a floating operation on `e`: planc_f_<op> for a REAL (F),
 * planc_d_<op> for a REAL8 (D; src/planc/runtime/planc_real.c). */
static const char *real_op(const ir_expr *e, const char *op)
{
    /* string literals: the name is used after gen() of the operands has run */
    static const char *const names[][2] = {
        {"planc_f_add", "planc_d_add"}, {"planc_f_sub", "planc_d_sub"},
        {"planc_f_mul", "planc_d_mul"}, {"planc_f_div", "planc_d_div"},
        {"planc_f_neg", "planc_d_neg"}, {"planc_f_abs", "planc_d_abs"},
    };
    size_t i;
    int d = e->real == IR_REAL_D;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        if (strcmp(names[i][0] + 8, op) == 0)
        {
            return names[i][d];
        }
    }
    return "planc_no_such_real_op";
}

/* A read the ND-500 back end served from a register (FROM): the copy of the register.
 * STOP: the register's value was not followed; the compile is refused by name. */
static int fact_read_c(cg *g, const ir_expr *e, txt *res)
{
    const ir_fact *f = fact_of(g, e, IR_FACT_STOP);
    if (f)
    {
        refuse(g, f->text);
        *res = mk("0u");
        return 1;
    }
    f = fact_of(g, e, IR_FACT_CONST); /* W STZ / W SET1 from a stale entry (RM07) */
    if (f)
    {
        *res = mk("0x%xu", (unsigned)f->size);
        return 1;
    }
    f = fact_of(g, e, IR_FACT_FROM);
    if (!f)
    {
        return 0;
    }
    if (e->real == IR_REAL_D)
    {
        /* rg[] are copies of the 32-bit W registers; a D register read again was not
         * followed for the host */
        refuse(g, "a REAL8 read served from a D register (BUGS.md H21)");
        *res = mk("0u");
        return 1;
    }
    *res = mk("rg[%d]", f->reg);
    return 1;
}

/* The value of `e` went into a register (KEEP): the copy is assigned here, cut to the
 * size the fact names (a constant loaded in the size of its place). */
static void fact_keep_c(cg *g, const ir_expr *e, const char *value)
{
    const ir_fact *f = fact_of(g, e, IR_FACT_KEEP);
    if (!f)
    {
        return;
    }
    if (e->real == IR_REAL_D)
    {
        refuse(g, "a REAL8 kept in a D register for a later read (BUGS.md H21)");
        return;
    }
    if (f->size == 1 || f->size == 2)
    {
        out(g, "    rg[%d] = (%s) & 0x%xu;\n", f->reg, value, f->size == 1 ? 0xFFu : 0xFFFFu);
    }
    else
    {
        out(g, "    rg[%d] = %s;\n", f->reg, value);
    }
}

/* One more word of the frame, after what the front end laid out, for a value whose
 * ADDRESS is passed (a STANDARD routine, #MON_P). The real compiler does the same:
 * `mix(2,40)` is `BY MOVE 2B,B.30B:S`, `W MOVE 50B,B.24B:S`, `CALL mix,2B,B.30B:S,
 * B.24B:S` (docs/measurements/backend-2026-10-11.md 1.16, 1.19). Which word the real
 * compiler picks was not copied; ours come after the locals, so a frame is bigger than
 * the real one by these words. `ftemp_floor` is moved up at the entry and the end of a
 * local subroutine (IRS_SUB_ENTRY, IRS_SUB_END in gen_statement): words given out
 * before that point are not given out again after it. Why that is needed is written in
 * no document; src/planc/be-nd500/emit.c is named as the model for these words in the
 * comment on the struct above. */
static int push_ftemp(cg *g)
{
    int at = (int)g->ftemp_base + (4 * (g->ftemp_floor + g->ftemps++));
    if (g->ftemp_floor + g->ftemps > g->max_ftemps)
    {
        g->max_ftemps = g->ftemp_floor + g->ftemps;
    }
    return at;
}

static void pop_ftemps(cg *g, int n)
{
    g->ftemps -= n;
}

/* ---- operands ----------------------------------------------------------------------- */

static int is_direct(const ir_expr *e)
{
    return e && (e->kind == IRX_CONST || e->kind == IRX_VAR || e->kind == IRX_LOCAL);
}

/* Can the expression be the operand of an instruction of this size as it is (emit.c)? */
static int is_operand(const ir_expr *e, int size)
{
    return e && (e->kind == IRX_CONST ||
                 ((e->kind == IRX_VAR || e->kind == IRX_LOCAL) && e->size == size));
}

/* The address of a data-element of the module plus `add` bytes. The module's own data
 * starts at D<m>; an imported data-element lies where its module says (X<m>_<n>, asked
 * for once when the data of this file is placed). The sum wraps in 32 bits, as an ND-500
 * address does. */
static txt var_addr(cg *g, const ir_var *v, int32_t add)
{
    if (v->external)
    {
        return mk("(X%d_%" PRIu64 " + 0x%" PRIx64 "u)", g->module, (uint64_t)(v - g->unit->vars),
                  (uint64_t)(uint32_t)add);
    }
    return mk("(D%d + 0x%" PRIx64 "u)", g->module, (uint64_t)(uint32_t)(v->offset + (uint32_t)add));
}

/* The address of IRX_VAR or IRX_LOCAL storage. */
static txt direct_addr(cg *g, const ir_expr *e)
{
    if (e->kind == IRX_VAR)
    {
        return var_addr(g, e->var, e->value);
    }
    return mk("(B + 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->value);
}

/* The text of a constant. A REAL constant (ir.h, ir_expr.real) is either the float word
 * itself (`hi` 1: the instruction has the 4-byte constant) or a whole number that the
 * machine turns into a float (`hi` 0: an integer operand, table 13 of the manual); the
 * conversion of a whole number below 2**23 is exact. */
static txt const_text(const ir_expr *e)
{
    if (e->real == IR_REAL_D)
    {
        /* A REAL8 constant (lower.c new_real8_const): `hi` 0 a whole number from -32767 to
         * 32767, the integer operand the machine converts (exact in 55 bits); `hi` 1 the
         * 8-byte constant, `value` its high word and `lo` its low word, as the real
         * compiler writes it after the byte CC (real8-2026-10-19.md 4). */
        if (!e->hi)
        {
            return mk("planc_d_from_int(4, 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->value);
        }
        return mk("planc_d_k(UINT64_C(0x%08" PRIx64 "%08" PRIx64 "))", (uint64_t)(uint32_t)e->value,
                  (uint64_t)(uint32_t)e->lo);
    }
    if (e->real && !e->hi)
    {
        return mk("planc_f_from_int(4, 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->value);
    }
    if (e->real)
    {
        /* the float word as ND bits; planc_f_k makes it the REAL of the runtime's build (the
         * same word, or an IEEE single under -DPLANC_REAL_IEEE: src/planc/runtime/planc_rt.h) */
        return mk("planc_f_k(0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->value);
    }
    return mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)e->value);
}

/* A constant or directly addressed storage as an operand of an instruction of `size`
 * bytes. The storage is read where the text is used - at the instruction, as on the
 * ND-500. */
static txt operand(cg *g, const ir_expr *e, int size)
{
    txt r;
    if (e->kind == IRX_CONST)
    {
        return const_text(e);
    }
    if (fact_read_c(g, e, &r)) /* served from a register: the copy */
    {
        r = mk("%s", r.s);
    }
    else
    {
        r = mk("planc_ld%d%s", size, direct_addr(g, e).s);
    }
    fact_keep_c(g, e, r.s); /* the read went into a register */
    return r;
}

static txt gen(cg *g, const ir_expr *e);
static void gen_output(cg *g, const ir_stmt *s);
static void build_sub_array(cg *g, const ir_expr *e, txt d[3]);
static void text_span(cg *g, const ir_expr *e, txt *addr, txt *len);
static uint32_t string_layout(cg *g, const ir_unit *u, uint32_t *off);

/* A place that needs working out - an array element, a bit, storage behind an address -
 * is used in two steps, as in emit.c: place_prepare works out the index or the address
 * (into a temporary if that needs code; else it is read where the place is used),
 * place_addr gives the address. */
typedef struct
{
    txt inner;
    int has;
} prep;

static prep place_prepare(cg *g, const ir_expr *p)
{
    const ir_expr *inner = p->kind == IRX_ELEM || p->kind == IRX_BIT ? p->b
                           : p->kind == IRX_AT                       ? p->a
                                                                     : NULL;
    prep r;
    r.has = 0;
    r.inner.s[0] = 0;
    if (!inner)
    {
        return r;
    }
    r.has = 1;
    r.inner = is_operand(inner, 4) ? operand(g, inner, 4) : gen(g, inner);
    return r;
}

/* The address an array has for index 0 (IRX_ELEM.a, IRX_BIT.a). */
static txt array_base(cg *g, const ir_expr *a)
{
    if (a->kind == IRX_VAR || a->kind == IRX_LOCAL)
    {
        return direct_addr(g, a);
    }
    if (a->kind == IRX_DESC && !a->var) /* the first word of a descriptor in the frame */
    {
        return mk("planc_ld4(B + 0x%" PRIx64 "u)", (uint64_t)(uint32_t)a->value);
    }
    if (a->kind == IRX_DESC) /* ... of an array pointer of the module */
    {
        return mk("planc_ld4%s", var_addr(g, a->var, a->value).s);
    }
    if (a->kind == IRX_AT && a->shape == 1 && a->a)
    {
        /* a row of bits in a record behind an address (lower.c, packed_field_bit_elem;
         * probe tests/oracle/be PKU33): the address read, then `value` bytes on */
        return mk("(%s + 0x%" PRIx64 "u)", gen(g, a->a).s, (uint64_t)(uint32_t)a->value);
    }
    refuse(g, "this kind of array");
    return mk("0u");
}

static txt place_addr(cg *g, const ir_expr *p, prep pr)
{
    if (p->kind == IRX_ELEM) /* the index is scaled by the element size */
    {
        return mk("(%s + %s * %uu)", array_base(g, p->a).s, pr.inner.s, (unsigned)p->size);
    }
    if (p->kind == IRX_AT)
    {
        return mk("(%s + 0x%" PRIx64 "u)", pr.inner.s, (uint64_t)(uint32_t)p->value);
    }
    if (p->kind == IRX_VAR || p->kind == IRX_LOCAL)
    {
        return direct_addr(g, p);
    }
    refuse(g, "this kind of place");
    return mk("0u");
}

/* ---- places packed by bits: RECORD PACKED, BOOLEAN ARRAY PACKED ---------------------- */

#include "packed.inc"

/* c_emit_set_no_main (emit_c.h): 1 when this unit is loaded after the program's first unit and
 * its PROGRAM gets no main(). */
static int c_no_main;

void c_emit_set_no_main(int no_main)
{
    c_no_main = no_main;
}

/* ---- conditions --------------------------------------------------------------------- */

static ir_cmp opposite(ir_cmp c)
{
    switch (c)
    {
    case IRC_EQ:
        return IRC_NE;
    case IRC_NE:
        return IRC_EQ;
    case IRC_GT:
        return IRC_LE;
    case IRC_LT:
        return IRC_GE;
    case IRC_GE:
        return IRC_LT;
    default:
        return IRC_GT;
    }
}

/* "a cmp b" on the low `size` bytes: with sign (planc_sN), or without (planc_zN) for
 * the jumps IF >>, IF << and their kin (CP 7.5). Equality needs no sign.
 * `no_sign` comes from the front end and must be taken as it is: ONE operand of a type
 * that is never negative (INTEGER RANGE from 0 up in one or two bytes, BYTE) makes the
 * whole compare one without sign, so `u1 > s1` is FALSE for 200 against -50. That is
 * what PLANC-500 G emits (`BY COMP2 u1,s1`, `IF <<= GO`; probes BE06, BE15;
 * docs/measurements/backend-2026-10-11.md 1.4, marked "differs from the manual"). Do not
 * widen the two sides here to make the answer "right". */
static txt compare(ir_cmp c, int no_sign, int size, const char *a, const char *b)
{
    const char *op = c == IRC_EQ   ? "=="
                     : c == IRC_NE ? "!="
                     : c == IRC_GT ? ">"
                     : c == IRC_LT ? "<"
                     : c == IRC_GE ? ">="
                                   : "<=";
    char f = no_sign || c == IRC_EQ || c == IRC_NE ? 'z' : 's';
    return mk("planc_%c%d(%s) %s planc_%c%d(%s)", f, size, a, op, f, size, b);
}

/* "a cmp b" on two REAL values: the sign of planc_f_cmp (the ND-500 float compare, which
 * knows that an exponent field of 0 is zero) against 0; `dbl` 1: two REAL8 values, D COMP2 /
 * D COMP, planc_d_cmp. */
static txt compare_real(ir_cmp c, int dbl, const char *a, const char *b)
{
    const char *op = c == IRC_EQ   ? "=="
                     : c == IRC_NE ? "!="
                     : c == IRC_GT ? ">"
                     : c == IRC_LT ? "<"
                     : c == IRC_GE ? ">="
                                   : "<=";
    return mk("planc_%c_cmp(%s, %s) %s 0", dbl ? 'd' : 'f', a, b, op);
}

static void gen_jump(cg *g, const ir_expr *e, int target, int when);

/* gen_jump for a relation: the compare and the jump (emit.c gen_jump, case REL). */
static void gen_jump_rel(cg *g, const ir_expr *e, int target, int when)
{
    txt a;
    txt b;
    int size = e->a->kind == IRX_CONST ? e->b->size : e->a->size;
    ir_cmp c = when ? e->cmp : opposite(e->cmp);

    if (is_operand(e->a, size) && is_operand(e->b, size))
    {
        a = operand(g, e->a, size); /* X COMP2 a,b */
        b = operand(g, e->b, size);
    }
    else if (is_operand(e->b, size))
    {
        a = gen(g, e->a); /* Xn COMP b */
        b = operand(g, e->b, size);
    }
    else
    {
        /* the left side first; a plain left side is read at the compare */
        if (is_operand(e->a, size))
        {
            a = operand(g, e->a, size);
        }
        else
        {
            a = gen(g, e->a);
        }
        b = gen(g, e->b);
    }
    if (e->a->real || e->b->real)
    {
        /* F COMP2 / F COMP (D COMP2 / D COMP for a REAL8): the two floats compared as
         * numbers (planc_f_cmp, planc_d_cmp) */
        int dbl = e->a->real == IR_REAL_D || e->b->real == IR_REAL_D;
        out(g, "    if (%s)", compare_real(c, dbl, a.s, b.s).s);
    }
    else
    {
        out(g, "    if (%s)", compare(c, e->no_sign, size, a.s, b.s).s);
    }
    go(g, target);
}

/* Jumps to the label if the BOOLEAN e is `when` (emit.c gen_jump; CP 5). */
static void gen_jump(cg *g, const ir_expr *e, int target, int when)
{
    txt a;

    if (!e)
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        if ((e->value != 0) == (when != 0))
        {
            go(g, target);
        }
        return;
    case IRX_BNOT:
        gen_jump(g, e->a, target, !when);
        return;
    case IRX_AND:
    case IRX_OR:
        if (!e->is_bool)
        {
            break;
        }
        /* AND jumps away on the first part that is FALSE, OR on the first that is TRUE.
         * So the right operand is NOT worked out when the left one settles the answer -
         * a store or a call in it does not happen. The real compiler does the same in the
         * condition of an IF (tutorial program ch05/T0510, docs/tutorial/new-findings.md
         * B 4; the manual allows it, RM 5.3). As a VALUE (`a = 1 OR ... =: flag`) it was
         * not measured; there is_bool decides which way the intermediate form goes. */
        if ((e->kind == IRX_AND) == !when)
        {
            gen_jump(g, e->a, target, when);
            gen_jump(g, e->b, target, when);
        }
        else
        {
            int skip = own_label(g);
            gen_jump(g, e->a, skip, !when);
            gen_jump(g, e->b, target, when);
            define_label(g, skip);
        }
        return;
    case IRX_BIT:
    {
        /* BI TEST set(Wn): the bit is 1 - a member (CP 9.2) */
        prep pr = place_prepare(g, e);
        out(g, "    if (%splanc_bit(%s, %s))", when ? "" : "!", array_base(g, e->a).s, pr.inner.s);
        go(g, target);
        return;
    }
    case IRX_BITFIELD:
    case IRX_BITELEM:
        /* packed.inc: BI TEST array(Wn), or the byte of a BOOLEAN component and a mask.
         * Any other component of some bits is read as a value and tested below. */
        if (packed_jump(g, e, target, when))
        {
            return;
        }
        break;
    case IRX_REL:
        gen_jump_rel(g, e, target, when);
        return;
    default:
        break;
    }
    /* a BOOLEAN value: W TEST - the whole word against 0 (CP 5) */
    a = is_operand(e, 4) ? operand(g, e, 4) : gen(g, e);
    out(g, "    if (%s %s 0u)", a.s, when ? "!=" : "==");
    go(g, target);
}

/* ---- expressions -------------------------------------------------------------------- */

/* The two-operand instructions "Xn op operand": the result in the low `size` bytes, the
 * rest of the register zero. `fn` is a C operator, or the name of a runtime routine that
 * takes the size first. The order of the three cases is emit.c's gen_binary. */
static txt gen_binary(cg *g, const ir_expr *e, const char *op, int is_fn)
{
    int size = e->size;
    txt a;
    txt b;
    txt r;

    if (is_operand(e->b, size))
    {
        a = gen(g, e->a);
        b = operand(g, e->b, size);
    }
    else if (is_operand(e->a, size))
    {
        b = gen(g, e->b); /* the right side first, the plain left one is read last */
        a = gen(g, e->a);
    }
    else
    {
        a = gen(g, e->a);
        b = gen(g, e->b);
    }
    r = temp_of(g, e);
    if (e->real)
    {
        /* F ADD2 / F SUB2 / F MUL2 / F DIV2 and the register forms, and the D forms for a
         * REAL8: `op` is the runtime routine of the ND-500's own float arithmetic
         * (planc_real.c); no host float */
        out(g, "    %s = %s(%s, %s);\n", r.s, op, a.s, b.s);
    }
    else if (is_fn)
    {
        out(g, "    %s = %s(%d, %s, %s);\n", r.s, op, size, a.s, b.s);
    }
    else
    {
        out(g, "    %s = planc_z%d(%s %s %s);\n", r.s, size, a.s, op, b.s);
    }
    return r;
}

/* Both operands of a three-operand instruction (DIV4, UDIV, IXI) as emit.c's
 * two_operands has them: a plain operand is read by the instruction itself, anything
 * else is worked out first, the left one before the right one. */
static void two_operands(cg *g, const ir_expr *e, txt *a, txt *b)
{
    int size = e->size;
    *a = is_operand(e->a, size) ? operand(g, e->a, size) : gen(g, e->a);
    *b = is_operand(e->b, size) ? operand(g, e->b, size) : gen(g, e->b);
}

static txt gen_call(cg *g, const ir_expr *e);
static void gen_mon_call(cg *g, const ir_expr *e);
static void gen_descriptor(cg *g, const ir_expr *e, const char *slot);
static void after_call(cg *g, int handler, uint32_t leave_slot);
static void call_sub(cg *g, int label);

/* Stores the low `size` bytes of a value. */
static void store(cg *g, int size, const char *addr, const char *value)
{
    out(g, "    planc_st%d(%s, %s);\n", size, addr, value);
}

static txt gen_node(cg *g, const ir_expr *e);

/* An expression's value; when it went into a register the real compiler later serves a
 * read from (a KEEP fact on a node that is not a plain read - those are in operand), the
 * copy of the register is assigned too. */
static txt gen(cg *g, const ir_expr *e)
{
    const ir_fact *w;
    txt r = gen_node(g, e);
    if (e && e->kind != IRX_VAR && e->kind != IRX_LOCAL)
    {
        fact_keep_c(g, e, r.s);
    }
    w = fact_of(g, e, IR_FACT_WORD);
    if (w && w->reg >= 0 && (w->size == 1 || w->size == 2 || w->size == 4))
    {
        /* the real program lets this value wait in the frame word B.w, where a handler
         * that runs before the value is used may put its own part result (FL04,
         * docs/be-nd500/byte-differences.md 32). The host's frame is laid out otherwise,
         * so the word is not a place in the program's memory but fw[w / 4], one C word per
         * frame word of the real compiler: two part results the real compiler puts into
         * one word share one fw, and nothing else is touched. Stored as the register
         * store writes it (Hn =: / BYn =: keep the low part). */
        uint32_t idx = (uint32_t)w->reg / 4u;
        if (w->size == 4)
        {
            out(g, "    fw[%" PRIu64 "] = %s;\n", (uint64_t)idx, r.s);
        }
        else
        {
            out(g, "    fw[%" PRIu64 "] = (%s) & 0x%xu;\n", (uint64_t)idx, r.s,
                w->size == 1 ? 0xFFu : 0xFFFFu);
        }
        if (idx + 1u > g->word_end)
        {
            g->word_end = idx + 1u;
        }
        r = mk("fw[%" PRIu64 "]", (uint64_t)idx);
    }
    return r;
}

/*
 * "i CONVERT REAL" and "r CONVERT INTEGER" (IRX_ITOR, IRX_RTOI): W FCONV i,F1 and F WCONV
 * r,W1. The source is read where it is, in the size it has.
 *   A constant that is converted: the real compiler writes it in the smallest UNSIGNED size
 *   (0 a word, 1 to 255 a byte, 256 to 65535 a halfword, more a word; probe RL11) and the
 *   machine reads it back WITH a sign, so 128 CONVERT REAL is -128.0 and 200 is -56.0
 *   (probe RL13, real-compiler-faults.md 1.30). The real program does that, and so does
 *   this one.
 *   The conversion of an integer to a float is not rounded (ND5 15.2), the conversion
 *   back drops the fraction; a REAL that does not fit the integer stops the program
 *   (planc_f_to_int).
 */
static txt gen_convert(cg *g, const ir_expr *e)
{
    txt a;
    txt r;
    int size;

    if (e->kind == IRX_RTOI && e->shape == 1)
    {
        /* tests/oracle dcl K4P323, measured on PLANC-500 G only (ir.h, IRX_RTOI) */
        refuse(g, "a REAL as an array index (built for the ND-500 only)");
        return mk("0u");
    }

    if (e->kind == IRX_ITOR)
    {
        if (e->a->kind == IRX_CONST)
        {
            uint32_t k = (uint32_t)e->a->value;
            size = k == 0u ? 4 : k <= 255u ? 1 : k <= 65535u ? 2 : 4;
            a = mk("0x%" PRIx64 "u", (uint64_t)k);
        }
        else
        {
            size = e->a->size;
            a = is_operand(e->a, size) ? operand(g, e->a, size) : gen(g, e->a);
        }
        r = temp_of(g, e);
        /* a REAL8 target: W DCONV / H DCONV / BY DCONV i,D1 (real8-2026-10-19.md 3) */
        out(g, "    %s = planc_%c_from_int(%d, %s);\n", r.s, e->real == IR_REAL_D ? 'd' : 'f',
            size, a.s);
        return r;
    }
    if (e->kind == IRX_FTOD)
    {
        /* F DCONV r,D1: the REAL as a REAL8, exact (15.2) */
        a = is_operand(e->a, 4) ? operand(g, e->a, 4) : gen(g, e->a);
        r = temp_of(g, e);
        out(g, "    %s = planc_d_from_f(%s);\n", r.s, a.s);
        return r;
    }
    if (e->kind == IRX_DTOF)
    {
        a = is_operand(e->a, 8) ? operand(g, e->a, 8) : gen(g, e->a);
        r = temp_of(g, e);
        if (e->real == IR_REAL_D)
        {
            /* both sides a REAL8 (behind $REAL-PRECISION 8, ir.h IRX_DTOF): D1 := a */
            out(g, "    %s = %s;\n", r.s, a.s);
            return r;
        }
        /* D FCONR d,F1: rounded by 7.2.7 (15.3; BUGS.md H21 item 5 for what nd500x does) */
        out(g, "    %s = planc_d_to_f(%s);\n", r.s, a.s);
        return r;
    }
    if (e->a->real == IR_REAL_D)
    {
        /* D WCONV / D HCONV / D BYCONV d,W1: the fraction dropped */
        a = is_operand(e->a, 8) ? operand(g, e->a, 8) : gen(g, e->a);
        r = new_temp(g);
        out(g, "    %s = planc_d_to_int(%d, %s);\n", r.s, e->size, a.s);
        return r;
    }
    a = is_operand(e->a, 4) ? operand(g, e->a, 4) : gen(g, e->a);
    r = new_temp(g);
    out(g, "    %s = planc_f_to_int(%d, %s);\n", r.s, e->size, a.s);
    return r;
}

static txt gen_widen(cg *g, const ir_expr *e)
{
    txt a;
    txt r;
    prep pr;

    if (e->a->nonneg)
    {
        /* never negative: the register is used as it is (CP 4.4, probe GEN31) */
        a = gen(g, e->a);
        /* NOT for a store into a component of some bits: there the uncut register is
         * the value, as PLANC-500 G hands it on (card R2; tests/oracle/be PKU08:
         * W1 := m; W1 PUTBF; W1 =: n prints 300 for n where the 3-bit component holds
         * 4; packed.inc, packed_store). */
        /* A literal stored into a byte or halfword is cut too: "-1 =: by =: iv" hands on
         * 255 (tests/oracle/exp QE58, PLANC-500 G; the literal stays -1 in the IR, as the
         * real compiler loads it: lower.c, lower_store_value). */
        if (e->a->kind == IRX_STORE && e->a->b->kind != IRX_BITFIELD &&
            (e->a->a->size > e->a->size || (e->a->a->kind == IRX_CONST && e->a->size < 4)))
        {
            /* the value of a store is the value stored (RM 6146): after a store into
             * a narrower place the register still holds the wide value, so it is cut
             * here before it is used as the value of the store.
             * The same rule, across statements, is the one documented difference
             * from PLANC-500 G: the real compiler remembers that a register holds a
             * data-element and stores the whole register again, uncut, so
             * `300 =: w`, `w =: u1`, `u1 =: w` leaves 300 in w for u1 an INTEGER
             * RANGE (0:255) - a fault of its register memory. Decided 2026-10-12:
             * ours follows the manual and gives 44; it reads the byte again (probe
             * BE08, docs/measurements/backend-2026-10-11.md section 2; BE08 is in
             * neither run-and-compare list). Do not take a cut out, here or in the
             * front end, to match that output. */
            r = new_temp(g);
            out(g, "    %s = planc_z%d(%s);\n", r.s, e->a->size, a.s);
            return r;
        }
        return a;
    }
    /* BY WCONV / H WCONV / BY HCONV: the sign is carried up to `size` bytes (ND5 9330) */
    if (is_direct(e->a) && e->a->kind != IRX_CONST)
    {
        a = operand(g, e->a, e->a->size);
    }
    else if (e->a->kind == IRX_ELEM || e->a->kind == IRX_AT)
    {
        pr = place_prepare(g, e->a);
        a = mk("planc_ld%d(%s)", e->a->size, place_addr(g, e->a, pr).s);
    }
    else
    {
        a = gen(g, e->a);
    }
    r = new_temp(g);
    out(g, "    %s = planc_z%d((uint32_t)planc_s%d(%s));\n", r.s, e->size, e->a->size, a.s);
    return r;
}

static txt gen_shift(cg *g, const ir_expr *e)
{
    txt a;
    txt b;
    txt r;

    /* X SHA Xn,count, or X SHL for a logical shift (no_sign): the count is read as
     * a byte with a sign whatever its size (ND5 5124, 5169), so it is fetched in its
     * own size and the helper looks at its low byte.
     * `size` is that of the wider operand, the COUNT included, and `no_sign` is set
     * only for a value that is never negative and is shifted in its own size - both
     * by `shift` in src/planc/fe/lower.c, as measured (probes HST02, HST04, HST05, BE37,
     * BE38, BE39; docs/measurements/backend-2026-10-11.md 1.24). Believed first:
     * the size is that of the value alone; `h1 SHIFT n` with an INTEGER count
     * showed a word is shifted (3 SHIFT 14 = 49152).
     * The order below is emit.c's: a count that needs code is worked out before
     * the value. */
    if (e->b->kind == IRX_CONST || is_operand(e->b, e->b->size))
    {
        a = gen(g, e->a);
        b = operand(g, e->b, e->b->size);
    }
    else
    {
        b = gen(g, e->b);
        a = gen(g, e->a);
    }
    r = new_temp(g);
    out(g, "    %s = planc_%s(%d, %s, %s);\n", r.s, e->no_sign ? "shl" : "sha", e->size, a.s, b.s);
    return r;
}

static txt gen_textrel(cg *g, const ir_expr *e)
{
    txt r;

    /* two BYTES (or a BYTES and a text) compared as a whole (ir.h; BUGS.md T8): the two
     * sides as for a text move, then BY SCOPA left,right,0B (planc_scopa) and the
     * relation from its flags - = for =, >< for ><, the smaller byte for < - as
     * src/planc/be-nd500/regs.inc val_textrel writes it (tutorial ch08/T0809, probe TR01) */
    txt sa;
    txt sl;
    txt da;
    txt dl;
    const char *rel;
    if (e->value != IRC_EQ && e->value != IRC_NE && e->value != IRC_LT)
    {
        refuse(g, "a relation between two BYTES other than =, >< and < (BUGS.md T8)");
        return mk("0u");
    }
    text_span(g, e->a, &sa, &sl);
    text_span(g, e->b, &da, &dl);
    rel = e->value == IRC_EQ ? "== 0" : e->value == IRC_NE ? "!= 0" : "< 0";
    r = new_temp(g);
    out(g, "    %s = planc_scopa(%s, %s, %s, %s, 0u) %s ? 1u : 0u;\n", r.s, sa.s, sl.s, da.s, dl.s,
        rel);
    return r;
}

static txt gen_list_op(cg *g, const ir_expr *e)
{
    txt a;
    txt b;

    /* W2 := address of the list head, W1 := the record pointer (probe BE19) */
    b = gen(g, e->b);
    a = gen(g, e->a);
    if (e->kind == IRX_LIST_INSERT)
    {
        /* IF = GO over; W MOVE W2.0B,W1.link; W1 =: W2.0B - nothing for NIL */
        out(g, "    if (%s != 0u) {\n", a.s);
        out(g, "        planc_st4(%s + 0x%" PRIx64 "u, planc_ld4(%s));\n", a.s,
            (uint64_t)(uint32_t)e->value, b.s);
        out(g, "        planc_st4(%s, %s);\n    }\n", b.s, a.s);
    }
    else
    {
        /* W3 := link offset; CLRK; CALL #APPD,0B or #REMV.
         * after_call follows because the real compiler has IF K RET there (probe
         * BE19). It can never fire: neither library routine sets K. A record that is
         * not in the list (REMOVE; an empty list too) or is already in it (APPEND)
         * ENDS THE PROGRAM with monitor call 0 inside the routine - no error exit, no
         * handler runs. An earlier text said REMOVE "leaves through the error exit";
         * the code of #REMV and the traces of probes BE19, BE41 and BE42 showed
         * otherwise (docs/measurements/backend-2026-10-11.md 1.13, corrected
         * 2026-10-12; src/planc/runtime/planc_lib.c planc_remv). It differs from RM 6073. */
        out(g, "    planc_w2 = %s;\n    planc_w1 = %s;\n", b.s, a.s);
        out(g, "    planc_w3 = 0x%" PRIx64 "u;\n    planc_k = 0;\n", (uint64_t)(uint32_t)e->value);
        out(g, "    planc_%s(B);\n", e->kind == IRX_LIST_APPEND ? "appd" : "remv");
        after_call(g, e->handler, e->leave_slot);
    }
    return mk("planc_w1");
}

static txt gen_copy(cg *g, const ir_expr *e)
{
    /* BY BMOVE source,target,count. The address of a target that is reached through
     * an address is worked out first if it needs code, because the source may be a
     * call (emit.c). */
    txt target = mk("0u");
    txt source;
    int target_first = e->b->kind == IRX_AT && !is_operand(e->b->a, 4);
    if (e->a->kind == IRX_CONST || e->a->kind == IRX_ADDR_ARR)
    {
        /* "NIL =: ap" (BY BMOVE 0B,ap,14B) and "ADDR array =: ap" with lowest index 0
         * (the pooled descriptor): the three words are written (ND-500 round twelve,
         * probes BE20, AP04) */
        if (e->b->kind == IRX_VAR || (e->b->kind == IRX_DESC && e->b->var))
        {
            target = var_addr(g, e->b->var, e->b->value);
        }
        else if (e->b->kind == IRX_AT)
        {
            target = operand(g, e->b->a, 4);
            target = mk("(%s + 0x%" PRIx64 "u)", target.s, (uint64_t)(uint32_t)e->b->value);
        }
        else
        {
            target = mk("(B + 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->b->value);
        }
        if (e->a->kind == IRX_CONST)
        {
            int w;
            for (w = 0; w < 3; w++)
            {
                out(g, "    planc_st4(%s + %du, 0x%" PRIx64 "u);\n", target.s, 4 * w,
                    (uint64_t)(uint32_t)e->a->value);
            }
        }
        else
        {
            gen_descriptor(g, e->a, target.s);
        }
        return mk("planc_w1");
    }
    if (target_first)
    {
        target = gen(g, e->b->a);
    }
    if (e->a->kind == IRX_AT)
    {
        source = is_operand(e->a->a, 4) ? operand(g, e->a->a, 4) : gen(g, e->a->a);
        source = mk("(%s + 0x%" PRIx64 "u)", source.s, (uint64_t)(uint32_t)e->a->value);
    }
    else if (e->a->kind == IRX_VAR || (e->a->kind == IRX_DESC && e->a->var))
    {
        source = var_addr(g, e->a->var, e->a->value);
    }
    else
    {
        source = mk("(B + 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->a->value);
    }
    if (e->b->kind == IRX_AT)
    {
        if (!target_first)
        {
            target = operand(g, e->b->a, 4);
        }
        target = mk("(%s + 0x%" PRIx64 "u)", target.s, (uint64_t)(uint32_t)e->b->value);
    }
    else if (e->b->kind == IRX_VAR || (e->b->kind == IRX_DESC && e->b->var))
    {
        target = var_addr(g, e->b->var, e->b->value);
    }
    else
    {
        target = mk("(B + 0x%" PRIx64 "u)", (uint64_t)(uint32_t)e->b->value);
    }
    out(g, "    planc_bmove(%s, %s, 0x%" PRIx64 "u);\n", source.s, target.s,
        (uint64_t)(uint32_t)e->value);
    return mk("planc_w1");
}

static txt gen_new(cg *g, const ir_expr *e)
{
    txt a;
    txt r;

    /* the size in W1, CALL #DEMAND; with IN array: the descriptor of the array as
     * the parameter, CALL #NEW. The address comes back in W1 (CP 7.4).
     * When the array is full #NEW gives W1 = 0 with K set (RETK,
     * docs/host/measurements.md 5; planc_new does that). Behind the call PLANC-500 G
     * writes IF K RET, never a call of the handler in force, also inside the reach of
     * ON ROUTINEERROR (probe ND01, docs/be-nd500/byte-differences.md 36). In the main
     * program IF K RET does nothing (after_call), so the program goes on with NIL:
     * that is what the real run of the tutorial program ch12/T1207 printed. Until
     * 2026-10-14 the host called the handler here; the handler's own calls changed W1
     * and T1207 ran without end on the host. Not measured: a routine declared inside
     * a routine (leave_slot), the same limit as the ND-500 back end. */
    if (e->b)
    {
        a = gen(g, e->b);
        out(g, "    planc_w1 = %s;\n    planc_demand(B);\n", a.s);
    }
    else
    {
        if (e->a)
        {
            out(g, "    R = planc_ld4(B + 8u);\n");
            gen_descriptor(g, e->a, "R + 20u");
        }
        out(g, "    planc_w1 = 0x%" PRIx64 "u;\n    planc_%s(B);\n", (uint64_t)(uint32_t)e->value,
            e->a ? "new" : "demand");
    }
    after_call(g, 0, e->leave_slot);
    r = new_temp(g);
    out(g, "    %s = planc_w1;\n", r.s);
    return r;
}

/* gen_node: constants, data-elements, places, widening and narrowing. *done is 0 when the
 * kind is not one of these. */
static txt gen_node_basic(cg *g, const ir_expr *e, int *done)
{
    txt a;
    txt r;
    prep pr;

    *done = 1;
    switch (e->kind)
    {
    case IRX_CONST: /* W1 := constant: the whole word; a REAL constant: see const_text */
        return const_text(e);
    case IRX_VAR:
    case IRX_LOCAL:
        r = temp_of(g, e); /* a REAL8: dt[n], planc_ld8 */
        out(g, "    %s = %s;\n", r.s, operand(g, e, e->size).s);
        return r;
    case IRX_ELEM:
    case IRX_AT:
        pr = place_prepare(g, e);
        r = temp_of(g, e);
        out(g, "    %s = planc_ld%d(%s);\n", r.s, e->size, place_addr(g, e, pr).s);
        return r;
    case IRX_BITFIELD: /* packed.inc: Wn GETBF, the two W SHA */
    case IRX_BITELEM:  /* packed.inc: BIn := array(Wm) */
        return packed_read(g, e);
    case IRX_WIDEN:
        return gen_widen(g, e);
    case IRX_NARROW:
        /* the low part of the register is the value; for a type that is never negative
         * the rest is cleared (emit.c; CP 4.4) */
        a = gen(g, e->a);
        if (!e->nonneg)
        {
            return a;
        }
        r = new_temp(g);
        out(g, "    %s = planc_z%d(%s);\n", r.s, e->size, a.s);
        return r;
    default:
        *done = 0;
        return mk("0u");
    }
}

/* gen_node_arith, the one-operand kinds NEG, ABS, INV and BNOT. */
static txt gen_unary(cg *g, const ir_expr *e)
{
    txt a = gen(g, e->a);
    txt r = temp_of(g, e);

    switch (e->kind)
    {
    case IRX_NEG: /* Xn NEG: two's complement (ND5 4636); F NEG / D NEG: the sign of the float */
        if (e->real)
        {
            out(g, "    %s = %s(%s);\n", r.s, real_op(e, "neg"), a.s);
            return r;
        }
        out(g, "    %s = planc_z%d(0u - %s);\n", r.s, e->size, a.s);
        return r;
    case IRX_ABS: /* Xn ABS (ND5 4758); F ABS / D ABS */
        if (e->real)
        {
            out(g, "    %s = %s(%s);\n", r.s, real_op(e, "abs"), a.s);
            return r;
        }
        out(g, "    %s = planc_abs(%d, %s);\n", r.s, e->size, a.s);
        return r;
    case IRX_INV: /* Xn INV: every bit turned (ND5 4680) */
        out(g, "    %s = planc_z%d(~%s);\n", r.s, e->size, a.s);
        return r;
    default: /* IRX_BNOT: BI1 INV: one bit, the rest cleared */
        out(g, "    %s = (~%s) & 1u;\n", r.s, a.s);
        return r;
    }
}

/* gen_node: arithmetic, logic and shifts. *done is 0 when the kind is not one of these. */
static txt gen_node_arith(cg *g, const ir_expr *e, int *done)
{
    txt a;
    txt b;
    txt r;

    *done = 1;
    switch (e->kind)
    {
    case IRX_NEG:
    case IRX_ABS:
    case IRX_INV:
    case IRX_BNOT:
        return gen_unary(g, e);
    case IRX_ITOR: /* W FCONV / H FCONV / BY FCONV: the integer as a float, not rounded */
    case IRX_RTOI: /* F WCONV / F HCONV / F BYCONV: the fraction dropped */
    case IRX_FTOD: /* F DCONV: REAL to REAL8 */
    case IRX_DTOF: /* D FCONR: REAL8 to REAL */
        return gen_convert(g, e);
    case IRX_ADD:
        return gen_binary(g, e, e->real ? real_op(e, "add") : "+", 0);
    case IRX_SUB:
        return gen_binary(g, e, e->real ? real_op(e, "sub") : "-", 0);
    case IRX_MUL:
        return gen_binary(g, e, e->real ? real_op(e, "mul") : "*", 0);
    case IRX_AND:
        return gen_binary(g, e, "&", 0);
    case IRX_OR:
        return gen_binary(g, e, "|", 0);
    case IRX_XOR:
        return gen_binary(g, e, "^", 0);
    case IRX_DIV:
        if (e->real)
        {
            return gen_binary(g, e, real_op(e, "div"), 0); /* F / or D / operand */
        }
        if (!e->no_sign)
        {
            return gen_binary(g, e, "planc_div", 1); /* Xn / operand */
        }
        /* fall through */
    case IRX_MOD:
        /* Xn DIV4 a,b,c, or for values without sign BYn := a; BYn := b; Wn UDIV.
         * WHICH of the two a line gets is not decided here: `no_sign` and `size` are set
         * by `divide` in src/planc/fe/lower.c from the TYPES of the operands, by the table the
         * real compiler was measured to follow (probes HST01, BE36, BE38, BE39, BE40;
         * docs/measurements/backend-2026-10-11.md 1.23).
         * What was believed first, and was wrong: "UDIV only for one-byte ranges". Two
         * operands of (0:1000) and `v1 / 7` are UDIV too, and `v1 / v2` with both
         * (0:65535) is a word divide WITH sign (40000 / 0 is 2147483647). What decides is
         * the type of the divisor (docs/host/measurements.md section 1, last part; the
         * entries H3 and H4 of BUGS.md, closed).
         * planc_udiv gives a whole word, not cut to `size` (src/planc/runtime/planc_arith.c). */
        two_operands(g, e, &a, &b);
        r = new_temp(g);
        out(g, "    %s = planc_%s%s(%d, %s, %s);\n", r.s, e->no_sign ? "u" : "",
            e->kind == IRX_DIV ? "div" : "mod", e->size, a.s, b.s);
        return r;
    case IRX_POW: /* Xn IXI base,exponent */
        if (e->real)
        {
            /* Fn AXI: the manual (ND5 12.1) says what the result is, not how the machine
             * multiplies; powers by repeated multiplication and by squaring differ in the
             * last bit. planc_f_axi gives the value where the manual settles it (n = 0,
             * r = 0, an exact power) and stops the program by name for every other case
             * (src/planc/runtime/planc_real.c, BUGS.md H21 item 2). Dn AXI on a REAL8 base is the same
             * through planc_d_axi (12.1 gives F AXI and D AXI one rule). */
            if ((e->size != 4 && e->size != 8) || e->b == NULL || e->b->real)
            {
                refuse(g, "REAL ** a power that is not an INTEGER (AXI takes a word integer, "
                          "ND5 12.1: BUGS.md H21)");
                return mk("0u");
            }
            a = is_operand(e->a, e->size) ? operand(g, e->a, e->size) : gen(g, e->a);
            b = is_operand(e->b, e->b->size) ? operand(g, e->b, e->b->size) : gen(g, e->b);
            r = temp_of(g, e); /* a REAL8: dt[n] */
            out(g, "    %s = planc_%c_axi(%s, %s(%s));\n", r.s, e->size == 8 ? 'd' : 'f', a.s,
                e->b->size == 1 ? "planc_s1" : e->b->size == 2 ? "planc_s2" : "planc_s4", b.s);
            return r;
        }
        two_operands(g, e, &a, &b);
        r = new_temp(g);
        out(g, "    %s = planc_ixi(%d, %s, %s);\n", r.s, e->size, a.s, b.s);
        return r;
    case IRX_SHIFT:
        return gen_shift(g, e);
    default:
        *done = 0;
        return mk("0u");
    }
}

/* A side of IRX_SETREL that is not a place: a set of one word worked out (ir.h). */
static int setrel_side_worked(const ir_expr *p)
{
    return p->kind != IRX_VAR && p->kind != IRX_LOCAL && p->kind != IRX_AT && p->kind != IRX_ELEM &&
           p->kind != IRX_ADDR;
}

/* gen_node: relations and set operations. *done is 0 when the kind is not one of these. */
static txt gen_node_rel(cg *g, const ir_expr *e, int *done)
{
    txt r;

    *done = 1;
    switch (e->kind)
    {
    case IRX_BIT:
    case IRX_REL:
    {
        /* a relation as a value: 0, and a jump with the opposite condition over the
         * statement that makes it 1 (CP 5) */
        int skip = own_label(g);
        r = new_temp(g);
        out(g, "    %s = 0u;\n", r.s);
        gen_jump(g, e, skip, 0);
        out(g, "    %s = 1u;\n", r.s);
        define_label(g, skip);
        return r;
    }
    case IRX_TEXTREL:
        return gen_textrel(g, e);
    case IRX_SETREL:
        /* a relation between two sets: a loop over the bytes (src/planc/runtime/planc_rt.h) */
        r = new_temp(g);
        if (setrel_side_worked(e->a) || setrel_side_worked(e->b))
        {
            /* a set of one word worked out by AND, OR, XOR or NOT is a value, not a place
             * (src/planc/fe/lower.c, set_relation): the two words are compared as bits. With
             * x = the left word and y = the right: = and >< compare them; a <= b is "no bit
             * of x outside y"; a < b also needs x >< y; >= and > the same the other way. */
            txt sa = gen_node(g, e->a);
            txt sb = gen_node(g, e->b);
            int swap = e->value == 4 || e->value == 5;
            const char *x = swap ? sb.s : sa.s;
            const char *y = swap ? sa.s : sb.s;
            if (e->value == 0 || e->value == 1)
            {
                out(g, "    %s = (%s) %s (%s) ? 1u : 0u;\n", r.s, x, e->value ? "!=" : "==", y);
            }
            else if (e->value == 2 || e->value == 4)
            {
                out(g, "    %s = ((%s) & ~(%s)) == 0u ? 1u : 0u;\n", r.s, x, y);
            }
            else
            {
                out(g, "    %s = ((%s) & ~(%s)) == 0u && (%s) != (%s) ? 1u : 0u;\n", r.s, x, y, x,
                    y);
            }
            return r;
        }
        {
            /* a record behind an address (a record parameter, a pointer) is IRX_AT: the
             * address is the content of its word, not the place of the side itself */
            int pa = e->a->kind == IRX_AT || e->a->kind == IRX_ELEM;
            int pb = e->b->kind == IRX_AT || e->b->kind == IRX_ELEM;
            /* a record inside a record is IRX_ADDR over its place: that node is the address */
            txt sa = e->a->kind == IRX_ADDR ? gen_node(g, e->a)
                     : pa                  ? place_addr(g, e->a, place_prepare(g, e->a))
                                           : direct_addr(g, e->a);
            txt sb = e->b->kind == IRX_ADDR ? gen_node(g, e->b)
                     : pb                  ? place_addr(g, e->b, place_prepare(g, e->b))
                                           : direct_addr(g, e->b);
            out(g, "    %s = planc_setrel(%s, %s, %" PRId64 "u, %" PRId64 ");\n", r.s, sa.s, sb.s,
                (int64_t)e->lo, (int64_t)e->value);
        }
        return r;
    case IRX_SETOP:
        /* AND, OR, XOR, NOT of sets of more than one word, into the place c */
        out(g, "    planc_setop(%s, %s, %s, %" PRId64 "u, %" PRId64 ");\n", direct_addr(g, e->a).s,
            e->b ? direct_addr(g, e->b).s : "0u", direct_addr(g, e->c).s, (int64_t)e->lo,
            (int64_t)e->value);
        return mk("planc_w1");
    default:
        *done = 0;
        return mk("0u");
    }
}

/* gen_node: stores, changes, calls and the other kinds that write code for their effect.
 * *done is 0 when the kind is not one of these. */
static txt gen_node_effect(cg *g, const ir_expr *e, int *done)
{
    txt a;
    txt b;
    txt r;
    prep pr;

    *done = 1;
    switch (e->kind)
    {
    case IRX_STORE:
        if (packed_is(e->b)) /* packed.inc: Wn PUTBF, BI SET1, W BICONV */
        {
            return packed_store(g, e, 1);
        }
        if (e->b->kind == IRX_BIT)
        {
            /* INSERT / REMOVE: BI SET1 / BI STZ (CP 9.2) */
            pr = place_prepare(g, e->b);
            out(g, "    planc_bit_put(%s, %s, %d);\n", array_base(g, e->b->a).s, pr.inner.s,
                e->a->value ? 1 : 0);
            return mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)e->a->value);
        }
        pr = place_prepare(g, e->b);
        a = gen(g, e->a);
        store(g, e->b->size, place_addr(g, e->b, pr).s, a.s);
        return a; /* the register still holds the value */
    case IRX_CHANGE:
        /* X SWAP place,Xn: the place gets the value, the register what the place held */
        pr = place_prepare(g, e->b);
        a = gen(g, e->a);
        b = place_addr(g, e->b, pr);
        r = temp_of(g, e);
        out(g, "    %s = planc_ld%d(%s);\n", r.s, e->b->size, b.s);
        store(g, e->b->size, b.s, a.s);
        return r;
    case IRX_INCR:
    case IRX_DECR:
        /* X INCR place / X DECR place, then the new content is loaded (CP 4.2) */
        pr = place_prepare(g, e->b);
        b = place_addr(g, e->b, pr);
        if (e->real == IR_REAL_D)
        {
            /* D INCR / D DECR (probe RD63): one added to or taken from the double */
            out(g, "    planc_st8(%s, planc_d_%s(planc_ld8(%s), planc_d_from_int(4, 1u)));\n", b.s,
                e->kind == IRX_INCR ? "add" : "sub", b.s);
            r = temp_of(g, e);
            out(g, "    %s = planc_ld8(%s);\n", r.s, b.s);
            return r;
        }
        if (e->real)
        {
            /* F INCR / F DECR: one added to or taken from the float */
            out(g, "    planc_st4(%s, planc_f_%s(planc_ld4(%s), planc_f_from_int(4, 1u)));\n", b.s,
                e->kind == IRX_INCR ? "add" : "sub", b.s);
        }
        else
        {
            out(g, "    planc_st%d(%s, planc_ld%d(%s) %c 1u);\n", e->b->size, b.s, e->b->size, b.s,
                e->kind == IRX_INCR ? '+' : '-');
        }
        r = new_temp(g);
        out(g, "    %s = planc_ld%d(%s);\n", r.s, e->b->size, b.s);
        return r;
    case IRX_CALL:
        return gen_call(g, e);
    case IRX_IO_VALUE:
        /* the value of OUTPUT: the statement, then the out-value the library routine left
         * in W1 - the number of characters (ir.h; BUGS.md T1, probe SU02). Taken into a
         * temporary at once, as a call leaves it. */
        gen_output(g, e->io);
        r = new_temp(g);
        out(g, "    %s = planc_w1;\n", r.s);
        return r;
    case IRX_MON_CALL:
        gen_mon_call(g, e);
        return mk("planc_w1");
    case IRX_ADDR:
        if (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL)
        {
            return direct_addr(g, e->a); /* a constant, or B + offset: no storage read */
        }
        pr = place_prepare(g, e->a);
        r = new_temp(g);
        out(g, "    %s = %s;\n", r.s, place_addr(g, e->a, pr).s);
        return r;
    case IRX_ADDR_RTN:
    {
        /* the entry address of a routine: a 4-byte value the runtime gives out for a C
         * function and takes back at a call through a routine pointer (design.md) */
        char name[128];
        r = new_temp(g);
        out(g, "    %s = planc_routine_address(%s);\n", r.s,
            fn_name(g, e->callee, name, sizeof name));
        return r;
    }
    case IRX_DISPOSE:
        /* W1 := pointer, CALL #DISPOSE,0B, IF K RET (BE19). No call of the handler in
         * force: PLANC-500 G writes IF K RET behind #DISPOSE also inside the reach of ON
         * ROUTINEERROR (probe ND01, docs/be-nd500/byte-differences.md 36; the ND-500
         * back end, regs.inc "NEW AND DISPOSE DO NOT CALL THE HANDLER IN FORCE"). */
        a = gen(g, e->a);
        out(g, "    planc_w1 = %s;\n    planc_dispose(B);\n", a.s);
        after_call(g, 0, e->leave_slot);
        return mk("planc_w1");
    default:
        *done = 0;
        return mk("0u");
    }
}

/* gen_node: list operations, record copy and NEW. *done is 0 when the kind is not one of
 * these. */
static txt gen_node_record(cg *g, const ir_expr *e, int *done)
{
    *done = 1;
    switch (e->kind)
    {
    case IRX_LIST_INSERT:
    case IRX_LIST_APPEND:
    case IRX_LIST_REMOVE:
        return gen_list_op(g, e);
    case IRX_LIST_IN:
        refuse(g, "IN with a pointer implied range (built for the ND-500 only)");
        return mk("0u");
    case IRX_WORDBIT:
        refuse(g, "BIT as a value (built for the ND-500 only)");
        return mk("0u");
    case IRX_ROW_BOUND:
        refuse(g, "IN with a row of an array of arrays (built for the ND-500 only)");
        return mk("0u");
    case IRX_ROW_DESC:
        refuse(g, "an index on a row of an array of arrays (built for the ND-500 only)");
        return mk("0u");
    case IRX_COPY:
        return gen_copy(g, e);
    case IRX_NEW:
        return gen_new(g, e);
    default:
        *done = 0;
        return mk("0u");
    }
}

static txt gen_node(cg *g, const ir_expr *e)
{
    txt r;
    int done;

    if (!e)
    {
        return mk("0u");
    }
    if (e->real == IR_REAL_D)
    {
        /* The REAL8 kinds the host builds: each makes a dt[n] (uint64_t) or a 64-bit
         * constant. Any other kind with a REAL8 value would put the double into a 32-bit
         * C value, so it is refused by name (BUGS.md H21). */
        switch (e->kind)
        {
        case IRX_CONST:
        case IRX_VAR:
        case IRX_LOCAL:
        case IRX_ELEM:
        case IRX_AT:
        case IRX_NEG:
        case IRX_ABS:
        case IRX_ADD:
        case IRX_SUB:
        case IRX_MUL:
        case IRX_DIV:
        case IRX_POW: /* D AXI, planc_d_axi in gen_node_arith */
        case IRX_ITOR:
        case IRX_FTOD:
        case IRX_DTOF:
        case IRX_STORE:
        case IRX_INCR:
        case IRX_DECR:
            break;
        case IRX_CALL: /* the out-value in D1 (planc_d1) */
            break;
        default:
            refuse(g, "this kind of REAL8 expression (BUGS.md H21)");
            return mk("0u");
        }
        if (e->kind == IRX_STORE && (packed_is(e->b) || e->b->kind == IRX_BIT))
        {
            refuse(g, "a REAL8 stored into a packed place (BUGS.md H21)");
            return mk("0u");
        }
    }
    r = gen_node_basic(g, e, &done);
    if (done)
    {
        return r;
    }
    r = gen_node_arith(g, e, &done);
    if (done)
    {
        return r;
    }
    r = gen_node_rel(g, e, &done);
    if (done)
    {
        return r;
    }
    r = gen_node_effect(g, e, &done);
    if (done)
    {
        return r;
    }
    r = gen_node_record(g, e, &done);
    if (done)
    {
        return r;
    }
    refuse(g, "this kind of expression");
    return mk("0u");
}

/* One side of a text move or a fill as "address of the first byte, length in bytes" -
 * what the string descriptor of emit.c's text_descriptor holds (CP 1.4).
 * The address of a string literal comes from string_layout below, as for emit_placing
 * (the runs of the real compiler; BUGS.md A9).
 * Refused: a text that is neither a literal nor a whole array at a known place - a
 * BYTES parameter, a part of an array. The real compiler takes a part of an array on
 * either side of a text store (tutorial program ch08/T0805, docs/tutorial/
 * new-findings.md C); it is not built. */
static void text_span(cg *g, const ir_expr *e, txt *addr, txt *len)
{
    if (e->kind == IRX_ADDR_STR)
    {
        /* where string_layout puts literal n (BUGS.md A9: the runs of the real compiler) */
        uint32_t *off = (uint32_t *)calloc(g->unit->nstrings ? g->unit->nstrings : 1u, sizeof *off);
        uint32_t at = 0;
        if (off)
        {
            string_layout(g, g->unit, off);
            at = off[e->value];
            free(off);
        }
        else
        {
            refuse(g, "out of memory");
        }
        *addr = mk("(D%d + 0x%" PRIx64 "u)", g->module, (uint64_t)at);
        *len = mk("0x%" PRIx64 "u", (uint64_t)g->unit->strings[e->value].len);
    }
    else if (e->kind == IRX_ADDR_ARR && (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL))
    {
        /* e->a is the address for index 0; the text starts at index lo (CP 1.5). For an
         * array of halfwords or words (a whole array moved or filled, BUGS.md T7) the
         * lowest index and the length are counted in elements of e->a->size bytes, as in
         * the ND-500 back end's descriptor (emit.c text_descriptor, probe WM01). Until
         * 2026-10-14 this took them as bytes, and "a =: b" with INTEGER arrays moved 4
         * bytes from the wrong place (tutorial program ch08/T0806 printed 0 0 0 0). */
        ir_expr first = *e->a;
        uint32_t size = e->a->size > 1 ? (uint32_t)e->a->size : 1u;
        first.value += e->lo * (int32_t)size;
        *addr = direct_addr(g, &first);
        *len = mk("0x%" PRIx64 "u", (uint64_t)((uint32_t)(e->hi - e->lo + 1) * size));
    }
    else if (e->kind == IRX_SUB_ARR && e->a->kind == IRX_ELEM && e->a->size > 1)
    {
        /* one row of an array of halfwords or words (BUGS.md B33): measured on PLANC-500 G
         * only (tests/oracle/gen GEN21, exp QV10 to QV13) */
        refuse(g, "a row of an array of arrays that is not BYTES moved (measured on the "
                  "ND-500 only)");
        *addr = mk("0u");
        *len = mk("0u");
    }
    else if (e->kind == IRX_SUB_ARR && e->a->kind == IRX_ELEM && e->b->kind == IRX_CONST &&
             e->c->kind == IRX_CONST)
    {
        /* one row of an array of BYTES (BUGS.md T15): the byte element `a` is the place of
         * index 0 of the row, its bounds are constants */
        prep pr = place_prepare(g, e->a);
        txt base = place_addr(g, e->a, pr);
        txt t = new_temp(g);
        out(g, "    %s = %s + 0x%" PRIx64 "u;\n", t.s, base.s, (uint64_t)(uint32_t)e->b->value);
        *addr = t;
        *len = mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)(e->c->value - e->b->value + 1));
    }
    else if (e->kind == IRX_SUB_ARR && e->a->kind != IRX_ELEM && e->a->kind != IRX_SUB_ARR &&
             e->a->size > 1)
    {
        /* a part of an array of halfwords or words moved or filled: measured on PLANC-500 G
         * only (tests/oracle/dcl K4P402, exp QE31) */
        refuse(g, "a part of an array that is not BYTES moved or filled (measured on the "
                  "ND-500 only)");
        *addr = mk("0u");
        *len = mk("0u");
    }
    else if (e->kind == IRX_SUB_ARR && e->a->kind != IRX_ELEM)
    {
        /* a part of a BYTES, s(lowest:highest) (BUGS.md H15; the ND-500 back end's
         * text_side_build: the address of the lowest byte, the length highest - lowest + 1,
         * worked out by the program; tutorial ch08/T0805) */
        txt d[3];
        txt a = new_temp(g);
        txt l = new_temp(g);
        build_sub_array(g, e, d);
        out(g, "    %s = %s + %s;\n", a.s, d[0].s, d[1].s);
        out(g, "    %s = %s - %s + 1u;\n", l.s, d[2].s, d[1].s);
        *addr = a;
        *len = l;
    }
    else if (e->kind == IRX_ADDR_ARR && e->a->kind == IRX_AT)
    {
        /* a BYTES component of a record reached through an address - USING, an element of
         * an array of records, a pointer (BUGS.md H15; the ND-500 back end's comp_array:
         * Wn LADDR place of index 0, plus the lowest index; probe TM02, tutorial ch09/T0904
         * and T0907) */
        prep pr = place_prepare(g, e->a);
        txt base = place_addr(g, e->a, pr);
        txt t = new_temp(g);
        out(g, "    %s = %s + 0x%" PRIx64 "u;\n", t.s, base.s, (uint64_t)(uint32_t)e->lo);
        *addr = t;
        *len = mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)(e->hi - e->lo + 1));
    }
    else
    {
        refuse(g, "this kind of text in a text store");
        *addr = *len = mk("0u");
    }
}

/* An expression that is worked out only for what it does (a statement). */
static void gen_effect(cg *g, const ir_expr *e)
{
    txt sa;
    txt sl;
    txt da;
    txt dl;
    txt v;
    prep pr;

    if (e->kind == IRX_TEXT_MOVE)
    {
        /* W1 CLR; W2 CLR; BY SMOVE source,target (CP 1.4, 7.3; ND5 8334-8362).
         * Text into BYTES does not fill up: '12345' into ten bytes leaves the last five
         * as they were, and a longer text is cut (probe BE14,
         * docs/measurements/backend-2026-10-11.md 1.8). Do not add blank filling. */
        if (e->shape == 3)
        {
            /* arrays of two dimensions through #MOVF (BUGS.md B34): measured on PLANC-500 G
             * only (tests/oracle/dcl QL14, exp QV14) */
            refuse(g, "a store between arrays of two dimensions (measured on the ND-500 only)");
            return;
        }
        text_span(g, e->a, &sa, &sl);
        text_span(g, e->b, &da, &dl);
        out(g, "    planc_smove(%s, %s, %s, %s);\n", sa.s, sl.s, da.s, dl.s);
        return;
    }
    if (e->kind == IRX_FILL)
    {
        /* BY1 := value; W2 CLR; BY1 SFILL target (probe BE33; ND5 8598-8630).
         * A single value stored into a whole BYTES FILLS it: every element gets the low
         * byte of the value (`buf(7) =: two` made both bytes of `two` the same). It looks
         * like a fault and is what the real compiler does
         * (docs/measurements/backend-2026-10-11.md 1.20). Not a store of one element. */
        text_span(g, e->b, &da, &dl);
        v = gen(g, e->a);
        if (e->b->kind == IRX_ADDR_ARR && e->b->a->size > 1)
        {
            /* an array of halfwords or words: W3 := value; W3 SFILL (H3 for halfwords) -
             * every ELEMENT gets the value (BUGS.md T7, probe WM01 "7 =: a") */
            out(g, "    planc_sfill_wide(%s, %s, %du, %s);\n", da.s, dl.s, (int)e->b->a->size, v.s);
        }
        else
        {
            out(g, "    planc_sfill(%s, %s, %s);\n", da.s, dl.s, v.s);
        }
        return;
    }
    if (e->kind == IRX_INCR || e->kind == IRX_DECR)
    {
        pr = place_prepare(g, e->b);
        da = place_addr(g, e->b, pr);
        if (e->real == IR_REAL_D)
        {
            /* D INCR / D DECR as a statement (probe RD63) */
            out(g, "    planc_st8(%s, planc_d_%s(planc_ld8(%s), planc_d_from_int(4, 1u)));\n", da.s,
                e->kind == IRX_INCR ? "add" : "sub", da.s);
            return;
        }
        if (e->real)
        {
            out(g, "    planc_st4(%s, planc_f_%s(planc_ld4(%s), planc_f_from_int(4, 1u)));\n", da.s,
                e->kind == IRX_INCR ? "add" : "sub", da.s);
            return;
        }
        out(g, "    planc_st%d(%s, planc_ld%d(%s) %c 1u);\n", e->b->size, da.s, e->b->size, da.s,
            e->kind == IRX_INCR ? '+' : '-');
        return;
    }
    if (e->kind == IRX_STORE && packed_is(e->b))
    {
        /* packed.inc: a store as a statement - its value is not used, so the register
         * is not cut to the component afterwards (the ND-500 emitter writes that cut
         * only when the value is used) */
        packed_store(g, e, 0);
        return;
    }
    gen(g, e);
}

/* The address for index 0 of the array a part is taken of (IRX_SUB_ARR.a). */
static txt sub_array_base(cg *g, const ir_expr *a)
{
    if (a->kind == IRX_DESC || a->kind == IRX_VAR || a->kind == IRX_LOCAL)
    {
        return array_base(g, a);
    }
    refuse(g, "a part of this kind of array");
    return mk("0u");
}

/* A part of an array as an argument: the three words of its descriptor are worked out
 * before the parameter block is touched - the highest index first, then the lowest, then
 * the address (probe BE23; emit.c build_sub_array).
 * The address is the one for index 0 of the WHOLE array, so a part keeps the numbers of
 * its elements: inside the routine MININDEX is 2 and MAXINDEX is 4 for `ia(2:4)`
 * (docs/measurements/backend-2026-10-11.md 1.15). Do not move the address to the first
 * element of the part. */
static void build_sub_array(cg *g, const ir_expr *e, txt d[3])
{
    txt v;
    d[2] = new_temp(g);
    d[1] = new_temp(g);
    d[0] = new_temp(g);
    v = gen(g, e->c);
    out(g, "    %s = %s;\n", d[2].s, v.s);
    v = gen(g, e->b);
    out(g, "    %s = %s;\n", d[1].s, v.s);
    if (e->a->kind == IRX_ELEM)
    {
        /* one row of an array of BYTES (ir.h, IRX_SUB_ARR; BUGS.md T15): the address for
         * index 0 of the row is the address of the byte element `a` */
        prep pr = place_prepare(g, e->a);
        out(g, "    %s = %s;\n", d[0].s, place_addr(g, e->a, pr).s);
        return;
    }
    out(g, "    %s = %s;\n", d[0].s, sub_array_base(g, e->a).s);
}

static void store_descriptor(cg *g, const char *slot, const char *addr, const char *lo,
                             const char *hi)
{
    out(g, "    planc_st4(%s, %s);\n", slot, addr);
    out(g, "    planc_st4(%s + 4u, %s);\n", slot, lo);
    out(g, "    planc_st4(%s + 8u, %s);\n", slot, hi);
}

/* Puts the 12-byte descriptor of an array - the address for index 0, the lowest and the
 * highest index (CP 1.5) - into the storage at `slot` (CP 3.4; emit.c gen_descriptor). */
static void gen_descriptor(cg *g, const ir_expr *e, const char *slot)
{
    txt a;
    txt l;
    if (e->kind == IRX_ADDR_STR)
    {
        text_span(g, e, &a, &l);
        store_descriptor(g, slot, a.s, "0u",
                         mk("0x%" PRIx64 "u", (uint64_t)(g->unit->strings[e->value].len - 1u)).s);
    }
    else if (e->kind == IRX_DESC && e->var)
    {
        out(g, "    planc_bmove(%s, %s, 12u);\n", var_addr(g, e->var, e->value).s, slot);
    }
    else if (e->kind == IRX_DESC)
    {
        out(g, "    planc_bmove(B + 0x%" PRIx64 "u, %s, 12u);\n", (uint64_t)(uint32_t)e->value,
            slot);
    }
    else if (e->kind == IRX_ADDR_ARR && (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL))
    {
        store_descriptor(g, slot, direct_addr(g, e->a).s,
                         mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)e->lo).s,
                         mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)e->hi).s);
    }
    else
    {
        refuse(g, "this kind of array argument");
    }
}

/* Does the routine being written run on a stack of its own (ir_routine.stack)? */
static int own_stack(const cg *g)
{
    return g->rt->stack && !g->rt->is_main;
}

/* Leaves the routine: RET (the flag K cleared) or RETK (set) - ND5 8154. A routine with
 * a stack of its own first puts the old top of stack back (CP 2.1):
 *     R := B.0B:S; R := R.10B:S; TOS := R.0B:S */
static void leave(cg *g, int k)
{
    if (g->rt->is_main)
    {
        /* RET in the frame INIT made: PREVB is 0 there, so the instruction is a stack
         * underflow (ND5 8188). Not measured, and nothing in the form asks for it.
         * (RETURN in the main program does not come here: it is monitor call 0, see
         * IRS_RETURN in gen_statement. Only ERRETURN does.) Listed as refused in
         * docs/host/design.md 8. */
        refuse(g, "ERRETURN in the main program");
        return;
    }
    if (own_stack(g))
    {
        out(g, "    planc_tos = planc_ld4(planc_ld4(planc_ld4(B) + 8u));\n");
    }
    out(g, "    planc_k = %d;\n    return;\n", k);
}

/* What stands after every CALL of an ordinary routine (emit.c after_call; CP 3.1, 6.7):
 *     IF K RET       return with the flag K still set (ND5 8158)
 * and its three other forms. In the main program IF K RET with K set is a stack
 * underflow, a trap condition a program as the linker makes it does not have enabled:
 * nothing happens and the program goes on with K still set (HM 3).
 *
 * WHAT WAS BELIEVED BEFORE, AND IS WRONG: that "the flag K is no longer set" when a
 * routine has returned through IF K RET, which was the first explanation of probe BE04
 * printing `2 1`. The instruction trace of the real program showed K set through both
 * returns and through the OUTPUT after them (docs/measurements/backend-2026-10-11.md 1.7,
 * corrected 2026-10-12; ND5 8158). So no branch below may clear planc_k, and the main
 * program must do nothing at all.
 * LIMIT: the going-on in the main program is what nd500x does. A real machine is not
 * measured; ND5 1580 says a return with 0 in PREVB goes to address 0 of the domain.
 *
 * The four forms, and where each was measured:
 *   leave_slot   inside a routine that is declared inside a routine (probe BE15, 1.5)
 *   handler      an ON ROUTINEERROR handler is in force (CP 6.7)
 *   own stack    a routine with INISTACK of its own puts TOS back first (probe BE28, 1.18)
 *   plain        IF K RET
 * Calls inside the statements of a handler get the plain form: no handler is in force
 * there (probes BE13, BE16, 1.6). The front end sets `handler` and `leave_slot`. */
static void after_call(cg *g, int handler, uint32_t leave_slot)
{
    if (leave_slot)
    {
        /* IF -K GO over; JUMPG B.x - back through the return address of the routine
         * inside a routine, the flag still set (probe BE15) */
        g->uses_dispatch = 1;
        out(g,
            "    if (planc_k) {\n        ret = planc_ld4(B + 0x%" PRIx64 "u);\n"
            "        goto planc_dispatch;\n    }\n",
            (uint64_t)leave_slot);
    }
    else if (handler)
    {
        /* IF -K GO over; CALL handler,0B */
        int over = own_label(g);
        out(g, "    if (!planc_k)");
        go(g, over);
        call_sub(g, handler - 1);
        define_label(g, over);
    }
    else if (own_stack(g))
    {
        out(g, "    if (planc_k) {\n");
        leave(g, 1);
        out(g, "    }\n");
    }
    else if (g->rt->is_main)
    {
        out(g, "    /* IF K RET in the main program: a stack underflow, not trapped */\n");
    }
    else
    {
        out(g, "    if (planc_k)\n        return;\n");
    }
}

/* CALL of a local subroutine: ENTD puts the return address into L and the subroutine
 * stores L into its slot of the frame. Here L is the C variable `ret` and a return
 * address is the number of the place to come back to. */
static void call_sub(cg *g, int label)
{
    int n = ++g->resumes;
    out(g, "    ret = %du;\n", n);
    go(g, label);
    out(g, "RS%d:;\n", n);
}

/* An argument that is passed as an ADDRESS in the CALL instruction itself (emit.c
 * ref_operand; CP 3.5, probe BE29). Gives a C temporary that holds the address. */
static txt ref_operand(cg *g, const ir_arg *a, int *taken)
{
    txt r = new_temp(g);
    txt v;
    if (is_operand(a->e, a->size) && a->e->kind != IRX_CONST)
    {
        out(g, "    %s = %s;\n", r.s, direct_addr(g, a->e).s);
    }
    else if ((a->e->kind == IRX_ELEM || a->e->kind == IRX_AT) && a->e->size == a->size)
    {
        prep pr = place_prepare(g, a->e);
        out(g, "    %s = %s;\n", r.s, place_addr(g, a->e, pr).s);
    }
    else
    {
        /* a value goes into a word of the frame, stored in the size of the parameter */
        int t = push_ftemp(g);
        (*taken)++;
        v = gen(g, a->e);
        out(g, "    planc_st%d(B + %du, %s);\n", a->size, t, v.s);
        out(g, "    %s = B + %du;\n", r.s, t);
    }
    return r;
}

/* The CALL instruction with operands: the entry point finds the number of arguments in
 * N and their addresses from B.24B on (ND5 "ENTS": number of arguments -> B.N, addresses
 * of arguments -> B.ARG). The frame of the routine called will lie at R. */
static void store_call_operands(cg *g, const txt *ops, int count)
{
    int i;
    out(g, "    R = planc_ld4(B + 8u);\n");
    out(g, "    planc_st4(R + 16u, %du);\n", count);
    for (i = 0; i < count; i++)
    {
        out(g, "    planc_st4(R + %du, %s);\n", 20 + (4 * i), ops[i].s);
    }
}

/* The most parameters one call may have here. A limit of this file only (the size of
 * the arrays on the C stack in gen_call and gen_mon_call); a call with more is refused.
 * No manual line and no measurement stands behind the number 64. */
#define MAX_ARGS 64

/* MONITOR_CALL (IRX_MON_CALL; emit.c gen_mon_call; probe BE29): CALL #MON_P with the
 * number first and every operand as an address; an array is three operands.
 *
 * A monitor call is NOT handed to the monitor as it stands. PLANC-500 G compiles it to
 * a call of #MON_P, a routine of ND's Monitor Call Package that reshapes the operands
 * per call number (docs/measurements/backend-2026-10-11.md 1.19; the routine itself is
 * src/planc/runtime/planc_mon_ndmon.c). So this function must hand over exactly what the real
 * CALL instruction does:
 *   - the number as an ADDRESS: a constant goes into a word of the frame first
 *     (`W MOVE 2B,B.40B:S`), an INTEGER data-element is passed as it is;
 *   - an array, BYTES or a string literal as THREE operands - the three words of its
 *     descriptor are copied into the frame and each is passed IND(...), so
 *     `MONITOR_CALL(330B, dev, msg)` has the count 5;
 *   - what stands after any call (IF K RET) after it, although every operand is passed
 *     as for a STANDARD routine, which has none.
 * Refused, because not measured (1.19): a number that is neither a constant nor an
 * INTEGER data-element. lower_monitor_call in src/planc/fe/lower.c refuses the same, and
 * also a BYTES data-element as the first parameter (the real compiler takes it as a
 * parameter and passes no number at all, probe BE30 line 11) and a parameter that is
 * worked out in less than a word. */
static void gen_mon_call(cg *g, const ir_expr *e)
{
    txt ops[(3 * MAX_ARGS) + 1];
    int taken = 0;
    int count = 0;
    int i;
    int t;

    if (e->nargs > MAX_ARGS)
    {
        refuse(g, "a monitor call with this many parameters");
        return;
    }
    if (!e->a)
    {
        /* the bare name (lower.c monitor_call_expr): measured on the ND-500 object only */
        refuse(g, "MONITOR_CALL with no parameters");
        return;
    }
    ops[count] = new_temp(g);
    if (e->a->kind == IRX_CONST)
    {
        t = push_ftemp(g);
        taken++;
        out(g, "    planc_st4(B + %du, 0x%" PRIx64 "u);\n", t, (uint64_t)(uint32_t)e->a->value);
        out(g, "    %s = B + %du;\n", ops[count].s, t);
    }
    else if (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL)
    {
        out(g, "    %s = %s;\n", ops[count].s, direct_addr(g, e->a).s);
    }
    else
    {
        refuse(g, "this kind of monitor call number");
    }
    count++;
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_DESC)
        {
            char slot[32];
            int j;
            t = push_ftemp(g);
            push_ftemp(g);
            push_ftemp(g);
            taken += 3;
            snprintf(slot, sizeof slot, "B + %du", t);
            gen_descriptor(g, a->e, slot);
            for (j = 0; j < 3; j++)
            { /* IND(B.t): the word itself is the address */
                ops[count] = new_temp(g);
                out(g, "    %s = planc_ld4(B + %du);\n", ops[count].s, t + (4 * j));
                count++;
            }
        }
        else
        {
            ops[count++] = ref_operand(g, a, &taken);
        }
    }
    store_call_operands(g, ops, count);
    out(g, "    planc_mon_p(B);\n");
    after_call(g, e->handler, e->leave_slot);
    pop_ftemps(g, taken);
}

/* A call of a routine (emit.c gen_call; CP 3.1, 3.2, 2.4). */
/* gen_call: a call of a STANDARD routine. */
static txt gen_call_standard(cg *g, const ir_expr *e, txt in_value)
{
    const ir_routine *callee = e->callee;
    char name[128];
    int i;
    int taken = 0;
    txt r;

    txt ops[MAX_ARGS];
    if (callee->outer || e->b)
    {
        refuse(g, "this kind of call of a STANDARD routine");
        return mk("0u");
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (e->args[i].mode == IRA_DESC)
        {
            /* an array of a REFERENCE routine: three addresses in the CALL (probe
             * tests/oracle/be AQ05); not built for the host (BUGS.md C22) */
            refuse(g, "an array as a parameter of a REFERENCE routine on the host");
            return mk("0u");
        }
        ops[i] = ref_operand(g, &e->args[i], &taken);
    }
    store_call_operands(g, ops, e->nargs);
    if (e->a)
    {
        out(g, "    planc_w1 = %s;\n",
            is_operand(e->a, callee->in_size) ? operand(g, e->a, callee->in_size).s : in_value.s);
    }
    out(g, "    %s(B);\n", fn_name(g, callee, name, sizeof name));
    if (callee->reference)
    {
        /* a REFERENCE routine: IF K RET after the call, as after an ordinary call (probe
         * tests/oracle/be AQ02 line 16) */
        after_call(g, e->handler, e->leave_slot);
    }
    pop_ftemps(g, taken);
    r = new_temp(g);
    out(g, "    %s = planc_w1;\n", r.s);
    return r;
}

/* A WRITE or READ WRITE argument that is a REAL of the other floating type than the
 * parameter: the slot is 8 bytes for a REAL8, 4 for a REAL (probe real/RD87; the same test
 * as arg_mixed of src/planc/be-nd500/regs.inc). */
static int arg_mixed(const ir_arg *a)
{
    return (a->mode == IRA_WRITE || a->mode == IRA_READWRITE) && a->e && a->e->real &&
           a->e->real != (a->size == 8 ? IR_REAL_D : IR_REAL_F);
}

/* gen_call: the values that need code are worked out before the parameter block is touched.
 * Returns 1 when a parameter is copied back after the call. */
static int gen_call_prepare(cg *g, const ir_expr *e, int *have, txt *value, txt (*desc)[3])
{
    int i;
    int copy_back = 0;

    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        have[i] = 0;
        if (a->mode == IRA_DESC && a->e && a->e->kind == IRX_SUB_ARR)
        {
            build_sub_array(g, a->e, desc[i]);
            have[i] = 1;
        }
        if (a->mode == IRA_READWRITE && arg_mixed(a))
        {
            /* READ WRITE of the other floating type: the value is converted into the slot's
             * type first, F DCONV r,D1; D1 =: R.24B:S (PLANC-500 G, probe real/RD87) */
            if (a->size == 8)
            {
                value[i] = mk("planc_d_from_f(%s)", operand(g, a->e, 4).s);
            }
            else
            {
                value[i] = mk("planc_d_to_f(%s)", operand(g, a->e, 8).s);
            }
            have[i] = 1;
        }
        else if ((a->mode == IRA_VALUE || a->mode == IRA_READWRITE) &&
                 (a->e->real == IR_REAL_D || !is_operand(a->e, a->size)))
        {
            value[i] = gen(g, a->e);
            have[i] = 1;
        }
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
        {
            copy_back = 1;
        }
    }
    return copy_back;
}

/* gen_call: one store per parameter into the parameter block. */
static void gen_call_store_args(cg *g, const ir_expr *e, int *have, txt *value, txt (*desc)[3])
{
    int i;
    char slot[64];
    const char *base = e->callee->outer ? "B" : "R";

    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        snprintf(slot, sizeof slot, "%s + %" PRIu64 "u", base, (uint64_t)a->offset);
        if (a->mode == IRA_DESC && have[i])
        {
            store_descriptor(g, slot, desc[i][0].s, desc[i][1].s, desc[i][2].s);
        }
        else if (a->mode == IRA_DESC)
        {
            gen_descriptor(g, a->e, slot);
        }
        else if (a->mode == IRA_WRITE)
        {
            continue;
        }
        else if (a->size == 8 && (a->e->real == IR_REAL_D || arg_mixed(a)) && have[i])
        {
            store(g, 8, slot, value[i].s); /* D1 =: R.x: the 8-byte slot of a REAL8 */
        }
        else if (a->size != 1 && a->size != 2 && a->size != 4)
        {
            refuse(g, "a parameter of this size");
        }
        else
        {
            store(g, a->size, slot, have[i] ? value[i].s : operand(g, a->e, a->size).s);
        }
    }
}

/* gen_call: a WRITE parameter is copied back from the parameter block. */
static void gen_call_copy_back(cg *g, const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    const char *base = callee->outer ? "B" : "R";
    int i;

    /* A WRITE parameter is copied back from the parameter block AFTER what stands
     * after the call - so after a handler has run. A call inside the handler has
     * used the same block in between, and the caller's data-element then gets what
     * the handler passed to its own call: `wr(g, 300)` with a handler that prints
     * ERRCODE left 300 in g. The real program does exactly that (`R := B.10B:S`,
     * `W MOVE R.24B:S,g`; probe BE13, docs/measurements/backend-2026-10-11.md 1.6).
     * Do not "protect" the block.
     * Refused, not measured: a WRITE parameter that is an array element or has
     * another size than the parameter (section 5 of that file). */
    if (!callee->outer)
    {
        out(g, "    R = planc_ld4(B + 8u);\n");
    }
    for (i = 0; i < e->nargs; i++)
    {
        const ir_arg *a = &e->args[i];
        if (a->mode != IRA_WRITE && a->mode != IRA_READWRITE)
        {
            continue;
        }
        if (arg_mixed(a) && (a->e->kind == IRX_VAR || a->e->kind == IRX_LOCAL))
        {
            /* the slot of the other floating type goes back with one conversion:
             * R := B.10B; D FCONR R.24B:S,r  or  F DCONV R.24B:S,d (probe real/RD87) */
            if (a->size == 8)
            {
                out(g, "    planc_st4(%s, planc_d_to_f(planc_ld8(%s + %" PRIu64 "u)));\n",
                    direct_addr(g, a->e).s, base, (uint64_t)a->offset);
            }
            else
            {
                out(g, "    planc_st8(%s, planc_d_from_f(planc_ld4(%s + %" PRIu64 "u)));\n",
                    direct_addr(g, a->e).s, base, (uint64_t)a->offset);
            }
            continue;
        }
        if (a->e->kind == IRX_ELEM && a->e->size == a->size && a->size == 8)
        {
            /* an element of an array: its index is worked out AFTER the call, and the slot
             * is moved into it - "seven(m(i, j))" with a REAL8 WRITE parameter is CALL ...;
             * W2 := index; R := B.10B:S; D MOVE R.24B:S,m(W2) (PLANC-500 G, probe
             * real/R8A03 line 31). Measured for REAL8 elements only; the other sizes are
             * not measured and stay refused. */
            prep pr = place_prepare(g, a->e);
            out(g, "    planc_st%d(%s, planc_ld%d(%s + %" PRIu64 "u));\n", a->size,
                place_addr(g, a->e, pr).s, a->size, base, (uint64_t)a->offset);
            continue;
        }
        if (a->e->kind != IRX_VAR && a->e->kind != IRX_LOCAL)
        {
            refuse(g, "a WRITE parameter that is not a plain data-element");
            continue;
        }
        out(g, "    planc_st%d(%s, planc_ld%d(%s + %" PRIu64 "u));\n", a->size,
            direct_addr(g, a->e).s, a->size, base, (uint64_t)a->offset);
    }
}

static txt gen_call(cg *g, const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    char name[128];
    txt value[MAX_ARGS];
    txt desc[MAX_ARGS][3];
    txt in_value;
    txt pointer;
    txt r;
    int have[MAX_ARGS];
    int copy_back;

    if (callee && callee->no_kret)
    {
        /* measured on the ND-500 only (probes dcl/K4P128, exp/QG17, QG18) */
        refuse(g, "a call of a DOMAIN or STANDARD REFERENCE routine");
        return mk("0u");
    }
    if (e->nargs > MAX_ARGS)
    {
        refuse(g, "a call with this many parameters");
        return mk("0u");
    }
    /* A REAL8 goes to a routine in D1 (in-value, out-value: planc_d1) or in an 8-byte slot
     * of the parameter block (D1 =: R.x, real8-2026-10-19.md 3); a REAL8 value is always
     * worked out into a dt[n] here, never written as an operand text */
    if (callee->standard && (callee->in_real == IR_REAL_D || callee->out_real == IR_REAL_D))
    {
        refuse(g, "a STANDARD routine with a REAL8 in-value or out-value (not measured)");
        return mk("0u");
    }
    in_value = pointer = mk("0u");
    /* through a routine pointer: a pointer that needs code is worked out first */
    if (e->b && !is_operand(e->b, 4))
    {
        pointer = gen(g, e->b);
    }
    /* the in-value first, as it is written first */
    if (e->a && (e->a->real == IR_REAL_D || !is_operand(e->a, callee->in_size)))
    {
        in_value = gen(g, e->a);
    }

    if (callee->standard)
    {
        return gen_call_standard(g, e, in_value);
    }

    /* values that need code are worked out before the parameter block is touched: a call
     * inside one of them would use the same block. (The real compiler stores as it goes
     * and moves B.10B on by the size of the block around an inner call - `W ADD2
     * B.10B:S,44B` and back; ours works the inner call out first. The result is the
     * same: docs/measurements/backend-2026-10-11.md 1.17.) THE ORDER MATTERS: do not
     * merge this loop with the one that stores. */
    copy_back = gen_call_prepare(g, e, have, value, desc);
    if (e->nargs && !callee->outer)
    {
        out(g, "    R = planc_ld4(B + 8u);\n"); /* R := B.10B: the next frame */
    }
    gen_call_store_args(g, e, have, value, desc);
    if (e->a && callee->in_real == IR_REAL_D)
    {
        out(g, "    planc_d1 = %s;\n", in_value.s); /* the in-value in D1 */
    }
    else if (e->a)
    {
        out(g, "    planc_w1 = %s;\n",
            is_operand(e->a, callee->in_size) ? operand(g, e->a, callee->in_size).s : in_value.s);
    }
    if (e->b) /* CALLG pointer,0B (CP 3.5) */
    {
        out(g, "    planc_call_pointer(%s, B);\n",
            is_operand(e->b, 4) ? operand(g, e->b, 4).s : pointer.s);
    }
    else if (callee->outer)
    {
        call_sub(g, callee->sub_label);
    }
    else
    {
        out(g, "    %s(B);\n", fn_name(g, callee, name, sizeof name));
    }
    after_call(g, e->handler, e->leave_slot);
    if (callee->out_real == IR_REAL_D)
    {
        r = temp_of(g, e);
        out(g, "    %s = planc_d1;\n", r.s); /* the out-value, as the routine left D1 */
    }
    else
    {
        r = new_temp(g);
        out(g, "    %s = planc_w1;\n", r.s); /* the out-value, as the routine left W1 */
    }
    if (copy_back)
    {
        gen_call_copy_back(g, e);
    }
    return r;
}

/* ---- statements --------------------------------------------------------------------- */

/* OUTPUT(device, format, value) - CP 8: the device at R.24B, the descriptor of the
 * format text at R.30B, the value (a word, or the descriptor of a text) at R.44B, then
 * CALL #UTI4, #UTBO or #UTBY and what stands after any call. */
static void gen_output(cg *g, const ir_stmt *s)
{
    /* INPUT fills the same block (BUGS.md T1, docs/be-nd500/byte-differences.md 42): a
     * text the same way, a number with no value - #INI4 leaves the number read in the
     * third word, R.44B, and the code behind the call moves it into its place. */
    int is_text = s->kind == IRS_OUTPUT_TEXT || s->kind == IRS_INPUT_TEXT;
    /* #INI4 and #INRE both leave the number in the value slot R.44B; for #INRE it is a double
     * and the REAL is its high word, the four bytes the code behind the call reads */
    int in_int = s->kind == IRS_INPUT_INT || s->kind == IRS_INPUT_REAL;
    int sub = 0;
    txt dev;
    txt val;
    txt d[3];
    ir_expr fmt;

    /* the eight bytes of a REAL8 behind $REAL-PRECISION 8 or more: OUTPUT moves them into
     * R.44B as they are (D MOVE x,R.44B) and #UTRE reads all eight (planc_utre); INPUT moves
     * the eight bytes #INRE left there back (D MOVE R.44B,x). real-compiler-faults.md, the
     * directive $REAL-PRECISION; docs/measurements/real8-2026-10-19.md 6.1 (RD56, RD74) */
    int wide = (s->kind == IRS_INPUT_REAL || s->kind == IRS_OUTPUT_REAL) && s->wide_real;
    if (s->kind == IRS_INPUT_REAL &&
        (!s->e2 || (s->e2->size != 4 && s->e2->size != 8) || (wide && s->e2->size != 8)))
    {
        refuse(g, "INPUT into a REAL of this size (BUGS.md H21)");
        return;
    }
    if (s->kind == IRS_OUTPUT_REAL &&
        (!s->e2 || (wide ? s->e2->real != IR_REAL_D : s->e2->real != IR_REAL_F)))
    {
        /* without the directive the lowering puts D FCONR in front of a REAL8 (1.37), so
         * e2 is a REAL; with it every floating value is a REAL8 */
        refuse(g, "OUTPUT of a REAL of this kind (BUGS.md H21)");
        return;
    }
    dev = val = mk("0u");
    if (!is_operand(s->e, 4))
    {
        dev = gen(g, s->e);
    }
    if (!is_text && !in_int && !is_operand(s->e2, wide ? 8 : 4))
    {
        val = gen(g, s->e2);
    }
    if (is_text && s->e2 && s->e2->kind == IRX_SUB_ARR)
    {
        build_sub_array(g, s->e2, d);
        sub = 1;
    }
    else if (is_text && s->e2 && s->e2->kind == IRX_ADDR_ARR && s->e2->a->kind == IRX_AT)
    {
        /* a BYTES component of a record reached through an address (USING, an element of
         * an array of records): its address is worked out before R is set for the block,
         * since reaching it may load R (BUGS.md H15; tutorial ch09/T0904, T0907; TM02) */
        prep pr = place_prepare(g, s->e2->a);
        d[0] = new_temp(g);
        out(g, "    %s = %s;\n", d[0].s, place_addr(g, s->e2->a, pr).s);
        d[1] = mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)s->e2->lo);
        d[2] = mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)s->e2->hi);
        sub = 1;
    }
    out(g, "    R = planc_ld4(B + 8u);\n");
    store(g, 4, "R + 20u", is_operand(s->e, 4) ? operand(g, s->e, 4).s : dev.s);
    memset(&fmt, 0, sizeof fmt);
    fmt.kind = IRX_ADDR_STR;
    fmt.value = s->format;
    gen_descriptor(g, &fmt, "R + 24u");
    if (sub)
    {
        store_descriptor(g, "R + 36u", d[0].s, d[1].s, d[2].s);
    }
    else if (is_text)
    {
        gen_descriptor(g, s->e2, "R + 36u");
    }
    else if (wide && s->kind == IRS_OUTPUT_REAL)
    {
        /* D MOVE x,R.44B: the eight bytes. Under -DPLANC_REAL_IEEE a REAL8 is an IEEE double
         * and #UTRE takes an IEEE single at R.44B, so the host stops there by name */
        out(g, "#if defined(PLANC_REAL_IEEE)\n");
        out(g, "    planc_stop(\"OUTPUT of a REAL8 behind $REAL-PRECISION with an IEEE REAL "
               "(BUGS.md H21)\");\n");
        out(g, "#endif\n");
        store(g, 8, "R + 36u", is_operand(s->e2, 8) ? operand(g, s->e2, 8).s : val.s);
    }
    else if (!in_int)
    {
        store(g, 4, "R + 36u", is_operand(s->e2, 4) ? operand(g, s->e2, 4).s : val.s);
    }
    out(g, "    planc_%s(B);\n",
        s->kind == IRS_INPUT_INT     ? "ini4"
        : s->kind == IRS_INPUT_REAL  ? "inre"
        : s->kind == IRS_INPUT_TEXT  ? "inby"
        : is_text                    ? "utby"
        : s->kind == IRS_OUTPUT_BOOL ? "utbo"
        : s->kind == IRS_OUTPUT_REAL ? "utre"
                                     : "uti4");
    after_call(g, s->handler, s->leave_slot);
    if (in_int)
    {
        /* IF K RET; (the index of the place); R := B.10B; W MOVE R.44B,place - the
         * place is worked out after the call, R after the place (byte-differences 42) */
        prep pr = place_prepare(g, s->e2);
        txt at = place_addr(g, s->e2, pr);
        /* the address text of the place may use R itself: the word is read through
         * B.10B without changing R */
        if (s->kind == IRS_INPUT_REAL && wide)
        {
            /* D MOVE R.44B,x: the eight bytes #INRE left (RD74). Under -DPLANC_REAL_IEEE
             * #INRE leaves an IEEE single and a zero word, so the REAL is made a REAL8 */
            out(g, "#if defined(PLANC_REAL_IEEE)\n");
            out(g, "    planc_st8(%s, planc_d_from_f(planc_ld4(planc_ld4(B + 8u) + 36u)));\n",
                at.s);
            out(g, "#else\n");
            out(g, "    planc_st8(%s, planc_ld8(planc_ld4(B + 8u) + 36u));\n", at.s);
            out(g, "#endif\n");
        }
        else if (s->kind == IRS_INPUT_REAL && s->e2->size == 8)
        {
            /* F DCONV R.44B:S,D1; D1 =: x - the REAL #INRE left, made a REAL8 exactly
             * (15.2; R8X03, R8X05) */
            out(g, "    planc_st8(%s, planc_d_from_f(planc_ld4(planc_ld4(B + 8u) + 36u)));\n",
                at.s);
        }
        else
        {
            out(g, "    planc_st4(%s, planc_ld4(planc_ld4(B + 8u) + 36u));\n", at.s);
        }
    }
}

/* gen_statement: LOOPI and LOOPD. */
static void gen_loop_stmt(cg *g, const ir_stmt *s)
{
    /* X LOOPI index,limit,back (ND5 7452-7460): the index is counted up by one and
 * compared with the limit, in the size of the index and with sign; X LOOPD the
 * other way (ND5 7534-7542) */
    int size = s->e->size;
    txt at = direct_addr(g, s->e);
    if (!is_direct(s->e) || s->e->kind == IRX_CONST || !is_operand(s->e2, size))
    {
        refuse(g, "this kind of loop count");
        return;
    }
    out(g, "    planc_st%d(%s, planc_ld%d(%s) %c 1u);\n", size, at.s, size, at.s,
        s->kind == IRS_LOOP_UP ? '+' : '-');
    out(g, "    if (planc_s%d(planc_ld%d(%s)) %s planc_s%d(%s))", size, size, at.s,
        s->kind == IRS_LOOP_UP ? "<=" : ">=", size, operand(g, s->e2, size).s);
    go(g, s->label);
    return;
}

/* gen_statement: RETURN. */
static void gen_return_stmt(cg *g, const ir_stmt *s)
{
    if (s->e)
    {
        /* the value of RETURN: D1 for a REAL8, W1 (F1) for the rest */
        out(g, "    planc_%s = %s;\n", s->e->real == IR_REAL_D ? "d1" : "w1", gen(g, s->e).s);
    }
    /* RETURN in the main program is monitor call 0, as at its ENDROUTINE - not a RET
     * (docs/measurements/backend-2026-10-11.md 1.15) */
    if (g->rt->is_main) /* CALL 37'0B,0B: the program ends (probe BE23) */
    {
        out(g, "    planc_leave();\n");
    }
    else
    {
        leave(g, 0);
    }
}

/* gen_statement: the entry of a local subroutine or a handler. */
static void gen_sub_entry_stmt(cg *g, const ir_stmt *s)
{
    /* ENTD and L =: B.x: the return address into a slot of the frame (CP 2.4) */
    g->ftemp_floor = g->max_ftemps;
    define_label(g, s->label);
    out(g, "    planc_st4(B + 0x%" PRIx64 "u, ret);\n", (uint64_t)s->slot);
    if (s->e)
    { /* a handler: W1 =: B.14B, the error value (CP 6.7) */
        if (s->e->kind != IRX_VAR && s->e->kind != IRX_LOCAL)
        {
            refuse(g, "this place for the error value");
        }
        else
        {
            store(g, s->e->size, direct_addr(g, s->e).s, "planc_w1");
        }
        /* W1 holds the error value as the handler starts (a KEEP on the statement:
         * the ND-500 back end follows W1 through the handler, see IRS_SUB_RETURN) */
        if (fact_of(g, s, IR_FACT_KEEP))
        {
            out(g, "    rg[4] = planc_w1;\n");
        }
    }
}

/* gen_statement: the end of a local subroutine or a handler. */
static void gen_sub_return_stmt(cg *g, const ir_stmt *s)
{
    txt a;

    if (s->e)
    {
        a = gen(g, s->e);
        out(g, "    planc_w1 = %s;\n", a.s);
    }
    {
        /* the end of a handler: the statement it served goes on with W1 as the handler
         * left it (FL04: "f(m + 10) + bad(7)" adds the handler's last sum, 10, where
         * bad(7) failed) - a FROM on the statement gives the copy of W1 */
        const ir_fact *f = fact_of(g, s, IR_FACT_STOP);
        if (f)
        {
            /* W1 at the end of this handler was not followed (a loop in the handler
             * makes the register memory forget it): a program whose handler runs
             * stops here by name; one whose handler never runs is not affected
             * (probe FL02). Never a guessed value. */
            out(g, "    planc_stop(\"%s\");\n", f->text);
        }
        else
        {
            f = fact_of(g, s, IR_FACT_FROM);
            if (f != NULL)
            {
                out(g, "    planc_w1 = rg[%d];\n", f->reg);
            }
        }
    }
    if (s->label)
    {
        out(g, "    planc_k = 0;\n"); /* CLRK (CP 2.4) */
    }
    g->uses_dispatch = 1;
    out(g, "    ret = planc_ld4(B + 0x%" PRIx64 "u);\n    goto planc_dispatch;\n",
        (uint64_t)s->slot); /* JUMPG B.x */
}

/*
 * INLINE ASSEMBLY ON THE HOST ($*, format 500; PLAN.md A18, owner Q12: the host carries out
 * the instructions the ND-500 back end writes, so the program prints what the real one does)
 *
 * Each IRS_ASM is one ND-500 instruction as text (src/planc/fe/asm500.inc; "%1" to "%4" the
 * data-elements e to e4, INTEGER words; "%L" the label). The host keeps W1 to W4 in
 * planc_aw[1..4] and the result of the last COMP2 or TEST in planc_ac, and carries out:
 *   wN := x    wN =: %k    wN + x   wN - x   wN * x   wN / x   wN mod x
 *   wN and x   wN or x     wN xor x                   (x: %k, $number, or rM)
 *   w stz %1   w incr %1   w move %1,%2 (%2 := %1)   w add2 %1,%2 (%1 := %1 + %2)
 *   w sha rN,$n            w comp2 %1,%2   w test %1   if > go %L   go %L
 * with the same runtime routines the compiled PLANC code uses for these instructions
 * (W ADD and + wrap in 32 bits, planc_div, planc_mod, planc_sha). What they do, in the
 * order of the operands, was read from the real programs of the tutorial (ch20/T2001 to
 * T2005, T2015, ch16/T1605): W ADD2 m,k is "m + k =: m" in the real object of T2004,
 * W MOVE n,m gives m the value of n in T2003, IF > after W COMP2 n,m jumps for n = 20 and
 * m = 0 in T2004, and after W TEST k while k is above 0.
 * Refused by name: a register read that no instruction of the same run of $* lines wrote
 * (it holds what the compiled code before the line left there, which the host does not
 * follow); IF after no COMP2 or TEST of the run; every other instruction or condition.
 * The ND-500 back end forgets every register behind the line, so nothing compiled after
 * it reads these copies.
 */
static int asm_reg(const char *p)
{
    return (p[0] == 'w' || p[0] == 'r') && p[1] >= '1' && p[1] <= '4' &&
                   (p[2] == 0 || p[2] == ',' || p[2] == ' ')
               ? p[1] - '0'
               : 0;
}

/* The data-element %k at p (k 1 to 4: e to e4; 5 to 9: more[0] to more[4], ir.h), NULL when
 * p is no such operand. "%10" and on (POLY only) are none: the host takes no POLY. */
static const ir_expr *asm_elem(const ir_stmt *s, const char *p)
{
    if (p[0] != '%' || p[1] < '1' || p[1] > '9' || (p[2] != 0 && p[2] != ','))
    {
        return NULL;
    }
    switch (p[1])
    {
    case '1':
        return s->e;
    case '2':
        return s->e2;
    case '3':
        return s->e3;
    case '4':
        return s->e4;
    default:
        return (uint32_t)(p[1] - '5') < s->nmore ? s->more[p[1] - '5'] : NULL;
    }
}

/* The address of the data-element %k at p. 0 with a refusal when it is none, or not an
 * INTEGER word of the module or the frame. */
static int asm_place(cg *g, const ir_stmt *s, const char *p, txt *out_a)
{
    const ir_expr *x = asm_elem(s, p);
    if (x != NULL && (x->kind == IRX_VAR || x->kind == IRX_LOCAL) && x->size == 4)
    {
        *out_a = direct_addr(g, x);
        return 1;
    }
    refuse(g, "an inline assembly operand that is no INTEGER word (BUGS.md A1)");
    return 0;
}

/* An operand of the text into C: a data-element %k, a number $n, or a register rN that the
 * run wrote. 0 with a refusal otherwise. */
static int asm_operand(cg *g, const ir_stmt *s, const char *p, txt *out_v)
{
    int r;
    txt a;
    if (p[0] == '%')
    {
        if (!asm_place(g, s, p, &a))
        {
            return 0;
        }
        *out_v = mk("planc_ld4(%s)", a.s);
        return 1;
    }
    if (p[0] == '$')
    {
        char *end;
        long long v = strtoll(p + 1, &end, 10);
        if (end == p + 1 || (*end != 0 && *end != ','))
        {
            refuse(g, "an inline assembly number of a form not built (BUGS.md A1)");
            return 0;
        }
        *out_v = mk("0x%" PRIx64 "u", (uint64_t)(uint32_t)v);
        return 1;
    }
    r = asm_reg(p);
    if (r && p[0] == 'r')
    {
        if (!(g->asm_known & (1u << (r - 1))))
        {
            refuse(g, "inline assembly reads a W register the compiled code before the line "
                      "set (the host does not follow what it holds there: BUGS.md A1)");
            return 0;
        }
        *out_v = mk("planc_aw[%d]", r);
        return 1;
    }
    refuse(g, "an inline assembly operand of a form not built (BUGS.md A1)");
    return 0;
}

/* wN OP operand: t is the text, r the register number. */
static void gen_asm_register(cg *g, const ir_stmt *s, const char *t, int r)
{
    static const char *const ops[] = {":=", "=:", "+", "-", "*", "/", "mod", "and", "or", "xor"};
    static const char *const c_op[] = {"", "", "+", "-", "*", "", "", "&", "|", "^"};
    const size_t nops = sizeof ops / sizeof ops[0];
    const char *q = t + 3;
    char op[8];
    size_t n;
    size_t i;
    txt a;
    txt b;
    for (n = 0; q[n] && q[n] != ' ' && n < sizeof op - 1; n++)
    {
        op[n] = q[n];
    }
    op[n] = 0;
    q += n;
    for (i = 0; i < nops && strcmp(op, ops[i]) != 0; i++)
    {
    }
    if (*q != ' ' || i == nops)
    {
        refuse(g, "an inline assembly instruction of a form not built (BUGS.md A1)");
        return;
    }
    q++;
    if (i != 0 && !(g->asm_known & (1u << (r - 1))))
    {
        refuse(g, "inline assembly works on a W register the compiled code before the line "
                  "set (the host does not follow what it holds there: BUGS.md A1)");
        return;
    }
    if (i == 1)
    {
        if (asm_place(g, s, q, &a))
        {
            store(g, 4, a.s, mk("planc_aw[%d]", r).s);
        }
        return;
    }
    if (!asm_operand(g, s, q, &b))
    {
        return;
    }
    if (i == 0)
    {
        out(g, "    planc_aw[%d] = %s;\n", r, b.s);
        g->asm_known |= 1u << (r - 1);
    }
    else if (i == 5 || i == 6)
    {
        out(g, "    planc_aw[%d] = planc_%s(4, planc_aw[%d], %s);\n", r, i == 5 ? "div" : "mod", r,
            b.s);
    }
    else
    {
        out(g, "    planc_aw[%d] = planc_aw[%d] %s %s;\n", r, r, c_op[i], b.s);
    }
}

static void gen_asm(cg *g, const ir_stmt *s)
{
    const char *t = s->text;
    const char *q;
    txt a;
    txt b;
    int r;
    if (t == NULL || s->format != 500)
    {
        refuse(g, "an inline assembly line of the ND-100 (BUGS.md A1)");
        return;
    }
    q = strchr(t, ',');
    r = asm_reg(t);
    if (strncmp(t, "w comp2 ", 8) != 0 && strncmp(t, "w test ", 7) != 0 && strncmp(t, "if ", 3) != 0 &&
        strncmp(t, "go ", 3) != 0)
    {
        g->asm_cmp = 0; /* what any other instruction does to the condition was not read */
    }
    if (strcmp(t, "go %L") == 0)
    {
        go(g, s->label);
    }
    else if (strcmp(t, "if > go %L") == 0)
    {
        if (!g->asm_cmp)
        {
            refuse(g, "inline assembly IF after no COMP2 or TEST in the run (BUGS.md A1)");
            return;
        }
        mark_label(g, s->label);
        out(g, "    if ((int32_t)planc_ac > 0)\n        goto J%d;\n", s->label);
    }
    else if (r && t[0] == 'w' && t[2] == ' ')
    {
        gen_asm_register(g, s, t, r);
    }
    else if (strncmp(t, "w stz ", 6) == 0)
    {
        if (asm_place(g, s, t + 6, &a))
        {
            store(g, 4, a.s, "0u");
        }
    }
    else if (strncmp(t, "w incr ", 7) == 0)
    {
        if (asm_place(g, s, t + 7, &a))
        {
            out(g, "    planc_st4(%s, planc_ld4(%s) + 1u);\n", a.s, a.s);
        }
    }
    else if (strncmp(t, "w test ", 7) == 0)
    {
        if (asm_operand(g, s, t + 7, &b))
        {
            out(g, "    planc_ac = (int32_t)(%s) > 0 ? 1u : (int32_t)(%s) < 0 ? 0xFFFFFFFFu : 0u;\n",
                b.s, b.s);
            g->asm_cmp = 1;
        }
    }
    else if (q != NULL && strncmp(t, "w move ", 7) == 0)
    {
        if (asm_operand(g, s, t + 7, &b) && asm_place(g, s, q + 1, &a))
        {
            store(g, 4, a.s, b.s);
        }
    }
    else if (q != NULL && strncmp(t, "w add2 ", 7) == 0)
    {
        if (asm_place(g, s, t + 7, &a) && asm_operand(g, s, q + 1, &b))
        {
            out(g, "    planc_st4(%s, planc_ld4(%s) + %s);\n", a.s, a.s, b.s);
        }
    }
    else if (q != NULL && strncmp(t, "w comp2 ", 8) == 0)
    {
        if (asm_operand(g, s, t + 8, &a) && asm_operand(g, s, q + 1, &b))
        {
            out(g,
                "    planc_ac = (int32_t)(%s) > (int32_t)(%s) ? 1u : (int32_t)(%s) < (int32_t)(%s) "
                "? 0xFFFFFFFFu : 0u;\n",
                a.s, b.s, a.s, b.s);
            g->asm_cmp = 1;
        }
    }
    else if (q != NULL && strncmp(t, "w sha r", 7) == 0 && (r = asm_reg(t + 6)) != 0)
    {
        if (asm_operand(g, s, t + 6, &a) && asm_operand(g, s, q + 1, &b))
        {
            out(g, "    planc_aw[%d] = planc_sha(4, %s, %s);\n", r, a.s, b.s);
        }
    }
    else
    {
        refuse(g, "an inline assembly instruction of a form not built (BUGS.md A1)");
    }
}

static void gen_statement(cg *g, const ir_stmt *s)
{
    if (s->kind != IRS_ASM)
    {
        g->asm_known = 0u;
        g->asm_cmp = 0;
    }
    switch (s->kind)
    {
    case IRS_EVAL:
        if (s->e)
        {
            gen_effect(g, s->e);
        }
        return;
    case IRS_OUTPUT_INT:
    case IRS_OUTPUT_BOOL:
    case IRS_OUTPUT_TEXT:
    case IRS_OUTPUT_REAL:
    case IRS_INPUT_INT:
    case IRS_INPUT_TEXT:
        gen_output(g, s);
        return;
    case IRS_INPUT_REAL:
        gen_output(g, s);
        return;
    case IRS_ASM:
        gen_asm(g, s); /* the ND-500 instructions carried out on copies of W1..W4 */
        return;
    case IRS_LABEL:
        define_label(g, s->label);
        return;
    case IRS_JUMP:
        go(g, s->label);
        return;
    case IRS_JUMP_UNLESS:
    case IRS_JUMP_IF:
        gen_jump(g, s->e, s->label, s->kind == IRS_JUMP_IF);
        return;
    case IRS_LOOP_UP:
    case IRS_LOOP_DOWN:
        gen_loop_stmt(g, s);
        return;
    case IRS_RETURN:
        gen_return_stmt(g, s);
        return;
    case IRS_ERRETURN:
        if (s->slot)
        {
            /* measured on the ND-500 only (probes exp/QM15, QO05) */
            refuse(g, "ERRETURN in a routine inside a routine");
            return;
        }
        out(g, "    planc_w1 = %s;\n", gen(g, s->e).s);
        leave(g, 1);
        return;
    case IRS_SUB_END:
        g->ftemp_floor = g->max_ftemps;
        return;
    case IRS_SUB_ENTRY:
        gen_sub_entry_stmt(g, s);
        return;
    case IRS_CASE:
        /* the CASE said a second way, as one jump through a table (src/planc/ir/ir.h): the
         * native program runs the compares and jumps that follow it, which pick the same
         * group. Nothing is written for it. */
        if (s->case_unknown_end)
        {
            refuse(g, "an INCASE range with an end not known at compile time (built for the "
                      "ND-500 only)");
        }
        return;
    case IRS_FATAL:
        /* CALL handler,0B or CALL #FATA,0B; no IF K RET follows (CP 6.6, 6.7).
         * planc_fata prints "(HOST)" where the real #FATA prints an address: BUGS.md H2 */
        if (s->handler)
        {
            call_sub(g, s->handler - 1);
        }
        else
        {
            out(g, "    planc_fata(B);\n");
        }
        return;
    case IRS_SUB_CALL:
        call_sub(g, s->label);
        return;
    case IRS_SUB_RETURN:
        gen_sub_return_stmt(g, s);
        return;
    case IRS_INDEX_TRAP:
        refuse(g, "$OPTION ARRAY-INDEX-CHECK: the test of an index (built for the ND-500 only)");
        return;
    default:
        /* every kind of ir.h is handled above; a new kind must get a case, and until it
         * has one the unit is refused and not written without the statement */
        refuse(g, "a statement of a kind it does not know");
        return;
    }
}


/* ---- -g: the names a C debugger shows ----------------------------------------------
 *
 * The C text keeps every data-element in the address space planc_mem, in the byte order
 * of the ND-500 (planc_rt.h, planc_ld4), and reaches it by number (D0 + 0x4b4u, B + 20u):
 * gdb has no name for any of them. With -g each module gets a C struct type that lays
 * its data-elements out at their offsets, and each routine with named locals one that
 * lays out its frame (ir_routine.names, the same list the ND-100 and ND-500 back ends
 * write as stabs). The struct is marked big-endian (PLANC_DBG_VIEW in planc_rt.h: GCC's
 * scalar_storage_order, which gcc writes as DW_AT_endianity and gdb reads), so gdb shows
 * the number the ND-500 would hold. clang has no such attribute: there planc_rt.h makes
 * planc_dbg_i32, planc_dbg_i16 and planc_dbg_u32 structs of the bytes in ND-500 order (never
 * a number in the wrong byte order), and on ELF the program carries a gdb pretty-printer in
 * .debug_gdb_scripts that shows each of them as the number (planc_rt.h). Two pointers of these types are the view: DATA, the module's data at planc_mem +
 * D<m>, and LOCALS, the frame at planc_mem + B. planc_mem may move when it grows
 * (planc_place, realloc), so the two are set again at the start of every source line
 * (put_body); nothing is compiled from them, they are only read by a debugger.
 *
 * What a member is: a 4, 2 or 1 byte value a planc_dbg_i32, planc_dbg_i16 or uint8_t; an array of
 * such values a C array whose element [0] is the PLANC element of the lowest index; a
 * parameter that is an array (desc) three planc_dbg_u32 (address, lowest, highest index); a
 * pointer or a record parameter (at, ref) one planc_dbg_u32, the address; anything else - a
 * REAL, a record, a set - the raw bytes, uint8_t[size]: gdb has no type for a float of the
 * ND-500 (docs/debug-types.md "REAL" says what the bits mean). */

typedef struct
{
    const char *name;
    const char *type; /* dbg_type, or NULL */
    uint32_t offset;
    uint32_t size;
    uint32_t elem;  /* the bytes of one element of an array whose type is known; 0: none */
    uint32_t count; /* its elements */
} dbg_member;

/* The C type of a value of `bytes` bytes, or NULL for a size that has none. */
static const char *dbg_scalar(uint32_t bytes)
{
    return bytes == 4u ? "planc_dbg_i32" : bytes == 2u ? "planc_dbg_i16" : bytes == 1u ? "uint8_t" : NULL;
}

/* 1 when the text says the value is a plain whole number (docs/debug-types.md: word,
 * byte, N bytes) or is NULL (one plain word). */
static int dbg_plain(const char *t)
{
    char *end = NULL;
    if (t == NULL || strcmp(t, "word") == 0 || strcmp(t, "byte") == 0)
    {
        return 1;
    }
    (void)strtoul(t, &end, 10);
    return end != t && strcmp(end, " bytes") == 0;
}

/* For a frame name with an array text "word(LO:HI)" or "byte(LO:HI)": the elements and the
 * bytes of one into *count and *elem. 0 when the text is another one. */
static int dbg_frame_array(const char *t, uint32_t size, uint32_t *elem, uint32_t *count)
{
    const char *open = t ? strchr(t, '(') : NULL;
    long lo;
    long hi;
    char *end = NULL;
    size_t head = open ? (size_t)(open - t) : 0;
    if (open == NULL || head != 4 || !(strncmp(t, "word", 4) == 0 || strncmp(t, "byte", 4) == 0))
    {
        return 0;
    }
    lo = strtol(open + 1, &end, 10);
    if (end == open + 1 || *end != ':')
    {
        return 0;
    }
    open = end + 1;
    hi = strtol(open, &end, 10);
    if (end == open || strcmp(end, ")") != 0 || hi < lo)
    {
        return 0;
    }
    *count = (uint32_t)(hi - lo + 1);
    if (size % *count != 0 || dbg_scalar(size / *count) == NULL)
    {
        return 0;
    }
    *elem = size / *count;
    return 1;
}

/* Writes `struct TAG { ... };` for the members m[0 .. n) (sorted here by offset); a member
 * that overlaps the one before it is left out, and the bytes between two are a padN
 * array. 0 when no member was written (then nothing is). */
static int dbg_struct(cg *g, const char *tag, dbg_member *m, size_t n)
{
    size_t i;
    size_t j;
    uint32_t at = 0;
    int pads = 0;
    int written = 0;
    char name[128];

    for (i = 1; i < n; i++) /* insertion sort by offset; the lists are short */
    {
        dbg_member x = m[i];
        for (j = i; j > 0 && m[j - 1].offset > x.offset; j--)
        {
            m[j] = m[j - 1];
        }
        m[j] = x;
    }
    for (i = 0; i < n; i++)
    {
        if (m[i].size == 0 || (written && m[i].offset < at))
        {
            m[i].size = 0; /* left out: not compared as a name below */
            continue;
        }
        if (!written)
        {
            out(g, "struct PLANC_DBG_VIEW %s\n{\n",
                tag);
        }
        written = 1;
        if (m[i].offset > at)
        {
            out(g, "    uint8_t pad%d[%" PRIu64 "];\n", pads++, (uint64_t)(m[i].offset - at));
        }
        cname(m[i].name, name, sizeof name);
        for (j = 0; j < i; j++) /* the same name twice (a routine inside another one) */
        {
            if (m[j].size != 0 && strcmp(m[j].name, m[i].name) == 0)
            {
                size_t l = strlen(name);
                snprintf(name + l, sizeof name - l, "_%" PRIu64, (uint64_t)m[i].offset);
                break;
            }
        }
        if (m[i].elem != 0)
        {
            out(g, "    %s %s[%" PRIu64 "];\n", dbg_scalar(m[i].elem), name, (uint64_t)m[i].count);
        }
        else if (dbg_plain(m[i].type) && dbg_scalar(m[i].size) != NULL)
        {
            out(g, "    %s %s;\n", dbg_scalar(m[i].size), name);
        }
        else if (m[i].type != NULL && strncmp(m[i].type, "desc ", 5) == 0 && m[i].size == 12u)
        {
            out(g, "    planc_dbg_u32 %s[3];\n", name);
        }
        else if (m[i].type != NULL &&
                 (strncmp(m[i].type, "at ", 3) == 0 || strncmp(m[i].type, "ref ", 4) == 0) &&
                 m[i].size == 4u)
        {
            out(g, "    planc_dbg_u32 %s;\n", name);
        }
        else
        {
            out(g, "    uint8_t %s[%" PRIu64 "];\n", name, (uint64_t)m[i].size);
        }
        at = m[i].offset + m[i].size;
    }
    if (written)
    {
        out(g, "};\n");
    }
    return written;
}

/* -g: 1 when module u has a data-element that dbg_data_struct writes a member for (the
 * first one it takes is always written), so the struct and DATA exist. */
static int dbg_has_data(const ir_unit *u)
{
    size_t i;
    for (i = 0; i < u->nvars; i++)
    {
        if (!u->vars[i].external && !u->vars[i].nameless && u->vars[i].name != NULL &&
            u->vars[i].size != 0)
        {
            return 1;
        }
    }
    return 0;
}

/* -g: the struct of the data of module u (`struct planc_dbg_dM`). Sets g->dbg_data. */
static void dbg_data_struct(cg *g, const ir_unit *u)
{
    dbg_member *m = u->nvars ? (dbg_member *)calloc(u->nvars, sizeof *m) : NULL;
    size_t n = 0;
    size_t i;
    char tag[64];

    g->dbg_data = 0;
    if (m == NULL)
    {
        return;
    }
    for (i = 0; i < u->nvars; i++)
    {
        const ir_var *v = &u->vars[i];
        if (v->external || v->nameless || v->name == NULL)
        {
            continue;
        }
        m[n].name = v->name;
        m[n].type = v->dbg_type;
        m[n].offset = v->offset;
        m[n].size = v->size;
        if (v->is_array && dbg_scalar(v->elem_size) != NULL && v->count != 0 &&
            v->count * v->elem_size == v->size &&
            !(v->dbg_type != NULL && strncmp(v->dbg_type, "real", 4) == 0) &&
            !(v->dbg_type != NULL && v->dbg_type[0] == '{'))
        {
            m[n].elem = v->elem_size;
            m[n].count = v->count;
        }
        n++;
    }
    snprintf(tag, sizeof tag, "planc_dbg_d%d", g->module);
    out(g, "/* -g: the data of module %s as a debugger shows it (DATA in every routine) */\n",
        u->module);
    g->dbg_data = dbg_struct(g, tag, m, n);
    free(m);
}

/* -g: the struct of the frame of rt (`struct planc_dbg_FN`). Sets g->dbg_locals. */
static void dbg_frame_struct(cg *g, const ir_routine *rt, const char *fn)
{
    const ir_frame_name *f;
    dbg_member *m;
    size_t n = 0;
    char tag[160];

    g->dbg_locals = 0;
    for (f = rt->names; f; f = f->next)
    {
        n++;
    }
    if (n == 0)
    {
        return;
    }
    m = (dbg_member *)calloc(n, sizeof *m);
    if (m == NULL)
    {
        return;
    }
    n = 0;
    for (f = rt->names; f; f = f->next)
    {
        m[n].name = f->name;
        m[n].type = f->dbg_type;
        m[n].offset = f->offset;
        m[n].size = f->size;
        if (!dbg_frame_array(f->dbg_type, f->size, &m[n].elem, &m[n].count))
        {
            m[n].elem = m[n].count = 0;
        }
        n++;
    }
    snprintf(tag, sizeof tag, "planc_dbg_%s", fn);
    out(g, "\n/* -g: the named locals of %s %s as a debugger shows them (LOCALS) */\n",
        rt->is_main ? "PROGRAM" : "ROUTINE", rt->name);
    g->dbg_locals = dbg_struct(g, tag, m, n);
    free(m);
}

/* -g: the line that sets DATA and LOCALS (see the head of this section). The cast names
 * the struct: GCC warns (-Wscalar-storage-order) when a void * is given to a pointer to a
 * big-endian struct. */
static void dbg_refresh(cg *g)
{
    char fn[128];
    out(g, "   ");
    if (g->dbg_locals)
    {
        out(g, " LOCALS = (struct planc_dbg_%s *)(planc_mem + B);",
            fn_name(g, g->rt, fn, sizeof fn));
    }
    if (g->dbg_data)
    {
        out(g, " DATA = (struct planc_dbg_d%d *)(planc_mem + D%d);", g->module, g->module);
    }
    out(g, "\n");
}

/* ---- one routine -------------------------------------------------------------------- */

/* -g: the line `#line K "C FILE"`, K the number of the line after it in the C text: the
 * lines after it are the C file's own lines again (C99 6.10.4). */
static void line_back(cg *g)
{
    size_t i;
    for (i = g->nl_pos; i < g->len; i++)
    {
        g->nl_count += g->text[i] == '\n';
    }
    g->nl_pos = g->len;
    out(g, "#line %" PRIu64 " %s\n", (uint64_t)g->nl_count + 2u, g->line_c);
}

/* A label line of the body (byte 1, number, newline): 1 when a goto names the label and
 * put_body writes it, 0 when it is dropped. */
static int label_kept(const cg *g, const char *p)
{
    char *num_end = NULL;
    int64_t num = strtol(p + 1, &num_end, 10);
    int id = (num_end != p + 1 && num >= 0 && num <= INT_MAX) ? (int)num : -1;
    return id >= 0 && (size_t)id < g->label_cap && g->label_used[id];
}

/* Copies the body of a function, turning the label lines into labels: "Jn:;" for one a
 * goto names, nothing for the others. */
static void put_body(cg *g, const char *body)
{
    const char *p = body;
    uint32_t line = 0; /* -g: the source line of the lines being copied, 0: none yet */
    int refresh_due = 0; /* -g: DATA and LOCALS are to be set in front of the next kept line */
    while (*p)
    {
        const char *nl = strchr(p, '\n');
        size_t n = nl ? (size_t)(nl - p) + 1 : strlen(p);
        if (*p == '\002')
        {
            /* -g: a line mark, the byte 2, a source line and a newline (emit_routine);
             * it is not copied, the lines after it get their #line here */
            line = (uint32_t)strtoul(p + 1, NULL, 10);
            p += n;
            /* -g: DATA and LOCALS, set again for this source line (dbg_refresh), in front
             * of its first line that is kept: a source line whose lines are all dropped
             * labels gets no C line of its own, as without the views */
            refresh_due = line != 0 && (g->dbg_locals || g->dbg_data);
            continue;
        }
        if (refresh_due && *p != '\001')
        {
            /* -g: in front of a code line, not of a label: a goto to the label would pass
             * it by */
            out(g, "#line %" PRIu32 " %s\n", line, g->line_source);
            dbg_refresh(g);
            refresh_due = 0;
        }
        if (line != 0 && !(*p == '\001' && !label_kept(g, p)))
        {
            /* -g: a #line in front of EVERY line of the code of a source line. The C
             * compiler counts the lines after a #line on from its number (C99 6.10.4:
             * "the line number of the next source line"), so without it the second line
             * of one statement would be taken for the next PLANC line. */
            out(g, "#line %" PRIu32 " %s\n", line, g->line_source);
        }
        if (*p == '\001')
        {
            /* the line is the byte 1, a label number and a newline (written at the
             * out(g, "\001%d\n") call); a line without digits names no label */
            char *num_end = NULL;
            int64_t num = strtol(p + 1, &num_end, 10);
            int id = (num_end != p + 1 && num >= 0 && num <= INT_MAX) ? (int)num : -1;
            if (id >= 0 && (size_t)id < g->label_cap && g->label_used[id])
            {
                out(g, "J%d:;\n", id);
            }
        }
        else
        {
            grow(g, p, n);
        }
        p += n;
    }
}

/* The declarations at the head of a routine function: the registers, the temporaries, the
 * copies of W1..W4 and the frame words of part results. */
static void routine_locals(cg *g, const ir_routine *rt)
{
    out(g, "    uint32_t B = 0, R = 0, ret = 0;\n");
    if (g->temps)
    {
        out(g, "    uint32_t t[%d];\n    (void)t;\n", g->temps);
    }
    if (g->dtemps) /* the REAL8 values: the raw 64-bit words of the ND-500 double */
    {
        out(g, "    uint64_t dt[%d];\n    (void)dt;\n", g->dtemps);
    }
    if (g->facts) /* the copies of W1..W4 (fact_keep_c, fact_read_c) */
    {
        out(g, "    uint32_t rg[8] = { 0 };\n    (void)rg;\n");
    }
    if (g->word_end) /* the real compiler's frame words of part results */
    {
        out(g, "    uint32_t fw[%" PRIu64 "] = { 0 };\n", (uint64_t)g->word_end);
    }
    out(g, "    (void)B;\n    (void)R;\n    (void)ret;\n");
    if (g->dbg_locals) /* -g: the view of the frame for a debugger (dbg_frame_struct) */
    {
        char fn[128];
        out(g, "    struct planc_dbg_%s *LOCALS = 0;\n    (void)LOCALS;\n",
            fn_name(g, rt, fn, sizeof fn));
    }
    if (g->dbg_data) /* -g: the view of the module's data (dbg_data_struct) */
    {
        out(g, "    struct planc_dbg_d%d *DATA = 0;\n    (void)DATA;\n", g->module);
    }
    if (rt->exported || rt->is_main)
    {
        out(g, "    planc_place_all();\n");
    }
}

/* The entry of a routine: INIT stack, ENTM or ENTS, and the copy of the parameters. Returns 0
 * when the unit is refused. */
static int routine_entry(cg *g, const ir_routine *rt, uint32_t demand)
{
    if (rt->is_main)
    {
        /* INIT stack, demand of the main program, size of the stack (CP 2.1; ND5 "INIT") */
        if (!rt->stack)
        {
            /* Without INISTACK there is no stack to put the first frame on. The real
             * compiler gives INISTACK INVOCATION MISSING for it, twice (tutorial program
             * ch01/T0104, docs/tutorial/new-findings.md B 3); a unit that gets here
             * without one is refused (docs/host/design.md 8). */
            refuse(g, "a main program without INISTACK");
            return 0;
        }
        if (rt->stack_again)
        {
            /* measured on PLANC-500 G only (ir.h, stack_again) */
            refuse(g, "a second INISTACK in the main program (measured on the ND-500 only)");
            return 0;
        }
        out(g, "    (void)pb;\n");
        if (g->line_source != NULL && rt->stack_line != 0)
        {
            /* -g: INISTACK is no statement of the body (ir.h, stack_line); its code is
             * this one line, so it gets the #line of the INISTACK line, as the ND-500
             * text gives it its line entry (be-nd500/emit.c, debug_stack_line) */
            out(g, "#line %" PRIu32 " %s\n", rt->stack_line, g->line_source);
        }
        out(g, "    B = planc_init(%s, %" PRIu64 "u, %" PRIu64 "u);\n", var_addr(g, rt->stack, 0).s,
            (uint64_t)demand, (uint64_t)rt->stack->size);
        if (g->line_source != NULL && rt->stack_line != 0)
        {
            line_back(g);
        }
    }
    else if (rt->stack)
    {
        /* ENTM: a stack of its own (CP 2.1, probes GEN34, BE28). The caller put the
         * parameters and the value slot where the frame would have been on the OLD
         * stack, so they are copied into the new frame on entry: `R := B.0B:S;
         * R := R.10B:S`, `BY BMOVE R.24B:S,B.24B:S,n` with n the bytes of parameters and
         * value slot (rt->param_bytes). A STANDARD routine copies nothing - there the
         * CALL itself fills the slots, which planc_entm does (has_operands)
         * (docs/measurements/backend-2026-10-11.md 1.18). */
        out(g, "    B = planc_entm(pb, %s, %" PRIu64 "u, %" PRIu64 "u, %d);\n",
            var_addr(g, rt->stack, 0).s, (uint64_t)demand, (uint64_t)rt->stack->size,
            rt->standard ? 1 : 0);
        if (rt->param_bytes) /* R := B.0B; R := R.10B; BY BMOVE R.24B,B.24B,n */
        {
            out(g, "    planc_bmove(planc_ld4(planc_ld4(B) + 8u) + 20u, B + 20u, %" PRIu64 "u);\n",
                (uint64_t)rt->param_bytes);
        }
    }
    else
    {
        out(g, "    B = planc_ents(pb, %" PRIu64 "u, %d);\n", (uint64_t)demand,
            rt->standard ? 1 : 0);
    }
    return 1;
}

/* The end of a routine function: the leave of the main program, the RET, and the dispatch of
 * the places a routine resumes at. */
static void routine_exit(cg *g, const ir_routine *rt)
{
    int i;

    if (rt->is_main)
    {
        out(g, "    planc_leave();\n"); /* CALL 37'0B,0B (CP 2.1) */
    }
    else if (rt->end_unreached)
    {
        /* PLANC-500 G writes no RET here (ir.h, end_unreached; card R4): a value of the
         * CASE that has no group reaches this place and the real program runs on into the
         * ENTS of the routine behind it in the object, reached by a jump and not by a
         * CALL. Under nd500x that ENTS traps and the program ends (probe CS08, trace of
         * 2026-10-14); what a real ND-500 does there was not measured (BUGS.md H17). The
         * host does not guess a value: it stops by name here. A program that never gets
         * here is not affected. */
        out(g, "    planc_stop(\"the routine ends without RET (a CASE whose groups all "
               "return, and a value with no group): the real program runs on into the next "
               "routine here, BUGS.md H17\");\n");
    }
    else
    {
        if (own_stack(g))
        {
            out(g, "    planc_tos = planc_ld4(planc_ld4(planc_ld4(B) + 8u));\n");
        }
        out(g, "    planc_k = 0;\n    return;\n"); /* ENDROUTINE: RET */
    }
    if (g->uses_dispatch)
    {
        /* JUMPG B.x: on to the place whose number the slot holds */
        out(g, "planc_dispatch:\n    switch (ret) {\n");
        for (i = 1; i <= g->resumes; i++)
        {
            out(g, "    case %d: goto RS%d;\n", i, i);
        }
        out(g, "    default: planc_bad_return(ret);\n    }\n");
    }
}

static void emit_routine(cg *g, const ir_routine *rt)
{
    const ir_stmt *s;
    char *head = g->text;
    char *body;
    char name[128];
    size_t head_len = g->len;
    size_t head_cap = g->cap;
    uint32_t demand;

    /* the body first, into a buffer of its own: the stack demand and the number of
     * temporaries are only known when it is done */
    g->text = NULL;
    g->len = g->cap = 0;
    g->rt = rt;
    g->temps = g->own_labels = g->resumes = g->uses_dispatch = 0;
    g->dtemps = 0;
    g->ftemps = g->max_ftemps = g->ftemp_floor = 0;
    g->word_end = 0;
    if (g->label_used)
    {
        memset(g->label_used, 0, g->label_cap);
    }
    g->ftemp_base = (rt->frame_size + 3u) / 4u * 4u;
    g->line_last = 0;
    for (s = rt->body; s; s = s->next)
    {
        if (g->line_source != NULL && s->line != 0 && s->line != g->line_last)
        {
            /* -g: in front of the first statement of a new source line, a mark that
             * put_body turns into the #line lines (the line of a statement is the one
             * lowering gave it, as for the .stabd of the ND-500 text) */
            g->line_last = s->line;
            out(g, "\002%" PRIu32 "\n", s->line);
        }
        gen_statement(g, s);
    }
    body = g->text ? g->text : calloc(1, 1);
    g->text = head;
    g->len = head_len;
    g->cap = head_cap;
    if (!body)
    {
        refuse(g, "out of memory");
        return;
    }
    demand = g->ftemp_base + (4u * (uint32_t)g->max_ftemps);

    fn_name(g, rt, name, sizeof name);
    if (g->line_source != NULL)
    {
        dbg_frame_struct(g, rt, name);
    }
    out(g, "\n/* %s %s (line %" PRIu64 ") */\n", rt->is_main ? "PROGRAM" : "ROUTINE", rt->name,
        (uint64_t)(rt->body ? rt->body->line : 0));
    out(g, "%svoid %s(uint32_t pb)\n{\n", rt->exported ? "" : "static ", name);
    routine_locals(g, rt);
    if (!routine_entry(g, rt, demand))
    {
        free(body);
        return;
    }
    if (!rt->is_main && rt->in_slot >= 0 && rt->in_real == IR_REAL_D)
    {
        /* D1 =: B.x - a REAL8 in-value (real8-2026-10-19.md 3) */
        out(g, "    planc_st8(B + %" PRId64 "u, planc_d1);\n", (int64_t)rt->in_slot);
    }
    else if (!rt->is_main && rt->in_slot >= 0) /* W1 =: B.x - the in-value (CP 2.2) */
    {
        out(g, "    planc_st%d(B + %" PRId64 "u, planc_w1);\n", rt->in_size, (int64_t)rt->in_slot);
    }
    if (g->dbg_locals || g->dbg_data)
    {
        /* -g: DATA and LOCALS once the frame is there, so a breakpoint on the first source
         * line, which stops in front of that line's own dbg_refresh, sees them set */
        dbg_refresh(g);
    }
    put_body(g, body);
    free(body);
    if (g->line_source != NULL && g->line_last != 0)
    {
        /* -g: the lines after the body (the exit of the routine and everything after it
         * up to the next body) are lines of the C file itself again */
        line_back(g);
    }
    routine_exit(g, rt);
    out(g, "}\n");
}

/* ---- one module --------------------------------------------------------------------- */

static void emit_bytes(cg *g, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
    {
        out(g, "%s%u%s", i % 20 == 0 ? "\n    " : " ", (unsigned)p[i], i + 1 < n ? "," : "");
    }
    out(g, "\n");
}

/* The history of the layout of the literals on the host (the layout itself is in
 * string_layout below, since 2026-10-14):
 *
 * CORRECTION 2026-10-12 - "each literal on a multiple of four, in the order emit.c puts
 * them", and docs/host/design.md 1, did not hold:
 *   - design.md 1 says each literal is "the text, zeros up to a multiple of four, and
 *     12 bytes for its descriptor". This code writes NO descriptor into the data: the
 *     text and its padding only. A descriptor is built where it is used
 *     (gen_descriptor, store_descriptor).
 *   - src/planc/be-nd500/emit.c does not lay literals out this way either. Its header ("where
 *     string literals and descriptors lie", CP 1.4, probe GEN03) says the real compiler
 *     puts, statement by statement, the characters of all literals of the statement in
 *     ONE run with no alignment between them, then zeros up to a multiple of four, then
 *     the descriptors.
 * What a program can see of the difference: the byte that follows a format text. The
 * real #GETNO reads one byte past the text and takes it if it is a digit (planc_io.c
 * getno; docs/host/measurements.md 5, point 11 of the list). Here that byte is a zero
 * of the padding, or - when the text is a multiple of four long - the first character of
 * the NEXT literal of the module. On the ND-500, by emit.c's header, it is the first
 * character of the next literal of the SAME statement when there is one
 * (OUTPUT(1,'A3','xyz') is the five bytes A3xyz), so a format text followed by a value
 * text that starts with a digit is where the two can part. BUGS.md A9; measured
 * 2026-10-14 with probe FM01 (the real program prints '9abcdef' with 'A3' in a field of
 * 39) and fixed by string_layout.
 *
 * MUST STAY IN STEP: the same sum is in text_span (the address of literal n) and in
 * emit_placing (where its bytes are loaded). Change one and change all three. */
/*
 * WHERE THE LITERALS LIE (BUGS.md A9, fixed 2026-10-14)
 *
 * The real compiler puts the characters of all literals of a statement in one run, with
 * no gap, then zeros up to a multiple of four (src/planc/be-nd500/emit.c, pool_text; CP 1.4).
 * The ND-500 back end says which literal follows which in a run (RUN facts, ir_facts.h),
 * and the literals are laid out here the same way: a run from the first literal no other
 * one is followed by, each next one right behind it, the run padded to four. What the
 * real compiler puts behind a run that is a multiple of four long - that statement's
 * descriptors, which begin with an address (08 ...) or a length - is not copied: here
 * the next run or zeros follow; neither is a digit for #GETNO. Without RUN facts every
 * literal is a run of its own: the layout this file had before.
 * Probe FM01: OUTPUT(1,'A3','9abcdef') prints the text in a field of 39 on the ND-500.
 * Fills off[i] with the offset of literal i in the module's data; returns the size.
 * text_span, module_size and emit_placing all take the offsets from here.
 */
static uint32_t string_layout(cg *g, const ir_unit *u, uint32_t *off)
{
    uint32_t at = (u->data_size + 3u) / 4u * 4u;
    size_t n = u->nstrings;
    size_t i;
    ptrdiff_t *next = n ? (ptrdiff_t *)malloc(n * sizeof *next) : NULL;
    unsigned char *is_next = n ? (unsigned char *)calloc(n, 1) : NULL;
    unsigned char *placed = n ? (unsigned char *)calloc(n, 1) : NULL;
    int pass;

    if (n && (!next || !is_next || !placed))
    {
        refuse(g, "out of memory");
        free(next);
        free(is_next);
        free(placed);
        return at;
    }
    for (i = 0; i < n; i++)
    {
        const ir_fact *f = fact_of(g, &u->strings[i], IR_FACT_RUN);
        next[i] = f && f->reg >= 0 && (size_t)f->reg < n ? f->reg : -1;
        if (next[i] >= 0)
        {
            is_next[next[i]] = 1;
        }
    }
    /* first every run from its head, in the order of the heads; then anything left (a
     * literal whose head was never pooled) as a head of its own */
    for (pass = 0; pass < 2; pass++)
    {
        for (i = 0; i < n; i++)
        {
            ptrdiff_t j = (ptrdiff_t)i;
            if (placed[i] || (pass == 0 && is_next[i]))
            {
                continue;
            }
            while (j >= 0 && !placed[j])
            {
                off[j] = at;
                at += u->strings[j].len;
                placed[j] = 1;
                j = next[j];
            }
            at = (at + 3u) / 4u * 4u;
        }
    }
    free(next);
    free(is_next);
    free(placed);
    return at;
}

/* What stands before the functions of a module: its storage and the start values. */
static void emit_declarations(cg *g, const ir_unit *u)
{
    size_t i;
    char name[128];

    out(g, "\n/* ---- module %s ---- */\n", u->module);
    out(g, "static uint32_t D%d;           /* where the data of the module lies */\n", g->module);
    if (g->line_source != NULL)
    {
        dbg_data_struct(g, u);
    }
    if (u->system_import)
    {
        /* measured on the ND-500 only (probes exp/QJ05, QK17) */
        refuse(g, "IMPORT (SYSTEM) and IMPORT (COMMON)");
    }
    for (i = 0; i < u->nvars; i++)
    {
        const ir_var *v = &u->vars[i];
        cname(v->name, name, sizeof name);
        if (v->external_real)
        {
            /* measured on the ND-500 only (probe dcl/EXS06) */
            refuse(g, "IMPORT of a REAL");
        }
        if (v->external)
        {
            out(g, "static uint32_t X%d_%" PRIu64 ";        /* imported: %s */\n", g->module,
                (uint64_t)i, v->name);
            out(g, "uint32_t planc_x_%s(void);\n", name);
        }
        else if (v->init && v->size)
        {
            out(g, "static const uint8_t I%d_%" PRIu64 "[%" PRIu64 "] = { /* %s */", g->module,
                (uint64_t)i, (uint64_t)v->size, v->name);
            emit_bytes(g, v->init, v->size);
            out(g, "};\n");
        }
    }
    for (i = 0; i < u->nstrings; i++)
    {
        if (!u->strings[i].len)
        {
            continue;
        }
        out(g, "static const uint8_t S%d_%" PRIu64 "[%" PRIu64 "] = {", g->module, (uint64_t)i,
            (uint64_t)u->strings[i].len);
        emit_bytes(g, (const uint8_t *)u->strings[i].text, u->strings[i].len);
        out(g, "};\n");
    }
    for (i = 0; i < u->nroutines; i++)
    {
        const ir_routine *r = &u->routines[i];
        if (r->outer)
        {
            continue;
        }
        g->unit = u;
        /* A routine that nothing calls (the chat client has two) would draw -Wunused-function
         * and stop the build under -Werror; the attribute is GCC and Clang, which are the only
         * compilers of this project (CMakeLists.txt: MinGW GCC on Windows). */
        out(g, "%svoid %s(uint32_t pb);\n",
            r->external || r->exported ? "" : "static __attribute__((unused)) ",
            fn_name(g, r, name, sizeof name));
    }
}

/* The statements that put one module into the address space. */
static void emit_placing(cg *g, const ir_unit *u)
{
    uint32_t *off = u->nstrings ? (uint32_t *)calloc(u->nstrings, sizeof *off) : NULL;
    uint32_t end = string_layout(g, u, off);
    size_t i;

    out(g, "    D%d = planc_place(%" PRIu64 "u);\n", g->module, (uint64_t)end);
    for (i = 0; i < u->nvars; i++)
    {
        const ir_var *v = &u->vars[i];
        if (!v->external && v->init && v->size)
        {
            out(g, "    planc_load(D%d + %" PRIu64 "u, I%d_%" PRIu64 ", %" PRIu64 "u);\n",
                g->module, (uint64_t)v->offset, g->module, (uint64_t)i, (uint64_t)v->size);
            if (v->nreal_at)
            {
                /* the REALs of the start value are the ND-500's float bits (ir.h,
                 * ir_var.real_at); a build with IEEE REAL turns each into its IEEE number
                 * (src/planc/runtime/planc_real_ieee.inc) */
                uint32_t r;
                out(g, "#if defined(PLANC_REAL_IEEE)\n");
                for (r = 0; r < v->nreal_at; r++)
                {
                    uint64_t at = (uint64_t)v->offset + (v->real_at[r] >> 1);
                    if (v->real_at[r] & 1u)
                    {
                        out(g, "    planc_st8(D%d + %" PRIu64 "u, planc_d_k(planc_ld8(D%d + %" PRIu64 "u)));\n",
                            g->module, at, g->module, at);
                    }
                    else
                    {
                        out(g, "    planc_st4(D%d + %" PRIu64 "u, planc_f_k(planc_ld4(D%d + %" PRIu64 "u)));\n",
                            g->module, at, g->module, at);
                    }
                }
                out(g, "#endif\n");
            }
        }
    }
    for (i = 0; i < u->nstrings; i++)
    {
        if (u->strings[i].len)
        {
            out(g, "    planc_load(D%d + %" PRIu64 "u, S%d_%" PRIu64 ", %" PRIu64 "u);\n",
                g->module, (uint64_t)off[i], g->module, (uint64_t)i, (uint64_t)u->strings[i].len);
        }
    }
    free(off);
}

/* The function planc_place_all: places every module of the file, then asks for the
 * addresses of the imported data-elements. */
static void emit_place_all(cg *g, const ir_unit *unit)
{
    const ir_unit *u;
    char name[128];
    size_t i;

    out(g, "\nstatic void planc_place_all(void)\n{\n    if (planc_placed)\n        return;\n"
           "    planc_placed = 1;\n");
    for (u = unit, g->module = 0; u; u = u->next, g->module++)
    {
        emit_placing(g, u);
    }
    for (u = unit, g->module = 0; u; u = u->next, g->module++)
    {
        for (i = 0; i < u->nvars; i++)
        {
            if (u->vars[i].external)
            {
                out(g, "    X%d_%" PRIu64 " = planc_x_%s();\n", g->module, (uint64_t)i,
                    cname(u->vars[i].name, name, sizeof name));
            }
        }
    }
    out(g, "}\n");
}

char *c_emit(const ir_unit *unit, size_t *len, const char **why)
{
    return c_emit_facts(unit, len, why, NULL);
}

static char *c_emit_text(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts,
                         const char *line_source, const char *line_c);

char *c_emit_facts(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts)
{
    return c_emit_lines(unit, len, why, facts, NULL, NULL);
}

/* A file name as a C string with its quotes, for a #line: a backslash and a quote get a
 * backslash in front (C99 6.4.5), a byte below 32 or from 127 up is written as an octal
 * escape. NULL when the memory runs out. */
static char *c_string(const char *name)
{
    size_t n = strlen(name);
    char *q = (char *)malloc(n * 4u + 3u);
    size_t k = 0;
    size_t i;
    if (q == NULL)
    {
        return NULL;
    }
    q[k++] = '"';
    for (i = 0; i < n; i++)
    {
        unsigned char c = (unsigned char)name[i];
        if (c == '\\' || c == '"')
        {
            q[k++] = '\\';
            q[k++] = (char)c;
        }
        else if (c < 32u || c >= 127u)
        {
            k += (size_t)snprintf(q + k, 5, "\\%03o", (unsigned)c);
        }
        else
        {
            q[k++] = (char)c;
        }
    }
    q[k++] = '"';
    q[k] = 0;
    return q;
}

char *c_emit_lines(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts,
                   const char *source_name, const char *c_name)
{
    char *line_source = NULL;
    char *line_c = NULL;
    char *text;
    if (source_name != NULL && c_name != NULL)
    {
        line_source = c_string(source_name);
        line_c = c_string(c_name);
        if (line_source == NULL || line_c == NULL)
        {
            free(line_source);
            free(line_c);
            if (why)
            {
                *why = "out of memory";
            }
            return NULL;
        }
    }
    text = c_emit_text(unit, len, why, facts, line_source, line_c);
    free(line_source);
    free(line_c);
    return text;
}

static char *c_emit_text(const ir_unit *unit, size_t *len, const char **why, ir_facts *facts,
                         const char *line_source, const char *line_c)
{
    cg gs;
    cg *g = &gs;
    const ir_unit *u;
    const ir_routine *main_routine = NULL;
    int main_module = 0;
    char name[128];
    size_t i;

    memset(g, 0, sizeof *g);
    mk_cut = 0;
    g->line_source = line_source;
    g->line_c = line_c;
    g->facts = facts && facts->reads ? facts : NULL;
    out(g,
        "/* C code for PLANC module %s - made by the new PLANC compiler.\n"
        " * Link with the runtime library libplanc. */\n#include \"planc_rt.h\"\n\n"
        "static int planc_placed;\nstatic void planc_place_all(void);\n",
        unit->module);
    for (u = unit, g->module = 0; u; u = u->next, g->module++)
    {
        if (u->nested_modules)
        {
            refuse(g, "nested modules (built for the ND-500 only)");
        }
        if (u->library_mode)
        {
            refuse(g, "$LIBRARY-MODE ON (built for the ND-500 only)");
        }
        if (u->squeeze)
        {
            refuse(g, "$OPTION SQUEEZE (built for the ND-500 only)");
        }
        if (u->addr_value)
        {
            refuse(g, "ADDR of a worked-out value (built for the ND-500 only)");
        }
        if (u->bool2)
        {
            refuse(g, "$OPTION BOOLEAN2-ENUMERATION2 (built for the ND-500 only)");
        }
        if (u->store_into_rtn)
        {
            refuse(g, "a routine as the target of a store, \"value =: routine\" (built for "
                      "the ND-500 only)");
        }
        if (u->inline_standard)
        {
            refuse(g, "an INLINE routine with STANDARD in its heading (built for the ND-500 "
                      "only)");
        }
        if (u->inline_return)
        {
            refuse(g, "RETURN before the end of an INLINE body (built for the ND-500 only)");
        }
        if (u->force_record)
        {
            refuse(g, "FORCE of a record (built for the ND-500 only)");
        }
        if (u->export_alias)
        {
            refuse(g, "EXPORT with ALIAS, or ALIAS on a routine predeclaration (built for the "
                      "ND-500 only)");
        }
        emit_declarations(g, u);
    }

    /* Every module of the file is placed at once, in the order of the source; the
     * addresses of imported data-elements are asked for after that, so that two files
     * that import from each other both find their data placed. (docs/host/design.md 7.)
     * Nothing compares the type of an IMPORT with the EXPORT it meets: an INTEGER
     * imported as INTEGER1 reads the first byte. The real compiler and linker do not
     * compare either, also inside one file (tutorial program ch14/T1406,
     * docs/tutorial/new-findings.md A 10; RM 8.3). */
    emit_place_all(g, unit);

    for (u = unit, g->module = 0; u; u = u->next, g->module++)
    {
        g->unit = u;
        g->dbg_data = g->line_source != NULL && dbg_has_data(u);
        for (i = 0; i < u->nvars; i++)
        {
            const ir_var *v = &u->vars[i];
            if (!v->exported || v->external)
            {
                continue;
            }
            /* EXPORT of a data-element: other modules ask for its address */
            out(g, "\nuint32_t planc_x_%s(void)\n{\n    planc_place_all();\n    return %s;\n}\n",
                cname(v->name, name, sizeof name), var_addr(g, v, 0).s);
        }
        for (i = 0; i < u->nroutines; i++)
        {
            const ir_routine *rt = &u->routines[i];
            if (rt->outer && rt->reference)
            {
                /* a REFERENCE routine inside a routine: the manual says it is "not executed
                 * correctly" (UG 10031); built only for the ND-500, where PLANC-500 G's
                 * faulty code is copied (probe tests/oracle/be AQ07, BUGS.md C22) */
                refuse(g, "a REFERENCE routine inside a routine on the host");
                continue;
            }
            if (rt->outer || rt->external)
            {
                continue;
            }
            if (rt->is_main)
            {
                main_routine = rt;
                main_module = g->module;
            }
            emit_routine(g, rt);
        }
    }
    if (main_routine && !c_no_main)
    {
        g->module = main_module;
        out(g, "\nint main(void)\n{\n    planc_start();\n    %s(0u);\n    return 0;\n}\n",
            fn_name(g, main_routine, name, sizeof name));
    }
    free(g->label_used);
    if (mk_cut)
    {
        refuse(g, "an expression longer than 127 characters of C");
    }
    if (g->why)
    {
        free(g->text);
        if (why)
        {
            *why = g->why;
        }
        return NULL;
    }
    if (len)
    {
        *len = g->len;
    }
    return g->text;
}
