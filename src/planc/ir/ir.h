/*
 * ir.h - the intermediate form between the front end and every back end.
 *
 * Design: docs/ir.md. The front end makes an ir_unit (planc_lower, src/planc/fe/lower.c); a back
 * end reads nothing else. No back end sees a syntax tree, and nothing here knows a target
 * beyond the sizes and offsets the front end already laid out.
 *
 * Shape: a unit holds its data-elements, its string literals and its routines. A routine
 * is a list of statements; a statement holds expression trees. Expressions stay trees (they
 * are not flattened into temporaries) because the first target, the ND-500, is a
 * memory-to-memory machine: its code generator wants "operand" and "operator", and the real
 * compiler's code is laid out that way (docs/be-nd500/code-patterns.md section 4).
 *
 * "CP n.n" below is a section of docs/be-nd500/code-patterns.md, "RM nnnn" a line of the
 * PLANC Reference Manual ND-60.117.5, "ND5 nnnn" a line of the ND-500 Reference Manual
 * ND-05.009.4.
 *
 * WHAT IS COVERED TODAY - the front end refuses everything else with a diagnostic, it never
 * leaves a construct out silently:
 *   data      module-level and routine-level data-elements of the integer types (INTEGER,
 *             INTEGER1, INTEGER2, INTEGER4, INTEGER RANGE, BYTE), BOOLEAN and enumerations;
 *             arrays of those in one and two dimensions; BYTES; records of those;
 *             pointers (to data, to routines, to arrays); sets
 *   code      the main program with INISTACK and ordinary routines (parameters, in-value,
 *             out-value, RETURN, ERRETURN, WRITE and READ WRITE parameters, routines inside
 *             routines); stores; the integer and Boolean operators; relations; IF; DO /
 *             WHILE; FOR; CASE; GO; OUTPUT of integers, Booleans and text; ADDR, IND, NEW,
 *             DISPOSE, calls through routine pointers, the linked-list operators; the
 *             set operators, IN, INSERT and REMOVE; records as parameters, in-values
 *             and out-values, and stores between records; INISTACK in a routine
 *             that is not the main program; MONITOR_CALL; a value stored into a
 *             whole BYTES data-element (it fills it); arrays inside records and
 *             arrays of records (one dimension)
 */
#ifndef PLANC_IR_H
#define PLANC_IR_H

#include <stddef.h>
#include <stdint.h>

typedef struct ir_var ir_var;
typedef struct ir_expr ir_expr;
typedef struct ir_stmt ir_stmt;
typedef struct ir_routine ir_routine;
typedef struct ir_unit ir_unit;

/* A data-element at the outer level of a module. */
struct ir_var
{
    const char *name;   /* upper case, as in the source */
    uint32_t offset;    /* in the data area of the module */
    uint32_t size;      /* bytes */
    uint32_t elem_size; /* bytes of one element (the size, if it is no array).
                                   0: a BOOLEAN ARRAY PACKED (BITS) - one BIT per element,
                                   element i is bit i from the byte element 0 would lie
                                   in, the top bit of a byte first; `size` is the bytes
                                   the row takes and `count` the number of elements
                                   (bit_array_bytes in src/planc/fe/layout.inc). An element
                                   is the place IRX_BITELEM; the ND-500 back end writes
                                   it (src/planc/be-nd500/packed.inc), the others refuse it by
                                   name (BUGS.md A2) */
    int32_t lower;      /* arrays: the lowest index of the first dimension */
    uint32_t count;     /* arrays: number of elements; 1 otherwise */
    int is_array;
    const char *dbg_type; /* planc -g, for a debugger only: the type and layout of the
                                   data-element as text (docs/debug-types.md), or NULL: the
                                   back end then writes what the sizes say */
    const uint8_t *init; /* start value image, size bytes, or NULL: zero-filled */
    const uint32_t *real_at; /* the REALs in the start value image: one entry for each,
                                   its offset in the image times 2, plus 1 for a REAL8. The
                                   image holds the ND-500's float bits there; the C back end
                                   turns them into IEEE numbers in a build with IEEE REAL
                                   (-DPLANC_REAL_IEEE, docs/snx-format.md) */
    uint32_t nreal_at;
    int exported;        /* named in EXPORT: other modules reach it under `name`
                                   (CP 1.6: a DDF group in the real compiler's object) */
    int external;        /* declared in IMPORT: it lies in another module, which
                                   exports it under `name`; no room is made for it here
                                   (CP 1.6: a DRF group) */
    int external_real;   /* external, and a 32-bit REAL: read with F MOVE through its DRF
                                   (ND-500 only, probe dcl/EXS06); the host back end refuses it */
    const char *alias;  /* the ALIAS text of the declaration, or NULL. Only the
                                   name other modules and the loader see is affected; a
                                   back end for an ND machine cuts `name` to ten characters
                                   for that and writes an ALIAS in full (probe BE43; the
                                   rule is at link_name() in src/planc/be-nd500/emit.c) */
    int def_plain;       /* exported, and `alias` is the ALIAS of the DECLARATION: the
                                   definition the loader sees is the plain `name`, while
                                   every use of the data-element goes through `alias`.
                                   PLANC-500 G, probes tests/oracle/exp QV06 ("INTEGER :
                                   one ALIAS 'UNO'", exported: DDF ONE, each use DRF UNO,
                                   so the link names UNO undefined) and QM19 (DDF FOUR,
                                   no QUATRO). Only the ND-500 back end reads it. */
    int is_record;      /* the data-element is a record. Only the ND-100 back end
                                   reads it: PLANC-100 F reaches every component of a
                                   record of the module through the X register (LDX * a
                                   word with the address of the record ; LDA ,X k), its
                                   first component too, where a plain data-element is
                                   LDA I (tests/oracle100 DR1, listing 513-517;
                                   docs/be-nd100/record-patterns.md 1.2). An IRX_VAR with
                                   value 0 cannot say which of the two it is. */
    int32_t index0;      /* arrays: bytes from the first byte of the data-element
                                   to where its element with index 0 in EVERY dimension
                                   would lie (0 for bounds from 0, less for higher lowest
                                   indexes, more for negative ones); 0 for anything that
                                   is no array. It is the number IRX_ELEM puts into the
                                   `value` of its base. Only the ND-100 back end reads it:
                                   PLANC-100 F makes that address the entry of an exported
                                   array (tests/oracle100 MD2;
                                   src/planc/be-nd100/emit100_mod.inc, mod_entry_shift), and
                                   `lower` knows the first dimension only. */
    int nameless;        /* a constant the source wrote without a name - a set
                                   constant in a statement, "nset (1, 2)". It has `init`
                                   and a place of its own behind the data-elements the
                                   source names, so a back end may use it like any other
                                   data-element. Only the ND-500 back end reads the mark:
                                   PLANC-500 G puts such a constant among the literals of
                                   the routine, where the code uses it (probes
                                   tests/oracle/be SC01, SC02; pool_const in
                                   src/planc/be-nd500/emit.c). */
    uint32_t after;      /* how many routines of the module (with a body, not
                                   inside another routine) stand in the source in front
                                   of the declaration that gives the data-element its
                                   place; 0 for one declared in front of every routine.
                                   `offset` does not depend on it. Only the ND-500 back
                                   end reads it: PLANC-500 G has ONE data counter, so a
                                   data-element declared behind a routine lies behind
                                   the literals of that routine (probe tests/oracle/dcl
                                   DL01; emit_unit in src/planc/be-nd500/emit.c). */
    uint32_t align;      /* the multiple of bytes the data-element starts on (1, 2
                                   or 4; 0: not known, a nameless constant or an import).
                                   `offset` holds to it already; the ND-500 back end needs
                                   the number where it lays a data-element out behind
                                   literals (`after`). */
};

/* A string literal. The real compiler emits the text and, after it, a descriptor of three
 * words - address, lowest index 0, highest index length-1 - each time the literal is used
 * (docs/be-nd500/code-patterns.md 1.4).
 * Literals are never shared: each use gets its text and its descriptor again (CP 12
 * finding 9). WHERE they lie is the back ends' business and both must agree: see the
 * head of src/planc/be-nd500/emit.c and src/planc/be-c/emit_c.c. */
typedef struct
{
    const char *text;
    uint32_t len;
} ir_string;

/*
 * EXPRESSIONS
 *
 * Every expression has a size in bytes - 1, 2 or 4 - which is the size of the integer
 * type it is worked out in. The rule for mixed sizes is the measured one (CP 4.4): the
 * narrower operand is widened first (IRX_WIDEN), the operation is done in the size of the
 * wider operand and wraps in that size, and the result is widened to what the target needs
 * AFTER the operation. The front end puts in every IRX_WIDEN; a back end never guesses.
 *
 * `nonneg` marks a narrow value that cannot be negative (INTEGER RANGE from 0 up, BYTE):
 * widening such a value fills with zeros, any other narrow value is widened with its
 * sign (CP 4.4, probe GEN31: "u1 =: w" against "s1 =: w").
 *
 * A PLACE is an expression that names storage: IRX_VAR, IRX_LOCAL, IRX_ELEM, IRX_AT. A
 * place read as a value gives what is stored there; IRX_STORE and IRX_CHANGE write one.
 */
/* The two floating classes of the ND-500 (BUGS.md B3): the value of `real` in ir_expr and
 * of in_real/out_real in ir_routine. */
#define IR_REAL_F 1 /* REAL, 4 bytes, data type F, registers F1..F4 */
#define IR_REAL_D 2 /* REAL8, 8 bytes, data type D, registers D1..D4 */

