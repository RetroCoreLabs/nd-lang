/*
 * e2e_host.c - the gate of the host path: PLANC source in, text on standard output out.
 *
 * For every program in the list below:
 *
 *   1. planc --emit c   PLANC source      -> C text            (this repository)
 *   2. the C compiler    C text + libplanc -> a program         (the compiler CMake found)
 *   3. the program is run on this machine
 *   4. what it printed is compared, byte for byte, with NAME.out beside the source:
 *      what the same source printed when the REAL PLANC-500 compiler and the REAL ND
 *      Linker built it and it ran on the ND-500 (tools/oracle/planc500-oracle.sh).
 *
 * The list is the one of src/ndtools/ndlink/tests/e2e_nd500.c - the programs that run on the
 * ND-500 path - and the probes of the host path itself (tests/host/probes), which ask
 * the real machine about arithmetic and OUTPUT formats.
 *
 * HOW THE TEXTS ARE COMPARED
 *   NAME.out was cut out of the emulator's log by the oracle harness: every carriage
 *   return taken out, and one line end after the program's last character - the
 *   emulator's shell prints "\n-- program exited" when the program has ended. So here:
 *   every carriage return is taken out of what our program printed, and one line feed
 *   is added at its end. Nothing else is changed.
 *   (docs/host/measurements.md 6.) WHAT THIS HIDES: a carriage return our program
 *   prints too many or too few is not seen, and the byte 0 never reaches the file at
 *   all - the runtime's terminal does not write it (src/planc/runtime/planc_io.c planc_outbt;
 *   emulator only). The line feed added here is the emulator shell's, not the
 *   program's: do not "fix" a failing probe by making the runtime print it.
 *
 * WHAT A PASS PROVES AND WHAT IT DOES NOT
 *   The .out files came from nd500x. For arithmetic and OUTPUT the values are backed by
 *   the manuals where docs/host/measurements.md names a line, and are "emulator only"
 *   where it says so. For the monitor calls of BE29 the emulator's monitor is ndmonlib,
 *   the same handlers the native program runs: a pass there proves #MON_P, not the
 *   monitor (docs/host/ndmonlib-review.md section 10).
 *
 * e2e_host_g (E2E_PLANC_G): the same programs and the same .out files with planc -g, the C
 *   text with its #line lines (src/planc/be-c/emit_c.h, c_emit_lines), built with the C
 *   compiler's -g: the lines must change nothing of what the program prints.
 *
 * HOW LONG IT TAKES: about 8 minutes on a build tree on a Windows disk seen from WSL,
 *   since libplanc.a holds ndmonlib; it took about 70 seconds before (BUGS.md H5, open).
 *
 * Needs nothing from outside: the paths of planc, the C compiler, the runtime library
 * and the probes are compile definitions (tests/host/CMakeLists.txt).
 *
 * Exit status: 0 every program printed the right text; 1 at least one did not, or was
 * refused by the host back end (it is named, with the reason planc gave). A program
 * that is refused is a failure: nothing is skipped and no number of failures is let
 * through.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "runcmd.h"
#include "tmproot.h"

/* The exit status of a program the runtime stopped with PROTECT VIOLATION
 * (PLANC_EXIT_PROTECT in src/planc/runtime/planc_rt.h; this test does not include the runtime). */
#define PLANC_EXIT_PROTECT 4

typedef struct
{
    const char *path;  /* under the probe directory, without the file type */
    int own_include;   /* planc gets "-I <directory of the probe>" (BE29: the
                                names file of MONITOR_CALL lies beside it) */
    int host_probe;    /* it lies in tests/host/probes */
    const char *date;  /* the tutorial mode: SOURCE_DATE_EPOCH for $DATE (MANIFEST,
                               date=N; BUGS.md B6), or NULL */
    const char *open;  /* the tutorial mode: the cause in tests/tutorial/HOST-OPEN, or
                               NULL */
    const char *input; /* the tutorial mode: the line the program reads from the
                               terminal (MANIFEST, input=TEXT), or NULL */
} program;

#define P(path) {path, 0, 0, NULL, NULL, NULL}
#define H(path) {path, 0, 1, NULL, NULL, NULL}

/* How a program that fails is named: "FAILED " - or, in the tutorial mode, "open   " for
 * one tests/tutorial/HOST-OPEN names. */
static const char *fail_word = "FAILED ";

/* be/BE08 and its family are in the list since 2026-10-14 (PLAN.md A4). The real compiler
 * prints 300 there: for `u1 =: w` it writes `W1 =: w` with W1 still holding 300 (its
 * register memory). The owner decided (PLAN.md Q21) that the host prints 300 too; the C
 * back end gets it from the facts of the ND-500 back end's register memory
 * (docs/host/register-memory-on-host.md). RM07, PT01, PL01, FL04 and CS08 follow with
 * PLAN.md todos A5 to A9. The decision of 2026-10-12 that kept the host on 44 is replaced.
 *
 * MUST STAY IN STEP with the list in src/ndtools/ndlink/tests/e2e_nd500.c: a probe added there
 * belongs here too, or this comment must say why not. Not in either list: a probe with
 * a diagnostic (the harness makes no .out for it) and the probes that print a REAL
 * through `**` on a REAL (BUGS.md H21). Here and not there: the probes of INPUT of a REAL
 * (RX03, RX05, RX20 to RX23; RX04 is refused as RA03), with the line each one reads. BE29 needs the names file of MONITOR_CALL beside it (own_include); unlike the
 * ND-500 test it needs no library from outside, so here it always runs. */
