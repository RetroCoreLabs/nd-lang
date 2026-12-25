/*
 * lower.c - turns the checked syntax tree into the intermediate form of src/planc/ir/ir.h.
 *
 * Only the compiler driver calls this; the linter and the language server stop before it.
 *
 * A construct the intermediate form does not cover yet is REFUSED with a diagnostic that
 * names it. Nothing is ever dropped silently: a program either lowers completely or
 * planc_lower returns NULL.
 *
 * "CP n.n" is a section of docs/be-nd500/code-patterns.md (what the real PLANC-500 G
 * compiler was measured to do), "BE nn" a probe in tests/oracle/be whose findings are in
 * docs/measurements/backend-2026-10-11.md, "RM nnnn" a line of the PLANC Reference Manual.
 *
 * THE FRAME OF A ROUTINE is laid out here, because callers and the routine itself must
 * agree on it and the real library and the real compiler's code use the same layout
 * (CP 2.3):
 *     0 .. 19     PREVB, RETA, FREES, ERRCODE, N
 *     20 ..       the parameters in the order written, each aligned as its type; an array
 *                 or BYTES parameter is a 12-byte descriptor (CP 3.4), a record
 *                 parameter one word that holds the address of the record (CP 3.4,
 *                 probe BE26)
 *     then        ONE slot for the in-value and/or the out-value
 *     then        the locals in the order declared, each aligned as its type
 *     then        for every routine declared inside this one: a slot for its return
 *                 address, its parameters, its value slot and its locals (CP 2.4)
 * The back end puts its temporaries after all of that.
 * That is the ND-500. The order is the same on the ND-100, the head and the sizes are
 * not: see THE FRAME PER MACHINE below, which is the one place that knows.
 */
#include "fe_internal.h"
#include "planc_lower.h"
#include "realnum.h"
#include "realnum100.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARAMS 64
/* Arrays of up to three dimensions are indexed (dims_index): the last index counts fastest,
 * measured for three on PLANC-500 G and PLANC-100 F (probe DA3D). More than three is not
 * measured and stays refused. */
#define MAX_DIMS   3
/* The head of the frame is a matter of the machine: frame_head() and frame_errcode()
 * below ("THE FRAME PER MACHINE"). On the ND-500 they are 20 - PREVB, RETA, FREES, ERRCODE,
 * N (RM 12329-12338) - and 12 - B.14B, where a handler keeps the error value (CP 6.7). */

/* What a name inside a routine stands for. */
typedef enum
{
    F_SLOT, /* storage in the frame: a local, a value parameter */
    F_DESC, /* a 12-byte array descriptor in the frame: an array parameter */
    F_REF,  /* a word in the frame that holds the ADDRESS of the
                                   data-element: a parameter of a STANDARD routine (CP 3.5:
                                   "W1 := IND(B.24B)"), or a record parameter of any
                                   routine (CP 3.4: "R := B.24B:S") */
    F_PTR   /* THE ND-100 ONLY: an array or BYTES declared in a routine
                                   or in the main program. The frame holds ONE word, the
                                   address the array has for index 0; the elements lie
                                   behind the words for values that wait, which the front
                                   end cannot know (ir.h, ir_local_array;
                                   docs/be-nd100/data-patterns.md 2.6) */
} fkind;

/* The bounds of an array data-element, one pair per dimension. */
typedef struct
{
    int ndims;
    int32_t lo[MAX_DIMS];
    int32_t hi[MAX_DIMS];
} bounds;

typedef struct
{
    const fe_sym *sym;
    fkind kind;
    uint32_t offset; /* from the frame base */
    bounds dims;     /* F_SLOT arrays */
    int one_word;    /* F_DESC: the parameter of a STANDARD routine, ONE word (the address
                      * for index 0) and not three (probe SA01) */
    int desc2;       /* F_DESC: a BYTES ARRAY, two dimensions: six words (probe RW03) */
    int std_ref;     /* F_REF: the parameter of a STANDARD routine */
} fsym;

/* Where the parameters of a routine lie - the same for the routine and for its callers. */
typedef struct
{
    int nparams;
    uint32_t offset[MAX_PARAMS];
    uint8_t size[MAX_PARAMS]; /* 1, 2, 4; 12 for a descriptor */
    uint8_t is_desc[MAX_PARAMS]; /* 1: an array, 2: a BYTES ARRAY of two dimensions (24 bytes) */
    uint8_t is_rec[MAX_PARAMS]; /* a record: the slot is a word that holds the
                                           address of the record (CP 3.4 line 34) */
    uint8_t is_ref8[MAX_PARAMS]; /* ND-100 layout, a REAL8: the slot is ONE word that holds
                                           the address of the four words (probe
                                           tests/oracle100 R8N06: "show(a)" is LDA (a) ;
                                           STA ,X 6); size[] stays 8, the size of the value */
    /* the in-value / out-value is a record of this many bytes, passed as its address in W1
     * (CP 3.4 line 36, CP 3.5 line 38); 0: it is not */
    uint32_t in_rec;
    uint32_t out_rec;
    uint8_t type_size[MAX_PARAMS]; /* STANDARD: bytes of the parameter's type; its
                                           slot holds an address and is a word */
    int standard;                  /* ROUTINE STANDARD (CP 3.5), and ROUTINE REFERENCE, which
                                           is laid out the same (probe tests/oracle/be AQ02) */
    int reference;                 /* ROUTINE REFERENCE: as STANDARD, and IF K RET follows
                                           the call (probe AQ02) */
    int no_kret;                   /* DOMAIN, STANDARD REFERENCE: no IF K RET after the
                                           call (ir_routine.no_kret) */
    int32_t value_slot;           /* in-value / out-value slot, or -1 */
    uint8_t in_size;               /* 0: none */
    uint8_t out_size;              /* 0: none */
    uint8_t in_real;               /* IR_REAL_F or IR_REAL_D: the in-value is a REAL, REAL8 */
    uint8_t out_real;              /* IR_REAL_F or IR_REAL_D: the out-value is a REAL, REAL8 */
    uint32_t end;                  /* first byte after parameters and value slot */
    int ok;                        /* 0: a type in the heading is not compiled yet */
} signature;

typedef struct
{
    const fe_sym *sym;
    const fe_node *node; /* the N_ROUTINE that has the body */
    ir_routine *ir;
    signature sig;
} rinfo;

typedef struct
{
    const fe_sym *sym;
    int label;
    int depth; /* how many local subroutines it is inside */
} label_entry;

/* One routine being lowered. A routine declared inside another one has a context of its
 * own, linked to the one around it. */
typedef struct rctx
{
    struct rctx *up;
    const fe_node *node;
    rinfo *info;
    fsym *syms;
    size_t nsyms;
    size_t capsyms;
} rctx;

/* One routine around a routine inside a routine, for a debugger: the routine whose names
 * (ir_frame_name) the inner one also sees, and the one around that (NULL: none). A routine
 * C in B in A sees B's names and A's; all lie in A's frame, at B + offset (lower_routine_inside). */
struct dbg_level
{
    const ir_routine *owner;
    const struct dbg_level *up;
};

typedef struct
{
    planc_result *res;
    ir_unit *unit;
    fe_sym **syms; /* syms[i] is the data-element unit->vars[i] was made from */
    bounds *gdims; /* gdims[i]: the bounds of unit->vars[i] */
    rinfo *rinfos;
    size_t nrinfos;
    ir_routine *routine; /* the routine whose statement list is being built: for a
                                   routine inside a routine, the outermost one */
    ir_stmt **tail;      /* where the next statement of the routine is linked in */
    rctx *cx;
    int failed;
    int loop_exit;       /* label a WHILE leaves to; -1 outside a loop */
    int sub_depth;       /* > 0: inside a local subroutine */
    int in_nested;       /* > 0: inside a routine that is declared in a routine */
    ir_routine *dbg_owner; /* the routine whose names for a debugger (ir_frame_name) a local
                            * declaration adds to: the routine inside a routine being lowered,
                            * NULL: lw->routine (dbg_names_of) */
    const struct dbg_level *dbg_around;  /* the routines around the routine inside a routine
                                         * being lowered, innermost first (dbg_level); NULL:
                                         * none */
    int in_handler;     /* > 0: inside ON ... ENDON */
    uint32_t leave_slot; /* inside a routine that is declared in a routine: the slot
                                   of its return address; 0 elsewhere */
    int on_error;        /* 1 + label of the ON ROUTINEERROR handler in force, or 0 */
    int on_assert;       /* 1 + label of the ON ASSERTFALSE handler in force, or 0 */
    label_entry *labels;
    size_t nlabels;
    size_t caplabels;
    size_t room;          /* how many entries unit->vars has room for */
    const char **exports; /* the names in the EXPORT statements of the module */
    const char **export_alias; /* per name: the one ALIAS text behind it in its EXPORT, or
                                   NULL (none, or a list "ALIAS 'x' OR 'y'": row 17 of
                                   docs/measurements/cross-compiler-gaps-2026-12-17.md) */
    const char **export_first; /* per name: the first ALIAS text behind it in its EXPORT, or
                                   NULL. fe_symbols_finish (support.c) copies it into the
                                   symbol's info.alias for the editor when the declaration
                                   has none; link_alias_of tells the two apart by it */
    uint8_t *export_sys;        /* per name: 1 = EXPORT (SYSTEM), the link name "#" + name */
    size_t nexports;
    int bits_ok; /* 1 only while the place being lowered is read as a value
                                   or is the target of a plain store: the two uses of a
                                   place packed by bits that are built (src/planc/fe/packed.inc,
                                   packed_take_bits) */
    int bits_addr; /* 1 only while the place under ADDR is lowered: a component of
                                   some bits is then the byte PLANC-500 G gives its address
                                   (src/planc/fe/packed.inc, packed_addr_offset) */
    struct
    {                      /* a data-element of the module that was declared a second
                                   time: the name goes on meaning the FIRST one (lower_data,
                                   "declared twice") */
        const fe_sym *sym; /* the symbol of the second declaration */
        size_t var;        /* the index in unit->vars of the first data-element */
    } again[16];
    size_t nagain;
    struct
    {                      /* a data-element of the module declared "= other" (an equivalence,
                              RM 4541): no place of its own, it lies where the other one lies
                              (lower_data, "AN EQUIVALENCE OF THE MODULE") */
        const fe_sym *sym; /* the symbol of the equivalence */
        size_t var;        /* the index in unit->vars of the other data-element */
        bounds dims;       /* its OWN bounds, for indexing */
    } same[16];
    size_t nsame;
    const fe_node **inner_imports; /* the IMPORT statements of the modules nested in this
                                      one (flatten_module): each names a thing of this same
                                      object, never one outside it */
    size_t ninner_imports;
    uint32_t alloc_at;     /* frame_alloc: the offset it gave last, and how far the */
    uint32_t alloc_before;   /* frame reached just before that (note_hidden) */
    int keep_next;           /* set by set_op: the next statement made uses the words it
                                   made, so it keeps the pool of temporaries (ir.h,
                                   keep_temps) */
    const fe_node *for_set;  /* FOR over the members of a set: the set data-element whose
                                   member test stands in front of each call of the body
                                   (lower_for, lower_for_range; BUGS.md T9), or NULL */
    int file_call;           /* a file standard routine is being lowered (lower_file_call) */
    const fe_node *io_first; /* the call of OUTPUT or INPUT that is the first thing the
                                   statement being lowered works out, or NULL: the only
                                   place its value is taken (lower_standard, BUGS.md T1) */
    const uint8_t *img;      /* lower_start_value: the image being filled, and where each */
    uint32_t *img_real;      /* REAL written into it lies (ir.h, ir_var.real_at; marked by */
    uint32_t img_nreal;      /* real_start_one, the only place a REAL start value is written) */
    int real_double;         /* the module stands behind a $REAL-PRECISION of 8 or more: every
                                   REAL is a REAL8, a literal is the 8-byte constant, and
                                   OUTPUT of one moves the 8 bytes (probes RD56 to RD73) */
    const fe_node *inl_stmt;    /* the expression of the expression statement being lowered
                                   (lower_expr_statement), for the INLINE STANDARD check */
    const fe_node *inl_allowed; /* the call of an INLINE routine that stands where its
                                   expansion may be put in front of the rest of the
                                   statement (lower_inline_call), or NULL */
    struct inl_state *inl;      /* the INLINE invocation whose body is being lowered, or
                                   NULL (lower_inline_call) */
    int inl_alloc;              /* frame_alloc is giving out words for an INLINE invocation
                                   on the ND-500 (lower_inline_call): they start at inl_top */
    int inl_top_set;            /* inl_top holds a value: an INLINE invocation was made in
                                   this routine (THE WORDS OF AN INLINE INVOCATION) */
    uint32_t inl_top;           /* where the next word of an INLINE invocation goes: behind
                                   the argument words kept so far; below frame_size, which
                                   is the highest point the frame reached */
} lowerer;

/* One INLINE invocation being lowered in place of its call (lower_inline_call). */
struct inl_state
{
    rctx *cx;               /* the context of the body: its locals and its slots */
    const fe_sym *formal[MAX_PARAMS];
    const fe_node *alias[MAX_PARAMS]; /* the data-element given for formal[i] and used in
                                         its place, or NULL: formal[i] has a slot */
    int nformals;
    const fe_node *in_alias; /* the same for the in-value @ */
    ir_expr *result;         /* the slot the value before RETURN goes to, or NULL */
    ir_expr *value;          /* ND-500: the value before the RETURN that ends the body, kept
                                in a register and not stored (lower_return_statement) */
    uint32_t line;           /* the line of the invocation: the line of all its code */
    int early_ok;            /* ND-500: a RETURN may stand before the end of the body
                                (RETURN BEFORE THE END OF AN INLINE BODY) */
    const fe_node *last_ret; /* the RETURN that is the last statement of the body, or NULL */
    int end_label;           /* the label at the end of the inline code that the RETURNs
                                before the end jump to, or -1: none was needed yet */
};

/* ---- the frame per machine ----------------------------------------------------------
 *
 * THE FRAME PER MACHINE.
 *
 * The rule: every offset of the frame that this file gives out (IRX_LOCAL, ir_arg.offset,
 * frame_size, in_slot) is a number of BYTES from the START of the routine's stack element
 * on the machine compiled for, and the three functions below are the only place that
 * knows how that element begins and how its slots are aligned. The numbers are the frame
 * columns of the table in layout.inc, picked by planc_options.data_layout.
 *
 * ND-500 (unchanged; CP 2.3, RM 12329-12338): the B register points at the start. 20
 * bytes of PREVB, RETA, FREES, ERRCODE (at 12) and N, then the parameters, each aligned
 * as its type, at most on a multiple of 4.
 *
 * ND-100, as PLANC-100 F lays it out (measured 2026-10-12, probes BE01, BE02, N100E and
 * N100F of tests/oracle100, read from the linker's LIST-BRF-CODE of the real objects;
 * RM 12199-12208 has the same head):
 *     the B register points 200B words PAST the start of the element; the element is
 *     words of 16 bits, so word w of the element is byte offset 2*w here and "B - 200B + w"
 *     in the code.
 *     word 0..5   LINK, PREVB, FREES, EOS, SYS, ERRCODE          (12 bytes of head)
 *     word 6..    the parameters in the order written, one word each for every type
 *                 that fits 16 bits (BE01 r3: p, q, r at B-172B, -171B, -170B)
 *     then        ONE word for the in-value and/or the out-value, if the routine has
 *                 either (BE01: "twice" keeps its in-value at -172B; "addto(p)" keeps it
 *                 at -171B and its local at -170B; "loc(p)", out-value only, has p at
 *                 -172B, NOTHING at -171B and its locals at -170B, -167B, -166B)
 *     then        the locals in the order declared (BE02 "user": x, y at -170B, -167B;
 *                 the main program of BE02 has its local m at -172B)
 *     then        the words the back end needs for values that wait (BE01 r3: -167B)
 *     The word behind the call of 5ENTR / 5INIT is the count of all words after the
 *     head (BE01: r0 0, r1 1, r3 4, sub 3, twice 1, addto 3, fact 2, loc 5).
 *     Nothing is aligned on more than one word.
 *
 * Limits: on the ND-100 only parameters, in-values and out-values of ONE word were
 * measured. A two-word value (INTEGER4) is laid out here as two words in a row, which
 * was not measured - the ND-100 back end refuses such a routine. An array or BYTES
 * parameter is three words on the ND-100 - the address for index 0, the lowest and the
 * highest index (probe DA3: LDA ,B -171 is MININDEX of the first parameter, a parameter
 * behind it lies at B -167; docs/be-nd100/data-patterns.md 2.4). A record parameter, a
 * record in-value and a record out-value are ONE word on the ND-100, the address of the
 * record (probe DR3; docs/be-nd100/record-patterns.md 1.5): the address column of the
 * table. The intermediate form still calls that word a 4-byte value (IRX_ADDR, a 4-byte
 * IRX_LOCAL); the ND-100 back end reads it as one word (emit100_rec.inc). STANDARD
 * routines were not measured on the ND-100 and are refused by its back end (BUGS.md
 * nd100 D2). A later change must not put an ND-500 size (4, 12, 20) back
 * into the frame code as a number: ask the table.
 */
static uint32_t frame_head(const lowerer *lw)
{
    return fe_layout(lw->res->opt.data_layout)->frame_head;
}

static uint32_t frame_errcode(const lowerer *lw)
{
    return fe_layout(lw->res->opt.data_layout)->frame_errcode;
}

/*
 * THE SIZE OF A BOOLEAN THAT IS WORKED OUT (a relation, NOT): the size a BOOLEAN
 * data-element has on the machine compiled for - the BOOL column of the table in
 * layout.inc. 4 bytes on the ND-500, as before (CP 5). One word, 2 bytes, on the ND-100.
 * Why: PLANC-100 F keeps a BOOLEAN in one word and works a relation out as the word 1 or
 * 0 in A (tests/oracle100 DB1, listing 511-516: SKP DA LST ST ; JMP ; SAA 1 ; JMP ; SAA 0
 * ; STA I p; docs/be-nd100/data-patterns.md section 1). With the ND-500's 4 written here
 * as a number, every BOOLEAN value for the ND-100 was a "32-bit value" beside a one-word
 * data-element.
 * Limit: the BOOLEANs the set operators make further down still say 4; sets are not
 * measured on the ND-100 and are refused for it (set_word 0 in the table).
 */
static int bool_size(const lowerer *lw)
{
    return (int)fe_layout(lw->res->opt.data_layout)->simple[LK_BOOLEAN];
}

/* What a slot of the frame that asks for `align` is aligned on: never more than the
 * machine aligns anything on (4 on the ND-500, one word on the ND-100), never less than
 * its addressing unit (a byte / a word). On the ND-500 this is `align` itself for 1, 2
 * and 4, the only values asked for. */
static uint32_t slot_align(const lowerer *lw, uint32_t align)
{
    const target_layout *L = fe_layout(lw->res->opt.data_layout);
    if (align > L->max_align)
    {
        align = L->max_align;
    }
    if (align < L->unit)
    {
        align = L->unit;
    }
    return align;
}

/* ---- helpers ------------------------------------------------------------------------ */

static void refuse(lowerer *lw, const fe_node *n, const char *what)
{
    char msg[200];
    snprintf(msg, sizeof msg, "not compiled yet: %s", what);
    fe_diag(lw->res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, &lw->res->tokens[n->tok], msg);
    lw->failed = 1;
}

static ir_expr *new_expr(lowerer *lw, ir_expr_kind kind, int size)
{
    ir_expr *e = fe_alloc(lw->res, sizeof *e);
    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->size = (uint8_t)size;
    return e;
}

static ir_expr *new_const(lowerer *lw, int32_t v)
{
    ir_expr *e = new_expr(lw, IRX_CONST, 4);
    e->value = v;
    e->nonneg = v >= 0;
    return e;
}

static ir_expr *new_local(lowerer *lw, uint32_t offset, int size)
{
    ir_expr *e = new_expr(lw, IRX_LOCAL, size);
    e->value = (int32_t)offset;
    return e;
}

/* A statement that is linked into no list: the OUTPUT or INPUT behind an IRX_IO_VALUE. */
static ir_stmt *new_stmt(lowerer *lw, ir_stmt_kind kind, const fe_node *at)
{
    ir_stmt *s = fe_alloc(lw->res, sizeof *s);
    memset(s, 0, sizeof *s);
    s->kind = kind;
    s->line = at ? lw->res->tokens[at->tok].global_line : 0;
    if (lw->inl)
    {
        s->line = lw->inl->line; /* the code of an INLINE body: the invocation's line, as in
                                  * the listing of PLANC-500 G (be/IL01 to IL04) */
    }
    return s;
}

static ir_stmt *emit(lowerer *lw, ir_stmt_kind kind, const fe_node *at)
{
    ir_stmt *s = new_stmt(lw, kind, at);
    if (lw->keep_next)
    {
        s->keep_temps = 1;
        lw->keep_next = 0;
    }
    *lw->tail = s;
    lw->tail = &s->next;
    return s;
}

static int new_label(lowerer *lw)
{
    return lw->routine->nlabels++;
}

/*
 * A WORD OF THE FRAME THIS FILE MADE BY ITSELF IS WRITTEN DOWN (ir.h, ir_hidden)
 *
 * Rule: when the front end makes room in the frame for something the source does not
 *   declare - the limit of a FOR, the selector of a CASE, the return address of a
 *   handler - it says so in the list `hidden` of the routine whose frame it is: which
 *   word, how big, and the first statement that uses it.
 * Why: PLANC-500 G has no frame of a front end. It takes such a word from the pool its
 *   part results use, at the statement that needs it (probe tests/oracle/be FL01), so the
 *   ND-500 back end must place these words itself, and for that it must know which they
 *   are. Nothing else is changed by this: the word keeps the place frame_alloc gave it,
 *   frame_size covers it, and the ND-100 and the host back end read none of it.
 * Limit: the words the set operators, NEW of an array and a routine inside a routine
 *   make are NOT in the list - where PLANC-500 G puts those was not measured, and the
 *   ND-500 back end leaves a word it is not told about where it is.
 */
static void note_hidden(lowerer *lw, ir_hidden_kind kind, uint32_t offset, uint32_t size,
                        const ir_stmt *at)
{
    ir_hidden *h = fe_alloc(lw->res, sizeof *h);
    ir_hidden **link = &lw->routine->hidden;
    memset(h, 0, sizeof *h);
    h->kind = kind;
    h->offset = offset;
    h->size = size;
    h->at = at;
    /* how far the frame reached before this word was made: bytes left free in front of
     * the word to bring it to its alignment are not part of what lies below it (ir.h) */
    h->before = lw->alloc_at == offset && lw->alloc_before <= offset ? lw->alloc_before : offset;
    while (*link)
    {
        link = &(*link)->next;
    }
    *link = h;
}

static void emit_label(lowerer *lw, int label, const fe_node *at)
{
    emit(lw, IRS_LABEL, at)->label = label;
}

static void emit_jump(lowerer *lw, int label, const fe_node *at)
{
    emit(lw, IRS_JUMP, at)->label = label;
}

/*
 * THE LINE OF THE WORD THAT CLOSES A CONSTRUCT
 *
 * The labels and jumps a construct makes behind one of its statement lists (the jump to the
 * end in front of ELSIF or ELSE, the label at ENDIF, the back jump at ENDDO, the labels at
 * ENDFOR and ENDCASE) belong to the word that closed that list, not to the first word of the
 * construct. With the construct's line, `planc -g` wrote a second line entry for the IF line
 * at the labels of ENDIF (BUGS.md P3). `n` is the N_BLOCK, or a construct whose last kid is
 * one (N_INCASE: its block is its last kid; N_CASE, N_FOR: the last list is the one that
 * stops at ENDCASE / ENDFOR). 0 when no closing word is known; the caller then keeps the line
 * of the construct.
 */
static uint32_t end_line(const lowerer *lw, const fe_node *n)
{
    while (n && n->kind != N_BLOCK && n->nkids)
    {
        n = n->kids[n->nkids - 1];
    }
    if (!n || n->kind != N_BLOCK || n->end_tok == 0)
    {
        return 0;
    }
    return lw->res->tokens[n->end_tok].global_line;
}

/* A statement made at the word that closes `closer` (see end_line). */
static ir_stmt *emit_at_end(lowerer *lw, ir_stmt_kind kind, const fe_node *at,
                            const fe_node *closer)
{
    ir_stmt *s = emit(lw, kind, at);
    uint32_t line = end_line(lw, closer);
    if (line != 0)
    {
        s->line = line;
    }
    return s;
}

static ir_var *var_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->unit->nvars; i++)
    {
        if (lw->syms[i] == y)
        {
            return &lw->unit->vars[i];
        }
    }
    for (i = 0; i < lw->nagain; i++) /* declared twice: the first one (lower_data) */
    {
        if (lw->again[i].sym == y)
        {
            return &lw->unit->vars[lw->again[i].var];
        }
    }
    for (i = 0; i < lw->nsame; i++) /* an equivalence: the other one (lower_data) */
    {
        if (lw->same[i].sym == y)
        {
            return &lw->unit->vars[lw->same[i].var];
        }
    }
    return NULL;
}

/* The bounds of a data-element of the module, for indexing: its own, also when it is an
 * equivalence that lies in the place of another data-element of another shape (probe
 * DA3D: "INTEGER ARRAY : flat(0:17) = cube" over cube(0:1,0:2,1:3)). */
static bounds *module_dims(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->nsame; i++)
    {
        if (lw->same[i].sym == y)
        {
            return &lw->same[i].dims;
        }
    }
    return &lw->gdims[var_of(lw, y) - lw->unit->vars];
}

/* An IRX_VAR for the data-element of the module `y` names: its entry (var_of) and, when
 * `y` is an equivalence, which one (ir.h, ir_expr.equiv: the ND-100 back end keeps one
 * address word per name, as PLANC-100 F does; tests/oracle100 EQR1 to EQR3, DA3D). */
static void set_var(lowerer *lw, ir_expr *e, const fe_sym *y)
{
    size_t i;
    e->var = var_of(lw, y);
    e->equiv = 0;
    for (i = 0; i < lw->nsame; i++)
    {
        if (lw->same[i].sym == y)
        {
            e->equiv = (uint8_t)(i + 1);
            return;
        }
    }
}

static int add_string(lowerer *lw, const planc_token *t)
{
    ir_unit *u = lw->unit;
    ir_string *s = fe_alloc(lw->res, (u->nstrings + 1) * sizeof *s);
    if (u->nstrings)
    {
        memcpy(s, u->strings, u->nstrings * sizeof *s);
    }
    s[u->nstrings].text = t->text;
    s[u->nstrings].len = t->text_len;
    u->strings = s;
    return (int)u->nstrings++;
}

/* ---- types -------------------------------------------------------------------------- */

/* What the back ends need to know about a type whose values fit in a register. */
typedef struct
{
    uint8_t size;   /* bytes: 1, 2, 4 */
    uint8_t nonneg; /* narrow and never negative: widened with zeros */
    uint8_t is_bool;
    uint8_t is_enum;
    uint8_t is_real; /* IR_REAL_F or IR_REAL_D: a REAL or REAL8 element (elem_scalar_or_real) */
} scalar;

/* The integer types, BYTE, BOOLEAN and enumerations. Sizes as measured (CP 1.1; the same
 * table as src/planc/fe/layout.inc, which lays out the module-level data):
 *   INTEGER, INTEGER4, BOOLEAN, enumeration   4 bytes
 *   INTEGER2                                  2
 *   INTEGER1, BYTE                            1
 *   INTEGER RANGE (lo:hi)                     the smallest of 1, 2, 4 that holds the range
 * A range that starts at 0 or above is read with a plain narrow load and used as it is, one
 * with a negative bound is widened by sign (CP 4.4, probe GEN31).
 * REAL and REAL8 are not here ON PURPOSE: a path that treats a 4-byte value as an integer
 * must not take a REAL, so it is refused as "this kind of data-element". The few places
 * that are built for a 32-bit REAL ask real_type() below. A REAL literal is worked out
 * by src/planc/fe/realnum.c in the real compiler's own steps (BUGS.md B3, third slice). Do not
 * route one through a host double: the ND real formats are not the host's. */
static int scalar_of(const lowerer *lw, const fe_type *t, scalar *s)
{
    /* the sizes of the machine compiled for: the row of the table in layout.inc. A size
     * of 0 there means "not measured on this machine": no code is made for the type. */
    const target_layout *L = fe_layout(lw->res->opt.data_layout);
    layout_kind k;

    memset(s, 0, sizeof *s);
    if (!t)
    {
        return 0;
    }
    switch (t->kind)
    {
    case TY_INTEGER:
        if (!fe_layout_kind(t, &k))
        {
            return 0;
        }
        s->size = L->simple[k];
        if (t->has_range)
        {
            /* For the ND-100 a range from 0 up that takes 32 bits is marked too: PLANC-100
             * F compares the HIGH words of such a value without sign - "r4 > q4" with two
             * INTEGER RANGE (0:100000) is SKP DL MGRE SA where two INTEGER4 give SKP DL GRE
             * SA (tests/oracle100 LT, listing 1047; LB 624) - and only the mark can tell
             * the ND-100 back end (src/planc/be-nd100/emit100_long.inc, long_cond_jump). Every
             * rule in this file that reads the mark asks "size < 4" beside it, so nothing
             * else changes; for the ND-500 sizes the mark is as it was. */
            s->nonneg = t->lo >= 0 && (k != LK_RANGE32 || lw->res->opt.data_layout == 100);
        }
        return s->size != 0;
    case TY_BYTE:
        s->size = L->simple[LK_BYTE];
        s->nonneg = 1;
        return 1;
    case TY_BOOLEAN:
        s->size = L->simple[LK_BOOLEAN];
        s->is_bool = 1;
        return 1;
    case TY_ENUM:
        s->size = L->simple[LK_ENUM];
        s->is_enum = 1;
        return 1;
    case TY_POINTER:
        /* a pointer to anything but an array is one word, the address; NIL is 0
         * (CP 1.1, 1.2). A pointer to an array is a 12-byte descriptor: not here. */
        if (!t->base || t->base->kind == TY_ARRAY)
        {
            return 0;
        }
        s->size = L->simple[LK_POINTER];
        return 1;
    default:
        return 0;
    }
}

/*
 * A 32-BIT REAL (BUGS.md B3, first slice)
 *
 * scalar_of above still says no to REAL, so every path that treats a 4-byte value as an
 * integer (array index, FOR variable, CASE, a parameter, an element, a record component)
 * still refuses it by name. REAL is built only where real_type() is asked on purpose:
 * a module-level data-element, + - * / and unary minus, ABS, the six relations, a store of
 * one REAL into another, and CONVERT between INTEGER and REAL. The ND-500 layout only: the
 * ND-100 has its own REAL (PLANC-100 F, not measured here) and the host back end refuses
 * the unit (ir_unit.uses_real). REAL8 stays refused (it needs the D registers, BUGS.md B3);
 * a 32-bit REAL literal and the start value of a REAL are built (new_real_const).
 */
static int real_class(const lowerer *lw, const fe_type *t)
{
    if (!t || t->kind != TY_REAL || lw->res->opt.data_layout == 100)
    {
        return 0;
    }
    return t->bits == 64 ? IR_REAL_D : IR_REAL_F;
}

static int real_type(const lowerer *lw, const fe_type *t)
{
    return real_class(lw, t) != 0;
}

/* A new expression that is a floating value of class `cls` (IR_REAL_F: REAL, 4 bytes, the
 * F registers; IR_REAL_D: REAL8, 8 bytes, the D registers; BUGS.md B3, REAL8). */
static void note_real(lowerer *lw, int cls);

static ir_expr *new_real_cls(lowerer *lw, ir_expr_kind kind, int cls)
{
    ir_expr *e = new_expr(lw, kind, cls == IR_REAL_D ? 8 : (lw->res->opt.data_layout == 100 ? 6 : 4));
    e->real = (uint8_t)cls;
    note_real(lw, e->real);
    return e;
}

/* The unit uses a floating value: ir_unit.uses_real is 1 for REAL only and 2 when a REAL8 is
 * there too (the host back end has REAL since BUGS.md H21 and still refuses a REAL8). */
static void note_real(lowerer *lw, int cls)
{
    if (cls == IR_REAL_D)
    {
        lw->unit->uses_real = 2;
    }
    else if (!lw->unit->uses_real)
    {
        lw->unit->uses_real = 1;
    }
}

/*
 * THE REAL OF THE ND-100 (BUGS.md B4; docs/measurements/real-nd100-2026-10-19.md)
 *
 * PLANC-100 F has a REAL of three words (6 bytes, T-A-D, the instructions LDF STF FAD FSB FMU
 * FDV). It is built on this layout only where real_type_here() is asked: a data-element of
 * the module or of a routine, + - * /, unary minus, ABS, the six relations, =: , CONVERT from
 * and to an INTEGER of 16 bits, OUTPUT, start values, literals, parameters, in-values and
 * out-values, ** with a 16-bit exponent, and the elements of a REAL ARRAY of the module
 * (name_place, lay_out_parameters, lay_out_value_slot, the ** branch of binary). Every other
 * path asks real_type() and refuses a REAL on the ND-100 as before (arrays as parameters,
 * INPUT, ++ --, REAL8).
 */
static int real_type_here(const lowerer *lw, const fe_type *t)
{
    if (lw->res->opt.data_layout == 100)
    {
        /* the ND-100: REAL (three words) and REAL8 (four words, the 5RCVD form; probes
         * tests/oracle100 R8N01, RD01; BUGS.md B3). The ND-100 back end builds the REAL8
         * forms that were measured and refuses the rest by name (emit100_real8.inc). */
        return t && t->kind == TY_REAL;
    }
    /* the ND-500: REAL and REAL8 (BUGS.md B3) */
    return real_type(lw, t);
}

/* The class of a REAL where real_type_here() said yes: on the ND-100 IR_REAL_F for a REAL (three
 * words) and IR_REAL_D for a REAL8 (four words), the ND-500 asks real_class(). */
static int real_class_here(const lowerer *lw, const fe_type *t)
{
    if (lw->res->opt.data_layout == 100)
    {
        if (!real_type_here(lw, t))
        {
            return 0;
        }
        return t->bits == 64 ? IR_REAL_D : IR_REAL_F;
    }
    return real_class(lw, t);
}

/* The size of a 32-bit-class REAL in the intermediate form: 6 bytes on the ND-100, 4 on the
 * ND-500. */
static uint8_t real_size(const lowerer *lw)
{
    return lw->res->opt.data_layout == 100 ? 6 : 4;
}

/* A new expression that is a 32-bit REAL value. */
static ir_expr *new_real(lowerer *lw, ir_expr_kind kind)
{
    return new_real_cls(lw, kind, IR_REAL_F);
}

/*
 * A 32-BIT REAL LITERAL (BUGS.md B3, third slice; docs/measurements/real-literals-2026-10-19.md)
 *
 * Rule: IRX_CONST with `real` set. `hi` 0: `value` is a WHOLE number from -32767 to 32767
 *   (zero included) and the instruction gets it as an integer operand, which the machine
 *   turns into a float (manual ND-05.009.4, table 13). `hi` 1: `value` is the float word and
 *   the instruction gets the 4-byte constant. The choice is taken on the word AFTER the
 *   literal was cut to 32 bits, so 1.0000001 is the integer 1.
 * Evidence: RL14 to RL18, RL24 (the real operand forms); the word is made by src/planc/fe/realnum.c.
 */
static ir_expr *new_real_const(lowerer *lw, uint32_t word)
{
    ir_expr *e = new_real(lw, IRX_CONST);
    int32_t v;

    if (nd_float_whole(word, &v))
    {
        e->value = v;
        e->hi = 0;
    }
    else
    {
        e->value = (int32_t)word;
        e->hi = 1;
    }
    return e;
}

/* The float word a REAL constant stands for. */
static uint32_t real_const_word(const ir_expr *e)
{
    return e->hi ? (uint32_t)e->value : nd_float_from_int(e->value);
}

/* The literal of a node, cut to the float word. Returns 0 for a text the routine cannot read. */
static int real_literal_word(lowerer *lw, const fe_node *n, uint32_t *word)
{
    nd_double d;

    if (!nd_double_from_text(&d, lw->res->tokens[n->tok].text))
    {
        return 0;
    }
    *word = nd_float_cut(&d);
    return 1;
}

static ir_expr *new_real8_const(lowerer *lw, const nd_double *d);

/*
 * A REAL LITERAL IN CODE ON THE ND-100 (docs/measurements/real-nd100-2026-10-19.md section 2)
 *
 * Rule: IRX_CONST with `real` set and size 6. The three words are those of src/planc/fe/realnum100.c
 *   (the same words as a start value): `value` holds word 0 in its high half and word 1 in its
 *   low half, `hi` holds word 2. The back end puts them in the list of address words (three
 *   words, LDF * d and FAD * d, no I).
 * Evidence: RK01, RK02 and the RM probes (tests/oracle100).
 * Limit: a written exponent beyond 76 either way is refused (PLANC-100 F: EXPONENT IS TOO LARGE).
 */
static ir_expr *new_real_const_100(lowerer *lw, const uint16_t w[3])
{
    ir_expr *e = new_real(lw, IRX_CONST);
    e->value = (int32_t)(((uint32_t)w[0] << 16) | w[1]);
    e->hi = (int32_t)w[2];
    return e;
}

static ir_expr *lower_real_literal_100(lowerer *lw, const fe_node *n)
{
    uint16_t w[3];
    int r = nd100_real_words(lw->res->tokens[n->tok].text, 0, w);

    if (r < 0)
    {
        refuse(lw, n, "a REAL literal with an exponent beyond 76 (PLANC-100 F: EXPONENT IS TOO LARGE)");
        return NULL;
    }
    if (r == 0)
    {
        refuse(lw, n, "a REAL literal");
        return NULL;
    }
    {
        ir_expr *e = new_real_const_100(lw, w);

        /* the four words for OUTPUT of the literal: has_wide 1, or 2 for a value from 2^255 up
         * whose exponent field wrapped (realnum100.c lit_wide; copied as it is, never folded) */
        int rw = nd100_real_wide(lw->res->tokens[n->tok].text, 0, e->wide);
        e->has_wide = (uint8_t)(rw > 0 ? rw : 0);
        return e;
    }
}

/* The minus of a REAL literal on the ND-100: bit 15 of word 0 turns, a zero stays (RK01,
 * RK02: -1.5, -2.0, -0.5, -(2.5)). */
static ir_expr *negate_real_const_100(lowerer *lw, const ir_expr *e)
{
    uint16_t w[3];

    w[0] = (uint16_t)((uint32_t)e->value >> 16);
    w[1] = (uint16_t)((uint32_t)e->value & 0xffffu);
    w[2] = (uint16_t)e->hi;
    if ((w[0] | w[1] | w[2]) != 0)
    {
        w[0] ^= 0x8000u;
    }
    {
        ir_expr *r = new_real_const_100(lw, w);

        /* the sign bit of the four-word form turns the same way (RM06: -1.5 is 140140 0 0 0) */
        r->has_wide = e->has_wide;
        memcpy(r->wide, e->wide, sizeof r->wide);
        if (r->has_wide)
        {
            /* the minus turns bit 15 of the four-word form unless its word 0 is 0, and the
             * three words are its cut (RK08, RK09: -5.8E76 has word 0 = 0 and stays 000000) */
            if (r->wide[0] != 0)
            {
                r->wide[0] ^= 0x8000u;
            }
            (void)nd100_real_lit_cut(r->wide, w);
            r->value = (int32_t)(((uint32_t)w[0] << 16) | w[1]);
            r->hi = (int32_t)w[2];
        }
        return r;
    }
}

/* ABS of a REAL literal on the ND-100: PLANC-100 F folds it, bit 15 of word 0 is cleared
 * (RM62: ABS (-2.5) is 040002 120000 0, ABS (-0.5) in `g + ABS (-0.5)` is 040000 100000 0, one
 * literal in the list each). A literal that is 0 or above is the literal itself (RM64: `ABS 2.5`,
 * `g + ABS 0.5` and `ABS 0.0` load the literal as it is, one literal in the list each). The
 * four-word form of the result is not kept: OUTPUT of it was not measured and is refused there. */
static ir_expr *abs_real_const_100(lowerer *lw, const ir_expr *e)
{
    uint16_t w[3];
    ir_expr *r;

    w[0] = (uint16_t)((uint32_t)e->value >> 16);
    w[1] = (uint16_t)((uint32_t)e->value & 0xffffu);
    w[2] = (uint16_t)e->hi;
    w[0] &= 0x7fffu;
    r = new_real_const_100(lw, w);
    r->has_wide = 0;
    return r;
}

/* A REAL literal as a value (lower_expr). */
static ir_expr *lower_real_literal(lowerer *lw, const fe_node *n)
{
    uint32_t word;

    if (lw->res->opt.data_layout == 100)
    {
        return lower_real_literal_100(lw, n);
    }
    if (lw->real_double)
    {
        /* behind $REAL-PRECISION 8 or more a REAL literal is the 8-byte constant (RD56,
         * RD66); the double is the whole result of the literal routine */
        nd_double d;
        if (!nd_double_from_text(&d, lw->res->tokens[n->tok].text))
        {
            refuse(lw, n, "a REAL literal");
            return NULL;
        }
        return new_real8_const(lw, &d);
    }
    if (!real_literal_word(lw, n, &word))
    {
        refuse(lw, n, "a REAL literal");
        return NULL;
    }
    return new_real_const(lw, word);
}

/*
 * A REAL LITERAL WHERE A REAL8 IS WANTED (BUGS.md B3, REAL8)
 *
 * Rule: IRX_CONST with `real` IR_REAL_D. `hi` 0: `value` is a WHOLE number from -32767 to
 *   32767 (zero included) and the instruction gets it as an integer operand. `hi` 1: the
 *   double is not cut: `value` is its high word and `lo` its low word, and the instruction
 *   gets the 8-byte constant. The minus of a literal flips the sign of the double.
 * Evidence: RL15, RL19 (a store), RD64 (the literal in arithmetic, relations, arguments,
 *   RETURN and array elements): the same operand forms as for a REAL, the double whole.
 * A literal is typed by what it stands beside: the front end made it a REAL constant, and
 * coerce_real_const makes the REAL8 one from the same node.
 */
static ir_expr *new_real8_const(lowerer *lw, const nd_double *d)
{
    ir_expr *e = new_real_cls(lw, IRX_CONST, IR_REAL_D);
    int32_t v;
    uint32_t hi;
    uint32_t lo;

    if (nd_double_whole(d, &v))
    {
        e->value = v;
        e->hi = 0;
    }
    else
    {
        nd_double_words(d, &hi, &lo);
        e->value = (int32_t)hi;
        e->lo = (int32_t)lo;
        e->hi = 1;
    }
    return e;
}

static int real_store_place(const ir_expr *e);
static int real_store_operation(const lowerer *lw, const ir_expr *e);
static int fold_real(lowerer *lw, const fe_node *n, nd_double *d);

/* The double of a REAL literal node, or of the minus of one. 0: the node is anything else. */
static int literal_double(lowerer *lw, const fe_node *n, nd_double *d, int allow_name)
{
    int neg = 0;

    if (allow_name == 1 && n && n->kind == N_NAME && n->sym && n->sym->kind == SY_CONST &&
        n->sym->real_def)
    {
        n = n->sym->real_def;
    }
    if (n && n->kind == N_UNARY && n->op == PLANC_OP_MINUS && n->nkids == 1)
    {
        neg = 1;
        n = n->kids[0];
        /* allow_name 2: a named constant is the double only under a minus (RD84:
         * "show8(-pi)" is D MOVE of the double, "show8(pi)" is F DCONV of the word) */
        if (allow_name == 2 && n && n->kind == N_NAME && n->sym && n->sym->kind == SY_CONST &&
            n->sym->real_def)
        {
            n = n->sym->real_def;
            if (n->kind == N_UNARY && n->op == PLANC_OP_MINUS && n->nkids == 1)
            {
                neg = 0; /* the minus of a constant that was defined with a minus: "-neg" */
                n = n->kids[0];
            }
        }
    }
    /* a literal, or an expression of literals and named constants that the compiler folds
     * (fold_real); a bare name is not one (RD71: it is converted from its word) */
    if (!n || n->kind == N_NAME || fold_real(lw, n, d) != 1)
    {
        return 0;
    }
    if (neg)
    {
        nd_double_neg(d);
    }
    if (d->exp == 0 && d->neg)
    {
        /* the underflow of a negative number is a zero with the sign bit; its 8-byte form
         * was not measured (RL32 has it in a REAL only) */
        refuse(lw, n, "a negative underflow of REAL literals where a REAL8 is wanted (not measured)");
        return 0;
    }
    return 1;
}

/*
 * `e` was made from `n` and stands where a value of floating class `want` is needed (the other
 * operand of an operation, the place of a store, a parameter, the value of RETURN). Returns
 * `e` when it is of that class, the REAL8 constant of the same literal when `e` is a REAL
 * literal and a REAL8 is wanted, and NULL with a message in every other case: a REAL beside a
 * REAL8 that is not a literal needs F DCONV / D FCONR and is not built (probe RD62).
 */
static ir_expr *coerce_real_const(lowerer *lw, const fe_node *n, ir_expr *e, int want,
                                  int allow_name)
{
    nd_double d;

    if (!e || !e->real || !want || e->real == want)
    {
        return e;
    }
    if (want == IR_REAL_D && e->kind == IRX_CONST && lw->res->opt.data_layout == 100)
    {
        /* the ND-100: a REAL literal where a REAL8 is wanted is the four words of the 5RCVD
         * form (probe tests/oracle100 R8N01: "1.5 =: d" stores 040140 0 0 0, the words that
         * nd100_real_wide makes for OUTPUT of the literal) */
        ir_expr *c;
        if (e->has_wide != 1)
        {
            refuse(lw, n, "a REAL8 literal from 2^255 up on the ND-100 (not measured, BUGS.md nd100 D45)");
            return NULL;
        }
        c = new_real_cls(lw, IRX_CONST, IR_REAL_D);
        c->has_wide = 1;
        memcpy(c->wide, e->wide, sizeof c->wide);
        c->hi = 2; /* the four words are in `wide` */
        return c;
    }
    if (want == IR_REAL_D && e->kind == IRX_CONST && literal_double(lw, n, &d, allow_name))
    {
        return new_real8_const(lw, &d);
    }
    if (e->kind == IRX_CONST || real_store_place(e) || real_store_operation(lw, e))
    {
        /* a variable, an element, an operation or a named constant of the other class is
         * converted into a register: F DCONV x,Dn or D FCONR x,Fn, then the store or the move
         * goes on from there (probes RD80 for a parameter and an in-value, RD81 for RETURN,
         * RD84 for a named constant: F DCONV word,D1) */
        ir_expr *c = new_real_cls(lw, e->real == IR_REAL_F ? IRX_FTOD : IRX_DTOF, want);
        c->a = e;
        return c;
    }
    refuse(lw, n, "this kind of REAL where the other floating type is wanted (not measured)");
    return NULL;
}

/* A place a REAL or REAL8 is stored from or into with the conversion of the other floating
 * type measured: a data-element or a word of the frame, or an element of an array
 * (probe RD82). A component of a record, a place behind a pointer and a parameter that is
 * an address were not measured. */
static int real_store_place(const ir_expr *e)
{
    return e && (((e->kind == IRX_VAR || e->kind == IRX_LOCAL) && (!e->shape || e->shape == 1)) ||
                 (e->kind == IRX_AT && (e->shape == 1 || e->shape == 3)) ||
                 (e->kind == IRX_ELEM && e->a &&
                  (e->a->kind == IRX_VAR || e->a->kind == IRX_LOCAL) && !e->a->shape));
}

/* An operation whose result is converted into a register before it is stored in the other
 * floating type (probe RD82: + - * / negation ABS). */
static int real_store_operation(const lowerer *lw, const ir_expr *e)
{
    /* the value of a CALL and an element of an array parameter take the same way: the
     * conversion into a register, then the store (probe RD90: "f4 =: d" is CALL f4; IF K
     * RET; F DCONV F1,D2; D2 =: d, "a(1) =: d" is W1 := 1B; F DCONV IND(B.24B)(W1),D1;
     * D1 =: d). PLANC-100 F takes the same forms (tests/oracle100 RD90, RD95: "f4 =: d" is
     * JPL I (f4 ; JPL I (5ERET ; JPL I (5RCVD ; JPL I (5ERET and the copy loop); the ND-100
     * back end refuses by name what it does not build of them (BUGS.md B3) */
    (void)lw;
    return e && (e->kind == IRX_ADD || e->kind == IRX_SUB || e->kind == IRX_MUL ||
                 e->kind == IRX_DIV || e->kind == IRX_NEG || e->kind == IRX_ABS ||
                 e->kind == IRX_CALL ||
                 (e->kind == IRX_ELEM && e->a && e->a->kind == IRX_DESC) ||
                 /* a store into a data-element of its own type, used as the value of the
                  * other one (probe RD95: "r =: s =: d" is F1 := r; F1 =: s; F DCONV F1,D2;
                  * D2 =: d, "show8(r =: s)" the same with D2 =: R.24B:S) */
                 (e->kind == IRX_STORE && real_store_place(e->b) && e->a &&
                  e->a->real == e->real));
}

/*
 * A REAL BESIDE A REAL8 IN ARITHMETIC OR A RELATION: THE REAL IS CONVERTED
 *
 * Rule: a REAL literal is the REAL8 constant of the same text (RD64). Anything else of class
 *   REAL - a variable, an element, a named constant, an expression - is converted first,
 *   F DCONV x,Dn, into the next D register, and the operation goes on with that register
 *   as one of its operands in the order the source has it.
 * Evidence: RD62 (a variable, an element of an expression: "r + s * d" is F DCONV r,D1;
 *   F DCONV s,D2; D2 * d; D2 + D1), RD71 (a named constant: F DCONV +10051103747B,D1; D1 * d).
 */
static ir_expr *to_real8(lowerer *lw, const fe_node *n, ir_expr *e)
{
    nd_double d;
    ir_expr *c;

    if (!e || e->real != IR_REAL_F)
    {
        return e;
    }
    if (e->kind == IRX_CONST && literal_double(lw, n, &d, 0))
    {
        return new_real8_const(lw, &d);
    }
    c = new_real_cls(lw, IRX_FTOD, IR_REAL_D);
    c->a = e;
    return c;
}

/*
 * scalar_of for ONE ELEMENT OF AN ARRAY: the same, with the size an element takes in an
 * array - the "element" row of the table in layout.inc.
 * Why: on the ND-100 the two rows differ. A BYTE data-element is a word, an element of
 * BYTES is one byte, two to a word (tests/oracle100 HELLO and DA2: s(0:9) is five
 * words); and an array of anything but INTEGER or BYTE is not measured there (0 in the
 * row: refused). On the ND-500 the two rows are the same, so nothing changes for it.
 * Limit: the size says how the element is STORED. A value read from an element that is
 * narrower than the machine's addressing unit is widened where it is read (lower_expr,
 * N_INDEX).
 */
static int elem_scalar_of(const lowerer *lw, const fe_type *t, scalar *s)
{
    layout_kind k;
    if (!scalar_of(lw, t, s) || !fe_layout_kind(t, &k))
    {
        return 0;
    }
    s->size = fe_layout(lw->res->opt.data_layout)->element[k];
    return s->size != 0;
}

/* elem_scalar_of, and a 32-bit REAL element too (BUGS.md B3, arrays). Only the paths that
 * set `real` on what they make ask for this; every other path still refuses a REAL. */
static int elem_scalar_or_real(const lowerer *lw, const fe_type *t, scalar *s)
{
    /* the ND-100 too: a REAL ARRAY and a REAL8 ARRAY as a parameter are three words, the
     * descriptor (tests/oracle100 RD90: "pa(a, b)" has a at -172, b at -167) */
    if (real_class_here(lw, t))
    {
        memset(s, 0, sizeof *s);
        s->is_real = (uint8_t)real_class_here(lw, t);
        s->size = fe_layout(lw->res->opt.data_layout)
                      ->element[s->is_real == IR_REAL_D ? LK_REAL8 : LK_REAL];
        return s->size != 0;
    }
    return elem_scalar_of(lw, t, s);
}

/* A set type: how many bytes it takes and how many members it can have. A set is a row
 * of bits, one per value of its member type from 0 on, in whole words (CP 1.2: 4 bytes
 * for 4 or 7 members, 8 bytes for 41; probe BE22: 16 bytes for 100) - the same rule as
 * src/planc/fe/layout.inc. Returns 0 for a set this compiler does not handle: a member type
 * that is not an enumeration or an INTEGER RANGE that starts at 0 or 1.
 * This comment first said that a range from 10 on "made the real compiler warn OUT OF
 * RANGE, not followed up". It was followed up (docs/measurements/types-2026-10-12.md
 * section 2; probes DCL37, DCL52, DCL55): a member type must start at 0 or 1 and end at
 * 255 or below, anything else gets the warning OUT OF RANGE twice at the type.
 * A RANGE THAT STARTS AT 1 - (1:20), (1:31) - is taken by the real compiler with no
 * message and is laid out and worked exactly as one that starts at 0 (BUGS.md A3).
 * Measured: probe tests/oracle/dcl/SET02 (size: (1:20) is 4 bytes, (1:32) is 8; the start
 * value (1, 20) is the word 10000004000B, member v is bit v counted from the top, bit 0
 * stays 0; IN and a store of the whole set) and probes SL01 to SL12 (NOT, ABS - the
 * number of bits the set has room for, 32 for (1:20) - OR, AND, XOR, INSERT, REMOVE, the
 * relations, set constants with a member 0 or past the end, ranges in a constant, IN a
 * constant): the program and the data are the bytes of the same program with the range
 * from 0, except the start value (SM01, SM07, SM08 against SL01, SL07, SL08).
 * The trap that an earlier probe with several of these at once made the real compiler
 * give (docs/tutorial/new-findings.md A.5) did not come back with any of them alone. */
static int set_shape(const fe_type *t, uint32_t *bytes, uint32_t *members, int *is_enum)
{
    const fe_type *b = t && t->kind == TY_SET ? t->base : NULL;
    const fe_sym *f;
    uint32_t m = 0;
    if (!b)
    {
        return 0;
    }
    *is_enum = b->kind == TY_ENUM;
    if (b->kind == TY_ENUM)
    {
        for (f = b->fields; f; f = f->next)
        {
            m++;
        }
    }
    else if (b->kind == TY_INTEGER && b->has_range && b->range_known &&
             (b->lo == 0 || b->lo == 1) && b->hi >= 0)
    {
        m = (uint32_t)b->hi + 1u; /* from 1 on the room is that of a range from 0 (SL01-SL12) */
    }
    else
    {
        return 0;
    }
    *members = m;
    /*
     * A SET HAS AT MOST 256 MEMBERS (RM 5551), 32 BYTES
     *
     * Rule: a set type with more members than that gets the warning OUT OF RANGE twice
     *   at its type and takes 32 bytes - the room for the 256 members the language has.
     * Why: that is what the real compiler does with INTEGER RANGE (0:300) SET (probe SC03:
     *   the data area of the module has the set as 32 bytes, and "290 INSERT ws" is written
     *   as for any number - H1 := 442B; BI SET1 ws(W1) - one that lies outside the set,
     *   as in the real program). The manual allows no such set, so nothing is said about
     *   it there; the size follows the manual's limit.
     * Evidence: tests/oracle/be SC03 (data 3210B, line 16: 32 bytes against our 40).
     * Limit: the program is not to be run (SC03 is kept for its listing).
     */
    /* The bytes are 4, 8, 16 or 32: the members rounded up to a power of two of at least
     * one word (probe SQ27, 19 ranges from 0:31 to 0:255: 33 to 64 members 8 bytes, 65 to
     * 128 members 16, 129 to 256 members 32; never 12, 20, 24 or 28). */
    {
        uint32_t sz = 4u;
        while (sz * 8u < m && sz < 32u)
        {
            sz *= 2u;
        }
        *bytes = m > 256u ? 32u : sz;
    }
    return m != 0;
}

/*
 * THE SIZE OF A SET ON THE MACHINE COMPILED FOR
 *
 * Rule: set_shape with the bytes of the machine's layout: on the ND-100 the members rounded
 *   up to a power of two of at least 16 bits (1 to 16 members one word, 17 to 32 two, 33 to
 *   64 four, 65 to 128 eight, 129 to 256 sixteen); on the ND-500 set_shape's own bytes.
 * Why: PLANC-100 F lays sets out so (layout.inc set_size_of; probes tests/oracle100 LY1,
 *   LY5) and the start values, the stores and the bits of SU01 to SU04 are on that size.
 */
static int set_shape_lw(const lowerer *lw, const fe_type *t, uint32_t *bytes, uint32_t *members,
                        int *is_enum)
{
    uint32_t bits = 16u;
    if (!set_shape(t, bytes, members, is_enum))
    {
        return 0;
    }
    if (lw->res->opt.data_layout != 100)
    {
        return 1;
    }
    while (bits < *members && bits < 256u)
    {
        bits *= 2u;
    }
    *bytes = bits / 8u;
    return 1;
}

/* Size and alignment of ONE element of a type as it lies in a frame: a scalar, or for an
 * array type its element; a record is its components (laid out by the front end) and is
 * not aligned (CP 1.2). Returns 0 for a type that is not compiled yet. */
static int storage_of(const lowerer *lw, const fe_type *t, uint32_t *size, uint32_t *align)
{
    scalar s;
    if (!t)
    {
        return 0;
    }
    if (scalar_of(lw, t, &s))
    {
        *size = *align = s.size;
        return 1;
    }
    if (t->kind == TY_ARRAY)
    {
        if (t->base && t->base->kind == TY_VOID)
        {
            return 0; /* VOID as an element of an array: not measured */
        }
        return storage_of(lw, t->base, size, align);
    }
    if (t->kind == TY_POINTER && t->base && t->base->kind == TY_ARRAY)
    {
        /* a pointer to an array is the array's descriptor: three words (CP 1.1, 7.4).
         * 0 in the table: not measured on the machine compiled for, no room is made.
         * The size is the table's size of an array pointer, not the size of a descriptor
         * PARAMETER: on the ND-100 the parameter is measured (6 bytes, probe DA3) and
         * the pointer is not, so the pointer stays refused there. 12 for both on the
         * ND-500. */
        *size = fe_layout(lw->res->opt.data_layout)->simple[LK_ARRAY_POINTER];
        *align = 4;
        return *size != 0;
    }
    if (t->kind == TY_RECORD && t->rec_size)
    {
        *size = t->rec_size;
        *align = 1;
        return 1;
    }
    if (t->kind == TY_VOID)
    {
        /* "VOID : v" in a routine: one frame word, the table's size of VOID (4 on the
         * ND-500; 0 on the ND-100, not measured, so refused). PLANC-500 G, probe
         * tests/oracle/dcl QV01: "VOID : v2" is B.24B, the INTEGER k behind it B.30B. */
        *size = fe_layout(lw->res->opt.data_layout)->simple[LK_VOID];
        *align = 4;
        return *size != 0;
    }
    if (t->kind == TY_SET)
    {
        uint32_t members;
        int is_enum;
        *align = 4;
        if (fe_layout(lw->res->opt.data_layout)->set_word == 0)
        {
            return 0; /* sets are not measured on this machine */
        }
        return set_shape(t, size, &members, &is_enum);
    }
    return 0;
}

/* ---- planc -g: the type of a data-element as text, for a debugger (docs/debug-types.md) -- */

/* At most this many characters, so that a line of the source map stays inside the 512 bytes
 * nd100x reads a line in (libsymbols, srcmap_debug.c) */
#define DBG_TYPE_MAX 400

static int dbg_put(char *buf, size_t *n, const char *text)
{
    size_t k = strlen(text);
    if (*n + k >= DBG_TYPE_MAX)
    {
        return 0;
    }
    memcpy(buf + *n, text, k + 1);
    *n += k;
    return 1;
}

/* The bytes of one element of the array y as the front end placed it (the unused byte in front
 * of BYTES taken off: fe_bytes_pad), or 0 when y has no place of its own. */
static uint32_t dbg_elem_size(const lowerer *lw, const fe_sym *y)
{
    uint32_t pad;
    if (y == NULL || !y->placed || y->count == 0)
    {
        return 0;
    }
    pad = fe_bytes_pad(fe_layout(lw->res->opt.data_layout), y);
    return (y->size - pad) / y->count;
}

/* The records whose text is being written, innermost last: a pointer to one of them is written
 * "at ^K" (K counted from the innermost, 1), so a record that points at itself has a text of
 * its own size (docs/debug-types.md). One compile writes one text at a time. */
#define DBG_OPEN_MAX 16
static const fe_type *dbg_open[DBG_OPEN_MAX];
static int dbg_nopen;

static int dbg_type_put(const lowerer *lw, const fe_type *t, const fe_sym *y, int in_record,
                        uint32_t esize, char *buf, size_t *n);

/* The text of the array t that is dimension `dim` of y (0: the first). The element of
 * dimension dim is t->base; for a dimension before the last that is the array of the next
 * dimension (one TY_ARRAY per dimension, fe_internal.h). Rows lie one behind the other, the
 * last index counting fastest (data-patterns.md 2.15, record-patterns.md 2.2; fe_bytes_pad
 * counts the lowest index the same way), so the text is the element first, then the bounds of
 * the last dimension, ..., then those of the first: "word(0:3)(0:2)" is m(0:2,0:3). */
static int dbg_array_put(const lowerer *lw, const fe_type *t, const fe_sym *y, int dim,
                         int in_record, char *buf, size_t *n)
{
    char tmp[64];
    const target_layout *L = fe_layout(lw->res->opt.data_layout);
    /* at most three dimensions: their order in memory is measured for three (probe DA3D on
     * PLANC-500 G and PLANC-100: the last index counts fastest); more have no text */
    if (y == NULL || t == NULL || t->kind != TY_ARRAY || t->base == NULL || y->nbounds < 1 ||
        y->nbounds > 3 || dim >= (int)y->nbounds)
    {
        return 0;
    }
    if (dim == 0 && y->nbounds > 2 && lw->res->opt.data_layout == 100)
    {
        /* BYTES of three dimensions on the ND-100: whether an unused byte lies in front of
         * them (fe_bytes_pad) is measured for one and two dimensions only */
        const fe_type *e = t;
        uint32_t es = 0;
        uint32_t ea = 0;
        while (e != NULL && e->kind == TY_ARRAY)
        {
            e = e->base;
        }
        if (e == NULL || !storage_of(lw, e, &es, &ea) || es == 1)
        {
            return 0;
        }
    }
    if (dim == 0 && t->packed && t->base->kind == TY_BOOLEAN)
    {
        /* a row of bits (fe_bit_element in layout.inc): element i is the bit F + (i - LO)
         * counted from the top bit of the first byte of the array, F the bit of LO */
        uint32_t byte;
        uint32_t bit;
        if (y->nbounds != 1 || !fe_bit_element(L, y, y->bound_lo[0], &byte, &bit))
        {
            return 0;
        }
        snprintf(tmp, sizeof tmp, "bit(%" PRId32 ":%" PRId32 ")+%" PRIu32, y->bound_lo[0],
                 y->bound_hi[0], (8u * byte) + bit);
        return dbg_put(buf, n, tmp);
    }
    if (dim + 1 < (int)y->nbounds)
    {
        if (t->base->kind != TY_ARRAY ||
            !dbg_array_put(lw, t->base, y, dim + 1, in_record, buf, n))
        {
            return 0;
        }
    }
    else if (t->base->kind == TY_ARRAY ||
             !dbg_type_put(lw, t->base, NULL, in_record,
                           in_record ? (y->count ? y->size / y->count : 0) : dbg_elem_size(lw, y),
                           buf, n))
    {
        /* in a record the size of a component has no unused byte in it (layout_record) */
        return 0;
    }
    snprintf(tmp, sizeof tmp, "(%" PRId32 ":%" PRId32 ")", y->bound_lo[dim], y->bound_hi[dim]);
    return dbg_put(buf, n, tmp);
}

/* The record t: "{SIZE;NAME@OFF:TYPE,...}". A variant has the components of its base record
 * at the front of its own list (record_make_fields in parse.c), each with the offset the layout
 * gave it, so it is written like any record. */
static int dbg_record_put(const lowerer *lw, const fe_type *t, char *buf, size_t *n)
{
    char tmp[64];
    const fe_sym *f;
    int first = 1;
    if (t->rec_size == 0)
    {
        return 0;
    }
    snprintf(tmp, sizeof tmp, "{%" PRIu32 ";", t->rec_size);
    if (!dbg_put(buf, n, tmp))
    {
        return 0;
    }
    for (f = t->fields; f != NULL; f = f->next)
    {
        if (f->name == NULL)
        {
            continue;
        }
        if (!f->placed)
        {
            return 0;
        }
        if (!first && !dbg_put(buf, n, ","))
        {
            return 0;
        }
        first = 0;
        if (!dbg_put(buf, n, f->name))
        {
            return 0;
        }
        if (f->bit_width != 0)
        {
            /* bits of the pack word (one word on the ND-100) that starts at `offset`,
             * bit_first counted from its bottom bit (fe_internal.h, SY_FIELD) */
            snprintf(tmp, sizeof tmp, "@%" PRIu32 ":bits(%u:%u)", f->offset,
                     (unsigned)f->bit_first, (unsigned)f->bit_width);
            if (!dbg_put(buf, n, tmp))
            {
                return 0;
            }
            continue;
        }
        /* BYTES with an odd lowest index: the offset is the byte of the lowest index, the
         * unused byte lies in front of it (layout_record in layout.inc, probe DRD10), so a
         * component has no "+1" */
        snprintf(tmp, sizeof tmp, "@%" PRIu32 ":", f->offset);
        if (!dbg_put(buf, n, tmp) ||
            !dbg_type_put(lw, f->type, f, 1, f->count == 1 ? f->size : 0, buf, n))
        {
            return 0;
        }
    }
    return dbg_put(buf, n, "}");
}

/* The text of type t, for a data-element or component whose bounds are those of y (the sym that
 * holds them; NULL: no bounds). 0 when the type has a part that has no text: an array of more
 * than three dimensions or without bounds, or a size that is not known. Sizes and offsets are the
 * front end's layout (fe_sym.size and offset, the element table of the layout, storage_of).
 * esize: the bytes of a simple type as the place it lies in gives them (a component, an element
 * of a placed array); 0: from the type. */
static int dbg_type_put(const lowerer *lw, const fe_type *t, const fe_sym *y, int in_record,
                        uint32_t esize, char *buf, size_t *n)
{
    char tmp[64];
    uint32_t size;
    uint32_t align;
    if (t == NULL)
    {
        return 0;
    }
    if (t->kind == TY_ARRAY)
    {
        return dbg_array_put(lw, t, y, 0, in_record, buf, n);
    }
    if (t->kind == TY_RECORD)
    {
        int ok;
        if (dbg_nopen >= DBG_OPEN_MAX)
        {
            return 0;
        }
        dbg_open[dbg_nopen++] = t;
        ok = dbg_record_put(lw, t, buf, n);
        dbg_nopen--;
        return ok;
    }
    if (t->kind == TY_POINTER && t->base != NULL && t->base->kind != TY_ARRAY &&
        storage_of(lw, t, &size, &align) && size == 2)
    {
        /* a pointer: one word, the WORD address of what it points at, NIL 0
         * (record-patterns.md 1.1, 1.4). A pointer to an array is three words (data-patterns.md
         * section 5) and is written below by its size only. */
        size_t at = *n;
        int k;
        if (t->base->kind == TY_RECORD)
        {
            for (k = dbg_nopen - 1; k >= 0; k--)
            {
                if (dbg_open[k] == t->base ||
                    (t->base->fields != NULL && dbg_open[k]->fields == t->base->fields))
                {
                    snprintf(tmp, sizeof tmp, "at ^%d", dbg_nopen - k);
                    return dbg_put(buf, n, tmp);
                }
            }
        }
        if (dbg_put(buf, n, "at ") && dbg_type_put(lw, t->base, NULL, 0, 0, buf, n))
        {
            return 1;
        }
        /* what it points at has no text: the word itself */
        *n = at;
        buf[at] = '\0';
        return dbg_put(buf, n, "word");
    }
    if (t->kind == TY_REAL)
    {
        /* a floating value, in the machine's own format (docs/debug-types.md, "real N"): the
         * ND-500 REAL of 4 bytes and REAL8 of 8 (ND-05.009.4 7.2.5), the ND-100 REAL of three
         * words (6 bytes, real_type_here). A REAL8 of the ND-100 (four words, the 5RCVD form)
         * has no debugger text yet (BUGS.md B3). */
        uint32_t rs = 0;
        if (lw->res->opt.data_layout == 100)
        {
            rs = t->bits != 64 ? 6u : 0u;
        }
        else
        {
            rs = t->bits == 64 ? 8u : 4u;
        }
        if (rs == 0 || (esize != 0 && esize != rs))
        {
            return 0;
        }
        snprintf(tmp, sizeof tmp, "real %" PRIu32, rs);
        return dbg_put(buf, n, tmp);
    }
    size = esize;
    if (size == 0)
    {
        /* an element of an array that has no place of its own (a parameter, a local): the
         * element table of the layout; a data-element: its storage */
        scalar s;
        if (y == NULL && elem_scalar_of(lw, t, &s))
        {
            size = s.size;
        }
        else if (!storage_of(lw, t, &size, &align))
        {
            return 0;
        }
    }
    if (size == 0)
    {
        return 0;
    }
    if (size == 1 || size == 2)
    {
        return dbg_put(buf, n, size == 1 ? "byte" : "word");
    }
    snprintf(tmp, sizeof tmp, "%" PRIu32 " bytes", size);
    return dbg_put(buf, n, tmp);
}

/* The text of a data-element's type behind `prefix` ("", "desc ", "ref ", "ptr "), with
 * `suffix` after it, kept in the result; NULL when it has none (dbg_type_put). */
static const char *dbg_type_of(const lowerer *lw, const char *prefix, const fe_type *t,
                               const fe_sym *y, const char *suffix)
{
    char buf[DBG_TYPE_MAX];
    size_t n = 0;
    char *keep;
    buf[0] = '\0';
    if (!dbg_put(buf, &n, prefix) || !dbg_type_put(lw, t, y, 0, 0, buf, &n) ||
        !dbg_put(buf, &n, suffix))
    {
        return NULL;
    }
    keep = fe_alloc(lw->res, n + 1);
    memcpy(keep, buf, n + 1);
    return keep;
}

static uint32_t align_up(uint32_t at, uint32_t align)
{
    return (at + align - 1u) / align * align;
}

static int array_dims(const fe_type *t)
{
    int n = 0;
    for (; t && t->kind == TY_ARRAY; t = t->base)
    {
        n++;
    }
    return n;
}

static const fe_type *array_element(const fe_type *t)
{
    while (t && t->kind == TY_ARRAY)
    {
        t = t->base;
    }
    return t;
}

/* ---- constants ---------------------------------------------------------------------- */

/* The position of an enumeration literal in its type, counted from 0 (CP 1.1). */
static int enum_value(const fe_sym *lit, int32_t *v)
{
    const fe_sym *f;
    int32_t i = 0;
    if (!lit->type || lit->type->kind != TY_ENUM)
    {
        return 0;
    }
    for (f = lit->type->fields; f; f = f->next, i++)
    {
        if (strcmp(f->key, lit->key) == 0)
        {
            *v = i;
            return 1;
        }
    }
    return 0;
}

/* The value of an expression that is known at compile time: bounds, INCASE values. */
static int const_int(const fe_node *n, int32_t *v)
{
    int32_t a;
    int32_t b;
    if (!n)
    {
        return 0;
    }
    switch (n->kind)
    {
    case N_INT:
    case N_CHAR:
        *v = (int32_t)n->ivalue;
        return 1;
    case N_NAME:
        if (n->sym && n->sym->kind == SY_CONST && n->sym->has_value && !n->sym->is_bool)
        {
            *v = n->sym->value;
            return 1;
        }
        if (n->sym && n->sym->kind == SY_ENUMLIT)
        {
            return enum_value(n->sym, v);
        }
        return 0;
    case N_UNARY:
        if (n->op != PLANC_OP_MINUS || n->nkids != 1 || !const_int(n->kids[0], &a))
        {
            return 0;
        }
        *v = (int32_t)(0u - (uint32_t)a);
        return 1;
    case N_BINARY:
        if (n->nkids != 2 || !const_int(n->kids[0], &a) || !const_int(n->kids[1], &b))
        {
            return 0;
        }
        switch (n->op)
        {
        case PLANC_OP_PLUS:
            *v = (int32_t)((uint32_t)a + (uint32_t)b);
            return 1;
        case PLANC_OP_MINUS:
            *v = (int32_t)((uint32_t)a - (uint32_t)b);
            return 1;
        case PLANC_OP_STAR:
            *v = (int32_t)((uint32_t)a * (uint32_t)b);
            return 1;
        default:
            return 0;
        }
    default:
        return 0;
    }
}

/* Reads the bounds of a declaration: its first kids are "lo : hi", one per dimension. */
static int decl_bounds(const fe_node *d, bounds *b)
{
    uint32_t k;
    b->ndims = 0;
    for (k = 0; k < d->nkids; k++)
    {
        const fe_node *r = d->kids[k];
        if (!r || r->kind != N_RANGE)
        {
            break;
        }
        if (b->ndims == MAX_DIMS || r->nkids != 2 || !const_int(r->kids[0], &b->lo[b->ndims]) ||
            !const_int(r->kids[1], &b->hi[b->ndims]))
        {
            return 0;
        }
        b->ndims++;
    }
    return 1;
}

/* The routine a local declaration gives its name for a debugger to (lowerer.dbg_owner). */
static ir_routine *dbg_names_of(lowerer *lw)
{
    return lw->dbg_owner != NULL ? lw->dbg_owner : lw->routine;
}

/* ---- names -------------------------------------------------------------------------- */

static fsym *add_fsym(lowerer *lw, const fe_sym *y, fkind kind, uint32_t offset)
{
    rctx *cx = lw->cx;
    fsym *f;
    if (cx->nsyms == cx->capsyms)
    {
        size_t cap = cx->capsyms ? cx->capsyms * 2 : 16;
        fsym *bigger = fe_alloc(lw->res, cap * sizeof *bigger);
        if (cx->nsyms)
        {
            memcpy(bigger, cx->syms, cx->nsyms * sizeof *bigger);
        }
        cx->syms = bigger;
        cx->capsyms = cap;
    }
    f = &cx->syms[cx->nsyms++];
    memset(f, 0, sizeof *f);
    f->sym = y;
    f->kind = kind;
    f->offset = offset;
    return f;
}

/* Is this symbol a formal parameter of the routine of this context? Gives its number, or
 * -1. The parser keeps the formal parameters in the routine's node. */
static int formal_index(const rctx *cx, const fe_sym *y)
{
    uint32_t i;
    for (i = 0; i < cx->node->nformals; i++)
    {
        if (cx->node->formals[i] == y)
        {
            return (int)i;
        }
    }
    return -1;
}

/* Finds what a name used in the routine being lowered stands for in a frame: a local or
 * a parameter of this routine or of a routine around it. */
static fsym *find_fsym(lowerer *lw, const fe_sym *y)
{
    rctx *cx;
    size_t i;
    for (cx = lw->cx; cx; cx = cx->up)
    {
        for (i = 0; i < cx->nsyms; i++)
        {
            if (cx->syms[i].sym == y)
            {
                return &cx->syms[i];
            }
        }
    }
    if (y->kind != SY_VAR || y->placed)
    {
        return NULL;
    }
    for (cx = lw->cx; cx; cx = cx->up)
    {
        int k = formal_index(cx, y);
        if (k >= 0 && k < cx->info->sig.nparams)
        {
            rctx *saved = lw->cx;
            fsym *f;
            lw->cx = cx;
            f = add_fsym(lw, y,
                         cx->info->sig.is_desc[k]                            ? F_DESC
                         : cx->info->sig.standard || cx->info->sig.is_rec[k] ||
                                 cx->info->sig.is_ref8[k]
                             ? F_REF
                             : F_SLOT,
                         cx->info->sig.offset[k]);
            f->one_word = cx->info->sig.standard && !cx->info->sig.reference &&
                          cx->info->sig.is_desc[k]; /* REFERENCE: three words, AQ05 */
            f->std_ref = cx->info->sig.standard;
            f->desc2 = cx->info->sig.is_desc[k] == 2;
            lw->cx = saved;
            return f;
        }
    }
    return NULL;
}

static rinfo *rinfo_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->nrinfos; i++)
    {
        if (lw->rinfos[i].sym == y)
        {
            return &lw->rinfos[i];
        }
    }
    return NULL;
}

/* ---- the layout of a routine heading ------------------------------------------------- */

/* The layout of a STANDARD routine (CP 3.5, probe GEN34): one word per parameter, the address
 * of the argument; the out-value comes back in register 1 as always. Measured with
 * integer parameters and no in-value (ENTS demand 1CH for two parameters);
 * arrays, records and an in-value are not, and are refused. See lay_out_signature. */
static void lay_out_standard_signature(const lowerer *lw, const fe_type *rt, uint32_t at,
                                       signature *sig)
{
    int i;
    scalar s;
    /* bytes of an address parameter on the machine compiled for (4 on the ND-500; 0: not
     * measured, the heading is refused) - see THE FRAME PER MACHINE */
    const uint32_t addr = fe_layout(lw->res->opt.data_layout)->frame_addr;

    sig->standard = 1;
    for (i = 0; i < rt->nparams; i++)
    {
        const fe_type *st = rt->params[i];
        if (st && st->kind == TY_ARRAY && array_dims(st) == 1 && !(st->access & ACC_WRITE) &&
            elem_scalar_of(lw, st->base, &s) &&
            (s.size == (lw->res->opt.data_layout == 100 ? 2 : 4) || st->base->kind == TY_BYTE))
        {
            /* (ND-100: an INTEGER is one word, so the element is 2 bytes; probes NSA,
             * NSM, NSN: the caller writes the three words of the descriptor, the callee
             * reads the first, and the next parameter is the next word) */
            /* an INTEGER ARRAY (probe SA01): one word, the address for index 0, and
             * no bounds travel. Not measured: other element types, a WRITE array. */
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)addr;
            sig->type_size[i] = (uint8_t)addr;
            sig->is_desc[i] = 1;
            at += addr;
            continue;
        }
        if (st && st->kind == TY_RECORD && st->rec_size && lw->res->opt.data_layout == 100)
        {
            /* ND-100: a record is its address, one word, as in any routine (probes NSL,
             * NSQ). Not measured on the ND-500, where it stays refused. */
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)addr;
            sig->type_size[i] = (uint8_t)addr;
            sig->is_rec[i] = 1;
            at += addr;
            continue;
        }
        if (lw->res->opt.data_layout != 100 && real_type(lw, rt->params[i]))
        {
            /* a REAL or REAL8: its address, and the bytes of the type behind it (RS30) */
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)addr;
            sig->type_size[i] = real_class(lw, rt->params[i]) == IR_REAL_D ? 8u : 4u;
            at += addr;
            continue;
        }
        if (!scalar_of(lw, rt->params[i], &s))
        {
            sig->ok = 0;
            continue;
        }
        sig->offset[i] = at;
        sig->size[i] = (uint8_t)addr;
        sig->type_size[i] = s.size;
        at += addr;
    }
    if (addr == 0)
    {
        sig->ok = 0; /* not measured on this machine */
    }
    if (rt->in && rt->in->kind != TY_VOID)
    {
        sig->ok = 0;
    }
    if (rt->out && rt->out->kind != TY_VOID)
    {
        if (lw->res->opt.data_layout != 100 && real_type(lw, rt->out))
        {
            /* a REAL or REAL8 out-value comes back in F1 / D1 (RS30) */
            sig->out_real = (uint8_t)real_class(lw, rt->out);
            sig->out_size = sig->out_real == IR_REAL_D ? 8u : 4u;
        }
        else if (scalar_of(lw, rt->out, &s))
        {
            sig->out_size = s.size;
        }
        else
        {
            sig->ok = 0;
        }
    }
    if (sig->out_size)
    {
        /* the value slot is there as in any routine: "STANDARD VOID,INTEGER
         * (INTEGER)" asks for 34B bytes (CP 3.5, sf), and in probe BE28 the first
         * local of "STANDARD VOID,INTEGER (INTEGER, INTEGER READ WRITE)" lies at
         * B.40B */
        at = align_up(at, slot_align(lw, sig->out_size));
        sig->value_slot = (int32_t)at;
        at += sig->out_size;
    }
    sig->end = at;
}

/* The size of an element of an array parameter of two dimensions that is passed with the
 * six-word descriptor, or 0 for any other type: 1 for a BYTES ARRAY (probes RW03 to RW08),
 * 4 for an array of 4-byte INTEGER (probe tests/oracle/be AQ01: PLANC-500 G writes the same
 * six words, W4 =: R.24B; W SET1 R.30B; W MOVE 3B,R.34B; W MOVE 4B,R.40B; W MOVE 2B,R.44B;
 * W MOVE 5B,R.50B for m(1:3,2:5)). Other element types are not measured. */
static uint32_t array2_param_element(const lowerer *lw, const fe_type *pt)
{
    const fe_type *el;
    scalar s;

    if (pt->kind != TY_ARRAY || array_dims(pt) != 2)
    {
        return 0;
    }
    el = array_element(pt);
    if (el->kind == TY_BYTE)
    {
        return 1;
    }
    if (el->kind == TY_INTEGER && scalar_of(lw, el, &s) && s.size == 4)
    {
        return 4;
    }
    if (lw->res->opt.data_layout == 100 && real_class_here(lw, el) == IR_REAL_F)
    {
        /* a REAL ARRAY ARRAY on the ND-100, three words to an element (tests/oracle100
         * RQ10: rm(0:2,0:3) is passed as the six words address, 0, 2, 4, 0, 3 - SAA 2 ;
         * SWAP CLD SA DD ; LDT * ; LDX ,B -176 ; STF ,X 6 ; SAA 3 ; SWAP CLD SA DD ;
         * SAT 4 ; STF ,X 11) */
        return 6;
    }
    return 0;
}

/* The slots of the parameters of an ordinary routine, from `at` on; returns the offset behind
 * the last one. See lay_out_signature. */
static uint32_t lay_out_parameters(const lowerer *lw, const fe_type *rt, uint32_t at,
                                   signature *sig)
{
    int i;
    scalar s;
    /* bytes of a descriptor parameter and of an address parameter on the machine
     * compiled for (12 and 4 on the ND-500; 0: not measured, the heading is refused) -
     * see THE FRAME PER MACHINE */
    const uint32_t desc = fe_layout(lw->res->opt.data_layout)->frame_desc;
    const uint32_t addr = fe_layout(lw->res->opt.data_layout)->frame_addr;

    for (i = 0; i < rt->nparams; i++)
    {
        const fe_type *pt = rt->params[i];
        if (pt && pt->kind == TY_POINTER && pt->base && pt->base->kind == TY_ARRAY)
        {
            pt = pt->base; /* an array pointer is passed as the descriptor it
                                           is (probe BE20: BY BMOVE ap,R.24B:S,14B) */
        }
        if (pt && array2_param_element(lw, pt) &&
            (lw->res->opt.data_layout != 100 || array2_param_element(lw, pt) == 6))
        {
            /* BYTES ARRAY or INTEGER ARRAY ARRAY, two dimensions (probes RW03, AQ01): six
             * words - the address for (0,0), the lowest and highest first index, the
             * length of a row, the lowest and highest second index. On the ND-100 only a
             * REAL ARRAY ARRAY is measured: the same six words, one word each, v at -172 to
             * -165 (tests/oracle100 RQ10: the length of a row is read with LDA ,B -167) */
            at = align_up(at, slot_align(lw, 4));
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)(2u * desc);
            sig->is_desc[i] = 2;
            at += 2u * desc;
            if (desc == 0)
            {
                sig->ok = 0; /* not measured on this machine */
            }
        }
        else if (pt && pt->kind == TY_ARRAY && array_dims(pt) == 1 &&
                 (elem_scalar_or_real(lw, pt->base, &s) ||
                  (pt->base && pt->base->kind == TY_RECORD && pt->base->rec_size)))
        {
            /* (an ARRAY of records is passed with the same three-word descriptor: the
             * address for index 0, the lowest and the highest index - PLANC-500 G, probe
             * tests/oracle/be RAR2: W1 := address; W1 =: R.24B:S; W SET1 R.30B:S;
             * W MOVE 4B,R.34B:S; and PLANC-100 F, tests/oracle100 LRA4) */
            at = align_up(at, slot_align(lw, 4)); /* a descriptor: three words (CP 1.5, 3.4) */
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)desc;
            sig->is_desc[i] = 1;
            at += desc;
            if (desc == 0)
            {
                sig->ok = 0; /* not measured on this machine */
            }
        }
        else if (scalar_of(lw, pt, &s))
        {
            at = align_up(at, slot_align(lw, s.size));
            sig->offset[i] = at;
            sig->size[i] = s.size;
            at += s.size;
        }
        else if (real_type_here(lw, pt))
        {
            /* a REAL: a four-byte slot like an INTEGER (probes RP01, RP02); a REAL8: eight
             * bytes, four-aligned (probes R8P01 to R8P05). On the ND-100 a REAL is three
             * words, one after the other with the other parameters (RH02: a at -172, the
             * INTEGER behind it at -167, the second REAL at -166) */
            const uint32_t rsz = real_class_here(lw, pt) == IR_REAL_D ? 8u : real_size(lw);
            at = align_up(at, slot_align(lw, 4));
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)rsz;
            if (lw->res->opt.data_layout == 100 && rsz == 8u)
            {
                /* PLANC-100 F: a REAL8 parameter is one word, the address of the four words
                 * (R8N06: in "plus(x, y)" x is at -172, y at -171) */
                sig->is_ref8[i] = 1;
                at += addr;
            }
            else
            {
                at += rsz;
            }
        }
        else if (pt && pt->kind == TY_RECORD && pt->rec_size)
        {
            /* a record: one word, its address (CP 3.4 line 17: R := B.24B:S; probe BE26:
             * "rec WRITE, INTEGER" has the INTEGER at B.30B) */
            at = align_up(at, slot_align(lw, 4));
            sig->offset[i] = at;
            sig->size[i] = (uint8_t)addr;
            sig->is_rec[i] = 1;
            at += addr;
            if (addr == 0)
            {
                sig->ok = 0; /* not measured on this machine */
            }
        }
        else
        {
            sig->ok = 0;
        }
    }
    return at;
}

/* The in-value, the out-value and the one slot they share, from `at` on; sets sig->end. See
 * lay_out_signature. */
static void lay_out_value_slot(const lowerer *lw, const fe_type *rt, uint32_t at, signature *sig)
{
    scalar s;
    const uint32_t addr = fe_layout(lw->res->opt.data_layout)->frame_addr;

    /* a record in-value or out-value is its address, and its slot is one word (probe
     * BE26: in "ROUTINE rec,INTEGER (INTEGER)" the in-value is stored at B.30B and the
     * first local lies at B.34B; in "ROUTINE VOID,rec (INTEGER)" the first local lies at
     * B.34B too) */
    if (rt->in && rt->in->kind != TY_VOID)
    {
        if (scalar_of(lw, rt->in, &s))
        {
            sig->in_size = s.size;
        }
        else if (real_type_here(lw, rt->in))
        {
            sig->in_size = real_class_here(lw, rt->in) == IR_REAL_D ? 8 : real_size(lw);
            sig->in_real = (uint8_t)real_class_here(lw, rt->in);
        }
        else if (rt->in->kind == TY_RECORD && rt->in->rec_size)
        {
            sig->in_size = (uint8_t)addr;
            sig->in_rec = rt->in->rec_size;
            if (addr == 0)
            {
                sig->ok = 0; /* not measured on this machine */
            }
        }
        else
        {
            sig->ok = 0;
        }
    }
    if (rt->out && rt->out->kind != TY_VOID)
    {
        if (scalar_of(lw, rt->out, &s))
        {
            sig->out_size = s.size;
        }
        else if (real_type_here(lw, rt->out))
        {
            sig->out_size = real_class_here(lw, rt->out) == IR_REAL_D ? 8 : real_size(lw);
            sig->out_real = (uint8_t)real_class_here(lw, rt->out);
        }
        else if (rt->out->kind == TY_RECORD && rt->out->rec_size)
        {
            sig->out_size = (uint8_t)addr;
            sig->out_rec = rt->out->rec_size;
            if (addr == 0)
            {
                sig->ok = 0; /* not measured on this machine */
            }
        }
        else
        {
            sig->ok = 0;
        }
    }
    if (sig->in_size || sig->out_size)
    {
        uint32_t size = sig->in_size ? sig->in_size : sig->out_size;
        if (sig->in_size && sig->out_size && sig->out_size > size)
        {
            size = sig->out_size; /* room for the wider of the two; see the note in
                                           docs/measurements/backend-2026-10-11.md */
        }
        if (lw->res->opt.data_layout == 100 && size == 8u)
        {
            /* PLANC-100 F: a REAL8 in-value or out-value is the address of the four words,
             * and its slot is one word (R8N06: "twice" stores the in-value at -172 and keeps
             * its result at -171; RD90: "f8" keeps it at -171; "plus(x, y)" has x at -172,
             * y at -171, the slot at -170, the result at -167) */
            size = addr;
        }
        at = align_up(at, slot_align(lw, size));
        sig->value_slot = (int32_t)at;
        at += size;
    }
    sig->end = at;
}

/* The layout of a REFERENCE routine (PLANC-500 G, BUGS.md C22): as a STANDARD routine, every
 * parameter is its address in the CALL (probe tests/oracle/be AQ02: "CALL byref,1B,w"; a
 * constant or an expression is stored in a frame word first and that word's address passed),
 * read inside as "W1 := IND(B.24B)"; the out-value comes back in W1. A WRITE or READ WRITE
 * parameter is the address of the data-element and is written "W1 =: IND(B.24B)" (AQ06). An
 * in-value comes in W1, loaded behind the parameters just before the CALL, and the routine
 * stores it in the value slot behind the parameters (AQ03: W1 =: B.30B, the first local at
 * B.34B). Measured only with INTEGER parameters, in-value and out-value on the ND-500;
 * everything else is refused (C22 lists what is not measured). */
static void lay_out_reference_signature(const lowerer *lw, const fe_type *rt, uint32_t at,
                                        signature *sig)
{
    int i;
    scalar s;

    sig->standard = 1;
    sig->reference = 1;
    if (lw->res->opt.data_layout == 100)
    {
        sig->ok = 0; /* not measured on the ND-100 */
        return;
    }
    for (i = 0; i < rt->nparams; i++)
    {
        const fe_type *pt = rt->params[i];
        if (pt && pt->kind == TY_ARRAY && array_dims(pt) == 1 && !(pt->access & ACC_WRITE) &&
            pt->base && pt->base->kind == TY_INTEGER && elem_scalar_of(lw, pt->base, &s) &&
            s.size == 4)
        {
            /* an INTEGER ARRAY (AQ05): the caller builds the three words of a descriptor
             * in its own frame - the address for index 0, the lowest and the highest index
             * - and passes all three in the CALL ("CALL sum,3B,IND(B.24B),IND(B.30B),
             * IND(B.34B)"), so the routine's three words hold the address, the lowest and
             * the highest index, as the descriptor of an ordinary routine does
             * (MAXINDEX(a,1) is W1 := B.34B; a(1) is IND(B.24B)(W2)) */
            sig->offset[i] = at;
            sig->size[i] = 12;
            sig->type_size[i] = 12;
            sig->is_desc[i] = 1;
            at += 12;
            continue;
        }
        if (!pt || real_type(lw, pt) || !scalar_of(lw, pt, &s) || s.size != 4)
        {
            /* a REAL, a record, a narrow INTEGER, another array: not measured */
            sig->ok = 0;
            continue;
        }
        sig->offset[i] = at;
        sig->size[i] = 4;
        sig->type_size[i] = 4;
        at += 4;
    }
    if (rt->out && rt->out->kind != TY_VOID)
    {
        if (real_type(lw, rt->out) || !scalar_of(lw, rt->out, &s) || s.size != 4)
        {
            sig->ok = 0; /* an out-value other than a 4-byte INTEGER: not measured */
        }
        sig->out_size = 4;
    }
    if (rt->in && rt->in->kind != TY_VOID)
    {
        if (real_type(lw, rt->in) || !scalar_of(lw, rt->in, &s) || s.size != 4 ||
            !sig->out_size)
        {
            /* an in-value other than a 4-byte INTEGER, or one without an out-value beside
             * it: not measured (AQ03 has both) */
            sig->ok = 0;
        }
        sig->in_size = 4;
    }
    if (sig->out_size)
    {
        /* the value slot behind the parameters, as for STANDARD (AQ03: the in-value is
         * stored at B.30B behind one parameter, the first local at B.34B) */
        at = align_up(at, slot_align(lw, 4));
        sig->value_slot = (int32_t)at;
        at += 4;
    }
    sig->end = at;
}

/* Lays out parameters and value slot from `at` on (CP 2.3).
 *
 * The value slot: ONE slot serves the in-value and the out-value, and it has the size of
 * the WIDER of the two types. Measured (docs/measurements/backend-2026-10-11.md 1.1):
 * probe BE03, "ROUTINE INTEGER2,INTEGER2" has a one-byte local straight after at B.26B,
 * so the slot is two bytes; probe BE15, "INTEGER1 in, INTEGER out" stores the in-value
 * at B.24B and has its first local at B.30B, so the slot is four. INTEGER2 and INTEGER1
 * values travel in the low part of the same register (BY1, H1).
 * Not measured: a two-byte type beside a one-byte type. The rule above is used for it.
 * Callers and the routine itself must agree on this layout, and so must the real library:
 * do not change it without a probe. */
static void lay_out_signature(const lowerer *lw, const fe_type *rt, uint32_t at, signature *sig)
{
    memset(sig, 0, sizeof *sig);
    sig->ok = 1;
    sig->value_slot = -1;
    sig->nparams = rt->nparams;
    if (rt->nparams >= 0 && rt->nparams <= MAX_PARAMS && rt->mods == MOD_REFERENCE)
    {
        lay_out_reference_signature(lw, rt, at, sig);
        return;
    }
    if (rt->nparams >= 0 && rt->nparams <= MAX_PARAMS &&
        rt->mods == (MOD_REFERENCE | MOD_STANDARD))
    {
        /* ROUTINE STANDARD REFERENCE, and REFERENCE STANDARD, which is the same (probes
         * exp/QG17, QG18 on PLANC-500 G): the routine is the REFERENCE routine of AQ02
         * (ENTS; W1 := IND(B.24B); W1 + 1B; RET), and the call is too but without IF K
         * RET behind it (CALL f,1B,B.24B; W1 =: n). Measured with one INTEGER parameter
         * and an INTEGER out-value; an in-value or an array parameter is refused, and the
         * ND-100 too (lay_out_reference_signature). The manuals do not name the pair. */
        int i;
        lay_out_reference_signature(lw, rt, at, sig);
        sig->no_kret = 1;
        if (sig->in_size)
        {
            sig->ok = 0;
        }
        for (i = 0; i < rt->nparams; i++)
        {
            if (sig->is_desc[i])
            {
                sig->ok = 0;
            }
        }
        return;
    }
    if (rt->mods == MOD_DOMAIN)
    {
        /* ROUTINE DOMAIN ("for ND internal use", User Guide ND-860117-6 p.178, nothing
         * more): probe dcl/K4P128 on PLANC-500 G makes "ROUTINE DOMAIN VOID,VOID" with
         * INISTACK in it as an ordinary routine with a stack of its own (ENTM stack,...;
         * R := B.0B; R := R.10B; TOS := R.0B; RET, as BE28), and its call without IF K
         * RET (CALL r,0B). Measured only with no parameters, no in-value and no
         * out-value, and with INISTACK (lower_routine checks it); the rest and the ND-100
         * are refused. */
        sig->no_kret = 1;
        if (rt->nparams != 0 || lw->res->opt.data_layout == 100 ||
            (rt->in && rt->in->kind != TY_VOID) || (rt->out && rt->out->kind != TY_VOID))
        {
            sig->ok = 0;
            sig->nparams = rt->nparams < 0 ? 0 : sig->nparams;
            return;
        }
        at = lay_out_parameters(lw, rt, at, sig);
        lay_out_value_slot(lw, rt, at, sig);
        return;
    }
    if (rt->nparams < 0 || rt->nparams > MAX_PARAMS || (rt->mods & ~(MOD_MAIN | MOD_STANDARD)) != 0)
    {
        sig->ok = 0; /* INLINE, SPECIAL, REFERENCE with another word: not measured */
        sig->nparams = 0;
        return;
    }
    if (rt->mods & MOD_STANDARD)
    {
        lay_out_standard_signature(lw, rt, at, sig);
        return;
    }
    at = lay_out_parameters(lw, rt, at, sig);
    lay_out_value_slot(lw, rt, at, sig);
}

/* ---- expressions -------------------------------------------------------------------- */

/* The identities of TRUE and FALSE as literals (ir.h, ir_expr.literal; lower_expr, N_BOOL) */
static const char bool_literal[2] = {0, 1};

#include "packed.inc" /* packing by bits: what is built, what is refused by name */

static ir_expr *lower_expr(lowerer *lw, const fe_node *n);
static ir_expr *monitor_call_expr(lowerer *lw, const fe_node *call);
static ir_expr *lower_place(lowerer *lw, const fe_node *n);
static ir_expr *std_bit(lowerer *lw, const fe_node *n, int store);
static ir_expr *desc_place(lowerer *lw, const fe_node *n);
static uint32_t frame_alloc(lowerer *lw, uint32_t size, uint32_t align);
static ir_expr *once(lowerer *lw, ir_expr *e, int size, const fe_node *at);
static ir_expr *once_copy(lowerer *lw, ir_expr *e, int size, const fe_node *at);
static ir_expr *copy_expr(lowerer *lw, const ir_expr *e);
static void emit_store(lowerer *lw, ir_expr *value, const ir_expr *place, const fe_node *at);
/* Where and how a relation jump goes: the comparison, whether it is unsigned, the target
   label and the source node. */
typedef struct
{
    ir_cmp cmp;
    int no_sign;
    int label;
    const fe_node *at;
} jump_rel;

static void emit_jump_rel(lowerer *lw, ir_stmt_kind kind, const ir_expr *a, const ir_expr *b,
                          const jump_rel *j);
static const fe_type *set_type_of(const fe_node *n);
static ir_expr *set_relation(lowerer *lw, const fe_node *n);
static ir_expr *desc_word(lowerer *lw, const ir_expr *desc, int k);
static int is_array_node(const fe_node *n);
static ir_stmt *lower_output(lowerer *lw, const fe_node *call, int linked);
static ir_stmt *lower_input(lowerer *lw, const fe_node *call, int linked);
static ir_expr *field_elem_place(lowerer *lw, const fe_node *n);
static ir_expr *array_argument(lowerer *lw, const fe_node *n);
static int record_base(lowerer *lw, const fe_node *n, ir_var **var, uint32_t *off);
static ir_expr *record_operand(lowerer *lw, const fe_node *n);

/* Brings a value to the size its user needs (CP 4.4): a narrower value is widened, a
 * constant simply takes the size, a wider value is left alone - its user takes the low
 * part. */
static ir_expr *fit(lowerer *lw, ir_expr *e, int size)
{
    ir_expr *w;
    if (!e)
    {
        return NULL;
    }
    if (e->kind == IRX_CONST)
    {
        e->size = (uint8_t)size;
        return e;
    }
    if (e->size >= size)
    {
        return e;
    }
    w = new_expr(lw, IRX_WIDEN, size);
    w->a = e;
    w->nonneg = e->nonneg && size < 4;
    w->is_bool = e->is_bool;
    return w;
}

/* The smallest integer size a constant can have beside another operand. Measured in
 * probe BE05: "b1 + 200" with an INTEGER1 is a byte add of the byte 310B (and gives 44
 * for b1 = 100), "b1 + 1000" widens b1 to a halfword first; probe BE06: "v1 > 40000" with
 * a two-byte range is H COMP2 v1,116100B. So a constant counts as fitting a size when it
 * can be written in it with or without sign.
 * docs/measurements/backend-2026-10-11.md 1.2. The two ranges are used for every operand,
 * whatever its type. Not measured: a constant above 32767 beside an INTEGER2 (ours puts
 * it in a halfword). divide() and shift() use this function too, so a change here changes
 * which divide and which shift a line gets (1.23, 1.24). */
static int const_size(int32_t v)
{
    if (v >= -128 && v <= 255)
    {
        return 1;
    }
    if (v >= -32768 && v <= 65535)
    {
        return 2;
    }
    return 4;
}

/*
 * AN OPERATOR BETWEEN CONSTANTS IS WORKED OUT WHEN THE PROGRAM IS COMPILED (ND-500 sizes)
 *
 * Rule: when every operand of an operator is a constant - an integer literal, TRUE, FALSE,
 *   a CONSTANT name, or a part that was itself worked out this way - the operator is not
 *   put into the program: its result is one constant, which then takes its size from the
 *   operand beside it like a constant written in the source (unify). Only a part whose
 *   operands are ALL constants: "a + 4 * 2" has the constant 8, "2 + 4 + a" the constant 6,
 *   "a + 4 + 2" stays two adds (it is "(a + 4) + 2").
 * Why: PLANC-500 G does so, and the program computes something else if it is not done:
 *   "h1 + 200 * 200" with a two-byte h1 is a halfword add of the constant 40000 there
 *   (-25535 for h1 = 1), and was a four-byte add of a product here (40001). BUGS.md A17;
 *   the bytes: C11.
 * Evidence - the probes tests/oracle/be/KF01 to KF09 (real listings: the store of every
 *   line below is ONE W MOVE / W SET1 / W STZ of the value named) and exp/KC01:
 *     + - *            32 bits, wrapping: 2147483647 + 1 = -2147483648;
 *                      -2147483647 - 2 = 2147483647; 100000 * 100000 = 1410065408
 *     /                towards zero: -7 / 3 = -2, 7 / -3 = -2. By zero: 7 / 0 = 2147483647,
 *                      -7 / 0 = -2147483648, 0 / 0 = 0. -2147483648 / -1 = -2147483648
 *     MOD              sign of the left operand: -7 MOD 3 = -1, 7 MOD -3 = 1. By zero: 0
 *                      (7 MOD 0, -7 MOD 0). -2147483648 MOD -1 = 0
 *     **               wrapping products: 3 ** 40 = 689956897, 2 ** 32 = 0, 0 ** 0 = 1.
 *                      A negative exponent: 1 for the base 1, 1 or -1 for the base -1
 *                      ((-1) ** -2 = 1, (-1) ** -3 = -1), 0 for every other base
 *                      (2 ** -1, 0 ** -1, -2147483648 ** -1)
 *     SHIFT            the count is its low byte read with sign (64 SHIFT 250 = 1,
 *                      1 SHIFT 257 = 2, 1 SHIFT -250 = 64); from -31 to 31 it shifts, left
 *                      wrapping (1 SHIFT 31 = -2147483648), right keeping the sign
 *                      (-8 SHIFT -31 = -1); any other count leaves the value as it is
 *                      (1 SHIFT 32 = 1, -8 SHIFT -32 = -8, 1 SHIFT 127 = 1, 64 SHIFT 224 = 64)
 *     AND OR XOR       bit by bit; on TRUE / FALSE too (TRUE AND FALSE is W STZ)
 *     NOT              every bit of an integer (NOT 6 = -7); TRUE <-> FALSE
 *     - (one operand)  wrapping: -(-2147483648) = -2147483648.  ABS -2147483648 = -2147483648
 *     = >< > < >= <=   with sign, between two integers; the result is TRUE or FALSE, and an
 *                      IF or WHILE on it has no compare ("IF 3 > 4 THEN a ELSE b ENDIF" is
 *                      GO over a; a; GO; b - KF01 line 71, EXP08 line 11)
 * Limit - read this before widening it:
 *   - The values above are PLANC-500 G's (planc_options.data_layout 500, and the host).
 *     PLANC-100 F works such parts out too, in 32 bits, and gives the same values for
 *     + - * AND OR XOR NOT, the minus, ABS and the relations (probes tests/oracle100 KG1,
 *     KG8, KGI: 2147483647 + 1 = -2147483648, 100000 * 100000 = 1410065408, 70000 AND
 *     65537 = 65536, NOT 0 = -1, ABS -2147483648 = -2147483648, "40000 > 30000" is TRUE
 *     and "65536 = 0" FALSE - 32 bits, not 16). For / MOD ** and SHIFT it gives OTHER
 *     values: those four are worked out per machine, the ND-100 ones in fold100.inc
 *     with their probes (BUGS.md nd100 D22, closed; D25 for the divisions where the real
 *     PLANC-100 F is wrong and ours is not).
 *   - The native (host) program is compiled from the same intermediate form with the
 *     ND-500 sizes, so it gets these constants too. That is wanted: its gate compares what
 *     it prints with what the program built by the real PLANC-500 G printed.
 *   - A character constant and an enumeration value as an operand are not
 *     measured: such a part is left an operation, as it was (fold_measured). SIZE is
 *     worked out on the ND-500 only (QH09).
 *   - PLANC-500 G never reports an overflow or a divide by zero in such a part (KF02 to
 *     KF08: 0 DIAGNOSTICS); nor does this.
 *   - "x + 0" with the constant 0 on the right writes no add in PLANC-500 G; that is the
 *     back end's business (src/planc/be-nd500/regs.inc, val_binary), not done here.
 */
#include "fold100.inc" /* / MOD ** SHIFT between constants as PLANC-100 F does them */

static int fold_measured(const fe_node *n, int bounds_too)
{
    size_t i;
    if (!n)
    {
        return 0;
    }
    switch (n->kind)
    {
    case N_INT:
    case N_BOOL:
        return 1;
    case N_NAME:
        return n->sym && n->sym->kind == SY_CONST && n->sym->has_value;
    case N_UNARY:
    case N_BINARY:
        for (i = 0; i < (size_t)n->nkids; i++)
        {
            if (!fold_measured(n->kids[i], bounds_too))
            {
                return 0;
            }
        }
        return n->nkids > 0;
    case N_CALL:
        /* MININDEX / MAXINDEX of an array data-element is a constant like any other
         * for PLANC-500 G: "3 + MAXINDEX(ia, 1) + 1 =: w" with ia(1:5) is W MOVE 11B,w,
         * "MAXINDEX(bb, 1) - 3 =: g" is W MOVE 6B,g, a FOR limit "MAXINDEX(bb, 1) - 8"
         * is the constant 1, "MININDEX(ia, 1) * 2 + w" is W1 := 2B; W1 + w (probe
         * tests/oracle/be CO01, routine "bnd", lines 18 to 23; first met in the corpus
         * programs CHATUI and CHATTST). Whether the bound IS a constant is not asked
         * here: fold_constants works a part out only when its operands came out as
         * constants, and the bound of an array parameter or behind a pointer does not
         * (index_bound). PLANC-100 F does the same: "MAXINDEX(buf, 1) - 3 =: at" with
         * buf(0:255) is the constant 252, one LDA through a word (tests/oracle100 MX1,
         * the chat test program CHATTST; BUGS.md nd100 D37). */
        if ((bounds_too & 1) && n->sym && n->sym->std &&
            (!strcmp(n->sym->key, "MININDEX") || !strcmp(n->sym->key, "MAXINDEX")))
        {
            return 1;
        }
        /* SIZE, on the ND-500 (bounds_too bit 2): "SIZE n + 1 =: k" with n an INTEGER is
         * W MOVE 5B,k in PLANC-500 G (probe tests/oracle/exp QH09 line 11). As with the
         * bounds, only a SIZE that came out as a constant is worked out. The ND-100 is
         * not measured. */
        if ((bounds_too & 2) && n->sym && n->sym->std && !strcmp(n->sym->key, "SIZE"))
        {
            return 1;
        }
        if (!n->sym || !n->sym->std ||
            (strcmp(n->sym->key, "ABS") && strcmp(n->sym->key, "NOT") &&
             strcmp(n->sym->key, "AND") && strcmp(n->sym->key, "OR") &&
             strcmp(n->sym->key, "XOR") && strcmp(n->sym->key, "MOD") &&
             strcmp(n->sym->key, "SHIFT")))
        {
            return 0;
        }
        for (i = 0; i < (size_t)n->nkids; i++)
        {
            if (!fold_measured(n->kids[i], bounds_too))
            {
                return 0;
            }
        }
        return n->nkids > 0;
    default:
        return 0;
    }
}

/* a / b of two constants, as the compiler of the machine works it out (fold100.inc for the
 * ND-100). */
static uint32_t fold_div(int nd100, int32_t sa, int32_t sb)
{
    uint32_t ua = (uint32_t)sa;
    uint32_t ub = (uint32_t)sb;
    uint32_t r;

    if (nd100)
    {
        r = fold100_div(ua, ub);
    }
    else if (sb == 0)
    {
        r = sa == 0 ? 0u : sa > 0 ? 0x7FFFFFFFu : 0x80000000u;
    }
    else if (sa == INT32_MIN && sb == -1)
    {
        r = 0x80000000u;
    }
    else
    {
        r = (uint32_t)(sa / sb);
    }
    return r;
}

/* a MOD b of two constants. */
static uint32_t fold_mod(int nd100, int32_t sa, int32_t sb)
{
    uint32_t ua = (uint32_t)sa;
    uint32_t ub = (uint32_t)sb;
    uint32_t r;

    if (nd100)
    {
        r = fold100_mod(ua, ub);
    }
    else if (sb == 0 || (sa == INT32_MIN && sb == -1))
    {
        r = 0;
    }
    else
    {
        r = (uint32_t)(sa % sb);
    }
    return r;
}

/* a ** b of two constants. */
static uint32_t fold_pow(int nd100, int32_t sa, int32_t sb)
{
    uint32_t ua = (uint32_t)sa;
    uint32_t ub = (uint32_t)sb;
    uint32_t r;

    if (nd100)
    {
        r = fold100_pow(ua, ub);
    }
    else if (sb < 0)
    {
        r = sa == 1 ? 1u : sa == -1 ? ((ub & 1u) ? 0xFFFFFFFFu : 1u) : 0u;
    }
    else
    {
        /* the product of sb factors, by squaring: wrapping multiplication gives the
         * same 32 bits in any order, and "1 ** 2000000000" must not take a while */
        uint32_t n = ub;
        uint32_t f = ua;
        r = 1;
        while (n)
        {
            if (n & 1u)
            {
                r *= f;
            }
            f *= f;
            n >>= 1;
        }
    }
    return r;
}

/* a SHIFT b of two constants: left for a positive count, right with the sign kept for a
 * negative one. */
static uint32_t fold_shift(int nd100, int32_t sa, int32_t sb)
{
    uint32_t ua = (uint32_t)sa;
    uint32_t ub = (uint32_t)sb;
    uint32_t r;

    int c = (int)(ub & 0xFFu);
    if (nd100)
    {
        r = fold100_shift(ua, ub);
        return r;
    }
    if (c > 127)
    {
        c -= 256;
    }
    if (c >= 0 && c <= 31)
    {
        r = ua << c;
    }
    else if (c < 0 && c >= -31)
    {
        /* right, keeping the sign: written out so that no host shift of a negative
         * number is relied on */
        r = sa < 0 ? ~(~ua >> -c) : ua >> -c;
    }
    else
    {
        r = ua;
    }
    return r;
}

/* The result, 0 or 1, of comparing two constants. */
static uint32_t fold_compare(ir_cmp cmp, int32_t sa, int32_t sb)
{
    uint32_t r;

    switch (cmp)
    {
    case IRC_EQ:
        r = sa == sb;
        break;
    case IRC_NE:
        r = sa != sb;
        break;
    case IRC_GT:
        r = sa > sb;
        break;
    case IRC_LT:
        r = sa < sb;
        break;
    case IRC_GE:
        r = sa >= sb;
        break;
    default:
        r = sa <= sb;
        break;
    }
    return r;
}

/* The constant for "a kind b" (b NULL: one operand; kind IRX_REL: `cmp`), or NULL when the
 * part is not worked out at compile time - see the block above. `at` is the node of the
 * operator. */
static ir_expr *fold_constants(lowerer *lw, const fe_node *at, ir_expr_kind kind, ir_cmp cmp,
                               const ir_expr *a, const ir_expr *b)
{
    uint32_t ua;
    uint32_t ub;
    uint32_t r;
    int32_t sa;
    int32_t sb;
    int is_bool = 0;
    ir_expr *e;
    /* / MOD ** SHIFT are worked out as the compiler of the machine does it: fold100.inc */
    const int nd100 = lw->res->opt.data_layout == 100;

    if (!a || a->kind != IRX_CONST || (b && b->kind != IRX_CONST) ||
        !fold_measured(at, 1 | (nd100 ? 0 : 2))) /* MININDEX, MAXINDEX; SIZE on the ND-500 */
    {
        return NULL;
    }
    sa = a->value;
    sb = b ? b->value : 0;
    ua = (uint32_t)sa;
    ub = (uint32_t)sb;
    switch (kind)
    {
    case IRX_ADD:
        r = ua + ub;
        break;
    case IRX_SUB:
        r = ua - ub;
        break;
    case IRX_MUL:
        r = ua * ub;
        break;
    case IRX_DIV:
        r = fold_div(nd100, sa, sb);
        break;
    case IRX_MOD:
        r = fold_mod(nd100, sa, sb);
        break;
    case IRX_POW:
        r = fold_pow(nd100, sa, sb);
        break;
    case IRX_SHIFT:
        r = fold_shift(nd100, sa, sb);
        break;
    case IRX_AND:
        r = ua & ub;
        is_bool = a->is_bool && b->is_bool;
        break;
    case IRX_OR:
        r = ua | ub;
        is_bool = a->is_bool && b->is_bool;
        break;
    case IRX_XOR:
        r = ua ^ ub;
        is_bool = a->is_bool && b->is_bool;
        break;
    case IRX_INV:
        r = ~ua;
        break;
    case IRX_BNOT:
        r = sa ? 0u : 1u;
        is_bool = 1;
        break;
    case IRX_NEG:
        r = 0u - ua;
        break;
    case IRX_ABS:
        r = sa < 0 ? 0u - ua : ua;
        break;
    case IRX_REL:
        if (a->is_bool || b->is_bool) /* TRUE = FALSE and the like: not measured */
        {
            return NULL;
        }
        r = fold_compare(cmp, sa, sb);
        is_bool = 1;
        break;
    default:
        return NULL;
    }
    /* the 32 bits as a value with sign, without a host conversion that C leaves open */
    e = new_const(lw, r & 0x80000000u ? -(int32_t)(~r) - 1 : (int32_t)r);
    if (is_bool)
    {
        e->is_bool = 1;
        e->size = (uint8_t)bool_size(lw);
    }
    return e;
}

/* Gives the two operands of an operator one size: the size of the wider one (CP 4.4). A
 * constant takes the size of the other operand if it fits there. Returns that size. */
static int unify(lowerer *lw, ir_expr **a, ir_expr **b)
{
    int sa;
    int sb;
    int size;
    if (!*a || !*b)
    {
        return 4;
    }
    sa = (*a)->kind == IRX_CONST ? 0 : (*a)->size;
    sb = (*b)->kind == IRX_CONST ? 0 : (*b)->size;
    if (!sa && !sb)
    {
        /* OPEN, BUGS.md A17 (and A16): two constants. Both real compilers never get
         * here - they work the part out when they compile, in 32-bit arithmetic, and the
         * one constant that comes out takes its size from the operand beside it
         * (docs/measurements/constants-2026-10-12.md; probes exp/KC01 and
         * oracle100-fe/KC01-KC03). The 4 below is the width of that arithmetic, but the
         * operation is still made and run in the program, so "h1 + 200 * 200" with a
         * two-byte h1 is a four-byte add here and a halfword add there, and for the
         * ND-100 the four bytes are refused by the back end. No other number is right
         * in its place: two bytes for the ND-100 would give 16 for "1000 * 1000 / 1000",
         * PLANC-100 F gives 1000. The fix is to make the constant, not to pick a width. */
        size = 4;
    }
    else
    {
        if (!sa)
        {
            sa = const_size((*a)->value);
        }
        if (!sb)
        {
            sb = const_size((*b)->value);
        }
        size = sa > sb ? sa : sb;
    }
    *a = fit(lw, *a, size);
    *b = fit(lw, *b, size);
    return size;
}

static ir_expr *binary(lowerer *lw, const fe_node *at, ir_expr_kind kind, ir_expr *a, ir_expr *b)
{
    ir_expr *e;
    int size;
    if (kind == IRX_POW && lw->res->opt.data_layout == 100)
    {
        /* ND-100 (probes EG1 to EG7, EM1 to EMH, tests/oracle100): ** is worked out in
         * the size of the LEFT operand, with the library routine 5IXI for a 16-bit one
         * and 5DIXDI for a 32-bit one; the right operand (the exponent) is ONE word
         * whatever its size - a 32-bit exponent gives its low word. A constant on the
         * left takes 16 bits when it fits ("2 ** a4" is 5IXI, widened after), else 32.
         * Nothing is widened here. */
        int sz = a->kind == IRX_CONST ? (const_size(a->value) <= 2 ? 2 : 4) : a->size;
        if (sz < 2 || (b->kind != IRX_CONST && b->size < 2))
        {
            refuse(lw, at, "** on a value of one byte (ND-100: not measured)");
            return NULL;
        }
        e = new_expr(lw, IRX_POW, sz);
        e->a = fit(lw, a, sz);
        if (b->kind == IRX_CONST)
        {
            b->size = (uint8_t)(const_size(b->value) <= 2 ? 2 : 4);
        }
        e->b = b;
        return e;
    }
    if (kind == IRX_POW)
    {
        /* ** is always worked out in a word: both operands are widened first (probe
         * BE05: "h1 ** 2" is H WCONV h1,W2 and W3 IXI W2,2B, and gives 998001) */
        a = fit(lw, a, 4);
        b = fit(lw, b, 4);
    }
    /*
     * THE CONSTANT 0 BESIDE A VALUE OF ONE OR TWO BYTES MAKES THE OPERATION A WORD (ND-500)
     *
     * Rule: "x + 0", "0 + x", "x - 0", "x * 0", "x OR 0" with x of one or two bytes are
     *   worked out in four bytes: x is widened first. Every other small constant takes
     *   the size of the operand beside it (const_size above).
     * Why: PLANC-500 G does that - its constant 0 does not take the size of the other
     *   operand. It is the same fact as "a narrow value compared with 0 is widened
     *   first" (relation; probe RM09 lines 17 to 20). It changes what a program
     *   computes: "h1 + 0 + h2" with two INTEGER2 of 30000 is 60000, not -5536.
     * Evidence: tests/oracle/be NW03 routine "zero" - line 18 "h1 + 0 =: h1"
     *   (H WCONV h1,W1; H1 =: h1), 19 (BY WCONV b1,W2), 20 (a (0:255): BY3 := u1), 22
     *   "h1 - 0" (H WCONV; W1 - 0B), 23 "h1 * 0" (W2 * 0B), 24 "h1 OR 0" (W4 OR 0B), 25
     *   "h1 + 0 + h2 =: h1" (both widened, W3 + W2), 26 "IF h1 + 0 < h2" (a word
     *   compare of two widened values), 27 "0 + h1"; NW02 line 29; where "h1 - 2 =: h1"
     *   is H SUB2 h1,2B (IP01 line 39).
     * Limit: only the operators and sides measured (0 on the left only for +). AND, XOR,
     *   / and MOD with 0 were not measured and are as before. Not for the ND-100 layout
     *   (PLANC-100 F was not asked). The host program follows the ND-500 here, since
     *   its results are held against PLANC-500 G's.
     */
    if (lw->res->opt.data_layout != 100 && a && b &&
        (kind == IRX_ADD || kind == IRX_SUB || kind == IRX_MUL || kind == IRX_OR) &&
        ((b->kind == IRX_CONST && b->value == 0 && a->kind != IRX_CONST && a->size < 4) ||
         (kind == IRX_ADD && a->kind == IRX_CONST && a->value == 0 && b->kind != IRX_CONST &&
          b->size < 4)))
    {
        a = fit(lw, a, 4);
        b = fit(lw, b, 4);
    }
    size = unify(lw, &a, &b);
    e = new_expr(lw, kind, size);
    e->a = a;
    e->b = b;
    if (a && b)
    {
        /* two values that are never negative give one that is used as it is (probe GEN31
         * line 18: "u1 + 1 =: w" is BY1 := u1, BY1 + 1, W1 =: w) */
        e->nonneg = a->nonneg && b->nonneg && size < 4 &&
                    (kind == IRX_ADD || kind == IRX_MUL || kind == IRX_AND || kind == IRX_OR ||
                     kind == IRX_XOR);
        e->is_bool =
            a->is_bool && b->is_bool && (kind == IRX_AND || kind == IRX_OR || kind == IRX_XOR);
    }
    (void)at;
    return e;
}

/* An INTEGER RANGE that is never negative, lies in two bytes and whose highest value
 * does not fit a halfword WITH sign: (0:65535), (0:40000), (0:32768), (1:65535). */
static int is_wide_range(const fe_type *t)
{
    return t && t->kind == TY_INTEGER && t->has_range && t->range_known && t->lo >= 0 &&
           t->hi > 32767 && t->hi <= 65535;
}

/*
 * "a / b" and "a MOD b" (kind is IRX_DIV or IRX_MOD). `bn` is the node of the divisor.
 *
 * Which divide the real compiler takes was measured case by case (probes BE15, HST01,
 * BE36, BE38, BE39, BE40; the table is in docs/measurements/backend-2026-10-11.md 1.23).
 * It does not follow from the manual, and it is not what arithmetic would ask for in
 * every case; this is what PLANC-500 G does:
 *
 * 1. The divisor is a data-element or the out-value of a call whose TYPE is a two-byte
 *    range that does not fit a halfword with sign (is_wide_range): both operands are
 *    widened to a word and the divide is the word divide WITH sign.
 *        v1 / v2        H2 := v1; H3 := v2; W2 / W3              (HST01, BE40)
 *        h1 / v2        H WCONV h1,W2; H3 := v2; W2 / W3         (BE36)
 *        50000 / v2     H2 := v2; W3 := 50000; W3 / W2           (BE38)
 *    So 40000 / 0 is 2147483647 there. A divisor of such a type that was worked out
 *    ("v2 + 1") does not count: it goes by rule 2 (BE38: W2 UDIV W3,W2,W3).
 * 2. Otherwise the operation is done in the size of the wider operand, a constant taking
 *    the size of the other operand if it fits there (CP 4.4, as for every operator), and
 *      a. both operands are never negative and had the SAME size before that (a
 *         constant that fits counts as the same size): the divide WITHOUT sign,
 *             u1 / u2   BY2 := u1; BY3 := u2; W3 UDIV W2,W3,W2    (HST01)
 *             v1 / 7    H1 := v1; H2 := 7B; W2 UDIV W1,W2,W1      (BE36)
 *             s1 / s2   (two (0:1000)) H loads, UDIV              (BE39)
 *      b. anything else: the divide WITH sign in that size,
 *             v1 / u1   BY2 := u1; H3 := v1; H3 / H2             (BE36: 40000 / 200
 *                                                                 gives 65409)
 *             u1 / b1   BY2 := u1; BY2 / b1                      (BE36)
 *             u1 / -3   BY2 := u1; BY2 / -3B                     (BE38)
 *    The result is used as the wide register without a conversion - it counts as never
 *    negative - when every operand that is not a constant is never negative (BE36,
 *    BE38: "W3 =: w" straight after "H3 / H2"); otherwise it is widened by sign.
 *
 * DO NOT SIMPLIFY THIS FUNCTION. Two results differ from what the manual gives and are
 * what PLANC-500 G does: 40000 / 200 with a (0:65535) and a (0:255) operand is 65409,
 * and 200 / -3 with a (0:255) operand is 18. Decided by the rule "a measurement
 * overrules the manual".
 * Refused, not measured: a divisor of the type of rule 1 that is neither a data-element,
 * a call nor the result of an operator (the value of a store, CONVERT). x / 0 is left to
 * the machine: no trap is enabled (docs/measurements/nd500-traps-2026-10-11.md).
 */
static ir_expr *divide(lowerer *lw, const fe_node *at, ir_expr_kind kind, ir_expr *a, ir_expr *b,
                       const fe_node *bn)
{
    ir_expr *e;
    int a_const;
    int b_const;
    int a_nn;
    int b_nn;
    int sa;
    int sb;
    int same;
    int size;

    if (!a || !b)
    {
        return NULL;
    }
    a_const = a->kind == IRX_CONST;
    b_const = b->kind == IRX_CONST;
    if (bn && is_wide_range(bn->type) && !b_const)
    {
        switch (b->kind)
        {
        case IRX_VAR:
        case IRX_LOCAL:
        case IRX_ELEM:
        case IRX_AT:
        case IRX_CALL:
            /* rule 1: measured for a data-element of the module, a parameter, an array
             * element, a record component, IND(pointer) and the out-value of a call
             * (BE39, BE40) */
            e = new_expr(lw, kind, 4);
            e->a = fit(lw, a, 4);
            e->b = fit(lw, b, 4);
            return e;
        case IRX_ADD:
        case IRX_SUB:
        case IRX_MUL:
        case IRX_DIV:
        case IRX_MOD:
        case IRX_AND:
        case IRX_OR:
        case IRX_XOR:
        case IRX_SHIFT:
            break; /* worked out by an operator: rule 2 (BE38, BE39) */
        default:
            refuse(lw, at, "/ or MOD by this kind of value of a two-byte range above 32767");
            return NULL;
        }
    }
    /* never negative: a narrow value marked so, or a constant from 0 up */
    a_nn = a_const ? a->value >= 0 : (a->nonneg && a->size < 4);
    b_nn = b_const ? b->value >= 0 : (b->nonneg && b->size < 4);
    sa = a_const ? const_size(a->value) : a->size;
    sb = b_const ? const_size(b->value) : b->size;
    same = a_const ? (!b_const && sa <= sb) : b_const ? sb <= sa : sa == sb;
    size = unify(lw, &a, &b);
    e = new_expr(lw, kind, size);
    e->a = a;
    e->b = b;
    if (size < 4 && !(a_const && b_const))
    {
        if (a_nn && b_nn && same)
        {
            e->no_sign = 1; /* rule 2a */
        }
        e->nonneg = (a_const || a_nn) && (b_const || b_nn);
    }
    return e;
}

/*
 * "a SHIFT b". Measured in probes HST02, HST04, HST05, BE37, BE38, BE39:
 *
 * - The shift is done in the size of the wider of the two operands, as for every other
 *   operator (CP 4.4); a constant takes the size of the other operand if it fits.
 *       b1 SHIFT n     (INTEGER1, INTEGER)  BY WCONV b1,W1; W2 := n; W SHA W1,BY2
 *       b1 SHIFT h2    (INTEGER1, INTEGER2) BY HCONV b1,H2; H3 := h2; H SHA H2,BY3
 *       b1 SHIFT 5                          BY SHA BY2,5B
 *       300 SHIFT b2                        BY HCONV b2,H2; H3 := 454B; H SHA H3,BY2
 * - The count is read as a byte with sign whatever its size (ND5 5124, 5169), so it is
 *   left in its own size here.
 * - A value that is never negative and is shifted in ITS OWN size is shifted logically
 *   (SHL, ND5 5107-5124): zeros come in from the top on a right shift.
 *       u1 SHIFT u2    BY2 := u1; BY SHL BY2,u2
 *       v1 SHIFT -1    H2 := v1; H SHL H2,-1B          40000 gives 20000
 *   Widened first, it is shifted with SHA (u1 SHIFT v2: H SHA; u1 SHIFT n: W SHA).
 * - The result counts as never negative when the value shifted does (W2 =: w with no
 *   conversion after the shift). For a CONSTANT that is shifted: 1 and 100 in a byte
 *   are followed by BY WCONV, 200 in a byte is not (BE38) - a constant that does not
 *   fit its size with sign counts as never negative. The shift itself is SHA for every
 *   constant.
 */
static ir_expr *shift(lowerer *lw, ir_expr *a, ir_expr *b)
{
    ir_expr *e;
    int a_const = a->kind == IRX_CONST;
    int b_const = b->kind == IRX_CONST;
    int sa;
    int sb;
    int size;

    sa = a_const ? const_size(a->value) : a->size;
    sb = b_const ? 0 : b->size;
    size = a_const && b_const ? 4 : sa > sb ? sa : sb;
    if (lw->res->opt.data_layout == 100)
    {
        /* ND-100 (probes EK6 to EK8, ES1 to ES8, EZ1, EZ2): the shift is done in the size
         * of the LEFT operand only; the count - of any size - is read as its low word
         * ("i SHIFT a4" is a 16-bit shift, widened after). A constant on the left takes
         * 16 bits when it fits (a byte value is shifted as a word). */
        size = a_const ? (sa <= 2 ? 2 : 4) : (a->size < 2 ? 2 : a->size);
    }
    e = new_expr(lw, IRX_SHIFT, size);
    if (a_const)
    {
        e->nonneg = size < 4 && a->value > (size == 1 ? 127 : 32767);
    }
    else
    {
        e->no_sign = a->nonneg && a->size == size && size < 4;
        e->nonneg = a->nonneg && size < 4;
    }
    e->a = fit(lw, a, size);
    if (b_const)
    {
        b->size = 4;
    }
    e->b = b;
    return e;
}

static int is_enum_node(const fe_node *n)
{
    if (!n)
    {
        return 0;
    }
    if (n->kind == N_NAME && n->sym && n->sym->kind == SY_ENUMLIT)
    {
        return 1;
    }
    return n->type && n->type->kind == TY_ENUM;
}

/* "a cmp b" from two values. `enumish`: one side is an enumeration, which is compared
 * without sign (CP 7.5); so are narrow values that are never negative - INTEGER RANGE
 * from 0 up and BYTE (probe BE06: "u1 > u2" is BY COMP2 u1,u2 and IF <<= GO). One such
 * operand is enough: probe BE15 has "u1 > b1" with an INTEGER1 b1 and "s1 < u1" with a
 * range from -100, both compared in a byte without sign. */
static ir_expr *make_rel(lowerer *lw, ir_cmp cmp, ir_expr *a, ir_expr *b, int enumish)
{
    ir_expr *e = new_expr(lw, IRX_REL, bool_size(lw));
    e->cmp = cmp;
    unify(lw, &a, &b);
    e->a = a;
    e->b = b;
    e->is_bool = 1;
    e->no_sign =
        enumish || (a && b && a->size < 4 &&
                    ((a->nonneg && a->kind != IRX_CONST) || (b->nonneg && b->kind != IRX_CONST)));
    return e;
}

/* "=" or "><" between two records of the same size: the loop over their bytes (the rule is
 * in relation). NULL when the relation is refused. */
static ir_expr *record_relation(lowerer *lw, const fe_node *n)
{
    uint32_t size = n->kids[0]->type->rec_size;
    ir_expr *x;
    ir_expr *ra = NULL;
    ir_expr *rb = NULL;
    /* < > <= >= between records: the real compiler gives ILLEGAL DATA TYPE (probe RK01),
     * the front end says that before the lowering is reached */
    if ((n->op != PLANC_OP_EQ && n->op != PLANC_OP_NE) || !size ||
        size != n->kids[1]->type->rec_size || !(ra = record_operand(lw, n->kids[0])) ||
        !(rb = record_operand(lw, n->kids[1])))
    {
        refuse(lw, n,
               "this relation between two records (only = and >< between records that "
               "lie in the module, the frame, behind a pointer or are parameters)");
        return NULL;
    }
    x = new_expr(lw, IRX_SETREL, 4);
    x->a = ra;
    x->b = rb;
    x->lo = (int32_t)size;
    /* = is the set relation 0, >< the set relation 1: the same loop, and the result
     * read from K the other way round (probe tests/oracle/be RQ02 on PLANC-500 G: as a
     * value, CLRK; .. IF = GO; SETK; W LOOPI; IF -K GO; W SET1 - in an IF, IF -K GO
     * to the ELSE) */
    x->value = n->op == PLANC_OP_NE ? 1 : 0;
    x->is_bool = 1;
    return x;
}

/* "=", "><" or "<" between two BYTES arrays or texts, one node for the back end (the rule is
 * in relation). NULL when the relation is refused. */
static ir_expr *text_relation(lowerer *lw, const fe_node *n)
{
    const fe_type *t0 = n->kids[0]->kind == N_STRING ? NULL : array_element(n->kids[0]->sym->type);
    const fe_type *t1 = n->kids[1]->kind == N_STRING ? NULL : array_element(n->kids[1]->sym->type);
    ir_expr *x;
    if ((t0 && t0->kind != TY_BYTE) || (t1 && t1->kind != TY_BYTE) ||
        (n->op != PLANC_OP_EQ && n->op != PLANC_OP_NE && n->op != PLANC_OP_LT))
    {
        refuse(lw, n,
               "this relation between two arrays (only =, >< and < between BYTES "
               "are built)");
        return NULL;
    }
    x = new_expr(lw, IRX_TEXTREL, 4);
    x->a = array_argument(lw, n->kids[0]);
    x->b = array_argument(lw, n->kids[1]);
    if (!x->a || !x->b)
    {
        return NULL;
    }
    x->value = n->op == PLANC_OP_EQ ? IRC_EQ : n->op == PLANC_OP_NE ? IRC_NE : IRC_LT;
    x->is_bool = 1;
    return x;
}

/* The comparison of a planc_op relation operator. */
static ir_cmp relation_cmp(int op)
{
    ir_cmp cmp;

    switch (op)
    {
    case PLANC_OP_EQ:
        cmp = IRC_EQ;
        break;
    case PLANC_OP_NE:
        cmp = IRC_NE;
        break;
    case PLANC_OP_GT:
        cmp = IRC_GT;
        break;
    case PLANC_OP_LT:
        cmp = IRC_LT;
        break;
    case PLANC_OP_GE:
        cmp = IRC_GE;
        break;
    default:
        cmp = IRC_LE;
        break;
    }
    return cmp;
}

/* The end of relation: a narrow value against 0 is widened, both sides get one size, and the
 * sign of the compare is set. e holds the comparison already. */
static ir_expr *relation_finish(lowerer *lw, const fe_node *n, ir_expr *e, ir_expr *a, ir_expr *b)
{
    /*
     * A NARROW VALUE COMPARED WITH THE CONSTANT 0 IS WIDENED TO A WORD FIRST (ND-500)
     *
     * Rule: in "x rel 0" with x of one or two bytes, x is brought to four bytes and the
     *   word is tested; the constant 0 does not take the size of x as other constants do.
     * Why / evidence: PLANC-500 G. Probe tests/oracle/be RM09 lines 17 to 20:
     *   "b1 = 0" and "b1 < 0" (INTEGER1) are BY WCONV b1,W2; W TEST W2, "u1 > 0" and
     *   "u1 = 0" (a range from 0) are BY2 := u1; W TEST W2; BE05 line 71 "b1 >= 0". With
     *   another constant the compare is narrow (BE05 line 69, "b1 = -5": BY COMP2).
     * Limit: only with the 0 on the right ("0 < a" is W COMP2 0B,a, RM09 line 21), and not
     *   for an enumeration (not measured). The result of the compare is the same either
     *   way; this is about which instructions the ND-500 back end writes. Not for the
     *   ND-100, where PLANC-100 F is not measured for it.
     */
    if (a && b && lw->res->opt.data_layout != 100 && b->kind == IRX_CONST && b->value == 0 &&
        a->kind != IRX_CONST && a->size < 4 && !is_enum_node(n->kids[0]) &&
        !is_enum_node(n->kids[1]))
    {
        a = fit(lw, a, 4);
    }
    unify(lw, &a, &b);
    e->a = a;
    e->b = b;
    e->is_bool = 1;
    /* enumerations are compared without sign (CP 7.5), and so are narrow values that are
     * never negative - INTEGER RANGE from 0 up and BYTE (probe BE06: "u1 > u2" is
     * BY COMP2 u1,u2 and IF <<= GO). One such operand is enough: probe BE15 has
     * "u1 > b1" with an INTEGER1 b1 and "s1 < u1" with a range from -100, both compared
     * in a byte without sign. */
    e->no_sign = is_enum_node(n->kids[0]) || is_enum_node(n->kids[1]) ||
                 (a && b && a->size < 4 &&
                  ((a->nonneg && a->kind != IRX_CONST) || (b->nonneg && b->kind != IRX_CONST)));
    return e;
}

static ir_expr *relation(lowerer *lw, const fe_node *n)
{
    ir_expr *e = new_expr(lw, IRX_REL, bool_size(lw));
    ir_expr *a;
    ir_expr *b;
    if (set_type_of(n->kids[0]) || set_type_of(n->kids[1]))
    {
        return set_relation(lw, n); /* CP 9.2 lines 21, 22 */
    }
    /*
     * TWO RECORDS COMPARED WITH "=" (BUGS.md T8)
     *
     * Rule: the same loop over the bytes that compares two sets (IRX_SETREL, value 0),
     *   over the size of the record:
     *     W STZ i ; top: W2 := i ; BY1 := a(W2) ; BY3 := b(W2) ; BY1 COMP BY3 ;
     *     IF >< GO not-equal ; W LOOPI i,size-1,top
     * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch09/T0901 line 21,
     *   "IF p1 = p2 THEN" with records of 16 bytes: W STZ B.34B; W2 := B.34B; BY1 := p1(W2);
     *   BY3 := p2(W2); BY1 COMP BY3; IF >< GO; W LOOPI B.34B,17B; probe tests/oracle/be RQ01.
     * Limit: "=" and "><" between two records of the same size, the ND-500 layout, each in
     *   the module, the frame, behind a pointer data-element of the module, a record
     *   parameter, or an element of an array of the module or the frame (record_operand;
     *   probes RK02 to RK08). "<" ">" "<=" ">=" between records are ILLEGAL DATA TYPE in the
     *   real compiler (RK01). Others - a pointer of the frame, a record inside a record,
     *   a call in the address - stop by name.
     */
    if (lw->res->opt.data_layout != 100 && n->nkids == 2 && n->kids[0] && n->kids[1] &&
        n->kids[0]->type && n->kids[1]->type && n->kids[0]->type->kind == TY_RECORD &&
        n->kids[1]->type->kind == TY_RECORD)
    {
        return record_relation(lw, n);
    }
    /*
     * TWO BYTES COMPARED AS A WHOLE (BUGS.md T8)
     *
     * Rule: "p = q", "p < q", "p >< q" with p and q BYTES data-elements or texts are one
     *   node (ir.h, IRX_TEXTREL) the ND-500 back end writes with BY SCOPA.
     * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch08/T0809 and probe
     *   tests/oracle/be TR01 (the code is at val_textrel in src/planc/be-nd500/regs.inc).
     * Limit: the ND-500 layout; =, ><, < (the three measured); a BYTES of the module or
     *   of a routine, or a text. Every other relation of two arrays stops by name.
     */
    if (lw->res->opt.data_layout != 100 && n->nkids == 2 && is_array_node(n->kids[0]) &&
        is_array_node(n->kids[1]) && (n->kids[0]->kind != N_STRING || n->kids[1]->kind != N_STRING))
    {
        return text_relation(lw, n);
    }
    e->cmp = relation_cmp(n->op);
    /* an array pointer is compared by the first word of its descriptor, the address
     * (probe BE20: "ap = NIL" is W TEST ap) */
    a = desc_place(lw, n->kids[0]);
    b = desc_place(lw, n->kids[1]);
    a = a ? desc_word(lw, a, 0) : lower_expr(lw, n->kids[0]);
    b = b ? desc_word(lw, b, 0) : lower_expr(lw, n->kids[1]);
    if (a && b && (a->real || b->real))
    {
        /* two REALs compared: F COMP, the BOOLEAN is the relation (BUGS.md B3) */
        if (!a->real || !b->real)
        {
            refuse(lw, n, "REAL compared with a number that is not REAL");
            return NULL;
        }
        if (a->real != b->real)
        {
            /* a REAL beside a REAL8: the REAL is converted, a literal is a REAL8 constant
             * (probes RD62, RD64, RD71) */
            if (a->real == IR_REAL_D)
            {
                b = to_real8(lw, n->kids[1], b);
            }
            else
            {
                a = to_real8(lw, n->kids[0], a);
            }
        }
        /* two REAL literals are NOT folded into a truth value: F COMP2 const,const (RL28,
         * RL31); each side is folded as an expression if it has an operator */
        e->a = a;
        e->b = b;
        e->is_bool = 1;
        return e;
    }
    if (a && b)
    {
        ir_expr *k = fold_constants(lw, n, IRX_REL, e->cmp, a, b);
        if (k)
        {
            return k; /* between constants: see fold_constants */
        }
    }
    return relation_finish(lw, n, e, a, b);
}

/* A name as a place or as a constant. Returns NULL without a message if it is neither. */
static ir_expr *name_place(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n->sym;
    scalar s;
    fsym *f;
    ir_expr *e;
    int is_real = 0;

    if (!y || y->kind != SY_VAR)
    {
        return NULL;
    }
    if (lw->inl)
    {
        /* a formal parameter of the INLINE body being lowered that was given a data-element:
         * that data-element itself (lower_inline_call) */
        int k;
        for (k = 0; k < lw->inl->nformals; k++)
        {
            if (lw->inl->formal[k] == y && lw->inl->alias[k])
            {
                return name_place(lw, lw->inl->alias[k]);
            }
        }
    }
    if (real_type_here(lw, y->type))
    {
        /* a REAL or REAL8: only a plain data-element (below) */
        is_real = real_class_here(lw, y->type);
        memset(&s, 0, sizeof s);
        s.size = is_real == IR_REAL_D ? 8 : real_size(lw);
    }
    else if (!scalar_of(lw, y->type, &s))
    {
        return NULL;
    }
    f = find_fsym(lw, y);
    if (is_real && f &&
        ((f->kind != F_SLOT &&
          (f->kind != F_REF ||
           (lw->res->opt.data_layout == 100 && !(is_real == IR_REAL_D && !f->std_ref)))) ||
         f->dims.ndims))
    {
        return NULL; /* a REAL that is no slot of the frame, and no address of a STANDARD routine (RS30) */
    }
    if (f && f->kind == F_REF)
    {
        /* a parameter of a STANDARD routine: reached through the address in its slot
         * (CP 3.5: W1 := IND(B.24B)); on the ND-100 a REAL8 parameter of any routine too
         * (R8N06) */
        e = new_expr(lw, IRX_AT, s.size);
        e->a = new_local(lw, f->offset, 4);
        e->a->addr_slot = 1; /* ir.h: the slot is an address */
    }
    else if (f)
    {
        if (f->kind != F_SLOT || f->dims.ndims)
        {
            return NULL;
        }
        e = new_local(lw, f->offset, s.size);
    }
    else if (y->count == 1 && var_of(lw, y))
    {
        e = new_expr(lw, IRX_VAR, s.size);
        set_var(lw, e, y);
    }
    else
    {
        return NULL;
    }
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    if (is_real)
    {
        e->real = (uint8_t)is_real;
        note_real(lw, e->real);
    }
    return e;
}

/* Is this the type of a pointer to an array of one dimension with scalar elements? */
static int is_array_pointer(const lowerer *lw, const fe_type *t)
{
    scalar s;
    return t && t->kind == TY_POINTER && t->base && t->base->kind == TY_ARRAY &&
           array_dims(t->base) == 1 && scalar_of(lw, t->base->base, &s);
}

/* The descriptor that an array pointer data-element IS (CP 7.4): `n` is its name. In the
 * data of the module, or in a frame as a local or a parameter. NULL without a message if n
 * is something else. */
static ir_expr *desc_place(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n && n->kind == N_NAME ? n->sym : NULL;
    fsym *f;
    ir_expr *e;
    if (!y || y->kind != SY_VAR || !is_array_pointer(lw, y->type))
    {
        return NULL;
    }
    f = find_fsym(lw, y);
    e = new_expr(lw, IRX_DESC, 4);
    if (f)
    {
        if (f->dims.ndims)
        {
            return NULL;
        }
        e->value = (int32_t)f->offset;
    }
    else if (y->count == 1 && var_of(lw, y))
    {
        set_var(lw, e, y);
    }
    else
    {
        return NULL;
    }
    return e;
}

/* The bytes of one word of an array descriptor on the target: a third of the descriptor
 * (target_layout frame_desc). 4 on the ND-500 (12 bytes, CP 1.5, probe BE20); 2 on the
 * ND-100, where PLANC-100 F makes the descriptor three one-word words (layout.inc, DA3 for
 * a parameter, LY2 for a pointer; SW03: "ADDR ia =: ap" is SAA 4 ; COPY SA DD ; SAA 1 ;
 * LDT * ia ; STF I ap - address for index 0, lowest, highest index, one word each). */
static int desc_word_bytes(const lowerer *lw)
{
    return (int)fe_layout(lw->res->opt.data_layout)->frame_desc / 3;
}

/* One of the three words of a descriptor as a place: 0 the address for index 0, 1 the
 * lowest index, 2 the highest (CP 1.5), each desc_word_bytes long on the target. */
static ir_expr *desc_word(lowerer *lw, const ir_expr *desc, int k)
{
    ir_expr *e;
    int wb = desc_word_bytes(lw);
    if (desc->var)
    {
        e = new_expr(lw, IRX_VAR, wb);
        e->var = desc->var;
        e->value = desc->value + (wb * k);
    }
    else
    {
        e = new_local(lw, (uint32_t)(desc->value + (wb * k)), wb);
    }
    return e;
}

/* The same word, the way PLANC-500 G reaches a word of the descriptor of an array pointer
 * that lies in the data of the module when it stores a bound or reads MININDEX /
 * MAXINDEX: through R, like a component of a record of the module (ir.h, shape 1 -
 * probe BE20: R := address of ap; W1 =: R.0B; W SET1 R.4B; W MOVE 5B,R.8B; and
 * R := address of ap; W2 := R.4B). A descriptor in a frame is a word of the frame. */
static ir_expr *desc_word_r(lowerer *lw, const ir_expr *desc, int k)
{
    ir_expr *e = desc_word(lw, desc, k);
    if (desc->var)
    {
        e->shape = 1;
    }
    return e;
}

/* "IND(pointer)" where the pointer is an array pointer data-element: gives its
 * descriptor, or NULL without a message. */
static ir_expr *ind_desc(lowerer *lw, const fe_node *n)
{
    if (n && n->kind == N_CALL && n->sym && n->sym->std && strcmp(n->sym->key, "IND") == 0 &&
        n->nkids == 1)
    {
        return desc_place(lw, n->kids[0]);
    }
    return NULL;
}

/* IND(array-pointer) ( index ): the element is reached through the first word of the
 * pointer's descriptor. NULL when it is refused. The element has the size of an ELEMENT of
 * its type (elem_scalar_of): a BYTE of BYTES is one byte on the ND-100 too, where a BYTE
 * data-element is a word (tests/oracle100 SW03: IND(bq)(1) is SAX 1 ; LDT I bq ; LBYT). */
static ir_expr *ind_elem(lowerer *lw, const fe_node *n, const fe_node *arr, ir_expr *base)
{
    scalar s;
    ir_expr *index;
    ir_expr *e;
    int nidx = (int)n->nkids - 1;

    if (nidx != 1 || !n->kids[1] || n->kids[1]->kind == N_RANGE ||
        !elem_scalar_of(lw, arr->type->base, &s))
    {
        refuse(lw, n, "this kind of array or this number of indexes");
        return NULL;
    }
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!index)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_ELEM, s.size);
    e->a = base;
    e->b = index;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/* 1 if one index of an element of a REAL ARRAY ARRAY parameter on the ND-100 has a form that
 * was measured (desc_array_index): a constant 0 to 3, or a 16-bit INTEGER of the module, here
 * widened to four bytes (tests/oracle100 RQ10, RQ13, RQ15), or a 16-bit INTEGER local (RQ18).
 * Also: as the second index a constant 4 or 5 (RQ20: v(1,4) is LDA ,B -167 ; AAA 4, v(2,5) SHA
 * 1 ; AAA 5); as either index a 16-bit INTEGER of the module plus or minus a constant (RQ22:
 * v(n + 1,2) is LDA I n ; AAA 1 ; MPY ,B -167 ; AAA 2, v(1,n - 1) is LDA ,B -167 ; STA ,B t ;
 * LDA I n ; AAA -1 ; ADD ,B t). `second`: 1 for the second index. */
static int real2_index_ok_100(const ir_expr *x, int second)
{
    const ir_expr *y;
    if (x == NULL)
    {
        return 0;
    }
    if (x->kind == IRX_CONST)
    {
        return x->value >= 0 && x->value <= (second ? 5 : 3);
    }
    y = x->kind == IRX_WIDEN ? x->a : x;
    if (y != NULL && (y->kind == IRX_ADD || y->kind == IRX_SUB) && y->a != NULL &&
        y->b != NULL && y->b->kind == IRX_CONST)
    {
        const ir_expr *v = y->a->kind == IRX_WIDEN ? y->a->a : y->a;
        return v != NULL && v->kind == IRX_VAR && v->size == 2 && v->var != NULL &&
               !v->var->is_array && !v->var->is_record && !v->var->external && v->value == 0;
    }
    if (x->kind == IRX_WIDEN && x->a != NULL && x->a->kind == IRX_LOCAL)
    {
        /* a 16-bit INTEGER local of the routine: v(a,b) is LDA ,B -167 ; MPY ,B a ;
         * ADD ,B b (tests/oracle100 RQ18 537-541) */
        return x->a->size == 2 && !x->a->addr_slot && !x->a->in_record && !x->a->shape;
    }
    return x->kind == IRX_WIDEN && x->a != NULL && x->a->kind == IRX_VAR && x->a->size == 2 &&
           x->a->var != NULL && !x->a->var->is_array && !x->a->var->is_record &&
           !x->a->var->external && x->a->value == 0;
}

/* The index of an element of an array parameter: base and index are the outputs. 0, or -1
 * when the second index is not an expression or is refused. */
static int desc_array_index(lowerer *lw, const fe_node *n, const fsym *f, ir_expr **base_out,
                            ir_expr **index_out)
{
    ir_expr *base;
    ir_expr *index;

    /* an array parameter: the first word of its descriptor is the address the array
     * would have for index 0, so the index is used as it is (CP 3.4) */
    base = new_expr(lw, IRX_DESC, 4);
    base->value = (int32_t)f->offset;
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (f->desc2)
    {
        /* a BYTES ARRAY parameter, one byte: the length of a row (the fourth word of
         * the descriptor) times the first index, plus the second (probe RW06); an
         * element of an INTEGER ARRAY ARRAY parameter the same (probe AQ01: W2 := B.40B;
         * W2 * 1B; W2 + 2B; W3 := IND(B.24B)(W2)) */
        ir_expr *second = fit(lw, lower_expr(lw, n->kids[2]), 4);
        if (!index || !second)
        {
            return -1;
        }
        if (lw->res->opt.data_layout == 100)
        {
            /* the ND-100: the length of a row is the fourth word of the six, one word, and
             * the index is worked out in 16 bits - v(i,j) is LDA ,B -167 ; MPY I i ; ADD I j
             * (tests/oracle100 RQ10, the descriptor at -172). Measured index forms: a 16-bit
             * INTEGER of the module (RQ10, RQ13) or a constant 0 to 3 (v(1,2): LDA ,B -167 ;
             * AAA 2; v(2,3): SHA 1 ; AAA 3; v(3,1): MPY * 3 ; AAA 1, RQ13; v(0,j): MPY * 0 ;
             * ADD I j, v(i,0): no add, RQ15). Any other index is refused. */
            if (!real2_index_ok_100(index, 0) || !real2_index_ok_100(second, 1))
            {
                refuse(lw, n, "this index of an array parameter of two dimensions on the ND-100 "
                              "(not measured, BUGS.md nd100 D45)");
                return -1;
            }
            index = binary(lw, n, IRX_MUL, fit(lw, new_local(lw, f->offset + 6u, 2), 4), index);
        }
        else
        {
            index = binary(lw, n, IRX_MUL, new_local(lw, f->offset + 12u, 4), index);
            index->shape = 1; /* ir.h, IRX_MUL */
        }
        index = binary(lw, n, IRX_ADD, index, second);
    }
    *base_out = base;
    *index_out = index;
    return 0;
}

/* The index of an element of a module or local array: first * (length of the second
 * dimension) + second, folded where both are constants. origin_out gets the number to
 * take off the base address. */
static ir_expr *dims_index(lowerer *lw, const fe_node *n, const bounds *dims, int nidx,
                           int32_t *origin_out)
{
    ir_expr *index = NULL;
    int32_t origin = 0;
    int k;

    for (k = 0; k < nidx; k++)
    {
        ir_expr *ix = fit(lw, lower_expr(lw, n->kids[k + 1]), 4);
        int32_t len = dims->hi[k] - dims->lo[k] + 1;
        if (ix && ix->real == IR_REAL_F && nidx == 1 && lw->res->opt.data_layout != 100 &&
            n->kids[0] && n->kids[0]->sym && var_of(lw, n->kids[0]->sym) &&
            !find_fsym(lw, n->kids[0]->sym) && n->kids[1]->kind == N_NAME && n->kids[1]->sym &&
            var_of(lw, n->kids[1]->sym) && !find_fsym(lw, n->kids[1]->sym))
        {
            /*
             * A REAL AS THE INDEX OF AN ARRAY OF THE MODULE
             *
             * Rule: the REAL is cut to a word as "x CONVERT INTEGER" does (IRX_RTOI, the
             *   fraction dropped) and that word is the index. `shape` 1 marks it for the
             *   host, which refuses it by name (ir.h, IRX_RTOI).
             * Evidence: PLANC-500 G, tests/oracle dcl K4P323 line 14, "ma(x) =: n" with
             *   ma(1:3) an INTEGER ARRAY and x a REAL of the module: F WCONV x,W1;
             *   W MOVE ma(W1),n, 0 diagnostics. RM ND-60.117.5 p.100 names integer and
             *   enumeration index values only (docs/real-compiler-faults.md).
             * Limit: one dimension, an array of the module, the index a plain REAL of the
             *   module; any other REAL index reaches the refusal "a REAL in this place".
             */
            ir_expr *c = new_expr(lw, IRX_RTOI, 4);
            c->a = ix;
            c->shape = 1;
            ix = c;
        }
        if (k == 0)
        {
            index = ix;
            origin = dims->lo[0];
        }
        else if (lw->res->opt.data_layout != 100 && index->kind == IRX_CONST &&
                 ix->kind == IRX_CONST)
        {
            /*
             * TWO CONSTANT INDEXES ARE ONE CONSTANT
             *
             * Rule: when both indexes of a two-dimensional array are constants, the
             *   index of the element is worked out here: first * length + second.
             * Why: PLANC-500 G loads that one constant (it works every part between
             *   constants out when it compiles, fold_constants); ours multiplied and
             *   added in the program.
             * Evidence: tests/oracle/be BE10 lines 44 and 45, "7 =: m(1,2)" with
             *   m(0:2,0:3): W2 := 6B; W MOVE 7B,m(W2) - and BE15 lines 34 to 36,
             *   grid(1:2,0:2): W2 := 7B for grid(2,1), W3 := 5B for grid(1,2).
             * Limit: ND-500 layout and the host only (PLANC-100 F was not asked).
             *   One constant index beside one that is no constant is not measured
             *   and stays an operation in the program.
             */
            index = new_const(
                lw, (int32_t)(((uint32_t)index->value * (uint32_t)len) + (uint32_t)ix->value));
            origin = (origin * len) + dims->lo[k];
        }
        else if (lw->res->opt.data_layout != 100 && index->kind == IRX_CONST)
        {
            /*
             * A CONSTANT FIRST INDEX IS MULTIPLIED WHEN THE PROGRAM IS COMPILED
             *
             * Rule: for m(1,j) the part "first * length" is one constant, loaded
             *   before the second index is added: W1 := 4; W1 + j.
             * Evidence: tests/oracle/be MX01 line 18 (m(1,j), m(0:2,0:3)) and MX02
             *   line 16 (the same in a routine); BUGS.md C11.
             */
            index = new_const(lw, (int32_t)((uint32_t)index->value * (uint32_t)len));
            index = binary(lw, n, IRX_ADD, index, ix);
            origin = (origin * len) + dims->lo[k];
        }
        else
        {
            index = binary(lw, n, IRX_MUL, index, new_const(lw, len));
            index = binary(lw, n, IRX_ADD, index, ix);
            origin = (origin * len) + dims->lo[k];
        }
    }

    *origin_out = origin;
    return index;
}

/* The base operand of a module or local array: the address for index (0,0) taken from the
 * lowest indexes. */
static ir_expr *array_base(lowerer *lw, const fe_sym *y, const fsym *f, uint8_t size,
                           int32_t origin)
{
    ir_expr *base;

    if (f && f->kind == F_PTR)
    {
        /* THE ND-100, an array declared in a routine: the word of the frame holds the
         * address for index 0 of the whole, so the index is used as it is and the
         * lowest index is not taken off here (ir.h, ir_local_array) */
        base = new_expr(lw, IRX_DESC, 4);
        base->value = (int32_t)f->offset;
    }
    else if (f)
    {
        base = new_local(lw, f->offset, size);
    }
    else
    {
        base = new_expr(lw, IRX_VAR, size);
        set_var(lw, base, y);
    }
    if (!(f && f->kind == F_PTR))
    {
        base->value -= origin * (int32_t)size;
    }

    return base;
}

/*
 * "t(2) (3)" - AN INDEX ON ONE ROW OF AN ARRAY OF ARRAYS (ir.h, IRX_ROW_DESC)
 *
 * Rule: the row t(2) is a part of the array as for "i IN m(1)" (in_array_row): the
 *   element (row, 0) reached with the index row * length of a row, the bounds those of the
 *   second dimension. Its descriptor is built in the frame and the element is read through
 *   the descriptor's first word with the index as it is written.
 * Evidence: PLANC-500 G, tests/oracle exp QF10 (t(1:3,1:4) of the module, line 9):
 *   W MOVE 4B,B.34B; W MOVE 1B,B.30B; W3 := 10B; W2 LADDR t-24B(W3); W2 =: B.24B;
 *   W1 := 3B; W4 := IND(B.24B)(W1). RM ND-60.117.5 names an array of arrays whose rows are
 *   arrays; t(2,3) is the same element (QF10 prints 23 for t(2) (3) after 23 =: t(2,3)).
 * Limit: the ND-500, an array of words of the module (no REAL), a constant row, one index
 *   on the row: the rest was not measured and is refused by name.
 */
static ir_expr *row_index_place(lowerer *lw, const fe_node *n, const fe_node *arr)
{
    const fe_sym *y = arr->kids[0]->sym;
    bounds *dims;
    scalar s;
    int32_t row;
    int32_t len;
    ir_expr *base;
    ir_expr *el;
    ir_expr *sub;
    ir_expr *rd;
    ir_expr *index;
    ir_expr *e;

    if (lw->res->opt.data_layout == 100 || n->nkids != 2 || !n->kids[1] ||
        n->kids[1]->kind == N_RANGE || find_fsym(lw, y) || !var_of(lw, y) ||
        !elem_scalar_or_real(lw, array_element(y->type), &s) || s.size != 4 || s.is_real ||
        !const_int(arr->kids[1], &row))
    {
        refuse(lw, n, "an index on this kind of row of an array of arrays (not measured)");
        return NULL;
    }
    dims = module_dims(lw, y);
    if (!dims || dims->ndims != 2 || row < dims->lo[0] || row > dims->hi[0])
    {
        refuse(lw, n, "an index on this kind of row of an array of arrays (not measured)");
        return NULL;
    }
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!index)
    {
        return NULL;
    }
    len = dims->hi[1] - dims->lo[1] + 1;
    base = new_expr(lw, IRX_VAR, 4);
    set_var(lw, base, y);
    /* the address for the element (0, 0) of the whole array */
    base->value -= ((dims->lo[0] * len) + dims->lo[1]) * 4;
    el = new_expr(lw, IRX_ELEM, 4);
    el->a = base;
    el->b = new_const(lw, (int32_t)((uint32_t)row * (uint32_t)len));
    el->nonneg = 1;
    sub = new_expr(lw, IRX_SUB_ARR, 4);
    sub->a = el;
    sub->b = new_const(lw, dims->lo[1]);
    sub->c = new_const(lw, dims->hi[1]);
    rd = new_expr(lw, IRX_ROW_DESC, 4);
    rd->a = sub;
    e = new_expr(lw, IRX_ELEM, 4);
    e->a = rd;
    e->b = index;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/* An element of an array: name ( index { , index } ). Arrays of the scalar types with one
 * or two dimensions; module-level, local, or an array parameter (one dimension). Also
 * IND(array-pointer) ( index ) - the element is reached through the first word of the
 * pointer's descriptor, like an array parameter's (CP 7.4 lines 22, 23). */
static ir_expr *index_place(lowerer *lw, const fe_node *n)
{
    const fe_node *arr = n->nkids ? n->kids[0] : NULL;
    const fe_sym *y = arr && arr->kind == N_NAME ? arr->sym : NULL;
    const fe_type *et;
    scalar s;
    fsym *f;
    bounds *dims = NULL;
    ir_expr *e;
    ir_expr *base;
    ir_expr *index = NULL;
    int32_t origin = 0;
    int nidx = (int)n->nkids - 1;
    int k;

    if (arr && (packed_is_bit_array(arr->type) || packed_is_bit_row2(arr->type))) /* packed.inc */
    {
        return packed_bit_elem(lw, n);
    }
    if (arr && arr->kind == N_FIELD)
    {
        return field_elem_place(lw, n); /* an array inside a record */
    }
    if (arr && arr->kind == N_INDEX && arr->nkids == 2 && arr->kids[0] &&
        arr->kids[0]->kind == N_NAME && is_array_node(arr->kids[0]) &&
        array_dims(arr->kids[0]->sym->type) == 2)
    {
        return row_index_place(lw, n, arr);
    }
    base = ind_desc(lw, arr);
    if (base)
    {
        return ind_elem(lw, n, arr, base);
    }
    if (!y || y->kind != SY_VAR || !y->type || y->type->kind != TY_ARRAY)
    {
        refuse(lw, n, "an index on this kind of data-element");
        return NULL;
    }
    et = array_element(y->type);
    if (lw->res->opt.data_layout == 100 && real_type_here(lw, et))
    {
        /* the ND-100 REAL ARRAY of the module: an element is three words (RH03). An array in a
         * routine (RQ04, RQ06) and with two dimensions (RQ03, RQ08) are built too. An element
         * of a REAL8 ARRAY is four words (tests/oracle100 R8N07: w(1) is LDA (w) ; AAA 4). */
        memset(&s, 0, sizeof s);
        s.is_real = (uint8_t)real_class_here(lw, et);
        s.size = s.is_real == IR_REAL_D ? 8 : real_size(lw);
    }
    else if (fe_int1_packed_bytes(fe_layout(lw->res->opt.data_layout), y->type))
    {
        /* an INTEGER1 ARRAY PACKED on the ND-100: an element is a byte of BYTES and is read
         * without its sign - SAX i ; LDT * ; LBYT gives 0 to 255, -2 stored reads back as
         * 254 (tests/oracle100 PKN3; BUGS.md A20, the real compiler's read on the ND) */
        memset(&s, 0, sizeof s);
        s.size = 1;
        s.nonneg = 1;
    }
    else if (!elem_scalar_or_real(lw, et, &s))
    {
        s.size = 0;
    }
    if (s.size == 0 || array_dims(y->type) != nidx || nidx > MAX_DIMS)
    {
        refuse(lw, n, "this kind of array or this number of indexes");
        return NULL;
    }
    for (k = 1; k <= nidx; k++)
    {
        if (!n->kids[k] || n->kids[k]->kind == N_RANGE)
        {
            refuse(lw, n, "a part of an array (lo:hi)");
            return NULL;
        }
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC)
    {
        if (desc_array_index(lw, n, f, &base, &index))
        {
            return NULL;
        }
    }
    else
    {
        if (f)
        {
            dims = &f->dims;
        }
        else if (var_of(lw, y))
        {
            dims = module_dims(lw, y);
        }
        if (!dims || dims->ndims != nidx)
        {
            refuse(lw, n, "an array whose bounds are not known here");
            return NULL;
        }
        /* index = first * (length of the second dimension) + second, and the address in
         * the operand is the one for index (0,0) (CP 7.1) */
        index = dims_index(lw, n, dims, nidx, &origin);
        base = array_base(lw, y, f, s.size, origin);
    }
    e = new_expr(lw, IRX_ELEM, s.size);
    e->a = base;
    e->b = index;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    if (s.is_real)
    {
        e->real = s.is_real;
        note_real(lw, e->real);
    }
    return e;
}

/* Where a record lies that is named by "name" or by "record . component" (a record inside
 * a record): in the module's data (*var) or in a frame, `*off` bytes in. Returns 0 if it
 * is something else. */
static int record_base(lowerer *lw, const fe_node *n, ir_var **var, uint32_t *off)
{
    fsym *f;
    if (!n)
    {
        return 0;
    }
    if (n->kind == N_FIELD)
    {
        const fe_sym *fld = n->sym;
        if (!fld || !fld->placed || fld->count != 1 || !fld->type || fld->type->kind != TY_RECORD ||
            !n->nkids || !record_base(lw, n->kids[0], var, off))
        {
            return 0;
        }
        *off += fld->offset;
        return 1;
    }
    if (n->kind != N_NAME || !n->sym || n->sym->kind != SY_VAR || !n->sym->type ||
        n->sym->type->kind != TY_RECORD)
    {
        return 0;
    }
    f = find_fsym(lw, n->sym);
    if (f && f->kind == F_SLOT && !f->dims.ndims)
    {
        *var = NULL;
        *off = f->offset;
        return 1;
    }
    /* (an IMPORTED record has no place of its own in this module and is a record all
     * the same: "origin =: dots(i)" with origin imported is BY BMOVE ORIGIN,W2.0B,10B
     * with the outside name as the operand - PLANC-500 G on the tutorial program
     * tests/tutorial/ch14/T1402 line 23, tests/oracle/be RI01; BUGS.md T10) */
    if (!f && n->sym->count == 1 && var_of(lw, n->sym) &&
        (n->sym->placed || var_of(lw, n->sym)->external))
    {
        *var = var_of(lw, n->sym);
        *off = 0;
        return 1;
    }
    return 0;
}

/* Where a record lies: at a place that is known when the program is built - in the
 * module's data (`var`) or in the frame (`var` NULL), `off` bytes in - or `off` bytes after
 * an address that is only known when the program runs (`addr`, a 4-byte value). */
typedef struct
{
    ir_var *var;
    ir_expr *addr;
    uint32_t off;
    int comp; /* ND-500 layout only: the record is a COMPONENT of another record
                           ("outer . inner") - `off` then ends with its offset inside
                           that record. See record_through. */
} recloc;

static int is_ind_call(const fe_node *n)
{
    return n && n->kind == N_CALL && n->sym && n->sym->std && strcmp(n->sym->key, "IND") == 0 &&
           n->nkids == 1;
}

static void record_through(lowerer *lw, recloc *loc);
static ir_expr *record_block(lowerer *lw, const recloc *loc);

/*
 * THE INDEX OF AN ELEMENT OF AN ARRAY OF RECORDS WITH TWO DIMENSIONS, ON THE ND-100
 *
 * Rule: first * length of the second dimension + second, worked out in 16 bits (one word)
 *   and widened after; a constant first index is multiplied when the program is compiled,
 *   two constants are one constant.
 * Evidence: PLANC-100 F, tests/oracle100 LRA5 with ra(1:2,1:3) and ga(1:2,0:3), records of
 *   two words: "ra(i,j)" is LDA ,B i ; MPY (a word with 3) ; ADD ,B j ; SHA 1, "ga(i,j)"
 *   LDA ,B i ; SHA 2 ; ADD ,B j ; SHA 1, "ra(1,j)" SAA 3 ; ADD ,B j ; SHA 1; LRA3, both
 *   constant: "ra(2,3).cb" is AAX 22.
 * Limit: INTEGER indexes (one word); an index of another size is refused.
 */
static ir_expr *record_index2_100(lowerer *lw, const fe_node *n, const bounds *dims,
                                  int32_t *origin_out)
{
    ir_expr *first = lower_expr(lw, n->kids[1]);
    ir_expr *second = lower_expr(lw, n->kids[2]);
    int32_t len = dims->hi[1] - dims->lo[1] + 1;
    ir_expr *index;

    if (!first || !second || (first->kind != IRX_CONST && first->size != 2) ||
        (second->kind != IRX_CONST && second->size != 2))
    {
        return NULL;
    }
    *origin_out = (dims->lo[0] * len) + dims->lo[1];
    if (first->kind == IRX_CONST && second->kind == IRX_CONST)
    {
        return new_const(lw, (int32_t)(int16_t)(uint16_t)(((uint32_t)first->value * (uint32_t)len) +
                                                          (uint32_t)second->value));
    }
    if (first->kind == IRX_CONST)
    {
        first = new_const(lw, (int32_t)(int16_t)(uint16_t)((uint32_t)first->value * (uint32_t)len));
        first->size = 2;
    }
    else
    {
        /* the length is ONE word of the list for each array, shared by all its uses, like a
         * named constant (tests/oracle100 LRA7: ra(1:2,1:3) and rb(0:1,1:3) in one routine,
         * each element "MPY" of its own word with 3 - ra's six uses one word, rb's another).
         * The array's name is the key, inside one routine: two routines with an array of
         * one name and one length each have their own word (tests/oracle100 LRA8). */
        ir_expr *c = new_const(lw, len);
        c->size = 2;
        c->cname = n->kids[0]->sym->name; /* ir.h: only the ND-100 back end reads it */
        first = binary(lw, n, IRX_MUL, first, c);
    }
    if (second->kind == IRX_CONST)
    {
        second->size = 2;
    }
    index = binary(lw, n, IRX_ADD, first, second);
    return fit(lw, index, 4);
}

/* record_where for an element of an array of records: name ( index ). 0 without a message if
 * it is not one that is built. */
static int record_elem_where(lowerer *lw, const fe_node *n, recloc *loc)
{
    fsym *f;

    /* an element of an array of records: name ( index { , index } ). Its address is the
     * address the array would have for index 0 plus index * size of the record; the real
     * compiler multiplies the index and takes the address with a byte instruction, so
     * that the index is not scaled again (CP 7.2 lines 31 and 36: W2 * 40B,
     * BY4 LADDR ra(W2)). Arrays of the module and of the frame with one or two dimensions
     * (two: the index is first * length of the second dimension + second, as for an
     * array of words, dims_index - PLANC-500 G tests/oracle/be RAR1: "ra(2,3).cb" with
     * ra(1:2,1:3) of 8-byte records is W2 := 110B; BY RLADDR B.-4B(W2); PLANC-100 F
     * tests/oracle100 LRA3: LDX ,B -170 ; AAX 22 ; STA ,X 1), and an array parameter of
     * one dimension (its descriptor holds the address for index 0 - PLANC-500 G
     * tests/oracle/be RAR2: W2 := 20B; BY RLADDR IND(B.24B)(W2); PLANC-100 F LRA4). */
    const fe_node *arr = n->nkids >= 2 ? n->kids[0] : NULL;
    const fe_sym *y = arr && arr->kind == N_NAME ? arr->sym : NULL;
    const bounds *dims = NULL;
    uint32_t rs = n->type->rec_size;
    int nidx = (int)n->nkids - 1;
    int32_t origin = 0;
    int k;
    ir_expr *base;
    ir_expr *index;
    ir_expr *el;
    if (!y || y->kind != SY_VAR || !y->type || y->type->kind != TY_ARRAY || nidx < 1 ||
        nidx > 2 || array_dims(y->type) != nidx || !rs)
    {
        return 0;
    }
    for (k = 1; k <= nidx; k++)
    {
        if (!n->kids[k] || n->kids[k]->kind == N_RANGE)
        {
            return 0;
        }
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC)
    {
        if (nidx != 1 || f->desc2 || f->one_word ||
            desc_array_index(lw, n, f, &base, &index) || !index)
        {
            return 0;
        }
    }
    else
    {
        if (f && f->kind != F_SLOT && !(f->kind == F_PTR && lw->res->opt.data_layout == 100))
        {
            return 0;
        }
        if (f)
        {
            dims = &f->dims;
        }
        else if (var_of(lw, y))
        {
            dims = module_dims(lw, y);
        }
        if (!dims || dims->ndims != nidx)
        {
            return 0;
        }
        if (nidx == 2 && lw->res->opt.data_layout == 100)
        {
            index = record_index2_100(lw, n, dims, &origin);
        }
        else
        {
            index = dims_index(lw, n, dims, nidx, &origin);
        }
        if (!index)
        {
            return 0;
        }
        if (f && f->kind == F_PTR)
        {
            /* THE ND-100, an array of records declared in a routine (E7): the word of the
             * frame holds the address for index 0, so the lowest index is not taken off
             * here (the same as an array of words, field_elem_place and the element
             * code) */
            base = new_expr(lw, IRX_DESC, 4);
            base->value = (int32_t)f->offset;
        }
        else if (f)
        {
            base = new_local(lw, f->offset, 1);
        }
        else
        {
            base = new_expr(lw, IRX_VAR, 1);
            set_var(lw, base, y);
        }
        if (!(f && f->kind == F_PTR))
        {
            base->value -= origin * (int32_t)rs;
        }
    }
    /* A constant index is multiplied when the program is compiled, like every
     * arithmetic between constants in PLANC-500 G (fold_constants): "ra(2).c" with a
     * record of 32 bytes is W3 := 100B; BY RLADDR ra(W3) (probe tests/oracle/gen
     * GEN22 line 32; tests/oracle/be RC01 line 23). Not for the ND-100 layout: not
     * measured on PLANC-100 F. */
    if (index->kind == IRX_CONST && lw->res->opt.data_layout != 100)
    {
        index = new_const(lw, (int32_t)((uint32_t)index->value * rs));
    }
    else
    {
        index = binary(lw, n, IRX_MUL, index, new_const(lw, (int32_t)rs));
    }
    el = new_expr(lw, IRX_ELEM, 1);
    el->a = base;
    el->b = index;
    loc->addr = new_expr(lw, IRX_ADDR, 4);
    loc->addr->a = el;
    return 1;
}

/* Finds the record that `n` names. Beside the data-elements of record_base these are
 * records reached through an address:
 *     a record parameter        the word in its slot (CP 3.4 line 18: R := B.24B:S)
 *     @ with a record in-value  the word in the value slot (CP 3.4 line 24)
 *     IND(pointer), and a pointer written before ". component" (CP 7.2)
 *     a call of a routine with a record out-value: the address comes back in W1 (CP 3.5
 *                               line 38)
 *     a record component of any of these (probe BE27: tp.inner)
 * Returns 0 without a message if n is none of them. */
static int record_where(lowerer *lw, const fe_node *n, recloc *loc)
{
    fsym *f;
    memset(loc, 0, sizeof *loc);
    if (!n || !n->type)
    {
        return 0;
    }
    if (n->type->kind == TY_POINTER)
    {
        if (!n->type->base || n->type->base->kind != TY_RECORD)
        {
            return 0;
        }
        loc->addr = fit(lw, lower_expr(lw, n), 4);
        return loc->addr != NULL;
    }
    if (n->type->kind != TY_RECORD)
    {
        return 0;
    }
    /* (a record inside a record, ND-500 layout: one level at a time, case N_FIELD below) */
    if (!(n->kind == N_FIELD && lw->res->opt.data_layout != 100) &&
        record_base(lw, n, &loc->var, &loc->off))
    {
        return 1;
    }
    loc->var = NULL;
    loc->off = 0;
    switch (n->kind)
    {
    case N_NAME:
        f = n->sym && n->sym->kind == SY_VAR ? find_fsym(lw, n->sym) : NULL;
        if (!f || f->kind != F_REF)
        {
            return 0;
        }
        loc->addr = new_local(lw, f->offset, 4);
        loc->addr->addr_slot = 1; /* ir.h: the slot is an address */
        return 1;
    case N_INVALUE:
        if (!lw->cx || !lw->cx->info->sig.in_rec)
        {
            return 0;
        }
        loc->addr = new_local(lw, (uint32_t)lw->cx->info->sig.value_slot, 4);
        loc->addr->addr_slot = 1; /* ir.h: the slot is an address */
        return 1;
    case N_FIELD:
        if (!n->sym || !n->sym->placed || n->sym->count != 1 || !n->nkids ||
            !record_where(lw, n->kids[0], loc))
        {
            return 0;
        }
        if (lw->res->opt.data_layout != 100)
        {
            if (loc->comp)
            {
                record_through(lw, loc); /* a record inside a record inside a record */
            }
            loc->comp = 1;
        }
        loc->off += n->sym->offset;
        return 1;
    case N_CALL:
        if (is_ind_call(n))
        {
            loc->addr = fit(lw, lower_expr(lw, n->kids[0]), 4);
        }
        else if (n->sym && n->sym->std)
        {
            return 0;
        }
        else
        {
            loc->addr = lower_expr(lw, n);
        }
        return loc->addr != NULL;
    case N_INDEX:
        return record_elem_where(lw, n, loc);
    default:
        return 0;
    }
}

/* The element of an array in a record that is reached through an address. */
static ir_expr *elem_through_address(lowerer *lw, const fe_node *n, recloc loc, scalar s,
                                     ir_expr *index, int32_t at)
{
    ir_expr *e;
    ir_expr *base;

    if (loc.addr && lw->res->opt.data_layout == 100 && loc.off == 0)
    {
        /* ND-100: the element is said as an element of an array whose base is the place of
         * index 0 as a component of the record at the address (an IRX_AT with shape 1, the
         * same array the ND-500 gets in `c`). PLANC-100 F reaches the element from the
         * record address with LDX / AAX, as for a record of the module (tests/oracle100
         * DRD3); the back end (emit100_data.inc, elem_of) knows the address kinds it has
         * measured and refuses the others by name. */
        base = new_expr(lw, IRX_AT, 1);
        base->a = loc.addr;
        base->value = at;
        base->shape = 1;
        e = new_expr(lw, IRX_ELEM, s.size);
        e->a = base;
        e->b = index;
        e->nonneg = s.nonneg;
        e->is_bool = s.is_bool;
        return e;
    }
    /* address of the record + where the array starts + index * element size, worked
     * out where the element is used; the element lies at that address */
    ir_expr *addr = loc.addr;
    ir_expr *index0 = index; /* the index as written, not scaled */
    if (s.size > 1)
    {
        index = binary(lw, n, IRX_MUL, index, new_const(lw, s.size));
    }
    if (at)
    {
        addr = binary(lw, n, IRX_ADD, addr, new_const(lw, at));
    }
    addr = binary(lw, n, IRX_ADD, addr, index);
    if (!addr)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_AT, s.size);
    e->a = addr;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    if (lw->res->opt.data_layout != 100)
    {
        /* ir.h, ir_expr.shape 3 on IRX_AT: the same storage said a second way, for
         * the ND-500 back end - an element of the array that is a component of the
         * record at loc.addr. PLANC-500 G takes the address of the array into a word
         * of the frame and indexes through it (probes tests/oracle/be BE35 lines 19
         * to 24, RC01 lines 50, 51 and 55). Every other reader takes `a`. */
        ir_expr *arr = new_expr(lw, IRX_AT, s.size);
        ir_expr *el = new_expr(lw, IRX_ELEM, s.size);
        arr->a = loc.addr;
        arr->value = at;
        arr->shape = 1;
        el->a = arr;
        el->b = index0;
        el->nonneg = s.nonneg;
        el->is_bool = s.is_bool;
        e->c = el;
        e->shape = 3;
    }
    return e;
}

/* The array of IRX_ELEM for an array in a record of the module or of the frame. */
static ir_expr *elem_base_in_record(lowerer *lw, const fe_node *fn, recloc loc, scalar s,
                                    int32_t at)
{
    ir_expr *base;

    if (loc.var)
    {
        base = new_expr(lw, IRX_VAR, s.size);
        base->var = loc.var;
        base->value = at;
        /* ir.h, ir_expr.shape 1: the array is a component of a record of the module. The
         * ND-500 back end takes its address through R first, as PLANC-500 G does (probe
         * GEN22 line 21); any other reader sees an array at a known place, as before. */
        /* Also when the lowest index puts "index 0" in front of the record (at < 0):
         * PLANC-500 G writes the displacement below zero as it is (probe tests/oracle/be
         * RC01 line 48, "r1.cv(6)" with cv(5:8) at byte 16: W1 LADDR R.37777777774B).
         * Until round nine of the ND-500 back end that case stayed plain storage. */
        if (lw->res->opt.data_layout != 100 && loc.off == 0 && !loc.var->is_array)
        {
            base->shape = 1;
        }
    }
    else
    {
        base = new_expr(lw, IRX_LOCAL, s.size);
        base->value = at;
        if (lw->res->opt.data_layout == 100 && fn->kids[0]->kind == N_NAME)
        {
            /* ND-100: the array is a component of a record that is a local. The back end
             * reaches it from the start of the record (COPY SB DX ; AAX frame place ;
             * AAX words in), so the start is kept apart: `lo` (ir.h, IRX_LOCAL) */
            base->in_record = 1;
            base->shape = 1;
            base->lo = (int32_t)loc.off;
        }
        /* ir.h, ir_expr.shape 1 on the array of IRX_ELEM: a component of a record that
         * is a local (probe tests/oracle/be BE35 line 31; RC01 line 70). ND-500 layout. */
        if (lw->res->opt.data_layout != 100)
        {
            base->shape = 1;
        }
    }
    return base;
}

/* An element of an array that is a component of a record: record . name ( index )
 * (CP 7.2 lines 21, 22, 27). The real compiler takes the address of the array into a word
 * of the frame and reaches the element through it: W1 LADDR R.10B:S, W1 =: B.24B:S,
 * IND(B.24B)(W2). Here:
 *     the record lies at a known place (module data, frame)   the element is addressed
 *         as an element of an array at that place - no instruction is needed for the
 *         address;
 *     the record is reached through an address (a record pointer, a record parameter,
 *         an element of an array of records)   the address of the element is worked out
 *         - address of the record + offset of the array less lowest index * element
 *         size + index * element size - and the element is the storage there (IRX_AT).
 *         The real compiler keeps the address of the array in a word and indexes through
 *         it; the storage reached is the same. */
static ir_expr *field_elem_place(lowerer *lw, const fe_node *n)
{
    const fe_node *fn = n->kids[0];
    const fe_sym *fld = fn->sym;
    scalar s;
    recloc loc;
    ir_expr *e;
    ir_expr *base;
    ir_expr *index;
    int32_t at;

    if (n->nkids != 2 || !n->kids[1] || n->kids[1]->kind == N_RANGE || !fld || !fld->placed ||
        !fld->type || fld->type->kind != TY_ARRAY || array_dims(fld->type) != 1 ||
        fld->nbounds != 1 || !elem_scalar_of(lw, fld->type->base, &s) || !fn->nkids)
    {
        refuse(lw, n, "this kind of array inside a record, or this number of indexes");
        return NULL;
    }
    if (!record_where(lw, fn->kids[0], &loc))
    {
        refuse(lw, n, "a component of something that is not a record data-element");
        return NULL;
    }
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!index)
    {
        return NULL;
    }
    /* where the array would start if its lowest index were 0 (CP 1.5, 7.1) */
    if (loc.comp && lw->res->opt.data_layout != 100)
    {
        record_through(lw, &loc); /* the record is itself a component of a record */
    }
    at = (int32_t)(loc.off + fld->offset) - (fld->bound_lo[0] * (int32_t)s.size);
    if (loc.addr)
    {
        return elem_through_address(lw, n, loc, s, index, at);
    }
    base = elem_base_in_record(lw, fn, loc, s, at);
    e = new_expr(lw, IRX_ELEM, s.size);
    e->a = base;
    e->b = index;
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    return e;
}

/*
 * AN ELEMENT OF A ROW OF BITS THAT IS A COMPONENT OF A RECORD: record . name ( index )
 *
 * Rule (ND-500 layout): the place is IRX_BITELEM as for a row of the module
 *   (packed_bit_elem in packed.inc), its array the byte of index 0 said as a component of
 *   the record - IRX_VAR with shape 1, as the array of an element of any array in a
 *   record (elem_base_in_record). The back end takes the address of that byte into a
 *   word of the frame and reaches the bit through it (be-nd500/packed.inc,
 *   packed_elem_operand).
 * Why: PLANC-500 G writes that.
 * Evidence: tests/oracle/be PKU10 (docs/measurements/bit-rows-2026-12-10.md section 2),
 *   i2(0:9) at byte 1 of v: "TRUE =: v.i2(3)": R := address of v; W1 LADDR R.1B;
 *   W1 =: B.24B:S; W2 := 3B; BI SET1 IND(B.24B)(W2).
 * Limit: a record that is a data-element of the module, and on the ND-500 layout also one
 *   of the frame or behind an address (PKU33), not a component of another record, not in an
 *   array of records; one dimension. Everything else is refused by name; on the ND-100
 *   layout the frame and the address were not measured.
 */
static ir_expr *packed_field_bit_elem(lowerer *lw, const fe_node *n)
{
    const fe_node *fn = n->kids[0];
    const fe_sym *fld = fn->sym;
    recloc loc;
    ir_expr *e;
    ir_expr *base;
    ir_expr *index;

    /* ND-100 (PLANC-100 F, tests/oracle100 PKQ1, PKU10 for the ND-100): the same place,
     * its value the bytes from the start of the record to the word of index 0. The back
     * end loads the address of the record and adds the words (emit100_packed.inc,
     * pk_address): "TRUE =: v.i2(3)" is SAA 3 ; SAD ZIN SHR 4 ; LDX * ; AAX 1 ; RADD SA
     * DX. The value is the row's offset less one word for every 16 below the lowest
     * index, the word index 0 would lie in, as for a row of the module (packed.inc,
     * packed_bit_elem): (1:10), (5:24) AAX 1 (PKQ6, PKQB), (12:27) AAX 1, (16:40) one
     * word into the record, no AAX (PKQD, PKQF). A row at the start of the record has no
     * AAX (PKQ7, PKQC); in an imported record the word is a REF of the record (PKQ8 with
     * PKQ9). Above 31 the word of index 0 lies in front of the record: (40:60) and (33:47)
     * from word 1 are AAX -1 (PKQH). Below 0 the lowest index is rounded down too: (-3:12)
     * one word into the record is AAX 2, (-20:-5) AAX 3, (-33:-20) AAX 4 (PKQI, PKQJ, PKQN,
     * PKQV; the row's size has its own rule, layout_packed_field). The index is then shifted
     * as an unsigned number (SAD ZIN SHR 4), so a negative index reaches a word far behind
     * the record - the real code, copied. Limit: what layout.inc, layout_packed_field
     * places. */
    if (lw->res->opt.data_layout == 100 && (!fld || !fld->placed || fld->nbounds != 1))
    {
        refuse(lw, n,
               "an element of a BOOLEAN ARRAY PACKED (BITS) inside a record on the ND-100 "
               "that is not placed (BUGS.md A21)");
        return NULL;
    }
    if (!fld || !fld->placed || fld->nbounds != 1 || !fn->nkids ||
        !record_where(lw, fn->kids[0], &loc) || loc.comp ||
        (loc.var ? loc.off != 0 || loc.var->is_array || loc.addr
                 : lw->res->opt.data_layout == 100))
    {
        refuse(lw, n,
               "an element of a BOOLEAN ARRAY PACKED (BITS) inside a record that is not a "
               "record data-element of the module, of the frame or behind a pointer "
               "(BUGS.md A2)");
        return NULL;
    }
    index = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!index)
    {
        return NULL;
    }
    /* ND-500 layout, a record of the frame or behind an address (PLANC-500 G, tests/oracle/be
     * PKU33): the same LADDR into a word of the frame from the record's own place - "w.i2(2)"
     * of a record at B.24B: W1 LADDR B.25B; W1 =: B.34B:S; W2 := 2B; BI SET1 IND(B.34B)(W2);
     * "pv.i2(3)" with pv just stored from W1: W2 LADDR W1.1B; after a call R := pv;
     * W2 LADDR R.1B. The array is IRX_LOCAL or IRX_AT, shape 1, as elem_base_in_record and
     * elem_through_address say an array in such a record. */
    if (!loc.var)
    {
        base = new_expr(lw, loc.addr ? IRX_AT : IRX_LOCAL, 1);
        base->a = loc.addr;
        base->value = (int32_t)(loc.off + fld->offset) - packed_byte_of(fld->bound_lo[0]);
        base->shape = 1;
        /* ir.h, hi on this array: the bytes from `value` to the row's last byte - all a
         * store into an element can change (regs.inc, bit_store_note) */
        base->hi = packed_byte_of(fld->bound_hi[0]) + 1;
        e = new_expr(lw, IRX_BITELEM, 4);
        e->a = base;
        e->b = index;
        e->is_bool = 1;
        return e;
    }
    base = new_expr(lw, IRX_VAR, 1);
    base->var = loc.var;
    base->value = (int32_t)fld->offset - (lw->res->opt.data_layout == 100
                                               ? 2 * (fld->bound_lo[0] >= 0
                                                          ? fld->bound_lo[0] / 16
                                                          : -((15 - fld->bound_lo[0]) / 16))
                                               : packed_byte_of(fld->bound_lo[0]));
    base->shape = 1;
    e = new_expr(lw, IRX_BITELEM, lw->res->opt.data_layout == 100 ? bool_size(lw) : 4);
    e->a = base;
    e->b = index;
    e->is_bool = 1;
    return e;
}

/* Is this "record . name" with name a BYTES component of one dimension (BUGS.md T6)? */
static int is_bytes_field(const fe_node *n)
{
    const fe_sym *fld = n && n->kind == N_FIELD ? n->sym : NULL;
    return fld && fld->placed && fld->type && fld->type->kind == TY_ARRAY &&
           array_dims(fld->type) == 1 && fld->nbounds == 1 && fld->type->base &&
           fld->type->base->kind == TY_BYTE && n->nkids > 0;
}

/*
 * A WHOLE BYTES THAT IS A COMPONENT OF A RECORD, AS THE SOURCE OR THE TARGET OF A TEXT MOVE
 * AND AS THE TEXT OF OUTPUT (BUGS.md T6; the ND-500 layout)
 *
 * Gives the same node array_argument gives for a BYTES data-element: IRX_ADDR_ARR with the
 * place of INDEX 0 as `a` and the bounds in lo and hi. The place is the one
 * field_elem_place makes for an element of such an array - the array of its IRX_ELEM:
 *   the record is a data-element of the module   IRX_VAR, shape 1, the bytes from the record
 *   the record lies in the frame                 IRX_LOCAL, shape 1, the frame offset
 *   the record is reached through an address     IRX_AT, shape 1, on that address
 * Why / evidence: PLANC-500 G, tests/oracle/be TM02 - for every one of these places the
 *   descriptor is built from "Wn LADDR place of index 0" (R.3B, B.27B, W1.3B, and R.3B
 *   behind BY RLADDR ra(W2) for an element of an array of records).
 * Limit: BYTES of one dimension. The ND-100 layout: a record that is a data-element of the
 *   module only (tests/oracle100 DRD5, DR4); any other place is refused.
 */
static ir_expr *field_array_argument(lowerer *lw, const fe_node *n)
{
    const fe_sym *fld = n->sym;
    recloc loc;
    ir_expr *e;
    ir_expr *base;
    int32_t at;

    if (!record_where(lw, n->kids[0], &loc))
    {
        refuse(lw, n, "a component of something that is not a record data-element");
        return NULL;
    }
    if (lw->res->opt.data_layout == 100 &&
        (loc.addr ? (loc.off != 0 || fld->bound_lo[0] != 0)
                  : (loc.var ? (loc.comp || loc.off != 0 || loc.var->is_array)
                             : (n->kids[0]->kind != N_NAME || fld->bound_lo[0] != 0))))
    {
        /* ND-100: a record that is a data-element of the module (tests/oracle100 DRD5, DR4:
         * T := the address of the record, AAT the words to the BYTES, in the descriptor),
         * behind a pointer, a record parameter, a local record or an element of an array of
         * records (DRT1: the same, T from the pointer, the parameter, B or the array; the
         * back end knows which it has built). A lowest index above 0 was not measured. */
        refuse(lw, n, "a whole BYTES component of this kind of record as a text (the ND-100)");
        return NULL;
    }
    if (loc.comp)
    {
        record_through(lw, &loc); /* the record is itself a component of a record */
    }
    at = (int32_t)(loc.off + fld->offset) - fld->bound_lo[0];
    if (loc.addr)
    {
        base = new_expr(lw, IRX_AT, 1);
        base->a = loc.addr;
        base->value = at;
        base->shape = 1;
    }
    else if (loc.var)
    {
        if (loc.off != 0 || loc.var->is_array)
        {
            /* a record inside a record of the module, or an array of records named
             * without an index: the place field_elem_place leaves as plain storage -
             * not measured for a text move */
            refuse(lw, n, "a whole BYTES component of this kind of record as a text");
            return NULL;
        }
        base = new_expr(lw, IRX_VAR, 1);
        base->var = loc.var;
        base->value = at;
        base->shape = lw->res->opt.data_layout != 100; /* ND-500 only (ir.h) */
    }
    else
    {
        base = new_expr(lw, IRX_LOCAL, 1);
        base->value = at;
        base->shape = 1;
        if (lw->res->opt.data_layout == 100)
        {
            base->in_record = 1; /* as in field_elem_place: lo is the start of the record */
            base->lo = (int32_t)loc.off;
        }
    }
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    e->a = base;
    e->lo = fld->bound_lo[0];
    e->hi = fld->bound_hi[0];
    return e;
}

/* The address of a record as a 4-byte value: what is passed for a record parameter or
 * in-value and what comes back for a record out-value (CP 3.4 line 34: W2 := address as a
 * word constant; probe BE26: BY1 LADDR B.30B:S for a record in the frame, W1 := B.24B:S
 * for a record parameter that is passed on). */
static ir_expr *record_address(lowerer *lw, const recloc *loc)
{
    ir_expr *e;
    ir_expr *pl;
    const int nd500 = lw->res->opt.data_layout != 100;
    if (loc->addr)
    {
        if (!loc->off)
        {
            /* ir.h, ir_expr.rec_addr: a pointer or the word of a record parameter that
             * stands for the record it points at (probe tests/oracle/be RC02 lines 47
             * and 53) */
            if (nd500 && (loc->addr->kind == IRX_VAR || loc->addr->kind == IRX_LOCAL))
            {
                loc->addr->rec_addr = 1;
            }
            return loc->addr;
        }
        if (nd500 && loc->comp)
        {
            /* a record inside a record behind an address: the address of that
             * component (tests/oracle/be BE27 line 44, "tp.inner" as a parameter with
             * tp in W2: BY3 LADDR W2.4B) - not an add in the program */
            e = new_expr(lw, IRX_ADDR, 4);
            e->a = record_block(lw, loc);
            e->rec_addr = 1;
            return e;
        }
        e = new_expr(lw, IRX_ADD, 4);
        e->a = loc->addr;
        e->b = new_const(lw, (int32_t)loc->off);
        return e;
    }
    if (loc->var)
    {
        pl = new_expr(lw, IRX_VAR, 4);
        pl->var = loc->var;
        pl->value = (int32_t)loc->off;
        if (nd500 && loc->comp)
        {
            pl->shape = 1; /* a record inside a record of the module: a
                                           component, reached through R (RC02 line 59:
                                           R := address of w1; BY2 LADDR R.4B) */
        }
    }
    else
    {
        pl = new_local(lw, loc->off, 4);
    }
    e = new_expr(lw, IRX_ADDR, 4);
    e->a = pl;
    if (nd500)
    {
        e->rec_addr = 1; /* ir.h: the address of a whole record */
    }
    return e;
}

/* A whole record as the source or the target of IRX_COPY. */
static ir_expr *record_block(lowerer *lw, const recloc *loc)
{
    ir_expr *e;
    if (loc->addr)
    {
        e = new_expr(lw, IRX_AT, 1);
        e->a = loc->addr;
        e->value = (int32_t)loc->off;
    }
    else if (loc->var)
    {
        e = new_expr(lw, IRX_VAR, 1);
        e->var = loc->var;
        e->value = (int32_t)loc->off;
    }
    else
    {
        e = new_local(lw, loc->off, 1);
    }
    /* ir.h, ir_expr.shape 1: the record is a component of another record ("w1.in1"), so
     * PLANC-500 G reaches it as it reaches every component - through R for a record of
     * the module (probe tests/oracle/be RC02 line 40: R := address of w1;
     * BY BMOVE R.4B,r2,21B). ND-500 layout only. */
    if (loc->comp && lw->res->opt.data_layout != 100)
    {
        e->shape = 1;
    }
    return e;
}

/*
 * A RECORD INSIDE A RECORD, AND SOMETHING INSIDE THAT RECORD IS WANTED (ND-500 layout)
 *
 * Rule: "outer . inner . x" is said as "the component x of the record whose address is
 *   ADDR(outer . inner)": the place of the inner record - a component of the outer one -
 *   under IRX_ADDR, and x an IRX_AT behind that address. One such step per level.
 * Why: that is how PLANC-500 G reaches it. Its routine for the base of a component
 *   (080145D8 in nd500/planc-500-g00.asm) takes the direct forms - R := record, or
 *   B.offset - only for a base that is a plain record data-element or one pointer; for
 *   a base that is itself a component it first sets R to the ADDRESS of that component
 *   (0801A71B with the operation 18 hex, at 080146EC) and goes on from there, one
 *   BY RLADDR per level, and never keeps what R held (080146D7, 080146F5).
 * Evidence: tests/oracle/be RC01 line 41, "5 =: r1.cin.ib": W1 := 5B; R := address of
 *   r1; BY RLADDR R.10B; W1 =: R.4B; line 66, a local record: BY RLADDR B.34B;
 *   W1 =: R.4B; line 43 through a pointer; RC02 line 65, two levels: R := address of
 *   t1; BY RLADDR R.4B; BY RLADDR R.4B; W MOVE R.4B,x. tests/oracle/dcl PKR05.
 * Limit: the storage reached is the same as with the offsets added up, so every other
 *   reader of the intermediate form computes what it computed before. Not for the ND-100
 *   layout (PLANC-100 F reaches a record of the module through X; not measured for
 *   this).
 */
static void record_through(lowerer *lw, recloc *loc)
{
    ir_expr *ad = new_expr(lw, IRX_ADDR, 4);
    ad->a = record_block(lw, loc);
    ad->rec_addr = 1; /* ir.h: the address of a whole record */
    loc->addr = ad;
    loc->var = NULL;
    loc->off = 0;
    loc->comp = 0;
}

/* A record as a parameter or an in-value, or before RETURN: its address. */
static ir_expr *record_argument(lowerer *lw, const fe_node *n)
{
    recloc loc;
    if (!n || !n->type || n->type->kind != TY_RECORD || !record_where(lw, n, &loc))
    {
        if (n)
        {
            refuse(lw, n, "this as a record parameter, in-value or out-value");
        }
        return NULL;
    }
    return record_address(lw, &loc);
}

/*
 * A RECORD AS ONE SIDE OF A WHOLE-RECORD COMPARE (IRX_SETREL, BUGS.md T8)
 *
 * Rule: the side is the place of the record's first byte, as the byte loop of the compare
 *   reads it: a record of the module (IRX_VAR) or of the frame (IRX_LOCAL), as before;
 *   a record parameter (IRX_AT over the slot that holds its address, `ind(b.slot)(W2)`);
 *   a record behind a pointer data-element (IRX_AT over the pointer, which the back end
 *   copies into a word of the frame in the loop).
 * Evidence: PLANC-500 G, tests/oracle/be RK02 (IND(pa) = b, IND(pa) >< IND(pb), a =
 *   IND(pb), in a value and in an IF) and RK03 (x = y, x = a, l >< y with x and y record
 *   parameters), all equal to ours; docs/measurements/nd500-d-items-2026-10-18.md.
 *   An element of an array of records of the module or the frame is the IRX_ELEM of its
 *   first byte (index times the record size; RK04 to RK08).
 * Limit: no offset (a record that is a component of another), no call in the address, a
 *   pointer that lies in the frame (not measured). Others return NULL (the caller refuses
 *   by name).
 */
static ir_expr *record_operand(lowerer *lw, const fe_node *n)
{
    recloc loc;
    ir_expr *e;
    if (!record_where(lw, n, &loc))
    {
        return NULL;
    }
    if (loc.comp)
    {
        /* a record inside a record (probes RK10, RK11, RK13, RK18): the side is the ADDRESS
         * of the inner record, which the loop loads (BYn LADDR place; Wn =: B.tmp) and
         * reads through. Behind an address that is the component at its offset, also 0
         * (RK18: BY2 LADDR R.0B), not the pointer itself that record_address returns. */
        if (loc.addr)
        {
            e = new_expr(lw, IRX_ADDR, 4);
            e->a = record_block(lw, &loc);
            e->rec_addr = 1;
            return e;
        }
        return record_address(lw, &loc);
    }
    if (loc.var)
    {
        e = new_expr(lw, IRX_VAR, 1);
        e->var = loc.var;
        e->value = (int32_t)loc.off;
        return e;
    }
    if (!loc.addr)
    {
        return new_local(lw, loc.off, 1);
    }
    if (loc.off == 0 && loc.addr->kind == IRX_ADDR && loc.addr->a && loc.addr->a->kind == IRX_ELEM &&
        (loc.addr->a->a->kind == IRX_VAR || loc.addr->a->a->kind == IRX_LOCAL))
    {
        /* an element of an array of records of the module or the frame: the loop reads the
         * array at the offset of the element (the index is already times the record size) */
        return loc.addr->a;
    }
    /* a word of the frame that holds an address: the slot of a record parameter, or a
     * POINTER data-element of the frame (probe RK09: the same IND(B.slot)(Wn)) */
    if (loc.off != 0 || loc.addr->size != 4 ||
        !((loc.addr->kind == IRX_LOCAL && !loc.addr->shape) ||
          (loc.addr->kind == IRX_VAR && !loc.addr->shape)))
    {
        return NULL;
    }
    e = new_expr(lw, IRX_AT, 1);
    e->a = loc.addr;
    return e;
}

/* A component of a record: record . name. The record lies in the module's data or in a
 * frame - then the component is plain storage at a known place - or it is reached
 * through an address (record_where), and the component lies `offset` bytes after it
 * (CP 7.2, 7.4, 3.4). The offsets of the components, PACKED or not, are the front
 * end's (CP 1.2). */
static ir_expr *field_place(lowerer *lw, const fe_node *n)
{
    const fe_sym *fld = n->sym;
    scalar s;
    ir_expr *e;
    recloc loc;

    int bits = packed_take_bits(lw); /* src/planc/fe/packed.inc */
    /* ADDR of a component of some bits (ND-500 layout): the place is a plain component
     * of the component's type at the byte packed_addr_offset gives */
    int addr_bits = lw->bits_addr && fld && fld->bit_width && lw->res->opt.data_layout != 100;
    lw->bits_addr = 0;

    if (!addr_bits && packed_component_refused(lw, n, fld, bits))
    {
        return NULL;
    }
    if (!n->nkids || !fld || !fld->placed || fld->count != 1)
    {
        refuse(lw, n, "this kind of record component");
        return NULL;
    }
    /* the bytes in front of the component; for ADDR of one of some bits, the byte
     * PLANC-500 G names (packed_addr_offset, src/planc/fe/packed.inc) */
    uint32_t foff = fld->offset + (addr_bits ? packed_addr_offset(fld) : 0u);
    /* ND-500: a REAL or REAL8 component of a record that is not packed by bits (probe RC20):
     * four or eight bytes at the offset the layout gave, reached as any component */
    if (lw->res->opt.data_layout != 100 && real_type(lw, fld->type) && !fld->bit_width)
    {
        memset(&s, 0, sizeof s);
        s.is_real = (uint8_t)real_class(lw, fld->type);
        s.size = s.is_real == IR_REAL_D ? 8 : 4;
        note_real(lw, s.is_real);
    }
    else if (lw->res->opt.data_layout == 100 && real_class_here(lw, fld->type) == IR_REAL_D &&
             !fld->bit_width)
    {
        /* ND-100: a REAL8 component, four words at the offset the layout gave (probe
         * tests/oracle100 R8N08: p.x of "INTEGER : k ; REAL8 : x" is word 1); the back end
         * takes the forms measured (emit100_real8.inc) */
        if (n->kids[0] != NULL && n->kids[0]->kind == N_FIELD)
        {
            /* A record inside a record: PLANC-100 F adds the word of each record one after
             * the other, o.i.x is LDA (o) ; AAA 1 ; AAA 1 for INPUT and OUTPUT (probe
             * tests/oracle100 R8N4H lines 16, 17). The IR says it with rec_nested and
             * rec_inner (ir.h). Measured only for two levels in a record of the module
             * with both words above 0; the rest stays refused by name. */
            const fe_node *in = n->kids[0];
            if (in->nkids != 1 || in->kids[0] == NULL || in->kids[0]->kind != N_NAME ||
                !in->sym || !in->sym->placed || in->sym->offset == 0 || fld->offset == 0 ||
                !record_where(lw, in, &loc) || !loc.var || loc.addr || loc.var->is_array)
            {
                refuse(lw, n, "this REAL8 component of a record inside a record on the ND-100 "
                              "(measured: two levels in a record of the module, both words "
                              "above 0; BUGS.md nd100 D46)");
                return NULL;
            }
            memset(&s, 0, sizeof s);
            s.is_real = IR_REAL_D;
            s.size = 8;
            note_real(lw, s.is_real);
            e = new_expr(lw, IRX_VAR, s.size);
            e->var = loc.var;
            e->value = (int32_t)(loc.off + fld->offset);
            e->rec_nested = 1;
            e->rec_inner = (int32_t)loc.off;
            e->real = IR_REAL_D;
            return e;
        }
        memset(&s, 0, sizeof s);
        s.is_real = IR_REAL_D;
        s.size = 8;
        note_real(lw, s.is_real);
    }
    else if (!scalar_of(lw, fld->type, &s))
    {
        refuse(lw, n, "this kind of record component");
        return NULL;
    }
    if (!record_where(lw, n->kids[0], &loc))
    {
        refuse(lw, n, "a component of something that is not a record data-element");
        return NULL;
    }
    if (loc.comp && lw->res->opt.data_layout != 100)
    {
        record_through(lw, &loc); /* the record is itself a component of a record */
    }
    if (loc.addr)
    {
        if (lw->res->opt.data_layout == 100 && n->kids[0]->kind == N_FIELD &&
            n->kids[0]->type != NULL && n->kids[0]->type->kind == TY_RECORD)
        {
            /* "p . i . x", a record inside a record behind an address: PLANC-100 F adds the
             * word of i to X (RLZ4: LDX I p ; AAX 1 ; LDA ,X 0, BUGS.md nd100 D57); the IR
             * marks this for a record of the module only (rec_nested), so it is refused */
            refuse(lw, n, "a component of a record inside a record behind a pointer or a "
                          "parameter on the ND-100 (measured, not built: BUGS.md nd100 D57)");
            return NULL;
        }
        e = new_expr(lw, IRX_AT, s.size);
        e->a = loc.addr;
        e->value = (int32_t)(loc.off + foff);
        if (lw->res->opt.data_layout == 100)
        {
            /* ir.h, rec_comp: a component, not the whole storage at the address (PLANC-100
             * F keeps X as the address of q behind a literal into q.x at word 0 but not
             * behind one into a whole REAL8 WRITE parameter: tests/oracle100 R8N4R line
             * 12, R8N4W line 8) */
            e->rec_comp = 1;
        }
    }
    else if (loc.var)
    {
        const fe_node *in = n->kids[0];
        e = new_expr(lw, IRX_VAR, s.size);
        e->var = loc.var;
        e->value = (int32_t)(loc.off + foff);
        if (lw->res->opt.data_layout == 100 && in != NULL && in->kind == N_FIELD &&
            in->nkids == 1 && in->kids[0] != NULL && !loc.var->is_array)
        {
            /*
             * RULE (ND-100): a component of a record that is itself a component of a record
             * of the module, "o . i . x", is marked rec_nested with rec_inner the byte
             * offset of i in o (ir.h); the back end then adds the word of i to X on its own
             * (emit100_rec.inc RC_NESTED).
             * WHY: PLANC-100 F, tests/oracle100 RLY9, RLY10, RLZ1, RLZ3 (2026-12-24):
             * r1.s.v is LDX * ; AAX 2 ; LDA ,X 0, with no AAX when s is at word 0.
             * LIMIT: one record inside the record of the module. Deeper (o.i.j.x: F adds
             * each word on its own, AAX 2 ; AAX 1, RLZ2) is refused: rec_inner holds one
             * offset. A record of the module only; behind a pointer (RLZ4: LDX I p ; AAX 1)
             * the IR has no mark and it is refused too.
             */
            if (in->kids[0]->kind != N_NAME)
            {
                refuse(lw, n, "a component of a record inside a record inside a record on "
                              "the ND-100 (measured, not built: BUGS.md nd100 D57)");
                return NULL;
            }
            e->rec_nested = 1;
            e->rec_inner = (int32_t)loc.off;
        }
    }
    else
    {
        e = new_local(lw, loc.off + foff, s.size);
        e->in_record = 1; /* ir.h: for the register memory of the ND-100 */
        if (lw->res->opt.data_layout == 100 && n->kids[0]->kind == N_NAME)
        {
            /* ir.h, lo and hi of IRX_LOCAL with in_record: the record is a whole local, lo
             * its frame offset (PLANC-100 F adds the start of the record and the word of
             * the component one after the other: R8N48) */
            e->lo = (int32_t)loc.off;
            e->hi = 1;
        }
    }
    /* ir.h, ir_expr.shape: "record . name", for the ND-500 back end. A record of the
     * module only when it is the whole data-element (not an element of an array of
     * records, not a record inside a record: what PLANC-500 G loads into R for those is
     * not measured, they stay plain storage). */
    if (lw->res->opt.data_layout != 100 &&
        (loc.addr || !loc.var || (loc.off == 0 && !loc.var->is_array)))
    {
        e->shape = 1;
    }
    /* ir.h, in_packed_rec: a whole-byte component of a RECORD PACKED. */
    if (lw->res->opt.data_layout != 100 && (!fld->bit_width || addr_bits) && n->kids[0]->type &&
        n->kids[0]->type->packed)
    {
        e->in_packed_rec = 1;
    }
    if (fld->bit_width && !addr_bits)
    {
        e = packed_bit_field(lw, fld, e, s.size); /* src/planc/fe/packed.inc */
    }
    e->nonneg = s.nonneg;
    e->is_bool = s.is_bool;
    e->real = s.is_real;
    return e;
}

/* A place: a name, an array element, a record component or the in-value. */
static ir_expr *lower_place(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    if (!n)
    {
        return NULL;
    }
    switch (n->kind)
    {
    case N_NAME:
        e = name_place(lw, n);
        if (!e)
        {
            refuse(lw, n, "a store into this kind of data-element");
        }
        return e;
    case N_INDEX:
        return index_place(lw, n);
    case N_ERRCODE:
        /*
         * A STORE INTO ERRCODE (ND-500)
         *
         * Rule: ERRCODE is the word of the frame a handler reads it from; a store writes it.
         * Evidence: PLANC-500 G, tests/oracle exp QE56 line 5 "5 =: ERRCODE": W MOVE 5B,B.14B:S.
         * Limit: the ND-500; PLANC-100 F was not measured.
         */
        if (lw->res->opt.data_layout == 100)
        {
            refuse(lw, n, "a store into this kind of data-element");
            return NULL;
        }
        return new_local(lw, frame_errcode(lw), (int)fe_layout(lw->res->opt.data_layout)->frame_addr);
    case N_FIELD:
        e = field_place(lw, n);
        if (e && (n->flags & NF_USING_NAME) && e->kind == IRX_AT)
        {
            e->from_using = 1; /* ir.h */
        }
        return e;
    case N_CALL:
        if (n->sym && n->sym->std && strcmp(n->sym->key, "IND") == 0)
        {
            /* IND(pointer): the storage whose address the pointer holds (CP 7.2) */
            scalar s;
            ir_expr *p;
            if (n->nkids != 1 || !scalar_of(lw, n->type, &s))
            {
                refuse(lw, n, "IND of this kind of pointer");
                return NULL;
            }
            p = lower_expr(lw, n->kids[0]);
            if (!p)
            {
                return NULL;
            }
            e = new_expr(lw, IRX_AT, s.size);
            e->a = fit(lw, p, 4);
            e->nonneg = s.nonneg;
            e->is_bool = s.is_bool;
            return e;
        }
        refuse(lw, n, "a store into this kind of data-element");
        return NULL;
    case N_INVALUE:
        if (lw->inl && lw->cx == lw->inl->cx && lw->inl->in_alias)
        {
            /* @ in an INLINE body whose in-value is a data-element: that data-element
             * (lower_inline_call) */
            return lower_place(lw, lw->inl->in_alias);
        }
        if (lw->cx && lw->cx->info->sig.in_rec)
        {
            refuse(lw, n, "@ for a whole record where a single value is wanted");
            return NULL;
        }
        if (lw->cx && lw->cx->info->sig.in_size)
        {
            scalar s;
            if (lw->cx->info->sig.in_real == IR_REAL_D && lw->res->opt.data_layout == 100)
            {
                /* PLANC-100 F: the slot holds the address of the four words (R8N06) */
                e = new_expr(lw, IRX_AT, 8);
                e->a = new_local(lw, (uint32_t)lw->cx->info->sig.value_slot, 4);
                e->a->addr_slot = 1; /* ir.h: the slot is an address */
                e->real = IR_REAL_D;
                note_real(lw, e->real);
                return e;
            }
            if (lw->cx->info->sig.in_real)
            {
                e = new_local(lw, (uint32_t)lw->cx->info->sig.value_slot,
                               lw->cx->info->sig.in_size);
                e->real = lw->cx->info->sig.in_real;
                note_real(lw, e->real);
                return e;
            }
            scalar_of(lw, lw->cx->info->node->sym->type->in, &s);
            e = new_local(lw, (uint32_t)lw->cx->info->sig.value_slot, s.size);
            e->nonneg = s.nonneg;
            e->is_bool = s.is_bool;
            return e;
        }
        refuse(lw, n, "@ where the routine has no in-value");
        return NULL;
    default:
        refuse(lw, n, "a store into this kind of data-element");
        return NULL;
    }
}

/*
 * A WHOLE ARRAY OF RECORDS (ONE DIMENSION) AS THE ARGUMENT OF AN ARRAY PARAMETER
 *
 * Rule: the descriptor is the one of an array of words: the address the array would have
 *   for index 0 (the address of the array less lowest index * size of a record), the
 *   lowest and the highest index.
 * Evidence: PLANC-500 G, tests/oracle/be RAR2 line 16, "rr(ga)" with ga(1:4) of a record
 *   of 8 bytes: W1 := address of ga less 10B; R := B.10B:S; W1 =: R.24B:S;
 *   W SET1 R.30B:S; W MOVE 4B,R.34B:S. PLANC-100 F: tests/oracle100 LRA4.
 * Limit: an array of the module and an array of the frame (ND-500 layout); an array of
 *   records declared in a routine on the ND-100 and an array parameter passed on are not
 *   measured and are refused.
 */
static ir_expr *record_array_argument(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n->sym;
    fsym *f = find_fsym(lw, y);
    const bounds *dims = NULL;
    uint32_t rs = y->type->base->rec_size;
    ir_expr *e;

    if (f && f->kind == F_SLOT)
    {
        dims = &f->dims;
    }
    else if (!f && var_of(lw, y))
    {
        dims = module_dims(lw, y);
    }
    if (!dims || dims->ndims != 1)
    {
        refuse(lw, n, "this kind of array of records as a parameter (not measured)");
        return NULL;
    }
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    if (f)
    {
        e->a = new_local(lw, f->offset, 1);
    }
    else
    {
        e->a = new_expr(lw, IRX_VAR, 1);
        set_var(lw, e->a, y);
    }
    e->lo = dims->lo[0];
    e->hi = dims->hi[0];
    /* the first word of a descriptor is the address for index 0 (CP 1.5) */
    e->a->value -= e->lo * (int32_t)rs;
    return e;
}

/* An array or BYTES as an argument or as the text of OUTPUT: a string literal, an array
 * data-element, or an array parameter passed on (CP 3.4). */
static ir_expr *array_argument(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    const fe_sym *y;
    fsym *f;
    scalar s;

    if (n && n->kind == N_STRING)
    {
        e = new_expr(lw, IRX_ADDR_STR, 4);
        e->value = add_string(lw, &lw->res->tokens[n->tok]);
        return e;
    }
    /* "ADDR array" where an array pointer is wanted: the descriptor of the array (probe
     * BE27: "asum(ADDR ia, 3)" with ia(1:4) is W2 := address for index 0, W2 =: R.24B:S,
     * W SET1 R.30B:S, W MOVE 4B,R.34B:S) */
    if (n && n->kind == N_CALL && n->sym && n->sym->std && strcmp(n->sym->key, "ADDR") == 0 &&
        n->nkids == 1 && n->kids[0] && n->kids[0]->kind == N_NAME && is_array_node(n->kids[0]))
    {
        return array_argument(lw, n->kids[0]);
    }
    /* an array pointer, or what it points at: the descriptor the pointer is (probe BE20:
     * "sum(IND(ap))" and "first(ap)" are both BY BMOVE ap,R.24B:S,14B) */
    e = ind_desc(lw, n);
    if (!e)
    {
        e = desc_place(lw, n);
    }
    if (e)
    {
        return e;
    }
    /* A whole BYTES component of a record (ND-500 layout): the descriptor of the text move
     * and of OUTPUT (field_array_argument). PLANC-500 G, tests/oracle/dcl PKR04 line 118
     * "dump(va.wa, SIZE(ra))": W4 LADDR R.0B:S; R := B.10B:S; W4 =: R.24B:S; W STZ
     * R.30B:S; W MOVE 7B,R.34B:S; PKR12: a record of the module that is not packed, with
     * the lowest index 1, behind a pointer, a record parameter and a record of the frame.
     * The ND-100 was not measured for a parameter. */
    if (is_bytes_field(n))
    {
        if (lw->res->opt.data_layout == 100)
        {
            refuse(lw, n, "a BYTES component of a record as an array parameter (the ND-100, "
                          "not measured)");
            return NULL;
        }
        return field_array_argument(lw, n);
    }
    y = n && n->kind == N_NAME ? n->sym : NULL;
    if (y && y->kind == SY_VAR && y->type && y->type->kind == TY_ARRAY &&
        array_dims(y->type) == 1 && y->type->base && y->type->base->kind == TY_RECORD &&
        y->type->base->rec_size)
    {
        return record_array_argument(lw, n);
    }
    if (!y || y->kind != SY_VAR || !y->type || y->type->kind != TY_ARRAY ||
        array_dims(y->type) != 1 || !elem_scalar_or_real(lw, y->type->base, &s))
    {
        if (n)
        {
            refuse(lw, n, "this kind of array as a parameter");
        }
        return NULL;
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC && f->one_word)
    {
        refuse(lw, n, "an array parameter of a STANDARD routine passed on (not measured)");
        return NULL;
    }
    if (f && f->kind == F_DESC)
    {
        e = new_expr(lw, IRX_DESC, 4);
        e->value = (int32_t)f->offset;
        return e;
    }
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    if (f && f->kind == F_PTR && f->dims.ndims == 1)
    {
        /* THE ND-100, an array declared in a routine: the argument is the word of the
         * frame that holds the address for index 0, and the bounds are the declared
         * ones (probe LA2: SAA hi ; SWAP CLD SA DD ; LDT ,B word ; LDX ,B -176 ; STF ,X k) */
        e->a = new_expr(lw, IRX_DESC, 4);
        e->a->value = (int32_t)f->offset;
        e->lo = f->dims.lo[0];
        e->hi = f->dims.hi[0];
        return e;
    }
    if (f && f->kind == F_PTR)
    {
        refuse(lw, n, "a whole array with two dimensions as an argument");
        return NULL;
    }
    if (f && f->dims.ndims == 1)
    {
        e->a = new_local(lw, f->offset, s.size);
        e->lo = f->dims.lo[0];
        e->hi = f->dims.hi[0];
    }
    else if (!f && var_of(lw, y))
    {
        ir_var *v = var_of(lw, y);
        e->a = new_expr(lw, IRX_VAR, s.size);
        set_var(lw, e->a, y);
        e->lo = v->lower;
        e->hi = v->lower + (int32_t)v->count - 1;
    }
    else
    {
        refuse(lw, n, "this kind of array as a parameter");
        return NULL;
    }
    if (packed_is_bit_array(y->type)) /* src/planc/fe/packed.inc */
    {
        return packed_bit_array_argument(lw, n, e);
    }
    /* the first word of a descriptor is the address for index 0 (CP 1.5) */
    e->a->value -= e->lo * (int32_t)s.size;
    return e;
}

/* "name ( lo : hi )": a part of an array (RM 5003). */
/* One row of a two-dimensional array of BYTES named with the first index only: "town(i)"
 * with BYTES ARRAY : town(1:3,1:6) - a text (BUGS.md T15). */
static int is_bytes_row(const fe_node *n)
{
    const fe_node *arr = n && n->kind == N_INDEX && n->nkids == 2 ? n->kids[0] : NULL;
    return arr && arr->kind == N_NAME && arr->sym && arr->sym->kind == SY_VAR && arr->sym->type &&
           arr->sym->type->kind == TY_ARRAY && array_dims(arr->sym->type) == 2 &&
           array_element(arr->sym->type)->kind == TY_BYTE && n->kids[1] &&
           n->kids[1]->kind != N_RANGE;
}

static int is_sub_array(const fe_node *n)
{
    return (n && n->kind == N_INDEX && n->nkids == 2 && n->kids[1] && n->kids[1]->kind == N_RANGE &&
            n->kids[1]->nkids == 2) ||
           is_bytes_row(n);
}

/*
 * ONE ROW OF AN ARRAY OF BYTES AS A TEXT: "town(i)" (BUGS.md T15)
 *
 * Rule: the row is a part of an array whose bounds are those of the second dimension and
 *   whose address for index 0 is the byte in front of the row's lowest one: the element
 *   (i, 0) of the array, reached as a BYTE element with the index i * the length of a row
 *   (ir.h, IRX_SUB_ARR with a = that IRX_ELEM). PLANC-500 G builds the descriptor in the
 *   frame - highest, lowest, then BYn LADDR array(Wi); Wn =: address word - and uses it
 *   as the descriptor of any part.
 * Evidence: PLANC-500 G, tests/oracle/be BR01 (an array of the module, (1:3,1:6)): OUTPUT
 *   of town(i) is W1 := i; W1 * 6B; W MOVE 6B,B.34B; W MOVE 1B,B.30B; BY2 LADDR
 *   town-7(W1); W2 =: B.24B; BY BMOVE B.24B,R.44B,14B; town(2) is W2 := 14B; BY1 LADDR
 *   town-7(W2) after the bounds; BR02 (an array of the frame, (0:1,0:3)): W2 := 0B;
 *   BY1 LADDR B.24B(W2). The tutorial program T0810.
 *   As the argument for a BYTES parameter the same descriptor is built and copied to the
 *   callee's block: BY BMOVE B.24B,R.24B,14B (probes RW01, RW02, equal).
 * Limit: OUTPUT, the two sides of a text move and a BYTES parameter, an array of the
 *   module or of the frame, or of a BYTES ARRAY parameter (probes RW03 to RW07: the index
 *   is the length of a row from the descriptor times the first index, the bounds are read).
 */
static ir_expr *bytes_row_argument(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n->kids[0]->sym;
    fsym *f = find_fsym(lw, y);
    bounds *dims = NULL;
    ir_expr *ix;
    ir_expr *base;
    ir_expr *el;
    ir_expr *e;
    int32_t len;

    if (f && f->kind == F_DESC && f->desc2 && lw->res->opt.data_layout != 100)
    {
        /* a row of a BYTES ARRAY that is a parameter (probes RW03, RW04): the index is
         * the length of a row (word 4 of the descriptor) times the first index, the
         * bounds are the fifth and sixth word - all read in the frame */
        ir_expr *ixp = fit(lw, lower_expr(lw, n->kids[1]), 4);
        if (!ixp)
        {
            return NULL;
        }
        base = new_expr(lw, IRX_DESC, 4);
        base->value = (int32_t)f->offset;
        el = new_expr(lw, IRX_ELEM, 1);
        el->a = base;
        el->b = binary(lw, n, IRX_MUL, new_local(lw, f->offset + 12u, 4), ixp);
        el->b->shape = 1; /* ir.h, IRX_MUL */
        e = new_expr(lw, IRX_SUB_ARR, 4);
        e->a = el;
        e->b = new_local(lw, f->offset + 16u, 4);
        e->c = new_local(lw, f->offset + 20u, 4);
        return e;
    }
    if (f && f->kind == F_SLOT)
    {
        dims = &f->dims;
    }
    else if (!f && var_of(lw, y))
    {
        dims = module_dims(lw, y);
    }
    if (!dims || dims->ndims != 2 || lw->res->opt.data_layout == 100)
    {
        refuse(lw, n,
               "a row of an array of BYTES of this kind, or on the ND-100 "
               "(not measured)");
        return NULL;
    }
    len = dims->hi[1] - dims->lo[1] + 1;
    ix = fit(lw, lower_expr(lw, n->kids[1]), 4);
    if (!ix)
    {
        return NULL;
    }
    /* i * length; between constants worked out here as for an element (index_place) */
    ix = ix->kind == IRX_CONST ? new_const(lw, (int32_t)((uint32_t)ix->value * (uint32_t)len))
                               : binary(lw, n, IRX_MUL, ix, new_const(lw, len));
    if (f)
    {
        base = new_local(lw, f->offset, 1);
    }
    else
    {
        base = new_expr(lw, IRX_VAR, 1);
        set_var(lw, base, y);
    }
    /* the address for the element (0, 0) of the whole array */
    base->value -= (dims->lo[0] * len) + dims->lo[1];
    el = new_expr(lw, IRX_ELEM, 1);
    el->a = base;
    el->b = ix;
    el->nonneg = 1;
    e = new_expr(lw, IRX_SUB_ARR, 4);
    e->a = el;
    e->b = new_const(lw, dims->lo[1]);
    e->c = new_const(lw, dims->hi[1]);
    return e;
}

/*
 * A WHOLE ARRAY OF BYTES WITH TWO DIMENSIONS AS THE ARGUMENT OF A "BYTES ARRAY" PARAMETER
 *
 * Rule: the descriptor has six words: the address of the element (0,0), the lowest and the
 *   highest first index, the length of a row, the lowest and the highest second index
 *   (ir.h, IRX_ADDR_ARR with b and c).
 * Evidence: PLANC-500 G, tests/oracle/be RW03 to RW07 (an array of the module: W1 :=
 *   address; R := B.10B; W1 =: R.24B; W SET1 R.30B; W MOVE 3B,R.34B; W MOVE 6B,R.40B;
 *   W SET1 R.44B; W MOVE 6B,R.50B; of the frame: W1 LADDR B.21B).
 */
static ir_expr *bytes_array2_argument(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n && n->kind == N_NAME ? n->sym : NULL;
    fsym *f = y ? find_fsym(lw, y) : NULL;
    bounds *dims = NULL;
    ir_expr *e;
    int32_t len;
    uint32_t esize;

    if (!y || y->kind != SY_VAR || !y->type ||
        (esize = array2_param_element(lw, y->type)) == 0)
    {
        refuse(lw, n, "this kind of array as an array parameter of two dimensions");
        return NULL;
    }
    if (f && f->kind == F_SLOT)
    {
        dims = &f->dims;
    }
    else if (!f && var_of(lw, y))
    {
        dims = module_dims(lw, y);
    }
    if (!dims || dims->ndims != 2)
    {
        refuse(lw, n, "an array parameter of two dimensions passed on (not measured)");
        return NULL;
    }
    if (f && esize != 1)
    {
        /* only an INTEGER array of the module is measured (AQ01) */
        refuse(lw, n, "a local INTEGER array of two dimensions as a parameter (not measured)");
        return NULL;
    }
    len = dims->hi[1] - dims->lo[1] + 1;
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    if (f)
    {
        e->a = new_local(lw, f->offset, 1);
    }
    else
    {
        e->a = new_expr(lw, IRX_VAR, 1);
        set_var(lw, e->a, y);
    }
    /* the address for the element (0, 0) of the whole array, in bytes (AQ01: m(1:3,2:5)
     * of INTEGER is passed as the address of m less (1*4+2)*4 = 24 bytes) */
    e->a->value -= ((dims->lo[0] * len) + dims->lo[1]) * (int32_t)esize;
    e->lo = dims->lo[0];
    e->hi = dims->hi[0];
    e->b = new_const(lw, dims->lo[1]);
    e->c = new_const(lw, dims->hi[1]);
    return e;
}

/* A part of an array as an argument: the descriptor of the whole array with the bounds
 * written (probe BE23). */
static ir_expr *sub_array_argument(lowerer *lw, const fe_node *n)
{
    const fe_node *arr = n->kids[0];
    ir_expr *whole;
    ir_expr *e;

    if (is_bytes_row(n))
    {
        return bytes_row_argument(lw, n);
    }
    if (arr && arr->kind == N_INDEX && is_sub_array(arr) && !is_bytes_row(arr) &&
        lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "a part of a part (measured on the ND-500 only)");
        return NULL;
    }
    if (arr && arr->kind == N_INDEX && is_sub_array(arr) && !is_bytes_row(arr))
    {
        /* A PART OF A PART, "ia(1:3)(1:2)" (RM 5003: a part is an array, and an array can
         * be cut again). `a` is the inner part, an IRX_SUB_ARR of an array data-element;
         * the back end builds the inner part's descriptor in the frame and cuts the outer
         * bounds out of it (tests/oracle/dcl K4P411, K4P412). */
        ir_expr *inner = sub_array_argument(lw, arr);
        if (!inner)
        {
            return NULL;
        }
        if (inner->kind != IRX_SUB_ARR || inner->a->kind == IRX_SUB_ARR)
        {
            refuse(lw, n, "a part of a part of a row, or a part of a part of a part");
            return NULL;
        }
        e = new_expr(lw, IRX_SUB_ARR, 4);
        e->a = inner;
        e->b = fit(lw, lower_expr(lw, n->kids[1]->kids[0]), 4);
        e->c = fit(lw, lower_expr(lw, n->kids[1]->kids[1]), 4);
        if (!e->b || !e->c)
        {
            return NULL;
        }
        return e;
    }
    if (!arr || arr->kind != N_NAME || !arr->sym || !arr->sym->type ||
        arr->sym->type->kind != TY_ARRAY)
    {
        refuse(lw, n, "a part of something that is not an array data-element");
        return NULL;
    }
    whole = array_argument(lw, arr);
    if (!whole)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_SUB_ARR, 4);
    e->a = whole->kind == IRX_ADDR_ARR ? whole->a : whole;
    e->b = fit(lw, lower_expr(lw, n->kids[1]->kids[0]), 4);
    e->c = fit(lw, lower_expr(lw, n->kids[1]->kids[1]), 4);
    if (!e->b || !e->c)
    {
        return NULL;
    }
    return e;
}

static int is_array_node(const fe_node *n)
{
    return n && (n->kind == N_STRING || (n->kind == N_NAME && n->sym && n->sym->kind == SY_VAR &&
                                         n->sym->type && n->sym->type->kind == TY_ARRAY));
}

/* MININDEX(array, dimension) and MAXINDEX: constants for an array data-element, read from
 * the descriptor for an array parameter (CP 7.1, CP 3.4 probe GEN35). */
static ir_expr *index_bound(lowerer *lw, const fe_node *call, int want_max)
{
    const fe_node *arr = call->nkids ? call->kids[0] : NULL;
    const fe_sym *y = arr && arr->kind == N_NAME ? arr->sym : NULL;
    int32_t dim = 1;
    fsym *f;
    bounds *dims = NULL;
    ir_expr *desc = ind_desc(lw, arr);

    if (desc)
    {
        /* through an array pointer: the second or third word of its descriptor (probe
         * BE20: R := address of ap, W2 := R.4B:S / R.10B:S) */
        if (call->nkids != 2 || !const_int(call->kids[1], &dim) || dim != 1)
        {
            refuse(lw, call, "this form of MININDEX / MAXINDEX");
            return NULL;
        }
        {
            ir_expr *word = desc_word_r(lw, desc, want_max ? 2 : 1);
            /* a descriptor in the frame (a parameter or local array pointer) is read as
             * the descriptor of an array parameter is: a part result from then on (shape
             * 2, below; probe AP05 f3, f4, f5) */
            if (!desc->var)
            {
                word->shape = 2;
            }
            return word;
        }
    }
    if (!y || !y->type || y->type->kind != TY_ARRAY ||
        (call->nkids > 1 && !const_int(call->kids[1], &dim)) || call->nkids > 2)
    {
        refuse(lw, call, "this form of MININDEX / MAXINDEX");
        return NULL;
    }
    f = find_fsym(lw, y);
    if (f && f->kind == F_DESC && f->desc2 && dim == 2)
    {
        /* the second dimension of an array parameter of two dimensions: the fifth and
         * the sixth word of its descriptor (PLANC-500 G, probe tests/oracle/be AQ01:
         * W2 := B.44B, W2 := B.50B with the descriptor at B.24B; PLANC-100 F, one word each,
         * tests/oracle100 RQ17: LDA ,B -166 and LDA ,B -165 with the descriptor at -172) */
        uint32_t w = fe_layout(lw->res->opt.data_layout)->frame_desc / 3u;
        ir_expr *word = new_local(lw, f->offset + (want_max ? 5u * w : 4u * w), (int)w);
        word->shape = 2; /* ir.h, ir_expr.shape: read by MININDEX / MAXINDEX */
        return word;
    }
    if (f && f->kind == F_DESC && dim == 1)
    {
        /* the second and the third word of the descriptor in the frame. A word of a
         * descriptor is a third of it: 4 bytes on the ND-500 (CP 3.4), 2 on the ND-100
         * (tests/oracle100 DA3, listing 474 and 503: LDA ,B -171, LDA ,B -170) */
        uint32_t w = fe_layout(lw->res->opt.data_layout)->frame_desc / 3u;
        ir_expr *word = new_local(lw, f->offset + (want_max ? 2u * w : w), (int)w);
        /* The mark is set for the ND-100 too since 2026-10-13: once() below reads it, and
         * PLANC-100 F keeps the limit MAXINDEX(arr,1) of a FOR in a word of its own like
         * PLANC-500 G does - "FOR k IN MININDEX(arr,1):MAXINDEX(arr,1)" is LDA ,B -171 ;
         * STA ,B k ; LDA ,B -170 ; STA ,B -162 ; COPY SA DT ; LDA ,B k ; SKP DT GRE SA, and
         * the end of the loop LDT ,B -162 (tests/oracle100 LK, listing 600-606, 625). The
         * ND-100 back end reads the mark nowhere else. */
        word->shape = 2; /* ir.h, ir_expr.shape: read by MININDEX / MAXINDEX */
        return word;
    }
    if (f)
    {
        dims = &f->dims;
    }
    else if (var_of(lw, y))
    {
        dims = module_dims(lw, y);
    }
    if (!dims || dim < 1 || dim > dims->ndims)
    {
        refuse(lw, call, "this form of MININDEX / MAXINDEX");
        return NULL;
    }
    return new_const(lw, want_max ? dims->hi[dim - 1] : dims->lo[dim - 1]);
}

/* One argument of a call of a STANDARD routine: the address of the argument goes into the CALL.
 * 0, or -1 when it is refused. */
static int lower_standard_arg(lowerer *lw, const fe_type *rt, const signature *sig, uint32_t i,
                              const fe_node *arg, ir_arg *a)
{
    const fe_type *pt = rt->params[i];

    /* the address of the argument goes into the CALL (CP 3.5). A WRITE
     * parameter needs a data-element of exactly the parameter's size; anything
     * else is passed as a value in a temporary of that size. */
    a->mode = IRA_REF;
    a->size = sig->type_size[i];
    if (sig->is_desc[i] && sig->reference)
    {
        /* an INTEGER ARRAY of a REFERENCE routine: three words built in this frame, three
         * addresses in the CALL (probe tests/oracle/be AQ05: an array of the module and
         * one of the frame, both with the lowest index 1). Other arrays: not measured. */
        a->mode = IRA_DESC;
        a->e = is_sub_array(arg) ? NULL : array_argument(lw, arg);
        if (a->e == NULL && !is_sub_array(arg))
        {
            return -1; /* array_argument said why */
        }
        if (!a->e || a->e->kind != IRX_ADDR_ARR || a->e->b || a->e->lo == 0 ||
            a->e->a->shape != 0 || (a->e->a->kind != IRX_VAR && a->e->a->kind != IRX_LOCAL))
        {
            refuse(lw, arg, "this kind of array as a parameter of a REFERENCE routine");
            return -1;
        }
        return 0;
    }
    if (sig->is_desc[i])
    {
        /* an array: the address for index 0 is the parameter (probe SA01) */
        if (is_sub_array(arg))
        {
            refuse(lw, arg, "a part of an array as a parameter of a STANDARD routine");
            return -1;
        }
        fsym *pf = arg && arg->kind == N_NAME && arg->sym ? find_fsym(lw, arg->sym) : NULL;
        if (pf && pf->kind == F_DESC && pf->one_word)
        {
            /* an array parameter of a STANDARD routine passed on: its word is
             * copied into a word of the frame (probe SA03) */
            a->e = new_expr(lw, IRX_DESC, 4);
            a->e->value = (int32_t)pf->offset;
            return 0;
        }
        a->e = array_argument(lw, arg);
        if (a->e && a->e->kind != IRX_ADDR_ARR)
        {
            refuse(lw, arg, "this kind of array as a parameter of a STANDARD routine");
            return -1;
        }
    }
    else if (sig->is_rec[i])
    {
        /* ND-100: the address of the record (probes NSL, NSQ) */
        a->e = record_argument(lw, arg);
    }
    else if (pt->access & ACC_WRITE)
    {
        a->e = lower_place(lw, arg);
        if (a->e && a->e->size != a->size)
        {
            refuse(lw, arg, "a WRITE parameter of another size than the argument");
            return -1;
        }
    }
    else if (lw->res->opt.data_layout != 100 && real_type(lw, pt))
    {
        /* a REAL or REAL8 value: its address, whatever the class of the argument is - the
         * callee reads the bytes of the parameter's type from there, no conversion is made
         * (RS30: "st8(a)" with a REAL a passes the address of a); an operation or a constant
         * goes into a temporary of its own class first */
        a->e = lower_expr(lw, arg);
        if (a->e && !a->e->real)
        {
            refuse(lw, arg, "this value as a REAL parameter of a STANDARD routine");
            return -1;
        }
        if (a->e && a->e->kind == IRX_CONST && a->e->real != (int)real_class(lw, pt))
        {
            /* a REAL literal is typed by the parameter: "st8(1.25)" is D MOVE <double>
             * into the temporary (RS33). A named constant of the other class was not
             * measured. */
            nd_double d;
            if (real_class(lw, pt) == IR_REAL_D && literal_double(lw, arg, &d, 0))
            {
                a->e = new_real8_const(lw, &d);
            }
            else
            {
                refuse(lw, arg,
                       "a REAL constant of the other floating type for a STANDARD routine (not "
                       "measured)");
                return -1;
            }
        }
    }
    else
    {
        a->e = fit(lw, lower_expr(lw, arg), a->size);
    }
    return 0;
}

/* One argument of a call: its mode, size and value in `a`. 0, or -1 when it is refused. */
static int lower_call_arg(lowerer *lw, const fe_type *rt, const signature *sig, uint32_t i,
                          const fe_node *arg, ir_arg *a)
{
    const fe_type *pt = rt->params[i];

    a->offset = sig->offset[i];
    a->size = sig->size[i];
    if (sig->standard)
    {
        return lower_standard_arg(lw, rt, sig, i, arg, a);
    }
    else if (sig->is_desc[i] == 2)
    {
        a->mode = IRA_DESC;
        a->e = bytes_array2_argument(lw, arg);
        if (!a->e)
        {
            return -1;
        }
    }
    else if (sig->is_desc[i])
    {
        a->mode = IRA_DESC;
        a->e = is_sub_array(arg) ? sub_array_argument(lw, arg) : array_argument(lw, arg);
    }
    else if (sig->is_rec[i])
    {
        /* a record, WRITE or not: its address, and nothing is copied back (CP 3.4
         * lines 34 and 35) */
        a->mode = IRA_VALUE;
        a->e = record_argument(lw, arg);
    }
    else if (pt->access & ACC_WRITE)
    {
        /* WRITE and READ WRITE: the caller copies the slot back (CP 3.2) */
        a->mode = (pt->access & ACC_READ) ? IRA_READWRITE : IRA_WRITE;
        /* a component of some bits as a WRITE or READ WRITE parameter: built for the
         * ND-500 layout (probe PKU04); the ND-100 refuses it */
        lw->bits_ok = lw->res->opt.data_layout != 100;
        a->e = lower_place(lw, arg);
        lw->bits_ok = 0;
        /* ND-100 layout: an INTEGER4 data-element is taken for a one-word WRITE parameter
         * (PLANC-100 F gives no message and copies the word back widened: probe TY09,
         * BUGS.md nd100 D4); the back end refuses the other forms */
        int wide_ok = lw->res->opt.data_layout == 100 && a->mode == IRA_WRITE && a->size == 2 &&
                      a->e && a->e->size == 4 && (a->e->kind == IRX_VAR || a->e->kind == IRX_LOCAL);
        /* Refused: a WRITE parameter of another size than the parameter. Not measured
         * (backend-2026-10-11.md section 5): how the real compiler copies a slot back
         * into a place of another size. */
        /* ND-500: a REAL data-element for a REAL8 WRITE or READ WRITE parameter and the other
         * way round: the slot is converted before the call (READ WRITE) and when it is copied
         * back, D FCONR R.24B:S,r or F DCONV R.24B:S,d (probe RD87) */
        /* ND-500: an INTEGER2 data-element of the module for the file number of OPEN: the slot
         * of four bytes goes back with W HCONV (probe FI11) */
        int file_narrow = lw->file_call && a->size == 4 && a->e && a->e->size == 2 &&
                          a->e->kind == IRX_VAR && !a->e->shape && !a->e->real;
        int mixed_ok = lw->res->opt.data_layout != 100 && a->e && a->e->real &&
                       (a->e->kind == IRX_VAR || a->e->kind == IRX_LOCAL) && !a->e->shape &&
                       ((a->e->real == IR_REAL_F && a->size == 8) ||
                        (a->e->real == IR_REAL_D && a->size == 4));
        if (a->e && (((a->e->size != a->size && !wide_ok && !mixed_ok && !file_narrow)) ||
                     (a->e->kind != IRX_VAR && a->e->kind != IRX_LOCAL && a->e->kind != IRX_ELEM &&
                      a->e->kind != IRX_AT && a->e->kind != IRX_BITFIELD)))
        {
            refuse(lw, arg,
                   "a WRITE parameter that is not a plain data-element of the "
                   "parameter's size");
            return -1;
        }
    }
    else
    {
        a->mode = IRA_VALUE;
        a->e = lower_expr(lw, arg);
        if (a->e && real_class_here(lw, pt))
        {
            /* the ND-100 too: "show8(f4)" converts the REAL (tests/oracle100 RD90) */
            a->e = coerce_real_const(lw, arg, a->e, real_class_here(lw, pt), 2);
        }
        a->e = fit(lw, a->e, a->size);
    }
    return 0;
}

/* A call (CP 3.1, 3.2): of the routine `callee`, whose heading `rt` is laid out in `sig`.
 * The kids of n from `first` on are the in-value, if the routine takes one, and the
 * parameters. */
static ir_expr *lower_call_to(lowerer *lw, const fe_node *n, const fe_type *rt,
                              const signature *sig, ir_routine *callee, uint32_t first)
{
    ir_expr *e;
    uint32_t i;
    scalar s;

    if (!sig->ok)
    {
        refuse(lw, n, "a call of a routine with this kind of heading");
        return NULL;
    }
    if (sig->no_kret && (!lw->routine || !lw->routine->is_main || lw->on_error ||
                         lw->on_assert || lw->in_handler || lw->sub_depth || lw->in_nested))
    {
        /* DOMAIN and STANDARD REFERENCE: the call is measured in the main program with no
         * handler in force only (probes dcl/K4P128, exp/QG17, QG18) */
        refuse(lw, n,
               "a call of a DOMAIN or STANDARD REFERENCE routine outside the main program "
               "or where a handler is in force");
        return NULL;
    }
    e = new_expr(lw, IRX_CALL, sig->out_size ? sig->out_size : 4);
    e->callee = callee;
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    if (sig->out_real)
    {
        e->real = sig->out_real; /* the out-value comes back in F1 (probe RP01), D1 for a REAL8 */
        note_real(lw, e->real);
    }
    else if (sig->out_size && scalar_of(lw, rt->out, &s))
    {
        e->nonneg = s.nonneg;
        e->is_bool = s.is_bool;
    }
    if (sig->in_size)
    {
        if (n->nkids <= first)
        {
            refuse(lw, n, "a call without its in-value");
            return NULL;
        }
        if (sig->in_rec) /* a record: its address in W1 (CP 3.4 line 36) */
        {
            e->a = record_argument(lw, n->kids[first]);
        }
        else
        {
            e->a = lower_expr(lw, n->kids[first]);
            if (e->a && sig->in_real)
            {
                e->a = coerce_real_const(lw, n->kids[first], e->a, sig->in_real, 2);
            }
            e->a = fit(lw, e->a, sig->in_size);
        }
        if (sig->reference && e->a && e->a->kind != IRX_CONST &&
            !(e->a->kind == IRX_VAR && e->a->shape == 0))
        {
            /* measured only with a constant and a data-element of the module (probe
             * tests/oracle/be AQ03) */
            refuse(lw, n->kids[first], "this in-value of a REFERENCE routine (not measured)");
            return NULL;
        }
        first++;
    }
    if ((int)(n->nkids - first) != sig->nparams)
    {
        refuse(lw, n, "a call with another number of parameters than the routine has");
        return NULL;
    }
    e->nargs = sig->nparams;
    e->args = fe_alloc(lw->res, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    memset(e->args, 0, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    for (i = 0; i < (uint32_t)e->nargs; i++)
    {
        if (lower_call_arg(lw, rt, sig, i, n->kids[first + i], &e->args[i]))
        {
            return NULL;
        }
    }
    return e;
}

/* A call of a routine of this module or of an imported one. */
static ir_expr *lower_call(lowerer *lw, const fe_node *n)
{
    rinfo *ri = rinfo_of(lw, n->sym);
    if (!ri)
    {
        refuse(lw, n, "a call of a routine that has no body in this module");
        return NULL;
    }
    return lower_call_to(lw, n, n->sym->type, &ri->sig, ri->ir, 0);
}

/*
 * THE FILE STANDARD ROUTINES ARE CALLS OF THE LIBRARY ROUTINES, LAID OUT LIKE ANY CALL
 *
 * Rule: OPEN, CLOSE, FILESIZE, BLOCKSIZE and the random forms of OUTPUT and INPUT are
 *   calls of a routine of PLANC-LIB, each with the frame of a routine that is not
 *   STANDARD: the parameters one after the other from B.24B (R.24B after R := B.10B), an
 *   array as its 12-byte descriptor, the in-value in W1 and the out-value in W1 behind
 *   the call, and the error exit (IF K RET) after it.
 *     OPEN(f,access,name,type)   #OPFI   f WRITE (stored from R.24B:S after the call),
 *                                        three BYTES arrays (R.30B, R.44B, R.60B)
 *     CLOSE(f)                   #CLFI   f by value
 *     FILESIZE(f)                #FILO   f by value; the size in W1
 *     n BLOCKSIZE(f)             #BLACK  f by value, n in W1
 *     OUTPUT(f,rec,array)        #UTFI   f and the record number by value, the array
 *                                        (R.34B); the count in W1
 *     INPUT(f,rec,array)         #INFI   the same
 * Why: that is what PLANC-500 G writes; a file number is not changed by anything but OPEN.
 * Evidence: PLANC-500 G, tests/oracle/file FI01 (OPEN, constants), FI02 (CLOSE), FI03
 *   (FILESIZE), FI04 (BLOCKSIZE), FI05 and FI06 (OUTPUT and INPUT with a record number),
 *   FI07 (CLOSE of a constant, an INTEGER2 and an array element), FI08 (OPEN with BYTES
 *   variables, INTEGER2 and an array element as the file number), FI09, FI10.
 * Limit: the file number of OPEN must be a data-element of four bytes (an INTEGER2 gets an
 *   H WCONV copy-back in the real object; the general WRITE rule refuses it by name). The
 *   host back end refuses a unit that uses them (planc.c).
 * ND-100: PLANC-100 F makes OPEN and CLOSE ordinary calls too, of 5OPFI and 5CLFI in
 *   PLANC-1BANK (the '#' of the PLANC-LIB name is a '5'): the file number a WRITE parameter
 *   in word 6 of the new element (nothing stored before the call, LDX ,B -176 ; LDA ,X 6 ;
 *   STA place after JPL I (5ERET), the three texts as descriptors in words 7, 12 and 15 (octal);
 *   CLOSE the number by value in word 6 (tests/oracle100 FO2, real object
 *   tests/nd100-golden/FO2.BRF). FILESIZE, BLOCKSIZE and OUTPUT / INPUT with a record
 *   number are ordinary calls of 5FILO, 5BLACK, 5UTFI and 5INFI the same way: the file number
 *   in word 6, the record number in word 7, the BYTES descriptor in words 10-12 (octal); the
 *   in-value of BLOCKSIZE in A after the parameters; the count of 5UTFI / 5INFI in A; the
 *   size of 5FILO in A,D, 32 bits (tests/oracle100 FO3, FO4; real objects in
 *   tests/nd100-golden). PLANC-100 F refuses an INTEGER ARRAY as the array of OUTPUT / INPUT
 *   with a record number: ILLEGAL DATA TYPE (measured on the first FO4, 2026-11-23).
 *   SINTRAN III and nd500x differ for FILESIZE after random writes and for CLOSE of a
 *   number that was never opened (BUGS.md B10, docs/real-compiler-faults.md).
 */
typedef struct
{
    const char *key;    /* the predeclared word, cut to ten characters */
    const char *lib;    /* the library routine, as the ALIAS names it */
    const char *params; /* W: INTEGER WRITE, I: INTEGER, B: BYTES array */
    int in;             /* the routine takes an in-value */
    int out;            /* the routine has an out-value */
} file_routine;

static const file_routine file_routines[] = {{"OPEN", "#OPFI", "WBBB", 0, 0},
                                             {"CLOSE", "#CLFI", "I", 0, 0},
                                             {"FILESIZE", "#FILO", "I", 0, 1},
                                             {"BLOCKSIZE", "#BLACK", "I", 1, 0},
                                             {"OUTPUT", "#UTFI", "IIB", 0, 1},
                                             {"INPUT", "#INFI", "IIB", 0, 1}};

/* The OUTPUT or INPUT with a record number: no format text, a number, an array. */
static int is_random_io(const fe_node *n)
{
    return n->nkids == 3 && n->kids[0] && n->kids[1] && n->kids[1]->kind != N_STRING &&
           !is_array_node(n->kids[1]) && n->kids[2] && is_array_node(n->kids[2]);
}

/* 1 when the standard call n is OPEN, CLOSE, FILESIZE, BLOCKSIZE or OUTPUT / INPUT with a record
 * number. */
static int is_file_call(const fe_node *n)
{
    const char *key = n->sym->key;
    return strcmp(key, "OPEN") == 0 || strcmp(key, "CLOSE") == 0 || strcmp(key, "FILESIZE") == 0 ||
           strcmp(key, "BLOCKSIZE") == 0 ||
           ((strcmp(key, "OUTPUT") == 0 || strcmp(key, "INPUT") == 0) && is_random_io(n));
}

/* The call of a file standard routine, or NULL after a refusal. `n` is an N_CALL of one of the
 * predeclared words above. */
static ir_expr *lower_file_call(lowerer *lw, const fe_node *n)
{
    const file_routine *fr = NULL;
    const char *lib;
    fe_type *tv;
    fe_type *ti;
    fe_type *tw;
    fe_type *tb;
    fe_type *ta;
    fe_type *rt;
    signature sig;
    ir_routine *callee = NULL;
    ir_expr *call;
    size_t i;
    size_t len;

    for (i = 0; i < sizeof file_routines / sizeof file_routines[0]; i++)
    {
        if (strcmp(file_routines[i].key, n->sym->key) == 0)
        {
            fr = &file_routines[i];
        }
    }
    if (!fr)
    {
        refuse(lw, n, "this standard routine");
        return NULL;
    }
    if (lw->res->opt.data_layout == 100 && strcmp(fr->params, "IIB") == 0 && n->kids[2]->type &&
        n->kids[2]->type->kind == TY_ARRAY && n->kids[2]->type->base &&
        n->kids[2]->type->base->kind != TY_BYTE)
    {
        /* PLANC-100 F: ILLEGAL DATA TYPE "OUTPUT" / "INPUT" for an INTEGER ARRAY
         * (tests/oracle100 FO5); the message itself is not given here (BUGS.md nd100 D47) */
        refuse(lw, n, "OUTPUT / INPUT with a record number of an array that is not BYTES "
                      "(PLANC-100 F: ILLEGAL DATA TYPE)");
        return NULL;
    }
    tv = fe_alloc(lw->res, sizeof *tv);
    ti = fe_alloc(lw->res, sizeof *ti);
    tw = fe_alloc(lw->res, sizeof *tw);
    tb = fe_alloc(lw->res, sizeof *tb);
    ta = fe_alloc(lw->res, sizeof *ta);
    rt = fe_alloc(lw->res, sizeof *rt);
    memset(tv, 0, sizeof *tv);
    memset(ti, 0, sizeof *ti);
    memset(tb, 0, sizeof *tb);
    memset(ta, 0, sizeof *ta);
    memset(rt, 0, sizeof *rt);
    tv->kind = TY_VOID;
    ti->kind = TY_INTEGER;
    *tw = *ti;
    tw->access = ACC_WRITE;
    tb->kind = TY_BYTE;
    ta->kind = TY_ARRAY;
    ta->base = tb;
    len = strlen(fr->params);
    rt->kind = TY_ROUTINE;
    rt->in = fr->in ? ti : tv;
    rt->out = fr->out ? ti : tv;
    if (fr->out && lw->res->opt.data_layout == 100 && strcmp(fr->key, "FILESIZE") == 0)
    {
        /* PLANC-100 F: 5FILO gives the size in A,D (32 bits): COPY SD DA ; STA n for an
         * INTEGER, STD big for an INTEGER4 (tests/oracle100 FO3) */
        fe_type *t4 = fe_alloc(lw->res, sizeof *t4);
        memset(t4, 0, sizeof *t4);
        t4->kind = TY_INTEGER;
        t4->bits = 32;
        rt->out = t4;
    }
    rt->nparams = (int)len;
    rt->params = fe_alloc(lw->res, len * sizeof *rt->params);
    for (i = 0; i < len; i++)
    {
        rt->params[i] = fr->params[i] == 'W' ? tw : fr->params[i] == 'B' ? ta : ti;
    }
    lay_out_signature(lw, rt, frame_head(lw), &sig);
    /* the symbol in the library of the target: "#OPFI" in PLANC-LIB, "5OPFI" in PLANC-1BANK
     * (FO2) */
    lib = fr->lib;
    if (lw->res->opt.data_layout == 100)
    {
        char *l = fe_alloc(lw->res, strlen(fr->lib) + 1);
        strcpy(l, fr->lib);
        l[0] = '5';
        lib = l;
    }
    for (i = 0; i < lw->unit->nroutines; i++)
    {
        if (lw->unit->routines[i].external && lw->unit->routines[i].alias &&
            strcmp(lw->unit->routines[i].alias, lib) == 0)
        {
            callee = &lw->unit->routines[i];
        }
    }
    if (!callee)
    {
        callee = &lw->unit->routines[lw->unit->nroutines++];
        memset(callee, 0, sizeof *callee);
        callee->name = fr->lib + 1;
        callee->alias = lib;
        callee->library = 1;
        callee->external = 1;
        callee->in_slot = -1;
        callee->in_size = sig.in_size;
        callee->out_size = sig.out_size;
        lw->unit->uses_file_lib = 1;
    }
    lw->file_call = 1;
    call = lower_call_to(lw, n, rt, &sig, callee, 0);
    lw->file_call = 0;
    return call;
}

/* A call through a routine pointer: IND(rp)(parameters) (R-074; CP 3.5 line 36, probe
 * BE19). kids[0] of n is what is called - "IND(pointer)" - and its type is the routine
 * type, which says where the parameters go; the rest are the parameters. */
static ir_expr *lower_pointer_call(lowerer *lw, const fe_node *n)
{
    /* "IND(rp)" with no parameter list is the call itself: n is the IND node */
    const int bare = n->sym && n->sym->std && strcmp(n->sym->key, "IND") == 0;
    const fe_node *what = bare ? n : n->nkids ? n->kids[0] : NULL;
    const fe_type *rt = what ? what->type : NULL;
    signature sig;
    ir_routine *shape;
    ir_expr *e;
    ir_expr *ptr;

    if (!rt || rt->kind != TY_ROUTINE || what->kind != N_CALL || !what->sym || !what->sym->std ||
        strcmp(what->sym->key, "IND") != 0 || what->nkids != 1)
    {
        refuse(lw, n, "this form of a call through a routine pointer");
        return NULL;
    }
    lay_out_signature(lw, rt, frame_head(lw), &sig);
    if (sig.ok && sig.in_size)
    {
        /* not measured: CP 13, "routine pointers" with an in-value */
        refuse(lw, n, "a call through a routine pointer with an in-value");
        return NULL;
    }
    if (sig.reference)
    {
        /* not measured: a pointer to a REFERENCE routine (BUGS.md C22) */
        refuse(lw, n, "a call through a pointer to a REFERENCE routine");
        return NULL;
    }
    ptr = lower_expr(lw, what->kids[0]);
    if (!ptr)
    {
        return NULL;
    }
    shape = fe_alloc(lw->res, sizeof *shape);
    memset(shape, 0, sizeof *shape);
    shape->in_slot = -1;
    shape->out_size = sig.out_size;
    shape->in_real = sig.in_real;
    shape->out_real = sig.out_real;
    shape->standard = sig.standard;
    e = lower_call_to(lw, n, rt, &sig, shape, 1);
    if (e)
    {
        e->b = fit(lw, ptr, 4);
    }
    return e;
}

/* ---- sets ---------------------------------------------------------------------------
 *
 * A set is a row of bits, one per value of the member type, the first member in the top
 * bit of the first byte (CP 1.2). As the real compiler does (CP 9.2), a set of four bytes
 * is handled as a word - AND, OR, XOR, the store and the compare are the word
 * instructions - and a longer set byte by byte in a loop, into a temporary of the frame.
 * So a set VALUE is here
 *     for a set of 4 bytes     an expression of 4 bytes
 *     for a longer set         a place (IRX_VAR or IRX_LOCAL) where its bytes lie
 */

/* The set type of an expression, or NULL if it is no set: a set data-element, a set
 * constant "type ( members )", or AND, OR, XOR, NOT of sets (RM 5700-5760). */
static const fe_type *set_type_of(const fe_node *n)
{
    if (!n)
    {
        return NULL;
    }
    if (n->kind == N_NAME)
    {
        return n->sym && n->sym->kind == SY_VAR && n->sym->type && n->sym->type->kind == TY_SET
                   ? n->sym->type
                   : NULL;
    }
    if (n->kind == N_LIST)
    {
        return n->type && n->type->kind == TY_SET ? n->type : NULL;
    }
    if (n->kind == N_CALL && n->sym && n->sym->std)
    {
        const char *k = n->sym->key;
        if (n->nkids == 2 && (!strcmp(k, "AND") || !strcmp(k, "OR") || !strcmp(k, "XOR")))
        {
            const fe_type *t = set_type_of(n->kids[0]);
            return t ? t : set_type_of(n->kids[1]);
        }
        if (n->nkids == 1 && !strcmp(k, "NOT"))
        {
            return set_type_of(n->kids[0]);
        }
    }
    return NULL;
}

/* The bits of a list of members that are known at compile time: single values and
 * "lo : hi" (RM 5755-5790). `bits` is how many the set has room for. */
static int set_image(const fe_node *list, uint32_t bits, uint8_t *image)
{
    uint32_t k;
    for (k = 0; k < list->nkids; k++)
    {
        const fe_node *m = list->kids[k];
        int32_t lo;
        int32_t hi;
        int32_t v;
        if (m && m->kind == N_TYPE)
        {
            continue; /* the type before the members */
        }
        if (m && m->kind == N_RANGE && m->nkids == 2)
        {
            if (!const_int(m->kids[0], &lo) || !const_int(m->kids[1], &hi))
            {
                return 0;
            }
        }
        else if (const_int(m, &lo))
        {
            hi = lo;
        }
        else
        {
            return 0;
        }
        /* A member the set has no bit for is refused here. The real compiler takes
         * "(41)" for a set of (0:40) and "s3 (1, 7)" for (0:3) with no message, and
         * warns SET MEMBER OVERLAP only below 0 or above 255 (probes DCL57, DCL38;
         * docs/measurements/types-2026-10-12.md section 2). Which bits it then writes
         * was not measured, so no image is made up for it. */
        if (lo < 0 || hi >= (int32_t)bits)
        {
            return 0;
        }
        for (v = lo; v <= hi; v++)
        {
            image[v / 8] |= (uint8_t)(0x80u >> (v % 8));
        }
    }
    return 1;
}

/* A constant of several bytes that has no name in the source: it gets room after the
 * data-elements of the module (CP 9.2: "a set constant in a statement is a word in the
 * data area after the code"). */
static ir_var *hidden_var(lowerer *lw, const uint8_t *image, uint32_t size)
{
    ir_unit *u = lw->unit;
    ir_var *v;
    char *name;
    if (u->nvars >= lw->room)
    {
        return NULL;
    }
    v = &u->vars[u->nvars];
    lw->syms[u->nvars++] = NULL;
    memset(v, 0, sizeof *v);
    name = fe_alloc(lw->res, 24);
    /* no name of the source starts with a digit */
    snprintf(name, 24, "0C%" PRIu64, (uint64_t)u->nvars);
    v->name = name;
    v->offset = align_up(u->data_size, 4);
    v->size = v->count = size;
    v->elem_size = 1;
    v->init = image;
    v->nameless = 1; /* ir.h: the ND-500 back end puts it with the
                                           literals of its routine */
    u->data_size = v->offset + size;
    return v;
}

/*
 * AND, OR, XOR, NOT OF SETS OF MORE THAN ONE WORD: ONE NODE, TWO TEMPORARY WORDS OF THE POOL
 *
 * Rule: "a op b" on sets longer than 4 bytes is one statement, IRX_SETOP (ir.h): the back
 *   end writes the loop over the bytes (CP 9.2 line 27: W STZ index; W2 := index; back:
 *   BY1 := a(W2); BY1 OR b(W2); BY1 =: temp(W2); W LOOPI index,7B,back). The count of the
 *   loop and the bytes of the result are two words of the frame that are made HERE and told
 *   to the back end as IRH_SET_TEMP, in the order PLANC-500 G takes them: the result first,
 *   the count behind it (probes SQ01 to SQ26; the count is free again behind the loop,
 *   val_setop). The statement that uses the result (the store, the relation, the
 *   test of a member) keeps the pool, so these words are not given back before it ran.
 * Why: PLANC-500 G takes both from its pool of temporaries and gives them back at the
 *   start of the next source statement (probe BE22: every statement with a set operator
 *   has the count at B.24B and the result at B.30B; the stack demand of the routine is
 *   50B, ours was 314B when every operator had words of its own for good).
 * Limit: nested operators ("a OR b AND c") take their words in the order the inner one
 *   is made - not measured against the real compiler.
 */
static ir_expr *set_op(lowerer *lw, const fe_node *at, int op, const ir_expr *a, const ir_expr *b,
                       uint32_t bytes)
{
    uint32_t io;
    uint32_t dd;
    ir_hidden *h;
    ir_hidden *h1 = NULL;
    ir_hidden *h2 = NULL;
    ir_expr *x;
    ir_expr *dst;
    ir_stmt *s;

    /* The result is taken first, the count behind it (probes SQ01 to SQ26: with an empty
     * pool the result lies at B.24B and the count at B.24B plus the size of the result). */
    dd = frame_alloc(lw, bytes, 4);
    note_hidden(lw, IRH_SET_TEMP, dd, bytes, NULL);
    io = frame_alloc(lw, 4, 4);
    note_hidden(lw, IRH_SET_TEMP, io, 4, NULL);
    for (h = lw->routine->hidden; h; h = h->next)
    {
        h1 = h2; /* the last two of the list */
        h2 = h;
    }
    dst = new_local(lw, dd, 1);
    x = new_expr(lw, IRX_SETOP, 4);
    x->a = copy_expr(lw, a);
    if (b)
    {
        x->b = copy_expr(lw, b);
    }
    x->c = copy_expr(lw, dst);
    x->value = op;
    x->lo = (int32_t)bytes;
    x->hi = (int32_t)io;
    s = emit(lw, IRS_EVAL, at);
    s->e = x;
    if (h1)
    {
        h1->at = s;
    }
    if (h2)
    {
        h2->at = s;
    }
    lw->keep_next = 1;
    return dst;
}

/* NOT of a set of one word (an enumeration set also keeps only the members there are). */
static ir_expr *set_invert_word(lowerer *lw, ir_expr *a, int is_enum, uint32_t members)
{
    ir_expr *e;
    /* A SET OF ENUMERATION VALUES: W4 INV, then W4 AND mask of the members there
     * are (CP 9.2 line 19: +37600000000B for 7 members). A SET OF NUMBERS THAT
     * FITS IN ONE WORD: W4 INV alone, all 32 bits turned and no mask - the
     * bits past the last member come out set (probes SL01 and SL07, set from 1
     * on; the same code for a set from 0 on, SM01 and SM07). A longer set is
     * turned in all its bytes (probe BE22). */
    ir_expr *inv = new_expr(lw, IRX_INV, 4);
    if (!is_enum)
    {
        inv->a = a;
        return inv;
    }
    inv->a = a;
    e = new_expr(lw, IRX_AND, 4);
    e->a = inv;
    e->b =
        new_const(lw, (int32_t)(members >= 32 ? 0xffffffffu : ~(0xffffffffu >> members)));
    return e;
}

/* A set constant: a word or a block in the data area. */
static ir_expr *set_constant(lowerer *lw, const fe_node *n, uint32_t bytes, int word)
{
    ir_expr *e;
    uint8_t *image = fe_alloc(lw->res, bytes);
    ir_var *v;
    memset(image, 0, bytes);
    if (!set_image(n, bytes * 8, image))
    {
        refuse(lw, n,
               "a set constant with a member that is not known at compile time "
               "or lies outside the set");
        return NULL;
    }
    /*
     * A SET CONSTANT OF ONE WORD IS A WORD IN THE DATA AREA TOO
     *
     * Rule: "nset (1, 2)" in a statement is a constant without a name in the data
     *   area whatever its size - four bytes for a set of up to 32 members.
     * Why: PLANC-500 G never writes such a constant into the instruction: "s3 (1, 7)
     *   =: s" is W MOVE literal,s with the word 10100000000B behind the data-elements,
     *   and the empty set "dset () =: u" is a word of zeros that is moved, not W STZ.
     *   This stood as "one word: a constant in the instruction" (new_const) from a
     *   reading of CP 9.2 line 30; the program was one byte longer and the data area
     *   four bytes shorter for every such constant.
     * Evidence: tests/oracle/dcl DCL38 line 15 (program 53B, data 2334B); tests/oracle/be
     *   BE21 lines 26, 48, 59, 73; SC01 (the same constant twice is two words); SC02
     *   line 15 ("3 IN nset (1, 3)" is BI TEST literal(W2)).
     * Limit: the ND-500 sizes only - sets are not measured on the ND-100 and are
     *   refused there before this place (set_shape, layout.inc set_word 0).
     */
    v = hidden_var(lw, image, bytes);
    if (!v)
    {
        lw->failed = 1;
        return NULL;
    }
    e = new_expr(lw, IRX_VAR, word ? 4 : 1);
    e->var = v;
    return e;
}

/* The value of a set expression of `bytes` bytes - see the note above for its form. */
static ir_expr *set_value(lowerer *lw, const fe_node *n, uint32_t bytes)
{
    const fe_type *t = set_type_of(n);
    uint32_t b2 = 0;
    uint32_t members = 0;
    int is_enum = 0;
    /* a set of one word is a word value on the ND-500 only; on the ND-100 every set is a
     * block of words (IRX_COPY, IRX_BIT; probes tests/oracle100 SU02 to SU04) */
    int nd100 = lw->res->opt.data_layout == 100;
    int word = bytes == 4 && !nd100;
    ir_expr *e;
    ir_expr *a;
    ir_expr *b;
    ir_expr_kind kind;

    if (!t || !set_shape_lw(lw, t, &b2, &members, &is_enum) || b2 != bytes)
    {
        refuse(lw, n, "this kind of set, or sets of two sizes in one expression");
        return NULL;
    }
    if (nd100 && (n->kind != N_NAME || find_fsym(lw, n->sym) != NULL))
    {
        /* measured on PLANC-100 F: a set data-element of the module only (SU01 to SU04) */
        refuse(lw, n,
               "on the ND-100 a set that is not a data-element of the module (a set "
               "constant, NOT, AND, OR, XOR, a local or a parameter: not measured)");
        return NULL;
    }
    if (n->kind == N_NAME)
    {
        fsym *f = find_fsym(lw, n->sym);
        if (f && f->kind == F_SLOT && !f->dims.ndims)
        {
            return new_local(lw, f->offset, word ? 4 : 1);
        }
        if (!f && n->sym->placed && n->sym->count == 1 && var_of(lw, n->sym))
        {
            e = new_expr(lw, IRX_VAR, word ? 4 : 1);
            set_var(lw, e, n->sym);
            return e;
        }
        refuse(lw, n, "this kind of set data-element");
        return NULL;
    }
    if (n->kind == N_LIST)
    {
        return set_constant(lw, n, bytes, word);
    }
    a = set_value(lw, n->kids[0], bytes);
    if (!a)
    {
        return NULL;
    }
    if (n->nkids == 1)
    { /* NOT */
        if (word)
        {
            return set_invert_word(lw, a, is_enum, members);
        }
        return set_op(lw, n, 3, a, NULL, bytes);
    }
    b = set_value(lw, n->kids[1], bytes);
    if (!b)
    {
        return NULL;
    }
    kind = n->sym->key[0] == 'A' ? IRX_AND : n->sym->key[0] == 'O' ? IRX_OR : IRX_XOR;
    if (word)
    {
        e = new_expr(lw, kind, 4);
        e->a = a;
        e->b = b;
        return e;
    }
    return set_op(lw, n, kind == IRX_AND ? 0 : kind == IRX_OR ? 1 : 2, a, b, bytes);
}

/* A set data-element of the module (no local, no parameter) as a one-word value of the
 * ND-100, or NULL without a message. */
static ir_expr *set_word100_name(lowerer *lw, const fe_node *n, int sz)
{
    ir_expr *e;
    if (n->kind != N_NAME || find_fsym(lw, n->sym) != NULL || !n->sym->placed ||
        n->sym->count != 1 || !var_of(lw, n->sym))
    {
        return NULL;
    }
    e = new_expr(lw, IRX_VAR, sz);
    set_var(lw, e, n->sym);
    return e;
}

/*
 * RULE: on the ND-100 AND, OR and XOR of two set data-elements of the module of ONE word
 * are the word instructions on the two words: "early OR middle =: either" (sets of seven
 * days) is LDA I early ; ORA I middle ; STA I either.
 * WHY: PLANC-100 F, tutorial T1310 (measured 2026-12-23); AND and XOR in SX07.
 * RULE: a set of TWO words is the same with the 32-bit word operators (emit100_long.inc):
 * "picked OR odds =: picked" (0:31) is LDD I picked ; COPY SD DT ; COPY SA DL ; LDD I odds ;
 * RORA ST DD ; RORA SL DA ; STD I picked (T1303).
 * RULE: NOT of a one-word set turns all 16 bits of the word, also the bits behind the last
 * member: "NOT early =: mine" is LDA I early ; COPY CM1 SA DA ; STA I mine, "NOT early AND
 * week" the same and AND I week (T1302; the relations shift the bits behind the last member
 * out before they compare, emit100_set.inc set_cond_jump, so they are not seen there).
 * LIMIT: one or two words (a set of up to 32 members), the operands data-elements of the
 * module or such values, the target a data-element of the module, as a statement "value
 * =: c" or the set of IN (one word). NOT of two words, a set constant beside them, a longer
 * set were not measured and stay refused (set_value).
 * Returns the value, or NULL without a message when n is not that shape.
 */
static ir_expr *set_word100_val(lowerer *lw, const fe_node *n, int sz)
{
    ir_expr *a;
    ir_expr *b;
    ir_expr *e;
    char k;
    if (n->kind == N_NAME)
    {
        return set_word100_name(lw, n, sz);
    }
    if (n->kind == N_LIST || n->sym == NULL || n->nkids < 1 || n->nkids > 2)
    {
        return NULL;
    }
    k = n->sym->key[0];
    if (n->nkids == 1)
    {
        if (k != 'N' || sz != 2)
        {
            return NULL;
        }
        a = set_word100_val(lw, n->kids[0], sz);
        if (!a)
        {
            return NULL;
        }
        e = new_expr(lw, IRX_INV, 2);
        e->a = a;
        return e;
    }
    if (k != 'A' && k != 'O' && k != 'X')
    {
        return NULL;
    }
    a = set_word100_val(lw, n->kids[0], sz);
    b = a ? set_word100_val(lw, n->kids[1], sz) : NULL;
    if (!a || !b)
    {
        return NULL;
    }
    e = new_expr(lw, k == 'A' ? IRX_AND : k == 'O' ? IRX_OR : IRX_XOR, sz);
    e->a = a;
    e->b = b;
    return e;
}

/* A set of one or two words on the ND-100 worked out by AND, OR, XOR, NOT (the rules at
 * set_word100_val), or NULL without a message. */
static ir_expr *set_word100_op(lowerer *lw, const fe_node *n, uint32_t bytes)
{
    if (lw->res->opt.data_layout != 100 || (bytes != 2 && bytes != 4) || n->kind == N_NAME ||
        n->kind == N_LIST)
    {
        return NULL;
    }
    return set_word100_val(lw, n, (int)bytes);
}

/* "set-value =: set data-element" as a statement: a word store, or a block move for a
 * longer set (CP 9.2 lines 20, 28). */
static void lower_set_store(lowerer *lw, const fe_node *st)
{
    const fe_type *t = set_type_of(st->kids[1]);
    uint32_t bytes = 0;
    uint32_t members;
    int is_enum;
    ir_expr *v;
    ir_expr *dst;
    ir_expr *x;
    if (!set_shape_lw(lw, t, &bytes, &members, &is_enum))
    {
        refuse(lw, st, "this kind of set");
        return;
    }
    if (!set_type_of(st->kids[0]))
    {
        refuse(lw, st, "a store of something that is not a set into a set");
        return;
    }
    if (lw->res->opt.data_layout == 100 && st->kids[0]->kind == N_LIST &&
        (bytes == 2 || bytes == 4))
    {
        /* the ND-100: a set constant of one or two words is a row of words behind the
         * routine, as a text (emit100_rec.inc, rec_copy; tutorial T1303) */
        uint8_t *image = fe_alloc(lw->res, bytes);
        ir_unit *u = lw->unit;
        ir_string *ss;
        dst = set_word100_name(lw, st->kids[1], (int)bytes);
        if (image == NULL || dst == NULL)
        {
            refuse(lw, st, "a set constant stored into a set that is not a data-element of "
                           "the module (the ND-100, not measured)");
            return;
        }
        memset(image, 0, bytes);
        if (!set_image(st->kids[0], bytes * 8, image))
        {
            refuse(lw, st->kids[0],
                   "a set constant with a member that is not known at compile time "
                   "or lies outside the set");
            return;
        }
        ss = fe_alloc(lw->res, (u->nstrings + 1) * sizeof *ss);
        if (ss == NULL)
        {
            lw->failed = 1;
            return;
        }
        if (u->nstrings)
        {
            memcpy(ss, u->strings, u->nstrings * sizeof *ss);
        }
        ss[u->nstrings].text = (const char *)image;
        ss[u->nstrings].len = bytes;
        u->strings = ss;
        v = new_expr(lw, IRX_ADDR_STR, 4);
        v->value = (int32_t)u->nstrings++;
        dst->size = 1; /* a block of words, as every set store of the ND-100 */
        x = new_expr(lw, IRX_COPY, 4);
        x->a = v;
        x->b = dst;
        x->value = (int32_t)bytes;
        emit(lw, IRS_EVAL, st)->e = x;
        return;
    }
    v = set_word100_op(lw, st->kids[0], bytes);
    if (v != NULL)
    {
        dst = set_word100_name(lw, st->kids[1], (int)bytes);
        if (dst != NULL)
        {
            emit_store(lw, v, dst, st); /* the ND-100, one word: set_word100_op */
            return;
        }
    }
    v = set_value(lw, st->kids[0], bytes);
    dst = set_value(lw, st->kids[1], bytes);
    if (!v || !dst)
    {
        return;
    }
    if (bytes == 4 && lw->res->opt.data_layout != 100)
    {
        emit_store(lw, v, dst, st);
    }
    else
    {
        /* the ND-100: every set, one word too, is copied as a record of that many words is
         * (SU02: LDA I / STA I, LDD I / STD I, the loop SAX n-1 ... JPC) */
        x = new_expr(lw, IRX_COPY, 4);
        x->a = v;
        x->b = dst;
        x->value = (int32_t)bytes;
        emit(lw, IRS_EVAL, st)->e = x;
    }
}

static ir_expr *bool_op(lowerer *lw, ir_expr_kind kind, ir_expr *a, ir_expr *b)
{
    ir_expr *e = new_expr(lw, kind, 4);
    e->a = a;
    e->b = b;
    e->is_bool = 1;
    return e;
}

/* A relation between two sets (RM 5630-5645): = and >< compare the members, <= and >=
 * ask for a subset, < and > for a subset that is not the whole.
 *
 * EVERY SET RELATION IS A LOOP OVER THE BYTES, A SET OF ONE WORD TOO
 *
 * Rule: "week = wend", "u <= week" and the other relations on two sets are one node,
 *   IRX_SETREL (ir.h); the back end writes the byte loop (W STZ flag; W STZ index;
 *   W2 := index; BY1 := a(W2); BY3 := b(W2); BY1 COMP BY3; IF >< GO; W LOOPI
 *   index,n-1B,back) whatever the size of the set. Only AND, OR, XOR, NOT and the store
 *   are word instructions for a set of 4 bytes.
 * Why: PLANC-500 G. Until round thirteen a set of 4 bytes was compared as one word here
 *   ("W COMP2 a,b"), and a longer one by a loop of statements that was not the real
 *   code (a compare of two elements with the right one loaded first, and a flag worked
 *   out with BNOT).
 * Evidence: tests/oracle/be BE21, lines 49 to 67 and BE22 lines 47 to 57: every relation
 *   of two sets, four bytes or eight, ends with "D LOOPI index,3B,.." or ",7B,..".
 * Limit: the two sets stay in the order the source wrote them; ">=" and ">" are not
 *   turned round (the real code loads the left set first and ANDs the other way:
 *   "BY1 AND BY3").
 */
static ir_expr *set_relation(lowerer *lw, const fe_node *n)
{
    const fe_type *t = set_type_of(n->kids[0]);
    uint32_t bytes = 0;
    uint32_t members;
    int is_enum;
    ir_expr *a;
    ir_expr *b;
    ir_expr *e;

    if (!t)
    {
        t = set_type_of(n->kids[1]);
    }
    /* the ND-100: two set data-elements of the module of one word (emit100_set.inc,
     * set_cond_jump; tutorial T1302). lo = 2 bytes, hi = the number of members. */
    if (lw->res->opt.data_layout == 100 && set_type_of(n->kids[0]) && set_type_of(n->kids[1]) &&
        set_shape_lw(lw, t, &bytes, &members, &is_enum) && bytes == 2)
    {
        a = set_word100_name(lw, n->kids[0], 2);
        b = set_word100_name(lw, n->kids[1], 2);
        if (a && b)
        {
            e = new_expr(lw, IRX_SETREL, 2); /* one word: a BOOLEAN of the ND-100 */
            e->a = a;
            e->b = b;
            e->lo = 2;
            e->hi = (int32_t)members;
            e->is_bool = 1;
            e->value = n->op == PLANC_OP_EQ   ? 0
                       : n->op == PLANC_OP_NE ? 1
                       : n->op == PLANC_OP_LE ? 2
                       : n->op == PLANC_OP_LT ? 3
                       : n->op == PLANC_OP_GE ? 4
                                              : 5;
            return e;
        }
    }
    if (!set_shape(t, &bytes, &members, &is_enum) || !set_type_of(n->kids[0]) ||
        !set_type_of(n->kids[1]))
    {
        refuse(lw, n, "a relation between a set and something that is not a set");
        return NULL;
    }
    a = set_value(lw, n->kids[0], bytes);
    b = set_value(lw, n->kids[1], bytes);
    if (!a || !b)
    {
        return NULL;
    }
    /* A set of one word that was worked out ("week AND v = u") stays a value: the back end
     * works it out into a register and stores it into a temporary of the pool in front of
     * the loop, beside the flag and the count (ir.h, IRX_SETREL; probe tests/oracle/be NH06).
     * A constant set is a place already (set_constant). */
    e = new_expr(lw, IRX_SETREL, 4);
    e->a = a;
    e->b = b;
    e->lo = (int32_t)bytes;
    e->is_bool = 1;
    switch (n->op)
    {
    case PLANC_OP_EQ:
        e->value = 0;
        break;
    case PLANC_OP_NE:
        e->value = 1;
        break;
    case PLANC_OP_LE:
        e->value = 2;
        break;
    case PLANC_OP_LT:
        e->value = 3;
        break;
    case PLANC_OP_GE:
        e->value = 4;
        break;
    default:
        e->value = 5;
        break;
    }
    return e;
}

/* The bit of a set that stands for a member: the set must lie in storage. */
static ir_expr *set_bit(lowerer *lw, const fe_node *set, const fe_node *member)
{
    const fe_type *t = set_type_of(set);
    uint32_t bytes = 0;
    uint32_t members;
    int is_enum;
    ir_expr *s;
    ir_expr *x;
    ir_expr *e;

    if (!set_shape_lw(lw, t, &bytes, &members, &is_enum))
    {
        refuse(lw, set, "this kind of set");
        return NULL;
    }
    x = lower_expr(lw, member);
    /* the ND-100: a one-word set worked out by AND, OR, XOR, NOT stays a value; the back
     * end keeps it in a word for waiting values (emit100_set.inc, set_in; T1311) */
    s = set_word100_op(lw, set, bytes);
    if (s == NULL)
    {
        s = set_value(lw, set, bytes);
    }
    if (!x || !s)
    {
        return NULL;
    }
    if (s->kind != IRX_VAR && s->kind != IRX_LOCAL && lw->res->opt.data_layout != 100)
    {
        /* a set that was worked out: into a word of the frame, whose bytes lie as the
         * set's do (the machine stores the high byte first) */
        ir_expr *slot = new_local(lw, frame_alloc(lw, 4, 4), 4);
        emit_store(lw, s, slot, set);
        s = slot;
    }
    if (lw->res->opt.data_layout == 100)
    {
        /* the ND-100: the member is a 16-bit value, IN a BOOLEAN of one word (SU03, SU04) */
        e = new_expr(lw, IRX_BIT, 2);
        e->a = s;
        e->b = fit(lw, x, 2);
        e->is_bool = 1;
        e->value = is_enum ? 4 : 1;
        return e;
    }
    e = new_expr(lw, IRX_BIT, 4);
    e->a = s;
    e->b = fit(lw, x, 4);
    e->is_bool = 1;
    /* ir.h, IRX_BIT: are the members enumeration values (4) or numbers (1)? A back end
     * for the ND-500 loads a constant member by that (PLANC-500 G: W2 := 5B for "sat" of
     * an enumeration, BY2 := 5B and H1 := 442B for the numbers 5 and 290) */
    e->value = is_enum ? 4 : 1;
    return e;
}

/*
 * "p IN head:link" - IN WITH A POINTER IMPLIED RANGE (RM p.124, p.149; ir.h, IRX_LIST_IN)
 *
 * Rule: one call of the library routine #NIP with the address of head, p and the
 *   offset of link; its value (W1) is the answer:
 *     W2 := address of head; W1 := p; W3 := link offset; CLRK; CALL #NIP,0B; IF K RET;
 *     W TEST W1; IF = GO
 * Evidence: PLANC-500 G, tests/oracle dcl K4P347, K4P350 to K4P353, exp QG19 (with and
 *   without the brackets around the range).
 * Limit: the ND-500, a record pointer data-element as head, in a condition, outside the
 *   reach of an ON ROUTINEERROR handler: the rest was not measured and is refused by name.
 *   The real objects, run, print TRUE for every pointer tried (docs/real-compiler-faults.md);
 *   ours are the same bytes.
 */
static ir_expr *in_pointer_range(lowerer *lw, const fe_node *n, const fe_node *range)
{
    const fe_sym *link = range->kids[1]->sym;
    ir_expr *head;
    ir_expr *a;
    ir_expr *e;
    if (lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "IN with a pointer implied range on the ND-100 (not measured)");
        return NULL;
    }
    if (lw->on_error)
    {
        refuse(lw, n, "IN with a pointer implied range under ON ROUTINEERROR (not measured)");
        return NULL;
    }
    if (!range->kids[0] || range->kids[0]->kind != N_NAME)
    {
        refuse(lw, n, "IN with a pointer implied range whose head is not a name (not measured)");
        return NULL;
    }
    head = lower_place(lw, range->kids[0]);
    a = lower_expr(lw, n->kids[0]);
    if (!a || !head)
    {
        return NULL;
    }
    if (!link->placed || head->size != 4 || head->kind != IRX_VAR || a->kind != IRX_VAR ||
        a->size != 4)
    {
        refuse(lw, n, "IN with this kind of pointer implied range (not measured)");
        return NULL;
    }
    e = new_expr(lw, IRX_LIST_IN, 4);
    e->a = a;
    e->b = new_expr(lw, IRX_ADDR, 4);
    e->b->a = head;
    e->value = (int32_t)link->offset;
    e->is_bool = 1;
    e->leave_slot = lw->leave_slot;
    return e;
}

/*
 * "i IN m(1)" - IN WITH ONE ROW OF AN ARRAY OF ARRAYS (ir.h, IRX_ROW_BOUND)
 *
 * Rule: as "i IN a" with an array, the index set of the row: lowest <= i AND i <= highest.
 *   Each bound is read from a descriptor of the row that is built in the frame for it.
 * Evidence: PLANC-500 G, tests/oracle dcl K4P165 (m(0:2,0:2) of the module, the row 1):
 *   W MOVE 2B,B.34B; W STZ B.30B; W2 := 3B; W1 LADDR m(W2); W1 =: B.24B; W3 := B.30B;
 *   W COMP2 i,W3; IF < GO out; and the same with B.40B for the highest, W1 := B.50B;
 *   W COMP2 i,W1; IF > GO out.
 * Limit: the ND-500, an array of words of the module, a constant row: the rest was not
 *   measured and is refused by name.
 */
static ir_expr *in_array_row(lowerer *lw, const fe_node *n, const fe_node *it, ir_expr *x,
                             int enumish)
{
    const fe_sym *y = it->kids[0]->sym;
    bounds *dims;
    scalar s;
    int32_t row;
    int32_t len;
    ir_expr *bnd[2];
    ir_expr *ix;
    int k;

    if (lw->res->opt.data_layout == 100 || find_fsym(lw, y) || !var_of(lw, y) ||
        !elem_scalar_or_real(lw, array_element(y->type), &s) || s.size != 4 || s.is_real ||
        !const_int(it->kids[1], &row))
    {
        refuse(lw, n, "IN with this kind of row of an array of arrays (not measured)");
        return NULL;
    }
    dims = module_dims(lw, y);
    if (!dims || dims->ndims != 2 || row < dims->lo[0] || row > dims->hi[0])
    {
        refuse(lw, n, "IN with this kind of row of an array of arrays (not measured)");
        return NULL;
    }
    len = dims->hi[1] - dims->lo[1] + 1;
    /* one index node for both descriptors: the back end loads it once (regs.inc,
     * row_desc_build) */
    ix = new_const(lw, (int32_t)((uint32_t)row * (uint32_t)len));
    for (k = 0; k < 2; k++)
    {
        ir_expr *base = new_expr(lw, IRX_VAR, 4);
        ir_expr *el = new_expr(lw, IRX_ELEM, 4);
        ir_expr *sub = new_expr(lw, IRX_SUB_ARR, 4);
        set_var(lw, base, y);
        /* the address for the element (0, 0) of the whole array */
        base->value -= ((dims->lo[0] * len) + dims->lo[1]) * 4;
        el->a = base;
        el->b = ix;
        el->nonneg = 1;
        sub->a = el;
        sub->b = new_const(lw, dims->lo[1]);
        sub->c = new_const(lw, dims->hi[1]);
        bnd[k] = new_expr(lw, IRX_ROW_BOUND, 4);
        bnd[k]->a = sub;
        bnd[k]->value = k + 1;
    }
    return bool_op(lw, IRX_AND, make_rel(lw, IRC_GE, copy_expr(lw, x), bnd[0], enumish),
                   make_rel(lw, IRC_LE, copy_expr(lw, x), bnd[1], enumish));
}

/* value IN right side (RM 5645): a set - one bit is tested (CP 9.2 line 13); an implied
 * range lo:hi - lo <= value AND value <= hi; a list of values - value = one of them.
 * The last two as measured in probe BE22. */
static ir_expr *lower_in(lowerer *lw, const fe_node *n)
{
    const fe_node *right = n->kids[1];
    int enumish = is_enum_node(n->kids[0]);
    ir_expr *x;
    ir_expr *e = NULL;
    ir_expr *lo;
    ir_expr *hi;
    ir_expr *r;
    uint32_t k;
    uint32_t nitems;
    const fe_node *const *items;

    if (!right)
    {
        lw->failed = 1;
        return NULL;
    }
    if (set_type_of(right))
    {
        return set_bit(lw, right, n->kids[0]);
    }
    {
        const fe_node *one = right->kind == N_LIST && right->nkids == 1 ? right->kids[0] : right;
        if (one && one->kind == N_RANGE && one->nkids == 2 && one->kids[1] &&
            one->kids[1]->kind == N_NAME && one->kids[1]->sym &&
            one->kids[1]->sym->kind == SY_FIELD)
        {
            return in_pointer_range(lw, n, one);
        }
        if (right->kind == N_LIST)
        {
            for (k = 0; k < right->nkids; k++)
            {
                const fe_node *it = right->kids[k];
                if (it && it->kind == N_RANGE && it->nkids == 2 && it->kids[1] &&
                    it->kids[1]->kind == N_NAME && it->kids[1]->sym &&
                    it->kids[1]->sym->kind == SY_FIELD)
                {
                    refuse(lw, it, "IN with a pointer implied range beside other items "
                                   "(not measured)");
                    return NULL;
                }
            }
        }
    }
    x = lower_expr(lw, n->kids[0]);
    if (!x)
    {
        return NULL;
    }
    {
        /* A value worked out once for "x IN (a, b)" lives in a temporary of the pool for
         * the rest of its source statement (probe BE22 line 76, "i + 1 IN (2, 6)": the
         * word is B.24B, the first free one), not in a word of its own for good. */
        ir_stmt **first = lw->tail;
        ir_expr *y = once(lw, x, x->kind == IRX_CONST ? 4 : x->size, n);
        if (y != x && y->kind == IRX_LOCAL && *first &&
            fe_layout(lw->res->opt.data_layout)->set_word)
        {
            note_hidden(lw, IRH_SET_TEMP, (uint32_t)y->value, y->size, *first);
            lw->keep_next = 1;
        }
        x = y;
    }
    if (right->kind == N_LIST)
    {
        items = (const fe_node *const *)right->kids;
        nitems = right->nkids;
    }
    else
    {
        items = &right;
        nitems = 1;
    }
    for (k = 0; k < nitems; k++)
    {
        const fe_node *it = items[k];
        if (it && nitems == 1 && is_array_node(it) && it->kind == N_NAME)
        {
            /* "i IN a" with an array: the index set of the array, as FOR i IN a (CP 6.5).
             * PLANC-500 G, tests/oracle dcl K4P162: W TEST i; IF < GO; W COMP2 i,2B; IF > GO
             * for a(0:2) - the range test with the declared bounds. Measured on the ND-500
             * only. */
            fe_node fake = *n;
            if (lw->res->opt.data_layout == 100)
            {
                refuse(lw, n, "IN with an array on this machine (not measured)");
                return NULL;
            }
            fake.kids = (fe_node **)&items[k];
            fake.nkids = 1;
            lo = index_bound(lw, &fake, 0);
            hi = index_bound(lw, &fake, 1);
            if (!lo || !hi)
            {
                return NULL;
            }
            r = bool_op(lw, IRX_AND, make_rel(lw, IRC_GE, copy_expr(lw, x), lo, enumish),
                        make_rel(lw, IRC_LE, copy_expr(lw, x), hi, enumish));
        }
        else if (it && nitems == 1 && it->kind == N_INDEX && it->nkids == 2 && it->kids[0] &&
                 it->kids[0]->kind == N_NAME && is_array_node(it->kids[0]) &&
                 array_dims(it->kids[0]->sym->type) == 2)
        {
            r = in_array_row(lw, n, it, x, enumish);
            if (!r)
            {
                return NULL;
            }
        }
        else if (it && it->kind == N_RANGE && it->nkids == 2)
        {
            lo = lower_expr(lw, it->kids[0]);
            hi = lower_expr(lw, it->kids[1]);
            if (!lo || !hi)
            {
                return NULL;
            }
            r = bool_op(lw, IRX_AND, make_rel(lw, IRC_GE, copy_expr(lw, x), lo, enumish),
                        make_rel(lw, IRC_LE, copy_expr(lw, x), hi, enumish));
        }
        else
        {
            lo = lower_expr(lw, it);
            if (!lo)
            {
                return NULL;
            }
            r = make_rel(lw, IRC_EQ, copy_expr(lw, x), lo, enumish);
        }
        e = e ? bool_op(lw, IRX_OR, e, r) : r;
    }
    if (!e)
    {
        refuse(lw, n, "IN with nothing on its right side");
    }
    return e;
}

/* CONVERT between integer types (R-094; probe BE23): the value a is already worked out. */
static ir_expr *convert_integer(lowerer *lw, const fe_node *n, ir_expr *a, const scalar *ts)
{
    const fe_type *to = n->kids[1]->type;
    ir_expr *e;
    /* CONVERT between integer types (R-094; probe BE23): to a wider type the value
         * is widened as its own type says; to a narrower one its low part is taken */
    if (to->kind != TY_INTEGER && to->kind != TY_BYTE)
    {
        refuse(lw, n, "CONVERT to a type that is not an integer type");
        return NULL;
    }
    if (a->kind == IRX_CONST)
    {
        /* cut down at compile time, read back as the type says */
        if (ts->size == 1)
        {
            a->value = ts->nonneg ? (int32_t)(uint8_t)a->value : (int32_t)(int8_t)a->value;
        }
        else if (ts->size == 2)
        {
            a->value = ts->nonneg ? (int32_t)(uint16_t)a->value : (int32_t)(int16_t)a->value;
        }
        a->nonneg = a->value >= 0;
        return a;
    }
    if (a->size == ts->size && lw->res->opt.data_layout != 100 && is_enum_node(n->kids[0]))
    {
        /*
             * CONVERT OF AN ENUMERATION VALUE TO AN INTEGER OF ITS SIZE IS A LOAD
             *
             * Rule: the value is loaded into a register and used from there - a part
             *   result, not the data-element: "d CONVERT INTEGER =: n" is W1 := d;
             *   W1 =: n, where "i CONVERT INTEGER =: n" of an INTEGER is W MOVE i,n.
             * Evidence: PLANC-500 G, tests/oracle/be CV01 lines 10 to 17 (stored, in
             *   OUTPUT: W2 := d; W2 =: R.44B, in "+ 1": W2 := d; W2 + 1B) and FS01.
             * Made as IRX_WIDEN to the same size, which the ND-500 back end writes as a
             *   plain load; the host takes it as the value.
             */
        e = new_expr(lw, IRX_WIDEN, ts->size);
        e->a = a;
        return e;
    }
    if (a->size <= ts->size)
    {
        return fit(lw, a, ts->size);
    }
    e = new_expr(lw, IRX_NARROW, ts->size);
    e->a = a;
    e->nonneg = ts->nonneg;
    return e;
}

/* CONVERT to or from a REAL (R-094). */
static ir_expr *convert_real(lowerer *lw, const fe_node *n, ir_expr *a, const fe_type *to)
{
    /* CONVERT between a 4-byte INTEGER and a 32-bit REAL: W FCONV and F WCONV
     * (probe GEN25 lines 23 and 24; BUGS.md B3). Other sources and targets, and a
     * constant, were not measured. */
    const fe_type *from = n->kids[0]->type;
    scalar ts4;
    /* from an INTEGER of 1, 2 or 4 bytes with a sign, or from a constant that is not
     * negative (probes RL10, RL11: "-3 CONVERT REAL" is the NEGATION of "3 CONVERT
     * REAL", the parser has that already) */
    if (real_type_here(lw, to) && !a->real && !a->is_bool && from && from->kind == TY_INTEGER &&
        !from->has_range &&
        (a->kind == IRX_CONST ? (a->value >= 0 &&
                                 (lw->res->opt.data_layout != 100 || a->value <= 32767))
                              : (lw->res->opt.data_layout == 100
                                     ? (a->size == 2 && from->bits == 0)
                                     : (a->size == 1 || a->size == 2 || a->size == 4))))
    {
        ir_expr *c = new_real_cls(lw, IRX_ITOR, real_class_here(lw, to));
        /* the ND-100 takes a 16-bit INTEGER (a constant is made 16 bits wide) */
        c->a = lw->res->opt.data_layout == 100 ? fit(lw, a, 2) : a;
        return c;
    }
    if (real_type(lw, to) && a->real == IR_REAL_D && real_class(lw, to) == IR_REAL_D &&
        lw->real_double)
    {
        /* behind $REAL-PRECISION 8 or more both are a REAL8: the value is only
         * loaded into a D register (RD57) */
        ir_expr *c = new_real_cls(lw, IRX_DTOF, IR_REAL_D);
        c->a = a;
        return c;
    }
    if (real_type_here(lw, to) && a->real && real_class_here(lw, to) != a->real)
    {
        /* REAL to REAL8: F DCONV; REAL8 to REAL: D FCONR (probes R8L, RD01, RD62); on the ND-100
         * 5RCVD and 5DCVR (tests/oracle100 RD01, emit100_real8.inc) */
        ir_expr *c = new_real_cls(lw, a->real == IR_REAL_F ? IRX_FTOD : IRX_DTOF,
                                  real_class_here(lw, to));
        c->a = a;
        return c;
    }
    if (a->real && to && to->kind == TY_INTEGER && !to->has_range &&
        scalar_of(lw, to, &ts4) &&
        (lw->res->opt.data_layout == 100 ? (ts4.size == 2 && to->bits == 0)
                                         : (ts4.size == 1 || ts4.size == 2 || ts4.size == 4)))
    {
        ir_expr *c = new_expr(lw, IRX_RTOI, ts4.size);
        c->a = a;
        return c;
    }
    refuse(lw, n, "CONVERT between this type and REAL (only INTEGER from and to a REAL)");
    return NULL;
}

/* CONVERT and FORCE of a value to a type (R-094). */
static ir_expr *std_convert(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *a;
    const fe_type *to = n->kids[1]->type;
    scalar ts;
    /*
     * FORCE OF A RECORD OF ONE INTEGER TO INTEGER (gap list row 6)
     *
     * Rule: "p FORCE INTEGER" with p a record of the module whose only component is a
     *   plain INTEGER is the record's word as it is.
     * Evidence: PLANC-500 G, tests/oracle exp/QG26 line 10, "p FORCE INTEGER =: i":
     *   W MOVE p,i (docs/measurements/cross-compiler-gaps-2026-12-17.md row 6). RM
     *   ND-60.117.5 p.198: FORCE takes the value as it is stored, whatever its type.
     * Limit: the ND-500 layout, a record data-element of the module, one plain INTEGER
     *   component, FORCE to a plain INTEGER. Other records (another size, other
     *   components, a record of the frame or behind a pointer), FORCE to another type,
     *   the ND-100 and the host were not measured and stay refused by name.
     */
    if (key[0] == 'F' && n->kids[0] && n->kids[0]->kind == N_NAME && n->kids[0]->sym &&
        n->kids[0]->type && n->kids[0]->type->kind == TY_RECORD)
    {
        const fe_sym *y = n->kids[0]->sym;
        const fe_type *r = n->kids[0]->type;
        const fe_sym *c = r->fields;
        ir_expr *e;
        if (lw->res->opt.data_layout == 100 || !to || to->kind != TY_INTEGER || to->bits != 0 || to->has_range || r->packed ||
            r->base || !c || c->next || !c->type || c->type->kind != TY_INTEGER ||
            c->type->bits != 0 || c->type->has_range || y->kind != SY_VAR || find_fsym(lw, y) ||
            y->count != 1 || !var_of(lw, y))
        {
            refuse(lw, n,
                   "FORCE of a record other than one plain INTEGER of the module to INTEGER, "
                   "or on the ND-100 or the host (not measured)");
            return NULL;
        }
        e = new_expr(lw, IRX_VAR, 4);
        set_var(lw, e, y);
        lw->unit->force_record = 1; /* the host back end refuses it (ir.h) */
        return e;
    }
    a = lower_expr(lw, n->kids[0]);
    if (!a)
    {
        return NULL;
    }
    if (key[0] != 'F' && (real_type_here(lw, to) || a->real))
    {
        return convert_real(lw, n, a, to);
    }
    /* FORCE of a word to an enumeration type is taken on the ND-500 layout (BUGS.md
         * T4): PLANC-500 G does nothing to the value - "w FORCE colour =: c" is
         * W MOVE w,c (tests/oracle/be SU01 line 26). A CONSTANT forced to an enumeration
         * gets the warning ILLEGAL DATA-ELEMENT TO BE CONVERTED there and stays refused
         * here; CONVERT to an enumeration and the ND-100 were not measured.
         * Refused, because the CODE was not measured: CONVERT to or from BOOLEAN and
         * REAL (backend-2026-10-11.md 1.15). The real compiler takes "i CONVERT BOOLEAN",
         * "f CONVERT INTEGER" and "c CONVERT INTEGER" with no message (probe TYP12,
         * types-2026-10-12.md section 5); what it emits for them was not read from a
         * listing. BIT_SIZE and BIT_POSITION: the same. */
    if (!scalar_of(lw, to, &ts) || ts.is_bool || a->is_bool ||
        (ts.is_enum && (key[0] != 'F' || a->kind == IRX_CONST || lw->res->opt.data_layout == 100)))
    {
        refuse(lw, n, "CONVERT or FORCE to or from this type");
        return NULL;
    }
    if (key[0] == 'F')
    {
        /* FORCE: the same bits read as another type. Measured for a pointer read as
             * an INTEGER and as another pointer: the word as it is (probe BE23). Between
             * sizes the real compiler warns ILLEGAL DATA-ELEMENT TO BE CONVERTED. */
        /* "One word" is the word of the machine compiled for: what a pointer takes
             * there - 4 bytes on the ND-500, 2 on the ND-100 (the PTR column of the
             * table in layout.inc). Measured on PLANC-100 F, tests/oracle100 DF1: "ip
             * FORCE INTEGER =: x" with ip in A is STA I x alone, and "ADDR(x) FORCE
             * INTEGER =: y" is LDA * (a word with the address) ; STA I y - nothing is
             * done to the value (docs/be-nd100/record-patterns.md 4). An address
             * (IRX_ADDR) is one word on both machines, whatever size the intermediate
             * form gives it. For the ND-500 this is the test it was: 4 and 4. */
        {
            const uint32_t word = fe_layout(lw->res->opt.data_layout)->simple[LK_POINTER];
            if (a->kind == IRX_CONST)
            {
                a->size = (uint8_t)word;
            }
            if (ts.size != word || (a->size != word && a->kind != IRX_ADDR))
            {
                refuse(lw, n, "FORCE between types that are not both one word");
                return NULL;
            }
        }
        return a; /* nothing is done to the value */
    }
    return convert_integer(lw, n, a, &ts);
}

/* The value of OUTPUT or INPUT (BUGS.md T1). */
static ir_expr *std_io_value(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    /*
         * THE VALUE OF OUTPUT AND OF INPUT (BUGS.md T1)
         *
         * Rule: the call is written as for the statement and the value is W1 behind it -
         *   the number of characters written or read.
         * Evidence: PLANC-500 G, tests/oracle/be SU02 ("OUTPUT(1,'I',12345) =: n": CALL
         *   #UTI4; IF K RET; W1 =: n; the program prints 12345 5), IN01 lines 13 to 18
         *   (INPUT into an INTEGER, a BYTES and an element, the value into an INTEGER and
         *   an element), IN02 lines 9 to 12 (locals; line 12 "OUTPUT(1,'I',k) + total =:
         *   total" is ...CALL #UTI4; IF K RET; W1 + total; W1 =: total).
         * Limit: only as the first thing its statement works out (io_first in
         *   lower_statement) - a value further in might be worked out after the rest, and
         *   that was not measured. The ND-100 was not measured.
         */
    ir_stmt *s;
    /* ND-100: the value of INPUT only (tests/oracle100 NIN1, NIN2: the number of characters
     * read comes back in A); the value of OUTPUT was not measured there. */
    if (n != lw->io_first || (lw->res->opt.data_layout == 100 && key[0] != 'I'))
    {
        refuse(lw, n,
               "the value of OUTPUT or INPUT that is not the first thing its "
               "statement works out, or on the ND-100 (not measured)");
        return NULL;
    }
    lw->io_first = NULL;
    s = key[0] == 'O' ? lower_output(lw, n, 0) : lower_input(lw, n, 0);
    if (!s)
    {
        return NULL;
    }
    /* one word on the ND-100 (A), 4 bytes on the ND-500 (W1) */
    e = new_expr(lw, IRX_IO_VALUE, lw->res->opt.data_layout == 100 ? 2 : 4);
    e->io = s;
    return e;
}

/* SIZE: the bytes a data-element or a type takes, a constant. */
static ir_expr *std_size(lowerer *lw, const fe_node *n)
{
    /* SIZE: the bytes a data-element or a type takes, a constant (RM 4639; probe
         * BE23: 4, 1, 32 for INTEGER ARRAY (1:8), 6 for a record and for its type) */
    const fe_node *k = n->kids[0];
    uint32_t size = 0;
    uint32_t align;
    if (k->kind == N_TYPE && k->type && k->type->kind != TY_ARRAY &&
        storage_of(lw, k->type, &size, &align))
    {
        return new_const(lw, (int32_t)size);
    }
    if (k->kind == N_NAME && k->sym && k->sym->kind == SY_VAR)
    {
        fsym *f = find_fsym(lw, k->sym);
        if (!f && k->sym->placed && var_of(lw, k->sym) && !var_of(lw, k->sym)->external)
        {
            /* an INTEGER1 ARRAY PACKED on the ND-100 (laid out as BYTES): SIZE is its whole
             * words - 6 for (1:4), 4 for (0:3) and (2:5), 2 for (3:3) (tests/oracle100 PKN3;
             * BUGS.md A20). Measured for this array only, not for BYTES. */
            if (fe_int1_packed_bytes(fe_layout(lw->res->opt.data_layout), k->sym->type))
            {
                return new_const(lw, (int32_t)((k->sym->size + 1u) / 2u * 2u));
            }
            return new_const(lw, (int32_t)k->sym->size);
        }
        if (f && f->kind == F_SLOT && storage_of(lw, k->sym->type, &size, &align))
        {
            int d;
            for (d = 0; d < f->dims.ndims; d++)
            {
                size *= (uint32_t)(f->dims.hi[d] - f->dims.lo[d] + 1);
            }
            return new_const(lw, (int32_t)size);
        }
    }
    refuse(lw, n, "SIZE of this");
    return NULL;
}

/* member INSERT set, member REMOVE set: one bit is set or cleared. */
static ir_expr *std_set_member(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    /* member INSERT set, member REMOVE set: one bit is set or cleared (CP 9.2 lines
         * 23, 24) */
    ir_expr *bit;
    if (n->kids[1]->kind != N_NAME)
    {
        refuse(lw, n, "INSERT or REMOVE on something that is not a set data-element");
        return NULL;
    }
    bit = set_bit(lw, n->kids[1], n->kids[0]);
    if (!bit)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_STORE, 4);
    e->a = new_const(lw, key[0] == 'I' ? 1 : 0);
    e->b = bit;
    return e;
}

/* ABS set: a constant, the members a set has room for. */
static ir_expr *std_set_size(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    /* ABS set: a constant. Measured: 7 for a set of an enumeration with seven
         * literals (probe BE21); for a set of numbers the bits it has room for - 32
         * for 0:20 (BE21), 64 for 0:40, 128 for 0:99 (BE22). The manual says "the
         * maximum possible number of members" (RM 5714). */
    uint32_t bytes = 0;
    uint32_t members = 0;
    int is_enum = 0;
    if (!set_shape_lw(lw, set_type_of(n->kids[0]), &bytes, &members, &is_enum))
    {
        refuse(lw, n, "this kind of set");
        return NULL;
    }
    e = new_const(lw, (int32_t)(is_enum ? members : bytes * 8));
    if (lw->res->opt.data_layout == 100)
    {
        /* the ND-100: the bits of its own size - 16 for 0:10, 32 for 0:20, 128 for 0:99, 256
         * for 0:200, 7 for seven days - loaded and then COPY SA DA (ir.h, IRX_CONST shape 1;
         * PLANC-100 F, tests/oracle100 SU06) */
        e->size = 2;
        e->shape = 1;
        return e;
    }
    if (e->value <= 255 && fe_layout(lw->res->opt.data_layout)->set_word == 4)
    {
        /* the real compiler loads the number with a byte load and widens it with
             * zeros (ir.h, IRX_CONST shape 1); not folded into the instruction */
        ir_expr *w = new_expr(lw, IRX_WIDEN, 4);
        e->size = 1;
        e->shape = 1;
        e->nonneg = 1;
        w->a = e;
        w->nonneg = 1;
        return w;
    }
    return e;
}

/* ADDR place: its address (CP 7.2). */
static ir_expr *std_addr(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    /* ADDR place: its address (CP 7.2 lines 24, 28, 36) */
    const fe_node *k = n->kids[0];
    ir_expr *pl;
    if (k && k->kind == N_NAME && k->sym && k->sym->kind == SY_ROUTINE)
    {
        /* the entry address as a word constant (CP 3.5 line 35) */
        rinfo *ri = rinfo_of(lw, k->sym);
        if (!ri || ri->ir->outer || !ri->sig.ok)
        {
            refuse(lw, n,
                   "ADDR of a routine that is declared inside a routine or has "
                   "no body in this module");
            return NULL;
        }
        e = new_expr(lw, IRX_ADDR_RTN, 4);
        e->callee = ri->ir;
        return e;
    }
    if (k && k->type && k->type->kind == TY_RECORD)
    {
        /* a record, wherever it lies; of a record parameter it is the word in the
             * parameter's slot */
        recloc loc;
        if (!record_where(lw, k, &loc))
        {
            refuse(lw, n, "ADDR of this kind of record");
            return NULL;
        }
        return record_address(lw, &loc);
    }
    if (k && k->kind == N_BINARY)
    {
        /*
         * ADDR OF A WORKED-OUT VALUE (ND-500)
         *
         * Rule: the value is stored into a word of the frame and ADDR is the address of
         *   that word.
         * Evidence: PLANC-500 G, tests/oracle exp QF09 line 7 "ADDR (a + 1) =: p" with an
         *   INTEGER a: W1 := a; W1 + 1B; W1 =: B.24B:S; W2 LADDR B.24B:S; W2 =: p, no
         *   diagnostic; IND p then reads 1 (docs/real-compiler-faults.md).
         * Limit: only + of two 4-byte INTEGER values, the one form measured; every other
         *   value under ADDR stays refused, and the ND-100 and the host are not measured.
         */
        scalar s;
        ir_expr *v;
        if (k->op != PLANC_OP_PLUS || lw->res->opt.data_layout == 100 ||
            !scalar_of(lw, k->type, &s) || s.size != 4 || s.is_real || s.is_bool)
        {
            refuse(lw, n, "ADDR of this kind of value (only ADDR of an INTEGER sum is measured)");
            return NULL;
        }
        v = lower_expr(lw, k);
        if (!v)
        {
            return NULL;
        }
        lw->unit->addr_value = 1; /* only the host back end reads it (it refuses) */
        e = new_expr(lw, IRX_ADDR, 4);
        e->a = once_copy(lw, v, 4, k);
        return e;
    }
    /* a component of some bits: the byte PLANC-500 G names (packed_addr_offset) */
    lw->bits_addr = k && k->kind == N_FIELD;
    pl = lower_place(lw, k);
    lw->bits_addr = 0;
    if (!pl)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_ADDR, 4);
    e->a = pl;
    return e;
}

/* DISPOSE pointer (RM 5908-5916; probe BE19). */
static ir_expr *std_dispose(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    ir_expr *a;
    /* DISPOSE pointer (RM 5908-5916; probe BE19) */
    if (desc_place(lw, n->kids[0]))
    {
        refuse(lw, n, "DISPOSE of an array pointer"); /* not measured */
        return NULL;
    }
    a = lower_expr(lw, n->kids[0]);
    if (!a)
    {
        return NULL;
    }
    e = new_expr(lw, IRX_DISPOSE, 4);
    e->a = fit(lw, a, 4);
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    return e;
}

/* Record-pointer INSERT head:link, APPEND and REMOVE (RM 5986-6073; BE19). */
static ir_expr *std_list_op(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    ir_expr *a;
    /* record-pointer INSERT head:link, and APPEND, REMOVE (RM 5986-6073; BE19) */
    const fe_sym *link = n->kids[1]->kids[1]->sym;
    ir_expr *head = lower_place(lw, n->kids[1]->kids[0]);
    a = lower_expr(lw, n->kids[0]);
    if (!a || !head)
    {
        return NULL;
    }
    /* ND-100: the head is a pointer of one word (PLANC-100 F, tests/oracle100 LP03 to LP05;
     * emit100.c list_statement) */
    if (!link->placed || head->size != (lw->res->opt.data_layout == 100 ? 2u : 4u))
    {
        refuse(lw, n, "this kind of linked list");
        return NULL;
    }
    e = new_expr(lw,
                 key[0] == 'I'   ? IRX_LIST_INSERT
                 : key[0] == 'A' ? IRX_LIST_APPEND
                                 : IRX_LIST_REMOVE,
                 4);
    e->a = fit(lw, a, 4);
    e->b = new_expr(lw, IRX_ADDR, 4);
    e->b->a = head;
    e->value = (int32_t)link->offset;
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    return e;
}

/* NEW type [IN array] (RM 5866-5876; CP 7.4). */
static ir_expr *std_new(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    /* NEW type [IN array] (RM 5866-5876; CP 7.4) */
    uint32_t size;
    uint32_t align;
    if (n->nkids < 1 || n->nkids > 2 || n->kids[0]->kind != N_TYPE || !n->kids[0]->type ||
        (n->nkids == 2 && n->kids[1] && n->kids[1]->kind == N_RANGE) ||
        n->kids[0]->type->kind == TY_ARRAY || !storage_of(lw, n->kids[0]->type, &size, &align))
    {
        refuse(lw, n, "this form of NEW");
        return NULL;
    }
    e = new_expr(lw, IRX_NEW, 4);
    e->value = (int32_t)size;
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    if (n->nkids == 2)
    {
        e->a = array_argument(lw, n->kids[1]);
        if (!e->a)
        {
            return NULL;
        }
    }
    return e;
}

/* SUCC and PRED: the value plus 1, the value less 1 (BUGS.md T2). */
static ir_expr *std_succ_pred(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    ir_expr *a;
    /*
         * SUCC AND PRED: THE VALUE PLUS 1, THE VALUE LESS 1 (BUGS.md T2)
         *
         * Rule: the operand is loaded, 1 is added or taken away in the register, and the
         *   register is the value - also when it is stored back into the operand itself:
         *   that store is NOT done in place (no W INCR).
         * Evidence: PLANC-500 G, tests/oracle/be SU01 - line 17 "SUCC light =: light":
         *   W1 := light; W1 + 1B; W1 =: light; line 19 "SUCC light =: c": W2 := light;
         *   W2 + 1B; W2 =: c; line 21 "PRED c =: light": W2 := c; W2 - 1B; W2 =: light.
         *   The program prints 1 2 1.
         * Limit: an enumeration or integer value of one word, the ND-500 layout. The
         *   ND-100 was not measured and stays refused.
         */
    if (lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "this standard routine");
        return NULL;
    }
    a = lower_expr(lw, n->kids[0]);
    if (!a)
    {
        return NULL;
    }
    if (a->size != 4 || a->is_bool)
    {
        refuse(lw, n, "SUCC or PRED of a value that is not one word");
        return NULL;
    }
    e = new_expr(lw, key[0] == 'S' ? IRX_ADD : IRX_SUB, 4);
    e->a = a;
    e->b = new_const(lw, 1);
    e->not_in_place = 1;
    return e;
}

/* ABS and NOT of one value. */
static ir_expr *std_abs_not(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    ir_expr *a;
    a = lower_expr(lw, n->kids[0]);
    if (!a)
    {
        return NULL;
    }
    if (a->real)
    {
        if (key[0] != 'A')
        {
            refuse(lw, n, "NOT of a REAL");
            return NULL;
        }
        if (a->kind == IRX_CONST && lw->res->opt.data_layout == 100 && a->real == IR_REAL_F)
        {
            return abs_real_const_100(lw, a);
        }
        e = new_real_cls(lw, IRX_ABS, a->real); /* F2 ABS (BUGS.md B3) */
        e->a = a;
        return e;
    }
    if (a->kind == IRX_CONST)
    {
        a->size = 4;
    }
    e = fold_constants(lw, n,
                       key[0] == 'A' ? IRX_ABS
                       : a->is_bool  ? IRX_BNOT
                                     : IRX_INV,
                       IRC_EQ, a, NULL);
    if (e != NULL)
    {
        return e; /* of a constant: see fold_constants */
    }
    if (key[0] == 'A')
    {
        e = new_expr(lw, IRX_ABS, a->size);
    }
    else if (a->is_bool)
    {
        e = new_expr(lw, IRX_BNOT, bool_size(lw));
        e->is_bool = 1;
    }
    else
    {
        e = new_expr(lw, IRX_INV, a->size);
    }
    e->a = a;
    return e;
}

/* AND, OR, XOR, MOD and SHIFT between two values. */
static ir_expr *std_word_op(lowerer *lw, const fe_node *n, const char *key)
{
    ir_expr *e;
    ir_expr *a;
    ir_expr *b;
    ir_expr_kind k;
    if (strcmp(key, "AND") == 0)
    {
        k = IRX_AND;
    }
    else if (strcmp(key, "OR") == 0)
    {
        k = IRX_OR;
    }
    else if (strcmp(key, "XOR") == 0)
    {
        k = IRX_XOR;
    }
    else if (strcmp(key, "MOD") == 0)
    {
        k = IRX_MOD;
    }
    else if (strcmp(key, "SHIFT") == 0)
    {
        k = IRX_SHIFT;
    }
    else
    {
        refuse(lw, n, "this standard routine");
        return NULL;
    }
    a = lower_expr(lw, n->kids[0]);
    b = lower_expr(lw, n->kids[1]);
    if (!a || !b)
    {
        return NULL;
    }
    if (a->is_bool != b->is_bool)
    {
        refuse(lw, n, "an operator between a BOOLEAN and a number");
        return NULL;
    }
    e = fold_constants(lw, n, k, IRC_EQ, a, b);
    if (e != NULL)
    {
        return e; /* between constants: see fold_constants */
    }
    if (k == IRX_SHIFT)
    {
        return shift(lw, a, b);
    }
    if (k == IRX_MOD)
    {
        return divide(lw, n, k, a, b, n->kids[1]);
    }
    return binary(lw, n, k, a, b);
}

/*
 * THE STANDARD ROUTINE BIT(word, bit) (RM ND-60.117.5 p.198)
 *
 * Rule: BIT reads or stores one bit of an INTEGER word, bit 0 the lowest bit (ir.h,
 *   IRX_WORDBIT). As a value it is IRX_WORDBIT; as a store target (store = 1) it is a
 *   one-bit IRX_BITFIELD with shape 1.
 * Evidence: PLANC-500 G, tests/oracle dcl QR14 "BIT(i,3) =: b" (i = 8 prints 1):
 *   W STZ B.24B; W1 GETBI i,3B; IF = GO; W SET1 B.24B; W MOVE B.24B,b. dcl QR11
 *   "BIT(i,n) =: b": W STZ B.24B; W1 := n; W2 GETBI i,BY1; ... exp QE38
 *   "TRUE =: BIT(i,3)": W1 := 1B; W1 PUTBI i,3B.
 * Limit: the ND-500 layout; an INTEGER data-element of one word as the word; the bit a
 *   constant 0 to 31 or a 4-byte data-element when read, a constant when stored. All
 *   else refused by name (not measured); PLANC-100 F was not measured.
 */
static ir_expr *std_bit(lowerer *lw, const fe_node *n, int store)
{
    ir_expr *w;
    ir_expr *b;
    ir_expr *e;
    if (lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "BIT on the ND-100 (PLANC-100 F not measured)");
        return NULL;
    }
    if (n->nkids != 2 || !n->kids[0] || n->kids[0]->kind != N_NAME || !n->kids[0]->sym ||
        n->kids[0]->sym->kind != SY_VAR || !n->kids[0]->sym->type ||
        n->kids[0]->sym->type->kind != TY_INTEGER)
    {
        refuse(lw, n, "BIT of something other than an INTEGER data-element (not measured)");
        return NULL;
    }
    w = lower_expr(lw, n->kids[0]);
    b = lower_expr(lw, n->kids[1]);
    if (!w || !b)
    {
        return NULL;
    }
    if ((w->kind != IRX_VAR && w->kind != IRX_LOCAL) || w->size != 4 || w->real || w->is_bool)
    {
        refuse(lw, n, "BIT of something other than an INTEGER data-element (not measured)");
        return NULL;
    }
    if (b->kind == IRX_CONST && (b->value < 0 || b->value > 31))
    {
        refuse(lw, n, "BIT with a bit number outside 0 to 31 (not measured)");
        return NULL;
    }
    if (store)
    {
        if (b->kind != IRX_CONST)
        {
            refuse(lw, n, "BIT as a store target with a bit number that is not a constant (not "
                          "measured)");
            return NULL;
        }
        e = new_expr(lw, IRX_BITFIELD, 4);
        e->a = w;
        e->value = b->value;
        e->lo = 1;
        e->hi = 0;
        e->shape = 1; /* ir.h, IRX_WORDBIT: BIT as a store target */
        e->is_bool = 1;
        return e;
    }
    if (b->kind != IRX_CONST &&
        ((b->kind != IRX_VAR && b->kind != IRX_LOCAL) || b->size != 4 || b->real || b->is_bool))
    {
        refuse(lw, n, "BIT with a bit number that is an operation (not measured)");
        return NULL;
    }
    e = new_expr(lw, IRX_WORDBIT, 4);
    e->a = w;
    e->b = b;
    e->is_bool = 1;
    e->nonneg = 1;
    return e;
}

/* The standard routines and word operators that are compiled (R-086..R-118). */
static ir_expr *lower_standard(lowerer *lw, const fe_node *n)
{
    const char *key = n->sym->key;

    if (strcmp(key, "IND") == 0)
    {
        return lower_place(lw, n);
    }
    if (strcmp(key, "IN") == 0 && n->nkids == 2)
    {
        return lower_in(lw, n);
    }
    if (is_file_call(n))
    {
        return lower_file_call(lw, n);
    }
    if (strcmp(key, "OUTPUT") == 0 || strcmp(key, "INPUT") == 0)
    {
        return std_io_value(lw, n, key);
    }
    if (strcmp(key, "SIZE") == 0 && n->nkids == 1 && n->kids[0])
    {
        return std_size(lw, n);
    }
    if (strcmp(key, "BIT_SIZE") == 0 && n->nkids == 1 && n->kids[0] &&
        n->kids[0]->kind == N_NAME && n->kids[0]->sym && n->kids[0]->sym->kind == SY_VAR &&
        n->kids[0]->sym->type && n->kids[0]->sym->type->kind == TY_INTEGER &&
        lw->res->opt.data_layout != 100)
    {
        /*
         * BIT_SIZE OF AN INTEGER DATA-ELEMENT
         *
         * Rule: a constant, the bits of the data-element: SIZE times 8.
         * Evidence: PLANC-500 G, tests/oracle dcl STL18 "bit_size(n) =: n" with n an
         *   INTEGER: W MOVE 40B,n (32). RM p.198 names only a RECORD component or a
         *   simple data type as its parameter; UG (ND-860117) says "the size of
         *   variables in bits", and G takes the data-element.
         * Limit: an INTEGER data-element on the ND-500; other types and the ND-100 were
         *   not measured.
         */
        ir_expr *sz = std_size(lw, n);
        if (sz && (sz->kind != IRX_CONST || sz->value != 4))
        {
            refuse(lw, n, "BIT_SIZE of an INTEGER that is not one word (not measured)");
            return NULL;
        }
        if (sz)
        {
            sz->value *= 8;
        }
        return sz;
    }
    if ((strcmp(key, "CONVERT") == 0 || strcmp(key, "FORCE") == 0) && n->nkids == 2 && n->kids[1] &&
        n->kids[1]->kind == N_TYPE)
    {
        return std_convert(lw, n, key);
    }
    if ((strcmp(key, "INSERT") == 0 || strcmp(key, "REMOVE") == 0) && n->nkids == 2 &&
        set_type_of(n->kids[1]))
    {
        return std_set_member(lw, n, key);
    }
    if (set_type_of(n))
    {
        /* a set that is worked out is only compiled where a set is asked for */
        refuse(lw, n, "a set as a value outside a store, a relation or IN");
        return NULL;
    }
    if (strcmp(key, "ABS") == 0 && n->nkids == 1 && set_type_of(n->kids[0]))
    {
        return std_set_size(lw, n);
    }
    if (strcmp(key, "ADDR") == 0 && n->nkids == 1)
    {
        return std_addr(lw, n);
    }
    if (strcmp(key, "DISPOSE") == 0 && n->nkids == 1)
    {
        return std_dispose(lw, n);
    }
    if ((strcmp(key, "INSERT") == 0 || strcmp(key, "APPEND") == 0 || strcmp(key, "REMOVE") == 0) &&
        n->nkids == 2 && n->kids[1] && n->kids[1]->kind == N_RANGE && n->kids[1]->nkids == 2 &&
        n->kids[1]->kids[1] && n->kids[1]->kids[1]->kind == N_NAME && n->kids[1]->kids[1]->sym &&
        n->kids[1]->kids[1]->sym->kind == SY_FIELD)
    {
        return std_list_op(lw, n, key);
    }
    if (strcmp(key, "NEW") == 0)
    {
        return std_new(lw, n);
    }
    if (strcmp(key, "MONITOR_CA") == 0 && lw->res->opt.data_layout != 100)
    {
        /*
         * THE VALUE OF A MONITOR_CALL
         *
         * Rule: the call is written as the statement is, and its value is W1 after the
         *   IF K RET:   CALL #MON_P,2B,B.24B:S,tm; IF K RET; W1 =: g
         * Evidence: PLANC-500 G, tests/oracle exp QL06 "MONITOR_CALL(11B, tm) =: g",
         *   dcl STL29 "monitor_call(n) =: n" (CALL #MON_P,1B,n; IF K RET; W1 =: n).
         * Limit: the ND-500 only; PLANC-100 F was not measured.
         */
        return monitor_call_expr(lw, n);
    }
    if (strcmp(key, "MININDEX") == 0)
    {
        return index_bound(lw, n, 0);
    }
    if (strcmp(key, "MAXINDEX") == 0)
    {
        return index_bound(lw, n, 1);
    }
    if (n->nkids == 1 && (strcmp(key, "SUCC") == 0 || strcmp(key, "PRED") == 0))
    {
        return std_succ_pred(lw, n, key);
    }
    if (n->nkids == 1 && (strcmp(key, "ABS") == 0 || strcmp(key, "NOT") == 0))
    {
        return std_abs_not(lw, n, key);
    }
    if (strcmp(key, "BIT") == 0)
    {
        return std_bit(lw, n, 0);
    }
    if (n->nkids == 2)
    {
        return std_word_op(lw, n, key);
    }
    refuse(lw, n, "this standard routine");
    return NULL;
}

/* A name read as a value: a constant, an enumeration literal or a data-element. */
static ir_expr *lower_name_value(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    if (n->sym && n->sym->kind == SY_CONST && n->sym->real_def)
    {
        /* a named REAL constant is the REAL literal it was defined as (probe RD70) */
        return lower_expr(lw, n->sym->real_def);
    }
    if (n->sym && n->sym->kind == SY_CONST && n->sym->has_value)
    {
        e = new_const(lw, n->sym->value);
        e->is_bool = (uint8_t)(n->sym->is_bool != 0);
        e->cname = n->sym->name; /* ir.h: only the ND-100 back end reads it */
        return e;
    }
    if (n->sym && n->sym->kind == SY_ENUMLIT)
    {
        int32_t v;
        if (enum_value(n->sym, &v))
        {
            e = new_const(lw, v); /* its position, counted from 0 (CP 1.1) */
            e->literal = n->sym;  /* ir.h: the identity of the literal */
            return e;
        }
    }
    e = name_place(lw, n);
    if (!e)
    {
        refuse(lw, n, "this kind of data-element in an expression");
    }
    return e;
}

/* An array element read as a VALUE is never narrower than the addressing unit
 * of the machine: a byte on the ND-500 (nothing changes there), a word on the
 * ND-100.
 * Why: PLANC-100 F reads a BYTES element into A with LBYT, as a word from 0 to
 * 255, and goes on in 16 bits - "s(i) + 200 =: x" with s(i) = 99 gives 299
 * (tests/oracle100 DA7, listing 1521-1525: LDX I i ; LDT ; LBYT ; ADD * ; STA I
 * x). PLANC-500 G adds in one byte there (CP 4.4).
 * Limit: only the read is widened; as the target of a store the element keeps
 * its own size (lower_place). */
static ir_expr *lower_index_value(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    lw->bits_ok = 1; /* a value read: src/planc/fe/packed.inc */
    e = lower_place(lw, n);
    lw->bits_ok = 0;
    if (e && e->kind == IRX_ELEM && e->size < fe_layout(lw->res->opt.data_layout)->unit)
    {
        e = fit(lw, e, fe_layout(lw->res->opt.data_layout)->unit);
    }
    return e;
}

/* "++ p" and "-- p" on a pointer step by the size of what it points at.
 *
 * Rule: "++ p" with p a pointer to a type of n bytes is p + n =: p, "-- p" is
 *   p - n =: p. Written as that store, the ND-500 back end makes it the add in
 *   place the real compiler writes.
 * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch12/T1206 line 17,
 *   "++ ip" with ip an INTEGER POINTER: W ADD2 ip,4B - the program prints 20 and
 *   then 30, the next element of the array ip points into. tests/oracle/be AD02
 *   has it for a pointer to a record and for "--". Until 2026-10-13 ours wrote
 *   W INCR ip, one byte on, and the program printed 5120 (found by the gate
 *   tutorial_nd500).
 * Limit: the ND-500 layout; a pointer to something of one byte keeps the plain
 *   form (the two are the same there); a pointer to an array and the ND-100 were
 *   not measured and keep the plain form too.
 * Returns the store, or NULL when the plain form (e) stays. */
static ir_expr *pointer_step_store(lowerer *lw, const fe_node *n, const ir_expr *e)
{
    const fe_type *pt = n->kids[0] ? n->kids[0]->type : NULL;
    uint32_t psize = 0;
    uint32_t palign = 0;
    if (lw->res->opt.data_layout != 100 && pt && pt->kind == TY_POINTER && pt->base &&
        pt->base->kind != TY_ARRAY && e->b->size == 4 &&
        storage_of(lw, pt->base, &psize, &palign) && psize > 1)
    {
        ir_expr *sum = new_expr(lw, n->op == PLANC_OP_PLUSPLUS ? IRX_ADD : IRX_SUB, 4);
        ir_expr *st = new_expr(lw, IRX_STORE, 4);
        sum->a = copy_expr(lw, e->b);
        sum->b = new_const(lw, (int32_t)psize);
        st->a = sum;
        st->b = e->b;
        return st;
    }
    return NULL;
}

/* A unary operator in a value: the minus sign, ++ and --. */
static ir_expr *lower_unary_value(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    ir_expr *st;
    if (n->nkids != 1)
    {
        lw->failed = 1;
        return NULL;
    }
    if (n->op == PLANC_OP_MINUS)
    {
        int32_t v;
        if (const_int(n, &v))
        {
            return new_const(lw, v);
        }
        e = lower_expr(lw, n->kids[0]);
        if (!e)
        {
            return NULL;
        }
        if (e->real == IR_REAL_D && e->kind == IRX_CONST)
        {
            /* the minus of a literal behind $REAL-PRECISION 8 or more: the sign of the
             * double flips (as for a REAL8 literal, RD64) */
            nd_double d;
            if (!literal_double(lw, n->kids[0], &d, 1))
            {
                refuse(lw, n, "the minus of this REAL constant");
                return NULL;
            }
            nd_double_neg(&d);
            return new_real8_const(lw, &d);
        }
        if (e->real && e->kind == IRX_CONST && lw->res->opt.data_layout == 100)
        {
            return negate_real_const_100(lw, e);
        }
        if (e->real && e->kind == IRX_CONST)
        {
            /* the minus of a literal: the sign of the word flips (probes RL14, RL17) */
            return new_real_const(lw, nd_float_neg(real_const_word(e)));
        }
        if (e->real)
        {
            ir_expr *rneg = new_real_cls(lw, IRX_NEG, e->real); /* F1 NEG (BUGS.md B3) */
            rneg->a = e;
            return rneg;
        }
        {
            ir_expr *neg = fold_constants(lw, n, IRX_NEG, IRC_EQ, e, NULL);
            if (neg)
            {
                return neg; /* of a constant: see fold_constants */
            }
            neg = new_expr(lw, IRX_NEG, e->size);
            neg->a = e;
            return neg;
        }
    }
    /* ++ place, -- place (CP 4.2) */
    e = new_expr(lw, n->op == PLANC_OP_PLUSPLUS ? IRX_INCR : IRX_DECR, 4);
    /* a component of some bits as the place of ++ and --: built for the ND-500 layout
     * (src/planc/be-nd500/packed.inc, packed_incr; probe PKU01); the ND-100 refuses it */
    lw->bits_ok = lw->res->opt.data_layout != 100;
    e->b = lower_place(lw, n->kids[0]);
    lw->bits_ok = 0;
    if (!e->b)
    {
        return NULL;
    }
    if (e->b->real && lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "++ and -- on a REAL on the ND-100");
        return NULL;
    }
    if (e->b->real)
    {
        /* F INCR / F DECR place (probe RX02). Only as a statement: used as a value it is
         * refused by real_misplaced. */
        e->real = e->b->real;
        note_real(lw, e->real);
    }
    e->size = e->b->size;
    e->nonneg = e->b->nonneg;
    st = pointer_step_store(lw, n, e);
    return st ? st : e;
}

/* A binary operator on REAL or REAL8 values. */
static ir_expr *real_binary(lowerer *lw, const fe_node *n, ir_expr_kind k, ir_expr *a, ir_expr *b)
{
    ir_expr *e;
    /* REAL beside REAL (a REAL beside an INTEGER is ILLEGAL DATA TYPE before we
     * get here, probes MIX01-MIX04). ** on a REAL (F AXI) is not built. */
    if (k == IRX_POW && a->real && lw->res->opt.data_layout == 100)
    {
        /* ND-100 (RP01, RP05): a REAL base and a 16-bit INTEGER exponent, through the
         * library (5RCVD, 5DXI, 5DCVR). A literal base is not folded either (RM63: its four
         * words go to 5DXI; the back end refuses the exponents not measured with it). A
         * 32-bit exponent was not probed. */
        if (b->real || (b->kind != IRX_CONST && b->size > 2) || b->kind == IRX_STORE)
        {
            refuse(lw, n, "** on a REAL with this base or exponent (BUGS.md nd100 D45)");
            return NULL;
        }
        e = new_real_cls(lw, k, a->real);
        e->a = a;
        e->b = fit(lw, b, 2);
        return e;
    }
    if (k == IRX_POW && a->real && !b->real && b->size <= 4)
    {
        /* a REAL base, an INTEGER exponent: F AXI (probe RX01) */
        e = new_real_cls(lw, k, a->real);
        e->a = a;
        e->b = fit(lw, b, 4);
        return e;
    }
    if (!a->real || !b->real || k == IRX_POW)
    {
        refuse(lw, n, k == IRX_POW ? "** on a REAL" : "REAL beside a number that is not REAL");
        return NULL;
    }
    if (a->kind == IRX_CONST && b->kind == IRX_CONST && lw->res->opt.data_layout == 100 &&
        a->real == IR_REAL_F && b->real == IR_REAL_F && k != IRX_POW)
    {
        /* ND-100: PLANC-100 F folds two literals in the four-word form and cuts the result
         * to three words where it is stored (RM07, RK02; nd100_real_fold, the * rule from 732
         * measured products, docs/measurements/real-nd100-fold-2026-10-21.md section 5) */
        uint16_t r[4];
        uint16_t w[3];
        int op = k == IRX_ADD   ? '+'
                 : k == IRX_SUB ? '-'
                 : k == IRX_MUL ? '*'
                 : k == IRX_DIV ? '/'
                                : 0;

        if (op == 0 || a->has_wide != 1 || b->has_wide != 1 ||
            nd100_real_fold(op, a->wide, b->wide, r) != 1 || nd100_real_cut(r, w) != 1)
        {
            refuse(lw, n,
                   "arithmetic on two REAL literals outside what is measured (BUGS.md nd100 D45)");
            return NULL;
        }
        e = new_real_const_100(lw, w);
        e->has_wide = 1;
        memcpy(e->wide, r, sizeof e->wide);
        return e;
    }
    if (a->kind == IRX_CONST && b->kind == IRX_CONST)
    {
        /* The real compiler folds "0.1 + 0.2" and "(1.5 + 2.5) * 2.0" into one constant
         * (probe RL22: F MOVE 8B). In which arithmetic is not measured. */
        refuse(lw, n, "arithmetic on two REAL literals");
        return NULL;
    }
    if (a->real != b->real)
    {
        /* a REAL beside a REAL8: the REAL is converted, a literal is a REAL8 constant
         * (probes RD62, RD64, RD71) */
        if (a->real == IR_REAL_D)
        {
            b = to_real8(lw, n->kids[1], b);
        }
        else
        {
            a = to_real8(lw, n->kids[0], a);
        }
    }
    e = new_real_cls(lw, k, a->real);
    e->a = a;
    e->b = b;
    return e;
}

/* A binary operator in a value: arithmetic here, relations in `relation`. */
static ir_expr *lower_binary_value(lowerer *lw, const fe_node *n)
{
    ir_expr_kind k;
    ir_expr *a;
    ir_expr *b;
    ir_expr *e;
    if (n->nkids != 2)
    {
        lw->failed = 1;
        return NULL;
    }
    switch (n->op)
    {
    case PLANC_OP_PLUS:
        k = IRX_ADD;
        break;
    case PLANC_OP_MINUS:
        k = IRX_SUB;
        break;
    case PLANC_OP_STAR:
        k = IRX_MUL;
        break;
    case PLANC_OP_SLASH:
        k = IRX_DIV;
        break;
    case PLANC_OP_POWER:
        k = IRX_POW;
        break;
    case PLANC_OP_EQ:
    case PLANC_OP_NE:
    case PLANC_OP_GT:
    case PLANC_OP_LT:
    case PLANC_OP_GE:
    case PLANC_OP_LE:
        return relation(lw, n);
    default:
        refuse(lw, n, "this operator in a value");
        return NULL;
    }
    a = lower_expr(lw, n->kids[0]);
    b = lower_expr(lw, n->kids[1]);
    if (!a || !b)
    {
        return NULL;
    }
    if (a->real || b->real)
    {
        return real_binary(lw, n, k, a, b);
    }
    e = fold_constants(lw, n, k, IRC_EQ, a, b);
    if (e != NULL)
    {
        return e; /* between constants: see fold_constants */
    }
    if (k == IRX_DIV)
    {
        return divide(lw, n, k, a, b, n->kids[1]);
    }
    return binary(lw, n, k, a, b);
}

/* A store between a REAL and a REAL8: the conversion the real compiler makes. Returns 0 when it
 * is refused. */
static int store_real_conversion(lowerer *lw, const fe_node *n, ir_expr *place, ir_expr **pv)
{
    ir_expr *value = *pv;

    if (value->real != place->real && place->real == IR_REAL_D && value->real == IR_REAL_F)
    {
        /* a REAL literal or named constant into a REAL8 is a REAL8 constant (probes RL19,
         * RD64, RD70); a REAL data-element or element into a REAL8 data-element or element
         * is F DCONV r,d with no register, unless both are elements (RD62 line 11, RD82); an
         * operation is converted into a register first (RD82). */
        if (value->kind == IRX_CONST)
        {
            value = coerce_real_const(lw, n->kids[0], value, IR_REAL_D, 1);
            if (!value)
            {
                return 0;
            }
        }
        else if (n->kind == N_STORE && real_store_place(place) && real_store_place(value))
        {
            ir_expr *c = new_real_cls(lw, IRX_FTOD, IR_REAL_D);
            c->a = value;
            c->shape = 1; /* the conversion of the store itself (ir.h, IRX_FTOD) */
            value = c;
        }
        else if (n->kind == N_STORE && real_store_place(place) && real_store_operation(lw, value))
        {
            ir_expr *c = new_real_cls(lw, IRX_FTOD, IR_REAL_D);
            c->a = value;
            c->shape = 2; /* the conversion of a store of an operation (ir.h, IRX_FTOD) */
            value = c;
        }
        else
        {
            refuse(lw, n, "a store of this kind of REAL into a REAL8 (not measured)");
            return 0;
        }
    }
    else if (value->real != place->real && place->real == IR_REAL_F && value->real == IR_REAL_D)
    {
        /* a REAL8 into a REAL: D FCONR d,r for two data-elements or elements (RD62 line 12,
         * RD82), and an operation is converted into a register first (D FCONR D4,F1; F1 =: r,
         * RD62 line 16, RD82) */
        if (n->kind == N_STORE && real_store_place(place) && value->kind != IRX_CONST &&
            real_store_place(value))
        {
            ir_expr *c = new_real_cls(lw, IRX_DTOF, IR_REAL_F);
            c->a = value;
            c->shape = 1; /* the conversion of the store itself (ir.h, IRX_DTOF) */
            value = c;
        }
        else if (n->kind == N_STORE && real_store_place(place) && real_store_operation(lw, value))
        {
            ir_expr *c = new_real_cls(lw, IRX_DTOF, IR_REAL_F);
            c->a = value;
            c->shape = 2; /* the conversion of a store of an operation (ir.h, IRX_DTOF) */
            value = c;
        }
        else
        {
            refuse(lw, n, "a store of this kind of REAL8 into a REAL (not measured)");
            return 0;
        }
    }
    *pv = value;
    return 1;
}

/* A store (=:) or a change (:=:) used as a value. */
static ir_expr *lower_store_value(lowerer *lw, const fe_node *n)
{
    const fe_node *target = n->nkids > 1 ? n->kids[1] : NULL;
    ir_expr *value;
    ir_expr *place;
    ir_expr *e;
    if (!target)
    {
        refuse(lw, n, "a store into this kind of data-element");
        return NULL;
    }
    if (is_array_node(n->kids[0]) || is_array_node(target))
    {
        refuse(lw, n, "a store of a whole array or of text");
        return NULL;
    }
    value = lower_expr(lw, n->kids[0]);
    /* a plain store, and ":=:" for the ND-500 layout (probe PKU02): src/planc/fe/packed.inc */
    lw->bits_ok = n->kind == N_STORE || lw->res->opt.data_layout != 100;
    if (target->kind == N_CALL && target->sym && target->sym->std &&
        strcmp(target->sym->key, "BIT") == 0)
    {
        place = std_bit(lw, target, 1); /* BIT(word, bit) as a store target */
    }
    else
    {
        place = lower_place(lw, target);
    }
    lw->bits_ok = 0;
    if (!value || !place)
    {
        return NULL;
    }
    if (place->kind == IRX_BITFIELD && place->shape == 1 &&
        (n->kind != N_STORE || value->kind != IRX_CONST || value->value != 1))
    {
        /* BIT(word, bit) as a store target: only "TRUE =: BIT(i,3)" is measured
         * (tests/oracle exp QE38; std_bit) */
        refuse(lw, n, "a store into BIT of anything but TRUE (not measured)");
        return NULL;
    }
    if (value->is_bool != place->is_bool && value->kind != IRX_CONST)
    {
        refuse(lw, n, "a store between a BOOLEAN and a number");
        return NULL;
    }
    if (!store_real_conversion(lw, n, place, &value))
    {
        return NULL;
    }
    if (value->real != place->real)
    {
        /* a REAL goes into a REAL by =: or :=: ; a REAL into an INTEGER is not built
         * (BUGS.md B3) */
        refuse(lw, n, "this store of or into a REAL");
        return NULL;
    }
    /* ir.h, holds_ptr: the place is of a pointer type (or its type is not known
     * here, which is taken as "may be one") */
    if (!target->type || target->type->kind == TY_POINTER)
    {
        place->holds_ptr = 1;
    }
    if (value->kind == IRX_CONST && place->size < 4 && !place->real && !place->is_bool &&
        place->kind != IRX_BIT && (place->kind != IRX_BITFIELD || place->short_range) &&
        place->kind != IRX_BITELEM)
    {
        /*
         * A LITERAL STORED INTO A BYTE OR HALFWORD IS CUT AT COMPILE TIME
         *
         * Rule: a literal that does not fit the size of the place, with or without sign,
         *   is cut to its low bits and read as the place's type says (no sign for BYTE,
         *   with sign for INTEGER1 and INTEGER2). A literal that fits stays as written:
         *   -1 into a BYTE is loaded as BY2 := -1B, the short form, not as 255. The value
         *   handed on in a chain is read from those bits as the place's type says; the
         *   back ends do that (emit_c.c gen_widen; the ND-500 loads the byte register).
         * Evidence: PLANC-500 G, tests/oracle/exp QE02 ("300 =: by =: iv" is BY1 := 54B;
         *   BY1 =: by; W1 =: iv, prints 44 44) and QE58 (70000 into an INTEGER2 is
         *   H2 := 10560B, prints 4464; -1 into a BYTE is BY2 := -1B and hands on 255).
         *   The manual says the same of the value: the value of a store is the value
         *   stored (RM 6146).
         * Not measured: a cut literal whose bits read with sign are small (511 into an
         *   INTEGER1); it is written here as the place's type reads it.
         * Not here: a component of some bits (PKU08 hands on the uncut register) - except
         *   a range with a negative bound in fewer bits than it needs (ir.h, short_range;
         *   BUGS.md A19), whose place has the bytes of its bits: PLANC-500 G cuts the
         *   literal to them, -129 into (-129:127) is BY3 := 177B, -32769 into (-32769:0)
         *   H3 := 77777B (tests/oracle/dcl PKR02 line 115, PKW01 line 376).
         */
        if (place->size == 1 && !(value->value >= -128 && value->value <= 255))
        {
            value->value = place->nonneg ? (int32_t)(uint8_t)value->value : (int32_t)(int8_t)value->value;
        }
        else if (place->size == 2 && !(value->value >= -32768 && value->value <= 65535))
        {
            value->value =
                place->nonneg ? (int32_t)(uint16_t)value->value : (int32_t)(int16_t)value->value;
        }
        value->nonneg = value->value >= 0;
    }
    e = new_expr(lw, n->kind == N_STORE ? IRX_STORE : IRX_CHANGE, place->size);
    e->a = fit(lw, value, place->size);
    e->b = place;
    e->nonneg = place->nonneg;
    e->is_bool = place->is_bool;
    e->real = place->real;
    return e;
}

/* A call used as a value. */
/*
 * THE CODE OF AN INLINE INVOCATION
 *
 * Rule: no code is made for an INLINE routine itself; at every invocation its body, as the
 *   front end read it again there (fe_node.inline_body, parse.c inline_expand), is lowered in
 *   place of the call, in the frame of the invoking routine, on the line of the invocation:
 *   - an actual parameter (and the in-value) that is a plain data-element of the size of the
 *     formal is not copied: the body uses that data-element itself;
 *   - any other actual (a constant, an expression) is worked out into a new slot of the
 *     invoking routine's frame, first the in-value, then the parameters from left to right;
 *   - the body's own locals get slots of that frame at every invocation (on the ND-500 the
 *     same ones again: THE WORDS OF AN INLINE INVOCATION);
 *   - the RETURN that ends the body puts its value where the call's value is wanted and the
 *     code runs on behind the body (G "GO 2B", F "JMP * 1": a jump to the next instruction).
 * Evidence: PLANC-500 G and PLANC-100 F, tests/oracle/be IL01 to IL05 (listings and the
 *   F object; docs/measurements/inline-code-2026-12-13.md): IL02 "w dbl" reads w (G
 *   "W1 := w", F "LDA I"), "7 dbl" stores 7 to a slot first; IL03 show(3) and show(w + 1)
 *   store to new slots (G B.24B, B.30B; F B-172, B-171), show(w) reads w; IL04 the local T of
 *   the two expansions lies in two slots (G B.40B and B.44B); IL05 from an ordinary routine,
 *   whose parameter and local are used where they lie, the second invocation in a RETURN.
 * Limit: refused by name, because not measured: an invocation anywhere but the first thing
 *   a statement works out (the call alone, the left-most operand of an expression statement
 *   or of the value before RETURN, or the value of an OUTPUT with a constant device); an
 *   invocation inside a routine inside a
 *   routine, a FOR over a list or ON; a routine with another word besides INLINE; a type
 *   that is no integer, BOOLEAN or the like (scalar_of; no REAL, record, array); an actual
 *   that is an array element, a field or a call; a body that writes a formal or @, that has
 *   RETURN anywhere but as its last statement on the ND-100 (the ND-500 builds it: RETURN
 *   BEFORE THE END OF AN INLINE BODY), or ERRETURN, ON, a label, GO, a routine.
 *   On the ND-500 the words and the end of the body are those of G (THE WORDS OF AN INLINE
 *   INVOCATION, below: argument words kept, the out-value word and the locals given back,
 *   the value in W1 and GO 2B); the ND-100 keeps new words at every invocation and stores
 *   the value into the out-value word (PLANC-100 F not measured for this); the error exit
 *   of a routine called in the body is that of the invoking routine (G gives an OUTPUT in the
 *   body of IL03 the exit of a routine, "IF -K GO ..; RETK", in the main program).
 */
static void lower_block(lowerer *lw, const fe_node *block);

static const char *inl_body_refusal(const fe_node *n, const struct inl_state *st, int last)
{
    uint32_t i;
    const char *why;
    if (!n)
    {
        return NULL;
    }
    switch (n->kind)
    {
    case N_ERRETURN:
    case N_ON:
    case N_ROUTINE:
    case N_GO:
    case N_LABELLED:
    case N_ERRCODE:
        return "an INLINE body with ERRETURN, ON, GO, a label or a routine (not measured)";
    case N_RETURN:
        if (!last && !st->early_ok)
        {
            /* the ND-500 builds it (RETURN BEFORE THE END OF AN INLINE BODY) */
            return "RETURN in an INLINE body other than as its last statement, on the ND-100 "
                   "(PLANC-100 F not measured)";
        }
        break;
    case N_STORE:
    case N_CHANGE:
    case N_UNARY:
    case N_FOR:
    {
        const fe_node *w = NULL;
        if ((n->kind == N_STORE || n->kind == N_CHANGE) && n->nkids == 2)
        {
            w = n->kids[1];
        }
        else if (n->kind == N_UNARY && (n->op == PLANC_OP_PLUSPLUS ||
                                        n->op == PLANC_OP_MINUSMINUS) && n->nkids)
        {
            w = n->kids[0];
        }
        else if (n->kind == N_FOR && n->nkids)
        {
            w = n->kids[0];
        }
        if (w && w->kind == N_INVALUE)
        {
            return "an INLINE body that writes @ (not measured)";
        }
        if (w && w->kind == N_NAME)
        {
            int k;
            for (k = 0; k < st->nformals; k++)
            {
                if (st->formal[k] == w->sym)
                {
                    return "an INLINE body that writes a formal parameter (not measured)";
                }
            }
        }
        if (n->kind == N_CHANGE && n->nkids == 2 && n->kids[0] &&
            (n->kids[0]->kind == N_INVALUE || n->kids[0]->kind == N_NAME))
        {
            int k;
            if (n->kids[0]->kind == N_INVALUE)
            {
                return "an INLINE body that writes @ (not measured)";
            }
            for (k = 0; k < st->nformals; k++)
            {
                if (st->formal[k] == n->kids[0]->sym)
                {
                    return "an INLINE body that writes a formal parameter (not measured)";
                }
            }
        }
        break;
    }
    case N_CALL:
        if (n->sym && n->sym->type && n->sym->type->kind == TY_ROUTINE &&
            ((n->sym->std && strcmp(n->sym->key, "ADDR") == 0) ||
             (!n->sym->std && (n->sym->type->mods & (MOD_STANDARD | MOD_REFERENCE)))))
        {
            /* a routine that takes the address of what it is given */
            for (i = 0; i < n->nkids; i++)
            {
                const fe_node *k = n->kids[i];
                int j;
                if (k && k->kind == N_INVALUE)
                {
                    return "the address of @ in an INLINE body (not measured)";
                }
                for (j = 0; k && k->kind == N_NAME && j < st->nformals; j++)
                {
                    if (st->formal[j] == k->sym)
                    {
                        return "the address of a formal parameter in an INLINE body (not "
                               "measured)";
                    }
                }
            }
        }
        break;
    default:
        break;
    }
    for (i = 0; i < n->nkids; i++)
    {
        /* a RETURN may be the last statement of the body's own list only */
        why = inl_body_refusal(n->kids[i], st, 0);
        if (why)
        {
            return why;
        }
    }
    return NULL;
}

/* 1 when `a` may stand for a formal of type `t` itself: a plain data-element of the same
 * size, no REAL. */
static int inl_is_alias(lowerer *lw, const fe_node *a, const fe_type *t)
{
    scalar sa;
    scalar sf;
    if (!a || a->kind != N_NAME || !a->sym || a->sym->kind != SY_VAR || !a->sym->type ||
        real_type_here(lw, a->sym->type) || !scalar_of(lw, a->sym->type, &sa) ||
        !scalar_of(lw, t, &sf))
    {
        return 0;
    }
    return sa.size == sf.size;
}

/* An actual worked out into a slot: a constant or an expression (IL02, IL03). */
static int inl_is_value(const fe_node *a)
{
    if (!a)
    {
        return 0;
    }
    if (a->kind == N_INT || a->kind == N_CHAR || a->kind == N_BOOL || a->kind == N_BINARY)
    {
        return 1;
    }
    return a->kind == N_UNARY && a->op != PLANC_OP_PLUSPLUS && a->op != PLANC_OP_MINUSMINUS;
}

/* The slot of one actual (in-value or parameter): `a` worked out and stored there. Returns
 * 0 after a refusal. */
static int inl_slot(lowerer *lw, const fe_node *at, const fe_node *a, const fe_type *t,
                    uint32_t *offset)
{
    scalar s;
    ir_expr *v;
    if (!inl_is_value(a))
    {
        refuse(lw, at,
               "this kind of actual parameter or in-value of an INLINE routine (not measured)");
        return 0;
    }
    if (!scalar_of(lw, t, &s))
    {
        lw->failed = 1;
        return 0;
    }
    v = lower_expr(lw, a);
    if (!v)
    {
        return 0;
    }
    *offset = frame_alloc(lw, (uint32_t)s.size, (uint32_t)s.size);
    emit_store(lw, fit(lw, v, s.size), new_local(lw, *offset, s.size), a);
    return 1;
}

/*
 * INLINE WITH STANDARD IN ITS HEADING (gap list row 25)
 *
 * Rule: "ROUTINE INLINE STANDARD" and "ROUTINE STANDARD INLINE" give the same object. The
 *   body is expanded at the invocation as for INLINE; the constant actual is stored as a
 *   VALUE into a new slot of the frame, and the formal is read through that slot as if it
 *   held an address (STANDARD: parameters by reference, RM ND-60.117.5 appendix, "the
 *   corresponding word contains the address of the data-element"); the value of RETURN
 *   stays in its register, GO 2B behind it.
 * Evidence: PLANC-500 G, tests/oracle exp/QH05, exp/QH06 line 9, "f(4) =: n" with the body
 *   "x + 1 RETURN": W MOVE 4B,B.24B; W1 := IND(B.24B); W1 + 1B; GO 2B; W1 =: n. The two
 *   objects are equal byte for byte. Run under nd500x the program stops with a protection
 *   violation at data address 4: the read goes through the value 4 (real-compiler-faults.md).
 * Limit: one INTEGER parameter, an INTEGER out-value, no in-value, the body one
 *   "value RETURN", the actual a constant, the invocation the left side of a store
 *   statement, the ND-500. Anything else and the ND-100 stay refused by name; the host back
 *   end refuses it (ir_unit.inline_standard).
 */
static int inline_standard_measured(lowerer *lw, const fe_node *n, const fe_node *r,
                                    const fe_type *rt)
{
    const fe_node *body = r->kids[0];
    const fe_node *st = lw->inl_stmt;
    const fe_type *p = rt->nparams == 1 ? rt->params[0] : NULL;
    return lw->res->opt.data_layout != 100 && rt->nparams == 1 && p &&
           p->kind == TY_INTEGER && p->bits == 0 && !p->has_range &&
           (!rt->in || rt->in->kind == TY_VOID) && rt->out && rt->out->kind == TY_INTEGER &&
           rt->out->bits == 0 && !rt->out->has_range && n->nkids == 1 && n->kids[0] &&
           n->kids[0]->kind == N_INT && body && body->nkids == 1 && body->kids[0] &&
           body->kids[0]->kind == N_RETURN && body->kids[0]->nkids == 1 && st &&
           st->kind == N_STORE && st->nkids == 2 && st->kids[0] == n && st->kids[1] &&
           st->kids[1]->kind == N_NAME;
}

static ir_expr *lower_inline_call_words(lowerer *lw, const fe_node *n, uint32_t *kept);

/*
 * THE WORDS OF AN INLINE INVOCATION (ND-500; plan-cross-compilers.md row 33)
 *
 * Rule: in the frame of the invoking routine, an invocation takes, from the point the
 *   invocations before it left (inl_top; at the first one the top of the frame):
 *   - a word for every actual that is not used in place (a constant, an expression;
 *     lower_inline_call), from left to right. These words are KEPT: no later invocation
 *     uses them again;
 *   - with an out-value, the word for it, which nothing writes;
 *   - the words of the body's locals.
 *   The out-value word and the locals are given back when the invocation ends: the next
 *   invocation puts its own there again. The frame is as long as the highest point reached.
 *   The RETURN that ends the body leaves its value in W1 and jumps to the end of the body
 *   ("W1 := W3; GO 2B"; IRX inline_go); the value is not stored into the out-value word.
 * Evidence: PLANC-500 G, tests/oracle/be IL01-IL15 (octal, from B): IL07, three calls with
 *   constants: a/t/u at 40/50/54, 44/54/60, 50/60/64; IL08 the fourth at 54/64/70; IL09
 *   (m + 1, w, 5, m): a 40 t 50 u 54, then t 50 u 54 (w used in place), a 44 t 54 u 60, t 54
 *   u 60; IL12 (no locals) frame 54B; IL13 (one local); IL11 (two INLINE routines); IL03 (no
 *   out-value: no word for it, frame 34B); IL15 (the main program, two parameters).
 * Limit: the ND-100 keeps its own way (PLANC-100 F not measured for this): every word new
 *   at every invocation, the value stored into the out-value word. A word for anything else
 *   made after an invocation lies above all words of the invocations, and the next
 *   invocation starts above it (not measured). A RETURN before the end of the body: RETURN
 *   BEFORE THE END OF AN INLINE BODY (IL14: W1 := 11B; GO 6B).
 */
static ir_expr *lower_inline_call(lowerer *lw, const fe_node *n)
{
    ir_expr *result;
    uint32_t kept;
    int saved = lw->inl_alloc;
    int words = lw->res->opt.data_layout != 100;
    if (words && !lw->inl_top_set)
    {
        lw->inl_top = lw->routine->frame_size;
        lw->inl_top_set = 1;
    }
    kept = lw->inl_top;
    lw->inl_alloc = words;
    result = lower_inline_call_words(lw, n, &kept);
    if (words)
    {
        lw->inl_top = kept; /* the out-value word and the locals are given back */
    }
    lw->inl_alloc = saved;
    return result;
}

/* lower_inline_call; *kept: where the kept argument words end */
static ir_expr *lower_inline_call_words(lowerer *lw, const fe_node *n, uint32_t *kept)
{
    const fe_node *r = n->inline_body;
    const fe_type *rt = n->sym->type;
    struct inl_state st;
    rctx icx;
    rinfo iri;
    scalar s;
    uint32_t first = 0;
    uint32_t off;
    int i;
    int saved_exit;
    const char *why;
    ir_expr *result = NULL;
    int std_inl;
    fsym *f;

    if (!r || r->nkids != 1 || !r->kids[0])
    {
        refuse(lw, n, "an INLINE invocation whose body was not kept by the front end");
        return NULL;
    }
    if (n != lw->inl_allowed)
    {
        refuse(lw, n,
               "an INLINE invocation that is not the first thing its statement works out "
               "(not measured)");
        return NULL;
    }
    lw->inl_allowed = NULL;
    if (lw->inl || lw->in_nested || lw->sub_depth || lw->in_handler)
    {
        refuse(lw, n,
               "an INLINE invocation inside a routine inside a routine, a FOR over a list or "
               "ON (not measured)");
        return NULL;
    }
    if ((rt->mods & ~MOD_STANDARD) != MOD_INLINE || rt->nparams < 0 ||
        rt->nparams > MAX_PARAMS || (int)r->nformals != rt->nparams)
    {
        refuse(lw, n, "an INLINE routine with another word in its heading (not measured)");
        return NULL;
    }
    std_inl = (rt->mods & MOD_STANDARD) != 0;
    if (std_inl && !inline_standard_measured(lw, n, r, rt))
    {
        refuse(lw, n,
               "an INLINE STANDARD routine other than VOID,INTEGER (INTEGER) with the body "
               "\"value RETURN\", invoked with a constant and stored into a data-element, or "
               "on the ND-100 (not measured)");
        return NULL;
    }
    memset(&st, 0, sizeof st);
    st.nformals = rt->nparams;
    st.early_ok = lw->res->opt.data_layout != 100;
    st.end_label = -1;
    if (r->kids[0]->nkids && r->kids[0]->kids[r->kids[0]->nkids - 1] &&
        r->kids[0]->kids[r->kids[0]->nkids - 1]->kind == N_RETURN)
    {
        st.last_ret = r->kids[0]->kids[r->kids[0]->nkids - 1];
    }
    for (i = 0; i < rt->nparams; i++)
    {
        st.formal[i] = r->formals[i];
        if (real_type_here(lw, rt->params[i]) || !scalar_of(lw, rt->params[i], &s))
        {
            refuse(lw, n, "an INLINE routine with a parameter of this type (not measured)");
            return NULL;
        }
    }
    if ((rt->in && rt->in->kind != TY_VOID &&
         (real_type_here(lw, rt->in) || !scalar_of(lw, rt->in, &s))) ||
        (rt->out && rt->out->kind != TY_VOID &&
         (real_type_here(lw, rt->out) || !scalar_of(lw, rt->out, &s))))
    {
        refuse(lw, n, "an INLINE routine with an in-value or out-value of this type (not "
                      "measured)");
        return NULL;
    }
    {
        const fe_node *body = r->kids[0];
        uint32_t k;
        for (k = 0; k < body->nkids; k++)
        {
            why = inl_body_refusal(body->kids[k], &st, k + 1 == body->nkids);
            if (why)
            {
                refuse(lw, n, why);
                return NULL;
            }
        }
    }
    if (n->nkids != (uint32_t)rt->nparams + (rt->in && rt->in->kind != TY_VOID ? 1u : 0u))
    {
        refuse(lw, n, "an INLINE invocation with another number of parameters");
        return NULL;
    }

    iri = *lw->cx->info;
    memset(&iri.sig, 0, sizeof iri.sig);
    iri.sig.ok = 1;
    iri.sig.value_slot = -1;
    iri.node = r;
    memset(&icx, 0, sizeof icx);
    icx.up = lw->cx;
    icx.node = r;
    icx.info = &iri;
    st.cx = &icx;
    st.line = lw->res->tokens[n->tok].global_line;

    /* the in-value, then the parameters from left to right (IL02, IL04), lowered in the
     * invoking routine's context */
    if (rt->in && rt->in->kind != TY_VOID)
    {
        if (inl_is_alias(lw, n->kids[0], rt->in))
        {
            st.in_alias = n->kids[0];
        }
        else
        {
            if (!inl_slot(lw, n, n->kids[0], rt->in, &off))
            {
                return NULL;
            }
            iri.sig.value_slot = (int32_t)off;
            (void)scalar_of(lw, rt->in, &s);
            iri.sig.in_size = (uint8_t)s.size;
        }
        first = 1;
    }
    for (i = 0; i < rt->nparams; i++)
    {
        const fe_node *a = n->kids[first + (uint32_t)i];
        if (inl_is_alias(lw, a, rt->params[i]))
        {
            st.alias[i] = a;
            continue;
        }
        if (!inl_slot(lw, n, a, rt->params[i], &off))
        {
            return NULL;
        }
        (void)scalar_of(lw, rt->params[i], &s);
        /* the formal is a local of the body's context; with STANDARD it is read as an
         * address, IND(slot), though the slot holds the value (G, QH05: W MOVE 4B,B.24B;
         * W1 := IND(B.24B); real-compiler-faults.md) */
        lw->cx = &icx;
        f = add_fsym(lw, r->formals[i], std_inl ? F_REF : F_SLOT, off);
        if (std_inl)
        {
            f->std_ref = 1;
        }
        lw->cx = icx.up;
    }
    *kept = lw->inl_top;
    if (std_inl)
    {
        /* the value stays in its register, GO 2B behind it (G, QH05, QH06). G still takes
         * a word of the frame for the out-value that nothing writes: its INIT gives the
         * frame 34B bytes where the parameter slot alone ends at 30B (QH05, QH06) */
        const fe_node *ret = r->kids[0]->kids[0];
        (void)frame_alloc(lw, 4u, 4u);
        lw->cx = &icx;
        result = lower_expr(lw, ret->kids[0]);
        lw->cx = icx.up;
        if (!result)
        {
            return NULL;
        }
        result = fit(lw, result, 4);
        result->inline_go = 1;
        lw->unit->inline_standard = 1; /* the host back end refuses it (ir.h) */
        return result;
    }
    if (rt->out && rt->out->kind != TY_VOID)
    {
        (void)scalar_of(lw, rt->out, &s);
        off = frame_alloc(lw, (uint32_t)s.size, (uint32_t)s.size);
        st.result = new_local(lw, off, s.size);
        st.result->nonneg = s.nonneg;
        st.result->is_bool = s.is_bool;
        iri.sig.out_size = (uint8_t)s.size;
    }

    /* the body, in its own context, on the invocation's line */
    saved_exit = lw->loop_exit;
    lw->loop_exit = -1;
    lw->cx = &icx;
    lw->inl = &st;
    lower_block(lw, r->kids[0]);
    lw->inl = NULL;
    lw->cx = icx.up;
    lw->loop_exit = saved_exit;
    if (lw->failed)
    {
        return NULL;
    }
    if (st.end_label >= 0)
    {
        /* RETURN BEFORE THE END OF AN INLINE BODY: the label they jump to */
        if (st.result && !st.value)
        {
            refuse(lw, n,
                   "an INLINE body with RETURN before its end whose last statement is not a "
                   "RETURN with a value (not measured)");
            return NULL;
        }
        if (st.value)
        {
            st.value->inline_end = st.end_label + 1;
        }
        else
        {
            ir_stmt *l = emit(lw, IRS_LABEL, n);
            l->label = st.end_label;
        }
    }
    if (st.value)
    {
        /* ND-500: the value in W1, GO to the end of the body (THE WORDS OF AN INLINE
         * INVOCATION) */
        result = st.value;
        result->inline_go = 1;
    }
    else if (st.result)
    {
        result = copy_expr(lw, st.result);
    }
    else
    {
        result = new_const(lw, 0); /* no value: the statement uses none */
    }
    return result;
}

/* Is n a call of an INLINE routine? */
static int is_inline_call(const fe_node *n)
{
    return n && n->kind == N_CALL && n->sym && !n->sym->std && n->sym->kind == SY_ROUTINE &&
           n->sym->type && n->sym->type->kind == TY_ROUTINE &&
           (n->sym->type->mods & MOD_INLINE) != 0;
}

/* The call of an INLINE routine that is the first thing the expression e works out: e
 * itself, or found through the left operand of stores, changes and binary operators. */
static const fe_node *first_inline_call(const fe_node *e)
{
    while (e)
    {
        if (is_inline_call(e))
        {
            return e;
        }
        if ((e->kind == N_STORE || e->kind == N_CHANGE || e->kind == N_BINARY) && e->nkids)
        {
            e = e->kids[0];
            continue;
        }
        return NULL;
    }
    return NULL;
}

/*
 * A ROUTINE AS THE TARGET OF A STORE (gap list row 19)
 *
 * Rule: "a =: rtn" is a call of rtn with a as its in-value; the value of the expression is
 *   a, read again after the call, not the out-value (RM ND-60.117.5 section 7.3, p.183).
 * Evidence: PLANC-500 G, tests/oracle dcl/QR24 line 10 "a =: rtn": W1 := a; CALL rtn,0B;
 *   IF K RET. exp/QE30 line 10 and exp/QF05 line 11 "i =: rtn =: j": the same call, then
 *   W2 := i; W2 =: j - QE30 prints 4 (rtn gives 5), QF05 prints 3 (rtn gives 5)
 *   (docs/measurements/cross-compiler-gaps-2026-12-17.md row 19).
 * Limit: the ND-500 layout; the stored value a plain INTEGER data-element of the module;
 *   rtn a routine of this module with a plain INTEGER in-value and out-value and no
 *   parameters (parse.c store_into_routine). Any other value or routine, the ND-100 and the
 *   host were not measured and stay refused by name.
 */
static ir_expr *store_into_routine_call(lowerer *lw, const fe_node *n)
{
    const fe_node *v = n->nkids == 1 ? n->kids[0] : NULL;
    const fe_type *rt = n->sym ? n->sym->type : NULL;
    ir_expr *e;
    if (lw->res->opt.data_layout == 100 || !v || v->kind != N_NAME || !v->sym ||
        v->sym->kind != SY_VAR || !v->type || v->type->kind != TY_INTEGER || v->type->bits != 0 ||
        v->type->has_range || find_fsym(lw, v->sym) || v->sym->count != 1 || !var_of(lw, v->sym) ||
        !rt || rt->kind != TY_ROUTINE || rt->nparams != 0 || !rt->in || rt->in->kind != TY_INTEGER ||
        rt->in->bits != 0 || rt->in->has_range || !rt->out || rt->out->kind != TY_INTEGER ||
        rt->out->bits != 0 || rt->out->has_range)
    {
        refuse(lw, n,
               "a routine as the target of a store other than a plain INTEGER of the module "
               "into a routine INTEGER,INTEGER without parameters, or on the ND-100 or the host "
               "(not measured)");
        return NULL;
    }
    e = lower_call(lw, n);
    if (!e)
    {
        return NULL;
    }
    if (e->kind != IRX_CALL || !e->a || e->a->kind != IRX_VAR)
    {
        refuse(lw, n, "a routine as the target of a store whose call is not a plain call "
                      "(not measured)");
        return NULL;
    }
    e->keeps_in = 1;
    lw->unit->store_into_rtn = 1; /* the host back end refuses it (ir.h) */
    return e;
}

static ir_expr *lower_call_value(lowerer *lw, const fe_node *n)
{
    if (n->flags & NF_STORE_INTO)
    {
        return store_into_routine_call(lw, n);
    }
    if (is_inline_call(n))
    {
        return lower_inline_call(lw, n);
    }
    if (!n->sym)
    {
        return lower_pointer_call(lw, n);
    }
    /* IND(rp) without parameters: measured on PLANC-100 F only (probes NP3, NP8) */
    if (n->sym->std && strcmp(n->sym->key, "IND") == 0 && n->nkids == 1 && n->type &&
        n->type->kind == TY_ROUTINE && lw->res->opt.data_layout == 100)
    {
        return lower_pointer_call(lw, n);
    }
    if (n->sym->std)
    {
        return lower_standard(lw, n);
    }
    return lower_call(lw, n);
}

/*
 * THE FOLD OF REAL LITERALS: + - * / minus and ABS between literals are worked out by the compiler
 *
 * Rule: an expression made of REAL literals, + - * /, a minus in front and ABS is one constant:
 *   the literals are doubles (nd_double_from_text), every operation is done on doubles and
 *   rounded by 7.2.7 (realnum.c), and the result is cut to the 32-bit word like a literal
 *   (the REAL8 constant when the module is behind $REAL-PRECISION 8 or more). A relation
 *   between two literals is NOT folded: F COMP2 const,const (RL28).
 * Evidence: RL28, RL30 (byte for byte).
 * Returns 1 when `n` is such an expression (the double in *d), 0 when it is not one, and -1
 *   after a refusal by name.
 */
static int fold_real(lowerer *lw, const fe_node *n, nd_double *d)
{
    nd_double a;
    nd_double b;
    int ra;
    int rb;

    if (!n)
    {
        return 0;
    }
    if (n->kind == N_REAL)
    {
        return nd_double_from_text(d, lw->res->tokens[n->tok].text) ? 1 : 0;
    }
    if (n->kind == N_NAME && n->sym && n->sym->kind == SY_CONST && n->sym->real_def)
    {
        /* a named REAL constant is the expression it was defined as (RL31: "pi * 2.0" is
         * the folded double of both) */
        return fold_real(lw, n->sym->real_def, d);
    }
    if (n->kind == N_UNARY && n->op == PLANC_OP_MINUS && n->nkids == 1)
    {
        ra = fold_real(lw, n->kids[0], d);
        if (ra == 1)
        {
            nd_double_neg(d);
        }
        return ra;
    }
    if (n->kind == N_CALL && n->sym && n->sym->std && strcmp(n->sym->key, "ABS") == 0 &&
        n->nkids == 1)
    {
        ra = fold_real(lw, n->kids[0], d);
        if (ra == 1)
        {
            d->neg = 0;
        }
        return ra;
    }
    if (n->kind == N_BINARY && n->nkids == 2 &&
        (n->op == PLANC_OP_PLUS || n->op == PLANC_OP_MINUS || n->op == PLANC_OP_STAR ||
         n->op == PLANC_OP_SLASH))
    {
        ra = fold_real(lw, n->kids[0], &a);
        rb = ra == 1 ? fold_real(lw, n->kids[1], &b) : 0;
        if (ra < 0 || rb < 0)
        {
            return -1;
        }
        if (ra != 1 || rb != 1)
        {
            return 0;
        }
        switch (n->op)
        {
        case PLANC_OP_PLUS:
            nd_add_signed(d, &a, &b);
            break;
        case PLANC_OP_MINUS:
            nd_sub_signed(d, &a, &b);
            break;
        case PLANC_OP_STAR:
            nd_mul_signed(d, &a, &b);
            break;
        default:
            nd_div_signed(d, &a, &b);
            break;
        }
        return 1;
    }
    return 0;
}

/* The constant of a folded expression where lower_expr needs a value; NULL with *handled 0
 * when `n` is no constant REAL expression. */
static ir_expr *lower_folded_real(lowerer *lw, const fe_node *n, int *handled)
{
    nd_double d;
    int r;

    *handled = 0;
    if ((n->kind != N_BINARY && n->kind != N_UNARY && n->kind != N_CALL) ||
        lw->res->opt.data_layout == 100)
    {
        return NULL;
    }
    r = fold_real(lw, n, &d);
    if (r == 0)
    {
        return NULL;
    }
    *handled = 1;
    if (r < 0)
    {
        return NULL;
    }
    return lw->real_double ? new_real8_const(lw, &d) : new_real_const(lw, nd_float_cut(&d));
}

static ir_expr *lower_expr(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    int handled;

    if (!n)
    {
        lw->failed = 1;
        return NULL;
    }
    if (lw->res->bool2 &&
        (n->kind == N_BOOL || (n->type && (n->type->kind == TY_BOOLEAN || n->type->kind == TY_ENUM))))
    {
        /* $OPTION BOOLEAN2-ENUMERATION2 (directives.inc): a BOOLEAN is 2 bytes there and
         * PLANC-500 G's code for a BOOLEAN value under the option is not measured (probe
         * QF27 holds a BOOLEAN only as the operand of SIZE, a constant) */
        refuse(lw, n, "a BOOLEAN or enumeration value under $OPTION BOOLEAN2-ENUMERATION2 (not measured)");
        return NULL;
    }
    e = lower_folded_real(lw, n, &handled);
    if (handled)
    {
        return e;
    }
    switch (n->kind)
    {
    case N_INT:
        return new_const(lw, (int32_t)n->ivalue);
    case N_CHAR:
        return new_const(lw, (int32_t)n->ivalue);
    case N_REAL:
        return lower_real_literal(lw, n);
    case N_NIL:
        return new_const(lw, 0); /* four zero bytes (CP 1.1) */
    case N_BOOL:
        e = new_const(lw, n->ivalue ? 1 : 0); /* TRUE is the word 1 (CP 1.1, CP 5) */
        e->is_bool = 1;
        /* TRUE and FALSE are literals with an identity (ir.h, literal): PLANC-500 G takes
         * one a register holds for the next store of it into some bits (tests/oracle/dcl
         * PKR13; src/planc/be-nd500/packed.inc, packed_store_bits) */
        e->literal = &bool_literal[n->ivalue ? 1 : 0];
        return e;
    case N_NAME:
        return lower_name_value(lw, n);
    case N_INDEX:
        return lower_index_value(lw, n);
    case N_FIELD:
    case N_INVALUE:
        lw->bits_ok = 1; /* a value read: src/planc/fe/packed.inc */
        e = lower_place(lw, n);
        lw->bits_ok = 0;
        return e;
    case N_ERRCODE:
        /* inside a handler: the ERRCODE slot of the frame, which the handler filled
         * from W1 on entry (CP 6.7). Outside a handler it is not measured (CP 13). */
        /*
         * ERRCODE OUTSIDE A HANDLER (ND-500)
         *
         * Rule: the same word of the frame as inside one, read as it stands.
         * Evidence: PLANC-500 G, tests/oracle exp QF19 line 6 and QJ11 line 11,
         *   "OUTPUT(1,'I8',ERRCODE)" with no handler around it: W MOVE B.14B:S,R.44B:S.
         * Limit: the ND-500; PLANC-100 F was not measured.
         */
        if (!lw->in_handler && lw->res->opt.data_layout == 100)
        {
            refuse(lw, n, "ERRCODE outside ON ... ENDON");
            return NULL;
        }
        /* its size is the machine's: 4 bytes on the ND-500, one word on the ND-100
         * (N_ON in this file; tests/oracle100 HN1, listing 512: LDA ,B -173) */
        return new_local(lw, frame_errcode(lw),
                         (int)fe_layout(lw->res->opt.data_layout)->frame_addr);
    case N_UNARY:
        return lower_unary_value(lw, n);
    case N_BINARY:
        return lower_binary_value(lw, n);
    case N_STORE:
    case N_CHANGE:
        return lower_store_value(lw, n);
    case N_CALL:
        return lower_call_value(lw, n);
    default:
        refuse(lw, n, "this kind of expression");
        return NULL;
    }
}

/* The condition of IF, WHILE and the like: a BOOLEAN. */
static ir_expr *lower_condition(lowerer *lw, const fe_node *n)
{
    ir_expr *e;
    if (!n)
    {
        lw->failed = 1;
        return NULL;
    }
    e = lower_expr(lw, n);
    if (e && !e->is_bool)
    {
        refuse(lw, n, "a condition that is not a BOOLEAN");
        return NULL;
    }
    return e;
}

/* ---- statements --------------------------------------------------------------------- */

static void lower_block(lowerer *lw, const fe_node *block);
static void lower_routine(lowerer *lw, rinfo *ri);
static void lower_statement(lowerer *lw, const fe_node *n);

/* Room in the frame of the routine being built (the outermost one, CP 2.4). */
static uint32_t frame_alloc(lowerer *lw, uint32_t size, uint32_t align)
{
    /* slot_align: nothing in a frame is aligned on more than the machine aligns on (THE
     * FRAME PER MACHINE) */
    /* the words of an INLINE invocation start at inl_top (THE WORDS OF AN INLINE
     * INVOCATION, lower_inline_call); frame_size stays the highest point reached */
    uint32_t base = lw->inl_alloc && lw->inl_top_set ? lw->inl_top : lw->routine->frame_size;
    uint32_t at = align_up(base, slot_align(lw, align));
    lw->alloc_before = base; /* for note_hidden */
    lw->alloc_at = at;
    if (at + size > lw->routine->frame_size)
    {
        lw->routine->frame_size = at + size;
    }
    if (lw->inl_alloc)
    {
        lw->inl_top = at + size;
        lw->inl_top_set = 1;
    }
    else if (lw->inl_top_set)
    {
        /* a word for anything else lies above all words of the invocations so far, and a
         * later invocation starts above it (not measured on G; no word is shared) */
        lw->inl_top = lw->routine->frame_size;
    }
    return at;
}

/* OUTPUT(device, format, value). The routine of the runtime library that is called is
 * chosen by the type of the VALUE, never by the format (code-patterns.md section 8). */
/* The statement of an OUTPUT or INPUT: linked into the routine's list, or (linked = 0)
 * made for an IRX_IO_VALUE that writes it where its value is worked out. */
static ir_stmt *io_stmt(lowerer *lw, int linked, ir_stmt_kind kind, const fe_node *at)
{
    return linked ? emit(lw, kind, at) : new_stmt(lw, kind, at);
}

/* Returns the statement, or NULL when it was refused. */
static ir_stmt *lower_output(lowerer *lw, const fe_node *call, int linked)
{
    const fe_node *fmt;
    const fe_node *val;
    ir_stmt *s;
    ir_expr *dev;
    ir_expr *v;

    if (call->nkids != 3 || !call->kids[1] || call->kids[1]->kind != N_STRING)
    {
        refuse(lw, call, "this form of OUTPUT");
        return NULL;
    }
    fmt = call->kids[1];
    val = call->kids[2];
    /* the operands are lowered before the statement is linked in: a call inside them
     * must not come after it */
    dev = fit(lw, lower_expr(lw, call->kids[0]), 4);
    if (linked && call->kids[0] && call->kids[0]->kind == N_INT && is_inline_call(val))
    {
        /* OUTPUT(1, format, an INLINE invocation): its body comes in front of the OUTPUT,
         * behind the device and the format (G and F, be/IL04 line 13) */
        lw->inl_allowed = val;
    }
    if (is_sub_array(val))
    {
        v = sub_array_argument(lw, val);
        if (v && array_element(val->kids[0]->sym->type)->kind != TY_BYTE)
        {
            refuse(lw, val, "OUTPUT of an array that is not BYTES");
            return NULL;
        }
        s = io_stmt(lw, linked, IRS_OUTPUT_TEXT, call);
    }
    else if (is_bytes_field(val))
    {
        /* a BYTES component of a record as the text (BUGS.md T6; tests/oracle/be TM02; the
         * ND-100: tests/oracle100 DRD5, DR4) */
        v = field_array_argument(lw, val);
        s = io_stmt(lw, linked, IRS_OUTPUT_TEXT, call);
    }
    else if (is_array_node(val))
    {
        v = array_argument(lw, val);
        if (v && val->kind != N_STRING && array_element(val->sym->type)->kind != TY_BYTE)
        {
            refuse(lw, val, "OUTPUT of an array that is not BYTES");
            return NULL;
        }
        s = io_stmt(lw, linked, IRS_OUTPUT_TEXT, call);
    }
    else
    {
        v = lower_expr(lw, val);
        if (v && v->is_bool)
        {
            s = io_stmt(lw, linked, IRS_OUTPUT_BOOL, call); /* #UTBO */
        }
        else if (v && v->real)
        {
            s = io_stmt(lw, linked, IRS_OUTPUT_REAL, call); /* #UTRE (BUGS.md B3) */
            if (v->real == IR_REAL_D && !lw->real_double)
            {
                /* a REAL8 is converted first, D FCONR d,F, and #UTRE gets the REAL (probe
                 * RD01 lines 13 to 15, R8L12). Behind $REAL-PRECISION 8 or more the
                 * 8 bytes go into R.44B as they are, D MOVE d,R.44B or D1 =: R.44B, for
                 * every floating value, a REAL8 too (RD56, RD57, RD66). */
                ir_expr *c = new_real_cls(lw, IRX_DTOF, IR_REAL_F);
                c->a = v;
                v = c;
            }
        }
        else
        {
            s = io_stmt(lw, linked, IRS_OUTPUT_INT, call); /* #UTI4, also for a BYTE */
        }
        if (!(v && v->real && lw->res->opt.data_layout == 100) &&
            !(v && v->real == IR_REAL_D)) /* (fit would give an 8-byte constant the size 4) */
        {
            v = fit(lw, v, 4);
        }
    }
    s->handler = lw->on_error; /* a library call is a call too (CP 6.7) */
    s->leave_slot = lw->leave_slot;
    s->e = dev;
    s->e2 = v;
    s->wide_real = (uint8_t)(lw->real_double && v && v->real == IR_REAL_D);
    s->format = add_string(lw, &lw->res->tokens[fmt->tok]);
    return s;
}

/* INPUT into a BYTES component of a record: read into the descriptor the component has. */
static ir_stmt *input_bytes_component(lowerer *lw, const fe_node *call, int linked,
                                      const fe_node *val)
{
    ir_stmt *s;
    ir_expr *dev;
    ir_expr *v;

    dev = fit(lw, lower_expr(lw, call->kids[0]), 4);
    v = field_array_argument(lw, val);
    if (!v)
    {
        return NULL;
    }
    s = io_stmt(lw, linked, IRS_INPUT_TEXT, call);
    s->handler = lw->on_error;
    s->leave_slot = lw->leave_slot;
    s->e = dev;
    s->e2 = v;
    s->format = add_string(lw, &lw->res->tokens[call->kids[1]->tok]);
    return s;
}

/* INPUT into an INTEGER, REAL or REAL8 component of a record of the module. */
static ir_stmt *input_field_component(lowerer *lw, const fe_node *call, int linked,
                                      const fe_node *val)
{
    ir_stmt *s;
    ir_expr *dev;
    ir_expr *v;

    dev = fit(lw, lower_expr(lw, call->kids[0]), 4);
    v = lower_expr(lw, val);
    if (!v)
    {
        return NULL;
    }
    if ((v->size != 4 && v->real != IR_REAL_D &&
         !(lw->res->opt.data_layout == 100 && v->size == 2 && !v->real)) ||
        v->is_bool)
    {
        refuse(lw, val, "INPUT into a component that is not an INTEGER or a REAL (not measured)");
        return NULL;
    }
    /* a REAL or REAL8 component: #INRE, then the slot goes into the component through a
     * register (RC21: F1 := R.44B; F1 =: comp  and  F DCONV R.44B,D1; D1 =: comp) */
    s = io_stmt(lw, linked, v->real ? IRS_INPUT_REAL : IRS_INPUT_INT, call);
    s->handler = lw->on_error;
    s->leave_slot = lw->leave_slot;
    s->e = dev;
    s->e2 = v;
    s->format = add_string(lw, &lw->res->tokens[call->kids[1]->tok]);
    return s;
}

/*
 * INPUT(device, format, place) - BUGS.md T1
 *
 * Rule: the parameter block is the one of OUTPUT - the device at R.24B, the format at
 *   R.30B - and the third word is where the result goes: a number (#INI4) comes back in
 *   R.44B and is moved into the place behind the call, as the copy back of a WRITE
 *   parameter; a text (#INBY) is read straight into the BYTES whose descriptor stands at
 *   R.44B, as for OUTPUT of a BYTES.
 * Evidence: PLANC-500 G, tests/oracle/be IN01 (data-elements of the module: an INTEGER,
 *   a BYTES, an element of an INTEGER ARRAY) and IN02 (an INTEGER and a BYTES of the
 *   frame): "INPUT(1,'I8',n)" is R := B.10B; W SET1 R.24B; BY BMOVE format,R.30B,14B;
 *   CALL #INI4; IF K RET; R := B.10B; W MOVE R.44B,n. The tutorial programs T0407 and
 *   T0811 read a line and print what was read.
 *   Also measured (PLANC-500 G, probes IN06 to IN13, all equal): a BYTES parameter (its
 *   descriptor word B.24B is copied to R.44B as for OUTPUT), an INTEGER READ WRITE
 *   parameter, an INTEGER component of a record of the frame, behind a pointer, of an
 *   element and of a WRITE record parameter (W2 := R.44B, then the store of any
 *   component), and a BYTES component of a record in all those places.
 * Limit: what was measured. An INTEGER value parameter is refused by the real compiler
 *   with ILLEGAL DATA TYPE "INPUT" (IN03), by the front end. A number into a place that is
 *   not an INTEGER of 4 bytes, an element of an array of the frame, a BOOLEAN, a part of a
 *   BYTES were not measured and are refused.
 * ND-100 (PLANC-100 F, tests/oracle100 NIN1 to NIN4, object and program equal in e2e_nd100):
 *   a whole 16-bit INTEGER (5INI4) and a whole BYTES (5INBY), of the module and of the frame;
 *   the code is src/planc/be-nd100/emit100_input.inc. Everything else is refused (BUGS.md nd100 D46).
 */
static ir_stmt *lower_input(lowerer *lw, const fe_node *call, int linked)
{
    const fe_node *val;
    const fe_node *base;
    ir_stmt *s;
    ir_expr *dev;
    ir_expr *v;
    fsym *f;
    int r8_elem_100;

    if (call->nkids != 3 || !call->kids[1] || call->kids[1]->kind != N_STRING || !call->kids[2])
    {
        refuse(lw, call, "this form of INPUT");
        return NULL;
    }
    val = call->kids[2];
    if (lw->res->opt.data_layout == 100 &&
        (val->kind != N_NAME || !val->sym || val->sym->kind != SY_VAR) &&
        !(val->kind == N_INDEX && val->nkids == 2 && val->kids[0] &&
          val->kids[0]->kind == N_NAME && val->kids[0]->sym &&
          val->kids[0]->sym->kind == SY_VAR) &&
        !(val->kind == N_FIELD && val->nkids >= 1 && val->kids[0] &&
          val->kids[0]->kind == N_NAME && val->kids[0]->sym &&
          val->kids[0]->sym->kind == SY_VAR && !is_bytes_field(val)) &&
        !(val->kind == N_FIELD && val->nkids >= 1 && val->kids[0] &&
          val->kids[0]->kind == N_INDEX && val->kids[0]->nkids == 2 && val->kids[0]->kids[0] &&
          val->kids[0]->kids[0]->kind == N_NAME && val->kids[0]->kids[0]->sym &&
          val->kids[0]->kids[0]->sym->kind == SY_VAR && val->type &&
          val->type->kind == TY_REAL && val->type->bits == 64) &&
        !(val->kind == N_FIELD && val->nkids == 1 && val->kids[0] &&
          val->kids[0]->kind == N_FIELD && val->kids[0]->nkids == 1 && val->kids[0]->kids[0] &&
          val->kids[0]->kids[0]->kind == N_NAME && val->kids[0]->kids[0]->sym &&
          val->kids[0]->kids[0]->sym->kind == SY_VAR && val->type &&
          val->type->kind == TY_REAL && val->type->bits == 64))
    {
        /* (the last two forms let through: a REAL8 component of an element of an array of
         * records, ar(i).x; PLANC-100 F gives no message, tests/oracle100 R8N4A; and of a
         * record inside a named record, o.i.x, R8N4H; field_place and the back end take
         * the measured shapes only) */
        /* ND-100 (PLANC-100 F): measured are a whole INTEGER, INTEGER4, REAL8 and BYTES and
         * an element of an INTEGER ARRAY of the module (tests/oracle100 NIN1 to NIN8; the
         * back end takes the measured shapes only), and a component of a named record
         * (NINF; the back end takes an INTEGER component of a record of the module only).
         * Other components and a part were not, and are refused (BUGS.md nd100 D46). */
        refuse(lw, val, "INPUT on the ND-100 into a component, an element or a part (not "
                        "measured, BUGS.md nd100 D46)");
        return NULL;
    }
    if (is_bytes_field(val))
    {
        /* a BYTES component of a record: read into the descriptor the component has, as
         * for OUTPUT of it (probe tests/oracle/be IN10 on PLANC-500 G) */
        return input_bytes_component(lw, call, linked, val);
    }
    if (val->kind == N_FIELD)
    {
        /* an INTEGER component of a record of the module: R := B.10B; W2 := R.44B;
         * R := address of the record; W2 =: R.4B (probe tests/oracle/be IN05 line 16 on
         * PLANC-500 G; the copy back of a WRITE parameter writes it the same way, TX02:
         * copy_back_slot in src/planc/be-nd500/regs.inc). Other records - in the frame, behind
         * a pointer, in an element - are not measured. */
        return input_field_component(lw, call, linked, val);
    }
    /* the data-element the third parameter names: the name itself, or the array of an
     * element */
    base = val->kind == N_INDEX && val->nkids == 2 ? val->kids[0] : val;
    if (!base || base->kind != N_NAME || !base->sym || base->sym->kind != SY_VAR)
    {
        refuse(lw, val, "INPUT into something that is not a data-element or an element");
        return NULL;
    }
    f = find_fsym(lw, base->sym);
    /* ND-100: an element of a REAL8 ARRAY parameter or of a REAL8 ARRAY declared in the
     * routine, its address from the frame word as for any other use of the element
     * (tests/oracle100 R8N41 a(1), R8N42 a(i), R8N43 m(1), R8N44 m(i); PLANC-100 F, no
     * message) */
    r8_elem_100 = lw->res->opt.data_layout == 100 && f && val->kind == N_INDEX &&
                  base->sym->type && array_element(base->sym->type) &&
                  array_element(base->sym->type)->kind == TY_REAL &&
                  array_element(base->sym->type)->bits == 64;
    if (f && (f->kind != F_SLOT || (lw->cx && f->offset < lw->cx->info->sig.end)) &&
        !(val->kind == N_NAME && is_array_node(val)) &&
        !(f->kind == F_SLOT && val->kind == N_NAME && base->sym->type &&
          (base->sym->type->kind == TY_INTEGER || real_type(lw, base->sym->type)) &&
          (base->sym->type->access & ACC_WRITE)) &&
        !(lw->res->opt.data_layout == 100 && f->kind == F_REF && val->kind == N_NAME &&
          base->sym->type && base->sym->type->kind == TY_REAL && base->sym->type->bits == 64) &&
        !r8_elem_100)
    {
        /* ND-100: a REAL8 parameter, WRITE or not, its frame word holds the address, which
         * goes to 5INRE (tests/oracle100 R8N38 a WRITE parameter, R8N40 a value parameter:
         * LDA ,B -172 ; STA ,X 12; PLANC-100 F gives no message for R8N40, and the number
         * read is in the caller's REAL8 after the call). */
        /* A parameter. An INTEGER WRITE parameter is a word of the frame copied back at
         * the return, and INPUT goes into it as into a local: W MOVE R.44B,B.24B (probe
         * IN05 line 12 on PLANC-500 G). An INTEGER value parameter gets ILLEGAL DATA TYPE
         * "INPUT" from the front end (IN03); the rest are not measured. */
        refuse(lw, val, "INPUT into a parameter (PLANC-500 G: ILLEGAL DATA TYPE \"INPUT\")");
        return NULL;
    }
    dev = fit(lw, lower_expr(lw, call->kids[0]), 4);
    if (val->kind == N_NAME && is_array_node(val))
    {
        v = array_argument(lw, val);
        if (!v)
        {
            return NULL;
        }
        if (array_element(val->sym->type)->kind != TY_BYTE)
        {
            refuse(lw, val, "INPUT into an array that is not BYTES");
            return NULL;
        }
        s = io_stmt(lw, linked, IRS_INPUT_TEXT, call);
    }
    else
    {
        if (val->kind == N_INDEX && f && !r8_elem_100)
        {
            refuse(lw, val, "INPUT into an element of an array of the frame (not measured)");
            return NULL;
        }
        v = lower_expr(lw, val);
        if (!v)
        {
            return NULL;
        }
        if (lw->res->opt.data_layout == 100)
        {
            /* ND-100: a 16-bit INTEGER or an element of an INTEGER ARRAY, and an INTEGER4,
             * read by 5INI4 (tests/oracle100 NIN1, NIN3, NIN4, NIN6, NIN7); a REAL8 read by
             * 5INRE (NIN8), a REAL through a REAL8 and 5INRE (NIN5, NIN9, NINA); a BOOLEAN
             * data-element read by 5INBO (NIND; the back end takes one of the module only). */
            const fe_type *bt = base->sym->type;
            if (bt && val->kind == N_INDEX)
            {
                bt = array_element(bt);
            }
            if (!bt || (v->is_bool && !(val->kind == N_NAME && bt->kind == TY_BOOLEAN)) ||
                !(((v->size == 2 || v->size == 4) && !v->real && bt->kind == TY_INTEGER) ||
                  (v->is_bool && bt->kind == TY_BOOLEAN) ||
                  (v->size == 8 && v->real == IR_REAL_D) ||
                  (v->size == 6 && v->real == IR_REAL_F && bt->kind == TY_REAL)))
            {
                refuse(lw, val, "INPUT on the ND-100 into a place that is not a 16-bit "
                                "INTEGER or a BYTES (not measured, BUGS.md nd100 D46)");
                return NULL;
            }
        }
        else if ((v->size != 4 && v->real != IR_REAL_D) || v->is_bool)
        {
            refuse(lw, val, "INPUT into a place that is not an INTEGER of 4 bytes (not measured)");
            return NULL;
        }
        /* a 32-bit REAL: #INRE, the number comes back in R.44B (probes RX03 to RX05) */
        s = io_stmt(lw, linked, v->real ? IRS_INPUT_REAL : IRS_INPUT_INT, call);
    }
    s->handler = lw->on_error; /* a library call is a call too (CP 6.7) */
    s->leave_slot = lw->leave_slot;
    s->e = dev;
    s->e2 = v;
    s->wide_real = (uint8_t)(lw->real_double && v && v->real == IR_REAL_D);
    s->format = add_string(lw, &lw->res->tokens[call->kids[1]->tok]);
    return s;
}

/* Evaluates a bound or a selector once: a constant or a plain data-element is used as it
 * is, anything else is worked out into a hidden local of the frame (CP 6.5: "a bound that
 * is an expression is worked out once into a temporary"). */
static ir_expr *once(lowerer *lw, ir_expr *e, int size, const fe_node *at)
{
    if (!e)
    {
        return NULL;
    }
    e = fit(lw, e, size);
    /* a word of an array descriptor read by MININDEX / MAXINDEX (shape 2, ND-500 only) is
     * kept in a word of its own like a value that was worked out: PLANC-500 G writes
     * W2 := B.34B:S; W2 =: B.54B:S for the limit MAXINDEX(v,1) and loops on B.54B (probe
     * GEN35 line 7) */
    if (e->kind == IRX_CONST ||
        ((e->kind == IRX_VAR || e->kind == IRX_LOCAL) && e->size == size && e->shape != 2))
    {
        return e;
    }
    return once_copy(lw, e, size, at);
}

/* Works the value out into a hidden local word of the frame, even when it is a
 * data-element that could be used as it is (once() is the form that keeps those). */
static ir_expr *once_copy(lowerer *lw, ir_expr *e, int size, const fe_node *at)
{
    ir_expr *slot;
    ir_expr *st;
    e = fit(lw, e, size);
    slot = new_local(lw, frame_alloc(lw, (uint32_t)size, (uint32_t)size), size);
    slot->nonneg = e->nonneg;
    st = new_expr(lw, IRX_STORE, size);
    st->a = e;
    st->b = slot;
    emit(lw, IRS_EVAL, at)->e = st;
    return slot;
}

static ir_expr *copy_expr(lowerer *lw, const ir_expr *e)
{
    ir_expr *c = fe_alloc(lw->res, sizeof *c);
    *c = *e;
    return c;
}

/* Marks every component of some bits in the expression tree e (ir.h, pin_index): the
 * control variable of a FOR in the step and compare at the end of the loop. */
static void pin_for_places(ir_expr *e, int depth)
{
    if (!e || depth > 8)
    {
        return;
    }
    if (e->kind == IRX_BITFIELD)
    {
        e->pin_index = 1;
        return;
    }
    pin_for_places(e->a, depth + 1);
    pin_for_places(e->b, depth + 1);
}

static void emit_store(lowerer *lw, ir_expr *value, const ir_expr *place, const fe_node *at)
{
    ir_expr *st = new_expr(lw, IRX_STORE, place->size);
    st->a = fit(lw, value, place->size);
    st->b = copy_expr(lw, place);
    emit(lw, IRS_EVAL, at)->e = st;
}

/* The store of a value of a FOR into its control variable: the start value of a range, or
 * one value of a list. The same store as any other, marked for the ND-500 back end
 * (ir.h, ir_expr.shape): PLANC-500 G lets a CONSTANT there keep the size it has by itself
 * and converts it into the variable (FOR i IN 2:hi is BY WCONV 2B,i where "2 =: i" is
 * W MOVE 2B,i - probe FR01 line 11; a list: BE16 line 13, BY WCONV 7B,k). Not marked for
 * the ND-100: PLANC-100 F is not measured for it. */
static void emit_for_value(lowerer *lw, ir_expr *value, const ir_expr *place, const fe_node *at)
{
    ir_expr *st = new_expr(lw, IRX_STORE, place->size);
    if (lw->res->opt.data_layout == 100 && place->size == 4 && value != NULL &&
        value->kind == IRX_CONST && value->value >= -32768 && value->value <= 32767)
    {
        /* ND-100 (probes XF01 to XF13): the start value of a 32-bit control variable that
         * fits 16 bits is a 16-bit constant made 32 bits: SAA 1 ; SAD SHR 20 ; STD, not a
         * pair from the list. A bigger one is a pair (XF06). */
        ir_expr *w = new_expr(lw, IRX_WIDEN, 4);
        value->size = 2;
        value->nonneg = 0; /* widened by its sign: SAD SHR 20 (XF01 553) */
        w->a = value;
        value = w;
    }
    st->a = fit(lw, value, place->size);
    st->b = copy_expr(lw, place);
    if (lw->res->opt.data_layout != 100)
    {
        st->shape = 1;
    }
    emit(lw, IRS_EVAL, at)->e = st;
}

static void emit_jump_rel(lowerer *lw, ir_stmt_kind kind, const ir_expr *a, const ir_expr *b,
                          const jump_rel *j)
{
    ir_expr *r = new_expr(lw, IRX_REL, bool_size(lw));
    ir_stmt *s;
    r->cmp = j->cmp;
    r->no_sign = (uint8_t)j->no_sign;
    r->a = copy_expr(lw, a);
    r->b = copy_expr(lw, b);
    r->is_bool = 1;
    s = emit(lw, kind, j->at);
    s->e = r;
    s->label = j->label;
}

/*
 * IS THE LIMIT OF A FOR READ AGAIN AT EVERY ROUND, OR WORKED OUT ONCE?  (BUGS.md C15, C18)
 *
 * Rule (measured on both real compilers, probe tests/oracle/be FR10, 15 loops, and FR06):
 *   a limit that is the NAME of a plain variable (global or local, of any size, also in
 *   a range of a list and as the lower bound of a REVERSE range) is read again at every
 *   round: the loop changes where it ends when its body changes the variable. Every other
 *   limit - a constant, an operation, a function result, a record component, an array
 *   element with a constant or a variable index - is worked out once, before the first
 *   round, into a word of the frame (a constant needs none).
 * Manual (ND-60.117.5, page 115, RM 7146, 7148): the expressions of the list, and the
 *   bounds of a range, are worked out once when the loop starts, so a change during the
 *   loop to a name used in them does not change how the loop runs. The real compilers do not follow it for
 *   a plain variable; ours does what they do (docs/be-nd500/byte-differences.md section 25).
 * Not measured, so left as it was: a pointer as control variable, an enumeration limit
 *   that is a variable, a limit reached through a pointer, a reference parameter.
 */
static int for_limit_is_plain_variable(const fe_node *lim_n)
{
    return lim_n && lim_n->kind == N_NAME && lim_n->sym && lim_n->sym->kind == SY_VAR;
}

/*
 * IS THE LIMIT OF A FOR A VARIABLE OF A TYPE WITHOUT SIGN?  (ND-500, any size)
 *
 * Rule: a BYTE or an INTEGER RANGE (lo:hi) with lo >= 0 - of one, two or FOUR bytes. Not the
 *   `nonneg` mark of the expression: that one is off for a range of four bytes on the ND-500
 *   (scalar_of), and the real compiler still compares such a limit without sign in a FOR.
 * Evidence: tests/oracle/be FX02 (PLANC-500 G): "FOR i IN 1:w2" with w2 INTEGER RANGE
 *   (0:100000) is W COMP2 i,w2; IF >> GO in front of the first round and W INCR i; W COMP2
 *   i,w2; IF <<= GO at the end of a round, where a limit INTEGER gives W LOOPI.
 * Limit: only the name of a plain variable is looked at (the caller has asked
 *   for_limit_is_plain_variable); a record component or an array element of such a type is not
 *   measured.
 */
static int for_limit_type_has_no_sign(const fe_node *lim_n)
{
    const fe_type *t;
    if (!for_limit_is_plain_variable(lim_n))
    {
        return 0;
    }
    t = lim_n->sym->type;
    if (!t)
    {
        return 0;
    }
    if (t->kind == TY_BYTE)
    {
        return 1;
    }
    return t->kind == TY_INTEGER && t->has_range && t->lo >= 0;
}

/* The ways a FOR range ends a round (lower_for_range). */
enum
{
    FOR_LOOPI = 0,
    FOR_ENUM,
    FOR_OTHER_SIZE,
    FOR_NONNEG
};

/* What lower_for_range is given (nine values, so they travel in one struct). */
typedef struct
{
    const fe_node *n;
    const ir_expr *var;
    const fe_node *lo_n;
    const fe_node *hi_n;
    ir_expr *lo_e;
    ir_expr *hi_e;
    int reverse;
    int call_label;
    const fe_node *body;
    int has_after; /* 1: fter is the label where control goes when the range is used up
                     * (it is placed by the caller); 0: the range places its own behind the loop */
    int after;
} for_range_args;

/* What the parts of lower_for_range share. */
typedef struct
{
    const for_range_args *a;
    ir_expr *lo;
    ir_expr *hi;
    ir_expr *start;
    ir_expr *limit;
    int limit_word; /* ND-100, a 32-bit control variable: the 16-bit limit goes into a word */
    int top;
    int after;
    int32_t lo_c;
    int32_t hi_c;
    int both_const;
    int mode; /* FOR_LOOPI, or one of the forms without LOOPI */
    int wide;
    int cmp_size;   /* FOR_NONNEG: the sizes of its compare */
    int lim_read;   /* the limit is a plain variable: read again at every round */
    int cmp_nosign; /* FOR_OTHER_SIZE: the compares are without sign (limit without sign) */
} for_state;

/*
     * WHICH FOR ENDS WITH THE LOOP INSTRUCTION, AND WHICH WITH AN ADD AND A COMPARE
     * (ND-500 layout and the host; the ND-100 layout is as before)
     *
     * Rule: X LOOPI / X LOOPD (IRS_LOOP_UP, IRS_LOOP_DOWN) is written only when the
     *   control variable is an integer WITH sign and its limit is a constant, a
     *   data-element of the variable's own size, or a word that was worked out. In
     *   three other cases the end of a round is "add 1, store, compare, jump":
     *   FOR_ENUM        the variable is of an enumeration: X INCR / X DECR on it, then a
     *                   compare WITHOUT sign with the limit (W INCR d; W COMP2 d,6B;
     *                   IF <<= GO).
     *   FOR_OTHER_SIZE  the variable has a sign and the limit is a data-element of
     *                   ANOTHER size: the limit is not copied, it is converted again at
     *                   every compare, in the wider of the two sizes. A variable of four
     *                   bytes is counted in place (W INCR i; H WCONV h1,W1; W COMP2 i,W1;
     *                   IF <= GO); a narrower one is widened, added to and stored back
     *                   (H WCONV h1,W1; W1 + 1B; H1 =: h1; BY HCONV b2,H2; H1 COMP H2).
     *   FOR_NONNEG      the variable is one or two bytes and never negative (a range
     *                   from 0, BYTE): it is loaded, 1 is added IN A WORD, the low part
     *                   is stored back, and THE REGISTER AS IT IS - not the stored part -
     *                   is compared with the limit, with sign, in the next size up:
     *                   BY1 := u1; W1 + 1B; BY1 =: u1; H1 COMP 7B; IF <= GO. So a loop up
     *                   to the highest value of the type ends (255 + 1 is 256 in the
     *                   register, more than any limit) where a compare of the stored
     *                   byte would go round for ever. The test in front of the first
     *                   round compares the variable the same way (BY1 := u1; BY2 := u2;
     *                   H1 COMP H2; IF > GO).
     * Why: PLANC-500 G writes these forms; ours wrote the loop instruction for all, with
     *   a converted copy of a limit of another size.
     * Evidence: tests/oracle/be BE21 line 20 (enumeration); FR01 line 22 ("FOR i IN
     *   n:h1"); FR02 lines 24 and 25 (a range (0:255)); FR05 - line 15 (0:65535): H1 :=
     *   v1; W1 + 1B; H1 =: v1; W1 COMP 7B; line 16, a range (-100:100): BY LOOPI; line 18
     *   "FOR u1 IN 2:u2"; line 19 the same in two bytes (W1 COMP W2); line 20 REVERSE
     *   (W1 - 1B; H1 COMP 5B; IF >= GO); line 21 "FOR c IN green:c2"; lines 22 and 23
     *   "FOR i IN 1:u2", "1:b2" (BY1 := u2 / BY WCONV b2,W1; W COMP2 i,W1); line 24
     *   "FOR b1 IN 1:b2": BY LOOPI; line 25 "FOR h1 IN 1:b2"; line 26 "FOR b1 IN 1:n"
     *   (BY WCONV b1,W1; W1 + 1B; BY1 =: b1; BY WCONV BY1,W2; W2 COMP n); line 28 "FOR
     *   u1 IN 1:n + 1" (the limit is a word of the frame: H WCONV H1,W2; W2 COMP B.24B).
     * COPIED FROM PLANC-500 G, AGAINST THE MANUAL (owner's rule of 2026-10-13; card R3;
     *   BUGS.md C12, probe tests/oracle/be FR04): FOR over an enumeration IN REVERSE
     *   compares without sign too (W DECR c; W TEST c; IF >>= GO), so a loop down to
     *   the FIRST value of the type never ends by itself - below it comes -1, which
     *   without sign is the largest number. FR04 prints 3, 5 and 12 where the manual
     *   gives 3, 5 and 8 (RM 7180 on: the variable takes each value of the range once):
     *   its third loop, "REVERSE red:blue", only ends through the WHILE in its body.
     *   Ours writes the same compare and prints 3, 5 and 12 on the ND-500 and on the
     *   host. Until card R3 ours compared WITH sign when the limit was the first value
     *   or no constant. docs/be-nd500/byte-differences.md 28.
     *   The same for an enumeration that is a component of some bits (probe PKU24,
     *   the branch for IRX_BITFIELD below): down to the first value and down to a plain
     *   variable the compare is IF >>= GO.
     * Limit: FOR_OTHER_SIZE only for what was measured - a variable of four bytes with
     *   any narrower data-element, or a limit that has a sign itself; every other mix
     *   keeps the loop instruction with a converted copy, as before (correct, and not
     *   measured). The host back end gets the same statements and so the same results.
     */
static void for_choose_mode(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const fe_node *lo_n = fs->a->lo_n;
    const fe_node *hi_n = fs->a->hi_n;
    const int reverse = fs->a->reverse;
    if (lw->res->opt.data_layout != 100)
    {
        const ir_expr *lim = reverse ? fs->lo : fs->hi;
        const fe_node *lim_n = reverse ? lo_n : hi_n;
        int lim_leaf = (lim->kind == IRX_VAR || lim->kind == IRX_LOCAL) && lim->shape == 0;
        /* a limit that is the name of a plain variable is read at every round, as both real
         * compilers do (for_limit_is_plain_variable has the rule, BUGS.md C15) */
        fs->lim_read = lim_leaf && for_limit_is_plain_variable(lim_n);
        if (is_enum_node(n->kids[0]))
        {
            fs->mode = FOR_ENUM;
        }
        else if (var->nonneg && var->size < 4)
        {
            fs->mode = FOR_NONNEG;
        }
        else if (fs->lim_read && var->kind != IRX_BITFIELD && for_limit_type_has_no_sign(lim_n) &&
                 lim->size >= var->size)
        {
            /* a variable with a sign and a limit WITHOUT sign that is as big or bigger: no
             * loop instruction, and the compares are without sign (probe FX02, section 16.7
             * of docs/be-nd500/byte-differences.md) */
            fs->mode = FOR_OTHER_SIZE;
            fs->cmp_nosign = 1;
        }
        else if (fs->lim_read && lim->size != var->size &&
                 (!lim->nonneg || (lim->size < var->size && var->kind != IRX_BITFIELD)))
        {
            fs->mode = FOR_OTHER_SIZE;
        }
    }
    else if ((((is_enum_node(n->kids[0]) || lw->for_set != NULL) && !reverse &&
               fs->hi->kind == IRX_CONST) ||
              (is_enum_node(n->kids[0]) && reverse && fs->lo->kind == IRX_CONST &&
               fs->lo->value == 0 && lw->for_set == NULL)) &&
             var->kind != IRX_BITFIELD)
    {
        /*
         * FOR OVER AN ENUMERATION ON THE ND-100
         *
         * Rule: the control variable is counted in place and compared without sign, as on
         *   the ND-500 (for_end_in_place): LDA I d ; AAA 1 ; STA I d ; SAT limit ; SKP DT
         *   MLST SA ; JMP top - not the loop of an INTEGER (LDX I ; COPY AD1 SX DA ; SKP DX
         *   EQL ST).
         * Evidence: PLANC-100 F, tests/oracle100 SU05 513-520 (mon:sun), 536-543 (tue:fri),
         *   561-565 (REVERSE mon:sun), 602-607 (an INTEGER 0:6 beside them).
         * Limit: counting up to a constant limit, and IN REVERSE down to the first value: F
         *   writes LDA I d ; AAA -1 ; STA I d ; SKP DA MLST ; JMP top (SU05 561-565), a compare
         *   with 0 that its BYTE relation ">= 0" does not use (PKN3: JAN); the relation carries
         *   ir.h enum_loop_end (BUGS.md B43; real-compiler-faults.md 1.10a: it never ends). A
         *   limit in a data-element was not measured and keeps the loop of an INTEGER.
         * FOR over a set (for_set_members) counts this way too, also a set of numbers:
         *   "FOR k IN n" with n a set of (0:15) is LDA I k ; AAA 1 ; STA I k ; SAT 17 ; SKP
         *   DT MLST SA (tests/oracle100 SX09; T1306 for an enumeration).
         */
        fs->mode = FOR_ENUM;
    }
}

/* A component of some bits as the control variable (ND-500, a RECORD PACKED of the module).
     * Measured on PLANC-500 G, probes tests/oracle/be:
     *   PKU05  never negative, counting up:  W2 GETBF; W2 + 1B; W2 PUTBF; W3 GETBF; H3 COMP 4B
     *   PKU16  never negative, REVERSE:      the same with W2 - 1B and "H3 COMP 1B; IF >="
     *   PKU15  an enumeration:               W2 + 1B; PUTBF; W3 GETBF; W3 COMP 4B; IF <<=
     *   PKU14  with a sign, constant limits: BY WCONV BY3,W2; W2 + 1B; W2 PUTBF; W4 GETBF and
     *          the two W SHA; BY4 COMP 2B; IF <=  (the compare is in the size of the type)
     *   PKU16 to PKU19 (card T5) and PKU24 (card R3) measured the rest: counting down, an
     *          enumeration counting down (to a constant, to the first value, to a plain
     *          variable: always IF >>=), a signed component with a plain variable as limit.
     * Not measured, so refused by name: a signed component with a limit that is worked
     * out or a record component. */
static int for_bitfield_mode(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const fe_node *lo_n = fs->a->lo_n;
    const fe_node *hi_n = fs->a->hi_n;
    const int reverse = fs->a->reverse;
    if (var->kind == IRX_BITFIELD)
    {
        const ir_expr *blim = reverse ? fs->lo : fs->hi;
        /* PKU19: a limit that is the name of a plain variable is read again at every compare,
         * "W4 COMP n", as in the loop of FR06 (BUGS.md C15; both real compilers read such a
         * limit at every round). A limit that is a record component or is worked out is not
         * measured with this kind of variable: refused below. */
        int blim_leaf =
            (blim->kind == IRX_VAR || blim->kind == IRX_LOCAL) && blim->shape == 0 &&
            (!(reverse ? lo_n : hi_n) || for_limit_is_plain_variable(reverse ? lo_n : hi_n));
        if (fs->mode == FOR_LOOPI && !var->nonneg && (blim->kind == IRX_CONST || blim_leaf))
        {
            fs->mode = FOR_OTHER_SIZE; /* a signed narrow variable: widen, add, store, compare */
        }
        int ok = fs->mode == FOR_NONNEG || fs->mode == FOR_ENUM || fs->mode == FOR_OTHER_SIZE;
        if (!ok)
        {
            refuse(lw, n->kids[0],
                   "this kind of control variable (a component of some bits "
                   "that has a sign with a limit that is not a constant, or an "
                   "enumeration, and counts down: not measured)");
            return 0;
        }
    }
    return 1;
}

/* The limit is worked out once. Both real compilers store the start value FIRST and
     * work the limit out after it. PLANC-500 G: tests/oracle/be FR01 line 21 and
     * gen/GEN18 line 13 (W MOVE n,i stands before W1 := n; W1 + 3B; W1 =: B.24B:S in the
     * object - an earlier reading of the listing's text order had it the other way round).
     * PLANC-100 F: tests/oracle100 N100I, "FOR i IN n:n+3", listing 732-737: STA I
     * i ; LDA I n ; AAA 3 ; STA ,B -172 ; COPY SA DT ; LDA I i). The order is in the
     * table of layout.inc (for_start_first), because a limit that reads the control
     * variable gives another loop in the two orders. A limit that is a constant or a
     * plain data-element makes no code here in either order: it is read at every round
     * (N100I 577 and 610: LDT I n both times). */
static int for_nd100_modes(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const fe_node *lo_n = fs->a->lo_n;
    const fe_node *hi_n = fs->a->hi_n;
    const int reverse = fs->a->reverse;
    if (lw->res->opt.data_layout == 100 && var->size == 4 && var->kind != IRX_BITFIELD)
    {
        /* ND-100, a 32-bit control variable (probes XF01 to XF13): a constant or a plain
         * 32-bit data-element as limit gives the loop instruction of the back end (the
         * compare with the limit, then the add: long_loop_step); a plain 16-bit data-element
         * counting UP gives the add-and-compare of the ND-500 (INCR in place, then the
         * compare with the limit widened: XF03, XF07, XF08). Any other limit - worked out
         * into a word, an element, a component, a REVERSE with a 16-bit limit - was not
         * measured. */
        const ir_expr *l = reverse ? fs->lo : fs->hi;
        const fe_node *ln = reverse ? lo_n : hi_n;
        int plain = (l->kind == IRX_VAR || l->kind == IRX_LOCAL) && l->shape == 0 &&
                    (!ln || for_limit_is_plain_variable(ln));
        int word_limit =
            l->kind == IRX_ELEM || l->kind == IRX_ADD || l->kind == IRX_SUB || l->kind == IRX_MUL;
        if (l->kind == IRX_CONST || (plain && l->size == 4))
        {
            fs->mode = FOR_LOOPI;
        }
        else if (plain && l->size == 2)
        {
            fs->mode = FOR_OTHER_SIZE;
        }
        else if (word_limit && l->size == 2)
        {
            /* a 16-bit limit that is worked out or is an element (XG01 to XG04, XG11, XG12,
             * XG14, XF20): worked out into a word of 16 bits, widened at every compare */
            fs->mode = FOR_OTHER_SIZE;
            fs->limit_word = 1;
        }
        else if (word_limit && l->size == 4)
        {
            fs->mode =
                FOR_LOOPI; /* a 32-bit limit that is worked out: its own pair of words (XG05) */
        }
        else
        {
            refuse(lw, n->kids[0],
                   "a FOR with a 32-bit control variable and a limit that is a component, a "
                   "call or another kind of value (not measured on PLANC-100 F)");
            return 0;
        }
    }
    if (lw->res->opt.data_layout == 100 && var->size == 2 && !var->nonneg &&
        var->kind != IRX_BITFIELD && fs->mode == FOR_LOOPI)
    {
        /* ND-100: a 16-bit control variable with a sign and a plain 32-bit data-element as
         * limit (probe XF19): the variable is widened, added to, stored back and compared with
         * the limit in 32 bits - the add-and-compare of the ND-500 for a narrow variable. */
        const ir_expr *l = reverse ? fs->lo : fs->hi;
        const fe_node *ln = reverse ? lo_n : hi_n;
        if ((l->kind == IRX_VAR || l->kind == IRX_LOCAL) && l->shape == 0 && l->size == 4 &&
            (!ln || for_limit_is_plain_variable(ln)))
        {
            fs->mode = FOR_OTHER_SIZE;
        }
    }
    return 1;
}

/* Gives the control variable its start value and works the limit out (the order is the
 * back end's: for_start_first). */
static void for_start_and_limit(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const fe_node *lo_n = fs->a->lo_n;
    const fe_node *hi_n = fs->a->hi_n;
    const int reverse = fs->a->reverse;
    fs->start = reverse ? fs->hi : fs->lo;
    /* (a value of an enumeration is a constant of the variable's own size: W MOVE 2B,c
     * for "FOR c IN REVERSE red:blue", tests/oracle/be FR04 line 13 - no BY WCONV, so
     * the store is not marked as the start value of a FOR) */
    if (fe_layout(lw->res->opt.data_layout)->for_start_first && fs->mode == FOR_ENUM)
    {
        emit_store(lw, fs->start, var, n);
    }
    else if (fe_layout(lw->res->opt.data_layout)->for_start_first)
    {
        emit_for_value(lw, fs->start, var, n);
    }
    {
        /* A limit that is worked out into its word of the frame goes there THROUGH A
         * REGISTER (ir.h, shape 2 on the store), also when it is only an array element
         * that could be moved: "FOR j IN 1:pNameLen(i)" is W3 := pNameLen(W2);
         * W3 =: B.64B:S; W COMP2 j,W3 in PLANC-500 G (the chat server, program 2461B and
         * 4651B; the same for an operation, probe FR01 line 21). Without the mark the
         * ND-500 back end wrote W MOVE element,B.64B:S and compared with the word. */
        ir_stmt **from = lw->tail;
        ir_expr *lim = reverse ? fs->lo : fs->hi;
        if (fs->mode == FOR_OTHER_SIZE && fs->limit_word)
        {
            fs->limit = once_copy(lw, lim, lim->size, n); /* ND-100: the 16-bit word of XF20 */
        }
        else if (fs->mode == FOR_OTHER_SIZE)
        {
            fs->limit = lim; /* read and converted at every compare */
        }
        else if (fs->mode == FOR_NONNEG)
        {
            /* the compare is in the next size up, or in the size of a wider limit; a
             * limit that is a data-element is read at every compare, one that is worked
             * out goes into a word of its own size (FR05 line 28: W1 =: B.24B) */
            fs->wide = var->size == 1 ? 2 : 4;
            fs->cmp_size = lim->kind != IRX_CONST && lim->size > fs->wide ? lim->size : fs->wide;
            if (lim->kind == IRX_CONST || fs->lim_read)
            {
                fs->limit = lim;
            }
            else
            {
                /* (once() keeps a data-element of the size asked for as it is: a copy
                 * is wanted here, so the word is made by hand) */
                ir_expr *word =
                    new_local(lw, frame_alloc(lw, (uint32_t)fs->cmp_size, (uint32_t)fs->cmp_size),
                              fs->cmp_size);
                ir_expr *st = new_expr(lw, IRX_STORE, fs->cmp_size);
                ir_stmt *made;
                st->a = fit(lw, lim, fs->cmp_size);
                st->b = word;
                made = emit(lw, IRS_EVAL, n);
                made->e = st;
                note_hidden(lw, IRH_FOR_LIMIT, (uint32_t)word->value, word->size, made);
                fs->limit = word;
                from = lw->tail; /* nothing more to mark or to note below */
            }
        }
        else
        {
            /* a data-element that is not the name of a plain variable (a record component) is
             * copied once, as both real compilers do (BUGS.md C18, probe FR10 loop 7); once()
             * would keep it as it is. An enumeration variable is not measured: as before. */
            const ir_expr *l0 = lim;
            const fe_node *l0n = reverse ? lo_n : hi_n;
            if (fs->mode != FOR_ENUM && l0n && (l0->kind == IRX_VAR || l0->kind == IRX_LOCAL) &&
                !for_limit_is_plain_variable(l0n))
            {
                fs->limit = once_copy(lw, lim, var->size, n);
            }
            else
            {
                fs->limit = once(lw, lim, var->size, n);
            }
        }
        if (*from && (*from)->kind == IRS_EVAL && (*from)->e && (*from)->e->kind == IRX_STORE &&
            lw->res->opt.data_layout != 100)
        {
            (*from)->e->shape = 2;
        }
        /* the word once() made for the limit (the statement at *from is its store) */
        if (fs->limit && *from && (*from)->kind == IRS_EVAL && (*from)->e &&
            (*from)->e->kind == IRX_STORE && (*from)->e->b == fs->limit)
        {
            note_hidden(lw, IRH_FOR_LIMIT, (uint32_t)fs->limit->value, fs->limit->size, *from);
        }
    }
    if (!fe_layout(lw->res->opt.data_layout)->for_start_first)
    {
        emit_for_value(lw, fs->start, var, n);
    }
}

/* A range whose bounds are not both constants may be empty: test before the first
     * round (CP 6.5: W COMP2 i,n and IF > GO past the loop). */
/* Two constant bounds that give no round at all ("FOR i IN 3:1 DO"): for the ND-500
     * sizes a plain jump past the loop, no compare. PLANC-500 G works the relation
     * between the two constants out when it compiles, as it does every relation between
     * constants (fold_constants): BY WCONV 3B,i; GO past (probe tests/oracle/be BE09
     * line 180, program 2760B to 2772B). The variable has just been given the start
     * value, so the compare this replaces was always true. For the ND-100 nothing is
     * changed: PLANC-100 F warns about such a loop and its code was not measured. */
static void for_first_test(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const int reverse = fs->a->reverse;
    if (lw->res->opt.data_layout == 100 && var->size == 4 && fs->both_const)
    {
        /* ND-100, a 32-bit control variable, two constants: no compare in front of the first
         * round; "FOR k4 IN 5:3" is a plain jump past the loop, as on the ND-500 (probe XF13,
         * with the warning FOR-ENDFOR LOOP WITH MAXIMUM 1 ITERATION). */
        if (fs->lo_c > fs->hi_c)
        {
            emit_jump(lw, fs->after, n);
        }
    }
    else if (fs->both_const && fs->lo_c > fs->hi_c && lw->res->opt.data_layout != 100)
    {
        emit_jump(lw, fs->after, n);
    }
    else if ((!fs->both_const || fs->lo_c > fs->hi_c) && fs->mode == FOR_NONNEG)
    {
        /* the variable in the next size up, as a value with sign (see the head) */
        ir_expr *a = new_expr(lw, IRX_WIDEN, fs->wide);
        ir_expr *b = fit(lw, copy_expr(lw, fs->limit), fs->cmp_size);
        a->a = copy_expr(lw, var);
        if (fs->cmp_size > fs->wide)
        {
            ir_expr *w = new_expr(lw, IRX_WIDEN, fs->cmp_size);
            w->a = a;
            a = w;
        }
        emit_jump_rel(lw, IRS_JUMP_IF, a, b,
                      &(jump_rel){reverse ? IRC_LT : IRC_GT, 0, fs->after, n});
    }
    else if ((!fs->both_const || fs->lo_c > fs->hi_c) && fs->mode == FOR_OTHER_SIZE)
    {
        ir_expr *a = copy_expr(lw, var);
        ir_expr *b = copy_expr(lw, fs->limit);
        unify(lw, &a, &b);
        emit_jump_rel(lw, IRS_JUMP_IF, a, b,
                      &(jump_rel){reverse ? IRC_LT : IRC_GT, fs->cmp_nosign, fs->after, n});
    }
    else if (!fs->both_const || fs->lo_c > fs->hi_c)
    {
        emit_jump_rel(lw, IRS_JUMP_IF, var, fs->limit,
                      &(jump_rel){reverse ? IRC_LT : IRC_GT, fs->mode == FOR_ENUM, fs->after, n});
    }
}

/* The body of one round: the call of the local subroutine of a list, the member test of a
 * set, or the body lowered here. */
static void for_round_body(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const fe_node *body = fs->a->body;
    const int call_label = fs->a->call_label;
    ir_stmt *s;
    if (call_label >= 0 && lw->for_set)
    {
        /* FOR over a set: the body is called only for a member that is in the set -
         * W1 := d; BI TEST set(W1); IF = GO past the call (lower_for, BUGS.md T9) */
        int skip = new_label(lw);
        ir_expr *bit = set_bit(lw, lw->for_set, n->kids[0]);
        if (bit)
        {
            s = emit(lw, IRS_JUMP_UNLESS, n);
            s->e = bit;
            s->label = skip;
        }
        emit(lw, IRS_SUB_CALL, n)->label = call_label;
        emit_label(lw, skip, n);
    }
    else if (call_label >= 0)
    {
        emit(lw, IRS_SUB_CALL, n)->label = call_label;
    }
    else
    {
        lower_block(lw, body);
    }
}

/* End of a round, an enumeration that is a component of some bits. */
static void for_end_enum_bits(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const int reverse = fs->a->reverse;
    /* an enumeration that is a component of some bits (PKU15): "W2 GETBF; W2 + 1B; W2
     * PUTBF; W3 GETBF; W3 COMP 4B; IF <<= GO" - the add and store as for a number
     * without sign, then the component is READ AGAIN and compared without sign */
    ir_expr *sum = new_expr(lw, reverse ? IRX_SUB : IRX_ADD, 4);
    sum->a = fit(lw, copy_expr(lw, var), 4);
    sum->b = new_const(lw, 1);
    emit_store(lw, sum, var, n);
    /* IN REVERSE the compare is without sign too, for every limit (card R3, PKU24:
     * "REVERSE red:blue" 131B W2 GETBF; W TEST W2; IF >>= GO, "REVERSE c2:black" 263B
     * W2 GETBF; W2 COMP c2; IF >>= GO; PKU18 "REVERSE green:blue") */
    emit_jump_rel(lw, IRS_JUMP_IF, copy_expr(lw, var), copy_expr(lw, fs->limit),
                  &(jump_rel){reverse ? IRC_GE : IRC_LE, 1, fs->top, n});
}

/* End of a round: counted in place, then compared. */
static void for_end_in_place(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const int reverse = fs->a->reverse;
    /* counted in place, then compared: an enumeration without sign, IN REVERSE too -
     * as PLANC-500 G compares it (the head; card R3) */
    ir_expr *step = new_expr(lw, reverse ? IRX_DECR : IRX_INCR, var->size);
    ir_expr *a = copy_expr(lw, var);
    ir_expr *b = copy_expr(lw, fs->limit);
    ir_stmt **slot;
    step->b = copy_expr(lw, var);
    step->nonneg = var->nonneg;
    emit(lw, IRS_EVAL, n)->e = step;
    if (fs->mode == FOR_OTHER_SIZE)
    {
        unify(lw, &a, &b);
    }
    /* (IN REVERSE the compare is without sign for every limit PLANC-500 G was given:
     * FR04 line 12, "REVERSE green:pink", W COMP2 c,1B; IF >>= GO; line 14, "REVERSE
     * c2:blue", W COMP2 c,c2; IF >>= GO; line 16, "REVERSE red:blue", W TEST c;
     * IF >>= GO - the last one never ends by itself) */
    /* the ND-100, an enumeration IN REVERSE down to its first value: the relation is marked
     * for F's own end of the round (for_choose_mode; ir.h enum_loop_end; BUGS.md B43) */
    slot = lw->tail;
    emit_jump_rel(
        lw, IRS_JUMP_IF, a, b,
        &(jump_rel){reverse ? IRC_GE : IRC_LE, fs->mode == FOR_ENUM || fs->cmp_nosign, fs->top, n});
    if (lw->res->opt.data_layout == 100 && reverse && fs->mode == FOR_ENUM && *slot != NULL &&
        (*slot)->e != NULL && (*slot)->e->kind == IRX_REL)
    {
        (*slot)->e->enum_loop_end = 1;
    }
}

/* End of a round: a narrow variable with a sign, widened, added to and stored back. */
static void for_end_widened(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const int reverse = fs->a->reverse;
    /* a narrow variable with a sign: widened, added to, stored back, and the
     * variable is compared (the register holds it) */
    int nd100 = lw->res->opt.data_layout == 100;
    ir_expr *sum = new_expr(lw, reverse ? IRX_SUB : IRX_ADD, nd100 ? var->size : 4);
    ir_expr *a = copy_expr(lw, var);
    ir_expr *b = copy_expr(lw, fs->limit);
    /* ND-100 (probe XF19): the add is made in the size of the variable, LDA I i ; AAA 1 ;
     * STA I i, and the variable is widened for the compare */
    sum->a = nd100 ? copy_expr(lw, var) : fit(lw, copy_expr(lw, var), 4);
    sum->b = new_const(lw, 1);
    if (nd100)
    {
        sum->b->size = (uint8_t)var->size;
    }
    emit_store(lw, sum, var, n);
    unify(lw, &a, &b);
    emit_jump_rel(lw, IRS_JUMP_IF, a, b,
                  &(jump_rel){reverse ? IRC_GE : IRC_LE, fs->cmp_nosign, fs->top, n});
}

/* End of a round: a variable of one or two bytes that is never negative. */
static void for_end_nonneg(lowerer *lw, for_state *fs)
{
    const fe_node *n = fs->a->n;
    const ir_expr *var = fs->a->var;
    const int reverse = fs->a->reverse;
    /* ir.h, shape 4 on IRX_STORE: the value of the store is the sum as it stands
     * in the register, four bytes, not the part that was stored */
    ir_expr *sum = new_expr(lw, reverse ? IRX_SUB : IRX_ADD, 4);
    ir_expr *st = new_expr(lw, IRX_STORE, 4);
    ir_expr *a = st;
    sum->a = fit(lw, copy_expr(lw, var), 4);
    sum->b = new_const(lw, 1);
    st->a = sum;
    st->b = copy_expr(lw, var);
    st->shape = 4;
    if (var->kind == IRX_BITFIELD)
    {
        /* a component of some bits: the register is not the component any more (PUTBF
         * took the low bits); the compare reads it again - "W2 PUTBF ..; W3 GETBF ..;
         * H3 COMP 4B" (tests/oracle/be PKU05 line 24) */
        emit(lw, IRS_EVAL, n)->e = st;
        a = new_expr(lw, IRX_WIDEN, fs->wide);
        a->a = copy_expr(lw, var);
    }
    else if (fs->wide < 4)
    {
        a = new_expr(lw, IRX_NARROW, fs->wide);
        a->a = st;
    }
    if (fs->cmp_size > fs->wide)
    {
        ir_expr *w = new_expr(lw, IRX_WIDEN, fs->cmp_size);
        w->a = a;
        a = w;
    }
    emit_jump_rel(lw, IRS_JUMP_IF, a, fit(lw, copy_expr(lw, fs->limit), fs->cmp_size),
                  &(jump_rel){reverse ? IRC_GE : IRC_LE, 0, fs->top, n});
}

/* One range "lo : hi" of a FOR: the control variable runs from lo up to hi, or with
 * REVERSE from hi down to lo. `call_label` >= 0: the body is a local subroutine that is
 * called for every value (a FOR over a list, CP 6.5); otherwise the body is lowered here.
 * `after` is where control goes when the range is used up. */
static void lower_for_range(lowerer *lw, const for_range_args *args)
{
    for_state fs;
    const ir_expr *var = args->var;
    const fe_node *n = args->n;
    ir_stmt **pin_from;
    ir_stmt *s;

    memset(&fs, 0, sizeof fs);
    fs.a = args;
    fs.top = new_label(lw);
    fs.after = args->has_after ? args->after : new_label(lw);
    fs.lo = args->lo_e ? args->lo_e : lower_expr(lw, args->lo_n);
    fs.hi = args->hi_e ? args->hi_e : lower_expr(lw, args->hi_n);
    if (!fs.lo || !fs.hi)
    {
        return;
    }
    fs.both_const = fs.lo->kind == IRX_CONST && fs.hi->kind == IRX_CONST;
    fs.lo_c = fs.lo->value;
    fs.hi_c = fs.hi->value;
    /* on the ND-100 only the enumeration with a constant limit (for_choose_mode, SU05) */
    for_choose_mode(lw, &fs);
    if (var->kind == IRX_BITFIELD && !for_bitfield_mode(lw, &fs))
    {
        return;
    }
    if (!for_nd100_modes(lw, &fs))
    {
        return;
    }
    for_start_and_limit(lw, &fs);
    for_first_test(lw, &fs);
    emit_label(lw, fs.top, n);
    for_round_body(lw, &fs);
    pin_from = lw->tail;
    if (fs.mode == FOR_ENUM && var->kind == IRX_BITFIELD)
    {
        for_end_enum_bits(lw, &fs);
    }
    else if (fs.mode == FOR_ENUM ||
             (fs.mode == FOR_OTHER_SIZE && var->size == 4 && var->kind != IRX_BITFIELD))
    {
        for_end_in_place(lw, &fs);
    }
    else if (fs.mode == FOR_OTHER_SIZE)
    {
        for_end_widened(lw, &fs);
    }
    else if (fs.mode == FOR_NONNEG)
    {
        for_end_nonneg(lw, &fs);
    }
    else
    {
        s = emit(lw, args->reverse ? IRS_LOOP_DOWN : IRS_LOOP_UP, n);
        s->e = copy_expr(lw, var);
        s->e2 = copy_expr(lw, fs.limit);
        s->label = fs.top;
    }
    if (var->kind == IRX_BITFIELD && lw->res->opt.data_layout != 100)
    {
        /* the step and the compare at the end of the loop (ir.h, pin_index) */
        ir_stmt *end;
        for (end = *pin_from; end; end = end->next)
        {
            pin_for_places(end->e, 0);
            pin_for_places(end->e2, 0);
        }
    }
    if (!args->has_after)
    {
        emit_at_end(lw, IRS_LABEL, n, args->body)->label = fs.after;
    }
}

/* Sorts the kids of a FOR into the body, the items and the EXITFOR and EXITWHILE groups.
 * Returns 0 when the form is refused. */
static int for_split_items(lowerer *lw, const fe_node *n, const fe_node **body,
                           const fe_node **exitfor, const fe_node **exitwhile, uint32_t *nitems)
{
    uint32_t i;
    for (i = 1; i < n->nkids; i++)
    {
        const fe_node *k = n->kids[i];
        if (k->kind == N_BLOCK && !(*body))
        {
            (*body) = k;
            (*nitems) = i - 1;
        }
        else if (k->kind == N_BLOCK && (*body))
        {
            if (k->flags & NF_EXITFOR)
            {
                (*exitfor) = k;
            }
            else if (k->flags & NF_EXITWHILE)
            {
                (*exitwhile) = k;
            }
            else
            {
                refuse(lw, n, "this form of FOR");
                return 0;
            }
        }
    }
    return 1;
}

/* The control variable of a FOR; NULL (after a refusal) when it is not one that is built. */
static ir_expr *for_control_var(lowerer *lw, const fe_node *n)
{
    ir_expr *var;
    if (n->kids[0]->kind == N_FIELD)
    {
        lw->bits_ok = 1; /* src/planc/fe/packed.inc */
        var = lower_place(lw, n->kids[0]);
        lw->bits_ok = 0;
        if (var && var->kind != IRX_BITFIELD)
        {
            refuse(lw, n->kids[0], "this kind of control variable");
            return NULL;
        }
    }
    else
    {
        var = name_place(lw, n->kids[0]);
    }
    if (!var || var->is_bool || var->real)
    {
        refuse(lw, n->kids[0], "this kind of control variable");
        return NULL;
    }
    return var;
}

/* FOR p IN head:link - p walks a linked list until it is NIL (RM 3332, 7180). */
static void for_linked_list(lowerer *lw, const fe_node *n, ir_expr *var, int reverse,
                            const fe_node *body)
{
    /* FOR p IN head:link - p walks a linked list until it is NIL (RM 3332, 7180).
         * Measured in probe BE19:
         *     W MOVE head,p; W TEST p; IF = GO past
         *     body
         *     R := p; W MOVE R.link,p; W TEST p; IF >< GO body */
    const fe_sym *link = n->kids[1]->kids[1]->sym;
    ir_expr *head = lower_expr(lw, n->kids[1]->kids[0]);
    int top = new_label(lw);
    int past = new_label(lw);
    /* ND-100: a pointer is one word (PLANC-100 F, tests/oracle100 LP01 to LP06) */
    uint32_t psize = lw->res->opt.data_layout == 100 ? 2u : 4u;
    if (reverse || !link->placed || var->size != psize || !head)
    {
        if (head)
        {
            refuse(lw, n, "this form of FOR over a linked list");
        }
    }
    else
    {
        ir_expr *next = new_expr(lw, IRX_AT, psize);
        next->a = copy_expr(lw, var);
        next->value = (int32_t)link->offset;
        /* "record . name" through a pointer (ir.h, shape 1): the next record is
             * fetched with ONE MOVE through R, W MOVE R.4B,cur (probes BE19, BE41) */
        next->shape = 1;
        emit_store(lw, head, var, n);
        emit_jump_rel(lw, IRS_JUMP_IF, var, new_const(lw, 0), &(jump_rel){IRC_EQ, 0, past, n});
        emit_label(lw, top, n);
        lower_block(lw, body);
        emit_store(lw, next, var, n);
        emit_jump_rel(lw, IRS_JUMP_IF, var, new_const(lw, 0), &(jump_rel){IRC_NE, 0, top, n});
        emit_at_end(lw, IRS_LABEL, n, body)->label = past;
    }
}

/* FOR pointer IN array. Returns 1 when lower_for must return at once. */
static int for_pointer_array(lowerer *lw, const fe_node *n, ir_expr *var, int reverse,
                             const fe_node *body)
{
    /*
             * FOR pointer IN array: THE POINTER WALKS OVER THE ELEMENTS
             *
             * Rule: the pointer gets the ADDRESS of the first element, the address of the
             *   last element is kept in a word of the frame, and the pointer steps by the
             *   size of an element; both compares are without sign:
             *       Wi := lowest ; Wi LADDR array(Wi) ; Wi =: p
             *       Wj := highest ; Wj LADDR array(Wj) ; Wj =: B.limit
             *       Wi COMP Wj ; IF >> GO past
             *     top:  body
             *       W ADD2 p,size ; W COMP2 p,B.limit ; IF <<= GO top
             * Evidence: PLANC-500 G on the tutorial program tests/tutorial/ch12/T1206 lines
             *   20 to 22, "FOR ip IN ia DO IND(ip) + 1 =: IND(ip) ENDFOR" with ia(1:5): the
             *   lines above with 1B, 5B and 4B; the program prints 11 21 31 41 51.
             *   tests/oracle/be AD03 is the same as a probe.
             *   Until 2026-10-13 ours gave the pointer the INDEX values 1 to 5, and the
             *   body wrote to the addresses 1 to 5 (found by the gate tutorial_nd500).
             * Limit: an array of the module or of a routine with one dimension, not IN
             *   REVERSE, the ND-500 layout. Everything else with a pointer as the control
             *   variable stops the compile by name: not measured.
             */
    ir_expr *arr = array_argument(lw, n->kids[1]);
    const fe_type *et = n->kids[1]->sym ? array_element(n->kids[1]->sym->type) : NULL;
    uint32_t esize = 0;
    uint32_t ealign = 0;
    if (!arr)
    {
        return 1;
    }
    if (reverse || lw->res->opt.data_layout == 100 || arr->kind != IRX_ADDR_ARR ||
        (arr->a->kind != IRX_VAR && arr->a->kind != IRX_LOCAL) || var->size != 4 || !et ||
        !storage_of(lw, et, &esize, &ealign) || esize == 0)
    {
        refuse(lw, n,
               "FOR with a pointer as its control variable over this (only "
               "over an array data-element, not IN REVERSE, is built)");
    }
    else
    {
        int top = new_label(lw);
        int past = new_label(lw);
        ir_expr *el;
        ir_expr *first;
        ir_expr *last;
        ir_expr *word;
        ir_expr *st;
        ir_expr *sum;
        ir_expr *step;
        ir_stmt *made;
        el = new_expr(lw, IRX_ELEM, (int)esize);
        el->a = arr->a;
        el->b = new_const(lw, arr->lo);
        first = new_expr(lw, IRX_ADDR, 4);
        first->a = el;
        el = new_expr(lw, IRX_ELEM, (int)esize);
        el->a = copy_expr(lw, arr->a);
        el->b = new_const(lw, arr->hi);
        last = new_expr(lw, IRX_ADDR, 4);
        last->a = el;
        emit_store(lw, first, var, n);
        word = new_local(lw, frame_alloc(lw, 4, 4), 4);
        st = new_expr(lw, IRX_STORE, 4);
        st->a = last;
        st->b = word;
        made = emit(lw, IRS_EVAL, n);
        made->e = st;
        note_hidden(lw, IRH_FOR_LIMIT, (uint32_t)word->value, 4, made);
        emit_jump_rel(lw, IRS_JUMP_IF, var, word, &(jump_rel){IRC_GT, 1, past, n});
        emit_label(lw, top, n);
        lower_block(lw, body);
        sum = new_expr(lw, IRX_ADD, 4);
        sum->a = copy_expr(lw, var);
        sum->b = new_const(lw, (int32_t)esize);
        step = new_expr(lw, IRX_STORE, 4);
        step->a = sum;
        step->b = copy_expr(lw, var);
        emit(lw, IRS_EVAL, n)->e = step;
        emit_jump_rel(lw, IRS_JUMP_IF, copy_expr(lw, var), copy_expr(lw, word),
                      &(jump_rel){IRC_LE, 1, top, n});
        emit_at_end(lw, IRS_LABEL, n, body)->label = past;
    }
    return 0;
}

/*
                 * FOR OVER THE MEMBERS OF A SET THAT IS A DATA-ELEMENT (BUGS.md T9)
                 *
                 * Rule: the control variable runs over every member the set TYPE can
                 *   hold, as over a range from 0 - for an enumeration up to its last
                 *   value, for a set of numbers up to its number of members rounded up to
                 *   a power of two, less one (QE45: (0:7) is 7; (0:40) is 63) -
                 *   and the body, a local subroutine as for any list, is called for each
                 *   member that is in the set:
                 *       W STZ d
                 *     top: W1 := d; BI TEST set(W1); IF = GO skip; CALL body
                 *     skip: W INCR d; W COMP2 d,6B; IF <<= GO top   (an enumeration)
                 *           W LOOPI k,77B,top                        (numbers)
                 * Evidence: PLANC-500 G, tests/oracle/be FS01 - a set of an enumeration of
                 *   seven values (limit 6), an empty one, a set of INTEGER RANGE (0:40) of
                 *   eight bytes (limit 77B = 63: the control variable ends at 64, outside
                 *   its range - docs/real-compiler-faults.md), a set of a routine. The
                 *   program prints 2 5 6 1 33 40 2 5 6; the tutorial program T1306.
                 * IN REVERSE: the real compiler warns NOT IMPLEMENTED at the FOR (the
                 *   front end, parse.c) and writes the loop forward, the same code as
                 *   without REVERSE (probe tests/oracle/be FS02, linked in spite of the
                 *   warning: it prints 1 4 6 and 0 3 17 20; docs/real-compiler-faults.md).
                 *   So `reverse` is not read here.
                 * The ND-100: a set of one word (an enumeration or up to 16 numbers), the
                 *   same loop with the IN of emit100_set.inc and the body a local subroutine
                 *   reached by JAZ * 2 ; JPL (PLANC-100 F, tutorial T1306, tests/oracle100 SX09).
                 * Limit: sets of at most eight bytes, the ND-500 layout, one word on the
                 *   ND-100; the rest is
                 *   refused by name (not measured).
                 */
static int for_set_members(lowerer *lw, const fe_node *n, ir_expr *var, const fe_node *item,
                           int sub)
{
    uint32_t bytes = 0;
    uint32_t members = 0;
    int is_enum = 0;
    /* the ND-100: a set of an enumeration in one word, measured on PLANC-100 F (tutorial
     * T1306): the same loop, the member tested with IN (emit100_set.inc, set_in), the body
     * a local subroutine called by JPL behind JAZ */
    int nd100_ok = lw->res->opt.data_layout == 100 &&
                   set_shape_lw(lw, set_type_of(item), &bytes, &members, &is_enum) &&
                   bytes == 2;
    if (!nd100_ok && (lw->res->opt.data_layout == 100 ||
                      !set_shape(set_type_of(item), &bytes, &members, &is_enum) || bytes > 8))
    {
        refuse(lw, item,
               "FOR over a set of more than eight bytes, or "
               "on the ND-100 (BUGS.md T9: not measured)");
        return 1;
    }
    lw->for_set = item;
    {
        for_range_args ra = {n, var, NULL, NULL, NULL, NULL, 0, sub, NULL, 0, 0};
        /* numbers: up to the members rounded up to a power of two, less one - (0:40),
         * 41 members, is 63 (FS01); (0:7), 8 members, is 7 (tests/oracle/exp QE45),
         * although that set takes more bits than 8 */
        uint32_t p2 = 1;
        while (p2 < members && p2 < bytes * 8u)
        {
            p2 <<= 1;
        }
        ra.hi_e = new_const(lw, (int32_t)(is_enum ? members - 1u : p2 - 1u));
        ra.lo_e = new_const(lw, 0);
        lower_for_range(lw, &ra);
    }
    lw->for_set = NULL;
    return 0;
}

/* A FOR over a list: the body is compiled once as a local subroutine and called for every
 * value. Returns 1 when lower_for must restore the exit label and return. `ef` >= 0: the
 * EXITWHILE group stands first, and the jump behind the last value goes straight to the
 * EXITFOR group's label `ef` - PLANC-100 F EYA 511 "JMP * 15" to the EXITFOR group at 526,
 * while the jump to it that for_exit_groups writes behind the body (521) stays. */
static int for_over_list(lowerer *lw, const fe_node *n, ir_expr *var, int reverse, uint32_t nitems,
                         const fe_node *body, int ef)
{
    uint32_t i;
    /* A list: the body is compiled once as a local subroutine and called for every
         * value (CP 6.5, lines 22 and 25). */
    int sub = new_label(lw);
    int past = new_label(lw);
    uint32_t slot;
    ir_stmt *s;
    /*
         * FOR ... IN REVERSE OVER A LIST (BUGS.md T3)
         *
         * Rule: the items of the list are taken in the order written; REVERSE only turns
         *   each RANGE round - it runs from its highest value down (W LOOPD).
         * Evidence: PLANC-500 G, tests/oracle/be SU01 line 30, "FOR i IN REVERSE 1:3, 7,
         *   10:12": BY WCONV 3B,i; CALL body; W LOOPD i,1B; BY WCONV 7B,i; CALL body;
         *   BY WCONV 14B,i; CALL body; W LOOPD i,12B - the program prints 3 2 1 7 12 11 10.
         * Limit: the ND-100 was not measured and stays refused.
         */
    if (reverse && lw->res->opt.data_layout == 100)
    {
        refuse(lw, n, "FOR ... IN REVERSE over a list");
        return 1;
    }
    /* The word of the body's return address. ND-100: made at the body, behind the words the
     * items made - PLANC-100 F has the worked-out end of a range in the list at -170 and the
     * return word at -167 behind it (tests/oracle100 EZO; EZP -172 and -171), and the back
     * end takes each word at its statement (emit100_on.inc, on_take), so the front end lays
     * them out in that order too. ND-500: in front of the items, as before (not measured with
     * a word made by an item). */
    slot = lw->res->opt.data_layout == 100 ? 0 : frame_alloc(lw, 4, 4);
    for (i = 1; i <= nitems; i++)
    {
        const fe_node *item = n->kids[i];
        if (item->kind == N_RANGE)
        {
            for_range_args ra = {n, var, item->kids[0], item->kids[1], NULL, NULL, reverse, sub,
                                 NULL, 0, 0};
            lower_for_range(lw, &ra);
        }
        else if (item->kind == N_NAME && set_type_of(item))
        {
            if (for_set_members(lw, n, var, item, sub))
            {
                break;
            }
        }
        else
        {
            ir_expr *v = lower_expr(lw, item);
            if (!v)
            {
                break;
            }
            emit_for_value(lw, v, var, n);
            emit(lw, IRS_SUB_CALL, n)->label = sub;
        }
    }
    emit_jump(lw, ef >= 0 ? ef : past, n);
    if (lw->res->opt.data_layout == 100)
    {
        slot = frame_alloc(lw, 4, 4);
    }
    s = emit(lw, IRS_SUB_ENTRY, n);
    s->label = sub;
    s->slot = slot;
    note_hidden(lw, IRH_FOR_LIST, slot, 4, s);
    lw->sub_depth++;
    lower_block(lw, body);
    lw->sub_depth--;
    emit_at_end(lw, IRS_SUB_RETURN, n, body)->slot = slot;
    emit_at_end(lw, IRS_SUB_END, n, body);
    emit_at_end(lw, IRS_LABEL, n, body)->label = past;
    return 0;
}

/* The EXITFOR group runs when the list is used up, the EXITWHILE group when a WHILE left the
 * loop (CP 6.5, line 31). */
static void for_exit_groups(lowerer *lw, const fe_node *n, const fe_node *body,
                            const fe_node *exitfor,
                            const fe_node *exitwhile, int out, int end, int ef)
{
    /* RULE: the two groups are written in the order of the source. With the EXITWHILE group
     * first (ef >= 0, for_while_first): a jump from the end of the loop to the EXITFOR group,
     * the EXITWHILE group (where a WHILE leaves the loop), a jump to the end, the EXITFOR
     * group; a range that is empty from the start goes to the EXITFOR group straight
     * (lower_for_range, has_after).
     * WHY: both real compilers do so. PLANC-500 G, tests/oracle/exp/QF11 (measured
     * 2026-12-13): LOOPI at 47B, GO 12B to the EXITFOR group at 71B, the EXITWHILE group at
     * 61B, GO 11B to the end at 67B. PLANC-100 F, tests/oracle100/EZL (2026-12-13): JMP * 50
     * behind the loop (551) to the EXITFOR group at 621, the EXITWHILE group at 552, JMP * 16
     * to the end at 620, and the test of an empty range (533) JMP * 65 to 621. The order
     * EXITFOR first is GEN18 / BE09 (the code below). */
    {
        if (ef >= 0)
        {
            emit_at_end(lw, IRS_JUMP, n, body)->label = ef;
            emit_at_end(lw, IRS_LABEL, n, body)->label = out;
            lower_block(lw, exitwhile);
            emit_at_end(lw, IRS_JUMP, n, exitwhile)->label = end;
            emit_at_end(lw, IRS_LABEL, n, exitwhile)->label = ef;
            lower_block(lw, exitfor);
            emit_at_end(lw, IRS_LABEL, n, n)->label = end;
            return;
        }
    }
    if (exitfor)
    {
        lower_block(lw, exitfor);
    }
    /* Without an EXITWHILE group a jump here would go to the label that follows it, so
     * none is made. Neither real compiler writes one there (PLANC-100 F: tests/oracle100
     * N100I, listing 541-542 and 1200-1201: after "JMP top" comes the next statement;
     * PLANC-500 G: probes JMP04 line 24 and GEN27 line 95). BUGS.md nd100 D7. */
    if (exitwhile)
    {
        ir_stmt *j = emit_at_end(lw, IRS_JUMP, n, exitfor ? exitfor : body);
        j->label = end;
    }
    {
        ir_stmt *l = emit_at_end(lw, IRS_LABEL, n, exitfor ? exitfor : body);
        l->label = out;
        if (!exitwhile)
        {
            l->slot = 1; /* the code in front also reaches the label that follows (ir.h) */
        }
    }
    if (exitwhile)
    {
        lower_block(lw, exitwhile);
    }
    emit_at_end(lw, IRS_LABEL, n, n)->label = end;
}

/* 1 when a FOR has both groups and its EXITWHILE group stands first in the source
 * (for_exit_groups). */
static int for_while_first(const fe_node *n, const fe_node *exitfor, const fe_node *exitwhile)
{
    uint32_t i;
    for (i = 0; exitfor && exitwhile && i < n->nkids; i++)
    {
        if (n->kids[i] == exitwhile)
        {
            return 1;
        }
        if (n->kids[i] == exitfor)
        {
            return 0;
        }
    }
    return 0;
}

/* FOR variable IN [REVERSE] item { , item } DO body [EXITFOR group] [EXITWHILE group]
 * ENDFOR (S-023..S-035; CP 6.5). */
static void lower_for(lowerer *lw, const fe_node *n)
{
    const fe_node *body = NULL;
    const fe_node *exitfor = NULL;
    const fe_node *exitwhile = NULL;
    uint32_t nitems = 0;
    int reverse = 0;
    int saved_exit = lw->loop_exit;
    int out = new_label(lw);
    int end = new_label(lw);
    int ef = -1; /* the EXITFOR group's label when the EXITWHILE group stands first */
    ir_expr *var;

    if (!for_split_items(lw, n, &body, &exitfor, &exitwhile, &nitems))
    {
        return;
    }
    /* the control variable may be a component of some bits of a RECORD PACKED for the ND-500
     * layout (probe PKU05); every other component or element is refused as before */
    if (!body || nitems == 0 ||
        (n->kids[0]->kind != N_NAME &&
         !(n->kids[0]->kind == N_FIELD && lw->res->opt.data_layout != 100)))
    {
        refuse(lw, n, "this form of FOR");
        return;
    }
    reverse = (n->flags & NF_REVERSE) != 0;
    var = for_control_var(lw, n);
    if (!var)
    {
        return;
    }

    /* the EXITWHILE group in front of the EXITFOR group: measured for one range (QF11,
     * EZL; for_exit_groups) and, on the ND-100 only, for a list of values (PLANC-100 F
     * EYA: the jump behind the last value to the EXITFOR group, the EXITWHILE group, a
     * jump to the end, the EXITFOR group); for a list on the ND-500, an array, a linked
     * list or a pointer it is not */
    if (for_while_first(n, exitfor, exitwhile))
    {
        int one_range = nitems == 1 && n->kids[1]->kind == N_RANGE &&
                        !(n->kids[1]->nkids == 2 && n->kids[1]->kids[1] &&
                          n->kids[1]->kids[1]->kind == N_NAME && n->kids[1]->kids[1]->sym &&
                          n->kids[1]->kids[1]->sym->kind == SY_FIELD);
        int a_list = !(nitems == 1 && (n->kids[1]->kind == N_RANGE || is_array_node(n->kids[1])));
        if (!one_range && !(a_list && lw->res->opt.data_layout == 100))
        {
            refuse(lw, n, "the EXITWHILE group in front of the EXITFOR group in a FOR that is "
                          "not over one range (not measured)");
            return;
        }
        ef = new_label(lw);
    }
    lw->loop_exit = out;
    if (nitems == 1 && n->kids[1]->kind == N_RANGE && n->kids[1]->nkids == 2 &&
        n->kids[1]->kids[1] && n->kids[1]->kids[1]->kind == N_NAME && n->kids[1]->kids[1]->sym &&
        n->kids[1]->kids[1]->sym->kind == SY_FIELD)
    {
        for_linked_list(lw, n, var, reverse, body);
    }
    else if (nitems == 1 && (n->kids[1]->kind == N_RANGE || is_array_node(n->kids[1])))
    {
        const fe_node *item = n->kids[1];
        if (item->kind == N_RANGE)
        {
            for_range_args ra = {n, var, item->kids[0], item->kids[1], NULL, NULL, reverse, -1,
                                 body, ef >= 0, ef};
            lower_for_range(lw, &ra);
        }
        else if (n->kids[0]->type && n->kids[0]->type->kind == TY_POINTER)
        {
            if (for_pointer_array(lw, n, var, reverse, body))
            {
                return;
            }
        }
        else
        {
            /* FOR i IN array: the index set of the array (CP 6.5, line 28) */
            fe_node fake = *n;
            ir_expr *lo;
            ir_expr *hi;
            fake.kids = (fe_node **)&n->kids[1];
            fake.nkids = 1;
            lo = index_bound(lw, &fake, 0);
            hi = index_bound(lw, &fake, 1);
            if (lo && hi)
            {
                for_range_args ra = {n, var, NULL, NULL, lo, hi, reverse, -1, body, 0, 0};
                lower_for_range(lw, &ra);
            }
        }
    }
    else
    {
        if (for_over_list(lw, n, var, reverse, nitems, body, ef))
        {
            lw->loop_exit = saved_exit;
            return;
        }
    }
    lw->loop_exit = saved_exit;
    for_exit_groups(lw, n, body, exitfor, exitwhile, out, end, ef);
}

/* What the helpers of lower_case share. */
typedef struct case_ctx
{
    int *arm_label;     /* the label of every INCASE arm, by kid index */
    int is_enum;        /* the selector is an enumeration */
    int end;            /* the label behind the CASE */
    int other;          /* the label of the ELSE group, or of the end */
    ir_stmt *case_stmt; /* the jump through a table, or NULL */
    int int_kind;       /* ND-100: 0 = the selector is a range or an enumeration; 1 = an INTEGER
                         * expression that is never negative; 2 = an INTEGER that can be
                         * negative (case_int_kind) */
} case_ctx;

/*
 * AN INCASE RANGE WHOSE END IS NOT KNOWN AT COMPILE TIME ("INCASE 1 : x")
 *
 * Rule: on the ND-500 such a range names no value. A CASE whose every INCASE value is
 *   such a range, with no ELSE group, is one jump through a table of ONE entry - value 0
 *   to the end - with the limit 0; the groups are compiled behind it and never reached.
 * Why: PLANC-500 G's member walk (0800D12E) takes the two ends of a ":" by their word +18
 *   (0800D190-0800D1A3) and for a data-element as the end sets no member (0800D1AF not
 *   reached, traced on dcl/K4P397); its table is built from the members set, from 0 up.
 * Evidence: dcl/K4P397 (CASE r, r an INTEGER RANGE (0:7), INCASE 1 : x, no ELSE): G's
 *   object is BY COMP2 r,limit; IF >> GO end; BY1 := r; JUMPG table(W1), the limit word
 *   0 and the one entry the end; W SET1 b; GO 2B behind it; 0 diagnostics.
 * Limit - refused by name (not measured): a first end that is not a constant, an end that
 *   is not a plain name, such a range beside other values or with an ELSE group, a
 *   selector that gets no table; the host (the IRS_CASE mark, emit_c.c); the ND-100 (the
 *   front end refuses it, types.inc check_incase).
 */
static int case_unknown_end(const fe_node *v)
{
    int32_t lo;
    int32_t hi;
    return v->kind == N_RANGE && v->nkids == 2 && const_int(v->kids[0], &lo) &&
           !const_int(v->kids[1], &hi) && v->kids[1]->kind == N_NAME;
}

/* 1 when the CASE has an INCASE range whose end is not known at compile time; *only is 1
 * when every INCASE value is such a range and there is no ELSE group. */
static int case_has_unknown_end(const fe_node *n, int *only)
{
    uint32_t i;
    uint32_t k;
    int any = 0;
    *only = 1;
    for (i = 1; i < n->nkids; i++)
    {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE)
        {
            *only = 0;
            continue;
        }
        for (k = 0; k + 1 < arm->nkids; k++)
        {
            if (case_unknown_end(arm->kids[k]))
            {
                any = 1;
            }
            else
            {
                *only = 0;
            }
        }
    }
    return any;
}

/* MOD, AND and OR are standard routines written between their two operands (N_CALL). */
static int case_int_infix(const fe_node *s)
{
    return s->kind == N_CALL && s->sym && s->sym->std && s->nkids == 2 &&
           (strcmp(s->sym->key, "MOD") == 0 || strcmp(s->sym->key, "AND") == 0 ||
            strcmp(s->sym->key, "OR") == 0);
}

/* The part of case_int_kind that looks at the tree. Returns 0 for something that was not
 * measured; *sign is set to 1 when the value can be negative. */
static int case_int_walk(const fe_node *s, int *sign)
{
    int32_t v;
    const fe_type *t;
    if (const_int(s, &v))
    {
        return 1; /* a constant leaf does not change the sign (probe CZ5) */
    }
    switch (s->kind)
    {
    case N_UNARY:
        if (s->op != PLANC_OP_MINUS || s->nkids != 1 || !case_int_walk(s->kids[0], sign))
        {
            return 0;
        }
        *sign = 1; /* CY5 */
        return 1;
    case N_BINARY:
        if (s->nkids != 2 || !case_int_walk(s->kids[0], sign) || !case_int_walk(s->kids[1], sign))
        {
            return 0;
        }
        switch (s->op)
        {
        case PLANC_OP_PLUS:
        case PLANC_OP_STAR:
        case PLANC_OP_SLASH:
        case PLANC_OP_MOD:
        case PLANC_OP_AND:
        case PLANC_OP_OR:
            return 1; /* CY2, CY3, CY4, CY8, CY9, CZ3, CZ4, CZ6, CZ7, CZF, CZG */
        case PLANC_OP_MINUS:
            if (const_int(s->kids[1], &v) && v == 0)
            {
                return 1; /* "k - 0": no subtraction is written and the sign stays (CZ1) */
            }
            *sign = 1; /* CY1, CZ2, CZB */
            return 1;
        default:
            return 0;
        }
    case N_CALL:
        if (case_int_infix(s))
        {
            return case_int_walk(s->kids[0], sign) && case_int_walk(s->kids[1], sign);
            /* CY4, CZ3, CZ4, CYD */
        }
        if (s->sym && s->sym->std)
        {
            /* IND, ABS, SHIFT and the others are not measured as a part of the selector */
            return 0;
        }
        /* a call of a routine of the program: its value is a leaf */
        /* fall through */
    case N_NAME:
    case N_INDEX:
    case N_FIELD:
        t = s->type;
        if (!t || t->kind != TY_INTEGER)
        {
            return 0;
        }
        if (!t->has_range)
        {
            if (t->bits != 0 && t->bits != 16)
            {
                return 0; /* INTEGER1 and INTEGER4 are not measured */
            }
            *sign = 1; /* a plain INTEGER or INTEGER2: CX1, CX6, CYL, CYQ */
            return 1;
        }
        if (!t->range_known || t->hi > 255)
        {
            return 0;
        }
        if (t->lo < 0)
        {
            *sign = 1; /* CZ8, CZ9 */
            return 1;
        }
        return t->lo == 0 || t->lo == 1; /* CY6, CYN: a range from 0 or 1 */
    default:
        return 0;
    }
}

/* ND-100: which of the INTEGER selectors of PLANC-100 F is this one? PLANC-100 F gives the
 * warning OUT OF RANGE for each and writes a table of 256 words behind a compare of the
 * selector with 255 (probes CW6, CW7, CX1 to CX9, CY1 to CYT, CZ1 to CZG; the object is
 * written and runs, the oracle only does not link it after a warning). Returns 0 when the
 * selector is a range from 0 or 1 up to 255 (the plain range kind) or no integer at all,
 * 1 when the value is never negative (magnitude compare), 2 when it can be negative
 * (signed compare and a test of the sign), -1 for an expression that was not measured. */
static int case_int_kind(const fe_node *s)
{
    const fe_type *t = s ? s->type : NULL;
    int sign = 0;
    const int worked_out = s && (s->kind == N_BINARY || s->kind == N_UNARY || case_int_infix(s));
    if (!t || t->kind != TY_INTEGER)
    {
        return 0;
    }
    /* the type the parser gives to an expression is that of its first operand, so only a
     * data-element, a component, an element or a call is judged by its type */
    if (!worked_out && t->has_range && t->range_known && (t->lo == 0 || t->lo == 1) &&
        t->hi <= 255)
    {
        return 0;
    }
    if (!case_int_walk(s, &sign))
    {
        return -1;
    }
    return sign ? 2 : 1;
}

/* A selector that is worked out is stored into its word of the frame THROUGH A REGISTER. */
static ir_expr *case_selector_once(lowerer *lw, const fe_node *n, ir_expr *sel)
{
    /* A selector that is worked out is stored into its word of the frame THROUGH A
         * REGISTER, which then holds it for the compare with the limit and for the jump
         * (ir.h, shape 2 on the store): "CASE ra(a)" is W4 := a; BY3 := ra(W4);
         * BY3 =: B.24B:S; BY3 COMP limit; IF >> GO; JUMPG table(W3) - probe
         * tests/oracle/be CS01 line 71, program 673B. Without the mark the ND-500 back
         * end moved the element straight into the word (BY MOVE), as for any store. */
    ir_stmt **from = lw->tail;
    /* ND-100: a component of a record of the module is read through the record's
         * address and stored into a word of its own like any value that is worked out
         * (probes CW1, CW9: LDA ,X 1 ; STA ,B t) */
    if (lw->res->opt.data_layout == 100 && sel->kind == IRX_VAR && sel->var != NULL &&
        sel->var->is_record && sel->size == 2)
    {
        sel = once_copy(lw, sel, sel->size, n);
    }
    else
    {
        sel = once(lw, sel, sel->kind == IRX_CONST ? 4 : sel->size, n);
    }
    if (*from && (*from)->kind == IRS_EVAL && (*from)->e && (*from)->e->kind == IRX_STORE &&
        lw->res->opt.data_layout != 100)
    {
        (*from)->e->shape = 2;
    }
    /* the word once() made for the selector (the statement at *from is its store) */
    if (sel && *from && (*from)->kind == IRS_EVAL && (*from)->e && (*from)->e->kind == IRX_STORE &&
        (*from)->e->b == sel)
    {
        note_hidden(lw, IRH_CASE_SELECTOR, (uint32_t)sel->value, sel->size, *from);
    }
    return sel;
}

/* The size of the jump table of a CASE and its highest value in use. Returns 0 when a
 * value is not of the kinds the table takes. */
static int case_table_extent(lowerer *lw, const fe_node *n, const ir_expr *sel,
                             const case_ctx *c, int32_t *pnvalues, int32_t *ptop)
{
    const int is_enum = c->is_enum;
    const int nd100 = lw->res->opt.data_layout == 100;
    uint32_t i;
    uint32_t k;
    int32_t lo;
    int32_t hi;
    const fe_type *st = n->kids[0]->type;
    int32_t nvalues = 0;
    int32_t top = -1;
    int ok = 1;
    if (c->int_kind)
    { /* an INTEGER: 256 entries; a single value outside 0 to 255 has a group that no entry
       * names (probes CYF 300, CYG -1) */
        nvalues = 256;
    }
    else if (is_enum && st && st->kind == TY_ENUM)
    {
        const fe_sym *f;
        for (f = st->fields; f; f = f->next)
        {
            nvalues++;
        }
    }
    else if (!is_enum && st && st->kind == TY_INTEGER && st->has_range && st->range_known &&
             st->lo >= 0 && st->hi >= st->lo && st->hi <= 255 && sel->size == (nd100 ? 2 : 1))
    {
        /* ND-500: an INCASE value above the highest of the range is still an entry of
         * the table, which goes up to the highest value used: "CASE d" with d (0:9) and
         * INCASE 1, INCASE 12 has the limit 14B and 13 entries in PLANC-500 G (probe
         * tests/oracle/dcl NIC03). A byte holds no value above 255. */
        nvalues = nd100 ? st->hi + 1 : 256;
        if (nd100)
        { /* the bits the highest value needs, at least one */
            int bits = 1;
            while ((1 << bits) <= st->hi)
            {
                bits++;
            }
            nvalues = 1 << bits;
        }
    }
    for (i = 1; ok && i < n->nkids; i++)
    {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE)
        {
            continue;
        }
        for (k = 0; k + 1 < arm->nkids; k++)
        {
            const fe_node *v = arm->kids[k];
            if (case_unknown_end(v))
            {
                continue; /* names no value (case_unknown_end) */
            }
            if (v->kind == N_RANGE && v->nkids == 2 && const_int(v->kids[0], &lo) &&
                const_int(v->kids[1], &hi))
            {
                if (lo < 0 || hi < lo || hi >= nvalues)
                {
                    ok = 0;
                }
            }
            else if (const_int(v, &lo))
            {
                hi = lo;
                if (c->int_kind && (lo < 0 || lo >= nvalues))
                {
                    continue;
                }
                if (lo < 0 || lo >= nvalues)
                {
                    ok = 0;
                }
            }
            else
            {
                ok = 0;
            }
            if (ok && hi > top)
            {
                top = hi;
            }
        }
    }
    *pnvalues = nvalues;
    *ptop = top;
    return ok;
}

/*
     * THE CASE AS ONE JUMP THROUGH A TABLE (ir.h, IRS_CASE) - in front of the compares
     *
     * Rule: for the ND-500 sizes a CASE whose selector is of an enumeration, or of an
     *   INTEGER RANGE from 0 or above up to 255 at most, gets one statement that names
     *   the label of every value: for an enumeration one entry per value of the type,
     *   for a range one entry per value from 0 to the highest value that has a group. A
     *   value without a group goes where the ELSE group is, or to the end.
     * Why: PLANC-500 G never compares value by value: its CASE parser (08009752) always
     *   builds such a table, from value 0 up, sized by the type for an enumeration and
     *   cut to the highest value used for a range. The compares that follow say the same
     *   and are what the host back end runs.
     * Evidence: tests/oracle/be CS02 lines 9 to 14 (a range, groups 1 and 2: the table
     *   has the three entries end, group 1, group 2 at data 2330B), CS01 (a (1:9)
     *   selector has entries for 0 too; lists and ranges of values share a label), GEN16
     *   and CS07 (an enumeration: no limit, one entry per value).
     * Limit - no table statement is made, so the ND-500 back end writes the compares
     *   (correct code, not the real bytes - BUGS.md C12): a selector of two or four
     *   bytes that is no enumeration (PLANC-500 G warns OUT OF RANGE for those and
     *   compares the limit another way, probe CS05), a range with a negative bound, a
     *   constant selector, a value outside the table.
     *
     * THE ND-100 (probes tests/oracle100 CSA to CSF; docs/be-nd100/case-patterns.md): PLANC-100
     *   F builds a table too, for a selector that is a range or an enumeration. The table
     *   is as long as the TYPE says, not cut to the highest value used: a range takes the
     *   bits its highest value needs (0:255 and 0:128 are 256 entries, 0:100 is 128, 0:8
     *   and 1:9 are 16, 0:0 and 0:1 are 2), an enumeration one entry per member. Measured
     *   with a variable, a parameter or a data-element as the selector and an ELSE group.
     *   A selector that is worked out is stored first (case-patterns.md section 4); a
     *   selector of type INTEGER, an expression of integers and a constant have a table of 256
     *   entries (sections 5 and 6, case_int_kind); a CASE without ELSE is refused for the
     *   ND-100 as a range (an error of the real compiler) and as an INTEGER (254 errors).
     */
/* The CASE as one jump through a table (ir.h, IRS_CASE). Returns 0 after a refusal. */
static int case_jump_table(lowerer *lw, const fe_node *n, ir_expr *sel, case_ctx *c)
{
    const int nd100 = lw->res->opt.data_layout == 100;
    int *arm_label = c->arm_label;
    const int is_enum = c->is_enum;
    const int other = c->other;
    ir_stmt *case_stmt = NULL;
    int32_t nvalues = 0;
    int32_t top = -1;
    int32_t lo;
    int32_t hi;
    uint32_t i;
    uint32_t k;
    int ok;
    int unknown_end = 0;

    if (sel->kind == IRX_CONST && !(nd100 && c->int_kind))
    {
        return 1;
    }
    ok = case_table_extent(lw, n, sel, c, &nvalues, &top);
    {
        int only;
        if (!nd100 && case_has_unknown_end(n, &only))
        {
            if (!only || !ok || nvalues <= 0 || is_enum || top >= 0)
            {
                refuse(lw, n,
                       "an INCASE range with an end not known at compile time beside other "
                       "values, with an ELSE group or with this selector (not measured)");
                return 0;
            }
            top = 0; /* G: one entry, value 0, to the end (case_unknown_end) */
            unknown_end = 1;
        }
    }
    if (ok && nvalues > 0 && (top >= 0 || c->int_kind))
    {
        int32_t ntable = is_enum || nd100 ? nvalues : top + 1;
        int32_t v;
        int *table = fe_alloc(lw->res, (size_t)ntable * sizeof *table);
        for (v = 0; v < ntable; v++)
        {
            table[v] = other;
        }
        for (i = 1; i < n->nkids; i++)
        {
            const fe_node *arm = n->kids[i];
            if (arm->kind != N_INCASE)
            {
                continue;
            }
            for (k = 0; k + 1 < arm->nkids; k++)
            {
                const fe_node *vn = arm->kids[k];
                if (case_unknown_end(vn))
                {
                    continue; /* names no value */
                }
                if (vn->kind == N_RANGE)
                {
                    const_int(vn->kids[0], &lo);
                    const_int(vn->kids[1], &hi);
                }
                else
                {
                    const_int(vn, &lo);
                    hi = lo;
                }
                if (c->int_kind && (lo < 0 || lo >= nvalues) && vn->kind != N_RANGE)
                {
                    continue; /* a group that no entry names */
                }
                for (v = lo; v <= hi; v++)
                {
                    if (table[v] == other) /* the first group that names it */
                    {
                        table[v] = arm_label[i];
                    }
                }
            }
        }
        case_stmt = emit(lw, IRS_CASE, n);
        case_stmt->e = copy_expr(lw, sel);
        case_stmt->e2 = is_enum ? NULL : new_const(lw, nd100 ? nvalues - 1 : top);
        case_stmt->label = other;
        case_stmt->case_signed = c->int_kind == 2;
        case_stmt->slot = (uint32_t)c->end;
        case_stmt->table = table;
        case_stmt->ntable = (int)ntable;
        case_stmt->case_unknown_end = (uint8_t)unknown_end;
    }
    else if (nd100)
    {
        refuse(lw, n,
               "a CASE for the ND-100 whose selector or values are not of the "
               "measured kinds (a range from 0 or 1 up to 255, or an "
               "enumeration; BUGS.md nd100 D41)");
        return 0;
    }
    c->case_stmt = case_stmt;
    return 1;
}

/* The compares of the INCASE values, one jump to the arm for each. Returns 0 after a
 * refusal. */
static int case_compares(lowerer *lw, const fe_node *n, ir_expr *sel, const case_ctx *c,
                         const fe_node **else_block)
{
    int *arm_label = c->arm_label;
    const int is_enum = c->is_enum;
    uint32_t i;
    uint32_t k;
    for (i = 1; i < n->nkids; i++)
    {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE)
        {
            *else_block = arm;
            continue;
        }
        for (k = 0; k + 1 < arm->nkids; k++)
        {
            const fe_node *v = arm->kids[k];
            int32_t lo;
            int32_t hi;
            if (case_unknown_end(v))
            {
                continue; /* names no value (case_unknown_end) */
            }
            if (v->kind == N_RANGE && v->nkids == 2 && const_int(v->kids[0], &lo) &&
                const_int(v->kids[1], &hi))
            {
                int skip = new_label(lw);
                emit_jump_rel(lw, IRS_JUMP_IF, sel, new_const(lw, lo),
                              &(jump_rel){IRC_LT, is_enum, skip, arm});
                emit_jump_rel(lw, IRS_JUMP_IF, sel, new_const(lw, hi),
                              &(jump_rel){IRC_LE, is_enum, arm_label[i], arm});
                emit_label(lw, skip, arm);
            }
            else if (const_int(v, &lo))
            {
                emit_jump_rel(lw, IRS_JUMP_IF, sel, new_const(lw, lo),
                              &(jump_rel){IRC_EQ, is_enum, arm_label[i], arm});
            }
            else
            {
                refuse(lw, v, "an INCASE value that is not known at compile time");
                return 0;
            }
        }
    }
    return 1;
}

/* A selector that is worked out is stored into a word of the frame the front end made
     * (made), which the back end places (IRH_CASE_SELECTOR; probes CW1 to CW9, CWA:
     * "STA ,B t" and the jump through the table, docs/be-nd100/case-patterns.md section
     * 4). A constant selector of an INTEGER kind has an object of the real compiler
     * (probes CU1 to CV8, ES3; section 6). */
static int case_nd100_checks(lowerer *lw, const fe_node *n, const ir_expr *sel, int is_enum,
                             int int_kind)
{
    const int nd100 = lw->res->opt.data_layout == 100;
    uint32_t i;
    /* a constant selector of an INTEGER kind is measured (CU1 to CUF, CV1 to CV8, CX7, CYT) */
    const int const_ok =
        nd100 && sel->kind == IRX_CONST && !is_enum && int_kind > 0 && !sel->is_bool;
    if (nd100 && !const_ok &&
        (sel->kind == IRX_CONST || sel->size != 2 || sel->is_bool ||
         (sel->kind != IRX_LOCAL && sel->kind != IRX_VAR)))
    {
        refuse(lw, n,
               "a CASE for the ND-100 whose selector is a constant or not one word (not "
               "measured, BUGS.md nd100 D41)");
        return 0;
    }
    if (nd100)
    {
        int has_else = 0;
        for (i = 1; i < n->nkids; i++)
        {
            if (n->kids[i]->kind != N_INCASE)
            {
                has_else = 1;
            }
        }
        /* An enumeration with a group for every value needs no ELSE: PLANC-100 F writes the
         * same jump through a table and the groups (probes ES1, ES2; a missing value is an
         * error that the checks in front of this give). A range without ELSE is an error
         * of the real compiler too (BE09), so none gets here. */
        if (!has_else && !is_enum)
        {
            refuse(lw, n,
                   "a CASE without an ELSE group for the ND-100 (not measured, "
                   "BUGS.md nd100 D41)");
            return 0;
        }
    }
    return 1;
}

/* CASE selector INCASE values group ... [ELSE group] ENDCASE (S-014..S-020). The real
 * compiler jumps through a table (CP 6.3): BY1 := highest value, W COMP2 x,W1,
 * IF > GO else-group, W2 := x, JUMPG table(W2). Here the selector is compared with the
 * values of each group in turn. For a selector from 0 up that picks the same group. For a
 * NEGATIVE selector it does not do the same: the real code uses the value as an index in
 * front of its table, ours takes the ELSE group
 * (docs/measurements/backend-2026-10-11.md 1.10). The front end has warned OUT OF RANGE
 * for such a CASE (docs/measurements/types-2026-10-12.md section 2).
 * Limit: the bytes are not the real compiler's for any CASE; the jump table is owed to
 * "the final files must match" (PLAN.md). CASE on a BOOLEAN is refused: not measured. */
static void lower_case(lowerer *lw, const fe_node *n)
{
    int end = new_label(lw);
    int other = new_label(lw);
    const fe_node *else_block = NULL;
    const fe_node *last_arm; /* the last INCASE group: its list stops at ELSE or ENDCASE */
    ir_expr *sel;
    uint32_t i;
    int is_enum = is_enum_node(n->kids[0]);
    case_ctx c;

    sel = lower_expr(lw, n->kids[0]);
    if (!sel)
    {
        return;
    }
    if (sel->is_bool || sel->real)
    {
        refuse(lw, n, sel->real ? "CASE on a REAL" : "CASE on a BOOLEAN");
        return;
    }
    sel = case_selector_once(lw, n, sel);
    c.arm_label = fe_alloc(lw->res, (n->nkids + 1) * sizeof *c.arm_label);
    for (i = 1; i < n->nkids; i++)
    {
        if (n->kids[i]->kind == N_INCASE)
        {
            c.arm_label[i] = new_label(lw);
        }
    }
    c.is_enum = is_enum;
    c.int_kind = 0;
    if (lw->res->opt.data_layout == 100 && !is_enum)
    {
        c.int_kind = case_int_kind(n->kids[0]);
        if (c.int_kind < 0)
        {
            refuse(lw, n,
                   "a CASE for the ND-100 whose selector is an INTEGER expression of a kind "
                   "that was not measured (BUGS.md nd100 D41)");
            return;
        }
    }
    c.end = end;
    c.other = other;
    c.case_stmt = NULL;
    if (!case_nd100_checks(lw, n, sel, is_enum, c.int_kind))
    {
        return;
    }
    if (!case_jump_table(lw, n, sel, &c))
    {
        return;
    }
    if (!case_compares(lw, n, sel, &c, &else_block))
    {
        return;
    }
    {
        ir_stmt *last = emit(lw, IRS_JUMP, n);
        last->label = other;
        if (c.case_stmt)
        {
            c.case_stmt->chain_end = last; /* ir.h, IRS_CASE */
        }
    }
    last_arm = NULL;
    for (i = 1; i < n->nkids; i++)
    {
        const fe_node *arm = n->kids[i];
        if (arm->kind != N_INCASE)
        {
            continue;
        }
        emit_label(lw, c.arm_label[i], arm);
        lower_block(lw, arm->kids[arm->nkids - 1]);
        emit_at_end(lw, IRS_JUMP, arm, arm)->label = end;
        last_arm = arm;
    }
    emit_at_end(lw, IRS_LABEL, n, last_arm)->label = other; /* at the ELSE or ENDCASE */
    if (else_block)
    {
        lower_block(lw, else_block);
    }
    emit_at_end(lw, IRS_LABEL, n, n)->label = end;
}

/*
 * DOES NO WAY LEAD OUT OF THE END OF THIS STATEMENT?
 *
 * Rule: yes for RETURN and ERRETURN, and for a CASE when every group - the ELSE group
 *   too, when there is one - ends with a statement for which the answer is yes. A CASE
 *   WITHOUT an ELSE group counts too (card R4, below): this is the real compiler's
 *   answer, and it is not true of the program - a value without a group goes to the end
 *   of the CASE.
 * Why: PLANC-500 G keeps a word "the code here cannot be reached" (0800 8E88): RETURN
 *   sets it (0800E789, 0800F2C8), the CASE parser ANDs it over the ends of all groups
 *   (080099AF-08009AA1), and ENDROUTINE writes no RET while it is set (080078A5). An IF
 *   never leaves it set: its parser ANDs the word as it was in front of the IF into the
 *   result (08009641-08009732), so behind "IF c THEN 1 RETURN ELSE 2 RETURN ENDIF" the
 *   RET is written.
 * Evidence: tests/oracle/be BE09 lines 20 to 32 - a CASE whose groups and ELSE group all
 *   end with RETURN is the last statement: the object goes from the RET of "3 RETURN"
 *   straight to the ENTS of the next routine (135B), where ours had one more RET.
 * COPIED FROM PLANC-500 G, AGAINST THE MANUAL (owner's rule of 2026-10-13; card R4;
 *   BUGS.md C12): the real compiler's AND does NOT ask for an ELSE group. A CASE without
 *   ELSE whose groups all return leaves the word set, so no RET is written for the
 *   ENDROUTINE and a value without a group RUNS ON INTO THE NEXT ROUTINE of the object.
 *   Evidence: tests/oracle/be CS08 - routine f, "CASE x INCASE 1 .. RETURN INCASE 2 ..
 *   RETURN ENDCASE ENDROUTINE": the real object has no RET at program 110B, and the real
 *   program prints 1 and stops after f(0), where the manual's reading (a CASE without a
 *   matching group and without ELSE does nothing, the routine returns) gives
 *   1 0 11 12 13 14 11 12 13 14. Until card R4 ours asked for the ELSE and wrote the RET.
 *   docs/be-nd500/byte-differences.md 29. Only the ND-500 back end reads the answer
 *   (ir_routine.end_unreached); the host and the ND-100 are not changed by it.
 * Limit: loops (08009BC3-08009C5F) were not read: a loop as the last statement keeps
 *   the RET. A statement behind the CASE (so that the CASE is not the last statement) is
 *   not measured: there ours keeps the RET.
 */
static int case_never_falls_out(const fe_node *st)
{
    uint32_t i;
    if (!st)
    {
        return 0;
    }
    if (st->kind == N_RETURN || st->kind == N_ERRETURN)
    {
        return 1;
    }
    if (st->kind != N_CASE)
    {
        return 0;
    }
    if (st->nkids < 2) /* a CASE without any group: not measured, keeps the RET */
    {
        return 0;
    }
    for (i = 1; i < st->nkids; i++)
    {
        const fe_node *arm = st->kids[i];
        const fe_node *b;
        if (!arm)
        {
            return 0;
        }
        if (arm->kind == N_INCASE)
        {
            b = arm->nkids ? arm->kids[arm->nkids - 1] : NULL;
        }
        else
        {
            b = arm;
        }
        if (!b || b->kind != N_BLOCK || !b->nkids || !case_never_falls_out(b->kids[b->nkids - 1]))
        {
            return 0;
        }
    }
    return 1;
}

/* The label of the routine being built that belongs to a LABEL data-element. */
static label_entry *label_of(lowerer *lw, const fe_sym *y)
{
    size_t i;
    label_entry *l;
    for (i = 0; i < lw->nlabels; i++)
    {
        if (lw->labels[i].sym == y)
        {
            return &lw->labels[i];
        }
    }
    if (lw->nlabels == lw->caplabels)
    {
        size_t cap = lw->caplabels ? lw->caplabels * 2 : 16;
        label_entry *bigger = fe_alloc(lw->res, cap * sizeof *bigger);
        if (lw->nlabels)
        {
            memcpy(bigger, lw->labels, lw->nlabels * sizeof *bigger);
        }
        lw->labels = bigger;
        lw->caplabels = cap;
    }
    l = &lw->labels[lw->nlabels++];
    l->sym = y;
    l->label = new_label(lw);
    l->depth = -1; /* not placed yet */
    return l;
}

/*
 * AN ARRAY OR BYTES IN A ROUTINE OR THE MAIN PROGRAM, ND-100: ONE WORD OF THE FRAME
 *
 * Rule: the frame gets one word for the array, in the place of the declaration among the
 *   locals; the elements are not in the frame this file lays out. The list `arrays` of the
 *   routine says how many words the elements take and where the address for index 0 lies
 *   in them (ir.h, ir_local_array); the back end fills the word on entry and puts the
 *   elements behind the words for values that wait.
 * Why: PLANC-100 F does so (tests/oracle100 DA5, LA1, LA2, LV1 to LVT; data-patterns.md
 *   2.6): the word of LV1's `p` is -167B, the next local follows at -166B.
 * Words: a word element is one word, so `count` words, and the address for index 0 is
 *   `lowest` words in front of the first one (for two dimensions the lowest index is
 *   first * length of the second + second, as the index is worked out). BYTES: the byte
 *   of index k is byte k from the address word, so an odd lowest index leaves one unused
 *   byte in front (fe_bytes_pad for the module; LV3: ob(1:4) is 3 words) and the address
 *   word lies `lowest / 2` words in front of the first element word.
 * 32-bit elements: two words each, so `count * 2` words and the address for index 0 is
 *   `lowest * 2` words in front of the first (probes LX1, LX2, LX6 to LX9, LXA: the
 *   entry code, the order of the pointer words and the element code are the real ones).
 * Limit: INTEGER, INTEGER1, INTEGER2, INTEGER4, BOOLEAN, pointers and BYTES in one or two
 *   dimensions, and records of an even number of bytes in one dimension (E7, LX3, LX5: the
 *   record takes size / 2 words, components go through record_where; BUGS.md nd100 D13, D15);
 *   BYTES with a negative lowest index is a WARNING of the real compiler and refused.
 */
static void lower_local_array_100(lowerer *lw, const fe_node *d, uint32_t es, const bounds *dims)
{
    const fe_sym *y = d->sym;
    ir_local_array *a;
    ir_local_array **link;
    int64_t count = 1;
    int64_t flat;
    uint32_t words;
    int32_t origin;
    int k;
    fsym *f;

    if ((es != 1 && (es < 2 || es % 2 != 0)) || dims->ndims < 1 || dims->ndims > 2)
    {
        refuse(lw, d,
               "an array of records or of this kind of element declared inside a routine "
               "(BUGS.md nd100 D13, D15)");
        return;
    }
    for (k = 0; k < dims->ndims; k++)
    {
        int64_t len = (int64_t)dims->hi[k] - dims->lo[k] + 1;
        if (len <= 0 || len > 32767)
        {
            refuse(lw, d,
                   "an array declared inside a routine with no elements or more "
                   "than 32767");
            return;
        }
        count *= len;
    }
    flat = dims->ndims == 1
               ? dims->lo[0]
               : ((int64_t)dims->lo[0] * (dims->hi[1] - dims->lo[1] + 1)) + dims->lo[1];
    if (count > 32767 || flat > 32767 || flat < -32767 ||
        (es >= 4 && (count * (es / 2) > 32767 || flat * (es / 2) > 32767 ||
                     flat * (es / 2) < -32767 ||
                     (es == 4 && (count > 16383 || flat > 16383 || flat < -16383)))))
    {
        refuse(lw, d, "an array declared inside a routine with more than 32767 elements");
        return;
    }
    if (es >= 2)
    {
        /* a word element is one word, a 32-bit element two (LX1, LX2) */
        words = (uint32_t)(count * (es / 2));
        origin = (int32_t)(-flat * (es / 2));
    }
    else
    {
        if (flat < 0)
        {
            refuse(lw, d,
                   "BYTES with a negative lowest index declared inside a routine "
                   "(a warning of the real compiler, BUGS.md nd100 D13)");
            return;
        }
        words = (uint32_t)((count + (flat % 2) + 1) / 2);
        origin = (int32_t)-(flat / 2);
    }
    f = add_fsym(lw, y, F_PTR, frame_alloc(lw, 2, 2));
    f->dims = *dims;
    a = fe_alloc(lw->res, sizeof *a);
    memset(a, 0, sizeof *a);
    a->name = y->name;
    a->offset = f->offset;
    a->words = words;
    a->origin = origin;
    link = &lw->routine->arrays;
    while (*link)
    {
        link = &(*link)->next;
    }
    *link = a;
    if ((dims->ndims == 1 || dims->ndims == 2) && y->name != NULL)
    {
        /* for a debugger (ir.h, ir_frame_name): the frame word that holds the address for
         * index 0 (`origin` above), and the array's type */
        const char *dt = dbg_type_of(lw, "ptr ", y->type, y, "");
        if (dt != NULL)
        {
            ir_frame_name *nm = fe_alloc(lw->res, sizeof *nm);
            ir_frame_name **at = &dbg_names_of(lw)->names;
            memset(nm, 0, sizeof *nm);
            nm->name = y->name;
            nm->offset = f->offset;
            nm->size = 2;
            nm->dbg_type = dt;
            while (*at != NULL)
            {
                at = &(*at)->next;
            }
            *at = nm;
        }
    }
}

/* A data-element declared inside a routine: room in the frame (CP 2.3). */
static void lower_local(lowerer *lw, const fe_node *d)
{
    const fe_sym *y = d->sym;
    uint32_t size;
    uint32_t align;
    uint32_t k;
    bounds dims;
    fsym *f;
    int real_local;

    if (y && y->placed && (y->kind == SY_VAR || y->kind == SY_LABEL))
    {
        /* a READ one of the ND-500: in the data area of the module (A READ DATA-ELEMENT
         * OF A ROUTINE LIES IN THE DATA AREA OF THE MODULE, layout.inc place); its entry
         * was made by routine_read_data, for a routine at depth 0 that is not INLINE */
        if (!var_of(lw, y))
        {
            refuse(lw, d,
                   "a READ data-element of an INLINE routine or of a routine inside a "
                   "routine (not measured)");
        }
        return;
    }
    if (y && y->kind == SY_LABEL && y->type && y->type->access == ACC_READ &&
        lw->res->opt.data_layout != 100)
    {
        refuse(lw, d,
               "a LABEL READ where the data area of the module is not on a multiple of 4 "
               "bytes (not measured)");
        return;
    }
    if (!y || y->kind == SY_LABEL)
    {
        return; /* LABEL : name - nothing to lay out */
    }
    if (packed_is_bit_array(y->type))
    { /* src/planc/fe/packed.inc */
        packed_local_bits(lw, d);
        return;
    }
    /* a 32-bit REAL: four bytes, four-aligned, a plain data-element only (an array of REAL
     * stays refused - storage_of does not know REAL) */
    real_local = y->kind == SY_VAR &&
                 (real_type(lw, y->type) ||
                  (y->type && y->type->kind == TY_ARRAY && real_type(lw, array_element(y->type))));
    if (real_local)
    {
        const fe_type *rt = y->type->kind == TY_ARRAY ? array_element(y->type) : y->type;
        size = real_class(lw, rt) == IR_REAL_D ? 8 : 4; /* a REAL8: four-aligned too */
        align = 4;
    }
    else if (lw->res->opt.data_layout == 100 && y->kind == SY_VAR && y->count == 1 &&
             y->type && y->type->kind == TY_REAL && y->type->bits != 64)
    {
        /* the REAL of the ND-100: three words (emit100_real.inc) */
        real_local = 1;
        size = 6;
        align = 2;
    }
    else if (lw->res->opt.data_layout == 100 && y->kind == SY_VAR && y->count == 1 &&
             y->type && y->type->kind == TY_REAL && y->type->bits == 64)
    {
        /* the REAL8 of the ND-100: four words of the frame (tests/oracle100 R8N05: the locals
         * a and b of p at -172B and -166B; emit100_real8.inc) */
        real_local = 1;
        size = 8;
        align = 2;
    }
    else if (lw->res->opt.data_layout == 100 && y->kind == SY_VAR &&
             y->type && y->type->kind == TY_ARRAY && array_element(y->type) &&
             array_element(y->type)->kind == TY_REAL)
    {
        /* a REAL8 ARRAY of the ND-100: one frame word for its address, the elements four
         * words each behind (lower_local_array_100 below; tests/oracle100 R8N30, R8N31);
         * a REAL ARRAY the same with three words to an element (RQ04) */
        real_local = 1;
        size = 2;
        align = 2;
    }
    if (y->kind != SY_VAR || (!real_local && !storage_of(lw, y->type, &size, &align)) ||
        y->count == 0 || !decl_bounds(d, &dims) || dims.ndims != array_dims(y->type))
    {
        refuse(lw, d, "this kind of data-element declared inside a routine");
        return;
    }
    /* A start value or an equivalence on a data-element inside a routine is refused:
     * not measured (backend-2026-10-11.md section 5) - when the real compiler stores
     * the value (at every entry?) was never read from a listing. */
    for (k = (uint32_t)dims.ndims; k < d->nkids; k++)
    {
        if (d->kids[k])
        {
            refuse(lw, d->kids[k], "a start value or an equivalence inside a routine");
            return;
        }
    }
    if (lw->res->opt.data_layout == 100 && y->type && y->type->kind == TY_ARRAY)
    {
        scalar es;
        /* the size of an ELEMENT of an array, not of the type alone: a BYTE is a word but
         * the element of BYTES is one byte (the element row of the layout table) */
        const fe_type *et = array_element(y->type);
        if (et && et->kind == TY_RECORD && et->rec_size >= 2 && et->rec_size % 2 == 0 &&
            et->rec_size <= 254)
        {
            /* an array of records (E7, probes LX3, LX5): the same as an array of words with
             * rec_size / 2 words to an element; the record is not a scalar, so the size
             * is handed over as it is. Components are reached through record_where. */
            lower_local_array_100(lw, d, et->rec_size, &dims);
            return;
        }
        if (et && et->kind == TY_REAL && et->bits == 64)
        {
            /* a REAL8 ARRAY (R8N30, R8N31): PLANC-100 F gives it a frame word that holds the
             * address for index 0, filled on entry by COPY SB DA ; AAA n ; STA ,B word, and
             * reaches an element through that word as through an array parameter's (LDA ,B
             * word ; AAA 4k) - four words to an element, as an array of 8-byte records */
            lower_local_array_100(lw, d, 8, &dims);
            return;
        }
        if (et && et->kind == TY_REAL)
        {
            /* a REAL ARRAY (tests/oracle100 RQ04, la(0:3)): the same frame word, filled on
             * entry by COPY SB DA ; AAA 0 ; STA ,B -172, three words to an element; an
             * element is reached as one of a REAL ARRAY parameter (SAX 3k ; LDF ,X I ,B
             * -172). Two dimensions (RQ09, lm(0:2,0:3)): the same frame word, filled by
             * COPY SB DA ; AAA 0 ; STA ,B -172, and an element is reached as one of a REAL
             * ARRAY ARRAY of the module (RQ03) with ,B -172 in place of the address word. */
            lower_local_array_100(lw, d, 6, &dims);
            return;
        }
        if (!elem_scalar_of(lw, et, &es))
        {
            refuse(lw, d,
                   "an array of this kind of element declared inside a routine "
                   "(BUGS.md nd100 D13, D15)");
            return;
        }
        lower_local_array_100(lw, d, es.size, &dims);
        return;
    }
    f = add_fsym(lw, y, F_SLOT, frame_alloc(lw, size * y->count, align));
    f->dims = dims;
    /* for a debugger (ir.h, ir_frame_name), appended so the list is in the order of the
     * declarations: a simple value, a record, a pointer, and here (not the ND-100, whose
     * arrays went to lower_local_array_100 above) an array or BYTES too. It lies in the frame
     * itself, its lowest index first (PLANC-500 G: `loc(1:4)` at B.24B,
     * docs/be-nd500/code-patterns.md 3.4, probe GEN35), so its text is that of an array of
     * the module. An array whose type has no text gets no name: its size alone would be read
     * as one value. */
    if (y->name != NULL && ((dims.ndims == 0 && y->count == 1) ||
                            (dims.ndims > 0 && y->type != NULL && y->type->kind == TY_ARRAY)))
    {
        const char *dt = NULL;
        ir_frame_name *nm;
        ir_frame_name **at = &dbg_names_of(lw)->names;
        if (y->type != NULL && (y->type->kind == TY_RECORD || y->type->kind == TY_POINTER ||
                                y->type->kind == TY_ARRAY || y->type->kind == TY_REAL))
        {
            dt = dbg_type_of(lw, "", y->type, y, "");
            if (dt == NULL && dims.ndims > 0)
            {
                return;
            }
        }
        nm = fe_alloc(lw->res, sizeof *nm);
        memset(nm, 0, sizeof *nm);
        nm->name = y->name;
        nm->offset = f->offset;
        nm->size = size * y->count;
        nm->dbg_type = dt;
        while (*at != NULL)
        {
            at = &(*at)->next;
        }
        *at = nm;
    }
}

/* "NEW array-type (lo:hi) =: array-pointer" (the measured order is in lower_desc_store): the
 * bounds put aside, NEW asked for the bytes, the three words built and copied. s is the
 * element of the pointer. */
static void desc_store_new(lowerer *lw, const fe_node *st, const fe_node *src, ir_expr *dst,
                           const scalar *s)
{
    ir_expr *x;

    scalar es;
    ir_expr *tmp;
    ir_expr *lo;
    ir_expr *hi;
    ir_expr *count;
    ir_expr *nw;
    ir_expr *origin;
    scalar_of(lw, src->type->base->base, &es);
    if (es.size != s->size)
    {
        refuse(lw, st, "NEW of an array into a pointer to another kind of array");
        return;
    }
    tmp = new_expr(lw, IRX_DESC, 4);
    tmp->value = (int32_t)frame_alloc(lw, 12, 4);
    lo = fit(lw, lower_expr(lw, src->kids[1]->kids[0]), 4);
    hi = fit(lw, lower_expr(lw, src->kids[1]->kids[1]), 4);
    if (!lo || !hi)
    {
        return;
    }
    {
        /* the three words are made at the statement that stores the lowest bound
         * (ir.h, IRH_NEW_DESC): PLANC-500 G takes them from its pool of temporaries
         * there (probe BE20 line 42: B.30B to B.40B, behind the word B.24B that the
         * statements before used) */
        ir_stmt **mark = lw->tail;
        emit_store(lw, lo, desc_word(lw, tmp, 1), st);
        if (*mark)
        {
            note_hidden(lw, IRH_NEW_DESC, (uint32_t)tmp->value, 12, *mark);
            (*mark)->e->new_range = 1; /* ir.h: the ND-500 back end writes both */
        }
    }
    {
        ir_stmt **mark = lw->tail;
        lw->keep_next = 1; /* the same source statement: the pool is kept */
        emit_store(lw, hi, desc_word(lw, tmp, 2), st);
        if (*mark)
        {
            (*mark)->e->new_range = 2;
        }
    }
    /* the number of bytes: (hi - lo + 1) * element size, from the bounds put aside */
    if (lo->kind == IRX_CONST && hi->kind == IRX_CONST)
    {
        /* both bounds are constants: the count of members is worked out when it is
         * compiled (probe BE20 line 42: W1 := 3B; W1 * 4B) */
        count = new_const(lw, hi->value - lo->value + 1);
    }
    else
    {
        count = binary(lw, st, IRX_SUB, desc_word(lw, tmp, 2), desc_word(lw, tmp, 1));
        count = binary(lw, st, IRX_ADD, count, new_const(lw, 1));
    }
    count = binary(lw, st, IRX_MUL, count, new_const(lw, es.size));
    nw = new_expr(lw, IRX_NEW, 4);
    nw->b = count;
    nw->handler = lw->on_error;
    nw->leave_slot = lw->leave_slot;
    /* address for index 0 = lo * -size + block, ONE expression with the call of
     * NEW in its right operand: the block waits in a word of the frame while the
     * right operand is worked out (the call is the LEFT operand: CP 7.4: CALL #DEMAND;
     * W1 =: B.24B; W1 := lowest; W1 * -4B; W1 + B.24B; W1 =: B.30B - probe BE20 line 42) */
    origin = binary(lw, st, IRX_MUL, desc_word(lw, tmp, 1), new_const(lw, -(int32_t)es.size));
    origin = binary(lw, st, IRX_ADD, nw, origin);
    lw->keep_next = 1;
    emit_store(lw, origin, desc_word(lw, tmp, 0), st);
    x = new_expr(lw, IRX_COPY, 4);
    x->a = tmp;
    x->b = dst;
    x->value = 12;
    lw->keep_next = 1;
    emit(lw, IRS_EVAL, st)->e = x;
}

/* "value =: array-pointer" as a statement. The pointer is a descriptor of three words
 * (CP 1.5, 7.4); what is stored, measured in probe BE20:
 *     NIL                      the descriptor is cleared
 *     another array pointer    the 12 bytes are copied (BY BMOVE ap,ap2,14B)
 *     ADDR array               address for index 0, lowest index, highest index
 *     NEW type (lo:hi)         the bounds are put aside, (hi - lo + 1) * element size
 *                              bytes are asked for (#DEMAND), the address for index 0 is
 *                              block - lo * element size, and only then the three words
 *                              are copied into the pointer (CP 7.4 line 21)
 * Refused, not measured (docs/measurements/backend-2026-10-11.md 1.13): an array pointer
 * inside a record or behind another pointer, NEW of an array IN an array, pointers to
 * arrays with two dimensions. */
static void lower_desc_store(lowerer *lw, const fe_node *st)
{
    const fe_node *src = st->kids[0];
    ir_expr *dst = desc_place(lw, st->kids[1]);
    ir_expr *from;
    ir_expr *x;
    scalar s;
    const int nd100 = lw->res->opt.data_layout == 100;

    if (!dst || !src)
    {
        refuse(lw, st, "a store into this kind of array pointer");
        return;
    }
    scalar_of(lw, st->kids[1]->sym->type->base->base, &s);
    if (src->kind == N_NIL && nd100)
    {
        /* PLANC-100 F clears only the first word, the address: "NIL =: an" is STZ I an
         * (tests/oracle100 SW03, real object in tests/nd100-golden; real-compiler-faults.md
         * 2.49) */
        emit_store(lw, new_const(lw, 0), desc_word(lw, dst, 0), st);
        return;
    }
    if (src->kind == N_NIL)
    {
        /* the real compiler clears the descriptor with ONE block move of the constant 0
         * (BY BMOVE 0B,ap,14B; probe BE20 line 52), not three stores */
        x = new_expr(lw, IRX_COPY, 4);
        x->a = new_const(lw, 0);
        x->b = dst;
        x->value = 12;
        emit(lw, IRS_EVAL, st)->e = x;
        return;
    }
    from = desc_place(lw, src);
    if (!from && src->kind == N_CALL && src->sym && src->sym->std &&
        strcmp(src->sym->key, "ADDR") == 0 && src->nkids == 1 && is_array_node(src->kids[0]) &&
        src->kids[0]->kind == N_NAME)
    {
        const fe_type *et = array_element(src->kids[0]->sym->type);
        scalar es;
        ir_expr *arr;
        if (!scalar_of(lw, et, &es) || es.size != s.size)
        {
            refuse(lw, st, "ADDR of an array into a pointer to another kind of array");
            return;
        }
        arr = array_argument(lw, src->kids[0]);
        if (!arr)
        {
            return;
        }
        if (nd100 && arr->kind == IRX_ADDR_ARR)
        {
            /* the ND-100: the three words of the array made as for an array argument and
             * stored with ONE STF into the pointer, for a lowest index 0 too - "ADDR ia =:
             * ap" with ia(1:4) is SAA 4 ; COPY SA DD ; SAA 1 ; LDT * ia ; STF I ap, "ADDR tx
             * =: bq" with tx(0:5) SAA 5 ; SWAP CLD SA DD ; LDT * tx ; STF I bq (tests/oracle100
             * SW03). IRX_COPY of the array's descriptor into the pointer's. */
            x = new_expr(lw, IRX_COPY, 4);
            x->a = arr;
            x->b = dst;
            x->value = (int32_t)fe_layout(lw->res->opt.data_layout)->frame_desc;
            emit(lw, IRS_EVAL, st)->e = x;
            return;
        }
        if (arr->kind == IRX_ADDR_ARR && arr->lo == 0 && arr->a->kind == IRX_VAR &&
            dst->kind == IRX_DESC && dst->var)
        {
            /* lowest index 0: one block move of the pooled descriptor, as for an array
             * argument (probe AP04: ib(0:3), ba(0:3), bc(0:3), j1(0:9), j5(0:0)) */
            x = new_expr(lw, IRX_COPY, 4);
            x->a = arr;
            x->b = dst;
            x->value = 12;
            emit(lw, IRS_EVAL, st)->e = x;
            return;
        }
        if (arr->kind == IRX_ADDR_ARR)
        {
            x = new_expr(lw, IRX_ADDR, 4);
            x->a = arr->a;
            emit_store(lw, x, desc_word_r(lw, dst, 0), st);
            emit_store(lw, new_const(lw, arr->lo), desc_word_r(lw, dst, 1), st);
            {
                ir_expr *last = desc_word_r(lw, dst, 2);
                last->forget_r = 1; /* ir.h: R is not kept behind this statement */
                emit_store(lw, new_const(lw, arr->hi), last, st);
            }
            return;
        }
        from = arr; /* an array parameter: its descriptor */
    }
    if (from)
    {
        x = new_expr(lw, IRX_COPY, 4);
        x->a = from;
        x->b = dst;
        x->value = (int32_t)fe_layout(lw->res->opt.data_layout)->frame_desc; /* 12 / 6 */
        emit(lw, IRS_EVAL, st)->e = x;
        return;
    }
    if (src->kind == N_CALL && src->sym && src->sym->std && strcmp(src->sym->key, "NEW") == 0 &&
        src->nkids == 2 && src->kids[0]->kind == N_TYPE && src->kids[1] &&
        src->kids[1]->kind == N_RANGE && src->kids[1]->nkids == 2 &&
        is_array_pointer(lw, src->type))
    {
        desc_store_new(lw, st, src, dst, &s);
        return;
        return;
    }
    refuse(lw, st, "a store of this kind of value into an array pointer");
}

/* One parameter of MONITOR_CALL: what is passed for its kind. Returns 0 when it is refused or failed. */
static int monitor_argument(lowerer *lw, const fe_node *k, ir_arg *a)
{
    if (!k)
    {
        lw->failed = 1;
        return 0;
    }
    if (is_array_node(k))
    {
        /* an array, BYTES or a string literal: the three words of its descriptor */
        a->mode = IRA_DESC;
        a->size = 12;
        a->e = array_argument(lw, k);
    }
    else if (k->type && k->type->kind == TY_RECORD)
    {
        /* a record: its address (BE29 lines 32 and 37) */
        recloc loc;
        if (!record_where(lw, k, &loc))
        {
            refuse(lw, k, "this kind of record as a MONITOR_CALL parameter");
            return 0;
        }
        a->mode = IRA_REF;
        a->size = 1;
        a->e = record_block(lw, &loc);
    }
    else if ((k->kind == N_NAME && k->sym && k->sym->kind == SY_VAR) || k->kind == N_INDEX ||
             k->kind == N_FIELD || k->kind == N_INVALUE || is_ind_call(k))
    {
        /* a data-element of any size: its address (BE29 lines 28 to 39). A component
         * of some bits of a RECORD PACKED is allowed here (ND-500 layout): the back
         * end writes its address as PLANC-500 G does (probes PKM01 to PKM11) */
        a->mode = IRA_REF;
        lw->bits_ok = k->kind == N_FIELD && lw->res->opt.data_layout != 100;
        a->e = lower_place(lw, k);
        lw->bits_ok = 0;
        if (a->e)
        {
            a->size = a->e->size;
        }
    }
    else
    {
        /* a value: into a word (BE29 lines 40, 41, 49). Only measured for constants
         * and for values that are worked out in a word. */
        a->mode = IRA_REF;
        a->size = 4;
        a->e = lower_expr(lw, k);
        if (a->e && a->e->kind == IRX_CONST)
        {
            a->e->size = 4;
        }
        else if (a->e && a->e->size != 4 &&
                 /* the ND-100: a word is 2 bytes, and PLANC-100 F puts a value worked
                  * out in 16 bits into one word of the stack element - "MONITOR_CALL(
                  * 'OutByte', 1, ch + 1)" is LDA I ch ; AAA 1 ; STA ,B -170 ; COPY SB
                  * DA ; AAA -170 (tests/oracle100 MC1, listing 537-543) */
                 !(lw->res->opt.data_layout == 100 && a->e->size == 2))
        {
            refuse(lw, k,
                   "a MONITOR_CALL parameter that is worked out in less than a "
                   "word");
            return 0;
        }
    }
    return a->e != NULL;
}

/* MONITOR_CALL(number, parameters) as a statement (RM 8750; probe BE29). The parser has
 * already put the number in place of a name. What is passed for each kind of parameter is
 * measured in BE29 and written down at IRX_MON_CALL in ir.h; kinds that were not measured
 * are refused. */
static ir_expr *monitor_call_expr(lowerer *lw, const fe_node *call)
{
    ir_expr *e = new_expr(lw, IRX_MON_CALL, 4);
    ir_expr *num;
    uint32_t i;

    if (!call->nkids && lw->res->opt.data_layout != 100)
    {
        /*
         * MONITOR_CALL WITH NO PARAMETERS AT ALL
         *
         * Rule: the bare name is a call of #MON_P with the count 0 and no operand - no
         *   number either - followed by what stands after any call:
         *       CALL #MON_P,0B; IF K RET      (and W1 =: n when its value is used)
         * Evidence: PLANC-500 G, tests/oracle dcl STJ29 "monitor_call =: n" and STK29
         *   "monitor_call + 1 =: n" (W1 + 1B; W1 =: n). RM p.200 says the first
         *   parameter must be the number; G does not ask for one (real-compiler faults).
         * Limit: the ND-500 only; PLANC-100 F was not measured.
         */
        e->a = NULL;
        e->handler = lw->on_error;
        e->leave_slot = lw->leave_slot;
        e->nargs = 0;
        e->args = fe_alloc(lw->res, sizeof *e->args);
        memset(e->args, 0, sizeof *e->args);
        return e;
    }
    if (!call->nkids || !call->kids[0] || is_array_node(call->kids[0]))
    {
        /* a BYTES data-element first: the real compiler takes it for a parameter and
         * passes no number at all (probe BE30 line 11) - that is no monitor call */
        refuse(lw, call, "MONITOR_CALL without a number or a name as its first parameter");
        return NULL;
    }
    num = lower_expr(lw, call->kids[0]);
    if (!num)
    {
        return NULL;
    }
    if (num->kind == IRX_BITFIELD)
    {
        /* a component of some bits of a RECORD PACKED: kept as it is; the back end passes
         * its address like that of a parameter of this kind (probe PKM09) */
    }
    else if (num->kind == IRX_CONST)
    {
        num->size = 4;
    }
    else if ((num->kind != IRX_VAR && num->kind != IRX_LOCAL) || num->size != 4)
    {
        /* measured: a constant, and an INTEGER data-element (its address is passed) */
        refuse(lw, call,
               "MONITOR_CALL with a number that is neither a constant nor an "
               "INTEGER data-element");
        return NULL;
    }
    e->a = num;
    e->handler = lw->on_error;
    e->leave_slot = lw->leave_slot;
    e->nargs = (int)call->nkids - 1;
    e->args = fe_alloc(lw->res, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    memset(e->args, 0, (size_t)(e->nargs ? e->nargs : 1) * sizeof *e->args);
    for (i = 1; i < call->nkids; i++)
    {
        if (!monitor_argument(lw, call->kids[i], &e->args[i - 1]))
        {
            return NULL;
        }
    }
    return e;
}

/* MONITOR_CALL(number, parameters) as a statement. */
static void lower_monitor_call(lowerer *lw, const fe_node *call)
{
    ir_expr *e = monitor_call_expr(lw, call);
    if (e)
    {
        emit(lw, IRS_EVAL, call)->e = e;
    }
}

/* "record =: record" as a statement: the bytes of the record are block moved (CP 7.2
 * line 23). Either side may be reached through an address - a record parameter, the
 * in-value, a record behind a pointer - and the source may be a call of a routine with a
 * record out-value (CP 3.5 line 38; probes BE26, BE27). */
static void lower_record_store(lowerer *lw, const fe_node *st)
{
    const fe_type *ft = st->kids[0]->type;
    const fe_type *tt = st->kids[1]->type;
    recloc from;
    recloc to;
    ir_expr *x;

    if (!ft || ft->kind != TY_RECORD || !tt->rec_size || ft->rec_size != tt->rec_size)
    {
        /* two record types of different sizes (a record and one that extends it): which
         * size the real compiler moves is not measured */
        refuse(lw, st,
               "a store into a record of something that is not a record of the "
               "same size");
        return;
    }
    if (!record_where(lw, st->kids[0], &from) || !record_where(lw, st->kids[1], &to))
    {
        refuse(lw, st, "a store between records that lie like this");
        return;
    }
    x = new_expr(lw, IRX_COPY, 4);
    x->a = record_block(lw, &from);
    x->b = record_block(lw, &to);
    x->value = (int32_t)tt->rec_size;
    emit(lw, IRS_EVAL, st)->e = x;
}

/* 1 when the ND-500 instruction text (lower case, asm500.inc) is a special register
 * followed by "=:" or ":=" ("tos =: %1", "l := %1"): the 22 special registers PLANC-500 G
 * takes there (probes ASP61, ASP62). */
static int asm_special_store(const char *text)
{
    static const char *const specials[] = {
        "l",   "hl",  "ll",  "st1", "tos", "tha",  "cad",  "ote1", "ote2", "r",     "b",
        "ced", "ces", "cas", "ps",  "p",   "mte1", "mte2", "cte1", "cte2", "temm1", "temm2"};
    size_t st;
    for (st = 0; st < sizeof specials / sizeof specials[0]; st++)
    {
        size_t sl = strlen(specials[st]);
        if (strncmp(text, specials[st], sl) == 0 && text[sl] == ' ' &&
            (strncmp(text + sl + 1, ":=", 2) == 0 || strncmp(text + sl + 1, "=:", 2) == 0))
        {
            return 1;
        }
    }
    return 0;
}

/* An inline assembly line (parse_asm in parse.c; BUGS.md A1): one IRS_ASM per
 * instruction. The operand must have the register's size (a number any). */
static void lower_asm_statement(lowerer *lw, const fe_node *n)
{
    uint32_t k;
    if (lw->res->opt.data_layout == 100)
    {
        /* PLANC-100 F (asm100.inc): ivalue = word | kind << 16 | flags << 20. A finished
             * word (kind 0) is IRS_ASM with format 100 and label = the word; a word with a
             * PLANC name (kind 1) is format 101, label = the word without displacement,
             * slot = the flags, e = the data-element. The back end tells which names it
             * takes. */
        for (k = 0; k < n->nkids; k++)
        {
            const fe_node *ins = n->kids[k];
            unsigned kind = (ins->ivalue >> 16) & 0xF;
            ir_stmt *s;
            ir_expr *o = NULL;
            if (kind == 1)
            {
                o = lower_place(lw, ins->kids[0]);
                if (!o)
                {
                    return;
                }
                /* A data-element of the module of any of the measured types (INTEGER,
                 * INTEGER1, INTEGER2, INTEGER4, BOOLEAN, REAL) is reached the same way, through
                 * the word of the list that holds its address (tests/oracle100 IE08, IE09,
                 * AXTC: "LDA b", "LDD ln", "LDF re", "LDA b,X" give the words of an INTEGER).
                 * A local or a parameter: one-word INTEGER only (others not measured). */
                const fe_type *ot = ins->kids[0]->type;
                int module_scalar = o->kind == IRX_VAR && o->var != NULL && !o->var->is_array &&
                                    !o->var->is_record && o->value == 0 && ot != NULL &&
                                    (ot->kind == TY_INTEGER || ot->kind == TY_BOOLEAN ||
                                     ot->kind == TY_REAL);
                if (!module_scalar &&
                    ((o->kind != IRX_VAR && o->kind != IRX_LOCAL) || o->size != 2 || o->is_bool))
                {
                    refuse(lw, ins->kids[0],
                           "an operand of an inline assembly line that is not an INTEGER "
                           "data-element (BUGS.md A1)");
                    return;
                }
            }
            else if (kind == 2)
            {
                /* a CONSTANT behind LDA or STA that is reached through a word of the list
                 * holding its value (asm100.inc, a1_mem_constant): format 102 */
                o = lower_expr(lw, ins->kids[0]);
                if (!o || o->kind != IRX_CONST)
                {
                    refuse(lw, ins->kids[0],
                           "a constant of an inline assembly line that has no value (BUGS.md A1)");
                    return;
                }
            }
            else if (kind == 3)
            {
                /* a routine name behind LDA or STA (asm100.inc a1_mem routine): JMP I to the
                 * word with its entry address, format 103; e the routine's address */
                const fe_sym *rs = ins->kids[0]->sym;
                rinfo *ri = rinfo_of(lw, rs);
                if (!ri || ri->ir->outer || !ri->sig.ok)
                {
                    refuse(lw, ins->kids[0],
                           "a routine declared inside a routine or with no body in this module "
                           "as the operand of an inline assembly line (not measured, BUGS.md "
                           "B42)");
                    return;
                }
                o = new_expr(lw, IRX_ADDR_RTN, 4);
                o->callee = ri->ir;
            }
            s = emit(lw, IRS_ASM, n);
            s->format = kind == 1 ? 101 : kind == 2 ? 102 : kind == 3 ? 103 : 100;
            s->label = (int)(ins->ivalue & 0xFFFF);
            s->slot = (ins->ivalue >> 20) & 0xF;
            s->e = o;
        }
        return;
    }
    /* PLANC-500 G (asm500.inc): format 500, text = the instruction with %1 %2 for the
         * data-elements (e, e2) and %L for the label (the IR label in `label`, else -1) */
    for (k = 0; k < n->nkids; k++)
    {
        const fe_node *ins = n->kids[k];
        ir_expr *o[4 + IR_ASM_MORE] = {NULL};
        uint32_t j;
        ir_stmt *s;
        /* the data-elements of a loop have the type of its letter (probes ASP02 to ASP05:
         * INTEGER2 for H, INTEGER1 for BY, REAL for F, REAL8 for D); every other instruction
         * takes INTEGER data-elements only (other types not measured) */
        uint32_t want = 4;
        int want_real = 0;
        if ((ins->text[0] == 'f' || ins->text[0] == 'd') && ins->text[1] >= '1' &&
            ins->text[1] <= '4' && ins->text[2] == ' ' && strchr(":=+-*/", ins->text[3]) != NULL)
        {
            /* "f1 + %1", "d2 =: %1" (asm500.inc a5_float_form, probes ASP12, ASP13) */
            want = ins->text[0] == 'd' ? 8 : 4;
            want_real = ins->text[0] == 'd' ? IR_REAL_D : IR_REAL_F;
        }
        else if (strstr(ins->text, " loop") != NULL)
        {
            if (strncmp(ins->text, "h ", 2) == 0)
            {
                want = 2;
            }
            else if (strncmp(ins->text, "by ", 3) == 0)
            {
                want = 1;
            }
            else if (strncmp(ins->text, "f ", 2) == 0)
            {
                want_real = IR_REAL_F;
            }
            else if (strncmp(ins->text, "d ", 2) == 0)
            {
                want = 8;
                want_real = IR_REAL_D;
            }
        }
        /* POLY ("f1 poly %1,$2,%2,%3"): its data-elements are a REAL, a REAL8 or an INTEGER
         * of the module, a local or a parameter, in any place and after F or D alike;
         * PLANC-500 G gives no message and writes the address (probes ASP80, ASP82: "D4 POLY
         * da,1,fb,fc", "F4 POLY fa,1,db,aa", "F1 POLY fa,aa,fb", "F1 POLY x,1,fb,p" with a
         * local REAL x and an INTEGER parameter p, "D1 POLY y,1,y,db" with a local REAL8 y,
         * "D3 POLY aa,1,db,ia" with INTEGERs). The instruction reads the bytes there as
         * its own type (ND-05.009.4 section 12.3). INTEGER2, INTEGER1, BOOLEAN: below. Other
         * types (BYTES, an element, a record) are not measured. */
        const int is_poly = (ins->text[0] == 'f' || ins->text[0] == 'd') && ins->text[1] >= '1' &&
                            ins->text[1] <= '4' && strncmp(ins->text + 2, " poly ", 6) == 0;
        /* Only POLY has more than four data-elements: up to eight of its nine operands
         * (probe ASP109, the real object), and up to forty, all data-elements (probes ASP117,
         * ASP122, the real object); the IR statement holds forty (ir.h IR_ASM_MORE). */
        if (ins->nkids > (is_poly ? 4 + IR_ASM_MORE : 4))
        {
            refuse(lw, n, "an inline assembly line with more than four data-elements (BUGS.md A1)");
            return;
        }
        for (j = 0; j < ins->nkids && j < 4 + IR_ASM_MORE; j++)
        {
            const fe_node *kid = ins->kids[j];
            const fe_sym *ky = kid && kid->kind == N_NAME ? kid->sym : NULL;
            const fsym *kf = ky ? find_fsym(lw, ky) : NULL;
            if (is_poly)
            {
                /* an INTEGER2, an INTEGER1 and a BOOLEAN are taken the same way, in any place
                 * (probe ASP107: "F1 POLY h,1,fb,fc", "F1 POLY fa,1,c,fc", "F1 POLY fa,1,fb,bo",
                 * "D1 POLY fa,2,h,c,bo") */
                /* a BYTES, a record or an array of one dimension of the module: taken with no
                 * message, the address written - of index 0 for a BYTES and an array, as
                 * after a special register (probe ASP115: "F1 POLY txt,1,fb,fc", "F1 POLY
                 * fa,1,fb,g", "F1 POLY fa,1,ra,fc", "D2 POLY txt,2,g,ra,da" with BYTES
                 * txt(0:7), a record g, REAL ARRAY ra(0:3); the real object). An element is
                 * SYNTAX ERROR IN GENERAL OPERAND (ASP110). */
                if (ky && ky->kind == SY_VAR && ky->type && !kf && var_of(lw, ky) &&
                    ((ky->type->kind == TY_RECORD && ky->nbounds == 0) ||
                     (ky->type->kind == TY_ARRAY && ky->nbounds == 1 &&
                      dbg_elem_size(lw, ky) != 0 && ky->bound_lo[0] >= -1000000 &&
                      ky->bound_lo[0] <= 1000000)))
                {
                    o[j] = new_expr(lw, IRX_VAR, want);
                    set_var(lw, o[j], ky);
                    if (ky->type->kind == TY_ARRAY)
                    {
                        o[j]->value = -ky->bound_lo[0] * (int32_t)dbg_elem_size(lw, ky);
                    }
                    o[j]->real = want_real;
                    continue;
                }
                /* a local BYTES, a local record or a local array of one dimension: taken with
                 * no message, its place in the frame - the first byte, the one at the lowest
                 * index, whatever that index is (probe ASP118: "F1 POLY txt,1,fb,fc" with
                 * BYTES txt(0:7) is B.24B, a record g B.34B, REAL ARRAY ra(0:3) B.40B, INTEGER
                 * ARRAY ia(1:4) B.60B, REAL8 ARRAY xa(-2:3) B.100B, BYTES tw(2:9) B.160B; the
                 * real object). A record parameter: its slot in the frame, the word that
                 * holds the record's address, as for a record parameter alone (probe ASP128:
                 * "F1 POLY pr,1,fb,fc", pr in each of the four places, "D2 POLY da,2,pr,pr,da",
                 * "F3 POLY p1,2,p2,fc" are B.24B and B.30B; the real object). */
                if (ky && ky->kind == SY_VAR && ky->type && kf &&
                    (kf->kind == F_SLOT ||
                     (kf->kind == F_REF && ky->type->kind == TY_RECORD)) &&
                    ((ky->type->kind == TY_RECORD && ky->nbounds == 0) ||
                     (ky->type->kind == TY_ARRAY && ky->nbounds == 1)))
                {
                    o[j] = new_local(lw, kf->offset, want);
                    o[j]->real = want_real;
                    continue;
                }
                o[j] = ky && ky->kind == SY_VAR && ky->type &&
                               (ky->type->kind == TY_INTEGER || ky->type->kind == TY_REAL ||
                                ky->type->kind == TY_BOOLEAN)
                           ? lower_place(lw, kid)
                           : NULL;
                if (!o[j] || (o[j]->kind != IRX_VAR && o[j]->kind != IRX_LOCAL))
                {
                    if (!lw->failed)
                    {
                        refuse(lw, kid,
                               "an operand of POLY that is not an INTEGER, REAL or REAL8 "
                               "data-element (BUGS.md A1)");
                    }
                    return;
                }
                continue;
            }
            if (ky && ky->kind == SY_VAR && ky->type && ky->type->kind == TY_ARRAY &&
                ky->type->base && ky->type->base->kind == TY_BYTE && ky->nbounds == 1 &&
                !kf && var_of(lw, ky) &&
                ky->bound_lo[0] >= -1000000 && ky->bound_lo[0] <= 1000000)
            {
                /* a BYTES data-element of the module alone as the operand: PLANC-500 G gives
                 * no message and writes the address the BYTES has for index 0, as for an
                 * INTEGER data-element; the instruction reads or writes the bytes from
                 * there, as many as the register holds (probe ASP30: "W1 := txt" with
                 * 'ABCDEFGH' gives 41424344H, "BY1 := txt"; probe ASP39: "W1 := one" for
                 * one(1:8) := 'ABCDEFGH' reads from the byte before 'A', 00414243H). After
                 * an F or D register it is written the same way (probe ASP41: "F1 := txt"
                 * is F1 := the address of txt), and so in a loop (probe ASP42: "BY LOOPI cnt,m,t1"
                 * has the address of cnt as its counter). */
                o[j] = new_expr(lw, IRX_VAR, want);
                set_var(lw, o[j], ky);
                o[j]->value = -ky->bound_lo[0];
                o[j]->real = want_real;
                continue;
            }
            if (ky && ky->kind == SY_VAR && ky->type && ky->type->kind == TY_ARRAY &&
                ky->type->base && ky->type->base->kind == TY_BYTE && ky->nbounds == 1 &&
                kf && kf->kind == F_SLOT)
            {
                /* a local BYTES of the routine alone as the operand: the place in the frame
                 * of its first byte, the one at the lowest index, whatever that index is
                 * (probe ASP39: "W1 := loc" for loc(0:7) is W1 := B.24B, the bytes 'IJKL'
                 * read as 494A4B4CH; probe ASP40: loc(1:8) is addressed B.23B+i and
                 * "W1 := loc" is W1 := B.24B, the place of loc(1); two(2:9) gives B.34B,
                 * the place of two(2)). A BYTES of the module differs: there the address
                 * for index 0 is written (ASP39, above). After an F or D register it is
                 * written the same way (probe ASP41: "D1 := loc" is D1 := B.24B, and
                 * "F1 =: loc" stores the four bytes of F1 there), and so in a loop (probe ASP42:
                 * "W LOOPI loc,m,t2" is W LOOPI B.24B,...). */
                o[j] = new_local(lw, kf->offset, want);
                o[j]->real = want_real;
                continue;
            }
            if (ky && ky->kind == SY_VAR && ky->type && ky->type->kind == TY_ARRAY &&
                ky->type->base && ky->nbounds == 1 && !kf && var_of(lw, ky) &&
                asm_special_store(ins->text) && dbg_elem_size(lw, ky) != 0 &&
                ky->bound_lo[0] >= -1000000 && ky->bound_lo[0] <= 1000000)
            {
                /* an array of the module of one dimension, any element type and low bound,
                 * alone after a special register: the address of element 0 (probe ASP112:
                 * "TOS =: a1" for a1(1:4), "L =: a2" for a2(-2:3), "TOS =: ra" REAL, "L := da"
                 * REAL8, "HL =: ha" INTEGER2, "LL =: ca" INTEGER1, "THA =: ba" BOOLEAN; the
                 * real object in tests/bytes/golden). Covers ASP102 (INTEGER, low bound 0). */
                o[j] = new_expr(lw, IRX_VAR, want);
                set_var(lw, o[j], ky);
                o[j]->value = -ky->bound_lo[0] * (int32_t)dbg_elem_size(lw, ky);
                continue;
            }
            if (ky && ky->kind == SY_VAR && ky->type && ky->type->kind == TY_ARRAY &&
                ky->nbounds == 1 && kf && kf->kind == F_SLOT && asm_special_store(ins->text))
            {
                /* a local array alone after a special register: its place in the frame, as
                 * a local BYTES (probe ASP112: "TOS =: loc", "L := loc" for a local
                 * INTEGER ARRAY loc(0:3); the real object) */
                o[j] = new_local(lw, kf->offset, want);
                continue;
            }
            if (ky && ky->kind == SY_VAR && ky->type && ky->type->kind == TY_RECORD &&
                ky->nbounds == 0)
            {
                /* a record data-element alone as the operand: PLANC-500 G gives no message.
                 * A record of the module: the address of the record, as for an INTEGER
                 * (probe ASP88: each place of BY SMVTR, BY SCOPT, BY SSPAN, W BLADDR, W
                 * RLADDR; probe ASP91: "W1 := g", "W1 =: g", "W1 + g", "W MOVE g,n", "W MOVE
                 * n,g", "W STZ g", "W1 LADDR g", "F1 := g", "D1 =: g", "TOS =: g", "BY SMVTR
                 * g,n,5", "W PLCCN g,n,n"; listing #DCLC+..., the real objects in
                 * tests/bytes/golden). A local record and a record parameter: the place in
                 * the frame, B.24B for both - for the parameter that is the word that holds
                 * the record's address, not the record (probe ASP92: "W1 := q", "W1 =: q",
                 * "BY SMVTR q,n,5", "W BLADDR q", "F1 := q", the same with a parameter pr).
                 * A record named R is SYNTAX ERROR IN GENERAL OPERAND (asm500_expr.inc). */
                if (!kf && var_of(lw, ky))
                {
                    o[j] = new_expr(lw, IRX_VAR, want);
                    set_var(lw, o[j], ky);
                    o[j]->real = want_real;
                    continue;
                }
                if (kf && (kf->kind == F_SLOT || kf->kind == F_REF))
                {
                    o[j] = new_local(lw, kf->offset, want);
                    o[j]->real = want_real;
                    continue;
                }
            }
            o[j] = lower_place(lw, ins->kids[j]);
            if (!o[j])
            {
                return;
            }
            /* an INTEGER data-element in a BY, H or F loop: PLANC-500 G gives no message and
             * writes its address; the loop reads it as its own letter, from its first byte
             * (probe ASP42: "BY LOOPI cnt,m,t1" with m = 4 runs the body once; probe ASP43:
             * "H LOOPI n,m,t1" and "BY LOOPI n,m,t2" with INTEGERs as counter and limit,
             * "F LOOPI x,m,t3" with an INTEGER as the limit; probe ASP44: "D LOOPI y,m,t1"
             * with an INTEGER as the limit, a REAL in "H LOOPI n,x,t2" and "W LOOPI x,m,t3").
             * A REAL8 the same (probe ASP45: "W LOOPI n,y,t1", "H LOOPI y,m,t2",
             * "F LOOPI x,y,t3"), and an INTEGER2 or INTEGER1 (probe ASP46: "W LOOPI h,m,t1",
             * "H LOOPI q,qm,t2", "F LOOPI x,hm,t3"). So a number data-element of any size is
             * taken in a loop of any letter, and a BOOLEAN too (probe ASP47:
             * "BY LOOPI f,m,t1"). */
            int int_in_loop = strstr(ins->text, " loop") != NULL;
            /* a BY register with an INTEGER1, an H register with an INTEGER2: PLANC-500 G
             * gives no message and writes its address (probe ASP49: "BY 1 := q" for an
             * INTEGER1 q, "H 1 := h" for an INTEGER2 h). With an INTEGER both were measured
             * before (ASP09: "BY1 =: n"). Other sizes with other registers are not measured. */
            int small_reg = !o[j]->real && ins->text[1] != '\0' &&
                            ((o[j]->size == 1 && ins->text[0] == 'b' && ins->text[1] == 'y' &&
                              ins->text[2] >= '1' && ins->text[2] <= '4') ||
                             (o[j]->size == 2 && ins->text[0] == 'h' && ins->text[1] >= '1' &&
                              ins->text[1] <= '4'));
            /* an F or D register with a data-element of another type: PLANC-500 G gives no
             * message and writes its address, the instruction takes the bytes there as its
             * own type (probes ASP58, ASP59: an INTEGER after F1 and D1, a REAL8 after F1,
             * a REAL after D1; probe ASP68: an INTEGER2, an INTEGER1 and a BOOLEAN after F1
             * and D1; each with all six of ":=", "=:", "+", "-", "*", "/") */
            if (want_real && !int_in_loop && ky && ky->type &&
                (ky->type->kind == TY_INTEGER || ky->type->kind == TY_REAL ||
                 ky->type->kind == TY_BOOLEAN) &&
                (o[j]->kind == IRX_VAR || o[j]->kind == IRX_LOCAL))
            {
                continue;
            }
            /* a special register with a data-element of another type: PLANC-500 G gives no
             * message and writes its address (probe ASP61: "L =: x", "TOS := y", "B =: h",
             * "R := q", "THA =: f"; probe ASP62: each of the 22 special registers with "=:"
             * and each of the eleven that take ":=" with ":=", each with a REAL, a REAL8, an
             * INTEGER2, an INTEGER1 and a BOOLEAN) */
            if (asm_special_store(ins->text) && ky && ky->kind == SY_VAR && ky->type &&
                (ky->type->kind == TY_INTEGER || ky->type->kind == TY_REAL ||
                 ky->type->kind == TY_BOOLEAN) &&
                (o[j]->kind == IRX_VAR || o[j]->kind == IRX_LOCAL))
            {
                continue;
            }
            /* An H word with an INTEGER2 data-element: PLANC-500 G gives no message and writes
             * its address (C4 and the address, as for an INTEGER) in every place (probe ASP59:
             * "H MOVE h,-1000"; probe ASP93: "H STZ h", "H INCR h", "H DECR h", "H TEST h",
             * "H MOVE h,k", "H ADD2 h,k", "H SUB2 h,k", "H COMP2 h,k", "H ADD3 h,k,h" with
             * INTEGER2 h and k, the real object in tests/bytes/golden). Other H words with an
             * INTEGER2, and other typed words with other sizes, are not measured. */
            /* An H register with an INTEGER or an INTEGER1, a BY register with an INTEGER2,
             * after := =: + - * /: taken with no message, the address written (probe ASP93:
             * "H1 := n", "BY1 := h"; probe ASP94: "H1 op n", "H2 op q", "BY1 op h" for each
             * op, the real object in tests/bytes/golden). */
            if (ky && ky->type && ky->type->kind == TY_INTEGER && !o[j]->real &&
                !o[j]->is_bool &&
                ((ins->text[0] == 'h' && ins->text[1] >= '1' && ins->text[1] <= '4' &&
                  ins->text[2] == ' ' && strchr(":=+-*/", ins->text[3]) != NULL &&
                  (o[j]->size == 4 || o[j]->size == 1)) ||
                 (ins->text[0] == 'b' && ins->text[1] == 'y' && ins->text[2] >= '1' &&
                  ins->text[2] <= '4' && ins->text[3] == ' ' &&
                  strchr(":=+-*/", ins->text[4]) != NULL && o[j]->size == 2)))
            {
                small_reg = 1;
            }
            if (ky && ky->type && ky->type->kind == TY_INTEGER && !o[j]->real &&
                !o[j]->is_bool && o[j]->size == 2)
            {
                static const char *const h_words[] = {"h move ", "h stz ",  "h incr ",
                                                       "h decr ", "h test ", "h add2 ",
                                                       "h sub2 ", "h comp2 ", "h add3 "};
                size_t hw;
                for (hw = 0; hw < sizeof h_words / sizeof h_words[0]; hw++)
                {
                    if (strncmp(ins->text, h_words[hw], strlen(h_words[hw])) == 0)
                    {
                        small_reg = 1;
                        break;
                    }
                }
            }
            /* These typed words with an INTEGER, INTEGER2 or INTEGER1 data-element of any
             * size, in every place: PLANC-500 G gives no message and writes its address
             * (probe ASP101: "BY STZ h", "BY INCR n", "BY TEST h", "BY MOVE n,h", "BY ADD2 h,n",
             * "BY COMP2 c,h", "BY1 LADDR h", "H STZ c", "H INCR n", "H MOVE n,c", "H ADD2 c,n",
             * "W STZ h", "W INCR c", "W MOVE h,c", "W ADD2 c,h", "W COMP2 h,n" with INTEGER2
             * h, INTEGER1 c, INTEGER n; the real object in tests/bytes/golden). Other words
             * and letters with other sizes are not measured. */
            if (ky && ky->type && ky->type->kind == TY_INTEGER && !o[j]->real && !o[j]->is_bool)
            {
                static const char *const any_size_words[] = {
                    "by stz ", "by incr ", "by test ", "by move ", "by add2 ", "by comp2 ",
                    "by1 laddr ", "h stz ", "h incr ", "h move ", "h add2 ", "w stz ",
                    "w incr ", "w move ", "w add2 ", "w comp2 ",
                    /* probe ASP113: "H DECR n", "H TEST c", "H SUB2 n,c", "H COMP2 c,n", "H ADD3
                     * n,c,h", "BY DECR h", "BY SUB2 n,h", "BY ADD3 h,n,c", "W DECR h", "W TEST
                     * c", "W SUB2 h,c", "W ADD3 h,c,n", "W1 LADDR h", "H1 LADDR n" */
                    "h decr ", "h test ", "h sub2 ", "h comp2 ", "h add3 ", "by decr ",
                    "by sub2 ", "by add3 ", "w decr ", "w test ", "w sub2 ", "w add3 ",
                    "w1 laddr ", "h1 laddr "};
                size_t aw;
                for (aw = 0; aw < sizeof any_size_words / sizeof any_size_words[0]; aw++)
                {
                    if (strncmp(ins->text, any_size_words[aw], strlen(any_size_words[aw])) == 0)
                    {
                        small_reg = 1;
                        break;
                    }
                }
            }
            /* The F and D typed words below, and LADDR after any register, with a data-element
             * of any number type or a BOOLEAN in every place: PLANC-500 G gives no message and
             * writes its address (probe ASP121: each word after F and after D, and W1 to W4,
             * H1 to H4, BY1 to BY4, F1 to F4, D1 to D4 LADDR, each with a REAL, a REAL8, an
             * INTEGER, an INTEGER2, an INTEGER1 and a BOOLEAN; the real object). */
            int any_type = 0;
            if (ky && ky->type &&
                (ky->type->kind == TY_INTEGER || ky->type->kind == TY_REAL ||
                 ky->type->kind == TY_BOOLEAN))
            {
                static const char *const fd_words[] = {
                    "stz ",  "incr ", "decr ", "test ", "set1 ", "move ", "add2 ", "sub2 ",
                    "comp2 ", "mul2 ", "div2 ", "swap ", "add3 ", "sub3 ", "mul3 ", "div3 "};
                const char *tx = ins->text;
                size_t fw;
                if ((tx[0] == 'f' || tx[0] == 'd') && tx[1] == ' ')
                {
                    for (fw = 0; fw < sizeof fd_words / sizeof fd_words[0]; fw++)
                    {
                        if (strncmp(tx + 2, fd_words[fw], strlen(fd_words[fw])) == 0)
                        {
                            any_type = 1;
                            break;
                        }
                    }
                }
                tx += tx[0] == 'b' && tx[1] == 'y' ? 2
                      : strchr("whfd", tx[0]) != NULL ? 1
                                                      : 0;
                if (tx != ins->text && tx[0] >= '1' && tx[0] <= '4' &&
                    strncmp(tx + 1, " laddr ", 7) == 0)
                {
                    any_type = 1;
                }
                /* Every typed word after W, H, BY, F and D ("W SMOVE x,x", "H FCONV u,u", "BY
                 * BMOVE bo,bo,bo"), and every register word and operator after W1 to D4 ("W1
                 * AND x", "F1 SQRT n", "H1 := u"), with a REAL, a REAL8, an INTEGER, an
                 * INTEGER2, an INTEGER1 or a BOOLEAN in every place: PLANC-500 G gives no
                 * message and writes its address (probes ASP123: every typed word of
                 * asm500_words.inc a5_typed_words but the loops, after W, H and BY, 702
                 * lines; ASP124: the same after F and D; ASP125: every register word of
                 * a5_register_words and := =: + - * / after each letter; the real objects in
                 * tests/bytes/golden). This covers the lists above. */
                if (tx != ins->text && (tx[0] == ' ' || (tx[0] >= '1' && tx[0] <= '4' && tx[1] == ' ')))
                {
                    any_type = 1;
                }
            }
            if ((o[j]->kind != IRX_VAR && o[j]->kind != IRX_LOCAL) ||
                (!any_type &&
                 ((o[j]->size != want && !int_in_loop && !small_reg) ||
                  (o[j]->is_bool && !int_in_loop) ||
                  (o[j]->real != want_real && !int_in_loop))))
            {
                refuse(lw, ins->kids[j],
                       "an operand of an inline assembly line that is not an INTEGER "
                       "data-element (BUGS.md A1)");
                return;
            }
        }
        s = emit(lw, IRS_ASM, n);
        s->format = 500;
        s->text = ins->text;
        s->e = o[0];
        s->e2 = o[1];
        s->e3 = o[2];
        s->e4 = o[3];
        if (ins->nkids > 4)
        {
            /* "%5" on (POLY only): as many as the line has (ir.h IR_ASM_MORE) */
            s->nmore = ins->nkids - 4;
            s->more = fe_alloc(lw->res, s->nmore * sizeof *s->more);
            for (j = 0; j < s->nmore; j++)
            {
                s->more[j] = o[4 + j];
            }
        }
        s->label = -1;
        if (ins->sym)
        {
            if (lw->sub_depth || lw->in_nested)
            {
                refuse(lw, n,
                       "GO inside a routine that is inside a routine, or inside FOR over "
                       "a list");
                return;
            }
            s->label = label_of(lw, ins->sym)->label;
        }
    }
    return;
}

/* The call of OUTPUT or INPUT whose VALUE the statement e may take: the first thing it
 * works out, at the left end of a chain of stores and binary operators. */
static void set_io_first(lowerer *lw, const fe_node *e)
{
    /* the call of OUTPUT or INPUT whose VALUE this statement may take: the first
             * thing it works out, at the left end of a chain of stores and binary
             * operators ("OUTPUT(1,'I',k) + total =: total"; lower_standard) */
    /* the right operand of a binary operator on the way is a data-element or a
             * number - the shape that was measured (IN02 line 12); anything with a call
             * in it might be worked out first */
    const fe_node *l = e;
    while (l && (l->kind == N_STORE || l->kind == N_BINARY) && l->nkids == 2 &&
           (l->kind == N_STORE ||
            (l->kids[1] && (l->kids[1]->kind == N_NAME || l->kids[1]->kind == N_INT))))
    {
        l = l->kids[0];
    }
    lw->io_first = l && l != e && l->kind == N_CALL && l->sym && l->sym->std &&
                           (strcmp(l->sym->key, "OUTPUT") == 0 || strcmp(l->sym->key, "INPUT") == 0)
                       ? l
                       : NULL;
}

/* A statement that is a call of OUTPUT, INPUT, MONITOR_CA or INISTACK. Returns 1 when it
 * was lowered (also when refused), 0 when e is some other call. */
static int std_call_statement(lowerer *lw, const fe_node *e)
{
    if (!(e && e->kind == N_CALL && e->sym && e->sym->std))
    {
        return 0;
    }
    if (is_file_call(e))
    {
        ir_expr *x = lower_file_call(lw, e);
        if (x)
        {
            emit(lw, IRS_EVAL, e)->e = x;
        }
        return 1;
    }
    if (strcmp(e->sym->key, "OUTPUT") == 0)
    {
        (void)lower_output(lw, e, 1);
        return 1;
    }
    if (strcmp(e->sym->key, "INPUT") == 0)
    {
        (void)lower_input(lw, e, 1);
        return 1;
    }
    if (strcmp(e->sym->key, "MONITOR_CA") == 0)
    { /* names count by 10 characters */
        lower_monitor_call(lw, e);
        return 1;
    }
    if (strcmp(e->sym->key, "INISTACK") == 0)
    {
        const fe_node *arr = e->nkids ? e->kids[0] : NULL;
        if (lw->in_nested || !arr || arr->kind != N_NAME || !var_of(lw, arr->sym))
        {
            refuse(lw, e,
                   "INISTACK in a routine that is inside a routine, or with "
                   "something that is not an array of the module");
            return 1;
        }
        if (lw->routine->stack && lw->routine->is_main && !lw->routine->body)
        {
            /* A second INISTACK straight after the first in the main program: PLANC-500 G
             * compiles only the last one, INIT takes its array and the first leaves no
             * code (probes INI08, STI10, STM03, STM10; real-compiler-faults.md). Measured on
             * the ND-500 only; the ND-100 and host back ends refuse it (ir.h, stack_again). */
            lw->routine->stack = var_of(lw, arr->sym);
            lw->routine->stack_again = 1;
            return 1;
        }
        if (lw->routine->stack || (lw->routine->body && !lw->routine->is_main))
        {
            /* in a routine that is not the main program it is measured only
                     * as the first statement (CP 2.1, probe BE28) */
            refuse(lw, e, "INISTACK that is not the first statement of its routine");
            return 1;
        }
        lw->routine->stack = var_of(lw, arr->sym);
        /* -g: the line of its code (ir.h, stack_line) */
        lw->routine->stack_line = lw->res->tokens[e->tok].global_line;
        if (!lw->routine->is_main && !lw->cx->info->sig.standard)
        {
            /* parameters and value slot are copied into the new frame on entry
                     * (probe BE28: 10B for one INTEGER parameter and an out-value) */
            lw->routine->param_bytes = lw->cx->info->sig.end - frame_head(lw);
        }
        return 1;
    }
    return 0;
}

/* One row of an array of arrays of halfwords or words named with every index but the last,
 * "m(1)" with INTEGER ARRAY ARRAY : m(0:2,0:3), "c(2,1)" with INTEGER ARRAY ARRAY ARRAY :
 * c(1:2,1:2,1:3), as a side of a store (BUGS.md B33, B34). */
static int is_word_row(const fe_node *n)
{
    const fe_node *arr = n && n->kind == N_INDEX && n->nkids >= 2 ? n->kids[0] : NULL;
    uint32_t k;
    if (!(arr && arr->kind == N_NAME && arr->sym && arr->sym->kind == SY_VAR && arr->sym->type &&
          arr->sym->type->kind == TY_ARRAY && array_dims(arr->sym->type) == (int)n->nkids &&
          array_element(arr->sym->type)->kind != TY_BYTE))
    {
        return 0;
    }
    for (k = 1; k < n->nkids; k++)
    {
        if (!n->kids[k] || n->kids[k]->kind == N_RANGE)
        {
            return 0;
        }
    }
    return 1;
}

/*
 * ONE ROW OF AN ARRAY OF HALFWORDS OR WORDS AS A SIDE OF A STORE: "m(1) =: m(2)" (BUGS.md B33)
 *
 * Rule: as a row of an array of BYTES (bytes_row_argument): a part of the array whose bounds
 *   are those of the last dimension, its address for index 0 the element (row, 0) reached
 *   with the index: each index given times the number of elements it steps over (ir.h,
 *   IRX_SUB_ARR with a = that IRX_ELEM, of the size of an element). The back end builds the
 *   row's descriptor in twelve bytes of the frame and the move's eight from it (regs.inc,
 *   row_side_finish).
 * Evidence: PLANC-500 G, tests/oracle/gen GEN21 line 39 (m(0:2,0:3), m(1) =: m(2)); exp QV10
 *   (a part into a row, a row into a row, a row into a part), QV11 (INTEGER2 rows, lowest
 *   index 1), QV12 (the row named with a data-element: W2 := i; W2 * 4B first), QV13 (a
 *   whole array into a row and back, rows of c(1:2,1:2,1:3): c(1,2) is W4 := 14B); dcl QL14
 *   line 9 (c(2,1) =: v: W2 := 17B).
 * Limit: an array of the module on the ND-500, INTEGER or INTEGER2 elements; with three
 *   dimensions constant indexes only: the rest was not measured and is refused by name.
 */
static ir_expr *word_row_argument(lowerer *lw, const fe_node *n)
{
    const fe_sym *y = n->kids[0]->sym;
    bounds *dims;
    scalar s;
    ir_expr *ix;
    ir_expr *base;
    ir_expr *el;
    ir_expr *e;
    int32_t step[MAX_DIMS];
    int32_t origin = 0;
    int32_t v;
    int nd;
    int k;

    if (lw->res->opt.data_layout == 100 || find_fsym(lw, y) || !var_of(lw, y) ||
        !elem_scalar_or_real(lw, array_element(y->type), &s) || s.is_real || s.is_bool ||
        (s.size != 4 && s.size != 2))
    {
        refuse(lw, n, "a row of this kind of array of arrays as a side of a store (not measured)");
        return NULL;
    }
    dims = module_dims(lw, y);
    if (!dims || dims->ndims < 2 || dims->ndims > MAX_DIMS || dims->ndims != (int)n->nkids)
    {
        refuse(lw, n, "a row of this kind of array of arrays as a side of a store (not measured)");
        return NULL;
    }
    nd = dims->ndims;
    /* the elements one step of each index goes over, and the place of the element (0, ..., 0) */
    step[nd - 1] = 1;
    for (k = nd - 2; k >= 0; k--)
    {
        step[k] = step[k + 1] * (dims->hi[k + 1] - dims->lo[k + 1] + 1);
    }
    for (k = 0; k < nd; k++)
    {
        origin += dims->lo[k] * step[k];
    }
    if (nd == 2)
    {
        ix = fit(lw, lower_expr(lw, n->kids[1]), 4);
        if (!ix)
        {
            return NULL;
        }
        ix = ix->kind == IRX_CONST
                 ? new_const(lw, (int32_t)((uint32_t)ix->value * (uint32_t)step[0]))
                 : binary(lw, n, IRX_MUL, ix, new_const(lw, step[0]));
    }
    else
    {
        int32_t sum = 0;
        for (k = 0; k < nd - 1; k++)
        {
            if (!const_int(n->kids[k + 1], &v))
            {
                refuse(lw, n,
                       "a row of an array of three dimensions named with an index that is "
                       "not a constant (not measured)");
                return NULL;
            }
            sum += (int32_t)((uint32_t)v * (uint32_t)step[k]);
        }
        ix = new_const(lw, sum);
    }
    base = new_expr(lw, IRX_VAR, s.size);
    set_var(lw, base, y);
    /* the address for the element (0, ..., 0) of the whole array */
    base->value -= origin * (int32_t)s.size;
    el = new_expr(lw, IRX_ELEM, s.size);
    el->a = base;
    el->b = ix;
    el->nonneg = 1;
    e = new_expr(lw, IRX_SUB_ARR, 4);
    e->a = el;
    e->b = new_const(lw, dims->lo[nd - 1]);
    e->c = new_const(lw, dims->hi[nd - 1]);
    return e;
}

/*
 * A STORE BETWEEN ARRAYS OF TWO DIMENSIONS: "c(2) =: w", "x =: w" (BUGS.md B34)
 *
 * Rule: on the ND-500 a side of two dimensions is either a whole array of arrays of the module
 *   or one plane of an array of three dimensions named with its first index. Both are given to
 *   the library routine #MOVF as descriptors of two dimensions (the address for the element
 *   (0, 0), lowest, highest, length of a row, lowest, highest of the second dimension); ir.h,
 *   IRX_TEXT_MOVE with shape 3, each side an IRX_ADDR_ARR whose b and c are the second
 *   dimension (a plane: a = the element (plane, 0, 0) of the array, reached with a constant
 *   index).
 * Evidence: PLANC-500 G, tests/oracle/dcl QL14 line 12 (c(2) =: w: the plane's descriptor
 *   built at B.60B, BY BMOVE B.60B,R.24B,30B, w's written at R.54B, W1 := +1000002B;
 *   CALL #MOVF,0B); exp QV14 (a plane into a whole array of other bounds, a whole array into
 *   another, a plane into a plane, a whole array into a plane, INTEGER2: W1 := +400002B).
 * Limit: INTEGER and INTEGER2 arrays of the module whose two dimensions have the same lengths
 *   on both sides, a constant plane: the rest was not measured and is refused by name.
 */
static int is_plane_side(const fe_node *n)
{
    const fe_node *arr = n && n->kind == N_INDEX && n->nkids == 2 ? n->kids[0] : NULL;
    if (arr)
    {
        return arr->kind == N_NAME && arr->sym && arr->sym->kind == SY_VAR && arr->sym->type &&
               arr->sym->type->kind == TY_ARRAY && array_dims(arr->sym->type) == 3 &&
               array_element(arr->sym->type)->kind != TY_BYTE && n->kids[1] &&
               n->kids[1]->kind != N_RANGE;
    }
    return n && n->kind == N_NAME && n->sym && n->sym->kind == SY_VAR && n->sym->type &&
           n->sym->type->kind == TY_ARRAY && array_dims(n->sym->type) == 2 &&
           array_element(n->sym->type)->kind != TY_BYTE;
}

/* One side of plane_move as an IRX_ADDR_ARR of two dimensions; NULL when refused. sz and
 * len give the size of an element and the two lengths, for the check of the other side. */
static ir_expr *plane_side(lowerer *lw, const fe_node *n, int32_t *sz, int32_t len[2])
{
    const fe_node *an = n->kind == N_INDEX ? n->kids[0] : n;
    const fe_sym *y = an->sym;
    bounds *dims;
    scalar s;
    int32_t plane = 0;
    int32_t step0 = 0;
    int32_t origin;
    int f;
    ir_expr *base;
    ir_expr *e;

    if (find_fsym(lw, y) || !var_of(lw, y) ||
        !elem_scalar_or_real(lw, array_element(y->type), &s) || s.is_real || s.is_bool ||
        (s.size != 4 && s.size != 2) || (n->kind == N_INDEX && !const_int(n->kids[1], &plane)))
    {
        refuse(lw, n, "a store between arrays of two dimensions of this kind (not measured)");
        return NULL;
    }
    dims = module_dims(lw, y);
    f = n->kind == N_INDEX ? 1 : 0; /* the first dimension of the side */
    if (!dims || dims->ndims != 2 + f)
    {
        refuse(lw, n, "a store between arrays of two dimensions of this kind (not measured)");
        return NULL;
    }
    len[0] = dims->hi[f] - dims->lo[f] + 1;
    len[1] = dims->hi[f + 1] - dims->lo[f + 1] + 1;
    *sz = (int32_t)s.size;
    origin = (dims->lo[f] * len[1]) + dims->lo[f + 1];
    if (f)
    {
        step0 = len[0] * len[1];
        origin += dims->lo[0] * step0;
    }
    base = new_expr(lw, IRX_VAR, s.size);
    set_var(lw, base, y);
    /* the address for the element (0, 0) (of the plane: (0, 0, 0) of the whole array) */
    base->value -= origin * (int32_t)s.size;
    e = new_expr(lw, IRX_ADDR_ARR, 4);
    if (f)
    {
        ir_expr *el = new_expr(lw, IRX_ELEM, s.size);
        el->a = base;
        el->b = new_const(lw, (int32_t)((uint32_t)plane * (uint32_t)step0));
        el->nonneg = 1;
        e->a = el;
    }
    else
    {
        e->a = base;
    }
    e->lo = dims->lo[f];
    e->hi = dims->hi[f];
    e->b = new_const(lw, dims->lo[f + 1]);
    e->c = new_const(lw, dims->hi[f + 1]);
    return e;
}

/* Returns 1 when the statement was lowered (also when refused). */
static int plane_move(lowerer *lw, const fe_node *n, const fe_node *e)
{
    ir_expr *side[2];
    int32_t sz[2];
    int32_t len[2][2];
    ir_expr *x;
    int k;

    if (!(e && e->kind == N_STORE && e->nkids == 2 && lw->res->opt.data_layout != 100 &&
          is_plane_side(e->kids[0]) && is_plane_side(e->kids[1])))
    {
        return 0;
    }
    for (k = 0; k < 2; k++)
    {
        side[k] = plane_side(lw, e->kids[k], &sz[k], len[k]);
        if (!side[k])
        {
            return 1;
        }
    }
    if (sz[0] != sz[1] || len[0][0] != len[1][0] || len[0][1] != len[1][1])
    {
        refuse(lw, e,
               "a store between arrays of two dimensions of other lengths or element sizes "
               "(not measured)");
        return 1;
    }
    x = new_expr(lw, IRX_TEXT_MOVE, 1);
    x->shape = 3;
    x->a = side[0];
    x->b = side[1];
    emit(lw, IRS_EVAL, n)->e = x;
    return 1;
}

/* A part of an array, or one row of an array of halfwords or words (is_word_row). */
static int part_or_row(const fe_node *n)
{
    return is_sub_array(n) || is_word_row(n);
}

/* A text move with a PART of a BYTES on one side or both. Returns 1 when the statement was lowered (also when refused). */
static int sub_array_text_move(lowerer *lw, const fe_node *n, const fe_node *e)
{
    ir_expr *x;
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[0] && e->kids[1] &&
        lw->res->opt.data_layout != 100 && (part_or_row(e->kids[0]) || part_or_row(e->kids[1])) &&
        (part_or_row(e->kids[0]) || is_array_node(e->kids[0])) &&
        (part_or_row(e->kids[1]) || (is_array_node(e->kids[1]) && e->kids[1]->kind == N_NAME)))
    {
        /* a text move with a PART of a BYTES on one side or on both:
             * 'abc' =: s(5:15), s(9:13) =: t (BUGS.md T6; the tutorial program T0805).
             * The back end takes a part of a BYTES of the module with constant bounds and
             * stops by name for any other. */
        ir_expr *side[2];
        const fe_type *elt[2];
        int k;
        int wide;
        for (k = 0; k < 2; k++)
        {
            const fe_node *sn = e->kids[k];
            const fe_node *an = sn;
            while (is_sub_array(an) && !is_bytes_row(an))
            {
                an = an->kids[0]; /* a part of a part: the array data-element under it */
            }
            if (is_bytes_row(an) || is_word_row(an))
            {
                an = an->kids[0];
            }
            elt[k] = an->kind == N_STRING       ? NULL
                     : an->sym && an->sym->type ? array_element(an->sym->type)
                                                : NULL;
        }
        {
            /* A PART OF AN ARRAY OF HALFWORDS OR WORDS: the same move with H SMOVE / W SMOVE,
             * as for a whole array (WM01), when both sides have elements of the same size,
             * neither BOOLEAN nor BYTE (tests/oracle/dcl K4P402, QD42, K4P411; exp QE50; gen
             * GEN21 line 38). A whole array on one side and a plain part on the other was not
             * measured and is refused below. */
            scalar ss;
            scalar ds;
            wide = elt[0] && elt[1] && elt[0]->kind != TY_BYTE && elt[1]->kind != TY_BYTE &&
                   scalar_of(lw, elt[0], &ss) && scalar_of(lw, elt[1], &ds) &&
                   ss.size == ds.size && (ds.size == 2 || ds.size == 4) && !ss.is_bool &&
                   !ds.is_bool;
        }
        if (wide)
        {
            int part_of_part = is_sub_array(e->kids[0]) && is_sub_array(e->kids[0]->kids[0]);
            /* a row and a whole array of the module, either way round (exp QV13 lines 10,
             * 12, 13; dcl QL14 line 9) */
            int row_whole = 0;
            for (k = 0; k < 2; k++)
            {
                const fe_node *o = e->kids[1 - k];
                if (is_word_row(e->kids[k]) && o->kind == N_NAME && o->sym &&
                    !find_fsym(lw, o->sym) && var_of(lw, o->sym))
                {
                    row_whole = 1;
                }
            }
            if (!(part_or_row(e->kids[0]) && part_or_row(e->kids[1])) && !part_of_part &&
                !row_whole)
            {
                refuse(lw, e,
                       "a store between a part and a whole array that is not BYTES (not "
                       "measured)");
                return 1;
            }
        }
        for (k = 0; k < 2; k++)
        {
            const fe_node *sn = e->kids[k];
            const fe_type *et = elt[k];
            side[k] = is_word_row(sn)    ? word_row_argument(lw, sn)
                      : is_sub_array(sn) ? sub_array_argument(lw, sn)
                                         : array_argument(lw, sn);
            if (!side[k])
            {
                return 1;
            }
            if ((sn->kind != N_STRING && !wide && (!et || et->kind != TY_BYTE)) ||
                side[k]->kind == IRX_DESC)
            {
                refuse(lw, e,
                       "a store of a part of an array that is not BYTES, or of a "
                       "BYTES parameter");
                return 1;
            }
        }
        x = new_expr(lw, IRX_TEXT_MOVE, 1);
        x->a = side[0];
        x->b = side[1];
        emit(lw, IRS_EVAL, n)->e = x;
        return 1;
    }
    return 0;
}

/* A text move with a BYTES component of a record on one side or both. Returns 1 when the statement was lowered (also when refused). */
static int bytes_field_text_move(lowerer *lw, const fe_node *n, const fe_node *e)
{
    ir_expr *x;
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[0] && e->kids[1] &&
        (is_bytes_field(e->kids[0]) || is_bytes_field(e->kids[1])) &&
        (is_bytes_field(e->kids[0]) || is_array_node(e->kids[0])) &&
        (is_bytes_field(e->kids[1]) || (is_array_node(e->kids[1]) && e->kids[1]->kind == N_NAME)))
    {
        /* a text move with a BYTES component of a record on one side or on both:
             * 'abc' =: r.name, r.name =: s (BUGS.md T6; tests/oracle/be TM02) */
        ir_expr *src = is_bytes_field(e->kids[0]) ? field_array_argument(lw, e->kids[0])
                                                  : array_argument(lw, e->kids[0]);
        ir_expr *dst = is_bytes_field(e->kids[1]) ? field_array_argument(lw, e->kids[1])
                                                  : array_argument(lw, e->kids[1]);
        const fe_type *st = is_bytes_field(e->kids[0]) || e->kids[0]->kind == N_STRING
                                ? NULL
                                : array_element(e->kids[0]->sym->type);
        const fe_type *dt =
            is_bytes_field(e->kids[1]) ? NULL : array_element(e->kids[1]->sym->type);
        if (!src || !dst)
        {
            return 1;
        }
        if ((st && st->kind != TY_BYTE) || (dt && dt->kind != TY_BYTE) || src->kind == IRX_DESC ||
            dst->kind == IRX_DESC)
        {
            refuse(lw, e,
                   "a store of a whole array that is not BYTES, or of a BYTES "
                   "parameter");
            return 1;
        }
        x = new_expr(lw, IRX_TEXT_MOVE, 1);
        x->a = src;
        x->b = dst;
        emit(lw, IRS_EVAL, n)->e = x;
        return 1;
    }
    return 0;
}

/* A store of a whole array into another (text into BYTES). Returns 1 when the statement was lowered (also when refused). */
static int whole_array_text_move(lowerer *lw, const fe_node *n, const fe_node *e)
{
    ir_expr *x;
    if (e && e->kind == N_STORE && e->nkids == 2 && is_array_node(e->kids[0]) &&
        is_array_node(e->kids[1]) && e->kids[1]->kind == N_NAME)
    {
        /* text into BYTES: 'abc' =: s, s =: t (CP 1.4, 7.3) */
        ir_expr *src = array_argument(lw, e->kids[0]);
        ir_expr *dst = array_argument(lw, e->kids[1]);
        const fe_type *st =
            e->kids[0]->kind == N_STRING ? NULL : array_element(e->kids[0]->sym->type);
        const fe_type *dt = array_element(e->kids[1]->sym->type);
        int wide100 = 0;
        if (!src || !dst)
        {
            return 1;
        }
        {
            /* a whole array of halfwords or words into another of the same element
                 * size is the same move with H SMOVE / W SMOVE on the ND-500 layout
                 * ("a =: b" - BUGS.md T7, tests/oracle/be WM01) */
            scalar ss;
            scalar ds;
            int wide = lw->res->opt.data_layout != 100 && st && dt && st->kind != TY_BYTE &&
                       dt->kind != TY_BYTE && scalar_of(lw, st, &ss) && scalar_of(lw, dt, &ds) &&
                       ss.size == ds.size && (ds.size == 2 || ds.size == 4) && !ss.is_bool &&
                       !ds.is_bool;
            /* ND-100: a whole INTEGER array into another is the call of 5MOVE with the
                 * pair (2, 1) in A,D in place of (1, 1) (probes TM3, TM18, TM19) */
            wide100 = lw->res->opt.data_layout == 100 && st && dt && st->kind != TY_BYTE &&
                      dt->kind != TY_BYTE && scalar_of(lw, st, &ss) && scalar_of(lw, dt, &ds) &&
                      ss.size == 2 && ds.size == 2 && !ss.is_bool && !ds.is_bool;
            /* a BYTES parameter as the source or the target: the ND-100 passes its three
                 * words on like an argument (LDF ,B d ; STF ,X k; probe TM2); not built
                 * for the ND-500 */
            if ((!wide && !wide100 &&
                 ((st && st->kind != TY_BYTE) || !dt || dt->kind != TY_BYTE)) ||
                ((src->kind == IRX_DESC || dst->kind == IRX_DESC) &&
                 lw->res->opt.data_layout != 100))
            {
                refuse(lw, e,
                       "a store of a whole array that is not BYTES, or of a BYTES "
                       "parameter");
                return 1;
            }
        }
        x = new_expr(lw, IRX_TEXT_MOVE, wide100 ? 2 : 1);
        x->a = src;
        x->b = dst;
        emit(lw, IRS_EVAL, n)->e = x;
        return 1;
    }
    return 0;
}

/* The ND-100 store of a value into a whole BYTES: the value is worked out ONCE into a
 * word of the frame of its own (see fill_whole_array). Returns 0 when refused. */
static int fill_value_once_100(lowerer *lw, const fe_node *e, ir_expr **vp)
{
    ir_expr *v = *vp;
    ir_stmt **from = lw->tail;
    if (v->size == 4)
    {
        /* a 32-bit value gives its low word (probes XB06, XB17: LDD ; COPY SD
                     * DA ; STA ,B -172, then the loop with LDA ,B -172 in it). One that is
                     * worked out is first stored into a pair of the frame of its own, and
                     * the word of the low half is the next one (probe XB21: STD ,B -172 ;
                     * COPY SD DA ; STA ,B -170) */
        ir_expr *low;
        if (v->kind != IRX_VAR && v->kind != IRX_LOCAL)
        {
            ir_stmt **from4 = lw->tail;
            v = once(lw, v, 4, e);
            if (v && *from4 && (*from4)->kind == IRS_EVAL && (*from4)->e &&
                (*from4)->e->kind == IRX_STORE && (*from4)->e->b == v)
            {
                note_hidden(lw, IRH_FILL_VALUE, (uint32_t)v->value, 4, *from4);
            }
            if (!v)
            {
                return 0;
            }
        }
        low = new_expr(lw, IRX_NARROW, 2);
        low->a = v;
        v = low;
    }
    if (v->size != 2)
    {
        refuse(lw, e,
               "a value that is not 16 or 32 bits stored into a whole BYTES "
               "for the ND-100");
        return 0;
    }
    from = lw->tail; /* the statement of the 16-bit word, not that of the pair */
    v = once(lw, v, 2, e);
    if (v && *from && (*from)->kind == IRS_EVAL && (*from)->e && (*from)->e->kind == IRX_STORE &&
        (*from)->e->b == v)
    {
        note_hidden(lw, IRH_FILL_VALUE, (uint32_t)v->value, 2, *from);
    }
    if (!v)
    {
        return 0;
    }
    *vp = v;
    return 1;
}

/* A single value into a whole array (every element gets the low byte or the value). */
static int fill_whole_array(lowerer *lw, const fe_node *n, const fe_node *e)
{
    ir_expr *x;
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[0] && !is_array_node(e->kids[0]) &&
        !is_sub_array(e->kids[0]) && is_array_node(e->kids[1]) && e->kids[1]->kind == N_NAME)
    {
        /* a single value into a whole BYTES data-element: every element gets the
             * low byte of the value (probe BE33: "buf(7) =: two" leaves 'hh' in
             * two(0:1); BYn := value, W2 CLR, BYn SFILL descriptor). Measured for BYTES
             * of the module and of the frame; a BYTES parameter and arrays of other
             * elements are not measured. */
        const fe_type *dt = array_element(e->kids[1]->sym->type);
        ir_expr *v;
        ir_expr *dst;
        scalar fsc;
        /* an array of halfwords or words takes one value too on the ND-500 layout
             * ("7 =: a": W3 := 7B; W3 SFILL descriptor - BUGS.md T7, tests/oracle/be
             * WM01; the back end's val_fill_wide) */
        if (!dt || array_dims(e->kids[1]->sym->type) != 1 ||
            (dt->kind != TY_BYTE && (lw->res->opt.data_layout == 100 || !scalar_of(lw, dt, &fsc) ||
                                     fsc.is_bool || (fsc.size != 2 && fsc.size != 4))))
        {
            refuse(lw, e,
                   "a store of a single value into a whole array that is not "
                   "BYTES");
            return 1;
        }
        v = lower_expr(lw, e->kids[0]);
        dst = array_argument(lw, e->kids[1]);
        if (!v || !dst)
        {
            return 1;
        }
        if (v->is_bool || dst->kind != IRX_ADDR_ARR)
        {
            refuse(lw, e,
                   "a store of a BOOLEAN into BYTES, or of a value into a "
                   "BYTES parameter");
            return 1;
        }
        /* THE ND-100: the store is a LOOP over the elements that reads the value in
             * every round, so a value that is more than a constant or a data-element is
             * worked out ONCE into a word of the frame of its own, which is never used
             * for anything else afterwards. Measured on PLANC-100 F: "buf(i) =: one" is
             * COPY SA DX ; LDT * ; LBYT ; STA ,B -172 and then the loop with LDA ,B -172
             * in it; the next such statement takes -171, the third -170, while the
             * loop's own counter takes the word behind and gives it back
             * (tests/oracle100 FI1, listing 513-531, 547-566, 604-622); "x =: one" and
             * "72 =: one" keep no word: LDA I x and SAA 110 stand in the loop (647, 713).
             * The word is one the front end makes, in the order of the text, like the
             * limit of a FOR (ir.h, ir_hidden). The ND-500 has one instruction for the
             * whole store (SFILL) and nothing changes there. A 32-bit value into BYTES
             * was not measured on the ND-100 and is refused. */
        if (lw->res->opt.data_layout == 100 && v->kind != IRX_CONST)
        {
            if (!fill_value_once_100(lw, e, &v))
            {
                return 1;
            }
        }
        if (v->kind == IRX_CONST)
        {
            v->size = 4;
        }
        x = new_expr(lw, IRX_FILL, 1);
        x->a = v;
        x->b = dst;
        emit(lw, IRS_EVAL, n)->e = x;
        return 1;
    }
    return 0;
}

/* A constant into a part of an array of halfwords or words of the module, "9 =: a(2:3)":
 * every element of the part gets the value. The ND-500 back end builds the part's descriptor
 * and fills it (W4 := value; W4 SFILL descriptor; tests/oracle/exp QE31 line 7). A part of
 * BYTES, a value that is no constant, an array that is not of the module and the ND-100
 * are not measured and refused by name; the host back end refuses it too. Returns 1 when
 * the statement was lowered (also when refused). */
static int fill_part_array(lowerer *lw, const fe_node *n, const fe_node *e)
{
    const fe_node *dn;
    const fe_type *dt;
    scalar fsc;
    ir_expr *v;
    ir_expr *dst;
    ir_expr *x;

    if (!(e && e->kind == N_STORE && e->nkids == 2 && e->kids[0] && e->kids[1] &&
          !is_array_node(e->kids[0]) && !is_sub_array(e->kids[0]) && is_sub_array(e->kids[1]) &&
          !is_bytes_row(e->kids[1])))
    {
        return 0;
    }
    dn = e->kids[1]->kids[0];
    if (!dn || dn->kind != N_NAME || !is_array_node(dn))
    {
        return 0;
    }
    dt = array_element(dn->sym->type);
    if (lw->res->opt.data_layout == 100 || !dt || dt->kind == TY_BYTE ||
        array_dims(dn->sym->type) != 1 || !scalar_of(lw, dt, &fsc) || fsc.is_bool ||
        (fsc.size != 2 && fsc.size != 4))
    {
        refuse(lw, e, "a store of a single value into a part of an array (not measured)");
        return 1;
    }
    v = lower_expr(lw, e->kids[0]);
    dst = sub_array_argument(lw, e->kids[1]);
    if (!v || !dst)
    {
        return 1;
    }
    if (v->kind != IRX_CONST || dst->kind != IRX_SUB_ARR || dst->a->kind != IRX_VAR)
    {
        refuse(lw, e,
               "a store of a single value that is no constant, or into a part of an array "
               "that is not of the module (not measured)");
        return 1;
    }
    v->size = 4;
    x = new_expr(lw, IRX_FILL, 1);
    x->a = v;
    x->b = dst;
    emit(lw, IRS_EVAL, n)->e = x;
    return 1;
}

/*
 * AN EXPRESSION STATEMENT THAT IS ONE OPERAND MAKES NO CODE
 *
 * Rule: a statement that is only a data element (q), an element of an array whose
 *   indexes are names of data elements or constants (a(r)), or ADDR of one of those
 *   (ADDR(q), ADDR(a(r))), makes no code at all on the ND-500.
 * Evidence: PLANC-500 G, probes K4P257 and QV04 (tests/bytes/golden): "ADDR(q)",
 *   "q", "ADDR(a(r))" and "a(r)" leave no instruction between the stores around them;
 *   "q + r" is worked out (W1 := q, W1 + r). G warns EXPRESSION DOES NOT STORE A
 *   VALUE for "q" and "a(r)", not for ADDR.
 * Not measured, so not covered: a component of a record, an index that is itself an
 *   expression or a call.
 * Returns 1 when the node is such an operand.
 */
static int is_plain_index(const fe_node *x)
{
    if (!x)
    {
        return 0;
    }
    if (x->kind == N_INT)
    {
        return 1;
    }
    return x->kind == N_NAME && x->sym && x->sym->kind == SY_VAR;
}

static int operand_only_statement(const fe_node *e)
{
    uint32_t i;

    if (!e)
    {
        return 0;
    }
    if (e->kind == N_CALL && e->sym && e->sym->std && strcmp(e->sym->key, "ADDR") == 0 &&
        e->nkids == 1)
    {
        e = e->kids[0];
        if (!e)
        {
            return 0;
        }
    }
    if (e->kind == N_NAME)
    {
        return e->sym && e->sym->kind == SY_VAR;
    }
    if (e->kind == N_INDEX && e->nkids >= 2 && e->kids[0] && e->kids[0]->kind == N_NAME &&
        e->kids[0]->sym && e->kids[0]->sym->kind == SY_VAR)
    {
        for (i = 1; i < e->nkids; i++)
        {
            if (!is_plain_index(e->kids[i]))
            {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

/* 1 if n is "IND(p)(argument)": a call through a routine pointer with one parameter. */
static int ptr_call_one_arg(const fe_node *n)
{
    return n && n->kind == N_CALL && !n->sym && n->nkids == 2 && n->kids[0] &&
           n->kids[0]->sym && n->kids[0]->sym->std && strcmp(n->kids[0]->sym->key, "IND") == 0;
}

/* A shallow copy of n with kid k replaced by r (the AST itself is not changed). */
static fe_node *node_with_kid(lowerer *lw, const fe_node *n, uint32_t k, fe_node *r)
{
    fe_node *c = fe_alloc(lw->res, sizeof *c);
    uint32_t i;
    *c = *n;
    c->kids = fe_alloc(lw->res, n->nkids * sizeof *c->kids);
    c->capkids = n->nkids;
    for (i = 0; i < n->nkids; i++)
    {
        c->kids[i] = i == k ? r : n->kids[i];
    }
    return c;
}

/* THE VALUE OF A CALL THROUGH A ROUTINE POINTER on the ND-100, as PLANC-100 F writes it
 * (BUGS.md nd100 D44; real-compiler-faults.md 1.21, copied).
 * RULE: in "IND(fp)(arg) =: place" and "IND(fp)(arg) op operand =: place" the statement is
 * worked out with the ARGUMENT in place of the call (constants folded as for any
 * statement), stored, and then the call is made as a statement with what A holds as its
 * one argument, its value thrown away.
 * WHY: tests/oracle100 NP2 (`IND(fp)(21) =: g`: SAA 25 ; STA I g ; LDX ,B -176 ; STA ,X
 * 6 ; LDX I fp ; JPL ,X 0 ; JPL I (5ERET, prints 21), NP4 (+ 1, prints 22), NP5 (`(h)`,
 * no load of h, A held it), NP7 and NQ8 (in a routine, the pointer a local and a
 * parameter), NV01 (`(h + 1)`), NV02 (`(3) * 5` is SAA 17), NV08 (into `ia(2)`), all
 * measured 2026-12-23. A call with two parameters (NV07), as an argument (NV05, NP6), in
 * OUTPUT (NV04) is right in F and is not this form; on the right of an operator (NV06)
 * and in an IF (NV03) F gives a diagnostic.
 * LIMIT: one value parameter of one word, an out-value of one word, the place one word
 * (a data-element, a local or a word element), so the store leaves the value in A.
 * Returns 1 when the statement was lowered or refused here, 0 when it is not this form. */
static int ptr_value_store100(lowerer *lw, const fe_node *n, const fe_node *e)
{
    const fe_node *v;
    const fe_node *pc;
    fe_node *nv;
    ir_expr *call;
    ir_expr *x;

    if (lw->res->opt.data_layout != 100 || !e || e->kind != N_STORE || e->nkids != 2)
    {
        return 0;
    }
    v = e->kids[0];
    if (ptr_call_one_arg(v))
    {
        pc = v;
        nv = pc->kids[1];
    }
    else if (v && v->kind == N_BINARY && v->nkids == 2 && ptr_call_one_arg(v->kids[0]))
    {
        pc = v->kids[0];
        nv = node_with_kid(lw, v, 0, pc->kids[1]);
    }
    else
    {
        return 0;
    }
    call = lower_expr(lw, pc);
    if (!call)
    {
        return 1;
    }
    if (call->kind != IRX_CALL || !call->b || call->a || call->nargs != 1 ||
        call->args[0].mode != IRA_VALUE || call->args[0].size != 2 || !call->callee ||
        call->callee->out_size != 2 || call->callee->standard || call->real)
    {
        return 0; /* not the measured form: the back end refuses it by name (D44) */
    }
    x = lower_expr(lw, node_with_kid(lw, e, 0, nv));
    if (!x)
    {
        return 1;
    }
    /* a stored 0 is STZ, which leaves A as it was: not measured */
    if (x->kind != IRX_STORE || x->size != 2 || !x->b || x->b->size != 2 || !x->a ||
        (x->a->kind == IRX_CONST && (int16_t)x->a->value == 0) ||
        !(x->b->kind == IRX_VAR || x->b->kind == IRX_LOCAL || x->b->kind == IRX_ELEM))
    {
        refuse(lw, e, "the value of a call through a routine pointer stored into this kind of "
                      "place (BUGS.md nd100 D44)");
        return 1;
    }
    emit(lw, IRS_EVAL, n)->e = x;
    call->arg_in_a = 1;
    emit(lw, IRS_EVAL, n)->e = call;
    return 1;
}

static void lower_expr_statement(lowerer *lw, const fe_node *n)
{
    const fe_node *e = n->nkids ? n->kids[0] : NULL;
    ir_expr *x;
    if (lw->res->opt.data_layout != 100 && operand_only_statement(e))
    {
        return; /* AN EXPRESSION STATEMENT THAT IS ONE OPERAND MAKES NO CODE */
    }
    set_io_first(lw, e);
    /* an INLINE invocation may be lowered in place of its call where it is the first thing
     * the statement works out (THE CODE OF AN INLINE INVOCATION) */
    lw->inl_allowed = first_inline_call(e);
    lw->inl_stmt = e;
    if (e == lw->inl_allowed && e && (!e->sym->type->out || e->sym->type->out->kind == TY_VOID))
    {
        (void)lower_inline_call(lw, e); /* the call alone, no value (IL01, IL03) */
        lw->inl_allowed = NULL;
        return;
    }
    if (std_call_statement(lw, e))
    {
        lw->inl_allowed = NULL;
        return;
    }
    if (ptr_value_store100(lw, n, e))
    {
        return;
    }
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[1] && e->kids[1]->kind == N_NAME &&
        e->kids[1]->sym && e->kids[1]->sym->type && e->kids[1]->sym->type->kind == TY_POINTER &&
        e->kids[1]->sym->type->base && e->kids[1]->sym->type->base->kind == TY_ARRAY)
    {
        lower_desc_store(lw, e);
        return;
    }
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[0] && e->kids[1] && e->kids[1]->type &&
        e->kids[1]->type->kind == TY_RECORD)
    {
        lower_record_store(lw, e);
        return;
    }
    if (e && e->kind == N_STORE && e->nkids == 2 && e->kids[1] && e->kids[1]->kind == N_NAME &&
        set_type_of(e->kids[1]))
    {
        lower_set_store(lw, e);
        return;
    }
    if (plane_move(lw, n, e))
    {
        return;
    }
    if (sub_array_text_move(lw, n, e))
    {
        return;
    }
    if (bytes_field_text_move(lw, n, e))
    {
        return;
    }
    if (whole_array_text_move(lw, n, e))
    {
        return;
    }
    if (fill_whole_array(lw, n, e))
    {
        return;
    }
    if (fill_part_array(lw, n, e))
    {
        return;
    }
    x = lower_expr(lw, e);
    emit(lw, IRS_EVAL, n)->e = x;
    return;
}

static void lower_if_statement(lowerer *lw, const fe_node *n)
{
    /* kids: condition, block { condition, block } [ block ] (S-010) */
    int end = new_label(lw);
    uint32_t i = 0;
    while (i + 1 < n->nkids && n->kids[i]->kind != N_BLOCK)
    {
        int next = new_label(lw);
        ir_expr *c = lower_condition(lw, n->kids[i]);
        ir_stmt *s = emit(lw, IRS_JUMP_UNLESS, n->kids[i]);
        s->label = next;
        s->e = c;
        lower_block(lw, n->kids[i + 1]);
        /* The jump to the end of the whole IF stands only at the end of a group
             * that is FOLLOWED by ELSIF or ELSE; the last group runs into ENDIF, which
             * makes no code. Both real compilers do that: PLANC-500 G (CP 6.1, probe
             * GEN15 lines 6-8: no GO after "2 =: b"; lines 9-13: "GO 11B" in front of
             * ELSE) and PLANC-100 F (tests/oracle100 BE04, listing 462-465: "IF p = 0
             * THEN RETURN ENDIF" is LDA ; JAF ; JPL with no JMP; N100E 561-567: with an
             * ELSE the JMP is there even behind a RETURN). The jump of the last group
             * is therefore not made (BUGS.md nd100 D7). */
        if (i + 2 < n->nkids)
        {
            ir_stmt *j = emit_at_end(lw, IRS_JUMP, n, n->kids[i + 1]);
            j->label = end;
        }
        {
            ir_stmt *l = emit_at_end(lw, IRS_LABEL, n, n->kids[i + 1]);
            l->label = next;
            /* the last group of an IF without ELSE: the code in front of this label
                 * also reaches the label that follows (ir.h, IRS_LABEL slot 1) */
            if (i + 2 >= n->nkids)
            {
                l->slot = 1;
            }
        }
        i += 2;
    }
    if (i < n->nkids)
    {
        lower_block(lw, n->kids[i]);
    }
    emit_at_end(lw, IRS_LABEL, n, n)->label = end;
    return;
}

/*
 * RETURN BEFORE THE END OF AN INLINE BODY (ND-500; plan-cross-compilers.md row 33, BUGS.md B40)
 *
 * Rule: every RETURN of an INLINE body that is not its last statement - in an IF, in an ELSE,
 *   in a FOR over a range, one or more of them - works its value out into W1 and jumps to
 *   the end of the inline code: the instruction behind the GO 2B of the RETURN that ends the
 *   body, where the statement that invoked the routine goes on with the value in W1. A
 *   RETURN without a value (no out-value) is the jump alone, to the instruction behind the
 *   body. Nothing is stored into the out-value word. The code around it is the code of the
 *   statements as anywhere else: the jump over an ELSE behind the THEN part that ended in
 *   the RETURN is still written (IL17 "GO 22B; GO 10B").
 * Evidence: PLANC-500 G, tests/oracle/be (octal, from B): IL14 call 1 "W1 := 11B; GO 6B;
 *   W1 + 1B; GO 2B; W1 =: B.34B", call 2 "W1 := 11B; GO 10B; W2 + 1B; W1 := W2; GO 2B";
 *   IL16 two early RETURNs "W1 := 11B; GO 17B ... W1 := 2B; GO 6B; W1 := B.40B; GO 2B"; IL17
 *   in a THEN with ELSE, of an expression "W2 - 5B; W1 := W2; GO 20B; GO 6B"; IL18 in a FOR
 *   "W1 := B.44B; W1 - 1B; GO 12B; W LOOPI ...; W1 := 0B; GO 2B"; IL19 no out-value "IF <= GO
 *   4B; GO 42B" to behind the OUTPUT; IL20 the value used in an expression "GO 6B; W1 := B.24B;
 *   GO 2B; W1 + 1B".
 * Limit: the ND-100 refuses it (inl_body_refusal; PLANC-100 F not measured), the host too
 *   (ir_unit.inline_return). A RETURN inside a FOR over a list (a local subroutine) is refused,
 *   as is a body with an out-value whose last statement is not a RETURN with a value (not
 *   measured).
 */
static void lower_inline_early_return(lowerer *lw, const fe_node *n)
{
    ir_expr *v = NULL;
    ir_stmt *s;
    if (lw->sub_depth)
    {
        refuse(lw, n, "RETURN in an INLINE body inside a FOR over a list (not measured)");
        return;
    }
    if (n->nkids)
    {
        if (!lw->inl->result)
        {
            refuse(lw, n, "a value before RETURN in an INLINE routine without out-value");
            return;
        }
        v = lower_expr(lw, n->kids[0]);
        if (!v)
        {
            return;
        }
        v = fit(lw, v, lw->inl->result->size);
    }
    else if (lw->inl->result)
    {
        refuse(lw, n, "RETURN without a value in an INLINE routine with an out-value");
        return;
    }
    if (lw->inl->end_label < 0)
    {
        lw->inl->end_label = new_label(lw);
    }
    s = emit(lw, IRS_INLINE_RETURN, n);
    s->e = v;
    s->label = lw->inl->end_label;
    lw->unit->inline_return = 1; /* the host back end refuses it (ir.h) */
}

/* Refused in RETURN, ERRETURN and ON below, each because it was not measured
     * (backend-2026-10-11.md section 5; CP 13): RETURN inside the body of a FOR over a
     * list or inside ON ... ENDON (both are local subroutines: a return address would
     * be left behind); ERRETURN in the main program, in a routine inside a routine or
     * in a FOR-list body; ON with more than one condition, or with RANGEERROR,
     * POINTERERROR, STACKERROR (the manual says the last two are not implemented by
     * ND, RM 6.8); ON inside a routine inside a routine, inside a FOR-list body or
     * inside another ON. */
static void lower_return_statement(lowerer *lw, const fe_node *n)
{
    ir_stmt *s;
    ir_expr *v = NULL;
    rinfo *ri = lw->cx->info;
    if (lw->inl && lw->cx == lw->inl->cx)
    {
        /* the RETURN that ends an INLINE body (lower_inline_call allows it as the last
         * statement only): the value goes to the slot of the invocation, and the code runs
         * on behind the body (G: "GO 2B", F: "JMP * 1", a jump to the next instruction) */
        if (n != lw->inl->last_ret)
        {
            lower_inline_early_return(lw, n);
            return;
        }
        if (n->nkids)
        {
            v = lower_expr(lw, n->kids[0]);
            if (v && lw->inl->result && lw->res->opt.data_layout != 100)
            {
                /* ND-500: the value stays in W1, GO to the end of the body, nothing is
                 * stored (THE WORDS OF AN INLINE INVOCATION) */
                lw->inl->value = fit(lw, v, lw->inl->result->size);
            }
            else if (v && lw->inl->result)
            {
                emit_store(lw, fit(lw, v, lw->inl->result->size), lw->inl->result, n);
            }
        }
        return;
    }
    if (lw->routine->is_main && !lw->in_nested && n->nkids)
    {
        refuse(lw, n, "a value before RETURN in the main program");
        return;
    }
    /* RETURN in a handler is measured on PLANC-100 F only (probes HR1, HR3: "55 RETURN" is
         * SAA 67 ; JPL I (5LEAV, the end of the handler is written behind it) */
    /* RETURN with no value in the body of a FOR over a list in a routine inside a routine
     * is measured on PLANC-100 F only (probe EXE: LDX ,B -171 ; JMP ,X 1, the inner
     * routine's own end, straight out of the body) */
    if ((lw->sub_depth &&
         !(lw->in_nested && !lw->in_handler && !n->nkids && lw->res->opt.data_layout == 100)) ||
        (lw->in_handler && lw->res->opt.data_layout != 100))
    {
        refuse(lw, n, "RETURN inside FOR over a list or inside ON ... ENDON");
        return;
    }
    if (n->nkids)
    {
        if (!ri->sig.out_size)
        {
            refuse(lw, n, "a value before RETURN in a routine without out-value");
            return;
        }
        if (ri->sig.out_rec) /* a record: W1 := its address (CP 3.5 line 25) */
        {
            v = record_argument(lw, n->kids[0]);
        }
        else
        {
            /* an INLINE invocation that is the first thing the value works out (be/IL05) */
            lw->inl_allowed = first_inline_call(n->kids[0]);
            v = lower_expr(lw, n->kids[0]);
            lw->inl_allowed = NULL;
            if (v && ri->sig.out_real)
            {
                v = coerce_real_const(lw, n->kids[0], v, ri->sig.out_real, 2);
            }
            v = fit(lw, v, ri->sig.out_size);
        }
    }
    if (lw->in_nested)
    {
        /* CLRK and a jump through the saved return address (CP 2.4) */
        s = emit(lw, IRS_SUB_RETURN, n);
        s->slot = ri->ir->sub_slot;
        s->label = 1;
    }
    else
    {
        s = emit(lw, IRS_RETURN, n);
    }
    s->e = v;
    return;
}

static void lower_on_statement(lowerer *lw, const fe_node *n)
{
    /* ON condition DO statements ENDON (S-043; CP 6.7). The handler is a local
         * subroutine: a jump around it, ENTD, the return address into its own slot of
         * the frame, the error value from W1 into the ERRCODE slot, the statements,
         * CLRK and back. From here to the end of the routine a ROUTINEERROR handler is
         * called after every call that came back through the error exit, and an
         * ASSERTFALSE handler by every ASSERT that does not hold. An OVERFLOW handler is
         * compiled and never called: no trap is enabled in a program linked the usual
         * way (docs/measurements/nd500-traps-2026-10-11.md). */
    int past = new_label(lw);
    int sub = new_label(lw);
    int saved_exit = lw->loop_exit;
    int saved_error = lw->on_error;
    uint32_t cond = n->flags & (NF_ON_ROUTINEERROR | NF_ON_ASSERTFALSE | NF_ON_OVERFLOW);
    uint32_t slot;
    const uint32_t on_word = fe_layout(lw->res->opt.data_layout)->frame_addr;
    ir_stmt *s;

    if (n->ivalue != 1 || !cond)
    {
        refuse(lw, n, "ON with this condition or with more than one condition");
        return;
    }
    /* ND-100: ON ... ENDON in the body of a FOR over a list is built (PLANC-100 F EYH, EYL:
     * the handler's word the next free one behind the body's word, -167 behind -170; the
     * handler stays in force behind the ENDFOR, EYL 540 "JPL * -24" to it). On the
     * ND-500 it was not measured.
     * ND-500: ON ROUTINEERROR in a routine one level inside a routine is built (probe
     * exp/QO05 on PLANC-500 G, routine "caller": the handler's word the next free one behind
     * the inner routine's return word, B.34B behind B.30B; ERRCODE the frame's B.14B; a
     * failed call in the handler goes out through the inner routine's return word, IF -K
     * GO; JUMPG B.30B). Deeper, and the other conditions there, stay refused. */
    if ((lw->in_nested &&
         !(lw->in_nested == 1 && cond == NF_ON_ROUTINEERROR &&
           lw->res->opt.data_layout != 100)) ||
        (lw->sub_depth && lw->res->opt.data_layout != 100) || lw->in_handler)
    {
        refuse(lw, n,
               "ON ... ENDON inside a routine that is inside a routine, inside "
               "FOR over a list or inside another ON ... ENDON");
        return;
    }
    if (lw->routine->stack && !lw->routine->is_main)
    {
        /* not measured: what stands after a call there (probe BE28 has no handler) */
        refuse(lw, n,
               "ON ... ENDON in a routine with INISTACK that is not the main "
               "program");
        return;
    }
    /* THE HANDLER'S WORD AND ERRCODE HAVE THE SIZE OF THE MACHINE: the word for the
         * return address is an address, ERRCODE an INTEGER of the head of the frame - 4
         * bytes each on the ND-500 (as before), ONE word of 2 bytes each on the ND-100
         * (the address column of the table in layout.inc). Measured on PLANC-100 F:
         * "STX ,B -167" beside the locals at -172 .. -170 and a count word of 4, ERRCODE
         * is "LDA ,B -173" (tests/oracle100 HN1, listing 505-512; HN4 "waits": two
         * handlers at -171 and -170). The ON ASSERTFALSE and ON OVERFLOW handlers of
         * the ND-100 have the same entry (probes AS1, OV1: COPY SL DX ; STX ; STA ,B -173). */
    slot = frame_alloc(lw, on_word, on_word);
    emit_jump(lw, past, n);
    s = emit(lw, IRS_SUB_ENTRY, n);
    s->label = sub;
    s->slot = slot;
    /* ir.h: ir_stmt.handler. 2 for ON OVERFLOW on the ND-100 only: the ND-500 back end
         * reads no handler kind from the entry. */
    s->handler = cond == NF_ON_ASSERTFALSE
                     ? 1
                     : (cond == NF_ON_OVERFLOW && lw->res->opt.data_layout == 100 ? 2 : 0);
    note_hidden(lw, IRH_HANDLER, slot, on_word, s);
    s->e = new_local(lw, frame_errcode(lw), (int)on_word);
    /* Inside a handler the handler in force is the one that was in force in front of
         * its ON: none in the first handler of a routine (calls there are followed by
         * IF K RET, probe BE13 line 55), the EARLIER ROUTINEERROR handler in a later one
         * (BE13 line 66, the second handler of "mid4": CALL p; IF -K GO over; CALL the
         * first handler). RM 7549: a condition is caught only by code after the
         * ON - ENDON group, and of several handlers the nearest one before the place
         * where it happens runs - the body of the
         * second group follows the first group. Until round eight no handler was in
         * force in any handler body: with a call that fails inside a second handler our
         * program left the routine where the real one runs the first handler and goes
         * on. PLANC-100 F does the same (measured: tests/oracle100 HN2 - the call in
         * the first handler of "first" is followed by JPL I (5ERET, listing 514-515;
         * the call in the second handler of "second" by JPL to the first handler,
         * 563-564, and the probe prints 20212: both handlers ran). */
    lw->loop_exit = -1;
    lw->in_handler++;
    if (n->nkids)
    {
        lower_block(lw, n->kids[0]);
    }
    lw->in_handler--;
    lw->loop_exit = saved_exit;
    lw->on_error = saved_error;
    s = emit_at_end(lw, IRS_SUB_RETURN, n, n->nkids ? n->kids[0] : NULL);
    s->slot = slot;
    s->label = 1;
    emit_at_end(lw, IRS_SUB_END, n, n->nkids ? n->kids[0] : NULL);
    emit_at_end(lw, IRS_LABEL, n, n->nkids ? n->kids[0] : NULL)->label = past;
    if (cond == NF_ON_ROUTINEERROR)
    {
        lw->on_error = sub + 1;
    }
    else if (cond == NF_ON_ASSERTFALSE)
    {
        lw->on_assert = sub + 1;
    }
    return;
}

static void lower_using_statement(lowerer *lw, const fe_node *n)
{
    /* USING ... ENDUSING (S-062..S-065; probes USE01, USE06). The parser has made it
         * what the real compiler makes of it: for every item a hidden pointer in the
         * frame - taken here, in the order the USINGs stand in the routine, after the
         * declared data-elements, each with a place of its own (probe USE06: B.44B,
         * B.50B, B.54B) - and one store of the record's address into it; then the
         * statements, in which a component is pointer.component. */
    uint32_t i;
    for (i = 0; i < n->nkids; i++)
    {
        if (n->kids[i]->kind == N_BLOCK)
        {
            lower_block(lw, n->kids[i]);
        }
        else
        {
            /* The store of the record's address into the hidden pointer is marked
                 * for the ND-500 back end (ir.h, ir_expr.shape 2 on IRX_STORE):
                 * PLANC-500 G brings the address into a register and stores that, also
                 * when it is a data-element - W2 := B.24B:S; W2 =: B.44B:S for "USING r"
                 * with r a record parameter (probe USE06 line 13) - so that the pointer
                 * is in a register for the components that follow. Not for the ND-100. */
            ir_stmt **from = lw->tail;
            ir_stmt *st;
            ir_stmt *last = NULL;
            lower_statement(lw, n->kids[i]);
            for (st = *from; st; st = st->next)
            {
                if (st->kind == IRS_EVAL && st->e && st->e->kind == IRX_STORE && st->e->b &&
                    st->e->b->kind == IRX_LOCAL)
                {
                    last = st;
                }
            }
            if (last && lw->res->opt.data_layout != 100)
            {
                last->e->shape = 2;
            }
        }
    }
    return;
}

static void lower_do_statement(lowerer *lw, const fe_node *n)
{
    /* DO statements ENDDO runs again and again; a WHILE inside leaves it (S-021,
         * S-036); the EXITWHILE group runs on that way out (S-038) */
    int top = new_label(lw);
    int out = new_label(lw);
    int saved = lw->loop_exit;
    emit_label(lw, top, n);
    lw->loop_exit = out;
    if (n->nkids)
    {
        lower_block(lw, n->kids[0]);
    }
    lw->loop_exit = saved;
    emit_at_end(lw, IRS_JUMP, n, n->nkids ? n->kids[0] : NULL)->label = top;
    emit_at_end(lw, IRS_LABEL, n, n->nkids ? n->kids[0] : NULL)->label = out;
    if (n->nkids > 1)
    {
        lower_block(lw, n->kids[1]);
    }
    return;
}

static void lower_labelled_statement(lowerer *lw, const fe_node *n)
{
    /* label : statement (S-005). A label emits nothing but a place to jump to. */
    label_entry *l;
    if (!n->sym)
    {
        /* a label placed a second time: the parser gave IDENTIFIER ALREADY SPECIFIED/DECLARED
         * (parse_label_statement), so there is nothing to lower */
        lw->failed = 1;
        return;
    }
    l = label_of(lw, n->sym);
    if (l->depth >= 0)
    {
        refuse(lw, n, "a label that stands at two statements");
        return;
    }
    l->depth = lw->sub_depth;
    {
        ir_stmt *ls = emit(lw, IRS_LABEL, n);
        ls->label = l->label;
        ls->source_label = 1; /* ir.h: a label of the source */
    }
    if (n->nkids)
    {
        lower_statement(lw, n->kids[0]);
    }
    return;
}

static void lower_go_statement(lowerer *lw, const fe_node *n)
{
    label_entry *l;
    if (!n->sym)
    {
        lw->failed = 1;
        return;
    }
    if (lw->sub_depth || lw->in_nested)
    {
        /* a jump out of a routine inside a routine or out of the body of a FOR over
             * a list leaves a return address behind: not measured */
        refuse(lw, n,
               "GO inside a routine that is inside a routine, or inside FOR over "
               "a list");
        return;
    }
    l = label_of(lw, n->sym);
    emit_jump(lw, l->label, n);
    return;
}

static void lower_nested_routine(lowerer *lw, const fe_node *n)
{
    /* a routine declared inside a routine (CP 2.4) */
    rinfo *ri = rinfo_of(lw, n->sym);
    if (!n->nkids)
    {
        refuse(lw, n, "a predeclaration of a routine inside a routine");
    }
    else if (ri)
    {
        lower_routine(lw, ri);
    }
    return;
}

static void lower_while_statement(lowerer *lw, const fe_node *n)
{
    ir_stmt *s;
    ir_expr *c;
    if (lw->loop_exit < 0)
    {
        refuse(lw, n, "WHILE outside a loop");
        return;
    }
    c = lower_condition(lw, n->nkids ? n->kids[0] : NULL);
    s = emit(lw, IRS_JUMP_UNLESS, n);
    s->label = lw->loop_exit;
    s->e = c;
}

static void lower_erreturn_statement(lowerer *lw, const fe_node *n)
{
    ir_stmt *s;
    ir_expr *v;
    /* ND-100: ERRETURN in a routine one level inside a routine is built (probe EZ4,
     * tests/oracle100: the value into A, then JMP I through the inner routine's return
     * word, which comes back at the caller's JPL I (5ERET). Two levels deep the same (EYK:
     * the innermost routine's JMP I ,B -167 comes back at the middle one's word behind the
     * call, JMP I ,B -171, and that at the outer routine's JPL I (5ERET). Deeper and on the
     * ND-500 it was not measured.
     * ND-500: one level inside a routine is built (probes exp/QM15 and QO05 on PLANC-500 G:
     * W1 := 5B; SETK; JUMPG B.24B - back through the inner routine's own return address
     * with K set, slot below); in the main program after INISTACK too (probe exp/QF20:
     * W1 := 5B; R := B.0B; R := R.10B; TOS := R.0B; RETK). Deeper, in a main program
     * without INISTACK, and in a FOR-list body stay refused: not measured. */
    int nd500 = lw->res->opt.data_layout != 100;
    if ((lw->in_nested &&
         !(lw->in_nested <= 3 && !nd500) && !(lw->in_nested == 1 && nd500)) ||
        lw->sub_depth ||
        (lw->routine->is_main && !(nd500 && !lw->in_nested && lw->routine->stack)))
    {
        refuse(lw, n,
               "ERRETURN in the main program, in a routine inside a routine or "
               "inside FOR over a list");
        return;
    }
    v = fit(lw, lower_expr(lw, n->nkids ? n->kids[0] : NULL), 4);
    s = emit(lw, IRS_ERRETURN, n);
    s->e = v;
    if (lw->in_nested)
    {
        /* the frame slot of the inner routine's return address (IRS_ERRETURN, ir.h) */
        s->slot = lw->cx->info->ir->sub_slot;
    }
}

/* ASSERT condition: the condition as in IF, jumping over the call of the
 * handler or of the library's #FATA when it holds (S-041; CP 6.6) */
static void lower_assert_statement(lowerer *lw, const fe_node *n)
{
    int ok = new_label(lw);
    ir_expr *c = lower_condition(lw, n->nkids ? n->kids[0] : NULL);
    ir_stmt *s = emit(lw, IRS_JUMP_IF, n);
    s->e = c;
    s->label = ok;
    emit(lw, IRS_FATAL, n)->handler = lw->on_assert;
    emit_label(lw, ok, n);
}

/* The index lists of a statement read under $OPTION ARRAY-INDEX-CHECK ON (NF_INDEX_CHECK),
 * not those of the statements nested in it (they are lowered as statements themselves).
 * Returns how many there are; the first `cap` go into `out`. */
static uint32_t checked_indexes(const fe_node *n, const fe_node **out, uint32_t cap, uint32_t have)
{
    uint32_t k;
    if (!n || n->kind == N_BLOCK || n->kind == N_ROUTINE)
    {
        return have;
    }
    if (n->kind == N_INDEX && (n->flags & NF_INDEX_CHECK))
    {
        if (have < cap)
        {
            out[have] = n;
        }
        have++;
    }
    for (k = 0; k < n->nkids; k++)
    {
        have = checked_indexes(n->kids[k], out, cap, have);
    }
    return have;
}

/* Does the index list need a test: an index that is no constant, or a constant outside its
 * bounds? 0 when every index is a constant inside the bounds of its dimension (or the array
 * has no known bounds - then index_check_statement refuses it if a test is needed). */
static int needs_index_test(const fe_node *ix)
{
    const fe_sym *arr = ix->nkids > 0 && ix->kids[0] && ix->kids[0]->kind == N_NAME ? ix->kids[0]->sym : NULL;
    uint32_t k;
    for (k = 1; k < ix->nkids; k++)
    {
        int32_t v;
        if (!const_int(ix->kids[k], &v))
        {
            return 1;
        }
        if (!arr || k - 1 >= (uint32_t)arr->nbounds || v < arr->bound_lo[k - 1] ||
            v > arr->bound_hi[k - 1])
        {
            return 1;
        }
    }
    return 0;
}

/*
 * $OPTION ARRAY-INDEX-CHECK ON: THE TEST OF THE INDEXES COMES IN FRONT OF THE STATEMENT
 *
 * Rule: for an element whose index list needs a test (needs_index_test), the statement is
 *   preceded by, dimension by dimension in the order written:
 *     an index that is a data-element x with bounds lo:hi:
 *       W TEST x ; IF < GO T          (lo = 0)    or  W COMP2 x,lo ; IF < GO T
 *       W COMP2 x,hi ; IF <= GO ok    (the last test)  or  IF > GO T  (a later one fails)
 *     a constant outside its bounds:  GO T (written where its test would stand)
 *   then T: W1 LIND W1,1B,0B (IRS_INDEX_TRAP) and ok:. A constant inside its bounds gets no
 *   test, and the element itself is then reached as without the option.
 * Why: that is what PLANC-500 G writes (RM ND-60.117.5 p.262: "each access to an array
 *   element will be checked at either compile time or during execution"; UG p.150).
 * Evidence: G's listings of tests/oracle dcl K4P193 (a(2) of a(0:3): no test), K4P197
 *   (a(n) =: n: W TEST n; IF < GO 13B; W COMP2 n,3B; IF <= GO 6B; W1 LIND W1,1B,0B;
 *   W1 := n ...), K4P227 (a(5,n) of a(0:2,0:3): GO 23B to the LIND first), K4P228
 *   (a(n,5): W COMP2 n,2B; IF > GO 2B, straight into the LIND), pre OPT1 (9 =: a(n) of
 *   a(1:3): W COMP2 n,1B; IF < GO; ... W2 := n; 7 =: b(1): no test). All five objects are
 *   G's byte for byte.
 * Limit: only these forms are built, everything else is refused by name: one element with
 *   a test in the statement, the statement a store whose value or target is that element,
 *   the array a data-element of the module, the index a data-element INTEGER of the module
 *   or a constant, one index that is no constant, and at most one constant outside its
 *   bounds. Where G puts the test inside a longer expression is not measured.
 */
static int index_check_statement(lowerer *lw, const fe_node *n)
{
    const fe_node *ix[2];
    const fe_node *ix0;
    const fe_node *e;
    const fe_node *what = NULL;
    uint32_t count = checked_indexes(n, ix, 2, 0);
    uint32_t k;
    uint32_t i;
    int nvar = 0;
    int nbad = 0;
    int bad_first = 0;
    int trap;
    int ok;
    ir_expr *x = NULL;
    int32_t lo = 0;
    int32_t hi = 0;
    const fe_sym *arr;
    ir_expr *el;
    int needed = 0;

    for (i = 0; i < count && i < 2; i++)
    {
        if (needs_index_test(ix[i]))
        {
            needed++;
            what = ix[i];
        }
    }
    if (count > 2)
    {
        needed = 2; /* not counted further: more than one is refused anyway */
    }
    if (needed == 0)
    {
        return 1; /* every index a constant inside its bounds: no test (K4P193, OPT1) */
    }
    if (needed > 1)
    {
        refuse(lw, n, "$OPTION ARRAY-INDEX-CHECK: more than one element with a test in one "
                      "statement (not measured)");
        return 0;
    }
    ix0 = what;
    e = n->kind == N_EXPR && n->nkids ? n->kids[0] : NULL;
    if (!e || e->kind != N_STORE || e->nkids != 2 || (e->kids[0] != ix0 && e->kids[1] != ix0))
    {
        refuse(lw, ix0, "$OPTION ARRAY-INDEX-CHECK: the test of an element that is not the "
                        "whole value or target of a store (not measured)");
        return 0;
    }
    arr = ix0->kids[0] && ix0->kids[0]->kind == N_NAME ? ix0->kids[0]->sym : NULL;
    el = lower_place(lw, ix0);
    if (!arr || arr->kind != SY_VAR || arr->formal || arr->nbounds < 1 ||
        (uint32_t)arr->nbounds + 1 != ix0->nkids || !el || el->kind != IRX_ELEM || !el->a ||
        el->a->kind != IRX_VAR)
    {
        if (!lw->failed)
        {
            refuse(lw, ix0, "$OPTION ARRAY-INDEX-CHECK: the test of an element of an array "
                            "that is no data-element of the module with known bounds (not "
                            "measured)");
        }
        return 0;
    }
    for (k = 1; k < ix0->nkids; k++)
    {
        int32_t v;
        if (const_int(ix0->kids[k], &v))
        {
            if (v < arr->bound_lo[k - 1] || v > arr->bound_hi[k - 1])
            {
                nbad++;
                bad_first = nvar == 0;
            }
            continue;
        }
        x = lower_expr(lw, ix0->kids[k]);
        if (!x || x->kind != IRX_VAR || x->size != 4 || x->value != 0 || x->is_bool ||
            ix0->kids[k]->kind != N_NAME)
        {
            if (!lw->failed)
            {
                refuse(lw, ix0->kids[k], "$OPTION ARRAY-INDEX-CHECK: the test of an index that is "
                                         "no INTEGER data-element of the module or constant "
                                         "(not measured)");
            }
            return 0;
        }
        lo = arr->bound_lo[k - 1];
        hi = arr->bound_hi[k - 1];
        nvar++;
    }
    if (nvar != 1 || nbad > 1)
    {
        refuse(lw, ix0, "$OPTION ARRAY-INDEX-CHECK: an index list with no index or more than one "
                        "index that is no constant, or two constants outside their bounds (not "
                        "measured)");
        return 0;
    }
    trap = new_label(lw);
    ok = -1;
    if (nbad && bad_first)
    {
        emit_jump(lw, trap, n); /* K4P227 */
    }
    emit_jump_rel(lw, IRS_JUMP_IF, x, new_const(lw, lo), &(jump_rel){IRC_LT, 0, trap, n});
    if (nbad && !bad_first)
    {
        emit_jump_rel(lw, IRS_JUMP_IF, x, new_const(lw, hi), &(jump_rel){IRC_GT, 0, trap, n});
    }
    else
    {
        ok = new_label(lw);
        emit_jump_rel(lw, IRS_JUMP_IF, x, new_const(lw, hi), &(jump_rel){IRC_LE, 0, ok, n});
    }
    emit_label(lw, trap, n);
    emit(lw, IRS_INDEX_TRAP, n);
    if (ok >= 0)
    {
        emit_label(lw, ok, n);
    }
    return 1;
}

static void lower_statement(lowerer *lw, const fe_node *n)
{
    if (!n)
    {
        return;
    }
    if (!index_check_statement(lw, n))
    {
        return;
    }
    switch (n->kind)
    {
    case N_DIRECTIVE:
        lower_asm_statement(lw, n);
        return;
    case N_EXPR:
        lower_expr_statement(lw, n);
        return;
    case N_IF:
        lower_if_statement(lw, n);
        return;
    case N_DO:
        lower_do_statement(lw, n);
        return;
    case N_WHILE:
        lower_while_statement(lw, n);
        return;
    case N_FOR:
        lower_for(lw, n);
        return;
    case N_CASE:
        if (!n->nkids)
        {
            lw->failed = 1;
            return;
        }
        lower_case(lw, n);
        return;
    case N_LABELLED:
        lower_labelled_statement(lw, n);
        return;
    case N_GO:
        lower_go_statement(lw, n);
        return;
    case N_RETURN:
        lower_return_statement(lw, n);
        return;
    case N_ERRETURN:
        lower_erreturn_statement(lw, n);
        return;
    case N_ON:
        lower_on_statement(lw, n);
        return;
    case N_ASSERT:
        lower_assert_statement(lw, n);
        return;
    case N_DECL:
        lower_local(lw, n);
        return;
    case N_USING:
        lower_using_statement(lw, n);
        return;
    case N_TYPEDEF:
    case N_CONSTDEF:
        return;
    case N_ROUTINE:
        if (n->sym && n->sym->type && (n->sym->type->mods & MOD_INLINE))
        {
            /* collect_routines makes no entry for an INLINE routine: its body is lowered
             * at each invocation (lower_inline_call); declared inside a routine it is not
             * measured */
            refuse(lw, n, "an INLINE routine declared inside a routine (not measured)");
            return;
        }
        lower_nested_routine(lw, n);
        return;
    default:
        refuse(lw, n, "this statement");
        return;
    }
}

static void lower_block(lowerer *lw, const fe_node *block)
{
    uint32_t i;
    if (!block)
    {
        return;
    }
    for (i = 0; i < block->nkids; i++)
    {
        lower_statement(lw, block->kids[i]);
    }
}

/* One routine with its body. At module level it gets a statement list of its own; inside
 * another routine it becomes a local subroutine in that routine's list and frame. */
/*
 * WHERE A 32-BIT REAL MAY STAND IN THE INTERMEDIATE FORM (the safety net of BUGS.md B3)
 *
 * name_place and the REAL cases above make a REAL value in a few places only, but a path
 * that was written for integers (OUTPUT, INPUT, a parameter, a MONITOR_CALL, a standard
 * routine) would take a 4-byte REAL for an integer and write wrong code without a word.
 * This looks at the whole tree after a routine is lowered: a REAL value may be the operand
 * of REAL arithmetic, of a relation between REALs, of a store of a REAL, of
 * CONVERT to INTEGER (IRX_RTOI) and of ADDR; the value of an expression statement. Any
 * other place is refused by name.
 * Returns 1 when a REAL stands where it may not.
 */
static int real_misplaced(const ir_expr *e, int real_ok)
{
    int ok_a = 0;
    int ok_b = 0;
    int i;

    if (!e)
    {
        return 0;
    }
    if (e->real && !real_ok)
    {
        return 1;
    }
    if (e->real && (e->kind == IRX_INCR || e->kind == IRX_DECR))
    {
        return 1; /* ++ and -- on a REAL: a statement only (lower_routine skips the root) */
    }
    switch (e->kind)
    {
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_NEG:
    case IRX_ABS:
    case IRX_STORE:
    case IRX_CHANGE:
        ok_a = e->real;
        ok_b = e->real;
        break;
    case IRX_POW:
        ok_a = e->real; /* the exponent of a REAL base is an INTEGER */
        break;
    case IRX_REL:
        ok_a = e->a && e->a->real;
        ok_b = ok_a;
        break;
    case IRX_RTOI:
    case IRX_FTOD:
    case IRX_DTOF:
    case IRX_ADDR:
        ok_a = 1;
        break;
    case IRX_CALL:
        ok_a = 1; /* a REAL in-value (the front end checked the heading) */
        break;
    default:
        break;
    }
    if (real_misplaced(e->a, ok_a) || real_misplaced(e->b, ok_b) || real_misplaced(e->c, 0))
    {
        return 1;
    }
    for (i = 0; i < e->nargs; i++)
    {
        if (real_misplaced(e->args[i].e, e->args[i].mode == IRA_VALUE || e->args[i].mode == IRA_WRITE ||
                                          e->args[i].mode == IRA_READWRITE ||
                                          e->args[i].mode == IRA_REF)) /* STANDARD: RS30 */
        {
            return 1;
        }
    }
    if (e->kind == IRX_IO_VALUE && e->io &&
        (real_misplaced(e->io->e, 0) || real_misplaced(e->io->e2, e->io->kind == IRS_OUTPUT_REAL || e->io->kind == IRS_INPUT_REAL)))
    {
        return 1;
    }
    return 0;
}

/* Refuses a REAL in a place that has no instruction for it: the first statement of the
 * routine `out` that has one. */
static void check_real_places(lowerer *lw, const fe_node *r, const ir_routine *out)
{
    const ir_stmt *st;
    for (st = out->body; st; st = st->next)
    {
        const int real_incr = st->kind == IRS_EVAL && st->e && st->e->real &&
                              (st->e->kind == IRX_INCR || st->e->kind == IRX_DECR);
        if (st->kind == IRS_ASM)
        {
            continue; /* the REAL operands of an F or D loop (lower_asm_statement) */
        }
        if ((!real_incr && real_misplaced(st->e, st->kind == IRS_EVAL || st->kind == IRS_RETURN)) ||
            real_misplaced(st->e2, st->kind == IRS_OUTPUT_REAL || st->kind == IRS_INPUT_REAL))
        {
            char what[100];
            snprintf(what, sizeof what, "a REAL in this place (line %u)", (unsigned)st->line);
            refuse(lw, r, what);
            break;
        }
    }
}

/* The parameters of routine r, for a debugger (ir.h, ir_frame_name), into out->names: a value
 * in its slot (F_SLOT in find_fsym), an array or BYTES by its descriptor, a record by the word
 * that holds its address; none for a STANDARD routine. The locals follow them in
 * lower_local_decl. Also for a routine inside a routine, whose slots are in the frame of the
 * routine around it (ri->sig is laid out from that routine's frame size). */
static void dbg_param_names(lowerer *lw, const fe_node *r, rinfo *ri, ir_routine *out)
{
        /* the parameters, for a debugger (ir.h, ir_frame_name): a value in its slot (F_SLOT
         * in find_fsym), an array or BYTES by its descriptor, a record by the word that holds
         * its address; none for a STANDARD routine. The locals follow them in
         * lower_local_decl */
        int k;
        ir_frame_name **at = &out->names;
        for (k = 0; k < ri->sig.nparams && (uint32_t)k < r->nformals; k++)
        {
            const char *dt = NULL;
            const fe_type *ft;
            if (ri->sig.standard || r->formals[k] == NULL || r->formals[k]->name == NULL)
            {
                continue;
            }
            ft = r->formals[k]->type;
            if (ri->sig.is_desc[k] || ri->sig.is_rec[k])
            {
                /* an array or BYTES: the three words of its descriptor (address for
                 * index 0, lowest, highest index); a record: the word that holds its
                 * address. ND-100: words of 2 bytes, WORD addresses (CP 1.5, CP 3.4);
                 * ND-500: words of 4 bytes, BYTE addresses (PLANC-500 G, probes GEN35,
                 * GEN08: docs/be-nd500/code-patterns.md 1.5 and 3.4). The same texts,
                 * read by the debugger of each machine (docs/debug-types.md). */
                int bits = ft != NULL && ft->kind == TY_ARRAY && ft->base != NULL &&
                           ft->packed && ft->base->kind == TY_BOOLEAN;
                if (ft == NULL ||
                    (ri->sig.is_desc[k] && (ri->sig.is_desc[k] != 1 ||
                                            ft->kind != TY_ARRAY || ft->base == NULL ||
                                            /* a row of bits: its descriptor is measured on
                                             * the ND-100 only (below) */
                                            (bits && lw->res->opt.data_layout != 100))))
                {
                    continue;
                }
                if (bits)
                {
                    /* BOOLEAN ARRAY PACKED on the ND-100: the three words of the
                     * descriptor, the first the WORD address of the word whose top bit
                     * is index 0; element i is bit i counted from there (real PLANC-100
                     * F, probes DBK1 and DBP1: word i / 16 by SAD ZIN SHR 4, bit i % 16
                     * by SHD ZIN SHR 14; fb(1:20) is passed as its own word, 1, 20).
                     * The ND-500 passes a word the listing does not resolve (PKA01:
                     * `W2 := #DCLC++...`), not measured: no text there. */
                    dt = "desc bit";
                }
                else
                {
                    dt = ri->sig.is_desc[k] ? dbg_type_of(lw, "desc ", ft->base, NULL, "")
                                            : dbg_type_of(lw, "ref ", ft, NULL, "");
                }
                if (dt == NULL)
                {
                    continue;
                }
            }
            ir_frame_name *nm = fe_alloc(lw->res, sizeof *nm);
            memset(nm, 0, sizeof *nm);
            nm->name = r->formals[k]->name;
            nm->offset = ri->sig.offset[k];
            nm->size = ri->sig.is_ref8[k] ? 2u : ri->sig.size[k];
            nm->dbg_type = dt;
            *at = nm;
            at = &nm->next;
        }
}

/* A routine inside a routine: a local subroutine of the frame of the one around it. */
static void lower_routine_inside(lowerer *lw, rinfo *ri, rctx *cx)
{
    const fe_node *r = ri->node;
    ir_routine *out = ri->ir;

    int past = new_label(lw);
    int saved_exit = lw->loop_exit;
    int saved_depth = lw->sub_depth;
    uint32_t saved_leave = lw->leave_slot; /* of the routine around it, if there is one */
    ir_stmt *s;
    /* Refused, not measured (backend-2026-10-11.md 1.18 and section 5; CP 13): a
     * routine inside a routine that has INISTACK of its own (probe BE28 has none;
     * what stands after a call there, and where the return address slot lies on the
     * new stack, is not known). */
    if (lw->routine->stack && !lw->routine->is_main)
    {
        refuse(lw, r,
               "a routine inside a routine with INISTACK that is not the main "
               "program");
        return;
    }
    out->outer = lw->routine;
    /* the word for the return address: one word on the ND-100 (probes NA1 to NAC:
     * "STX ,B -170" and the first parameter of the inner routine at -167) */
    out->sub_slot = frame_alloc(lw, lw->res->opt.data_layout == 100 ? 2 : 4, 4);
    out->sub_label = new_label(lw);
    lay_out_signature(lw, r->sym->type, lw->routine->frame_size, &ri->sig);
    if (!ri->sig.ok || (ri->sig.in_size && (lw->res->opt.data_layout != 100 || ri->sig.reference)) ||
        (ri->sig.standard && !ri->sig.reference) || ri->sig.no_kret)
    {
        /* a routine inside a routine with an in-value is not measured (CP 13); nor is a
         * STANDARD one. A REFERENCE one is built on the ND-500 only (lay_out_reference_
         * signature refuses the ND-100), and only without an in-value (probe AQ07 has
         * none) */
        refuse(lw, r, "a routine inside a routine with this kind of heading");
        return;
    }
    /* A REFERENCE routine inside a routine (probe tests/oracle/be AQ07, BUGS.md C22,
     * docs/real-compiler-faults.md): PLANC-500 G makes it as any routine inside a routine
     * (ENTD; L =: B.34B ... CLRK; JUMPG B.34B), its parameters laid out as for REFERENCE
     * in the frame of the routine around it and read by address (W1 := IND(B.40B)), while
     * the call is a REFERENCE call (CALL inner,1B,B.50B; IF K RET). The real program does
     * not run; copied as it is. */
    out->standard = ri->sig.standard;
    out->reference = ri->sig.reference;
    if (ri->sig.end > lw->routine->frame_size)
    {
        lw->routine->frame_size = ri->sig.end;
    }
    /* an in-value of a routine inside a routine is measured on the ND-100 only (NA9) */
    out->in_slot = lw->res->opt.data_layout == 100 && ri->sig.in_size ? ri->sig.value_slot : -1;
    out->in_size = lw->res->opt.data_layout == 100 ? ri->sig.in_size : 0;
    out->out_size = ri->sig.out_size;
    out->out_real = ri->sig.out_real;
    /* for a debugger: its parameters, and (dbg_owner) the locals it declares; they lie in
     * the frame of the routine around it, at B + offset like that routine's own */
    dbg_param_names(lw, r, ri, out);
    ir_routine *saved_owner = lw->dbg_owner;
    struct dbg_level level;
    level.owner = dbg_names_of(lw);
    level.up = lw->dbg_around;
    lw->dbg_around = &level;
    lw->dbg_owner = out;
    emit_jump(lw, past, r);
    s = emit(lw, IRS_SUB_ENTRY, r);
    s->label = out->sub_label;
    s->slot = out->sub_slot;
    lw->cx = cx;
    lw->in_nested++;
    lw->leave_slot = out->sub_slot;
    lw->loop_exit = -1;
    lw->sub_depth = 0;
    /* a handler of the inner routine is in force in it only: the routine around it does
     * not call it after its own calls or in its own handler (probe exp/QO05 on PLANC-500
     * G: the handler of "outer" ends its call with IF K RET, not with a call of the
     * handler of "caller") */
    int saved_on_error = lw->on_error;
    int saved_on_assert = lw->on_assert;
    lower_block(lw, r->kids[0]);
    lw->on_error = saved_on_error;
    lw->on_assert = saved_on_assert;
    /* ND-100: where the words of this routine end (its parameters, value word and
     * locals), for the back end to move what follows by the waiting words the routine
     * uses (BUGS.md nd100 D2, probe NAP) */
    if (lw->res->opt.data_layout == 100)
    {
        out->frame_size = lw->routine->frame_size;
    }
    lw->in_nested--;
    lw->dbg_owner = saved_owner;
    lw->dbg_around = level.up;
    {
        /* then the names of the routines around it that it sees: those of the routine
         * directly around it declared before it (all its list holds now: what comes after is
         * added later), then those of the routine around that one, and so on out to the
         * outermost. A routine around it that is itself inside a routine gets the names of
         * its own outer routines only when it ends, so each level is copied from its own
         * list, not from the one around it. Same frame for all of them. */
        ir_frame_name **at = &out->names;
        const struct dbg_level *lv;
        const ir_frame_name *o;
        while (*at != NULL)
        {
            at = &(*at)->next;
        }
        for (lv = &level; lv != NULL; lv = lv->up)
        {
            for (o = lv->owner->names; o != NULL; o = o->next)
            {
                ir_frame_name *nm = fe_alloc(lw->res, sizeof *nm);
                *nm = *o;
                nm->next = NULL;
                *at = nm;
                at = &nm->next;
            }
        }
    }
    lw->leave_slot = saved_leave; /* 0 at depth 1; at depth 2 the slot of the routine around */
    lw->loop_exit = saved_exit;
    lw->sub_depth = saved_depth;
    lw->cx = cx->up;
    s = emit_at_end(lw, IRS_SUB_RETURN, r, r->nkids ? r->kids[0] : NULL);
    s->slot = out->sub_slot;
    s->label = 1;
    emit_at_end(lw, IRS_SUB_END, r, r->nkids ? r->kids[0] : NULL);
    emit_at_end(lw, IRS_LABEL, r, r->nkids ? r->kids[0] : NULL)->label = past;
}

static void lower_routine(lowerer *lw, rinfo *ri)
{
    const fe_node *r = ri->node;
    rctx cx;
    ir_routine *out = ri->ir;
    int nested = lw->cx != NULL;

    memset(&cx, 0, sizeof cx);
    cx.up = lw->cx;
    cx.node = r;
    cx.info = ri;

    if (!nested)
    {
        lay_out_signature(lw, r->sym->type, frame_head(lw), &ri->sig);
        if (!ri->sig.ok)
        {
            refuse(lw, r, "a routine with this kind of heading");
            return;
        }
        if (out->is_main && (ri->sig.nparams || ri->sig.in_size || ri->sig.out_size))
        {
            /* BUGS.md A4: this used to set `failed` and say nothing. The parser gives
             * the real compiler's message for every way of writing such a heading
             * (parse_routine in parse.c, probes MPG01-MPG05), so no source gets here;
             * if one ever does, it is refused by name and not in silence. */
            refuse(lw, r, "a main program with parameters, an in-value or an out-value");
            return;
        }
        lw->routine = out;
        lw->inl_top_set = 0;
        lw->tail = &out->body;
        lw->loop_exit = -1;
        lw->sub_depth = 0;
        lw->nlabels = 0;
        lw->in_handler = 0;
        lw->on_error = 0;
        lw->on_assert = 0;
        out->frame_size = ri->sig.end;
        out->in_slot = ri->sig.in_size ? ri->sig.value_slot : -1;
        out->in_size = ri->sig.in_size;
        out->out_size = ri->sig.out_size;
        out->in_real = ri->sig.in_real;
        out->out_real = ri->sig.out_real;
        dbg_param_names(lw, r, ri, out);
        lw->cx = &cx;
        lower_block(lw, r->kids[0]);
        lw->cx = NULL;
        if (ri->sig.no_kret && !ri->sig.standard && !out->stack)
        {
            /* ROUTINE DOMAIN without INISTACK: not measured (probe dcl/K4P128 has it) */
            refuse(lw, r, "ROUTINE DOMAIN without INISTACK");
            return;
        }
        if (!lw->failed)
        {
            check_real_places(lw, r, out);
        }
        {
            /* ir.h, ir_routine.end_unreached */
            const fe_node *body = r->kids[0];
            const fe_node *last =
                body && body->kind == N_BLOCK && body->nkids ? body->kids[body->nkids - 1] : NULL;
            out->end_unreached = last && last->kind == N_CASE && case_never_falls_out(last);
        }
        {
            size_t l;
            for (l = 0; l < lw->nlabels; l++)
            {
                if (lw->labels[l].depth < 0 && !lw->failed)
                {
                    refuse(lw, r, "GO to a label that stands at no statement");
                }
            }
        }
        /* The real compiler says INISTACK INVOCATION MISSING twice - on the line of
         * PROGRAM and on the line of the first statement - then MISPLACED STATEMENT
         * "ENDMODULE", and prints no summary line (docs/tutorial/new-findings.md B.3,
         * program ch01/T0104). The front end does not give those messages yet; this
         * refusal is ours and is what the user sees. */
        if (out->is_main && !out->stack && !lw->failed)
        {
            refuse(lw, r, "a main program without INISTACK");
        }
    }
    else
    {
        /* CP 2.4: a slot for the return address, then parameters, value slot, locals -
         * all in the frame of the routine around it; the code is a local subroutine. */
        lower_routine_inside(lw, ri, &cx);
    }
}

/* ---- data --------------------------------------------------------------------------- */

static void put_be(uint8_t *at, uint32_t size, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < size; i++) /* high byte first (code-patterns 1.1) */
    {
        at[i] = (uint8_t)(v >> (8 * (size - 1 - i)));
    }
}

/* Fills the start value image of one data-element. Returns 0 if the start value is of a
 * kind not handled yet. */
static int fill_init(lowerer *lw, const fe_node *init, uint8_t *image, uint32_t size, uint32_t elem)
{
    int32_t v;
    uint32_t i;
    uint32_t pos = 0;

    if (init->kind == N_STRING)
    {
        const planc_token *t = &lw->res->tokens[init->tok];
        if (t->text_len > size)
        {
            return 0;
        }
        memcpy(image, t->text, t->text_len);
        return 1;
    }
    if (init->kind == N_LIST)
    {
        for (i = 0; i < init->nkids; i++)
        {
            const fe_node *k = init->kids[i];
            if (!k || pos + elem > size)
            {
                return 0;
            }
            if (k->kind == N_INT || k->kind == N_CHAR)
            {
                v = (int32_t)k->ivalue;
            }
            else if (k->kind == N_UNARY && k->op == PLANC_OP_MINUS && k->nkids == 1 &&
                     k->kids[0]->kind == N_INT)
            {
                v = (int32_t)(0u - k->kids[0]->ivalue);
            }
            else if (!const_int(k, &v))
            {
                return 0;
            }
            put_be(image + pos, elem, (uint32_t)v);
            pos += elem;
        }
        return 1;
    }
    if (init->kind == N_INT || init->kind == N_CHAR)
    {
        put_be(image, elem, init->ivalue);
        return 1;
    }
    if (init->kind == N_NIL) /* four zero bytes (CP 1.1) */
    {
        return 1;
    }
    /* (a value that is itself a list or a text for an array of arrays, a record or an
     * array of records is init_nested's, further down) */
    if (init->kind == N_BOOL)
    { /* TRUE is the word 1 (CP 1.1) */
        put_be(image, elem, init->ivalue ? 1u : 0u);
        return 1;
    }
    if (init->kind == N_UNARY && init->op == PLANC_OP_MINUS && init->nkids == 1 &&
        init->kids[0]->kind == N_INT)
    {
        put_be(image, elem, 0u - init->kids[0]->ivalue);
        return 1;
    }
    /* a constant, an enumeration literal, or an expression of such that is worked out
     * at compile time ("0 - 1", probe BE23) */
    if (const_int(init, &v))
    {
        put_be(image, elem, (uint32_t)v);
        return 1;
    }
    return 0;
}

/* The type, the bounds of its dimensions and the size in bytes of the place a start value fills
 * (init_nested has these four in one place so that it takes fewer parameters). */
typedef struct
{
    const fe_type *t;
    const int32_t *lo;
    const int32_t *hi;
    int nb;
    uint32_t size;
} init_shape;

/*
 * A START VALUE THAT HAS LISTS INSIDE LISTS (BUGS.md T5; the ND-500 layout)
 *
 * Rule: the image is filled type by type, as the data-element is laid out:
 *   an array            its elements in the order of the FIRST index (the element size is
 *                       the size of the array divided by the number of its elements); an
 *                       element is whatever its type is - an array again for the second
 *                       index, a record, a number. A row of BYTES may be given as a text.
 *   a record            one value for each component, at the component's place and in its
 *                       size; a component that is an array or a record takes a list (or a
 *                       text) of its own
 *   anything else       one constant in the size of the place
 * Why / evidence: PLANC-500 G, tests/oracle/dcl SV01 - the data area of its real object:
 *   "INTEGER ARRAY ARRAY : k(1:2,1:3) := ((1,2,3),(4,5,6))" is the words 1 2 3 4 5 6;
 *   "BYTES ARRAY : town(1:3,1:6) := ('Oslo  ','Bergen','Tromso')" the 18 characters in
 *   that order; "book : b1 := ('PLANC manual', (1986, 5, 17), 310)" the 12 characters,
 *   the halfword 1986, the bytes 5 and 17, and the word 310 at the places of the
 *   components; "pair ARRAY : pt(1:2) := ((1, 2), (3, 4))" the words 1 2 3 4.
 * Limit: no component of some bits and no component declared "= another" (those keep the
 *   message "this kind of start value"); fewer values than elements leave the rest 0, as
 *   fill_init does for one list. ND-100 (PLANC-100 F, tests/oracle100 SVA, SVB, SVD): the
 *   same rule; a record component that is not a whole word at a word is refused (SVC).
 *   Returns 0 for what it does not take.
 */
static int init_nested(lowerer *lw, const init_shape *sh, const fe_node *init, uint8_t *image)
{
    const fe_type *t = sh->t;
    const int32_t *lo = sh->lo;
    const int32_t *hi = sh->hi;
    int nb = sh->nb;
    uint32_t size = sh->size;
    int32_t v;
    if (!t || !init)
    {
        return 0;
    }
    if (t->kind == TY_ARRAY)
    {
        uint32_t count;
        uint32_t el;
        uint32_t i;
        init_shape sub;
        if (nb < 1 || hi[0] < lo[0])
        {
            return 0;
        }
        count = (uint32_t)(hi[0] - lo[0] + 1);
        if (size % count)
        {
            return 0;
        }
        el = size / count;
        if (init->kind == N_STRING) /* a row of BYTES given as a text */
        {
            return t->base && t->base->kind == TY_BYTE && nb == 1 &&
                   fill_init(lw, init, image, size, el);
        }
        if (init->kind != N_LIST || init->nkids > count)
        {
            return 0;
        }
        for (i = 0; i < init->nkids; i++)
        {
            sub.t = t->base;
            sub.lo = lo + 1;
            sub.hi = hi + 1;
            sub.nb = nb - 1;
            sub.size = el;
            if (!init_nested(lw, &sub, init->kids[i], image + (i * el)))
            {
                return 0;
            }
        }
        return 1;
    }
    if (t->kind == TY_RECORD)
    {
        const fe_sym *f = t->fields;
        init_shape sub;
        uint32_t c;
        if (init->kind != N_LIST)
        {
            return 0;
        }
        for (c = 0; c < init->nkids; c++, f = f->next)
        {
            if (!f || f->kind != SY_FIELD || !f->placed || f->bit_width || f->same_as ||
                f->offset + f->size > size)
            {
                return 0;
            }
            /* ND-100: components of whole words at a word (tests/oracle100 SVB; INTEGER1 and
             * INTEGER2 a word each, INTEGER4 two: RLY1, RLY6, RLY8), a record (RLY9 to RLY11,
             * SVC) and BYTES of one dimension with lowest index 0 or 1. BYTES are filled
             * from where their first used byte lies, so the unused byte in front of BYTES
             * whose lowest index is 1 and the byte behind an odd length stay 0: PLANC-100 F,
             * data words of the start values (measured 2026-12-24): "BYTES : t(1:12) :=
             * 'abcdefghijkl'" is 000141B 061143B ... 066000B and the next component at word
             * 7 (RLY2), t(0:11) six words (RLY3), t(1:5) three (RLY4), t(1:4) between two
             * INTEGERs 000141B 061143B 062000B (RLY5), t(1:3) then INTEGER1 (RLY7), INTEGER1
             * then t(1:2) then INTEGER4 (RLY8). Any other array as a component, and BYTES
             * with another lowest index, were not measured and stay refused. */
            if (lw->res->opt.data_layout == 100)
            {
                int bytes1 = f->type && f->type->kind == TY_ARRAY && f->type->base &&
                             f->type->base->kind == TY_BYTE && f->nbounds == 1 &&
                             (f->bound_lo[0] == 0 || f->bound_lo[0] == 1);
                if (!bytes1 && ((f->offset & 1u) || (f->size & 1u) ||
                                (f->type && f->type->kind == TY_ARRAY)))
                {
                    return 0;
                }
            }
            sub.t = f->type;
            sub.lo = f->bound_lo;
            sub.hi = f->bound_hi;
            sub.nb = f->nbounds;
            sub.size = f->size;
            if (!init_nested(lw, &sub, init->kids[c], image + f->offset))
            {
                return 0;
            }
        }
        return 1;
    }
    if (size < 1 || size > 4)
    {
        return 0;
    }
    if (init->kind == N_BOOL)
    {
        v = init->ivalue ? 1 : 0; /* TRUE is the word 1 (CP 1.1) */
    }
    else if (!const_int(init, &v))
    {
        return 0;
    }
    put_be(image, size, (uint32_t)v);
    return 1;
}

/* init_nested for the type and bounds of a symbol. */
static int init_nested_of_sym(lowerer *lw, const fe_sym *y, const fe_node *init, uint8_t *image,
                              uint32_t size)
{
    init_shape sh;
    sh.t = y->type;
    sh.lo = y->bound_lo;
    sh.hi = y->bound_hi;
    sh.nb = y->nbounds;
    sh.size = size;
    return init_nested(lw, &sh, init, image);
}

/* Is the name of this symbol in an EXPORT of the module? Names count by their first ten
 * characters (RM 3801). */
/* The ALIAS text of a declaration, or NULL (parse.c stores it with the symbol's record).
 * It only changes the name the loader sees: ir_var.alias, ir_routine.alias. */
static const char *alias_of(lowerer *lw, const fe_sym *y)
{
    return y && y->decl_id ? lw->res->symrecs[y->decl_id - 1].info.alias : NULL;
}

/* The index + 1 of the symbol's name in the module's EXPORT statements, or 0. */
static size_t export_index(lowerer *lw, const fe_sym *y)
{
    size_t i;
    for (i = 0; i < lw->nexports; i++)
    {
        if (strncmp(lw->exports[i], y->key, PLANC_IDENT_SIGNIFICANT) == 0 &&
            strlen(lw->exports[i]) >= strlen(y->key))
        {
            return i + 1;
        }
    }
    return 0;
}

static int is_exported(lowerer *lw, const fe_sym *y)
{
    return export_index(lw, y) != 0;
}

/* The name the loader sees for a data-element or routine of this module, when it is not the
 * plain name: the ALIAS of its declaration, or else the one ALIAS behind its name in EXPORT.
 * Measured in PLANC-500 G's objects (row 17 of docs/measurements/cross-compiler-gaps-
 * 2026-12-17.md): EXPORT first ALIAS 'ABCDEFG1' gives DDF ABCDEFG1 (EXS04); EXPORT r1 ALIAS
 * 'XR1' gives DEF XR1 and REF XR1 for each call (QH02); EXPORT r1 ALIAS 'XR1' OR 'YR1' with
 * no ALIAS on the declaration gives DEF R1 and REF R1, the plain name (QH01). An ALIAS on
 * both the declaration and the EXPORT is not measured and is refused at `at`. */
static const char *link_alias_of(lowerer *lw, const fe_sym *y, const fe_node *at)
{
    const char *own = alias_of(lw, y);
    size_t k = y ? export_index(lw, y) : 0;
    const char *ex = k ? lw->export_alias[k - 1] : NULL;
    if (k && own == lw->export_first[k - 1])
    {
        own = NULL; /* the EXPORT's text, put there by fe_symbols_finish */
    }
    if (own && ex)
    {
        refuse(lw, at, "an ALIAS in both EXPORT and the declaration");
    }
    if (k && lw->export_sys[k - 1] && y->kind != SY_VAR)
    {
        refuse(lw, at, "EXPORT (SYSTEM) of a routine (not measured)");
    }
    return own ? own : ex;
}

/* Imported data-elements: each gets an entry like the module's own. */
static void lower_imports(lowerer *lw, const fe_node *module)
{
    ir_unit *u = lw->unit;
    uint32_t i;
    size_t k2;
    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *im = module->kids[i];
        if (im->kind != N_IMPORT || (im->flags & NF_SYSTEM))
        {
            /* IMPORT (SYSTEM) / (COMMON): no entry; check_imports refuses one that is used */
            continue;
        }
        for (k2 = 0; k2 < im->nkids; k2++)
        {
            const fe_node *d = im->kids[k2];
            ir_var *v;
            uint32_t size;
            uint32_t align;
            bounds dims;
            if (d->kind != N_DECL || !d->sym)
            {
                continue; /* a routine: collect_routines */
            }
            if (d->sym->type && d->sym->type->kind == TY_ARRAY &&
                (!d->nkids || !d->kids[0] || d->kids[0]->kind != N_RANGE))
            {
                /* only reached with the ND-100 as target machine: for the ND-500 the
                 * front end has given the real compiler's error (probe BE34). What an
                 * index on such an array means is not measured on any compiler. */
                refuse(lw, d,
                       "IMPORT of an array without bounds (PLANC-500 G: ARRAY "
                       "BOUNDS MISSING)");
                continue;
            }
            if (real_class(lw, d->sym->type) == IR_REAL_F && d->sym->count == 1)
            {
                /* an imported REAL (ND-500): 4 bytes, read with F MOVE through its DRF
                 * (probe dcl/EXS06; PLANC-500 G does not check the type the other module
                 * gives it, real-compiler-faults.md). REAL8 is not measured. */
                size = align = 4;
                memset(&dims, 0, sizeof dims);
            }
            else if (!storage_of(lw, d->sym->type, &size, &align) || d->sym->count == 0 ||
                     !decl_bounds(d, &dims) || dims.ndims != array_dims(d->sym->type))
            {
                refuse(lw, d, "IMPORT of this kind of data-element");
                continue;
            }
            v = &u->vars[u->nvars];
            lw->syms[u->nvars] = (fe_sym *)d->sym;
            lw->gdims[u->nvars++] = dims;
            memset(v, 0, sizeof *v);
            v->name = d->sym->name;
            v->alias = alias_of(lw, d->sym);
            v->external = 1;
            v->external_real = real_class(lw, d->sym->type) == IR_REAL_F;
            v->count = d->sym->count;
            v->elem_size = size;
            v->size = size * d->sym->count;
            v->is_array = d->sym->type->kind == TY_ARRAY;
            v->is_record = d->sym->type->kind == TY_RECORD; /* ir.h: for the ND-100 */
            v->lower = dims.ndims ? dims.lo[0] : 0;
        }
    }
}

/* A data-element of the module declared twice: returns 1 when it got its room and start
 * value as an entry of its own (the name keeps meaning the first one). */
static int declared_twice(lowerer *lw, const fe_node *d, fe_sym *y, ir_var *v, size_t first,
                          size_t same)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    int twice = 0;
    /*
                 * A DATA-ELEMENT OF THE MODULE DECLARED TWICE
                 *
                 * Rule: the second declaration gets room of its own, with its start
                 *   value, and the NAME goes on meaning the first data-element.
                 * Why: PLANC-500 G warns IDENTIFIER ALREADY SPECIFIED/DECLARED and does
                 *   that. Until 2026-10-12 the name meant the second one here, under a
                 *   label "X.2" that the size pass of the ND-500 back end could not read:
                 *   the compiler ended with a signal on probe DCL11.
                 * Evidence: tests/oracle/dcl DCL11 - "INTEGER : x, y, x := 4": x at
                 *   2270B, y at 2274B, the second x with the 4 at 2300B, and
                 *   OUTPUT(1,'I8',x) passes the word at 2270B. RD01 - "INTEGER : z, w,
                 *   z := 9": the use reads 2300B, the first z; the 9 lies at 2310B.
                 * Limit - REFUSED by name: a second declaration of ANOTHER type or
                 *   size. PLANC-500 G then reads the first one's place with the second
                 *   one's type (RD01: "INTEGER : x := 1" and "INTEGER2 : x := 2" - the
                 *   use is H WCONV on the first two bytes of the WORD, and "7 =: x" is
                 *   H MOVE into them); that is a fault of the real compiler and is not
                 *   copied. Refused too: a name that is exported and declared twice
                 *   (which of the two the loader should see is not measured) and more
                 *   than sixteen such names in a module. A local of a routine with the
                 *   name of a data-element of the module is the local (RD01 line 8) and
                 *   never comes here.
                 */
    const fe_sym *f = lw->syms[first];
    char *nm = fe_alloc(res, strlen(y->name) + 24);
    snprintf(nm, strlen(y->name) + 24, "0D%" PRIu64 "_%s", (uint64_t)(same + 1), y->name);
    v->name = nm; /* no name of the source starts with a digit */
    if (!f->type || !y->type || f->type->kind != y->type->kind || f->size != y->size ||
        f->count != y->count)
    {
        refuse(lw, d,
               "a data-element declared twice with two types or sizes "
               "(PLANC-500 G reads the first one's place with the "
               "second one's type)");
    }
    else if (is_exported(lw, y))
    {
        refuse(lw, d, "an exported data-element that is declared twice");
    }
    else if (lw->nagain >= sizeof lw->again / sizeof lw->again[0])
    {
        refuse(lw, d, "more than sixteen data-elements declared twice");
    }
    else
    {
        lw->again[lw->nagain].sym = y;
        lw->again[lw->nagain].var = first;
        lw->nagain++;
        lw->syms[u->nvars - 1] = NULL; /* the name is not this one's */
        twice = 1;
    }
    return twice;
}

/* The entry of a data-element that has none yet. *twice is set when it is the second
 * declaration of a name (see declared_twice). */
static ir_var *new_data_var(lowerer *lw, const fe_node *d, fe_sym *y, int *twice)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    ir_var *v;
    size_t same = 0;
    size_t j;
    v = &u->vars[u->nvars];
    lw->syms[u->nvars++] = y;
    memset(v, 0, sizeof *v);
    v->name = y->name;
    /* Two data-elements with the same name (the real compiler only warns, probe
             * DCL11) each have their own place; in the assembly text the later ones get a
             * number so that every label is written once. */
    size_t first = 0;
    for (j = 0; j + 1 < u->nvars; j++)
    {
        if (lw->syms[j] && strcmp(lw->syms[j]->key, y->key) == 0)
        {
            if (!same)
            {
                first = j;
            }
            same++;
        }
    }
    /* a later one whose name was given away below has no symbol any more: count
             * those by the name they were given */
    for (j = 0; j + 1 < u->nvars; j++)
    {
        if (!lw->syms[j] && u->vars[j].name[0] == '0' && u->vars[j].name[1] == 'D' &&
            strcmp(strchr(u->vars[j].name, '_') + 1, y->name) == 0)
        {
            same++;
        }
    }
    if (same && res->opt.data_layout == 100)
    {
        /* the ND-100: PLANC-100 was not measured with a name declared twice; as
                 * before, each has its place and the name means the later one */
        char *nm = fe_alloc(res, strlen(y->name) + 16);
        snprintf(nm, strlen(y->name) + 16, "%s.%" PRIu64, y->name, (uint64_t)(same + 1));
        v->name = nm;
    }
    else if (same)
    {
        *twice = declared_twice(lw, d, y, v, first, same);
    }
    return v;
}

/* Only the room and the start value of a data-element declared twice are its entry's. */
static void twice_entry(lowerer *lw, const fe_node *d, const fe_sym *y, ir_var *v,
                        uint32_t routines_before)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    const fe_node *init = NULL;
    uint32_t k;
    v->after = routines_before;
    v->align = y->data_align;
    v->offset = y->offset;
    v->size = y->size;
    v->count = y->count;
    v->elem_size = y->count ? y->size / y->count : y->size;
    if (y->offset + y->size > u->data_size)
    {
        u->data_size = y->offset + y->size;
    }
    for (k = 0; k < d->nkids; k++)
    {
        if (d->kids[k] && d->kids[k]->kind != N_RANGE)
        {
            init = d->kids[k];
        }
    }
    if (init)
    {
        int32_t val;
        uint8_t *image = fe_alloc(res, v->size ? v->size : 1);
        memset(image, 0, v->size);
        if (y->count == 1 && v->size <= 4 && const_int(init, &val))
        {
            put_be(image, v->size, (uint32_t)val);
            v->init = image;
        }
        else
        {
            refuse(lw, init,
                   "this kind of start value of a data-element that is "
                   "declared twice");
        }
    }
}

/* The place, size, bounds and lower index of a data-element; returns its start value or NULL. */
static const fe_node *place_data_var(lowerer *lw, const fe_node *d, fe_sym *y, ir_var *v,
                                     uint32_t routines_before)
{
    ir_unit *u = lw->unit;
    const fe_node *init = NULL;
    uint32_t k;
    bounds dims;
    v->exported = is_exported(lw, y);
    v->alias = link_alias_of(lw, y, d);
    /* the ALIAS of the declaration names the uses only, not the definition (ir.h,
     * def_plain) */
    {
        const char *own = alias_of(lw, y);
        size_t k = export_index(lw, y);
        if (k && own == lw->export_first[k - 1])
        {
            own = NULL; /* the EXPORT's text (link_alias_of) */
        }
        v->def_plain = v->exported && own != NULL && v->alias == own;
    }
    v->after = routines_before; /* a predeclared one: where it is declared in full */
    v->align = y->data_align;
    v->offset = y->offset;
    v->size = y->size;
    v->count = y->count;
    v->elem_size = y->count ? y->size / y->count : y->size;
    /* ND-100: BYTES with an odd lowest index has one unused byte in front, which is
         * part of its size and no part of an element (fe_bytes_pad in layout.inc) */
    if (y->count && fe_bytes_pad(fe_layout(lw->res->opt.data_layout), y))
    {
        v->elem_size = (y->size - 1) / y->count;
    }
    if (y->empty)
    {
        /* an array without elements (a start value that is the empty string,
             * probe DCL67): no bytes, but its elements still have their size */
        uint32_t es;
        uint32_t ea;
        if (storage_of(lw, y->type, &es, &ea))
        {
            v->elem_size = es;
        }
    }
    v->is_array = y->type && y->type->kind == TY_ARRAY;
    v->is_record = y->type && y->type->kind == TY_RECORD; /* ir.h: for the ND-100 */
    /* for a debugger (ir.h, ir_var.dbg_type): "+1" behind an array whose first element is the
     * second byte of its first word (fe_bytes_pad) */
    v->dbg_type = dbg_type_of(lw, "", y->type, y,
                              fe_bytes_pad(fe_layout(lw->res->opt.data_layout), y) ? "+1" : "");
    if (y->offset + y->size > u->data_size)
    {
        u->data_size = y->offset + y->size;
    }
    /* the bounds, for indexing; a declaration whose bounds are not plain numbers
         * keeps ndims 0 and cannot be indexed */
    if (decl_bounds(d, &dims) && dims.ndims)
    {
        lw->gdims[v - u->vars] = dims;
    }
    else if (v->is_array && array_dims(y->type) == 1 && (y->count || y->empty))
    {
        /* bounds taken from the start value: counted from 0 (probe GEN03) */
        bounds *g = &lw->gdims[v - u->vars];
        g->ndims = 1;
        g->lo[0] = 0;
        g->hi[0] = (int32_t)y->count - 1;
    }
    else if (v->is_array && array_dims(y->type) == 2 && y->nbounds == 2 && y->count)
    {
        /* an array of arrays with both bounds taken from its start value (parse.c,
         * declare_init; probes QF36, QF37, QF42, QF43). Measured on PLANC-500 G only:
         * PLANC-100 F was not asked, so the ND-100 refuses it by name. */
        bounds *g = &lw->gdims[v - u->vars];
        if (lw->res->opt.data_layout == 100)
        {
            refuse(lw, d,
                   "an array of arrays with its bounds taken from the start value (measured "
                   "on the ND-500 only)");
        }
        g->ndims = 2;
        g->lo[0] = y->bound_lo[0];
        g->hi[0] = y->bound_hi[0];
        g->lo[1] = y->bound_lo[1];
        g->hi[1] = y->bound_hi[1];
    }
    /* ir.h, index0: where the element with index 0 in every dimension would lie -
         * the same sum the index of an element is worked out with ("first * length of
         * the second + second", lower_index). Only the ND-100 back end reads it. */
    if (v->is_array)
    {
        const bounds *g = &lw->gdims[v - u->vars];
        int32_t origin = 0;
        int kd;
        for (kd = 0; kd < g->ndims; kd++)
        {
            origin = kd == 0 ? g->lo[0] : (origin * (g->hi[kd] - g->lo[kd] + 1)) + g->lo[kd];
        }
        v->index0 = -origin * (int32_t)v->elem_size;
    }
    for (k = 0; k < d->nkids; k++)
    {
        int32_t lo;
        if (d->kids[k] && d->kids[k]->kind == N_RANGE)
        {
            if (k == 0 && const_int(d->kids[k]->kids[0], &lo))
            {
                v->lower = lo;
            }
        }
        else
        {
            init = d->kids[k];
        }
    }
    return init;
}

/* A record start value: one value per component, each at the component's place and in its
 * size (CP 1.2, probe GEN02 lines 19 and 27). */
static void init_record_image(lowerer *lw, const fe_sym *y, const ir_var *v, const fe_node *init,
                              uint8_t *image)
{
    const fe_sym *f = y->type->fields;
    uint32_t c;
    scalar sc;
    int32_t val;
    for (c = 0; c < init->nkids; c++, f = f->next)
    {
        const fe_node *kid = init->kids[c];
        int known = kid && kid->kind == N_BOOL;
        if (known)
        {
            val = kid->ivalue ? 1 : 0; /* TRUE is the word 1 (CP 1.1) */
        }
        else
        {
            known = const_int(kid, &val);
        }
        /* f->bit_width: a component of some bits of a packed record has no
                     * bytes of its own: its bits are set in the bytes of its pack word
                     * (src/planc/fe/packed.inc, packed_field_init) */
        if (!f || !f->placed || f->count != 1 || !scalar_of(lw, f->type, &sc) || !known ||
            (f->bit_width && !packed_field_init(lw, image, v->size, f, val)))
        {
            /* a component that is an array or a record: the whole start
                         * value again, type by type (init_nested; BUGS.md T5) */
            memset(image, 0, v->size);
            if (!init_nested_of_sym(lw, y, init, image, v->size))
            {
                refuse(lw, init, "this kind of start value");
            }
            break;
        }
        if (!f->bit_width)
        {
            put_be(image + f->offset, f->size, (uint32_t)val);
        }
    }
}

/*
 * THE START VALUE OF A 32-BIT REAL (BUGS.md B3, third slice)
 *
 * Rule: the image is the 4-byte float word, ALWAYS - also for 2.0, 1E3, -7.0 and 0.0 (zero
 *   bytes). The word is the double ROUNDED to nearest, ties to even (realnum.c,
 *   nd_float_round), where a literal in code is cut: 3.14159 is 0x40A487E8 here and
 *   0x40A487E7 in a statement.
 * Evidence: RL20, RL25, RL27 (the DATA words of the real object; 58 values, in
 *   tests/unit/test_realnum.c). The minus of a start value flips the sign of the rounded
 *   word. A list gives the elements of a REAL ARRAY one by one.
 * Limit: a nested list (two dimensions) and a record component are not measured.
 */
static int real_start_word(lowerer *lw, const fe_node *k, uint32_t *word)
{
    int neg = 0;
    nd_double d;

    if (k->kind == N_UNARY && k->op == PLANC_OP_MINUS && k->nkids == 1)
    {
        neg = 1;
        k = k->kids[0];
    }
    if (k->kind != N_REAL || !nd_double_from_text(&d, lw->res->tokens[k->tok].text))
    {
        return 0;
    }
    *word = nd_float_round(&d);
    if (neg)
    {
        *word = nd_float_neg(*word);
    }
    return 1;
}

/* The start value of a REAL8: the two words of the double, high word first, not rounded
 * (probes RL21, RL27). The minus flips the sign of the double. */
static int real8_start_words(lowerer *lw, const fe_node *k, uint32_t *hi, uint32_t *lo)
{
    int neg = 0;
    nd_double d;

    if (k->kind == N_UNARY && k->op == PLANC_OP_MINUS && k->nkids == 1)
    {
        neg = 1;
        k = k->kids[0];
    }
    if (k->kind != N_REAL || !nd_double_from_text(&d, lw->res->tokens[k->tok].text))
    {
        return 0;
    }
    if (neg)
    {
        nd_double_neg(&d);
    }
    nd_double_words(&d, hi, lo);
    return 1;
}

/* One element of a start value list, `cls` bytes wide (IR_REAL_F 4, IR_REAL_D 8). */
/* Notes a REAL written into the start value image at `at` (ir.h, ir_var.real_at). */
static void mark_real(lowerer *lw, const uint8_t *at, int dbl)
{
    if (lw->img && lw->img_real)
    {
        lw->img_real[lw->img_nreal++] = (uint32_t)(at - lw->img) * 2u + (dbl ? 1u : 0u);
    }
}

static int real_start_one(lowerer *lw, const fe_node *k, int cls, uint8_t *at)
{
    uint32_t hi;
    uint32_t lo;

    if (cls == IR_REAL_D)
    {
        if (!real8_start_words(lw, k, &hi, &lo))
        {
            return 0;
        }
        put_be(at, 4, hi);
        put_be(at + 4, 4, lo);
        mark_real(lw, at, 1);
        return 1;
    }
    if (!real_start_word(lw, k, &hi))
    {
        return 0;
    }
    put_be(at, 4, hi);
    mark_real(lw, at, 0);
    return 1;
}

static int fill_real_init(lowerer *lw, const fe_node *init, int cls, uint8_t *image,
                          uint32_t size)
{
    const uint32_t w = cls == IR_REAL_D ? 8u : 4u;
    uint32_t i;
    uint32_t pos = 0;

    if (init->kind == N_LIST)
    {
        for (i = 0; i < init->nkids; i++)
        {
            if (!init->kids[i] || pos + w > size ||
                !real_start_one(lw, init->kids[i], cls, image + pos))
            {
                return 0;
            }
            pos += w;
        }
        return 1;
    }
    return size >= w && real_start_one(lw, init, cls, image);
}

/*
 * THE START VALUE OF A REAL ON THE ND-100 (docs/measurements/real-nd100-2026-10-19.md)
 *
 * Rule: the image is the three words of src/planc/fe/realnum100.c: the four-word form of the
 *   literal worked out step by step, cut to a 32-bit mantissa (lit_wide). A minus turns bit 15.
 * Evidence: the start values in the object of the real PLANC-100 F (RJ01, RJ02, RK03, RK04,
 *   RK06 to RK09).
 * Limit: a written exponent beyond 76 is refused (F: EXPONENT IS TOO LARGE); a REAL ARRAY and a
 *   list are refused.
 */
static int fill_real_init_100(lowerer *lw, const fe_node *init, uint8_t *image)
{
    int neg = 0;
    uint16_t w[3];
    int r;

    if (init->kind == N_UNARY && init->op == PLANC_OP_MINUS && init->nkids == 1)
    {
        neg = 1;
        init = init->kids[0];
    }
    if (init->kind != N_REAL)
    {
        return 0;
    }
    r = nd100_real_words(lw->res->tokens[init->tok].text, neg, w);
    if (r < 0)
    {
        refuse(lw, init, "a REAL literal with an exponent beyond 76 (PLANC-100 F: EXPONENT IS TOO LARGE)");
        return 1;
    }
    if (r == 0)
    {
        return 0;
    }
    put_be(image, 2, w[0]);
    put_be(image + 2, 2, w[1]);
    put_be(image + 4, 2, w[2]);
    return 1;
}

/* The start value of a REAL8 on the ND-100: the four words of nd100_real_wide, the form a
 * REAL8 has in memory (tests/oracle100 R8N09: "REAL8 : d := 1.5, e := 0.1" is 040140 0 0 0 and
 * 037546 063146 063146 063146 in the object). A minus in front sets the sign bit. */
static int fill_real8_init_100(lowerer *lw, const fe_node *init, uint8_t *image)
{
    int neg = 0;
    uint16_t w[4];
    int r;
    int k;

    if (init->kind == N_UNARY && init->op == PLANC_OP_MINUS && init->nkids == 1)
    {
        neg = 1;
        init = init->kids[0];
    }
    if (init->kind != N_REAL)
    {
        return 0;
    }
    r = nd100_real_wide(lw->res->tokens[init->tok].text, neg, w);
    if (r < 0 || r == 2)
    {
        refuse(lw, init, "a REAL8 literal from 2^255 up or with an exponent beyond 76 on the ND-100 (not measured, BUGS.md nd100 D45)");
        return 1;
    }
    if (r == 0)
    {
        return 0;
    }
    for (k = 0; k < 4; k++)
    {
        put_be(image + 2 * k, 2, w[k]);
    }
    return 1;
}

/* The image of the start value of a data-element. */
static void lower_start_value(lowerer *lw, const fe_sym *y, ir_var *v, const fe_node *init)
{
    planc_result *res = lw->res;
    uint8_t *image = fe_alloc(res, v->size ? v->size : 1);
    memset(image, 0, v->size);
    /* room for a REAL in every 4 bytes, more than can be written */
    lw->img = image;
    lw->img_real = fe_alloc(res, (v->size / 4u + 1u) * sizeof *lw->img_real);
    lw->img_nreal = 0;
    if (y->type && y->type->kind == TY_RECORD && y->count == 1 && init->kind == N_LIST)
    {
        init_record_image(lw, y, v, init, image);
    }
    else if (y->type && y->type->kind == TY_SET && y->count == 1)
    {
        /* a set: the bits of the members listed (CP 1.2: mon and wed of four
                 * days = A0) */
        uint32_t bytes = 0;
        uint32_t members = 0;
        int is_enum = 0;
        /* the ND-100 the same, on its size (set_shape_lw): "work := (mon:fri)" of seven
         * days is the word 174000B, "(0, 15, 16, 20)" of 0:20 the words 100001B 104000B
         * (tests/oracle100 SU01, the data of the real PLANC-100 F object) */
        if (init->kind != N_LIST || !set_shape_lw(lw, y->type, &bytes, &members, &is_enum) ||
            bytes != v->size || !set_image(init, bytes * 8, image))
        {
            refuse(lw, init, "this kind of start value");
        }
    }
    else if (packed_is_bit_array(y->type))
    { /* src/planc/fe/packed.inc */
        if (!packed_bits_init(init, image, v->size, v->count, v->lower,
                              fe_layout(lw->res->opt.data_layout)->unit))
        {
            refuse(lw, init, "this kind of start value");
        }
    }
    else if (lw->res->opt.data_layout == 100 && y->type && y->type->kind == TY_REAL &&
             y->type->bits != 64 && y->count == 1 && v->size == 6)
    {
        if (!fill_real_init_100(lw, init, image))
        {
            refuse(lw, init, "this kind of start value");
        }
    }
    else if (lw->res->opt.data_layout == 100 && y->type && y->type->kind == TY_REAL &&
             y->type->bits == 64 && y->count == 1 && v->size == 8)
    {
        if (!fill_real8_init_100(lw, init, image))
        {
            refuse(lw, init, "this kind of start value");
        }
    }
    else if (real_type(lw, array_element(y->type)))
    {
        if (!fill_real_init(lw, init, real_class(lw, array_element(y->type)), image, v->size))
        {
            refuse(lw, init, "this kind of start value");
        }
    }
    else
    {
        /* numbers and text only go into data-elements of the integer types,
                 * BYTE, BOOLEAN and enumerations, and arrays of them: a set, a real or a
                 * pointer has another start value image (CP 1.1, 1.2) */
        scalar sc;
        /* ND-100: the unused byte in front of BYTES with an odd lowest index
                 * stays 0 and the values start behind it - "b6(1:3) := 'xyz'" is the
                 * words 000170B 074572B (tests/oracle100 DA6, listing 502-503;
                 * fe_bytes_pad in layout.inc). On the ND-500 the byte count is 0. */
        uint32_t pad = y->count ? fe_bytes_pad(fe_layout(lw->res->opt.data_layout), y) : 0;
        if (!scalar_of(lw, array_element(y->type), &sc) ||
            !fill_init(lw, init, image + pad, v->size - pad, v->elem_size))
        {
            /* an array of arrays, an array of BYTES rows, an array of records:
                     * type by type (init_nested; BUGS.md T5) */
            memset(image, 0, v->size);
            /* ND-100: BYTES with an odd lowest index keep the unused byte in front here too,
             * and the rows follow it with no gap - "BYTES ARRAY : town(1:3,1:6) :=
             * ('Oslo  ','Bergen','Tromso')" is the words 000117B 071554B ... 067400B
             * (tests/oracle100 SVD, the data of the real PLANC-100 F object) */
            if (!init_nested_of_sym(lw, y, init, image + pad,
                                    pad ? v->elem_size * v->count : v->size))
            {
                refuse(lw, init, "this kind of start value");
            }
        }
    }
    v->init = image;
    v->real_at = lw->img_nreal ? lw->img_real : NULL;
    v->nreal_at = lw->img_nreal;
    lw->img = NULL;
    lw->img_real = NULL;
    lw->img_nreal = 0;
}

/*
 * AN EQUIVALENCE OF THE MODULE
 *
 * Rule: "TYPE : name(bounds) = other" with other a data-element of the module declared
 *   before it takes no place of its own (place() in layout.inc gives it none); every use
 *   of name is a use of the bytes of other, read with name's own type and bounds. The
 *   lowering takes other's entry (var_of) and name's own bounds (module_dims).
 * Why: the manual - an equivalence shares the storage of the other one from its start
 *   (RM 4541). Before, the name had no entry and every use was refused ("this kind of
 *   data-element in an expression", "an array whose bounds are not known here").
 * Evidence: tests/oracle/be DA3D, "INTEGER ARRAY : flat(0:17) = cube" over
 *   cube(0:1,0:2,1:3): PLANC-500 G and PLANC-100 F print the 18 elements of cube in
 *   memory order through flat (DA3D.out); tests/oracle/dcl DCL09 "INTEGER : e1 = i2".
 * One number over another of another type or size (DCL09 "REAL : rl2 = i2"): both
 *   real compilers read and write the bytes where the other one starts with the
 *   equivalence's own type and size, nothing converted, also past the other one's end
 *   into the data-elements that follow. Measured on PLANC-500 G under nd500x and
 *   PLANC-100 F under nd100x (tests/oracle/dcl EQR1 to EQR3, tests/oracle100 the same):
 *   the ND-500 listing of EQR1 has F MOVE to and from the address of i2; on the ND-100
 *   "1.5 =: rl2" over INTEGER i2 sets i2, i3 and i4 to the three words of the REAL
 *   (16385 -16384 0), and REAL8 over i2 sets four words. So the use is the other one's
 *   entry with the equivalence's own size and REAL mark (docs/real-compiler-faults.md).
 * Limit - REFUSED by name: an equivalence whose element is not of the same kind and size
 *   as the other one's when either is an array or not a number, whose size is not the
 *   other one's (arrays), over a record or BYTES with an unused byte in front (ND-100),
 *   an exported one, or more than sixteen in a module.
 */
static void lower_equivalence(lowerer *lw, const fe_node *d, const fe_sym *y)
{
    const fe_sym *g = y->same_as;
    ir_var *gv = g ? var_of(lw, g) : NULL;
    const fe_type *ye = array_element(y->type);
    const fe_type *ge = g ? array_element(g->type) : NULL;
    const target_layout *L = fe_layout(lw->res->opt.data_layout);
    uint32_t ys = 0;
    uint32_t gs = 0;
    uint32_t al;
    bounds dims;

    /* One number over another (INTEGER or REAL of any size, neither an array): the
     * bytes of the other one are read and written with the equivalence's own type and
     * size from the other one's first byte on, also past its end (tests/oracle/dcl
     * EQR1 to EQR3, below). */
    int scalar_view = gv && g->kind == SY_VAR && ye && ge && array_dims(y->type) == 0 &&
                      array_dims(g->type) == 0 &&
                      (ye->kind == TY_INTEGER || ye->kind == TY_REAL) &&
                      (ge->kind == TY_INTEGER || ge->kind == TY_REAL);

    /*
     * BYTES OVER A ROW OF BITS OF THE MODULE ("BYTES : wa(0:1) = pa")
     *
     * Rule: the bytes of the row from its first byte, byte n of the BYTES is byte n of
     *   the row, the same bytes for each of the row's bits as the row has (packed_bit_elem).
     * Why / evidence: PLANC-500 G, tests/oracle/be PKA01 - TRUE into pa(3) and pa(15) of
     *   pa(0:15) reads 16 and 1 through wa(0:1); TRUE into pd(-8), pd(-1), pd(7) of pd(-8:7)
     *   reads 129 and 1 through wd(0:1) (PKA01.out, docs/measurements/bit-rows-2026-12-10.md).
     *   ND-100, PLANC-100 F, tests/oracle100 PKQ3 (PKA01 without pd and its negative
     *   bound): pa(0:15) with 3 and 15 set reads 16 1 through wa(0:1), 20 1 after pa(5);
     *   pb(1:16), two words, with 1, 7, 16 set reads 65 0 128 0 through wb(0:3); an
     *   element is SAX n ; LDT * ; LBYT as for any BYTES.
     *   ND-100, tests/oracle100 PKQA and PKQE: with another lowest index byte 0 is still
     *   the top half of the row's first word, the word that holds the lowest index -
     *   pg(16:47) with 16, 20, 47 set reads 136 0 0 1 through wg(0:3); a BYTES shorter
     *   than the row reads the row's first bytes - pc(2:17) with 2, 10, 17 set reads
     *   32 32 through wc(0:1), pe(5:36) with 5, 16, 36 set reads 4 0 128 0 through
     *   we(0:3).
     * Limit: a row of one dimension, a BYTES of the same number of bytes as the row (on
     *   the ND-100 the row's whole words, or fewer, PKQA); on the ND-100 a lowest index
     *   of the row of 0 or more (below 0 PLANC-100 F warns NEGATIVE BOUND ILLEGAL and does
     *   not link, PKA01). A BYTES with an odd lowest index has its unused byte in front
     *   (fe_bytes_pad) over the row's first byte, its index counted from the row's first
     *   byte: PKQA wh(1:2) over ph(9:24), 9 and 24 set, reads 64 0 - wh(1) is SAX 1 ; LDT *
     *   (the word with the address of ph) ; LBYT (PKQA.CODE 1254-1256); the unused byte and
     *   the BYTES together no longer than the row. A BYTES longer than the row reads what
     *   follows it (PKU11: 73 54 on PLANC-500 G, 205 103 on PLANC-100 F).
     *   On the ND-100 a BYTES from index 0 longer than the row is built: it takes no place
     *   of its own, its bytes past the row are the bytes of the data-elements declared
     *   after the row, read and written with the same SAX n ; LDT * ; LBYT / SBYT
     *   (PLANC-100 F, tests/oracle100 PKQW: wa(0:5) over pa(0:15), then INTEGERs k = 258,
     *   m = 772, reads 16 1 1 2 3 4, and 7 =: wa(2), 9 =: wa(i + 1) give k = 1794, m = 777;
     *   PKQZ: wb(0:4) over pb(1:16) reads pc's first byte as wb(4), wc(0:2) over pc(0:9)
     *   reads k's top byte as wc(2) and 3 =: wc(2) gives k = 773; PKQY: wm(0:5) over the
     *   row of two dimensions pm(0:2,0:9) reads 16 32 0 4 and then j = 1029 as 4 5). The
     *   same over a row of two dimensions with both lowest indexes 0 (PKQY). Not measured,
     *   refused: a longer BYTES with an unused byte in front.
     *   On the ND-500 a BYTES of any length is built over a row of one dimension or of two
     *   with both lowest indexes 0: it takes no place of its own, byte n of it (counted from
     *   its lowest index, whatever that is) is byte n from the row's first byte, past the
     *   row the bytes of what the data area holds next (PLANC-500 G, tests/oracle/be: PKU11
     *   wm(0:5) over the 4 bytes of pm(0:2,0:9) reads 73 54, the text 'I6' that follows in
     *   the listing at 3120B; PKU28 wa(0:5) over pa(0:15) reads 16 1 0 0 0 0, and 9 =: wa(5)
     *   sets the second byte of the INTEGER k behind the row, 258 -> 590082; PKU29, PKU30;
     *   PKU31: wa(0:1) shorter than pa(0:31) reads its first two bytes, wb(1:6) over pb(0:15)
     *   reads pb's first byte as wb(1)). No byte of a BYTES is unused in front on the
     *   ND-500 (fe_bytes_pad gives 0 there).
     */
    int bytes_over_bits =
        gv && g->kind == SY_VAR && gv->elem_size == 0 && ye && ye->kind == TY_BYTE &&
        array_dims(y->type) == 1 &&
        (L->machine != 100
             ? ((packed_is_bit_array(g->type) && array_dims(g->type) == 1) ||
                (packed_is_bit_row2(g->type) && g->nbounds == 2 && g->bound_lo[0] == 0 &&
                 g->bound_lo[1] == 0))
             : ((packed_is_bit_array(g->type) && array_dims(g->type) == 1 &&
                 g->bound_lo[0] >= 0) ||
                (packed_is_bit_row2(g->type) && g->nbounds == 2 && g->bound_lo[0] == 0 &&
                 g->bound_lo[1] == 0)) &&
                   (y->count + fe_bytes_pad(L, y) <= gv->size || fe_bytes_pad(L, y) == 0));

    /*
     * BYTES OVER A PACKED RECORD OF THE MODULE, ND-100 ("BYTES : wb(0:5) = v", v a RECORD PACKED)
     *
     * Rule: byte n of the BYTES is byte n of the record from its first word; the BYTES has
     *   lowest index 0 and as many bytes as the record.
     * Evidence: PLANC-100 F, tests/oracle100 PKQ6 - v of type rb (BOOLEAN, row i2(1:10),
     *   BOOLEAN) is three words, i2 with 1, 3, 7, 8, 10 set reads 81 160 through wb(2), wb(3);
     *   w of type rc (INTEGER, row c2(5:24), INTEGER) is four words, c2 with 5, 17, 24 set
     *   reads 4 0 64 128 through wc(2) to wc(5); PKQ7 - the row i2(0:9) first, then a BOOLEAN
     *   and an INTEGER, reads 17 128 128 0 through wb(0) to wb(3). An element is SAX n ;
     *   LDT * (a word with the address of the record) ; LBYT as for any BYTES (PKQ6.CODE
     *   1203-1205, 1336-1340).
     *   A BYTES longer than the record: its bytes past the record are the bytes of the
     *   data-elements declared after it, the same code (PLANC-100 F, tests/oracle100 PKQX:
     *   ww(0:11) over the 8-byte record w, then INTEGERs k = 258, m = 772, reads the record's
     *   bytes and 1 2 3 4; 5 =: ww(8) and 6 =: ww(n), n = 9, give k = 1286; SIZE(w) stays 8).
     * Limit: the ND-100, a RECORD PACKED that is a data-element of the module, a BYTES of one
     *   dimension from index 0 as long as the record or longer; any other BYTES over a
     *   record (shorter, another lowest index, a plain record) was not measured and stays
     *   refused.
     */
    int bytes_over_rec = L->machine == 100 && gv && g->kind == SY_VAR && g->type &&
                         g->type->kind == TY_RECORD && g->type->packed && ye &&
                         ye->kind == TY_BYTE && array_dims(y->type) == 1 && y->nbounds == 1 &&
                         y->bound_lo[0] == 0 && y->count >= gv->size;

    /*
     * BYTES OVER AN INTEGER1 ARRAY ("BYTES : xe(0:3) = pe", pe an INTEGER1 ARRAY PACKED)
     *
     * Rule: byte n of the BYTES is the byte of the array's n-th element counted from its
     *   first byte; the two must have as many bytes (the check below, elements of one byte
     *   on both sides).
     * Evidence: PLANC-500 G, tests/oracle/be PKI02 - 5, 7, 2, -2 stored into pe(1:4) read
     *   5 7 2 254 through xe(0:3); PLANC-100 F, tests/oracle100 PKN3 - the same values read
     *   0 5 7 2 254 0 through xe(0:5) over pe(1:4) (byte 0 is the unused byte in front).
     *   PLANC-100 F, tests/oracle100 PKQR, PKQS - the same over an enumeration ARRAY PACKED,
     *   whose element is a byte too (fe_int1_packed_bytes): cc, cb, 0, 0, cc stored into
     *   pe(0:9) read 2 1 0 0 2 through w; the start value (ce, ca, cb, cc, cd, ce, cb) of
     *   pe(3:9) reads 0 4 0 1 2 3 4 1, the unused byte in front.
     * Limit: an INTEGER element of one byte; on the ND-100 an enumeration element of a
     *   PACKED array; other element kinds stay refused below.
     */
    int bytes_over_int1 = ye && ge && ye->kind == TY_BYTE &&
                          (ge->kind == TY_INTEGER ||
                           (ge->kind == TY_ENUM && fe_int1_packed_bytes(L, g->type)));
    /* on the ND-100 the INTEGER1 element of a PACKED array is a byte, not the word of a
     * plain INTEGER1 (fe_int1_packed_bytes): its storage is the BYTES element's */
    const fe_type *gs_type = bytes_over_int1 && fe_int1_packed_bytes(L, g->type) ? ye : ge;
    /* ND-100, PKN3: "BYTES : xe(0:5) = pe" over pe(1:4) - the BYTES from index 0 over the
     * array's whole words, the unused byte in front of pe(1) included (xe(0) reads 0,
     * xe(1) to xe(4) the elements, xe(5) the byte behind them) */
    int int1_words = bytes_over_int1 && gs_type == ye && y->nbounds == 1 &&
                     y->bound_lo[0] == 0 && g->count != 0 &&
                     y->count == (g->count + fe_bytes_pad(L, g) + 1u) / 2u * 2u;

    if (!bytes_over_bits && !bytes_over_rec && !scalar_view &&
        (!gv || g->kind != SY_VAR || !ye || !ge || ye->kind == TY_RECORD ||
         ge->kind == TY_RECORD || (ye->kind != ge->kind && !bytes_over_int1) ||
         !storage_of(lw, ye, &ys, &al) ||
         !storage_of(lw, gs_type, &gs, &al) || ys != gs || y->count == 0 ||
         ((uint64_t)ys * y->count != (uint64_t)gs * g->count && !int1_words)))
    {
        refuse(lw, d,
               "an equivalence of another type or size than the data-element it lies on "
               "(not measured)");
        return;
    }
    if ((fe_bytes_pad(L, y) && !bytes_over_bits) || (fe_bytes_pad(L, g) && !int1_words) ||
        !decl_bounds(d, &dims) ||
        dims.ndims != array_dims(y->type))
    {
        refuse(lw, d,
               "an equivalence of another type or size than the data-element it lies on "
               "(not measured)");
        return;
    }
    if (is_exported(lw, y))
    {
        refuse(lw, d, "an exported equivalence");
        return;
    }
    if (lw->nsame >= sizeof lw->same / sizeof lw->same[0])
    {
        refuse(lw, d, "more than sixteen equivalences in a module");
        return;
    }
    lw->same[lw->nsame].sym = y;
    lw->same[lw->nsame].var = (size_t)(gv - lw->unit->vars);
    lw->same[lw->nsame].dims = dims;
    lw->nsame++;
}

/* The data-elements of a routine (at depth 0, not INLINE) that layout.inc placed in the data
 * area of the module: the READ ones of the ND-500. Each gets its entry as a data-element of
 * the module does; `after` is the number of routines in front of this one. Not measured,
 * so refused by name: a start value, and a name that another data-element of the module
 * has too. */
static void routine_read_data(lowerer *lw, const fe_node *r, uint32_t after)
{
    uint32_t i;
    uint32_t k;

    for (i = 0; i < r->nkids; i++)
    {
        const fe_node *d = r->kids[i];
        fe_sym *y;
        ir_var *v;
        int twice = 0;
        uint32_t j;

        if (d && d->kind == N_BLOCK)
        {
            routine_read_data(lw, d, after); /* the body of the routine */
            continue;
        }
        if (!d || d->kind != N_DECL || !d->sym || !d->sym->placed)
        {
            continue;
        }
        y = d->sym;
        for (j = 0; j < lw->unit->nvars; j++)
        {
            if (lw->syms[j] && strcmp(lw->syms[j]->key, y->key) == 0)
            {
                break;
            }
        }
        if (j < lw->unit->nvars)
        {
            refuse(lw, d,
                   "a READ data-element of a routine with the name of another "
                   "data-element of the module (not measured)");
            continue;
        }
        for (k = 0; k < d->nkids; k++)
        {
            if (d->kids[k] && d->kids[k]->kind != N_RANGE)
            {
                break;
            }
        }
        if (k < d->nkids)
        {
            refuse(lw, d, "a start value of a READ data-element of a routine (not measured)");
            continue;
        }
        v = new_data_var(lw, d, y, &twice);
        (void)place_data_var(lw, d, y, v, after);
    }
}

static void lower_data(lowerer *lw, const fe_node *module)
{
    planc_result *res = lw->res;
    ir_unit *u = lw->unit;
    uint32_t i;

    size_t room = res->ndata + 1;
    uint32_t routines_before = 0;

    lw->nagain = 0; /* per module: the entries name unit->vars */
    lw->nsame = 0;

    /* imported data-elements get an entry too: they are used like the module's own */
    for (i = 0; i < module->nkids; i++)
    {
        if (module->kids[i]->kind == N_IMPORT)
        {
            room += module->kids[i]->nkids;
        }
    }
    /* ... and constants without a name (set constants in statements): each takes at
     * least three tokens of the source, "type ( )" */
    room += (res->ntokens / 3) + 1;
    lw->room = room;
    u->vars = fe_alloc(res, room * sizeof *u->vars);
    lw->syms = fe_alloc(res, room * sizeof *lw->syms);
    lw->gdims = fe_alloc(res, room * sizeof *lw->gdims);
    memset(lw->gdims, 0, room * sizeof *lw->gdims);
    lower_imports(lw, module);
    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *d = module->kids[i];
        const fe_node *init;
        fe_sym *y;
        ir_var *v;
        int twice = 0; /* "a data-element of the module declared twice" */

        /* ir.h, ir_var.after: the routines counted are those collect_routines makes an
         * entry for at depth 0 - a routine with a body, in the order of the source */
        if (d->kind == N_ROUTINE && d->nkids && d->sym &&
            !(d->sym->type && (d->sym->type->mods & MOD_INLINE)))
        {
            routines_before++;
        }
        /* BUGS.md A2: a type the real compiler packs by bits has no size in
         * layout.inc (the measured sizes and what is not known are written there), so
         * its data-element has no place. Said here by name, once per declaration: the
         * refusals at the places that use it do not say why. */
        if (d->kind == N_DECL && d->sym && d->sym->kind == SY_VAR && !d->sym->placed &&
            d->sym->type && !d->sym->same_as &&
            ((d->sym->type->kind == TY_ARRAY && d->sym->type->packed && d->sym->type->base &&
              d->sym->type->base->kind != TY_BYTE) ||
             (d->sym->type->kind == TY_RECORD && d->sym->type->packed && !d->sym->type->rec_size)))
        {
            refuse(lw, d,
                   "a packed data-element whose layout is not measured for this "
                   "machine (the limits are named in src/planc/fe/layout.inc): "
                   "BUGS.md A2");
        }
        if (d->kind == N_DECL && d->sym && d->sym->kind == SY_VAR && d->sym->same_as &&
            !d->sym->placed)
        {
            lower_equivalence(lw, d, d->sym);
            continue;
        }
        if (d->kind == N_ROUTINE && d->nkids && d->sym &&
            !(d->sym->type && (d->sym->type->mods & MOD_INLINE)))
        {
            /* its READ data-elements, in the data area of the module (A READ
             * DATA-ELEMENT OF A ROUTINE LIES IN THE DATA AREA OF THE MODULE, layout.inc
             * place), in front of the routine's literals */
            routine_read_data(lw, d, routines_before - 1);
            continue;
        }
        if (d->kind != N_DECL || !d->sym || !d->sym->placed)
        {
            continue;
        }
        y = d->sym;
        /* A data-element that was predeclared with '?' has two declaration nodes and one
         * place (probe DCL10): the second node only brings the start value. */
        v = var_of(lw, y);
        if (!v)
        {
            v = new_data_var(lw, d, y, &twice);
        }
        if (twice)
        {
            twice_entry(lw, d, y, v, routines_before);
            continue;
        }
        init = place_data_var(lw, d, y, v, routines_before);
        if (init)
        {
            lower_start_value(lw, y, v, init);
        }
    }
}

/* (init_nested stands in front of lower_data, which uses it: see below.) */

/* ---- the unit ----------------------------------------------------------------------- */

/* Counts the routines with a body in a block, the ones inside them as well. */
static uint32_t count_routines(const fe_node *n, int imported)
{
    uint32_t i;
    uint32_t count = 0;
    if (!n)
    {
        return 0;
    }
    if (n->kind == N_ROUTINE && (n->nkids || imported))
    {
        count++;
    }
    if (n->kind == N_MODULE || n->kind == N_ROUTINE || n->kind == N_BLOCK || n->kind == N_IMPORT)
    {
        for (i = 0; i < n->nkids; i++)
        {
            count += count_routines(n->kids[i], n->kind == N_IMPORT);
        }
    }
    return count;
}

/* Makes the list of routines before any body is lowered: a call may come before the body
 * of the routine it calls (a predeclaration with '?', R-032), and every caller needs to
 * know where the parameters go. */
static void collect_routines(lowerer *lw, const fe_node *n, int depth)
{
    uint32_t i;
    if (!n)
    {
        return;
    }
    if (n->kind == N_ROUTINE && n->nkids && n->sym &&
        !(n->sym->type && (n->sym->type->mods & MOD_INLINE))) /* INLINE: no code of its own */
    {
        rinfo *ri = &lw->rinfos[lw->nrinfos++];
        ir_routine *out = &lw->unit->routines[lw->unit->nroutines++];
        memset(ri, 0, sizeof *ri);
        memset(out, 0, sizeof *out);
        ri->sym = n->sym;
        ri->node = n;
        ri->ir = out;
        out->name = n->sym->name;
        out->alias = depth == 0 ? link_alias_of(lw, n->sym, n) : alias_of(lw, n->sym);
        out->is_main = n->sym->type && (n->sym->type->mods & MOD_MAIN) != 0;
        out->in_slot = -1;
        out->exported = depth == 0 && is_exported(lw, n->sym);
        if (depth == 0 && n->sym->type)
        {
            lay_out_signature(lw, n->sym->type, frame_head(lw), &ri->sig);
            out->standard = ri->sig.standard;
            out->reference = ri->sig.reference;
            out->no_kret = ri->sig.no_kret;
        }
        depth++;
    }
    if (n->kind == N_MODULE || n->kind == N_ROUTINE || n->kind == N_BLOCK)
    {
        for (i = 0; i < n->nkids; i++)
        {
            collect_routines(lw, n->kids[i], depth);
        }
    }
}

/* A name that other modules see is written into the assembly text as it is, in upper
 * case; nd500-as tells upper from lower case, so it cannot be taken for a register or an
 * instruction (checked: labels B, R1, W1 are plain symbols). The only names of ours in
 * upper case are the jump targets Ln and Mn of the ND-500 back end: such a name cannot be
 * exported or imported yet. */
/* Found later, and it limits the sentence above: nd500-as does NOT keep every name in
 * capitals apart from its own words. A name that starts with a capital L, is neither
 * defined nor declared .globl in the file and has + or - beside it ends the assembler with
 * a segmentation fault (BUGS.md C3; docs/measurements/backend-2026-10-11.md section 4).
 * The emitter declares every imported name with .globl for that reason (emit_unit in
 * src/planc/be-nd500/emit.c). Which other capital names the assembler treats in a way of its
 * own is not known. */
static void check_link_name(lowerer *lw, const fe_node *at, const char *name)
{
    const char *p = name + 1;
    if ((name[0] != 'L' && name[0] != 'M') || !*p)
    {
        return;
    }
    while (*p >= '0' && *p <= '9')
    {
        p++;
    }
    if (!*p)
    {
        refuse(lw, at, "EXPORT or IMPORT of a name like L1 or M1");
    }
}

/* EXPORT name { , name } of a module (M-014): the names, as written, and what is refused. */
static void lower_exports(lowerer *lw, const fe_node *module)
{
    planc_result *res = lw->res;
    uint32_t i;
    uint32_t k;

    /* EXPORT name { , name } (M-014): the names, as written */
    /* Refused here, each because nothing was measured for it (CP 13;
     * docs/measurements/backend-2026-10-11.md 1.11): EXPORT with ALIAS (which name the
     * real compiler writes into the DEF group), IMPORT (SYSTEM) and IMPORT (COMMON)
     * (common blocks: BUGS.md N3 on the linker side), and a module inside a module.
     * Each needs one probe with the real compiler's NRF read with nrfdump before it is
     * built. */
    for (i = 0; i < module->nkids; i++)
    {
        if (module->kids[i]->kind == N_EXPORT)
        {
            lw->nexports += module->kids[i]->nkids;
        }
    }
    lw->exports = fe_alloc(res, (lw->nexports + 1) * sizeof *lw->exports);
    lw->export_alias = fe_alloc(res, (lw->nexports + 1) * sizeof *lw->export_alias);
    lw->export_first = fe_alloc(res, (lw->nexports + 1) * sizeof *lw->export_first);
    lw->export_sys = fe_alloc(res, lw->nexports + 1);
    memset(lw->export_sys, 0, lw->nexports + 1);
    lw->nexports = 0;
    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *ex = module->kids[i];
        if (ex->kind != N_EXPORT)
        {
            continue;
        }
        for (k = 0; k < ex->nkids; k++)
        {
            /* name [ ALIAS 'x' { OR 'y' } ] (parse_export): one text is kept; a list is
             * the plain name in G's object (QH01), so it keeps none */
            uint32_t t = ex->kids[k]->tok;
            const char *alias = NULL;
            lw->export_first[lw->nexports] = NULL;
            if (t + 2 < res->ntokens && res->tokens[t + 1].kind == PLANC_TOK_KEYWORD &&
                res->tokens[t + 1].sub == (int)PLANC_KW_ALIAS &&
                res->tokens[t + 2].kind == PLANC_TOK_STRING)
            {
                const planc_token *after = t + 3 < res->ntokens ? &res->tokens[t + 3] : NULL;
                int list = after && ((after->kind == PLANC_TOK_OP && after->sub == (int)PLANC_OP_OR) ||
                                     (after->kind == PLANC_TOK_IDENT && strcmp(after->text, "OR") == 0));
                alias = list ? NULL : res->tokens[t + 2].text;
                lw->export_first[lw->nexports] = res->tokens[t + 2].text;
            }
            /*
             * EXPORT (SYSTEM) name: THE LINK NAME IS '#' + THE NAME
             *
             * Rule: a name exported with (SYSTEM) and no ALIAS of its own is defined
             *   for the loader as "#NAME", and every use of it goes through that name.
             * Evidence: PLANC-500 G, tests/oracle/exp QK18 ("EXPORT (SYSTEM) xs" of an
             *   INTEGER): (DDF,0 #XS=#DCLC), and "1 =: xs" and the OUTPUT reach it by
             *   (DRF,0) #XS.
             * Limit: a data-element only; an exported routine with (SYSTEM), and
             *   (SYSTEM) with an ALIAS, were not measured and are refused
             *   (link_alias_of).
             */
            if ((ex->flags & NF_SYSTEM) && !lw->export_first[lw->nexports])
            {
                const char *nm = res->tokens[t].text;
                char *hash = fe_alloc(res, strlen(nm) + 2);
                size_t c;
                hash[0] = '#';
                for (c = 0; nm[c]; c++)
                {
                    hash[c + 1] = (char)toupper((unsigned char)nm[c]);
                }
                hash[c + 1] = 0;
                alias = hash;
                lw->export_sys[lw->nexports] = 1;
            }
            else if (ex->flags & NF_SYSTEM)
            {
                refuse(lw, ex, "EXPORT (SYSTEM) with an ALIAS (not measured)");
            }
            lw->export_alias[lw->nexports] = alias;
            lw->exports[lw->nexports++] = res->tokens[t].text;
            check_link_name(lw, ex, res->tokens[ex->kids[k]->tok].text);
        }
    }
}

/* 1 when a node under n, other than the declaration `decl` itself, names the symbol y. */
static int tree_names_sym(const fe_node *n, const fe_node *decl, const fe_sym *y)
{
    uint32_t k;
    if (!n)
    {
        return 0;
    }
    if (n != decl && n->sym == y)
    {
        return 1;
    }
    for (k = 0; k < n->nkids; k++)
    {
        if (tree_names_sym(n->kids[k], decl, y))
        {
            return 1;
        }
    }
    return 0;
}

/*
 * IMPORT (SYSTEM) AND IMPORT (COMMON)
 *
 * Rule: an IMPORT (SYSTEM) or IMPORT (COMMON) of data-elements that the module never uses
 *   writes nothing: the object is the module without that IMPORT (lower_imports gives such
 *   an IMPORT no entry).
 * Evidence: tests/oracle exp/QJ05 ("IMPORT (COMMON) INTEGER : cc") and exp/QK17
 *   ("IMPORT (SYSTEM) INTEGER : ss"), neither used: PLANC-500 G's objects hold no REF, DRF
 *   or common record, byte for byte the program without the line (gap list row 24).
 * Limit - REFUSED by name: such an IMPORT whose data-element is used, or one that names a
 *   routine. What G writes for them (a common block, a system name) is not measured. The
 *   ND-100 (PLANC-100 F not measured) and the host back end refuse every such IMPORT.
 * The link names imported are checked for every IMPORT.
 */
static void check_imports(lowerer *lw, const fe_node *module)
{
    uint32_t i;
    uint32_t k;

    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *im = module->kids[i];
        if (im->kind == N_IMPORT && (im->flags & NF_SYSTEM))
        {
            lw->unit->system_import = 1; /* the host back end refuses it (emit_c.c) */
            if (lw->res->opt.data_layout == 100)
            {
                /* PLANC-100 F not measured */
                refuse(lw, im, "IMPORT (SYSTEM) and IMPORT (COMMON) on the ND-100");
                continue;
            }
            for (k = 0; k < im->nkids; k++)
            {
                const fe_node *d = im->kids[k];
                if (d->kind != N_DECL || !d->sym || tree_names_sym(module, d, d->sym))
                {
                    refuse(lw, im,
                           "IMPORT (SYSTEM) and IMPORT (COMMON) of a data-element that is "
                           "used, or of a routine");
                    break;
                }
            }
        }
    }
    for (i = 0; i < module->nkids; i++)
    {
        if (module->kids[i]->kind == N_IMPORT)
        {
            for (k = 0; k < module->kids[i]->nkids; k++)
            {
                if (module->kids[i]->kids[k]->sym)
                {
                    check_link_name(lw, module->kids[i]->kids[k],
                                    module->kids[i]->kids[k]->sym->name);
                }
            }
        }
    }
}

/* The routines of one IMPORT ( ROUTINE ... : name ): each is called under its name. */
static void collect_imported_routines(lowerer *lw, const fe_node *n)
{
    uint32_t k;

    for (k = 0; k < n->nkids; k++)
    {
        const fe_node *r = n->kids[k];
        rinfo *ri;
        ir_routine *out;
        if (r->kind != N_ROUTINE || !r->sym || !r->sym->type)
        {
            continue;
        }
        ri = &lw->rinfos[lw->nrinfos++];
        out = &lw->unit->routines[lw->unit->nroutines++];
        memset(ri, 0, sizeof *ri);
        memset(out, 0, sizeof *out);
        ri->sym = r->sym;
        ri->node = r;
        ri->ir = out;
        out->name = r->sym->name;
        out->alias = alias_of(lw, r->sym);
        out->external = 1;
        out->in_slot = -1;
        lay_out_signature(lw, r->sym->type, frame_head(lw), &ri->sig);
        out->in_size = ri->sig.in_size;
        out->out_size = ri->sig.out_size;
        out->in_real = ri->sig.in_real;
        out->out_real = ri->sig.out_real;
        out->standard = ri->sig.standard;
        out->reference = ri->sig.reference;
        out->no_kret = ri->sig.no_kret;
    }
}

/* MODULEs nested in a module (RM ND-60.117.5 p.220). How PLANC-500 G compiles them, read
 * from the six probes K4P210, MOD08, QL20, QL21, QM18, QO11 (tests/oracle/dcl; listings and
 * objects in docs/measurements/cross-compiler-gaps-2026-12-17.md, row 10): the object is
 * that of ONE module. One BEG and one END; the data-elements and the routines of the nested
 * modules lie in the one data area and the one program area of the outer module, in the
 * order of the source, as if their ENDMODULE and MODULE lines were not there (MOD08: the
 * nested module's q at data 0B, the outer stack after it at 4B). An EXPORT in a nested
 * module writes no name into the object (QL20, QL21: no DEF for r1 or its ALIAS). An IMPORT
 * in a nested module of a routine another nested module exports is a call inside the
 * object (QL20, QL21: CALL #PCLC+offset, no REF).
 *
 * flatten_module gives such a list: the kids of `module` with every nested module's kids
 * put in its place, its EXPORT statements left out and its IMPORT statements kept aside in
 * lw->inner_imports (resolve_inner_imports). NULL: `module` has no nested module. */
static uint32_t flat_count(const fe_node *module)
{
    uint32_t i;
    uint32_t n = 0;
    for (i = 0; i < module->nkids; i++)
    {
        n += module->kids[i]->kind == N_MODULE ? flat_count(module->kids[i]) : 1;
    }
    return n;
}

static void flat_fill(lowerer *lw, const fe_node *module, int nested, fe_node **out,
                      uint32_t *n)
{
    uint32_t i;
    for (i = 0; i < module->nkids; i++)
    {
        fe_node *k = module->kids[i];
        if (k->kind == N_MODULE)
        {
            if ((k->flags & NF_REAL_DOUBLE) != (module->flags & NF_REAL_DOUBLE))
            {
                /* not measured: a nested module with another REAL precision */
                refuse(lw, k, "a nested module with a REAL precision of its own");
            }
            flat_fill(lw, k, 1, out, n);
        }
        else if (nested && k->kind == N_EXPORT)
        {
            continue; /* QL20, QL21: no name in the object */
        }
        else if (nested && k->kind == N_IMPORT)
        {
            lw->inner_imports[lw->ninner_imports++] = k;
        }
        else
        {
            out[(*n)++] = k;
        }
    }
}

static const fe_node *flatten_module(lowerer *lw, const fe_node *module)
{
    uint32_t i;
    uint32_t n = 0;
    uint32_t total;
    fe_node *flat;

    for (i = 0; i < module->nkids; i++)
    {
        if (module->kids[i]->kind == N_MODULE)
        {
            break;
        }
    }
    if (i == module->nkids)
    {
        return NULL;
    }
    total = flat_count(module);
    flat = fe_alloc(lw->res, sizeof *flat);
    *flat = *module;
    flat->kids = fe_alloc(lw->res, (total + 1) * sizeof *flat->kids);
    lw->inner_imports = fe_alloc(lw->res, (total + 1) * sizeof *lw->inner_imports);
    flat_fill(lw, module, 0, flat->kids, &n);
    flat->nkids = n;
    flat->capkids = total + 1;
    return flat;
}

/* The data-elements an IMPORT of a nested module names. Measured (K4P210): the outer
 * module imports x and the nested one imports it again - the name is the outer module's
 * x, nothing more is written into the object. A data-element the IMPORT names that is no
 * data-element the outer module imports is not measured and is refused. */
static void resolve_inner_data_imports(lowerer *lw)
{
    size_t i;
    uint32_t k;
    size_t v;
    for (i = 0; i < lw->ninner_imports; i++)
    {
        const fe_node *im = lw->inner_imports[i];
        if (im->flags & NF_SYSTEM)
        {
            refuse(lw, im, "IMPORT (SYSTEM) and IMPORT (COMMON)");
            continue;
        }
        for (k = 0; k < im->nkids; k++)
        {
            const fe_node *d = im->kids[k];
            if (d->kind != N_DECL || !d->sym)
            {
                continue; /* a routine: resolve_inner_routine_imports */
            }
            for (v = 0; v < lw->unit->nvars; v++)
            {
                if (lw->unit->vars[v].external && lw->unit->vars[v].name &&
                    strcmp(lw->unit->vars[v].name, d->sym->name) == 0)
                {
                    break;
                }
            }
            if (v == lw->unit->nvars ||
                lw->nagain >= sizeof lw->again / sizeof lw->again[0])
            {
                refuse(lw, d,
                       "IMPORT in a nested module of a data-element the outer module does "
                       "not import");
                continue;
            }
            lw->again[lw->nagain].sym = d->sym;
            lw->again[lw->nagain++].var = v;
        }
    }
}

/* The routines an IMPORT of a nested module names. Measured (QL20, QL21): a routine with
 * its body in another nested module of the same object; the call goes to it inside the
 * object. Any other routine (one the outer module imports, one of no module here) is not
 * measured and is refused. */
static void resolve_inner_routine_imports(lowerer *lw)
{
    size_t i;
    uint32_t k;
    size_t r;
    for (i = 0; i < lw->ninner_imports; i++)
    {
        const fe_node *im = lw->inner_imports[i];
        for (k = 0; k < im->nkids; k++)
        {
            const fe_node *d = im->kids[k];
            if (d->kind != N_ROUTINE || !d->sym)
            {
                continue;
            }
            for (r = 0; r < lw->nrinfos; r++)
            {
                if (!lw->rinfos[r].ir->external && lw->rinfos[r].sym &&
                    lw->rinfos[r].node && lw->rinfos[r].node->nkids &&
                    strcmp(lw->rinfos[r].sym->name, d->sym->name) == 0)
                {
                    break;
                }
            }
            if (r == lw->nrinfos)
            {
                refuse(lw, d,
                       "IMPORT in a nested module of a routine that no other module of "
                       "this object has");
                continue;
            }
            /* a second entry for the same routine: the name of the IMPORT means it */
            lw->rinfos[lw->nrinfos] = lw->rinfos[r];
            lw->rinfos[lw->nrinfos].sym = d->sym;
            lw->rinfos[lw->nrinfos].node = d;
            lw->nrinfos++;
        }
    }
}

/* One module of the source file. */
static ir_unit *lower_module(planc_result *res, const fe_node *module, int *failed)
{
    lowerer lws;
    lowerer *lw = &lws;
    uint32_t i;
    uint32_t nroutines;
    const fe_node *flat;

    memset(lw, 0, sizeof *lw);
    lw->res = res;
    lw->loop_exit = -1;
    lw->real_double = (module->flags & NF_REAL_DOUBLE) != 0;
    lw->unit = fe_alloc(res, sizeof *lw->unit);
    memset(lw->unit, 0, sizeof *lw->unit);
    lw->unit->module = res->tokens[module->tok + 1].text;
    lw->unit->two_bank = res->two_bank;

    /* nested modules: one module of the outer one's name (flatten_module) */
    flat = flatten_module(lw, module);
    if (flat)
    {
        lw->unit->nested_modules = 1; /* the host and the ND-100 refuse it (ir.h) */
        nroutines = count_routines(module, 0); /* the IMPORTs of the nested ones too */
        module = flat;
    }
    else
    {
        nroutines = count_routines(module, 0);
    }

    lower_exports(lw, module);
    if (module->flags & NF_LIBRARY_MODE)
    {
        /* $LIBRARY-MODE ON over this outer module (parse.c, directives.inc). PLANC-500 G
         * writes one LIB group per exported name in front of the module's definitions
         * (probe CMD11: BEG, DMO, LIB SHARED, DDF SHARED); our object (nd500-as a.out)
         * has no place for a LIB group, so a module that exports is refused (BUGS.md
         * B32). With nothing exported G writes no mark and the object is the one
         * without the command (CMD06, CMD28, QG13). Nested modules under the command
         * were not measured. */
        if (lw->nexports > 0)
        {
            refuse(lw, module,
                   "$LIBRARY-MODE ON for a module that exports (a library mark in the object)");
        }
        else if (lw->unit->nested_modules)
        {
            refuse(lw, module, "$LIBRARY-MODE ON for nested modules (not measured)");
        }
        lw->unit->library_mode = 1;
    }
    if (module->flags & NF_SQUEEZE)
    {
        lw->unit->squeeze = 1; /* only the host back end reads it (it refuses) */
    }
    if (lw->res->bool2)
    {
        lw->unit->bool2 = 1; /* only the host back end reads it (it refuses) */
    }
    {
        size_t k;
        for (k = 0; k < lw->nexports; k++)
        {
            if (lw->export_first[k])
            {
                lw->unit->export_alias = 1;
            }
        }
        if (lw->res->predecl_alias)
        {
            lw->unit->export_alias = 1;
        }
    }
    check_imports(lw, module);
    lower_data(lw, module);
    resolve_inner_data_imports(lw);

    /* room for the six library routines of the file standard routines (lower_file_call) */
    lw->unit->routines = fe_alloc(res, (nroutines + 7) * sizeof *lw->unit->routines);
    lw->rinfos = fe_alloc(res, (nroutines + 1) * sizeof *lw->rinfos);
    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *n = module->kids[i];
        if (n->kind == N_ROUTINE)
        {
            collect_routines(lw, n, 0);
        }
        else if (n->kind == N_IMPORT)
        {
            /* IMPORT ( ROUTINE ... : name ): a routine of another module, called under
             * its name with the same parameter layout (CP 1.6, 3.3) */
            collect_imported_routines(lw, n);
        }
    }
    resolve_inner_routine_imports(lw);
    for (i = 0; i < module->nkids; i++)
    {
        const fe_node *r = module->kids[i];
        rinfo *ri;
        if (r->kind != N_ROUTINE || !r->nkids) /* a predeclaration has no body */
        {
            continue;
        }
        for (ri = lw->rinfos; ri < lw->rinfos + lw->nrinfos; ri++)
        {
            if (ri->node == r)
            {
                break;
            }
        }
        if (ri < lw->rinfos + lw->nrinfos)
        {
            lower_routine(lw, ri);
        }
    }
    if (lw->failed)
    {
        *failed = 1;
    }
    return lw->unit;
}

const ir_unit *planc_lower(planc_result *res)
{
    const fe_node *root = res->root;
    ir_unit *first = NULL;
    ir_unit *last = NULL;
    uint32_t i;
    size_t d;
    int failed = 0;

    for (d = 0; d < res->ndiags; d++)
    {
        if (res->diags[d].severity == PLANC_SEV_ERROR)
        {
            return NULL; /* a program in error is not compiled */
        }
    }
    if (!root)
    {
        return NULL;
    }
    /* Compiler commands the front end took and this compiler does not carry out (a "$*"
     * line, $LIBRARY-MODE ON ...; the list and the evidence per command:
     * directives.inc, command). Each fails the compile by name; none is dropped. */
    {
        const fe_refusal *r;
        for (r = res->refused; r; r = r->next)
        {
            char msg[200];
            snprintf(msg, sizeof msg, "not compiled yet: %s", r->what);
            fe_diag(res, PLANC_SEV_ERROR, PLANC_D_NOT_SUPPORTED_YET, 0, &r->at, msg);
            failed = 1;
        }
    }
    for (i = 0; i < root->nkids; i++)
    {
        if (root->kids[i]->kind == N_MODULE)
        {
            ir_unit *u = lower_module(res, root->kids[i], &failed);
            if (last)
            {
                last->next = u;
            }
            else
            {
                first = u;
            }
            last = u;
        }
    }
    return failed ? NULL : first;
}