typedef enum
{
    IRX_CONST, /* value                                                        */

    /* places */
    IRX_VAR,   /* var, value = bytes added to its address (a record component)  */
    IRX_LOCAL, /* value = offset from the frame base of the routine (B on the
                       ND-500): a parameter, the in-value slot or a local (CP 2.3)   */
    IRX_ELEM,  /* an array element. a = the array: IRX_VAR / IRX_LOCAL give the
                       address the array WOULD have for index 0 (CP 1.5, 7.1), IRX_DESC
                       gives a descriptor whose first word is that address. b = the
                       index, a 4-byte value; the element is `size` bytes and the index
                       is scaled by that size (ND5 3543). Two dimensions are folded by
                       the front end into one index: first * length of the second +
                       second (CP 7.1). */
    IRX_AT,    /* the storage `value` bytes after the address a gives (a 4-byte
                       value): a component of a record that is reached through its
                       address - a record parameter or in-value (CP 3.4). With size
                       1 inside IRX_COPY it stands for the whole record that lies
                       there                                                         */
    IRX_BIT,   /* one bit: a = IRX_VAR or IRX_LOCAL, the storage the row of bits
                       starts at; b = the number of the bit, a 4-byte value. Bit 0 is
                       the top bit of the first byte (CP 1.2: a set is a row of bits,
                       the first member in the top bit; ND5: the data type BI). Read as
                       a value it is a BOOLEAN - "member IN set" (CP 9.2: BI TEST
                       set(Wn)). IRX_STORE of the constant 1 or 0 into it is "member
                       INSERT set" / "member REMOVE set" (CP 9.2: BI SET1, BI STZ);
                       nothing else is stored into a bit. value = 4: the members are
                       values of an enumeration; 1: they are numbers. PLANC-500 G loads
                       a constant member that is an enumeration value as a word and a
                       number in the size the number has by itself (tests/oracle/be BE21
                       line 43: W2 := 5B; SC03 lines 33 and 34: H1 := 442B, BY2 := 5B
                       for the same set). Only the ND-500 back end reads it. The ND-100
                       layout (b a 2-byte value): a may also be a one-word set worked
                       out, IRX_AND / IRX_OR / IRX_XOR / IRX_INV of 2 bytes, read as IN
                       only (lower.c set_word100_op; tutorial T1311). */
    IRX_DESC,  /* a 12-byte array descriptor - the address for index 0, the lowest and
                       the highest index (CP 1.5). var = NULL: it lies in the frame, value
                       = its offset from the frame base - an array or BYTES parameter
                       (CP 3.4), or an array pointer that is a local or a parameter. var
                       set: it lies in the data of the module, `value` bytes into var - an
                       array pointer data-element (CP 7.4, probe BE20). Only inside
                       IRX_ELEM and as an argument. */

    /* values */
    IRX_WIDEN,  /* a, a narrower value, in `size` bytes: by sign, or with zeros if
                       a->nonneg                                                     */
    IRX_NARROW, /* a, a wider value: its low `size` bytes, as a value of that size -
                       "w CONVERT INTEGER1" (R-094; probe BE23: W2 := w, BY2 =: b1 gives
                       44 for 300). `nonneg`: the type it is cut down to is never
                       negative                                                      */
    IRX_NEG,    /* a                                                            */
    IRX_ABS,    /* a (RM: ABS)                                                  */
    IRX_INV,    /* NOT on an integer: every bit turned (CP 4.2)                 */
    IRX_BNOT,   /* NOT on a BOOLEAN: TRUE <-> FALSE (CP 5: BI1 INV)             */
    IRX_ADD,
    IRX_SUB,
    IRX_MUL,
    IRX_DIV,   /* a, b. Wrapping in `size`; x/0 as the machine
                                               gives it (docs/ir.md section 7): the
                                               largest value with the sign of x, 0 for
                                               0/0 (ND-05.009.4 6.5). No trap is enabled
                                               in a PLANC program linked the usual way
                                               (docs/measurements/
                                               nd500-traps-2026-10-11.md), so a back end
                                               for a host must MAKE these results: C has
                                               none for signed overflow and for /0. */
    IRX_MOD,   /* a MOD b: the remainder the machine's divide leaves (ND5 6311).
                       IRX_DIV and IRX_MOD with `no_sign`: both operands are narrow values
                       that are never negative, and the division is done on them as
                       numbers without sign (probe BE15: Wn UDIV, ND5 6395-6430).
                       WHICH divide a source line gets is the front end's business: the
                       real compiler's choice was measured case by case (divide() in
                       src/planc/fe/lower.c; probes HST01, BE36, BE38, BE39, BE40). A back end
                       does what `size` and `no_sign` say and nothing else.           */
    IRX_POW,   /* a ** b (CP 4.2: IXI)                                         */
    IRX_SHIFT, /* a SHIFT b: a shift of a, left for a count > 0, right for a count
                       < 0. a has `size` bytes. b is the count, a value of 1, 2 or 4
                       bytes of ITS OWN size: only its low byte is read, as a number with
                       sign (ND5 5124, 5169) - a back end never widens it. Without
                       `no_sign` the shift is arithmetic (CP 4.2: X SHA, the sign fills
                       from the top on a right shift); with `no_sign` it is logical
                       (X SHL, ND5 5107-5124: zeros come in), which the real compiler
                       takes for a value that is never negative and is shifted in its own
                       size (probes BE37, HST05: BY2 := u1; BY SHL BY2,u2). A count of
                       the size in bits or more leaves the value as it is under nd500x,
                       for both kinds (probes HST02, HST05; a trap condition that is not
                       enabled, ND5 5124).                                            */
    IRX_AND,
    IRX_OR,
    IRX_XOR,    /* a, b: bit by bit; on BOOLEANs as well (CP 5). As the
                                   condition of a jump, AND and OR between BOOLEANs stop
                                   as soon as the answer is known; as a value both sides
                                   are always worked out - both as measured in CP 5.  */
    IRX_REL,    /* a cmp b: a BOOLEAN, 1 or 0, in 4 bytes. `no_sign`: the two
                       are compared as numbers without sign (enumerations, CP 7.5;
                       narrow values that are never negative, probes BE06, BE15)     */
    IRX_STORE,  /* a = the value, b = the place it goes to. The value of the
                       expression is the value stored (RM 6146): "5 =: a =: b" nests two
                       of these */
    IRX_CHANGE, /* a = the value, b = the place. The value of the expression is what
                       the place held BEFORE (RM 6219): "i :=: j =: i" swaps i and j */
    IRX_INCR,
    IRX_DECR,     /* "++ place", "-- place": b = the place; the value is the new
                       content (CP 4.2)                                             */
    IRX_CALL,     /* callee, a = the in-value or NULL, args/nargs. The value is the
                       out-value. b = NULL: the routine `callee` is called. b = a 4-byte
                       place that holds the entry address: the call goes through that
                       routine pointer, "IND(rp)(args)" (CP 3.5: CALLG), and `callee`
                       only says how the heading of the pointer's routine type is laid
                       out (in_size, out_size; it has no name and no body). The call has two
                       exits (docs/ir.md section 6): after
                       an error exit the caller leaves through its own error exit, or
                       runs its handler if one is in force                           */
    IRX_ADDR,     /* a = a place: its address, a 4-byte value (ADDR, CP 7.2). With a =
                       IRX_ELEM of size 1 whose index the front end has multiplied by the
                       size of a record, it is the address of an element of an array of
                       records (CP 7.2 line 36: W2 * 40B, BY4 LADDR ra(W2); probe BE35) */
    IRX_ADDR_RTN, /* callee: the entry address of a routine, a 4-byte value - "ADDR
                       routine" (CP 3.5, probe GEN29 line 35)                         */
    IRX_DISPOSE,  /* a = a pointer value: DISPOSE pointer - the storage it points at,
                       which NEW ... IN array made, is given back (RM 5908-5916). A call
                       of the library with two exits, like IRX_CALL (handler,
                       leave_slot). Probe BE19: W1 := pointer, CALL #DISPOSE.          */
    IRX_LIST_INSERT,
    IRX_LIST_APPEND,
    IRX_LIST_REMOVE,
    /* "record-pointer INSERT head:link" and APPEND, REMOVE (RM
                       5986-6073). a = the record pointer, a 4-byte value; b = the
                       ADDRESS of the pointer data-element that heads the list, a 4-byte
                       value; value = the offset of the link component in the record.
                       INSERT: nothing if a is NIL; else a.link := head, head := a.
                       APPEND, REMOVE: calls of the library (#APPD, #REMV). The compiler
                       puts after them what it puts after any call (handler,
                       leave_slot: CLRK before, IF K RET after, probe BE19), but the
                       two routines never take the error exit - they are entered with
                       ENTD, left with RETD, and do not touch the flag K. What they do
                       instead, read from their code and from run traces (probes BE19,
                       BE41, BE42; docs/measurements/backend-2026-10-11.md 1.13):
                         REMOVE of a record that is not in the list - also from an
                           empty list - ENDS THE PROGRAM with monitor call 0
                           (CALL 37'0B,0B inside #REMV); an ON ROUTINEERROR handler in
                           force is not run;
                         APPEND of a record that is already in the list ends the
                           program the same way;
                         a NIL record: APPEND returns at once. REMOVE does not test for
                           it: it finds "NIL" at the end of the list, reads and clears
                           the word at address 0 + link offset and stores what it read
                           into the last link. Under nd500x that word reads 0, so the
                           list is left as it was (BE41 prints the same list after it).
                       Only as a statement.                                            */
    IRX_LIST_IN,   /* "p IN head:link" (RM p.124, p.149: IN with an implied range of
                       pointers). a = the record pointer, a 4-byte value; b = the ADDRESS
                       of the pointer data-element that heads the list; value = the offset
                       of the link component. PLANC-500 G calls the library routine #NIP:
                       W2 := address of head, W1 := p, W3 := link offset; CLRK; CALL
                       #NIP,0B; IF K RET; the value is W1, tested with W TEST W1 (probes
                       tests/oracle dcl K4P347, K4P350-K4P353, exp QG19). The real objects,
                       run, give TRUE for every pointer tried (docs/real-compiler-faults.md).
                       Only as a condition, ND-500 only; the host and the ND-100 refuse
                       it by name.                                                     */
    IRX_COPY,      /* value bytes are copied from the place a to the place b: an array
                       pointer stored into another (12 bytes, probe BE20 "ap =: ap2"), a
                       record into a record (CP 7.2 line 23: BY BMOVE). a and b are
                       IRX_VAR, IRX_LOCAL, IRX_DESC, or IRX_AT for a record that is
                       reached through its address: a record parameter, a record
                       in-value, the record a routine gave back as its out-value, a
                       record behind a pointer (probe BE26: "s =: d" between two record
                       parameters is W1 := B.24B:S, BY BMOVE IND(B.30B),W1.0B,11B;
                       "mk(7) =: lr2" is BY2 LADDR B.41B, R := W1,
                       BY BMOVE R.0B:S,W2.0B,11B). Only as a statement.               */
    IRX_NEW,       /* NEW: `value` bytes of fresh storage - or, when b is given, as many
                       bytes as the 4-byte value b says (NEW of an array type with index
                       sets, CP 7.4 line 21); the value is its address.
                       a = NULL: the storage comes from the stack (CP 7.4: #DEMAND);
                       a = an array argument: it is taken IN that array (#NEW). A call
                       with two exits, like IRX_CALL (handler, leave_slot).           */
    IRX_TEXT_MOVE, /* a = the source, b = the target, both IRX_ADDR_STR or IRX_ADDR_ARR of
                       BYTE elements: "'abc' =: s", "s =: t" - the characters are moved
                       until the source ends or the target is full (CP 1.4, 7.3; ND5
                       8334-8362: string move). Only as a statement.
                       A side may also be one row of an array of arrays of halfwords or
                       words (an IRX_SUB_ARR whose a is an IRX_ELEM; BUGS.md B33, ND-500).
                       `shape` 3: a store between arrays of two dimensions (BUGS.md B34,
                       ND-500): each side an IRX_ADDR_ARR with b and c the second dimension,
                       its a an IRX_VAR (a whole array of arrays of the module) or the
                       IRX_ELEM of the element (plane, 0, 0) of an array of three
                       dimensions; written as CALL #MOVF. The host refuses it by name. */
    IRX_ADDR_STR,  /* value = index into ir_unit.strings: a string literal as an array
                       argument (its descriptor). Only as an argument.               */
    IRX_ADDR_ARR,  /* a = IRX_VAR or IRX_LOCAL (address for index 0), lo, hi: an array
                       data-element as an array argument - the back end makes or builds
                       the descriptor (CP 1.5, 3.4). Only as an argument.
                       b, c (constants) given: a BYTES ARRAY of two dimensions for a
                       "BYTES ARRAY" parameter - a is the address of the element (0,0),
                       lo and hi the first dimension, b and c the second (probe RW03). */
    IRX_SUB_ARR,   /* a part of an array, "name(lo:hi)", as an array argument (RM 5003).
                       a = IRX_VAR or IRX_LOCAL (address for index 0 of the WHOLE array)
                       or IRX_DESC (the array is itself reached through a descriptor);
                       b = lo, c = hi, 4-byte values. Its descriptor is the same address
                       for index 0 with the new bounds: the elements keep their numbers
                       (probe BE23: "sum(ia(2:4))" sees MININDEX 2, MAXINDEX 4). Only as
                       an argument of a call or as the text of OUTPUT.               */
    IRX_MON_CALL,  /* MONITOR_CALL(number, parameters): a monitor call of the operating
                       system (RM 8750). On the ND-500 it is a call of the routine #MON_P
                       of the monitor call library, with every operand passed as an
                       ADDRESS in the CALL instruction, the number first (probe BE29):
                           W MOVE 2B,B.40B:S
                           CALL #MON_P,3B,B.40B:S,B.24B:S,B.34B:S
                           IF K RET
                       a = the number, a 4-byte value: a constant (it goes into a word of
                       the frame) or a 4-byte IRX_VAR / IRX_LOCAL (its own address is
                       passed). args / nargs = the parameters:
                         IRA_REF   e is a place of any size - its address is passed - or
                                   a 4-byte value, which goes into a word of the frame
                         IRA_DESC  an array, BYTES or a string literal: its descriptor is
                                   copied into three words of the frame and each of the
                                   three is passed as IND(word) - the address for index 0,
                                   the lowest and the highest index
                       The count in the CALL is 1 + one per IRA_REF + three per IRA_DESC.
                       After it stands what stands after any call (handler, leave_slot).
                       Only as a statement.                                            */
    IRX_FILL       /* "value =: BYTES data-element": EVERY element of the array gets the
                       low byte of the value. a = the value, of 1, 2 or 4 bytes; b =
                       IRX_ADDR_ARR, the BYTES array. Measured in probe BE33 (the manual
                       does not say it): "buf(7) =: two" with two(0:1) leaves 'hh',
                       "ia(2) =: one" with the INTEGER 66 leaves 'B', "72 =: one" leaves 'H'.
                           BY3 := value; W2 CLR; BY3 SFILL string-descriptor
                       The string descriptor is the one of a text move: two words, the
                       length in bytes and the address of the first byte (CP 1.4). SFILL
                       puts the register into every element from element I2 on (ND5
                       8598-8630), so W2 is cleared first. Only as a statement.        */

        /* PACKING BY BITS - two more places (docs/measurements/packed-2026-10-13.md; the
     * front end makes them for the ND-500 layout only, src/planc/fe/packed.inc). They stand at
     * the end of the list so that a back end that does not know them refuses them in the
     * "anything else" branch it already has. */
        ,
    IRX_BITFIELD, /* some bits of a PACK WORD: a component of a RECORD PACKED. a = the
                       place of the pack word, a 4-byte place (IRX_VAR, IRX_LOCAL,
                       IRX_AT - the kinds a record component has). The component is
                       `lo` bits wide (1 to 31) and `value` is the number of its LOWEST
                       bit, COUNTED FROM THE BOTTOM OF THE WORD: bit 0 is the lowest bit
                       of the word, which is the lowest bit of its FOURTH byte in memory
                       (the first byte holds bits 31 to 24). So the component is the
                       bits value .. value + lo - 1. `hi` = 1: the component's type can be
                       negative (a range with a negative bound, INTEGER1, INTEGER2) -
                       what is read is widened by the sign of its top
                       bit; `hi` = 0: it is read with zeros above. `size` is the size of
                       the component's TYPE (1, 2 or 4), the size the value read has and
                       the size a value stored into it is fitted to. Read as a value
                       and as the place of IRX_STORE; nothing else (no ADDR, no ++ / --,
                       no :=:, no WRITE parameter - the front end refuses those).
                       Measured on PLANC-500 G, probe tests/oracle/be PKR06:
                           Wn GETBF word,value,lo        Wn PUTBF word,value,lo
                           lo = 1:  Wn GETBI word,value  Wn PUTBI word,value
                           hi = 1:  W SHA Wn,32-lo ; W SHA Wn,-(32-lo) after the read
                       FOR THE ND-100 LAYOUT (16-bit pack word) the same fields mean:
                       a = the place of the pack word, a 2-byte place (ONE word);
                       `value` = the lowest bit counted from the bottom of that word
                       (0 to 15, bit 15 is the top bit of the word's first byte); `lo`
                       = the width, 1 to 15; `hi` as above; `size` 2. Measured on
                       PLANC-100 F, probes tests/oracle100 PKM1 to PKM5, PKN5, PKN6;
                       the instructions are in src/planc/be-nd100/emit100_packed.inc. */
    IRX_BITELEM,  /* one element of a BOOLEAN ARRAY PACKED (BITS): a = IRX_VAR or
                       IRX_LOCAL of size 1 - the BYTE the element with index 0 would
                       lie in - or IRX_DESC, the descriptor of such an array that is a
                       parameter (its first word is that address). A row that is a
                       component of a record (ND-500 layout) has `a` with shape 1: IRX_VAR
                       (record of the module), IRX_LOCAL (of the frame; its `hi` = the
                       bytes from `value` to the row's last byte) or IRX_AT (behind an
                       address); lower.c packed_field_bit_elem. b = the index, a
                       4-byte value. Element i is bit i from that byte on, the TOP bit
                       of a byte first (the ND-500 data type BI). A BOOLEAN of 4 bytes.
                       Read as a value and as the place of IRX_STORE - of any BOOLEAN
                       value, not only a constant as with IRX_BIT. Kept apart from
                       IRX_BIT (a member of a set) because PLANC-500 G writes other
                       code for it: the index is always loaded as a word, a value read
                       is BI WCONV / BIn := and never the jump form of "IN". Measured,
                       probe tests/oracle/be PKA01:
                           BI SET1 a(Wn) / BI STZ a(Wn)      a constant stored
                           W BICONV value,a(Wn)              any other value stored
                           BI TEST a(Wn)                     as a condition
                           BI WCONV a(Wn),place ; BIn := a(Wn)   read as a value
                       FOR THE ND-100 LAYOUT: a = IRX_VAR whose `value` is the bytes
                       from the start of the data-element to the WORD the element with
                       index 0 would lie in (an even number), or IRX_DESC as above; b =
                       the index, a 4-byte value as for every array (the back end takes
                       the widening off); element i is bit (i MOD 16), counted from the
                       TOP, of the word (i / 16) from that address; a BOOLEAN of 2
                       bytes. Measured on PLANC-100 F, probes tests/oracle100 PKM6 to
                       PKM9; src/planc/be-nd100/emit100_packed.inc. */
    IRX_TEXTREL,  /* a relation between two BYTES (or a BYTES and a text) as a whole, ND-500
                       layout (BUGS.md T8). a and b are the two sides as array_argument gives
                       them (IRX_ADDR_ARR, IRX_ADDR_STR); value = the relation (ir_cmp: only
                       IRC_EQ, IRC_NE, IRC_LT are measured). A BOOLEAN of 4 bytes. PLANC-500 G
                       writes BY SCOPA over the two descriptors and sets a word of the frame
                       (src/planc/be-nd500/regs.inc, val_textrel). */
    IRX_SETREL,   /* a relation between two sets of any size (ND-500 layout; on the ND-100
                       only two one-word set data-elements of the module: a 2-byte BOOLEAN,
                       lo = 2, hi = the number of members; emit100_set.inc set_cond_jump).
                       a and b are places (IRX_VAR or IRX_LOCAL) where
                       the bytes of the two sets lie, in the order the source wrote them; a
                       set of one word worked out by AND, OR, XOR or NOT is that expression
                       itself, a value of 4 bytes (the ND-500 back end stores it into a word
                       of the pool beside the flag and the count, probe tests/oracle/be NH06)
                       (for two RECORDS compared as a whole, ND-500 layout only, a side may
                       also be IRX_AT over the word that holds the record's address - a
                       record parameter or a pointer data-element of the module - or an
                       IRX_ELEM of bytes for an element of an array of records, its index
                       the byte offset; PLAN.md D5, probes RK02 to RK08);
                       lo = the number of bytes; value = the relation: 0 =, 1 ><, 2 <=
                       (a is a subset of b), 3 <, 4 >= (b is a subset of a), 5 >. A
                       BOOLEAN of 4 bytes. PLANC-500 G compares the sets byte by byte in a
                       loop, also a set of one word (probes tests/oracle/be BE21 and BE22,
                       docs/be-nd500/byte-differences.md section 19). */
    IRX_SETOP,    /* AND, OR, XOR or NOT of sets of more than one word, worked out byte by
                       byte into the place c (a statement of its own, IRS_EVAL): a, b = the
                       two sets as for IRX_SETREL (b is NULL for NOT), c = the place that
                       gets the bytes, lo = the number of bytes, value = 0 AND, 1 OR, 2 XOR,
                       3 NOT, hi = the frame offset of the word that counts the bytes. The
                       words c and hi are words of the frame that the front end made
                       (IRH_SET_TEMP). Probe BE22 lines 31 to 38. */
    IRX_IO_VALUE, /* the VALUE of OUTPUT or INPUT (BUGS.md T1): `io` is the statement
                       (IRS_OUTPUT_* or IRS_INPUT_*, not linked into any list) that is
                       written where this expression is worked out; the value is what the
                       library routine leaves in W1 - the number of characters written or
                       read. 4 bytes, with a sign (a star field gives minus its length).
                       The front end makes it only as the first thing its statement works
                       out (lower_standard). Probes tests/oracle/be SU02, IN01, IN02:
                       PLANC-500 G writes the call as for the statement and then uses W1
                       (CALL #UTI4; IF K RET; W1 =: n). */
    IRX_ITOR,     /* a, a 4-byte INTEGER, as a 32-bit REAL ("i CONVERT REAL"): W FCONV
                       a,F1. `real` is set, size 4. ND-500 layout only (BUGS.md B3) */
    IRX_RTOI,     /* a, a 32-bit REAL (`real` set) as a 4-byte INTEGER ("r CONVERT
                       INTEGER"): F WCONV a,W1. ND-500 layout only (BUGS.md B3).
                       `shape` 1: a REAL used as the index of an array of the module, which
                       PLANC-500 G cuts to a word the same way (tests/oracle dcl K4P323:
                       F WCONV x,W1; W MOVE ma(W1),n). The host refuses that shape by
                       name */
    IRX_FTOD,     /* a, a 32-bit REAL (a->real IR_REAL_F), as a REAL8 ("r CONVERT REAL8"):
                       F DCONV a,D1. `real` IR_REAL_D, size 8 (BUGS.md B3, REAL8).
                       `shape` 1: the conversion that a STORE of a REAL into a REAL8 makes
                       by itself ("r =: d"): between two data-elements it is written straight
                       into the place, F DCONV r,d, with no register (probe RD62 line 11).
                       `shape` 2: the conversion that a STORE of an operation makes by itself
                       ("r + s =: d"): the register that holds the destination takes the
                       converted value, when a register of that file holds it (RD82) */
    IRX_DTOF      /* a, a REAL8 (a->real IR_REAL_D), as a 32-bit REAL ("d CONVERT REAL"):
                       D FCONR a,F1. `real` IR_REAL_F, size 4 (BUGS.md B3, REAL8). `shape` 1
                       as for IRX_FTOD: "d =: r" is D FCONR d,r (probe RD62 line 12).
                       With `real` IR_REAL_D (both sides a REAL8, behind $REAL-PRECISION 8
                       or more) it is no conversion: the operand is loaded, D1 := a (probe
                       RD57 "a CONVERT REAL8 =: e" is D1 := a; D1 =: e) */
        ,
    IRX_WORDBIT   /* the standard routine BIT(word, bit) READ AS A VALUE (RM ND-60.117.5
                       p.198), ND-500 layout: a = the 4-byte place of the INTEGER word
                       (IRX_VAR or IRX_LOCAL); b = the number of the bit, COUNTED FROM THE
                       BOTTOM of the word as for IRX_BITFIELD (tests/oracle dcl QR14: 8,
                       bit 3 gives TRUE) - a constant or a 4-byte data-element. A
                       BOOLEAN of 4 bytes. PLANC-500 G writes it as a relation as a value:
                           W STZ B.t; Wn GETBI word,bit; IF = GO over; W SET1 B.t
                       a constant bit as the operand itself (QR14: W1 GETBI i,3B), a
                       data-element loaded as a word first and given as its register
                       (QR11: W1 := n; W2 GETBI i,BY1). Only the ND-500 back end writes
                       it; the host refuses it by name. BIT AS A STORE TARGET is an
                       IRX_BITFIELD of width 1 with `shape` 1 (QE38 "TRUE =: BIT(i,3)":
                       W1 := 1B; W1 PUTBI i,3B, the code of a one-bit component); the
                       host refuses that shape by name. */
        ,
    IRX_ROW_BOUND /* the lowest (value 1) or highest (value 2) index of ONE ROW OF AN
                       ARRAY OF ARRAYS of words, "m(1)", as a 4-byte value. a = the row as
                       an IRX_SUB_ARR whose a is the IRX_ELEM of the element (row, 0) with
                       the index row * length of a row, b and c the constant bounds of the
                       second dimension. PLANC-500 G builds the row's descriptor in a word
                       triple of the frame each time a bound is read and loads the bound
                       into a register:
                           W MOVE hi,B.t+10B; W STZ B.t+4B; W2 := 3B; W1 LADDR m(W2);
                           W1 =: B.t; W3 := B.t+4B
                       (tests/oracle dcl K4P165, "i IN m(1)": two descriptors, B.24B and
                       B.40B). ND-500 only; the host refuses it by name, the ND-100 is
                       refused in the front end. */
        ,
    IRX_ROW_DESC /* ONE ROW OF AN ARRAY OF ARRAYS of words as the base of an IRX_ELEM,
                       "t(2) (3)": a = the row as for IRX_ROW_BOUND (an IRX_SUB_ARR whose a
                       is the IRX_ELEM of the element (row, 0), b and c the constant bounds
                       of the second dimension). PLANC-500 G builds the row's descriptor in
                       a word triple of the frame and reads the element through its first
                       word:
                           W MOVE 4B,B.34B; W MOVE 1B,B.30B; W3 := 10B; W2 LADDR t(W3);
                           W2 =: B.24B; W1 := 3B; W4 := IND(B.24B)(W1)
                       (tests/oracle exp QF10, t(1:3,1:4)). ND-500 only; the host refuses
                       it by name, the ND-100 is refused in the front end. */
} ir_expr_kind;

