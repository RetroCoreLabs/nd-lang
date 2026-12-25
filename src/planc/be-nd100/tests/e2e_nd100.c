/*
 * e2e_nd100.c - the whole way for the ND-100, and the comparison with the real tool chain.
 *
 * For every probe NAME of the two lists below:
 *   1. planc --target 100, nd100-as, aout2brf: our object, O<NAME>.BRF
 *   2. BRF LEVEL: our object against the object the real PLANC-100 F wrote for the same
 *      source (tests/nd100-golden/NAME.BRF). The two are compared by what they stand for
 *      (brf_load_image, src/ndtools/brf/brf.h): every word of the unit with its kind - loaded as
 *      it is, relative to the unit, or the address of a named symbol - and every entry
 *      with its address. That is exact: the loader makes each word of the program from
 *      the word's value and kind and from nothing else, so two objects with the same
 *      image give the same program wherever they are loaded. The groups themselves are
 *      NOT compared: the real compiler, working in one pass, writes "LR 0" and later
 *      "AFR 527,522" where the assembler writes the finished word, and AFL where we write
 *      zero words.
 *   3. the real BRF-LINKER, with the real PLANC-1BANK library, under nd100x, loads our
 *      object AND the real compiler's object (as R<NAME>) in the same session, and both
 *      programs are run (tools/oracle/planc100-oracle.sh; one boot for all probes).
 *      The script reads the compiler's banner (kept in compiler.txt, for example "ND-100
 *      PLANC COMPILER - APRIL 18, 1985   VERSION F") and fails the source when it is not
 *      an ND-100 PLANC COMPILER: a pack may hold either compiler, both or another version
 *      (script comment), and a golden file from the wrong one would look right. This
 *      test relies on the script for that check and has none of its own.
 *   4. OUTPUT: what our program printed against tests/oracle100/NAME.out.
 *   5. PROG LEVEL: the :PROG made from our object against the :PROG made from the real
 *      object, byte for byte over the 512 bytes of the header and every word of the
 *      program, address 0 up to the upper address the header gives. The bytes after the
 *      last word of the program, up to the end of the file's last page, are NOT compared:
 *      they are not part of the program. Measured, not assumed: the same real object
 *      loaded twice in one session (2026-10-12, HELLO and N100A) gave two files with the
 *      same header and the same program words and 1309 and 810 different bytes after the
 *      last word (docs/be-nd100/design.md section 6). The :PROG made from the real object
 *      here is also compared with the checked-in tests/nd100-golden/NAME.PROG in the same
 *      way, so a change of the linker or the library is seen.
 *
 * TWO LISTS. `must` : object and program file are the same as the real ones. `open`: the
 * program runs and prints the right text, but object and program file differ from the
 * real ones for the cause BUGS.md names. An open probe is never counted as passed, and
 * the test FAILS when one starts to match - it then belongs in `must`.
 *
 * A PROGRAM OF SEVERAL MODULES is one probe whose name joins its modules with "+", the
 * one with the main program first: "MA1+MA2". Every module is compiled, assembled,
 * converted and compared with the real object of its own (step 2, for each); the linker
 * loads them in the order given (tools/oracle/planc100-oracle.sh takes "A.BRF+B.BRF" as
 * one program); output and program file go by the name of the first.
 *
 * WHAT A LOAD COSTS. All objects share one boot (with E2E100_LOAD_ALL several boots of at
 * most SESSION_MAX objects each: see there); a load, a run and the two listings the
 * oracle makes for a reader took 4.1 s per object, 311 s for the 74 loads of 2026-10-12.
 * The test now asks the oracle for no listings (ORACLE_NO_LISTS=1: the map of defined
 * entries, which is printed at the speed of a terminal, and the code listing NAME:CODE):
 * 2.2 s per object. Nothing that is compared is changed by that: the same commands load
 * the program, the undefined entries are still listed and judged, the program file and
 * the output are the same files. To read the code of an object, run the oracle by hand.
 *
 * THE SHELL LANE (the default; E2E100_SHELL=0 runs every session on SINTRAN). The oracle runs the loads and the programs in nd100x
 * shell mode (no SINTRAN boot; ORACLE_SHELL=1 of tools/oracle/planc100-oracle.sh), with its
 * own fallback to SINTRAN for a run that stopped on anything but MON 0B. A probe that still
 * fails is run again on SINTRAN before it is reported (shell_rerun). Times and the list of
 * differences: docs/measurements/shell-mode-oracle-2026-12-11.md.
 *
 * NOT RUN: without ND100X (the nd100x binary) and ND100_IMAGE (a pack with SINTRAN,
 * BRF-LINKER and PLANC-1BANK on it, see tools/oracle/README-ND100.md) in the environment,
 * or without nd100-as (ND100_AS, default: found on the PATH), ndtool and bash, the
 * program says NOT RUN and exits with 77, which ctest shows as "Skipped".
 *
 * Exit status: 0 every `must` probe matched and every `open` probe ran right and still
 * differs; 1 otherwise; 77 not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"
#include "runcmd.h"
/* the names of the module texts planc writes, OUT.s, OUT.2.s ... (BUGS.md B44) */
#include "../../be-nd500/objpath.h"

#define NOT_RUN 77

