/*
 * emit.c - ND-500 back end: the intermediate form (src/planc/ir/ir.h) to assembly text for the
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
 *   Since round fifteen EVERY statement is written by the register memory (regs.inc,
 *         val_statement; a routine declared inside a routine by nested_statement below).
 *         The old statement and expression code of this file (gen(), gen_statement_old and
 *         the two fences) is gone: a statement or an expression the register memory does
 *         not write stops the compile by name (limit_hit). Where the bytes still differ
 *         from the real compiler's the differences are written ones, held to exact places
 *         (tests/bytes/OPEN, BUGS.md C8, C9, C10, C12).
 *   Owner rule (2026-10-13): ours always does what the real compiler does, and the difference
 *   from the manual is written down (docs/be-nd500/byte-differences.md). Probe BE08 is
 *   copied: "w =: u1" then "u1 =: w" with u1 an INTEGER RANGE (0:255) and w = 300 prints 300,
 *   as the real program does, where the manual's cut on the store gives 44 (section 26).
 *
 * HOW A VALUE IS HELD (the register memory's own account is at the head of regs.inc)
 *   A narrow load fills the rest of the register with zeros (ND5 2718, 4183); widening by
 *   sign is the instruction WCONV / HCONV (ND5 9330). What must live longer than the
 *   statement that made it goes into a temporary of the frame.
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
 *   MUST STAY IN STEP WITH the host back end, src/planc/be-c/emit_c.c (where it places the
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

#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEMP_SLOTS 256 /* words of temporaries one routine may have */
#define NEST_MAX   64  /* routines declared inside one routine */

/* While the body of a routine is written, a temporary of the frame is written with an
 * offset from this number up; the true offsets are put in when the body is done
 * (frame_rewrite, "THE WORDS OF THE FRAME THE FRONT END MADE"). No frame is this big. */
#define TEMP_VIRTUAL 0x40000000
/* The temporaries of a routine declared inside the routine are a pool of their own
 * (frame_plan, "THE TEMPORARIES OF A ROUTINE DECLARED INSIDE A ROUTINE"): those of the
 * n-th such routine are written from TEMP_VIRTUAL + (n + 1) * TEMP_REGION up. */
#define TEMP_REGION 0x00400000

/* Where the facts for a host program go (nd500_emit_facts; src/planc/ir/ir_facts.h), or NULL.
 * Defined again in front of regs.inc, which writes most of them. */
static ir_facts *fact_sink;

struct regmem; /* the register memory: regs.inc */

typedef struct
{
    char *text;
    size_t len, cap;
    int64_t pos; /* instructions written so far: the "stamp" of the
                                       register memory is taken from it (regs.inc) */
    struct regmem *rm;
    uint8_t slot[TEMP_SLOTS];      /* per temporary of the frame, in the order they
                                       were made: 1 while in use (2: a descriptor
                                       temporary, regs.inc desc_take; 3: one that is never
                                       given back - hidden_take below, and the value of a
                                       fill, regs.inc val_fill) */
    uint8_t slot_size[TEMP_SLOTS]; /* its bytes: 1, 2, 4 for a value, 8 for the
                                       string descriptor of a fill, 12 for an array
                                       descriptor (temp_new) */
    uint32_t slot_at[TEMP_SLOTS];  /* where it lies: bytes from real_base (temp_new) */
    uint32_t temp_top;             /* the frame counter: bytes from real_base to the
                                       first byte behind every temporary made so far */
    uint32_t real_base;            /* where the temporaries of this frame really start:
                                       temp_base is TEMP_VIRTUAL while a body is written */
    int *hid_slot;                 /* per entry of rt->hidden, in list order: the
                                       temporary word it was given; -1: it will get one
                                       at its statement; -2: it stays where the front end
                                       put it (frame_plan) */
    int *hid_region;               /* per entry: -1 a word of the body, else the number
                                       of the routine declared inside the routine whose
                                       statements use it (frame_plan) */
    uint32_t *hid_real;            /* per entry that was given a temporary: its true
                                       offset in the frame (hidden_take) */
    /* The routines declared inside the routine being written, in the order declared
     * (frame_plan): the slot of the return address, where the front end's frame of each
     * ends below the words of the list (fe_base) and with them (fe_end), where its
     * temporaries really start, and by how many bytes its temporaries move everything
     * the front end placed behind it. */
    int nregions;
    uint32_t reg_slot[NEST_MAX], reg_fe_base[NEST_MAX], reg_fe_end[NEST_MAX];
    uint32_t reg_real[NEST_MAX];
    int64_t reg_delta[NEST_MAX];
    int64_t shift_so_far; /* the sum of reg_delta of the routines written */
    uint32_t body_top;    /* where the front end's frame ends below the words
                                       of the list that belong to the body */
    int sub_depth;        /* local subroutines open at this point of the body */
    uint8_t sub_kind[64]; /* per open local subroutine: 0 a routine inside a
                                       routine (or one this file is not told about), 1 a
                                       handler, 2 the body of a FOR over a list */
    int handler_depth;    /* sub_depth inside the handler being written, or 0 */
    char *raw;            /* the body of the routine as it was written, while
                                       frame_rewrite makes the final text of it; kept here
                                       so that the way out after a limit gives it back */
    const ir_unit *unit;
    int module;           /* number of the module in the file, from 0 */
    char dp[16], pp[16];  /* what the names of data-elements and routines of
                                       this module start with: d_ and p_, d2_ and p2_ ...
                                       Room for the longest number an int prints as (11
                                       characters with its sign), the letter, the
                                       underline and the closing zero: with 12 bytes GCC
                                       16 said, rightly, that the text could be cut. */
    size_t string_base;   /* number of the first s_n of this module */
    const ir_routine *rt; /* the routine being written */
    int label_base;       /* number of the first Ln of this routine */
    int own_labels;       /* Mn made so far */
    uint32_t temp_base;   /* where the temporaries of this frame start */
    int temps, max_temps; /* max_temps: temporaries made so far in the frame
                                       of the routine (entries of slot[]) */
    int temp_floor;       /* the first temporary this stretch of code may use:
                                       a local subroutine and the code that calls it run
                                       in the same frame and must not share any */
    int descriptors;      /* vd_n made so far */
    char *late;           /* data that is written after the data-elements of the
                                       module: the literals and descriptors of the code */
    size_t late_len, late_cap;
    unsigned sync;   /* N18: the number of the next pair of order marks
                                       (emit_unit, "THE ORDER MARKS") */
    unsigned store;  /* N21: the number of the next pair of storage marks
                                       (emit_space, "THE STORAGE AND LATE MARKS") */
    unsigned late_n; /* N21: the number of the next late-value mark (late_mark) */
    unsigned nested_ends; /* N21: the number of the next end mark of a nested routine */
    unsigned mains;       /* PROGRAMs of this module written so far (write_entry) */
    char *head;      /* the text written before the routine whose body is
                                       being made: emit_unit sets it aside here (not in a
                                       local) so that the way out after a limit of the back
                                       end (limit_hit, nd500_emit) can give it back. NULL
                                       when no body is being made. Found as a leak of the
                                       unit case be_nd500.limits. */
    char *pend_text; /* the characters of the statement being written */
    size_t pend_text_len, pend_text_cap;
    int64_t pend_last; /* the literal pooled last into pend_text (pool_text) */
    int debug;         /* -g: a line entry in front of the code of each source line */
    uint32_t dbg_last; /* -g: the line of the entry written last (0: none yet in this piece) */
    const char *dbg_src; /* nd500_emit_src: the source file of the N_SO stab, or NULL: no
                            name stabs (emit.h) */
    char *pend_desc;   /* its descriptors */
    size_t pend_desc_len, pend_desc_cap;
    uint8_t *text_done;  /* per string literal of the module: 1 when its
                                       characters have been written */
    uint8_t *const_done; /* per data-element of the module: 1 when the bytes of
                                       a constant without a name have been written
                                       (pool_const) */
    /* The routines declared inside the routine being written (emit_unit, "A ROUTINE
     * INSIDE A ROUTINE LIES IN FRONT OF THE ENTRY OF THE ROUTINE AROUND IT"): where the
     * text of each starts and ends in the body, in bytes of em->text. */
    size_t nest_from[NEST_MAX], nest_to[NEST_MAX];
    int nest_top[NEST_MAX];     /* per piece: 1 when no other piece holds it */
    int npieces;                /* entries of the three tables that are in use: ONE
                                       piece for every routine declared inside the routine
                                       at ANY depth, in the order the routines END (the
                                       innermost first - the order PLANC-500 G writes
                                       them in, probe LR04) */
    size_t nest_open[NEST_MAX]; /* where the text of each routine still open started,
                                       the outermost first */
    int nopen;                  /* routines declared inside the routine that are open */
    /* Per routine still open (index nopen-1 is the innermost): the number its temporaries
     * are kept by (reg_real), where the front end's frame of it ends, and where its
     * temporaries start in the front end's frame (before the shift). The routines of the
     * first level have their numbers and places from frame_plan; one that stands inside
     * another (depth 2 and deeper) gets a number behind those and its place from the
     * slot of the routine declared next to it (inner_fe_end). */
    int open_id[NEST_MAX];
    uint32_t open_fe_end[NEST_MAX], open_base[NEST_MAX];
    int next_id; /* the next free number for a routine at depth 2 or more */
    /* the shift of what stands behind a routine at depth 2 or more (as reg_delta) */
    int nin;
    uint32_t in_end[NEST_MAX];
    int64_t in_delta[NEST_MAX];
    int nests;                /* routines of the FIRST level that have ended: the
                                       number of the one now open, which the registers
                                       and temporaries of frame_plan are kept by */
    const ir_stmt *nest_skip; /* the label the front end's jump around such a routine
                                       goes to: neither the jump nor the label is written */
    const ir_stmt *prev;      /* the statement written before the present one, or
                                       NULL at the start of a routine */
    char *pre;                /* the text of those routines while emit_unit puts it
                                       in front of the entry; kept here so that the way
                                       out after a limit gives it back */
} emitter;

/*
 * A LIMIT OF THE BACK END ITSELF IS A COMPILE ERROR, NOT THE END OF THE PROCESS
 *
 * Rule: when a table of this back end is full - temporaries of one routine, registers,
 *   indexed operands of one statement, CASE statements inside each other - or a construct
 *   is met that is not built, that is an error of the compile: one message that names the
 *   limit and the source line, and the compile goes on with the next statement, as
 *   PLANC-500 G goes on after an error and reports every one (tests/oracle/be BE25.diag:
 *   five "*** ERROR" lines, then "19 LINES COMPILED.       5 DIAGNOSTICS."). At the end
 *   nd500_emit gives no text when any limit was hit, a summary line gives the count, and
 *   the driver ends with a non-zero status.
 * Why: these six places printed a message and called abort(), which ends the PROCESS
 *   with a signal (exit 134). A compiler that is linked into another program (the unit
 *   tests, the language server) must never do that (BUGS.md C14). Until 2026-12-20 the
 *   way back was a longjmp to nd500_emit; on Windows the unwind of that longjmp read a
 *   wrong unwind entry GCC 16.2.0 writes for nd500_emit and crashed about one run in ten
 *   (BUGS.md B37). There is no jump out any more: limit_hit records and returns, and
 *   every caller leaves its tables and buffers in a safe state after it.
 * How: limit_hit counts the error and keeps its message; a second limit in the SAME
 *   statement is not counted (it follows from the first: the statement's code is already
 *   wrong). Out of memory ends the compile at once: limit_out_of_memory is set, grow()
 *   writes nothing more, and the loops over statements, routines and units stop. A routine
 *   in which a limit was hit is not put together (routine_text): its text is thrown away.
 * Evidence: tests/unit/test_be_nd500.c, "limits" - one case per limit, and
 *   "limits_go_on" - two limits in two statements, both reported.
 * Limit: no probe and no corpus program reaches any of them. The numbers can be set
 *   lower for the tests (nd500_emit_test_limits); nothing else may call that. The summary
 *   line is ours: the back end does not know how many lines the front end read, so it
 *   is not PLANC-500 G's LINES COMPILED line.
 */
static uint32_t limit_line; /* the source line of the statement being written */
static int limit_temp_words = TEMP_SLOTS;
static int limit_indexed = 64;
static int limit_case_depth = 64;
static int limit_registers = 4;
static int64_t limit_allocs = -1; /* tests: this many more buffer growths work */

static char limit_text[2000];   /* the messages of the limits hit, one line each */
static int limit_count;         /* limits hit in this run of nd500_emit */
static int limit_in_statement;  /* 1: a limit was hit in the statement being written */
static int limit_out_of_memory; /* 1: memory ran out; nothing more is written */
static int limit_stop_routine;  /* 1: a table that spans statements is full (routines inside
                                   the routine, local subroutines, CASE statements): the
                                   rest of this routine is not written (make_body) */

static void limit_hit(const char *what)
{
    char one[400];
    size_t used;
    if (limit_in_statement)
    {
        return; /* the first limit of this statement is the one reported */
    }
    limit_in_statement = 1;
    if (limit_line)
    {
        snprintf(one, sizeof one, "nd500 back end: %s (source line %" PRIu64 ")", what,
                 (uint64_t)limit_line);
    }
    else
    {
        snprintf(one, sizeof one, "nd500 back end: %s", what);
    }
    fprintf(stderr, "%s\n", one);
    limit_count++;
    used = strlen(limit_text);
    if (used + strlen(one) + 2 < sizeof limit_text)
    {
        snprintf(limit_text + used, sizeof limit_text - used, "%s%s", used ? "\n" : "", one);
    }
}

/* limit_hit for a table that spans statements: going on in this routine would build on
 * an entry that was never made, so the statements left in it are skipped. */
static void limit_routine(const char *what)
{
    limit_hit(what);
    limit_stop_routine = 1;
}

/* limit_hit for memory that ran out: the compile ends (see above). */
static void limit_memory(void)
{
    if (!limit_out_of_memory)
    {
        limit_in_statement = 0; /* always reported, even behind another limit */
        limit_hit("out of memory");
    }
    limit_out_of_memory = 1;
}

/* The result of an snprintf that wrote an operand text: when the text did not fit it
 * was cut and the assembler line would be wrong, so it is a limit. The cut text still
 * ends with its NUL (snprintf), so the caller may go on with it.
 * (GCC 16 -Wformat-truncation, BUGS.md H10: a symbol of 95 characters plus "(r2)" does
 * not fit in 96. PLANC names are at most 10 characters, so no program reaches this.) */
static void operand_fits(int n, size_t cap)
{
    if (n < 0 || (size_t)n >= cap)
    {
        limit_hit("an operand text is longer than its buffer");
    }
}

const char *nd500_emit_last_limit(void)
{
    return limit_text;
}

int nd500_emit_limit_count(void)
{
    return limit_count;
}

void nd500_emit_test_limits(int temp_words, int indexed, int case_depth, int registers,
                            int64_t allocs)
{
    limit_temp_words = temp_words > 0 && temp_words <= TEMP_SLOTS ? temp_words : TEMP_SLOTS;
    limit_indexed = indexed > 0 && indexed <= 64 ? indexed : 64;
    limit_case_depth = case_depth > 0 && case_depth <= 64 ? case_depth : 64;
    limit_registers = registers >= 0 && registers <= 4 ? registers : 4;
    limit_allocs = allocs;
}