static const program programs[] = {
    P("be/BE01"),
    P("be/BE02"),
    P("be/BE03"),
    P("be/BE04"),
    P("be/BE05"),
    P("be/BE06"),
    P("be/BE07"),
    /* the real compiler's register memory, copied through the facts of the ND-500 back
     * end (docs/host/register-memory-on-host.md; PLAN.md A4): a register stored into a
     * narrow data-element that is never negative is read back whole */
    P("be/BE08"),
    P("be/BE08A"),
    P("be/BE08B"),
    P("be/BE08C"),
    P("be/BE08D"),
    P("be/BE08E"),
    P("be/BE08F"),
    P("be/BE08G"),
    P("be/BE08H"),
    P("be/BE08I"),
    P("be/BE08J"),
    P("be/BE08K"),
    P("be/BE08L"),
    P("be/BE08M"),
    P("be/BE08N"),
    P("be/BE08O"),
    P("be/BE08P"),
    P("be/BE08Q"),
    P("be/BE08R"),
    /* ... and a copy of a data-element written as W STZ / W SET1 from "last stored with 0
     * / 1" after an operation in place changed it (PLAN.md A5; byte-differences 30) */
    P("be/RM07"),
    P("be/RM07A"),
    P("be/RM07B"),
    P("be/RM07C"),
    P("be/RM07D"),
    P("be/RM07E"),
    P("be/RM07F"),
    P("be/RM07G"),
    /* ... and a store through a pointer that forgets nothing: a data-element read from the
     * register that held it before the store (PLAN.md A6, A7; byte-differences 31) */
    P("be/PT01"),
    P("be/PT02"),
    P("be/PT03"),
    P("be/PL01"),
    P("be/PL02"),
    P("be/PL03"),
    P("be/PL04"),
    P("be/PL05"),
    /* ... and a part result that waits in a frame word a handler uses for its own part
     * result (PLAN.md A8; byte-differences 32) */
    P("be/FL01"),
    P("be/FL02"),
    P("be/FL03"),
    P("be/FL04"),
    P("be/FL05"),
    P("be/BE09"),
    P("be/BE10"),
    P("be/BE11"),
    P("be/BE12"),
    P("be/BE13"),
    P("be/BE14"),
    P("be/BE15"),
    P("be/BE16"),
    P("be/BE17"),
    P("be/BE18"),
    P("be/BE19"),
    P("be/BE20"),
    P("be/BE21"),
    P("be/BE22"),
    P("be/BE23"),
    P("be/BE24"),
    P("be/BE26"),
    P("be/BE27"),
    P("be/BE28"),
    {"be/BE29", 1, 0, NULL, NULL, NULL},
    /* the file standard routines (OPEN, CLOSE, FILESIZE, BLOCKSIZE, random OUTPUT and INPUT:
     * src/planc/runtime/planc_filelib.c). The .out files are nd500x's (first run). H01 to H07 delete
     * their own file first, by the name GUEST/NAME: ndmonlib's DeleteFile resolves a name
     * against the current directory, so only here (root ".", user GUEST) does it find the
     * file, and these seven are NOT in e2e_nd500 (BUGS.md B10 part 4). The file number is
     * not printed (65 on nd500x, 64 in ndmonlib on its own). */
    {"filelib/H01", 1, 0, NULL, NULL, NULL},
    {"filelib/H02", 1, 0, NULL, NULL, NULL},
    {"filelib/H03", 1, 0, NULL, NULL, NULL},
    {"filelib/H04", 1, 0, NULL, NULL, NULL},
    {"filelib/H05", 1, 0, NULL, NULL, NULL},
    {"filelib/H06", 1, 0, NULL, NULL, NULL},
    {"filelib/H07", 1, 0, NULL, NULL, NULL},
    /* the sources of tutorial T1905 and T1907 with nd500x's output (the tutorial .out is
     * SINTRAN III's: BUGS.md B10 part 2) */
    {"filelib/H08", 1, 0, NULL, NULL, NULL},
    {"filelib/H09", 1, 0, NULL, NULL, NULL},
    P("be/BE33"),
    P("be/BE35"),
    /* an array of three dimensions, indexed and read through an equivalence (probe DA3D,
     * the output of the real PLANC-500 G; BUGS.md P5 item 1) */
    P("be/DA3D"),
    P("dcl/DCL01"),
    P("dcl/DCL02"),
    P("dcl/DCL04"),
    P("dcl/DCL07"),
    /* one number over another of another type or size: the bytes read and written with the
     * equivalence's own type (DCL09, EQR1 to EQR3; the real PLANC-500 G's output) */
    P("dcl/DCL09"),
    P("dcl/EQR1"),
    P("dcl/EQR2"),
    P("dcl/EQR3"),
    P("dcl/DCL10"),
    P("dcl/DCL13"),
    P("dcl/DCL15"),
    P("dcl/DCL17"),
    P("dcl/DCL18"),
    P("dcl/DCL19"),
    P("dcl/DCL30"),
    P("exp/EXP01"),
    P("exp/EXP02"),
    P("exp/EXP03"),
    P("exp/EXP04"),
    P("exp/EXP06"),
    P("exp/EXP08"),
    P("exp/EXP09"),
    P("exp/EXP10"),
    P("gen/GEN03"),
    P("gen/GEN04"),
    P("gen/GEN05"),
    P("gen/GEN07"),
    P("gen/GEN08"),
    P("gen/GEN09"),
    P("gen/GEN10"),
    P("gen/GEN11"),
    P("gen/GEN12"),
    P("gen/GEN13"),
    P("gen/GEN14"),
    P("gen/GEN15"),
    P("gen/GEN16"),
    P("gen/GEN17"),
    P("gen/GEN18"),
    P("gen/GEN19"),
    P("gen/GEN20"),
    P("gen/GEN22"),
    P("gen/GEN27"),
    P("gen/GEN30"),
    P("gen/GEN31"),
    P("gen/GEN32"),
    P("gen/GEN33"),
    P("gen/GEN34"),
    P("gen/GEN35"),
    P("kw/KW01"),
    P("kw/KW02"),
    P("kw/KW21"),
    P("kw/KW27"),
    P("kw/KW29"),
    P("kw/KW30"),
    P("kw/KW40"),
    P("kw/KW41"),
    P("lex/LEX13"),
    P("lex/LEX14"),
    P("lex/LEX17"),
    P("lex/LEX18"),
    P("lex/LEX19"),
    P("lex/LEX22"),
    P("lex/LEX28"),
    P("lex/LEX29"),
    P("lex/LEX30"),
    P("lex/LEX34"),
    P("lex/LEX35"),
    P("lex/LEX36"),
    P("lex/LEX37"),
    P("lex/LEX38"),
    P("lex/LEX42"),
    P("lex/LEX43"),
    P("lex/LEX45"),
    P("lex/LEX59"),
    P("lex/LEX79"),
    P("lex/LEX80"),
    P("lex/LEX85"),
    P("lex/LEX86"),
    P("lex/LEX90"),
    P("pre/PRE03"),
    P("pre/PRE06"),
    P("pre/MAC06"),
    P("pre/MAC07"),
    P("pre/MAC08"),
    P("pre/MAC13"),
    P("pre/MAC16"),
    P("pre/MAC20"),
    P("pre/MAC22"),
    P("pre/MAC23"),
    P("pre/MAC26"),
    P("exp/USE01"),
    P("exp/USE02"),
    P("exp/USE06"),
    P("traps/TRAP1"),
    P("traps/TRAP2"),
    P("traps/TRAP3"),
    P("be/BE36"),
    P("be/BE37"),
    P("be/BE38"),
    P("be/BE39"),
    P("be/BE40"),
    P("be/BE41"),
    P("be/BE42"),
    /* packing by bits (src/planc/be-c/packed.inc): components of some bits of a RECORD PACKED
     * and elements of a BOOLEAN ARRAY PACKED - the six the ND-500 test runs */
    P("dcl/PKR01"),
    P("dcl/PKR03"),
    P("be/PKR06"),
    P("be/PKR07"),
    P("be/PKA01"), /* BYTES over a row of bits, D8 */
    P("be/PKA02"),
    P("be/PKA03"),
    /* ... and the four that came after them. dcl/PKR05 and dcl/PKR08 to PKR11 are in
     * the list since card R8: where a component of a packed record declared "= another"
     * lies is the real compiler's place now, in the front end, so the host program
     * prints what the real ND-500 program prints (BUGS.md A18) */
    P("dcl/PKR05"),
    P("dcl/PKR08"),
    P("dcl/PKR09"),
    P("dcl/PKR10"),
    P("dcl/PKR11"),
    /* start values with lists inside lists (BUGS.md T5): made in the front end, so the
     * host program has the same data */
    P("dcl/SV01"),
    /* SUCC and PRED, FORCE of a word to an enumeration, FOR IN REVERSE over a list
     * (BUGS.md T2, T3, T4): all three are made in the front end */
    P("be/SU01"),
    /* the value of OUTPUT and INPUT (BUGS.md T1): the number of characters the host
     * runtime's #UTI4 and #UTBY give back; INPUT through #INI4 and #INBY, read from the
     * real library (src/planc/runtime/planc_io.c). be/IN01 and be/IN02 read with no line typed for
     * them: the runner closes the input, and the read gets the end of the input, on the
     * host and under nd500x alike (BUGS.md H16, P12, PLAN.md Q22) */
    P("be/SU02"),
    P("be/IN01"),
    P("be/IN02"),
    /* INLINE routines: the body in place of every call (PLAN.md K6;
     * docs/measurements/inline-code-2026-12-13.md) */
    P("be/IL01"),
    P("be/IL02"),
    P("be/IL03"),
    P("be/IL04"),
    P("be/IL05"),
    P("be/IL06"),
    /* one row of an array of BYTES as a text (BUGS.md T15) */
    P("be/BR01"),
    P("be/BR02"),
    /* a text into a part of a BYTES and into a BYTES component of a record (BUGS.md T6,
     * H15; PLAN.md A19) */
    P("be/TM01"),
    P("be/TM02"),
    P("be/TM03"),
    /* two BYTES compared as a whole: BY SCOPA (BUGS.md T8; PLAN.md A20) */
    P("be/TR01"),
    /* the byte after a format text: #GETNO takes a digit there (BUGS.md A9; PLAN.md A13) */
    P("be/FM01"),
    /* FOR over the members of a set; CONVERT of an enumeration (BUGS.md T9) */
    P("be/FS01"),
    P("be/CV01"),
    P("be/FS02"),
    P("be/RQ02"),
    /* records compared as a whole behind a pointer, as parameters and as elements; a row of
     * BYTES as a BYTES parameter (BUGS.md T8, T15; PLAN.md D2, D5) */
    P("be/RK02"),
    P("be/RK03"),
    P("be/RK04"),
    P("be/RK05"),
    P("be/RK06"),
    P("be/RK07"),
    P("be/RK08"),
    P("be/RK09"),
    P("be/RK10"),
    P("be/RK11"),
    P("be/RK12"),
    P("be/RK13"),
    P("be/RK14"),
    P("be/RK15"),
    P("be/RK16"),
    P("be/RK17"),
    P("be/RK18"),
    P("be/RK19"),
    P("be/RK20"),
    P("be/RK21"),
    P("be/RK22"),
    /* IF NOT on a set relation inside AND and OR (SQ28) */
    P("dcl/SQ28"),
    P("be/RW01"),
    /* ADDR of an element or a component in the forms PLAN.md D11 measured */
    P("be/AE10"),
    P("be/AE11"),
    P("be/AE12"),
    P("be/AE13"),
    P("be/AE14"),
    P("be/AE15"),
    P("be/AE16"),
    P("be/AE18"),
    P("be/AE20"),
    P("be/AE17"),
    P("be/AE19"),
    P("be/AE21"),
    P("be/AE22"),
    /* D14: one constant index of a two-dimensional array */
    P("be/MX01"),
    P("be/MX02"),
    P("be/MX03"),
    /* D13: an IF over a body of more than 32767 bytes, not taken (probe MJ01) */
    P("be/MJ01"),
    /* D6, D7: components of some bits in a local record, behind a pointer and in an element.
     * PKV01 to PKV06 and PKV25 to PKV28 (++ and -- and WRITE parameters) are not here: the
     * host back end refuses them by name (BUGS.md A2) */
    P("be/PKV07"),
    P("be/PKV08"),
    P("be/PKV09"),
    P("be/PKV10"),
    P("be/PKV11"),
    P("be/PKV12"),
    P("be/PKV13"),
    P("be/PKV14"),
    P("be/PKV15"),
    P("be/PKV16"),
    P("be/PKV17"),
    P("be/PKV18"),
    P("be/PKV19"),
    P("be/PKV20"),
    P("be/PKV21"),
    P("be/PKV22"),
    P("be/PKV23"),
    P("be/PKV24"),
    P("be/PKV30"),
    P("be/PKV31"),
    P("be/PKV32"),
    /* 32-bit REAL on the host (BUGS.md B3, B4): the ND-500's own float arithmetic of
     * src/planc/runtime/planc_real.c and the output routine #UTRE of src/planc/runtime/planc_real_out.c print
     * what the real program printed. The same programs as src/ndtools/ndlink/tests/e2e_nd500.c. */
    P("real/RL12"),
    P("real/RP01"),
    P("real/RP02"),
    P("real/RP03"),
    P("real/RP04"),
    P("real/RP05"),
    P("real/RA01"),
    P("real/RA02"),
    /* not here: RA03 (a WRITE argument that is an array element: refused for every type,
     * docs/host/design.md 8) and RX01 (`**` on a REAL, BUGS.md H21) */
    P("real/RX02"),
    /* inline assembly ($*) carried out on the host on copies of W1..W4 (src/planc/be-c/emit_c.c
     * gen_asm, PLAN.md A18): every probe of tests/oracle/pre with a real output whose
     * instructions the host builds; the rest is refused by name (BUGS.md A1) */
    P("pre/ASB01"), P("pre/ASB07"), P("pre/ASC01"), P("pre/ASC02"), P("pre/ASE01"), P("pre/ASE02"),
    P("pre/ASE03"), P("pre/ASE04"), P("pre/ASE05"), P("pre/ASE06"), P("pre/ASE07"), P("pre/ASE08"),
    P("pre/ASE09"), P("pre/ASE10"), P("pre/ASE11"), P("pre/ASE12"), P("pre/ASE13"), P("pre/ASE14"),
    P("pre/ASE15"), P("pre/ASE16"), P("pre/ASE17"), P("pre/ASE18"), P("pre/ASE19"), P("pre/ASE20"),
    P("pre/ASE21"), P("pre/ASE22"), P("pre/ASE23"), P("pre/ASE24"), P("pre/ASE25"), P("pre/ASE26"),
    P("pre/ASE27"), P("pre/ASE28"), P("pre/ASE29"), P("pre/ASE30"), P("pre/ASE54"), P("pre/ASE55"),
    P("pre/ASE56"), P("pre/ASE57"), P("pre/ASM1"), P("pre/ASM3"), P("pre/ASM6"), P("pre/ASM7"),
    P("pre/ASM9"), P("pre/ASM10"), P("pre/ASM11"), P("pre/ASM12"), P("pre/ASM16"), P("pre/ASM17"),
    P("pre/ASM18"), P("pre/ASM19"), P("pre/ASM20"), P("pre/ASM22"), P("pre/ASM23"), P("pre/ASM24"),
    P("pre/ASM25"), P("pre/ASM26"), P("pre/ASM27"), P("pre/ASM28"), P("pre/ASM30"), P("pre/ASM33"),
    P("pre/ASM34"), P("pre/ASM41"), P("pre/ASM43"), P("pre/ASM44"), P("pre/ASM45"), P("pre/ASM46"),
    P("pre/ASM47"), P("pre/ASM48"), P("pre/ASM55"), P("pre/ASM58"), P("pre/ASM59"), P("pre/ASM61"),
    P("pre/ASM62"), P("pre/ASM63"), P("pre/ASM64"),
    P("real/RL20"),
    P("real/RL22"),
    P("real/RO01"),
    P("real/RO02"),
    P("real/RO03"),
    P("real/RO04"),
    /* REAL8 on the host (BUGS.md H21): the D arithmetic of src/planc/runtime/planc_real.c in the
     * 64-bit word, W DCONV, D WCONV, F DCONV, D FCONR, and OUTPUT through D FCONR (the
     * probes of docs/measurements/real8-2026-10-19.md 1), a REAL8 parameter in its 8-byte
     * slot and a REAL8 in-value and out-value in D1 (planc_d1), a REAL8 element as a WRITE
     * argument (R8A03: the index worked out after the call), a REAL for a REAL8 WRITE or READ
     * WRITE parameter and the other way (RD87: one conversion on each way). Not here, each
     * refused by name:
     * R8X01, RD63 (`**`). INPUT into a REAL8 and OUTPUT behind $REAL-PRECISION: below,
     * with RX03. */
    P("real/R8A01"),
    P("real/R8L01"),
    P("real/R8L02"),
    P("real/R8L03"),
    P("real/R8L04"),
    P("real/R8L07"),
    P("real/R8L08"),
    P("real/R8L09"),
    P("real/R8L10"),
    P("real/R8L11"),
    P("real/R8L12"),
    P("real/R8L13"),
    P("real/R8X02"),
    P("real/RD01"),
    P("real/RD50"),
    P("real/RD52"),
    P("real/RD53"),
    P("real/RD54"),
    P("real/RD55"),
    P("real/RD62"),
    P("real/RD65"),
    P("real/RD70"),
    P("real/RD71"),
    P("real/RD82"),
    P("real/RD86"),
    P("real/R8A02"),
    P("real/R8A03"),
    P("real/RD87"),
    P("real/R8P01"),
    P("real/R8P02"),
    P("real/R8P03"),
    P("real/R8P04"),
    P("real/R8P05"),
    P("real/RD64"),
    P("real/RD80"),
    P("real/RD81"),
    P("real/RD83"),
    P("real/RD84"),
    P("real/RD85"),
    P("real/RD88"),
    P("real/RD90"),
    P("real/RD91"),
    P("real/RD92"),
    P("real/RD93"),
    P("real/RD94"),
    P("real/RD95"),
    /* INPUT of a REAL: #INRE of src/planc/runtime/planc_real_in.c (BUGS.md H21). The line typed is the
     * one the probe was run with in the real chain (ORACLE_INPUT). RX21 and RX22: the routine
     * leaves with K set (no number, and a character after the number). */
    {"real/RX03", 0, 0, NULL, NULL, "12.5"},
    /* not here: RX04 (INPUT into a WRITE parameter whose argument is an array element: the
     * argument is refused for every type, as RA03, docs/host/design.md 8) */
    {"real/RX05", 0, 0, NULL, NULL, "-3.5"},
    {"real/RX20", 0, 0, NULL, NULL,
     "12.5\n-3.5\n  .5\n1.5E-3\n1.5E80\n1.5E-80\n+7.0\n1.5D2\n1.5+2\n1234567.8901\n3.14159265\n"
     "-0.0\n0.12345678901234567890123\n12345678901234567890.5\n1.5E3  \n  -2.5E+1"},
    /* INPUT into a REAL8 (docs/measurements/real8-2026-10-19.md 6.1): without the directive
     * F DCONV of the REAL #INRE left at R.44B (R8X03, R8X05). Not here: RD74 (behind the
     * directive, D MOVE R.44B,x): its recorded output does not say which lines were typed.
     * R8X04 compiles and prints 7.250 on the host, but its stored output has no echo of the
     * typed line (R8X03 and R8X05 were made again with it, commit 96a35248); not made again here.
     * OUTPUT of the eight bytes behind the
     * directive (D MOVE x,R.44B, real-compiler-faults.md, the directive $REAL-PRECISION):
     * RD56, RD57, RD67 to RD69, RD72, RD73, and RD59 (behind the directive a REAL is a REAL8:
     * `1.5 ** 2` is the exact 2.25, D AXI with no rounding, planc_d_axi). Not here: RD66, a
     * read past an array
     * that finds a descriptor on the ND-500 the host does not lay (BUGS.md H21). */
    {"real/R8X03", 0, 0, NULL, NULL, "12.5"},
    {"real/R8X05", 0, 0, NULL, NULL, "-3.5"},
    P("real/RD56"),
    P("real/RD57"),
    P("real/RD59"),
    P("real/RD67"),
    P("real/RD68"),
    P("real/RD69"),
    P("real/RD72"),
    P("real/RD73"),
    /* INPUT of a REAL typed without a point (BUGS.md H21 item 3): the whole number, as the
     * examples of ND-60.117.5 9.2.3 and 9.2.4 (33 with F10.3 and E10.3 is 33.0, 987654E-3 with
     * E10.3 is 987.654) and as PLANC-500 G printed it under nd500x on 2026-12-11. */
    {"real/RX23", 0, 0, NULL, NULL, "33\n-12\n7\n987654E-3\n33\n1E3"},
    {"real/RX21", 0, 0, NULL, NULL, "abc"},
    {"real/RX22", 0, 0, NULL, NULL, "12.5x"},
    /* an array with fewer start values than elements: the rest are 0 (BUGS.md T14) */
    P("dcl/RS04"),
    /* an expression that stores nothing is worked out and dropped (probe NS01, T0309) */
    P("be/NS01"),
    /* pointers: the address of a record component, "++" and "--" on a pointer, FOR with
     * a pointer over an array (BUGS.md T12, T16) */
    P("be/AD01"),
    P("be/AD02"),
    P("be/AD03"),
    /* NEW, DEMAND and DISPOSE under ON ROUTINEERROR: IF K RET behind the call, the handler
     * is not called (docs/be-nd500/byte-differences.md 36) */
    P("be/ND01"),
    /* a whole array of words or halfwords moved into another, and one value stored into
     * one (BUGS.md T7) */
    P("be/WM01"),
    /* be/PKU08 is in the list since card R2: ours copies the real compiler there (the
     * uncut register is the value of a store into a component of some bits) and prints
     * 13 and 300 as the real program does. */
    P("dcl/PKW03"),
    /* INTEGER1 ARRAY PACKED read with its sign on the host, as the manual and PLANC-500 G
     * (-2 reads back as -2, "pe(4) < 0" holds; BUGS.md A20) */
    P("be/PKI02"),
    P("be/PKU06"),
    P("be/PKU07"),
    P("be/PKU08"),
    P("be/PKU09"),
    /* an element of a row of bits inside a packed record (2026-12-22; also in e2e_nd500) */
    P("be/PKU10"),
    /* BYTES over a row of bits, longer, shorter, lowest index 1 (2026-12-22) */
    P("be/PKU11"),
    P("be/PKU28"),
    P("be/PKU29"),
    P("be/PKU30"),
    P("be/PKU31"),
    /* a row of bits in a record: lowest index 1, of the frame, behind a pointer (2026-12-22) */
    P("be/PKU32"),
    P("be/PKU33"),
    /* ADDR of a component of some bits, a BYTES component of a record as an array
     * parameter, TRUE kept in a register for PUTBI (2026-12-22; also in e2e_nd500) */
    P("be/PKU03"),
    P("be/PKU26"),
    /* be/PKU27, dcl/PKR04 and dcl/PKR12 are in e2e_nd500 only: PKU27 and PKR04 read past
     * the end of a record (IND of a word at byte 3 of a 6-byte record; a BYTES equivalence
     * longer than its record) and print the bytes that follow it in the ND-500 data area,
     * which the native program does not lay out the same way; the host back end refuses a
     * BYTES component of a record as an array argument (PKR12) by name */
    P("dcl/PKR13"),
    P("dcl/PKR14"),
    /* BUGS.md B12: a CONSTANT made with CONVERT counts on for the next name (QD47 prints 2),
     * and the value of a store into a BYTE is the stored low 8 bits (QE02: 300 =: by =: iv
     * prints 44 44), as PLANC-500 G does */
    P("dcl/QD47"),
    P("exp/QE02"),
    /* the neighbours, run on PLANC-500 G under nd500x: a CONSTANT is not cut by CONVERT
     * (QD69: 300 CONVERT INTEGER1 counts on to 301); a literal stored into an INTEGER1 or
     * INTEGER2 is cut and read back with sign, -1 into a BYTE hands on 255 (QE58).
     * Not here: exp/QE59, "v =: by =: iv" with v = 300 - PLANC-500 G hands on the uncut
     * register (300), the host follows the manual (RM 6146) and gives 44 (emit_c.c,
     * gen_widen; BUGS.md B12) */
    P("dcl/QD69"),
    P("exp/QE58"),
    /* arrays of records with two dimensions in a routine, and an array of records as a
     * parameter (BUGS.md D48) */
    P("be/RAR1"),
    P("be/RAR2"),
    P("be/RAR3"),
    P("be/RAR4"),
    /* "name MOD n" in a record (BUGS.md B12, QF04; layout_record in src/planc/fe/layout.inc):
     * the host has the ND-500's sizes and places, which is what the manual says (RM 5257,
     * "a multiple of the resulting value"); MOD 0 (MD04) the manual does not cover, the
     * host gives the PLANC-500 G answer */
    P("dcl/QF04"),
    P("dcl/MD01"),
    P("dcl/MD02"),
    P("dcl/MD03"),
    P("dcl/MD04"),
    P("dcl/MD05"),
    /* the host path's own probes: arithmetic at its edges, OUTPUT formats */
    H("HST01"),
    H("HST02"),
    H("HST03"),
    H("HST04"),
    H("HSF01"),
    H("HSF02"),
    H("HST05"),
    {NULL, 0, 0, NULL, NULL, NULL}};

