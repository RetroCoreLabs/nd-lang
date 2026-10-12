/*
 * emit.c - ND-500 back end: the intermediate form (src/ir/ir.h) to assembly text for the
 * existing nd500-as assembler.
 *
 * Every instruction form used here was read from what the real PLANC-500 G compiler
 * emits and was assembled once with nd500-as to check that the text gives the same bytes:
 * docs/be-nd500/code-patterns.md ("CP <section>" below; section 10 holds the assembler
 * spellings). Forms the listings there do not show were checked against the operation
 * code tables of the ND-500 Reference Manual ND-05.009.4 ("ND5 <line>") and are listed in
 * docs/measurements/backend-2026-10-11.md. Nothing is taken from memory of the
 * instruction set.
 *
 * WHAT IS THE SAME AS THE REAL COMPILER, AND WHAT IS NOT
 *   Same: where data lies, the frame, how a program and a routine start and end, how a
 *         routine is called (where parameters, in-value and out-value go, IF K RET after
 *         the call, who copies a WRITE parameter back), how the runtime library is called,
 *         and in which integer size an operation is done.
 *   Since round two also: which register an expression is worked out in, and when a
 *         load is left out - the register memory of the real compiler (CP 4.6), built in
 *         regs.inc as it was read in the real compiler's code, for stores, arithmetic,
 *         relations, calls of ordinary routines and OUTPUT.
 *   Since round three also: array elements, record components (of a module record through
 *         R, through a pointer in a register or R), IND and VAR parameters, the rule for
 *         when a store is one MOVE, compares, the divide without sign - regs.inc, "places
 *         that need a register".
 *   Not the same: sets, text, lists, routine pointers, STANDARD routines, MONITOR_CALL,
 *         parts of arrays, arrays inside records behind pointers and nested routines. Those
 *         are written by the old code in this file (gen() and what it calls), which always
 *         works in register 1 and always loads; it runs between two fences (gen_statement,
 *         and fence() in regs.inc). The programs are correct; for these forms the bytes are
 *         not yet the real compiler's (BUGS.md C8, C9, C10).
 *         (Since round ten a routine declared inside a routine is no longer the old
 *         code's: nested_statement and frame_plan below, val_call in regs.inc.)
 *   What may be copied from the real compiler's register memory, and what may not
 *   (owner, 2026-10-12): it may be copied only where it leaves out work whose result is
 *   already there (a load of a value a register still holds). Where it changes what a
 *   program computes it is a FAULT of the real compiler and this emitter follows the
 *   manual. The case: probe BE08. "w =: u1" then "u1 =: w" with u1 an INTEGER RANGE
 *   (0:255) and w = 300: the real compiler stores the whole of W1 again and w is 300;
 *   ours loads the byte again (by1 := u1; w1 =: w) and w is 44, the value that was
 *   stored into u1. BE08 is in neither run-and-compare list
 *   (docs/measurements/backend-2026-10-11.md section 2). Do not "fix" 44 into 300.
 *
 * HOW A VALUE IS HELD - IN THE OLD CODE (the register memory's own account is at the head
 * of regs.inc)
 *   gen() leaves the value of an expression in register 1, in the size of the expression:
 *   W1, or the low part H1 / BY1. A narrow load fills the rest of the register with zeros
 *   (ND5 2718, 4183); widening by sign is the instruction WCONV / HCONV (ND5 9330).
 *   Registers 2 to 4 are only used inside one step (an index, a shift count, the quotient
 *   of MOD) and never hold anything across a call of gen(). What must live longer goes
 *   into a temporary of the frame.
 *
 * NAMES IN THE ASSEMBLY TEXT
 *   d_NAME    a data-element of the module
 *   s_n       the text of string literal n
 *   vd_n      a descriptor: of a string literal or an array data-element where one is
 *             passed (address for index 0, low, high), or a string descriptor (length,
 *             address) for one side of a text move
 *
 * WHERE STRING LITERALS AND DESCRIPTORS LIE (CP 1.4, probe GEN03; the data lines of the
 * real listings in tests/bytes/golden)
 *   Not with the data-elements of the module: the real compiler puts them into the data
 *   area as it meets them in the code, statement by statement. For one statement: the
 *   characters of all its literals in one run where the data counter stands (no alignment
 *   in front: OUTPUT(1,'A3','xyz') is the five bytes A3xyz), zero bytes up to a multiple
 *   of four, then its descriptors in the order the code uses them. pool_text() and
 *   pool_desc() collect the two kinds while a statement is written, pool_flush() puts
 *   them behind what is there; the whole lot follows the data-elements of the module.
 *   MUST STAY IN STEP WITH the host back end, src/be-c/emit_c.c (where it places the
 *   literals in planc_mem): a native program must have the same bytes at the same
 *   offsets, because the real library reads ONE BYTE PAST a format text when it reads
 *   the width (#GETNO, docs/host/measurements.md section 5) - what lies after the text
 *   decides what is printed. The two are NOT in step today (BUGS.md A9), and
 *   docs/host/design.md section 1 still describes the layout this file wrote before
 *   round one (each literal as text, zeros, 12-byte descriptor, after the
 *   data-elements); whoever changes one side changes the other and that page.
 *   (The four names that follow belong to the list NAMES IN THE ASSEMBLY TEXT above.)
 *   p_NAME   the entry of a routine;  planc_start  the main program (global)
 *   Ln        a jump target of the intermediate form;  Mn  one made here
 *   ndlib_X   the runtime library routine "#X". nd500-as reads '#' as the start of a
 *             comment, so the name cannot be written as it is (CP 10); whatever turns the
 *             object file into NRF maps "ndlib_X" back to "#X".
 */
#include "emit.h"
#include "jumps.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEMP_SLOTS 256              /* words of temporaries one routine may have */
#define NEST_MAX   64               /* routines declared inside one routine */

/* While the body of a routine is written, a temporary of the frame is written with an
 * offset from this number up; the true offsets are put in when the body is done
 * (frame_rewrite, "THE WORDS OF THE FRAME THE FRONT END MADE"). No frame is this big. */
#define TEMP_VIRTUAL 0x40000000
/* The temporaries of a routine declared inside the routine are a pool of their own
 * (frame_plan, "THE TEMPORARIES OF A ROUTINE DECLARED INSIDE A ROUTINE"): those of the
 * n-th such routine are written from TEMP_VIRTUAL + (n + 1) * TEMP_REGION up. */
#define TEMP_REGION  0x00400000

struct regmem;                      /* the register memory: regs.inc */

typedef struct {
    char   *text;
    size_t  len, cap;
    long    pos;                    /* instructions written so far: the "stamp" of the
                                       register memory is taken from it (regs.inc) */
    struct regmem *rm;
    unsigned char slot[TEMP_SLOTS]; /* per temporary of the frame, in the order they
                                       were made: 1 while in use (2: a descriptor
                                       temporary, regs.inc desc_take; 3: one that is never
                                       given back - hidden_take below, and the value of a
                                       fill, regs.inc val_fill) */
    unsigned char slot_size[TEMP_SLOTS];    /* its bytes: 1, 2, 4 for a value, 8 for the
                                       string descriptor of a fill, 12 for an array
                                       descriptor (temp_new) */
    uint32_t slot_at[TEMP_SLOTS];   /* where it lies: bytes from real_base (temp_new) */
    uint32_t temp_top;              /* the frame counter: bytes from real_base to the
                                       first byte behind every temporary made so far */
    uint32_t real_base;             /* where the temporaries of this frame really start:
                                       temp_base is TEMP_VIRTUAL while a body is written */
    int    *hid_slot;               /* per entry of rt->hidden, in list order: the
                                       temporary word it was given; -1: it will get one
                                       at its statement; -2: it stays where the front end
                                       put it (frame_plan) */
    int    *hid_region;             /* per entry: -1 a word of the body, else the number
                                       of the routine declared inside the routine whose
                                       statements use it (frame_plan) */
    uint32_t *hid_real;             /* per entry that was given a temporary: its true
                                       offset in the frame (hidden_take) */
    /* The routines declared inside the routine being written, in the order declared
     * (frame_plan): the slot of the return address, where the front end's frame of each
     * ends below the words of the list (fe_base) and with them (fe_end), where its
     * temporaries really start, and by how many bytes its temporaries move everything
     * the front end placed behind it. */
    int      nregions;
    uint32_t reg_slot[NEST_MAX], reg_fe_base[NEST_MAX], reg_fe_end[NEST_MAX];
    uint32_t reg_real[NEST_MAX];
    long     reg_delta[NEST_MAX];
    long     shift_so_far;          /* the sum of reg_delta of the routines written */
    uint32_t body_top;              /* where the front end's frame ends below the words
                                       of the list that belong to the body */
    int     sub_depth;              /* local subroutines open at this point of the body */
    unsigned char sub_kind[64];     /* per open local subroutine: 0 a routine inside a
                                       routine (or one this file is not told about), 1 a
                                       handler, 2 the body of a FOR over a list */
    int     handler_depth;          /* sub_depth inside the handler being written, or 0 */
    int     handler_high;           /* the first word above every temporary the handler
                                       being written has taken for a part result */
    char   *raw;                    /* the body of the routine as it was written, while
                                       frame_rewrite makes the final text of it; kept here
                                       so that the way out after a limit gives it back */
    const ir_unit *unit;
    int     module;                 /* number of the module in the file, from 0 */
    char    dp[16], pp[16];         /* what the names of data-elements and routines of
                                       this module start with: d_ and p_, d2_ and p2_ ...
                                       Room for the longest number an int prints as (11
                                       characters with its sign), the letter, the
                                       underline and the closing zero: with 12 bytes GCC
                                       16 said, rightly, that the text could be cut. */
    size_t  string_base;            /* number of the first s_n of this module */
    const ir_routine *rt;           /* the routine being written */
    int     label_base;             /* number of the first Ln of this routine */
    int     own_labels;             /* Mn made so far */
    uint32_t temp_base;             /* where the temporaries of this frame start */
    int     temps, max_temps;       /* max_temps: temporaries made so far in the frame
                                       of the routine (entries of slot[]) */
    int     temp_floor;             /* the first temporary this stretch of code may use:
                                       a local subroutine and the code that calls it run
                                       in the same frame and must not share any */
    int     descriptors;            /* vd_n made so far */
    char   *late;                   /* data that is written after the data-elements of the
                                       module: the literals and descriptors of the code */
    size_t  late_len, late_cap;
    unsigned sync;                  /* N18: the number of the next pair of order marks
                                       (emit_unit, "THE ORDER MARKS") */
    char   *head;                   /* the text written before the routine whose body is
                                       being made: emit_unit sets it aside here (not in a
                                       local) so that the way out after a limit of the back
                                       end (limit_hit, nd500_emit) can give it back. NULL
                                       when no body is being made. Found as a leak of the
                                       unit case be_nd500.limits. */
    char   *pend_text;              /* the characters of the statement being written */
    size_t  pend_text_len, pend_text_cap;
    char   *pend_desc;              /* its descriptors */
    size_t  pend_desc_len, pend_desc_cap;
    unsigned char *text_done;       /* per string literal of the module: 1 when its
                                       characters have been written */
    unsigned char *const_done;      /* per data-element of the module: 1 when the bytes of
                                       a constant without a name have been written
                                       (pool_const) */
    /* The routines declared inside the routine being written (emit_unit, "A ROUTINE
     * INSIDE A ROUTINE LIES IN FRONT OF THE ENTRY OF THE ROUTINE AROUND IT"): where the
     * text of each starts and ends in the body, in bytes of em->text. */
    size_t  nest_from[NEST_MAX], nest_to[NEST_MAX];
    int     nests;                  /* entries of the two tables that are in use */
    const ir_stmt *nest_skip;       /* the label the front end's jump around such a routine
                                       goes to: neither the jump nor the label is written */
    const ir_stmt *prev;            /* the statement written before the present one, or
                                       NULL at the start of a routine */
    char   *pre;                    /* the text of those routines while emit_unit puts it
                                       in front of the entry; kept here so that the way
                                       out after a limit gives it back */
} emitter;

/*
 * A LIMIT OF THE BACK END ITSELF ENDS THE COMPILE, NOT THE PROCESS
 *
 * Rule: when a table of this back end is full - temporaries of one routine, registers,
 *   indexed operands of one statement, CASE statements inside each other - or the memory
 *   is used up, the compile of the file ends there: one message that names the limit and
 *   the source line, no text is given back, and the driver ends with a non-zero status.
 * Why: these five places printed a message and called abort(), which ends the PROCESS
 *   with a signal (exit 134). A compiler that is linked into another program (the unit
 *   tests, the language server) must never do that (BUGS.md C14).
 * How: nd500_emit sets the way back (setjmp) before it starts; limit_hit goes there.
 *   Nothing else is done on the way: the buffers of the emitter are given back by
 *   nd500_emit.
 * Evidence: tests/unit/test_be_nd500.c, "limits" - one case per limit.
 * Limit: no probe and no corpus program reaches any of them. The numbers can be set
 *   lower for the tests (nd500_emit_test_limits); nothing else may call that.
 */
static jmp_buf  limit_way_back;
static int      limit_armed;
static uint32_t limit_line;             /* the source line of the statement being written */
static int      limit_temp_words = TEMP_SLOTS;
static int      limit_indexed = 64;
static int      limit_case_depth = 64;
static int      limit_registers = 4;
static long     limit_allocs = -1;      /* tests: this many more buffer growths work */

static char     limit_text[200];        /* the message of the last limit that was hit */

static void limit_hit(const char *what)
{
    if (limit_line)
        snprintf(limit_text, sizeof limit_text, "nd500 back end: %s (source line %lu)", what,
                 (unsigned long)limit_line);
    else
        snprintf(limit_text, sizeof limit_text, "nd500 back end: %s", what);
    fprintf(stderr, "%s\n", limit_text);
    if (limit_armed)
        longjmp(limit_way_back, 1);
    exit(1);                            /* never reached from nd500_emit */
}

const char *nd500_emit_last_limit(void)
{
    return limit_text;
}

void nd500_emit_test_limits(int temp_words, int indexed, int case_depth, int registers,
                            long allocs)
{
    limit_temp_words = temp_words > 0 && temp_words <= TEMP_SLOTS ? temp_words : TEMP_SLOTS;
    limit_indexed = indexed > 0 && indexed <= 64 ? indexed : 64;
    limit_case_depth = case_depth > 0 && case_depth <= 64 ? case_depth : 64;
    limit_registers = registers >= 0 && registers <= 4 ? registers : 4;
    limit_allocs = allocs;
}