static void grow(char **buf, size_t *len, size_t *cap, const char *s, size_t n)
{
    if (limit_out_of_memory)
    {
        return; /* the compile ends: nothing more is written */
    }
    if (*len + n + 1 > *cap)
    {
        char *more = NULL;
        if (limit_allocs != 0)
        {
            more = realloc(*buf, (*len + n + 1) * 2);
        }
        if (limit_allocs > 0)
        {
            limit_allocs--;
        }
        if (!more)
        {
            limit_memory(); /* *buf is still the caller's to free, and unchanged */
            return;
        }
        *buf = more;
        *cap = (*len + n + 1) * 2;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = 0;
}

/*
 * AN INSTRUCTION WITH AN 8-BYTE (REAL8) CONSTANT, WRITTEN AS ITS BYTES
 *
 * Rule: the constant operand of a D instruction is the byte CC and the eight bytes of the
 *   double, high word first. nd500-as can write that operand only from decimal text that it
 *   converts through the host's 53-bit double, so the low bits of the ND double (55 bits)
 *   come out wrong ("d move $3.14159,y" ends in B8 where PLANC-500 G has B9). The whole
 *   instruction is written as .byte lines instead, with a .long for the address of a
 *   symbol so that the address keeps its relocation (as raw_jump in jumps.c does for a
 *   far jump). The operand text is "$d8:" and 16 hexadecimal digits (regs.inc, src_text).
 * Encoding (each read from objects assembled by nd500-as, 2026-10-19):
 *   opcode:  d move c,X 2C;  d comp2 X,Y 40;  d add2 X,c FC 57;  d sub2 FC 5C;  d mul2 FC 61;
 *            d div2 FC 66;  dK := c 14+K-1;  dK + c 5C+K-1;  dK - c 68+K-1;  dK * c 74+K-1;
 *            dK / c E8+K-1;  dK comp c 3C+K-1
 *   operand: rK  D0+K-1;   b.n  40+n/4 (n a multiple of 4 up to 252), C1 n (up to 255),
 *            C2 hi lo;   r.n  80+n/4 (same rule), C9 n, CA hi lo;   NAME+-k  C4 and a .long;
 *            NAME+-k(rK)  E0+K-1 and a .long;   b.n(rK)  D4+K-1 and n (up to 255), D8+K-1
 *            and two bytes.
 *   constant: CC and 8 bytes.
 * Evidence: the real objects of tests/oracle/real RL15, RL19, RL21 (start values), RD64 are
 *   matched byte for byte by tests/bytes.
 * Limit: any other operand form or mnemonic stops the compile by name.
 */
typedef struct
{
    char text[4096]; /* a POLY of forty data-elements writes about 2000 characters */
    size_t len;
    unsigned char pend[64];
    int npend;
} rawbuf;

static void raw_flush(rawbuf *r)
{
    int i;

    if (!r->npend)
    {
        return;
    }
    r->len += (size_t)snprintf(r->text + r->len, sizeof r->text - r->len, "        .byte ");
    for (i = 0; i < r->npend; i++)
    {
        r->len += (size_t)snprintf(r->text + r->len, sizeof r->text - r->len, "%s0x%02x",
                                   i ? "," : "", r->pend[i]);
    }
    r->len += (size_t)snprintf(r->text + r->len, sizeof r->text - r->len, "\n");
    r->npend = 0;
}

static void raw_byte(rawbuf *r, unsigned v)
{
    if (r->npend >= (int)sizeof r->pend)
    {
        raw_flush(r);
    }
    r->pend[r->npend++] = (unsigned char)(v & 0xFFu);
}

static void raw_long(rawbuf *r, const char *sym)
{
    raw_flush(r);
    r->len += (size_t)snprintf(r->text + r->len, sizeof r->text - r->len, "        .long %s\n",
                               sym);
}

/* One operand (not the constant) as bytes. Returns 0 for a form that is not known. */
static int raw_operand(rawbuf *r, const char *s)
{
    char name[96];
    size_t n = strlen(s);
    unsigned long v;
    char *end;
    int k = 0;

    if (n == 2 && s[0] == 'r' && s[1] >= '1' && s[1] <= '4')
    {
        raw_byte(r, 0xD0u + (unsigned)(s[1] - '1'));
        return 1;
    }
    if (n > 2 && (s[0] == 'b' || s[0] == 'r') && s[1] == '.' && s[2] >= '0' && s[2] <= '9')
    {
        const int is_b = s[0] == 'b';
        v = strtoul(s + 2, &end, 10);
        if (*end == '(' && end[1] == 'r' && end[2] >= '1' && end[2] <= '4' && end[3] == ')' &&
            end[4] == 0 && is_b)
        {
            /* b.n(rK): the index register first */
            k = end[2] - '1';
            if (v <= 255)
            {
                raw_byte(r, 0xD4u + (unsigned)k);
                raw_byte(r, (unsigned)v);
                return 1;
            }
            if (v <= 65535)
            {
                raw_byte(r, 0xD8u + (unsigned)k);
                raw_byte(r, (unsigned)(v >> 8));
                raw_byte(r, (unsigned)(v & 0xFFu));
                return 1;
            }
            return 0;
        }
        if (*end != 0)
        {
            return 0;
        }
        if (v <= 252 && v % 4 == 0)
        {
            raw_byte(r, (is_b ? 0x40u : 0x80u) + (unsigned)(v / 4));
        }
        else if (v <= 255)
        {
            raw_byte(r, is_b ? 0xC1u : 0xC9u);
            raw_byte(r, (unsigned)v);
        }
        else if (v <= 65535)
        {
            raw_byte(r, is_b ? 0xC2u : 0xCAu);
            raw_byte(r, (unsigned)(v >> 8));
            raw_byte(r, (unsigned)(v & 0xFFu));
        }
        else
        {
            return 0;
        }
        return 1;
    }
    /* NAME, NAME+k, NAME-k, and the same with (rK) */
    if (!(s[0] == '_' || (s[0] >= 'a' && s[0] <= 'z') || (s[0] >= 'A' && s[0] <= 'Z')) ||
        n >= sizeof name)
    {
        return 0;
    }
    memcpy(name, s, n + 1);
    if (n > 4 && name[n - 4] == '(' && name[n - 3] == 'r' && name[n - 2] >= '1' &&
        name[n - 2] <= '4' && name[n - 1] == ')')
    {
        k = name[n - 2] - '1';
        name[n - 4] = 0;
        raw_byte(r, 0xE0u + (unsigned)k);
    }
    else
    {
        raw_byte(r, 0xC4u);
    }
    raw_long(r, name);
    return 1;
}

/* The constant "$d8:HHHHHHHHLLLLLLLL" as CC and eight bytes. */
static int raw_const(rawbuf *r, const char *s)
{
    int i;

    if (strncmp(s, "$d8:", 4) != 0 || strlen(s) != 20)
    {
        return 0;
    }
    raw_byte(r, 0xCCu);
    for (i = 0; i < 8; i++)
    {
        char two[3];
        two[0] = s[4 + 2 * i];
        two[1] = s[5 + 2 * i];
        two[2] = 0;
        raw_byte(r, (unsigned)strtoul(two, NULL, 16));
    }
    return 1;
}

/* Splits "a,b" into two operands (no comma inside an operand text). */
static int raw_split(char *ops, char **a, char **b)
{
    char *c = strchr(ops, ',');

    *a = ops;
    *b = NULL;
    if (c)
    {
        *c = 0;
        *b = c + 1;
    }
    return 1;
}

/* "d <op> a,b" : the two-operand double forms (move, comp2, add2 ... div2). Writes the
 * opcode bytes and both operands into r; 0 when the form is not known. */
static int raw_d8_dd(rawbuf *r, const char *w2, char *a, char *b)
{
    unsigned char op[2];
    int nop = 1;
    int const_first = 0;

    if (strcmp(w2, "move") == 0)
    {
        op[0] = 0x2C;
        const_first = 1;
    }
    else if (strcmp(w2, "comp2") == 0)
    {
        op[0] = 0x40;
        const_first = a && strncmp(a, "$d8:", 4) == 0;
    }
    else if (strcmp(w2, "add2") == 0 || strcmp(w2, "sub2") == 0 ||
             strcmp(w2, "mul2") == 0 || strcmp(w2, "div2") == 0)
    {
        op[0] = 0xFC;
        op[1] = strcmp(w2, "add2") == 0   ? 0x57
                : strcmp(w2, "sub2") == 0 ? 0x5C
                : strcmp(w2, "mul2") == 0 ? 0x61
                                          : 0x66;
        nop = 2;
    }
    else
    {
        return 0;
    }
    if (!a || !b)
    {
        return 0;
    }
    raw_byte(r, op[0]);
    if (nop == 2)
    {
        raw_byte(r, op[1]);
    }
    if (const_first)
    {
        if (!raw_const(r, a) || !raw_operand(r, b))
        {
            return 0;
        }
    }
    else if (!raw_operand(r, a) || !raw_const(r, b))
    {
        return 0;
    }
    return 1;
}

/* "dK <op> const" : the register-with-constant double forms (:= + - * / comp). */
static int raw_d8_reg(rawbuf *r, int reg, const char *w2, char *a)
{
    unsigned char op;

    if (strcmp(w2, ":=") == 0)
    {
        op = (unsigned char)(0x14 + reg);
    }
    else if (strcmp(w2, "+") == 0)
    {
        op = (unsigned char)(0x5C + reg);
    }
    else if (strcmp(w2, "-") == 0)
    {
        op = (unsigned char)(0x68 + reg);
    }
    else if (strcmp(w2, "*") == 0)
    {
        op = (unsigned char)(0x74 + reg);
    }
    else if (strcmp(w2, "/") == 0)
    {
        op = (unsigned char)(0xE8 + reg);
    }
    else if (strcmp(w2, "comp") == 0)
    {
        op = (unsigned char)(0x3C + reg);
    }
    else
    {
        return 0;
    }
    raw_byte(r, op);
    return raw_const(r, a);
}

/* `line` (one assembler line, no newline) has an operand "$d8:..." : the bytes of the
 * instruction as text for the assembler, or NULL when the form is not known. */
static const char *raw_d8_line(const char *line, rawbuf *r)
{
    char buf[256];
    char *w1;
    char *w2;
    char *ops;
    char *a;
    char *b;

    r->len = 0;
    r->npend = 0;
    r->text[0] = 0;
    if (strlen(line) >= sizeof buf)
    {
        return NULL;
    }
    snprintf(buf, sizeof buf, "%s", line);
    w1 = buf;
    while (*w1 == ' ')
    {
        w1++;
    }
    w2 = strchr(w1, ' ');
    if (!w2)
    {
        return NULL;
    }
    *w2++ = 0;
    ops = strchr(w2, ' ');
    if (!ops)
    {
        return NULL;
    }
    *ops++ = 0;
    raw_split(ops, &a, &b);
    if (strcmp(w1, "d") == 0)
    {
        if (!raw_d8_dd(r, w2, a, b))
        {
            return NULL;
        }
    }
    else if (w1[0] == 'd' && w1[1] >= '1' && w1[1] <= '4' && w1[2] == 0 && a && !b)
    {
        if (!raw_d8_reg(r, w1[1] - '1', w2, a))
        {
            return NULL;
        }
    }
    else
    {
        return NULL;
    }
    raw_flush(r);
    return r->text;
}

/*
 * A STRING WORD, BLADDR OR RLADDR WITH A LONG CONSTANT IN ITS WRITTEN PLACE, AND THE
 * 1987 WORDS, AS BYTES
 *
 * Rule: "BY SMVTR a,b,n" (also SMVTU SCOTR SSCAN SSPAN, and SCOPT a,b,n,c) and
 *   "TY BLADDR n", "TY RLADDR n" (TY = W H BY F D) with a number in any place: PLANC-500 G
 *   writes every number as raw_number does - one byte (n & 3F) from -32 to 31, CD and one
 *   byte to -128 and 127, CE and two bytes to 16 bits, CF and four bytes beyond - in the
 *   written place and in the places that are read alike. nd500-as refuses a constant in
 *   the written place ("Operand 3 - invalid type", "Operand 1 - invalid type"), so a line
 *   with any number is written as .byte lines, with a .long for the address of a symbol
 *   (as raw_d8_line); a line with no number is left to nd500-as.
 * Opcodes: the bytes nd500-as writes for the same word with a symbol in that place:
 *   by smvtr FD 74, smvtu FD 75, scotr FD AD, sscan FD B1, sspan FD B2, scopt FD BF;
 *   bladdr: w FD 63, h FD 37, by FC BC, f FD 63, d FD 38;
 *   rladdr: w BE, h FC B1, by FC 5A, f BE, d FC B2.
 * Evidence: probes tests/oracle/pre ASP71 (every line above with 500, and 70000, -200,
 *   -40000), ASP83 (5, -3, 100, -100 in the written place of every word and letter:
 *   05, 3D, CD 64, CD 9C) and ASP84 (5, 100, -100, 500, 70000 in the places that are
 *   read, SCOPT's fourth too), the real objects in tests/bytes/golden, matched byte for
 *   byte by bytes_nd500.
 * The 1987 words, which neither nd500-as nor the real ND-500 Assembler 2.15 knows
 *   (docs/measurements/asm500-unknown-words-2026-12-05.md), with the three operands
 *   PLANC-500 G takes and no constant: W PLCCN FF FD, W NCPLC FF FE, BY WHOLE FE 9D,
 *   BY RHOLE FE 9E, BY MHOLE FE 9F, BY SSMOV FE 77, each operand a data-element of the
 *   module (C4 and its address).
 *   Evidence: probe tests/oracle/pre ASP51 (three INTEGERs of the module), the opcodes
 *   read from the real object tests/bytes/golden/ASP51.NRF and matched by bytes_nd500.
 *   Each operand of a 1987 word can also be a local or a parameter (b.n: 40+n/4, as
 *   raw_operand), a W register (D0+K-1) and a number (raw_number: one byte from -32 to
 *   31, CD and one byte to -128 and 127, CE and two bytes to 16 bits, CF and four
 *   beyond), in every place; probe ASP74 (the real object, matched by bytes_nd500:
 *   "W PLCCN x,y,p" FF FD 46 47 45, "W PLCCN W1,W2,W3" FF FD D0 D1 D2, "W PLCCN 5,aa,bb"
 *   FF FD 05 C4 .., "BY WHOLE aa,-3,bb" .. 3D .., "W NCPLC 100,.." CD 64, 500 CE 01 F4,
 *   70000 CF 00 01 11 70, -200 CE FF 38). Which register letter each place takes is
 *   decided in the front end (src/planc/fe/asm500.inc a5_1987_register).
 * The register words REXT WEXT (W) and AREMB AMODB (W H BY), "W1 REXT n", "H2 AREMB a,b":
 *   nd500-as knows REXT and WEXT but the jump pass has no length for them; it does not
 *   know AREMB and AMODB. Two opcode bytes, the second one plus the register number less
 *   one: W REXT FF E8, W WEXT FF EC, W AREMB FF B8, H AREMB FF B4, BY AREMB FF B0,
 *   W AMODB FF C4, H AMODB FF C0, BY AMODB FF BC (W1 to W4 FF E8 to FF EB ...). The
 *   operands as for the 1987 words: a data-element of the module, a local, a parameter,
 *   a register of the letter of the instruction, a number.
 *   Evidence: probes ASP75 and ASP77 (every word with each of the four registers; the
 *   numbers -3, 5, 100, -200, 500, 70000), the real objects in tests/bytes/golden,
 *   matched by bytes_nd500. nd500-as writes the same bytes for REXT and WEXT.
 * POLY, "F1 POLY x,m,cm,...,c0": nd500-as does not know it. Two opcode bytes, Fn FC E0 to
 *   FC E3, Dn FC E4 to FC E7 (ND-05.009.4 section 12.3: 0FCE0H+(n-1), 0FCE4H+(n-1)), then
 *   every operand as for the 1987 words, in the order written: a data-element of the module
 *   (C4 and its address), a local or a parameter (40+n/4), a register (D0+K-1, the same
 *   byte for F2 and D2 as for W2), a number (raw_number). The degree m is one more operand,
 *   a data-element there too; PLANC-500 G writes no more and no fewer operands than are
 *   written, whatever m is.
 *   Evidence: probes ASP80 and ASP82, the real objects in tests/bytes/golden, matched by
 *   bytes_nd500 ("F1 POLY fa,2,fb,fc,fd" FC E0 C4 .. 02 C4 .. C4 .. C4 ..; "D1 POLY
 *   da,1,D2,dc" FC E4 C4 .. 01 D1 C4 ..; "F1 POLY x,1,fb,p" FC E0 46 01 C4 .. 45;
 *   "F2 POLY fa,1,500,70000" FC E1 C4 .. 01 CE 01 F4 CF 00 01 11 70; "F4 POLY fa,100,fb"
 *   FC E3 C4 .. CD 64 C4 ..).
 * A record alone as an operand reaches this as a data-element (d_NAME or b.n; the
 *   lowering writes its address or frame place, probes ASP88, ASP91 "W PLCCN g,n,n", ASP92).
 * Limit: an indexed place is not measured: the line is returned NULL and stays as it is (the
 *   jump pass stops on it by name); an element never reaches this, the front end gives
 *   SYNTAX ERROR IN GENERAL OPERAND for it (ASP29, ASP87). A type letter
 *   other than BY on a string word is OPERATION NOT RECOGNIZED on PLANC-500 G and in the
 *   front end (probe ASP85), so it never reaches this.
 */
/* A number "$n" (with ":h" or ":w" behind it, asm_size_written_constants) as bytes: one
 * byte (n & 3F) from -32 to 31, CD n to -128 and 127, CE and two bytes to 16 bits, CF and
 * four bytes beyond (probes ASP74, ASP77). Returns 0 for any other text. */
static int raw_number(rawbuf *r, const char *s)
{
    char *end = NULL;
    /* long long, not long: long is 32 bits on Windows, where (long)UINT32_MAX is -1 and
     * every positive number was refused (GitHub windows-x64 run of 813b4b095) */
    long long v;
    uint32_t u;

    if (s[0] != '$' || !((s[1] >= '0' && s[1] <= '9') || s[1] == '-'))
    {
        return 0;
    }
    v = strtoll(s + 1, &end, 10);
    if (end == s + 1 || (*end != 0 && strcmp(end, ":h") != 0 && strcmp(end, ":w") != 0) ||
        v < INT32_MIN || v > (long long)UINT32_MAX)
    {
        return 0;
    }
    u = (uint32_t)v;
    if (v >= -32 && v <= 31)
    {
        raw_byte(r, u & 0x3Fu);
    }
    else if (v >= -128 && v <= 127)
    {
        raw_byte(r, 0xCDu);
        raw_byte(r, u & 0xFFu);
    }
    else if (v >= -32768 && v <= 32767)
    {
        raw_byte(r, 0xCEu);
        raw_byte(r, (u >> 8) & 0xFFu);
        raw_byte(r, u & 0xFFu);
    }
    else
    {
        raw_byte(r, 0xCFu);
        raw_byte(r, u >> 24);
        raw_byte(r, (u >> 16) & 0xFFu);
        raw_byte(r, (u >> 8) & 0xFFu);
        raw_byte(r, u & 0xFFu);
    }
    return 1;
}

/* The most operands of one line raw_long_written_line writes (POLY, src/planc/fe/asm500.inc
 * A5_MAX_POLY_OPS; forty measured, probe ASP122) */
#define RAW_MAX_OPS 40

static const char *raw_long_written_line(const char *line, rawbuf *r)
{
    static const struct
    {
        const char *ty;
        const char *word;
        unsigned char op[2];
        int nop;   /* opcode bytes */
        int nops;  /* operands; 0: from two to RAW_MAX_OPS (POLY) */
        int place; /* the written place, from 0; -1: any operand (1987 and register words) */
        int reg;   /* 1: the first word is a register ("w1"), its number less one is added
                    * to the last opcode byte */
    } rows[] = {
        {"by", "smvtr", {0xFD, 0x74}, 2, 3, 2, 0}, {"by", "smvtu", {0xFD, 0x75}, 2, 3, 2, 0},
        {"by", "scotr", {0xFD, 0xAD}, 2, 3, 2, 0}, {"by", "sscan", {0xFD, 0xB1}, 2, 3, 2, 0},
        {"by", "sspan", {0xFD, 0xB2}, 2, 3, 2, 0}, {"by", "scopt", {0xFD, 0xBF}, 2, 4, 2, 0},
        {"w", "bladdr", {0xFD, 0x63}, 2, 1, 0, 0}, {"h", "bladdr", {0xFD, 0x37}, 2, 1, 0, 0},
        {"by", "bladdr", {0xFC, 0xBC}, 2, 1, 0, 0}, {"f", "bladdr", {0xFD, 0x63}, 2, 1, 0, 0},
        {"d", "bladdr", {0xFD, 0x38}, 2, 1, 0, 0}, {"w", "rladdr", {0xBE, 0}, 1, 1, 0, 0},
        {"h", "rladdr", {0xFC, 0xB1}, 2, 1, 0, 0}, {"by", "rladdr", {0xFC, 0x5A}, 2, 1, 0, 0},
        {"f", "rladdr", {0xBE, 0}, 1, 1, 0, 0},    {"d", "rladdr", {0xFC, 0xB2}, 2, 1, 0, 0},
        /* the 1987 words, any operand (place -1) */
        {"w", "plccn", {0xFF, 0xFD}, 2, 3, -1, 0}, {"w", "ncplc", {0xFF, 0xFE}, 2, 3, -1, 0},
        {"by", "whole", {0xFE, 0x9D}, 2, 3, -1, 0}, {"by", "rhole", {0xFE, 0x9E}, 2, 3, -1, 0},
        {"by", "mhole", {0xFE, 0x9F}, 2, 3, -1, 0}, {"by", "ssmov", {0xFE, 0x77}, 2, 3, -1, 0},
        /* the register words, register 1 (probes ASP75, ASP77) */
        {"w", "rext", {0xFF, 0xE8}, 2, 1, -1, 1},  {"w", "wext", {0xFF, 0xEC}, 2, 1, -1, 1},
        {"w", "aremb", {0xFF, 0xB8}, 2, 2, -1, 1}, {"h", "aremb", {0xFF, 0xB4}, 2, 2, -1, 1},
        {"by", "aremb", {0xFF, 0xB0}, 2, 2, -1, 1}, {"w", "amodb", {0xFF, 0xC4}, 2, 2, -1, 1},
        {"h", "amodb", {0xFF, 0xC0}, 2, 2, -1, 1}, {"by", "amodb", {0xFF, 0xBC}, 2, 2, -1, 1},
        /* F and D LIND and CIND, registers 1 to 4: nd500-as refuses them ("wrong data type
         * specifier prefix"), PLANC-500 G writes FF D0+(n-1) F LIND, FF D4 D LIND, FF D8 F
         * CIND, FF DC D CIND, then the three operands (probe ASP127, every register, the
         * real object; ASP125; ASP134: locals, a parameter, numbers of every size) */
        {"f", "lind", {0xFF, 0xD0}, 2, 3, -1, 1},  {"d", "lind", {0xFF, 0xD4}, 2, 3, -1, 1},
        {"f", "cind", {0xFF, 0xD8}, 2, 3, -1, 1},  {"d", "cind", {0xFF, 0xDC}, 2, 3, -1, 1},
        /* POLY, register 1 (probes ASP80, ASP82); nops 0: two to forty operands (ASP109,
         * ASP117, ASP122: every operand written in order, as for nine) */
        {"f", "poly", {0xFC, 0xE0}, 2, 0, -1, 1},  {"d", "poly", {0xFC, 0xE4}, 2, 0, -1, 1}};
    unsigned regno = 0;
    char buf[1024];
    char *ops[RAW_MAX_OPS];
    char *w1;
    char *w2;
    char *p;
    int n = 0;
    int has_number = 0;
    size_t i;
    int k;

    r->len = 0;
    r->npend = 0;
    r->text[0] = 0;
    if (strlen(line) >= sizeof buf)
    {
        return NULL;
    }
    snprintf(buf, sizeof buf, "%s", line);
    w1 = buf;
    while (*w1 == ' ')
    {
        w1++;
    }
    w2 = strchr(w1, ' ');
    if (!w2)
    {
        return NULL;
    }
    *w2++ = 0;
    p = strchr(w2, ' ');
    if (!p)
    {
        return NULL;
    }
    *p++ = 0;
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        size_t tl = strlen(rows[i].ty);
        if (rows[i].reg)
        {
            /* "w1" to "w4": the letter and one register digit */
            if (strncmp(rows[i].ty, w1, tl) == 0 && w1[tl] >= '1' && w1[tl] <= '4' &&
                w1[tl + 1] == 0 && strcmp(rows[i].word, w2) == 0)
            {
                regno = (unsigned)(w1[tl] - '1');
                break;
            }
        }
        else if (strcmp(rows[i].ty, w1) == 0 && strcmp(rows[i].word, w2) == 0)
        {
            break;
        }
    }
    if (i == sizeof rows / sizeof rows[0])
    {
        return NULL;
    }
    /* the operands: no comma inside one (the forms raw_operand takes have none) */
    while (p && n < RAW_MAX_OPS)
    {
        ops[n++] = p;
        p = strchr(p, ',');
        if (p)
        {
            *p++ = 0;
        }
    }
    if (p || (rows[i].nops ? n != rows[i].nops : n < 2))
    {
        return NULL;
    }
    for (k = 0; k < n; k++)
    {
        if (rows[i].place < 0)
        {
            /* a 1987 or register word: the measured kinds (ASP51, ASP74, ASP75, ASP77) -
             * a data-element of the module (d_NAME), a local or a parameter (b.n), a
             * register (rK), a number ($n) */
            const char *o = ops[k];
            if (!(strncmp(o, "d_", 2) == 0 || (o[0] == 'b' && o[1] == '.') ||
                  (o[0] == 'r' && o[1] >= '1' && o[1] <= '4' && o[2] == 0) || o[0] == '$'))
            {
                return NULL;
            }
            if (strchr(o, '(') != NULL)
            {
                return NULL; /* an indexed place: not measured */
            }
            continue;
        }
        if (ops[k][0] == '$')
        {
            has_number = 1;
        }
    }
    /* a string word, BLADDR or RLADDR with no number: nd500-as writes it */
    if (rows[i].place >= 0 && !has_number)
    {
        return NULL;
    }
    {
        raw_byte(r, rows[i].op[0]);
        if (rows[i].nop == 2)
        {
            raw_byte(r, rows[i].op[1] + regno); /* regno is 0 but for a register word */
        }
        for (k = 0; k < n; k++)
        {
            if (ops[k][0] == '$')
            {
                /* every place, the written one too: ASP71, ASP74, ASP83, ASP84 */
                if (!raw_number(r, ops[k]))
                {
                    return NULL;
                }
            }
            else if (!raw_operand(r, ops[k]))
            {
                return NULL;
            }
        }
    }
    raw_flush(r);
    return r->text;
}