/* libplanc asks a socket with select (src/planc/runtime/planc_term.c); on Windows that is in
 * ws2_32, which the program must link too (src/planc/runtime/CMakeLists.txt does it for the library). ndmonlib's
 * mon_password.c, carried in libplanc, calls BCryptGenRandom, which is in bcrypt. */
#ifdef _WIN32
#define SYSLIBS "-lws2_32"
#define SYSLIBS2 "-lbcrypt" /* a second argument: one argv element each */
#else
#define SYSLIBS ""
#define SYSLIBS2 ""
#endif

/* The words of a flag string such as CMAKE_C_FLAGS, split at blanks, written into `words`
 * (at most `max`; the text is cut in place). Quotes are not handled: the flags of the
 * build hold none. Returns the number of words. */
static int split_words(char *text, const char **words, int max)
{
    int n = 0;
    char *p = text;

    while (*p != '\0' && n < max)
    {
        while (*p == ' ' || *p == '\t')
        {
            p++;
        }
        if (*p == '\0')
        {
            break;
        }
        words[n++] = p;
        while (*p != '\0' && *p != ' ' && *p != '\t')
        {
            p++;
        }
        if (*p != '\0')
        {
            *p++ = '\0';
        }
    }
    return n;
}

/* Read a whole file. Returns the bytes with a closing zero (to be freed), sets *len. */
static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf = NULL;
    size_t cap = 0;
    size_t n = 0;

    if (f == NULL)
    {
        return NULL;
    }
    for (;;)
    {
        size_t got;
        if (n + 2 >= cap)
        {
            size_t want = cap ? cap * 2 : 65536;
            char *nb = (char *)realloc(buf, want);
            if (nb == NULL)
            {
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = nb;
            cap = want;
        }
        got = fread(buf + n, 1, cap - n - 2, f);
        n += got;
        if (got == 0)
        {
            break;
        }
    }
    fclose(f);
    buf[n] = '\0';
    *len = n;
    return buf;
}

