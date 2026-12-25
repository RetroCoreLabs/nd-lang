/*
 * emit100.c - the ND-100 back end: the intermediate form to assembly text for nd100-as.
 *
 * The object goes through nd100-as, then src/ndtools/brf (aout2brf) and is loaded by the real
 * BRF-LINKER with the real library PLANC-1BANK (docs/be-nd100/design.md).
 *
 * EVERY INSTRUCTION SEQUENCE BELOW WAS READ FROM CODE THE REAL PLANC-100 F WROTE. "PT n" is
 * a section of docs/be-nd100/emitter-patterns.md, which shows the listing lines; the
 * probes are tests/oracle100/HELLO, N100A, N100B, N100C, N100D. Where the real compiler has
 * a shorter form that depends on what it remembers to be in a register (it does not load A
 * again when A still holds the value), the rule is in emit100_regs.inc, with the tables of
 * docs/be-nd100/byte-rules.md ("BR n"); for data-elements of the module this back end
 * remembers what the real compiler remembers.
 *
 * THE ND-100 IS NOT A SMALL ND-500. Measured on PLANC-100 F with the same sources
 * (docs/be-nd100/nd100-vs-nd500.md); nothing learnt on the ND-500 may be taken over here
 * without a probe on PLANC-100:
 *   - INTEGER is 16 bits; a constant, a start value or a range bound that does not fit
 *     is cut to its low 16 bits with no message (section 3.1);
 *   - INTEGER1, BYTE and ranges that fit a byte are NOT cut to one byte: the same sums
 *     give a full 16-bit value (3.3);
 *   - an ERRETURN nobody handles ends the program with "NO ROUTINEERROR HANDLER,
 *     ERRETURN=nnnnnnB" (3.4); on the ND-500 the program goes on;
 *   - 10 / 0 is 0, and an ON OVERFLOW handler DOES run for it and for 32767 + 1 (3.5);
 *   - a CASE over a range without ELSE that does not name every value is an ERROR, and
 *     a FOR range that runs downwards a warning (section 2). Both are the front end's
 *     to say.
 * WHAT IS NOT WRITTEN AT ALL: a BPUN file. The word BPUN stood in no file of these
 * folders when this was written (the comment audit of 2026-10-12); that BPUN is wanted
 * as an output is unverified here. BRF comes from src/ndtools/brf, :PROG from the real BRF-LINKER.
 *
 * WHAT IS COVERED - everything else is refused with a message, nothing is left out
 * silently:
 *   data     module-level data-elements that have a place (src/planc/fe/layout.inc, the ND-100
 *            row), with their start values; all in one area with the code, data first
 *            (PT 1: a one-bank program)
 *   code     the main program with INISTACK; stores into INTEGER data-elements of the
 *            module; + - * / and the unary minus on 16-bit values; IF and DO / WHILE
 *            through the relations = >< < > <= >=; GO; OUTPUT of a 16-bit integer or an
 *            integer constant, and of a text (a literal or a BYTES data-element)
 *   routines (emit100_routines.inc; docs/be-nd100/routine-patterns.md) routines other
 *            than the main program with 5ENTR / 5LEAV; one-word value, WRITE and READ
 *            WRITE parameters; the in-value and @; the out-value and RETURN; ERRETURN;
 *            locals of one word, in the main program too; calls as statements and
 *            inside expressions, arguments and the number of OUTPUT, with the word for
 *            the error exit after each
 *   loops    FOR over one range, up and with REVERSE (loop_step in
 *            emit100_routines.inc; routine-patterns.md 7)
 *   no sign  relations with an enumeration, a BYTE or a RANGE that is never negative
 *            (cond_jump: MLST, MGRE); division of two such values by a constant or a
 *            data-element (binary: SWAP CLD SA DD; routine-patterns.md 8)
 *   BOOLEAN  (emit100_data.inc; docs/be-nd100/data-patterns.md 1) a relation, NOT, AND
 *            and OR as a value; a BOOLEAN data-element, parameter, value or call as a
 *            condition; AND / OR / NOT in a condition; OUTPUT of a BOOLEAN
 *   arrays   (emit100_data.inc; data-patterns.md 2) elements of INTEGER arrays and of
 *            BYTES of the module, through X; array and BYTES parameters with their
 *            three-word descriptors; texts as BYTES arguments
 *   records  (emit100_rec.inc; docs/be-nd100/record-patterns.md) components of a record
 *            of the module, behind a pointer and of a record parameter, through X, which
 *            is remembered; ADDR, IND, NIL; record parameters, in-values and out-values;
 *            a record stored into a record; arrays of INTEGER1, INTEGER2, BOOLEAN and
 *            pointers; two dimensions; FORCE of an address
 *   modules  (emit100_mod.inc; docs/be-nd100/module-patterns.md) EXPORT and IMPORT of
 *            data-elements, arrays and routines; a module without a main program; names
 *            cut to seven characters
 *   moves    (emit100_move.inc; docs/be-nd100/move-patterns.md) a text or BYTES moved
 *            into BYTES: 5MOVE
 *   indexes  (emit100_idx.inc; docs/be-nd100/data-patterns.md 2.10) X remembered as an
 *            index; MOD; OUTPUT of a 16-bit number without sign
 *   pairs    (emit100_pair.inc; docs/be-nd100/pair-patterns.md) an operator or a
 *            relation with an array element as an operand: both operands described
 *            first, A and X saved only when a line is about to change them
 *   32 bits  (emit100_long.inc; docs/be-nd100/long-patterns.md) INTEGER4 and wide
 *            ranges in the pairs A,D and L,T: load, store, + - and the minus, relations,
 *            * / MOD through 5IMU, 5IDV, 5IMOD, to and from 16 bits, parameters, values,
 *            locals, array elements, record components, OUTPUT; the pair remembered
 *
 *   NOT, ABS, SHIFT, **  (emit100_shift.inc; docs/measurements/shift-abs-pow-2026-10-18.md)
 *            on 16 and on 32 bits: COPY CM1, a jump over the minus, the shift word with the
 *            count in the instruction or made into one in T and executed (EXR ST), the
 *            library routines 5IXI and 5DIXDI
 *
 * REFUSED, each with its own message: ++ and -- on 32-bit values (BUGS.md nd100 D20);
 * STANDARD; routines
 * inside routines; INISTACK outside the main program; arrays of
 * records, arrays and BYTES inside a record (BUGS.md nd100 D15), arrays declared inside
 * a routine, BYTES with a negative odd
 * lowest index (BUGS.md nd100 D13); XOR between BOOLEANs; FOR over a list of values
 * or an array; CASE; ON handlers; a component or ADDR of an imported record (D17);
 * everything else of ir.h.
 *
 * THE LIMITS, each open in BUGS.md, section "nd100":
 *   D1  (closed) THE REGISTER MEMORY: A, T, X and the STZ memory, for data-elements of
 *       the module and for the words of the frame, the register forms (RADD SA DA, RADD
 *       ST DA, COPY AD1 ST DA, COPY SA DX), the comparisons with 0 and the lists of
 *       address words are the real compiler's (emit100_regs.inc; byte-rules.md). A later
 *       change must not "fix" one probe by its name or shape, and must never make the
 *       memory change what a program computes: it forgets at everything it does not
 *       know.
 *   D9  two corners of the list rule that no probe reached (byte-rules.md 2.6).
 *   D12 (fixed) "c / c" with c in A: the real compiler divides by 0 and ours copies it
 *       (binary_div; probes RC03, RC04).
 *   D22 (closed) a part between constants never comes here as an operation: the front
 *       end works it out as PLANC-100 F does (src/planc/fe/fold100.inc; fold_constants in
 *       lower.c), and what comes is the one constant. What this file does with a
 *       constant 0 beside a value ("a + 0") is in binary().
 *   D25 (fixed) a division between constants where PLANC-100 F's own routine is wrong:
 *       the front end runs that routine word by word (fold100_div; probe KGJ).
 *   D2  of routines only one-word values are done (see REFUSED above); the frame is laid
 *       out per machine by the front end (lower.c, "THE FRAME PER MACHINE").
 *   D3  the eight zero words in front of the main program are written because the real
 *       compiler writes them; what uses them is not known.
 *
 * HOW THE TEXT IS LAID OUT. Every instruction of this subset is one word. An instruction
 * reaches a data-element, a library routine or a constant that does not fit the
 * instruction only through a word nearby (PT 2): "lda i Lp3" with "Lp3: .word Lv1" at most
 * 127 words further on. The real compiler collects those words after the routine and,
 * when the routine is too long for that, in the middle with a jump round them (PT 9). This
 * back end writes the lists where the real compiler writes them: emit100_regs.inc,
 * section 2, has the rules (124 words after the oldest thing on the list, 122 in front of
 * a skip with its jump or a call with its error exit, counted before the two shortenings)
 * and settle() the two passes. A jump whose target is more than 127 words away goes
 * through such a word too: "jmp i Lp7" (PT 9). Every reach is checked at the end on the
 * addresses that are written; what does not reach is refused, never written.
 *
 * NAMES IN THE TEXT. Lv<n> a data-element, Lr<n> the entry of routine n of the module, Lp<n>
 * a word of a list, Ll<n> a label of the intermediate form, Lk<n> the end of a list in the
 * middle, Lt<n> a text; Lp, Ll and Lk count on through the routines of a module. nd100-as keeps
 * names that start with L out of the symbol table. A name of the library is written with
 * an underscore in front (_5INIT): nd100-as cannot read a name that starts with a digit,
 * and aout2brf takes the underscore off (design.md 4.1).
 */
#include "emit100.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The stack element of a routine, from the B register (RM Appendix D 0.2; PT 3):
 * FREES at B-176B; the first word the routine may use for itself at B-172B. */
#define B_FREES (-126) /* -176B */
#define B_FIRST (-122) /* -172B */
/* A new stack element starts where FREES points; its word 6 is the first parameter, the
 * callee's B-172B (PT 5). */
#define X_PARAM 6
/* The reach of an instruction's displacement: -128 .. 127 words from the instruction. */
#define REACH 127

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

typedef enum
{
    IT_INSN,
    IT_REF,
    IT_JUMP,
    IT_LABEL,
    IT_BREAK,
    IT_FRAME
} item_kind;

/* One line of the routine being built. Every kind but IT_LABEL and IT_BREAK is one word. */
typedef struct
{
    item_kind kind;
    char op[36]; /* IT_INSN: the whole instruction; IT_REF: what stands in front
                               of the operand ("lda i") */
    int n;       /* IT_REF: index into contents; IT_JUMP, IT_LABEL: the label */
    int is_long; /* IT_JUMP: goes through a word of a list */
    int call;    /* IT_JUMP: 1 = "jpl", a routine that calls itself; the label
                               is the routine's entry (emit100_routines.inc, call_routine) */
    int entry;   /* IT_REF and long IT_JUMP: the placed word it uses */
    int64_t addr;
    /* emit100_regs.inc, section 2 */
    int64_t addr1; /* the address in the first pass */
    int placed;    /* the first pass has come to this line */
    int forward;   /* IT_REF: it uses a word that is written after it */
    int gone;      /* the skip of a comparison with 0 that became a jump on A */
    int lone;      /* 1 + the Lk number of a list with no word in it that is
                               written in front of this line: only its jump */
    char jax[4];   /* IT_JUMP after such a skip: "jap", "jan", "jaz" or "jaf" */
    /* emit100_long.inc, long_const_add: the two words of ONE constant pair used by two
     * instructions */
    int half;  /* IT_REF: 1 = the instruction takes the SECOND word of a pair */
    int pdist; /* IT_REF: the operand is written "Lp-.", the distance from P to the word:
                               an instruction with ",b" (nd100-as takes the operand of ",b"
                               as the displacement itself; emit100_asm.inc) */
    int share; /* IT_REF: 1 + the line whose word this one uses too; 0: none */
    int asm_data; /* IT_REF: a "$* JPL n" with a data-element n: its word of the list is
                               the address of n, shared like any other (emit100_asm.inc;
                               ref_kind) */
    int asm_call; /* IT_REF: a "$* LDA r" with a routine r (JMP I): its word of the list is
                               the one the calls of r use (emit100_asm.inc; ref_kind) */
    int on_a;  /* IT_JUMP: `jax` is the instruction itself, a jump on A that
                               was never a skip and a jump (long_cond_jump) */
    int near;  /* IT_JUMP: a jump inside one relation of 32-bit values, to
                               the instruction behind its last jump: no word of a list
                               is kept for it (pool_first in emit100_regs.inc) */
    int ahead; /* the first line of the skips and jumps of a relation between
                               32-bit values, or the LDA of a REAL8 copy loop: the words
                               that must be free in front of the next list (P5 in
                               emit100_regs.inc); 0: the plain rule */
    int errw;  /* IT_JUMP with `call`: the word behind a call under an ON
                               ROUTINEERROR handler, "JPL handler" (emit100_on.inc,
                               error_exit) - not a call of its own */
    int older; /* IT_REF that put a NEW word on the list: 1 + the word of the
                               same address that was written before it and was too far
                               in the first pass (pool_aim in emit100_regs.inc); 0: none */
    int aaa;   /* IT_INSN: the first "AAA" of the entry code of the arrays of
                               the routine; its number is where the elements start, known
                               when the routine is finished (emit100_arrays.inc) */
    uint32_t dbgline; /* -g: the source line of the statement whose first line this is
                               (a `.stabn 68` entry is written in front of it); 0: none */
} item;

/* What a word of a list holds: one or two ".word" operands. */
typedef struct
{
    char text[4][28]; /* three words: a REAL literal (content_of3); four: the 55-bit form of
                         a REAL literal for OUTPUT (content_of4) */
    int words;
    int64_t placed1;        /* emit100_regs.inc: first-pass address of the last word */
    int64_t ghosts1;        /* the words left out of lists that stood in front of that
                               word in the first pass (pool_write, pass1.ghosts) */
    const ir_var *bound_of; /* not NULL: the word is the highest index of this array, for
                               its descriptor as an argument (bound_word) */
    int placed_entry;       /* written for it, and 1 + that word's number; 0: none */
    const char *cname;      /* not NULL: the number is a CONSTANT of the source, this name;
                               all its users take ONE word (named_word) */
    const ir_var *tvar;     /* with cname: a stand-in data-element that T is known to hold
                               behind "LDT" of this word (content_var, regs_ref) */
    int equiv;              /* the address of a data-element named through its n-th
                               equivalence (ir.h, ir_expr.equiv); 0: by its own name or
                               no address. A word of its own per name (content_of_name) */
} content;

/* A word (or pair) of a list, placed. */
typedef struct
{
    int content; /* index into contents, or -1 - label: a jump target */
    int label;
    int64_t first_ref; /* address of the first instruction that uses it */
    int64_t addr;      /* where it is written */
    int after_item;    /* written in front of this item (a break), or -1: at the end */
    int skip_label;    /* the Lk label of the list it is in, -1 at the end */
    /* emit100_regs.inc, section 2 */
    int kind;        /* K_ONE, K_VAR, K_CALL, K_JUMP, K_BACK */
    int64_t created; /* first-pass address of the instruction that put it on the list */
    int user;        /* K_JUMP: the line of the jump */
    int64_t addr1;   /* where the first pass wrote it */
    int written;     /* the first pass wrote it */
    int dropped;     /* K_JUMP: written, then not needed: the jump is short */
    int resolved;    /* K_JUMP: the target has come */
    int ghost;       /* K_JUMP: the jump uses an older, written word of its label (P4b);
                               this word is on the list, counts for where the list stands,
                               and is not written unless a later jump needs it */
} entry;

typedef struct
{
    const ir_unit *unit;
    const char *why; /* set once: why the unit is refused */
    /* the library routine that takes the text of statement_output_text: NULL is 5UTBY
     * (OUTPUT); INPUT of a BYTES sets "5INBY" for its call (emit100_input.inc) */
    const char *text_lib;
    /* 1 while the value of an INPUT may be made: the statement is "INPUT(...) =: v" with v
     * a 16-bit data-element of the module (emit100_input.inc, input_value) */
    int io_value_ok;
    uint32_t line;   /* the source line of the statement being compiled, 0: none */

    char *out; /* the text */
    size_t len;
    size_t cap;

    item *items;
    size_t nitems;
    size_t capitems;
    item spare; /* handed out by new_item when memory is short, so callers can finish */
    content *contents;
    size_t ncontents;
    size_t capcontents;
    entry *entries;
    size_t nentries;
    size_t capentries;
    int64_t *label_addr;
    int nlabels;

    int temps;
    int max_temps; /* frame words in use above B-172B, and the most ever */
    int ntexts;           /* texts written after the routine */
    int nskips;
    int next_entry_name;

    /* routines (emit100_routines.inc) */
    const ir_routine *rt;          /* the routine being built (the main program too) */
    int frame_words;               /* words of its parameters, value word and locals: the
                                   words for values that wait come after them */
    int self_label;                /* the label that stands at its entry; -1 in the main
                                   program */
    int x_frees;                   /* 1: X is known to hold FREES (need_x); part of the
                                   register memory: emit100_regs.inc, regs_x */
    int text_whole;                /* 1 while reca_text_t asks elem_of for index 0 of whole
                                   BYTES inside a record (emit100_data.inc) */
    int text_t;                    /* the B displacement of the word that holds the product
                                   (index times words) of an element of an array of records
                                   whose whole BYTES are the target of a text move, worked out
                                   before the source (text_move, DRT2); 0 when none */
    int block_at;                  /* while an argument of a call is worked out: the X index
                                   of that argument in the new stack element; else 0 */
    /* lp_base, ll_base, lk_base are added to the numbers in the names Lp, Ll, Lk:
       the names of the routines before this one */
    int lp_base;
    int ll_base;
    int lk_base;
    size_t first_text;             /* texts[first_text..] belong to this routine */

    /* the register memory (emit100_regs.inc, section 1) */
    const ir_var *a_var;    /* A is known to hold this data-element, or NULL */
    const ir_var *t_var;    /* T is known to hold this data-element, or NULL */
    const ir_var *z_var;    /* the data-element last set to 0 with STZ, or NULL
                                   (emit100_regs.inc, regs_z) */
    int x_before;           /* what x_frees and z_var were in front of the line that */
    const ir_var *z_before; /* is being made: new_item keeps them for regs_insn,
                                   regs_ref, regs_jump and regs_label */
    char *lab_x;            /* per label: X holds FREES on every jump to it so far */
    int dead;               /* the code being made cannot be reached (after a jump) */
    const ir_var **lab_a;   /* per label: what A holds on every jump to it so far */
    int *lab_n;             /* per label: the jumps to it so far; < 0: joined */
    size_t caplabs;
    /* the control variables of the FOR statements (emit100_regs.inc, ctl_var): the data-
     * elements of the module that are one anywhere in the module, and the words of the
     * frame of routine ctl_rt that are one in it. Built when first asked. */
    char *ctl_mod;            /* per data-element of the unit; NULL: not built */
    char ctl_frame[256];      /* per word of the frame, as regs_frame_word */
    const ir_routine *ctl_rt; /* the routine ctl_frame was built for */

    /* what X holds beside FREES (emit100_rec.inc, rec_x_holds): the address of a record
     * of the module or the value of a pointer. Never trusted as it stands: every use
     * reads the lines written since xk_item again. */
    int xk;                  /* XK_NONE, XK_ADDR, XK_VALUE */
    const ir_var *xk_var;    /* the record, or the pointer (a stand-in for a frame word) */
    size_t xk_item;          /* the line that loaded X */
    const ir_routine *xk_rt; /* the routine that line belongs to */
    struct xload
    {
        size_t item;
        int kind;
        const ir_var *var;
    } *xl; /* every load of X of
                                   the routine so far (rec_x_is), for rec_state_at */
    size_t nxl;
    size_t capxl;

    /* 32-bit values (emit100_long.inc) */
    const ir_var *d_var;    /* the pair A,D is known to hold this 32-bit data-element
                                   (or the stand-in for its first word of the frame), or
                                   NULL: long_regs_insn, long_regs_ref */
    const ir_var *d_before; /* what d_var was in front of the line that is being made */
    const ir_var *f_var;    /* T,A,D is known to hold this REAL data-element
                                   (emit100_real.inc: real_regs_ref), or NULL */
    const ir_var *f_before; /* what f_var was in front of the line that is being made */
    struct lop *lpend;      /* the operand that lives in A or in A,D and has to be put
                                   into a word of the frame before A is used for anything
                                   else (long_free_a), or NULL */
    /* The words for values that wait, by size (temp_get, slot_get): a word that is free
     * is taken again only for a value of the size it was made for. */
    struct
    {
        int words;
        int used;
    } tslots[64];
    int ntslots;
    int tstack[64]; /* temp_get / temp_put: the slots taken, last in first out */
    int ntstack;
    /* Pairs of words that held the left operand of a 32-bit *, / or MOD (the library call
     * 5IMU, 5IDV, 5IMOD) stay taken to the end of the statement; statement() gives them back
     * (long_muldiv; tests/oracle100 QS01 to QS32). */
    int deferred[8];
    int ndeferred;
    int product_temp; /* long_muldiv: the pair that holds the product, 0 if it is in A,D */

    /* an operand of an operator that was DESCRIBED and whose index or value stands in A
     * or in X: it goes into a word of the stack element when a line is about to change
     * that register (emit100_pair.inc, pair_hook). NULL: nothing waits there. */
    struct part100 *pend_a;
    struct part100 *pend_x;
    /* T holds the value of an array element that an XOR or a division used, and has not been
     * saved: it goes into a word of the stack element when a line is about to change T, and
     * is given up at the end of the statement (emit100_pair.inc, pair_hook). pend_t_slot is
     * that word, 0 until it is saved. */
    int pend_t;
    int pend_t_slot;
    /* 1 while the statement is one of the shapes with "++" or "--" as a VALUE that were
     * measured (incr_site); the first value of that kind clears it. A "++" met with 0 here
     * stands in a shape nobody measured and is refused (tests/oracle100 XI01 to XI23). */
    int incr_ok;
    int pow_ok; /* a REAL ** may be worked out: it is the whole value stored (emit100_real.inc) */
    int wide_ok; /* a REAL + - * / with a ** beside it is the whole value stored (real_wide_op) */

    /* ON ROUTINEERROR handlers and the words of the stack element the front end made
     * (emit100_on.inc) */
    int on_force;         /* 1 + the label of the handler in force for the code being
                                   made, 0: none (on_end sets it; error_exit checks it
                                   against what the front end says) */
    int on_depth;         /* 1: the lines being made are the body of a handler */
    int on_assert;        /* the handler being made is an ON ASSERTFALSE one */
    int on_ovf;           /* the handler being made is an ON OVERFLOW one */
    int for_list;         /* the bodies of FOR over a list open round the lines being made
                                   (emit100_on.inc, for_entry) */
    int ovf_force;        /* 1 + the label of the ON OVERFLOW handler in force, 0: none
                                   (ovf_test, emit100_on.inc) */
    int assert_force;     /* 1 + the label of the ON ASSERTFALSE handler in force, 0:
                                   none (ASSERT; emit100_on.inc) */
    const ir_hidden *hid; /* the next word the front end made by itself (ir.h,
                                   ir_hidden) that the statements have not come to yet */
    int max_frame;        /* the most words of the stack element in use at one time:
                                   the count word behind 5ENTR / 5INIT (on_words) */
    /* a routine inside a routine (emit100_routines.inc, emit_sub): the routine whose code
     * is being made - it runs in the frame of em->rt - or NULL */
    const ir_routine *sub;
    /* the waiting words of the routines inside the routine being built: every offset of the
     * front end's frame from `from` on lies `words` words higher (frame_peek); sub_cum is
     * their sum */
    struct
    {
        int64_t from;
        int words;
    } shift[16];
    int nshift;
    int sub_cum;
    /* the arrays declared in the routine (emit100_arrays.inc): in the order of the real
     * compiler, and where each one's elements start, in words from where all of them start */
    /* CASE as a table (emit100_case.inc): the CASE statements whose ENDCASE has not come,
     * the table each one writes, and the end of the compares that are not written */
    const ir_stmt *case_pend[8];
    int case_tab[8];
    int ncase_pend;
    const ir_stmt *case_skip;
    const ir_local_array *arr[128];
    int arr_off[128];
    int narr;      /* how many */
    int arr_words; /* the words of all their elements */
    struct tdum
    {
        const char *name;
        int32_t value;
        ir_var *var;
    } *tdum;
    size_t ntdum;
    size_t captdum; /* the stand-ins of named constants (named_tvar): freed at the end */
    int desc_b;            /* not 0: desc_arg writes the three words of a descriptor into the frame
                                   with STF ,B desc_b, not through X (an array argument of a routine
                                   inside a routine, NR1, NR5) */
    const ir_var *desc_ptr; /* not NULL: desc_arg writes the three words into this array pointer
                                   of the module with STF I (its word), not through X (desc_ptr_store
                                   in emit100_data.inc, tests/oracle100 SW03) */
    int std_depth;        /* call_standard: how many calls of a STANDARD routine are being
                                   built one inside the other; the words an inner one took stay
                                   taken until the outermost is done (NSH) */
    int ptr_arg;           /* 1 while an argument that is a call through a routine pointer
                              is worked out in call_args: its value is the ordinary one in
                              PLANC-100 F (NP6, NV04, NV05, T1204; BUGS.md nd100 D44) */
    int ptr_two;           /* 1 while the statement is a store whose value is a call through
                              a routine pointer with two parameters, alone or the left operand
                              of one operator: F's value is the ordinary one (NV07, NV09 to
                              NV11; statement_incr_flag, call_prelim) */
    int call_kept;         /* call_routine with used == 2: the word of the stack element the
                                   out-value of the call waits in, 0 if it stands in A */
    int fwd_label;         /* 1 + a label of this back end's own that is being put
                                   down and has every jump to it in front of it
                                   (label_fwd in emit100_data.inc); 0: none */
    int pool_base;         /* the words of the parameters, the value word and the
                                   locals: where the words for values that wait start
                                   (slot_get), for the whole routine (on_reset) */
    /* where each word the front end made lies: its byte offset in the front end's frame
     * and the B displacement this back end gave it (emit100_on.inc, on_take) */
    struct
    {
        uint32_t offset;
        int d;
    } hmap[64];
    int nhmap;
    /* -g (nd100_emit_g): the source line entries of the real compiler's `-g` output, the
     * same `.stabs`/`.stabn` forms that ccom writes, which nd100-as turns into line
     * records and nd100-ld -m into a source map. NULL source name: none are written and
     * the text is the one of the plain compile. */
    const char *dbg_src;
    uint32_t dbg_pending; /* the line of the statement that has not made a line yet */
    int dbg_n;            /* the number of the next Lg label */
} emitter;

/* The first thing that could not be compiled, with the source line of the statement it
 * stands in when there is one (ir_stmt.line): a refusal without a place cost a search
 * through 7 000 lines for every one of the chat sources. Only the first refusal is kept. */
static void refuse(emitter *em, const char *why)
{
    static char with_line[400];
    if (em->why != NULL)
    {
        return;
    }
    if (em->line != 0)
    {
        /* a message cut at 399 characters is still readable: the result is not needed */
        (void)snprintf(with_line, sizeof with_line, "%s (source line %" PRIu64 ")", why,
                       (uint64_t)em->line);
        em->why = with_line;
    }
    else
    {
        em->why = why;
    }
}