static const char *const must[] = {
    "HELLO",
    /* OPEN, CLOSE, FILESIZE, BLOCKSIZE and OUTPUT / INPUT with a record number: ordinary calls
     * of 5OPFI, 5CLFI, 5FILO, 5BLACK, 5UTFI and 5INFI (lower_file_call) */
    "FO1%MON-CALL-1B-A00", "FO2", "FO3%MON-CALL-1B-A00", "FO4%MON-CALL-1B-A00",
    /* $DATE (BUGS.md B6): the real objects hold "JUNE 8, 1988", the date of the SINTRAN
     * clock of the oracle machine; main sets SOURCE_DATE_EPOCH to that day for the compile */
    "DT01", "DT02", "DT03",
    /* two-bank programs ($SEPARATE-DATA ON, BUGS.md nd100 D49): the data in data mode, the
     * code in program mode, loaded with PLANC-2BANK-F00 in front of the runtime (the
     * one-bank runtime behind it then takes nothing: measured, TB1 the same program file);
     * TB2 and TB7 are the one-bank twins of TB1 and TB6 */
    "TB1%PLANC-2BANK-F00", "TB2", "TB3%PLANC-2BANK-F00", "TB4%PLANC-2BANK-F00",
    "TB5%PLANC-2BANK-F00", "TB6%PLANC-2BANK-F00", "TB7",
    /* routines with parameters, an in-value, a WRITE parameter, an out-value, and a call
     * inside the number of OUTPUT, written so that nothing depends on what the real
     * compiler remembers from the statement before */
    "N100G",
    /* relations and divisions between values that are never negative (MLST, MGRE, SWAP
     * CLD SA DD) */
    "N100K",
    /* arithmetic, IF, DO / WHILE, ranges and long jumps: the register memory, the forms
     * for a comparison with 0 and the lists of address words are the real compiler's
     * since emit100_regs.inc (docs/be-nd100/byte-rules.md) */
    "N100A", "N100B", "N100C", "N100D",
    /* BOOLEAN (emit100_data.inc; docs/be-nd100/data-patterns.md 1): stored relations,
     * TRUE and FALSE, a BOOLEAN as a condition (DB1); AND, OR, NOT as values and in
     * conditions (DB2); OUTPUT of a BOOLEAN (DB5); the long jump on a BOOLEAN (DB6) */
    "DB1", "DB2", "DB5", "DB6",
    /* routines, parameters, locals and calls (emit100_routines.inc), and FOR over a range
     * (N100I): closed with the register memory for words of the frame, X, the STZ memory
     * and the register forms (docs/be-nd100/byte-rules.md 1.9 - 1.13; BUGS.md nd100 D1) */
    "BE01", "BE02", "BE03", "BE04", "GEN05", "N100E", "N100F", "N100H", "N100I",
    /* BOOLEAN parameters, values and locals: matches since need_x takes FREES from A,
     * COPY SA DX (byte-rules.md 1.12) */
    "DB4",
    /* arrays and BYTES (emit100_data.inc; docs/be-nd100/data-patterns.md 2): elements of
     * INTEGER arrays through X with every form of index (DA1, DA7); BYTES elements with
     * LBYT and SBYT (DA2, DA7); array and BYTES parameters and their three-word
     * descriptors, texts as BYTES arguments, MININDEX and MAXINDEX (DA3, DA8); an index
     * outside the bounds, which nothing checks (DA4) */
    "DA1", "DA2", "DA3", "DA4", "DA7", "DA8",
    /* records and pointers (emit100_rec.inc; docs/be-nd100/record-patterns.md):
     * components of a record of the module through X, with X remembered (DR1, DR5);
     * pointers, ADDR, IND, NIL and components behind a pointer (DR2); record parameters,
     * in-values and out-values, a record that is a local (DR3, DR7); a record stored into
     * a record, every measured size and pairing (DR6, DR7); arrays of INTEGER1, INTEGER2,
     * BOOLEAN and pointers, and two dimensions (DM1); FORCE of an address and the address
     * of an array element (DF1) */
    "DR1", "DR2", "DR3", "DR5", "DR6", "DR7", "DM1", "DF1",
    /* arrays of records of the module (E1; record-patterns.md 3.1): a constant index
     * (AAX), an index worked out (SHA / MPY and RADD SA DX, or RADD ST DX for a store),
     * records of 1, 2, 3, 4, 5, 6 and 8 words, ADDR of an element, a whole element stored
     * into an element or a record (DRA1 to DRA5, DRB1, DRB2, DRC1 to DRC3) */
    "DRA1", "DRA2", "DRA3", "DRA4", "DRA5", "DRB1", "DRB2", "DRC1", "DRC2", "DRC3",
    /* arrays and BYTES inside a record of the module (E2; record-patterns.md 3.2, 3.3):
     * a constant index (AAX), a data-element (LDT, RADD ST DX), a data-element plus or
     * minus a constant (STX, LDT), the constant 0, a value that is worked out, the
     * element as an operand, BYTES (LDT, AAT), BYTES with an odd lowest index, and the
     * same relation on plain BYTES (DRD1, DRD2, DRD6 to DRD10); a text moved into BYTES
     * inside a record and OUTPUT of them (DRD5), and the first measured probe of the lot
     * with all of it (DR4) */
    "DR4", "DRD1", "DRD2", "DRD5", "DRD6", "DRD7", "DRD8", "DRD9", "DRD10",
    /* the same behind a pointer, as a record parameter and in a local record (E2b): the
     * address of the record from LDX I / LDX ,B / COPY SB DX, then the same AAX and RADD
     * (DRD3; DRP1 to DRP3 the pointer, DRP4 the parameter, DRP5 the local, DRP6 values
     * that are words of the frame) */
    "DRD3", "DRP1", "DRP2", "DRP3", "DRP4", "DRP5", "DRP6",
    /* the same in an element of an array of records of the module (E2b): a constant index of
     * the record is LDX * ; AAX the element ; AAX k ; AAX c (DRD4, DRQ2); an index worked
     * out saves the product with STA ,B and takes it back with LDT ,B, also for a load
     * (words with a constant index inside the record, DRQ3; BYTES, DRQ4) */
    "DRD4", "DRQ2", "DRQ3", "DRQ4",
    /* a data-element of the module as the index inside the record of such an element: a
     * word load and a BYTES store; a word of one such element stored into another (DRQ1) */
    "DRQ1",
    /* a value worked out and such a word with +, -, *, / and in a relation: the value
     * waits in the stack element, the product too, A is loaded back and the element is the
     * operand (DRU2, DRU5, DRU7); the element on the left: the product waits first (DRU6);
     * both indexes data-elements, a word store and a BYTES load (DRU1); a record of one
     * word (DRU3); an array in a record inside a record behind a pointer (DRU4) */
    "DRU1", "DRU2", "DRU3", "DRU4", "DRU5", "DRU6", "DRU7",
    /* a text moved into BYTES inside a record and OUTPUT of them, behind a pointer, as a
     * record parameter, in a local record and in an element with a constant index (DRT1) */
    "DRT1",
    /* a text moved into whole BYTES inside an element of an array of records whose index is
     * worked out, and OUTPUT of them: the product first, into a word of the stack element (DRT2) */
    "DRT2",
    /* modules (emit100_mod.inc; docs/be-nd100/module-patterns.md), each a program of a
     * main module and a module without a main program, loaded together: EXPORT and
     * IMPORT of INTEGERs, an array, BYTES and routines with every kind of parameter
     * (MA); exports of the main module, a name longer than seven characters, an array
     * with a lowest index other than 0 as an argument, a BOOLEAN (MB); arrays whose
     * entry is the address of index 0 - a high, an even BYTES, a negative lowest index,
     * two dimensions - a pointer, exported names used at home, a routine that calls
     * itself, and the register memory over imported data-elements (MD) */
    "MA1+MA2", "MB1+MB2", "MD1+MD2",
    /* a program name of more than seven characters: MAIN LONGPRO */
    "MN1",
    /* X as an index is remembered (emit100_idx.inc; docs/be-nd100/data-patterns.md
     * 2.10; BUGS.md nd100 D14, closed): the same index twice in a row (DA9), the end of
     * a FOR, what gives the memory up (EL1) */
    "DA9", "EL1",
    /* MOD (EM1); the order of index and value in a store into an element, and A kept
     * over such a store (EM2; data-patterns.md 2.11, 2.12) */
    "EM1", "EM2",
    /* a text or BYTES moved into BYTES: the library routine 5MOVE (emit100_move.inc;
     * docs/be-nd100/move-patterns.md) */
    "TM1",
    /* OUTPUT of a 16-bit number without sign: SWAP CLD SA DD (emit100.c,
     * IRS_OUTPUT_INT; docs/be-nd100/long-patterns.md 5) */
    "OU1",
    /* two register rules found in the first real program compared (the chat library
     * module, BUGS.md nd100 D21): a word of the frame loaded from T, and X kept over LDF */
    "RL07",
    /* the REAL of PLANC-100 F (emit100_real.inc; docs/measurements/real-nd100-2026-10-19.md):
     * declaration (RF01), CONVERT from and to an INTEGER (RF02, RF07), + - * / the minus ABS and
     * the register memory (RF03), the six relations (RF04), OUTPUT (RF05, RF08, RF0B), nested
     * operands and the words that wait (RF06, RF09), conversions and conditions (RF0A), output of
     * values the library prints wrongly (RF0C, RF0D: BUGS.md nd100 D45), locals (RH01, RH05), a
     * difference with b in T,A,D (RH05, RH06), start values (RK05); the second slice: literals
     * in code (RM01 to RM05, RM08, RH04), parameters, in-values and out-values with the value
     * saved over the copy back (RH02, RN01 to RN04), `**` (RP01, RP05), a REAL ARRAY of the
     * module (RH03, RQ01, RQ02); OUTPUT of a REAL literal, the four words made by the compiler
     * itself (RM06, RK01; src/planc/fe/realnum100.c nd100_real_wide); arithmetic on two REAL literals,
     * folded in the four-word form and cut to three words (RM07, RK02; nd100_real_fold; the *
     * rule: RM60; a fold beside a variable: RM61); INPUT of a REAL of the module (RP03,
     * input_real); REAL8 and REAL PRECISION (RP04, the 5D.. routines of emit100_real8.inc); a
     * product with a ** on one side, in the four-word form (RP06, real_wide_op); + - / beside a
     * ** and two ** in the same form (RP08 to RP11); ABS of a literal, folded (RM62); a literal
     * as the base of ** (RM63, pow_lit_base); a REAL ARRAY with two dimensions (RQ03), declared
     * in a routine (RQ04), as a parameter with an index that is worked out (RQ05); more element
     * forms of each: in a routine with lowest index 1 (RQ06), as a parameter (RQ07), two
     * dimensions with lowest index 1 and a length of 3 (RQ08); ABS of a literal 0 or above, the
     * literal itself (RM64); a literal base with a data-element as the exponent (RM65); a
     * constant-index element beside a worked-out one under * - / (RQ11) and in an array of the
     * module (RQ12); a + with a ** as the left operand of a product (RP12);
     * OUTPUT of a ** (RP13); a ** beside a data-element in each of the six relations, on
     * either side (RP14 to RP20); a + with a ** as the right operand of a product (RP21);
     * a REAL ARRAY ARRAY declared in a routine (RQ09, lowest indexes 1: RQ14) and as a
     * parameter, the six-word descriptor (RQ10, lowest indexes 1 and constant indexes: RQ13,
     * a first or second index 0: RQ15; a data-element, a literal and an element stored into
     * it, an element beside a data-element and beside another element: RQ16) */
    "RF01", "RF02", "RF03", "RF04", "RF05", "RF06", "RF07", "RF08", "RF09", "RF0A", "RF0B",
    "RF0C", "RF0D", "RH01", "RH05", "RH06", "RK05", "RM01", "RM02", "RM03", "RM04", "RM05",
    "RM08", "RH02", "RH04", "RN01", "RN02", "RN03", "RN04", "RP01", "RP05", "RH03", "RQ01",
    "RQ02", "RM06", "RK01", "RM07", "RK02", "RM60", "RM61", "RP03", "RP04", "RP06",
    "RP08", "RP09", "RP10", "RP11", "RM62", "RM63", "RQ03", "RQ04", "RQ05",
    "RQ06", "RQ07", "RQ08", "RM64", "RM65", "RQ11", "RQ12", "RP12", "RP13",
    "RP14", "RP15", "RP16", "RP17", "RP18", "RP19", "RP20", "RP21",
    "RQ09", "RQ10", "RQ13", "RQ14", "RQ15", "RQ16",
    /* a literal beside a ** in a relation, on either side (RP22); a ** on both sides (RP23);
     * OUTPUT of h ** n (RP24) and of (h + 1.0) ** 2 (RP25); a literal base with the exponent
     * 0 (RM66), a local (RM67) and n + 1 (RM68); MININDEX / MAXINDEX of a REAL ARRAY ARRAY
     * parameter (RQ17); its index a local (RQ18); a constant-index element beside a worked-out
     * one of two arrays of the module (RQ19) */
    "RP22", "RP23", "RP24", "RP25", "RM66", "RM67", "RM68", "RQ17", "RQ18", "RQ19",
    /* OUTPUT of a ** with an INTEGER local as exponent (RP26), a literal base (RP27: no 5RCVD,
     * FREES moved first), n + 1 as exponent (RP28) */
    "RP26", "RP27", "RP28",
    /* a ** in a relation beside an element with a constant index (RP29) and a sum (RP30) on
     * its right; a ** on the right of + with an element on the left (RP31) and of * with a
     * sum on the left (RP32) */
    "RP29", "RP30", "RP31", "RP32",
    /* OUTPUT of a ** with a literal base and as exponent an INTEGER local (RP33), n + 1
     * (RP34), a constant (RP35) */
    "RP33", "RP34", "RP35",
    /* OUTPUT of a ** with the exponent 0, a literal base (RP36) and a data-element (RP37);
     * a call as the base (RP38) */
    "RP36", "RP37", "RP38",
    /* a REAL ARRAY ARRAY parameter: second index a constant 4 or 5 (RQ20), value parameters
     * as indexes (RQ21), n + 1 and n - 1 as indexes (RQ22) */
    "RQ20", "RQ21", "RQ22",
    /* REAL8 (emit100_real8.inc; BUGS.md B3): four words, the 5D.. routines of the library;
     * a literal, a copy, + - *, a worked-out left operand, a relation, CONVERT from and to
     * an INTEGER and a REAL, OUTPUT (R8N01, RD01); / (R8N02), every relation (R8N03), a
     * worked-out right operand (R8N04), locals (R8N05), a REAL8 ARRAY of the module (R8N07),
     * a record component (R8N08), start values (R8N09), the minus, ABS and ** (R8N10),
     * literals turned into four words (R8N11); parameters, in-value and out-value, each the
     * address of the four words (R8N06); a REAL beside a REAL8 in a call, an element of an
     * array parameter and a store used as a value (RD90, RD95); a value into w(i), a local
     * into a local, - and ** of a local (R8N12) */
    "R8N01", "RD01", "R8N02", "R8N03", "R8N04", "R8N05", "R8N07", "R8N08", "R8N09", "R8N10",
    "R8N11", "R8N06", "RD90", "RD95", "R8N12",
    /* RETURN of a REAL8 data-element and parameter, - and ABS of a parameter (R8N13); a REAL8
     * WRITE parameter and a value into a record component (R8N14); ** of a parameter and an
     * element of an array parameter with an index worked out (R8N15) */
    "R8N13", "R8N14", "R8N15",
    /* - , ABS and ** of an element and of a component (R8N16) */
    "R8N16",
    /* a data-element and a sum stored into a REAL8 WRITE parameter; literals and a
     * data-element stored into elements of a REAL8 ARRAY parameter (R8N17) */
    "R8N17",
    /* - of a data-element into w(i) and into a component, ** of w(k), w(i + 1) into a
     * data-element, an element into another of the same array (R8N18) */
    "R8N18",
    /* an in-value worked out first, a local and w(k) as REAL8 WRITE arguments, a REAL8
     * out-value of a call with a WRITE parameter (R8N19) */
    "R8N19",
    /* a data-element into w(i), w(i) into a data-element, w(k) into v(i) and w(i) into v(k)
     * of another array (R8N20) */
    "R8N20",
    /* the copy loop of a REAL8 at the edge of a list: its LDA 122 to 117 words past the
     * oldest word; from 120 on the list stands in front of the loop (R8N21 to R8N27) */
    "R8N21",
    "R8N22",
    "R8N23",
    "R8N24",
    "R8N25",
    "R8N26",
    "R8N27",
    /* a literal and a data-element into a(0), a(1), a(i) of a REAL8 ARRAY parameter, -d
     * into a REAL8 WRITE parameter, ABS of a data-element into w(i) (R8N28) */
    "R8N28",
    /* w(i) and a component as REAL8 WRITE arguments, a * b and -a as worked-out in-values
     * (R8N29) */
    "R8N29",
    /* a REAL8 ARRAY declared in a routine: its frame word, the entry code, elements in and
     * out (R8N30); lowest index 1 beside other locals and an INTEGER ARRAY (R8N31); an
     * element of it and of a REAL8 ARRAY parameter into a REAL8 local, a local into m(2)
     * (R8N32) */
    "R8N30",
    "R8N31",
    "R8N32",
    /* in a routine inside a routine, a REAL8 of the module into a REAL8 local: its own
     * (R8N34), one of the routine round it (R8N35) */
    "R8N34",
    "R8N35",
    /* a REAL8 of the module into a REAL8 local of a routine (R8N37) */
    "R8N37",
    /* INPUT into a REAL8 local (R8N33: COPY SB DA ; AAA -172), into w(1) of the module (R8N36:
     * LDA (w) ; AAA 4), into a REAL8 WRITE parameter (R8N38: LDA ,B -172), into w(i) (R8N39:
     * LDA I i ; SHA 2 ; STA ,B t ; LDA (w) ; ADD ,B t) */
    "R8N33%%in=000012.625",
    "R8N36%%in=000012.625",
    "R8N38%%in=000012.625",
    "R8N39%%in=000012.625",
    /* INPUT into a REAL8 value parameter (R8N40: LDA ,B -172, as R8N38), into a(1) and a(i)
     * of a REAL8 ARRAY parameter (R8N41, R8N42) and m(1) and m(i) of one declared in the
     * routine (R8N43, R8N44): through the frame word; into p.x of a record of the module
     * (R8N45: LDA (p) ; AAA 1) */
    "R8N40%%in=000012.625",
    "R8N41%%in=000012.625",
    "R8N42%%in=000012.625",
    "R8N43%%in=000012.625",
    "R8N44%%in=000012.625",
    "R8N45%%in=000012.625",
    /* INPUT into w(j), j an INTEGER local (R8N46: LDA ,B j ; SHA 2 ; STA ,B t ; LDA (w) ;
     * ADD ,B t), into w(i + 1) (R8N47: LDA I i ; AAA 1 ; SHA 2 ...), into r.x of a record
     * local (R8N48: COPY SB DA ; AAA -172 ; AAA 1), into q.x of a record WRITE parameter
     * (R8N49: LDA ,B -172 ; AAA 1), into ar(i).x of an ARRAY of records of the module
     * (R8N4A: LDA I i ; MPY (5 ; STA ,B t ; LDA (ar) ; ADD ,B t ; AAA 1), into p.y at word 5
     * (R8N4B: LDA (p) ; AAA 5) */
    "R8N46%%in=000012.625",
    "R8N47%%in=000012.625",
    "R8N48%%in=000012.625",
    "R8N49%%in=000012.625",
    "R8N4A%%in=000012.625",
    "R8N4B%%in=000012.625",
    /* INPUT into w(n), n an INTEGER value parameter (R8N4C: as w(j)), ar(2).x (R8N4D: LDA (ar)
     * ; AAA 12 ; AAA 1), r.x at word 0 of a record local (R8N4E: COPY SB DA ; AAA -172), q.x
     * at word 0 of a record WRITE parameter (R8N4F: LDA ,B -172), p.x at word 0 of a record of
     * the module (R8N4I: LDA (p)), w(f(2)) (R8N4J: FREES moved round the call), w(l) with l an
     * INTEGER4 (R8N4K: LDD I l ; COPY SD DA ; SHA 2 ...), ar(j).x with j a local (R8N4L),
     * ar(i).x at word 0 (R8N4M); OUTPUT of the same and of q.x at word 1 (R8N4G: LDA ,B -172 ;
     * AAA 1) */
    "R8N4C%%in=000012.625",
    "R8N4D%%in=000012.625",
    "R8N4E%%in=000012.625",
    "R8N4F%%in=000012.625",
    "R8N4G",
    "R8N4I%%in=000012.625",
    "R8N4J%%in=000012.625",
    "R8N4K%%in=000012.625",
    "R8N4L%%in=000012.625",
    "R8N4M%%in=000012.625",
    /* INPUT into and OUTPUT of o.i.x, a REAL8 in a record inside a record of the module:
     * LDA (o) ; AAA 1 ; AAA 1, one AAA per record (R8N4H; ir.h rec_nested) */
    "R8N4H%%in=000012.625",
    /* INPUT into ar(2).x and ar(j).x at word 0, OUTPUT of ar(2).x and ar(1).x there (R8N4N);
     * OUTPUT of ar(i).x at word 1 (R8N4O); OUTPUT of ar(j).x, j a local, at word 1 (R8N4P)
     * and word 0 (R8N4Q) */
    "R8N4N%%in=000012.625|000013.500",
    "R8N4O%%in=000012.625",
    "R8N4P%%in=000012.625",
    "R8N4Q%%in=000013.500",
    /* a literal into q.x at word 1 and q.x into a REAL8 of the module behind it, X still
     * holding q (R8N4S); q.x into one as the first statement (R8N4T); X kept across a store
     * into q.k (R8N4V); the same at word 0, where X kept behind the literal is told apart
     * from a whole REAL8 WRITE parameter by ir.h rec_comp (R8N4R; R8N4U the first statement) */
    "R8N4S", "R8N4T", "R8N4V", "R8N4R", "R8N4U",
    /* a literal into p.x at word 0 of a record of the module as the first store, LDX (p)
     * (R8N4X); q.x into a REAL8 local, x at word 0 and 1 (R8N4Y); a REAL8 of the module into
     * q.x, x at word 0 and 1 (R8N4Z) */
    "R8N4X", "R8N4Y", "R8N4Z",
    /* a whole REAL8 WRITE parameter into a REAL8 of the module, LDA ,B x and the copy loop,
     * also behind a literal into it (R8N4W); q.x into a REAL8 local and a REAL8 of the
     * module into q.x behind a literal into q.x, X still holding q (R8N5A no LDX, R8N5B COPY
     * SX DA); a REAL8 local and a sum into q.x, x at word 0 and 1 (R8N5C) */
    "R8N4W", "R8N5A", "R8N5B", "R8N5C",
    /* 32-bit values (emit100_long.inc; docs/be-nd100/long-patterns.md): load, store,
     * constants, + - and the minus (LA, LF); relations (LB, LG); the library routines
     * 5IMU, 5IDV, 5IMOD, also with a divisor of 0 (LC, LH); between 16 and 32 bits (LD,
     * LJ); parameters, in-values, out-values, locals, WRITE parameters, elements of
     * INTEGER4 arrays, record components, pointers (LE, LK); what is known of the pair
     * A,D (LN); which operand goes where (LQ, LR); values that are never negative, the
     * dividend rule of the 16-bit division and MOD (LT, LU, N100J); the mixed probe
     * BE06 */
    "LA", "LB", "LC", "LD", "LE", "LF", "LG", "LH", "LJ", "LK", "LN", "LQ", "LR", "LT", "LU",
    "N100J", "BE06",
    /* multiplication by a power of two is a shift, by 1 nothing, division never
     * (emit100.c, binary; BUGS.md nd100 D21): with sign (SH1), never negative (SH2) */
    "SH1", "SH2",
    /* packing by bits (emit100_packed.inc; docs/be-nd100/data-patterns.md section 3). A
     * component of some bits of a RECORD PACKED: stored (PKM1), read (PKM2), one bit
     * stored and read (PKM3), as a condition (PKM4), through a pointer, in a record
     * parameter and in a record declared in a routine (PKM5); components of 8 bits and
     * at the top of a word, INTEGER1, BYTE, an enumeration (PKN5); the long jump on a
     * bit and TRUE twice (PKN6); a start value of a packed record (PKN2); a range of one
     * bit, the constant 0, bytes behind a pointer and a parameter (PKO1); what is known
     * of TRUE in A (PKO3). An element of a BOOLEAN ARRAY PACKED: stored (PKM6), read
     * (PKM7), the array as a parameter and its elements there (PKM8), start values and
     * a lowest index that is no multiple of 16 (PKN7), the orders of value and index
     * (PKO2) */
    "PKM1", "PKM2", "PKM3", "PKM4", "PKM5", "PKN5", "PKN6", "PKN2", "PKO1", "PKO3", "PKM6", "PKM7",
    "PKM8", "PKN7", "PKO2",
    /* rows of bits (docs/measurements/bit-rows-2026-12-10.md): a row inside a record of
     * the module (PKQ1, tests/oracle/be PKU10 for the ND-100), a row of two dimensions
     * with lowest indexes 0 (PKQ2, PKU25), BYTES "= other" over a row of as many bytes
     * (PKQ3, PKA01 without its negative bound). */
    "PKQ1", "PKQ2", "PKQ3",
    /* a relation of an INTEGER4 (PKQ4) and of a REAL (PKQ5) data-element and a constant
     * stored into an element of a row of bits (emit100_packed.inc, pk_plain) */
    "PKQ4", "PKQ5",
    /* a row in a record with lowest index 1, 5, 12 (PKQG) and 16 (PKQF: index 0 in the
     * word in front of the row), at the start of the record (PKQC), in an imported record
     * (PKQ8 with PKQ9) - src/planc/fe/lower.c packed_field_bit_elem, layout.inc
     * layout_packed_field, emit100_packed.inc pk_elem_of; BYTES "= other" over a row with
     * lowest index 2, 5, 16, as long as the row or shorter (PKQE; lower_equivalence) */
    "PKQG", "PKQF", "PKQC", "PKQ8+PKQ9", "PKQE",
    /* PKQG with "n > 3 =: v.i2(n + 1)": a list in front of the jump behind SAA 1, and that
     * jump puts no word on the next list (BUGS.md nd100 D54, closed) */
    "PKQB",
    /* BYTES "= other" over a packed record of the module as long as the record (PKQ6, PKQ7)
     * and BYTES with an unused byte in front over a row (PKQA wh(1:2); lower_equivalence);
     * a row in a record with lowest index above 31, AAX -1 (PKQH; layout_packed_field) */
    "PKQ6", "PKQ7", "PKQA", "PKQH",
    /* a row in a record with a negative lowest index (warning NEGATIVE BOUND ILLEGAL): its
     * own size rule, the word of index 0 with the lowest index rounded down (layout.inc
     * layout_packed_field, lower.c packed_field_bit_elem; BUGS.md A21) */
    "PKQI", "PKQJ", "PKQK", "PKQL", "PKQM", "PKQN", "PKQO", "PKQP", "PKQQ", "PKQT", "PKQU",
    "PKQV",
    /* BYTES "= other" longer than the row (PKQW, PKQZ), than a row of two dimensions (PKQY)
     * or than a packed record (PKQX): no place of its own, the bytes past the end are the
     * data-elements declared after it (lower_equivalence) */
    "PKQW", "PKQX", "PKQY", "PKQZ",
    /* an enumeration ARRAY PACKED laid out and reached as BYTES, BYTES "= other" over its
     * whole words, a start value (PKQR, PKQS; fe_int1_packed_bytes) */
    "PKQR", "PKQS",
    /* an INTEGER1 ARRAY PACKED laid out and reached as BYTES, an element read without its
     * sign, BYTES "= other" over its whole words (PKN3; BUGS.md A20, fe_int1_packed_bytes in
     * src/planc/fe/layout.inc); ranges (-1:2) and (-100:128) in a packed record, the sign bit
     * added (PKN8; BUGS.md A19, pack_width_integer) */
    "PKN3", "PKN8",
    /* BUGS.md A21, one probe per form PKP1 mixes: an 8-bit component on a byte of a record
     * of the stack element stored into, three words (PKR1; pk_field_store) */
    "PKR1",
    /* a bit as an operand of AND / OR as a value: a component (PKR2), elements (PKR3);
     * pk_andor */
    "PKR2", "PKR3",
    /* an element stored into an element, the index through X (PKR4; pk_elem_copy); a
     * relation stored into an element with a constant or a worked-out index (PKR5) */
    "PKR4", "PKR5",
    /* a row of bits declared in a routine, as any array there (PKR6; packed_local_bits
     * in src/planc/fe/packed.inc); PKP1, all these forms in one program */
    "PKR6", "PKP1",
    /* the list in front of the jump behind SAA 1 of a relation as a value ("n > 3 =: f"),
     * that jump 115 to 124 words past the oldest word of the list (BUGS.md nd100 D53;
     * emit100_data.inc, bool_value) */
    "VJ115", "VJ116", "VJ117", "VJ118", "VJ119", "VJ120", "VJ121", "VJ122", "VJ123", "VJ124",
    /* the jump behind SAA 1 standing behind such a list puts no word on the next list: no
     * list follows in 80 local stores (VK1), the next list stands 124 words past the first
     * word put on it (VK2 to VK5; BUGS.md nd100 D54; emit100_data.inc, bool_value) */
    "VK1", "VK2", "VK3", "VK4", "VK5",
    /* a store into an element, every order of value and index: each part is described
     * first, and what stands in A or X is saved with STA / STX when something else needs
     * the register (elem_store in emit100_data.inc; BUGS.md nd100 D13, D24) - BYTES
     * (EL3), word arrays (EL4); the data-element X holds is loaded with COPY SX DA */
    "EL3", "EL4",
    /* round seven. Two operands of which one is an array element: both are described
     * first (emit100_pair.inc; docs/be-nd100/pair-patterns.md; BUGS.md nd100 D24) -
     * relations (EL5), + - * / MOD (EL6, EL8), with parameters and locals (EL7), an
     * operand that needs X or A while the index of the other one stands there (EL9).
     * EL6 also holds the rule for a second address word on a list (pool_first, P2).
     * DB3: which of two written address words an instruction takes (pool_aim in
     * emit100_regs.inc; BUGS.md nd100 D11, closed) */
    "EL5", "EL6", "EL7", "EL8", "EL9", "DB3",
    /* BYTES whose lowest index is odd has an unused byte in front, with one and with two
     * dimensions (DA6, DA10; fe_bytes_pad in src/planc/fe/layout.inc, bytes_index0 in
     * emit100_data.inc; BUGS.md nd100 D13). The entry of an exported array of INTEGER4
     * and of such BYTES (MX1 + MX2; mod_entry_shift in emit100_mod.inc). A store into an
     * element with the value's index in X and the place's index worked out (ELB). A
     * parameter or local that X holds is loaded with COPY SX DA (ELC) */
    "DA6", "DA10", "MX1+MX2", "ELB", "ELC",
    /* round ten: arrays and BYTES declared in a routine or in the main program (D13;
     * emit100_arrays.inc, lower_local_array_100 in src/planc/fe/lower.c;
     * docs/be-nd100/data-patterns.md 2.6 and 2.15). LA2: BYTES of the main program as
     * arguments. LV1, LV2: INTEGER arrays and BYTES, in a routine and in the main program,
     * with the entry code and the count word; LV3: two dimensions, a lowest index that is
     * not 0, an odd lowest index; LV4: a FOR over them and a call; LVR: an in-value (it
     * waits at B - 174B); LV5: 101 words; LVA: a delta that does not fit AAA (ADD *); LVB:
     * INTEGER1, INTEGER2 and BOOLEAN. The ORDER of the arrays is a hash of the NAME: LV8 and
     * LV9 (the same names in two orders), LVC and LVD (26 names), LVE (names with one first
     * character), LVH, LVI and LVP (30, 30 and 64 names), LVJ to LVO (names that differ in
     * one character only: the second, third, fourth, fifth, sixth, and in length: only the
     * first and the third matter), LVQ (a delta of 0 leaves the AAA out), LVV (A is not
     * kept over a store through the pointer word). LBA, LBB, LBC: more than 255 words of
     * elements (255 and 256 words, a BYTES of 1024 words in a routine that calls itself,
     * BYTES of 255 and 256 words): the same code, the count word grows (AFR 1010B, 2461B) */
    "LBA", "LBB", "LBC",
    /* BUGS.md nd100 D33: a call inside a bigger operand of AND, OR, XOR, beside a constant
     * or a data-element - "(f(6) SHIFT -8) AND 377B" as the screen library writes it, with
     * an argument worked out, a store into an element, in a comparison, "+" in place of
     * SHIFT, OR with a data-element on the left, XOR (emit100_bits.inc, word_op) */
    "CB1", "CB2", "CB3", "CB4", "CB5", "CB6", "CB7", "CB8",
    /* BUGS.md nd100 D15: index 0 of a word array of the module as an address - ADDR(ia(0))
     * (CA1) and the MONITOR_CALL parameter tb(0) of SetBreak and SetEcho, as the screen
     * library's VTINBT writes them (CA2): the address word alone, no AAA 0 (emit100_rec.inc,
     * rec_addr_elem) */
    "CA1", "CA2%MON-CALL-1B-A00",
    "LA2", "LV1", "LV2", "LV3", "LV4", "LV5", "LV8", "LV9", "LVA", "LVB", "LVC", "LVD", "LVE",
    "LVF", "LVG", "LVH", "LVI", "LVJ", "LVK", "LVL", "LVM", "LVN", "LVO", "LVP", "LVQ", "LVR",
    "LVV",
    /* CASE as one jump through a table (emit100_case.inc; BUGS.md nd100 D41): a range
     * with a gap and an ELSE group, a local variable as the selector (CSA), a parameter
     * and lists and ranges of values (CSB), an enumeration (CSC), a data-element of the
     * module and the table behind the texts of two CASE statements (CSD), a range from 1
     * (CSE), and the size of the table by the type: (0:1) to (0:128) (CSF) */
    "CSA", "CSB", "CSC", "CSD", "CSE", "CSF",
    /* round ten, BUGS.md nd100 D38: a call whose word is 127 and 128 words away, with
     * statements that are two words each (DH56, DH57) and with comparisons with 0, which
     * the first count takes as two words and the written addresses as fewer (DI18, DI19:
     * the real object has one list more from the second on); named constants as an index,
     * a start value, a store and a monitor call operand (DK1, DK2); a 32-bit AND, OR with
     * a constant on the left (DK3) */
    "DH56", "DH57", "DI18", "DI19", "DK1", "DK2%MON-CALL-1B-A00", "DK3",
    /* round eight. ON ROUTINEERROR handlers (emit100_on.inc;
     * docs/be-nd100/handler-patterns.md; BUGS.md nd100 D27, closed): one and two in a
     * routine, in the main program, ERRCODE (HN1); which handler is in force where - a
     * call inside the first and inside a later handler, a handler declared in an IF
     * (HN2); what stands in a handler and under one - OUTPUT, 5MOVE, the 32-bit
     * operators, a loop of the main program (HN3); what is remembered over the jump
     * round a handler and at its entry, and which word of the stack element a handler
     * takes (HN4, HN8); a handler more than 128 words in front of its call (HN5).
     * The word operators AND, OR, XOR between 16-bit values (WO1, WO2;
     * emit100_bits.inc). A part of an array as an argument (SA1; emit100_part.inc). A
     * value stored into a whole BYTES, the loop and its words (FI1 to FI4;
     * emit100_fill.inc). Data-elements declared between the routines lie there (DP1;
     * emit_data in emit100.c). The word of 5LEAV behind a list in the middle (PQ1). A
     * kept over a load of T through X (RM1); X and A joined at the label in the middle
     * of a condition, a word of a descriptor as an operand (RM2) */
    "HN1", "HN2", "HN3", "HN4", "HN5", "HN8", "WO1", "WO2", "SA1", "FI1", "FI2", "FI3", "FI4",
    "DP1", "PQ1", "RM1", "RM2",
    /* MONITOR_CALL (emit100_mon.inc; BUGS.md nd100 D28, closed): a program that is
     * loaded with a library of its own in front of the runtime - the part of the name
     * behind "%" (module_of; tools/oracle/planc100-oracle.sh, "LIBRARIES OF ONE
     * PROGRAM"). MON-CALL-1B-A00 is the SINTRAN III Monitor Call Package, which holds
     * 5MON_P. A number and a name, constants, values, data-elements (MC1); BYTES,
     * 32-bit data-elements, locals, a parameter, an element, a handler in force (MC2) */
    "MC1%MON-CALL-1B-A00", "MC2%MON-CALL-1B-A00",
    /* round nine (BUGS.md nd100 D36, closed). The routine histOpen of the chat server alone:
     * the last list of a routine holds the word of a call that reaches it in the code as it
     * is written (PQ2). THE CHAT SERVER with its library module, loaded as its build file
     * CHATSV:MODE loads it (the libraries XMP-100-1-B02 and MON-CALL-1B-A00 in front of the
     * runtime) and NOT STARTED ("%norun": it waits for XMSG): object and program file are
     * the real ones, the program file the real CHATSV:PROG (md5 041d50be...) */
    "PQ2",
    /* round nine, found in the chat programs: a constant the source NAMES has one word of a
     * list for all its uses, a number a word of its own (CP2, CP1: named_word in emit100.c);
     * MININDEX / MAXINDEX of an array of the module between constants is worked out (FM1);
     * a call as the left operand against an element of a BYTES parameter (CE1: the right
     * operand is described before A is saved, emit100_pair.inc); two calls in one relation
     * and a relation as a value in an argument (CC1: the value of a call waits in its own
     * word, no second load of X behind the labels, no load of FREES behind the restore) */
    "CP1", "CP2", "FM1", "CE1", "CC1",
    /* AND, OR, XOR between 32-bit values, both as a value and inside a relation (LW1, LW2;
     * long_bitop in emit100_long.inc: the left side into L,T, the right side into A,D, RAND
     * / RORA / REXO); an empty text as an argument has the bounds 0 and -1 (ET1) */
    "LW1", "LW2", "ET1", "CHATSV+CHATLIB%XMP-100-1-B02,MON-CALL-1B-A00%norun",
    /* NOT, ABS, SHIFT and ** on 16 and 32 bits (emit100_shift.inc; BUGS.md nd100 D20;
     * docs/measurements/shift-abs-pow-2026-10-18.md): NOT, a constant count, ABS and **
     * (XA, XB), a count that is worked out (XE, XK), ** with the exponent as word 6 (XG,
     * XM), a never-negative range (XS), calls and routines (XT, XX), elements (XZ). The other
     * 153 probes of the families are in object_only: an image that is equal is the same
     * program */
    "XA1", "XA2", "XA3", "XA4", "XB1", "XB2", "XB3", "XB4", "XB5", "XB6", "XE1", "XE2", "XG1",
    "XG2", "XK1", "XK5", "XK6", "XM1", "XM2", "XM7", "XS1", "XS3", "XT1", "XT2", "XX1", "XX2",
    "XX5", "XZ1",
    /* AND, OR, XOR with an array element, a BYTES element or a call (emit100_bits.inc and the
     * pair functions of emit100_pair.inc; BUGS.md nd100 D33; WO3 and XO01 to XO72): the
     * element on the right described first, XOR through T, and the STT ,B that follows an
     * element in T used as an argument (pair_t_wait). The others of the family are in
     * object_only */
    "XO01", "XO02", "XO06", "XO09", "XO10", "XO14", "XO17", "XO22", "XO25", "XO46", "XO51",
    "XO55", "XO61", "XO62", "XO66",
    /* a value stored into a whole BYTES with a lowest index other than 0, a highest index
     * above 127, a constant that does not fit SAA, 0, a 32-bit value (emit100_fill.inc,
     * lower.c; BUGS.md nd100 D34; XB01 to XB24), the words the front end makes behind a
     * pair (XB21, XB30, XB33; D35), and a WRITE parameter that is an element or a record
     * component, also of 32 bits, with the word that is stored behind it when another
     * parameter follows (emit100_back.inc; D20; XW01 to XW18 and LS) */
    "XB01", "XB02", "XB05", "XB07", "XB08", "XB12", "XB21", "XB30", "XB33", "XW01", "XW02",
    "XW03", "XW04", "XW07", "XW14", "XW15", "XW18",
    /* a FOR with a 32-bit control variable (emit100_long.inc, long_loop_step and long_incr;
     * lower.c; BUGS.md nd100 D20; XF01 to XF29): constant bounds, a 32-bit or a 16-bit
     * data-element as limit, REVERSE, a local, the start value widened */
    "XF01", "XF02", "XF03", "XF04", "XF05", "XF07", "XF11", "XF14", "XF16", "XF19", "XF25", "XF26",
    /* the chat monitor program (CHATMON:MODE: the same two libraries) and the codec test
     * program (CHATTST:MODE: CHATLIB, no library; "%%norun" is no library and not started).
     * Their first differences were D37: a call as the left operand against an element of a
     * BYTES parameter, MAXINDEX between constants, the labels of a relation as a value,
     * and the value of a call that waits in its own word */
    "CHATMON%XMP-100-1-B02,MON-CALL-1B-A00%norun", "CHATTST+CHATLIB%%norun",
    /* the chat user interface main program and the key probe: the screen libraries of the
     * client (CHATCC:MODE) and the Monitor Call Package. CHATUI: an empty text as an
     * argument, AND on a 32-bit value, a named constant that T holds, the part of an array as
     * a second argument (BUGS.md nd100 D13, D20). KEYPROB: AND on a 32-bit value in a
     * relation */
    "CHATUI%INTRF1B,VTMR,VTMDATA,VTMARR,MON-CALL-1B-A00%norun",
    "KEYPROB%INTRF1B,VTMR,VTMDATA,VTMARR,MON-CALL-1B-A00%norun",
    /* round eleven (BUGS.md nd100 D42, closed): THE CHAT CLIENT with its arrival half and
     * its library module, loaded as its build file CHATCC:MODE loads them (the XMSG library,
     * the screen libraries and the Monitor Call Package in front of the runtime) and not
     * started: all three objects are the real ones and the program file is the real
     * CHAT:PROG (md5 5819a6d0..., 108544 bytes) */
    "CHAT+CHATARR+CHATLIB%XMP-100-1-B02,INTRF1B,VTMR,VTMDATA,VTMARR,MON-CALL-1B-A00%norun",
    /* a part of a BYTES with a variable index as the text of OUTPUT, the chat client's
     * putNum (LA1; BUGS.md nd100 D40, closed; emit100.c, IRS_OUTPUT_TEXT) */
    "LA1",
    /* BUGS.md nd100 D39, closed: what A holds over a store through X into an element of an
     * array of the routine, and at the step and behind the end of a FOR - the control
     * variable of any FOR of the module is never forgotten there (emit100_regs.inc,
     * ctl_var; DQ1 to DQ14 are the probes that settled it; LVT, LVV the loop of the first
     * report; LVU the same with module arrays and an element added last behind a call:
     * emit100_pair.inc, pair_wanted) */
    "DQ1", "DQ2", "DQ3", "DQ4", "DQ5", "DQ6", "DQ7", "DQ8", "DQ9", "DQ10", "DQ11", "DQ12", "DQ13",
    "DQ14", "LVT", "LVU", "LVV",
    /* THE INLINE ASSEMBLER (BUGS.md A1, docs/measurements/inline-asm100-2026-10-18.md): a
     * "$*" line of MAC instructions. IA, IB, IC, ID, IE, IN, IO, IU, IY and JB are programs
     * that print what the line does: the operand forms of the memory reference instructions
     * (a module data-element through the word of the list, a local and a parameter through
     * the frame, a number, ",X", "I", "*"), the numbers (octal, 16 bits), several
     * instructions on a line, case and blanks, a comment, and what the compiler remembers
     * over a line (IC, IU: A, T, X and the STZ memory are forgotten) */
    // clang-format off
    "IA01", "IA02", "IA03", "IA04", "IA05", "IA06", "IA07", "IA08", "IA10", "IA11", "IA13", "IA15",
    "IA16", "IA19", "IA23", "IA24", "IA25", "IA26", "IA27", "IA28", "IA30", "IB02", "IB07", "IC01",
    "IC02", "IC03", "IC04", "IC05", "IC06", "IC07", "IC09", "IC10", "IC11", "ID05", "ID06", "IE01",
    "IE02", "IE03", "IE04", "IE05", "IE06", "IE15", "IE16", "IE17", "IN01", "IN02", "IN05", "IN06",
    "IN08", "IN10", "IN11", "IN15", "IN16", "IN17", "IN27", "IN31", "IN33", "IN35", "IO08", "IO10",
    "IO11", "IO12", "IO13", "IO14", "IO15", "IO16", "IO17", "IO18", "IO19", "IO20", "IO21", "IO22",
    "IO23", "IO26", "IO28", "IO29", "IO30", "IO31", "IO37", "IO41", "IO42", "IO43", "IO44", "IO45",
    "IO46", "IO47", "IO48", "IO51", "IO52", "IU01", "IU02", "IU03", "IU04", "IU05", "IU06", "IU07",
    "IU08", "IY01", "IY02", "IY03", "IY04", "IY05", "IY06", "IY07", "JB03", "JB05", "JB07",
    /* NOT as a parameter: the one that is not followed by a comma (XN01, XN02, XN13, XN14, XN16,
     * XN20 with brackets), and the other words of the same row (XN08, XN09, XN39, XN41) */
    "XN01", "XN02", "XN08", "XN09", "XN13", "XN14", "XN16", "XN20", "XN39", "XN41",
    /* E18 (docs/measurements/d20-rest-nd100-2026-10-19.md): ** of an array element whose index
     * is worked out (XXA3, XQ01 to XQ26), a FOR with a 32-bit variable and a limit that is
     * worked out or an element, or REVERSE down to a 16-bit data-element (XF20, XG01 to XG14),
     * a value stored into a BYTES declared in a routine or in the main program, and OUTPUT of
     * one (XB04, XB40 to XB56), and ++ and -- as a statement and as a value (XI01 to XI22) */
    "XXA3", "XF20", "XB04", "XQ01", "XQ02", "XQ03", "XQ04", "XQ05", "XQ06", "XQ07", "XQ08", "XQ09",
    "XQ10", "XQ11", "XQ12", "XQ13", "XQ14", "XQ15", "XQ16", "XQ17", "XQ18", "XQ19", "XQ20", "XQ21",
    "XQ22", "XQ23", "XQ24", "XQ25", "XQ26", "XG01", "XG02", "XG03", "XG04", "XG05", "XG06", "XG07",
    "XG08", "XG09", "XG10", "XG11", "XG12", "XG13", "XG14", "XB40", "XB41", "XB42", "XB43", "XB44",
    "XB45", "XB46", "XB47", "XB48", "XB49", "XB50", "XB51", "XB52", "XB53", "XB54", "XB55", "XB56",
    "XI01", "XI02", "XI03", "XI04", "XI05", "XI06", "XI08", "XI15", "XI16", "XI21", "XI22",
    /* 2026-12-23: a store or ++ beside a simple operand (XI09, XI23, SX01 to SX04), ++ and --
     * of a word element (XI12, XI17, XI19, SX05), OUTPUT of a BOOLEAN with a call or a bit of
     * a packed array in it and XOR of BOOLEANs (PKN1, SX06), ++ of a 32-bit element (XI11),
     * one- and two-word sets: AND, OR, XOR, NOT, constants, relations, FOR over a set (SX07 to
     * SX09) */
    "XI09", "XI11", "XI12", "XI17", "XI19", "XI23", "SX01", "SX02", "SX03", "SX04", "SX05", "SX06",
    "SX07", "SX08", "SX09",
    "PKN1",
    /* E12 (docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md): a component of an
     * imported record, ADDR of an imported record and data-element (MR1 with MR2, D17); a text
     * or BYTES moved into and out of a BYTES parameter, a whole INTEGER array into another,
     * also as a parameter (TM2, TM3, TM11 to TM19; D19) */
    "MR1+MR2", "TM2", "TM3", "TM11", "TM12", "TM13", "TM14", "TM15", "TM16", "TM17", "TM18",
    "TM19",
    /* E13 (docs/measurements/e12-front-end-refusals-nd100-2026-10-19.md section 4): loops whose
     * body stores a pair or a word through X beside the control variable, and T behind the end
     * of a loop (D38 edge (d)) */
    "EQ01", "EQ02", "EQ03", "EQ04", "EQ05", "EQ06", "EQ07", "EQ08", "EQ09", "EQ10", "EQ11", "EQ12",
    /* equivalences of the module (src/planc/fe/lower.c lower_equivalence): one number over another
     * of another type or size, read and written with the equivalence's own type, also past
     * its end (EQR1 to EQR3), an array of three dimensions read through an array of one
     * (DA3D). PLANC-100 F keeps one address word per NAME, so each equivalence has its own
     * (ir.h, ir_expr.equiv; BUGS.md P5 item 4) */
    "EQR1", "EQR2", "EQR3", "DA3D",
    /* a call of an ON handler back: short while it is in reach when the words taken away are
     * gone (BKR0 to BKR2), through a word put on the list at the first call (BKR3); BUGS.md
     * D52, the chat client of ndchat 1f7d9ff */
    "BKR0", "BKR1", "BKR2", "BKR3",
    /* "name MOD n" in a record (layout_record in src/planc/fe/layout.inc; BUGS.md B12, QF04):
     * the sizes of records with MOD (RMD1, RMD2, RMD4) and values stored into and read
     * from components with MOD (RMD3); a record that ends with BYTES of an odd length ends
     * on a whole word (RMD6) */
    "RMD1", "RMD2", "RMD3", "RMD4", "RMD6",
    /* more than one module in ONE source file (the tutorial programs of chapter 14, copied
     * into tests/oracle100; BUGS.md B44): one BRF file with a unit per module, compared unit by
     * unit (same_units). Two modules each: data and routines exported from the first and used
     * by the second (T1401), routines only (T1405, T1407), a routine called with one parameter
     * short and an INTEGER read as INTEGER1 through IMPORT (T1406) */
    "T1401", "T1405", "T1406", "T1407",
    /* a whole record stored into or out of an element of an array of records whose index is
     * worked out, records of one to four words, an imported record as the source (SW01,
     * T1402; BUGS.md nd100 D15) */
    "SW01", "T1402",
    /* NEW ... IN an array and DISPOSE, the library routines 5NEW and 5DISPOS (tutorial programs
     * of chapter 12, copied into tests/oracle100) */
    "T1202", "T1207", "SW04", "SW05",
    /* ":=:" as a statement and as a value, data-elements and word elements (BE10, SW02) */
    "BE10", "SW02",
    /* pointers to an INTEGER array and to BYTES: ADDR, NIL, elements read and stored through
     * IND with a constant and a data-element as the index (SW03, DBP1; BUGS.md nd100 D55) */
    "SW03", "DBP1",
    /* NEW without IN, the room from the stack (5DEMAND): records of 2, 6, 4 and 10 bytes, in a
     * routine and in the main program (SW07 to SW10, tutorial T1210; BUGS.md nd100 D55) */
    "SW07", "SW08", "SW09", "SW10", "T1210",
    /* ":=:" of a value that is worked out into a word element (SW06; BUGS.md nd100 D55) */
    "SW06",
    /* the value of a call through a routine pointer (BUGS.md nd100 D44): stored, or the
     * left operand of a store, F's wrong code copied (the argument in place of the call,
     * the call behind the store with A as its argument; real-compiler-faults.md 1.21):
     * NP2, NP4, NP5, NP7, NQ8, NV01, NV02, NV08; as an argument of a call or of OUTPUT,
     * the ordinary call: NP6, NV04, NV05, T1204 */
    "NP2", "NP4", "NP5", "NP7", "NQ8", "NV01", "NV02", "NV08", "NP6", "NV04", "NV05", "T1204",
    /* ++ and -- of an element of a 32-bit array as a statement, a constant or a data-element
     * index (XI18, XI20; long_incr_elem_statement); "IF ++ i > 3" (XI07); "a :=: b :=: c =:
     * a", the inner change waiting in a word of the stack element (tutorial T0302;
     * change_data) */
    "XI18", "XI20", "XI07", "T0302",
    /* "++ i" / "-- i" as the index of a word element: LDX I i ; AAX 1 ; STX I i (index_to_x;
     * XI10, XP01, XP02, XP04, XP05); two 32-bit ++ / -- as the operands of + or -, the left
     * one waiting in the stack element (long_incr_left; XI13, XP11 to XP14); a call through
     * a routine pointer with two parameters stored, the ordinary call (ptr_two; NV07, NV09
     * to NV11) */
    "XI10", "XP01", "XP02", "XP04", "XP05", "XI13", "XP11", "XP12", "XP13", "XP14",
    "NV07", "NV09", "NV10", "NV11",
    /* linked lists with a pointer of one word: FOR over a list (lower.c for_linked_list;
     * LP01, LP02, LP06), INSERT in line, APPEND and REMOVE through 5APPD and 5REMV
     * (emit100.c list_statement; LP03 to LP05; tutorials T1203, T1208, T1213) */
    "LP01", "LP02", "LP03", "LP04", "LP05", "LP06", "T1203", "T1208", "T1213",
    /* a pointer that X holds as the value of a store statement: COPY SX DA (emit100.c
     * statement_eval; QL01 to QL08, QL07 the other pointer; tutorial T1209) */
    "QL01", "QL02", "QL03", "QL04", "QL05", "QL06", "QL07", "QL08", "T1209",
    /* "++ i" / "-- i" as the index of a 32-bit element (emit100_long.inc; XP03, XP07, XP08,
     * XP16, a store into it XP09, XP17, XP18) and two word elements with such indexes as
     * the operands of + or - (emit100_data.inc incr_index_pair; XP06, XP10, XP15) */
    "XP03", "XP07", "XP08", "XP16", "XP09", "XP17", "XP18", "XP06", "XP10", "XP15",
    /* a record component starts on a word (layout.inc); start values of records with BYTES
     * (lowest index 0 or 1) and records inside (lower.c init_nested; SVC, RLY1, RLY3, RLY6,
     * RLY9 and RLY10 differ: BUGS.md D57) */
    "SVC", "RLY1", "RLY3", "RLY6",
    /* a component of a record inside a record of the module: LDX * ; AAX i (emit100_rec.inc
     * RC_NESTED; BUGS.md D57; RLY9, RLY10, RLZ1, RLZ3); a part of BYTES with both bounds
     * worked out as an argument: the lowest index waits in front of the three words
     * (emit100_part.inc; PB01 to PB04, PB06; PB05 the constant highest index) */
    "RLY9", "RLY10", "RLZ1", "RLZ3", "PB01", "PB02", "PB03", "PB04", "PB05", "PB06",
    /* 2026-12-24 third round: a REAL literal worked out step by step in the four-word form,
     * the ends of the range included (realnum100.c lit_wide; BUGS.md D45: RK03, RK04, RK06 to
     * RK09 start values, RW01 to RW07, RM11, RM44 OUTPUT of a literal, RM42 folds); OUTPUT of a
     * BYTES (1:n) component of a record of the module (emit100.c; RLY2, RLY4, RLY5, RLY7, RLY8,
     * RLY11) */
    "RK03", "RK04", "RK06", "RK07", "RK08", "RK09", "RW01", "RW02", "RW03", "RW04", "RW05",
    "RW06", "RW07", "RM11", "RM42", "RM44", "RLY2", "RLY4", "RLY5", "RLY7", "RLY8", "RLY11",
    // clang-format on
    /* the room cache test: its source imports the cache of CHAT, so the real BRF-LINKER
     * loads it with CHAT, CHATARR and CHATLIB and the same libraries (no build file of
     * the NDInsight repository does it: the order is the one of CHATCC:MODE with the test
     * program in front). tests/nd100-golden/CHATCTST.PROG is what the real linker made
     * from the real objects (114688 bytes), not a file of the chat authors */
    ("CHATCTST+CHAT+CHATARR+CHATLIB%XMP-100-1-B02,INTRF1B,VTMR,VTMDATA,VTMARR,MON-CALL-1B-A00"
    "%norun")};