/* Print the first lines of a log file, indented. */
static void show_log(const char *path)
{
    size_t len = 0;
    char *text = read_file(path, &len);
    char *p;
    int lines = 0;
    if (text == NULL)
    {
        return;
    }
    for (p = text; *p != '\0' && lines < 6; lines++)
    {
        size_t n = strcspn(p, "\n");
        printf("      %.*s\n", (int)n, p);
        p += n + (p[n] == '\n');
    }
    free(text);
}

/* Print the first line where two texts differ. */
static void show_difference(const char *got, size_t got_len, const char *want, size_t want_len)
{
    const char *ge = got + got_len;
    const char *we = want + want_len;
    int line = 1;
    while (got < ge || want < we)
    {
        size_t gl = 0;
        size_t wl = 0;
        while (got + gl < ge && got[gl] != '\n')
        {
            gl++;
        }
        while (want + wl < we && want[wl] != '\n')
        {
            wl++;
        }
        if (gl != wl || memcmp(got, want, gl) != 0)
        {
            printf("    line %d\n      ours: \"%.*s\"\n      real: \"%.*s\"\n", line,
                   (int)(gl > 300 ? 300 : gl), got, (int)(wl > 300 ? 300 : wl), want);
            return;
        }
        got += gl + (got + gl < ge);
        want += wl + (want + wl < we);
        line++;
    }
}