/* Refuses the unit when a text written with snprintf (`written` is its return value) did not
 * fit the `size` bytes of its place: a cut name or instruction would be wrong code. */
static void check_fit(emitter *em, int written, size_t size)
{
    if (written < 0 || (size_t)written >= size)
    {
        refuse(em, "a text longer than its place (a fault of the ND-100 back end)");
    }
}

/* Sets the jump-on-A form (item.jax) of the line last made. Does nothing when there is no line
 * (memory ran short and the unit is refused). */
static void set_last_jax(emitter *em, const char *jax)
{
    item *last;
    if (em->nitems == 0)
    {
        return;
    }
    last = &em->items[em->nitems - 1];
    check_fit(em, snprintf(last->jax, sizeof last->jax, "%s", jax), sizeof last->jax);
}

/* Makes room for `need` elements of `elem` bytes and returns the (possibly moved) array.
 * When memory is short it refuses the unit ("out of memory") and returns NULL; the old
 * array stays with the caller and `*cap` is not changed. */
static void *grow(emitter *em, void *p, size_t *cap, size_t need, size_t elem)
{
    void *bigger;
    size_t newcap;
    if (need <= *cap)
    {
        return p;
    }
    newcap = (need * 2) + 16;
    bigger = realloc(p, newcap * elem);
    if (bigger == NULL)
    {
        refuse(em, "out of memory");
        return NULL;
    }
    *cap = newcap;
    return bigger;
}

static void out(emitter *em, const char *fmt, ...)
{
    va_list ap;
    int n;
    char *bigger = (char *)grow(em, em->out, &em->cap, em->len + 256, 1);
    if (bigger == NULL)
    {
        return;
    }
    em->out = bigger;
    va_start(ap, fmt);
    n = vsnprintf(em->out + em->len, 256, fmt, ap);
    va_end(ap);
    if (n >= 256)
    { /* a longer line: make room for all of it and write it again */
        bigger = (char *)grow(em, em->out, &em->cap, em->len + (size_t)n + 1, 1);
        if (bigger == NULL)
        {
            return;
        }
        em->out = bigger;
        va_start(ap, fmt);
        n = vsnprintf(em->out + em->len, (size_t)n + 1, fmt, ap);
        va_end(ap);
    }
    if (n > 0)
    {
        em->len += (size_t)n;
    }
}

/* The decimal number at the start of `s` (a name or operand this back end wrote itself, such as
 * the 12 of "Lv12"); 0 when there is none, as atoi gave. */
static int text_int(const char *s)
{
    char *end = NULL;
    int64_t v = strtol(s, &end, 10);
    if (end == s)
    {
        return 0;
    }
    return (int)v;
}

/* ---- modules: the names of EXPORT and IMPORT ------------------------------------------- */

#include "emit100_mod.inc"

/* ---- the register memory and the lists of address words ------------------------------- */

#include "emit100_regs.inc"

/* emit100_long.inc, included further down: what the pair A,D is known to hold */
static void long_regs_insn(emitter *em, const char *op);
static void long_regs_ref(emitter *em, const char *op, int content_index);
static void real_regs_ref(emitter *em, const char *op, int content_index); /* emit100_real.inc */
static void real_regs_insn(emitter *em, const char *op);

/* ---- building the list of lines ------------------------------------------------------- */

static item *new_item(emitter *em, item_kind kind)
{
    item *it;
    item *bigger;
    /* The register memory (emit100_regs.inc) forgets at every line that is made here
     * without saying what it does to A and T; insn, ref, jump and label say it. A break
     * between two statements is no instruction and changes nothing. */
    if (em->nitems == 0)
    {
        regs_reset(em);
    }
    if (kind != IT_BREAK)
    {
        em->x_before = em->x_frees;
        em->z_before = em->z_var;
        em->a_var = em->t_var = em->z_var = NULL;
        em->x_frees = 0;
        em->d_before = em->d_var; /* the pair A,D: emit100_long.inc */
        em->d_var = NULL;
        em->f_before = em->f_var; /* T,A,D: emit100_real.inc */
        em->f_var = NULL;
    }
    bigger =(item *)grow(em, em->items, &em->capitems, em->nitems + 1, sizeof *em->items);
    if (bigger == NULL)
    {
        /* out of memory: the unit is refused; callers still write into the line they get */
        memset(&em->spare, 0, sizeof em->spare);
        em->spare.kind = kind;
        em->spare.entry = -1;
        return &em->spare;
    }
    em->items = bigger;
    it = &em->items[em->nitems++];
    memset(it, 0, sizeof *it);
    it->kind = kind;
    it->entry = -1;
    if (kind != IT_BREAK)
    {
        it->dbgline = em->dbg_pending; /* -g: the first line of a statement carries its source line */
        em->dbg_pending = 0;
    }
    return it;
}

static void pair_hook(emitter *em, const char *op); /* emit100_pair.inc */

static void insn(emitter *em, const char *fmt, ...)
{
    const ir_var *a;
    const ir_var *t;
    item *it;
    char text[36]; /* the size of item.op */
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof text) /* a cut instruction would be wrong code */
    {
        refuse(em, "an instruction text longer than 35 characters");
    }
    /* a described operand that waits in A or X is saved in front of a line that may
     * change that register (emit100_pair.inc); with nothing waiting this does nothing */
    if (em->pend_a != NULL || em->pend_x != NULL || em->pend_t)
    {
        pair_hook(em, text);
    }
    a = em->a_var;
    t = em->t_var;
    it = new_item(em, IT_INSN);
    memcpy(it->op, text, sizeof it->op);
    regs_insn(em, a, t, it->op);
    long_regs_insn(em, it->op); /* the pair A,D: emit100_long.inc */
    real_regs_insn(em, it->op); /* T,A,D: emit100_real.inc */
}

/* The next free word of the list of words, cleared; NULL when memory is short (the unit is
 * refused). The caller counts it in with em->ncontents++ (all callers return that index). */
static content *content_next(emitter *em)
{
    content *bigger = (content *)grow(em, em->contents, &em->capcontents, em->ncontents + 1,
                                      sizeof *em->contents);
    if (bigger == NULL)
    {
        return NULL;
    }
    em->contents = bigger;
    memset(&em->contents[em->ncontents], 0, sizeof *em->contents);
    return &em->contents[em->ncontents];
}

/*
 * RULE: the word with the address of a data-element is one per NAME the source uses it
 *   by: a use through an equivalence ("INTEGER : k = r") gets a word of its own, with the
 *   same address, placed where that name is first used.
 * WHY: PLANC-100 F - the object of tests/oracle100 EQR2 has "LR 456" twice, one for k
 *   and one for r; EQR1, EQR3 the same for rl2 and d, DA3D for flat (BUGS.md P5 item 4).
 * LIMIT: the name is known for a use the front end marked (ir.h, ir_expr.equiv). An
 *   equivalence of a record is refused by the front end (lower_equivalence), so the
 *   record paths (emit100_rec.inc, struct comp) carry no mark.
 */
static int content_of_name(emitter *em, const char *w0, int equiv)
{
    size_t i;
    content *c;
    for (i = 0; i < em->ncontents; i++)
    {
        if (strcmp(em->contents[i].text[0], w0) == 0 && em->contents[i].bound_of == NULL &&
            em->contents[i].cname == NULL && em->contents[i].words == 1 &&
            em->contents[i].equiv == equiv)
        {
            return (int)i;
        }
    }
    c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%s", w0), sizeof c->text[0]);
    c->words = 1;
    c->equiv = equiv;
    return (int)em->ncontents++;
}

static int content_of(emitter *em, const char *w0, const char *w1)
{
    size_t i;
    content *c;
    for (i = 0; i < em->ncontents; i++)
    {
        if (strcmp(em->contents[i].text[0], w0) == 0 &&
            em->contents[i].bound_of == NULL && /* never the word of bound_word */
            em->contents[i].cname == NULL &&    /* nor that of a named constant */
            em->contents[i].equiv == 0 &&       /* nor that of an equivalence */
            em->contents[i].words == (w1 ? 2 : 1) &&
            (w1 == NULL || strcmp(em->contents[i].text[1], w1) == 0))
        {
            return (int)i;
        }
    }
    c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%s", w0), sizeof c->text[0]);
    if (w1)
    {
        check_fit(em, snprintf(c->text[1], sizeof c->text[1], "%s", w1), sizeof c->text[1]);
    }
    c->words = w1 ? 2 : 1;
    return (int)em->ncontents++;
}

/* The three words of a REAL literal as one entry of a list (emit100_real.inc). A number is a
 * word of its own every time it is used (ref_kind: K_ONE). */
static int content_of3(emitter *em, const char *w0, const char *w1, const char *w2)
{
    content *c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%s", w0), sizeof c->text[0]);
    check_fit(em, snprintf(c->text[1], sizeof c->text[1], "%s", w1), sizeof c->text[1]);
    check_fit(em, snprintf(c->text[2], sizeof c->text[2], "%s", w2), sizeof c->text[2]);
    c->words = 3;
    return (int)em->ncontents++;
}

/* The four words of a REAL literal that OUTPUT copies into the stack element (RM06): one entry
 * of a list, read by two LDD (the second with `half` 2). A number is a word of its own every
 * time it is used (ref_kind: K_ONE). */
static int content_of4(emitter *em, const char *w0, const char *w1, const char *w2, const char *w3)
{
    content *c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%s", w0), sizeof c->text[0]);
    check_fit(em, snprintf(c->text[1], sizeof c->text[1], "%s", w1), sizeof c->text[1]);
    check_fit(em, snprintf(c->text[2], sizeof c->text[2], "%s", w2), sizeof c->text[2]);
    check_fit(em, snprintf(c->text[3], sizeof c->text[3], "%s", w3), sizeof c->text[3]);
    c->words = 4;
    return (int)em->ncontents++;
}

/* An instruction whose operand is a word of a list: op + that word's label. */
static void ref(emitter *em, const char *op, int content_index)
{
    const ir_var *a;
    const ir_var *t;
    item *it;
    if (em->pend_a != NULL || em->pend_x != NULL || em->pend_t)
    {
        pair_hook(em, op); /* emit100_pair.inc: see insn() */
    }
    a = em->a_var;
    t = em->t_var;
    it = new_item(em, IT_REF);
    check_fit(em, snprintf(it->op, sizeof it->op, "%s", op), sizeof it->op);
    it->n = content_index;
    regs_ref(em, a, t, op, content_index);
    long_regs_ref(em, op, content_index); /* the pair A,D: emit100_long.inc */
    real_regs_ref(em, op, content_index); /* T,A,D: emit100_real.inc */
}

static void jump(emitter *em, int label)
{
    const ir_var *a;
    const ir_var *t;
    if (em->pend_a != NULL || em->pend_x != NULL || em->pend_t)
    {
        pair_hook(em, NULL); /* emit100_pair.inc: nothing waits over a jump */
    }
    a = em->a_var;
    t = em->t_var;
    new_item(em, IT_JUMP)->n = label;
    regs_jump(em, label, a, t);
    em->f_var = em->f_before; /* the same for T,A,D (emit100_real.inc) */
    em->d_var = em->d_before; /* a jump changes no register; at a label the pair
                                           is forgotten (new_item; emit100_long.inc) */
}

static void label(emitter *em, int l)
{
    const ir_var *a;
    if (em->pend_a != NULL || em->pend_x != NULL || em->pend_t)
    {
        pair_hook(em, NULL); /* emit100_pair.inc: nothing waits over a label */
    }
    a = em->a_var;
    new_item(em, IT_LABEL)->n = l;
    em->a_var = a; /* a label changes no register: regs_label joins the ways */
    regs_label(em, l);
}

/* ---- operands ------------------------------------------------------------------------- */

/* emit100_routines.inc, included further down */
static int is_local(const emitter *em, const ir_expr *e);
static int is_place(const emitter *em, const ir_expr *e);
static void place_op(emitter *em, const char *op, const ir_expr *x);
static void need_x(emitter *em);
static void call_routine(emitter *em, const ir_expr *e, int used);
static void both_wait(emitter *em, const ir_expr *a, const ir_expr *b, const char *op,
                      const char *between);
static int store_zero(emitter *em, const ir_expr *e);
static void routine_return(emitter *em, const ir_stmt *s);
static void routine_erreturn(emitter *em, const ir_stmt *s);
static void loop_step(emitter *em, const ir_stmt *s, int down);
/* emit100_data.inc, included further down */
static int bool_value(emitter *em, const ir_expr *e);
static void cond_bool(emitter *em, const ir_expr *e, int l, int when);
static void output_bool(emitter *em, const ir_stmt *s);
static const ir_expr *byte_elem(const ir_expr *e);
static const ir_expr *index_16(const ir_expr *idx);
static int reca_is_word_elem(const ir_expr *e);
static void elem_load(emitter *em, const ir_expr *e);
static void elem_store(emitter *em, const ir_expr *st);
static int is_elem_operand(const emitter *em, const ir_expr *e);
static void op_elem(emitter *em, const char *op, const ir_expr *e);
static void desc_arg(emitter *em, const ir_expr *e, int k);
static int bytes_operand(const emitter *em, const ir_expr *e);
static int rel_left_elem(emitter *em, const ir_expr *a, const ir_expr *b);
static int base_word(emitter *em, const ir_var *var, int64_t off);
static int base_word_eq(emitter *em, const ir_var *var, int64_t off, int equiv);
static int64_t bytes_index0(int64_t off);
static void add_bytes_elem(emitter *em, const ir_expr *e);
static int bytes_rel_right(emitter *em, const ir_expr *e);
static int frame_at(emitter *em, int64_t offset); /* emit100_routines.inc */
/* emit100_set.inc, included further down: a member of a set */
static void set_in(emitter *em, const ir_expr *e);
static int set_statement(emitter *em, const ir_expr *e);
static void set_cond_jump(emitter *em, const ir_expr *e, int l, int when);
/* emit100_packed.inc, included further down: a bit as an operand of AND / OR */
static int pk_andor(emitter *em, const ir_expr *e);
/* emit100_data.inc, included further down: ADDR of an array into an array pointer */
static int desc_ptr_store(emitter *em, const ir_expr *e);
/* emit100_rec.inc, included further down */
static int rec_eval(emitter *em, const ir_expr *e);
static int rec_statement(emitter *em, const ir_expr *e);
static int rec_is_operand(const emitter *em, const ir_expr *e);
static int rec_velem_operand(const ir_expr *e);
/* the kind for reca_velem_binop of the two sides of a relation */
#define RECA_REL (-1)
static int reca_velem_binop(emitter *em, int kind, const ir_expr *a, const ir_expr *b);
static int rec_velem_pair(emitter *em, int kind, const ir_expr *a, const ir_expr *b);
static void rec_operand(emitter *em, const char *op, const ir_expr *e);
static int rec_is_address(const ir_expr *e, int slot_is_address);
static void rec_addr_eval(emitter *em, const ir_expr *e);
static const ir_expr *rec_16(emitter *em, const ir_expr *e);
static int rec_index_has_store(const ir_expr *e);
static int rec_addr_has_store(const ir_expr *e);
static void rec_check(emitter *em);
static int reca_text_t(emitter *em, const ir_expr *arr); /* emit100_data.inc */
static int velem_text_prep(emitter *em, const ir_expr *e); /* emit100_data.inc */
static int incr_index_pair(emitter *em, const ir_expr *e); /* emit100_data.inc */
/* emit100_mon.inc, included further down: the words of a MONITOR_CALL parameter, used by the
 * call of a STANDARD routine (emit100_routines.inc) */
static void mon_const(emitter *em, int32_t v);
static void mon_word(emitter *em, int k);
static int mon_has_call(const ir_expr *e);
/* emit100_packed.inc, included further down: packing by bits (RECORD PACKED, BITS) */
static int pk_eval(emitter *em, const ir_expr *e);
static int pk_statement(emitter *em, const ir_expr *e);
static int pk_cond(emitter *em, const ir_expr *e, int l, int when);
static int pk_has_store(const ir_expr *e);
static int pk_a_is_true(const emitter *em, const ir_expr *e);
static int pk_keeps_x(const char *op);
static int pk_may_change(const emitter *em, const char *op, const ir_var *v, int index);
/* emit100_idx.inc, included further down */
static int idx_x_holds(const emitter *em, const ir_var *v);
static void idx_x_is(emitter *em, const ir_var *v);
/* emit100_move.inc, included further down */
static void asm_line(emitter *em, const ir_stmt *s); /* emit100_asm.inc */
static void text_move(emitter *em, const ir_expr *st);
/* emit100_long.inc, included further down: 32-bit values */
/* emit100_real.inc: the REAL of PLANC-100 F */
static int real_conv_has_store(const ir_expr *e);
static void real_eval(emitter *em, const ir_expr *e);
static void real_op(emitter *em, const char *op, const ir_expr *x);
static int real_is_place(const ir_expr *e);
static int real_is_mem(const ir_expr *e);
static int real_no_call(const ir_expr *e);
static void real_store(emitter *em, const ir_expr *st);
static void real_cond_jump(emitter *em, const ir_expr *e, int l, int when);
static void statement_output_real(emitter *em, const ir_stmt *s);
static int r8_statement(emitter *em, const ir_stmt *s); /* emit100_real8.inc */
/* emit100_real8.inc: a REAL8 as an argument, an in-value, an out-value and in a conversion to
 * a REAL (R8N06, RD90) */
static int r8_is_opnd(const ir_expr *e);
static int r8_is_var(const ir_expr *e);
static int r8_is_local(const ir_expr *e);
static int r8_is_pelem(const ir_expr *e);
static int r8_elem_const(const ir_expr *e, int32_t *k);
static int r8_is_elem(const ir_expr *e);
static int r8_is_comp(const ir_expr *e);
static int r8_negabs(emitter *em, const ir_expr *v);
static int real_call_ok(const ir_expr *e); /* emit100_real.inc */
static void r8_operand_addr(emitter *em, const ir_expr *x, int s);
static int r8_value_ok(const ir_expr *e);
static int r8_value_kept(emitter *em, const ir_expr *e);
static int r8_has_call(const ir_expr *e);
static int r8_dtof_ok(const ir_expr *e);
static void r8_dtof(emitter *em, const ir_expr *e);
static void r8_return(emitter *em, const ir_expr *e);
static void statement_output_text(emitter *em, const ir_stmt *s);
static void new_value(emitter *em, const ir_expr *e);         /* NEW ... IN array */
static void dispose_statement(emitter *em, const ir_expr *e); /* DISPOSE */
static void list_statement(emitter *em, const ir_expr *e);     /* INSERT, APPEND, REMOVE */
static void change_statement(emitter *em, const ir_stmt *s);  /* ":=:" */
static void change_value(emitter *em, const ir_expr *e);
static void statement_eval(emitter *em, const ir_stmt *s);
static int rec_ptr_in_x(const emitter *em, const ir_var *v); /* emit100_rec.inc */
static void input_int(emitter *em, const ir_stmt *s, int value);
static void input_text(emitter *em, const ir_stmt *s);
static void input_value(emitter *em, const ir_expr *e);
static void input_real8(emitter *em, const ir_stmt *s);
static void input_real(emitter *em, const ir_stmt *s);

static int long_is_value(const ir_expr *e);
static void long_eval(emitter *em, const ir_expr *e);
static void long_statement(emitter *em, const ir_expr *e);
static int long_is_rel(const ir_expr *e);
static void long_cond_jump(emitter *em, const ir_expr *e, int l, int when);
static int long_has_store(const ir_expr *e);
static int long_keeps_x(const char *op);
static int long_is_place(const ir_expr *e);
static int long_incr_place(const ir_expr *e);
static int long_const(const ir_expr *e, int32_t *v);
static void long_loop_step(emitter *em, const ir_stmt *s, int down);
static void long_incr(emitter *em, const ir_expr *e);
static int long_incr_elem_statement(emitter *em, const ir_expr *e);
/* emit100_back.inc, included further down: a WRITE parameter copied back into an element */
static int back_ok(const emitter *em, const ir_arg *a);
static void back_store(emitter *em, const ir_arg *a, int more, int *spill_t, int *nspill,
                       int nested_d);
/* emit100_shift.inc, included further down: NOT, ABS, SHIFT and ** */
static void word_inv(emitter *em, const ir_expr *e);
static void word_abs(emitter *em, const ir_expr *e);
static void word_shift(emitter *em, const ir_expr *e);
static void word_pow(emitter *em, const ir_expr *e);
static void long_inv(emitter *em, const ir_expr *e);
static void long_abs(emitter *em, const ir_expr *e);
static void long_shift(emitter *em, const ir_expr *e);
static void long_pow(emitter *em, const ir_expr *e);
static void long_place_op(emitter *em, const char *op, const ir_expr *e);
static int slot_get(emitter *em, int words);
static void slot_free(emitter *em, int d);
/* emit100_pair.inc, included further down: two operands of which one is an array element */
typedef enum
{
    PO_REL,
    PO_ADD,
    PO_SUB,
    PO_MUL,
    PO_DIV,
    PO_AND,
    PO_OR,
    PO_XOR
} pair_op;
static int pair_wanted(const emitter *em, pair_op op, const ir_expr *a, const ir_expr *b);
static void pair_rel(emitter *em, const ir_expr *a, const ir_expr *b);
static void pair_xor(emitter *em, const ir_expr *a, const ir_expr *b);
static void pair_arith(emitter *em, pair_op op, const ir_expr *a, const ir_expr *b,
                       const char *widen);
static void pair_flush_a(emitter *em);
static void pair_hold_x(emitter *em);
static void pair_t_wait(emitter *em);
static void pair_t_drop(emitter *em);
static int pair_held_x(emitter *em, int *t);
/* emit100_on.inc, included further down: ON ROUTINEERROR handlers, the word behind a call */
static void on_wait_check(emitter *em);
static void on_reset(emitter *em);
static void on_routine_end(emitter *em);
static void on_statement_start(emitter *em, const ir_stmt *s);
static int on_jump_round(emitter *em, const ir_stmt *s);
static void on_statement(emitter *em, const ir_stmt *s);
static void error_exit(emitter *em, int handler);
static void ovf_after(emitter *em, const ir_expr *e, int wide); /* emit100_on.inc */
static int on_words(const emitter *em);
static void case_code(emitter *em, const ir_stmt *s); /* emit100_case.inc */
static void case_end_label(emitter *em, int l);
static void arrays_reset(emitter *em); /* emit100_arrays.inc */
static void array_entry(emitter *em);
static int arr_base(const emitter *em);
static int arr_start_disp(const emitter *em);
/* emit100_mon.inc, included further down: MONITOR_CALL */
static void mon_call(emitter *em, const ir_expr *e);
/* emit100_bits.inc, included further down: AND, OR, XOR between 16-bit values */
static void word_op(emitter *em, const ir_expr *e);
static void word_xor(emitter *em, const ir_expr *a, const ir_expr *b);
/* emit100_fill.inc, included further down: a value stored into a whole BYTES */
static void fill_bytes(emitter *em, const ir_expr *e);
/* emit100_part.inc, included further down: a part of an array as an argument */
static void part_arg(emitter *em, const ir_expr *e, int k);

/*
 * The B displacement of the word at byte offset `offset` of the front end's frame, or
 * FRAME_NONE when that is no word of the stack element that exists at this statement.
 * The parameters, the value word and the locals lie where the front end laid them: word
 * w of the stack element is B - 200B + w. A word the front end made by itself lies
 * where on_take (emit100_on.inc) put it - the first free word at its statement, which
 * is NOT always the front end's own number for it. ERRCODE is word 5 of the head.
 */
#define FRAME_NONE 9999
static int frame_peek(const emitter *em, int64_t offset)
{
    int64_t word = offset / 2;
    int i;
    if (offset < 0 || offset % 2 != 0)
    {
        return FRAME_NONE;
    }
    if (word == X_PARAM - 1)
    {
        return B_FIRST - 1; /* ERRCODE */
    }
    if (word < X_PARAM || word - 128 > 127)
    {
        return FRAME_NONE;
    }
    if (word - X_PARAM < em->frame_words)
    {
        int moved = 0;
        for (i = 0; i < em->nshift; i++) /* behind a routine inside the routine */
        {
            if (offset >= em->shift[i].from)
            {
                moved += em->shift[i].words;
            }
        }
        return (int)(word - 128) + moved;
    }
    for (i = 0; i < em->nhmap; i++)
    {
        if ((int64_t)em->hmap[i].offset == offset)
        {
            return em->hmap[i].d;
        }
    }
    return FRAME_NONE;
}

static int is_const(const ir_expr *e, int32_t *v)
{
    if (e->kind != IRX_CONST)
    {
        return 0;
    }
    *v = e->value;
    return 1;
}

/* A 16-bit data-element of the module, the whole of it. A BOOLEAN is one: PLANC-100 F
 * loads and stores it like an INTEGER word (tests/oracle100 DB1, listing 531-532: "p =:
 * r" is LDA I p ; STA I r; emit100_data.inc). */
static int is_global(const emitter *em, const ir_expr *e)
{
    (void)em;
    /* not a record: its first component is reached through X like the others (ir.h,
     * ir_var.is_record; emit100_rec.inc) */
    /* An IMPORTED data-element is one too: PLANC-100 F writes the same instructions for
     * it, with a REF group as the word of the list - "gv + 1 =: gw" is LDA I ; AAA 1 ; STA
     * I with REF GV and REF GW at the two words (tests/oracle100 MA1, listing 513-515 and
     * 670, 673; emit100_mod.inc; address_of below). */
    return e->kind == IRX_VAR && e->size == 2 && e->var && e->value == 0 && !e->var->is_record;
}

static int is_simple(const emitter *em, const ir_expr *e)
{
    int32_t v;
    return (e->size == 2 && is_const(e, &v)) || is_global(em, e) || is_local(em, e);
}

/* The name the register memory has for a one-word place: the data-element of the module,
 * or the stand-in for the word of the frame (emit100_regs.inc, frame_var). NULL: not a
 * place the memory knows. */
static const ir_var *place_var(const emitter *em, const ir_expr *e)
{
    if (is_global(em, e))
    {
        return e->var;
    }
    /* RULE: a component of a record that is a local has no name in the register memory.
     * WHY: PLANC-100 F does not remember a record component in A - "r.cc =: lr.cb ; lr.ca
     * + lr.cb =: k" is ... STA ,B -166 ; LDA ,B -167 ; ADD ,B -166 (tests/oracle100 DR3,
     * listing 532-534) where two plain locals give ADD ,B -167 with no load (RL01
     * 543-545); a component reached through X is not remembered either (DR1 617-620).
     * LIMIT: this only makes the memory know less. The front end marks the place
     * (ir.h, in_record). */
    if (is_local(em, e) && e->in_record)
    {
        return NULL;
    }
    /* RULE: a word of the descriptor of an array parameter, read by MININDEX or MAXINDEX,
     * has no name in the register memory either.
     * WHY: "IF MAXINDEX(s,1) > m THEN MAXINDEX(s,1) ERRETURN ENDIF" is LDA ,B -170 ; LDT ,B
     * -167 ; SKP DT LST SA ; JMP ; LDA ,B -170 ; JPL I (5ERET (tests/oracle100 HN8, listing
     * 476-503): the word is loaded a second time, where a parameter in the same place
     * is not ("IF p > 5 THEN p ERRETURN" is LDA ,B -172 ; SAT 5 ; SKP ; JMP ; JPL I, HN1
     * 464-470).
     * LIMIT: this only makes the memory know less. The front end marks the word (ir.h,
     * ir_expr.shape 2). */
    if (is_local(em, e) && e->shape == 2)
    {
        return NULL;
    }
    if (is_local(em, e) && e->value % 2 == 0)
    {
        return frame_var(em, frame_peek(em, e->value));
    }
    return NULL;
}