typedef enum
{
    IRC_EQ,
    IRC_NE,
    IRC_GT,
    IRC_LT,
    IRC_GE,
    IRC_LE
} ir_cmp;

/* How an argument of a call is passed (CP 3.1, 3.2, 3.4). */
typedef enum
{
    IRA_VALUE,     /* stored into the parameter slot before the call. A RECORD
                       parameter is passed this way too: its slot is one word and
                       the value is the ADDRESS of the record, WRITE or not, and
                       nothing is copied back (CP 3.4 lines 34, 35; probe BE26:
                       BY1 LADDR B.30B:S, W1 =: R.24B:S for a record in the frame)   */
    IRA_WRITE,     /* WRITE: nothing before the call; the slot is copied back into the
                       place after a normal return                                    */
    IRA_READWRITE, /* READ WRITE: stored before, copied back after                   */
    IRA_DESC,      /* an array or BYTES: its 12-byte descriptor is put in the slot   */
    IRA_REF        /* a parameter of a STANDARD routine: nothing is stored - the
                       ADDRESS of the argument stands in the CALL instruction itself,
                       "CALL routine,2B,B.24B:S,g" (CP 3.5, probe GEN34). e is a place
                       of the parameter's size (IRX_VAR, IRX_LOCAL), or a value: the
                       back end puts a value into a temporary first and passes that  */
} ir_arg_mode;