/* The file names of one program's four steps. */
typedef struct
{
    const char *name;
    char work[1024];
    char c_out[1100];
    char exe_path[1100];
} host_paths;

/* Step 1: planc writes C text. 1 if it did, else 0 after a message. */
static int emit_c_step(const program *prog, const host_paths *hp, const char *dir)
{
    const char *name = hp->name;
    char src[1024];
    char log[1100];
    char include_dir[1100];
    char names_dir[1100];
    char date_env[96];
    const char *planc_argv[16];
    int na;

    include_dir[0] = '\0';
    names_dir[0] = '\0';
    if (prog->own_include)
    {
        int dir_len = (int)(name - prog->path);
        snprintf(include_dir, sizeof include_dir, "%s/%.*s", dir, dir_len > 0 ? dir_len - 1 : 0,
                 prog->path);
#ifdef E2E_TUTORIAL
        /* ... and the directory that holds the MON-CALL-NAMES file of the probes, as the
         * tutorial mode of e2e_nd500.c gives it (ch16/T1603 names monitor calls) */
        snprintf(names_dir, sizeof names_dir, "%s", E2E_NAMES_DIR);
#endif
    }
    snprintf(src, sizeof src, "%s/%s.PLNC", dir, prog->path);
    /* the day $DATE gives, for a program whose real output holds one (date=, BUGS.md B6) */
    date_env[0] = '\0';
    if (prog->date != NULL)
    {
        snprintf(date_env, sizeof date_env, "SOURCE_DATE_EPOCH=%s", prog->date);
    }
    /* 1. compile to C */
    snprintf(log, sizeof log, "%s.planc.log", hp->work);
    na = 0;
    planc_argv[na++] = E2E_PLANCC;
    planc_argv[na++] = "--emit";
    planc_argv[na++] = "c";
#ifdef E2E_PLANC_G
    /* e2e_host_g: the C text with its #line lines (planc -g) must build and print the same */
    planc_argv[na++] = "-g";
#endif
    if (include_dir[0] != '\0')
    {
        planc_argv[na++] = "-I";
        planc_argv[na++] = include_dir;
    }
    if (names_dir[0] != '\0')
    {
        planc_argv[na++] = "-I";
        planc_argv[na++] = names_dir;
    }
    planc_argv[na++] = src;
    planc_argv[na++] = "-o";
    planc_argv[na++] = hp->c_out;
    planc_argv[na] = NULL;
    if (runcmd_to_log(planc_argv, log, date_env[0] != '\0' ? date_env : NULL) != 0)
    {
        printf("%s %s: planc --emit c did not compile it\n", prog->open ? fail_word : "REFUSED",
               name);
        show_log(log);
        return 0;
    }
    return 1;
}