/* The word that holds the address of a data-element (PT 2: "LR 456"). */
static int address_of(emitter *em, const ir_var *v)
{
    char w[28];
    if (v->external) /* IMPORT: the name, a REF group (emit100_mod.inc) */
    {
        return mod_address_of(em, v);
    }
    check_fit(em, snprintf(w, sizeof w, "Lv%d", (int)(v - em->unit->vars)), sizeof w);
    return content_of(em, w, NULL);
}

/* The same for the data-element an IRX_VAR names, by the name it was used through: an
 * equivalence has a word of its own (content_of_name). */
static int address_of_x(emitter *em, const ir_expr *x)
{
    char w[28];
    if (x->var->external || x->equiv == 0)
    {
        return address_of(em, x->var);
    }
    check_fit(em, snprintf(w, sizeof w, "Lv%d", (int)(x->var - em->unit->vars)), sizeof w);
    return content_of_name(em, w, x->equiv);
}

/* A constant as one word of a list. The value is cut to its low 16 bits with no message,
 * as PLANC-100 F does it: "100000 =: k" stores -31072 and compiles with 0 DIAGNOSTICS
 * (docs/be-nd100/nd100-vs-nd500.md 3.1, probes BE05, BE06, BE11). Do not add a range
 * message here. */
static int constant_word(emitter *em, int32_t v)
{
    char w[28];
    check_fit(em, snprintf(w, sizeof w, "%u", (unsigned)(v & 0xffff)), sizeof w);
    return content_of(em, w, NULL);
}

/*
 * RULE: a constant the source wrote as a CONSTANT NAME has ONE word of a list for all its
 * uses, like the address of a data-element; a number has a word of its own every time
 * (constant_word).
 * WHY: tests/oracle100 CP2 - with "CONSTANT kbig = 16896, kmid = 300" the real object has
 * one word for kbig, used by LDT (a = kbig), LDT (a = kbig) and LDA (kbig =: b), and one
 * for kmid, used by two LDT, two LDA and an ADD (kmid + a); the same program with the
 * numbers (CP1) has a word for every use. The chat server compares "returnStatus =
 * XMXENTM" five times through one word (real object at 42241; BUGS.md nd100 D36).
 * LIMIT: measured for LDA, LDT and ADD with a constant that does not fit SAA / SAT; the
 * other places that load a constant word (an index into X, a start value, a monitor call
 * operand) keep a word per use until they are measured. The name alone is the key: two
 * CONSTANTs with one name in two scopes would share, which no source here has.
 */
/*
 * T (and A) are known to hold a CONSTANT of the source behind the instruction that loaded
 * it, whether it was loaded with SAT / SAA or through a word: a stand-in data-element, one
 * for each NAME with its value, stands for it in the register memory (t_var, a_var).
 * WHY: "IF a < big THEN ... ENDIF" followed by "big =: x" or "y - big" has COPY ST DA /
 * RSUB ST DA for the second use, and "IF s = 8 ..." with the small constant 8 the same
 * (the chat user interface CHATUI, its real object at 31756, 31776, 32433; BUGS.md nd100
 * D13). A number is not remembered this way (CP1: the second "a = 16896" loads T again).
 */
static const ir_var *named_tvar(emitter *em, const ir_expr *e)
{
    size_t i;
    struct tdum *bigger;
    ir_var *var;
    if (e == NULL || e->kind != IRX_CONST || e->cname == NULL)
    {
        return NULL;
    }
    for (i = 0; i < em->ntdum; i++)
    {
        if (em->tdum[i].name == e->cname && em->tdum[i].value == e->value)
        {
            return em->tdum[i].var;
        }
    }
    bigger = (struct tdum *)grow(em, em->tdum, &em->captdum, em->ntdum + 1, sizeof *em->tdum);
    if (bigger == NULL)
    {
        return NULL; /* out of memory: the unit is refused */
    }
    em->tdum = bigger;
    var = (ir_var *)calloc(1, sizeof(ir_var));
    if (var == NULL)
    {
        refuse(em, "out of memory");
        return NULL;
    }
    em->tdum[em->ntdum].name = e->cname;
    em->tdum[em->ntdum].value = e->value;
    em->tdum[em->ntdum].var = var;
    em->ntdum++;
    return var;
}

static int named_word(emitter *em, const ir_expr *e, int32_t v)
{
    size_t i;
    content *c;
    char w[28];
    if (e == NULL || e->kind != IRX_CONST || e->cname == NULL)
    {
        return constant_word(em, v);
    }
    check_fit(em, snprintf(w, sizeof w, "%u", (unsigned)(v & 0xffff)), sizeof w);
    for (i = 0; i < em->ncontents; i++)
    {
        if (em->contents[i].cname != NULL && strcmp(em->contents[i].cname, e->cname) == 0 &&
            strcmp(em->contents[i].text[0], w) == 0)
        {
            return (int)i;
        }
    }
    c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%s", w), sizeof c->text[0]);
    c->words = 1;
    c->cname = e->cname;
    c->tvar = named_tvar(em, e);
    return (int)em->ncontents++;
}

/*
 * RULE: the highest index of an array that is an argument has ONE word of a list per
 * ARRAY: every argument that is the same array takes the same word, like the word with
 * the array's address; another array with the same highest index has a word of its own,
 * and so has the same number as a constant of a statement.
 * WHY: tests/oracle100 PW1 - "sub(b1) ; sub(b1)" with b1(0:309) is LDA * twice to ONE word
 * 465B (listing 2205 and 2214, the word at 2311); "sub(b2)" with b2(0:309) has its own
 * (2223 and 2234 to 2315), the INTEGER array ia(0:309) its own (2243 to 2321), b3(0:400)
 * one for two calls (2324); "309 =: x" and "x + 309" each have a word of their own (2317,
 * 2326: the rule P1 of emit100_regs.inc for a constant). PW2: the same array behind a
 * list takes the word written there while it is in reach (the rule P2). It was the first
 * difference of the chat source CHATARR against the real object (BUGS.md nd100 D24).
 * LIMIT: arrays and BYTES of the module (and imported ones) with a highest index that
 * does not fit SAA; a text as an argument longer than 128 characters was not measured and
 * keeps a word per use (constant_word). The word is found by the data-element, never by
 * the number, and content_of never hands it out for anything else.
 */
static int bound_word(emitter *em, const ir_var *arr, int32_t hi)
{
    size_t i;
    content *c;
    for (i = 0; i < em->ncontents; i++)
    {
        if (em->contents[i].bound_of == arr)
        {
            return (int)i;
        }
    }
    c = content_next(em);
    if (c == NULL)
    {
        return 0; /* out of memory: the unit is refused; index 0 is reserved memory */
    }
    check_fit(em, snprintf(c->text[0], sizeof c->text[0], "%u", (unsigned)(hi & 0xffff)),
              sizeof c->text[0]);
    c->words = 1;
    c->bound_of = arr;
    return (int)em->ncontents++;
}

static int library(emitter *em, const char *name)
{
    char w[28];
    check_fit(em, snprintf(w, sizeof w, "_%s", name), sizeof w);
    return content_of(em, w, NULL);
}

static int has_store(const ir_expr *e)
{
    if (e == NULL)
    {
        return 0;
    }
    /* A call is no store here: where a call stands among the operands of an operator
     * was measured (BE01 1327-1337 "h - fact(3)", 1354-1372 "fact(3) - fact(4)", 566-574
     * "n * fact(n-1)"; E 474-507, 1217-1262, 1316-1366), and binary() and cond_jump()
     * write that order. The arguments of a call are worked out one after the other
     * inside the call. For IRX_CALL e->a is the in-value and e->b is NULL. */
    /* An array element read as a value stores nothing: its base (e->a) is a place, its
     * index (e->b) a value. A BYTES element stands under the widening the front end
     * puts on every read of one (emit100_data.inc, elem_load). */
    if (e->kind == IRX_ITOR || e->kind == IRX_RTOI)
    {
        return real_conv_has_store(e); /* emit100_real.inc */
    }
    if (e->kind == IRX_BITFIELD || e->kind == IRX_BITELEM)
    {
        return pk_has_store(e); /* a bit read as a value: emit100_packed.inc */
    }
    if (e->kind == IRX_ELEM)
    { /* the index comes widened to four bytes (index_16) */
        /* two dimensions: first * length + second, in four bytes (emit100_rec.inc) */
        if (e->b && e->b->size == 4 && e->b->kind != IRX_WIDEN && e->b->kind != IRX_CONST)
        {
            return rec_index_has_store(e->b);
        }
        return has_store(e->b && e->b->kind == IRX_WIDEN ? e->b->a : e->b);
    }
    if (e->kind == IRX_WIDEN && e->a && e->a->kind == IRX_ELEM)
    {
        return has_store(e->a);
    }
    /* a record component read as a value stores nothing; what its address is made of
     * may (emit100_rec.inc) */
    if (e->kind == IRX_AT)
    {
        return rec_addr_has_store(e->a);
    }
    if (e->kind == IRX_ADDR || e->kind == IRX_ADDR_RTN) /* an address: no store */
    {
        return rec_addr_has_store(e);
    }
    /* the low word of a 32-bit value ("a4 CONVERT INTEGER"): emit100_long.inc */
    if (e->kind == IRX_NARROW && e->a && e->a->size == 4)
    {
        return long_has_store(e->a);
    }
    /* AND, OR, XOR between 16-bit values that are no BOOLEANs store nothing themselves
     * (emit100_bits.inc); their operands may */
    if ((e->kind == IRX_AND || e->kind == IRX_OR || e->kind == IRX_XOR) && !e->is_bool)
    {
        return has_store(e->a) || has_store(e->b);
    }
    if (e->kind != IRX_CONST && e->kind != IRX_VAR && e->kind != IRX_ADD && e->kind != IRX_SUB &&
        e->kind != IRX_MUL && e->kind != IRX_DIV && e->kind != IRX_NEG && e->kind != IRX_MOD &&
        e->kind != IRX_INV && e->kind != IRX_ABS && e->kind != IRX_SHIFT &&
        e->kind != IRX_POW && e->kind != IRX_LOCAL && e->kind != IRX_CALL)
    {
        return 1; /* a store, anything not plain arithmetic */
    }
    return has_store(e->a) || has_store(e->b);
}

/*
 * RULE: the words for values that wait come after the parameters, the value word and
 * the locals of the routine, and a word that is free again is taken again ONLY for a
 * value of the size it was made for: a one-word value (an index, a 16-bit part result)
 * never goes into a free pair of words, nor a pair into two free single words.
 * WHY: one-word values alone number as a stack (BE01 r3: the three parameters at
 * -172B..-170B, the waiting value at -167B; N100E 1404-1413: two of them). With 32-bit
 * values: the main program of tests/oracle100 LK has its local at -172B, takes -170B for
 * a pair (listing 1103), and later an index goes to -166B (1224) while -170B is free,
 * and the next pair goes back to -170B with the index in -166B (1237-1243); LQ has the
 * pair at -166B and two indexes at -164B and -163B (624, 1101, 2040-2044).
 * LIMIT: measured with one pair and up to two single words in use at a time; the rule
 * "the first free word of the right size" is what fits those and what a stack gives for
 * single words. 64 values waiting at once is the room here; more is refused.
 * Returns the B displacement of the first word.
 */
static int slot_get(emitter *em, int words)
{
    int i;
    int at = 0;
    on_wait_check(em); /* emit100_on.inc: no value waits in the body of a handler */
    for (i = 0; i < em->ntslots; i++)
    {
        if (!em->tslots[i].used && em->tslots[i].words == words)
        {
            break;
        }
        at += em->tslots[i].words;
    }
    if (i == em->ntslots)
    {
        if (em->ntslots >= (int)(sizeof em->tslots / sizeof em->tslots[0]))
        {
            refuse(em, "more than 64 values waiting in the stack element at once");
            return B_FIRST + em->pool_base;
        }
        em->tslots[i].words = words;
        em->ntslots++;
        em->max_temps = at + words;
    }
    em->tslots[i].used = 1;
    /* the count word of the routine: emit100_on.inc, on_words */
    if (em->pool_base + at + words > em->max_frame)
    {
        em->max_frame = em->pool_base + at + words;
    }
    return B_FIRST + em->pool_base + at;
}

/* Gives the words at B displacement d back (what slot_get returned). */
static void slot_free(emitter *em, int d)
{
    int i;
    int at = B_FIRST + em->pool_base;
    for (i = 0; i < em->ntslots; i++)
    {
        if (at == d)
        {
            em->tslots[i].used = 0;
            return;
        }
        at += em->tslots[i].words;
    }
}

/* A word of the frame for a 16-bit value that has to wait (PT 4: "STA ,B - 172"); the
 * last one taken is the first given back. */
static int temp_get(emitter *em)
{
    int d = slot_get(em, 1);
    if (em->ntstack < (int)(sizeof em->tstack / sizeof em->tstack[0]))
    {
        em->tstack[em->ntstack++] = d;
    }
    else
    {
        refuse(em, "more than 64 values waiting in the stack element at once");
    }
    return d;
}

static void temp_put(emitter *em)
{
    if (em->ntstack > 0)
    {
        slot_free(em, em->tstack[--em->ntstack]);
    }
}

/*
 * RULE: the operand of + or - that T is known to hold is taken from T: RADD ST DA
 * (146065B), RSUB ST DA (146665B). Returns 1 if that was written.
 * WHY: "b / a =: c ; c + a =: d" is ... LDT I a ; RDIV ST ; STA I c ; RADD ST DA ; STA I d,
 * and "c - a" RSUB ST DA (RC02; byte-rules.md 1.10). "c * a" is MPY I a there: the ND-100
 * has no multiply between registers.
 * LIMIT: t_var is given up by everything that may change T or the data-element
 * (emit100_regs.inc), so A + T is what "ADD I a" would give. Measured for data-elements
 * of the module; a word of the frame goes the same way (one memory, byte-rules.md 1.9).
 */
static int reg_operand(emitter *em, const char *op, const ir_expr *x)
{
    const ir_var *p = place_var(em, x);
    if (p == NULL || em->t_var != p)
    {
        return 0;
    }
    if (strcmp(op, "add") == 0)
    {
        insn(em, "radd st da");
    }
    else if (strcmp(op, "sub") == 0)
    {
        insn(em, "rsub st da");
    }
    else
    {
        return 0;
    }
    return 1;
}

/* op with a simple operand: a constant through a word of the list, a data-element through
 * its address word. */
static void op_simple(emitter *em, const char *op, const ir_expr *x)
{
    int32_t v;
    char opi[36];
    if (is_const(x, &v))
    {
        /* a named constant that T holds is the operand from T: RADD ST DA, RSUB ST DA (the
         * rule of reg_operand for a data-element; named_tvar) */
        if (named_tvar(em, x) != NULL && em->t_var == named_tvar(em, x) &&
            (strcmp(op, "add") == 0 || strcmp(op, "sub") == 0))
        {
            insn(em, strcmp(op, "add") == 0 ? "radd st da" : "rsub st da");
            return;
        }
        ref(em, op, named_word(em, x, v));
        return;
    }
    if (is_local(em, x))
    { /* BE01 530: SUB ,B -171 */
        /* the rule below, for a word of the frame: "g / x =: y ; g / x =: h" has one
         * LDT ,B x, and "g / x =: h ; IF h < x" compares without loading T (RL02;
         * byte-rules.md 1.9) */
        if (strcmp(op, "ldt") == 0 && em->t_var != NULL && em->t_var == place_var(em, x))
        {
            return;
        }
        if (reg_operand(em, op, x))
        {
            return;
        }
        place_op(em, op, x);
        return;
    }
    /* RULE: no "LDT I v" when T is known to hold v.
     * WHY: "b / a =: c ; b / a =: d" has one LDT I a (RG09 505-514), and "b / a =: c ;
     * IF c < a" compares without loading T (RG10 505-512) - byte-rules.md 1.6.
     * LIMIT: t_var is given up at every label, at a store into v and at everything that
     * may change T (emit100_regs.inc, regs_insn and regs_ref); it must stay that way, or
     * a program would compare with an old value. */
    if (strcmp(op, "ldt") == 0 && em->t_var != NULL && em->t_var == x->var)
    {
        return;
    }
    if (reg_operand(em, op, x))
    {
        return;
    }
    check_fit(em, snprintf(opi, sizeof opi, "%s i", op), sizeof opi);
    ref(em, opi, address_of_x(em, x));
}

static void eval(emitter *em, const ir_expr *e);

/* a op b with b not simple (PT 4). Commutative: a waits in the frame, b is worked out, the
 * operation takes the frame word. Not commutative: b waits, a is worked out. */
static void through_temp(emitter *em, const char *op, const ir_expr *first, const ir_expr *second,
                         const char *between)
{
    int t;
    eval(em, first);
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    eval(em, second);
    if (between)
    {
        insn(em, "%s", between);
    }
    insn(em, "%s ,b %d", op, t);
    temp_put(em);
}

static void binary(emitter *em, const ir_expr *e);
static void binary_div(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b);

/* "a + s" and "a * s" with s a store and a simple: worked out as "s + a", "s * a" (the rule
 * in binary_early). Returns 1. */
static int binary_store_right(emitter *em, const ir_expr *e)
{
    ir_expr sw = *e;
    sw.a = e->b;
    sw.b = e->a;
    binary(em, &sw);
    return 1;
}

/* The first rules of binary(): returns 1 when it wrote the code.
 * Split out of binary(); the code is unchanged. */
static int binary_early(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b)
{
    /* RULE: a store (or ++, --) as the LEFT operand of an operator whose right operand is a
     * simple value without a store is worked out first, into A, and the right operand is
     * then taken the way it is taken behind any left operand in A: "(++ i) + 1 =: k" is
     * LDA I i ; AAA 1 ; STA I i ; AAA 1 ; STA I k (tests/oracle100 XI09), "a =: b + 1 =: c"
     * ... STA I b ; AAA 1 ; STA I c (tutorial T0301).
     * RULE: a store as the RIGHT operand of + or * with a simple left operand is worked out
     * first and the left operand is then taken from memory: "k + ++ i =: k" is LDA I i ;
     * AAA 1 ; STA I i ; ADD I k (XI23), "2 * (++ a)" the same with MPY (T0308).
     * WHY: PLANC-100 F, the objects of the probes named (measured 2026-12-23). The right
     * operand is read AFTER the store in both forms, so a store into it is seen.
     * LIMIT: - and / with the store on the right, a store on both sides and a store beside
     * an operand that is not simple were not measured and stay refused. */
    if (has_store(a) && !has_store(b) && is_simple(em, b))
    {
        return 0;
    }
    if (has_store(b) && !has_store(a) && is_simple(em, a) &&
        (e->kind == IRX_ADD || e->kind == IRX_MUL))
    {
        return binary_store_right(em, e);
    }
    /* RULE: "k - ++ i" (a ++ or -- on the right of -, a simple left operand): the ++ is
     * worked out and waits in a word of the stack element, then k is loaded and the word is
     * taken off: LDA I i ; AAA 1 ; STA I i ; STA ,B t ; LDA I k ; SUB ,B t (SX01).
     * RULE: "k / (i =: j)" (a store into a simple place on the right of /): the store is
     * done, then the division is the one of "k / j": LDA I i ; STA I j ; LDA I k ; SAD SHR
     * 20 ; LDT I j ; RDIV ST (SX01).
     * WHY: PLANC-100 F, tests/oracle100 SX01 (measured 2026-12-23).
     * LIMIT: a store on the right of -, a ++ on the right of /, MOD: not measured. */
    if (has_store(b) && !has_store(a) && is_simple(em, a) && e->size == 2)
    {
        if (e->kind == IRX_SUB && (b->kind == IRX_INCR || b->kind == IRX_DECR))
        {
            through_temp(em, "sub", b, a, NULL);
            return 1;
        }
        if (e->kind == IRX_DIV && b->kind == IRX_STORE && b->b != NULL &&
            is_simple(em, b->b) && !has_store(b->a))
        {
            eval(em, b);
            binary_div(em, e, a, b->b);
            return 1;
        }
    }
    /* "ia(++ i) + ia(++ j)": emit100_data.inc, incr_index_pair (XP06, XP10, XP15) */
    if (has_store(a) && has_store(b) && incr_index_pair(em, e))
    {
        return 1;
    }
    if (has_store(a) || has_store(b))
    {
        refuse(em, "a store or a call inside an arithmetic expression (the order the real "
                   "compiler works the operands out in is not measured)");
        return 1;
    }
    /* (n + 1) + ar(i).bi(2), ar(i).bi(2) - (n - 1): DRU2, DRU5 to DRU7 (emit100_rec.inc) */
    if (!is_simple(em, a) && !is_simple(em, b) && reca_velem_binop(em, e->kind, a, b))
    {
        return 1;
    }
    /* a(i).cb + a(i - 1).ca, and a sum + ra(1,j).ca: tests/oracle100 LRA6, LRA5 */
    if (rec_velem_operand(b) && !is_simple(em, a) && rec_velem_pair(em, e->kind, a, b))
    {
        return 1;
    }
    if (rec_velem_operand(b) && !is_simple(em, a))
    {
        /* DRB3 (a3(2).ca + a3(i).cb): the real compiler works the index of the right
         * operand out FIRST and saves it, then loads the left one - an order of its own
         * that is not built (BUGS.md nd100 E1) */
        refuse(em, "an element of an array of records with an index that is worked out, as "
                   "the right operand of an operator with a left operand that is no simple "
                   "value (measured, not built; BUGS.md nd100 D15)");
        return 1;
    }
    /* RULE: "a + b" and "a * b" with b known to be in A and a another data-element of
     * the module take a from memory: ADD I a, MPY I a - no load.
     * WHY: "300 =: b ; a + b =: c" is LDA, STA b, ADD I a, STA c (N100A 502-505; RG06
     * 565-570); "b =: c ; a * c =: d" is ... STA c, MPY I a (RG07 505-507). Not for
     * "a - b" and "a / b" (RG07 524-553): there the real compiler loads a.
     * LIMIT: + and * give the same value with the sides changed over, so this changes
     * nothing a program computes. Not measured, and so not done: a constant on the left
     * ("5 + c" with c in A). Open: "c + c" is RADD SA DA in the real compiler (RG09 634;
     * BUGS.md nd100 D10). */
    /* The same for words of the frame, on either side (byte-rules.md 1.9): "q =: y ; x +
     * y =: g" is LDA ,B q ; STA ,B y ; ADD ,B x (RL01 543-545), "x * y" MPY ,B x (RL01
     * 604-606), "q =: g ; x + g =: h" ADD ,B x (RL01 651), "q =: y ; g + y =: h" ADD I g
     * (RL01 706); "x - y" and "x / y" load x (RL01 565, 626).
     * RULE (D10 closed): "v + v" and "v - v" are the value of v and RADD SA DA (146055B),
     * RSUB SA DA (146655B) - the second operand is taken from A, where the first one is.
     * WHY: "b =: c ; c + c =: d" is LDA I b ; STA I c ; RADD SA DA ; STA I d (RG09
     * 632-635); with nothing known "a + a" is LDA I a ; RADD SA DA and "a - a" LDA I a ;
     * RSUB SA DA (RC01); a parameter the same (RC01 r1). "c * c" is MPY I c (RG10
     * 610-613): the ND-100 has no multiply between registers.
     * LIMIT: A + A and A - A are what "ADD v" and "SUB v" give when A holds v, so nothing
     * a program computes changes. Only for one and the same one-word place on both
     * sides. */
    if ((e->kind == IRX_ADD || e->kind == IRX_SUB) && place_var(em, a) != NULL &&
        place_var(em, a) == place_var(em, b))
    {
        eval(em, a);
        insn(em, e->kind == IRX_ADD ? "radd sa da" : "rsub sa da");
        return 1;
    }
    return 0;
}

/* The rules of binary() behind the swap of a constant: returns 1 when it wrote the code.
 * Split out of binary(); the code is unchanged. */
static int binary_late(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b)
{
    if ((e->kind == IRX_ADD || e->kind == IRX_MUL) && place_var(em, a) != NULL &&
        place_var(em, b) != NULL && em->a_var == place_var(em, b) &&
        place_var(em, a) != place_var(em, b))
    {
        op_simple(em, e->kind == IRX_ADD ? "add" : "mpy", a);
        return 1;
    }
    /* RULE: "v + element" and "element + v" with v known to be in A add the element to
     * A: the index into X, ADD ,X I - v is not loaded and the element is not loaded
     * first.
     * WHY: "ia(n) =: k ; ib(n) + k =: k" is ... STA I k ; ADD ,X I ib ; STA I k
     * (tests/oracle100 EL1, listing 573-575); "s + garr(2)" with s just stored is SAX 2 ;
     * ADD ,X I (the first form of probe MA2, measured 2026-10-12; EL1 has the other
     * side). Without v in A the forms further down stand as they were measured.
     * LIMIT: + only (it gives the same value with the sides changed over), and only an
     * element whose index does not need A (is_elem_operand). "*" was not measured. */
    if (e->kind == IRX_ADD && place_var(em, b) != NULL && em->a_var == place_var(em, b) &&
        is_elem_operand(em, a) && !rec_is_operand(em, a))
    {
        op_elem(em, "add", a);
        return 1;
    }
    if (e->kind == IRX_ADD && place_var(em, a) != NULL && em->a_var == place_var(em, a) &&
        is_elem_operand(em, b) && !rec_is_operand(em, b))
    {
        op_elem(em, "add", b);
        return 1;
    }
    /* RULE: when the right operand is an array element, or the left one is and the right
     * one has to be worked out, both operands are DESCRIBED first and what a description
     * left in A or X is saved only when something else needs the register.
     * WHY and LIMIT: the head comment of emit100_pair.inc (tests/oracle100 EL5 to EL9;
     * docs/be-nd100/pair-patterns.md). The forms below stand for every other pair. */
    {
        pair_op po = e->kind == IRX_ADD   ? PO_ADD
                     : e->kind == IRX_SUB ? PO_SUB
                     : e->kind == IRX_MUL ? PO_MUL
                                          : PO_DIV;
        if (pair_wanted(em, po, a, b))
        {
            /* the dividend alone says how it is made 32 bits: the rule at IRX_DIV below,
             * except that a constant dividend is widened with its sign even when the
             * division is marked as one without sign: "100 / sb(i)" is SAA 100 ; SAD SHR
             * 20 (ELA 716-717) */
            pair_arith(em, po, a, b,
                       ((e->no_sign || a->nonneg) && a->kind != IRX_CONST)
                           ? "swap cld sa dd"
                           : ".word " WORD_SAD_SHR_16);
            if (po == PO_DIV && !em->why)
            {
                insn(em, "rdiv st");
                if (e->kind == IRX_MOD)
                {
                    insn(em, "copy sd da"); /* the remainder */
                }
                if (b->kind == IRX_ELEM && byte_elem(b) == NULL)
                {
                    pair_t_wait(em); /* the divisor, a word element, waits in T */
                }
            }
            return 1;
        }
    }
    return 0;
}

/* The operator + for a right side that is not a constant or a frame word. Split out of
 * binary_add(); the code is unchanged. */