typedef struct
{
    ir_expr *e; /* the value, or the place for IRA_WRITE / IRA_READWRITE */
    ir_arg_mode mode;
    uint32_t offset; /* of the parameter slot in the frame of the routine called */
    uint8_t size;    /* bytes of the slot: 1, 2, 4, or 12 for a descriptor */
} ir_arg;

struct ir_expr
{
    ir_expr_kind kind;
    uint8_t size;          /* 1, 2 or 4: see above */
    uint8_t nonneg;        /* a narrow value that is never negative. With the ND-100
                                   layout it is set on a place of FOUR bytes too when
                                   its type is a range from 0 up: PLANC-100 F compares
                                   the high words of such a value without sign (lower.c,
                                   scalar_of; src/planc/be-nd100/emit100_long.inc). With the
                                   ND-500 sizes a 4-byte value never has it */
    uint8_t is_bool;       /* a BOOLEAN: 0 or 1 */
    const void *literal;   /* IRX_CONST made from an enumeration literal ("blue"): which
                                   literal it is, for its identity only (never dereferenced
                                   by a back end). PLANC-500 G keeps a literal that was
                                   loaded into a register as that literal: the next use of
                                   the same literal is the register (probe PKU07); an
                                   ordinary number is never found again. Only the ND-500
                                   back end reads it. */
    uint8_t real;          /* IR_REAL_F (1): the value is a 32-bit REAL, 4 bytes (data type F on
                                   the ND-500, IR_REAL_D (2): a 64-bit REAL8, 8 bytes, data type D,
                                   the registers D1..D4, which are the entries of F1..F4; the rest
                                   of this comment is written for F and holds for D too;
                                   registers F1..F4): a place of type REAL, IRX_ADD, IRX_SUB,
                                   IRX_MUL, IRX_DIV, IRX_NEG, IRX_ABS, IRX_STORE of one, and
                                   IRX_ITOR, and IRX_CONST made from a REAL literal: `hi` 0
                                   says `value` is a whole number from -32767 to 32767 (the
                                   instruction gets an integer operand, the machine converts
                                   it, table 13), `hi` 1 says `value` is the 32-bit float word
                                   (the instruction gets the 4-byte constant). Made by
                                   src/planc/fe/lower.c new_real_const; BUGS.md B3 third slice. On the ND-100 layout (size 6) an
                                   IRX_CONST has the three words of the REAL: word 0 in the high
                                   half of `value`, word 1 in its low half, word 2 in `hi`
                                   (lower.c new_real_const_100). An IRX_REL has it NOT (its value is a BOOLEAN):
                                   its operands have it. Made for the ND-500 layout only and
                                   only the ND-500 back end writes code for it; the driver
                                   refuses a unit with ir_unit.uses_real for every other
                                   back end (BUGS.md B3, B4). */
    uint8_t no_sign;       /* IRX_REL, IRX_DIV, IRX_MOD, IRX_SHIFT: see there */
    uint8_t enum_loop_end; /* IRX_REL, the ND-100: the compare that ends a round of FOR over an
                              enumeration IN REVERSE down to its first value (lower.c
                              for_end_in_place; BUGS.md B43): PLANC-100 F writes SKP DA MLST
                              ; JMP top for it, never JAP */
    uint8_t not_in_place;  /* IRX_ADD, IRX_SUB made for SUCC and PRED: when this value
                                   is stored into its own operand ("SUCC x =: x") the store
                                   is NOT an operation in place - PLANC-500 G loads, adds
                                   and stores (W1 := x; W1 + 1B; W1 =: x; probe
                                   tests/oracle/be SU01 line 17), where "x + 1 =: x" is
                                   W INCR x. Read by the ND-500 back end (in_place_form). */
    uint8_t in_record;     /* IRX_LOCAL: the place is a component of a record that is
                                   a local of the routine. Only the ND-100 back end reads
                                   it: PLANC-100 F does not remember a component in a
                                   register as it remembers a plain local (tests/oracle100
                                   DR3, listing 532-534: "r.cc =: lr.cb ; lr.ca + lr.cb"
                                   is ... STA ,B -166 ; LDA ,B -167 ; ADD ,B -166) */
    uint8_t rec_nested;    /* IRX_VAR, ND-100 layout only: the place is a component of a
                                   record that is itself a component of a record of the
                                   module, "o . i . x". `value` stays the whole offset of x
                                   in o, as for any component; `rec_inner` is the byte
                                   offset of the record i in o. Only the ND-100 back end
                                   reads them: PLANC-100 F adds the word of each record on
                                   its own, o.i.x with i at word 1 of o and x at word 1 of
                                   i is LDA (o) ; AAA 1 ; AAA 1, not AAA 2 (tests/oracle100
                                   R8N4H lines 16, 17). The ND-500 and C back ends read
                                   `value` and ignore both; the front end sets them for
                                   data_layout 100 only. */
    int32_t rec_inner;     /* see rec_nested */
    uint8_t rec_comp;      /* IRX_AT, ND-100 layout only: the place is a component of a
                                   record reached through an address ("q . x", q a record
                                   parameter or reached through a pointer), not the whole
                                   storage the address points at. At word 0 the two have
                                   the same IRX_AT (value 0 over the word of the address)
                                   but PLANC-100 F makes other code for them: behind a
                                   literal stored into q.x it keeps X as the address of q
                                   ("q.x =: c" is COPY SX DA ; STA ,B t, tests/oracle100
                                   R8N4R line 12), behind a literal stored into a whole
                                   REAL8 WRITE parameter x it does not ("x =: e" is LDA ,B
                                   x ; STA ,B t, R8N4W line 8). The front end sets it in
                                   field_place (src/planc/fe/lower.c) for data_layout 100
                                   only; only the ND-100 back end reads it. */
    uint8_t in_packed_rec; /* IRX_VAR, IRX_LOCAL, IRX_AT: the place is a component of a
                                   RECORD PACKED that is read and written as whole bytes
                                   (no bit width). PLANC-500 G reaches it through a
                                   register: a read that converts loads the component
                                   first and converts from the register (H1 := B.63B;
                                   H WCONV H1,W4), a store goes BY2 := 1B; BY2 =: R.0B
                                   (probes tests/oracle/be BE11, BE14, dcl PKR05). Only
                                   the ND-500 back end reads it. */
    uint8_t addr_slot;     /* IRX_LOCAL of 4 bytes: the slot holds an ADDRESS - the
                                   word of a record parameter, of a record in-value or of
                                   a STANDARD parameter. On the ND-500 that is 4 bytes
                                   like any 4-byte local. On the ND-100 the slot is ONE
                                   word (the address column of the table in layout.inc)
                                   while an INTEGER4 local is two, and nothing else in
                                   the expression tells the two apart: without this mark
                                   the ND-100 back end would have to guess */
    uint8_t arg_in_a;      /* IRX_CALL through a routine pointer, as a statement, on the
                                   ND-100 only: its one argument is NOT worked out, it is
                                   what A holds, the value the store statement in front of
                                   it left there. PLANC-100 F writes "IND(fp)(21) =: g" as
                                   "21 =: g" and then the call with A as its argument, its
                                   value thrown away (BUGS.md nd100 D44, real-compiler-
                                   faults.md 1.21; lower.c ptr_value_store100). args[0].e
                                   is the argument as written, kept for the reader. */
    uint8_t keeps_in;      /* IRX_CALL: "value =: rtn", a routine as the target of a
                                   store (RM ND-60.117.5 p.183). The value of the
                                   expression is the in-value a, read again after the
                                   call, not the out-value: "i =: rtn =: j" stores i into
                                   j (probes tests/oracle exp/QE30, QF05 on PLANC-500 G:
                                   W2 := i; W2 =: j). Only the ND-500 back end builds it;
                                   the module has ir_unit.store_into_rtn set */
    uint8_t inline_go;     /* The value before the RETURN that ends an INLINE body that
                                   is expanded with the value kept in a register (gap list
                                   row 25, probes exp/QH05, QH06 on PLANC-500 G; every INLINE
                                   routine with an out-value on the ND-500, be/IL06-IL15): the
                                   back end works it out into W1 and writes GO 2B behind it,
                                   a jump to the next instruction (W1 + 1B; GO 2B; W1 =: n;
                                   W3 + W2; W1 := W3; GO 2B).
                                   Only the ND-500 back end builds it; the module has
                                   ir_unit.inline_standard set */
    int inline_end;        /* On an expression with inline_go: 0, or 1 + the label at the end
                                   of the inline code that the RETURNs before the end of the
                                   body jump to (IRS_INLINE_RETURN). The back end defines the
                                   label right behind the GO 2B, with the value in W1 on
                                   every way into it (be/IL14: W1 := 11B; GO 6B; W1 + 1B;
                                   GO 2B; W1 =: B.34B - the GO 6B lands on the store) */
    uint8_t holds_ptr;     /* On the place of an IRX_STORE (its b): the place has a
                                   POINTER type, so what is stored is an address. Only
                                   the ND-500 back end reads it, and only for a store
                                   THROUGH a pointer (IND(pp), a VAR parameter, p.next):
                                   such a store may change a data-element the routine
                                   uses as a pointer, and a register that was taken to
                                   hold that pointer must be forgotten (store_note in
                                   src/planc/be-nd500/regs.inc; probe tests/oracle/be PL01) */
    uint8_t shape;         /* How the source wrote it, where PLANC-500 G makes other
                                   code for the same storage. Only the ND-500 back end
                                   reads it (src/planc/be-nd500/regs.inc, "places that need a
                                   register"); every other reader may ignore it.
                                   IRX_VAR, IRX_LOCAL, IRX_AT:
                                     1  a component of a record, "record . name". Of a
                                        record of the module it is reached through R
                                        (R := address; W MOVE 5B,R.4B - probe PT02 line
                                        22); through a pointer it is base.offset, where a
                                        plain IND(pointer) is something else (probe PT01).
                                     2  (IRX_LOCAL) a word of an array descriptor read by
                                        MININDEX / MAXINDEX: it is brought into a register
                                        where it is read (probe GEN35 line 7).
                                   IRX_MUL (ND-500 layout):
                                     1  "length of a row times the index" of an array of BYTES
                                        that is a parameter (a = the length word of the
                                        descriptor, b = the index): the index is worked out
                                        FIRST, then the length is loaded into the next
                                        register and multiplied by it - W2 := len; W2 * W1,
                                        not W1 * len as for any product (probes RW03, RW04).
                                   IRX_CONST (ND-500 layout, size 1):
                                     1  "ABS set": a number of 0 to 255 that PLANC-500 G
                                        does not fold into the instruction - it loads it
                                        into a register with a byte load (BY2 := 7B) and
                                        uses the register, widened with zeros (probe
                                        BE21 line 70, "ABS week =: i" is BY2 := 7B;
                                        W2 =: i). Other readers use `value` as always.
                                   IRX_CONST (ND-100 layout, size 2):
                                     1  "ABS set": the ND-100 back end loads the number
                                        and writes COPY SA DA behind it (PLANC-100 F,
                                        tests/oracle100 SU06: SAA 7 ; COPY SA DA).
                                   IRX_STORE:
                                     1  the store of the start value of a FOR: a constant
                                        start value keeps the size it has by itself
                                        (BY WCONV 2B,i - probe FR01 lines 11 to 20)
                                     2  the store of a record's address into the hidden
                                        pointer of a USING: it goes through a register
                                        (probe USE06 line 13); the same for the store of
                                        a CASE selector that was worked out into its word
                                        of the frame (probe CS01 line 71)
                                     4  (ND-500 layout and the host) the store at the
                                        end of a round of a FOR whose control variable
                                        is one or two bytes and never negative: `a` is
                                        "variable + 1" (or - 1) worked out in four
                                        bytes, its low part goes into the variable, and
                                        THE VALUE OF THE STORE IS `a` AS IT IS, four
                                        bytes (the node has size 4) - not the part that
                                        was stored. The compare that ends the round is
                                        made with it (BY1 := u1; W1 + 1B; BY1 =: u1;
                                        H1 COMP 7B - probes tests/oracle/be FR02 line
                                        24, FR05; lower_for_range in src/planc/fe/lower.c)
                                     8  (ND-500 back end only, made by the back end itself) the
                                        copy back of INPUT into a REAL8 element: the index of
                                        the element is worked out BEFORE the conversion
                                        F DCONV R.44B,D1 (probe R8X05)
                                   IRX_LOCAL as the array of IRX_ELEM (ND-500 layout):
                                     1  the array is a component of a record that is a
                                        local: its address is taken into a word of the
                                        frame first, as for a record of the module
                                        (probe BE35 line 31: W2 LADDR B.24B; W2 =: B.204B;
                                        W1 =: IND(B.204B)(W3)).
                                   IRX_AT (ND-500 layout):
                                     3  an element of an array that is a component of a
                                        record reached through an address (a record
                                        pointer, a record parameter, an element of an
                                        array of records, a record inside a record).
                                        `a` is the address of the element worked out by
                                        arithmetic, as for every IRX_AT, and `c` SAYS
                                        THE SAME STORAGE A SECOND WAY: an IRX_ELEM whose
                                        array (its a) is an IRX_AT with shape 1 - the
                                        place the array would have for index 0, as a
                                        component of that record - and whose b is the
                                        index, not scaled. A reader takes `a` or `c`,
                                        never both. PLANC-500 G takes the address of
                                        the array into a word of the frame and indexes
                                        through it (probe BE35 line 22: R := B.24B;
                                        W2 LADDR R.0B; W2 =: B.34B; W1 =: IND(B.34B)(W3));
                                        the index of `c` is the very expression that is
                                        scaled inside `a`. */
    uint8_t rec_addr;      /* The 4-byte value is THE ADDRESS OF A RECORD that the
                                   source named as a record - a record as a parameter, an
                                   in-value or an out-value, "ADDR record", and the record
                                   a component is taken from when that record is itself a
                                   component of a record. Set for the ND-500 layout; only
                                   the ND-500 back end reads it (src/planc/be-nd500/regs.inc,
                                   "the address of a record").
                                   IRX_ADDR: the place is a whole record: PLANC-500 G
                                     takes the address with a BYTE instruction (BY2 LADDR
                                     B.30B, BY RLADDR R.10B - probes tests/oracle/be RC01,
                                     RC02).
                                   IRX_VAR, IRX_LOCAL: the data-element is a pointer or
                                     the word of a record parameter, and the record it
                                     points at is what the source named ("sum(IND(rp))",
                                     a record parameter passed on): the value is brought
                                     into a register and never moved (RC02 lines 47 and
                                     53: W2 := B.24B; R := B.10B; W2 =: R.24B). */
    uint8_t forget_r;      /* IRX_VAR, shape 1, as the target of a store: the last
                                   word of the three that "ADDR array =: ap" stores through
                                   R. PLANC-500 G does not keep R as the address of ap
                                   behind that statement: a read of MAXINDEX(IND(ap),1)
                                   loads R again (probe tests/oracle/be AP04). Only the
                                   ND-500 back end reads it. */
    uint8_t equiv;         /* IRX_VAR: 0 the use names the data-element `var` by its own
                                   name; n > 0 it names it through the n-th equivalence of
                                   the module ("TYPE : name = other", RM 4541): `var` is the
                                   other one's entry, since an equivalence has no place of
                                   its own (src/planc/fe/lower.c lower_equivalence). Only the
                                   ND-100 back end reads it: PLANC-100 F keeps one word with
                                   the address of a data-element per NAME - with "INTEGER :
                                   k = r" the object of tests/oracle100 EQR2 has the word
                                   "LR 456" twice, one for k and one for r, each placed
                                   where its name is first used (BUGS.md P5 item 4). The
                                   ND-500 and C back ends ignore it. */
    uint8_t new_range;     /* IRX_STORE: 1 the store of the LOWEST bound and 2 the store of
                                   the HIGHEST bound of "NEW type (lo:hi) =: array pointer"
                                   into the temporary descriptor; the two statements stand
                                   one behind the other. PLANC-500 G works out every bound
                                   that is no constant and no data-element FIRST, in the order
                                   written, keeps each result in a word, and only then moves
                                   lowest and highest into the descriptor, with MOVE also for
                                   0 and 1 (probes tests/oracle/be OC02, OD01 to OD06). The
                                   ND-500 back end writes both stores at the first one and
                                   leaves the second; every other back end reads two plain
                                   stores. */
    uint8_t from_using;    /* IRX_AT: the component was named alone inside USING (the
                                   front end made pointer.component of it, with a hidden
                                   pointer). Only the ND-500 back end reads it: PLANC-500
                                   G adds into such a place IN PLACE - R := hidden
                                   pointer; W ADD2 R.0B,144B (probe tests/oracle/exp
                                   USE06 line 16) - where a component written
                                   "pointer.component" is loaded, added to and stored
                                   (probe be/IP02, RC03). */
    uint8_t short_range;   /* IRX_BITFIELD: the component is a range with a negative bound
                                   in fewer bits than its values need - the width PLANC-500 G
                                   gives it ((-1:1) one bit; BUGS.md A19, probes
                                   tests/oracle/dcl PKW01, PKW02, PKR02). The ND-500 back end
                                   writes the same code as for any component of that width;
                                   the host back end refuses it by name. */
    uint8_t pin_index;     /* IRX_BITFIELD, the ND-500 layout: this is the control variable
                                   of a FOR, in the step and the compare at the end of the
                                   loop, and its record is an element of an array of
                                   records. PLANC-500 G works the index of that element out
                                   ONCE for the step (read, add, store) and the compare,
                                   and uses its register for every BY RLADDR (probes
                                   tests/oracle/be PKV09, PKV12, PKV15, PKV18, PKV21,
                                   PKV24). Only the ND-500 back end reads it. */
    int32_t value;
    int32_t lo; /* IRX_ADDR_ARR: the bounds of the first dimension. IRX_LOCAL with in_record and
                   shape 1, as the array of an IRX_ELEM (ND-100 layout): the frame offset of the
                   start of the record the array is a component of; `value` is the place of
                   index 0 of the array. For an array inside a record reached through an
                   address the ND-100 array is an IRX_AT with shape 1, `a` the record address
                   and `value` the place of index 0 from it. IRX_LOCAL with in_record, shape 0
                   and hi = 1 (ND-100 layout, a component of a record that is a whole local
                   of the routine): the frame offset of the start of that record (lower.c,
                   for emit100_real8.inc r8_is_lcomp) */
    int32_t hi;
    ir_var *var;
    ir_expr *a;
    ir_expr *b;
    ir_expr *c;         /* IRX_SUB_ARR: the highest index */
    ir_cmp cmp;         /* IRX_REL */
    ir_routine *callee; /* IRX_CALL */
    const ir_stmt *io;  /* IRX_IO_VALUE: the OUTPUT or INPUT statement */
    ir_arg *args;
    int nargs;
    uint32_t leave_slot; /* IRX_CALL inside a routine that is declared inside a
                                   routine: the frame slot of that routine's return
                                   address. After an error exit the caller goes back
                                   through it with the error flag still set (probe BE15),
                                   it does not leave the frame. 0: not in such a routine */
    int handler;         /* IRX_CALL: 0, or 1 + the label of the local subroutine
                                   that is the ON ROUTINEERROR handler in force: after an
                                   error exit it is called in place of leaving through
                                   the caller's own error exit, and the caller goes on
                                   after the call (CP 6.7) */
    const char *cname;   /* IRX_CONST: the name of the CONSTANT the source wrote, or
                                   NULL for a number or a worked-out value. Only the ND-100
                                   back end reads it: PLANC-100 F gives a named constant
                                   that does not fit an instruction ONE word of the list
                                   for all its uses (tests/oracle100 CP2), a number a word
                                   of its own every time */
    uint8_t has_wide;    /* IRX_CONST with `real` on the ND-100 layout: `wide` holds the four
                                   words of the 55-bit form that OUTPUT of the literal puts in
                                   the stack element (src/planc/fe/realnum100.c nd100_real_wide). 0:
                                   not known (the literal is out of the range that was
                                   derived, or the value is worked out) */
    uint16_t wide[4];
};