/* THE DESIGNED PROBES of docs/be-nd100/byte-rules.md: each one settles a rule of the
 * register memory (RG) or of the lists of address words (PL, PS, PJ, PT, PZ, PD, PF, PX),
 * and is the regression test for it. They are compared at OBJECT level here (step 2 of
 * the head comment, which is exact) and are loaded, run and compared at program-file
 * level too when E2E100_LOAD_ALL is set in the environment: 38 more probes are 76 more
 * loads, some minutes in one boot. */
static const char *const must_object[] = {
    "RG01", "RG02", "RG03", "RG04", "RG05", "RG06", "RG07", "RG08", "RG10", "PL01", "PS116",
    "PS117", "PS118", "PS119", "PS120", "PS121", "PS123", "PJ120", "PJ121", "PJ122", "PJ123",
    "PD01", "PF01", "PX1", "PT1", "PT2", "PT3", "PT4", "PT5", "PT6", "PT7", "PT8", "PT9", "PZ1",
    "PZ2", "PZ3", "PZ4",
    /* round two (byte-rules.md 1.9 - 1.13, 2.7): words of the frame in A and T (RL), X
     * and FREES (RX), the STZ memory (RZ), the register forms and "v + v" (RC, RG09), a
     * list in the middle of a routine behind RETURN and IF (PR), the list that held only
     * the word of a short jump and the jump of exactly 127 words (PE, PT10) */
    "RG09", "RL01", "RL02", "RL03", "RL04", "RL05", "RL06", "RX01", "RX02", "RC01", "RC02", "RZ01",
    "PR1", "PR2", "PR3", "PR4", "PR5", "PE1", "PE2", "PT10",
    /* round five (docs/be-nd100/long-patterns.md 12; emit100_regs.inc P5): the list in front of a
     * relation between 32-bit values - its first skip 117 to 123 words past the oldest
     * word of the list, for < (QA), = (QB), >< (QC), < 0 (QD), = 0 (QE), >< 0 (QF) and
     * >= (QG); a list whose oldest word is a constant pair or has one behind it, against
     * a single constant in the same places (QP1 - QP4) */
    "QA117", "QA118", "QA119", "QA120", "QA121", "QA122", "QB117", "QB118", "QB119", "QB120",
    "QB121", "QB122", "QB123", "QC118", "QC119", "QC120", "QC121", "QC122", "QD117", "QD118",
    "QD119", "QD120", "QD121", "QD122", "QD123", "QE118", "QE119", "QE120", "QE121", "QE122",
    "QE123", "QF117", "QF118", "QF120", "QF121", "QF122", "QF123", "QG118", "QG119", "QP1", "QP2",
    "QP3", "QP4",
    /* BUGS.md B12: the PLANC-500 probes dcl/QD47, dcl/QD69, exp/QE02, exp/QE58, exp/QE59 run on
     * PLANC-100 F (2026-12-11): CONVERT in a CONSTANT is not cut (QD47 2, QD69 301 70001);
     * a BYTE and an INTEGER1 are a whole word here, so nothing is cut (QE02 300 300) */
    "QD47", "QD69", "QE02", "QE58", "QE59",
    /* round six. Arithmetic between constants is worked out by the compiler, in 32 bits
     * (BUGS.md nd100 D22; src/planc/fe/fold100.inc; docs/be-nd100/const-patterns.md; the
     * probes are made by tools/oracle/genkg100.py): + - * / MOD (KG1), a divisor of 0
     * (KG2, KG3, KGA), ** (KG4, KG5, KGE), SHIFT (KG6, KG7, KGB, KGC), the word operators,
     * the minus, ABS, CONSTANT names, a condition between constants (KG8, KGI), a part
     * between constants beside a data-element, as an index, a bound and an argument
     * (KG9), divisions at the edges of 16 and 32 bits (KGD, KGH). KGF (a divisor of
     * -2147483648) is on no list: the real compiler never finishes on it.
     * The highest index of an array argument has one word of a list per array (PW1), also
     * behind a list (PW2): bound_word in emit100.c, BUGS.md nd100 D24 */
    "KG1", "KG2", "KG3", "KG4", "KG5", "KG6", "KG7", "KG8", "KG9", "KGA", "KGB", "KGC", "KGD",
    "KGE", "KGH", "KGI", "KGJ", "PW1", "PW2",
    /* round twelve, the edges of the rules of round eleven (BUGS.md nd100 D43;
     * docs/be-nd100/byte-rules.md section 7; tools/oracle/probes100/genp13.py makes every
     * probe, and each family there is a scan of one number, of which the edge and one value
     * either side stand here; all the others of the scan matched too, see the document).
     * EA, EB: a jump forward to a word written in an earlier list, 127 and 128 words (EB:
     * with comparisons with 0 between) and the word that jump still puts on the list;
     * EK, EO: the word of a call of a handler more than 128 words back, 127 and 128;
     * EC: the control variable of a FOR (STA ,X 6, STZ through X, the step, X behind the
     * loop, an IMPORTed one: EC6 with its second module EC7); ED: "element OP call" with
     * every operator; EE: OUTPUT of a part with two bounds; EF: a relation with the right
     * side in A and an element on the left (rel_left_elem); EN: D2, a routine behind the
     * main program, data-elements declared behind it, values of two words */
    "EA08", "EA09", "EA10", "EB06", "EB07", "EK27", "EK28", "EK90", "EK91", "EO1", "EO2", "EO3",
    "EO4", "EC1", "EC2", "EC3", "EC4", "EC5", "EC6+EC7", "ED1", "ED2", "ED3", "ED4", "ED5", "ED6",
    "ED7", "ED8", "ED9", "EDA", "EE1", "EE2", "EE3", "EE4", "EE5", "EF1", "EF2", "EF3", "EF4",
    "EF5", "EF6", "EF7", "EN1", "EN4", "EN5", "EN6", "EN7",
    /* D30: the constant 0 beside a value of two bytes (INTEGER2): words on the ND-100 */
    "NW30",
    /* D41: CASE on an enumeration with a group for every value and no ELSE, of a data-element
     * of the module (ES1) and of a parameter (ES2); D38: a call as the left operand with
     * other operators and with a word or BYTES element on the right (EG1, EG4, EG6, EG8) */
    "ES1", "ES2", "EG1", "EG4", "EG6", "EG8",
    /* D4: an INTEGER4 variable as an INTEGER WRITE parameter (TY09), and the INTEGER2 and
     * INTEGER1 ones beside it (TY07, TY08): no message, the word is copied back widened */
    "TY07", "TY08", "TY09",
    /* round thirteen (tools/oracle/probes100/genp14.py, BUGS.md nd100 D2, D16): a routine
     * inside a routine - its heading, two parameters, a WRITE parameter, a local of its own,
     * the parameter and a local of the routine round it, two inner routines, two calls in
     * one expression, inside the main program, an in-value, a RETURN in the middle, as an
     * argument of an ordinary routine, a call and an OUTPUT inside it, values that wait
     * inside it and outside it, one and two of them, a BOOLEAN value (NA1 to NAP,
     * docs/be-nd100/routine-patterns.md section 7); calls through a routine pointer, with
     * and without parameters (NP1, NP3, NP8); INISTACK in a routine, with parameters and an
     * in-value (NI1 to NI4); IND(p).component and a component of what a pointer component
     * points at (DP2 to DP8, BUGS.md nd100 D16) */
    "NA1", "NA2", "NA3", "NA4", "NA5", "NA6", "NA7", "NA8", "NA9", "NAA", "NAB", "NAC", "NAD",
    "NAE", "NAG", "NAM", "NAN", "NAO", "NAP", "NP1", "NP3", "NP8", "NI1", "NI2", "NI3", "NI4",
    "DP2", "DP3", "DP4", "DP5", "DP6", "DP7", "DP8",
    /* the layout row of src/planc/fe/layout.inc: the size of sets (LY1, LY5), pointers to arrays
     * (LY2), REAL arrays and record components (LY3, LY4), a record ARRAY PACKED (LY4); the
     * programs only declare them, and a marker word in front and behind each puts the size
     * into the object */
    "LY1", "LY2", "LY3", "LY4", "LY5",
    /* ON ASSERTFALSE and ASSERT (AS1, AS2), RETURN and ERRETURN in a handler (HR1 to HR3), BYTES
     * with a negative lowest index - odd and even, with an even bound and two of them in one
     * program; the compiler's warning NEGATIVE BOUND ILLEGAL is in tests/oracle100-fe (NB1 to
     * NB3, NB6; BUGS.md nd100 D13, D31) */
    "AS1", "AS2", "HR1", "HR2", "HR3", "NB1", "NB2", "NB6", "NB4", "NB5",
    /* ON OVERFLOW: the test behind each operator (OV0 to OVG, OVD; D31) and the forms round
     * it - an array element as an operand, a register memory across the test, INTEGER4, a
     * FOR, a handler out of reach of JPL, both kinds of handler in one routine, longer
     * expressions, conditions, a later handler with the test in its body (OVH to OVQ) */
    "OV0", "OV1", "OV2", "OV3", "OV4", "OV5", "OV6", "OV7", "OV8", "OV9", "OVA", "OVB", "OVC",
    "OVD", "OVE", "OVF", "OVG", "OVH", "OVI", "OVJ", "OVK", "OVL", "OVM", "OVN", "OVO", "OVQ",
    /* arrays of 32-bit elements declared in a routine and in the main program (LX1, LX2, LX6
     * to LX9: one and two dimensions, a lowest index that is not 0, next to INTEGER and BYTES
     * arrays, handed on as an argument), two dimensions at the module level (LXA), and the
     * local records that were already right (LX4, LXD, and LXE at the module) (E7, D13) */
    "LX1", "LX2", "LX4", "LX6", "LX7", "LX8", "LX9", "LXA", "LXD", "LXE",
    /* arrays of records declared in a routine and in the main program (E7): the frame word
     * holds the address for index 0, the elements are reached as those of the module
     * (LDX ,B ptr in place of LDX *): LX3, LXR1 in a routine, LX5 and LX5M with a 32-bit
     * component and a constant index; a 32-bit component of a local record is the STD only
     * (LXC); ADDR of an element with a constant index, LDA ,B ptr ; AAA words (LRA1) */
    "LX3", "LX5", "LX5M", "LXR1", "LXC", "LRA1",
    /* a whole element of an array of records in a routine copied: SAX ; LDD I ,B ,X (LRA2) */
    "LRA2",
    /* arrays of records with two dimensions in a routine and of the module, constant and
     * worked-out indexes, one list word for the length of a row per array (LRA3, LRA5, LRA7);
     * an array of records as a parameter, constant and worked-out indexes (LRA4, LRA6);
     * two routines with an array of one name and one row length, each with its own list
     * word, and a component minus a component (LRA8) */
    "LRA3", "LRA4", "LRA5", "LRA6", "LRA7", "LRA8",
    /* the pair that held the left operand of a 32-bit *, / or MOD stays taken to the end of the
     * statement, so the product and the index of the target element go to the next words (LX2P,
     * LX2M and QS01 to QS32; BUGS.md nd100 D13c, docs/measurements/product-slot-nd100-2026-10-21.md)
     */
    "LX2P", "LX2M",
    "QS01", "QS02", "QS03", "QS04", "QS08", "QS09", "QS13", "QS15", "QS17", "QS18", "QS19", "QS20",
    "QS11", "QS12", "QS22", "QS23", "QS24", "QS25", "QS26", "QS27", "QS28", "QS29", "QS30", "QS31",
    "QS32",
    /* the same rule in an IF condition, an OUTPUT number and a call argument, and a 32-bit product
     * stored into an INTEGER or INTEGER2 element (QS11, QS12, QS29 above; QS40 to QS50) */
    "QS40", "QS41", "QS42", "QS43", "QS44", "QS45", "QS46", "QS47", "QS48", "QS49", "QS50",
    /* STANDARD routines (tools/oracle/probes100/genp15.py, BUGS.md nd100 D2, E9): every
     * argument is an address - constants and values in a word of the frame, locals,
     * parameters passed on, elements of a global array with a constant index and with a
     * worked-out one, record components, INTEGER4 and INTEGER2, whole arrays, a whole record,
     * a call in an argument - and the callee reads and writes through it
     * (docs/be-nd100/routine-patterns.md section 13) */
    "NS1", "NS2", "NS3", "NS4", "NS5", "NS6", "NS7", "NS8", "NS9", "NSA", "NSB", "NSC", "NSD",
    "NSE", "NSF", "NSG", "NSH", "NSI", "NSJ", "NSK", "NSL", "NSM", "NSN", "NSO", "NSQ", "NSR",
    "NSS", "NST", "NSU", "NSW", "NSX", "NSY", "NSZ",
    /* D41, E11: a CASE whose selector is worked out - a record component, an array element,
     * the value of a call, a value behind a pointer, a range and an enumeration, the word
     * that is never given back, a CASE in a loop and inside a CASE (CW1 to CW5, CW8, CW9,
     * CWA to CWD; docs/be-nd100/case-patterns.md section 4) */
    "CW1", "CW2", "CW3", "CW4", "CW5", "CW8", "CW9", "CWA", "CWB", "CWC", "CWD",
    /* E11: a CASE whose selector is an INTEGER or an INTEGER expression - the real compiler warns
     * OUT OF RANGE, writes the object and runs it when it is linked from the BRF: a compare of
     * the selector with 255 and a table of 256 words (CW6, CW7, CX1 to CX9, CY1 to CYM, CYN,
     * CYP to CYS, CZ1 to CZM; docs/be-nd100/case-patterns.md section 5) */
    "CW6", "CW7", "CX1", "CX2", "CX4", "CX5", "CX6", "CX8", "CX9", "CY1", "CY2", "CY3", "CY4",
    "CY5", "CY6", "CY7", "CY8", "CY9", "CYA", "CYB", "CYC", "CYD", "CYF", "CYG", "CYH", "CYK",
    "CYL", "CYM", "CYN", "CYP", "CYQ", "CYR", "CYS", "CZ1", "CZ2", "CZ3", "CZ4", "CZ5", "CZ6",
    "CZ7", "CZ8", "CZ9", "CZA", "CZB", "CZC", "CZD", "CZE", "CZF", "CZG", "CZH", "CZI", "CZL",
    "CZM",
    /* E11: a CASE on a constant - X is loaded with the value, a value outside 0 to 255 is a
     * JMP to the ELSE group in front of the same code (CU1 to CUF, CV1 to CV8, CX7, CYT) */
    "ES3", "CU1", "CU2", "CU3", "CU4", "CU5", "CU6", "CU7", "CU8", "CU9", "CUA", "CUB", "CUC",
    "CUD", "CUE", "CUF", "CV1", "CV2", "CV3", "CV4", "CV5", "CV6", "CV7", "CV8", "CX7", "CYT",
    /* E10: a call through a routine pointer that is a local or a parameter (NQ1 to NQ7), and
     * the routine inside a routine with an array, a BYTES, an INTEGER4 parameter and value and
     * a call of the outer routine (NR1 to NR3, NR5 to NR9; docs/measurements/
     * pointer-calls-nd100-2026-10-19.md). NQ8 and NQA are wrong code of the real compiler
     * (D44, real-compiler-faults.md 1.21, 1.28): NQ8 is copied since 2026-12-23 (on the
     * must list above), NQA is refused, on no list. NR4: a routine inside a
     * routine inside a routine, the innermost code first. */
    "NQ1", "NQ2", "NQ3", "NQ4", "NQ5", "NQ6", "NQ7", "NR1", "NR2", "NR3", "NR4", "NR5", "NR6", "NR7",
    "NR8", "NR9",
    /* E10 rest (BUGS.md nd100 D2): a routine inside a routine with a 32-bit in-value (EZ1),
     * a 32-bit WRITE parameter (EZ2), a text as its parameter (EZ3), ERRETURN in it (EZ4) */
    "EZ1", "EZ2", "EZ3", "EZ4",
    /* and in the routine round it: a handler (EZ6), a local array (EZ8), the value of a store
     * into BYTES (EZ9), a FOR over a list calling the inner routine in its body (EZ7) */
    "EZ6", "EZ8", "EZ9", "EZ7",
    /* FOR over a list of values: the body a local subroutine called with JPL for each value,
     * its return word the first free word (EZA one FOR, EZB two, EZC behind an inner
     * routine's words) */
    "EZA", "EZB", "EZC",
    /* in the main program (EZD), an INTEGER of the module as control variable (EZE), an
     * INTEGER of the module and a local plus a constant as items (EZF), one FOR over a list
     * inside the body of another (EZH) */
    "EZD", "EZE", "EZF", "EZH",
    /* a range in the list: its own loop round the JPL to the body (EZG a constant to a
     * parameter, last; EZI two constants first, a value behind; EZJ an INTEGER of the module
     * as control variable, two ranges; EZK a local to a parameter, empty, behind a value) */
    "EZG", "EZI", "EZJ", "EZK",
    /* a value that waits in a word of the stack element inside the body of a FOR over a list:
     * the first free word behind the body's return word (EZL main program, a range to n-1;
     * EZM a routine, (i + 3) - (y - 4); EZN a range to n - i and a difference) */
    "EZL", "EZM", "EZN",
    /* a range in the list whose low end is an INTEGER of the module and whose high end is
     * worked out into a word of the frame (EZO m:n+1 in a routine, EZP 2:m-1 in main) */
    "EZO", "EZP",
    /* a range whose high end is an INTEGER of the module (EZQ main, EZT routine: LDT I m) or
     * the sum of two of them (EZU); items an INTEGER of the module plus a constant, a
     * parameter minus one (EZR) and a parameter times a constant (EZS) */
    "EZQ", "EZR", "EZS", "EZT", "EZU",
    /* items two INTEGERs of the module multiplied and subtracted (EYE); the control variable
     * as an item of its own list, no store written for it: a parameter (EYD), a local (EYF),
     * an INTEGER of the module (EYG) */
    "EYD", "EYE", "EYF", "EYG",
    /* a range whose high end is a call with no parameters (EYB 1:f: JPL I f, then the end
     * into a word of the frame and T) */
    "EYB",
    /* the EXITWHILE group in front of the EXITFOR group in a FOR over a list (EYA: the jump
     * behind the last value straight to the EXITFOR group); a FOR over a list in a routine
     * inside a routine (EYC: its body word -167 behind the inner return word -170) */
    "EYA", "EYC",
    /* a routine inside a routine whose routine round it has a FOR limit (EYI -166) or a
     * CASE selector (EYJ -167) worked out into the first free word behind the inner words */
    "EYI", "EYJ",
    /* ERRETURN two levels deep: the innermost JMP I ,B -167 back to the middle routine's JMP
     * I ,B -171 behind its call, then the outer JPL I (5ERET (EYK) */
    "EYK",
    /* ON ... ENDON in the body of a FOR over a list, its word -167 behind the body word -170,
     * in force behind the ENDFOR too (EYH, EYL) */
    "EYH", "EYL",
    /* a 32-bit READ WRITE parameter of a routine inside a routine, the argument a data-element
     * (EYM of the module, EYN a local round it: LDD ; STD ,B -170 in front, back behind); a
     * 32-bit WRITE one whose argument is an element with a constant index (EYO: LDD ,B -170 ;
     * SAX 4 ; STD ,X I la) */
    "EYM", "EYN", "EYO",
    /* a range whose high end is a product (EXA m*k, EXB n*2) or a call with a constant or a
     * parameter as argument (EXC f(2), EXD f(n)); RETURN in the body of a FOR over a list in
     * a routine inside a routine, A kept over the label behind it (EXE); ERRETURN three
     * levels deep (EXF); a 32-bit WRITE (EXG la(j), EXH r.l) and READ WRITE (EXI la(j), EXJ
     * r.l) parameter of a routine inside a routine */
    "EXA", "EXB", "EXC", "EXD", "EXE", "EXF", "EXG", "EXH", "EXI", "EXJ",
    /* start values with lists inside lists (BUGS.md T5): an array of arrays (SVA), an array
     * of records of whole words (SVB), rows of BYTES behind the unused byte in front (SVD) */
    "SVA", "SVB", "SVD",
    /* MONITOR_CALL inside a routine inside a routine: the word behind 5MON_P is JMP I ,B d
     * through the inner routine's return address (EZ5) */
    "EZ5%MON-CALL-1B-A00",
    /* INPUT (emit100_input.inc; BUGS.md nd100 D46): 5INI4 into a 16-bit INTEGER and 5INBY
     * into a BYTES, of the module and of the frame, and the value of INPUT stored into an
     * INTEGER. "%%in=TEXT" is the text typed at the program once it runs (no library of its
     * own; tools/oracle/planc100-oracle.sh); the .out files were made with the same text. */
    "NIN1%%in=21", "NIN2%%in=ronny", "NIN3%%in=1234abcd", "NIN4%%in=1234abcd",
    /* an element of an INTEGER ARRAY (NIN6), an INTEGER4 (NIN7, 5INI4 then STD I q) and a
     * REAL8 (NIN8, its address to 5INRE) */
    "NIN6%%in=00210034", "NIN7%%in=001701234567", "NIN8%%in=000012.625",
    /* a REAL through a REAL8 and 5INRE (NIN5, NIN9, NINA); an INPUT of a REAL leaves nothing
     * of its line for the next one, so the text is two lines ("|", planc100-oracle.sh; NINB) */
    "NIN5%%in=0012.500|+1.25000E+01", "NIN9%%in=0012.500", "NINA%%in=+1.25000E+01",
    "NINB%%in=0012.500|0034", "NINC%%in=00340012.500",
    /* a BOOLEAN of the module (NIND, 5INBO, one word at X+12), an INTEGER4 and a REAL that are
     * locals (NINE: STD ,B q; NINH: LDF ,B g and STF ,B g around 5INRE) */
    "NIND%%in=T", "NINE%%in=00070000", "NINH%%in=0012.500",
    /* a component of a record of the module (NINF: LDX * r ; STA ,X 1) and an element whose
     * index is "i + 1", worked out into X before the count is saved (NING) */
    "NINF%%in=0042", "NING%%in=0042",
    /* the divisor taken from A behind SAD SHR 20, as PLANC-100 F does (BUGS.md nd100 D12) */
    "RC04", "RC03", "ELA"
    /* NB3 is not on the list: its object and program file are the real ones (the sweep of
     * tests/nd100-golden says SAME), but the byte it prints is one OUTSIDE its data - "nd(-1)"
     * of a BYTES (-4:3) with a start value, the real program printed 12 and the same program
     * printed another number in another session - so no output can be compared */
};
/* Written differences: a probe whose object differs from the real one for good, with its
 * BUGS.md entry in open_cause; with E2E100_LOAD_ALL our program must print NAME.manual.
 * None at the moment: RC03 (D12), ELA (D26) and KGJ (D25) were until 2026-11-29; ours now
 * copies the real compiler there (for KGJ it runs the real compiler's 5IDV word by word
 * between constants, src/planc/fe/fold100.inc, fold100_div) and all three are on the lists
 * above. The NULL ends the list. */