static void binary_add_rest(emitter *em, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    if (is_simple(em, b))
    {
        eval(em, a);
        if (place_var(em, b) != NULL && place_var(em, a) != place_var(em, b) &&
            idx_x_holds(em, place_var(em, b)))
        {
            /* RULE: "a + v" with a worked out into A and v known to be in X (it was
             * just used as an index) is one instruction, RADD SX DA (146075B): A := A
             * + X.
             * WHY: "IF ia(p) > 0 THEN 2 + p" of the chat client is LDX ,B p ; LDA I ,X
             * ... ; SAA 2 ; RADD SX DA (CHAT, its real object at 52525-52526, 52532-
             * 52533), and "#a + i =: q(i)" behind "i * 2 =: p(i)" is SAA 141 ; RADD SX
             * DA (tests/oracle100 LVU, listing 513). It is the sum "v + 1" with v in X
             * has (COPY AD1 SX DA) for any A.
             * LIMIT: + only, v a data-element or word of the frame; the subtraction
             * with v in X (RSUB SX DA) was not measured. */
            insn(em, "radd sx da");
        }
        else
        {
            op_simple(em, "add", b); /* a + b, a + 128 */
        }
    }
    else if (is_const(a, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        /* RULE: "k + w" with a small constant k on the left and w worked out is the
         * value of w and AAA k, the form of "w + k" - not ADD through a word.
         * WHY: "4 + inBuf(2) * 256 + inBuf(3) =: p" is ... LBYT ; SHA 10 ; AAA 4 ; ...
         * (the chat server, real object at 43216; BUGS.md nd100 D36). With w a data-
         * element it is the form measured in RG09 555-615 ("5 + a" is SAA 5 ; ADD I a):
         * that is the branch above, for a simple b.
         * LIMIT: + only; "5 * w" was not measured. */
        eval(em, b);
        insn(em, "aaa %d", (int16_t)v);
    }
    else if (is_simple(em, a))
    {
        eval(em, b);
        op_simple(em, "add", a); /* a + b * 2 */
    }
    else if (is_elem_operand(em, b))
    {
        eval(em, a);           /* ia(i) + iz(4): DA1 603-606, */
        op_elem(em, "add", b); /* emit100_data.inc */
    }
    else if (rec_is_operand(em, a))
    {
        /* a record component on the left and something worked out on the right:
         * the right side first, then + the component - "r1.ca + r1.cb * r1.cc" is
         * LDX * ; LDA ,X 1 ; MPY ,X 2 ; ADD ,X 0 (DR5 775-1000; emit100_rec.inc) */
        eval(em, b);
        rec_operand(em, "add", a);
    }
    else if (bytes_operand(em, b))
    {
        /*
         * RULE: "value + BYTES element" with the value worked out and an index that
         * goes into X without A: the value is put into its word of the stack element
         * only in front of the LBYT - behind the index into X and the base into T,
         * which do not need A.
         * WHY: "buf(1) * 256 + buf(2)" is ... LBYT ; SHA 10 ; SAX 2 ; LDT ,B -172 ; STA
         * ,B -166 ; LBYT ; ADD ,B -166 in the chat library module (its real object,
         * listing 365-373; again at 415, 511, and with AAX 1 for the index at 1076:
         * BUGS.md nd100 D21); "x * 2 + s(i)" is LDT * ; STA ,B t ; LBYT ; ADD ,B t
         * (tests/oracle100 DA5, listing 513-516).
         * LIMIT: + only, the BYTES element on the right; measured with a constant
         * index and with "index + 1" behind the same index. Other operators with a
         * BYTES element on the right go the old way (through_temp), unmeasured.
         */
        eval(em, a);
        add_bytes_elem(em, b); /* emit100_data.inc */
    }
    else
    {
        through_temp(em, "add", a, b, NULL); /* (a + 1) + (b - 2) */
    }
}

/* The operator +. Split out of binary(); the code is unchanged. */
static void binary_add(emitter *em, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    if (is_const(b, &v) && v == 0)
    {
        /* RULE: "a + 0" and "a - 0", the constant 0 on the RIGHT, are a and nothing
         * more - no AAA 0.
         * WHY: "a + 0 =: b", "a + (3 - 3) =: b" and "a - 0 =: b" are LDA I a ; STA I b
         * in PLANC-100 F (tests/oracle100 KG9); "0 + a" is written out, SAA 0 ; ADD I
         * a. The 0 may be a part between constants that the front end worked out
         * (fold_constants in lower.c). PLANC-500 G leaves the add out for "a + 0" only.
         * LIMIT: 16-bit values, measured with a data-element of the module on the
         * left; a 32-bit "a4 + 0" was not measured and is not touched
         * (emit100_long.inc). A is what it was, so nothing a program computes changes. */
        eval(em, a);
    }
    else if (is_const(b, &v) && (int16_t)v == 1 && place_var(em, a) != NULL &&
             em->t_var == place_var(em, a) && em->a_var != place_var(em, a))
    {
        /* RULE: "v + 1" with v known to be in T and not in A is one instruction,
         * COPY AD1 ST DA (146565B): A := T + 1.
         * WHY: "b / a =: c ; a + 1 =: d" is ... RDIV ST ; STA I c ; COPY AD1 ST DA ;
         * STA I d (RC02; byte-rules.md 1.10).
         * LIMIT: measured for + 1 only; "v + 2" and "v - 1" with v in T were not in
         * a probe and go the general way (the load from T, then AAA). */
        insn(em, "copy ad1 st da");
    }
    else if (is_const(b, &v) && (int16_t)v == 1 && place_var(em, a) != NULL &&
             em->a_var != place_var(em, a) && idx_x_holds(em, place_var(em, a)))
    {
        /* RULE: "v + 1" with v known to be in X (it was just used as an index) and
         * not in A is one instruction, COPY AD1 SX DA (146575B): A := X + 1.
         * WHY: "ia(n) =: k ; ib(n) + k =: k ; n + 1 =: n" is ... COPY AD1 SX DA ; STA
         * I n (tests/oracle100 EL1, listing 576-577) - the instruction the end of a
         * FOR has (loop_step).
         * LIMIT: + 1 only, as for T above; X is known to hold v only by the rule of
         * emit100_idx.inc. */
        insn(em, "copy ad1 sx da");
    }
    else if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        eval(em, a);
        insn(em, "aaa %d", (int16_t)v); /* PT 4: a + 5, a + 127 */
    }
    else if (b->kind == IRX_LOCAL && b->shape == 2 && is_place(em, a) && a->shape != 2)
    {
        /* RULE: "v + MAXINDEX(s,1)" (or MININDEX) with v a data-element is worked
         * out as the word of the descriptor first, then + v.
         * WHY: "v + MAXINDEX(s,1) =: g" is LDA ,B -170 ; ADD ,B -167 ; STA I g with s
         * at -172 to -170 and v at -167 (tests/oracle100 RM2, listing 474-476): to
         * the real compiler the word of a descriptor is a value that is worked
         * out, not a data-element (place_var gives it no name for the same reason).
         * LIMIT: + only, with a data-element on the left; other operators and two
         * words of descriptors go the general way, as SA1 has them ("MAXINDEX(s,1) -
         * MININDEX(s,1) + 1" is LDA ,B ; SUB ,B ; AAA 1). */
        eval(em, b);
        op_simple(em, "add", a);
    }
    else
    {
        binary_add_rest(em, a, b);
    }
}

/* The operator -. Split out of binary(); the code is unchanged. */
static void binary_sub(emitter *em, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    if (is_const(b, &v) && v == 0)
    {
        eval(em, a); /* a - 0: a, no instruction (see "a + 0") */
    }
    else if (is_const(b, &v) && -(int16_t)v >= -128 && -(int16_t)v <= 127)
    {
        eval(em, a);
        if (named_tvar(em, b) != NULL && em->t_var == named_tvar(em, b))
        {
            /* RULE: "x - k" with k a NAMED constant that T holds (the relation in front
             * of it loaded it with SAT) is RSUB ST DA, as for a constant that is in a
             * word of a list (named_tvar above).
             * WHY: "IF code >= k ... code - k =: n" of the chat client is SAT 75 ; SKP DA
             * GRE ST ; JMP ; RSUB ST DA (CHAT, its real object at 43065-43067, and at
             * 46527-46531 with a smaller constant).
             * LIMIT: - only, named constants; "+" with T holding the constant was not
             * measured. */
            insn(em, "rsub st da");
        }
        else
        {
            insn(em, "aaa %d", -(int16_t)v); /* b - 5, a - 128 */
        }
    }
    else if (is_simple(em, b))
    {
        eval(em, a);
        op_simple(em, "sub", b); /* b - a, a - 129 */
    }
    else if (is_elem_operand(em, b))
    {
        eval(em, a);           /* x - ia(i): DA7 1375-1377, */
        op_elem(em, "sub", b); /* emit100_data.inc */
    }
    else if (is_simple(em, a))
    {
        through_temp(em, "sub", b, a, NULL); /* a - (b - 5) */
    }
    else
    {
        both_wait(em, a, b, "sub", NULL); /* (g + 1) - (h - 2) */
    }
}

/*
 * RULE: "a * c" with the constant c on the RIGHT a power of two from 2 to 16384
 * is a shift, SHA n with c = 2^n; every other multiplication is MPY.
 * WHY (tests/oracle100 SH1 with an INTEGER, SH2 with an INTEGER RANGE (0:65535) -
 * the same code for both): v * 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 4096 and
 * 16384 are SHA 1, 2, 3, 4, 5, 6, 7, 10, 11, 12, 14, 16 (octal; SH1 listing 764-766
 * for 16384); v * 32768, v * (-2), v * (-4), v * (-256), v * 3 and v * 0 are MPY *
 * (a word with the constant; 1003-1005 for 32768, 1156-1160 for 0); "v * 1" is
 * v and nothing more, LDA I v ; STA I k (1140-1141); "2 * v", "256 * v" and "1024
 * * v", the constant on the LEFT, are the constant into A and MPY I v. A division
 * by a power of two is never a shift: v / 2 is SAD SHR 20 ; SAT 2 ; RDIV ST, and
 * so are / 4, / 8, / 16, / 256, / 1024, / 16384 and MOD 2, MOD 256.
 * It was the first difference of the chat library module against the real
 * object: "* 256" is SHA 10 (BUGS.md nd100 D21).
 * LIMIT: the shift is the machine's SHA, which is what the real compiler writes;
 * the constant on the left with v known to be in A goes the way of "v * c"
 * (the rule further up, RC01 / RC02: "2 * c" is SHA 1).
 */
/* The operator *. Split out of binary(); the code is unchanged. */
static void binary_mul(emitter *em, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    if (is_const(b, &v) && v >= 2 && v <= 16384 && (v & (v - 1)) == 0)
    {
        int n = 0;
        while ((1 << n) < v)
        {
            n++;
        }
        eval(em, a);
        insn(em, "sha %d", n); /* a * 2, * 4 ... * 16384 */
    }
    else if (is_const(b, &v) && v == 1)
    {
        eval(em, a); /* a * 1: a, no instruction */
    }
    else if (is_simple(em, b))
    {
        eval(em, a);
        op_simple(em, "mpy", b); /* a * b, a * 9 */
    }
    else if (is_simple(em, a))
    {
        eval(em, b);
        op_simple(em, "mpy", a); /* a * (b - 1) */
    }
    else if (is_elem_operand(em, b))
    {
        /* not in a probe with two elements; the form is the one of + (DA1 603-606)
         * and of "x * ia(i)", which takes the element first (DA7 1415-1417) */
        eval(em, a);
        op_elem(em, "mpy", b); /* emit100_data.inc */
    }
    else
    {
        through_temp(em, "mpy", a, b, NULL); /* (a + b) * (b - a) */
    }
}

/* Nothing is done about a divisor of 0: the instruction is RDIV ST as the real
 * compiler writes it, and the result is the machine's and the library's. Measured
 * on PLANC-100 F: 10 / 0 prints 0 with no handler, and with ON OVERFLOW in force
 * the handler runs (docs/be-nd100/nd100-vs-nd500.md 3.5, probes TRAP1, TRAP2).
 * That is NOT the ND-500's answer (the largest value, no handler); do not bring
 * the ND-500 rule over. */
/*
 * RULE: "a MOD b" is the division "a / b" and then COPY SD DA (146115B): RDIV ST
 * leaves the quotient in A and the remainder in D, and the remainder is taken.
 * WHY: "tl MOD 7 =: k" is LDA I tl ; SAD SHR 20 ; SAT 7 ; RDIV ST ; COPY SD DA ;
 * STA I k (tests/oracle100 EM1, listing 523-530); with a data-element "k MOD
 * at", LDT I at (545-552); with a divisor that is worked out, "tl MOD (at +
 * 3)", the divisor waits in a word of the stack element as for "/" (635-645).
 * -7 MOD 3 prints -1: the remainder has the sign of the dividend.
 * LIMIT: the forms are those "/" has below; nothing else was probed.
 */
/*
 * RULE: the DIVIDEND alone decides how it is made 32 bits for RDIV: one that is
 * never negative with ZEROS, "SWAP CLD SA DD" (A into D, A := 0); any other with
 * its sign, SAD SHR 20 - whatever the divisor is, for "/" and for MOD alike.
 * WHY (u an INTEGER RANGE (0:65535), b and b2 (0:255), w an INTEGER):
 *     v1 / 7       LDA I v1 ; SWAP CLD SA DD ; SAT 7 ; RDIV ST   60000 / 7 prints
 *                  8571                        (tests/oracle100 N100J 1014-1017)
 *     u1 / u2      LDA I u1 ; SWAP CLD SA DD ; LDT I u2 ; RDIV ST    (N100J 1035-1040)
 *     u / w        LDA I u ; SWAP CLD SA DD ; LDT I w ; RDIV ST      (LT 736-741)
 *     b / w        the same                                           (LU 743-746)
 *     u MOD w, b MOD w, b MOD b2   the same and COPY SD DA      (LU 563-567, 764, 1072)
 *     u MOD 7, b MOD 7   LDA ; SWAP CLD SA DD ; SAT 7 ; RDIV ST ; COPY SD DA
 *                                                               (LU 665-671, 1006)
 *     w / b        LDA I w ; SAD SHR 20 ; LDT I b ; RDIV ST: the dividend has a
 *                  sign                                         (LU 1030-1033)
 * The front end marks only a division of TWO such values (ir.h, no_sign: its
 * rule is the ND-500's), so the dividend's own mark is read here too.
 * LIMIT: measured with a constant and with a data-element as the divisor; a
 * divisor that has to be worked out is refused. A divisor of a type that reaches
 * above 32767 never comes here: the front end makes that a 32-bit division
 * (divide() in lower.c, rule 1), a call of the library (emit100_long.inc; "w / u"
 * is LU 533-546).
 */
/* The operators / and MOD. Split out of binary(); the code is unchanged. */
static void binary_div(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b)
{
    int32_t v;

    if (e->no_sign || (a->nonneg && a->kind != IRX_CONST))
    {
        if (!is_simple(em, b))
        {
            refuse(em, "a division without sign by a value that has to be worked out");
            return;
        }
        eval(em, a);
        insn(em, "swap cld sa dd");
        if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
        {
            insn(em, "sat %d", (int16_t)v);
        }
        else
        {
            op_simple(em, "ldt", b);
        }
        insn(em, "rdiv st");
        if (e->kind == IRX_MOD)
        {
            insn(em, "copy sd da"); /* the remainder */
        }
        return;
    }
    /* PT 4: the dividend in A, widened into A,D; the divisor in T; RDIV ST */
    if (is_const(b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        eval(em, a);
        insn(em, ".word " WORD_SAD_SHR_16);
        insn(em, "sat %d", (int16_t)v); /* b / 9, b / -7 */
    }
    else if (is_simple(em, b))
    {
        int b_in_a;
        eval(em, a);
        /* A REAL-COMPILER FAULT COPIED (BUGS.md nd100 D12; real-compiler-faults.md): when
         * the divisor is the data-element A was last known to hold, PLANC-100 F takes it
         * from A behind the widening, which has made A the sign word of the dividend:
         * "c / c" is LDA I c ; SAD SHR 20 ; COPY SA DT ; RDIV ST and divides by 0 (RC03
         * 501-504; RC04 516-521 with c loaded just before, 554-557 for MOD, 613-620 with
         * c just stored). Its register memory is not given up by SAD SHR 20 for this
         * choice; ours writes the same and prints the same. */
        b_in_a = place_var(em, b) != NULL && em->a_var == place_var(em, b);
        insn(em, ".word " WORD_SAD_SHR_16);
        if (b_in_a)
        {
            insn(em, "copy sa dt");
        }
        else
        {
            op_simple(em, "ldt", b); /* b / a */
        }
    }
    else if (is_elem_operand(em, b))
    {
        eval(em, a); /* x / ia(i): DA7 1435-1441, */
        insn(em, ".word " WORD_SAD_SHR_16);
        op_elem(em, "ldt", b); /* emit100_data.inc */
    }
    else if (is_simple(em, a))
    {
        through_temp(em, "ldt", b, a, ".word " WORD_SAD_SHR_16); /* b / (a - 9) */
    }
    else
    {
        both_wait(em, a, b, "ldt", ".word " WORD_SAD_SHR_16); /* (h + 1) / (n - 1) */
    }
    insn(em, "rdiv st");
    if (e->kind == IRX_MOD)
    {
        insn(em, "copy sd da"); /* the remainder: see IRX_MOD above */
    }
    if (b->kind == IRX_ELEM && is_elem_operand(em, b))
    {
        pair_t_wait(em); /* the divisor, a word element, waits in T (pair_t_wait) */
    }
}

static void binary(emitter *em, const ir_expr *e)
{
    const ir_expr *a = e->a;
    const ir_expr *b = e->b;
    int32_t v;

    if (binary_early(em, e, a, b))
    {
        return;
    }
    /* RULE: "k + v" and "k * v" with a constant k on the left and v known to be in A are
     * worked out as "v + k", "v * k".
     * WHY: with c in A, "5 + c" is AAA 5, "-5 + c" AAA -5, "300 + c" ADD through a
     * constant word, "5 * c" MPY through a constant word, "2 * c" SHA 1 (RC01, RC02;
     * byte-rules.md 1.3) - the forms of "c + 5", "c * 5".
     * LIMIT: + and * give the same value with the sides changed over. Without v in A the
     * sides stay as written (RG09 555-615). */
    if ((e->kind == IRX_ADD || e->kind == IRX_MUL) && is_const(a, &v) && e->size == 2 &&
        place_var(em, b) != NULL && em->a_var == place_var(em, b))
    {
        a = e->b;
        b = e->a;
    }
    if (binary_late(em, e, a, b))
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_ADD:
        binary_add(em, a, b);
        break;
    case IRX_SUB:
        binary_sub(em, a, b);
        break;
    case IRX_MUL:
        binary_mul(em, a, b);
        break;
    case IRX_MOD:
    case IRX_DIV:
        binary_div(em, e, a, b);
        break;
    default:
        refuse(em, "an operator the ND-100 back end does not make code for yet");
    }
}

/*
 * "++ i" and "-- i" of a one-word data-element of the module or of the stack element, as a
 * statement and as a value. RULE: it is "i + 1 =: i" (or "i - 1"): the value, AAA 1 (AAA -1),
 * the store; the value of the expression is i, which A holds.
 * WHY: tests/oracle100 XI15 "++ i" is LDA I i ; AAA 1 ; STA I i, XI02 "++ i =: k" the same
 * with STA I k behind, XI22 "++ i =: j" then "++ j =: k" is LDA I i ; AAA 1 ; STA I i ; STA I
 * j ; AAA 1 ; STA I j ; STA I k (the real object; the 32-bit pair is long_incr).
 * LIMIT: a plain data-element or a word of the frame. An element or a component is described
 * as an ADDRESS first (XI17 "++ ia(2)" is LDX * (a word with the address) ; AAX 2 ; LDA ,X 0
 * ; AAA 1 ; STA ,X 0; XI19 "++ ia(i)" LDT I i ; LDX * ; RADD ST DX ; ...): refused by name.
 */
/*
 * "++ ia(k)" and "-- ia(k)" of a word element of an array of the module. Returns 1 when the
 * code was written (or refused), 0 when e is not such an element.
 * RULE: the address of the element is made in X first - the word with the address of the
 * array, then the index added - and the element is changed there; the value, the new
 * element, stays in A:
 *     ++ ia(2)      LDX * (the address of ia) ; AAX 2 ; LDA ,X 0 ; AAA 1 ; STA ,X 0
 *     ++ ia(i)      LDT I i ; LDX * ; RADD ST DX ; LDA ,X 0 ; AAA 1 ; STA ,X 0
 * WHY: PLANC-100 F, tests/oracle100 XI17 (a statement), XI12 ("++ ia(2) =: k", then STA I
 * k), XI19 (an index in a data-element); SX05: index 0 has no AAX, an array with the lowest
 * index 1 the same forms (the word holds the address index 0 would have), "j + ++ ia(3)" and
 * "(-- ib(2)) * 2" the forms of binary_early around it; the real objects.
 * LIMIT: an index that is a constant from 0 to 127 or a 16-bit data-element of the module;
 * a word array of the module (not a BYTES, not a parameter, not a component, not one of
 * another module). A negative index and every other place were not measured.
 */
static int incr_elem(emitter *em, const ir_expr *e)
{
    const ir_expr *el = e->b;
    const ir_expr *idx;
    int32_t k;

    if (el->kind != IRX_ELEM || el->size != 2 || el->a == NULL)
    {
        return 0;
    }
    if (el->a->kind != IRX_VAR || el->a->var == NULL || !el->a->var->is_array ||
        el->a->var->external || el->a->var->is_record || el->a->value % 2 != 0 ||
        reca_is_word_elem(el) ||
        byte_elem(el) != NULL)
    {
        return 0;
    }
    idx = index_16(el->b);
    if (idx == NULL)
    {
        return 0;
    }
    if (is_const(idx, &k))
    {
        if (k < 0 || k > 127)
        {
            return 0;
        }
        ref(em, "ldx", base_word_eq(em, el->a->var, el->a->value, el->a->equiv));
        if (k != 0)
        {
            insn(em, "aax %d", (int)k); /* index 0: no AAX (SX05 "++ ia(0)") */
        }
    }
    else if (idx->kind == IRX_VAR && idx->size == 2 && is_global(em, idx))
    {
        ref(em, "ldt i", address_of_x(em, idx));
        ref(em, "ldx", base_word_eq(em, el->a->var, el->a->value, el->a->equiv));
        insn(em, "radd st dx");
    }
    else
    {
        return 0;
    }
    insn(em, "lda ,x 0");
    insn(em, "aaa %d", e->kind == IRX_INCR ? 1 : -1);
    insn(em, "sta ,x 0");
    return 1;
}

static void incr_word(emitter *em, const ir_expr *e)
{
    ir_expr one;
    ir_expr sum;
    ir_expr st;

    if (e->size == 2 && e->b != NULL && incr_elem(em, e))
    {
        return;
    }
    if (e->size != 2 || e->b == NULL || !(is_global(em, e->b) || is_local(em, e->b)))
    {
        refuse(em, "++ or -- of an element, a component or a 32-bit place as a value (the "
                   "real compiler describes the address of an element first: tests/oracle100 "
                   "XI17 to XI20; not built)");
        return;
    }
    memset(&one, 0, sizeof one);
    one.kind = IRX_CONST;
    one.size = 2;
    one.value = 1;
    memset(&sum, 0, sizeof sum);
    sum.kind = e->kind == IRX_INCR ? IRX_ADD : IRX_SUB;
    sum.size = 2;
    sum.a = e->b;
    sum.b = &one;
    memset(&st, 0, sizeof st);
    st.kind = IRX_STORE;
    st.size = 2;
    st.a = &sum;
    st.b = e->b;
    eval(em, &st);
}

/*
 * Which statements may have "++" or "--" as a VALUE. Only the shapes the real compiler was
 * measured on (tests/oracle100 XI01 to XI23; all the real object):
 *     ++ x =: y             a store whose value is the ++ itself, 16 or 32 bits  (XI01 to XI03,
 *                           XI05, XI22)
 *     ++ a4 + 1 =: c4       a 32-bit ++ and a constant                           (XI08)
 *     b4 + ++ a4 =: c4      a 32-bit place and a 32-bit ++                       (XI04)
 * and OUTPUT of a 32-bit ++ (XI06, the caller). Anywhere else the ++ is refused when it is
 * met (eval, long_gen): an index (XI10), two of them (XI13), a relation (XI07) differ from
 * what a general rule would write, or are refused by the operators.
 */
static void incr_site(emitter *em, const ir_expr *e)
{
    const ir_expr *v;
    if (e == NULL || e->kind != IRX_STORE || e->a == NULL)
    {
        return;
    }
    v = e->a;
    if (v->kind == IRX_INCR || v->kind == IRX_DECR)
    {
        em->incr_ok = 1;
        return;
    }
    /* 16 bits: "(++ i) + 1 =: k" (XI09), "k + ++ i =: k" (XI23), "2 * (++ a) =: b" (tutorial
     * T0308) - the ++ beside a simple value, the rule of binary_early */
    if (v->size == 2 && v->a != NULL && v->b != NULL &&
        (v->kind == IRX_ADD || v->kind == IRX_SUB || v->kind == IRX_MUL || v->kind == IRX_DIV))
    {
        int left = (v->a->kind == IRX_INCR || v->a->kind == IRX_DECR) && is_simple(em, v->b);
        int right = (v->b->kind == IRX_INCR || v->b->kind == IRX_DECR) && is_simple(em, v->a) &&
                    (v->kind == IRX_ADD || v->kind == IRX_MUL || v->kind == IRX_SUB);
        if (left || right)
        {
            em->incr_ok = 1;
        }
        return;
    }
    /* 32 bits, "++ a4 + ++ b4", "-- a4 - ++ b4", "++ a4 + -- b4", "b4 - -- a4": each
     * side a ++ or -- of a 32-bit data-element or a plain one, at least one ++ or --
     * (tests/oracle100 XI13, XP11 to XP14; long_add, long_sub). incr_ok counts the ++. */
    if ((v->kind == IRX_ADD || v->kind == IRX_SUB) && v->a != NULL && v->b != NULL &&
        v->size == 4)
    {
        int na = long_incr_place(v->a);
        int nb = long_incr_place(v->b);
        if ((na || long_is_place(v->a)) && (nb || long_is_place(v->b)) && (na || nb) &&
            !(na && !nb))
        {
            em->incr_ok = na + nb;
            return;
        }
    }
    if (v->kind == IRX_ADD && v->a != NULL && v->b != NULL && v->size == 4)
    {
        int32_t c;
        if ((v->a->kind == IRX_INCR || v->a->kind == IRX_DECR) && long_const(v->b, &c))
        {
            em->incr_ok = 1;
        }
        else if ((v->b->kind == IRX_INCR || v->b->kind == IRX_DECR) && long_is_place(v->a))
        {
            em->incr_ok = 1;
        }
    }
}

/* The forms of eval() that come before the switch; returns 1 when the code was written.
 * Split out of eval(); the code is unchanged. */