/*
 * STATEMENTS
 *
 * A LOCAL SUBROUTINE is a piece of code inside a routine that is called from the same
 * routine and runs in the same frame: the body of a FOR over a list of values, a routine
 * declared inside a routine, a handler (CP 12, finding 4). It has a slot in the frame for
 * its return address. IRS_SUB_ENTRY is where it starts, IRS_SUB_CALL calls it,
 * IRS_SUB_RETURN goes back to after the call.
 */
typedef enum
{
    IRS_EVAL,        /* e: an expression worked out for its stores and calls           */
    IRS_OUTPUT_INT,  /* e = the device, format = the format text, e2 = the integer     */
    IRS_OUTPUT_BOOL, /* e = the device, format, e2 = the BOOLEAN (CP 8: #UTBO)          */
    IRS_OUTPUT_TEXT, /* e = the device, format, e2 = IRX_ADDR_STR, IRX_ADDR_ARR or
                        IRX_DESC: the text                                             */
    IRS_INPUT_INT,   /* e = the device, format, e2 = the place of 4 bytes the number
                        read goes into (BUGS.md T1: #INI4; the number comes back in the
                        word of the parameter block where OUTPUT has its value, R.44B,
                        and is moved into the place behind the call as for a WRITE
                        parameter. Probes tests/oracle/be IN01, IN02)                  */
    IRS_INPUT_TEXT,  /* e = the device, format, e2 = the BYTES the text is read into, as
                        for IRS_OUTPUT_TEXT (#INBY; IN01 line 14, IN02 line 10)        */
    IRS_ASM,         /* one instruction of an inline assembly line ($*, BUGS.md A1):
                        PLANC-500 G (format 500, src/planc/fe/asm500.inc): text = the
                        instruction, "%1" to "%4" the data-elements e, e2, e3 and e4
                        (INTEGER words), "%5" on more[0] on, up to "%40" (POLY
                        only; ASP109, ASP117, ASP122), "%L" the label `label` (an IR label, else -1). Written as
                        it stands; what the registers hold is unknown behind it, and a
                        label it jumps to is told so (tests/oracle/pre ASM1 to ASM64).
                        PLANC-100 F (docs/measurements/inline-asm100-2026-10-18.md):
                        format 100 = a finished instruction word, label = the word, no
                        operand; format 101 = a memory reference whose operand is a PLANC
                        name: label = the opcode alone (no flags, no displacement), slot =
                        the flags as written (1 I, 2 ,X, 4 ,B, 8 "*"), e = the data-element
                        (IRX_VAR of one word). What A, T, X
                        and the STZ memory hold is unknown behind it.                 */
    IRS_LABEL,       /* label. slot = 1: the code in front of this label ALSO reaches the
                        label that follows it directly - the end of the last group of an
                        IF without ELSE, and the end of a FOR without EXITWHILE. PLANC-500
                        G tells that label what its registers hold there (its jump routine
                        is called) and writes no jump; the ND-500 back end does the same.
                        Other readers ignore it (ND-500 round thirteen).               */
    IRS_JUMP,        /* label. The front end makes no jump to the label that follows it
                        directly: not at the end of the LAST group of an IF that has no
                        ELSE (neither real compiler writes it: PLANC-500 G CP 6.1, probe
                        GEN15 lines 6-8; PLANC-100 F tests/oracle100 BE04, listing
                        462-465) and not at the end of a FOR that has no EXITWHILE
                        group (N100I, listing 541-542). It did, marked slot = 1, until
                        round twelve (BUGS.md nd100 D7)                                */
    IRS_JUMP_UNLESS, /* jump to label unless the BOOLEAN e holds                       */
    IRS_JUMP_IF,     /* jump to label if the BOOLEAN e holds                           */
    IRS_LOOP_UP,     /* e = a place, e2 = the limit: add 1 to the place; if it is now
                        <= the limit jump to label (ND5 7452-7460: LOOPI)              */
    IRS_LOOP_DOWN,   /* e = a place, e2 = the limit: take 1 from the place; if it is now
                        >= the limit jump to label (ND5 7534-7542: LOOPD)              */
    IRS_RETURN,      /* e = the out-value or NULL: leave through the normal exit (CP 2.2).
                        In the main program: the program ends, as at its ENDROUTINE
                        (probe BE23: CALL 37'0B,0B)                                    */
    IRS_ERRETURN,    /* e = the error value: leave through the error exit (CP 2.2).
                        slot = 0, or in a routine inside a routine the frame offset of
                        its return address (as IRS_SUB_RETURN; probe exp/QM15)         */
    IRS_SUB_ENTRY,   /* label = where it starts, slot = frame offset for the return
                        address. Control never runs into it from above: the front end
                        puts a jump around every local subroutine. e = NULL, or the
                        place the error value is stored into when the subroutine is a
                        handler (the ERRCODE slot of the frame, CP 6.7)                */
    IRS_SUB_CALL,    /* label                                                          */
    IRS_SUB_RETURN,  /* slot; e = NULL or the out-value of a routine inside a routine;
                        label = 1: the error flag is cleared first (CP 2.4, 6.7)       */
    IRS_SUB_END,     /* the local subroutine that began at the last IRS_SUB_ENTRY ends
                        here. Nothing is executed; a back end that keeps temporaries in
                        the frame must not let the subroutine and the code that calls it
                        share them, since they run in the same frame                   */
    IRS_FATAL,       /* an ASSERT did not hold: handler = 1 + the label of the ON
                        ASSERTFALSE handler to call, or 0: the library's fatal error
                        routine is called (CP 6.6, 6.7)                                */
    IRS_CASE,        /* A CASE as ONE jump through a table. It stands IN FRONT OF the
                        compares and jumps that pick the same group, and says the same
                        thing a second way: a back end either writes the table and goes
                        on behind `chain_end`, or leaves this statement out and runs the
                        compares. Made for the ND-500 sizes, and only for the
                        selectors PLANC-500 G was measured with (lower_case in
                        src/planc/fe/lower.c), and for the ND-100 for a selector that is a
                        place of one word, a value worked out or a constant, of a range,
                        an enumeration or an INTEGER kind, with an ELSE group
                        (PLANC-100 F, docs/be-nd100/case-patterns.md): there the table
                        is as long as the TYPE says (e2 = its last index), not cut to
                        the highest value used, and the ND-100 back end always writes
                        the table and goes on behind `chain_end`.
                        e = the selector: a data-element or a word of the frame.
                        e2 = a constant, the highest value that has a group: the selector
                        is a number of one byte that is never negative, and a value
                        above e2 goes to `label`; NULL: the selector is of an
                        enumeration and every value of the type has an entry.
                        table[v], v = 0 .. ntable-1: the label the value v goes to - the
                        label of its group, or `label`.
                        label = where a value without a group goes: the ELSE group, or
                        the end. slot = the label that ends the CASE (a back end that
                        keeps the table in its data puts it where that label stands).
                        chain_end = the last statement of the compares and jumps this
                        one stands for.
                        case_signed (ND-100 only) = 1: the selector is an INTEGER that can
                        be negative (a plain INTEGER, or an expression with a minus or an
                        INTEGER in it): T >= A is a signed compare and a negative A goes
                        to `label` through a second test (SKP DA GRE) - probes CX1, CY1,
                        CZ9; 0: the compare of a range is by magnitude (SKP DT MGRE SA and
                        SKP DA MGRE). e2 is then 255 and the table has 256 entries.     */
    IRS_OUTPUT_REAL  /* e = the device, format, e2 = a 32-bit REAL (#UTRE). ND-500 layout
                        only; the value goes into the parameter block with F MOVE or
                        Fn =: (probe tests/oracle/gen GEN25 lines 32, 33; BUGS.md B3)  */
    ,
    IRS_INPUT_REAL   /* e = the device, format, e2 = the place of a 32-bit REAL the number read
                        goes into (#INRE; it comes back in R.44B and is moved into the place
                        with F MOVE; probes tests/oracle/real RX03 to RX05). ND-500 only.  */
    ,
    IRS_INDEX_TRAP   /* $OPTION ARRAY-INDEX-CHECK ON: an index lies outside its bounds. The
                        tests in front of it are ordinary IRS_JUMP / IRS_JUMP_IF to a label
                        just before it (src/planc/fe/lower.c, index_check_statement).
                        PLANC-500 G writes W1 LIND W1,1B,0B there (tests/oracle dcl K4P197,
                        pre OPT1); what it does when run was not measured.
                        ND-500 only; the host and the ND-100 back ends refuse it by name. */
    ,
    IRS_INLINE_RETURN /* A RETURN before the end of an INLINE body that is expanded in place
                        (BUGS.md B40). e = the value before the RETURN, or NULL in a body
                        without out-value; label = the label at the end of the inline code.
                        The back end works e out into W1 and jumps to the label. The label
                        is NOT an IRS_LABEL: it stands in the expression that uses the
                        value of the invocation, right behind the GO 2B of the RETURN that
                        ends the body (ir_expr.inline_end); in a body without out-value it
                        is an ordinary IRS_LABEL behind the body. W1 holds the value at that
                        label on every way into it. PLANC-500 G, tests/oracle/be IL14,
                        IL16 to IL20: "W1 := 11B; GO 6B" (IL14), "W1 := W2; GO 20B" (IL17
                        call 2), "GO 42B" with no value (IL19). ND-500 only (the front end
                        makes it for the ND-500 layout, data_layout 500); the host back end
                        refuses it by name (ir_unit.inline_return); the ND-100 layout
                        never gets it (PLANC-100 F not measured).                        */
} ir_stmt_kind;