static const char *const open_object[] = {NULL};
/* REAL PROGRAMS, compared at object level only, also with E2E100_LOAD_ALL: a module
 * without a main program that is no part of a probe program has nothing to be loaded
 * with. CHATLIB is the library module of the chat system (the NDInsight repository,
 * SINTRAN/XMSG/SINTRAN-CHAT; 777 lines, 63 exported names), the first real program that
 * is the real PLANC-100 F's object word for word (BUGS.md nd100 D21, closed). */
/* CHATARR (round seven; BUGS.md nd100 D24, closed) is the arrival half of the chat
 * client, a module without a main program: 5724 words, the real object word for word.
 * CHATKT is the kernel loop test, a main program that needs the XMSG library to be
 * loaded (its build file CHATKT:MODE loads XMP-100-1-B02), which this test does not
 * load: compared as an object. Its source lies with the other chat sources in
 * tests/corpus/ndinsight and takes its $INCLUDE files from tests/corpus/include.
 * CHATVT is the server send test, a main program that is loaded with CHATSV (its build
 * file CHATVT:MODE), which ours does not compile yet: compared as an object, 6325 words. */
/* CHATCTST (round ten; BUGS.md nd100 D13, closed for it) is the room cache test: twelve BYTES
 * declared in the main program and passed as arguments; the real object word for word.
 * Since round eleven it is loaded with CHAT, CHATARR and CHATLIB (a probe of `must`). */