/*
 * THE INLINE ASSEMBLY WORDS OF ONE NAME WITH OPERANDS, AS BYTES ("rphs d_N", "call d_N,$5",
 * "entd"; src/planc/fe/asm500.inc a5_plain_form)
 *
 * Rule: the opcode (one or two bytes), then each operand in order: an INTEGER data-element of
 *   the module as C4 and its address (.long), a number as raw_number writes it (05, CD 64,
 *   CF 00 01 11 70). The first operand of CALL, ENTF and ENTFN is written with no operand
 *   byte: the address alone, or a number as four bytes ("ENTF 5" DD 00 00 00 05, "ENTF -3"
 *   DD FF FF FF FD, "CALL 5,m" C3 00 00 00 05 C4 ..). nd500-as is not used for these.
 * Opcodes (read from the real object): RPHS FF F5, WPHS FF F4, SREGBL FF F7, LREGBL FF F6,
 *   SCNTXT FF F9, JUMPS B9, SVERS FF FB, SCPUNO FF FC, JUMPG B4, CALL C3, CALLG B5, ENTD 9C,
 *   ENTS B8, ENTF DD, ENTSN BA, ENTFN DE, ENTT BC, ENTB BD, FREEB FD B6, SETE FD 39,
 *   CLTE FD 3A, PSHIFT FE B2, PSHIFTR FE 87, PCOMP FE B3, PPACK FE B5, PPACKR FE 92,
 *   PUPACK FE B6, PUPACKR FE 93.
 * Evidence: probes tests/oracle/pre ASP139 (every word with "n", "5", "n,m" or nothing) and
 *   ASP140 (ENTF -3, 100, 70000; CALL 5,m; ENTFN 5,m and -3,m; CALL n,5; RPHS 100 and
 *   70000), the real objects in tests/bytes/golden, matched byte for byte by bytes_nd500.
 * Limit: any other operand (a local, a parameter, a register, an indexed place) stops the
 *   compile by name (*bad = 1); the front end refuses three operands and other types.
 */
static const char *raw_plain_line(const char *line, rawbuf *r, int *bad)
{
    static const struct
    {
        const char *word;
        unsigned char op[2];
        int nop;  /* opcode bytes */
        int nops; /* operands */
        int bare; /* 1: the first operand has no operand byte, a number is four bytes */
    } rows[] = {
        {"rphs", {0xFF, 0xF5}, 2, 1, 0},    {"wphs", {0xFF, 0xF4}, 2, 1, 0},
        {"sregbl", {0xFF, 0xF7}, 2, 2, 0},  {"lregbl", {0xFF, 0xF6}, 2, 2, 0},
        {"scntxt", {0xFF, 0xF9}, 2, 2, 0},  {"jumps", {0xB9, 0}, 1, 1, 0},
        {"svers", {0xFF, 0xFB}, 2, 1, 0},   {"scpuno", {0xFF, 0xFC}, 2, 1, 0},
        {"jumpg", {0xB4, 0}, 1, 1, 0},      {"call", {0xC3, 0}, 1, 2, 1},
        {"callg", {0xB5, 0}, 1, 2, 0},      {"entd", {0x9C, 0}, 1, 0, 0},
        {"ents", {0xB8, 0}, 1, 1, 0},       {"entf", {0xDD, 0}, 1, 1, 1},
        {"entsn", {0xBA, 0}, 1, 2, 0},      {"entfn", {0xDE, 0}, 1, 2, 1},
        {"entt", {0xBC, 0}, 1, 2, 0},       {"entb", {0xBD, 0}, 1, 1, 0},
        {"freeb", {0xFD, 0xB6}, 2, 2, 0},   {"sete", {0xFD, 0x39}, 2, 1, 0},
        {"clte", {0xFD, 0x3A}, 2, 1, 0},    {"pshift", {0xFE, 0xB2}, 2, 2, 0},
        {"pshiftr", {0xFE, 0x87}, 2, 2, 0}, {"pcomp", {0xFE, 0xB3}, 2, 2, 0},
        {"ppack", {0xFE, 0xB5}, 2, 2, 0},   {"ppackr", {0xFE, 0x92}, 2, 2, 0},
        {"pupack", {0xFE, 0xB6}, 2, 2, 0},  {"pupackr", {0xFE, 0x93}, 2, 2, 0}};
    char buf[256];
    char *ops[2];
    char *w;
    char *p;
    int n = 0;
    size_t i;
    int k;

    *bad = 0;
    r->len = 0;
    r->npend = 0;
    r->text[0] = 0;
    if (strlen(line) >= sizeof buf)
    {
        return NULL;
    }
    snprintf(buf, sizeof buf, "%s", line);
    w = buf;
    while (*w == ' ')
    {
        w++;
    }
    p = strchr(w, ' ');
    if (p)
    {
        *p++ = 0;
    }
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        if (strcmp(rows[i].word, w) == 0)
        {
            break;
        }
    }
    if (i == sizeof rows / sizeof rows[0])
    {
        return NULL;
    }
    while (p && n < 2)
    {
        ops[n++] = p;
        p = strchr(p, ',');
        if (p)
        {
            *p++ = 0;
        }
    }
    if (p || n != rows[i].nops)
    {
        *bad = 1;
        return NULL;
    }
    raw_byte(r, rows[i].op[0]);
    if (rows[i].nop == 2)
    {
        raw_byte(r, rows[i].op[1]);
    }
    for (k = 0; k < n; k++)
    {
        const char *o = ops[k];
        if (strncmp(o, "d_", 2) == 0 && strpbrk(o, "()+-") == NULL)
        {
            if (!(k == 0 && rows[i].bare))
            {
                raw_byte(r, 0xC4u);
            }
            raw_long(r, o);
        }
        else if (o[0] == '$' && k == 0 && rows[i].bare)
        {
            char *end = NULL;
            long long v = strtoll(o + 1, &end, 10); /* long is 32 bits on Windows */
            uint32_t u = (uint32_t)v;
            if (end == o + 1 || (*end != 0 && strcmp(end, ":h") != 0 && strcmp(end, ":w") != 0) ||
                v < INT32_MIN || v > INT32_MAX)
            {
                *bad = 1;
                return NULL;
            }
            raw_byte(r, u >> 24);
            raw_byte(r, (u >> 16) & 0xFFu);
            raw_byte(r, (u >> 8) & 0xFFu);
            raw_byte(r, u & 0xFFu);
        }
        else if (o[0] != '$' || !raw_number(r, o))
        {
            *bad = 1;
            return NULL;
        }
    }
    raw_flush(r);
    return r->text;
}