/* The most data-elements of one IRS_ASM beyond e to e4 ("%5" to "%40", in `more`): PLANC-500 G
 * takes a POLY of nine operands with eight of them data-elements (probe tests/oracle/pre
 * ASP109), and of ten to forty operands, every one a data-element (probes ASP117, ASP122;
 * forty is the most measured). */
#define IR_ASM_MORE 36

struct ir_stmt
{
    ir_stmt_kind kind;
    uint32_t line; /* the source line, as the real compiler numbers it */
    ir_expr *e;
    ir_expr *e2;
    ir_expr *e3; /* IRS_ASM with format 500: the third and fourth data-element ("%3", "%4") */
    ir_expr *e4;
    ir_expr **more; /* IRS_ASM with format 500: the data-elements "%5" on, nmore of them */
    uint32_t nmore;
    int format; /* index into ir_unit.strings */
    int label;
    uint8_t source_label; /* IRS_LABEL: 1 when the label is one of the source ("out : ..."),
                             0 for a label the front end makes (IF, FOR, CASE, ...). The
                             ND-500 back end forgets every register at a source label, as
                             PLANC-500 G does (probes exp/QJ12, QV08, QV09) */
    uint32_t slot;
    int handler;         /* the OUTPUT statements: as ir_expr.handler; IRS_FATAL;
                                   the IRS_SUB_ENTRY of a handler: 1 when it is an ON
                                   ASSERTFALSE handler, 2 when it is an ON OVERFLOW
                                   handler (both ND-100 layout only), else 0 */
    uint32_t leave_slot; /* the OUTPUT statements: as ir_expr.leave_slot */
    const int *table;    /* IRS_CASE: see there */
    int ntable;
    ir_stmt *chain_end; /* IRS_CASE: see there */
    uint8_t case_signed; /* IRS_CASE, ND-100: see there */
    uint8_t case_unknown_end; /* IRS_CASE, ND-500 sizes: 1 when the CASE's only INCASE values
                                 are ranges whose end is not known at compile time, which
                                 name no value (PLANC-500 G, probe dcl/K4P397; lower.c,
                                 case_unknown_end); the host refuses it (not measured) */
    const char *text;   /* IRS_ASM with format 500: the instruction (see there) */
    uint8_t wide_real;  /* IRS_OUTPUT_REAL, IRS_INPUT_REAL: 1 when the 8 bytes of a REAL8 go to or
                                   come from R.44B as they are (D MOVE), as behind $REAL-PRECISION
                                   8 or more (probes RD56, RD74); 0: a 32-bit REAL, a REAL8 is
                                   converted. ND-500 only */
    uint8_t keep_temps; /* 1: this statement belongs to the SAME source statement as
                                   the one in front of it as far as the temporaries of the
                                   frame go - the pool of temporaries is not emptied at its
                                   start (the statement that uses what an IRX_SETOP made).
                                   Only the ND-500 back end reads it. */
    ir_stmt *next;
};