// clang-format off
static const char *const object_only[] = {
    "CHATLIB", "CHATARR", "CHATKT", "CHATVT",
    /* E13, D38 (a) and (b) (genp16.py): a third jump to one label whose oldest word is out of
     * reach (EP00 to EP19), and the far jump back of a handler call with comparisons with 0 in
     * between (EM00 to EM11) */
    "EP00", "EP01", "EP02", "EP03", "EP04", "EP05", "EP06", "EP07", "EP08", "EP09", "EP10", "EP11",
    "EP12", "EP13", "EP14", "EP15", "EP16", "EP17", "EP18", "EP19", "EM00", "EM01", "EM02", "EM03",
    "EM04", "EM05", "EM06", "EM07", "EM08", "EM09", "EM10", "EM11",
    /* the rest of the NOT, ABS, SHIFT and ** probes (see `must`): every constant count of a
     * 16-bit and of a 32-bit shift (XD, XJ), counts that are worked out, NOT, ABS and **
     * with every kind of operand, as arguments, in conditions and as out-values */
    "XC2", "XC3", "XC4", "XC5", "XC6", "XD1", "XD2", "XD3", "XD4", "XD5", "XD6", "XD7", "XD8",
    "XD9", "XDA", "XDB", "XDC", "XDD", "XDE", "XDF", "XE3", "XE4", "XE5", "XE6", "XF1", "XF2",
    "XF3", "XG3", "XG4", "XG5", "XG6", "XG7", "XH1", "XH2", "XH3", "XH4", "XH5", "XH6", "XH7",
    "XH8", "XJ0", "XJ1", "XJ2", "XJ3", "XJ4", "XJ5", "XJ6", "XJ7", "XJ8", "XJ9", "XJA", "XJB",
    "XJC", "XJD", "XJE", "XJF", "XJG", "XJH", "XJI", "XJJ", "XK2", "XK3", "XK4", "XK7", "XK8",
    "XK9", "XKA", "XKB", "XKC", "XKD", "XL2", "XL3", "XL4", "XL5", "XL6", "XM3", "XM4", "XM5",
    "XM6", "XM8", "XM9", "XMA", "XMB", "XMC", "XMD", "XMF", "XMG", "XMH", "XS2", "XS4", "XS5",
    "XS6", "XS7", "XS8", "XT3", "XT4", "XU1", "XU2", "XU3", "XU4", "XU5", "XU6", "XU7", "XU8",
    "XU9", "XUA", "XUB", "XUC", "XUD", "XV1", "XV2", "XV3", "XV4", "XW1", "XW2", "XW3", "XW4",
    "XX3", "XX4", "XX62", "XX63", "XX64", "XX65", "XX71", "XX72", "XX73", "XX74", "XX75", "XX76",
    "XX77", "XX78", "XXA1", "XXA2", "XXA4", "XXA5", "XXB1", "XXB2", "XXB3", "XXB4", "XXB5",
    "XXB6", "XXC1", "XXC2", "XXC3", "XXC4", "XXC5", "XXC6", "XXC7", "XXC8", "XY1", "XY2", "XZ2",
    "XZ3",
    /* the rest of the 32-bit FOR probes (see `must`; XF13 never ends on the machine) */
    "XF06", "XF08", "XF09", "XF10", "XF12", "XF13", "XF15", "XF17", "XF18", "XF21", "XF22",
    "XF23", "XF27", "XF28", "XF29",
    /* the rest of the BYTES store and WRITE element probes (see `must`) */
    "XB06", "XB09", "XB10", "XB11", "XB13", "XB14", "XB15", "XB16", "XB17", "XB18", "XB19",
    "XB20", "XB22", "XB23", "XB24", "XB31", "XB32", "XW05", "XW06", "XW08", "XW09", "XW10",
    "XW11", "XW12", "XW13", "XW17", "LS",
    /* the rest of the AND, OR, XOR probes (see `must`) and WO3, the first of them */
    "WO3", "XO03", "XO04", "XO05", "XO07", "XO08", "XO11", "XO12", "XO13", "XO15", "XO16", "XO18",
    "XO19", "XO20", "XO21", "XO23", "XO24", "XO26", "XO27", "XO28", "XO29", "XO30", "XO31",
    "XO32", "XO33", "XO34", "XO35", "XO36", "XO37", "XO39", "XO40", "XO42", "XO43", "XO44",
    "XO45", "XO47", "XO48", "XO49", "XO50", "XO52", "XO53", "XO54", "XO56", "XO57", "XO58",
    "XO59", "XO60", "XO63", "XO64", "XO65", "XO67", "XO68", "XO69", "XO70", "XO71", "XO72",
    /* the inline assembler, programs that are not started (they change B, L, P, interrupts):
     * every memory reference instruction against 26 operand forms (JA), the constant and
     * register instructions (IZ24 to IZ31, IV: COPY, SWAP, RADD, RSUB, RAND, REXO, RORA with
     * every pair of registers, IT, IR), the words without an operand, bare mnemonics (JB), a
     * local with many instructions (IX05) and numbers that wrap to 16 bits (IW17, IW20) */
    "IR03", "IR04", "IR05", "IT01", "IT02", "IT03", "IT11", "IT12", "IT13", "IT14", "IT16", "IT17",
    "IT18", "IT19", "IT20", "IT21", "IT26", "IT27", "IT28", "IT29", "IT30", "IT45", "IT46", "IT47",
    "IT48", "IT58", "IT59", "IV01", "IV02", "IV03", "IV04", "IV05", "IV06", "IV07", "IV08", "IV09",
    "IV10", "IV11", "IV12", "IV13", "IV14", "IW17", "IW20", "IX05", "IZ24", "IZ25", "IZ26", "IZ27",
    "IZ28", "IZ29", "IZ30", "IZ31", "JA01", "JA02", "JA03", "JA04", "JA05", "JA06", "JA07", "JA08",
    "JA09", "JA10", "JA11", "JA12", "JA13", "JA14", "JA15", "JA16", "JA17", "JA18", "JA19", "JA20",
    "JA21", "JA22", "JA24", "JB01", "JB02",
    /* ",B" behind a data-element of the module: the "I" word with the B bit added, the same
     * distance from P (emit100_asm.inc; IO27 045417B): one form each (IO25, IO27, IO38 to
     * IO40) and every memory reference instruction against 27 operand forms (IZ01 to IZ22) */
    "IO25", "IO27", "IO38", "IO39", "IO40", "IZ01", "IZ02", "IZ03", "IZ04", "IZ05", "IZ06", "IZ07",
    "IZ08", "IZ09", "IZ10", "IZ11", "IZ12", "IZ13", "IZ14", "IZ15", "IZ16", "IZ17", "IZ18", "IZ19",
    "IZ20", "IZ21", "IZ22",
    /* the words that add their operands (docs/measurements/inline-asm100-2026-10-18.md
     * section 7): every word bare and with 5 (IM, IQ), the symbols (IS, IT, IW), sums of
     * numbers (IN, IW) and a name with a sign and a number (IO) */
    "IM020", "IM021", "IM022", "IM023", "IM024", "IM025", "IM026", "IM027", "IM028", "IM037", "IM038", "IM039",
    "IM040", "IM041", "IM042", "IM043", "IM044", "IM045", "IM046", "IM047", "IM048", "IM050", "IM051", "IM052",
    "IM053", "IM054", "IM056", "IM058", "IM059", "IM060", "IM061", "IM062", "IM063", "IM064", "IM065", "IM066",
    "IM072", "IM077", "IM078", "IM080", "IM081", "IM082", "IM083", "IM089", "IM090", "IM095", "IM100", "IM101",
    "IM127", "IM128", "IN23", "IN24", "IN25", "IO01", "IO02", "IO04", "IO05", "IO06", "IO49", "IQ020",
    "IQ021", "IQ022", "IQ023", "IQ024", "IQ025", "IQ026", "IQ027", "IQ028", "IQ037", "IQ038", "IQ039", "IQ040",
    "IQ041", "IQ042", "IQ043", "IQ044", "IQ045", "IQ046", "IQ047", "IQ048", "IQ049", "IQ050", "IQ051", "IQ052",
    "IQ053", "IQ054", "IQ056", "IQ058", "IQ059", "IQ060", "IQ061", "IQ062", "IQ063", "IQ064", "IQ065", "IQ066",
    "IQ068", "IQ069", "IQ072", "IQ073", "IQ074", "IQ075", "IQ076", "IQ077", "IQ078", "IQ080", "IQ081", "IQ082",
    "IQ083", "IQ089", "IQ090", "IQ095", "IQ100", "IQ101", "IQ127", "IQ128", "IS02", "IS03", "IS05", "IT05",
    "IT06", "IT07", "IT08", "IT09", "IT10", "IT15", "IT22", "IT23", "IT24", "IT25", "IT31", "IT32",
    "IT33", "IT35", "IT36", "IT37", "IT38", "IT39", "IT40", "IT41", "IT42", "IT43", "IT44", "IT49",
    "IT50", "IT51", "IT52", "IT54", "IT55", "IT56", "IT57", "IT60", "IW11", "IW12", "IW13", "IW21",
    "IW22", "IW23", "IW24",
    /* built 2026-12-23 (docs/BUGS.md B42): a scalar of the module of every type,
     * a CONSTANT, flags behind a local or a parameter, JPL and the conditional jumps behind a
     * name, "*" between numbers, a negative number behind the words that add */
    "AXS6", "AXT1", "AXT2", "AXT3", "AXT4", "AXT5", "AXT6", "AXT7", "AXT8", "AXT9", "AXTA", "AXTB",
    "AXTC", "AXTD", "AXTE", "AXTF", "AXTG", "AXTH", "AXTI", "AXTJ", "AXTK", "AXTN", "IE08", "IE09",
    "IE10", "IN26", "IR01", "IX01", "IX02", "IX03", "IX04", "IZ23", "JA25",
    /* sets on the ND-100 (PLANC-100 F, 2026-12-23): start values, the store of a whole set,
     * IN as a condition, INSERT and REMOVE, sets of one, two and eight words; ABS of a set
     * (SU06), FOR over an enumeration, also IN REVERSE (SU05; BUGS.md B43 closed: not run,
     * F's REVERSE loop never ends, real-compiler-faults.md 1.10a) */
    "SU01", "SU02", "SU03", "SU04", "SU05", "SU06",
    /* 2026-12-24: two imported routines alike in seven characters, a word each with one REF
     * (emit100_mod.inc mod_two_imported_routines; NS71, NS72, NS74, NS75: the imports are
     * undefined, so not loaded); a routine name behind LDA, STA, ADD (JMP I) and JPL
     * (asm100.inc a1_mem; AU03, AU04, AU08 to AU11: the program jumps away, not run); the
     * phase-R programs TESTUI (the part argument of paintRun, emit100_part.inc) and ECHOUD
     * (the SLIB include: SLsleep and SLsleepShort; myaddr.sin_addr.in_l1, RC_NESTED); IO24
     * "LDA main" */
    "NS71", "NS72", "NS74", "NS75", "AU03", "AU04", "AU08", "AU09", "AU10", "AU11", "TESTUI", "ECHOUD", "IO24"};