static void grow(char **buf, size_t *len, size_t *cap, const char *s, size_t n)
{
    if (*len + n + 1 > *cap) {
        char *more = NULL;
        if (limit_allocs != 0)
            more = realloc(*buf, (*len + n + 1) * 2);
        if (limit_allocs > 0)
            limit_allocs--;
        if (!more)
            limit_hit("out of memory");         /* *buf is still the caller's to free */
        *buf = more;
        *cap = (*len + n + 1) * 2;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = 0;
}

static void out(emitter *em, const char *fmt, ...)
{
    char line[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    grow(&em->text, &em->len, &em->cap, line, (size_t)n);
    /* an instruction (eight blanks, then no directive) moves the position on */
    if (n > 8 && line[0] == ' ' && line[7] == ' ' && line[8] != '.' && line[8] != ' ')
        em->pos++;
}

/* A descriptor of the statement being written (see the head of the file). */
static void pool_desc(emitter *em, const char *fmt, ...)
{
    char line[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    grow(&em->pend_desc, &em->pend_desc_len, &em->pend_desc_cap, line, (size_t)n);
}

/* The characters of string literal `index` of the module, labelled s_n: written once,
 * into the run of characters of the statement being written. */
static void pool_text(emitter *em, long index)
{
    const ir_string *st = &em->unit->strings[index];
    char line[64];
    uint32_t i;
    int n;

    if (em->text_done[index])
        return;
    em->text_done[index] = 1;
    n = snprintf(line, sizeof line, "s_%lu:\n", (unsigned long)(em->string_base + (size_t)index));
    grow(&em->pend_text, &em->pend_text_len, &em->pend_text_cap, line, (size_t)n);
    for (i = 0; i < st->len; i++) {
        n = snprintf(line, sizeof line, "%s%u%s",
                     i % 12 == 0 ? "        .byte " : ", ", (unsigned)(unsigned char)st->text[i],
                     i % 12 == 11 || i + 1 == st->len ? "\n" : "");
        grow(&em->pend_text, &em->pend_text_len, &em->pend_text_cap, line, (size_t)n);
    }
}

/*
 * WHERE THE LITERALS AND DESCRIPTORS OF THE CODE GO
 *
 * Rule: at the end of every statement its string characters are written in one run, then
 *   zero bytes up to a multiple of four, then its descriptors in the order the code uses
 *   them; all of it lies behind the data-elements of the module.
 * Why: PLANC-500 G does so. This emitter used to write every literal with its descriptor
 *   in the order the literals stand in the source and all other descriptors at the very
 *   end of the file, and it padded with ".align 4", which in nd500-as is SIXTEEN bytes:
 *   80 of 129 probes had their first difference from the real bytes in the data area, and
 *   the data of the chat server was hundreds of bytes too long.
 * Evidence: CP 1.4 (probe GEN03 lines 16-19: text, pad, string descriptor, target
 *   descriptor; "A3xyz" as one run with two descriptors behind it); after the change the
 *   data area of CHATSV has the real length, 17 040 bytes
 *   (docs/be-nd500/byte-differences.md section 7).
 * Limit: "statement" here is a statement of the intermediate form. PLANC-500 G itself
 *   keeps ONE list of literals per routine, in the order the code uses them, and writes
 *   it out at the end of the routine (probe SC02: every reference is corrected
 *   afterwards); written statement by statement here, the same bytes come out in the
 *   same order. Since round four also the same: constants without a name (pool_const),
 *   the table of a CASE (regs.inc, IRS_CASE) and data-elements declared behind a routine
 *   (emit_data). The probes that were sorted under "the order in routines with handlers,
 *   text in the frame and array pointers" differ because the CODE keeps a descriptor in
 *   the data where the real compiler builds it by instructions - BUGS.md C10. A
 *   descriptor, a set constant and a table start on a multiple of four (SC02: three
 *   zero bytes in front of a set constant at 2275B); a text starts where the counter
 *   stands.
 *
 * The data area of a module starts on a multiple of four when it is
 * loaded (the loader moves the data address up before each module), so a multiple of four in
 * the object is one in the area. In nd500-as ".align n" moves up to a multiple of 2**n
 * (measured: a byte, ".align 2", a byte gives 01 00 00 00 02; ".align 4" puts fifteen
 * zero bytes between the two), so four is ".align 2". */
static void pool_flush(emitter *em)
{
    if (!em->pend_text_len && !em->pend_desc_len)
        return;
    if (em->pend_text_len)
        grow(&em->late, &em->late_len, &em->late_cap, em->pend_text, em->pend_text_len);
    grow(&em->late, &em->late_len, &em->late_cap, "        .align 2\n", 17);
    if (em->pend_desc_len)
        grow(&em->late, &em->late_len, &em->late_cap, em->pend_desc, em->pend_desc_len);
    em->pend_text_len = em->pend_desc_len = 0;
}

/* The 12-byte array descriptor of string literal `index`: the address of its first
 * character, 0, the length less 1 (CP 1.5). Returns the number n of its label vd_n. */
static int string_descriptor(emitter *em, long index)
{
    int n = em->descriptors++;
    pool_text(em, index);
    pool_desc(em, "vd_%d:   .long s_%lu, 0, %ld\n", n,
              (unsigned long)(em->string_base + (size_t)index),
              (long)em->unit->strings[index].len - 1);
    return n;
}

/*
 * A CONSTANT WITHOUT A NAME LIES AMONG THE LITERALS OF ITS ROUTINE
 *
 * Rule: the bytes of a set constant written in a statement ("nset (1, 2) =: s") are put
 *   into the data area where the code first names the constant: on a multiple of four,
 *   behind the literals of the statements before it and in front of those after it. Each
 *   time the source writes the constant it gets bytes of its own.
 * Why: PLANC-500 G keeps ONE list of literals per routine - texts, descriptors and such
 *   constants in the order the code uses them - and writes the list out at the end of
 *   the routine (every reference is corrected afterwards, FMO + ADI in the listing). This
 *   emitter had the constants in front of all literals, among the data-elements.
 * Evidence: tests/oracle/be SC01 - in routine q the word 14000000000B of "nset (1, 2)"
 *   lies at 3150B in front of the text 'I4' of the next statement, the same constant
 *   written again is a second word at 3174B, the eight bytes of "bset (3, 35)" follow at
 *   3200B, then 'I5', then the word of "nset (4)". SC02 - the data-elements end at 2275B,
 *   three zero bytes, the constant at 2300B (a multiple of four); and "IF 3 IN nset (1, 3)
 *   THEN OUTPUT(1,'I5',n)" has its constant in front of the text 'I5'. DCL38 line 15,
 *   BE21, BE22 line 39.
 * Limit: the order INSIDE one statement that has both a text and a set constant is not
 *   measured; here the constant comes behind the statement's texts, with its
 *   descriptors. The label is the data-element name the intermediate form gave it
 *   (d_0Cn; no name of the source starts with a digit).
 */
static void pool_const(emitter *em, const ir_var *v)
{
    size_t index = (size_t)(v - em->unit->vars);
    uint32_t i;

    if (em->const_done[index])
        return;
    em->const_done[index] = 1;
    pool_desc(em, "%s%s:\n", em->dp, v->name);
    for (i = 0; i < v->size; i++)
        pool_desc(em, "%s%u%s", i % 12 == 0 ? "        .byte " : ", ",
                  (unsigned)(v->init ? v->init[i] : 0),
                  i % 12 == 11 || i + 1 == v->size ? "\n" : "");
}

/* ---- sizes -------------------------------------------------------------------------- */

/* The data type letter of an instruction: BY, H, W (CP 4.4). */
static const char *ty(int size) { return size == 1 ? "by" : size == 2 ? "h" : "w"; }

/* Register 1 in a size: BY1, H1, W1 - the low part of the same register (CP 4.4). */
static const char *r1(int size) { return size == 1 ? "by1" : size == 2 ? "h1" : "w1"; }

/* ---- operands ----------------------------------------------------------------------- */

/* Can the expression stand in an instruction as it is: a constant, or storage at a place
 * that needs no register (CP 0 "operand bytes": constant, absolute, local)? */
static int is_direct(const ir_expr *e)
{
    return e && (e->kind == IRX_CONST || e->kind == IRX_VAR || e->kind == IRX_LOCAL);
}

/* ... and can it be the operand of an instruction of this size? Storage must have exactly
 * the size: the machine is big-endian, the low part of a wider data-element does not lie
 * at its address. */
static int is_operand(const ir_expr *e, int size)
{
    return e && (e->kind == IRX_CONST ||
                 ((e->kind == IRX_VAR || e->kind == IRX_LOCAL) && e->size == size));
}

/*
 * THE NAME OTHER MODULES AND THE LOADER SEE
 *
 * Rule: an exported or imported data-element or routine is written into the object under
 *   the first TEN characters of its name; one declared with ALIAS 'text' under that text,
 *   in full.
 * Why: PLANC-500 G does so (only ten characters of an identifier count for it at all:
 *   docs/measurements/lexer-2026-10-11.md, "Only 10 characters count"). This emitter used
 *   to write the whole name and no ALIAS, so a link against a library made by the real
 *   compiler left references open: BLANKSCREEN is BLANKSCREE there
 *   (docs/be-nd500/vtm-library-search.md).
 * Evidence: probe tests/oracle/be/BE43, the real object tests/bytes/golden/BE43.NRF:
 *   DDF LONGDATANA for longdatanam1, DEF and REF LONGROUTIN for longroutine1, DEF and REF
 *   ALIASNAME_OF_17CH for "aliasedone ALIAS 'ALIASNAME_OF_17CH'" (17 characters, not cut).
 * Limit: the manual lets an ALIAS be up to 29 characters (RM 14721); longer ones were not
 *   measured and are cut at 29 here, as the manual says. An ALIAS is written as it stands
 *   in the source (no change of case - not measured with lower case). An ALIAS that
 *   starts with '#' is written "ndlib_..." because nd500-as reads '#' as a comment; ndlink
 *   turns it back (link.h, ndl_load_aout). EXPORT ... ALIAS is still refused by the
 *   lowering. Names inside the module (d_NAME, p_NAME) keep every character: they never
 *   leave the object. Do not cut those, two names that differ after the tenth character
 *   are a warning in the real compiler, not one data-element.
 */
#define LINK_NAME_CHARS  10     /* probe BE43 */
#define LINK_ALIAS_CHARS 29     /* RM 14721 */

static const char *link_name(const char *name, const char *alias, char *buf, size_t cap)
{
    if (alias && alias[0] == '#')
        snprintf(buf, cap, "ndlib_%.*s", LINK_ALIAS_CHARS - 1, alias + 1);
    else if (alias && alias[0])
        snprintf(buf, cap, "%.*s", LINK_ALIAS_CHARS, alias);
    else
        snprintf(buf, cap, "%.*s", LINK_NAME_CHARS, name);
    return buf;
}

/* The assembler name of a data-element: an imported one is the name its module exports
 * it under (CP 1.6; link_name()); the module's own have the module's prefix.
 * The comment audit of 2026-10-12 wrote for this place "NOT DONE: PLANC-500 G cuts an
 * external name at 10 characters (BLANKSCREE for BlankScreen), here the name is written
 * as long as the source has it". That is done since: link_name() cuts an imported or
 * exported name to ten characters, here, in routine_name() and in the .globl lines of
 * emit_unit and emit_data (probe BE43). is_exported() in src/fe/lower.c compares by 10
 * as well. What is still open about names in the finished domain is the link
 * information, which ndlink does not write (BUGS.md N14). */
static void pool_const(emitter *em, const ir_var *v);

/*
 * A USE OF AN EXPORTED OR IMPORTED NAME IS A REFERENCE BY NAME (BUGS.md N18)
 *
 * Rule: every use of a data-element that is imported OR exported is written as
 *   "nddrf_" + its link name, every use of such a routine as "ndref_" + its link name
 *   (routine_name below) - also a use of the module's own exported name. The definition
 *   keeps the plain name (.globl NAME / NAME:).
 * Why: PLANC-500 G writes every such use as a reference by name in its object (a DRF
 *   group for data, a REF group for code), the module's own exported names and a forward
 *   call of a routine declared with "?" too. nd500-as fills in a reference to a name the
 *   object defines itself, so the linker never saw it; the real linker's table (the link
 *   information of the domain) has a bit and an order that follow from those references.
 *   src/ndlink takes a symbol with one of the two prefixes for a reference to the name
 *   behind it.
 * Evidence: docs/ndlink/link-information-format.md; the linker worker's probes LK01 to
 *   LK03 (measured there, not by the author of this file).
 * Limit: the names "nddrf_", "ndref_" and "planc_sync" (the order marks in emit_unit) are
 *   a contract with src/ndlink: a change on one side needs the other. The bytes of the
 *   code and the data are the same as with the plain name.
 */
static const char *var_name(emitter *em, const ir_var *v, char *buf, size_t cap)
{
    if (v->external || v->exported) {   /* N18: used by its link name, as a DRF */
        char ln[64];
        snprintf(buf, cap, "nddrf_%s", link_name(v->name, v->alias, ln, sizeof ln));
        return buf;
    }
    if (v->nameless)                    /* its bytes go where the code first names it */
        pool_const(em, v);
    snprintf(buf, cap, "%s%s", em->dp, v->name);
    return buf;
}

static const char *routine_name(emitter *em, const ir_routine *r, char *buf, size_t cap)
{
    if (r->external || r->exported) {   /* N18: used by its link name, as a REF (the
                                           rule stands at var_name above) */
        char ln[64];
        snprintf(buf, cap, "ndref_%s", link_name(r->name, r->alias, ln, sizeof ln));
        return buf;
    }
    snprintf(buf, cap, "%s%s", em->pp, r->name);
    return buf;
}

static emitter *sym_em;         /* the emitter sym_text writes names for */

static void sym_text(const ir_expr *e, char *buf, size_t cap)
{
    char name[96];
    var_name(sym_em, e->var, name, sizeof name);
    if (e->value > 0)
        snprintf(buf, cap, "%s+%ld", name, (long)e->value);
    else if (e->value < 0)
        snprintf(buf, cap, "%s-%ld", name, -(long)e->value);
    else
        snprintf(buf, cap, "%s", name);
}

/* The text of a constant or of directly addressed storage as an operand. A BY instruction
 * may only have a short or a byte constant and an H instruction no word constant (ND5
 * 3672-3690, table 13). The assembler sees to that: it writes the constant in the data
 * type of the instruction - checked: "by comp2 a,$150" gives 2D .. CD 96, the bytes of the
 * real compiler's BY COMP2 u1,226B (probe BE06), "h comp2 a,$40000" gives .. CE 9C 40. */
static const char *operand(const ir_expr *e, char *buf, size_t cap)
{
    if (e->kind == IRX_CONST)
        snprintf(buf, cap, "$%ld", (long)e->value);
    else if (e->kind == IRX_VAR)
        sym_text(e, buf, cap);
    else
        snprintf(buf, cap, "b.%ld", (long)e->value);
    return buf;
}

/* The temporaries of the old expression code are a stack: push_temp takes the word above
 * every word in use, pop_temp gives the highest one back. The words are shared with the
 * part results the register memory saves (regs.inc, temp_take), which take the lowest free
 * word and are given back in any order - so "in use" is kept per word. Words that
 * push_temp hands out one after the other lie one after the other (build_sub_array and
 * text_descriptor rely on that). */
/* n words in a row for the old code's stack: above every word the stack has in use
 * (marked 1), at the first place where n words are free. A word that belongs to a
 * descriptor temporary (2) or to a word that is never given back (3) is not part of the
 * stack: it is stepped over, it does not push the stack up. (Until round six the stack
 * went above those too, so one descriptor early in a routine moved every later
 * temporary of the old code up for good; PLANC-500 G takes the lowest free word - the
 * unit case be_nd500.monitor_call: W MOVE 0B,B.24B:S behind a statement with a
 * descriptor.) */
/*
 * A NEW TEMPORARY LIES AT THE FRAME COUNTER, IN ITS TRUE SIZE
 *
 * Rule: a new temporary of the frame starts where the frame counter stands, moved up to
 *   the alignment of its size - 1 for one byte, 2 for two, 4 for everything bigger - and
 *   the counter then stands behind it. The counter starts where the locals end, to the
 *   byte. The stack demand of the routine is the counter at the end, moved up to a
 *   multiple of four.
 * Why: PLANC-500 G places a new temporary with the routine that places every local
 *   (0800B6D1 calls 08009570 at 0800B787): the counter 08008E48 is moved up by what
 *   0800CE90 answers - the size of the type, made 4 when it is more than 2, less the
 *   counter's remainder by it (0800CEF8-0800CF21) - the place is written into the
 *   symbol (08009600) and the counter moved on by the size (0800B790). Until round
 *   seven every temporary was a whole word here, on a multiple of four.
 * Evidence: tests/oracle/be TS01 - "bbw" (a byte at B.40B, the string descriptor of the
 *   fill at B.44B, the next byte at B.54B, a word at B.60B, a byte at B.64B; ENTS 70B),
 *   "hhww" (a halfword at B.30B, a halfword at B.44B and a byte right behind it at
 *   B.46B, words at B.50B and B.54B; ENTS 60B), "halves" (a halfword part result that
 *   waits over a call: H1 =: B.44B, behind it the word B.50B); TS02 - "twosel" (two
 *   selector bytes at B.40B and B.41B, then a word at B.44B), "bytloc" (a selector byte
 *   at B.45B right behind the BYTE local at B.44B); TS03 "regs" (a byte at B.36B behind
 *   the two bytes of a local BYTES at B.34B); BE33.
 * Limit: the order of the entries of slot[] is the order the temporaries were made in,
 *   which is the order of their places. A local the source declares behind a statement
 *   that made a temporary would lie behind that temporary in PLANC-500 G; the front end
 *   places every local first (not measured whether the source can do that at all).
 * Returns the number of the entry.
 */
static int temp_new(emitter *em, int size, int state)
{
    uint32_t align = size > 2 ? 4u : (uint32_t)size, at;
    int i = em->max_temps;
    if (i >= limit_temp_words || i >= TEMP_SLOTS)
        limit_hit("more words of temporaries in one routine than the back end has "
                  "room for");
    at = (em->real_base + em->temp_top + align - 1u) / align * align - em->real_base;
    em->slot[i] = (unsigned char)state;
    em->slot_size[i] = (unsigned char)size;
    em->slot_at[i] = at;
    em->temp_top = at + (uint32_t)size;
    em->max_temps = i + 1;
    if (em->handler_depth && i + 1 > em->handler_high)
        em->handler_high = i + 1;
    return i;
}

/* The entry of the temporary that is written B.at while the body is made. */
static int temp_index(emitter *em, int at)
{
    int i;
    for (i = 0; i < em->max_temps; i++)
        if ((int)em->temp_base + (int)em->slot_at[i] == at)
            return i;
    limit_hit("a temporary of the frame is given back that was never made");
    return 0;
}

static int push_temps(emitter *em, int n)
{
    int i, k, top = em->temp_floor;
    for (i = em->temp_floor; i < em->max_temps; i++)
        if (em->slot[i] == 1)
            top = i + 1;
    /* n words that are free and lie one behind the other: entries that were made, or
     * new ones behind the last entry when the counter stands right behind it */
    for (;; top++) {
        for (k = 0; k < n; k++) {
            if (top + k >= em->max_temps) {
                if (k > 0 && (em->real_base + em->temp_top + 3u) / 4u * 4u - em->real_base !=
                                 em->slot_at[top + k - 1] + 4u)
                    k = -1;             /* new words would not follow the free ones */
                break;                  /* the rest is made new */
            }
            if (em->slot[top + k] || em->slot_size[top + k] != 4 ||
                (k > 0 && em->slot_at[top + k] != em->slot_at[top + k - 1] + 4u)) {
                k = -1;
                break;
            }
        }
        if (k >= 0)
            break;
    }
    for (k = 0; k < n; k++) {
        if (top + k >= em->max_temps)
            temp_new(em, 4, 1);         /* the old code's temporaries are words */
        em->slot[top + k] = 1;
    }
    if (em->handler_depth && top + n > em->handler_high)
        em->handler_high = top + n;
    return (int)em->temp_base + (int)em->slot_at[top];
}

static int push_temp(emitter *em)
{
    return push_temps(em, 1);
}

static void pop_temp(emitter *em)
{
    int i;
    for (i = em->max_temps - 1; i >= em->temp_floor; i--)
        if (em->slot[i] == 1) {         /* (2: a descriptor temporary, regs.inc desc_take) */
            em->slot[i] = 0;
            return;
        }
}

static int own_label(emitter *em) { return em->own_labels++; }

/*
 * STORING A CONSTANT OR A DATA-ELEMENT WITHOUT A REGISTER
 *
 * Rule: a value that can stand in an instruction as it is (a constant, or a data-element of
 *   exactly the size of the place) goes into a place with ONE instruction and no register:
 *       0      X STZ place        4A (W), 49 (H), 48 (BY)
 *       1      X SET1 place       4D (W), FC 88 (H), FC 87 (BY)
 *       else   X MOVE value,place 1A (W), FC 14 (H), 19 (BY)
 * Why: that is what PLANC-500 G writes. This emitter used to load register 1 and store it
 *   (W1 := 3; W1 =: g), which is correct and two bytes longer, and it was the first
 *   difference from the real bytes in 73 of the 129 probes of tests/bytes.
 * Evidence: CP 4.1 (probe GEN10 lines 6-26: STZ, SET1 and MOVE with every constant size),
 *   CP 4.6 (GEN30 line 10: "a =: d" is W MOVE a,d), CP 1.4 (GEN03 line 18: the device 1 of
 *   OUTPUT is W SET1 R.24B:S), CP 3.1 (a constant parameter is W MOVE 7B,R.24B:S).
 * Limit: only where the value is not needed afterwards - the caller decides that; a store
 *   used as a value (RM 6146) still goes through register 1. When the real compiler
 *   remembers that a register already holds the value it stores the register instead
 *   (CP 4.6 line 8); that is the register memory, BUGS.md C8, and not done here. Do not
 *   use this for a constant that does not fit the place: the assembler writes a constant
 *   in the data type of the instruction and would cut it.
 */
static void move_to(emitter *em, int size, const ir_expr *value, const char *place)
{
    char src[96];
    if (value->kind == IRX_CONST && value->value == 0)
        out(em, "        %s stz %s\n", ty(size), place);
    else if (value->kind == IRX_CONST && value->value == 1)
        out(em, "        %s set1 %s\n", ty(size), place);
    else
        out(em, "        %s move %s,%s\n", ty(size), operand(value, src, sizeof src), place);
}

static void gen(emitter *em, const ir_expr *e);

/* A place that needs a register - an array element (index in register 2, CP 7.1) or
 * storage reached through an address (the address in R, CP 3.4) - is used in two steps,
 * because the value that goes into it or the other operand is worked out in between:
 *   place_prepare  works out the index or the address if that needs code of its own and
 *                  keeps it in a temporary (returns its offset, or -1)
 *   place_operand  loads register 2 or R and gives the operand text
 * place_release gives the temporary back. */
static int place_prepare(emitter *em, const ir_expr *p)
{
    const ir_expr *inner = p->kind == IRX_ELEM || p->kind == IRX_BIT ? p->b
                           : p->kind == IRX_AT ? p->a : NULL;
    int t;
    if (!inner || is_operand(inner, 4))
        return -1;
    gen(em, inner);
    t = push_temp(em);
    out(em, "        w1 =: b.%d\n", t);
    return t;
}

static const char *place_operand(emitter *em, const ir_expr *p, int t, char *buf, size_t cap)
{
    char tmp[80];
    if (p->kind == IRX_ELEM || p->kind == IRX_BIT) {    /* a bit: set(Wn), CP 9.2 */
        if (t >= 0)
            out(em, "        w2 := b.%d\n", t);
        else
            out(em, "        w2 := %s\n", operand(p->b, tmp, sizeof tmp));
        if (p->a->kind == IRX_VAR) {                     /* absolute, post-indexed */
            sym_text(p->a, tmp, sizeof tmp);
            snprintf(buf, cap, "%s(r2)", tmp);
        } else if (p->a->kind == IRX_LOCAL)              /* local, post-indexed */
            snprintf(buf, cap, "b.%ld(r2)", (long)p->a->value);
        else if (!p->a->var)                             /* local indirect, post-indexed */
            snprintf(buf, cap, "ind(b.%ld)(r2)", (long)p->a->value);
        else {
            /* through an array pointer in the data of the module: its first word is
             * copied into the frame and the element is reached through that copy (CP 7.4
             * line 22: W MOVE ap,B.24B:S; W1 := IND(B.24B)(W2)). The copy is only needed
             * by the one instruction that follows, so its temporary is given back at
             * once; it lies above every temporary that is in use. */
            int d = push_temp(em);
            pop_temp(em);
            sym_text(p->a, tmp, sizeof tmp);
            out(em, "        w move %s,b.%d\n", tmp, d);
            snprintf(buf, cap, "ind(b.%d)(r2)", d);
        }
        return buf;
    }
    if (p->kind == IRX_AT) {
        if (t >= 0)
            out(em, "        r := b.%d\n", t);
        else
            out(em, "        r := %s\n", operand(p->a, tmp, sizeof tmp));
        snprintf(buf, cap, "r.%ld", (long)p->value);
        return buf;
    }
    return operand(p, buf, cap);
}

static void place_release(emitter *em, int t)
{
    if (t >= 0)
        pop_temp(em);
}

/* ---- conditions --------------------------------------------------------------------- */

/* The jump that is taken when "a cmp b" holds, after a compare of a with b. Measured:
 * IF a < b skips with IF >=, IF a > b with IF <=, IF g = 1 with IF >< (CP 5, CP 6.1);
 * the unsigned ones for enumerations are IF >> and IF <<= (CP 7.5, CP 6.3). */
static const char *jump_if(ir_cmp c, int no_sign)
{
    switch (c) {
    case IRC_EQ: return "=";
    case IRC_NE: return "><";
    case IRC_GT: return no_sign ? ">>" : ">";
    case IRC_LT: return no_sign ? "<<" : "<";
    case IRC_GE: return no_sign ? ">>=" : ">=";
    default:     return no_sign ? "<<=" : "<=";
    }
}

static ir_cmp opposite(ir_cmp c)
{
    switch (c) {
    case IRC_EQ: return IRC_NE;
    case IRC_NE: return IRC_EQ;
    case IRC_GT: return IRC_LE;
    case IRC_LT: return IRC_GE;
    case IRC_GE: return IRC_LT;
    default:     return IRC_GT;
    }
}

/* Jumps to `target` (an assembler label) if the BOOLEAN e is `when`. A relation is a
 * compare and a jump; AND and OR between BOOLEANs stop as soon as the answer is known,
 * NOT turns the jump round (CP 5, lines 26-31); any other BOOLEAN is tested against 0. */
static void gen_jump(emitter *em, const ir_expr *e, const char *target, int when)
{
    char a[80], b[80], skip[24];

    if (!e)
        return;
    switch (e->kind) {
    case IRX_CONST:
        if ((e->value != 0) == (when != 0))
            out(em, "        go %s\n", target);
        return;
    case IRX_BNOT:
        gen_jump(em, e->a, target, !when);
        return;
    case IRX_AND:
    case IRX_OR:
        if (!e->is_bool)
            break;
        /* AND jumps away on the first part that is FALSE, OR on the first that is TRUE */
        if ((e->kind == IRX_AND) == !when) {
            gen_jump(em, e->a, target, when);
            gen_jump(em, e->b, target, when);
        } else {
            snprintf(skip, sizeof skip, "M%d", own_label(em));
            gen_jump(em, e->a, skip, !when);
            gen_jump(em, e->b, target, when);
            out(em, "%s:\n", skip);
        }
        return;
    case IRX_BIT: {
        /* BI TEST set(Wn), IF = GO: the bit is 0, not a member (CP 9.2 lines 13-15) */
        int t = place_prepare(em, e);
        place_operand(em, e, t, a, sizeof a);
        out(em, "        bi test %s\n", a);
        out(em, "        if %s go %s\n", when ? "><" : "=", target);
        place_release(em, t);
        return;
    }
    case IRX_REL: {
        int size = e->a->kind == IRX_CONST ? e->b->size : e->a->size;
        ir_cmp c = when ? e->cmp : opposite(e->cmp);
        int ta = -1, tb = -1;
        /*
         * COMPARING A WORD WITH ZERO
         *
         * Rule: "a = 0" and "a >< 0", a a word data-element at a known place, is
         *   W TEST a (44) and the jump - not W COMP2 a,0B (2E .. 00).
         * Why: PLANC-500 G writes the test, which is one byte shorter; with COMP2 every
         *   byte after the first such IF lay one off.
         * Evidence: CP 4.6 (probe GEN30 line 11: "IF a = 0 THEN" is W TEST a,
         *   IF >< GO); probes BE04 line 5, BE13 line 8, GEN20 line 5 ("IF p = 0 THEN
         *   RETURN ENDIF": W TEST B.24B:S, IF >< GO) in tests/bytes/golden.
         * Limit: only = and ><, only a word, only zero on the right - the other
         *   relations with zero, narrow data-elements and "0 = a" are not measured and
         *   keep COMP2. TEST sets the flags as a compare with zero does (ND5, the TEST
         *   instruction), so the jump that follows is the same one.
         */
        if (size == 4 && (e->cmp == IRC_EQ || e->cmp == IRC_NE) && e->b->kind == IRX_CONST &&
            e->b->value == 0 && (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL) &&
            e->a->size == 4) {
            out(em, "        w test %s\n", operand(e->a, a, sizeof a));
            out(em, "        if %s go %s\n", jump_if(c, e->no_sign), target);
            return;
        }
        if (is_operand(e->a, size) && is_operand(e->b, size)) {
            operand(e->a, a, sizeof a);
            operand(e->b, b, sizeof b);
            out(em, "        %s comp2 %s,%s\n", ty(size), a, b);         /* CP 5 */
        } else if (is_operand(e->b, size)) {
            gen(em, e->a);                               /* register with operand: CP 5 */
            out(em, "        %s comp %s\n", r1(size), operand(e->b, b, sizeof b));
        } else {
            /* left side first, both kept in the frame */
            if (is_operand(e->a, size))
                operand(e->a, a, sizeof a);
            else {
                gen(em, e->a);
                ta = push_temp(em);
                out(em, "        %s =: b.%d\n", r1(size), ta);
                snprintf(a, sizeof a, "b.%d", ta);
            }
            gen(em, e->b);
            tb = push_temp(em);
            out(em, "        %s =: b.%d\n", r1(size), tb);
            snprintf(b, sizeof b, "b.%d", tb);
            out(em, "        %s comp2 %s,%s\n", ty(size), a, b);
            pop_temp(em);
            if (ta >= 0)
                pop_temp(em);
        }
        out(em, "        if %s go %s\n", jump_if(c, e->no_sign), target);
        return;
    }
    default:
        break;
    }
    /* a BOOLEAN value: W TEST and IF = GO / IF >< GO (CP 5, lines 28 and 29) */
    if (is_operand(e, 4))
        out(em, "        w test %s\n", operand(e, a, sizeof a));
    else {
        gen(em, e);
        out(em, "        w test r1\n");
    }
    out(em, "        if %s go %s\n", when ? "><" : "=", target);
}

/* ---- expressions: the value ends up in register 1 ------------------------------------ */

static void load(emitter *em, int size, const char *text)
{
    out(em, "        %s := %s\n", r1(size), text);                       /* CP 4.1, 4.4 */
}

/* The two-operand instructions "Xn op operand" (CP 4.2, 4.4). */
static void gen_binary(emitter *em, const ir_expr *e, const char *op, int commutes)
{
    char buf[80];
    int size = e->size, ta, tb;

    if (is_operand(e->b, size)) {
        gen(em, e->a);
        out(em, "        %s %s %s\n", r1(size), op, operand(e->b, buf, sizeof buf));
    } else if (is_operand(e->a, size)) {
        /* the right side first, into a frame slot, so that register 1 is free for the
         * left (the real compiler also reads a plain left operand last: CP 4.3 line 13) */
        gen(em, e->b);
        tb = push_temp(em);
        out(em, "        %s =: b.%d\n", r1(size), tb);
        gen(em, e->a);
        out(em, "        %s %s b.%d\n", r1(size), op, tb);
        pop_temp(em);
    } else {
        /* both sides need code: the left one first, as written (CP 4.3 line 15) */
        gen(em, e->a);
        ta = push_temp(em);
        out(em, "        %s =: b.%d\n", r1(size), ta);
        gen(em, e->b);
        if (commutes)
            out(em, "        %s %s b.%d\n", r1(size), op, ta);
        else {
            tb = push_temp(em);
            out(em, "        %s =: b.%d\n", r1(size), tb);
            out(em, "        %s := b.%d\n", r1(size), ta);
            out(em, "        %s %s b.%d\n", r1(size), op, tb);
            pop_temp(em);
        }
        pop_temp(em);
    }
}

/* Brings both operands of a three-operand instruction (DIV4, IXI) into operand form:
 * what is not a plain operand is worked out into a temporary. Returns how many
 * temporaries were taken. */
static int two_operands(emitter *em, const ir_expr *e, char *a, char *b, size_t cap)
{
    int size = e->size, taken = 0, t;
    if (is_operand(e->a, size))
        operand(e->a, a, cap);
    else {
        gen(em, e->a);
        t = push_temp(em);
        taken++;
        out(em, "        %s =: b.%d\n", r1(size), t);
        snprintf(a, cap, "b.%d", t);
    }
    if (is_operand(e->b, size))
        operand(e->b, b, cap);
    else {
        gen(em, e->b);
        t = push_temp(em);
        taken++;
        out(em, "        %s =: b.%d\n", r1(size), t);
        snprintf(b, cap, "b.%d", t);
    }
    return taken;
}

/* / and MOD on narrow values that are never negative (probe BE15):
 *     BY2 := a; BY3 := b            narrow loads, the rest of the registers is zero
 *     W3 UDIV W2,W3,W1              a / b -> W1, the remainder -> W3        for /
 *     W1 UDIV W2,W3,W3              the remainder -> W1, a / b -> W3        for MOD
 * (ND5 6395-6430: Wn UDIV a,b,c - the quotient goes to c, the remainder to register n). */
static void gen_unsigned_divide(emitter *em, const ir_expr *e)
{
    char a[96], b[96];
    int n = two_operands(em, e, a, b, sizeof a);
    out(em, "        %s2 := %s\n", ty(e->size), a);
    out(em, "        %s3 := %s\n", ty(e->size), b);
    if (e->kind == IRX_DIV)
        out(em, "        w3 udiv r2,r3,r1\n");
    else
        out(em, "        w1 udiv r2,r3,r3\n");
    while (n-- > 0)
        pop_temp(em);
}

/* A block of storage as the operand of a block move: a data-element of the module, a
 * place in the frame, or a descriptor in either. */
static const char *block_operand(const ir_expr *e, char *buf, size_t cap)
{
    /* "NIL =: ap" is BY BMOVE 0B,ap,14B: the source is the constant 0 (BE20 line 52) */
    if (e->kind == IRX_CONST)
        snprintf(buf, cap, "$%ld", (long)e->value);
    else if (e->var)
        sym_text(e, buf, cap);
    else
        snprintf(buf, cap, "b.%ld", (long)e->value);
    return buf;
}

static void gen_call(emitter *em, const ir_expr *e);
static void gen_mon_call(emitter *em, const ir_expr *e);
static void gen_descriptor(emitter *em, const ir_expr *e, const char *base, uint32_t at);
static void after_call(emitter *em, int handler, uint32_t leave_slot);
static int  desc_take(emitter *em);                         /* regs.inc */
static void desc_free(emitter *em, int at);

static int packed_gen(emitter *em, const ir_expr *e);    /* packed.inc */

static void gen(emitter *em, const ir_expr *e)
{
    char a[96], b[96];
    int t, n;

    if (!e)
        return;
    if (packed_gen(em, e))              /* a place packed by bits: packed.inc */
        return;
    switch (e->kind) {
    case IRX_CONST:
        out(em, "        w1 := $%ld\n", (long)e->value);                 /* CP 4.1 */
        return;
    case IRX_VAR:
    case IRX_LOCAL:
        load(em, e->size, operand(e, a, sizeof a));
        return;
    case IRX_ELEM:
    case IRX_AT:
        t = place_prepare(em, e);
        load(em, e->size, place_operand(em, e, t, a, sizeof a));
        place_release(em, t);
        return;
    case IRX_WIDEN:
        if (e->a->nonneg) {
            /* never negative: the narrow value is used as it is, the rest of the
             * register is zero after the narrow load (CP 4.4 probe GEN31; ND5 2718) */
            gen(em, e->a);
            if (e->a->kind == IRX_STORE && e->a->a->size > e->a->size)
                /* the value of a store is the value stored (RM 6146): what did not
                 * fit into the place is not part of it */
                out(em, "        w1 and $%d\n", e->a->size == 1 ? 255 : 65535);
            return;
        }
        if (is_direct(e->a)) {
            /* from storage: BY WCONV src,W1 / H WCONV / BY HCONV (CP 4.4) */
            out(em, "        %s %sconv %s,r1\n", ty(e->a->size), ty(e->size),
                operand(e->a, a, sizeof a));
            return;
        }
        if (e->a->kind == IRX_ELEM || e->a->kind == IRX_AT) {
            t = place_prepare(em, e->a);
            place_operand(em, e->a, t, a, sizeof a);
            out(em, "        %s %sconv %s,r1\n", ty(e->a->size), ty(e->size), a);
            place_release(em, t);
            return;
        }
        gen(em, e->a);
        out(em, "        %s %sconv r1,r1\n", ty(e->a->size), ty(e->size));
        return;
    case IRX_NARROW:
        /* the low part of register 1 is the value (BE23: W2 := w, BY2 =: b1). A value
         * that is never negative is used as the whole register without a conversion
         * (CP 4.4), so for such a type the rest of the register is cleared. */
        gen(em, e->a);
        if (e->nonneg)
            out(em, "        w1 and $%d\n", e->size == 1 ? 255 : 65535);
        return;
    case IRX_NEG:
        gen(em, e->a);
        out(em, "        %s neg\n", r1(e->size));                        /* CP 4.2 */
        return;
    case IRX_ABS:
        gen(em, e->a);
        out(em, "        %s abs\n", r1(e->size));                        /* CP 4.2 */
        return;
    case IRX_INV:
        gen(em, e->a);
        out(em, "        %s inv\n", r1(e->size));                        /* CP 4.2 */
        return;
    case IRX_BNOT:
        gen(em, e->a);
        out(em, "        bi1 inv\n");                                    /* CP 5 line 18 */
        return;
    case IRX_ADD: gen_binary(em, e, "+", 1); return;
    case IRX_SUB: gen_binary(em, e, "-", 0); return;
    case IRX_MUL: gen_binary(em, e, "*", 1); return;
    case IRX_DIV:
        if (e->no_sign)
            gen_unsigned_divide(em, e);
        else
            gen_binary(em, e, "/", 0);
        return;
    case IRX_AND: gen_binary(em, e, "and", 1); return;
    case IRX_OR:  gen_binary(em, e, "or", 1); return;
    case IRX_XOR: gen_binary(em, e, "xor", 1); return;
    case IRX_MOD:
        if (e->no_sign) {
            gen_unsigned_divide(em, e);
            return;
        }
        /* Xn DIV4 a,b,c: a / b -> c, the remainder -> register n (ND5 6311-6330; CP 4.2
         * line 12). The quotient goes to register 3 and is not used. */
        n = two_operands(em, e, a, b, sizeof a);
        out(em, "        %s div4 %s,%s,r3\n", r1(e->size), a, b);
        while (n-- > 0)
            pop_temp(em);
        return;
    case IRX_POW:
        /* Xn IXI base,exponent - both operands in the instruction (CP 4.2 line 10) */
        n = two_operands(em, e, a, b, sizeof a);
        out(em, "        %s ixi %s,%s\n", r1(e->size), a, b);
        while (n-- > 0)
            pop_temp(em);
        return;
    case IRX_SHIFT: {
        /* X SHA Xn,count, or X SHL Xn,count for a logical shift (no_sign; probe BE37:
         * BY SHL BY2,u2, H SHL H3,BY2). A count that is not a constant goes into
         * register 4 in its own size and is read as a byte (CP 4.2 lines 13-15:
         * W SHA W2,BY4; ND5 5124: "interpreted as a signed byte"). */
        const char *op = e->no_sign ? "shl" : "sha";
        if (e->b->kind == IRX_CONST) {
            gen(em, e->a);
            out(em, "        %s %s r1,$%ld\n", ty(e->size), op, (long)e->b->value);
        } else if (is_operand(e->b, e->b->size)) {
            gen(em, e->a);
            out(em, "        %s4 := %s\n", ty(e->b->size), operand(e->b, b, sizeof b));
            out(em, "        %s %s r1,r4\n", ty(e->size), op);
        } else {
            gen(em, e->b);
            t = push_temp(em);
            out(em, "        w1 =: b.%d\n", t);
            gen(em, e->a);
            out(em, "        w4 := b.%d\n", t);
            out(em, "        %s %s r1,r4\n", ty(e->size), op);
            pop_temp(em);
        }
        return;
    }
    case IRX_BIT:                       /* "member IN set" as a value: CP 9.2 line 13 */
    case IRX_REL: {
        /* a relation as a value: a temporary is set to 0, a jump with the opposite
         * condition skips setting it to 1 (CP 5, lines 7-15) */
        char skip[24];
        t = push_temp(em);
        snprintf(skip, sizeof skip, "M%d", own_label(em));
        out(em, "        w stz b.%d\n", t);
        gen_jump(em, e, skip, 0);
        out(em, "        w set1 b.%d\n", t);
        out(em, "%s:\n", skip);
        out(em, "        w1 := b.%d\n", t);
        pop_temp(em);
        return;
    }
    case IRX_STORE:
        if (e->b->kind == IRX_BIT) {
            /* INSERT / REMOVE: BI SET1 set(Wn) / BI STZ set(Wn) (CP 9.2 lines 23, 24) */
            t = place_prepare(em, e->b);
            place_operand(em, e->b, t, a, sizeof a);
            out(em, "        bi %s %s\n", e->a->value ? "set1" : "stz", a);
            place_release(em, t);
            return;
        }
        t = place_prepare(em, e->b);
        gen(em, e->a);
        place_operand(em, e->b, t, a, sizeof a);
        out(em, "        %s =: %s\n", r1(e->b->size), a);                /* CP 4.1, 4.4 */
        place_release(em, t);
        return;
    case IRX_CHANGE:
        /* X SWAP place,Xn: the place gets the value, the register what the place held
         * (CP 4.2, GEN10) */
        t = place_prepare(em, e->b);
        gen(em, e->a);
        place_operand(em, e->b, t, a, sizeof a);
        out(em, "        %s swap %s,r1\n", ty(e->b->size), a);
        place_release(em, t);
        return;
    case IRX_INCR:
    case IRX_DECR:
        /* X INCR place / X DECR place (CP 4.2 lines 18-19), then the new content */
        t = place_prepare(em, e->b);
        place_operand(em, e->b, t, a, sizeof a);
        out(em, "        %s %s %s\n", ty(e->b->size), e->kind == IRX_INCR ? "incr" : "decr", a);
        load(em, e->b->size, a);
        place_release(em, t);
        return;
    case IRX_CALL:
        gen_call(em, e);
        return;
    case IRX_MON_CALL:
        gen_mon_call(em, e);
        return;
    case IRX_ADDR:
        if (e->a->kind == IRX_VAR) {
            /* the address as a word constant: W1 := address (CP 7.2 line 24) */
            sym_text(e->a, a, sizeof a);
            out(em, "        w1 := $%s\n", a);
        } else if (e->a->kind == IRX_LOCAL)
            out(em, "        w1 laddr b.%ld\n", (long)e->a->value);  /* CP 3.4, GEN35 */
        else {
            /* Xn LADDR operand, in the data type of the place so that an index is
             * scaled as for the place itself (CP 7.1, 7.2; ND5 9416-9432) */
            t = place_prepare(em, e->a);
            place_operand(em, e->a, t, a, sizeof a);
            out(em, "        %s laddr %s\n", r1(e->a->size), a);
            place_release(em, t);
        }
        return;
    case IRX_ADDR_RTN:
        /* the entry address as a word constant (CP 3.5 line 35: W2 := address) */
        out(em, "        w1 := $%s\n", routine_name(em, e->callee, a, sizeof a));
        return;
    case IRX_DISPOSE:
        /* W1 := pointer, CALL #DISPOSE,0B, IF K RET (probe BE19 line 72) */
        gen(em, e->a);
        out(em, "        call ndlib_DISPOSE,$0\n");
        after_call(em, e->handler, e->leave_slot);
        return;
    case IRX_LIST_INSERT:
    case IRX_LIST_APPEND:
    case IRX_LIST_REMOVE:
        /* W2 := address of the list head, W1 := the record pointer, then (probe BE19)
         *   INSERT   IF = GO over; W MOVE W2.0B,W1.link; W1 =: W2.0B
         *            - nothing for NIL; else record.link := head, head := record
         *   APPEND   W3 := link offset; CLRK; CALL #APPD,0B; IF K RET
         *   REMOVE   the same with #REMV
         * The IF K RET (or the handler call) after #APPD and #REMV is written because
         * the real compiler writes it. It can never fire: both routines are entered with
         * ENTD, left with RETD and do not touch K. REMOVE of a record that is not in the
         * list, and APPEND of one that is, END THE PROGRAM with monitor call 0 inside
         * the library (probes BE19, BE41, BE42; the routine's code is at IRX_LIST_REMOVE
         * in src/ir/ir.h and in docs/measurements/backend-2026-10-11.md 1.13). */
        gen(em, e->b);
        t = push_temp(em);
        out(em, "        w1 =: b.%d\n", t);
        gen(em, e->a);
        out(em, "        w2 := b.%d\n", t);
        pop_temp(em);
        if (e->kind == IRX_LIST_INSERT) {
            n = own_label(em);
            out(em, "        w test r1\n");
            out(em, "        if = go M%d\n", n);
            out(em, "        w move r2.0,r1.%ld\n", (long)e->value);
            out(em, "        w1 =: r2.0\n");
            out(em, "M%d:\n", n);
        } else {
            out(em, "        w3 := $%ld\n", (long)e->value);
            out(em, "        clrk\n");
            out(em, "        call ndlib_%s,$0\n", e->kind == IRX_LIST_APPEND ? "APPD" : "REMV");
            after_call(em, e->handler, e->leave_slot);
        }
        return;
    case IRX_COPY:
        /* BY BMOVE source,target,count (CP 7.2 line 23; probe BE20 line 34). A side that
         * is reached through an address: the source through R, the target through W2
         * (CP 3.5 line 38: W2 := address of the target, R := W1,
         * BY BMOVE R.0B:S,W2.0B,10B). The address of the target is worked out first
         * and waits in a temporary if it needs code, because the source may be a call. */
        t = -1;
        if (e->b->kind == IRX_AT && !is_operand(e->b->a, 4)) {
            gen(em, e->b->a);
            t = push_temp(em);
            out(em, "        w1 =: b.%d\n", t);
        }
        if (e->a->kind == IRX_AT) {
            if (is_operand(e->a->a, 4))
                out(em, "        r := %s\n", operand(e->a->a, a, sizeof a));
            else {
                gen(em, e->a->a);
                out(em, "        r := r1\n");
            }
            snprintf(a, sizeof a, "r.%ld", (long)e->a->value);
        } else
            block_operand(e->a, a, sizeof a);
        if (e->b->kind == IRX_AT) {
            if (t >= 0)
                out(em, "        w2 := b.%d\n", t);
            else
                out(em, "        w2 := %s\n", operand(e->b->a, b, sizeof b));
            snprintf(b, sizeof b, "r2.%ld", (long)e->b->value);
        } else
            block_operand(e->b, b, sizeof b);
        out(em, "        by bmove %s,%s,$%ld\n", a, b, (long)e->value);
        place_release(em, t);
        return;
    case IRX_NEW:
        /* the size in W1, CALL #DEMAND; with IN array: the descriptor of the array as
         * the parameter, CALL #NEW. The address comes back in W1 (CP 7.4). */
        /* Limit: what the real library does when the array is full is not settled. Its
         * code reads as "RETK with W1 = 0" (docs/host/measurements.md section 5); a run
         * showed the eighth NEW give NIL and an ON ROUTINEERROR handler in force print
         * nothing (docs/tutorial/new-findings.md A.8, program ch12/T1207). Which of the
         * two is right needs the listing of that program and a trace. What stands after
         * the call here is what stands after any call. */
        if (e->b) {                     /* a size that is worked out (CP 7.4 line 21) */
            gen(em, e->b);
            out(em, "        call ndlib_DEMAND,$0\n");
            after_call(em, e->handler, e->leave_slot);
            return;
        }
        if (e->a) {
            out(em, "        r := b.8\n");
            gen_descriptor(em, e->a, "r", 20);
        }
        out(em, "        w1 := $%ld\n", (long)e->value);
        out(em, "        call ndlib_%s,$0\n", e->a ? "NEW" : "DEMAND");
        after_call(em, e->handler, e->leave_slot);
        return;
    default:
        return;
    }
}

/* One side of a text move as a string descriptor - two words, the length in bytes and
 * the address of the first character (CP 1.4):
 *   a string literal or module-level BYTES   the descriptor is data after the code
 *   BYTES in the frame                       built in two temporaries: W2 LADDR text,
 *                                            W2 =: B.x+4, W MOVE length,B.x (CP 3.4,
 *                                            probe GEN35 line 20)
 * Gives the operand text; *taken counts the temporaries it took. */
static const char *text_descriptor(emitter *em, const ir_expr *e, char *buf, size_t cap,
                                   int *taken)
{
    char sym[80];
    int n = em->descriptors++;
    if (e->kind == IRX_ADDR_STR) {
        pool_text(em, (long)e->value);
        pool_desc(em, "vd_%d:   .long %lu, s_%ld\n", n,
             (unsigned long)em->unit->strings[e->value].len,
             (long)(em->string_base + (size_t)e->value));
        snprintf(buf, cap, "vd_%d", n);
    } else if (e->a->kind == IRX_VAR) {
        /* e->a is the address for index 0; the text starts at index lo (CP 1.5) */
        ir_expr first = *e->a;
        first.value += e->lo;
        sym_text(&first, sym, sizeof sym);
        pool_desc(em, "vd_%d:   .long %ld, %s\n", n, (long)(e->hi - e->lo + 1), sym);
        snprintf(buf, cap, "vd_%d", n);
    } else {
        int t = push_temps(em, 2);      /* two words in a row */
        *taken += 2;
        out(em, "        w2 laddr b.%ld\n", (long)(e->a->value + e->lo));
        out(em, "        w2 =: b.%d\n", t + 4);
        out(em, "        w move $%ld,b.%d\n", (long)(e->hi - e->lo + 1), t);
        snprintf(buf, cap, "b.%d", t);
    }
    return buf;
}

/* An expression that is worked out only for what it does (a statement): the same as
 * gen(), but "++ a" and "-- a" need no load afterwards. */
static void gen_effect(emitter *em, const ir_expr *e)
{
    char a[96];
    int t;
    if (e && e->kind == IRX_TEXT_MOVE) {
        /* W1 CLR; W2 CLR; BY SMOVE source-descriptor,target-descriptor (CP 1.4, 7.3) */
        char b[96];
        int taken = 0;
        text_descriptor(em, e->a, a, sizeof a, &taken);
        text_descriptor(em, e->b, b, sizeof b, &taken);
        out(em, "        w1 clr\n");
        out(em, "        w2 clr\n");
        out(em, "        by smove %s,%s\n", a, b);
        while (taken-- > 0)
            pop_temp(em);
        return;
    }
    if (e && e->kind == IRX_FILL) {
        /* BYn := value; W2 CLR; BYn SFILL string-descriptor (probe BE33; ND5 8598-8630:
         * the register goes into every element from element I2 on, FD 80 for BY1). The
         * descriptor of BYTES in the frame is built first - that takes register 2 -
         * and the value is worked out after it. The real compiler puts "IF < GO" over
         * the fill after it has stored the length of BYTES in the frame; the length
         * written here is a constant above zero, so that jump could never be taken and
         * is left out. */
        int taken = 0;
        text_descriptor(em, e->b, a, sizeof a, &taken);
        gen(em, e->a);
        out(em, "        w2 clr\n");
        out(em, "        by1 sfill %s\n", a);
        while (taken-- > 0)
            pop_temp(em);
        return;
    }
    if (e && (e->kind == IRX_INCR || e->kind == IRX_DECR)) {
        t = place_prepare(em, e->b);
        place_operand(em, e->b, t, a, sizeof a);
        out(em, "        %s %s %s\n", ty(e->b->size), e->kind == IRX_INCR ? "incr" : "decr", a);
        place_release(em, t);
        return;
    }
    /*
     * ADDING INTO A DATA-ELEMENT IN PLACE
     *
     * Rule: a statement "a + x =: a", where a is a data-element at a known place and x a
     *   constant or a data-element of the same size, is one instruction on the place:
     *       a + 1 =: a     X INCR a       4F (W), 4E (H)
     *       a - 1 =: a     X DECR a       51 (W), FC 8C (BY)
     *       a + x =: a     X ADD2 a,x     53 (W), FC 17 (BY)
     * Why: PLANC-500 G writes these; this emitter loaded a, added and stored (three
     *   instructions). 30 of the real listings in tests/bytes/golden hold such a line.
     * Evidence: CP 4.2, the table at its end (probe GEN11 lines 18-23: W INCR, W DECR,
     *   W ADD2 a,5B, W ADD2 a,b); CP 4.4 (H INCR, BY DECR, BY ADD2); probe BE01 line 5
     *   "g + 1 =: g" is W INCR g; MAC16 "W ADD2 a,3B".
     * Limit: only the shapes measured. Not "1 + a =: a", not "a - x =: a" for x other
     *   than 1, not a place that needs a register (an array element, a component reached
     *   through a pointer) - what the real compiler writes for those is not measured, they
     *   go the general way. The result is not left in a register, so this is for a
     *   statement only. The flags after INCR are not used by anything here.
     */
    if (e && e->kind == IRX_STORE && (e->b->kind == IRX_VAR || e->b->kind == IRX_LOCAL) &&
        (e->a->kind == IRX_ADD || e->a->kind == IRX_SUB) && e->a->size == e->b->size &&
        e->a->a->kind == e->b->kind && e->a->a->var == e->b->var &&
        e->a->a->value == e->b->value && e->a->a->size == e->b->size &&
        is_operand(e->a->b, (int)e->b->size)) {
        const ir_expr *x = e->a->b;
        int one = x->kind == IRX_CONST && x->value == 1;
        char xs[96];
        operand(e->b, a, sizeof a);
        if (e->a->kind == IRX_ADD && one) {
            out(em, "        %s incr %s\n", ty((int)e->b->size), a);
            return;
        }
        if (e->a->kind == IRX_SUB && one) {
            out(em, "        %s decr %s\n", ty((int)e->b->size), a);
            return;
        }
        if (e->a->kind == IRX_ADD) {
            out(em, "        %s add2 %s,%s\n", ty((int)e->b->size), a, operand(x, xs, sizeof xs));
            return;
        }
    }
    if (e && e->kind == IRX_STORE && e->b->kind != IRX_BIT) {
        /* A store that is a statement: its value is not used afterwards, so a constant
         * or a data-element of the same size is stored without a register - see move_to()
         * for the rule and its evidence. A constant that does not fit the place is left
         * to the general way below (the limit named there). */
        int size = (int)e->b->size;
        int is_const = e->a->kind == IRX_CONST &&
                       (size == 4 || (size == 2 && e->a->value >= -32768 && e->a->value <= 65535) ||
                        (size == 1 && e->a->value >= -128 && e->a->value <= 255));
        int is_same = (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL) && (int)e->a->size == size;
        if ((size == 4 || size == 2 || size == 1) && (is_const || is_same)) {
            t = place_prepare(em, e->b);
            place_operand(em, e->b, t, a, sizeof a);
            move_to(em, size, e->a, a);
            place_release(em, t);
            return;
        }
    }
    gen(em, e);
}

/* A part of an array as an argument: its descriptor is built in three temporaries of the
 * frame before the parameter block is touched, because the bounds may need code (probe
 * BE23: W MOVE hi,B.34B:S; W MOVE lo,B.30B:S; W2 := address for index 0; W2 =: B.24B:S; and
 * later BY BMOVE B.24B:S,R.24B:S,14B). Returns the offset of the first temporary. */
static int build_sub_array(emitter *em, const ir_expr *e)
{
    char buf[96];
    int t = push_temps(em, 3);          /* three words in a row */
    gen(em, e->c);
    out(em, "        w1 =: b.%d\n", t + 8);
    gen(em, e->b);
    out(em, "        w1 =: b.%d\n", t + 4);
    if (e->a->kind == IRX_DESC && e->a->var) {
        sym_text(e->a, buf, sizeof buf);
        out(em, "        w1 := %s\n", buf);
    } else if (e->a->kind == IRX_DESC)
        out(em, "        w1 := b.%ld\n", (long)e->a->value);
    else if (e->a->kind == IRX_VAR) {
        sym_text(e->a, buf, sizeof buf);
        out(em, "        w1 := $%s\n", buf);
    } else
        out(em, "        w1 laddr b.%ld\n", (long)e->a->value);
    out(em, "        w1 =: b.%d\n", t);
    return t;
}

/* Puts the 12-byte descriptor of an array into a parameter slot (CP 3.4):
 *   a string literal          its descriptor vd_n is data          BY BMOVE vd_n,slot,14B
 *   a module-level array      a descriptor vd_n is made as data    BY BMOVE vd_n,slot,14B
 *   a local array             built in the slot: Wn LADDR address-for-index-0, low, high
 *   an array parameter        the descriptor in this frame         BY BMOVE B.x,slot,14B
 * `base` is "r" or "b", `at` the offset of the slot. */
static void gen_descriptor(emitter *em, const ir_expr *e, const char *base, uint32_t at)
{
    char buf[80];
    if (e->kind == IRX_ADDR_STR)
        out(em, "        by bmove vd_%d,%s.%lu,$12\n", string_descriptor(em, (long)e->value),
            base, (unsigned long)at);
    else if (e->kind == IRX_DESC && e->var) {       /* an array pointer of the module (BE20) */
        sym_text(e, buf, sizeof buf);
        out(em, "        by bmove %s,%s.%lu,$12\n", buf, base, (unsigned long)at);
    } else if (e->kind == IRX_DESC)
        out(em, "        by bmove b.%ld,%s.%lu,$12\n", (long)e->value, base, (unsigned long)at);
    else if (e->a->kind == IRX_VAR) {
        int n = em->descriptors++;
        sym_text(e->a, buf, sizeof buf);
        pool_desc(em, "vd_%d:   .long %s, %ld, %ld\n", n, buf, (long)e->lo, (long)e->hi);
        out(em, "        by bmove vd_%d,%s.%lu,$12\n", n, base, (unsigned long)at);
    } else {
        ir_expr k;
        char dst[96];
        out(em, "        w1 laddr b.%ld\n", (long)e->a->value);
        out(em, "        w1 =: %s.%lu\n", base, (unsigned long)at);
        /* the bounds like any store of a constant: W STZ for 0, W SET1 for 1 (probes
         * GEN35 line 19: W SET1 R.30B:S; BE14: W STZ R.50B:S) */
        memset(&k, 0, sizeof k);
        k.kind = IRX_CONST;
        k.size = 4;
        k.value = e->lo;
        snprintf(dst, sizeof dst, "%s.%lu", base, (unsigned long)at + 4);
        move_to(em, 4, &k, dst);
        k.value = e->hi;
        snprintf(dst, sizeof dst, "%s.%lu", base, (unsigned long)at + 8);
        move_to(em, 4, &k, dst);
    }
}

/* Does the routine being written run on a stack of its own (ir_routine.stack)? */
static int own_stack(const emitter *em)
{
    return em->rt->stack && !em->rt->is_main;
}

/* Leaves the routine: RET or RETK. A routine with a stack of its own first puts the old
 * top of stack back (CP 2.1, probes GEN34 and BE28):
 *     R := B.0B:S; R := R.10B:S; TOS := R.0B:S */
static void leave(emitter *em, const char *ret)
{
    if (own_stack(em)) {
        out(em, "        r := b.0\n");
        out(em, "        r := r.8\n");
        out(em, "        tos := r.0\n");
    }
    out(em, "        %s\n", ret);
}

/* What stands after every CALL of an ordinary routine (CP 3.1, 6.7):
 *     IF K RET                          an error return is passed on to our own caller
 * in a routine with a stack of its own (probe BE28):
 *     IF -K GO over; R := B.0B:S; R := R.10B:S; TOS := R.0B:S; RETK
 * or, while an ON ROUTINEERROR handler is in force (handler = 1 + its label):
 *     IF -K GO over; CALL handler,0B    the handler runs as a local subroutine and comes
 *                                       back to the instruction after its call
 * IF K RET returns WITH K STILL SET ("a subroutine return is performed with the flag bit
 * remaining set", ND5 8158), so an error goes up through every routine that has no
 * handler. The main program has the same IF K RET after its calls and there it cannot
 * return: its frame was made by INIT, PREVB is 0, that is a stack underflow trap
 * condition (ND5 8188) and no trap is enabled in a program linked the usual way. Under
 * nd500x the program then goes on with the next instruction, K still set. Read from the
 * instruction trace of probe BE04 (docs/measurements/backend-2026-10-11.md 1.7, corrected
 * 2026-10-12: it first said K was cleared when the middle routine returned).
 * Limit: what a real machine does at that IF K RET is not measured (ND5 1580 speaks of a
 * return to address 0). Do not put a "clear K" or a "stop" after a call in the main
 * program: the real compiler writes neither. */
static void after_call(emitter *em, int handler, uint32_t leave_slot)
{
    if (leave_slot) {
        /* in a routine that is declared inside a routine: IF -K GO over; JUMPG B.x -
         * back through its own return address, the error flag still set (probe BE15) */
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        out(em, "        jumpg b.%lu\n", (unsigned long)leave_slot);
        out(em, "M%d:\n", over);
    } else if (handler) {
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        out(em, "        call L%d,$0\n", em->label_base + handler - 1);
        out(em, "M%d:\n", over);
    } else if (own_stack(em)) {
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        leave(em, "retk");
        out(em, "M%d:\n", over);
    } else
        out(em, "        if k ret\n");
}

/* An argument that is passed as an ADDRESS in the CALL instruction itself (IRA_REF: a
 * STANDARD routine, CP 3.5; a monitor call, probe BE29). Gives the operand text:
 *     a data-element at a known place     the place itself
 *     an array element or storage behind a pointer: its address is worked out into a
 *         temporary and passed through that (probe BE24: W2 LADDR ia(W3);
 *         W2 =: B.24B:S; CALL routine,1B,IND(B.24B))
 *     a value                             into a temporary of the parameter's size
 * *taken counts the temporaries it took. */
static void ref_operand(emitter *em, const ir_arg *a, char *src, size_t cap, int *taken)
{
    char dst[96];
    int t;
    if (is_operand(a->e, a->size) && a->e->kind != IRX_CONST)
        operand(a->e, src, cap);
    else if ((a->e->kind == IRX_ELEM || a->e->kind == IRX_AT) && a->e->size == a->size) {
        int pt = place_prepare(em, a->e);
        place_operand(em, a->e, pt, dst, sizeof dst);
        out(em, "        %s laddr %s\n", r1(a->size), dst);
        place_release(em, pt);
        t = push_temp(em);
        (*taken)++;
        out(em, "        w1 =: b.%d\n", t);
        snprintf(src, cap, "ind(b.%d)", t);
    } else if (a->e->kind == IRX_CONST && (a->size == 4 || a->size == 2 || a->size == 1) &&
               (a->size == 4 || (a->e->value >= -128 && a->e->value <= (a->size == 1 ? 255 : 32767)))) {
        /* a constant goes into its word with one instruction, like any store of a
         * constant (move_to): W MOVE 5B,B.24B:S - probes GEN34 line 16, BE24, BE28.
         * It was loaded into register 1 and stored from there. */
        t = push_temp(em);
        (*taken)++;
        snprintf(dst, sizeof dst, "b.%d", t);
        move_to(em, (int)a->size, a->e, dst);
        snprintf(src, cap, "b.%d", t);
    } else {
        gen(em, a->e);
        t = push_temp(em);
        (*taken)++;
        out(em, "        %s =: b.%d\n", r1(a->size), t);
        snprintf(src, cap, "b.%d", t);
    }
}

/* MONITOR_CALL (IRX_MON_CALL; probe BE29):
 *     W MOVE number,B.x                 a constant number goes into a word of the frame
 *     BY BMOVE descriptor,B.y,14B       for every array: its three words
 *     CALL #MON_P,count,B.x,operands    the number first, then one address per operand;
 *                                       an array is IND(B.y),IND(B.y+4),IND(B.y+10B)
 *     IF K RET                          or what stands there after any call */
static void gen_mon_call(emitter *em, const ir_expr *e)
{
    char ops[64 * 60], src[96];
    size_t used = 0;
    int taken = 0, count = 1, i, t;
    int dt[64], ndt = 0;

    if (e->a->kind == IRX_CONST) {
        t = push_temp(em);
        taken++;
        out(em, "        w move $%ld,b.%d\n", (long)e->a->value, t);
        snprintf(src, sizeof src, "b.%d", t);
    } else
        operand(e->a, src, sizeof src);
    used += (size_t)snprintf(ops + used, sizeof ops - used, ",%s", src);
    for (i = 0; i < e->nargs && i < 64; i++) {
        const ir_arg *a = &e->args[i];
        if (a->mode == IRA_DESC) {
            /* The three words are a descriptor temporary (regs.inc, desc_take), not
             * three one-word temporaries: PLANC-500 G hands out a temporary by the
             * SIZE of its type (0800B6D1), so these words are used again only by the
             * next descriptor and never by a one-word value - the limit of a FOR
             * further down in the routine gets a word of its own behind them. Two
             * descriptors of one call are two temporaries, one behind the other.
             * Evidence: the chat client (tests/bytes/golden/CHAT.LIST) at 6445B:
             * BY BMOVE desc,B.50B:S,14B; BY BMOVE desc,B.64B:S,14B; CALL #MON_P ..,
             * and the limit of the FOR behind it W1 =: B.100B:S (6677B). Until round
             * six they were three words of the old code's stack, and the limit took
             * the first of them. */
            t = desc_take(em);
            dt[ndt++] = t;
            gen_descriptor(em, a->e, "b", (uint32_t)t);
            used += (size_t)snprintf(ops + used, sizeof ops - used,
                                     ",ind(b.%d),ind(b.%d),ind(b.%d)", t, t + 4, t + 8);
            count += 3;
        } else {
            ref_operand(em, a, src, sizeof src, &taken);
            used += (size_t)snprintf(ops + used, sizeof ops - used, ",%s", src);
            count++;
        }
    }
    out(em, "        call ndlib_MON_P,$%d%s\n", count, ops);
    after_call(em, e->handler, e->leave_slot);
    while (taken-- > 0)
        pop_temp(em);
    while (ndt > 0)
        desc_free(em, dt[--ndt]);
}

/* A call of a routine (CP 3.1, 3.2, 2.4):
 *     values that need code are worked out first, into temporaries of this frame - a call
 *         inside one of them would overwrite the parameter block, which lies where the
 *         next frame will be
 *     R := B.10B              where the next frame will lie (FREES)
 *     one store per parameter into R.24B on, with the instruction of the parameter's size
 *     W1 := in-value          (BY1 / H1 for a narrow one, probe BE03)
 *     CALL routine,0B
 *     IF K RET                an error return is passed on to our own caller
 *     R := B.10B, X MOVE R.x,place   for every WRITE / READ WRITE parameter
 *     the out-value is in W1 (BY1 / H1)
 * A routine declared inside this one runs in this frame: its parameters are stored
 * straight into their slots (B.x), without R. */
static void gen_call(emitter *em, const ir_expr *e)
{
    const ir_routine *callee = e->callee;
    const char *base = callee->outer ? "b" : "r";
    char src[96], dst[96];
    int temp[64], in_temp = -1, i, taken = 0, copy_back = 0, ptr_temp = -1;

    /* through a routine pointer: a pointer that needs code is worked out first */
    if (e->b && !is_operand(e->b, 4)) {
        gen(em, e->b);
        ptr_temp = push_temp(em);
        taken++;
        out(em, "        w1 =: b.%d\n", ptr_temp);
    }

    /* the in-value first, as it is written first; it waits in a temporary while the
     * parameters are worked out and stored */
    if (e->a && !is_operand(e->a, callee->in_size)) {
        gen(em, e->a);
        if (e->nargs) {
            in_temp = push_temp(em);
            taken++;
            out(em, "        %s =: b.%d\n", r1(callee->in_size), in_temp);
        } else if (callee->in_size < 4) {
            /* A NARROW IN-VALUE IS CUT BY THE CALLER (regs.inc, in_value_load, has the
             * rule and the probes): the routine called takes the whole of W1. Here the
             * value was worked out by the old code and stays in W1, so the rest of
             * the register is cleared by a mask. PLANC-500 G's form for a call the old
             * code writes (through a routine pointer, of a routine inside a routine)
             * was not measured; the mask is always right. */
            out(em, "        w1 and $%ld\n", callee->in_size == 1 ? 0xFFL : 0xFFFFL);
        }
    }
    if (callee->standard) {
        /* a STANDARD routine (CP 3.5, probe GEN34):
         *     W MOVE 5B,B.24B:S                 a value goes into a temporary first
         *     CALL routine,2B,B.24B:S,g         the count, then one address per parameter
         * and no IF K RET after it. */
        char ops[64 * 40];
        size_t used = 0;
        ops[0] = 0;
        for (i = 0; i < e->nargs && i < 64; i++) {
            ref_operand(em, &e->args[i], src, sizeof src, &taken);
            used += (size_t)snprintf(ops + used, sizeof ops - used, ",%s", src);
        }
        out(em, "        call %s,$%d%s\n", routine_name(em, callee, src, sizeof src), e->nargs,
            ops);
        while (taken-- > 0)
            pop_temp(em);
        return;
    }
    for (i = 0; i < e->nargs && i < 64; i++) {
        const ir_arg *a = &e->args[i];
        temp[i] = -1;
        if (a->mode == IRA_DESC && a->e && a->e->kind == IRX_SUB_ARR) {
            temp[i] = build_sub_array(em, a->e);
            taken += 3;
        }
        if ((a->mode == IRA_VALUE || a->mode == IRA_READWRITE) && !is_operand(a->e, a->size)) {
            gen(em, a->e);
            temp[i] = push_temp(em);
            taken++;
            out(em, "        %s =: b.%d\n", r1(a->size), temp[i]);
        }
        if (a->mode == IRA_WRITE || a->mode == IRA_READWRITE)
            copy_back = 1;
    }
    if (e->nargs && !callee->outer)
        out(em, "        r := b.8\n");
    for (i = 0; i < e->nargs && i < 64; i++) {
        const ir_arg *a = &e->args[i];
        snprintf(dst, sizeof dst, "%s.%lu", base, (unsigned long)a->offset);
        if (a->mode == IRA_DESC && temp[i] >= 0)
            out(em, "        by bmove b.%d,%s,$12\n", temp[i], dst);
        else if (a->mode == IRA_DESC)
            gen_descriptor(em, a->e, base, a->offset);
        else if (a->mode == IRA_WRITE)
            continue;
        else if (temp[i] >= 0)
            out(em, "        %s move b.%d,%s\n", ty(a->size), temp[i], dst);
        else
            move_to(em, (int)a->size, a->e, dst);       /* W SET1 R.24B:S for a 1 */
    }
    if (e->a) {
        if (in_temp >= 0) {
            snprintf(src, sizeof src, "b.%d", in_temp);
            load(em, callee->in_size, src);
        } else if (is_operand(e->a, callee->in_size)) {
            if (e->a->kind == IRX_CONST)    /* cut to the in-value's size: see above */
                out(em, "        w1 := $%ld\n",
                    callee->in_size == 1 ? (long)(e->a->value & 0xFF)
                    : callee->in_size == 2 ? (long)(e->a->value & 0xFFFF) : (long)e->a->value);
            else
                load(em, callee->in_size, operand(e->a, src, sizeof src));
        }
    }
    if (e->b && ptr_temp >= 0)          /* CALLG pointer,0B (CP 3.5 line 36) */
        out(em, "        callg b.%d,$0\n", ptr_temp);
    else if (e->b)
        out(em, "        callg %s,$0\n", operand(e->b, src, sizeof src));
    else if (callee->outer)
        out(em, "        call L%d,$0\n", em->label_base + callee->sub_label);
    else
        out(em, "        call %s,$0\n", routine_name(em, callee, src, sizeof src));
    after_call(em, e->handler, e->leave_slot);
    while (taken-- > 0)
        pop_temp(em);
    if (copy_back) {
        if (!callee->outer)
            out(em, "        r := b.8\n");
        for (i = 0; i < e->nargs; i++) {
            const ir_arg *a = &e->args[i];
            if (a->mode != IRA_WRITE && a->mode != IRA_READWRITE)
                continue;
            out(em, "        %s move %s.%lu,%s\n", ty(a->size), base, (unsigned long)a->offset,
                operand(a->e, dst, sizeof dst));
        }
    }
}

/* ---- the register memory, and the expression code that works with it ----------------- */

#include "regs.inc"

/* ---- the code that reaches single bits of packed records and rows of bits ------------- */

#include "packed.inc"

/* ---- statements --------------------------------------------------------------------- */

/* OUTPUT(device, format, value) - CP 8:
 *     R := B.10B              where the next frame will lie (FREES)
 *     device        -> R.24B  first parameter
 *     format        -> R.30B  an array descriptor, 12 bytes, copied with BY BMOVE
 *     value         -> R.44B  a word for an integer or a BOOLEAN, a descriptor for text
 *     CALL #UTI4, #UTBO or #UTBY, then IF K RET
 * A device or a value that needs code is worked out before R is loaded, as for any call.
 */
static void gen_output(emitter *em, const ir_stmt *s)
{
    int td = -1, tv = -1, ts = -1;
    int is_text = s->kind == IRS_OUTPUT_TEXT;

    if (!is_operand(s->e, 4)) {
        gen(em, s->e);
        td = push_temp(em);
        out(em, "        w1 =: b.%d\n", td);
    }
    if (!is_text && !is_operand(s->e2, 4)) {
        gen(em, s->e2);
        tv = push_temp(em);
        out(em, "        w1 =: b.%d\n", tv);
    }
    if (is_text && s->e2 && s->e2->kind == IRX_SUB_ARR)
        ts = build_sub_array(em, s->e2);
    out(em, "        r := b.8\n");
    if (td >= 0)
        out(em, "        w move b.%d,r.20\n", td);
    else
        move_to(em, 4, s->e, "r.20");       /* OUTPUT(1,...): W SET1 R.24B:S, GEN03 line 18 */
    out(em, "        by bmove vd_%d,r.24,$12\n", string_descriptor(em, s->format));
    if (ts >= 0)
        out(em, "        by bmove b.%d,r.36,$12\n", ts);
    else if (is_text)
        gen_descriptor(em, s->e2, "r", 36);
    else if (tv >= 0)
        out(em, "        w move b.%d,r.36\n", tv);
    else
        move_to(em, 4, s->e2, "r.36");
    out(em, "        call ndlib_%s,$0\n",
        is_text ? "UTBY" : s->kind == IRS_OUTPUT_BOOL ? "UTBO" : "UTI4");
    after_call(em, s->handler, s->leave_slot);
    if (ts >= 0) {
        pop_temp(em);
        pop_temp(em);
        pop_temp(em);
    }
    if (tv >= 0)
        pop_temp(em);
    if (td >= 0)
        pop_temp(em);
}

/*
 * THE WORDS OF THE FRAME THE FRONT END MADE (ir.h, ir_hidden)
 *
 * Rule: the limit of a FOR that is worked out, the selector of a CASE that is worked out
 *   and the return address of a handler are not given the place the front end laid out
 *   for them. Each takes a temporary word of the frame at its first statement - the
 *   lowest free one that was made for a word, else a new one behind every word made so
 *   far - and never gives it back.
 * Why: PLANC-500 G has one routine that hands out every temporary of a routine's frame
 *   (0800B6D1): it goes along the list of temporaries (08008F38, in the order they were
 *   made - a new one is put at the END, 08021103) and takes the first that is not marked
 *   "taken" (bit 18 of the word at offset 8) and has a type of the same SIZE (offset 24
 *   hex of the type); with none it makes a new one, and the place of a new one is the
 *   frame counter 08008E48, the same counter the locals are placed with (08009570).
 *   Every new statement clears every "taken" mark (GENSTAT, 08014328-08014340). For the
 *   words named here the parser takes the temporary OUT of that list right after it got
 *   it (08021122, called at 08009E5E, 0800A110, 0800D031, 08011F98 and behind 080121F0),
 *   so GENSTAT never frees it and nothing ever takes it again.
 * Evidence: tests/oracle/be FL01 - "forfor" (limits B.44B and B.50B), "tempfor" (a part
 *   result in B.44B, then the limit takes the free B.44B, then a part result behind the
 *   loop B.50B), "fortemp", "hand" (part result B.44B, first handler L =: B.44B, part
 *   result B.50B, second handler L =: B.50B, limit B.54B, part result B.60B); FL02.
 * How: frame_plan (start of a routine) finds the words of the list that lie at the top
 *   of the front end's frame with nothing else above them: the temporaries start where
 *   the lowest of those lies. hidden_take (start of every statement) gives a word its
 *   temporary. While the body is written, a temporary is written as B.(TEMP_VIRTUAL + 4n)
 *   and a word of the list with the offset the front end gave it, so the two can never
 *   be taken for each other; frame_rewrite puts the true offsets in when the body is
 *   done.
 *   THE RETURN ADDRESS OF A FOR OVER A LIST is another thing: it never takes a free
 *   temporary. It is a new word behind every word made so far, made where the body
 *   starts (FL02 "lst": a part result in B.50B, free again, then L =: B.54B, and the
 *   limit of the FOR behind it takes B.50B; FL03 "lstp": the part result of the first
 *   value of the list in B.44B, then L =: B.50B). Which routine of the real compiler
 *   makes it was not read.
 *   A NARROW ONE (the selector of a CASE in one byte, FL02 "casesel": BY2 =: B.50B behind
 *   a free word B.44B, which the limit of a later FOR then takes) is a temporary made for
 *   a value of its size, as temp_take in regs.inc has it.
 * Limit: a word of the list must start on a multiple of 4, and one with a word above it
 *   that is NOT in the list (a temporary of the set operators) stays where the front end
 *   put it - correct, and not PLANC-500 G's frame (BUGS.md C9, C12). (Until round ten the
 *   return address and the locals of a routine inside a routine were such words too: a
 *   word of the list made in the routine around it could not be placed. Since then such
 *   a routine is a region of its own - frame_plan, "THE TEMPORARIES OF A ROUTINE DECLARED
 *   INSIDE A ROUTINE".) (Until round seven a
 *   narrow temporary took a whole word here. It has its true size at the frame counter
 *   now: temp_new, probes TS01 and TS02 - two selector bytes in a row at B.40B and
 *   B.41B.) Whether the byte of a CASE selector is ever used again was not read in the
 *   real compiler; TS02 "twosel" shows that the second selector of a routine does not
 *   take the first one's byte, and here it is never used again.
 */
/* 1 if `slot` is the return address of the body of a FOR over a list (ir.h). */
static int for_list_slot(const emitter *em, uint32_t slot)
{
    const ir_hidden *h;
    for (h = em->rt->hidden; h; h = h->next)
        if (h->kind == IRH_FOR_LIST && h->offset == slot)
            return 1;
    return 0;
}

static int nested_entry(const emitter *em, const ir_stmt *s);

/*
 * THE TEMPORARIES OF A ROUTINE DECLARED INSIDE A ROUTINE
 *
 * Rule: such a routine has a pool of temporaries of its own. They lie in the frame of
 *   the routine around it right behind its own parameters and locals - in front of the
 *   return address of the next routine declared there - and every word the front end
 *   placed behind them lies that much higher. The words of the list of such a routine
 *   (the limit of a FOR in it) are taken from that pool. The body of the routine around
 *   them starts with an empty pool behind everything.
 * Why: PLANC-500 G places a new temporary at the frame counter (temp_new), and the
 *   counter stands behind the locals of the inner routine when its statements are
 *   compiled; the next inner routine is declared behind that. A temporary that is free
 *   is not used again by the next inner routine or by the body: each starts a pool.
 * Evidence: tests/oracle/be NR01, routine "tmp" - na: L =: B.40B, k B.44B, the part
 *   result that waits over a call W1 =: B.54B; nb: L =: B.60B, j B.64B, lb B.74B, part
 *   result B.100B (not the free B.54B); the body: part results at B.104B (neither of the
 *   two free ones), twice. Routine "loops": the limit of the FOR inside "acc".
 * How: frame_plan finds the routines (regions) and which words of the list belong to
 *   which; nested_statement switches the pool at the entry and the end of each; the
 *   temporaries of region n are written B.(TEMP_VIRTUAL + (n + 1) * TEMP_REGION + x)
 *   while the text is made, and frame_rewrite_text puts the true offsets in - for the
 *   temporaries, and for every word of the front end that lies behind such a pool.
 * Limit: a word the front end made that is not in the list (ir.h, ir_hidden) and lies
 *   above a listed one inside such a routine keeps the listed ones where the front end
 *   put them; the pool then starts behind them. Correct, and not PLANC-500 G's frame.
 */
static void frame_plan(emitter *em, const ir_routine *rt)
{
    const ir_hidden *h;
    const ir_stmt *s;
    uint32_t top = rt->frame_size;
    int n = 0, i, k, found, cur = -1, depth = 0;

    free(em->hid_slot);
    free(em->hid_region);
    free(em->hid_real);
    em->hid_slot = NULL;
    em->hid_region = NULL;
    em->hid_real = NULL;
    em->sub_depth = em->handler_depth = em->handler_high = 0;
    memset(em->slot, 0, sizeof em->slot);
    memset(em->slot_size, 0, sizeof em->slot_size);
    memset(em->slot_at, 0, sizeof em->slot_at);
    em->temp_top = 0;
    em->nregions = 0;
    em->shift_so_far = 0;
    for (h = rt->hidden; h; h = h->next)
        n++;
    if (n) {
        em->hid_slot = malloc((size_t)n * sizeof *em->hid_slot);
        em->hid_region = malloc((size_t)n * sizeof *em->hid_region);
        em->hid_real = calloc((size_t)n, sizeof *em->hid_real);
        if (!em->hid_slot || !em->hid_region || !em->hid_real)
            limit_hit("out of memory");
        for (i = 0; i < n; i++) {
            em->hid_slot[i] = -2;
            em->hid_region[i] = -1;
        }
    }
    /* the routines declared inside this one, and whose statements each word belongs to */
    for (s = rt->body; s; s = s->next) {
        if (cur < 0 && nested_entry(em, s)) {
            if (em->nregions >= NEST_MAX)
                limit_hit("more routines declared inside one routine than the back end "
                          "has room for");
            cur = em->nregions++;
            em->reg_slot[cur] = s->slot;
            em->reg_delta[cur] = 0;
            depth = 1;
        } else if (cur >= 0 && s->kind == IRS_SUB_ENTRY)
            depth++;
        for (h = rt->hidden, i = 0; h; h = h->next, i++)
            if (h->at == s)
                em->hid_region[i] = cur;
        if (cur >= 0 && s->kind == IRS_SUB_END && --depth == 0)
            cur = -1;
    }
    if (n) {
        do {                            /* the word that ends where `top` stands */
            found = 0;
            for (h = rt->hidden, i = 0; h; h = h->next, i++)
                if (em->hid_slot[i] == -2 && em->hid_region[i] < 0 && (h->size <= 12 || h->kind == IRH_SET_TEMP) &&
                    h->offset + h->size == top) {
                    em->hid_slot[i] = -1;
                    top = h->before;    /* what lies below the word ends here (ir.h) */
                    found = 1;
                }
        } while (found);
    }
    if (getenv("PLANC_DEBUG_HID")) {
        fprintf(stderr, "frame_plan %s: frame_size %lu top %lu n %d\n", rt->name ? rt->name : "?", (unsigned long)rt->frame_size, (unsigned long)top, n);
        for (h = rt->hidden, i = 0; h; h = h->next, i++)
            fprintf(stderr, "  hid %d kind %d off %lu size %lu before %lu slot %d\n", i,(int)h->kind, (unsigned long)h->offset, (unsigned long)h->size, (unsigned long)h->before, em->hid_slot ? em->hid_slot[i] : 0);
    }
    em->body_top = top;
    for (k = em->nregions - 1; k >= 0; k--) {
        uint32_t end = k + 1 < em->nregions ? em->reg_slot[k + 1] : top, t = end;
        int left = 0;
        em->reg_fe_end[k] = end;
        do {
            found = 0;
            for (h = rt->hidden, i = 0; h; h = h->next, i++)
                if (em->hid_slot[i] == -2 && em->hid_region[i] == k && (h->size <= 12 || h->kind == IRH_SET_TEMP) &&
                    (h->offset + h->size == t ||
                     (t == end && (h->offset + h->size + 3u) / 4u * 4u == t))) {
                    em->hid_slot[i] = -1;
                    t = h->before;
                    found = 1;
                }
        } while (found);
        for (i = 0; i < n; i++)
            if (em->hid_region[i] == k && em->hid_slot[i] == -2)
                left = 1;
        if (left) {                     /* see the limit above: all of them stay */
            for (i = 0; i < n; i++)
                if (em->hid_region[i] == k)
                    em->hid_slot[i] = -2;
            t = end;
        }
        em->reg_fe_base[k] = t;
        em->reg_real[k] = t;
    }
    /* the frame counter starts here, to the byte: a byte temporary lies right behind a
     * local that ends on an odd place (temp_new; probe TS02 "bytloc") */
    em->real_base = top;
}

/* The words of the list whose first statement is s get their temporary: the lowest free
 * word made for a word (from the fence of local subroutines up), else a new one; marked
 * 3, which no statement gives back. */
static void hidden_take(emitter *em, const ir_stmt *s)
{
    const ir_hidden *h;
    int i, k;
    for (h = em->rt->hidden, i = 0; h; h = h->next, i++) {
        if (h->at != s || em->hid_slot[i] != -1)
            continue;
        /* (the selector byte of a CASE is always a new temporary: TS02 "twosel" has the
         * two selectors of one routine at B.40B and B.41B; a word takes the lowest free
         * word. Both are the same rule in PLANC-500 G - the first free one of the same
         * size - because its selector byte, taken out of the list, is never free.) */
        for (k = em->temp_floor; k < em->max_temps; k++)
            if (!em->slot[k] && em->slot_size[k] == h->size && h->kind != IRH_FOR_LIST)
                break;
        if (k >= em->max_temps)
            k = temp_new(em, (int)h->size, h->kind == IRH_SET_TEMP || h->kind == IRH_NEW_DESC ? 1 : 3);
        /* a word of a set operator is an ordinary temporary of the statement: the next
         * statement that does not keep the pool gives it back (ir.h, IRH_SET_TEMP) */
        em->slot[k] = h->kind == IRH_SET_TEMP || h->kind == IRH_NEW_DESC ? 1 : 3;
        em->hid_slot[i] = k;
        em->hid_real[i] = em->real_base + em->slot_at[k];
    }
}

/* The body of the routine (em->raw, len bytes) is added to the text with the true
 * offset in every "b.N": a temporary (N from TEMP_VIRTUAL up) and a word of the list
 * that was given a temporary. Gives em->raw back. */
/* The same for one piece of text (the routines declared inside the routine go through
 * here first, the rest of the body second: emit_unit). Gives nothing back. */
static void frame_rewrite_text(emitter *em, const ir_routine *rt, const char *text, size_t len)
{
    const char *p = text, *end = p + len, *run = p;
    while (p && p < end) {
        const char *q;
        unsigned long n = 0, to;
        const ir_hidden *h;
        int i, known = 0;
        char num[32];
        if (!(p[0] == 'b' && p + 2 < end && p[1] == '.' && p[2] >= '0' && p[2] <= '9' &&
              (p == text || !((p[-1] >= 'a' && p[-1] <= 'z') ||
                                 (p[-1] >= 'A' && p[-1] <= 'Z') ||
                                 (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_')))) {
            p++;
            continue;
        }
        for (q = p + 2; q < end && *q >= '0' && *q <= '9'; q++)
            n = n * 10 + (unsigned long)(*q - '0');
        to = n;
        if (n >= TEMP_VIRTUAL) {
            /* a temporary: of the body, or of a routine declared inside the routine */
            unsigned long region = (n - TEMP_VIRTUAL) / TEMP_REGION;
            to = (region ? em->reg_real[region - 1] : em->real_base) +
                 (n - TEMP_VIRTUAL) % TEMP_REGION;
            known = 1;
        } else {
            for (h = rt->hidden, i = 0; h && !known; h = h->next, i++)
                if (em->hid_slot[i] != -2 && n >= h->offset && n < h->offset + h->size) {
                    if (em->hid_slot[i] < 0)
                        limit_hit("a word of the frame the front end made is used in "
                                  "front of the statement that makes it");
                    to = em->hid_real[i] + (n - h->offset);
                    known = 1;
                }
            if (!known && em->nregions) {
                /* a word the front end placed behind the temporaries of a routine
                 * declared inside the routine lies that much higher (frame_plan) */
                long shift = 0;
                for (i = 0; i < em->nregions; i++)
                    if (em->reg_fe_end[i] <= n)
                        shift += em->reg_delta[i];
                if (shift) {
                    to = (unsigned long)((long)n + shift);
                    known = 1;
                }
            }
        }
        if (known) {
            grow(&em->text, &em->len, &em->cap, run, (size_t)(p - run));
            snprintf(num, sizeof num, "b.%lu", to);
            grow(&em->text, &em->len, &em->cap, num, strlen(num));
            run = q;
        }
        p = q;
    }
    if (run && run < end)
        grow(&em->text, &em->len, &em->cap, run, (size_t)(end - run));
}

static void frame_rewrite(emitter *em, const ir_routine *rt, size_t len)
{
    frame_rewrite_text(em, rt, em->raw, len);
    free(em->raw);
    em->raw = NULL;
    free(em->hid_slot);
    em->hid_slot = NULL;
    free(em->hid_region);
    em->hid_region = NULL;
    free(em->hid_real);
    em->hid_real = NULL;
}

static void gen_statement_old(emitter *em, const ir_stmt *s)
{
    char a[96], b[96];

    switch (s->kind) {
    case IRS_EVAL:
        if (s->e)
            gen_effect(em, s->e);
        return;
    case IRS_OUTPUT_INT:
    case IRS_OUTPUT_BOOL:
    case IRS_OUTPUT_TEXT:
        gen_output(em, s);
        return;
    case IRS_LABEL:
        out(em, "L%d:\n", em->label_base + s->label);
        return;
    case IRS_JUMP:
        out(em, "        go L%d\n", em->label_base + s->label);          /* CP 6.2 */
        return;
    case IRS_JUMP_UNLESS:
    case IRS_JUMP_IF:
        snprintf(a, sizeof a, "L%d", em->label_base + s->label);
        gen_jump(em, s->e, a, s->kind == IRS_JUMP_IF);
        return;
    case IRS_LOOP_UP:
    case IRS_LOOP_DOWN:
        /* X LOOPI index,limit,back / X LOOPD (CP 6.5; ND5 7437-7475, 7519-7546). The
         * distance is written in the two-byte form: the assembler does not pick one. */
        out(em, "        %s %s %s,%s,L%d:h\n", ty(s->e->size),
            s->kind == IRS_LOOP_UP ? "loopi" : "loopd", operand(s->e, a, sizeof a),
            operand(s->e2, b, sizeof b), em->label_base + s->label);
        return;
    case IRS_RETURN:
        if (s->e)
            gen(em, s->e);
        if (em->rt->is_main)            /* the program ends (probe BE23; CP 2.1) */
            out(em, "        call 0xf8000000,$0\n");
        else
            leave(em, "ret");                                            /* CP 2.2 */
        return;
    case IRS_ERRETURN:
        gen(em, s->e);
        leave(em, "retk");                                               /* CP 2.2 */
        return;
    case IRS_SUB_END:
        /* what follows may call the subroutine with temporaries in use: it starts
         * above the ones the subroutine used */
        if (em->handler_depth && em->handler_depth == em->sub_depth) {
            /* the end of a handler: see IRS_SUB_ENTRY below */
            if (em->handler_high > em->temp_floor)
                em->temp_floor = em->handler_high;
            em->handler_depth = 0;
        } else if (em->sub_depth > 0 && em->sub_kind[em->sub_depth - 1] == 2)
            ;                           /* the body of a FOR over a list: no fence */
        else
            em->temp_floor = em->max_temps;
        if (em->sub_depth > 0)
            em->sub_depth--;
        return;
    case IRS_SUB_ENTRY:
        /* ENTD and L =: B.x: the return address into a slot of the frame (CP 2.4). The
         * subroutine gets temporaries of its own, above all that were used before it. */
        if (em->sub_depth >= (int)sizeof em->sub_kind)
            limit_hit("more local subroutines inside each other than the back end has "
                      "room for");
        em->sub_kind[em->sub_depth++] =
            (unsigned char)(s->e ? 1 : for_list_slot(em, s->slot) ? 2 : 0);
        /*
         * A HANDLER MAY USE THE TEMPORARIES THE CODE IN FRONT OF IT USED
         *
         * Rule: the body of an ON ... ENDON handler (s->e set) starts with the same
         *   free temporaries as the code in front of it; only the code BEHIND it
         *   starts above the words the handler took for part results.
         * Why: PLANC-500 G has one pool for a whole routine (0800B6D1) and no fence
         *   at all. Ours needs one where two pieces of code can be at work at the same
         *   time in one frame: a handler is called from the statements behind its
         *   ENDON (while one of their part results may wait in the frame), never from
         *   one in front of its ON. So the words used in front are free for it, and
         *   the words it uses for part results are kept from the code behind it.
         * Evidence: tests/oracle/be FL01, routine "hand" - the second handler's
         *   L =: B.50B takes the word the part result of line 46 had; FL02, routine
         *   "hlimit" (a FOR limit inside a handler takes the lowest free word).
         * Limit: a handler body with a part result that waits over a call makes the
         *   code behind it start one word higher than PLANC-500 G's, which lets both
         *   use the same word (not measured whether its program goes wrong there).
         *   (A routine inside a routine does not come here since round ten: it has a
         *   pool of temporaries of its own - nested_statement, frame_plan; probe NR01.)
         *
         * THE BODY OF A FOR OVER A LIST HAS NO FENCE AT ALL
         *
         * Rule: the body of a FOR over a list of values uses the same temporaries as
         *   the code in front of it and behind it.
         * Why: that is PLANC-500 G's one pool; and it is safe here, because the body
         *   is called only by the statements of its own FOR head (IRS_SUB_CALL), which
         *   hold no part result while it runs.
         * Evidence: tests/oracle/be FL02, routine "lst" - the part result in front of
         *   the FOR, the one in its body and the one behind it are all W1 =: B.50B;
         *   FL03, routine "lstp".
         */
        if (s->e && !em->handler_depth) {
            em->handler_depth = em->sub_depth;
            em->handler_high = em->temp_floor;
        } else if (em->sub_kind[em->sub_depth - 1] == 2)
            ;
        else
            em->temp_floor = em->max_temps;
        out(em, "L%d:\n", em->label_base + s->label);
        out(em, "        entd\n");
        out(em, "        l =: b.%lu\n", (unsigned long)s->slot);
        if (s->e)                       /* a handler: W1 =: B.14B, the error value (CP 6.7) */
            out(em, "        w1 =: %s\n", operand(s->e, a, sizeof a));
        return;
    case IRS_CASE:
        /* never comes here: the register memory writes it (regs.inc, val_statement) */
        return;
    case IRS_FATAL:
        /* CALL handler,0B or CALL #FATA,0B; no IF K RET follows (CP 6.6, 6.7 line 26) */
        if (s->handler)
            out(em, "        call L%d,$0\n", em->label_base + s->handler - 1);
        else
            out(em, "        call ndlib_FATA,$0\n");
        return;
    case IRS_SUB_CALL:
        out(em, "        call L%d,$0\n", em->label_base + s->label);     /* CP 6.5 */
        return;
    case IRS_SUB_RETURN:
        if (s->e)
            gen(em, s->e);
        if (s->label)
            out(em, "        clrk\n");                                   /* CP 2.4 */
        out(em, "        jumpg b.%lu\n", (unsigned long)s->slot);
        return;
    }
}

/*
 * ONE STATEMENT
 *
 * Rule: a statement the register memory knows is written by regs.inc (val_statement). Every
 *   other statement is written by the old code above, between two fences: before it every
 *   part result is saved and everything the registers were known to hold is forgotten, and
 *   after it everything is forgotten again.
 * Why: the old code works in register 1, uses the others and R as it likes, and stores
 *   through pointers and into array elements; nothing the tables say can be trusted across
 *   it. PLANC-500 G has no such fence - its whole code generator knows the tables - so the
 *   statements that go the old way are correct and are not always its bytes (BUGS.md C8,
 *   C9, C10).
 * Limit: do not take a fence away to gain bytes. A statement kind may leave the old code
 *   only when what it writes into is told to the tables (write_note in regs.inc).
 * (The routine is gen_statement_1, behind the code for a routine declared inside a
 * routine that follows here.)
 */
static void gen_statement_1(emitter *em, const ir_stmt *s);

/* 1 if s is where a routine declared inside the routine starts: a local subroutine that
 * is no handler (s->e) and no body of a FOR over a list. */
static int nested_entry(const emitter *em, const ir_stmt *s)
{
    return s && s->kind == IRS_SUB_ENTRY && !s->e && !for_list_slot(em, s->slot);
}

/* The routine declared inside em->rt whose return address lies in `slot`, or NULL. */
static const ir_routine *nested_of(const emitter *em, uint32_t slot)
{
    size_t i;
    for (i = 0; i < em->unit->nroutines; i++)
        if (em->unit->routines[i].outer == em->rt && em->unit->routines[i].sub_slot == slot)
            return &em->unit->routines[i];
    return NULL;
}

/*
 * A ROUTINE DECLARED INSIDE A ROUTINE (CP 2.4)
 *
 * Rule: its code is written by the register memory like the code of any routine:
 *       ENTD; L =: B.slot                   the entry; nothing is known in the registers
 *       ...statements...
 *       value into W1; CLRK; JUMPG B.slot   "value RETURN"
 *       CLRK; JUMPG B.slot                  RETURN without a value, and ENDROUTINE - but
 *                                           an ENDROUTINE right behind a RETURN writes
 *                                           nothing, as in a routine of the module
 *   and the jump the front end puts around it, with its label, is not written: the code
 *   lies in front of the entry of the routine around it (emit_unit has that rule), where
 *   nothing runs into it.
 * Why: PLANC-500 G. Until round ten these statements went through the old code between
 *   two fences: every value was loaded again in register 1, and a second CLRK; JUMPG
 *   stood behind a closing RETURN.
 * Evidence: tests/oracle/gen GEN07 - "q + x =: y; y + p RETURN" is W1 := B.44B;
 *   W1 + B.34B; W1 =: B.54B; W1 + B.24B; CLRK; JUMPG B.40B and the ENTD of the next
 *   routine follows at once (program 4B to 20B); "7 =: x" then ENDROUTINE is W MOVE 7B,
 *   B.34B; CLRK; JUMPG B.60B. tests/oracle/be BE15 lines 24 to 31.
 * Limit: behind the ENDROUTINE of such a routine nothing is known in the registers
 *   here; no statement can stand in front of such a routine (PLANC-500 G: ILLEGAL
 *   SYNTAX "ROUTINE", measured in round ten with a throw-away probe), so nothing was
 *   known in front of it either. The temporaries: frame_plan.
 */
/* The pool of temporaries is empty: at the entry and at the end of a routine declared
 * inside the routine (frame_plan). */
static void pool_reset(emitter *em)
{
    memset(em->slot, 0, sizeof em->slot);
    memset(em->slot_size, 0, sizeof em->slot_size);
    memset(em->slot_at, 0, sizeof em->slot_at);
    em->temps = em->max_temps = em->temp_floor = 0;
    em->temp_top = 0;
    rm_of(em)->ndesc = 0;
}

static int nested_statement(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    int inside = em->sub_depth > 0 && em->sub_kind[em->sub_depth - 1] == 0;
    value v;

    if (s->kind == IRS_JUMP && nested_entry(em, s->next)) {
        if (em->nests >= NEST_MAX)
            limit_hit("more routines declared inside one routine than the back end has "
                      "room for");
        em->nest_from[em->nests] = em->len;
        return 1;                       /* the jump around it is not written */
    }
    if (s == em->nest_skip) {
        em->nest_skip = NULL;
        return 1;                       /* nor is the label that jump went to */
    }
    if (nested_entry(em, s)) {
        if (em->sub_depth >= (int)sizeof em->sub_kind)
            limit_hit("more local subroutines inside each other than the back end has "
                      "room for");
        em->sub_kind[em->sub_depth++] = 0;
        /* a pool of temporaries of its own, right behind its locals (frame_plan) */
        pool_reset(em);
        em->temp_base = TEMP_VIRTUAL + (uint32_t)(em->nests + 1) * TEMP_REGION;
        em->reg_real[em->nests] =
            (uint32_t)((long)em->reg_fe_base[em->nests] + em->shift_so_far);
        em->real_base = em->reg_real[em->nests];
        forget_everything(em);
        rm->go_pos = -1;
        out(em, "L%d:\n", em->label_base + s->label);
        out(em, "        entd\n");
        out(em, "        l =: b.%lu\n", (unsigned long)s->slot);
        return 1;
    }
    if (!inside)
        return 0;
    if (s->kind == IRS_SUB_RETURN) {
        const ir_routine *in = nested_of(em, s->slot);
        if (s->e) {
            /* as IRS_RETURN in val_statement: the value is forced into W1 */
            eval_src(em, s->e, &v);
            if (in && in->out_size)
                narrow_const(&v, in->out_size);
            load_value(em, &v, E_W1);
            consume(em, &v);
            rm->ent[E_W1].kind = WH_NONE;
            rm->ent[E_W1].val = NULL;
        } else if (s->next && s->next->kind == IRS_SUB_END && em->prev &&
                   em->prev->kind == IRS_SUB_RETURN)
            return 1;                   /* ENDROUTINE right behind a RETURN */
        if (s->label)
            out(em, "        clrk\n");                                   /* CP 2.4 */
        out(em, "        jumpg b.%lu\n", (unsigned long)s->slot);
        return 1;
    }
    if (s->kind == IRS_SUB_END) {
        long delta = (long)((em->real_base + em->temp_top + 3u) / 4u * 4u) -
                     ((long)em->reg_fe_end[em->nests] + em->shift_so_far);
        em->reg_delta[em->nests] = delta;
        em->shift_so_far += delta;
        pool_reset(em);                 /* the body, or the next such routine: empty */
        em->temp_base = TEMP_VIRTUAL;
        em->real_base = (uint32_t)((long)em->body_top + em->shift_so_far);
        em->sub_depth--;
        forget_everything(em);
        rm->go_pos = -1;
        em->nest_to[em->nests++] = em->len;
        if (s->next && s->next->kind == IRS_LABEL)
            em->nest_skip = s->next;
        return 1;
    }
    return 0;
}

/* One statement of the body (emit_unit); em->prev is the statement before it. */
static void gen_statement(emitter *em, const ir_stmt *s)
{
    gen_statement_1(em, s);
    em->prev = s;
}

static void gen_statement_1(emitter *em, const ir_stmt *s)
{
    limit_line = s->line;               /* for the message of limit_hit */
    statement_begin(em, s->keep_temps);
    hidden_take(em, s);                 /* a word the front end made comes to life here */
    if (nested_statement(em, s))
        return;
    if (val_statement(em, s))
        return;
    /*
     * THE END OF A HANDLER FORGETS NOTHING BY ITSELF
     *
     * Rule: "CLRK; JUMPG B.x" at the ENDON of a handler leaves the tables as the handler
     *   body left them. The label that follows - where the GO around the handler lands -
     *   then keeps what is the same at that GO and here (label_define), and a register
     *   that is empty at both keeps its STAMP: the registers the handler body used for
     *   part results are given out last behind it.
     * Why: PLANC-500 G. The routine that writes the end of a local subroutine without a
     *   value (it ends at 080140BD, in front of LOCNRET 080140BE) touches none of the
     *   three tables in the part that was read (08014053-080140BD: it only writes the
     *   pieces); the label is GENLDEF (0801A0F9), which clears an entry that differs
     *   from the label's record "with its stamp" and leaves the others.
     * Evidence: tests/oracle/be BE16, routine "tmp" (lines 32 to 35): behind a handler
     *   whose body worked in W1, the four sums of the RETURN take W2, W3, W4 and then
     *   W1 (program 413B to 441B). Until round eight ours forgot everything here, stamps
     *   too, and started with W1.
     * Limit: only a handler (sub_kind 1). The body of a FOR over a list ends with every
     *   entry and stamp cleared (GENFEND 08019D01) and keeps the fence. (A routine
     *   inside a routine is written by nested_statement since round ten and does not
     *   come here.) The start of the routine that ends at
     *   080140BD was not read. Keeping a stamp cannot change what a program computes;
     *   what is kept of the entries is only what the GO around the handler had too.
     */
    if ((s->kind == IRS_SUB_END || (s->kind == IRS_SUB_RETURN && !s->e)) &&
        em->sub_depth > 0 && em->sub_kind[em->sub_depth - 1] == 1) {
        gen_statement_old(em, s);
        return;
    }
    fence(em);
    gen_statement_old(em, s);
    forget_everything(em);
    if (s->kind == IRS_OUTPUT_INT || s->kind == IRS_OUTPUT_BOOL || s->kind == IRS_OUTPUT_TEXT) {
        /* An OUTPUT the old code wrote ends with the CALL of the library, as every
         * OUTPUT does, and nothing is written behind it: W1 has the stamp GCALL gives
         * it (call_clobber in regs.inc, 08019D12-08019D41), so the next value goes to
         * W2. Probe tests/oracle/be BE33 lines 13 and 14: OUTPUT(1,'AL1',c) with c a
         * BYTES of the frame, then "s(k + 1) =: one" is W2 := k; W2 + 1B;
         * BY3 := IND(B.24B)(W2) - with every stamp cleared ours took W1 and BY2. A
         * stamp only picks the register; it cannot change what a program computes. */
        rm_of(em)->stamp[E_W1] = em->pos;
    }
    if (s->kind == IRS_SUB_ENTRY && s->e && is_place(s->e)) {
        /* a handler starts with W1 =: B.14B: W1 holds the error value (GENON 08014456).
         * The stamp of W1 is NOT set: GENON writes the store through ASSM (0801444D),
         * then the entry (08014456), and never touches the table of stamps (0800B720),
         * which the entry of the local subroutine has just cleared - so the first new
         * value inside a handler goes to W1 (probe tests/oracle/be FL02, "hlimit" line
         * 17: W1 := m; W1 + 1B; W1 =: B.50B. Until round six the stamp was set here and
         * that value went to W2). */
        remember(rm_of(em), E_W1, s->e);
    }
}

/* ---- data --------------------------------------------------------------------------- */

static void emit_bytes(emitter *em, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        if (i % 12 == 0)
            out(em, "%s        .byte ", i ? "\n" : "");
        else
            out(em, ", ");
        out(em, "%u", (unsigned)p[i]);
    }
    if (n)
        out(em, "\n");
}

/*
 * THE DATA-ELEMENTS OF THE MODULE
 *
 * Rule: the data-elements are written in the order of their PLACES, not in the order the
 *   intermediate form lists them; a constant without a name (ir.h, ir_var.nameless) is
 *   not written here at all.
 * Why: a data-element that was predeclared ("INTEGER : later?") is listed where it was
 *   first named and has its place where it was declared in full - PLANC-500 G gives it
 *   room at the full declaration, and so does the front end (place() in
 *   src/fe/layout.inc). This loop went through the list and took each offset as lying
 *   behind the one before: "later?", "user := 1", "later := 7" came out as a gap, 7, 1
 *   where the real object has 1, 7. A set constant of a statement lies among the
 *   literals of its routine (pool_const below).
 * Evidence: tests/oracle/dcl DCL10 lines 4 to 6 (real data 2270B: 1, 2274B: 7).
 * Limit: two data-elements never share a place here (an equivalence has no entry of its
 *   own); should two entries have the same offset they are written in list order.
 */
/*
 * A DATA-ELEMENT DECLARED BEHIND A ROUTINE LIES BEHIND THAT ROUTINE'S LITERALS
 *
 * Rule: emit_data(em, 0) writes the data-elements declared in front of the first routine,
 *   at the start of the module's data. emit_data(em, n) is called when routine number n
 *   of the module is finished and writes the data-elements declared between that routine
 *   and the next one behind everything the data area holds by then - the literals of the
 *   routines so far. Each starts on its own multiple of bytes (ir.h, ir_var.align).
 * Why: PLANC-500 G has ONE data counter. It gives a data-element room when it reads the
 *   declaration, and writes the literals of a routine at the routine's end. This emitter
 *   put every data-element of the module first; in the chat server and the chat client
 *   that was the first difference from the real bytes (data 27174B and 12464B), and
 *   every address behind it was another one.
 * Evidence: tests/oracle/dcl DL01 - "INTEGER : a" at 2264B, the literals of routine p at
 *   2270B to 2307B, then "INTEGER1 : k1" at 2310B and "BYTES : t1 := 'abc'" at 2311B, the
 *   literals of q from 2314B, "INTEGER : c := 7" at 2350B, "INTEGER1 : k2" at 2354B,
 *   nothing for routine r, "INTEGER2 : h1 := 9" at 2356B behind one zero byte, the
 *   literals of the main program at 2360B.
 * Limit: the places the front end gave (ir_var.offset) are those of a data area without
 *   literals between; this back end names every data-element by its label, never by that
 *   number, so the two need not agree - the host back end keeps the front end's places.
 *   Behind a routine a data-element is put on its multiple with ".align"; in front of the
 *   first routine the gaps are the front end's (the same thing, kept as it was).
 */
static void emit_data(emitter *em, uint32_t after)
{
    const ir_unit *u = em->unit;
    uint32_t pos = 0;
    size_t i, k, n = 0;
    const ir_var **order = malloc((u->nvars + 1) * sizeof *order);
    char *keep_text = em->text;
    size_t keep_len = em->len, keep_cap = em->cap;

    if (!order)
        limit_hit("out of memory");
    for (i = 0; i < u->nvars; i++) {    /* by place; equal places keep their list order */
        const ir_var *v = &u->vars[i];
        if (v->external || v->nameless || v->after != after)
            continue;
        for (k = n; k > 0 && order[k - 1]->offset > v->offset; k--)
            order[k] = order[k - 1];
        order[k] = v;
        n++;
    }
    if (after) {
        /* behind the literals written so far: into the same buffer they are kept in */
        if (!n) {
            free(order);
            return;
        }
        em->text = em->late;
        em->len = em->late_len;
        em->cap = em->late_cap;
    } else {
        out(em, "        .data\n");
        if (em->module)                 /* a further module starts on a whole word */
            out(em, "        .align 2\n"); /* 2**2 = four, see pool_flush */
    }
    for (i = 0; i < n; i++) {
        const ir_var *v = order[i];
        if (after) {
            if (v->align >= 4)
                out(em, "        .align 2\n");
            else if (v->align == 2)
                out(em, "        .align 1\n");
        } else if (v->offset > pos)                    /* the gap alignment leaves: zeros */
            out(em, "        .space %lu\n", (unsigned long)(v->offset - pos));
        if (v->exported) {              /* reached from other modules: link_name() */
            char ln[64];
            link_name(v->name, v->alias, ln, sizeof ln);
            out(em, "        .globl %s\n", ln);
            out(em, "%s:\n", ln);
        }
        out(em, "%s%s:\n", em->dp, v->name);
        if (v->init)
            emit_bytes(em, v->init, v->size);
        else
            out(em, "        .space %lu\n", (unsigned long)v->size);
        pos = v->offset + v->size;
    }
    if (after) {
        em->late = em->text;
        em->late_len = em->len;
        em->late_cap = em->cap;
        em->text = keep_text;
        em->len = keep_len;
        em->cap = keep_cap;
    }
    free(order);
    /* The string literals are not here: see "where string literals and descriptors lie"
     * at the head of the file. */
}

/* ---- the unit ----------------------------------------------------------------------- */

/* One module: its data, then its routines. */
static void emit_unit(emitter *em, const ir_unit *unit)
{
    size_t r;
    uint32_t routines_done = 0;     /* routines of the module written so far */

    em->unit = unit;
    free(em->text_done);
    em->text_done = calloc(unit->nstrings + 1, 1);
    free(em->const_done);
    em->const_done = calloc(unit->nvars + 1, 1);
    if (!em->text_done || !em->const_done)
        limit_hit("out of memory");
    if (em->module) {
        snprintf(em->dp, sizeof em->dp, "d%d_", em->module + 1);
        snprintf(em->pp, sizeof em->pp, "p%d_", em->module + 1);
    } else {
        strcpy(em->dp, "d_");
        strcpy(em->pp, "p_");
    }
    out(em, "# ND-500 code for PLANC module %s - made by the new PLANC compiler\n",
        unit->module);
    /* Every name that lies in another module is declared before it is used. nd500-as
     * takes a name it has not seen for an outside one by itself, but with such a name in
     * an expression it has a fault: "w1 =: LEN-4(r2)" with LEN neither defined nor
     * declared ends the assembler with a segmentation fault (any name that starts with a
     * capital L; docs/measurements/backend-2026-10-11.md section 4). Declared with .globl
     * the same line assembles, and the object holds the same undefined symbol.
     * This is BUGS.md C3; the fault is the assembler's (the pcc-nd500 repository) and is
     * not fixed there. It was found on the corpus program CHATVT, which imports
     * lenMbrRoom(1:16): our text for an element is LENMBRROOM-4(r2). For names that
     * assembled before, the object file is byte for byte the same with and without the
     * .globl line. Do not take these lines out as "not needed": they are needed for
     * every imported array whose name starts with L and whose lowest index is not 0. */
    {
        size_t i;
        char ln[64];
        for (i = 0; i < unit->nvars; i++)
            if (unit->vars[i].external || unit->vars[i].exported)
                out(em, "        .globl nddrf_%s\n",       /* N18: see var_name */
                    link_name(unit->vars[i].name, unit->vars[i].alias, ln, sizeof ln));
        for (i = 0; i < unit->nroutines; i++)
            if (unit->routines[i].external || unit->routines[i].exported)
                out(em, "        .globl ndref_%s\n",       /* N18: see var_name */
                    link_name(unit->routines[i].name, unit->routines[i].alias, ln, sizeof ln));
    }
    emit_data(em, 0);
    /*
     * THE ORDER MARKS (BUGS.md N18)
     *
     * Rule: local labels planc_syncN_d (in the data) and planc_syncN_t (in the text), N
     *   from 0 through the whole file, in pairs: the data written up to the _d mark lies
     *   in front of the text that follows the _t mark of the same number. One pair behind
     *   the data-elements in front of the first routine, one behind every routine and the
     *   data-elements declared behind it.
     * Why: PLANC-500 G writes data and code as ONE stream, so the real linker meets
     *   references and definitions in that order; the assembler's object has two areas
     *   and symbols in hash order. With the marks src/ndlink puts the stream together
     *   again. They are labels only: no byte of code or data.
     * Evidence / limit: as at var_name - docs/ndlink/link-information-format.md, probes
     *   LK01 to LK03; the name planc_sync is a contract with src/ndlink.
     */
    out(em, "planc_sync%u_d:\n", em->sync);             /* N18: the data up to here ... */
    /* nd500-as pads the code and the data of an object to an even length; the real
     * compiler's module has its true length (the smallest probe, GEN04: 23 bytes of code
     * from the real compiler, 24 from the assembler - one header byte in the :DOM). The
     * comment audit of 2026-10-12 wrote this down as an open difference. It is met
     * since, and not in the text written here: the object ends with the labels
     * planc_text_end and planc_data_end (nd500_emit below) and ndlink loads the true
     * length (aout_true_length in src/ndlink/link.c). The assembler's rounding itself
     * stays, BUGS.md C5. */
    out(em, "        .text\n");
    out(em, "planc_sync%u_t:\n", em->sync++);           /* N18: ... lies in front of this text */
    for (r = 0; r < unit->nroutines; r++) {
        const ir_routine *rt = &unit->routines[r];
        const ir_stmt *s;
        int ends_with_return = 0;
        char *head = em->text, *body;
        size_t head_len = em->len, head_cap = em->cap, body_len;
        uint32_t demand;

        if (rt->outer || rt->external)  /* inside the routine around it (CP 2.4), or in
                                           another module (CP 1.6) */
            continue;
        /* The body is made first, into a buffer of its own: the stack demand that the
         * entry instruction states is only known when the body is done. */
        em->head = head;                /* kept where the way out after a limit finds it */
        em->text = NULL;
        em->len = em->cap = 0;
        em->rt = rt;
        em->temps = em->max_temps = em->temp_floor = 0;
        /* the frame up to real_base is the front end's (CP 2.3); a temporary is
         * written with an offset from TEMP_VIRTUAL up until the body is done */
        frame_plan(em, rt);
        em->temp_base = TEMP_VIRTUAL;
        routine_begin(em, rt);          /* the register memory starts empty (regs.inc) */
        em->nests = 0;
        em->nest_skip = NULL;
        em->prev = NULL;
        for (s = rt->body; s; s = s->next) {
            gen_statement(em, s);
            /* a CASE written as a jump through a table: the compares and jumps that say
             * the same are left out (ir.h, IRS_CASE; regs.inc, val_statement) */
            if (s->kind == IRS_CASE && s->chain_end)
                s = s->chain_end;
            pool_flush(em);
            ends_with_return = s->kind == IRS_RETURN || s->kind == IRS_ERRETURN;
        }
        body = em->text;
        body_len = em->len;
        em->head = NULL;                /* the head is the text again */
        em->text = head;
        em->len = head_len;
        em->cap = head_cap;
        demand = (em->real_base + em->temp_top + 3u) / 4u * 4u;   /* temp_new */

        /*
         * A ROUTINE INSIDE A ROUTINE LIES IN FRONT OF THE ENTRY OF THE ROUTINE AROUND IT
         *
         * Rule: the code of every routine declared inside this one is taken out of the
         *   body and written first, in the order declared; then the entry instruction
         *   (ENTS, ENTM or INIT) with the name of the routine; then the rest of the body.
         * Why: PLANC-500 G writes code as it reads the source, and the entry instruction
         *   of a routine is written at its first statement - behind the routines declared
         *   in it. Ours put them behind the entry with a GO around each: the same
         *   program, two bytes more per routine and every address behind it another one.
         * Evidence: tests/oracle/gen GEN07 - program 0B ENTD (inner), 20B ENTD (in2), 33B
         *   ENTS of "outer", and CALL outer from the main program goes to 33B;
         *   tests/oracle/be BE15 (72B and 112B ENTD, 155B ENTS of "nest").
         * How: nested_statement notes where the text of each such routine starts and
         *   ends in the body (nest_from, nest_to); here the pieces are put together.
         * Limit: only the place of the code moves; no instruction is another one.
         */
        em->pre = NULL;
        if (em->nests) {
            size_t pre_len = 0, keep = 0, at = 0;
            int k;
            for (k = 0; k < em->nests; k++)
                pre_len += em->nest_to[k] - em->nest_from[k];
            em->pre = malloc(pre_len + 1);
            if (!em->pre) {
                em->raw = body;         /* given back by the way out */
                limit_hit("out of memory");
            }
            pre_len = 0;
            for (k = 0; k < em->nests; k++) {
                size_t n = em->nest_to[k] - em->nest_from[k];
                memcpy(em->pre + pre_len, body + em->nest_from[k], n);
                pre_len += n;
                memmove(body + keep, body + at, em->nest_from[k] - at);
                keep += em->nest_from[k] - at;
                at = em->nest_to[k];
            }
            memmove(body + keep, body + at, body_len - at);
            body_len = keep + (body_len - at);
            em->raw = body;             /* given back by the way out after a limit */
            frame_rewrite_text(em, rt, em->pre, pre_len);
            em->raw = NULL;
            free(em->pre);
            em->pre = NULL;
        }

        if (rt->is_main) {
            out(em, "        .globl planc_start\n");
            out(em, "planc_start:\n");
            out(em, "%s%s:\n", em->pp, rt->name);
            /* PROGRAM + INISTACK are one instruction, INIT: the stack array, the stack
             * demand of the main program as a word, the size of the array as a halfword
             * (CP 2.1). */
            out(em, "        init %s%s,$%lu:w,$%lu:%s\n", em->dp, rt->stack->name, (unsigned long)demand,
                (unsigned long)rt->stack->size, rt->stack->size <= 32767 ? "h" : "w");
        } else {
            /* ENTS with the stack demand as a word constant; a routine with an in-value
             * stores it on entry (CP 2.2) */
            if (rt->exported) {         /* called from other modules: link_name() */
                char ln[64];
                link_name(rt->name, rt->alias, ln, sizeof ln);
                out(em, "        .globl %s\n", ln);
                out(em, "%s:\n", ln);
            }
            out(em, "%s%s:\n", em->pp, rt->name);
            if (rt->stack) {
                /* a stack of its own: ENTM with the array, the stack demand and the
                 * size of the array, as INIT has them (CP 2.1, probe GEN34); then the
                 * parameters and the value slot are fetched from where the caller put
                 * them (probe BE28) */
                out(em, "        entm %s%s,$%lu:w,$%lu:%s\n", em->dp, rt->stack->name,
                    (unsigned long)demand, (unsigned long)rt->stack->size,
                    rt->stack->size <= 32767 ? "h" : "w");
                if (rt->param_bytes) {
                    out(em, "        r := b.0\n");
                    out(em, "        r := r.8\n");
                    out(em, "        by bmove r.20,b.20,$%lu\n", (unsigned long)rt->param_bytes);
                }
            } else
                out(em, "        ents $%lu:w\n", (unsigned long)demand);
            if (rt->in_slot >= 0)
                out(em, "        %s =: b.%ld\n", r1(rt->in_size), (long)rt->in_slot);
        }
        em->raw = body;                 /* given back by frame_rewrite, or by the way
                                           out after a limit */
        frame_rewrite(em, rt, body_len);
        if (rt->is_main)
            out(em, "        call 0xf8000000,$0\n");     /* the end of the program (CP 2.1) */
        else if (!ends_with_return && !rt->end_unreached)
            leave(em, "ret");                            /* ENDROUTINE (CP 2.2) */
        /* (rt->end_unreached: the routine ends with a CASE no way leads out of - ir.h,
         * and case_never_falls_out in src/fe/lower.c; probe BE09 line 32) */
        /*
         * NO SECOND RET AFTER A CLOSING RETURN
         *
         * Rule: when the last statement of a routine is "value RETURN" or ERRETURN, the
         *   ENDROUTINE that follows writes nothing.
         * Why: PLANC-500 G writes the RET (or RETK) of that statement and goes straight
         *   on to the next routine; this emitter wrote a second RET that no path
         *   reaches, one byte that moved every routine after it.
         * Evidence: tests/bytes/golden - BE06 line 18, BE02 line 25, BE19 line 26, BE28
         *   line 10, DCL30 line 11, GEN12: the ENTS (or INIT) of the next routine stands
         *   where ours had the second RET.
         * Limit: only when the RETURN is the very last statement of the routine in the
         *   intermediate form. A RETURN inside an IF at the end is followed by a jump
         *   target, so the RET of ENDROUTINE stays - as in the real listings (BE04 line
         *   5). How the real compiler knows (a "cannot be reached" mark of its own, or
         *   the same test) was not read in its code.
         */
        em->label_base += rt->nlabels;
        /* the data-elements declared between this routine and the next: emit_data */
        emit_data(em, ++routines_done);
        {                               /* N18: text up to here, then data up to here
                                           (THE ORDER MARKS above) */
            char mark[48];
            out(em, "planc_sync%u_t:\n", em->sync);
            snprintf(mark, sizeof mark, "planc_sync%u_d:\n", em->sync++);
            grow(&em->late, &em->late_len, &em->late_cap, mark, strlen(mark));
        }
    }
    /* the literals and descriptors of this module's code, behind its data-elements */
    if (em->late_len) {
        out(em, "        .data\n");
        grow(&em->text, &em->len, &em->cap, em->late, em->late_len);
        em->late_len = 0;
    }
    em->string_base += unit->nstrings;
    em->module++;
}

char *nd500_emit(const ir_unit *unit, size_t *len)
{
    static emitter ems;                 /* static: it must keep its value over the longjmp */
    emitter *em = &ems;

    memset(em, 0, sizeof *em);
    sym_em = em;
    limit_line = 0;
    limit_armed = 1;
    if (setjmp(limit_way_back)) {
        /* a limit of the back end was hit (limit_hit): the message is printed; give
         * the buffers back and end the compile of this file */
        limit_armed = 0;
        free(em->text);
        free(em->head);                 /* set aside while a routine body was made */
        free(em->raw);                  /* the body frame_rewrite was reading */
        free(em->pre);                  /* the routines inside the routine being written */
        free(em->hid_slot);
        free(em->hid_region);
        free(em->hid_real);
        free(em->late);
        free(em->pend_text);
        free(em->pend_desc);
        free(em->text_done);
        free(em->const_done);
        if (em->rm) {
            free(em->rm->lab);
            free(em->rm->ptr);
            while (em->rm->ncases > 0)
                free(em->rm->cases[--em->rm->ncases].text);
            free(em->rm);
        }
        memset(em, 0, sizeof *em);
        if (len)
            *len = 0;
        return NULL;
    }
    for (; unit; unit = unit->next)
        emit_unit(em, unit);
    /*
     * WHERE THE CODE AND THE DATA END
     *
     * Rule: the object says where its text and its data end, with the two labels
     *   planc_text_end and planc_data_end (not global).
     * Why: nd500-as rounds both parts up to an even length with a zero byte; the real
     *   compiler's module has its true length. ndlink reads the two labels and loads the
     *   true length (src/ndlink/link.c, AOUT_TEXT_END_SYMBOL - the whole story is there).
     * Evidence: GEN04 - program size 24 in our domain, 23 in the real one, before this.
     * Limit: they must stay the last thing in each part; nothing may be written after
     *   them. BUGS.md C5 (the assembler's rounding itself is not ours to change).
     */
    out(em, "        .text\nplanc_text_end:\n        .data\nplanc_data_end:\n");
    if (em->rm) {
        free(em->rm->lab);
        free(em->rm->ptr);
    }
    free(em->rm);
    free(em->late);
    free(em->pend_text);
    free(em->pend_desc);
    free(em->text_done);
    free(em->const_done);
    /*
     * THE SIZE OF EVERY JUMP
     *
     * Rule: the finished text goes through nd500_size_jumps() (jumps.c), which writes
     *   ":b" (one-byte distance) or ":h" (two-byte distance) on every GO, IF .. GO,
     *   LOOPI and LOOPD. A size the code above wrote on a jump is replaced there.
     * Why: nd500-as does not choose the form, and PLANC-500 G chooses by a method of its
     *   own - two windows of 127 bytes over the code as it is made - that is not "short
     *   whenever the distance fits". The method, where it was read in the real compiler
     *   and the probes that confirm it (JMP01 to JMP05) stand at the head of jumps.c.
     * Limit: the pass must know the length of every line of the text part. A line whose
     *   form it does not know ends the compiler here with that line in the message:
     *   assemble the new form, add its row to the tables of jumps.c, never guess a
     *   length. The pass only picks sizes of jumps; it cannot change what a program
     *   computes. BUGS.md C7 (a jump over more than 32767 bytes is refused).
     */
    {
        char   why[700];
        size_t sized_len = 0;
        char  *sized = nd500_size_jumps(em->text, em->len, &sized_len, why, sizeof why);
        if (!sized) {
            /* A line the pass cannot size is a fault of this back end, and it ends the
             * COMPILE, not the process: the message says which line, no text is given
             * back and the driver ends with a non-zero status. Until 2026-10-12 this
             * was abort() - a signal, exit 134 - found with probe DCL11, where a
             * data-element declared twice had a label the pass could not read. */
            fprintf(stderr, "%s\n", why);
            free(em->text);
            if (len)
                *len = 0;
            return NULL;
        }
        free(em->text);
        em->text = sized;
        em->len = sized_len;
    }
    if (len)
        *len = em->len;
    return em->text;
}