/*
 * A WORD OF THE FRAME THE FRONT END MADE BY ITSELF - one the source does not declare.
 *
 * The front end gives every such word a place in the frame like any local (frame_alloc in
 * src/planc/fe/lower.c), and `ir_routine.frame_size` covers it: a back end that reads nothing
 * here has a complete and correct frame, and the offsets in the statements are the same
 * with and without this list. The list only says WHICH words of the frame are of this
 * kind and at which statement each one comes to life.
 *
 * Who reads it: the ND-500 back end only (src/planc/be-nd500/emit.c, "the words of the frame the
 * front end made"). PLANC-500 G has no frame of the front end: it takes such a word from
 * the same pool as the part results that wait over a call, at the statement that needs it
 * (probe tests/oracle/be FL01; the pool routine is 0800B6D1 in the real compiler). To
 * give the same frame the back end has to place these words itself, in the order the
 * statements come. The ND-100 back end and the host back end do not read the list and
 * get the frame exactly as before.
 */
typedef enum
{
    IRH_FOR_LIMIT = 1, /* the limit of a FOR that is worked out once (once() called
                           from lower_for_range in src/planc/fe/lower.c) */
    IRH_HANDLER,       /* the return address of an ON ... ENDON handler: the `slot` of
                           its IRS_SUB_ENTRY and IRS_SUB_RETURN */
    IRH_CASE_SELECTOR, /* the selector of a CASE that is worked out once into a word of
                           the frame (once() called from the CASE lowering) */
    IRH_FOR_LIST,      /* the return address of the body of a FOR over a list of values:
                           the `slot` of its IRS_SUB_ENTRY and IRS_SUB_RETURN */
    IRH_NEW_DESC,      /* the three words of an array descriptor that "NEW type (lo:hi) =: array
                           pointer" builds before it copies them into the pointer (12
                           bytes; lower_desc_store). ND-500 layout: like IRH_SET_TEMP a
                           word of the pool of temporaries that is given back at the first
                           statement that has no `keep_temps` - the next NEW of the same
                           routine takes the same words again (probe OD05) */
    IRH_FILL_VALUE,    /* ND-100 layout only: the value of "value =: BYTES data-element"
                           worked out once into a word of the frame, which every round of
                           the store loop reads (lower.c, the store of a single value into
                           a whole BYTES; src/planc/be-nd100/emit100_fill.inc) */
    IRH_SET_TEMP       /* ND-500 layout: a word of the frame that an IRX_SETOP uses - the
                           count of its loop (4 bytes) and the place it writes (the bytes
                           of the set, any size up to 32). Unlike the others it is NOT kept
                           for good: PLANC-500 G takes it from the pool of temporaries at
                           the statement `at` and gives it back at the start of the first
                           statement that has no `keep_temps` (probe BE22) */
} ir_hidden_kind;

typedef struct ir_hidden ir_hidden;
struct ir_hidden
{
    ir_hidden_kind kind;
    uint32_t offset;   /* of the word, from the frame base, as every IRX_LOCAL
                                   and every `slot` of the routine names it */
    uint32_t size;     /* bytes: 1, 2 or 4 */
    uint32_t before;   /* how far the frame reached just before this word was
                                   made: `offset`, or less when bytes were left free in
                                   front of the word to bring it to its alignment. So what
                                   lies below the word ends at `before`, to the byte */
    const ir_stmt *at; /* the first statement that uses the word: the store of
                                   the limit or the selector, the IRS_SUB_ENTRY of the
                                   handler. No statement in front of it names the word */
    ir_hidden *next;   /* the next one of the routine, in the order they were
                                   made (which is the order of `at` in the body) */
};

/*
 * AN ARRAY OR BYTES DECLARED IN A ROUTINE OR IN THE MAIN PROGRAM - THE ND-100 ONLY.
 *
 * PLANC-100 F keeps ONE word of the stack element for such an array (an ordinary local, in
 * the order of the declarations) and fills it on entry with the address the array has for
 * index 0. The elements lie BEHIND the words for values that wait, so where they start is
 * known only when the routine is finished: the ND-100 back end places them. The front end
 * only says which arrays there are. An element is reached through the pointer word like an
 * element of an array parameter (IRX_ELEM with a = IRX_DESC, var NULL, value = `offset`);
 * a whole array as an argument is IRX_ADDR_ARR with the same IRX_DESC as `a`.
 * (Probes tests/oracle100 LA1, LA2, DA5, LV1 to LVT; docs/be-nd100/data-patterns.md 2.6.)
 * The ND-500 and the host back end never see one: their local arrays lie in the frame.
 */
typedef struct ir_local_array ir_local_array;
struct ir_local_array
{
    const char *name;     /* as written: the real compiler orders the arrays by it */
    uint32_t offset;      /* byte offset of the pointer word, from the frame base */
    uint32_t words;       /* the elements, in words (BYTES: with the unused byte in
                                   front of an odd lowest index) */
    int32_t origin;       /* words from the first element's word to the word the
                                   address for index 0 is: -(lowest index) for word
                                   elements, -(lowest index / 2) for BYTES; for two
                                   dimensions the lowest index is first * length + second */
    ir_local_array *next; /* in the order of the declarations */
};