/* Step 2: the C compiler takes the text and links the runtime library. 1 if it did, else 0
 * after a message. */
static int cc_step(const host_paths *hp)
{
    char log[1100];
    char runtime_include[1100];
    char cflags[512];
    const char *cc_argv[48];
    int na;

    /* 2. compile the C text and link it with the runtime library. The warnings the
     *    repository's own C is held to are errors here too. */
    snprintf(log, sizeof log, "%s.cc.log", hp->work);
    snprintf(runtime_include, sizeof runtime_include, "-I%s", E2E_RUNTIME_INCLUDE);
    snprintf(cflags, sizeof cflags, "%s", E2E_CFLAGS);
    na = 0;
    cc_argv[na++] = E2E_CC;
    na += split_words(cflags, &cc_argv[na], 24);
    cc_argv[na++] = "-std=c99";
    cc_argv[na++] = "-Wall";
    cc_argv[na++] = "-Wextra";
    cc_argv[na++] = "-Wpedantic";
    cc_argv[na++] = "-Werror";
#ifdef E2E_PLANC_G
    cc_argv[na++] = "-g"; /* the C compiler reads the #line lines into its line table */
#endif
    cc_argv[na++] = runtime_include;
    cc_argv[na++] = hp->c_out;
    cc_argv[na++] = E2E_RUNTIME_LIB;
    cc_argv[na++] = "-o";
    cc_argv[na++] = hp->exe_path;
    if (SYSLIBS[0] != '\0')
    {
        cc_argv[na++] = SYSLIBS;
    }
    if (SYSLIBS2[0] != '\0')
    {
        cc_argv[na++] = SYSLIBS2;
    }
    cc_argv[na] = NULL;
    if (runcmd_to_log(cc_argv, log, NULL) != 0)
    {
        printf("%s %s: the C compiler did not take the text planc wrote (%s.c)\n", fail_word,
               hp->name, hp->work);
        show_log(log);
        return 0;
    }
    return 1;
}