// clang-format on
/* REAL PROGRAMS THAT COMPILE AND ARE NOT YET THE REAL OBJECT, each with its BUGS.md entry
 * (open_cause below). They are compared as objects like object_only; the test prints
 * the first difference, never counts one as passed, and FAILS when one starts to match -
 * it then belongs in object_only. None at the moment: since round nine the chat server,
 * the monitor program and the test program are the real object and program file and
 * stand in `must` (loaded, not started). The list keeps its place for the next one. */
static const char *const open_object_only[] = {NULL};
/* NDCHAT'S CURRENT SOURCES (tests/corpus/ndchat, copied from the ndchat repository; see the
 * README there), compared as objects with what the real PLANC-100 F made of the same files
 * (tests/nd100-golden/ndchat). BUGS.md nd100 D52: CHAT is the real object only with the
 * reach of a jump back counted after the words already taken away. Built with ndchat_set. */
static const char *const ndchat_object[] = {"CHAT", "CHATARR", "CHATLIB", "CHATUI", "KEYPROB"};
/* CHAT, the chat client, was on this list in round ten (BUGS.md nd100 D42, 25969 words
 * against 25968, five places); in round eleven it became the real object and is a probe of
 * `must` above, loaded with the real BRF-LINKER. */
/* Probes that run right and are not yet the real compiler's bytes, each with its
 * BUGS.md entry (open_cause below). */
static const char *const open_d1[] = {
    /* The NULL ends the list; it keeps its place for the next one. */
    NULL};
/* The BUGS.md entry of a probe of the open list that is open for another cause than D1. */
static const char *open_cause(const char *name)
{
    (void)name; /* no probe of the open list has another cause now */
    return "D1";
}
/* room for this many probes in the tables of main() */
#define MAX_PROBES 1024

/* A list of program arguments: the strings one behind the other, each ended by its zero.
 * Room for the objects of a run with E2E100_LOAD_ALL (see `list` in main): the list of
 * a run with more than about 200 probes does not fit a shell command line. */
typedef struct
{
    char text[120000];
    size_t used;
} arglist;

/* Add one argument to a list. 0 if it fitted. */
static int append(arglist *list, const char *arg)
{
    size_t n = strlen(arg) + 1;
    if (n > sizeof list->text - list->used)
    {
        return -1;
    }
    memcpy(list->text + list->used, arg, n);
    list->used += n;
    return 0;
}

/* 1 if some argument of the list holds `key`. */
static int list_has(const arglist *list, const char *key)
{
    size_t at = 0;
    while (at < list->used)
    {
        if (strstr(list->text + at, key) != NULL)
        {
            return 1;
        }
        at += strlen(list->text + at) + 1;
    }
    return 0;
}

/* A status of runcmd that is the program's own exit code `code`. */
#ifdef _WIN32
#define EXITED_WITH(status, code) ((status) == (code))
#else
#define EXITED_WITH(status, code) (WIFEXITED(status) && WEXITSTATUS(status) == (code))
#endif

/* Run a program; its standard output and error go to `log` (cut to zero), or only the
 * error does when `err_only` is set. Returns the status of runcmd. */
static int run_logged(const char *const argv[], const char *log, int err_only)
{
    runcmd_io rio;
    memset(&rio, 0, sizeof rio);
    if (err_only)
    {
        rio.err_path = log;
    }
    else
    {
        rio.out_path = log;
        rio.err_to_out = 1;
    }
    return runcmd(argv, &rio);
}

/* 1 if `path` can be opened for reading. */
static int is_readable(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        return 0;
    }
    fclose(f);
    return 1;
}

static unsigned char *slurp(const char *dir, const char *name, const char *ext, size_t *len)
{
    char path[1024];
    FILE *f;
    unsigned char *buf = (unsigned char *)malloc(1u << 18);
    size_t i;

    /* a probe of open_object (a written difference) is compared with what the manual
     * says it prints, NAME.manual, not with what the real compiler's program printed */
    if (strcmp(ext, ".out") == 0)
    {
        for (i = 0; i < sizeof open_object / sizeof open_object[0]; i++)
        {
            if (open_object[i] != NULL && strcmp(name, open_object[i]) == 0)
            {
                ext = ".manual";
            }
        }
    }

    snprintf(path, sizeof path, "%s/%s%s", dir, name, ext);
    f = fopen(path, "rb");
    if (f == NULL || buf == NULL)
    {
        free(buf);
        if (f)
        {
            fclose(f);
        }
        return NULL;
    }
    *len = fread(buf, 1, 1u << 18, f);
    fclose(f);
    return buf;
}

/*
 * THE :PROG FILE (the program file the ND-100 BRF-LINKER writes)
 *
 * Where it is documented: NDInsight SINTRAN/File-Formats/prog-fileformat.md (the layout)
 * and PROG-FILE-FORMAT.md (the older digest, superseded by it for the layout);
 * docs/ndlink/measurements.md 17.2 facts 1 and 2 and 17.3 doc bugs 6 and 7 hold
 * what was counted on 373 real :PROG files (tests/nd100-golden/NAME.PROG) and on 54 more.
 *
 * Layout, every 16-bit word HIGH byte first:
 *
 *     byte 0000H..000FH   the header words, eight of them (enum prog_header_word)
 *     byte 0010H..01FFH   zero in all 373 of our files
 *     byte 0200H          the image of bank 1: word address 0 up to the "bank 1 last" word
 *     byte 20000H         bank 2 (when there is one), with NO second header
 *     byte 40000H         the data-bank copy, exactly word 7 + 1 words long (when there is one)
 *
 * WHERE THE OLD DOCUMENT IS WRONG (doc bugs 6 and 7 of the review): prog-fileformat.md
 * says the header has SEVEN words and that the data-bank-copy's last address is word 6 (byte
 * 0CH). It is at byte 0EH, the eighth word: in 12 of 12 real files that have a data-bank
 * copy the non-zero data at 40000H ends exactly at (word 7 + 1) * 2 bytes, and byte 0CH is
 * 0 in all of them. Word 6 itself is not understood (0 in 53 of 54 files). The document
 * also calls the rest of the region behind that data "zero sector padding": it is not zero
 * in the 12 files (up to 2474 bytes of non-zero data follow): what those bytes are is not
 * known. This test compares the header and the words up to the stated upper address only.
 *
 * Length: the file made by BRF-LINKER is 512 + 2 * (bank-1 last - first + 1) bytes rounded
 * up to a multiple of 2048 in 373 of 373 files (review fact 2).
 */
enum prog_header_word
{
    PROG_WORD_START = 0,       /* start address                                        */
    PROG_WORD_RESTART = 1,     /* restart address                                      */
    PROG_WORD_BANK1_FIRST = 2, /* first address of bank 1                              */
    PROG_WORD_BANK1_LAST = 3,  /* last address of bank 1: the "upper address" below    */
    PROG_WORD_BANK2_FIRST = 4, /* bank 2 first; 177777 when there is none, then word 5 is 0 */
    PROG_WORD_BANK2_LAST = 5,
    PROG_WORD_UNKNOWN = 6,       /* not understood; 0 in 53 of 54 files (doc bug 6)      */
    PROG_WORD_DATA_COPY_LAST = 7 /* last word of the data-bank copy at 40000H; 0 if none */
};
enum prog_layout
{
    PROG_HEADER_BYTES = 512,     /* 200H: the image starts here                          */
    PROG_BANK2_AT = 0x20000,     /* byte offset of bank 2                                */
    PROG_DATA_COPY_AT = 0x40000, /* byte offset of the data-bank copy                    */
    PROG_WORD_BYTES = 2
};

/* The bytes of header word `w` (0 to 7) as one number, high byte first. */
#define PROG_HEADER_WORD(file, w)                                                                  \
    ((((size_t)(file)[(w) * PROG_WORD_BYTES]) << 8) | (file)[(w) * PROG_WORD_BYTES + 1])

/*
 * THE NAME IN A TWO-BANK PROGRAM FILE. In a two-bank program (header word 4 is not 177777)
 * the BRF-LINKER writes the name of the program file, then an apostrophe, into the nine zero
 * words the compiler leaves in front of the main program (AFL 11; real-compiler-faults.md
 * 2.46), high byte first. The block ends at the start address (header word 0). Its layout,
 * measured 2026-11-29 in the checked-in TB1, TB3, TB4, TB5 and TB6: word 0 is 0; from byte 2
 * the name, then an apostrophe, then zero bytes; the last word is 000047 (an apostrophe in
 * its low byte). TB1 is 000000 052102 030447 000000 ... 000000 000047 ("TB1'"); the file
 * RTB1 made from the same object in an e2e session has "RTB1'" there and differs nowhere
 * else. What the linker does with a name longer than the block was not measured. The
 * one-bank files have no such text. prog_name_ok checks that the block holds the file's own
 * name in that layout, so that two files of different names can be compared.
 */
enum
{
    PROG_NAME_BLOCK_WORDS = 9,
    PROG_NAME_FIRST_BYTE = 2 /* the name starts behind the zero word 0 of the block */
};

/* 1 if the name block of the two-bank program file `f` holds `name` in the measured layout
 * above; `at` gets the byte offset of the block in the file. */
static int prog_name_ok(const unsigned char *f, size_t n, const char *name, size_t *at)
{
    size_t start = PROG_HEADER_WORD(f, PROG_WORD_START);
    size_t len = strlen(name);
    size_t i;
    size_t last = (PROG_NAME_BLOCK_WORDS * 2u) - 1u; /* the low byte of the last word */
    if (start < PROG_NAME_BLOCK_WORDS || PROG_HEADER_BYTES + (PROG_WORD_BYTES * start) > n ||
        PROG_NAME_FIRST_BYTE + len + 1 > last)
    {
        return 0;
    }
    *at = PROG_HEADER_BYTES + (PROG_WORD_BYTES * (start - PROG_NAME_BLOCK_WORDS));
    for (i = 0; i <= last; i++)
    {
        size_t k = i - PROG_NAME_FIRST_BYTE; /* the place in the name, for i past byte 2 */
        unsigned char want = 0;
        if (i == last || (i >= PROG_NAME_FIRST_BYTE && k == len))
        {
            want = (unsigned char)'\'';
        }
        else if (i >= PROG_NAME_FIRST_BYTE && k < len)
        {
            want = (unsigned char)name[k];
        }
        if (f[*at + i] != want)
        {
            return 0;
        }
    }
    return 1;
}

/* 1 if the two program files have the same header and the same program words; in a
 * two-bank file the data bank too (at byte PROG_BANK2_AT + 200H, from its first to its last
 * address, header words 4 and 5), and the name block holds each file's own name (name_a,
 * name_b: the names of the program files). */
static int same_prog(const unsigned char *a, size_t na, const char *name_a, const unsigned char *b,
                     size_t nb, const char *name_b, char *why, size_t why_size)
{
    size_t upper;
    size_t end;
    size_t i;
    size_t name_at = 0;
    size_t name_end = 0;
    if (na < PROG_HEADER_BYTES || nb < PROG_HEADER_BYTES)
    {
        snprintf(why, why_size, "a program file shorter than its header");
        return 0;
    }
    for (i = 0; i < PROG_HEADER_BYTES; i++)
    {
        if (a[i] != b[i])
        {
            snprintf(why, why_size, "header byte %" PRIu64 ": %02X, the real one %02X", (uint64_t)i,
                     a[i], b[i]);
            return 0;
        }
    }
    if (PROG_HEADER_WORD(a, PROG_WORD_BANK2_FIRST) != 0xffffu)
    {
        size_t at_b = 0;
        if (!prog_name_ok(a, na, name_a, &name_at) || !prog_name_ok(b, nb, name_b, &at_b) ||
            at_b != name_at)
        {
            snprintf(why, why_size, "the name block in front of the main program does not hold "
                                    "%s' and %s'", name_a, name_b);
            return 0;
        }
        name_end = name_at + (PROG_NAME_BLOCK_WORDS * 2u);
    }
    upper = PROG_HEADER_WORD(a, PROG_WORD_BANK1_LAST); /* header word 3: the last address used */
    end = PROG_HEADER_BYTES + PROG_WORD_BYTES * (upper + 1);
    if (end > na || end > nb)
    {
        snprintf(why, why_size, "a program file shorter than its upper address says");
        return 0;
    }
    for (i = PROG_HEADER_BYTES; i < end; i++)
    {
        if (i >= name_at && i < name_end)
        {
            continue; /* checked by prog_name_ok above */
        }
        if (a[i] != b[i])
        {
            snprintf(why, why_size, "word %" PRIo64 " differs",
                     (uint64_t)((i - PROG_HEADER_BYTES) / PROG_WORD_BYTES));
            return 0;
        }
    }
    if (PROG_HEADER_WORD(a, PROG_WORD_BANK2_FIRST) != 0xffffu)
    {
        size_t first = PROG_HEADER_WORD(a, PROG_WORD_BANK2_FIRST);
        size_t last = PROG_HEADER_WORD(a, PROG_WORD_BANK2_LAST);
        size_t from = PROG_BANK2_AT + PROG_HEADER_BYTES + (PROG_WORD_BYTES * first);
        end = PROG_BANK2_AT + PROG_HEADER_BYTES + (PROG_WORD_BYTES * (last + 1));
        if (last < first || end > na || end > nb)
        {
            snprintf(why, why_size, "a program file shorter than its data bank says");
            return 0;
        }
        for (i = from; i < end; i++)
        {
            if (a[i] != b[i])
            {
                snprintf(why, why_size, "data bank word %" PRIo64 " differs",
                         (uint64_t)((i - PROG_BANK2_AT - PROG_HEADER_BYTES) / PROG_WORD_BYTES));
                return 0;
            }
        }
    }
    return 1;
}