static int eval_early(emitter *em, const ir_expr *e)
{
    /* r CONVERT INTEGER: the REAL in T,A,D, then DNZ; the INTEGER stands in A (RF02, RF07) */
    if (e->kind == IRX_RTOI && e->size == 2 && e->a && e->a->real)
    {
        real_eval(em, e->a);
        insn(em, "dnz -16"); /* DNZ -20 octal */
        return 1;
    }
    if (e->real)
    {
        refuse(em, "a REAL where a 16-bit value is wanted");
        return 1;
    }
    if (pk_eval(em, e)) /* a bit of a pack word or of a row of bits, read or */
    {
        return 1; /* stored into: emit100_packed.inc */
    }
    /* the low word of a 32-bit value ("a4 CONVERT INTEGER") into A: emit100_long.inc. A
     * 32-bit value itself never comes through here - eval() leaves ONE word in A; the
     * places that take a pair call long_eval(), which leaves it in A,D. */
    if (e->kind == IRX_NARROW && e->size == 2 && e->a && long_is_value(e->a))
    {
        long_eval(em, e);
        return 1;
    }
    /* ":=:" as a value: the old content of the place (change_value) */
    if (e->kind == IRX_CHANGE)
    {
        change_value(em, e);
        return 1;
    }
    /* NEW ... IN array: one word, the address (new_value) */
    if (e->kind == IRX_NEW)
    {
        new_value(em, e);
        return 1;
    }
    /* RULE: a 32-bit value where one word is wanted is that value and COPY SD DA: its
     * low word. The front end hands a wider value over as it is (fit() in lower.c: "its
     * user takes the low part"), so it comes here with four bytes.
     * WHY: "h1 + 100000 =: w" with w an INTEGER is the 32-bit sum and COPY SD DA ; STA I
     * w (tests/oracle100 BE05; docs/be-nd100/long-patterns.md 5).
     * LIMIT: only a VALUE of 32 bits; an address is four bytes too and is dealt with or
     * refused below. Not a 16-bit value the front end widened (IRX_WIDEN on top): what
     * asks for one word of that is an address or an index, which have their own ways. */
    if (e->size == 4 && e->kind != IRX_WIDEN && long_is_value(e))
    {
        long_eval(em, e);
        insn(em, "copy sd da");
        return 1;
    }
    /* a store into an array element, which may be one byte wide: emit100_data.inc */
    if (e->kind == IRX_STORE && e->b && e->b->kind == IRX_ELEM)
    {
        elem_store(em, e);
        return 1;
    }
    /* an address, a record component, a store into one: emit100_rec.inc */
    if (rec_eval(em, e))
    {
        return 1;
    }
    if (e->size != 2)
    {
        refuse(em, e->size == 4 ? "arithmetic on 32-bit values (INTEGER4, a wide RANGE)"
                                : "a value of one byte");
        return 1;
    }
    /* a BOOLEAN that is worked out (a relation, NOT, AND, OR): emit100_data.inc. A
     * BOOLEAN constant, place, call or store is done below like any one-word value. */
    if (e->is_bool && bool_value(em, e))
    {
        return 1;
    }
    return 0;
}

/* A constant. Split out of eval(); the code is unchanged. */
static void eval_const(emitter *em, const ir_expr *e)
{
    int32_t v;

    v = (int16_t)e->value;
    if (pk_a_is_true(em, e)) /* TRUE that A holds behind a bit store: emit100_packed.inc */
    {
        return;
    }
    if (named_tvar(em, e) != NULL && em->t_var == named_tvar(em, e))
    {
        /* a named constant that T holds is loaded from T (see named_tvar) */
        insn(em, "copy st da");
        return;
    }
    if (v >= -128 && v <= 127)
    {
        insn(em, "saa %d", v); /* PT 4: 7, -5, 127, -128 */
    }
    else
    {
        ref(em, "lda", named_word(em, e, v)); /* 300, -1000, 128, -129 */
    }
}

/* A data-element of the module. Split out of eval(); the code is unchanged. */
static void eval_var(emitter *em, const ir_expr *e)
{
    if (!is_global(em, e))
    {
        refuse(em, "this kind of data-element (imported, or a part of one)");
        return;
    }
    /* RULE: no "LDA I v" when A is known to hold v.
     * WHY: PLANC-100 F leaves the load out (N100A 502-505, RG01 501-503, N100C
     * 477-503) - byte-rules.md 1.1.
     * LIMIT: a_var is only ever set by the load or the store of v itself and given
     * up by everything that may change A (emit100_regs.inc); leaving the load out
     * must never change what the program computes. */
    if (em->a_var == e->var)
    {
        return;
    }
    /* RULE: a data-element that T is known to hold is loaded from T: "COPY ST DA".
     * WHY: "IF a < b AND b < 9" is LDA I a ; LDT I b ; SKP DA LST ST ; JMP ; COPY ST
     * DA ; SAT 11 ; SKP DA LST ST (tests/oracle100 DB2, listing 701-707; again at
     * 732-737 and DB3 517, 562) - no LDA I b.
     * LIMIT: t_var is given up by everything that may change T or the data-element
     * (emit100_regs.inc), so the value loaded is the one LDA I would load. */
    if (em->t_var == e->var)
    {
        insn(em, "copy st da");
        return;
    }
    /* RULE: a data-element that X is known to hold as an index (and neither A nor T
     * holds) is loaded from X: "COPY SX DA" (146175B).
     * WHY: "sb(i + j) =: sa(i) ; sb(i + j) =: sa(k - 1)" is ... LDX I i ; LDT * ; SBYT
     * ; COPY SX DA ; ADD I j (tests/oracle100 EL3, listing 665-671; the word array
     * the same, EL4 631-634) - no LDA I i. It is the load of "v + 1" with v in X,
     * COPY AD1 SX DA (binary), without the 1.
     * LIMIT: X is known to hold the data-element only by the rule of
     * emit100_idx.inc, which reads every line written since the load, so the value
     * is the one LDA I would load. Measured for a data-element of the module; a
     * word of the frame is loaded with LDA ,B as before. A before T before X: only
     * the case with neither A nor T was measured. */
    if (idx_x_holds(em, e->var))
    {
        insn(em, "copy sx da");
        /* RULE: A is known to hold the data-element it was loaded with, as after
         * any load (byte-rules.md 1.1).
         * WHY: "IF memberUsed(i) >< 0 THEN IF i >< skipSlot THEN sameRoom(i, ...)"
         * of the chat server is ... LDX ,B i ; LDA ,X I memberUsed ; JAZ ; COPY SX DA
         * ; LDT ,B skipSlot ; SKP DA UEQ ST ; JMP ; LDX ,B -176 ; STA ,X 6 - the
         * first argument i is not loaded again (CHATSV, listing 23213 of the real
         * object; BUGS.md nd100 D36). */
        em->a_var = e->var;
        return;
    }
    ref(em, "lda i", address_of_x(em, e)); /* PT 2 */
}

/* A word of the frame. Split out of eval(); the code is unchanged. */
static void eval_local(emitter *em, const ir_expr *e)
{
    /* RULE: no "LDA ,B d" when A is known to hold that word of the frame.
     * WHY: "p =: x ; x + 1 =: y" is LDA ,B p ; STA ,B x ; AAA 1 (RL01 463-466; BE01
     * 603-605; byte-rules.md 1.9) - the rule of IRX_VAR above for a parameter, the
     * value word or a local.
     * LIMIT: as there; a_var names a word of the frame only after its own load or
     * store (emit100_regs.inc, regs_insn). */
    if (em->a_var != NULL && em->a_var == place_var(em, e))
    {
        return;
    }
    /* RULE: a word of the frame that T is known to hold is loaded from T: COPY ST DA
     * - the rule of IRX_VAR above for a parameter, the value word or a local.
     * WHY: "IF 3 + nl > room THEN room - 3 =: r" is SAA 3 ; ADD ,B nl ; LDT ,B room ;
     * SKP DT LST SA ; JMP ; COPY ST DA ; AAA -3 ; STA ,B r (tests/oracle100 RL07,
     * listing 475-504) - found in the first real program compared, the chat
     * library module (BUGS.md nd100 D21).
     * LIMIT: t_var is given up by everything that may change T or the word
     * (emit100_regs.inc), so the value is the one LDA ,B would load. */
    if (em->t_var != NULL && em->t_var == place_var(em, e))
    {
        insn(em, "copy st da");
        return;
    }
    /* RULE: a word of the frame that X is known to hold as an index (and neither A
     * nor T holds) is loaded from X: COPY SX DA - the rule of IRX_VAR above for a
     * parameter or a local.
     * WHY: "1 =: ia(n) ; n + 5 =: m" with the local n is SAA 1 ; LDX ,B n ; STA ,X I ;
     * COPY SX DA ; AAA 5 ; STA ,B m (tests/oracle100 ELC, listing 612-617); a
     * parameter the same (634-641), and behind a load of an element (656-662). It
     * was the one word in which the chat source CHATVT differed from its real
     * object (listing 2524).
     * LIMIT: X is known to hold the word only by the rule of emit100_idx.inc, which
     * reads every line written since the load. */
    if (place_var(em, e) != NULL && idx_x_holds(em, place_var(em, e)))
    {
        insn(em, "copy sx da");
        em->a_var = place_var(em, e); /* as above: A holds what it was loaded with */
        return;
    }
    place_op(em, "lda", e); /* BE01 604: LDA ,B -172 */
}

/* The value of a 16-bit expression into the A register. */
static void eval(emitter *em, const ir_expr *e)
{
    if (em->why)
    {
        return;
    }
    if (eval_early(em, e))
    {
        return;
    }
    switch (e->kind)
    {
    case IRX_CONST:
        eval_const(em, e);
        if (e->shape == 1)
        {
            /* "ABS set" (ir.h, IRX_CONST shape 1 on the ND-100): the number, then COPY SA DA
             * (146155B) - "ABS w =: n1" is SAA 7 ; COPY SA DA ; STA I n1, 0:99 LDA * (128) ;
             * COPY SA DA (PLANC-100 F, tests/oracle100 SU06 536-554) */
            insn(em, "copy sa da");
        }
        break;
    case IRX_VAR:
        eval_var(em, e);
        break;
    case IRX_NEG:
        eval(em, e->a);
        /* PT 4: COPY CM2 SA DA, 146755B. nd100-as gives "cm2" another value (it writes
         * 147355B); "cm1 ad1" is the same word 146755B (probe N100A, "- a =: c";
         * BUGS.md nd100 D6). Do not write "cm2" here. */
        insn(em, "copy cm1 ad1 sa da");
        break;
    case IRX_ADD:
    case IRX_SUB:
    case IRX_MUL:
    case IRX_DIV:
    case IRX_MOD:
        binary(em, e);
        ovf_after(em, e, 0); /* ON OVERFLOW: the test behind the operator's instruction */
        break;
    case IRX_AND:
    case IRX_OR:
    case IRX_XOR:
        word_op(em, e); /* emit100_bits.inc */
        break;
    case IRX_INV: /* emit100_shift.inc */
        word_inv(em, e);
        break;
    case IRX_ABS:
        word_abs(em, e);
        break;
    case IRX_SHIFT:
        word_shift(em, e);
        break;
    case IRX_POW:
        word_pow(em, e);
        break;
    case IRX_STORE:
        eval(em, e->a);
        if (is_local(em, e->b))
        {
            place_op(em, "sta", e->b); /* BE01 605: STA ,B -170 */
            break;
        }
        if (!is_global(em, e->b))
        {
            refuse(em, "a store into anything but a 16-bit data-element of the module or "
                       "of the routine");
            return;
        }
        ref(em, "sta i", address_of_x(em, e->b)); /* PT 2: STA I * n */
        break;
    case IRX_LOCAL:
        eval_local(em, e);
        break;
    case IRX_CALL:
        call_routine(em, e, 1);
        break;
    case IRX_INCR:
    case IRX_DECR:
        if (!em->incr_ok)
        {
            refuse(em, "++ or -- as a value in this place (only the shapes of tests/oracle100 "
                       "XI01 to XI23 that were measured are built: incr_site)");
            break;
        }
        em->incr_ok = 0;
        incr_word(em, e);
        break;
    case IRX_ELEM:
        elem_load(em, e); /* emit100_data.inc */
        break;
    case IRX_WIDEN:
        /* a BYTES element read as a word (LBYT): emit100_data.inc */
        if (byte_elem(e) != NULL)
        {
            elem_load(em, byte_elem(e));
        }
        else
        {
            refuse(em, "a value of one byte made a word (only a BYTES element is done)");
        }
        break;
    case IRX_IO_VALUE:
        input_value(em, e); /* emit100_input.inc */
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
    {
        return e;
    }
    if (e->kind == IRX_WIDEN && e->a->size == 2 && !e->a->nonneg && !e->a->is_bool)
    {
        return e->a;
    }
    return NULL;
}

/* Both sides of a relation wait or are worked out in turn. Split out of rel_operands();
 * the code is unchanged. */
static void rel_both_wait(emitter *em, const ir_expr *a, const ir_expr *b)
{
    /* a + 1 = b - 292: the left side waits in the frame, the right side goes from A
     * to T, the left side comes back into A.
     * RULE: the out-value of a call that was saved in a word of the stack element
     * because FREES had to be restored (call_routine) waits in THAT word: it is not
     * loaded back and stored again; and a right operand that is such a call is taken
     * from its word, LDA left ; LDT right.
     * WHY: "checkB('...', xrAddrOf(buf) = xrAddrOf(nm), FALSE)" with a BYTES argument
     * is ... JPL ; JPL ; STA ,B -167 ; LDA ,B -176 ; AAA -11 ; STA ,B -176 ; AAA 11 ;
     * STA ,B -176 ; ... JPL ; JPL ; STA ,B -163 ; LDA ,B -176 ; AAA -11 ; STA ,B -176 ;
     * LDA ,B -167 ; LDT ,B -163 ; SKP DA EQL ST (the chat test program CHATTST, its
     * real object at 15421-15446; BUGS.md nd100 D37). It is the order of both_wait for
     * "fact(3) - fact(4)" (BE01 1354) with the call's own word as the waiting word.
     * LIMIT: 16-bit out-values; a left call without a saved value, or any other left
     * operand, waits as before. Measured with two calls, not with one. */
    int t;
    int t2 = 0;
    if (a->kind == IRX_CALL && a->callee != NULL && a->callee->out_size == 2)
    {
        call_routine(em, a, 2);
        t = em->call_kept;
        if (t == 0)
        {
            t = temp_get(em);
            insn(em, "sta ,b %d", t);
        }
    }
    else
    {
        eval(em, a);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
    }
    if (b->kind == IRX_CALL && b->callee != NULL && b->callee->out_size == 2)
    {
        call_routine(em, b, 2);
        t2 = em->call_kept;
    }
    else
    {
        eval(em, b);
    }
    if (t2 != 0)
    {
        insn(em, "lda ,b %d", t);
        insn(em, "ldt ,b %d", t2);
        temp_put(em);
    }
    else
    {
        insn(em, "copy sa dt");
        insn(em, "lda ,b %d", t);
    }
    temp_put(em);
}

/* The sides of a relation that are neither a constant nor a pair. Split out of rel_operands();
 * the code is unchanged. */
static void rel_operands_rest(emitter *em, const ir_expr *a, const ir_expr *b)
{
    if (place_var(em, b) != NULL && em->a_var == place_var(em, b) &&
        ((place_var(em, a) != NULL && place_var(em, a) != place_var(em, b)) ||
         (a->kind == IRX_ELEM && !rec_is_operand(em, a) && is_elem_operand(em, a)) ||
         bytes_operand(em, a)))
    {
        /* RULE: the right side of a relation that is known to be in A goes from A to T,
         * then the left side is loaded.
         * WHY: "a + 1 =: b ; IF a < b" is ... STA b, COPY SA DT, LDA a, SKP DA LST ST
         * (PS116 654-657); "b =: c ; IF a > c" the same with SKP DT LST SA (RG07
         * 634-637) - byte-rules.md 1.4.
         * The same with words of the frame: "p =: x ; q =: y ; IF x < y" is ... STA ,B y ;
         * COPY SA DT ; LDA ,B x ; SKP DA LST ST (RL02), and the limit of a FOR that was
         * just worked out into its word (N100I 734-737).
         * The left side may be a word element whose index does not need A: "want =: ...
         * ; IF rowShown(i) >< want" is STA ,B want ; COPY SA DT ; LDX ,B i ; LDA ,X I
         * rowShown ; SKP DA UEQ ST (the chat client CHAT, real object at 44001; BUGS.md
         * nd100 D42 place 2), not LDT ,B want behind the element.
         * ROUND TWELVE (D43 item 7, probes EF1 to EF7): a BYTES element of the module or of a
         * parameter on the left, and a word element whose index is "data-element +/- a
         * constant" (the index into X first, then COPY SA DT): rel_left_elem.
         * LIMIT: the right side is a one-word place (data-element of the module, parameter,
         * local), the left side such a place, a word element (is_elem_operand, not a
         * record component) or a BYTES element (bytes_operand); the same value is compared as
         * with LDA, LDT. */
        if (!rel_left_elem(em, a, b))
        {
            insn(em, "copy sa dt");
            eval(em, a);
        }
    }
    else if (is_global(em, b))
    {
        eval(em, a);
        op_simple(em, "ldt", b); /* a < b */
    }
    else if (is_local(em, b))
    {
        eval(em, a);
        op_simple(em, "ldt", b); /* BE01 560-561: LDT ,B -171 */
    }
    else if (is_elem_operand(em, b))
    {
        /* IF ia(i) > iz(4): the right side is an array element whose index does not
         * need A - LDX I i ; LDA ,X I ia ; SAX 4 ; LDT ,X I iz ; SKP DT LST SA (DA1
         * 762-766; emit100_data.inc). Measured with an element on the left. */
        eval(em, a);
        op_elem(em, "ldt", b);
    }
    else if (is_simple(em, a))
    {
        /* n > one(3), with n a data-element or a constant and the right side worked
         * out: the right side goes from A to T and the left side is loaded, no word of
         * the frame is taken (E 1472-1510: JPL ; JPL ; COPY SA DT ; LDA ,B -171 ; SKP DT
         * LST SA; N100H 670-674: "3 > one(3)" is JPL ; JPL ; COPY SA DT ; SAA 3 ; SKP). */
        eval(em, b);
        insn(em, "copy sa dt");
        eval(em, a);
    }
    else if (bytes_operand(em, b))
    {
        /* a worked-out left side and a BYTES element on the right whose index does not
         * need A: the left side waits in its word between the base and the LBYT (DRD8,
         * DRD7); emit100_data.inc, bytes_rel_right */
        int t;
        eval(em, a);
        t = bytes_rel_right(em, b);
        if (t != 0)
        {
            insn(em, "copy sa dt");
            insn(em, "lda ,b %d", t);
            temp_put(em);
        }
    }
    else if (!is_simple(em, a) && reca_velem_binop(em, RECA_REL, a, b))
    {
        /* IF (n - 30) > ar(i).bi(3): DRU7 (emit100_rec.inc) */
    }
    else
    {
        rel_both_wait(em, a, b);
    }
}

/* Brings the two sides of a relation into A and T; returns 1 for a comparison with 0.
 * Split out of cond_jump(); the code is unchanged. */
static int rel_operands(emitter *em, const ir_expr *e, const ir_expr *a, const ir_expr *b)
{
    int with_zero = 0; /* the right side is the constant 0 */
    int32_t v;

    if (b != NULL && pair_wanted(em, PO_REL, a, b))
    {
        /* an array element on the right, or one on the left and a value that has to be
         * worked out on the right: both sides are described first, then the left one
         * comes into A and the right one into T (emit100_pair.inc; tests/oracle100 EL5,
         * EL8, EL9; BUGS.md nd100 D24) */
        pair_rel(em, a, b);
    }
    else if (is_const(e->b, &v) && (int16_t)v == 0)
    {
        /* a comparison with 0 needs no T: the forms are further down */
        eval(em, a);
        with_zero = 1;
    }
    else if (is_const(e->b, &v) && (int16_t)v >= -128 && (int16_t)v <= 127)
    {
        eval(em, a);
        if (named_tvar(em, e->b) != NULL && em->t_var == named_tvar(em, e->b))
        {
            /* the named constant is in T already (named_tvar) */
        }
        else
        {
            insn(em, "sat %d", (int16_t)v);   /* a = 7, a = -5 */
            em->t_var = named_tvar(em, e->b); /* T holds it, if it is named */
        }
    }
    else if (is_const(e->b, &v))
    {
        eval(em, a);
        {
            /* RULE: T is not loaded again with a CONSTANT of the source it is known to hold.
             * WHY: "IF a >= big THEN ... ENDIF ; x + 1 =: x ; IF x >= big" has one LDT for
             * the two relations (the chat user interface CHATUI, its real object at
             * 31647-31657; BUGS.md nd100 D13): the word of a named constant is one, and T
             * holds it until something changes T or a label is reached (regs_ref).
             * LIMIT: named constants only (named_word); a number has a word of its own
             * every time and is loaded every time, as measured in CP1. */
            int w = named_word(em, e->b, v);
            if (!(em->contents[w].tvar != NULL && em->t_var == em->contents[w].tvar))
            {
                ref(em, "ldt", w); /* b >= 300 */
            }
        }
    }
    else
    {
        rel_operands_rest(em, a, b);
    }
    return with_zero;
}

/* The relation under which the jump is skipped. Split out of cond_jump(); the code is unchanged. */
static ir_cmp skip_relation(const ir_expr *e, int when)
{
    ir_cmp stay; /* the relation under which the jump is skipped */

    stay = e->cmp;
    if (when)
    { /* jump if it holds: stay if the opposite holds */
        switch (e->cmp)
        {
        case IRC_EQ:
            stay = IRC_NE;
            break;
        case IRC_NE:
            stay = IRC_EQ;
            break;
        case IRC_LT:
            stay = IRC_GE;
            break;
        case IRC_GE:
            stay = IRC_LT;
            break;
        case IRC_GT:
            stay = IRC_LE;
            break;
        default:
            stay = IRC_GT;
            break;
        }
    }
    return stay;
}

/* The skip and the jump of a comparison with 0. Split out of cond_jump(); the code is unchanged. */
static void cond_skip_zero(emitter *em, ir_cmp stay, int l)
{
    /* RULE: a comparison with 0 skips on A alone, and where the ND-100 has a jump
     * on A for it the two words become that one instruction when the jump is short
     * (emit100_regs.inc, pool_shorten - the skip is made here because the places of
     * the address words are those of the two-word form).
     * WHY (byte-rules.md 1.8): long jump: SKP DA LST / EQL / UEQ / GRE with nothing
     * as the source, 143005B 140005B 142005B 141005B, then JMP I (PZ1..PZ4 504-505).
     * Short jump: JAP for "< 0", JAN for ">= 0", JAF for "= 0", JAZ for ">< 0"
     * (N100B 1153, 1200, 1211, 1215; RG04 513-601). "> 0" and "<= 0" have no jump
     * on A: SKP LST SA 143050B and SKP GRE SA 141050B, then JMP (N100B 1157, 1204).
     * LIMIT: only with the constant 0 on the right; "0 = a" is the general form in
     * the real compiler too (N100B 1076-1100). The jump on A jumps when the relation
     * does NOT hold, as the skipped JMP does. */
    static const char *const skip[] = {"skp da eql", "skp da ueq", "skp da lst",
                                       "skp da gre", "skp lst sa", "skp gre sa"};
    static const char *const on_a[] = {"jaf", "jaz", "jap", "jan", "", ""};
    int form = stay == IRC_EQ   ? 0
               : stay == IRC_NE ? 1
               : stay == IRC_LT ? 2
               : stay == IRC_GE ? 3
               : stay == IRC_GT ? 4
                                : 5;
    insn(em, "%s", skip[form]);
    jump(em, l);
    set_last_jax(em, on_a[form]);
}

/* The skip of a relation in A and T. Split out of cond_jump(); the code is unchanged. */
static void cond_skip_rel(emitter *em, const ir_expr *e, ir_cmp stay)
{
    switch (stay)
    { /* PT 7, all six measured */
    case IRC_EQ:
        insn(em, "skp da eql st");
        break; /* 140065B */
    case IRC_NE:
        insn(em, "skp da ueq st");
        break; /* 142065B */
    case IRC_LT:
        insn(em, e->no_sign ? "skp da mlst st" : "skp da lst st");
        break; /* A <  T */
    case IRC_GE:
        insn(em, e->no_sign ? "skp da mgre st" : "skp da gre st");
        break; /* A >= T */
    case IRC_GT:
        insn(em, e->no_sign ? "skp dt mlst sa" : "skp dt lst sa");
        break; /* T <  A */
    default:
        insn(em, e->no_sign ? "skp dt mgre sa" : "skp dt gre sa");
        break; /* T >= A */
    }
}

/* Jump to `l` if the condition holds (`when` = 1) or if it does not (`when` = 0). PT 7:
 *     LDA ... ; SAT n / LDT ... ; SKP <the condition under which NO jump is made> ; JMP l */
static void cond_jump(emitter *em, const ir_expr *e, int l, int when)
{
    const ir_expr *a;
    const ir_expr *b;
    int32_t v;
    ir_cmp stay;       /* the relation under which the jump is skipped */
    int with_zero = 0; /* the right side is the constant 0 */

    if (em->why)
    {
        return;
    }
    if (is_const(e, &v))
    { /* WHILE FALSE: JMP */
        if ((v != 0) == (when != 0))
        {
            jump(em, l);
            regs_dead(em); /* always taken: what follows is reached by a label */
        }
        return;
    }
    if (pk_cond(em, e, l, when)) /* a BOOLEAN bit as a condition: emit100_packed.inc */
    {
        return;
    }
    if (e->kind == IRX_SETREL) /* two one-word sets: emit100_set.inc */
    {
        set_cond_jump(em, e, l, when);
        return;
    }
    if (e->kind != IRX_REL)
    {
        /* a BOOLEAN data-element or call, NOT, AND, OR: emit100_data.inc */
        cond_bool(em, e, l, when);
        return;
    }
    /* a relation between two REALs: emit100_real.inc */
    if (e->a && e->a->real)
    {
        real_cond_jump(em, e, l, when);
        return;
    }
    /* a relation between 32-bit values: emit100_long.inc */
    if (long_is_rel(e))
    {
        long_cond_jump(em, e, l, when);
        return;
    }
    a = as_16(e->a);
    b = as_16(e->b);
    if (a == NULL || (b == NULL && !(is_const(e->b, &v) && v >= -32768 && v <= 32767)))
    {
        refuse(em, "a relation between values that are not 16-bit integers");
        return;
    }
    /* RULE: "++ i" or "-- i" of a one-word data-element on the left of a relation with a
     * constant on the right is the ++ as a value (LDA I i ; AAA 1 ; STA I i), then the
     * relation as for any value in A.
     * WHY: PLANC-100 F, `IF ++ i > 3 THEN` is LDA I i ; AAA 1 ; STA I i ; SAT 3 ; SKP DT
     * LST SA ; JMP (tests/oracle100 XI07, measured 2026-12-23).
     * LIMIT: a constant on the right only; any other operand beside the ++ is not
     * measured. */
    if ((a->kind == IRX_INCR || a->kind == IRX_DECR) && a->size == 2 &&
        is_const(e->b, &v) && a->b != NULL && is_global(em, a->b))
    {
        em->incr_ok = 1;
    }
    else if (has_store(a) || has_store(b ? b : e->b))
    {
        refuse(em, "a store or a call inside a relation");
        return;
    }
    with_zero = rel_operands(em, e, a, b);
    stay = skip_relation(e, when);
    /*
     * A relation "without sign" (ir.h: one side is an enumeration, a BYTE or an INTEGER
     * RANGE that is never negative) is the same code with MLST for LST and MGRE for GRE:
     * the two words are compared as numbers from 0 to 65535. = and >< are the same
     * either way.
     * Why: tests/oracle100 N100J - "u1 > u2" (two (0:255)) is LDA ; LDT ; SKP DT MLST SA
     * (520, 143456B); "v1 < 40000" SKP DA MLST ST (606, 143465B); "b1 >= u1" SKP DA MGRE
     * ST (744, 141465B); an enumeration, "c1 > green", SAT 1 ; SKP DT MLST SA (721).
     * One such operand is enough: "w < u1" with w an INTEGER holding -5 is MLST (631) and
     * does not hold. SKP DT MGRE SA (141456B, for <=) was not in a probe: it is the
     * fourth of the same set, and nd100-as writes that word for it.
     */
    if (with_zero)
    {
        if (e->enum_loop_end && stay == IRC_LT)
        {
            /* RULE: the end of a round of FOR over an enumeration IN REVERSE down to its
             * first value is SKP DA MLST (143405B) ; JMP top - A below 0 without sign,
             * which never is, so the loop never ends by itself; no JAP.
             * WHY: PLANC-100 F, tests/oracle100 SU05 561-565 (BUGS.md B43,
             * real-compiler-faults.md 1.10a).
             * LIMIT: lower.c marks only that loop (ir.h enum_loop_end). */
            insn(em, "skp da mlst");
            jump(em, l);
            return;
        }
        cond_skip_zero(em, stay, l);
        return;
    }
    cond_skip_rel(em, e, stay);
    jump(em, l);
}

/* The words of a text, two characters to a word, the first in the high byte, a zero byte
 * to fill the last word (PT 8: 'A12' is 40461B 31000B). Returns its number. */
typedef struct
{
    const char *text;
    uint32_t len; /* a text: its characters; a table: its entries */
    int table;    /* 0: a text; n: the table n - 1 of emit100_case.inc */
} text_ref;

/* The table of a CASE (emit100_case.inc): one label of the routine per value. */
typedef struct
{
    int nlabels;
    int *labels; /* the label of the group each value goes to */
} case_table;

static case_table *ctabs;
static size_t nctabs;
static size_t capctabs;

static text_ref *texts;
static size_t ntexts;
static size_t captexts;

static int text_word(emitter *em, const char *text, uint32_t len)
{
    char w[28];
    text_ref *bigger = (text_ref *)grow(em, texts, &captexts, ntexts + 1, sizeof *texts);
    if (bigger == NULL)
    {
        return 0; /* out of memory: the unit is refused; word 0 is reserved memory */
    }
    texts = bigger;
    texts[ntexts].text = text;
    texts[ntexts].len = len;
    texts[ntexts].table = 0;
    check_fit(em, snprintf(w, sizeof w, "Lt%d", (int)ntexts), sizeof w);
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
    const ir_expr *dev = s->e;
    int32_t v;

    /* a handler in force changes the word behind the call only: error_exit
     * (emit100_on.inc) */
    if (s->leave_slot && (em->sub == NULL || s->leave_slot != em->sub->sub_slot))
    {
        refuse(em, "OUTPUT inside a routine in a routine");
        return;
    }
    if (fmt->len == 0 || fmt->len > 128)
    {
        refuse(em, "an OUTPUT format that is empty or longer than 128 characters");
        return;
    }
    if (is_const(dev, &v) && v >= -128 && v <= 127)
    {
        insn(em, "saa %d", v); /* SAA 1 */
    }
    else if (as_16(dev) && !has_store(as_16(dev)))
    {
        eval(em, as_16(dev));
    }
    else
    {
        refuse(em, "this device number in OUTPUT");
        return;
    }
    /* X := FREES, unless X is known to hold it: the OUTPUT behind "rw(g)" is SAA 1 ; STA
     * ,X 6 with no LDX (BE02 617-620; need_x in emit100_routines.inc) */
    need_x(em);
    insn(em, "sta ,x %d", X_PARAM);
    insn(em, "saa %d", (int)fmt->len - 1);              /* the highest index */
    insn(em, "swap cld sa dd");                         /* into D; A := 0 */
    ref(em, "ldt", text_word(em, fmt->text, fmt->len)); /* the address into T */
    insn(em, "stf ,x %d", X_PARAM + 1);                 /* T, A, D: three words */
}

/* A statement that is an expression: calls, fills, moves, stores, increments.
 * Split out of statement(); the code is unchanged. */
static void statement_eval(emitter *em, const ir_stmt *s)
{
    if (s->e->kind == IRX_CALL)
    { /* a call as a statement */
        call_routine(em, s->e, 0);
        return;
    }
    if (s->e->kind == IRX_MON_CALL)
    { /* emit100_mon.inc */
        mon_call(em, s->e);
        return;
    }
    if (s->e->kind == IRX_FILL)
    { /* a value into a whole BYTES: emit100_fill.inc */
        fill_bytes(em, s->e);
        return;
    }
    /* a text or BYTES moved into BYTES, the library routine 5MOVE:
     * emit100_move.inc */
    if (s->e->kind == IRX_TEXT_MOVE)
    {
        text_move(em, s->e);
        return;
    }
    if (set_statement(em, s->e)) /* INSERT, REMOVE: emit100_set.inc */
    {
        return;
    }
    if (pk_statement(em, s->e)) /* a store into a bit: emit100_packed.inc */
    {
        return;
    }
    /* ADDR of an array into an array pointer: emit100_data.inc */
    if (desc_ptr_store(em, s->e))
    {
        return;
    }
    /* a record stored into a record, 0 into a component: emit100_rec.inc */
    if (rec_statement(em, s->e))
    {
        return;
    }
    /* a REAL stored into a REAL data-element: emit100_real.inc */
    if (s->e->kind == IRX_STORE && s->e->real)
    {
        real_store(em, s->e);
        return;
    }
    /* "INPUT(...) =: v": the value of INPUT stored into a data-element of the module
     * (emit100_input.inc) */
    if (s->e->kind == IRX_STORE && s->e->a->kind == IRX_IO_VALUE && is_global(em, s->e->b))
    {
        em->io_value_ok = 1;
        eval(em, s->e);
        em->io_value_ok = 0;
        return;
    }
    /* a store of a 32-bit value: emit100_long.inc */
    if (s->e->kind == IRX_STORE && long_is_value(s->e))
    {
        long_statement(em, s->e);
        return;
    }
    /* ++ and -- of an element of a 32-bit array as a statement: emit100_long.inc */
    if (long_incr_elem_statement(em, s->e))
    {
        return;
    }
    /* ++ and -- of a 32-bit data-element as a statement (the add of a FOR whose limit
     * is a 16-bit data-element): emit100_long.inc */
    if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && s->e->size == 4 &&
        s->e->b != NULL && long_is_place(s->e->b))
    {
        long_incr(em, s->e);
        return;
    }
    /* ++ and -- of a one-word data-element as a statement (incr_word) */
    if ((s->e->kind == IRX_INCR || s->e->kind == IRX_DECR) && s->e->size == 2)
    {
        incr_word(em, s->e);
        return;
    }
    if (s->e->kind == IRX_LIST_INSERT || s->e->kind == IRX_LIST_APPEND ||
        s->e->kind == IRX_LIST_REMOVE)
    {
        list_statement(em, s->e);
        return;
    }
    if (s->e->kind == IRX_DISPOSE)
    {
        dispose_statement(em, s->e);
        return;
    }
    if (s->e->kind == IRX_CHANGE)
    {
        change_statement(em, s);
        return;
    }
    if (s->e->kind != IRX_STORE)
    {
        refuse(em, "a statement that is not a store or a call");
        return;
    }
    if (store_zero(em, s->e)) /* 0 =: place is STZ */
    {
        return;
    }
    /* RULE: a data-element of the module stored into itself, as a statement, is no
     * instruction at all.
     * WHY: "b =: b" writes nothing in PLANC-100 F, whether A is known to hold b (behind
     * "3 =: b": SAA 3 ; STA I b and then the next statement) or not (behind the ENDIF
     * of an IF with ELSE) - tests/oracle100 KG8 and KGI, where the line stands
     * between an IF and an OUTPUT.
     * LIMIT: one-word data-elements of the module, as a statement. Words of the
     * frame, 32-bit values and a store whose value is used were not measured and go
     * the general way. Nothing is written, so the register memory stays as it is. */
    if (is_global(em, s->e->b) && is_global(em, s->e->a) && s->e->a->var == s->e->b->var)
    {
        return;
    }
    /* RULE: a one-word pointer data-element of the module that X is known to hold
     * (rec_ptr_in_x: X was loaded with its value for a component of the record it points
     * at, a store or a load) is taken from X when it is the value of a store statement:
     * COPY SX DA, then the store as always.
     * WHY: PLANC-100 F, measured 2026-12-24 (tests/oracle100 QL01-QL06, QL08; tutorial
     * T1209 1071-1075): `p.link =: q.link ; q =: p.link` is LDX I p ; LDA ,X 1 ; LDX I q ;
     * STA ,X 1 ; COPY SX DA ; LDX I p ; STA ,X 1; `7 =: q.num ; q =: r` is SAA 7 ; LDX I
     * q ; STA ,X 0 ; COPY SX DA ; STA I r; `q.num =: i ; q =: p.link` (a load through X)
     * the same. Another pointer is loaded as always: `8 =: q.num ; r =: p.link` is LDA I r
     * (QL07).
     * LIMIT: the value of a store statement only. Other reads of such a pointer (in a
     * relation, an argument, OUTPUT) were not measured here and go the general way. */
    if (s->e->a != NULL && s->e->a->kind == IRX_VAR && s->e->a->size == 2 &&
        is_global(em, s->e->a) && !s->e->a->var->external && s->e->a->value == 0 &&
        em->a_var != s->e->a->var && rec_ptr_in_x(em, s->e->a->var))
    {
        insn(em, "copy sx da");
        em->a_var = s->e->a->var;
    }
    eval(em, s->e);
}