/*
 * A named local of a routine that is no array: where it lies in the frame, for a debugger's
 * view of the variables (planc -g; the ND-100 back end writes it as a stab, aout2brf -S as a
 * LOCAL line of the source map). Nothing is compiled from it.
 */
typedef struct ir_frame_name ir_frame_name;
struct ir_frame_name
{
    const char *name;     /* upper case, as in the source */
    uint32_t offset;      /* byte offset from the frame base, as the IRX_LOCAL of it */
    uint32_t size;        /* bytes */
    const char *dbg_type; /* the type and layout as text (docs/debug-types.md), or NULL:
                                   one plain word. Its words lie at offset, offset + 2, ... */
    ir_frame_name *next;  /* in the order of the declarations */
};

struct ir_routine
{
    const char *name;     /* upper case */
    int is_main;          /* the PROGRAM: it is the start address of the module */
    ir_var *stack;        /* the array named in INISTACK, or NULL. In the main program
                                   it is the stack of the program (CP 2.1: INIT). In any
                                   other routine the routine runs on that array as a stack
                                   of its own (CP 2.1, probes GEN34 and BE28): it is
                                   entered with ENTM in place of ENTS, and before every
                                   way out - RET, RETK, and the error exit after a call -
                                   the old top of stack is put back:
                                   R := B.0B:S; R := R.10B:S; TOS := R.0B:S */
    uint32_t stack_line;  /* the source line of the INISTACK statement, 0 without one. INISTACK
                                   makes no ir_stmt: its code is the head of the routine, and
                                   with -g the ND-100 back end gives that head this line
                                   (BUGS.md P3) */
    int stack_again;      /* the main program had a second INISTACK straight after the first;
                                   stack is the array of the last one (PLANC-500 G, probes
                                   INI08, STM10). Measured on the ND-500 without -g only:
                                   with -g, and on the ND-100 and the host, it is refused */
    uint32_t param_bytes; /* a routine with a stack of its own that is not STANDARD:
                                   the bytes of its parameters and value slot. Its caller
                                   put them where the frame would have been on the old
                                   stack; on entry they are copied into the new frame:
                                   R := B.0B:S; R := R.10B:S; BY BMOVE R.24B:S,B.24B:S,n
                                   (probe BE28). 0: nothing to copy (no parameters, or
                                   STANDARD: the CALL instruction itself fills the slots) */
    ir_stmt *body;
    int nlabels;
    /* The frame (CP 2.3): 20 bytes of PREVB, RETA, FREES, ERRCODE and N, then the
     * parameters, one slot for the in-value and/or out-value, the locals, and the areas
     * of the routines declared inside this one. `frame_size` is how far that reaches; the
     * back end puts its temporaries after it. */
    uint32_t frame_size;
    int32_t in_slot;  /* offset of the slot the in-value is stored into on entry;
                                   -1: the routine takes no in-value */
    uint8_t in_size;  /* bytes of the in-value: 1, 2 or 4. A record in-value is
                                   its address, 4 bytes, in W1 (CP 3.4 line 36) */
    uint8_t out_size; /* bytes of the out-value; 0: none. A record out-value
                                   is its address, 4 bytes, in W1; the caller copies the
                                   record from there (CP 3.5 line 38) */
    uint8_t in_real;  /* 0, IR_REAL_F or IR_REAL_D: the in-value is a REAL, it comes in F1 (D1) */
    uint8_t out_real; /* 0, IR_REAL_F or IR_REAL_D: the out-value is a REAL, in F1 (D1) */
    /* A routine declared inside another one has no frame and no code of its own: it is a
     * local subroutine of `outer` (CP 2.4). `sub_label` is its entry there, `sub_slot`
     * the slot of its return address. */
    ir_routine *outer;
    int sub_label;
    uint32_t sub_slot;
    int exported;           /* named in EXPORT: other modules call it under `name`
                                   (CP 1.6: a DEF group in the real compiler's object) */
    int external;           /* declared in IMPORT: no body here, another module
                                   exports it under `name` (CP 1.6: a REF group) */
    const char *alias;      /* the ALIAS text of the declaration, or NULL (see
                                   ir_var.alias) */
    int library;            /* a routine of the runtime library the front end calls by
                                   itself (the file standard routines, lower_file_call):
                                   `alias` is its symbol exactly as the library defines it
                                   ("#OPFI" in PLANC-LIB, "5OPFI" in PLANC-1BANK) */
    int standard;         /* ROUTINE STANDARD (CP 3.5, probe GEN34): every argument
                                   is passed as an address in the CALL instruction
                                   (IRA_REF), each parameter slot of the frame holds
                                   that address, and no IF K RET follows the call */
    int reference;        /* ROUTINE REFERENCE (probe tests/oracle/be AQ02): `standard` is
                                   set too, the call is made as for STANDARD, and IF K
                                   RET follows it as after an ordinary call */
    int no_kret;          /* ROUTINE DOMAIN and ROUTINE STANDARD REFERENCE (probes
                                   dcl/K4P128, exp/QG17, QG18 on PLANC-500 G): the routine
                                   is made as an ordinary one (DOMAIN) or as a REFERENCE one
                                   (STANDARD REFERENCE), but no IF K RET follows its call
                                   (CALL r,0B; CALL f,1B,B.24B). ND-500 only; the host
                                   back end refuses it by name */
    int end_unreached;      /* the last statement of the routine is a CASE in which
                                   every group ends with RETURN or ERRETURN (or with
                                   such a CASE). PLANC-500 G then writes no RET for the
                                   ENDROUTINE (probe tests/oracle/be BE09 line 32) -
                                   also when the CASE has no ELSE group, where a value
                                   without a group does reach the ENDROUTINE and the
                                   real program runs on into the next routine (probe
                                   CS08, card R4; the rule is at case_never_falls_out
                                   in src/planc/fe/lower.c). The ND-500 back end leaves the
                                   RET out; the host back end stops the program by name
                                   there (BUGS.md H17). */
    ir_hidden *hidden;      /* the words of the frame the front end made by itself
                                   (see ir_hidden above), or NULL. For a routine declared
                                   inside another one the list is on the OUTERMOST routine,
                                   whose frame they lie in. Only the ND-500 back end reads
                                   it; `frame_size` and every offset are the same with and
                                   without it. */
    ir_local_array *arrays; /* ND-100 only: the arrays and BYTES declared in this
                                   routine, in the order of the declarations (see
                                   ir_local_array), or NULL */
    ir_frame_name *names;   /* the named locals of the frame that are no array, in the order
                                   of the declarations, or NULL: for a debugger only (planc -g),
                                   no back end needs it to compile. For a routine declared inside
                                   another one they are on the OUTERMOST routine, whose frame
                                   they lie in. */
};

/* One module. A source file with several modules gives a chain of units (CP 1.6: the
 * real compiler writes them as separate modules into one object file). */
struct ir_unit
{
    const char *module; /* upper case */
    ir_var *vars;
    size_t nvars;
    uint32_t data_size; /* bytes of data-elements, before the string literals */
    ir_string *strings;
    size_t nstrings;
    ir_routine *routines; /* in the order of the source; routines declared inside
                                   another one are in the list too (see `outer`), and so
                                   are imported ones (see `external`) */
    size_t nroutines;
    int uses_real;       /* an expression of this unit has `real` set (1: only REAL; 2: a REAL8
                                   too): only the ND-500 back end writes a REAL8 (BUGS.md B3, B4) */
    int system_import;   /* the unit has an IMPORT (SYSTEM) or IMPORT (COMMON), none of its
                                   data-elements used: nothing is written for it (ND-500, probes
                                   exp/QJ05, QK17); the host back end refuses it */
    int uses_file_lib;   /* the unit calls the file routines of PLANC-LIB (OPEN, CLOSE, FILESIZE,
                                   BLOCKSIZE, OUTPUT / INPUT with a record number): the ND-500
                                   and the host back end write them (BUGS.md B10) */
    int two_bank;        /* $SEPARATE-DATA ON stood in the source (RM 10984-10996): an ND-100
                                   program for two banks, the data in a data area of its own and the
                                   code in a program area of its own, each counted from its first
                                   word (docs/measurements/two-bank-nd100-2026-11-29.md). Only the
                                   ND-100 back end reads it */
    int nested_modules;  /* the module had MODULEs nested in it, lowered as one module (lower.c,
                                   flatten_module; measured on PLANC-500 G only, probes K4P210,
                                   MOD08, QL20, QL21, QM18, QO11). The host and the ND-100 back
                                   ends refuse it by name: not measured there */
    int library_mode;    /* $LIBRARY-MODE ON covered the module and it exports nothing:
                                   PLANC-500 G writes no library mark then (probes CMD06,
                                   CMD28, QG13), so the ND-500 back end writes nothing for it.
                                   The host and the ND-100 back ends refuse it by name: not
                                   measured there */
    int squeeze;         /* $OPTION SQUEEZE covered the module (ND-500 only): PLANC-500 G's
                                   object is the one without it (probes OPT2, OPT6, OPT8,
                                   QG11), so the ND-500 back end writes nothing for it. The
                                   host back end refuses it by name: not measured there */
    int addr_value;      /* the unit has "ADDR (a + b)", the address of a word of the frame
                                   that holds a worked-out INTEGER (ND-500, probe QF09). The
                                   host back end refuses it by name: not measured there */
    int bool2;           /* $OPTION BOOLEAN2-ENUMERATION2 was taken (ND-500 only): a BOOLEAN
                                   of the module is 2 bytes (probe QF27). The host back end
                                   refuses it by name: not measured there */
    int export_alias;    /* the module has EXPORT name ALIAS ..., or a routine
                                   predeclaration with an ALIAS: built from PLANC-500 G's objects
                                   only (probes EXS04, QH01, QH02, QJ10). The host and the
                                   ND-100 back ends refuse it by name: not measured there */
    int store_into_rtn;  /* the module has "value =: rtn", a routine as the target of a
                                   store (IRX_CALL keeps_in): built from PLANC-500 G's
                                   objects only (probes QR24, QE30, QF05). The host back end
                                   refuses it by name: not measured there */
    int inline_standard; /* the module invokes an INLINE routine with STANDARD in its
                                   heading (IRX inline_go): built from PLANC-500 G's objects
                                   only (probes QH05, QH06). The host back end refuses it by
                                   name: not measured there */
    int inline_return;   /* the module has a RETURN before the end of an INLINE body
                                   (IRS_INLINE_RETURN): built from PLANC-500 G's objects only
                                   (probes be/IL14, IL16 to IL20). The host back end refuses
                                   it by name: not measured there */
    int force_record;   /* the module has "p FORCE INTEGER" with p a record of one INTEGER:
                                   built from PLANC-500 G's object only (probe QG26). The host
                                   back end refuses it by name: not measured there */
    const ir_unit *next; /* the next module of the same source file, or NULL */
};

#endif /* PLANC_IR_H */