/* 1 when the line names a temporary of the frame by its offset while the body is written
 * ("b.N" with N from TEMP_VIRTUAL up). */
static int d8_line_has_temp(const char *line)
{
    const char *p = line;
    while ((p = strstr(p, "b.")) != NULL)
    {
        uint64_t n = 0;
        const char *q = p + 2;
        int digits = 0;
        int word_start = p == line || !((p[-1] >= 'a' && p[-1] <= 'z') ||
                                        (p[-1] >= 'A' && p[-1] <= 'Z') ||
                                        (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_');
        while (*q >= '0' && *q <= '9')
        {
            n = (n * 10) + (uint64_t)(*q - '0');
            q++;
            digits++;
        }
        if (word_start && digits && n >= TEMP_VIRTUAL)
        {
            return 1;
        }
        p += 2;
    }
    return 0;
}

static void out(emitter *em, const char *fmt, ...)
{
    char line[4096]; /* as rawbuf: the bytes of a POLY of forty data-elements (probe ASP122) */
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    /* n is the length of the whole line; one longer than the buffer was cut, and
     * copying n bytes would read past it */
    if (n < 0 || (size_t)n >= sizeof line)
    {
        limit_hit("an assembler line is longer than its buffer");
        return; /* the cut line is not written */
    }
    if (strstr(line, "$d8:") != NULL)
    {
        /* an instruction with an 8-byte REAL8 constant: written as its bytes */
        rawbuf raw;
        const char *bytes;
        if (n > 0 && line[n - 1] == '\n')
        {
            line[n - 1] = 0;
        }
        if (d8_line_has_temp(line))
        {
            /* a temporary of the frame has no true offset yet (TEMP_VIRTUAL): the line stays
             * text, and frame_rewrite_text writes its bytes once the offset is put in (RS33:
             * "st8(1.25)" is D MOVE <double>,B.24B with B.24B a temporary) */
            grow(&em->text, &em->len, &em->cap, line, strlen(line));
            grow(&em->text, &em->len, &em->cap, "\n", 1);
            em->pos++;
            return;
        }
        bytes = raw_d8_line(line, &raw);
        if (!bytes)
        {
            char what[300];
            snprintf(what, sizeof what,
                     "a REAL8 constant in this form of instruction (BUGS.md B3): %.200s", line);
            limit_hit(what);
            return; /* no bytes to write */
        }
        grow(&em->text, &em->len, &em->cap, bytes, strlen(bytes));
        em->pos++;
        return;
    }
    grow(&em->text, &em->len, &em->cap, line, (size_t)n);
    /* an instruction (eight blanks, then no directive) moves the position on */
    if (n > 8 && line[0] == ' ' && line[7] == ' ' && line[8] != '.' && line[8] != ' ')
    {
        em->pos++;
    }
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
    if (n < 0 || (size_t)n >= sizeof line) /* as in out() */
    {
        limit_hit("an assembler line is longer than its buffer");
        return;
    }
    grow(&em->pend_desc, &em->pend_desc_len, &em->pend_desc_cap, line, (size_t)n);
}

/* The characters of string literal `index` of the module, labelled s_n: written once,
 * into the run of characters of the statement being written. */
static void pool_text(emitter *em, int64_t index)
{
    const ir_string *st = &em->unit->strings[index];
    char line[64];
    uint32_t i;
    int n;

    if (em->text_done[index])
    {
        return;
    }
    em->text_done[index] = 1;
    /* for a host program: this literal follows the one pooled last in the same run, with
     * no gap (ir_facts.h, RUN; BUGS.md A9) */
    if (em->pend_text_len)
    {
        ir_facts_add(fact_sink, &em->unit->strings[em->pend_last], IR_FACT_RUN, (int)index, 0,
                     NULL);
    }
    em->pend_last = index;
    n = snprintf(line, sizeof line, "s_%" PRIu64 ":\n",
                 (uint64_t)(em->string_base + (size_t)index));
    grow(&em->pend_text, &em->pend_text_len, &em->pend_text_cap, line, (size_t)n);
    for (i = 0; i < st->len; i++)
    {
        n = snprintf(line, sizeof line, "%s%u%s", i % 12 == 0 ? "        .byte " : ", ",
                     (unsigned)(unsigned char)st->text[i],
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
    {
        return;
    }
    if (em->pend_text_len)
    {
        grow(&em->late, &em->late_len, &em->late_cap, em->pend_text, em->pend_text_len);
    }
    grow(&em->late, &em->late_len, &em->late_cap, "        .align 2\n", 17);
    if (em->pend_desc_len)
    {
        grow(&em->late, &em->late_len, &em->late_cap, em->pend_desc, em->pend_desc_len);
    }
    em->pend_text_len = em->pend_desc_len = 0;
}

/* The 12-byte array descriptor of string literal `index`: the address of its first
 * character, 0, the length less 1 (CP 1.5). Returns the number n of its label vd_n. */
static int string_descriptor(emitter *em, int64_t index)
{
    int n = em->descriptors++;
    pool_text(em, index);
    pool_desc(em, "vd_%d:   .long s_%" PRIu64 ", 0, %" PRId64 "\n", n,
              (uint64_t)(em->string_base + (size_t)index),
              (int64_t)em->unit->strings[index].len - 1);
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
    {
        return;
    }
    em->const_done[index] = 1;
    pool_desc(em, "%s%s:\n", em->dp, v->name);
    for (i = 0; i < v->size; i++)
    {
        pool_desc(em, "%s%u%s", i % 12 == 0 ? "        .byte " : ", ",
                  (unsigned)(v->init ? v->init[i] : 0),
                  i % 12 == 11 || i + 1 == v->size ? "\n" : "");
    }
}

/* ---- sizes -------------------------------------------------------------------------- */

/* The data type letter of an instruction: BY, H, W (CP 4.4). */
static const char *ty(int size)
{
    return size == 1 ? "by" : size == 2 ? "h" : "w";
}

/* Register 1 in a size: BY1, H1, W1 - the low part of the same register (CP 4.4). */
static const char *r1(int size)
{
    return size == 1 ? "by1" : size == 2 ? "h1" : "w1";
}

/* ---- operands ----------------------------------------------------------------------- */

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
#define LINK_NAME_CHARS  10 /* probe BE43 */
#define LINK_ALIAS_CHARS 29 /* RM 14721 */

static const char *link_name(const char *name, const char *alias, char *buf, size_t cap)
{
    if (alias && alias[0] == '#')
    {
        snprintf(buf, cap, "ndlib_%.*s", LINK_ALIAS_CHARS - 1, alias + 1);
    }
    else if (alias && alias[0] >= '0' && alias[0] <= '9')
    {
        /* An ALIAS that starts with a digit (probe exp/QP01, ALIAS '5STCO'; G's object
         * defines 5STCO): nd500-as takes no name that starts with a digit (its lex.l, ID
         * is [_A-Za-z][_A-Za-z0-9]*; the line ".globl 5STCO" was "syntax error"), so it is
         * written "ndnum_5STCO" and ndlink takes the prefix off again (aorder.c,
         * aout_link_name). */
        snprintf(buf, cap, "ndnum_%.*s", LINK_ALIAS_CHARS, alias);
    }
    else if (alias && alias[0])
    {
        snprintf(buf, cap, "%.*s", LINK_ALIAS_CHARS, alias);
    }
    else
    {
        snprintf(buf, cap, "%.*s", LINK_NAME_CHARS, name);
    }
    return buf;
}

/* The assembler name of a data-element: an imported one is the name its module exports
 * it under (CP 1.6; link_name()); the module's own have the module's prefix.
 * The comment audit of 2026-10-12 wrote for this place "NOT DONE: PLANC-500 G cuts an
 * external name at 10 characters (BLANKSCREE for BlankScreen), here the name is written
 * as long as the source has it". That is done since: link_name() cuts an imported or
 * exported name to ten characters, here, in routine_name() and in the .globl lines of
 * emit_unit and emit_data (probe BE43). is_exported() in src/planc/fe/lower.c compares by 10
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
 *   src/ndtools/ndlink takes a symbol with one of the two prefixes for a reference to the name
 *   behind it.
 * Evidence: docs/ndlink/link-information-format.md; the linker worker's probes LK01 to
 *   LK03 (measured there, not by the author of this file).
 * Limit: the names "nddrf_", "ndref_" and "planc_sync" (the order marks in emit_unit) are
 *   a contract with src/ndtools/ndlink: a change on one side needs the other. The bytes of the
 *   code and the data are the same as with the plain name.
 */
static const char *var_name(emitter *em, const ir_var *v, char *buf, size_t cap)
{
    if (v->external || v->exported)
    { /* N18: used by its link name, as a DRF */
        char ln[64];
        operand_fits(snprintf(buf, cap, "nddrf_%s", link_name(v->name, v->alias, ln, sizeof ln)),
                     cap);
        return buf;
    }
    if (v->nameless) /* its bytes go where the code first names it */
    {
        pool_const(em, v);
    }
    /* the module's own names keep every character (above), so a name longer than the
     * buffer ends the compile instead of being cut */
    operand_fits(snprintf(buf, cap, "%s%s", em->dp, v->name), cap);
    return buf;
}

/*
 * THE LABEL OF A ROUTINE OF THE MODULE WHOSE NAME IS AN OPERATOR
 *
 * Rule: a character of the name that is no letter, no digit and no underscore is written
 *   "_xHH" (its code in hexadecimal): the routine "+++" is the label p__x2B_x2B_x2B.
 * Why: PLANC lets a routine be named by operator characters ("ROUTINE .. : +++(k)", used
 *   as "1 +++ 2"; the tutorial program tests/tutorial/ch10/T1012, tests/oracle/be OP01).
 *   The label never leaves the object - it is no name the real object holds - but the
 *   assembler and the jump pass of this back end read it, and neither takes "p_+++:"
 *   (BUGS.md T11: the jump pass stopped with "the length of this line is not known").
 * Limit: only the module's own, not exported routines. An exported routine named by an
 *   operator would need that name in the object as the real compiler writes it: not
 *   measured, and link_name writes it as it stands.
 */
static const char *own_routine_name(emitter *em, const char *name, char *buf, size_t cap)
{
    size_t n = (size_t)snprintf(buf, cap, "%s", em->pp);
    const unsigned char *p;
    for (p = (const unsigned char *)name; *p && n + 5 < cap; p++)
    {
        if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ||
            *p == '_')
        {
            buf[n++] = (char)*p;
        }
        else
        {
            n += (size_t)snprintf(buf + n, cap - n, "_x%02X", (unsigned)*p);
        }
    }
    if (*p) /* the loop stopped at the end of the buffer */
    {
        limit_hit("an operand text is longer than its buffer");
    }
    buf[n] = '\0';
    return buf;
}

/*
 * THE LABEL OF A ROUTINE DECLARED AGAIN WITH THE SAME NAME
 *
 * Rule: the k-th own routine of the module (k from 2) whose name an earlier own routine
 *   of the module has already gets the label of own_routine_name with "_k" behind it: the
 *   second "ff" is p_FF_2. A call goes to the routine the front end bound it to.
 * Why: PLANC-500 G compiles a module that declares a routine twice (probe exp/QH13: ff
 *   with an INTEGER and ff with an INTEGER2 parameter) and writes both routines; the call
 *   after the second goes to the second. With one label for both, nd500-as found the label
 *   defined twice (and crashed writing that message, docs/BUGS.md). The label never leaves
 *   the object, so the suffix is no byte of it.
 * Evidence: G's listing of QH13 (two ENTS at 0B and 11B, CALL #PCLC to 11B); docs/
 *   measurements/cross-compiler-gaps-2026-12-17.md row 32.
 * Limit: own routines only; an exported or imported name keeps its one link name.
 */
static const char *own_routine_label(emitter *em, const ir_routine *r, char *buf, size_t cap)
{
    size_t i;
    unsigned same = 1;
    own_routine_name(em, r->name, buf, cap);
    for (i = 0; em->unit != NULL && i < em->unit->nroutines; i++)
    {
        const ir_routine *o = &em->unit->routines[i];
        if (o == r)
        {
            break;
        }
        if (!o->external && !o->exported && strcmp(o->name, r->name) == 0)
        {
            same++;
        }
    }
    if (same > 1)
    {
        size_t n = strlen(buf);
        operand_fits(snprintf(buf + n, cap - n, "_%u", same), cap - n);
    }
    return buf;
}

static const char *routine_name(emitter *em, const ir_routine *r, char *buf, size_t cap)
{
    if (r->external || r->exported)
    { /* N18: used by its link name, as a REF (the
                                           rule stands at var_name above) */
        char ln[64];
        operand_fits(snprintf(buf, cap, "ndref_%s", link_name(r->name, r->alias, ln, sizeof ln)),
                     cap);
        return buf;
    }
    return own_routine_label(em, r, buf, cap);
}

static emitter *sym_em; /* the emitter sym_text writes names for */

static void sym_text(const ir_expr *e, char *buf, size_t cap)
{
    char name[96];
    var_name(sym_em, e->var, name, sizeof name);
    /* name plus the offset can be longer than buf: that ends the compile, as in
     * operand_fits (GCC -Wformat-truncation, -O2/-O3 builds) */
    if (e->value > 0)
    {
        operand_fits(snprintf(buf, cap, "%s+%" PRId64, name, (int64_t)e->value), cap);
    }
    else if (e->value < 0)
    {
        operand_fits(snprintf(buf, cap, "%s-%" PRId64, name, -(int64_t)e->value), cap);
    }
    else
    {
        operand_fits(snprintf(buf, cap, "%s", name), cap);
    }
}

/* The text of a constant or of directly addressed storage as an operand. A BY instruction
 * may only have a short or a byte constant and an H instruction no word constant (ND5
 * 3672-3690, table 13). The assembler sees to that: it writes the constant in the data
 * type of the instruction - checked: "by comp2 a,$150" gives 2D .. CD 96, the bytes of the
 * real compiler's BY COMP2 u1,226B (probe BE06), "h comp2 a,$40000" gives .. CE 9C 40. */
static const char *operand(const ir_expr *e, char *buf, size_t cap)
{
    if (e->kind == IRX_CONST)
    {
        snprintf(buf, cap, "$%" PRId64, (int64_t)e->value);
    }
    else if (e->kind == IRX_VAR)
    {
        sym_text(e, buf, cap);
    }
    else
    {
        snprintf(buf, cap, "b.%" PRId64, (int64_t)e->value);
    }
    return buf;
}

/* push_temps: n words in a row for the two words of a text descriptor (text_descriptor).
 * The words are shared with the part results the register memory saves (regs.inc,
 * temp_take), which take the lowest free word and are given back in any order - so "in
 * use" is kept per word. The n words lie one after the other: above every word in use
 * (marked 1), at the first place where n words are free. A word that belongs to a
 * descriptor temporary (2) or to a word that is never given back (3) is stepped over, it
 * does not push the result up. (PLANC-500 G takes the lowest free word - the unit case
 * be_nd500.monitor_call: W MOVE 0B,B.24B:S behind a statement with a descriptor.)
 * Its old partners push_temp, pop_temp and the expression code that used them were taken
 * out in round fifteen. */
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
    uint32_t align = size > 2 ? 4u : (uint32_t)size;
    uint32_t at;
    int i = em->max_temps;
    if (i >= limit_temp_words || i >= TEMP_SLOTS)
    {
        limit_hit("more words of temporaries in one routine than the back end has "
                  "room for");
        if (i >= TEMP_SLOTS)
        {
            /* no entry is left: the last one is given again, so that no table is written
             * past its end; the routine's text is thrown away (routine_text) */
            return TEMP_SLOTS - 1;
        }
    }
    at = ((em->real_base + em->temp_top + align - 1u) / align * align) - em->real_base;
    em->slot[i] = (uint8_t)state;
    em->slot_size[i] = (uint8_t)size;
    em->slot_at[i] = at;
    em->temp_top = at + (uint32_t)size;
    em->max_temps = i + 1;
    return i;
}

/* The entry of the temporary that is written B.at while the body is made. */
static int temp_index(emitter *em, int at)
{
    int i;
    for (i = 0; i < em->max_temps; i++)
    {
        if ((int)em->temp_base + (int)em->slot_at[i] == at)
        {
            return i;
        }
    }
    limit_hit("a temporary of the frame is given back that was never made");
    return 0;
}

static int push_temps(emitter *em, int n)
{
    int i;
    int k;
    int top = em->temp_floor;
    for (i = em->temp_floor; i < em->max_temps; i++)
    {
        if (em->slot[i] == 1)
        {
            top = i + 1;
        }
    }
    /* n words that are free and lie one behind the other: entries that were made, or
     * new ones behind the last entry when the counter stands right behind it */
    for (;; top++)
    {
        for (k = 0; k < n; k++)
        {
            if (top + k >= em->max_temps)
            {
                if (k > 0 && ((em->real_base + em->temp_top + 3u) / 4u * 4u) - em->real_base !=
                                 em->slot_at[top + k - 1] + 4u)
                {
                    k = -1; /* new words would not follow the free ones */
                }
                break; /* the rest is made new */
            }
            if (em->slot[top + k] || em->slot_size[top + k] != 4 ||
                (k > 0 && em->slot_at[top + k] != em->slot_at[top + k - 1] + 4u))
            {
                k = -1;
                break;
            }
        }
        if (k >= 0)
        {
            break;
        }
    }
    for (k = 0; k < n; k++)
    {
        if (top + k >= em->max_temps)
        {
            temp_new(em, 4, 1); /* the old code's temporaries are words */
        }
        em->slot[top + k] = 1;
    }
    return (int)em->temp_base + (int)em->slot_at[top];
}

static int own_label(emitter *em)
{
    return em->own_labels++;
}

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
    {
        out(em, "        %s stz %s\n", ty(size), place);
    }
    else if (value->kind == IRX_CONST && value->value == 1)
    {
        out(em, "        %s set1 %s\n", ty(size), place);
    }
    else
    {
        out(em, "        %s move %s,%s\n", ty(size), operand(value, src, sizeof src), place);
    }
}

/* ---- conditions --------------------------------------------------------------------- */

/* The jump that is taken when "a cmp b" holds, after a compare of a with b. Measured:
 * IF a < b skips with IF >=, IF a > b with IF <=, IF g = 1 with IF >< (CP 5, CP 6.1);
 * the unsigned ones for enumerations are IF >> and IF <<= (CP 7.5, CP 6.3). */
static const char *jump_if(ir_cmp c, int no_sign)
{
    switch (c)
    {
    case IRC_EQ:
        return "=";
    case IRC_NE:
        return "><";
    case IRC_GT:
        return no_sign ? ">>" : ">";
    case IRC_LT:
        return no_sign ? "<<" : "<";
    case IRC_GE:
        return no_sign ? ">>=" : ">=";
    default:
        return no_sign ? "<<=" : "<=";
    }
}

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

/* ---- descriptors of texts, and what the register memory shares with this file --------- */

static void gen_descriptor(emitter *em, const ir_expr *e, const char *base, uint32_t at);
static void after_call(emitter *em, int handler, uint32_t leave_slot);
static int desc_take(emitter *em); /* regs.inc */
static void desc_free(emitter *em, int at);

/* One side of a text move as a string descriptor - two words, the length in bytes and
 * the address of the first character (CP 1.4):
 *   a string literal or module-level BYTES   the descriptor is data after the code
 *   BYTES in the frame                       built in two temporaries: W2 LADDR text,
 *                                            W2 =: B.x+4, W MOVE length,B.x (CP 3.4,
 *                                            probe GEN35 line 20)
 * Gives the operand text; *taken counts the temporaries it took. */
static const char *text_descriptor(emitter *em, const ir_expr *e, char *buf, size_t cap, int *taken)
{
    char sym[80];
    int n = em->descriptors++;
    if (e->kind == IRX_ADDR_STR)
    {
        pool_text(em, (int64_t)e->value);
        pool_desc(em, "vd_%d:   .long %" PRIu64 ", s_%" PRId64 "\n", n,
                  (uint64_t)em->unit->strings[e->value].len,
                  (int64_t)(em->string_base + (size_t)e->value));
        snprintf(buf, cap, "vd_%d", n);
    }
    else if (e->a->kind == IRX_VAR)
    {
        /* e->a is the address for index 0; the text starts at index lo (CP 1.5) */
        ir_expr first = *e->a;
        /* (in bytes: the lowest index times the size of an element - 1 for BYTES; the
         * length that follows is counted in elements. tests/oracle/be WM01, BUGS.md T7) */
        first.value += e->lo * (int32_t)e->a->size;
        sym_text(&first, sym, sizeof sym);
        pool_desc(em, "vd_%d:   .long %" PRId64 ", %s\n", n, (int64_t)(e->hi - e->lo + 1), sym);
        snprintf(buf, cap, "vd_%d", n);
    }
    else
    {
        int t = push_temps(em, 2); /* two words in a row */
        *taken += 2;
        out(em, "        w2 laddr b.%" PRId64 "\n", (int64_t)(e->a->value + e->lo));
        out(em, "        w2 =: b.%d\n", t + 4);
        out(em, "        w move $%" PRId64 ",b.%d\n", (int64_t)(e->hi - e->lo + 1), t);
        snprintf(buf, cap, "b.%d", t);
    }
    return buf;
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
    {
        out(em, "        by bmove vd_%d,%s.%" PRIu64 ",$12\n",
            string_descriptor(em, (int64_t)e->value), base, (uint64_t)at);
    }
    else if (e->kind == IRX_DESC && e->var)
    { /* an array pointer of the module (BE20) */
        sym_text(e, buf, sizeof buf);
        out(em, "        by bmove %s,%s.%" PRIu64 ",$12\n", buf, base, (uint64_t)at);
    }
    else if (e->kind == IRX_DESC)
    {
        out(em, "        by bmove b.%" PRId64 ",%s.%" PRIu64 ",$12\n", (int64_t)e->value, base,
            (uint64_t)at);
    }
    else if (e->a->kind == IRX_VAR)
    {
        int n = em->descriptors++;
        sym_text(e->a, buf, sizeof buf);
        pool_desc(em, "vd_%d:   .long %s, %" PRId64 ", %" PRId64 "\n", n, buf, (int64_t)e->lo,
                  (int64_t)e->hi);
        out(em, "        by bmove vd_%d,%s.%" PRIu64 ",$12\n", n, base, (uint64_t)at);
    }
    else
    {
        ir_expr k;
        char dst[96];
        out(em, "        w1 laddr b.%" PRId64 "\n", (int64_t)e->a->value);
        out(em, "        w1 =: %s.%" PRIu64 "\n", base, (uint64_t)at);
        /* the bounds like any store of a constant: W STZ for 0, W SET1 for 1 (probes
         * GEN35 line 19: W SET1 R.30B:S; BE14: W STZ R.50B:S) */
        memset(&k, 0, sizeof k);
        k.kind = IRX_CONST;
        k.size = 4;
        k.value = e->lo;
        snprintf(dst, sizeof dst, "%s.%" PRIu64, base, (uint64_t)at + 4);
        move_to(em, 4, &k, dst);
        k.value = e->hi;
        snprintf(dst, sizeof dst, "%s.%" PRIu64, base, (uint64_t)at + 8);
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
    if (own_stack(em) && em->rt->no_kret)
    {
        /* ROUTINE DOMAIN (probe dcl/K4P128 on PLANC-500 G): the old top of stack is read
         * through the alternative data segment, R := B.0B; R := ALT(R.10B); TOS :=
         * ALT(R.0B); RET (bytes 18 40, 18 C8 82, FD BD C8 80, 80), where an ordinary
         * routine with a stack of its own has no ALT (BE28). Only the RET at the end is
         * measured: an error way out (RETK) is refused. */
        if (strcmp(ret, "ret") != 0)
        {
            limit_hit("ERRETURN or an error way out of a ROUTINE DOMAIN (not measured)");
        }
        out(em, "        r := b.0\n");
        out(em, "        r := alt(r.8)\n");
        out(em, "        tos := alt(r.0)\n");
    }
    else if (own_stack(em))
    {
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
 * IF K RET returns WITH K STILL SET (the manual says the return leaves the K flag set,
 * ND5 8158), so an error goes up through every routine that has no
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
    if (em->rt->no_kret && !em->rt->standard)
    {
        /* a call inside a ROUTINE DOMAIN: probe dcl/K4P128 has none */
        limit_hit("a call inside a ROUTINE DOMAIN (not measured)");
    }
    /* a handler in force in a routine declared inside a routine wins over the way out
     * through its return address (probe exp/QO05 on PLANC-500 G, routine "caller":
     * CALL inner; IF -K GO 10B; CALL handler,0B) */
    if (leave_slot && !handler)
    {
        /* in a routine that is declared inside a routine: IF -K GO over; JUMPG B.x -
         * back through its own return address, the error flag still set (probe BE15) */
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        out(em, "        jumpg b.%" PRIu64 "\n", (uint64_t)leave_slot);
        out(em, "M%d:\n", over);
    }
    else if (handler)
    {
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        out(em, "        call L%d,$0\n", em->label_base + handler - 1);
        out(em, "M%d:\n", over);
    }
    else if (own_stack(em))
    {
        int over = own_label(em);
        out(em, "        if -k go M%d\n", over);
        leave(em, "retk");
        out(em, "M%d:\n", over);
    }
    else
    {
        out(em, "        if k ret\n");
    }
}

/* ---- the register memory, and the expression code that works with it ----------------- */

/* Where the register memory writes its facts for a host program (nd500_emit_facts), or
 * NULL for an ND-500 compile. regs.inc, fact_keep and fact_read. */
static ir_facts *fact_sink;

#include "regs.inc"

/* ---- the code that reaches single bits of packed records and rows of bits ------------- */

#include "packed.inc"

/* ---- statements --------------------------------------------------------------------- */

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
    {
        if (h->kind == IRH_FOR_LIST && h->offset == slot)
        {
            return 1;
        }
    }
    return 0;
}

static int nested_entry(const emitter *em, const ir_stmt *s);

/* frame_plan, step 1: finds the routines declared inside rt (the regions) and says which
 * region each word of the list belongs to (em->hid_region). */
static void frame_regions(emitter *em, const ir_routine *rt)
{
    const ir_hidden *h;
    const ir_stmt *s;
    int i;
    int cur = -1;
    int depth = 0;

    /* the routines declared inside this one, and whose statements each word belongs to */
    for (s = rt->body; s; s = s->next)
    {
        if (cur < 0 && nested_entry(em, s))
        {
            if (em->nregions >= NEST_MAX)
            {
                limit_routine("more routines declared inside one routine than the back end "
                              "has room for");
                return; /* the regions past the table are not planned */
            }
            cur = em->nregions++;
            em->reg_slot[cur] = s->slot;
            em->reg_delta[cur] = 0;
            depth = 1;
        }
        else if (cur >= 0 && s->kind == IRS_SUB_ENTRY)
        {
            depth++;
        }
        for (h = rt->hidden, i = 0; h; h = h->next, i++)
        {
            if (h->at == s)
            {
                em->hid_region[i] = cur;
            }
        }
        if (cur >= 0 && s->kind == IRS_SUB_END && --depth == 0)
        {
            cur = -1;
        }
    }
}

/* frame_plan, step 3: gives the words of each region their place in the frame, from the
 * last region down; top is where the body of the routine around them ends; n is the
 * number of words in the list. */
static void frame_region_slots(emitter *em, const ir_routine *rt, uint32_t top, int n)
{
    const ir_hidden *h;
    int i;
    int k;
    int found;

    for (k = em->nregions - 1; k >= 0; k--)
    {
        uint32_t end = k + 1 < em->nregions ? em->reg_slot[k + 1] : top;
        uint32_t t = end;
        int left = 0;
        em->reg_fe_end[k] = end;
        do
        {
            found = 0;
            for (h = rt->hidden, i = 0; h; h = h->next, i++)
            {
                if (em->hid_slot[i] == -2 && em->hid_region[i] == k &&
                    (h->size <= 12 || h->kind == IRH_SET_TEMP) &&
                    (h->offset + h->size == t ||
                     (t == end && (h->offset + h->size + 3u) / 4u * 4u == t)))
                {
                    em->hid_slot[i] = -1;
                    t = h->before;
                    found = 1;
                }
            }
        } while (found);
        for (i = 0; i < n; i++)
        {
            if (em->hid_region[i] == k && em->hid_slot[i] == -2)
            {
                left = 1;
            }
        }
        if (left)
        { /* see the limit above: all of them stay */
            for (i = 0; i < n; i++)
            {
                if (em->hid_region[i] == k)
                {
                    em->hid_slot[i] = -2;
                }
            }
            t = end;
        }
        em->reg_fe_base[k] = t;
        em->reg_real[k] = t;
    }
}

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
    uint32_t top = rt->frame_size;
    int n = 0;
    int i;
    int found;

    free(em->hid_slot);
    free(em->hid_region);
    free(em->hid_real);
    em->hid_slot = NULL;
    em->hid_region = NULL;
    em->hid_real = NULL;
    em->sub_depth = em->handler_depth = 0;
    memset(em->slot, 0, sizeof em->slot);
    memset(em->slot_size, 0, sizeof em->slot_size);
    memset(em->slot_at, 0, sizeof em->slot_at);
    em->temp_top = 0;
    em->nregions = 0;
    em->shift_so_far = 0;
    for (h = rt->hidden; h; h = h->next)
    {
        n++;
    }
    if (n)
    {
        em->hid_slot = malloc((size_t)n * sizeof *em->hid_slot);
        em->hid_region = malloc((size_t)n * sizeof *em->hid_region);
        em->hid_real = calloc((size_t)n, sizeof *em->hid_real);
        if (!em->hid_slot || !em->hid_region || !em->hid_real)
        {
            limit_memory(); /* the three are given back by nd500_emit (free_after_limit) */
            return;
        }
        for (i = 0; i < n; i++)
        {
            em->hid_slot[i] = -2;
            em->hid_region[i] = -1;
        }
    }
    frame_regions(em, rt);
    if (n)
    {
        do
        { /* the word that ends where `top` stands */
            found = 0;
            for (h = rt->hidden, i = 0; h; h = h->next, i++)
            {
                if (em->hid_slot[i] == -2 && em->hid_region[i] < 0 &&
                    (h->size <= 12 || h->kind == IRH_SET_TEMP) && h->offset + h->size == top)
                {
                    em->hid_slot[i] = -1;
                    top = h->before; /* what lies below the word ends here (ir.h) */
                    found = 1;
                }
            }
        } while (found);
    }
    if (getenv("PLANC_DEBUG_HID"))
    {
        fprintf(stderr, "frame_plan %s: frame_size %" PRIu64 " top %" PRIu64 " n %d\n",
                rt->name ? rt->name : "?", (uint64_t)rt->frame_size, (uint64_t)top, n);
        for (h = rt->hidden, i = 0; h; h = h->next, i++)
        {
            fprintf(stderr,
                    "  hid %d kind %d off %" PRIu64 " size %" PRIu64 " before %" PRIu64
                    " slot %d\n",
                    i, (int)h->kind, (uint64_t)h->offset, (uint64_t)h->size, (uint64_t)h->before,
                    em->hid_slot ? em->hid_slot[i] : 0);
        }
    }
    em->body_top = top;
    frame_region_slots(em, rt, top, n);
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
    int i;
    int k;
    for (h = em->rt->hidden, i = 0; h; h = h->next, i++)
    {
        if (h->at != s || em->hid_slot[i] != -1)
        {
            continue;
        }
        /* (the selector byte of a CASE is always a new temporary: TS02 "twosel" has the
         * two selectors of one routine at B.40B and B.41B; a word takes the lowest free
         * word. Both are the same rule in PLANC-500 G - the first free one of the same
         * size - because its selector byte, taken out of the list, is never free.) */
        for (k = em->temp_floor; k < em->max_temps; k++)
        {
            if (!em->slot[k] && em->slot_size[k] == h->size && h->kind != IRH_FOR_LIST)
            {
                break;
            }
        }
        if (k >= em->max_temps)
        {
            k = temp_new(em, (int)h->size,
                         h->kind == IRH_SET_TEMP || h->kind == IRH_NEW_DESC ? 1 : 3);
        }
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
static void frame_rewrite_piece(emitter *em, const ir_routine *rt, const char *text, size_t len)
{
    const char *p = text;
    const char *end = p + len;
    const char *run = p;
    while (p && p < end)
    {
        const char *q;
        uint64_t n = 0;
        uint64_t to;
        const ir_hidden *h;
        int i;
        int known = 0;
        char num[32];
        if (!(p[0] == 'b' && p + 2 < end && p[1] == '.' && p[2] >= '0' && p[2] <= '9' &&
              (p == text || !((p[-1] >= 'a' && p[-1] <= 'z') || (p[-1] >= 'A' && p[-1] <= 'Z') ||
                              (p[-1] >= '0' && p[-1] <= '9') || p[-1] == '_'))))
        {
            p++;
            continue;
        }
        for (q = p + 2; q < end && *q >= '0' && *q <= '9'; q++)
        {
            n = (n * 10) + (uint64_t)(*q - '0');
        }
        to = n;
        if (n >= TEMP_VIRTUAL)
        {
            /* a temporary: of the body, or of a routine declared inside the routine */
            uint64_t region = (n - TEMP_VIRTUAL) / TEMP_REGION;
            to = (region ? em->reg_real[region - 1] : em->real_base) +
                 ((n - TEMP_VIRTUAL) % TEMP_REGION);
            known = 1;
        }
        else
        {
            for (h = rt->hidden, i = 0; h && !known; h = h->next, i++)
            {
                if (em->hid_slot[i] != -2 && n >= h->offset && n < h->offset + h->size)
                {
                    if (em->hid_slot[i] < 0)
                    {
                        limit_hit("a word of the frame the front end made is used in "
                                  "front of the statement that makes it");
                    }
                    to = em->hid_real[i] + (n - h->offset);
                    known = 1;
                }
            }
            if (!known && em->nregions)
            {
                /* a word the front end placed behind the temporaries of a routine
                 * declared inside the routine lies that much higher (frame_plan) */
                int64_t shift = 0;
                for (i = 0; i < em->nregions; i++)
                {
                    if (em->reg_fe_end[i] <= n)
                    {
                        shift += em->reg_delta[i];
                    }
                }
                for (i = 0; i < em->nin; i++)
                {
                    if (em->in_end[i] <= n)
                    {
                        shift += em->in_delta[i];
                    }
                }
                if (shift)
                {
                    to = (uint64_t)((int64_t)n + shift);
                    known = 1;
                }
            }
        }
        if (known)
        {
            grow(&em->text, &em->len, &em->cap, run, (size_t)(p - run));
            snprintf(num, sizeof num, "b.%" PRIu64, to);
            grow(&em->text, &em->len, &em->cap, num, strlen(num));
            run = q;
        }
        p = q;
    }
    if (run && run < end)
    {
        grow(&em->text, &em->len, &em->cap, run, (size_t)(end - run));
    }
}

/* frame_rewrite_piece over the text, and a line with an 8-byte REAL8 constant that out()
 * kept as text (it names a temporary, d8_line_has_temp) is written as its bytes once its
 * offsets are true. */
static void frame_rewrite_text(emitter *em, const ir_routine *rt, const char *text, size_t len)
{
    const char *p = text;
    const char *end = text + len;
    const char *run = text;
    while (p && p < end)
    {
        const char *eol = memchr(p, '\n', (size_t)(end - p));
        const char *next = eol ? eol + 1 : end;
        size_t llen = (size_t)((eol ? eol : end) - p);
        char probe[512];
        if (llen < sizeof probe && memchr(p, '$', llen) != NULL)
        {
            memcpy(probe, p, llen);
            probe[llen] = 0;
            if (strstr(probe, "$d8:") != NULL && d8_line_has_temp(probe))
            {
                size_t at;
                rawbuf raw;
                const char *bytes;
                char line[512];
                frame_rewrite_piece(em, rt, run, (size_t)(p - run));
                at = em->len;
                frame_rewrite_piece(em, rt, p, llen);
                if (em->len - at >= sizeof line)
                {
                    limit_hit("an assembler line is longer than its buffer");
                    em->len = at; /* the line is not written */
                    run = next;
                    p = next;
                    continue;
                }
                memcpy(line, em->text + at, em->len - at);
                line[em->len - at] = 0;
                em->len = at;
                bytes = raw_d8_line(line, &raw);
                if (!bytes)
                {
                    char what[600];
                    snprintf(what, sizeof what,
                             "a REAL8 constant in this form of instruction (BUGS.md B3): %.200s",
                             line);
                    limit_hit(what);
                    run = next; /* the line is not written */
                    p = next;
                    continue;
                }
                grow(&em->text, &em->len, &em->cap, bytes, strlen(bytes));
                run = next;
            }
        }
        p = next;
    }
    frame_rewrite_piece(em, rt, run, (size_t)(end - run));
}

static void frame_rewrite(emitter *em, const ir_routine *rt, size_t len)
{
    /* the WORD facts of a host program (savrg) name a temporary by its offset while the
     * body was written: the true offset, by the same sum as frame_rewrite_text */
    if (fact_sink)
    {
        size_t k;
        for (k = 0; k < fact_sink->n; k++)
        {
            ir_fact *f = &fact_sink->v[k];
            uint64_t n = (uint64_t)(uint32_t)f->reg;
            if (f->kind != IR_FACT_WORD || n < TEMP_VIRTUAL)
            {
                continue;
            }
            {
                uint64_t region = (n - TEMP_VIRTUAL) / TEMP_REGION;
                f->reg = (int)((region ? em->reg_real[region - 1] : em->real_base) +
                               ((n - TEMP_VIRTUAL) % TEMP_REGION));
            }
        }
    }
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
    {
        if (em->unit->routines[i].outer == em->rt && em->unit->routines[i].sub_slot == slot)
        {
            return &em->unit->routines[i];
        }
    }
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

/* Where the front end's frame of the routine declared inside a routine ends, for the
 * routine whose entry is s: at the slot of the routine declared next to it (the front end
 * allocates in the order of the text), or, with none after it, where the routine around it
 * ends (around). Only the routines of the routine being written are looked at. */
static uint32_t inner_fe_end(const ir_stmt *s, uint32_t around)
{
    int depth = 0;
    const ir_stmt *t;
    for (t = s; t; t = t->next)
    {
        if (t->kind == IRS_SUB_ENTRY)
        {
            depth++;
        }
        else if (t->kind == IRS_SUB_END && --depth == 0)
        {
            break;
        }
    }
    for (t = t ? t->next : NULL; t; t = t->next)
    {
        if (t->kind == IRS_SUB_END)
        {
            break; /* the routine around it ends first */
        }
        if (t->kind == IRS_SUB_ENTRY && !t->e)
        {
            return t->slot;
        }
    }
    return around;
}

static void dbg_routine_names(emitter *em, const ir_routine *rt, const char *label);

/* The entry of a routine declared inside a routine: opens its pool of temporaries and
 * writes its label and ENTD. */
static void nested_enter(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);

    if (em->sub_depth >= (int)sizeof em->sub_kind)
    {
        limit_routine("more local subroutines inside each other than the back end has "
                      "room for");
        return;
    }
    em->sub_kind[em->sub_depth++] = 0;
    /* a pool of temporaries of its own, right behind its locals (frame_plan). A
     * routine declared inside such a routine (nopen > 1) keeps the place of the
     * one around it: frame_plan knows the routines of the first level only. */
    pool_reset(em);
    if (em->nopen == 1)
    {
        em->open_id[0] = em->nests;
        em->open_fe_end[0] = em->reg_fe_end[em->nests];
        em->open_base[0] = em->reg_fe_base[em->nests];
    }
    else
    {
        if (em->next_id >= NEST_MAX)
        {
            limit_routine("more routines declared inside one routine than the back end "
                          "has room for");
            return;
        }
        em->open_id[em->nopen - 1] = em->next_id++;
        em->open_fe_end[em->nopen - 1] = inner_fe_end(s, em->open_fe_end[em->nopen - 2]);
        em->open_base[em->nopen - 1] = em->open_fe_end[em->nopen - 1];
    }
    {
        int id = em->open_id[em->nopen - 1];
        em->temp_base = TEMP_VIRTUAL + ((uint32_t)(id + 1) * TEMP_REGION);
        em->reg_real[id] = (uint32_t)((int64_t)em->open_base[em->nopen - 1] + em->shift_so_far);
        em->real_base = em->reg_real[id];
    }
    forget_everything(em);
    rm->go_pos = -1;
    out(em, "L%d:\n", em->label_base + s->label);
    {
        /* for a debugger: the routine's name at its ENTD and its parameters and locals,
         * which lie in the frame of the routine around it (dbg_routine_names) */
        char lab[32];
        const ir_routine *in = nested_of(em, s->slot);
        snprintf(lab, sizeof lab, "L%d", em->label_base + s->label);
        if (in != NULL)
        {
            dbg_routine_names(em, in, lab);
        }
    }
    out(em, "        entd\n");
    out(em, "        l =: b.%" PRIu64 "\n", (uint64_t)s->slot);
}

/* A RETURN inside a routine declared inside a routine. */
static void nested_sub_return(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    const ir_routine *in = nested_of(em, s->slot);
    value v;

    if (s->e)
    {
        /* as IRS_RETURN in val_statement: the value is forced into W1 */
        eval_src(em, s->e, &v);
        if (in && in->out_size)
        {
            narrow_const(&v, in->out_size);
        }
        load_value(em, &v, E_W1);
        consume(em, &v);
        rm->ent[E_W1].kind = WH_NONE;
        rm->ent[E_W1].val = NULL;
    }
    else if (s->next && s->next->kind == IRS_SUB_END && em->prev &&
             em->prev->kind == IRS_SUB_RETURN)
    {
        return; /* ENDROUTINE right behind a RETURN */
    }
    if (s->label)
    {
        out(em, "        clrk\n"); /* CP 2.4 */
    }
    out(em, "        jumpg b.%" PRIu64 "\n", (uint64_t)s->slot);
}

/* The end of a routine declared inside a routine: closes its pool, notes its piece of
 * the text and the shift of the frame behind it. */
static void nested_leave(emitter *em, const ir_stmt *s)
{
    struct regmem *rm = rm_of(em);
    int top = em->nopen == 1;
    int64_t delta = (int64_t)((em->real_base + em->temp_top + 3u) / 4u * 4u) -
                    ((int64_t)em->open_fe_end[em->nopen - 1] + em->shift_so_far);

    if (top)
    {
        em->reg_delta[em->nests] = delta;
    }
    else
    {
        em->in_end[em->nin] = em->open_fe_end[em->nopen - 1];
        em->in_delta[em->nin++] = delta;
    }
    em->shift_so_far += delta;
    pool_reset(em); /* the routine around it, or the next one: empty */
    if (top)
    {
        em->temp_base = TEMP_VIRTUAL;
        em->real_base = (uint32_t)((int64_t)em->body_top + em->shift_so_far);
    }
    else
    {
        /* back in the routine around it: its temporaries lie behind everything the
         * routine just ended has taken (a routine stands before any statement, so
         * nothing of that pool is alive) */
        int id = em->open_id[em->nopen - 2];
        em->temp_base = TEMP_VIRTUAL + ((uint32_t)(id + 1) * TEMP_REGION);
        em->reg_real[id] = (uint32_t)((int64_t)em->open_base[em->nopen - 2] + em->shift_so_far);
        em->real_base = em->reg_real[id];
    }
    em->sub_depth--;
    forget_everything(em);
    rm->go_pos = -1;
    em->nopen--;
    em->nest_from[em->npieces] = em->nest_open[em->nopen];
    em->nest_to[em->npieces] = em->len;
    em->nest_top[em->npieces++] = top;
    if (top)
    {
        em->nests++;
    }
    if (s->next && s->next->kind == IRS_LABEL)
    {
        em->nest_skip = s->next;
    }
}

static int nested_statement(emitter *em, const ir_stmt *s)
{
    int inside = em->sub_depth > 0 && em->sub_kind[em->sub_depth - 1] == 0;

    if (s->kind == IRS_JUMP && nested_entry(em, s->next))
    {
        if (em->npieces + em->nopen >= NEST_MAX)
        {
            limit_routine("more routines declared inside one routine than the back end has "
                          "room for");
            return 1;
        }
        em->nest_open[em->nopen++] = em->len;
        return 1; /* the jump around it is not written */
    }
    if (s == em->nest_skip)
    {
        em->nest_skip = NULL;
        return 1; /* nor is the label that jump went to */
    }
    if (nested_entry(em, s))
    {
        nested_enter(em, s);
        return 1;
    }
    if (!inside)
    {
        return 0;
    }
    if (s->kind == IRS_SUB_RETURN)
    {
        nested_sub_return(em, s);
        return 1;
    }
    if (s->kind == IRS_SUB_END)
    {
        nested_leave(em, s);
        return 1;
    }
    return 0;
}

/*
 * -g: THE LINE ENTRY IN FRONT OF THE CODE OF A SOURCE LINE
 *
 * Rule: in front of the first statement of a new source line, the line `.stabd 0104,0,N`
 *   with N the line in octal and a leading 0 (line 8 is 010). One entry for a run of
 *   statements of the same line. A local subroutine (IRS_SUB_ENTRY, IRS_SUB_END: a routine
 *   inside a routine, a FOR over a list, an ON handler) starts a new run, because the text
 *   of a routine inside a routine is moved in front of the routine around it (emit_unit,
 *   write_nested_first) and the code on both sides must carry its own entry. The head of
 *   a routine (ENTS, INIT) gets no entry: nd500-cc writes its first entry behind ENTS too.
 * Why: the form nd500-cc -g -S writes (pcc-nd500): 0104 is the stabs type N_SLINE (68),
 *   in octal like every number of its .stabd lines
 *   (docs/measurements/c-compilers-assembly-and-lines-2026-11-21.md section 3). nd500-as
 *   puts no byte into the text for it, and the jump sizes count none (jumps.c,
 *   scan_directive). The line of a statement is the one lowering gave it (src/planc/fe/lower.c;
 *   the labels and jumps at a closing word have the line of that word, end_line).
 */
static void debug_line(emitter *em, const ir_stmt *s)
{
    if (s->kind == IRS_SUB_ENTRY)
    {
        /* no entry here: it would stay behind in the routine around when the text of a
         * routine inside it is moved; the first statement inside writes the first one */
        em->dbg_last = 0;
        return;
    }
    if (s->kind == IRS_SUB_END)
    {
        em->dbg_last = 0;
    }
    if (s->line == 0 || s->line == em->dbg_last)
    {
        return;
    }
    em->dbg_last = s->line;
    out(em, "\t.stabd\t0104,0,0%" PRIo32 "\n", s->line);
}

/* One statement of the body (emit_unit); em->prev is the statement before it. */
static void gen_statement(emitter *em, const ir_stmt *s)
{
    gen_statement_1(em, s);
    em->prev = s;
}

static void gen_statement_1(emitter *em, const ir_stmt *s)
{
    limit_line = s->line;   /* for the message of limit_hit */
    limit_in_statement = 0; /* a limit in this statement is a new error */
    if (em->debug)
    {
        debug_line(em, s);
    }
    statement_begin(em, s->keep_temps);
    hidden_take(em, s); /* a word the front end made comes to life here */
    if (nested_statement(em, s))
    {
        return;
    }
    if (val_statement(em, s))
    {
        return;
    }
    /*
     * A STATEMENT THE REGISTER MEMORY DOES NOT WRITE STOPS THE COMPILE
     *
     * Rule: there is no other way to write a statement. Until round fourteen the kinds
     *   val_statement returned 0 for were written by old code between two fences
     *   (everything saved and forgotten before, everything forgotten after); the last of
     *   them (the entry, return and end of a handler or of the body of a FOR over a list,
     *   OUTPUT of a BYTES of the frame, a constant as a statement) went into the register
     *   memory in round fifteen, and no probe, no corpus program and no run-list program
     *   reached the old code any more. A construct that is not built is named here.
     */
    {
        static char limit_msg[160];
        snprintf(limit_msg, sizeof limit_msg,
                 "a statement the register memory does not write "
                 "(kind %d of the intermediate form, ir.h ir_stmt_kind)",
                 (int)s->kind);
        limit_hit(limit_msg);
    }
}

/* ---- data --------------------------------------------------------------------------- */

static void emit_bytes(emitter *em, const uint8_t *p, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
    {
        if (i % 12 == 0)
        {
            out(em, "%s        .byte ", i ? "\n" : "");
        }
        else
        {
            out(em, ", ");
        }
        out(em, "%u", (unsigned)p[i]);
    }
    if (n)
    {
        out(em, "\n");
    }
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
 *   src/planc/fe/layout.inc). This loop went through the list and took each offset as lying
 *   behind the one before: "later?", "user := 1", "later := 7" came out as a gap, 7, 1
 *   where the real object has 1, 7. A set constant of a statement lies among the
 *   literals of its routine (pool_const below).
 * Evidence: tests/oracle/dcl DCL10 lines 4 to 6 (real data 2270B: 1, 2274B: 7).
 * Limit: two data-elements never share a place here (an equivalence has no entry of its
 *   own); should two entries have the same offset they are written in list order.
 */
/*
 * THE STORAGE AND LATE MARKS (BUGS.md N21)
 *
 * Rule: a ".space" in the data is written between two local labels planc_stoN_d and
 *   planc_enoN_d (N from 0 through the whole file); the frame-size field of an entry
 *   instruction (INIT, ENTM, ENTS: "$n:w") is followed by one local text label
 *   planc_lateN_bB_t, where B is the number of bytes that lie between the end of the
 *   four-byte field and the label. They are labels only: no byte of code or data.
 * Why: PLANC-500 G writes declared storage as "REP n, LDI 0" and the frame size of a
 *   routine as zero bytes that it patches with FMO + ADI at the end of the routine. The
 *   a.out object holds the same bytes for ".space 4" and ".byte 0,0,0,0" and for the
 *   frame size written at once, so "ndlink --emit-nrf" cannot tell them without a mark.
 * Evidence: docs/measurements/emit-nrf-2026-10-20.md; the names are a contract with
 *   src/ndtools/ndlink/aorder.c (aout_read_extras).
 */
static void emit_space(emitter *em, uint64_t n)
{
    out(em, "planc_sto%u_d:\n", em->store);
    out(em, "        .space %" PRIu64 "\n", n);
    out(em, "planc_eno%u_d:\n", em->store++);
}

/* The late mark after the frame-size field of an entry instruction; `back` is the number
 * of bytes of the instruction that follow the field. */
static void late_mark(emitter *em, unsigned back)
{
    out(em, "planc_late%u_b%u_t:\n", em->late_n++, back);
}

/* One data-element of emit_data: its alignment or gap, its labels and its bytes. `pos` is
 * the place the previous one ended; the place this one ends is returned. */
static uint32_t emit_data_var(emitter *em, const ir_var *v, uint32_t pos, uint32_t after)
{
    if (after)
    {
        if (v->align >= 4)
        {
            out(em, "        .align 2\n");
        }
        else if (v->align == 2)
        {
            out(em, "        .align 1\n");
        }
    }
    else if (v->offset > pos) /* the gap alignment leaves: zeros */
    {
        /* no storage mark: the real compiler writes the gap as plain zero bytes (LDI), not as
         * declared storage (N21, KW01: LDI 0000 between two REP groups) */
        out(em, "        .space %" PRIu64 "\n", (uint64_t)(v->offset - pos));
    }
    if (v->exported)
    { /* reached from other modules: link_name() */
        char ln[64];
        /* the ALIAS of the declaration is not the definition's name (ir.h, def_plain) */
        link_name(v->name, v->def_plain ? NULL : v->alias, ln, sizeof ln);
        out(em, "        .globl %s\n", ln);
        out(em, "%s:\n", ln);
    }
    out(em, "%s%s:\n", em->dp, v->name);
    if (v->init)
    {
        emit_bytes(em, v->init, v->size);
    }
    else
    {
        emit_space(em, (uint64_t)v->size);
    }
    return v->offset + v->size;
}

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
    size_t i;
    size_t k;
    size_t n = 0;
    const ir_var **order = malloc((u->nvars + 1) * sizeof *order);
    char *keep_text = em->text;
    size_t keep_len = em->len;
    size_t keep_cap = em->cap;

    if (!order)
    {
        limit_memory();
        return;
    }
    for (i = 0; i < u->nvars; i++)
    { /* by place; equal places keep their list order */
        const ir_var *v = &u->vars[i];
        if (v->external || v->nameless || v->after != after)
        {
            continue;
        }
        for (k = n; k > 0 && order[k - 1]->offset > v->offset; k--)
        {
            order[k] = order[k - 1];
        }
        order[k] = v;
        n++;
    }
    if (after)
    {
        /* behind the literals written so far: into the same buffer they are kept in */
        if (!n)
        {
            free(order);
            return;
        }
        em->text = em->late;
        em->len = em->late_len;
        em->cap = em->late_cap;
        /* THE ROUTINE-END MARK IN THE DATA (BUGS.md N21). Rule: one local data label
         * planc_rdN_d (N the number of the pair of order marks that follows) in front of the
         * data-elements declared behind a routine, i.e. behind the literals of that routine.
         * Why: the
         * real compiler patches the frame size of a routine (FMO, ADI) when the literals
         * of the routine are written and before the data-elements that follow it (DL01);
         * the object holds the data in this order but not where the routine ended. The
         * name is a contract with src/ndtools/ndlink/aorder.c. */
        out(em, "planc_rd%u_d:\n", em->sync); /* the number of the pair that follows */
    }
    else
    {
        out(em, "        .data\n");
        /* A further module is an object of its own (ND500_OBJECT_SEPARATOR, emit.h): its
         * data starts at 0 of that object, and the loader moves the data address up to a
         * whole word before every object, as the real linker does before every module
         * (NDL_DATA_ALIGNMENT, src/ndtools/ndlink/link.h). So no ".align" and no module
         * mark planc_modN_d is written here any more; src/ndtools/ndlink/aorder.c still
         * reads such marks (BUGS.md N21). */
    }
    for (i = 0; i < n; i++)
    {
        pos = emit_data_var(em, order[i], pos, after);
    }
    if (after)
    {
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

static void routine_text(emitter *em, const ir_routine *rt);

/* Declares every name that lies in another module, and every exported one. */
static void emit_global_decls(emitter *em, const ir_unit *unit)
{
    size_t i;
    char ln[64];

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
    for (i = 0; i < unit->nvars; i++)
    {
        if (unit->vars[i].external || unit->vars[i].exported)
        {
            out(em, "        .globl nddrf_%s\n", /* N18: see var_name */
                link_name(unit->vars[i].name, unit->vars[i].alias, ln, sizeof ln));
        }
    }
    for (i = 0; i < unit->nroutines; i++)
    {
        if (unit->routines[i].external || unit->routines[i].exported)
        {
            out(em, "        .globl ndref_%s\n", /* N18: see var_name */
                link_name(unit->routines[i].name, unit->routines[i].alias, ln, sizeof ln));
        }
    }
}

/* One module: its data, then its routines. */
/*
 * nd500_emit_src: the type text of a stab (emit.h) when the front end gave none - what the
 * size says: "byte", "word" or "N bytes", the words of src/planc/fe/lower.c dbg_type_put.
 */
static void dbg_size_type(uint32_t size, char *buf, size_t cap)
{
    if (size == 1 || size == 2)
    {
        snprintf(buf, cap, "%s", size == 1 ? "byte" : "word");
    }
    else
    {
        snprintf(buf, cap, "%" PRIu32 " bytes", size);
    }
}

/* nd500_emit_src: the N_STSYM stab of every data-element that has its place in this module
 * (not IMPORTed, not a nameless constant), with "(LO:HI)" behind the type of an array of one
 * dimension. Written behind all of the module, where every label it names is defined. */
static void dbg_module_vars(emitter *em, const ir_unit *unit)
{
    size_t i;
    if (em->dbg_src == NULL)
    {
        return;
    }
    out(em, "        .data\n");
    for (i = 0; i < unit->nvars; i++)
    {
        const ir_var *v = &unit->vars[i];
        char label[160];
        char type[64];
        if (v->external || v->nameless || v->name == NULL)
        {
            continue;
        }
        if (v->dbg_type == NULL)
        {
            dbg_size_type(v->is_array ? v->elem_size : v->size, type, sizeof type);
            if (v->is_array && v->elem_size != 0 && v->count != 0)
            {
                size_t n = strlen(type);
                snprintf(type + n, sizeof type - n, "(%" PRId32 ":%" PRId64 ")", v->lower,
                         (int64_t)v->lower + (int64_t)v->count - 1);
            }
        }
        out(em, "\t.stabs\t\"%s:%s\",046,0,0,%s\n", v->name,
            v->dbg_type != NULL ? v->dbg_type : type, var_name(em, v, label, sizeof label));
    }
}

/* nd500_emit_src: the N_FUN stab of a routine at its entry label, and the N_LSYM stab of
 * each named local of its frame (ir_routine.names): NAME:TYPE at B + offset. */
static void dbg_routine_names(emitter *em, const ir_routine *rt, const char *label)
{
    const ir_frame_name *nm;
    if (em->dbg_src == NULL || rt->name == NULL)
    {
        return;
    }
    out(em, "\t.stabs\t\"%s\",044,0,0,%s\n", rt->name, label);
    for (nm = rt->names; nm != NULL; nm = nm->next)
    {
        char type[64];
        if (nm->dbg_type == NULL)
        {
            dbg_size_type(nm->size, type, sizeof type);
        }
        out(em, "\t.stabs\t\"%s:%s\",0200,0,0,%" PRIu32 "\n", nm->name,
            nm->dbg_type != NULL ? nm->dbg_type : type, nm->offset);
    }
}

static void emit_unit(emitter *em, const ir_unit *unit)
{
    size_t r;
    uint32_t routines_done = 0; /* routines of the module written so far */

    em->unit = unit;
    free(em->text_done);
    em->text_done = calloc(unit->nstrings + 1, 1);
    free(em->const_done);
    em->const_done = calloc(unit->nvars + 1, 1);
    if (!em->text_done || !em->const_done)
    {
        limit_memory(); /* both are given back by nd500_emit (free_after_limit) */
        return;
    }
    if (em->module)
    {
        snprintf(em->dp, sizeof em->dp, "d%d_", em->module + 1);
        snprintf(em->pp, sizeof em->pp, "p%d_", em->module + 1);
    }
    else
    {
        snprintf(em->dp, sizeof em->dp, "d_");
        snprintf(em->pp, sizeof em->pp, "p_");
    }
    if (em->module)
    {
        /* ONE OBJECT PER MODULE (emit.h, ND500_OBJECT_SEPARATOR): the object of the module
         * before ends here, with its end labels (nd500_emit, "WHERE THE CODE AND THE DATA
         * END"), and this module starts an object of its own. The numbered marks that
         * src/ndtools/ndlink/aorder.c reads count from 0 in every object (it checks that
         * the pairs start at 0 and that a number is below the object's symbol count). */
        out(em, "        .text\nplanc_text_end:\n        .data\nplanc_data_end:\n");
        out(em, "%s", ND500_OBJECT_SEPARATOR);
        em->sync = 0;
        em->store = 0;
        em->late_n = 0;
        em->nested_ends = 0;
        em->mains = 0;
    }
    out(em, "# ND-500 code for PLANC module %s - made by the new PLANC compiler\n", unit->module);
    if (em->dbg_src != NULL) /* N_SO at the top of every object */
    {
        /* nd500_emit_src: N_SO, the source file the line entries are lines of */
        out(em, "\t.stabs\t\"%s\",0144,0,0,0\n", em->dbg_src);
    }
    emit_global_decls(em, unit);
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
     *   and symbols in hash order. With the marks src/ndtools/ndlink puts the stream together
     *   again. They are labels only: no byte of code or data.
     * Evidence / limit: as at var_name - docs/ndlink/link-information-format.md, probes
     *   LK01 to LK03; the name planc_sync is a contract with src/ndtools/ndlink.
     */
    out(em, "planc_sync%u_d:\n", em->sync); /* N18: the data up to here ... */
    /* nd500-as pads the code and the data of an object to an even length; the real
     * compiler's module has its true length (the smallest probe, GEN04: 23 bytes of code
     * from the real compiler, 24 from the assembler - one header byte in the :DOM). The
     * comment audit of 2026-10-12 wrote this down as an open difference. It is met
     * since, and not in the text written here: the object ends with the labels
     * planc_text_end and planc_data_end (nd500_emit below) and ndlink loads the true
     * length (aout_true_length in src/ndtools/ndlink/link.c). The assembler's rounding itself
     * stays, BUGS.md C5. */
    out(em, "        .text\n");
    out(em, "planc_sync%u_t:\n", em->sync++); /* N18: ... lies in front of this text */
    for (r = 0; r < unit->nroutines; r++)
    {
        const ir_routine *rt = &unit->routines[r];
        if (rt->outer || rt->external) /* inside the routine around it (CP 2.4), or in
                                           another module (CP 1.6) */
        {
            continue;
        }
        routine_text(em, rt);
        if (limit_out_of_memory)
        {
            return; /* the compile ends */
        }
        em->label_base += rt->nlabels;
        /* the data-elements declared between this routine and the next: emit_data */
        emit_data(em, ++routines_done);
        { /* N18: text up to here, then data up to here
                                           (THE ORDER MARKS above) */
            char mark[48];
            out(em, "planc_sync%u_t:\n", em->sync);
            snprintf(mark, sizeof mark, "planc_sync%u_d:\n", em->sync++);
            grow(&em->late, &em->late_len, &em->late_cap, mark, strlen(mark));
        }
    }
    /* the literals and descriptors of this module's code, behind its data-elements */
    if (em->late_len)
    {
        out(em, "        .data\n");
        grow(&em->text, &em->len, &em->cap, em->late, em->late_len);
        em->late_len = 0;
    }
    dbg_module_vars(em, unit);
    em->string_base += unit->nstrings;
    em->module++;
}

/* The text of one routine body as make_body leaves it. */
typedef struct
{
    char *body;
    size_t body_len;
    uint32_t demand; /* the stack demand the entry instruction states */
    int ends_with_return;
} routine_body;

/* Makes the code of the body of rt into a buffer of its own. */
static void make_body(emitter *em, const ir_routine *rt, routine_body *b)
{
    const ir_stmt *s;
    char *head = em->text;
    size_t head_len = em->len;
    size_t head_cap = em->cap;

    b->ends_with_return = 0;
    /* The body is made first, into a buffer of its own: the stack demand that the
     * entry instruction states is only known when the body is done. */
    em->head = head; /* kept where the way out after a limit finds it */
    em->text = NULL;
    em->len = em->cap = 0;
    em->rt = rt;
    em->temps = em->max_temps = em->temp_floor = 0;
    /* the frame up to real_base is the front end's (CP 2.3); a temporary is
     * written with an offset from TEMP_VIRTUAL up until the body is done */
    frame_plan(em, rt);
    em->temp_base = TEMP_VIRTUAL;
    routine_begin(em, rt); /* the register memory starts empty (regs.inc) */
    em->nests = 0;
    em->npieces = em->nopen = em->nin = 0;
    em->next_id = em->nregions;
    em->nest_skip = NULL;
    em->dbg_last = 0; /* -g: every routine starts with its own line entry */
    em->prev = NULL;
    limit_stop_routine = 0;
    for (s = rt->body; s; s = s->next)
    {
        if (limit_out_of_memory || limit_stop_routine)
        {
            break; /* the rest of the routine is not written (limit_memory, limit_routine) */
        }
        gen_statement(em, s);
        /* a CASE written as a jump through a table: the compares and jumps that say
         * the same are left out (ir.h, IRS_CASE; regs.inc, val_statement) */
        if (s->kind == IRS_CASE && s->chain_end)
        {
            s = s->chain_end;
        }
        pool_flush(em);
        b->ends_with_return = s->kind == IRS_RETURN || s->kind == IRS_ERRETURN;
    }
    b->body = em->text;
    b->body_len = em->len;
    em->head = NULL; /* the head is the text again */
    em->text = head;
    em->len = head_len;
    em->cap = head_cap;
    b->demand = (em->real_base + em->temp_top + 3u) / 4u * 4u; /* temp_new */
}

/* Takes the code of the routines declared inside rt out of the body and writes it first
 * (the rule below); *body_len_io is the length of the body before and after. */
static void write_nested_first(emitter *em, const ir_routine *rt, char *body, size_t *body_len_io)
{
    size_t body_len = *body_len_io;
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
    if (em->npieces > 0) /* a count, never below 0; > 0 also tells the compiler so */
    {
        size_t pre_len = 0;
        size_t keep = 0;
        size_t at = 0;
        int k;
        int j;
        /* the size of the pieces: every one without the pieces inside it */
        for (k = 0; k < em->npieces; k++)
        {
            pre_len += em->nest_to[k] - em->nest_from[k];
        }
        em->pre = malloc(pre_len + 1 + (size_t)em->npieces * 40u); /* + the end marks */
        if (!em->pre)
        {
            limit_memory(); /* body is given back by routine_text */
            return;
        }
        pre_len = 0;
        for (k = 0; k < em->npieces; k++)
        {
            /* the text of piece k, less each piece that lies inside it (they are
                 * written on their own, and ended before k did: j < k) */
            size_t from = em->nest_from[k];
            size_t to = em->nest_to[k];
            size_t cur = from;
            for (;;)
            {
                size_t nxt = to;
                size_t nto = to;
                int found = 0;
                for (j = 0; j < k; j++)
                {
                    if (em->nest_from[j] >= cur && em->nest_to[j] <= to &&
                        (!found || em->nest_from[j] < nxt))
                    {
                        nxt = em->nest_from[j];
                        nto = em->nest_to[j];
                        found = 1;
                    }
                }
                memcpy(em->pre + pre_len, body + cur, nxt - cur);
                pre_len += nxt - cur;
                if (!found)
                {
                    break;
                }
                cur = nto;
            }
            /* THE END MARK OF A NESTED ROUTINE (BUGS.md N21). Rule: one local text label
             * planc_rtN_t (N from 0 through the file) behind the code of every routine that
             * is declared inside another. Why: PLANC-500 G ends every routine, nested or
             * not, with a switch to the data and back (DMO, PMO); the a.out object has no
             * trace of where the nested routines end. Evidence: probes GEN07 and BE15.
             * The name is a contract with src/ndtools/ndlink/aorder.c. */
            pre_len += (size_t)sprintf(em->pre + pre_len, "planc_rt%u_t:\n", em->nested_ends++);
        }
        /* the body: everything but the pieces of the first level, which end in the
             * order they stand in the body */
        for (k = 0; k < em->npieces; k++)
        {
            if (!em->nest_top[k])
            {
                continue;
            }
            memmove(body + keep, body + at, em->nest_from[k] - at);
            keep += em->nest_from[k] - at;
            at = em->nest_to[k];
        }
        memmove(body + keep, body + at, body_len - at);
        body_len = keep + (body_len - at);
        em->raw = body; /* given back by the way out after a limit */
        frame_rewrite_text(em, rt, em->pre, pre_len);
        em->raw = NULL;
        free(em->pre);
        em->pre = NULL;
    }
    *body_len_io = body_len;
}

/* Writes the entry of rt: INIT for the main program, else the label, ENTM or ENTS and the
 * fetch of the parameters and the in-value. */
/* -g: INIT and ENTM with a stack array are the code of the INISTACK statement, which makes
 * no ir_stmt (ir.h, stack_line; BUGS.md P3): its line entry stands in front of them, in the
 * form of debug_line. */
static void debug_stack_line(emitter *em, const ir_routine *rt)
{
    if (em->debug && rt->stack_again)
    {
        /* which line G gives the INIT of a second INISTACK (ir.h, stack_again) with -g
         * was not measured */
        limit_hit("-g with a second INISTACK in the main program (not measured)");
    }
    if (em->debug && rt->stack_line != 0)
    {
        out(em, "\t.stabd\t0104,0,0%" PRIo32 "\n", rt->stack_line);
    }
}

static void write_entry(emitter *em, const ir_routine *rt, uint32_t demand)
{
    if (rt->is_main)
    {
        /* A SECOND PROGRAM IN ONE MODULE (src/ndtools/ndlink/aorder.c, aout_is_start_symbol):
         * the first PROGRAM of the module is planc_start, a further one planc_start_K
         * (K = 2, 3 ...). PLANC-500 G writes an MSA group for each (probe dcl/QR01) and
         * ND Linker B01 keeps the first, with a warning; an nd500-as object can define one
         * name once only. */
        if (em->mains++ == 0)
        {
            out(em, "        .globl planc_start\n");
            out(em, "planc_start:\n");
        }
        else
        {
            out(em, "        .globl planc_start_%u\n", em->mains);
            out(em, "planc_start_%u:\n", em->mains);
        }
        out(em, "%s%s:\n", em->pp, rt->name);
        {
            char lab[160];
            snprintf(lab, sizeof lab, "%s%s", em->pp, rt->name);
            dbg_routine_names(em, rt, lab);
        }
        /* PROGRAM + INISTACK are one instruction, INIT: the stack array, the stack
             * demand of the main program as a word, the size of the array as a halfword
             * (CP 2.1). */
        debug_stack_line(em, rt);
        if (rt->stack->size <= 31)
        {
            /* G writes the size as the shortest constant (below); a size that fits the
             * one-byte form (-32 to 31) was not measured in this place */
            limit_hit("an INISTACK array of 31 bytes or less (the size form of INIT was not "
                      "measured)");
        }
        if (rt->stack->size <= 127)
        {
            /* the size as CD and one byte: PLANC-500 G, probe STM10 (a2(0:9), 40 bytes:
             * "(LDI,2) 50B", CD 28); 244 bytes and more are CE and two bytes (probes with
             * a stack of 0:60, "(LDI,3) 364B") - the rule of raw_number */
            out(em, "        init %s%s,$%" PRIu64 ":w,$%" PRIu64 ":b\n", em->dp,
                rt->stack->name, (uint64_t)demand, (uint64_t)rt->stack->size);
            late_mark(em, 2); /* N21: mode byte + 1 byte follow */
        }
        else
        {
            out(em, "        init %s%s,$%" PRIu64 ":w,$%" PRIu64 ":%s\n", em->dp,
                rt->stack->name, (uint64_t)demand, (uint64_t)rt->stack->size,
                rt->stack->size <= 32767 ? "h" : "w");
            late_mark(em, rt->stack->size <= 32767 ? 3 : 5); /* N21: mode byte + 2 or 4 bytes follow */
        }
    }
    else
    {
        /* ENTS with the stack demand as a word constant; a routine with an in-value
             * stores it on entry (CP 2.2) */
        if (rt->exported)
        { /* called from other modules: link_name() */
            char ln[64];
            link_name(rt->name, rt->alias, ln, sizeof ln);
            out(em, "        .globl %s\n", ln);
            out(em, "%s:\n", ln);
        }
        {
            char own[160]; /* own_routine_name: an operator name is spelt out */
            out(em, "%s:\n", own_routine_label(em, rt, own, sizeof own));
            dbg_routine_names(em, rt, own);
        }
        if (rt->stack)
        {
            /* a stack of its own: ENTM with the array, the stack demand and the
                 * size of the array, as INIT has them (CP 2.1, probe GEN34); then the
                 * parameters and the value slot are fetched from where the caller put
                 * them (probe BE28) */
            debug_stack_line(em, rt);
            out(em, "        entm %s%s,$%" PRIu64 ":w,$%" PRIu64 ":%s\n", em->dp, rt->stack->name,
                (uint64_t)demand, (uint64_t)rt->stack->size, rt->stack->size <= 32767 ? "h" : "w");
            late_mark(em, rt->stack->size <= 32767 ? 3 : 5); /* N21 */
            if (rt->param_bytes)
            {
                out(em, "        r := b.0\n");
                out(em, "        r := r.8\n");
                out(em, "        by bmove r.20,b.20,$%" PRIu64 "\n", (uint64_t)rt->param_bytes);
            }
        }
        else
        {
            out(em, "        ents $%" PRIu64 ":w\n", (uint64_t)demand);
            late_mark(em, 0); /* N21 */
        }
        if (rt->in_slot >= 0)
        {
            out(em, "        %s =: b.%" PRId64 "\n",
                rt->in_real == IR_REAL_D ? "d1" : rt->in_real ? "f1" : r1(rt->in_size),
                (int64_t)rt->in_slot);
        }
    }
}

/* Writes the code of one routine of this module that is not inside another routine. */
static void routine_text(emitter *em, const ir_routine *rt)
{
    routine_body b;
    char *body;
    size_t body_len;

    int limits_before = limit_count;

    make_body(em, rt, &b);
    body = b.body;
    body_len = b.body_len;
    if (limit_count != limits_before)
    {
        /* a limit was hit in the body: its offsets and pieces may not be what the text
         * holds, so it is not put together; no text is given back at the end anyway
         * (nd500_emit) */
        free(body);
        return;
    }
    write_nested_first(em, rt, body, &body_len);
    if (limit_out_of_memory)
    {
        free(body);
        return;
    }
    write_entry(em, rt, b.demand);
    em->raw = body; /* given back by frame_rewrite, or by the way
                                           out after a limit */
    frame_rewrite(em, rt, body_len);
    if (rt->is_main)
    {
        out(em, "        call 0xf8000000,$0\n"); /* the end of the program (CP 2.1) */
    }
    else if (!b.ends_with_return && !rt->end_unreached)
    {
        leave(em, "ret"); /* ENDROUTINE (CP 2.2) */
    }
    /* (rt->end_unreached: the routine ends with a CASE no way leads out of - ir.h,
         * and case_never_falls_out in src/planc/fe/lower.c; probe BE09 line 32) */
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
}

char *nd500_emit_facts(const ir_unit *unit, size_t *len, ir_facts *facts)
{
    char *text;
    fact_sink = facts;
    text = nd500_emit(unit, len);
    fact_sink = NULL;
    return text;
}

/* Gives back every buffer of the emitter after a limit was hit, and clears it. A limit
 * can be hit while a routine body is made, with the text set aside (head) and the body
 * or the pieces of the routines inside it in their own buffers (raw, pre): each of them
 * is given back here, whichever is still held. */
static void free_after_limit(emitter *em)
{
    free(em->text);
    free(em->head); /* set aside while a routine body was made */
    free(em->raw);  /* the body frame_rewrite was reading */
    free(em->pre);  /* the routines inside the routine being written */
    free(em->hid_slot);
    free(em->hid_region);
    free(em->hid_real);
    free(em->late);
    free(em->pend_text);
    free(em->pend_desc);
    free(em->text_done);
    free(em->const_done);
    if (em->rm)
    {
        free(em->rm->lab);
        while (em->rm->ncases > 0)
        {
            free(em->rm->cases[--em->rm->ncases].text);
        }
        free(em->rm);
    }
    memset(em, 0, sizeof *em);
}

/* nd500_emit_g (emit.h): -g for this run, read after the memset of the emitter */
static int run_debug;
static const char *run_source; /* nd500_emit_src (emit.h), read like run_debug */

char *nd500_emit_g(const ir_unit *unit, size_t *len, int debug)
{
    char *text;
    run_debug = debug;
    text = nd500_emit(unit, len);
    run_debug = 0;
    return text;
}

char *nd500_emit_src(const ir_unit *unit, size_t *len, const char *source)
{
    char *text;
    run_source = source;
    text = nd500_emit_g(unit, len, 1);
    run_source = NULL;
    return text;
}

char *nd500_emit(const ir_unit *unit, size_t *len)
{
    static emitter ems; /* static: the emitter is large (tables of NEST_MAX and
                           TEMP_SLOTS entries) */
    emitter *em = &ems;
    const ir_unit *run_unit = unit;

    memset(em, 0, sizeof *em);
    em->debug = run_debug;
    em->dbg_src = run_debug ? run_source : NULL;
    sym_em = em;
    limit_line = 0;
    limit_text[0] = '\0';
    limit_count = 0;
    limit_in_statement = 0;
    limit_out_of_memory = 0;
    limit_stop_routine = 0;
    /* the register memory is made here, once for the run: every later rm_of finds it, so
     * none of the many callers of rm_of has to cope with a NULL (regs.inc) */
    if (rm_of(em) == NULL)
    {
        if (len)
        {
            *len = 0;
        }
        return NULL;
    }
    for (; run_unit && !limit_out_of_memory; run_unit = run_unit->next)
    {
        emit_unit(em, run_unit);
    }
    if (limit_count)
    {
        /* one or more limits of the back end were hit: each message is printed; the
         * count, then no text (A LIMIT OF THE BACK END ITSELF IS A COMPILE ERROR) */
        fprintf(stderr, "nd500 back end: %d %s, no code written\n", limit_count,
                limit_count == 1 ? "error" : "errors");
        free_after_limit(em);
        if (len)
        {
            *len = 0;
        }
        return NULL;
    }
    /*
     * WHERE THE CODE AND THE DATA END
     *
     * Rule: the object says where its text and its data end, with the two labels
     *   planc_text_end and planc_data_end (not global).
     * Why: nd500-as rounds both parts up to an even length with a zero byte; the real
     *   compiler's module has its true length. ndlink reads the two labels and loads the
     *   true length (src/ndtools/ndlink/link.c, AOUT_TEXT_END_SYMBOL - the whole story is there).
     * Evidence: GEN04 - program size 24 in our domain, 23 in the real one, before this.
     * Limit: they must stay the last thing in each part; nothing may be written after
     *   them. BUGS.md C5 (the assembler's rounding itself is not ours to change).
     */
    out(em, "        .text\nplanc_text_end:\n        .data\nplanc_data_end:\n");
    if (em->rm)
    {
        free(em->rm->lab);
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
        char why[700];
        size_t sized_len = 0;
        char *sized = nd500_size_jumps(em->text, em->len, &sized_len, why, sizeof why);
        if (!sized)
        {
            /* A line the pass cannot size is a fault of this back end, and it ends the
             * COMPILE, not the process: the message says which line, no text is given
             * back and the driver ends with a non-zero status. Until 2026-10-12 this
             * was abort() - a signal, exit 134 - found with probe DCL11, where a
             * data-element declared twice had a label the pass could not read. */
            fprintf(stderr, "%s\n", why);
            free(em->text);
            if (len)
            {
                *len = 0;
            }
            return NULL;
        }
        free(em->text);
        em->text = sized;
        em->len = sized_len;
    }
    if (len)
    {
        *len = em->len;
    }
    return em->text;
}