/*
 * "value :=: place" (IRX_CHANGE): the value is stored into the place, and the value of the
 * whole is what the place held before (ir.h; RM 6219) - not an exchange. A holds that old
 * content behind the code.
 * Rule, the place a one-word data-element of the module and the value a data-element or a
 *   word element (loaded into T): the old content into A, the value into T, STT:
 *       i :=: j           LDA I j ; LDT I i ; STT I j
 *       i :=: j =: k      the same ; STA I k            (as a value: change_value)
 *       ia(i) :=: k       LDA I k ; LDX I i ; LDT ,X I ia ; STT I k
 * Rule, the place a word element, as a statement, the value a constant, a data-element or a
 *   word element: the old content is saved in a word of the stack element, the store "value
 *   =: place" is made as any store, then the saved word is loaded into A:
 *       ia(1) :=: ia(5)   SAX 5 ; LDA ,X I ia ; STA ,B t ; SAX 1 ; LDA ,X I ia ; SAX 5 ;
 *                         STA ,X I ia ; LDA ,B t
 *       k :=: ia(i)       LDX I i ; LDA ,X I ia ; STA ,B t ; LDA I k ; STA ,X I ia ; LDA ,B t
 * Evidence: PLANC-100 F, tests/oracle100 BE10 line 82 (real code 1341-1350) and SW02
 *   (537-541, 556-561, 574-603, 622-631, 640-645, 654-657).
 * Built (change_worked in emit100_data.inc): a value worked out into an element place, "j + 1
 *   :=: ia(4)" (tests/oracle100 SW06 505-514).
 * Limit, refused by name: an element place used as a value; a place of the frame; anything
 *   with a store or a call in it.
 */
static int change_t_value(emitter *em, const ir_expr *v)
{
    return v != NULL && v->size == 2 && !has_store(v) &&
           (is_global(em, v) || is_elem_operand(em, v));
}

/* The place a one-word data-element: the first rule. Returns 0 (nothing written) when it is
 * not that form. */
static int change_data(emitter *em, const ir_expr *e)
{
    /* RULE: the value itself a ":=:" of this form ("a :=: b :=: c"): the inner one first,
     * its old content waits in a word of the stack element, then LDA I c ; LDT ,B t ;
     * STT I c.
     * WHY: PLANC-100 F, tutorial T0302 line 13 (`a :=: b :=: c =: a`): LDA I b ; LDT I a ;
     * STT I b ; STA ,B -172 ; LDA I c ; LDT ,B -172 ; STT I c ; STA I a (real object
     * 605-614, measured 2026-12-23).
     * LIMIT: the inner ":=:" of the first rule only, one level. */
    if (is_global(em, e->b) && e->a != NULL && e->a->kind == IRX_CHANGE && e->a->size == 2 &&
        e->a->b != NULL && is_global(em, e->a->b) && change_t_value(em, e->a->a))
    {
        int t;
        (void)change_data(em, e->a);
        t = temp_get(em);
        insn(em, "sta ,b %d", t);
        ref(em, "lda i", address_of_x(em, e->b));
        insn(em, "ldt ,b %d", t);
        ref(em, "stt i", address_of_x(em, e->b));
        temp_put(em);
        em->a_var = em->t_var = NULL;
        return 1;
    }
    if (!is_global(em, e->b) || !change_t_value(em, e->a))
    {
        return 0;
    }
    /* LDA I j also when A is known to hold j: "2 =: j ; i :=: j" is SAA 2 ; STA I j ; LDA
     * I j (SW02 535-537) */
    ref(em, "lda i", address_of_x(em, e->b));
    if (is_global(em, e->a))
    {
        op_simple(em, "ldt", e->a);
    }
    else
    {
        op_elem(em, "ldt", e->a);
    }
    ref(em, "stt i", address_of_x(em, e->b));
    /* T still holds the data-element it was loaded with: "i :=: j ; p(i)" goes on with COPY
     * ST DA (SW02 541-542) */
    if (is_global(em, e->a) && place_var(em, e->a) != e->b->var)
    {
        em->t_var = place_var(em, e->a);
    }
    return 1;
}

/* IRX_CHANGE as a value, into A (eval) */
static void change_value(emitter *em, const ir_expr *e)
{
    if (e->size != 2 || e->a == NULL || e->b == NULL || e->real || e->is_bool ||
        !change_data(em, e))
    {
        refuse(em, "\":=:\" of this kind used as a value (not measured on the ND-100)");
    }
}

/* emit100_data.inc, included further down: ":=:" of a value worked out into an element */
static void change_worked(emitter *em, const ir_expr *e);

static void change_statement(emitter *em, const ir_stmt *s)
{
    const ir_expr *e = s->e;
    ir_expr st;
    ir_stmt copy;
    int32_t c;
    int t;

    if (e->size != 2 || e->a == NULL || e->b == NULL || e->a->size != 2 || e->b->size != 2 ||
        e->real || e->is_bool || has_store(e->a) || has_store(e->b))
    {
        refuse(em, "this kind of \":=:\" (not measured on the ND-100)");
        return;
    }
    if (change_data(em, e))
    {
        return;
    }
    if (e->b->kind == IRX_ELEM && is_elem_operand(em, e->b) &&
        !(is_const(e->a, &c) || change_t_value(em, e->a)))
    {
        change_worked(em, e);
        return;
    }
    if (e->b->kind != IRX_ELEM || !is_elem_operand(em, e->b) ||
        !(is_const(e->a, &c) || change_t_value(em, e->a)))
    {
        refuse(em, "\":=:\" into this kind of place, or of a value worked out into an element "
                   "(not built on the ND-100, BUGS.md nd100 D55)");
        return;
    }
    eval(em, e->b);
    if (em->why)
    {
        return;
    }
    t = temp_get(em);
    insn(em, "sta ,b %d", t);
    st = *e;
    st.kind = IRX_STORE;
    copy = *s;
    copy.e = &st;
    statement_eval(em, &copy);
    insn(em, "lda ,b %d", t);
    temp_put(em);
}