typedef struct
{
    int built;
    int brf_same;
    int ran;
    int output_same;
    int prog_same;
    char note[400];
} result;

/* The modules of a probe: "MA1+MA2" has two, "HELLO" one. module_of copies module k into
 * `out` (64 bytes) and returns 1, or returns 0 behind the last.
 * A PROGRAM WITH LIBRARIES OF ITS OWN has them behind a "%", separated by commas, in the
 * order its build loads them in front of the runtime: "MC1%MON-CALL-1B-A00",
 * "CHATSV+CHATLIB%XMP-100-1-B02,MON-CALL-1B-A00". They are no modules: the linker takes
 * them from the pack (libs_of). */
static int module_of(const char *probe, int k, char *out)
{
    const char *p = probe;
    const char *lib = strchr(probe, '%');
    while (k-- > 0)
    {
        p = strchr(p, '+');
        if (p == NULL || (lib != NULL && p > lib))
        {
            return 0;
        }
        p++;
    }
    snprintf(out, 64, "%.*s", (int)strcspn(p, "+%"), p);
    return out[0] != 0;
}

/* The libraries of a probe as the oracle wants them behind its objects: "%LIB1,LIB2",
 * or "" for a probe without. */
static const char *libs_of(const char *probe)
{
    const char *lib = strchr(probe, '%');
    return lib ? lib : "";
}

/* WHERE A MODULE OF A REAL PROGRAM IS TAKEN FROM. The probes and the older chat sources use
 * `probe_set`; ndchat's current sources (tests/corpus/ndchat, ndchat_object below) use
 * `ndchat_set`: their own folder for the source and the $INCLUDE files, their own golden
 * folder, and "NC-" in front of every file of the work folder, so their files do not take
 * the place of the older CHAT, CHATUI, ... of the same names. */
typedef struct
{
    const char *src_dir;     /* NULL: tests/oracle100, else tests/corpus/ndinsight */
    const char *inc_dir;     /* the -I folder */
    const char *golden_dir;  /* NAME.BRF of the real PLANC-100 F */
    const char *work_prefix; /* put in front of the name of every work file */
} module_set;

static const module_set probe_set = {NULL, E2E100_INCLUDE_DIR, E2E100_GOLDEN_DIR, ""};
static const module_set ndchat_set = {E2E100_NDCHAT_DIR, E2E100_NDCHAT_DIR "/include",
                                      E2E100_GOLDEN_DIR "/ndchat", "NC-"};
static const module_set *g_set = &probe_set;

/* The texts planc wrote for S_PATH, one per module (S_PATH, S_PATH.2.s ...: objpath.h; BUGS.md
 * B44), each through nd100-as into O_BASE.o, O_BASE.2.o ..., and all of them, in that order,
 * through aout2brf into BRF_PATH: one unit per module, as PLANC-100 F writes the file. Logs
 * LOG_BASE.as.log (LOG_BASE.k.as.log) and LOG_BASE.brf.log. Returns 0; 1 nd100-as failed on
 * a text; 2 aout2brf failed; 3 no text or too many. */
#define E2E100_MAX_MODULES 64
static int assemble_texts(const char *as, const char *s_path, const char *o_base,
                          const char *brf_path, const char *log_base)
{
    char text[1100];
    char o_paths[E2E100_MAX_MODULES][1100];
    char log[1100];
    const char *as_argv[7];
    const char *brf_argv[E2E100_MAX_MODULES + 4];
    unsigned n = nd500_object_text_count(s_path);
    unsigned k;

    if (n == 0 || n > E2E100_MAX_MODULES)
    {
        return 3;
    }
    for (k = 1; k <= n; k++)
    {
        if (nd500_object_text_path(s_path, k, text, sizeof text) != 0)
        {
            return 3;
        }
        if (k == 1)
        {
            snprintf(o_paths[0], sizeof o_paths[0], "%s.o", o_base);
            snprintf(log, sizeof log, "%s.as.log", log_base);
        }
        else
        {
            snprintf(o_paths[k - 1], sizeof o_paths[k - 1], "%s.%u.o", o_base, k);
            snprintf(log, sizeof log, "%s.%u.as.log", log_base, k);
        }
        as_argv[0] = as;
        as_argv[1] = "-u";
        as_argv[2] = "-o";
        as_argv[3] = o_paths[k - 1];
        as_argv[4] = text;
        as_argv[5] = NULL;
        if (run_logged(as_argv, log, 0) != 0)
        {
            return 1;
        }
        brf_argv[k] = o_paths[k - 1];
    }
    snprintf(log, sizeof log, "%s.brf.log", log_base);
    brf_argv[0] = E2E100_AOUT2BRF;
    brf_argv[n + 1] = "-o";
    brf_argv[n + 2] = brf_path;
    brf_argv[n + 3] = NULL;
    return run_logged(brf_argv, log, 1) != 0 ? 2 : 0;
}

/* Our object and the real one are the same when they have as many units and unit k of one has
 * the image of unit k of the other (brf_load_image, brf_unit_at; a source of several modules is
 * one unit per module, BUGS.md B44). Returns 1 the same, else 0 with the reason in `why`. */
static int same_units(const unsigned char *ours, size_t no, const unsigned char *real, size_t nr,
                      char *why, size_t whysz)
{
    size_t k;

    for (k = 0;; k++)
    {
        size_t ao = 0;
        size_t ar = 0;
        int fo = brf_unit_at(ours, no, k, &ao);
        int fr = brf_unit_at(real, nr, k, &ar);
        brf_image io;
        brf_image ir;
        int same = 0;
        char one[260] = "";

        if (fo < 0 || fr < 0)
        {
            snprintf(why, whysz, "%s object is not BRF in front of unit %u",
                     fo < 0 ? "our" : "the real", (unsigned)(k + 1));
            return 0;
        }
        if (fo == 0 || fr == 0)
        {
            if (fo != fr)
            {
                snprintf(why, whysz, "our object has %s units than the real one (%u)",
                         fo == 0 ? "fewer" : "more", (unsigned)k);
                return 0;
            }
            if (k == 0)
            {
                snprintf(why, whysz, "neither object holds a unit");
            }
            return k > 0;
        }
        memset(&io, 0, sizeof io);
        memset(&ir, 0, sizeof ir);
        if (brf_load_image(ours + ao, no - ao, &io, one, sizeof one) == 0)
        {
            if (brf_load_image(real + ar, nr - ar, &ir, one, sizeof one) == 0)
            {
                same = brf_same_image(&io, &ir, one, sizeof one);
            }
            brf_free_image(&ir);
        }
        brf_free_image(&io);
        if (!same)
        {
            if (k == 0)
            {
                snprintf(why, whysz, "%s", one);
            }
            else
            {
                snprintf(why, whysz, "unit %u: %s", (unsigned)(k + 1), one);
            }
            return 0;
        }
    }
}

/* planc -g adds source line entries (.stabs / .stabn) to the text and nothing else: nd100-as and
 * aout2brf must give the same BRF file from it as from the plain text. Returns 1 when they do,
 * else 0 with the reason in `why`. */
static int g_object_same(const char *name, const char *src, const char *as,
                         const unsigned char *plain, size_t nplain, char *why, size_t whysz)
{
    char s_path[1100];
    char o_path[1100];
    char brf_path[1100];
    char log[1100];
    const char *planc_argv[10];
    unsigned char *with_g;
    size_t ng = 0;
    int same;

    snprintf(s_path, sizeof s_path, E2E100_WORK_DIR "/G%s.s", name);
    snprintf(o_path, sizeof o_path, E2E100_WORK_DIR "/G%s", name);
    snprintf(brf_path, sizeof brf_path, E2E100_WORK_DIR "/OG%s.BRF", name);
    snprintf(log, sizeof log, E2E100_WORK_DIR "/G%s.planc.log", name);
    planc_argv[0] = E2E100_PLANCC;
    planc_argv[1] = "--target";
    planc_argv[2] = "100";
    planc_argv[3] = "-g";
    planc_argv[4] = "-I";
    planc_argv[5] = g_set->inc_dir;
    planc_argv[6] = src;
    planc_argv[7] = "-o";
    planc_argv[8] = s_path;
    planc_argv[9] = NULL;
    if (run_logged(planc_argv, log, 1) != 0)
    {
        snprintf(why, whysz, "planc -g refused it (see G%s.planc.log)", name);
        return 0;
    }
    snprintf(log, sizeof log, E2E100_WORK_DIR "/G%s", name);
    switch (assemble_texts(as, s_path, o_path, brf_path, log))
    {
    case 0:
        break;
    case 1:
        snprintf(why, whysz, "nd100-as failed on the -g text (see G%s.as.log)", name);
        return 0;
    case 2:
        snprintf(why, whysz, "aout2brf failed on the -g object (see G%s.brf.log)", name);
        return 0;
    default:
        snprintf(why, whysz, "planc -g wrote no text, or more than %u", E2E100_MAX_MODULES);
        return 0;
    }
    {
        char gname[80];
        snprintf(gname, sizeof gname, "OG%s", name);
        with_g = slurp(E2E100_WORK_DIR, gname, ".BRF", &ng);
    }
    same = with_g != NULL && ng == nplain && memcmp(with_g, plain, nplain) == 0;
    if (!same)
    {
        snprintf(why, whysz, "the BRF file of the -g text differs from the plain one");
    }
    free(with_g);
    return same;
}

static void build_module(const char *mod, const char *as, result *r)
{
    char why[300] = "";
    char name[72];
    unsigned char *ours;
    unsigned char *real;
    size_t no = 0;
    size_t nr = 0;
    char src[1100];
    char s_path[1100];
    char o_path[1100];
    char log[1100];
    char brf_path[1100];
    char golden_path[1100];
    char real_path[1100];
    const char *planc_argv[9];
    const char *cp_argv[4];

    r->built = 0;
    r->brf_same = 0;
    snprintf(name, sizeof name, "%.8s%.60s", g_set->work_prefix, mod);
    /* the source: a probe of tests/oracle100, or else one of the chat sources in
     * tests/corpus/ndinsight; $INCLUDE files come from tests/corpus/include. For
     * ndchat_set: its own folder for both */
    if (g_set->src_dir != NULL)
    {
        snprintf(src, sizeof src, "%s/%s.PLNC", g_set->src_dir, mod);
    }
    else
    {
        snprintf(src, sizeof src, E2E100_PROBE_DIR "/%s.PLNC", mod);
        if (!is_readable(src))
        {
            snprintf(src, sizeof src, E2E100_CHAT_DIR "/%s.PLNC", mod);
        }
    }
    snprintf(s_path, sizeof s_path, E2E100_WORK_DIR "/%s.s", name);
    snprintf(log, sizeof log, E2E100_WORK_DIR "/%s.planc.log", name);
    planc_argv[0] = E2E100_PLANCC;
    planc_argv[1] = "--target";
    planc_argv[2] = "100";
    planc_argv[3] = "-I";
    planc_argv[4] = g_set->inc_dir;
    planc_argv[5] = src;
    planc_argv[6] = "-o";
    planc_argv[7] = s_path;
    planc_argv[8] = NULL;
    if (run_logged(planc_argv, log, 1) != 0)
    {
        snprintf(r->note, sizeof r->note, "planc refused it (see %s.planc.log)", name);
        return;
    }
    snprintf(o_path, sizeof o_path, E2E100_WORK_DIR "/%s", name);
    snprintf(brf_path, sizeof brf_path, E2E100_WORK_DIR "/O%s.BRF", name);
    snprintf(log, sizeof log, E2E100_WORK_DIR "/%s", name);
    switch (assemble_texts(as, s_path, o_path, brf_path, log))
    {
    case 0:
        break;
    case 1:
        snprintf(r->note, sizeof r->note, "nd100-as failed (see %s.as.log)", name);
        return;
    case 2:
        snprintf(r->note, sizeof r->note, "aout2brf failed (see %s.brf.log)", name);
        return;
    default:
        snprintf(r->note, sizeof r->note, "planc wrote no text, or more than %u",
                 E2E100_MAX_MODULES);
        return;
    }
    snprintf(golden_path, sizeof golden_path, "%s/%s.BRF", g_set->golden_dir, mod);
    snprintf(real_path, sizeof real_path, E2E100_WORK_DIR "/R%s.BRF", name);
    cp_argv[0] = "cp";
    cp_argv[1] = golden_path;
    cp_argv[2] = real_path;
    cp_argv[3] = NULL;
    if (runcmd(cp_argv, NULL) != 0)
    {
        snprintf(r->note, sizeof r->note, "no golden object %.300s", golden_path);
        return;
    }
    r->built = 1;

    {
        char oname[80];
        snprintf(oname, sizeof oname, "O%s", name);
        ours = slurp(E2E100_WORK_DIR, oname, ".BRF", &no);
    }
    real = slurp(g_set->golden_dir, mod, ".BRF", &nr);
    if (ours && !g_object_same(name, src, as, ours, no, why, sizeof why))
    {
        snprintf(r->note, sizeof r->note, "object of %s: %s", name, why);
        free(ours);
        free(real);
        return; /* built stays 1, brf_same stays 0: a fault of -g is a failed probe */
    }
    if (ours && real)
    {
        r->brf_same = same_units(ours, no, real, nr, why, sizeof why);
    }
    if (!r->brf_same)
    {
        snprintf(r->note, sizeof r->note, "object of %s: %s", name, why);
    }
    free(ours);
    free(real);
}

/* Every module of the probe: built only if all are, the same object only if all are. */
static void build(const char *probe, const char *as, result *r)
{
    char mod[64];
    int k;
    int built = 1;
    int same = 1;
    for (k = 0; module_of(probe, k, mod); k++)
    {
        result one;
        memset(&one, 0, sizeof one);
        build_module(mod, as, &one);
        if (!one.built || !one.brf_same)
        {
            if (built && same) /* the first fault is the one reported */
            {
                snprintf(r->note, sizeof r->note, "%s", one.note);
            }
            built = built && one.built;
            same = same && one.brf_same;
        }
    }
    r->built = built;
    r->brf_same = built && same;
}

static void check_run(const char *probe, result *r)
{
    char dir[1024];
    char oname[80];
    char rname[80];
    char why[300] = "";
    char name[64];
    unsigned char *out;
    unsigned char *want;
    unsigned char *po;
    unsigned char *pr;
    unsigned char *pg;
    size_t nout = 0;
    size_t nwant = 0;
    size_t npo = 0;
    size_t npr = 0;
    size_t npg = 0;

    (void)module_of(probe, 0, name); /* the program has the name of its first module */
    snprintf(oname, sizeof oname, "O%s", name);
    snprintf(rname, sizeof rname, "R%s", name);
    snprintf(dir, sizeof dir, "%s/run/%s", E2E100_WORK_DIR, oname);
    out = slurp(dir, "output", ".txt", &nout);
    want = slurp(E2E100_PROBE_DIR, name, ".out", &nwant);
    r->ran = out != NULL;
    r->output_same = out && want && nout == nwant && memcmp(out, want, nout) == 0;
    po = slurp(dir, oname, ".PROG", &npo);
    if (strstr(probe, "%norun") != NULL)
    {
        /* a program that is loaded and not started: it has no output; what counts is that
         * the program file was made (the oracle's own "load: ok") */
        r->ran = po != NULL;
        r->output_same = po != NULL;
    }
    snprintf(dir, sizeof dir, "%s/run/%s", E2E100_WORK_DIR, rname);
    pr = slurp(dir, rname, ".PROG", &npr);
    pg = slurp(E2E100_GOLDEN_DIR, name, ".PROG", &npg);
    if (po && pr && pg)
    {
        /* the real object, loaded now, must give the checked-in real program file */
        if (!same_prog(pr, npr, rname, pg, npg, name, why, sizeof why))
        {
            char keep[300];
            snprintf(keep, sizeof keep, "%s", why);
            snprintf(r->note, sizeof r->note,
                     "the real object no longer gives the "
                     "checked-in program file: %s",
                     keep);
            r->ran = 0;
        }
        else
        {
            r->prog_same = same_prog(po, npo, oname, pr, npr, rname, why, sizeof why);
            if (!r->prog_same && r->brf_same)
            {
                snprintf(r->note, sizeof r->note, "program file: %s", why);
            }
        }
    }
    else if (r->ran)
    {
        snprintf(r->note, sizeof r->note,
                 "a program file is missing (ours, the real "
                 "object's, or tests/nd100-golden/%s.PROG)",
                 name);
    }
    if (r->ran && !r->output_same)
    {
        snprintf(r->note, sizeof r->note, "it does not print what the real program printed");
    }
    free(out);
    free(want);
    free(po);
    free(pr);
    free(pg);
}

static int load_all; /* E2E100_LOAD_ALL is set: the designed probes are loaded too */

/* E2E100_ONLY="A:B:C" runs only those probes (a quick check while a rule is being built); the
 * lists of designed and object-only probes are skipped. The names are copied once. */
static char only_text[1024];
static const char *only_name[64];
static size_t only_count;

/*
 * AT MOST THIS MANY OBJECTS GO INTO ONE BOOT OF SINTRAN.
 * Why: the objects are put on the pack copy with ndtool before the boot, and the 257th
 * file put there for the oracle's user is not found by SINTRAN - the linker answers NO
 * SUCH FILE NAME to its LOAD. Measured 2026-10-13 with E2E100_LOAD_ALL and 428 objects in
 * one boot: the first 256 loaded, every one behind them failed that way (a user's first
 * object block holds 256 files; the files SINTRAN itself makes behind that, the program
 * files, are fine: the run without E2E100_LOAD_ALL has 186 objects and as many program
 * files). So a long list is run in several boots, each on a fresh copy of the pack.
 * Limit: a program of several modules is never parted; one with more than this many
 * objects would not be loadable here at all.
 */
#define SESSION_MAX 240

/* One boot for the objects named in `list` (one argument each, the modules of a program
 * joined with "+"). The script's own exit status says whether every load and run went
 * well, which the files tell us probe by probe; 2 is a boot or log in that failed. */