/* Step 3: runs the program. Returns what it printed (malloc, length in *got_len), or NULL
 * after a message. */
static char *run_step(const program *prog, const host_paths *hp, size_t *got_len)
{
    char log[1100];
    char printed[1100];
    char stdin_path[1100];
    char run_root[1200]; /* the program's own empty root (tests/common/tmproot.h, BUGS.md H22) */
    const char *run_argv[8];
    runcmd_io io;
    int na;
    int ok;
    char *got;

    /* 3. run. Standard input holds what the oracle's harness types behind the program's
     * name: the input= line, if any, and nothing more; then the input ends
     * (tools/oracle/planc500-oracle.sh, step 4). No EXIT is written (BUGS.md P9, P12): a
     * program that reads past its line finds the input ended, as under the runner, where
     * closing the input stands for SINTRAN III's hang-up of the terminal line. The host
     * console hands each line feed on as a carriage return, the byte the emulator gives at
     * a line end (probe IN04). */
    snprintf(stdin_path, sizeof stdin_path, "%s.stdin.txt", hp->work);
    {
        FILE *in = fopen(stdin_path, "wb");
        if (in == NULL)
        {
            printf("%s %s: cannot write %s\n", fail_word, hp->name, stdin_path);
            return NULL;
        }
        if (prog->input != NULL)
        {
            fprintf(in, "%s\n", prog->input);
        }
        fclose(in);
    }
    snprintf(log, sizeof log, "%s.stderr.log", hp->work);
    snprintf(printed, sizeof printed, "%s.stdout", hp->work);
    /* A program that never ends must fail, not stop the test or fill the disk: on
     * 2026-10-14 the tutorial program T1207 ran without end on the host and wrote 14 GB
     * of output before it was killed. On POSIX it gets 60 seconds and 10 MB of output
     * (ulimit -f counts blocks of 512 bytes); the real outputs are a few KB. The Windows
     * shell has no such limit: there a program that never ends hangs the test (BUGS.md
     * H14). */
    memset(&io, 0, sizeof io);
    io.in_path = stdin_path;
    io.out_path = printed;
    io.err_path = log;
    na = 0;
#ifndef _WIN32
    io.time_limit = 60;
    io.fsize_limit = (uint64_t)20480 * 512; /* the old ulimit -f 20480: blocks of 512 bytes */
#endif
    run_argv[na++] = hp->exe_path;
    run_argv[na] = NULL;
    /* a root of its own, empty, on POSIX and on Windows (BUGS.md H22: in a shared directory
     * the files of filelib H01 to H07 were found by the next run of the same programs) */
    if (tmproot_make(E2E_WORK_DIR, hp->name, run_root, sizeof run_root) != 0)
    {
        printf("%s %s: cannot make the run directory %s\n", fail_word, hp->name, run_root);
        return NULL;
    }
    /* the user file (tools/sintran-users.json): 221B and CREATE-FILE with a page count need
     * the user's page quota (ndmonlib BUGS.md M23) */
    if (tmproot_users(run_root) != 0)
    {
        printf("%s %s: cannot write USERS.JSON into %s\n", fail_word, hp->name, run_root);
        (void)tmproot_remove(E2E_WORK_DIR, run_root);
        return NULL;
    }
    /* the device start values (tools/sintran-devices.json): the terminal type MON 16B reads,
     * as in the oracle's root */
    if (tmproot_devices(run_root) != 0)
    {
        printf("%s %s: cannot write DEVICES.JSON into %s\n", fail_word, hp->name, run_root);
        (void)tmproot_remove(E2E_WORK_DIR, run_root);
        return NULL;
    }
    io.work_dir = run_root;
    ok = runcmd(run_argv, &io);
    if (tmproot_remove(E2E_WORK_DIR, run_root) != 0)
    {
        printf("%s %s: cannot remove the run directory %s\n", fail_word, hp->name, run_root);
        ok = -1;
    }
    got = read_file(printed, got_len);
    /* A program that stops with PROTECT VIOLATION (a read or write below its storage,
     * src/planc/runtime/planc_rt.h) has run to its end as the machine runs it: what it printed up
     * to there is compared (BE19, BE41, BE42, ND01; BUGS.md H18, PLAN.md B5). Any other
     * status that is not 0 is a failure. */
#ifdef _WIN32
    if (ok == PLANC_EXIT_PROTECT)
    {
        ok = 0;
    }
#else
    if (ok != -1 && WIFEXITED(ok) && WEXITSTATUS(ok) == PLANC_EXIT_PROTECT)
    {
        ok = 0;
    }
#endif
    if (ok != 0 || got == NULL)
    {
        printf("%s %s: the program did not run to its end\n", fail_word, hp->name);
        show_log(log);
        free(got);
        return NULL;
    }
    return got;
}

/* One program through the four steps. 1 if it printed the right text. */
static int one_program(const program *prog)
{
    const char *dir = prog->host_probe ? E2E_HOST_PROBE_DIR : E2E_PROBE_DIR;
    const char *name = strrchr(prog->path, '/');
    char want_path[1024];
    host_paths hp;
    char *want;
    char *got;
    size_t want_len = 0;
    size_t got_len = 0;
    size_t r;
    size_t w;
    int ok;

    name = name ? name + 1 : prog->path;
    hp.name = name;
    snprintf(want_path, sizeof want_path, "%s/%s.out", dir, prog->path);
    snprintf(hp.work, sizeof hp.work, "%s/%s", E2E_WORK_DIR, name);
    snprintf(hp.c_out, sizeof hp.c_out, "%s.c", hp.work);
    snprintf(hp.exe_path, sizeof hp.exe_path, "%s.exe", hp.work);

    want = read_file(want_path, &want_len);
    if (want == NULL)
    {
        printf("%s %s: no %s.out beside the source\n", fail_word, name, name);
        return 0;
    }
    if (!emit_c_step(prog, &hp, dir) || !cc_step(&hp))
    {
        free(want);
        return 0;
    }
    got = run_step(prog, &hp, &got_len);
    if (got == NULL)
    {
        free(want);
        return 0;
    }
    /* 4. compare: carriage returns out, the emulator shell's line end added */
    for (r = 0, w = 0; r < got_len; r++)
    {
        if (got[r] != '\r')
        {
            got[w++] = got[r];
        }
    }
    got[w++] = '\n';
    got_len = w;
    ok = got_len == want_len && memcmp(got, want, want_len) == 0;
    if (ok)
    {
        printf("passed  %s\n", name);
    }
    else
    {
        printf("%s %s: it prints something else than the real compiler's program\n", fail_word,
               name);
        show_difference(got, got_len, want, want_len);
    }
    free(got);
    free(want);
    return ok;
}