/* OUTPUT of a number. Split out of statement(); the code is unchanged. */
static void statement_output_int(emitter *em, const ir_stmt *s)
{
    int32_t v;

    output_head(em, s);
    if (em->why)
    {
        return;
    }
    if (is_const(s->e2, &v))
    {
        /* LDD * n: a constant pair */
        char hi[28];
        char lo[28];
        check_fit(em, snprintf(hi, sizeof hi, "%u", (unsigned)((uint32_t)v >> 16)), sizeof hi);
        check_fit(em, snprintf(lo, sizeof lo, "%u", (unsigned)((uint32_t)v & 0xffffu)),
                  sizeof lo);
        ref(em, "ldd", content_of(em, hi, lo));
    }
    else if (s->e2->kind == IRX_WIDEN && s->e2->size == 4 && s->e2->a->size == 2 &&
             s->e2->a->nonneg && !s->e2->a->is_bool && !has_store(s->e2->a))
    {
        /* RULE: a 16-bit number that is never negative is made the two words of
         * 5UTI4 with ZEROS in the high word: SWAP CLD SA DD (A into D, A := 0),
         * where a number with sign has SAD SHR 20.
         * WHY: "OUTPUT(1,'I8',u)" with u an INTEGER RANGE (0:65535) holding 60000 is
         * LDA I u ; SWAP CLD SA DD ; STD ,X 12 ; JPL I (5UTI4 and prints 60000
         * (tests/oracle100 LD, listing 740-744).
         * LIMIT: a value read from a place or worked out in 16 bits; as below, a
         * call inside it moves FREES. */
        em->block_at = X_PARAM + 4;
        eval(em, s->e2->a);
        em->block_at = 0;
        insn(em, "swap cld sa dd");
        need_x(em);
    }
    else if (s->e2->kind == IRX_WIDEN && s->e2->size == 4 && s->e2->a->size == 2 &&
             !s->e2->a->nonneg && !s->e2->a->is_bool && !has_store(s->e2->a))
    {
        /* The number is the argument at X+10 of an element that has four words
         * written: a call inside it moves FREES past them and loses X (BE01
         * 745-777; frees_add and need_x in emit100_routines.inc). */
        em->block_at = X_PARAM + 4;
        eval(em, s->e2->a);
        em->block_at = 0;
        insn(em, ".word " WORD_SAD_SHR_16); /* the sign into A, A into D */
        need_x(em);                         /* BE01 773-775 */
    }
    else if (long_is_value(s->e2))
    {
        /* RULE: a 32-bit number is worked out into A,D and stored with STD ,X 12; X
         * is loaded with FREES again only if working the number out changed X.
         * WHY: "OUTPUT(1,'I10',c4)" is ... STF ,X 7 ; LDD I c4 ; STD ,X 12 ; JPL I
         * (5UTI4 (tests/oracle100 LA, listing 513-517); an element "la(i)" is LDA I i ;
         * SHA 1 ; COPY SA DX ; LDD ,X I ; LDX ,B -176 ; STD ,X 12 (LK 1254-1262), a
         * record component LDX * ; LDD ,X 4 ; LDX ,B -176 ; STD ,X 12 (LK 1145-1151).
         * LIMIT: a call inside the number moves FREES like any argument at X + 12B
         * (block_at; emit100_routines.inc, frees_add) - not in a probe with 32 bits. */
        em->block_at = X_PARAM + 4;
        /* a pointer call widened to the number of 5UTI4 has its ordinary value (NV04,
         * T1204; call_prelim, BUGS.md nd100 D44) */
        em->ptr_arg = s->e2->kind == IRX_WIDEN && s->e2->a != NULL &&
                      s->e2->a->kind == IRX_CALL && s->e2->a->b != NULL;
        long_eval(em, s->e2);
        em->ptr_arg = 0;
        em->block_at = 0;
        need_x(em);
    }
    else
    {
        refuse(em, "OUTPUT of this kind of number (32-bit, without sign, or with a "
                   "store or a call in it)");
        return;
    }
    insn(em, "std ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, "5UTI4"));
    error_exit(em, s->handler); /* PT 5: the error exit */
}

/* OUTPUT of a BYTES parameter. Split out of statement_output_text(); the code is unchanged. */
static void out_text_desc(emitter *em, const ir_stmt *s, const ir_expr *t)
{
    /* a BYTES parameter: the three words of its descriptor go from the stack
     * element into the new one - LDF ,B -172 ; STF ,X 12 (tests/oracle100 DA3,
     * listing 576-577; docs/be-nd100/data-patterns.md 2.4). X holds FREES since
     * output_head. Limit: a length above 128 is not checked here as it is for a
     * data-element; the library takes what the descriptor says. */
    insn(em, "ldf ,b %d", frame_at(em, t->value));
    insn(em, "stf ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
    error_exit(em, s->handler);
}

/* OUTPUT of a part of an array. Split out of statement_output_text(); the code is unchanged. */
static void out_text_part(emitter *em, const ir_stmt *s, const ir_expr *t)
{
    /* RULE: a part of an array as the text of OUTPUT, "OUTPUT(1,'A1',lineb(k:k))",
     * is made as the part of an array as an argument of a call (part_arg,
     * emit100_part.inc) and written at X + 10B like any text: the highest index
     * into D, the lowest into A, the word for index 0 into T, STF ,B t ; LDF ,B t ;
     * STF ,X 12.
     * WHY: the chat client's putNum, probe LA1 (tests/oracle100 LA1, real object
     * and program file; BUGS.md nd100 D40): ... SAA 1 ; SWAP CLD SA DD ; LDT * ; STF
     * ,X 7 ; LDA ,B k ; COPY SA DD ; LDA ,B k ; LDT * ; STF ,B t ; LDF ,B t ; STF ,X
     * 12 ; JPL I (5UTBY ; JPL I (5ERET.
     * LIMIT: what part_arg takes (one dimension, bounds without a store or a call);
     * a bound that is no 16-bit value is refused there. Measured with BYTES. */
    part_arg(em, t, X_PARAM + 4);
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
    error_exit(em, s->handler);
}

/* OUTPUT of a BYTES whose lowest index is not 0.
 * Split out of statement_output_text(); the code is unchanged. */
static void out_text_low_index(emitter *em, const ir_stmt *s, const ir_expr *t)
{
    /* RULE: OUTPUT of a BYTES whose lowest index is not 0 hands over the three
     * words of its descriptor like an argument: the highest index into D, the
     * lowest into A, the word for index 0 into T.
     * WHY: "OUTPUT(1,'A4',b1)" with b1(1:4) is SAA 4 ; COPY SA DD ; SAA 1 ; LDT * ;
     * STF ,X 12 (tests/oracle100 DA6, listing 603-607; DA10).
     * LIMIT: a lowest index from 1 to 127, BYTES of the module. */
    insn(em, "saa %d", (int)t->hi);
    insn(em, "copy sa dd");
    insn(em, "saa %d", (int)t->lo);
    ref(em, "ldt", base_word_eq(em, t->a->var, bytes_index0(t->a->value), t->a->equiv));
    insn(em, "stf ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
    error_exit(em, s->handler);
}

/* OUTPUT of a BYTES of a routine or of the main program.
 * Split out of statement_output_text(); the code is unchanged. */
static void out_text_frame_bytes(emitter *em, const ir_stmt *s, const ir_expr *t)
{
    /* RULE: OUTPUT of a BYTES declared in a routine or in the main program: the base
     * is the word of the frame that holds the address for index 0, LDT ,B word; the
     * rest is the text of a module BYTES (highest index into D, and the lowest into A
     * when it is not 0).
     * WHY: "OUTPUT(1,'A10',lb)" with lb(0:9) is SAA 11 ; SWAP CLD SA DD ; LDT ,B -172
     * ; STF ,X 12 ; JPL I (5UTBY (tests/oracle100 XB04, XB40).
     * LIMIT: a highest index up to 127. */
    insn(em, "saa %d", (int)t->hi);
    if (t->lo == 0)
    {
        insn(em, "swap cld sa dd");
    }
    else
    {
        insn(em, "copy sa dd");
        insn(em, "saa %d", (int)t->lo);
    }
    insn(em, "ldt ,b %d", frame_at(em, t->a->value));
    insn(em, "stf ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
    error_exit(em, s->handler);
}

/*
 * NEW type IN array, the value (IRX_NEW with an array argument).
 * Rule: the descriptor of the array goes into the new stack element at X + 6 as for an
 *   array argument (desc_arg), the bytes of the type into A, then the library routine 5NEW
 *   with the error exit behind it; A holds the address of the storage:
 *       NEW point IN heap =: p1   SAA 143 ; SWAP CLD SA DD ; LDT * heap ; LDX ,B -176 ;
 *                                 STF ,X 6 ; SAA 4 ; JPL I (5NEW ; JPL I (5ERET ; STA I p1
 *   A pointer on the ND-100 is one word: the 4-byte value of the front end (fit() leaves it
 *   wide, "its user takes the low part") is that one word in A.
 * Evidence: PLANC-100 F, tutorial T1202 (real code 644-654, 655-665), T1207, T1210.
 * NEW without IN (5DEMAND) is the rule inside the function. Limit, refused by name: NEW of an
 * array type (b), NEW without IN under a handler, a type
 *   of more than 127 bytes (SAA only reaches 127; not measured).
 */
static void new_value(emitter *em, const ir_expr *e)
{
    if (e->b != NULL)
    {
        refuse(em, "NEW of an array type (not measured on the ND-100)");
        return;
    }
    if (e->value < 1 || e->value > 127)
    {
        refuse(em, "NEW of a type of more than 127 bytes (not measured on the ND-100)");
        return;
    }
    /* RULE: NEW without IN takes its room from the stack: the bytes of the type into A, JPL I
     * (5DEMAND, the error exit; A holds the address. Like NEW ... IN it takes ONE word of the
     * stack element, whatever the size of the type and however many such NEWs the routine has
     * (the word is taken and given back at once, so a second NEW finds it free).
     * WHY: PLANC-100 F, "NEW point =: p" in a routine is SAA 4 ; JPL I (5DEMAND ; JPL I (5ERET ;
     * STA ,B p (tutorial T1210 461-464). The count word behind 5ENTR is one more than without
     * the NEW for a record of 2 bytes (tests/oracle100 SW07: 4, the same routine with NIL =: p
     * gives 3), of 6 bytes (SW08: 4), and for two NEWs of 4 and 10 bytes with a local behind
     * (SW09: 6 for five words); behind 5INIT in a main program it is 1 (SW10, no other word).
     * LIMIT: NEW without IN under an ON ROUTINEERROR handler was not measured: refused. */
    if (e->a == NULL)
    {
        if (e->handler != 0)
        {
            refuse(em, "NEW without IN under a handler (not measured on the ND-100, BUGS.md "
                       "nd100 D55)");
            return;
        }
        /* the word is given back at once: two NEWs take one word (SW09) */
        (void)temp_get(em);
        temp_put(em);
        insn(em, "saa %d", (int)e->value);
        ref(em, "jpl i", library(em, "5DEMAND"));
        error_exit(em, e->handler);
        return;
    }
    desc_arg(em, e->a, X_PARAM);
    if (em->why)
    {
        return;
    }
    /* RULE: NEW ... IN takes one word of the stack element while it lasts; no instruction
     * names it. WHY: the count word behind 5INIT is 1 for a main program whose only such
     * statement is NEW (tests/oracle100 SW04, SW05, tutorial T1202), 0 for a routine with
     * DISPOSE alone (SW05 drop). What 5NEW keeps there was not read. */
    (void)temp_get(em);
    insn(em, "saa %d", (int)e->value);
    ref(em, "jpl i", library(em, "5NEW"));
    /* RULE: behind 5NEW the word is JPL I (5ERET also when an ON ROUTINEERROR handler is in
     * force; the calls round it jump to the handler. WHY: PLANC-100 F, tutorial T1207 646-647
     * (the OUTPUT before it has JPL * handler, 636); real-compiler-faults.md 2.48. LIMIT:
     * measured in a main program; in a routine inside a routine not measured, refused. */
    if (e->handler != 0 && em->sub != NULL)
    {
        refuse(em, "NEW under a handler in a routine inside a routine (not measured)");
    }
    else if (e->handler != 0)
    {
        ref(em, "jpl i", library(em, "5ERET"));
    }
    else
    {
        error_exit(em, e->handler);
    }
    temp_put(em);
}

/*
 * DISPOSE pointer, a statement (IRX_DISPOSE).
 * Rule: the pointer into A, then the library routine 5DISPOS with the error exit behind it:
 *       77 =: p3.px ; DISPOSE p3   SAA 115 ; LDX I p3 ; STA ,X 0 ; COPY SX DA ;
 *                                  JPL I (5DISPOS ; JPL I (5ERET
 *   (A from X: X still holds the pointer, the register memory of emit100_rec.inc.)
 * Evidence: PLANC-100 F, tutorial T1202 (real code 1136-1143).
 * Limit: a pointer that is one word (a record pointer); the front end refuses DISPOSE of an
 *   array pointer.
 */
static void dispose_statement(emitter *em, const ir_expr *e)
{
    const ir_expr *p = e->a;
    if (p != NULL && p->kind == IRX_WIDEN)
    {
        p = p->a;
    }
    if (p == NULL || p->size != 2)
    {
        refuse(em, "DISPOSE of a pointer that is not one word (the ND-100)");
        return;
    }
    if (p->kind == IRX_VAR && p->var != NULL && !p->var->external && p->value == 0 &&
        em->a_var != p->var && rec_ptr_in_x(em, p->var))
    {
        insn(em, "copy sx da"); /* X still holds the pointer (rec_ptr_in_x) */
    }
    else
    {
        eval(em, p);
    }
    if (em->why)
    {
        return;
    }
    ref(em, "jpl i", library(em, "5DISPOS"));
    error_exit(em, e->handler);
}

/*
 * p INSERT head:link, p APPEND head:link, p REMOVE head:link, statements (IRX_LIST_*).
 * RULE: the record pointer into A, X := the address of the head (LDX * through the word with
 * it), then
 *     INSERT   LDT ,X 0 ; STA ,X 0 ; COPY SA DX ; STT ,X k     (in line: the old head into
 *              the link of the new record, the new record into the head)
 *     APPEND   SAT k ; JPL I (5APPD
 *     REMOVE   SAT k ; JPL I (5REMV
 * k the word of the link component in the record. No error exit word behind 5APPD or 5REMV.
 * WHY: PLANC-100 F, measured 2026-12-23 (tests/oracle100, real objects): `ADDR n1 =: q ; q
 * APPEND head:link` is LDA * ; STA I q ; LDX * ; SAT 1 ; JPL I (5APPD (LP03, LP05, A holds q
 * from the store); `q INSERT head:link` LDA * ; STA I q ; LDX * ; LDT ,X 0 ; STA ,X 0 ; COPY
 * SA DX ; STT ,X 1 (LP04); `q REMOVE head:link` ... SAT 1 ; JPL I (5REMV (LP05).
 * LIMIT: the head a data-element of the module, the pointer one word; a head that is a
 * component or a local was not measured and is refused.
 */
static void list_statement(emitter *em, const ir_expr *e)
{
    const ir_expr *p = e->a;
    const ir_expr *h = e->b != NULL ? e->b->a : NULL;
    int k = (int)e->value / 2;
    if (p != NULL && p->kind == IRX_WIDEN)
    {
        p = p->a;
    }
    if (p == NULL || p->size != 2 || h == NULL || h->kind != IRX_VAR || h->size != 2 ||
        h->var == NULL || h->var->external || h->value != 0 || (e->value & 1) != 0)
    {
        refuse(em, "INSERT, APPEND or REMOVE with a head that is not a data-element of the "
                   "module (not measured)");
        return;
    }
    /* X still holds the pointer: COPY SX DA, as for DISPOSE (tutorials T1203, T1209, T1213:
     * `i =: q.num ; q APPEND head:link` is LDX I q ; STA ,X 0 ; COPY SX DA ; LDX * ...) */
    if (p->kind == IRX_VAR && p->var != NULL && !p->var->external && p->value == 0 &&
        em->a_var != p->var && rec_ptr_in_x(em, p->var))
    {
        insn(em, "copy sx da");
    }
    else
    {
        eval(em, p);
    }
    if (em->why)
    {
        return;
    }
    ref(em, "ldx", base_word(em, h->var, 0));
    if (e->kind == IRX_LIST_INSERT)
    {
        insn(em, "ldt ,x 0");
        insn(em, "sta ,x 0");
        insn(em, "copy sa dx");
        insn(em, "stt ,x %d", k);
        return;
    }
    insn(em, "sat %d", k);
    ref(em, "jpl i", library(em, e->kind == IRX_LIST_APPEND ? "5APPD" : "5REMV"));
}

/* OUTPUT of a text. Split out of statement(); the code is unchanged. */
static void statement_output_text(emitter *em, const ir_stmt *s)
{
    /* PT 8: 5UTBY takes the text as three words at X+10: address, 0, highest index */
    const ir_expr *t = s->e2;
    int word;
    int rec_words = 0; /* BYTES inside a record: the words from the record to them */
    uint32_t high;
    output_head(em, s);
    if (em->why)
    {
        return;
    }
    if (t->kind == IRX_DESC && t->var == NULL)
    {
        out_text_desc(em, s, t);
        return;
    }
    if (t->kind == IRX_SUB_ARR)
    {
        out_text_part(em, s, t);
        return;
    }
    if (t->kind == IRX_ADDR_STR)
    {
        const ir_string *str = &em->unit->strings[t->value];
        if (str->len == 0)
        {
            refuse(em, "OUTPUT of an empty text");
            return;
        }
        word = text_word(em, str->text, str->len);
        high = str->len - 1;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_VAR && t->a->var &&
             t->a->size == 1 && t->lo != 0 && t->lo >= -128 && t->lo <= 127 && t->hi >= t->lo &&
             t->hi <= 127 && (t->a->value == -t->lo || t->lo < 0))
    { /* lo < 0: NB5 */
        out_text_low_index(em, s, t);
        return;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_DESC && t->a->var == NULL &&
             t->lo >= -128 && t->hi <= 127 && t->hi >= t->lo)
    {
        out_text_frame_bytes(em, s, t);
        return;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_VAR && t->a->var &&
             t->a->var->is_record && !t->a->var->is_array && !t->a->var->external &&
             t->a->value % 2 == 0 && t->lo == 0 && t->hi >= 0)
    {
        /* BYTES (0:n) inside a record of the module: "OUTPUT(1,'A5',b1.bs)" is SAA 4 ;
         * SWAP CLD SA DD ; LDT * (the record) ; AAT 1 ; STF ,X 12 (tests/oracle100
         * DRD5 525-531, DR4). A lowest index above 0 was not measured. */
        word = base_word_eq(em, t->a->var, 0, t->a->equiv);
        rec_words = (int)(t->a->value / 2);
        high = (uint32_t)t->hi;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_VAR && t->a->var &&
             t->a->var->is_record && !t->a->var->is_array && !t->a->var->external &&
             t->a->value % 2 == 0 && t->lo == 1 && t->hi >= 1 && t->hi <= 127)
    {
        /* RULE: BYTES (1:n) inside a record of the module: the three words as for a module
         * BYTES with a lowest index above 0, T the word of the component (index 0 is its high
         * byte, layout.inc): SAA n ; COPY SA DD ; SAA 1 ; LDT * (the record) ; AAT w ; STF ,X 12.
         * WHY: tests/oracle100 RLY2, RLY4, RLY7, RLY11 (the component at word 0: no AAT), RLY5,
         * RLY8 (at word 1: AAT 1), all of PLANC-100 F.
         * LIMIT: a lowest index other than 0 or 1 inside a record: not measured, refused below. */
        insn(em, "saa %d", (int)t->hi);
        insn(em, "copy sa dd");
        insn(em, "saa %d", (int)t->lo);
        ref(em, "ldt", base_word_eq(em, t->a->var, 0, t->a->equiv));
        if (t->a->value / 2 != 0)
        {
            insn(em, "aat %d", (int)(t->a->value / 2));
        }
        insn(em, "stf ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
        error_exit(em, s->handler);
        return;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->shape == 1 && t->lo == 0 && t->hi >= 0 &&
             (t->a->kind == IRX_AT || (t->a->kind == IRX_LOCAL && t->a->in_record)))
    {
        /* BYTES (0:n) inside a record behind a pointer, a record parameter, a local record or
         * an element of an array of records (E2b, tests/oracle100 DRT1): the same, T from
         * the pointer, the parameter word, B or the array and then AAT the words in */
        int own_t;
        int ok;
        if (t->hi > 127)
        {
            refuse(em, "OUTPUT of a text longer than 128 characters");
            return;
        }
        /* in an element of an array of records whose index is worked out: the product first,
         * behind the format (tests/oracle100 DRT2, real code 557-571) */
        own_t = velem_text_prep(em, t);
        if (em->why)
        {
            return;
        }
        em->text_t = own_t;
        insn(em, "saa %d", (int)t->hi);
        insn(em, "swap cld sa dd");
        ok = reca_text_t(em, t->a);
        if (own_t != 0)
        {
            temp_put(em);
        }
        em->text_t = 0;
        if (!ok)
        {
            return;
        }
        need_x(em); /* X held the product: LDX ,B -176 again (DRT2 570) */
        insn(em, "stf ,x %d", X_PARAM + 4);
        ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
        error_exit(em, s->handler);
        return;
    }
    else if (t->kind == IRX_ADDR_ARR && t->a && t->a->kind == IRX_VAR && t->a->var &&
             t->a->value == 0 && t->lo == 0 && t->hi >= 0)
    {
        /* an imported BYTES the same, with REF at the word: "OUTPUT(1,'A',gbs)" is
         * SAA 5 ; SWAP CLD SA DD ; LDT * ; STF ,X 12 with REF GBS (tests/oracle100
         * MA1, listing 714-717 and 765) */
        word = address_of_x(em, t->a);
        high = (uint32_t)t->hi;
    }
    else
    {
        refuse(em, "OUTPUT of this kind of text (a part of an array, a parameter, or a "
                   "BYTES that does not start at index 0)");
        return;
    }
    if (high > 127)
    {
        refuse(em, "OUTPUT of a text longer than 128 characters");
        return;
    }
    insn(em, "saa %d", (int)high);
    insn(em, "swap cld sa dd");
    ref(em, "ldt", word);
    if (rec_words != 0)
    {
        insn(em, "aat %d", rec_words);
    }
    insn(em, "stf ,x %d", X_PARAM + 4);
    ref(em, "jpl i", library(em, em->text_lib != NULL ? em->text_lib : "5UTBY"));
    error_exit(em, s->handler);
}

/* RETURN. Split out of statement(); the code is unchanged. */
static void statement_return(emitter *em, const ir_stmt *s)
{
    if (em->rt && !em->rt->is_main)
    {
        routine_return(em, s);
        return;
    }
    if (s->e)
    {
        refuse(em, "RETURN with a value");
        return;
    }
    /* RETURN in the main program is the call of 5QUIT, and like the call of 5LEAV in
     * a routine it leaves the register memory as it was: "IF g = 0 THEN RETURN ENDIF
     * ; g + 1 =: h" is LDA I g ; JAF ; JPL I (5QUIT ; AAA 1 (RL05 720-723; the rule
     * and its limit are at routine_return in emit100_routines.inc). */
    {
        const ir_var *ra = em->a_var;
        const ir_var *rt = em->t_var;
        const ir_var *rz = em->z_var;
        int rx = em->x_frees;
        ref(em, "jpl i", library(em, "5QUIT")); /* PT 3: the program ends */
        em->a_var = ra;
        em->t_var = rt;
        em->z_var = rz;
        em->x_frees = rx;
    }
}

/* ASSERT that did not hold. Split out of statement(); the code is unchanged. */
static void statement_fatal(emitter *em, const ir_stmt *s)
{
    if (s->leave_slot != 0 || s->handler != em->assert_force)
    {
        refuse(em, "an ASSERT inside a routine inside a routine, or whose handler is not "
                   "the one in force by the order of the statements");
        return;
    }
    if (s->handler == 0)
    {
        ref(em, "jpl i", library(em, "5FATA"));
    }
    else
    {
        item *it = new_item(em, IT_JUMP);
        it->n = s->handler - 1;
        it->call = 1;
    }
}

/* Marks whether a ++ or -- of a statement may be written as an increment.
 * Split out of statement(); the code is unchanged. */
static void statement_incr_flag(emitter *em, const ir_stmt *s)
{
    em->incr_ok = 0;
    em->ptr_two = 0;
    if (s->kind == IRS_EVAL)
    {
        incr_site(em, s->e);
        /* RULE: "IND(fq)(x, y) =: place" and "IND(fq)(x, y) op v =: place" (two
         * parameters) are the ordinary call, its value in A, then the operator and the
         * store. WHY: PLANC-100 F, measured 2026-12-23 (real objects): `IND(fq)(3, 4) =: g`
         * is SAA 3 ; LDX ,B -176 ; STA ,X 6 ; SAA 4 ; STA ,X 7 ; LDX I fq ; JPL ,X 0 ; JPL I
         * (5ERET ; STA I g, prints 7 (NV07); `(h, 4)` (NV09), `(ia(2), h)` (NV11), `+ 1`
         * AAA 1 behind the call (NV10). With ONE parameter F writes wrong code (D44,
         * lower.c ptr_value_store100). LIMIT: those two shapes of a store. */
        if (s->e != NULL && s->e->kind == IRX_STORE && s->e->a != NULL)
        {
            const ir_expr *c = s->e->a;
            if (c->kind != IRX_CALL && c->a != NULL && c->b != NULL &&
                (c->kind == IRX_ADD || c->kind == IRX_SUB || c->kind == IRX_MUL))
            {
                c = c->a;
            }
            em->ptr_two = c->kind == IRX_CALL && c->b != NULL && c->nargs == 2;
        }
    }
    else if (s->kind == IRS_OUTPUT_INT && s->e2 != NULL && s->e2->size == 4 &&
             (s->e2->kind == IRX_INCR || s->e2->kind == IRX_DECR))
    {
        em->incr_ok = 1; /* OUTPUT(1,'I12', ++ a4): XI06 */
    }
}

/* ERRETURN, also inside a routine inside a routine (EZ4; routine_erreturn). */
static void statement_erreturn(emitter *em, const ir_stmt *s)
{
    routine_erreturn(em, s);
}

/* A value of a FOR over a list that is the control variable itself ("FOR n IN 3,n,7"):
 * PLANC-100 F writes no store for it, only the JPL to the body - a parameter (EYD 465-466:
 * "JPL * 6 ; JPL * 5"), a local (EYF 467-470) and an INTEGER of the module (EYG 504-505)
 * alike. The store the front end makes in front of the IRS_SUB_CALL is left out. */
static int for_self_item(const emitter *em, const ir_stmt *s)
{
    const ir_expr *st = s->e;
    if (s->next == NULL || s->next->kind != IRS_SUB_CALL || st == NULL ||
        st->kind != IRX_STORE || st->a == NULL || st->b == NULL || st->a->size != 2 ||
        st->b->size != 2)
    {
        return 0;
    }
    if (st->a->kind == IRX_LOCAL && st->b->kind == IRX_LOCAL)
    {
        return st->a->value == st->b->value;
    }
    return is_global(em, st->a) && is_global(em, st->b) && st->a->var == st->b->var;
}

static void statement(emitter *em, const ir_stmt *s)
{
    /* What A, T and X hold is carried from the statement before by the register memory
     * (emit100_regs.inc). */
    if (em->case_skip != NULL)
    {
        /* the compares behind a CASE that is a jump through a table: not written */
        if (s == em->case_skip)
        {
            em->case_skip = NULL;
        }
        return;
    }
    /* the pairs a 32-bit * / MOD kept for its left operand (long_muldiv) are free again */
    while (em->ndeferred > 0)
    {
        slot_free(em, em->deferred[--em->ndeferred]);
    }
    em->block_at = 0;
    if (s->line != 0)
    {
        em->line = s->line; /* for refuse() */
        if (em->dbg_src != NULL)
        {
            em->dbg_pending = s->line; /* -g: the next line made gets a `.stabn 68` entry */
        }
    }
    on_statement_start(em, s); /* emit100_on.inc: the words of the stack element */
    pair_t_drop(em);           /* emit100_pair.inc: no T that waits goes over a statement */
    statement_incr_flag(em, s);
    if (r8_statement(em, s)) /* a REAL8 in the statement: emit100_real8.inc */
    {
        return;
    }
    switch (s->kind)
    {
    case IRS_EVAL:
        if (for_self_item(em, s))
        {
            break; /* nothing written (EYD, EYF, EYG) */
        }
        statement_eval(em, s);
        break;
    case IRS_ASM: /* one instruction of a "$*" line: emit100_asm.inc */
        asm_line(em, s);
        break;
    case IRS_LABEL:
        label(em, s->label);
        case_end_label(em, s->label); /* emit100_case.inc: the table of a CASE */
        break;
    case IRS_CASE:
        case_code(em, s); /* emit100_case.inc */
        break;
    case IRS_JUMP:
        /* The front end makes no jump to the label that follows it (an IF without ELSE:
         * PLANC-100 F writes none, BE04 462-465: "IF p = 0 THEN RETURN ENDIF" is LDA ; JAF ;
         * JPL I and then the next statement; BUGS.md nd100 D7). With an ELSE the jump is
         * written, even behind a RETURN (N100E 565-566). */
        if (on_jump_round(em, s)) /* the jump round a handler: emit100_on.inc */
        {
            break;
        }
        jump(em, s->label);
        regs_dead(em); /* what follows is reached through a label only */
        break;
    case IRS_JUMP_UNLESS:
        cond_jump(em, s->e, s->label, 0);
        break;
    case IRS_JUMP_IF:
        cond_jump(em, s->e, s->label, 1);
        break;
    case IRS_OUTPUT_INT:
        /* PT 8: 5UTI4 takes the number as two words, at X+10 and X+11 */
        statement_output_int(em, s);
        break;
    case IRS_OUTPUT_TEXT:
        statement_output_text(em, s);
        break;
    case IRS_OUTPUT_REAL:
        statement_output_real(em, s); /* emit100_real.inc */
        break;
    case IRS_INPUT_INT:
        input_int(em, s, 0); /* emit100_input.inc */
        break;
    case IRS_INPUT_REAL:
        input_real(em, s); /* emit100_input.inc; a REAL8 is taken by r8_statement first */
        break;
    case IRS_INPUT_TEXT:
        input_text(em, s); /* emit100_input.inc */
        break;
    case IRS_RETURN:
        statement_return(em, s);
        break;
    case IRS_OUTPUT_BOOL:
        output_bool(em, s); /* emit100_data.inc */
        break;
    case IRS_LOOP_UP:
    case IRS_LOOP_DOWN:
        loop_step(em, s, s->kind == IRS_LOOP_DOWN);
        break;
    case IRS_ERRETURN:
        /* On the ND-100 an ERRETURN that no handler takes ends the program with "NO
         * ROUTINEERROR HANDLER, ERRETURN=000007B" (docs/be-nd100/nd100-vs-nd500.md 3.4,
         * probe BE04) - the main program does NOT go on as it does on the ND-500. */
        statement_erreturn(em, s);
        break;
    case IRS_FATAL:
        /* ASSERT that did not hold: the handler of ON ASSERTFALSE in force, or the library's
         * fatal error routine (probes AS1, AS2: "JPL handler" and "JPL I (5FATA" behind the
         * condition's jump over it) */
        statement_fatal(em, s);
        break;
    case IRS_SUB_ENTRY:
    case IRS_SUB_CALL:
    case IRS_SUB_RETURN:
    case IRS_SUB_END:
        if (em->sub != NULL && s->kind == IRS_SUB_RETURN && !em->on_depth &&
            em->for_list && s->slot == em->sub->sub_slot)
        {
            /* RETURN with no value in the body of a FOR over a list in a routine inside a
             * routine: the inner routine's end, LDX ,B r ; JMP ,X 1, straight out of the
             * body (EXE 504-505). With a value it was not measured. */
            if (s->e != NULL)
            {
                refuse(em, "RETURN with a value inside the body of a FOR over a list in a "
                           "routine inside a routine (not measured)");
                break;
            }
            routine_return(em, s);
            break;
        }
        /* the end of the body of a FOR over a list inside the inner routine is the
         * JMP I ,B d of the FOR's own word (EYC 475), not the inner routine's return */
        if (em->sub != NULL && s->kind == IRS_SUB_RETURN && !em->on_depth && !em->for_list)
        {
            routine_return(em, s); /* the end of a routine inside a routine */
            break;
        }
        on_statement(em, s); /* a handler: emit100_on.inc; the rest is refused there */
        break;
    case IRS_INDEX_TRAP: /* the front end refuses the option for the ND-100 already */
        refuse(em, "$OPTION ARRAY-INDEX-CHECK: the test of an index (built for the ND-500 only)");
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

/* Lays the routine out as the real compiler does (emit100_regs.inc, section 2): a first
 * pass that puts every address word on a list and writes the lists where PLANC-100 F
 * writes them, the two shortenings, the addresses that are written, and a check of every
 * reach. `start`: the address of the first line. */
static void settle(emitter *em, int64_t start)
{
    pool_first(em, start);
    pool_shorten(em);
    pool_last(em, start);
    pool_aim(em);
    pool_check(em);
    rec_check(em); /* emit100_rec.inc: the jump of a copy loop */
}

/* -g: the symbols of the object. nd100-as keeps the number of an undefined symbol in 12 bits of
 * the relocation word (bits 15..4, src/ndtools/brf/aout2brf.h), and writes the wrong symbol, without a
 * message, when that number is 4096 or more (measured on CHATSV: 4172 symbols, a REF to XMPFREA
 * came out as MEMBERL). nd100-as numbers the symbols in the order it first meets them
 * (symbol.c, aout16.c sym_remap), and every line entry and every variable stab is a symbol. So
 * with -g every name the text uses (a word that starts with an underscore) is named once with
 * `.globl` right after `.text` (`at`), in front of every stab: the undefined ones then have the
 * lowest numbers, whatever the number of entries behind them. Only names are refused: more
 * than 4096 of them cannot all have a number. Each of these names is global already (an entry
 * of this unit, a routine or data-element of another, a library routine); `.globl` changes
 * nothing for them but their place in the table. aout2brf refuses an object in which an
 * undefined symbol has a number of 4096 or more. */
#define NDAS_MAX_SYMBOLS 4096
static void dbg_names(emitter *em, size_t at)
{
    char *head = NULL;
    size_t hlen = 0;
    size_t hcap = 0;
    size_t names = 0;
    size_t i = 0;
    int in_comment = 0;
    int in_string = 0;

    if (em->dbg_src == NULL || em->why != NULL)
    {
        return;
    }
    for (i = at; i < em->len; i++)
    {
        char c = em->out[i];
        if (c == '\n')
        {
            in_comment = 0;
            in_string = 0;
            continue;
        }
        if (c == '"' && !in_comment)
        {
            in_string = !in_string; /* the text of .stabs and .file: names in it are no symbols */
            continue;
        }
        if (c == '#' && !in_string)
        {
            in_comment = 1; /* a comment to the end of the line: no symbol */
        }
        if (in_comment || in_string || c != '_' || (i > at && (em->out[i - 1] == '_' ||
                                                  isalnum((unsigned char)em->out[i - 1]))))
        {
            continue;
        }
        {
            size_t n = 1;
            size_t k;
            int seen = 0;
            while (i + n < em->len &&
                   (em->out[i + n] == '_' || isalnum((unsigned char)em->out[i + n])))
            {
                n++;
            }
            /* a name already in the list: "\t.globl NAME\n" */
            for (k = 0; k + 8 + n < hlen + 1 && !seen; k++)
            {
                if (memcmp(head + k, "\t.globl ", 8) == 0 && memcmp(head + k + 8, em->out + i, n) == 0 &&
                    head[k + 8 + n] == '\n')
                {
                    seen = 1;
                }
            }
            if (!seen)
            {
                if (hlen + n + 10 > hcap)
                {
                    size_t want = (hcap ? hcap * 2 : 1024) + n + 10;
                    char *grown = (char *)realloc(head, want);
                    if (grown == NULL)
                    {
                        free(head);
                        em->why = "out of memory";
                        return;
                    }
                    head = grown;
                    hcap = want;
                }
                memcpy(head + hlen, "\t.globl ", 8);
                memcpy(head + hlen + 8, em->out + i, n);
                head[hlen + 8 + n] = '\n';
                hlen += n + 9;
                names++;
            }
            i += n - 1;
        }
    }
    if (names > NDAS_MAX_SYMBOLS)
    {
        free(head);
        em->why = "-g: more names than nd100-as can number (4096 undefined symbols in an object, "
                  "12 bits in the relocation word); compile this module without -g";
        return;
    }
    if (hlen > 0)
    {
        out(em, "%*s", (int)hlen, ""); /* room at the end, then the text moves up */
        if (em->why == NULL)
        {
            memmove(em->out + at + hlen, em->out + at, em->len - hlen - at);
            memcpy(em->out + at, head, hlen);
        }
    }
    free(head);
}

/*
 * -g: the stabs of a routine for the debugger's view of its variables (aout2brf.h,
 * AOUT16_N_FUN and AOUT16_N_LSYM): the routine's name at its label, then each named local
 * (ir_frame_name) with its type (docs/debug-types.md; "word" when the front end gave none) and
 * the B displacement this back end gave its first word (frame_peek: "LDA ,B d" reaches it). A
 * local without a type that is not one word, or one whose words the B register does not reach
 * one after the other, is left out. Call it after print_routine, when the frame is laid out.
 */
static void dbg_routine(emitter *em, const ir_routine *rt, const char *label)
{
    const ir_frame_name *nm;
    if (em->dbg_src == NULL || em->why != NULL || rt->name == NULL)
    {
        return;
    }
    out(em, "\t.stabs \"%s\",0x24,0,0,%s\n", rt->name, label);
    for (nm = rt->names; nm != NULL; nm = nm->next)
    {
        int d;
        uint32_t k;
        int whole = 1;
        if (nm->dbg_type == NULL && nm->size != 2)
        {
            continue;
        }
        d = frame_peek(em, (int64_t)nm->offset);
        if (d == FRAME_NONE)
        {
            continue;
        }
        /* a local of several words (a descriptor, a record): the debugger reads them at
         * B + d, B + d + 1, ... - written only when that is where they lie */
        for (k = 1; k < (nm->size + 1u) / 2u; k++)
        {
            if (frame_peek(em, (int64_t)nm->offset + (2 * (int64_t)k)) != d + (int)k)
            {
                whole = 0;
            }
        }
        if (!whole)
        {
            continue;
        }
        out(em, "\t.stabs \"%s:%s:%s\",0x80,0,0,%d\n", rt->name, nm->name,
            nm->dbg_type != NULL ? nm->dbg_type : "word", d);
    }
}

static void print_routine(emitter *em)
{
    size_t i;
    uint32_t last_line = 0; /* -g: the line of the entry written last in this routine */
    for (i = 0; i < em->nitems; i++)
    {
        const item *it = &em->items[i];
        pool_print(em, (int)i); /* a list written in front of this line */
        if (em->dbg_src != NULL && it->dbgline != 0 && it->dbgline != last_line)
        {
            /* one entry for the first instruction of a run of one source line: every entry is
             * a symbol of the object, and nd100-as numbers symbols in 12 bits (dbg_names) */
            last_line = it->dbgline;
            /* the form of ccom -g: N_SLINE (68) with the address given by a label */
            out(em, "\t.stabn 68,0,%u,Lg%d\nLg%d:\n", (unsigned)it->dbgline, em->dbg_n,
                em->dbg_n);
            em->dbg_n++;
        }
        if (it->gone)
        {
            continue; /* the skip of a comparison with 0: see the jump */
        }
        switch (it->kind)
        {
        case IT_INSN:
            if (it->aaa)
            {
                out(em, "\taaa %d\n", arr_start_disp(em)); /* emit100_arrays.inc */
            }
            else
            {
                out(em, "\t%s\n", it->op);
            }
            break;
        /* the word behind the call of 5INIT / 5ENTR: every word after the head that the
         * routine uses - parameters, value word, locals, waiting values (BE01: r3 4) */
        case IT_FRAME:
            out(em, "\t.word %d\n", on_words(em));
            break;
        case IT_REF:
            /* `half`: the second word of a constant pair (emit100_long.inc) */
            if (it->pdist)
            {
                out(em, "\t%s Lp%d-.\n", it->op, it->entry + em->lp_base);
            }
            else if (it->half)
            {
                out(em, "\t%s Lp%d+%d\n", it->op, it->entry + em->lp_base, it->half);
            }
            else
            {
                out(em, "\t%s Lp%d\n", it->op, it->entry + em->lp_base);
            }
            break;
        case IT_LABEL:
            out(em, "Ll%d:\n", it->n + em->ll_base);
            break;
        case IT_BREAK:
            break;
        case IT_JUMP:
            if (it->jax[2] == 'c' && !it->is_long)
            {
                /* JPC, the end of a copy loop (emit100_rec.inc, rec_copy) */
                out(em, "\tjpc Ll%d\n", it->n + em->ll_base);
            }
            else if (it->is_long)
            {
                out(em, "\t%s i Lp%d\n", it->call ? "jpl" : "jmp", it->entry + em->lp_base);
            }
            else if (it->jax[0] && (it->on_a || (i > 0 && em->items[i - 1].gone)))
            {
                out(em, "\t%s Ll%d\n", it->jax, it->n + em->ll_base);
            }
            else
            {
                out(em, "\t%s Ll%d\n", it->call ? "jpl" : "jmp", it->n + em->ll_base);
            }
            break;
        default: /* every kind of line is handled above */
            break;
        }
    }
    pool_print(em, -1);
}

/* ---- routines, parameters, locals, calls ---------------------------------------------- */

#include "emit100_routines.inc"
#include "emit100_arrays.inc"
#include "emit100_case.inc"

/* ---- BOOLEAN values and conditions ---------------------------------------------------- */

#include "emit100_data.inc"

/* ---- records and pointers -------------------------------------------------------------- */

#include "emit100_rec.inc"

/* ---- X as an index, remembered ---------------------------------------------------------- */

#include "emit100_idx.inc"

/* ---- packing by bits: RECORD PACKED and BOOLEAN ARRAY PACKED ----------------------------- */

#include "emit100_packed.inc"
/* a member of a set: IN, INSERT, REMOVE */
#include "emit100_set.inc"

/* ---- a text or BYTES moved into BYTES --------------------------------------------------- */

#include "emit100_move.inc"

/* ---- two operands of which one is an array element: described first ---------------------- */

#include "emit100_pair.inc"

/* ---- 32-bit values: the pairs A,D and L,T ---------------------------------------------- */

#include "emit100_long.inc"

/* ---- ON ROUTINEERROR handlers, the word behind a call, the words of the stack element --- */

#include "emit100_on.inc"

/* ---- MONITOR_CALL ------------------------------------------------------------------------ */

#include "emit100_mon.inc"

/* ---- AND, OR and XOR between 16-bit values ----------------------------------------------- */

#include "emit100_bits.inc"

/* ---- a value stored into a whole BYTES: the loop ------------------------------------------ */

#include "emit100_fill.inc"

/* ---- a part of an array as an argument ---------------------------------------------------- */

#include "emit100_part.inc"

/* ---- an inline assembly line ($*) ----------------------------------------------------- */

#include "emit100_asm.inc"

/* ---- NOT, ABS, SHIFT and ** ------------------------------------------------------------ */

#include "emit100_shift.inc"

/* ---- REAL: T,A,D, LDF STF FAD FSB FMU FDV ------------------------------------------------ */

#include "emit100_real.inc"

/* ---- REAL8: four words, the 5D... routines of the library -------------------------------- */

#include "emit100_real8.inc"

/* ---- a WRITE parameter copied back into an element or a component ------------------------ */

#include "emit100_back.inc"

/* ---- INPUT: 5INI4 and 5INBY --------------------------------------------------------------- */

#include "emit100_input.inc"

/* ---- the module ----------------------------------------------------------------------- */

/* A name as BRF can hold it: 1 to 7 capital letters and digits. */
static int brf_name_ok(const char *name)
{
    size_t n = strlen(name);
    size_t i;
    if (n == 0 || n > 7)
    {
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        if (!((name[i] >= 'A' && name[i] <= 'Z') || (name[i] >= '0' && name[i] <= '9')))
        {
            return 0;
        }
    }
    return 1;
}

/*
 * The data-elements that are declared behind `after` routines of the module, in the order
 * of their places (PT 1). `*placed` counts the words of ALL data-elements written so far
 * (the front end's offsets are places in one data area: lower.c); the return value is
 * the number of words written by this call.
 *
 * RULE: a data-element of the module lies where it is DECLARED: those in front of the
 * first routine in front of it, those between two routines between them - straight
 * behind the address words of the routine in front - and those behind the last routine
 * in front of the eight zero words of the main program.
 * WHY: PLANC-100 F writes its object in one pass, and a one-bank program has one area.
 * tests/oracle100 DP1: the stack array and "a" at 1 and 456, the routine r1 at 457-467,
 * "b := 2" and the text t1 at 470-474, r2 at 475-506, "c", an array and BYTES at
 * 507-514, r3 at 515-525, "d := 4" at 526, the eight zero words at 527 and the main
 * program at 537. It was the first difference of the chat server against its real
 * object: its reason texts, declared in the middle of the source, lie between two
 * routines (listing 23707).
 * LIMIT: the front end says how many routines stand in front of a declaration (ir.h,
 * ir_var.after: routines with a body that are not inside another routine); the
 * data-elements of one place must come in rising order of their offsets, or the unit is
 * refused. Not measured: a data-element behind a routine that has texts of its own -
 * it is written behind those texts, where the routine ends.
 */
static int64_t emit_data(emitter *em, uint32_t after, int64_t *placed)
{
    const ir_unit *u = em->unit;
    size_t i;
    int64_t at = *placed; /* words of the data area written so far */
    int64_t wrote = 0;    /* words written by this call */

    for (i = 0; i < u->nvars; i++)
    {
        const ir_var *v = &u->vars[i];
        int64_t words = ((int64_t)v->size + 1) / 2;
        int64_t k;
        /* a two-bank program (ir_unit.two_bank) with IMPORT or EXPORT of data: the names
         * between two-bank modules were not measured (docs/measurements/
         * two-bank-nd100-2026-11-29.md, "Not measured") */
        if (u->two_bank && (v->external || v->exported) && v->after == after)
        {
            refuse(em, "an imported or exported data-element in a two-bank program "
                       "($SEPARATE-DATA ON; not measured)");
            return wrote;
        }
        /* IMPORT: no room here, the data-element lies in another module (MA1 has no
         * word for gv; emit100_mod.inc) */
        if (v->external)
        {
            continue;
        }
        if (v->after != after)
        {
            continue; /* declared at another place: see the rule above */
        }
        if (v->offset % 2u != 0 || (int64_t)(v->offset / 2u) < at)
        {
            refuse(em, "a data-element that does not start on a word of its own");
            return wrote;
        }
        /* BYTES whose lowest index is odd: PLANC-100 F leaves one unused byte in front,
         * so that the byte of index k is byte k from a word address - b1(1:4) is THREE
         * words and b6(1:3) := 'xyz' is the words 000170B 074572B (tests/oracle100 DA6,
         * listing 457 and 502-503; docs/be-nd100/data-patterns.md 2.7). The front end
         * gives the data-element that byte and puts its start value behind it
         * (fe_bytes_pad in src/planc/fe/layout.inc) for a lowest index above 0; the word of
         * index 0 is bytes_index0 in emit100_data.inc. A NEGATIVE odd lowest index (a
         * warning of PLANC-100 F: NEGATIVE BOUND ILLEGAL) has no such byte there and is
         * refused here, never written with the wrong size (BUGS.md nd100 D13). */
        if ((int64_t)(v->offset / 2u) > at)
        {
            out(em, "\t.space %" PRId64 "\n", (int64_t)(v->offset / 2u) - at);
            wrote += (int64_t)(v->offset / 2u) - at;
            at = (int64_t)(v->offset / 2u);
        }
        /* EXPORT: an ENTR group with the name in front of the data-element, moved to
         * where index 0 would lie for an array (tests/oracle100 MA2, listing lines 1-10;
         * MD2 1-27; emit100_mod.inc, mod_entry_shift) */
        if (v->exported)
        {
            int64_t shift = mod_entry_shift(em, v);
            if (em->why)
            {
                return wrote;
            }
            mod_export(em, v->name, v->alias, shift);
            if (em->why)
            {
                return wrote;
            }
        }
        out(em, "Lv%d:\t\t\t# %s\n", (int)i, v->name ? v->name : "");
        if (em->dbg_src != NULL && v->name != NULL)
        {
            /* -g: the name and what is known of the element, for the debugger's view of the
             * variables (aout2brf.h, AOUT16_N_STSYM). The IR holds sizes, not the PLANC type, so
             * the type says the size: word, byte, N bytes, or an array of those with its bounds. */
            char kind[48];
            unsigned esz = v->elem_size;
            if (esz == 0)
            {
                snprintf(kind, sizeof kind, "bit");
            }
            else if (esz == 1 || esz == 2)
            {
                snprintf(kind, sizeof kind, "%s", esz == 1 ? "byte" : "word");
            }
            else
            {
                snprintf(kind, sizeof kind, "%u bytes", esz);
            }
            if (v->dbg_type != NULL)
            {
                /* the type and layout from the front end (ir.h, ir_var.dbg_type) */
                out(em, "\t.stabs \"%s:%s\",0x26,0,0,Lv%d\n", v->name, v->dbg_type, (int)i);
            }
            else if (v->is_array)
            {
                out(em, "\t.stabs \"%s:%s(%" PRId32 ":%" PRId64 ")\",0x26,0,0,Lv%d\n", v->name, kind,
                    v->lower, (int64_t)v->lower + (int64_t)v->count - 1, (int)i);
            }
            else
            {
                out(em, "\t.stabs \"%s:%s\",0x26,0,0,Lv%d\n", v->name, kind, (int)i);
            }
        }
        if (v->init == NULL)
        {
            out(em, "\t.space %" PRId64 "\n", words);
        }
        else
        {
            for (k = 0; k < words; k++)
            {
                unsigned hi = v->init[2 * k];
                unsigned lo = (uint32_t)((2 * k) + 1) < v->size ? v->init[(2 * k) + 1] : 0u;
                out(em, "\t.word 0x%04x\n", (hi << 8) | lo);
            }
        }
        at += words;
        wrote += words;
    }
    *placed = at;
    return wrote;
}

/*
 * RULE: in a two-bank program ($SEPARATE-DATA ON, ir_unit.two_bank) the data-elements
 * are written into the data area and take no words of the program area: they go into the
 * assembler's data segment (`.data`), the code stays in the text segment. The address
 * the routines and the main program count from is then the program area's own, which
 * starts at 0 with the first routine. In a one-bank program the data-elements stand in
 * the one area between the routines, and the words are counted there.
 * WHY: PLANC-100 F writes the data-elements of TB1 in data mode (DMO, AFL 455, AFL 4,
 * LNF 2) and the routine behind them in program mode from word 1 (PMO, LNF 6); the
 * data-elements declared behind a routine (TB6, y behind sq) go into the data area too
 * (tests/oracle100 TB1, TB6; docs/measurements/two-bank-nd100-2026-11-29.md).
 * Returns the words of the program area the call took.
 */
static int64_t emit_data_part(emitter *em, uint32_t after, int64_t *placed)
{
    if (!em->unit->two_bank)
    {
        return emit_data(em, after, placed);
    }
    out(em, "\t.data\n");
    (void)emit_data(em, after, placed);
    out(em, "\t.text\n");
    return 0;
}

static int64_t emit_main(emitter *em, const ir_routine *rt, int64_t start)
{
    const ir_stmt *s;
    char main_name[MOD_NAME_MAX + 2]; /* "_NAME": emit100_mod.inc */

    if (rt->stack == NULL)
    {
        refuse(em, "a main program without INISTACK");
        return start;
    }
    if (rt->stack_again)
    {
        /* measured on PLANC-500 G only (ir.h, stack_again) */
        refuse(em, "a second INISTACK in the main program (measured on the ND-500 only)");
        return start;
    }
    if (rt->stack->external || !rt->stack->is_array || rt->stack->lower != 0 ||
        rt->stack->elem_size != 2)
    {
        refuse(em, "an INISTACK array that is not an INTEGER ARRAY of this module starting "
                   "at index 0");
        return start;
    }
    /* RULE: the name of the program is cut to its first seven characters like every
     * other name the loader sees, and written with an underscore in front like them.
     * WHY: "PROGRAM : longprogram" is the group MAIN LONGPRO, and the linker's map has
     * LONGPRO (tests/oracle100 MN1, listing 466; emit100_mod.inc, mod_name).
     * LIMIT: letters and digits only (mod_name refuses the rest). */
    if (mod_name(em, rt->name, NULL, main_name) == NULL)
    {
        return start;
    }
    if (!brf_name_ok(main_name + 1))
    {
        refuse(em, "a program name that is not letters and digits");
        return start;
    }
    em->nlabels = rt->nlabels;
    em->label_addr = (int64_t *)calloc((size_t)rt->nlabels + 1u, sizeof *em->label_addr);
    if (em->label_addr == NULL)
    {
        refuse(em, "out of memory");
        return start;
    }

    /* PT 3: SAX 0, the call of 5INIT, and the five words 5INIT reads behind the call: the
     * number of frame words the program uses, the address of the stack array, its length
     * in words, and two zero words. */
    if (em->dbg_src != NULL)
    {
        em->dbg_pending = rt->stack_line; /* -g: this head is the code of INISTACK */
    }
    insn(em, "sax 0");
    ref(em, "jpl i", library(em, "5INIT"));
    new_item(em, IT_FRAME);
    insn(em, ".word Lv%d", (int)(rt->stack - em->unit->vars));
    insn(em, ".word %" PRIu64, (uint64_t)(rt->stack->size / 2u));
    /* RULE: the word behind the length of the stack is 1 in a two-bank program, 0 in a
     * one-bank one. WHY: PLANC-100 F writes 455, 1, 0 there in TB1 and TB3 to TB6 (the
     * real listings, words 26-30 of TB1) and 455, 0, 0 in their one-bank twins TB2 and
     * TB7. What 5INIT of PLANC-2BANK-F00 does with it was not read. */
    insn(em, ".word %d", em->unit->two_bank ? 1 : 0);
    insn(em, ".word 0");
    array_entry(em); /* the arrays of the main program (emit100_arrays.inc) */
    if (em->sub_cum > 0)
    { /* behind the words the inner routines used (NAE) */
        em->pool_base += em->sub_cum;
        em->max_frame = em->pool_base;
    }
    for (s = rt->body; s && !em->why; s = s->next)
    {
        const ir_stmt *skip = sub_skip(em, rt, s);
        if (skip != NULL)
        { /* a routine inside the main program: in front of it */
            s = skip;
            continue;
        }
        new_item(em, IT_BREAK);
        statement(em, s);
    }
    new_item(em, IT_BREAK);
    pair_t_drop(em); /* no T that waits goes over the end of the body */
    ref(em, "jpl i", library(em, "5QUIT")); /* PT 3: the end of the program */
    on_routine_end(em); /* emit100_on.inc: every word the front end made has come */
    if (em->why)
    {
        return start;
    }
    settle(em, start);
    if (em->why)
    {
        return start;
    }

    out(em, "\t.globl %s\n", main_name);
    /* which global name is the start address of the program: the stab 2AH (N_MAIN).
     * aout2brf writes a MAIN group for it, the others would be ENTR groups. */
    out(em, "\t.stabs \"%s\",0x2a,0,0,0\n", main_name);
    out(em, "%s:\n", main_name);
    print_routine(em);
    dbg_routine(em, rt, main_name);
    print_texts(em); /* the texts of the main program; those of a routine stand
                                   after that routine (N100E 550-555) */
    /* ROUND TWELVE (D2, probe EN1): a routine may be written behind the main program; it is
     * written behind the main program's lists and texts, as any routine behind a routine,
     * so the main program ends like a routine now (routine_end, finish_routine). */
    start = routine_end(em, start);
    finish_routine(em);
    return start;
}

/* Clears the emitter and makes room for the first of each list.
 * Split out of nd100_emit(); the code is unchanged. */
static void emit_init(emitter *em, const ir_unit *unit)
{
    memset(em, 0, sizeof *em);
    em->unit = unit;
    ntexts = 0;
    /* Room for the first of each list now, so that an index of 0 handed out after a later
     * out-of-memory refusal still points at memory (grow, content_of, new_entry). */
    em->out = (char *)grow(em, NULL, &em->cap, 1, 1);
    em->items = (item *)grow(em, NULL, &em->capitems, 1, sizeof *em->items);
    em->contents = (content *)grow(em, NULL, &em->capcontents, 1, sizeof *em->contents);
    em->entries = (entry *)grow(em, NULL, &em->capentries, 1, sizeof *em->entries);
    texts = (text_ref *)grow(em, NULL, &captexts, 1, sizeof *texts);
    if (em->contents != NULL)
    {
        memset(em->contents, 0, em->capcontents * sizeof *em->contents);
    }
    if (em->entries != NULL)
    {
        memset(em->entries, 0, em->capentries * sizeof *em->entries);
    }
    if (texts != NULL)
    {
        memset(texts, 0, captexts * sizeof *texts);
    }
}

/* The checks of the unit before anything is written.
 * Split out of nd100_emit(); the code is unchanged. */
static void check_unit(emitter *em, const ir_unit *unit)
{
    const ir_routine *main_rt = NULL;
    size_t i;

    /* a further module behind this one (unit->next) is an object of its own: nd100_emit_g,
     * ND100_OBJECT_SEPARATOR in emit100.h (BUGS.md B44) */
    for (i = 0; i < unit->nroutines && !em->why; i++)
    {
        const ir_routine *r = &unit->routines[i];
        if (r->is_main && main_rt == NULL)
        {
            main_rt = r;
        }
        else if (r->is_main)
        {
            refuse(em, "more than one main program");
        }
    }
    /* A module without a main program is its data and its routines and nothing more:
     * no eight zero words, no MAIN group (tests/oracle100 MA2, MB2, MD2: the unit ends
     * with the address words of its last routine; emit100_mod.inc). */
    if (!em->why)
    {
        mod_check_names(em);
    }
}

/* Every data-element must have been written. Split out of nd100_emit(); the code is unchanged. */
static void check_data_written(emitter *em, const ir_unit *unit, uint32_t bodies)
{
    size_t i;

    for (i = 0; i < unit->nvars && !em->why; i++)
    {
        if (!unit->vars[i].external && unit->vars[i].after > bodies)
        {
            refuse(em, "a data-element declared behind a routine the ND-100 back end did "
                        "not write (a fault of the ND-100 back end)");
        }
    }
}

/* Frees the lists of the emitter and the module lists.
 * Split out of nd100_emit(); the code is unchanged. */
static void emit_free(emitter *em)
{
    while (em->ntdum > 0)
    {
        free(em->tdum[--em->ntdum].var);
    }
    free(em->tdum);
    free(em->items);
    free(em->xl);
    free(em->contents);
    free(em->entries);
    free(em->label_addr);
    free((void *)em->lab_a);
    free(em->lab_n);
    free(em->lab_x);
    free(em->ctl_mod);
    free(texts);
    texts = NULL;
    ntexts = captexts = 0;
    free(ctabs); /* the tables of CASE statements (emit100_case.inc) */
    ctabs = NULL;
    nctabs = capctabs = 0;
}

char *nd100_emit(const ir_unit *unit, size_t *len, const char **why)
{
    return nd100_emit_g(unit, len, why, NULL);
}

/* The text of ONE module: `unit` alone; the modules behind it in `next` are not written here
 * (nd100_emit_g joins them). */
static char *emit_module(const ir_unit *unit, size_t *len, const char **why,
                         const char *source_name)
{
    emitter em;
    size_t i;
    size_t names_at = 0; /* -g: where dbg_names puts the .globl list */
    int64_t data_words;
    int64_t placed = 0;  /* words of data-elements written (emit_data) */
    uint32_t bodies = 0; /* routines with a body written so far */

    if (unit == NULL)
    {
        if (why != NULL)
        {
            *why = "no unit to compile";
        }
        return NULL;
    }
    emit_init(&em, unit);
    em.dbg_src = source_name;
    check_unit(&em, unit);
    if (unit->nested_modules)
    {
        refuse(&em, "nested modules (built for the ND-500 only)");
    }
    {
        const ir_unit *lu;
        for (lu = unit; lu; lu = lu->next)
        {
            if (lu->library_mode)
            {
                refuse(&em, "$LIBRARY-MODE ON (built for the ND-500 only)");
                break;
            }
            if (lu->export_alias)
            {
                refuse(&em, "EXPORT with ALIAS, or ALIAS on a routine predeclaration (built "
                            "for the ND-500 only)");
                break;
            }
        }
    }

    out(&em, "# module %s: ND-100 code for nd100-as, written by planc\n", unit->module);
    out(&em, "\t.text\n");
    if (unit->two_bank)
    {
        /* the mark aout2brf reads to write the data segment in data mode and the text in
         * program mode (src/ndtools/brf/aout2brf.h, AOUT16_N_OPT) */
        out(&em, "\t.stabs \"two-bank\",0x3c,0,0,0\n");
    }
    names_at = em.len; /* -g: the .globl list of every name goes here (dbg_names) */
    if (em.dbg_src != NULL)
    {
        /* the source file of the line entries, in the form of ccom -g (N_SO 100, then the file) */
        out(&em, "\t.stabs \"%s\",100,0,0,Lgso\nLgso:\n\t.file \"%s\"\n", em.dbg_src, em.dbg_src);
    }
    data_words = em.why ? 0 : emit_data_part(&em, 0, &placed);
    /* the routines in the order of the source, straight after the data (BE01 460). A
     * routine inside a routine has no code of its own (ir.h, `outer`). Behind each
     * routine with a body come the data-elements declared behind it (emit_data). */
    for (i = 0; i < unit->nroutines && !em.why; i++)
    {
        const ir_routine *r = &unit->routines[i];
        if (r->is_main)
        {
            /* the routines, the eight zero words, the main program (BE01 460); a routine
             * written behind the main program stands behind it, in the order of the
             * source (probe EN1: the routine at 524 follows the main program that ends at
             * 523; BUGS.md nd100 D2). PT 3: eight zero words stand in front of the main
             * program in every object the real compiler wrote (an AFL 10 group). What uses
             * them is not known (BUGS.md nd100 D3; design.md, open points); they are
             * written because the real compiler writes them. */
            if (!set_routine(&em, r))
            {
                break;
            }
            /* a routine inside the main program stands in front of the eight zero words
             * (probe NA8: 457-464, the zero words at 465) */
            data_words = emit_subs(&em, r, data_words);
            if (em.why)
            {
                break;
            }
            if (!set_routine(&em, r))
            {
                break;
            }
            /* RULE: nine zero words in a two-bank program. WHY: PLANC-100 F writes AFL 11
             * in program mode there in TB1 and TB3 to TB6, AFL 10 in their one-bank twins
             * TB2 and TB7 (the real listings; TB1: MAIN at word 22 of the program area).
             * What uses the ninth word is not known (BUGS.md nd100 D3). */
            out(&em, "\t.space %d\n", unit->two_bank ? 9 : 8);
            data_words = emit_main(&em, r, data_words + (unit->two_bank ? 9 : 8));
            if (!em.why)
            {
                /* the front end counts the main program as a body: data-elements declared
                 * behind it stand behind it (probe EN7) */
                bodies++;
                data_words += emit_data_part(&em, bodies, &placed);
            }
        }
        else if (!r->outer)
        {
            data_words = emit_routine(&em, r, data_words);
            if (!r->external && !em.why)
            {
                bodies++;
                data_words += emit_data_part(&em, bodies, &placed);
            }
        }
    }
    /* every data-element must have been written: one the front end counts behind more
     * routines than this back end wrote would be left out without a word */
    check_data_written(&em, unit, bodies);
    dbg_names(&em, names_at);
    emit_free(&em);
    if (em.why)
    {
        free(em.out);
        if (why)
        {
            *why = em.why;
        }
        return NULL;
    }
    if (len)
    {
        *len = em.len;
    }
    return em.out;
}

/*
 * ONE OBJECT PER MODULE (emit100.h, ND100_OBJECT_SEPARATOR; BUGS.md B44): the text of every
 * module of the list, in the order of the source, each written as if it stood alone in its
 * file, with the separator line between two of them. A module the back end refuses refuses
 * the whole file, with its reason. One module: the text as it always was.
 */
char *nd100_emit_g(const ir_unit *unit, size_t *len, const char **why, const char *source_name)
{
    const ir_unit *u;
    char *all = NULL;
    size_t all_len = 0;
    size_t sep_len = strlen(ND100_OBJECT_SEPARATOR);

    if (unit == NULL || unit->next == NULL)
    {
        return emit_module(unit, len, why, source_name);
    }
    for (u = unit; u != NULL; u = u->next)
    {
        size_t one_len = 0;
        char *one = emit_module(u, &one_len, why, source_name);
        size_t extra = (u == unit ? 0 : sep_len) + one_len;
        char *grown;

        if (one == NULL)
        {
            free(all);
            return NULL;
        }
        grown = (char *)realloc(all, all_len + extra + 1);
        if (grown == NULL)
        {
            free(one);
            free(all);
            if (why)
            {
                *why = "out of memory";
            }
            return NULL;
        }
        all = grown;
        if (u != unit)
        {
            memcpy(all + all_len, ND100_OBJECT_SEPARATOR, sep_len);
            all_len += sep_len;
        }
        memcpy(all + all_len, one, one_len);
        all_len += one_len;
        all[all_len] = '\0';
        free(one);
    }
    if (len)
    {
        *len = all_len;
    }
    return all;
}