static int run_session(const arglist *list)
{
    const char **argv;
    runcmd_io rio;
    size_t at = 0;
    size_t n = 4;
    int status;

    if (list->used == 0)
    {
        return 0;
    }
    while (at < list->used)
    {
        n++;
        at += strlen(list->text + at) + 1;
    }
    argv = (const char **)malloc((n + 1) * sizeof *argv);
    if (argv == NULL)
    {
        return 1;
    }
    n = 0;
    argv[n++] = "bash";
    argv[n++] = E2E100_SCRIPT;
    argv[n++] = "--batch";
    argv[n++] = E2E100_WORK_DIR "/run";
    for (at = 0; at < list->used; at += strlen(list->text + at) + 1)
    {
        argv[n++] = list->text + at;
    }
    argv[n] = NULL;
    memset(&rio, 0, sizeof rio);
    rio.out_path = E2E100_WORK_DIR "/session.log";
    rio.append_out = 1;
    rio.err_to_out = 1;
    rio.env_assign = "ORACLE_NO_LISTS=1";
    status = runcmd(argv, &rio);
    free(argv);
    /* 2 is a boot or log in that failed; any other status of the script is judged by the
     * files, probe by probe */
    return (status == -1 || EXITED_WITH(status, 2)) ? 1 : 0;
}

/* Probe i of those that are loaded and run: the must lists, then the open lists.
 * Returns NULL behind the last one. */
static const char *loaded_probe(size_t i, int *is_open)
{
    if (only_count > 0)
    {
        *is_open = 0;
        return i < only_count ? only_name[i] : NULL;
    }
    size_t nmust = sizeof must / sizeof must[0];
    size_t nopen = sizeof open_d1 / sizeof open_d1[0];
    size_t nobj = load_all ? sizeof must_object / sizeof must_object[0] : 0;
    size_t nopn = load_all ? sizeof open_object / sizeof open_object[0] : 0;
    while (nopen > 0 && open_d1[nopen - 1] == NULL)
    {
        nopen--; /* the NULL that ends the list */
    }
    while (nopn > 0 && open_object[nopn - 1] == NULL)
    {
        nopn--; /* the NULL that ends the list */
    }
    *is_open = i >= nmust + nobj;
    if (i < nmust)
    {
        return must[i];
    }
    if (i < nmust + nobj)
    {
        return must_object[i - nmust];
    }
    if (i < nmust + nobj + nopen)
    {
        return open_d1[i - nmust - nobj];
    }
    if (i < nmust + nobj + nopen + nopn)
    {
        return open_object[i - nmust - nobj - nopen];
    }
    return NULL;
}

/* Removes the work directory's run folder and session log, then makes the run folder again. */
static void prepare_work_dir(void)
{
    const char *rm_argv[5];
    const char *mkdir_argv[4];
    rm_argv[0] = "rm";
    rm_argv[1] = "-rf";
    rm_argv[2] = E2E100_WORK_DIR "/run";
    rm_argv[3] = E2E100_WORK_DIR "/session.log";
    rm_argv[4] = NULL;
    mkdir_argv[0] = "mkdir";
    mkdir_argv[1] = "-p";
    mkdir_argv[2] = E2E100_WORK_DIR "/run";
    mkdir_argv[3] = NULL;
    if (runcmd(rm_argv, NULL) == 0)
    {
        (void)runcmd(mkdir_argv, NULL);
    }
}

/* Adds the object arguments of one built program (ours, then the real one) to the session list;
 * starts a new boot first when the list is full or a module is in the session already.
 * Returns 0, or 1 after a message when the list or an argument has no room. */
static int queue_program(const char *name, arglist *list, int *in_list, int *session_failed)
{
    /* ours, then the real one; the modules of a program joined with "+" */
    char mod[64];
    char nxt[64];
    int k;
    int side;
    int modules = 0;
    while (module_of(name, modules, mod))
    {
        modules++;
    }
    /* a module that is in the session already (the chat library module is part of
     * the server and of the test program) would be a second source with the same
     * name: the oracle refuses that ("two sources with the name OCHATLIB"), so
     * such a program starts a new boot */
    int clash = 0;
    for (k = 0; module_of(name, k, mod); k++)
    {
        char key[80];
        snprintf(key, sizeof key, "/O%s.BRF", mod);
        if (list_has(list, key))
        {
            clash = 1;
        }
    }
    if (*in_list + 2 * modules > SESSION_MAX || clash)
    {
        *session_failed |= run_session(list) != 0;
        list->used = 0;
        *in_list = 0;
    }
    *in_list += 2 * modules;
    for (side = 0; side < 2; side++)
    {
        /* one argument: the objects of the modules joined with "+", then the
         * libraries of the program */
        char arg[1024];
        size_t arg_len = 0;
        arg[0] = '\0';
        for (k = 0; module_of(name, k, mod); k++)
        {
            int n = snprintf(arg + arg_len, sizeof arg - arg_len,
                             "%s" E2E100_WORK_DIR "/%c%s.BRF%s", k == 0 ? "" : "+",
                             side == 0 ? 'O' : 'R', mod,
                             module_of(name, k + 1, nxt) ? "" : libs_of(name));
            if (n < 0 || (size_t)n >= sizeof arg - arg_len)
            {
                puts("e2e_nd100: FAILED - an object argument longer than its buffer");
                return 1;
            }
            arg_len += (size_t)n;
        }
        if (append(list, arg) != 0)
        {
            puts("e2e_nd100: FAILED - more objects than the list of the "
                 "session has room for (`list` in e2e_nd100.c)");
            return 1;
        }
    }
    return 0;
}

/* 1 when report_loaded would print FAIL for this checked result. */
static int loaded_fails(const result *r, int is_open)
{
    int same = r->brf_same && r->prog_same;
    return !r->built || !r->ran || !r->output_same || (!is_open && !same) || (is_open && same);
}

/* THE SHELL LANE (the default, not with E2E100_SHELL=0): the oracle ran the session in nd100x shell mode
 * (tools/oracle/planc100-oracle.sh ORACLE_SHELL=1), with its own fallback to SINTRAN for a
 * run that stopped on anything but MON 0B. A probe that FAILS after that is run again on the
 * SINTRAN lane before it is reported (docs/measurements/shell-mode-oracle-2026-12-11.md 5.2):
 * the same failure there is a fault of ours; a pass there is a difference of the shell, written
 * into run/shell-fallback.tsv for the sintranx session, and the probe counts by its SINTRAN
 * result. Returns 1 when the SINTRAN session could not be run. */
static int shell_rerun(size_t total, result *res, unsigned char *rerun)
{
    static arglist again;
    static char shell_note[MAX_PROBES][400];
    int in_again = 0;
    int failed = 0;
    int n = 0;
    size_t i;
    int is_open = 0;
    FILE *tsv;
    again.used = 0;
    for (i = 0; i < total; i++)
    {
        const char *name = loaded_probe(i, &is_open);
        result r = res[i];
        rerun[i] = 0;
        if (!r.built)
        {
            continue;
        }
        check_run(name, &r);
        if (loaded_fails(&r, is_open))
        {
            rerun[i] = 1;
            snprintf(shell_note[i], sizeof shell_note[i], "%s", r.note[0] ? r.note : "fails");
            if (queue_program(name, &again, &in_again, &failed) != 0)
            {
                return 1;
            }
            n++;
        }
    }
    if (n == 0)
    {
        return 0;
    }
    printf("e2e_nd100: %d probes failed in the shell lane; run again on SINTRAN\n", n);
    fflush(stdout);
#ifdef _WIN32
    (void)_putenv("ORACLE_SHELL=0");
#else
    setenv("ORACLE_SHELL", "0", 1);
#endif
    failed |= run_session(&again) != 0;
    if (failed)
    {
        return 1;
    }
    tsv = fopen(E2E100_WORK_DIR "/run/shell-fallback.tsv", "a");
    for (i = 0; i < total; i++)
    {
        const char *name = loaded_probe(i, &is_open);
        result r = res[i];
        int sintran_fails;
        if (!rerun[i])
        {
            continue;
        }
        check_run(name, &r);
        sintran_fails = loaded_fails(&r, is_open);
        printf("shell %-8s failed in the shell (%s); on SINTRAN it %s\n", name, shell_note[i],
               sintran_fails ? "fails too: a fault of ours" : "passes: a shell difference");
        if (tsv != NULL && !sintran_fails)
        {
            /* the columns of tools/oracle/shell100.py tsv_line: probe, step, call, call name,
             * what nd100x printed, shell result vs SINTRAN result */
            fprintf(tsv, "%s\tresult\t-\t-\tended with MON 0B\tshell: %s; SINTRAN: passes\n", name,
                    shell_note[i]);
        }
    }
    if (tsv != NULL)
    {
        fclose(tsv);
    }
    return 0;
}

/* Checks and prints the result line of every loaded probe after the session ran. */
static void report_loaded(size_t total, result *res, int *failed, int *matched, int *still_open)
{
    size_t i;
    int is_open = 0;
    for (i = 0; i < total; i++)
    {
        const char *name = loaded_probe(i, &is_open);
        result *r = &res[i];
        int same;
        if (r->built)
        {
            check_run(name, r);
        }
        same = r->brf_same && r->prog_same;
        /* the FAIL branches below are the cases of loaded_fails */
        if (!r->built || !r->ran || !r->output_same)
        {
            printf("FAIL  %-8s %s\n", name, r->note);
            (*failed)++;
        }
        else if (!is_open && !same)
        {
            printf("FAIL  %-8s runs and prints the right text, but: %s\n", name, r->note);
            (*failed)++;
        }
        else if (is_open && same)
        {
            printf("FAIL  %-8s is on the open list and now matches the real object and "
                   "program file: move it to the must list\n",
                   name);
            (*failed)++;
        }
        else if (is_open)
        {
            printf("open  %-8s runs and prints the right text; object %s, program file %s "
                   "(BUGS.md nd100 %s)\n",
                   name, r->brf_same ? "same" : "differs", r->prog_same ? "same" : "differs",
                   open_cause(name));
            (*still_open)++;
        }
        else
        {
            printf("ok    %-8s object and program file are the real compiler's, byte for "
                   "byte; prints the same\n",
                   name);
            (*matched)++;
        }
    }
}

/* The designed probes at object level (those not loaded in the session). */
static void report_designed_objects(const char *as, int *failed)
{
    size_t i;
    size_t nobj = sizeof must_object / sizeof must_object[0];
    size_t nopn = sizeof open_object / sizeof open_object[0];
    int same_objects = 0;
    int open_objects = 0;
    while (nopn > 0 && open_object[nopn - 1] == NULL)
    {
        nopn--; /* the NULL that ends the list */
    }
    for (i = 0; i < nobj + nopn; i++)
    {
        const char *name = i < nobj ? must_object[i] : open_object[i - nobj];
        result r;
        memset(&r, 0, sizeof r);
        build(name, as, &r);
        if (!r.built || (i < nobj && !r.brf_same))
        {
            printf("FAIL  %-8s %s\n", name, r.note);
            (*failed)++;
        }
        else if (i >= nobj && r.brf_same)
        {
            printf("FAIL  %-8s is on the open list and its object now matches the real "
                   "one: move it to must_object\n",
                   name);
            (*failed)++;
        }
        else if (i >= nobj)
        {
            printf("open  %-8s object differs (BUGS.md nd100 %s)\n", name, open_cause(name));
            open_objects++;
        }
        else
        {
            same_objects++;
        }
    }
    printf("e2e_nd100: %d of %" PRIu64 " designed probes have the real compiler's object (not "
           "loaded: set E2E100_LOAD_ALL for that); %d open\n",
           same_objects, (uint64_t)nobj, open_objects);
}

/* The real programs that are only compared as objects (object_only). */
static void report_object_only(const char *as, int *failed)
{
    size_t i;
    for (i = 0; i < sizeof object_only / sizeof object_only[0]; i++)
    {
        result r;
        memset(&r, 0, sizeof r);
        build(object_only[i], as, &r);
        if (!r.built || !r.brf_same)
        {
            printf("FAIL  %-8s %s\n", object_only[i], r.note);
            (*failed)++;
        }
        else
        {
            printf("ok    %-8s object is the real compiler's, word for word (compared as "
                   "an object: not loaded)\n",
                   object_only[i]);
        }
    }
}

/* ndchat's current sources (ndchat_object), with their own folders (ndchat_set). */
static void report_ndchat_object(const char *as, int *failed)
{
    size_t i;
    g_set = &ndchat_set;
    for (i = 0; i < sizeof ndchat_object / sizeof ndchat_object[0]; i++)
    {
        result r;
        memset(&r, 0, sizeof r);
        build(ndchat_object[i], as, &r);
        if (!r.built || !r.brf_same)
        {
            printf("FAIL  ndchat %-8s %s\n", ndchat_object[i], r.note);
            (*failed)++;
        }
        else
        {
            printf("ok    ndchat %-8s object is the real compiler's, word for word (compared as "
                   "an object: not loaded)\n",
                   ndchat_object[i]);
        }
    }
    g_set = &probe_set;
}

/* The real programs that are open (open_object_only). */
static void report_open_object_only(const char *as, int *failed, int *still_open)
{
    size_t i;
    for (i = 0; i < sizeof open_object_only / sizeof open_object_only[0]; i++)
    {
        result r;
        if (open_object_only[i] == NULL)
        {
            continue;
        }
        memset(&r, 0, sizeof r);
        build(open_object_only[i], as, &r);
        if (!r.built)
        {
            printf("FAIL  %-8s %s\n", open_object_only[i], r.note);
            (*failed)++;
        }
        else if (r.brf_same)
        {
            printf("FAIL  %-8s is on the open list and its object now matches the real "
                   "one: move it to object_only\n",
                   open_object_only[i]);
            (*failed)++;
        }
        else
        {
            printf("open  %-8s compiles; %s (BUGS.md nd100 %s)\n", open_object_only[i], r.note,
                   open_cause(open_object_only[i]));
            (*still_open)++;
        }
    }
}

int main(void)
{
    /* 1988-06-08 12:00 UTC, the day the real objects of DT01 to DT03 were made on: the
     * pack of the oracle machine holds that date (tests/oracle100/DT01) */
#ifdef _WIN32
    (void)_putenv("SOURCE_DATE_EPOCH=581774400"); /* Windows has no setenv */
#else
    setenv("SOURCE_DATE_EPOCH", "581774400", 1);
#endif
    const char *as = getenv("ND100_AS");
    size_t i;
    size_t total = 0;
    int is_open = 0;
    result res[MAX_PROBES];
    static arglist list; /* two paths for every module of every probe */
    int in_list = 0;     /* objects in `list`; SESSION_MAX */
    const char *ndtool = getenv("NDTOOL");
    int session_failed = 0;
    int failed = 0;
    int matched = 0;
    int still_open = 0;
    int shell_lane;
    static unsigned char rerun[MAX_PROBES]; /* shell_rerun: probe ran again on SINTRAN */

    if (as == NULL || as[0] == 0)
    {
        as = "nd100-as";
    }
    if (getenv("ND100X") == NULL || getenv("ND100_IMAGE") == NULL)
    {
        puts("e2e_nd100: NOT RUN - set ND100X (the nd100x binary) and ND100_IMAGE (a pack "
             "image with SINTRAN, BRF-LINKER-C01 and PLANC-1BANK-F00; "
             "tools/oracle/README-ND100.md)");
        return NOT_RUN;
    }
    if (ndtool == NULL || ndtool[0] == '\0')
    {
        ndtool = "ndtool";
    }
    if (!have_program(as) || !have_program("bash") || !have_program(ndtool))
    {
        puts("e2e_nd100: NOT RUN - nd100-as (ND100_AS), ndtool (NDTOOL) or bash was not found");
        return NOT_RUN;
    }
    load_all = getenv("E2E100_LOAD_ALL") != NULL;
    /* the session runs in the oracle's shell lane (shell_rerun) unless E2E100_SHELL=0
     * (the shell lane is the default from 2026-12-11, shell-mode-oracle section 9) */
    shell_lane = getenv("E2E100_SHELL") == NULL || strcmp(getenv("E2E100_SHELL"), "0") != 0;
#ifdef _WIN32
    (void)_putenv(shell_lane ? "ORACLE_SHELL=1" : "ORACLE_SHELL=0");
#else
    setenv("ORACLE_SHELL", shell_lane ? "1" : "0", 1);
#endif
    if (getenv("E2E100_ONLY") != NULL)
    {
        char *tok;
        snprintf(only_text, sizeof only_text, "%s", getenv("E2E100_ONLY"));
        for (tok = strtok(only_text, ":"); tok != NULL && only_count < 64; tok = strtok(NULL, ":"))
        {
            only_name[only_count++] = tok;
        }
    }
    while (loaded_probe(total, &is_open) != NULL)
    {
        total++;
    }
    if (total > MAX_PROBES)
    {
        puts("e2e_nd100: FAILED - more probes than MAX_PROBES");
        return 1;
    }
    memset(res, 0, sizeof res);
    prepare_work_dir();
    for (i = 0; i < total; i++)
    {
        const char *name = loaded_probe(i, &is_open);
        build(name, as, &res[i]);
        if (res[i].built && queue_program(name, &list, &in_list, &session_failed) != 0)
        {
            return 1;
        }
    }
    /* the last boot (the only one of a run without E2E100_LOAD_ALL: SESSION_MAX) */
    session_failed |= run_session(&list) != 0;
    if (session_failed)
    {
        puts("e2e_nd100: FAILED - the session with the real BRF-LINKER could not be run "
             "(see session.log in the work directory)");
        return 1;
    }
    if (shell_lane && shell_rerun(total, res, rerun) != 0)
    {
        puts("e2e_nd100: FAILED - the SINTRAN session for the probes that failed in the shell "
             "lane could not be run (see session.log in the work directory)");
        return 1;
    }
    report_loaded(total, res, &failed, &matched, &still_open);
    /* ndchat's current sources are compared at object level in every run, E2E100_ONLY too:
     * five compiles, no boot */
    report_ndchat_object(as, &failed);
    /* the designed probes at object level (those not loaded above) */
    if (only_count > 0)
    {
        printf("e2e_nd100: %d of %" PRIu64 " probes match (E2E100_ONLY); %d failed\n", matched,
               (uint64_t)total, failed);
        return failed ? 1 : 0;
    }
    if (!load_all)
    {
        report_designed_objects(as, &failed);
    }
    report_object_only(as, &failed);
    report_open_object_only(as, &failed, &still_open);
    printf("e2e_nd100: %d of %" PRIu64 " probes match the real object and program file; %d open "
           "(not counted as passed); %d failed\n",
           matched, (uint64_t)total, still_open, failed);
    return failed ? 1 : 0;
}