#ifdef E2E_TUTORIAL
/*
 * THE TUTORIAL MODE (PLAN.md phase 8 todo 1 (b)): the four steps for every program of the
 * tutorial (tests/tutorial/MANIFEST) that has a NAME.out - what the real PLANC-500 G's
 * program printed on the ND-500 - run natively. The same rules as tutorial_nd500
 * (src/ndtools/ndlink/tests/e2e_nd500.c, "THE TUTORIAL MODE"), with the list of the programs that
 * do not pass yet in tests/tutorial/HOST-OPEN: a named program that fails is "open", one
 * that passes fails the test until its line is taken out, a line must cite a BUGS.md entry
 * and name a program of the MANIFEST, and a program that fails without a line fails the
 * test. The field input= is the line typed to the program (see "3. run"); needs= is not
 * read: the host's monitor calls are ndmonlib's.
 */
#define TUT_MAX 512

static int split_lines(char *text, char **lines, int max)
{
    int n = 0;
    char *p = text;
    while (p && *p)
    {
        char *e = strchr(p, '\n');
        if (e)
        {
            *e = '\0';
        }
        if (e && e > p && e[-1] == '\r')
        {
            e[-1] = '\0';
        }
        if (*p && *p != '#' && n < max)
        {
            lines[n++] = p;
        }
        p = e ? e + 1 : NULL;
    }
    return n;
}

/* Fills `prog` from one MANIFEST line: the path, then the words date= and input=. The line is
 * cut up in place. */
static void tutorial_parse_line(program *prog, char *line)
{
    char *sp = strchr(line, ' ');
    char *f;

    memset(prog, 0, sizeof *prog);
    if (sp)
    {
        *sp = '\0';
    }
    prog->path = line;
    prog->own_include = 1; /* an include file lies beside its program */
    for (f = sp ? sp + 1 : NULL; f && *f;)
    {
        char *e = strchr(f, ' ');
        if (e)
        {
            *e = '\0';
        }
        if (strncmp(f, "date=", 5) == 0)
        {
            prog->date = f + 5;
        }
        else if (strncmp(f, "input=", 6) == 0)
        {
            prog->input = f + 6;
        }
        f = e ? e + 1 : NULL;
    }
}

/* The counters of a tutorial run. */
typedef struct
{
    int passed;
    int failed;
    int open;
    int no_out;
} tutorial_counts;

/* Counts the result `r` of one tutorial program and prints the line that goes with it. */
static void tutorial_judge(const program *prog, int r, tutorial_counts *c)
{
    if (r && prog->open)
    {
        printf("FAILED  %s: it is on tests/tutorial/HOST-OPEN and it passes now - take its "
               "line out (%s)\n",
               prog->path, prog->open);
        c->failed++;
    }
    else if (r)
    {
        c->passed++;
    }
    else if (prog->open)
    {
        if (strstr(prog->open, "BUGS.md ") == NULL)
        {
            printf("FAILED  %s: its line in tests/tutorial/HOST-OPEN cites no BUGS.md "
                   "entry\n",
                   prog->path);
            c->failed++;
        }
        else
        {
            printf("        (%s)\n", prog->open);
            c->open++;
        }
    }
    else
    {
        c->failed++;
    }
}

int main(void)
{
    static char *man[TUT_MAX];
    static char *opn[TUT_MAX];
    static char used[TUT_MAX];
    char path[1024];
    char *man_text;
    char *open_text;
    size_t len = 0;
    int nman;
    int nopn = 0;
    int i;
    int k;
    tutorial_counts c;

    memset(&c, 0, sizeof c);
    (void)programs; /* the list of the other mode */
    snprintf(path, sizeof path, "%s/MANIFEST", E2E_PROBE_DIR);
    man_text = read_file(path, &len);
    if (man_text == NULL)
    {
        printf("FAILED  cannot read %s\n", path);
        return 1;
    }
    nman = split_lines(man_text, man, TUT_MAX);
    snprintf(path, sizeof path, "%s/HOST-OPEN", E2E_PROBE_DIR);
    open_text = read_file(path, &len);
    if (open_text != NULL)
    {
        nopn = split_lines(open_text, opn, TUT_MAX);
    }

    for (i = 0; i < nman; i++)
    {
        program prog;
        FILE *o;
        int r;

        tutorial_parse_line(&prog, man[i]);
        for (k = 0; k < nopn; k++)
        {
            size_t pl = strlen(prog.path);
            if (strncmp(opn[k], prog.path, pl) == 0 && opn[k][pl] == ' ')
            {
                used[k] = 1;
                prog.open = opn[k] + pl + 1;
            }
        }
        snprintf(path, sizeof path, "%s/%s.out", E2E_PROBE_DIR, prog.path);
        o = fopen(path, "rb");
        if (o == NULL)
        {
            if (prog.open)
            {
                printf("FAILED  %s: it is on tests/tutorial/HOST-OPEN and has no .out - take "
                       "its line out\n",
                       prog.path);
                c.failed++;
            }
            else
            {
                c.no_out++;
            }
            continue;
        }
        fclose(o);
        fail_word = prog.open ? "open   " : "FAILED ";
        r = one_program(&prog);
        fail_word = "FAILED ";
        tutorial_judge(&prog, r, &c);
    }
    for (k = 0; k < nopn; k++)
    {
        if (!used[k])
        {
            printf("FAILED  a line of tests/tutorial/HOST-OPEN names no program of the "
                   "MANIFEST: %s\n",
                   opn[k]);
            c.failed++;
        }
    }
    printf("%d tutorial programs: %d print natively what the real compiler's program prints, "
           "%d open (named in tests/tutorial/HOST-OPEN), %d failed, %d have no output to "
           "compare\n",
           nman, c.passed, c.open, c.failed, c.no_out);
    free(man_text);
    free(open_text);
    return c.failed ? 1 : 0;
}
#else
int main(void)
{
    int i;
    int passed = 0;
    int failed = 0;
    for (i = 0; programs[i].path != NULL; i++)
    {
        if (one_program(&programs[i]))
        {
            passed++;
        }
        else
        {
            failed++;
        }
    }
    printf("%d programs: %d passed natively, %d failed or refused\n", passed + failed, passed,
           failed);
    return failed ? 1 : 0;
}
#endif
