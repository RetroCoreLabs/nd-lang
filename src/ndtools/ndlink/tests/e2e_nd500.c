/*
 * e2e_nd500.c - the whole way for the ND-500: PLANC source in, text on the terminal out.
 *
 * For every program in the list below:
 *
 *   1. planc    PLANC source          -> assembly text      (this repository)
 *   2. nd500-as  assembly text         -> a.out object       (pcc-nd500 tool chain)
 *   3. ndlink    object + PLANC-LIB    -> domain file        (this repository)
 *   4. nd500x    runs the domain                             (ND-500 emulator)
 *   5. what the program printed is compared with NAME.out beside the source, which is
 *      what the same source printed when the REAL PLANC-500 compiler and the REAL ND
 *      Linker built it (tools/oracle/planc500-oracle.sh).
 *
 * This test compares what the program PRINTS. It is necessary and no longer enough: the
 * final :DOM must also match the real one byte for byte (PLAN.md, "Requirement: the final
 * files must match"). That comparison is another test, tests/bytes/domains_nd500.c (and
 * tests/bytes/bytes_nd500.c for the objects), with its own named open list.
 *
 * What the test needs from outside the repository comes from environment variables:
 *
 *   NDLINK_PLANC_LIB   the real PLANC-LIB.NRF
 *   ND500X             the nd500x emulator program
 *   SINTRAN_ROOT       the emulator's SINTRAN root directory
 *   SINTRAN_USER       the user directory under it to work in (GUEST if not set)
 *   ND500_AS           the assembler (nd500-as on the PATH if not set)
 *   NDLINK_MON_LIB     optional: MON-CALL-LIB-A00.NRF of the SINTRAN III Monitor Call
 *                      Package (ND-210913), the library with the routine #MON_P. The
 *                      programs that use MONITOR_CALL need it; without it they are
 *                      reported NOT RUN, each by name, and the test does not pass.
 *
 * If one of the first three is not set, or a tool is not there, the program prints
 * "NOT RUN" with the reason and exits with 77, which ctest shows as "Skipped". Nothing
 * was tested then and nothing counts as passed.
 *
 * Exit status: 0 every program printed the right text, 1 at least one did not, 77 not run
 * or - with none failed - at least one program was not run for want of its library.
 *
 * The programs are started one by one with their arguments and no shell between (runcmd.h);
 * the test runs where the emulator and the assembler are, which is Unix (the oracle harness
 * is a shell script for the same reason).
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "nd500log.h"
#include "runcmd.h"
#include "nd500objs.h"
#include "tmproot.h"

#define NOT_RUN 77

/*
 * The name the domain gets in the SINTRAN user directory while it runs: "NDLE" and the
 * process number of this test run, so that two runs at the same time - two workers, each
 * with a build directory of its own, and the SAME SINTRAN user directory - never write
 * each other's domain. With one fixed name (NDLE2E, until 2026-10-12) the second run
 * copied its domain over the first one's between the copy and the emulator's start, and
 * the first run then compared another program's output: 19 programs "failed" that had
 * nothing wrong with them.
 *
 * SINTRAN names: upper case letters and digits, at most 16 characters. "NDLE" and a
 * process number of at most ten digits is 14. The file is removed after every program
 * and after the check at the start, so nothing is left behind.
 */
static char domain_name[17];

static void make_domain_name(void)
{
    /* uint64_t and PRIu64: long is 32 bits on Windows (BUGS.md H11), and
     * 10000000000 does not fit in 32 bits. */
    uint64_t pid = (uint64_t)getpid();
    snprintf(domain_name, sizeof domain_name, "NDLE%" PRIu64, pid % UINT64_C(10000000000));
}

/* Seconds one emulator run may take before it is stopped. */
#define RUN_TIMEOUT 120u

/*
 * The programs: paths under tests/oracle, without the file type. Every one of them is
 * compiled by planc today and has a NAME.out from the real tool chain.
 *
 * A program belongs here as soon as planc compiles it. One that fails stays in the list
 * and keeps the test red until the cause is fixed - that is what the test is for.
 *
 * Most programs need nothing but PLANC-LIB. One that needs more says so in its entry:
 *
 *   lib_env       the name of an environment variable that holds the path of one more
 *                 library, which is given to ndlink BEFORE PLANC-LIB (the order the real
 *                 linker was given them: docs/measurements/backend-2026-10-11.md 1.19).
 *                 If that variable is not set, or its file cannot be read, the program is
 *                 reported NOT RUN. It was not tested then; it never counts as passed.
 *   own_include   1: planc gets "-I <the directory the probe lies in>", so that a file
 *                 the source asks for is found beside it (the MON-CALL-NAMES file that
 *                 MONITOR_CALL with a name reads).
 */
typedef struct
{
    const char *path;
    const char *lib_env;
    int own_include;
    const char *input; /* the tutorial mode: a line the program reads from the
                               terminal (MANIFEST, input=TEXT), or NULL */
    const char *open;  /* the tutorial mode: the program is on tests/tutorial/OPEN -
                               the cause written there, or NULL */
    const char *date;  /* the tutorial mode: the day the real program was compiled,
                               seconds since 1970 (MANIFEST, date=N), given to planc as
                               SOURCE_DATE_EPOCH for $DATE (BUGS.md B6), or NULL */
} program;

/* "FAILED " for a program that must pass, "open   " for one that is on the list of the
 * tutorial programs that are known not to pass yet (tests/tutorial/OPEN). */
static const char *fail_word = "FAILED ";

/* A program that needs nothing more. */
#define P(path) {path, NULL, 0, NULL, NULL, NULL}

/* be/BE08 and BE08A to BE08R are in the list (card R1, docs/be-nd500/byte-differences.md section
 * 26): PLANC-500 G keeps the whole register as the value of a never-negative narrow
 * data-element it was just stored into, so its program prints 300 where the manual (cut on
 * the store) gives 44 - and ours now does what the real compiler does (regs.inc, val_store).
 * The .out files are the real programs' output. */
#ifndef E2E_TUTORIAL
static const program programs[] = {
    P("be/BE01"),
    P("be/BE02"),
    P("be/BE03"),
    P("be/BE04"),
    P("be/BE05"),
    P("be/BE06"),
    P("be/BE07"),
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
    /* MONITOR_CALL: the library with #MON_P, and the names file beside the probe */
    {"be/BE29", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    /* The sources of tutorial T1905 and T1907 with nd500x's output (BUGS.md B10 part 2).
     * filelib/H01 to H07 are NOT here: they are only for the host (tests/host/e2e_host.c);
     * their .out is nd500x's first run, and the DeleteFile they start with finds a file
     * made by CreateFile only on the host (ndmonlib resolves the name against the current
     * directory, BUGS.md B10 part 4), so a second run on nd500x says code 62. */
    {"filelib/H08", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"filelib/H09", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/OE02", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/OE03", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/OE04", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    P("be/PKU01"),
    P("be/PKU02"),
    P("be/PKU04"),
    P("be/PKU05"),
    /* ADDR of a component of some bits (the byte PLANC-500 G names), a BYTES component of a
     * record as an array parameter, TRUE kept in a register for PUTBI (2026-12-22) */
    P("be/PKU03"),
    P("be/PKU26"),
    P("be/PKU27"),
    P("dcl/PKR04"),
    P("dcl/PKR12"),
    P("dcl/PKR13"),
    P("dcl/PKR14"),
    P("be/PKU12"),
    P("be/PKU13"),
    P("be/PKU14"),
    P("be/PKU15"),
    P("be/PKU16"),
    P("be/PKU17"),
    P("be/PKU18"),
    P("be/PKU19"),
    P("be/PKU20"),
    P("be/PKU21"),
    P("be/PKU22"),
    P("be/PKU23"),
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
    P("dcl/DCL38"),
    P("dcl/DCL44"),
    P("dcl/DCL67"),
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
    /* probes of the host path (tests/host/probes) that show a choice of the FRONT END:
     * which divide and which shift a source line gets (BUGS.md H3 and H4, closed) */
    P("../host/probes/HST01"),
    P("../host/probes/HST02"),
    P("../host/probes/HST05"),
    P("be/BE41"),
    P("be/BE42"),
    /* names longer than ten characters and an ALIAS, exported by one module and imported
     * by the next (the loader names are cut to ten; src/planc/be-nd500/emit.c, link_name) */
    P("be/BE43"),
    /* card Q1B: no W AND 377B for a narrow out-value, a CASE selector or a narrow in-value in W1
     * (owner rule 2026-10-13: copy the real compiler). The .out files are what the REAL programs
     * printed - also where the value does not fit (MK02, MK04, MK06). MK07 reads input and is
     * not here. */
    P("be/MK01"),
    P("be/MK02"),
    P("be/MK03"),
    P("be/MK04"),
    P("be/MK05"),
    P("be/MK06"),
    /* a jump just under and just over every limit of the one-byte form: forward,
     * backward, one inside another, LOOPI and LOOPD, over calls (src/planc/be-nd500/jumps.c) */
    P("be/JMP01"),
    P("be/JMP02"),
    P("be/JMP03"),
    P("be/JMP04"),
    P("be/JMP05"),
    /* the register memory: what a register holds after stores, what a store, an IF, a
     * loop and a call make it forget, which register a new value gets
     * (src/planc/be-nd500/regs.inc). be/RM07 is in the list since card R5: "0 =: d; ++ d;
     * d =: e" - the real program stores 0 into e and prints 19 where the manual gives 20,
     * and ours copies the real compiler (BUGS.md C8; RM07A to RM07C are the other forms
     * of the same rule, docs/be-nd500/byte-differences.md 30). */
    P("be/RM01"),
    P("be/RM02"),
    P("be/RM03"),
    P("be/RM04"),
    P("be/RM05"),
    P("be/RM06"),
    P("be/RM07"),
    P("be/RM07A"),
    P("be/RM07B"),
    P("be/RM07C"),
    /* "++" and "--" on a plain data-element with the value used (BUGS.md C19, built
     * 2026-10-13; regs.inc, val_incr_plain) */
    P("be/RM07D"),
    P("be/RM07E"),
    P("be/RM07F"),
    P("be/RM07G"),
    /* arithmetic between constants is worked out when the program is compiled: every
     * operator, CONSTANT names, wrapping, divide and MOD by zero, ** with a negative
     * exponent, SHIFT counts outside -31..31 (src/planc/fe/lower.c, fold_constants) */
    P("be/KF01"),
    P("be/KF02"),
    P("be/KF03"),
    P("be/KF04"),
    P("be/KF05"),
    P("be/KF06"),
    P("be/KF07"),
    P("be/KF08"),
    P("be/KF09"),
    /* places that need a register (array elements, record components through R and
     * through pointers), compares, what a call forgets, FOR with every kind of start
     * value and limit (src/planc/be-nd500/regs.inc). be/PT01 is in the list since card R6:
     * "c + 1 =: a; 7 =: IND(p); a =: d" with p = ADDR a - the real program stores the old
     * content of a register into d and prints 4 and 4 where the new content is 7 and 9,
     * and ours copies the real compiler: a store through a pointer forgets nothing
     * (BUGS.md C8, docs/be-nd500/byte-differences.md 31). be/PT03 has the other shapes
     * of that rule, be/PL01 a pointer stored through a pointer, be/PL02 and be/PL03 the
     * address of a data-element a register holds (LADDR), be/PL04 and be/PL05 the value
     * behind two pointers (R stored into a word of the frame, BUGS.md C20, built
     * 2026-10-13). */
    P("be/PT01"),
    P("be/PT03"),
    P("be/PL01"),
    P("be/PL02"),
    P("be/PL03"),
    P("be/PL04"),
    P("be/PL05"),
    /* NEW and DISPOSE while a handler is in force: IF K RET, the handler is not called
     * (regs.inc, the note at the call of #NEW; found on the tutorial program T1207) */
    P("be/ND01"),
    /* a text moved into and out of a BYTES that is a component of a record, and OUTPUT of
     * one (BUGS.md T6; regs.inc, comp_array) */
    P("be/TM02"),
    P("be/TM03"),
    /* start values with lists inside lists: an array of arrays, an array of BYTES, a
     * record with a text and a record inside, an array of records (BUGS.md T5) */
    P("dcl/SV01"),
    /* SUCC and PRED, FORCE of a word to an enumeration, FOR IN REVERSE over a list
     * (BUGS.md T2, T3, T4) */
    P("be/SU01"),
    /* the address of a component of a record of the module (AD01, BUGS.md T12); "++" and
     * "--" on a pointer step by the size of what it points at (AD02) and FOR with a
     * pointer over an array walks over the elements (AD03) - BUGS.md T16 */
    P("be/AD01"),
    P("be/AD02"),
    P("be/AD03"),
    /* a record store with an imported record on one side (BUGS.md T10) */
    P("be/RI01"),
    /* a whole array of words or halfwords stored into another, and one value into such
     * an array (BUGS.md T7) */
    P("be/WM01"),
    /* routines named by operator characters (BUGS.md T11) */
    P("be/OP01"),
    /* blanks in front of a macro parameter in double quotes (BUGS.md T13) */
    P("pre/MAC31"),
    /* two BYTES compared as a whole, as a value (BUGS.md T8) */
    P("be/TR01"),
    P("be/RQ01"),
    /* the byte after a format text is the next literal of the statement (BUGS.md A9) */
    P("be/FM01"),
    /* INPUT, and the value of OUTPUT and INPUT (BUGS.md T1). IN01 and IN02 read
     * with no line typed: the input ends after the domain name, as when the real ones ran
     * (tools/oracle/planc500-oracle.sh step 4; BUGS.md P12) */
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
    /* one row of an array of BYTES as a text (BUGS.md T15) */
    P("be/BR01"),
    P("be/BR02"),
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
    P("be/PKV01"),
    P("be/PKV02"),
    P("be/PKV03"),
    P("be/PKV04"),
    P("be/PKV05"),
    P("be/PKV06"),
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
    P("be/PKV25"),
    P("be/PKV26"),
    P("be/PKV27"),
    P("be/PKV28"),
    P("be/PKV30"),
    P("be/PKV31"),
    P("be/PKV32"),
    P("be/PKV33"),
    P("be/PKV34"),
    P("be/PKV35"),
    P("be/PKV36"),
    P("be/PKV37"),
    P("be/PKV38"),
    P("be/PKV39"),
    /* D9: a component of some bits as a MONITOR_CALL parameter (the real compiler passes the
     * address of a byte that is not the component's: real-compiler-faults.md 2.23) */
    {"be/PKM01", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM02", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM04", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM05", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM06", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM07", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM08", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM10", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    {"be/PKM11", "NDLINK_MON_LIB", 1, NULL, NULL, NULL},
    /* an inline assembly line (BUGS.md A1); not on the host, which refuses it */
    P("pre/ASM1"),
    P("pre/ASM3"),
    /* the other forms of an inline assembly line (BUGS.md A1, asm500.inc) */
    P("pre/ASM6"),
    P("pre/ASM7"),
    P("pre/ASM9"),
    P("pre/ASM10"),
    P("pre/ASM11"),
    P("pre/ASM12"),
    P("pre/ASM16"),
    P("pre/ASM17"),
    P("pre/ASM18"),
    P("pre/ASM19"),
    P("pre/ASM20"),
    P("pre/ASM22"),
    P("pre/ASM23"),
    P("pre/ASM24"),
    P("pre/ASM25"),
    P("pre/ASM26"),
    P("pre/ASM27"),
    P("pre/ASM28"),
    P("pre/ASM30"),
    P("pre/ASM31"),
    P("pre/ASM33"),
    P("pre/ASM34"),
    P("pre/ASM35"),
    P("pre/ASM36"),
    P("pre/ASM37"),
    P("pre/ASM38"),
    P("pre/ASM39"),
    P("pre/ASM41"),
    P("pre/ASM43"),
    P("pre/ASM44"),
    P("pre/ASM45"),
    P("pre/ASM46"),
    P("pre/ASM47"),
    P("pre/ASM48"),
    P("pre/ASM54"),
    P("pre/ASM55"),
    P("pre/ASM56"),
    P("pre/ASM58"),
    P("pre/ASM59"),
    P("pre/ASM61"),
    P("pre/ASM62"),
    P("pre/ASM63"),
    P("pre/ASM64"),
    P("pre/ASJ01"),
    P("pre/ASJ02"),
    P("pre/ASJ03"),
    P("pre/ASJ04"),
    P("pre/ASJ05"),
    P("pre/ASJ06"),
    P("pre/ASJ07"),
    P("pre/ASJ08"),
    P("pre/ASJ09"),
    P("pre/ASJ10"),
    P("pre/ASJ11"),
    P("pre/ASJ12"),
    P("pre/ASJ13"),
    P("pre/ASJ14"),
    P("pre/ASE54"),
    P("pre/ASE55"),
    P("pre/ASE56"),
    P("pre/ASE57"),
    P("pre/ASW01"),
    P("pre/ASW02"),
    P("pre/ASW03"),
    P("pre/ASW04"),
    P("pre/ASW05"),
    P("pre/ASW06"),
    P("pre/ASW07"),
    P("pre/ASW08"),
    P("pre/ASW09"),
    P("pre/ASW10"),
    P("pre/ASW11"),
    P("pre/ASW12"),
    P("pre/ASW13"),
    P("pre/ASW14"),
    P("pre/ASW15"),
    P("pre/ASW16"),
    P("pre/ASW17"),
    P("pre/ASW18"),
    P("pre/ASW19"),
    P("pre/ASW20"),
    P("pre/ASW21"),
    P("pre/ASW22"),
    P("pre/ASW23"),
    P("pre/ASW24"),
    P("pre/ASW25"),
    P("pre/ASW26"),
    P("pre/ASW27"),
    P("pre/ASW28"),
    P("pre/ASW29"),
    P("pre/ASW30"),
    P("pre/ASW31"),
    P("pre/ASW32"),
    P("pre/ASW33"),
    P("pre/ASW34"),
    P("pre/ASW35"),
    P("pre/ASW36"),
    P("pre/ASW37"),
    P("pre/ASW38"),
    P("pre/ASW39"),
    P("pre/ASW40"),
    P("pre/ASW41"),
    P("pre/ASW42"),
    P("pre/ASW43"),
    P("pre/ASW44"),
    P("pre/ASW45"),
    P("pre/ASW46"),
    P("pre/ASW47"),
    P("pre/ASW48"),
    P("pre/ASW49"),
    P("pre/ASW50"),
    P("pre/ASW51"),
    P("pre/ASW52"),
    P("pre/ASW53"),
    P("pre/ASW54"),
    P("pre/ASW55"),
    P("pre/ASW56"),
    P("pre/ASW57"),
    P("pre/ASW58"),
    P("pre/ASW59"),
    P("pre/ASW60"),
    P("pre/ASW61"),
    P("pre/ASW62"),
    P("pre/ASW63"),
    P("pre/ASW64"),
    P("pre/ASW65"),
    P("pre/ASW66"),
    P("pre/ASW67"),
    P("pre/ASW68"),
    P("pre/ASW69"),
    P("pre/ASW70"),
    P("pre/ASW71"),
    P("pre/ASW72"),
    P("pre/ASW73"),
    P("pre/ASW74"),
    P("pre/ASW75"),
    P("pre/ASW76"),
    P("pre/ASW77"),
    P("pre/ASW78"),
    P("pre/ASW79"),
    P("pre/ASW80"),
    P("pre/ASW81"),
    P("pre/ASW82"),
    P("pre/ASW83"),
    P("pre/ASW84"),
    P("pre/ASW85"),
    P("pre/ASW86"),
    P("pre/ASW87"),
    P("pre/ASW88"),
    P("pre/ASW89"),
    P("pre/ASW90"),
    P("pre/ASW91"),
    P("pre/ASW92"),
    P("pre/ASW93"),
    P("pre/ASW94"),
    P("pre/ASW95"),
    P("pre/ASW96"),
    P("pre/ASW97"),
    P("pre/ASW98"),
    P("pre/ASW99"),
    P("pre/ASW100"),
    P("pre/ASW101"),
    P("pre/ASE01"),
    P("pre/ASE02"),
    P("pre/ASE03"),
    P("pre/ASE04"),
    P("pre/ASE05"),
    P("pre/ASE06"),
    P("pre/ASE07"),
    P("pre/ASE08"),
    P("pre/ASE09"),
    P("pre/ASE10"),
    P("pre/ASE11"),
    P("pre/ASE12"),
    P("pre/ASE13"),
    P("pre/ASE14"),
    P("pre/ASE15"),
    P("pre/ASE16"),
    P("pre/ASE17"),
    P("pre/ASE18"),
    P("pre/ASE19"),
    P("pre/ASE20"),
    P("pre/ASE21"),
    P("pre/ASE22"),
    P("pre/ASE23"),
    P("pre/ASE24"),
    P("pre/ASE25"),
    P("pre/ASE26"),
    P("pre/ASE27"),
    P("pre/ASE28"),
    P("pre/ASE29"),
    P("pre/ASE30"),
    P("pre/ASB01"),
    P("pre/ASB07"),
    P("pre/ASB08"),
    P("pre/ASZ01"),
    P("pre/ASZ02"),
    P("pre/ASZ03"),
    P("pre/ASZ04"),
    P("pre/ASZ05"),
    P("pre/ASZ06"),
    P("pre/ASZ07"),
    P("pre/ASZ08"),
    P("pre/ASZ09"),
    P("pre/ASZ10"),
    P("pre/ASZ11"),
    P("pre/ASZ12"),
    P("pre/ASZ13"),
    P("pre/ASZ14"),
    P("pre/ASZ15"),
    P("pre/ASZ16"),
    P("pre/ASZ17"),
    P("pre/ASZ18"),
    P("pre/ASZ19"),
    P("pre/ASZ20"),
    P("pre/ASZ21"),
    P("pre/ASZ22"),
    P("pre/ASZ25"),
    /* "%" comments on a $* line (ASC01, ASC02) */
    P("pre/ASC01"),
    P("pre/ASC02"),
    /* LOOP, and LOOPI and LOOPD of every letter (ASP01 to ASP05) */
    P("pre/ASP01"),
    P("pre/ASP02"),
    P("pre/ASP03"),
    P("pre/ASP04"),
    P("pre/ASP05"),
    /* 32-bit REAL: arithmetic, CONVERT and OUTPUT of a REAL with no REAL literal; the
     * printed values are right (3.5, 7, 9, -7, 0), BUGS.md B3 */
    P("real/RL12"),
    /* 32-bit REAL as a parameter, in-value, out-value, WRITE parameter and local; the printed
     * values are right (BUGS.md B3, second slice) */
    P("real/RP01"),
    P("real/RP02"),
    P("real/RP03"),
    P("real/RP04"),
    P("real/RP05"),
    P("real/RA01"),
    P("real/RA02"),
    P("real/RA03"),
    P("real/RX01"),
    P("real/RX02"),
    /* :=: with the left value in no register: prints 5.000 twice on the nd500x measured 2026-11-28
     * (RX06.out made again by the oracle; the old 0.000 was an nd500x fault, BUGS.md B3) */
    P("real/RX06"),
    /* REAL literals and start values on the fixed nd500x: the printed values are right
     * (BUGS.md B3, third slice) */
    P("real/RL20"),
    P("real/RL22"),
    /* OUTPUT of a REAL in 28 formats for 160 values, REAL arithmetic in loops, overflow,
     * underflow and division by zero, and the value of OUTPUT of a REAL (BUGS.md H21; the
     * same programs run natively in e2e_host) */
    P("real/RO01"),
    P("real/RO02"),
    P("real/RO03"),
    P("real/RO04"),
    /* REAL8: the D registers, arithmetic, relations, CONVERT, parameters, arrays, OUTPUT, **,
     * ++ and --, literals beside a REAL8; the printed values are the real ones (BUGS.md B3,
     * REAL8). R8X03 to R8X05 read their input from the oracle and are in bytes_nd500 only. */
    P("real/R8L12"),
    P("real/R8L13"),
    P("real/R8P01"),
    P("real/R8P02"),
    P("real/R8P03"),
    P("real/R8P04"),
    P("real/R8P05"),
    P("real/R8A01"),
    P("real/R8A02"),
    P("real/R8A03"),
    P("real/R8X01"),
    P("real/R8X02"),
    P("real/RD01"),
    P("real/RD64"),
    /* $REAL-PRECISION 8 or more: every REAL is a REAL8, OUTPUT moves the 8 bytes (RD56 to
     * RD73; RD74 reads its input from the oracle and is in bytes_nd500 only) */
    P("real/RD56"),
    P("real/RD57"),
    P("real/RD59"),
    P("real/RD65"),
    P("real/RD66"),
    P("real/RD67"),
    P("real/RD68"),
    P("real/RD69"),
    P("real/RD72"),
    P("real/RD73"),
    /* a REAL beside a REAL8 as an argument, an in-value, the value of RETURN and the store of
     * an operation or an element (RD80 to RD87) */
    P("real/RD80"),
    P("real/RD81"),
    P("real/RD82"),
    P("real/RD83"),
    P("real/RD84"),
    P("real/RD85"),
    P("real/RD86"),
    P("real/RD87"),
    P("real/RD88"),
    /* a REAL beside a REAL8: the value of a CALL, an element of an array parameter, a
     * component of a packed record, a store (RD90 to RD95) */
    P("real/RD90"),
    P("real/RD91"),
    P("real/RD92"),
    P("real/RD93"),
    P("real/RD94"),
    P("real/RD95"),
    /* the fold of REAL literals (RL28) */
    P("real/RL28"),
    /* REAL and REAL8 components of records, STANDARD routines, routine pointers and a routine inside a
     * routine (RC20, RS30, RS31; RC21 and RC23 read input and are in bytes_nd500 only) */
    P("real/RC20"),
    P("real/RS30"),
    P("real/RS31"),
    /* an 8-byte REAL8 constant as a parameter of a STANDARD routine (RS33) */
    P("real/RS33"),
    /* an array with fewer start values than elements: the rest are 0 (BUGS.md T14) */
    P("dcl/RS04"),
    /* an expression that stores nothing is worked out and dropped (probe NS01, T0309) */
    P("be/NS01"),
    P("be/PT02"),
    P("be/RM08"),
    P("be/RM09"),
    P("be/RM10"),
    P("be/FR01"),
    P("be/FR02"),
    /* round four: set constants among the literals and one member of a set through the
     * register memory (SC01, SC02, SC04); CASE as a jump through a table - ranges,
     * enumerations, lists and ranges of values, nested, with and without ELSE, a selector
     * that is worked out (CS01 to CS04, CS07); a set constant first in every kind of
     * inner block (dcl/FB01); FOR start values (FR03); compares of every pair of operand
     * kinds (CP01); "x + 0" (NW02); the layout of arrays of records (dcl/AL01) and of
     * data-elements declared behind routines (dcl/DL01). be/PL01 and be/NW01, once kept
     * out because the real program prints another result than the manual gives, are in
     * the list further up and down since the owner's rule "copy the real compiler".
     * be/SC03 has warnings on purpose and no output. */
    P("be/SC01"),
    P("be/SC02"),
    P("be/SC04"),
    /* a set whose range starts at 1: NOT, ABS, the set operators, set constants, INSERT
     * and REMOVE, the relations, IN (SL01 to SL07, SL09 to SL12; SM01 and SM07 are the same
     * programs with the range from 0). SQ01 to SQ27: the temporaries and the size of the set operators
     * (docs/measurements/set-temps-2026-10-21.md). */
    P("dcl/SL01"),
    P("dcl/SL02"),
    P("dcl/SL03"),
    P("dcl/SL04"),
    P("dcl/SL05"),
    P("dcl/SL06"),
    P("dcl/SL07"),
    P("dcl/SL09"),
    P("dcl/SL10"),
    P("dcl/SL11"),
    P("dcl/SL12"),
    P("dcl/SM01"),
    P("dcl/SM07"),
    P("dcl/SL08"),
    P("dcl/SM08"),
    P("dcl/SQ01"),
    P("dcl/SQ02"),
    P("dcl/SQ03"),
    P("dcl/SQ04"),
    P("dcl/SQ05"),
    P("dcl/SQ06"),
    P("dcl/SQ07"),
    P("dcl/SQ08"),
    P("dcl/SQ09"),
    P("dcl/SQ10"),
    P("dcl/SQ11"),
    P("dcl/SQ12"),
    P("dcl/SQ13"),
    P("dcl/SQ14"),
    P("dcl/SQ15"),
    P("dcl/SQ16"),
    P("dcl/SQ17"),
    P("dcl/SQ18"),
    P("dcl/SQ19"),
    P("dcl/SQ20"),
    P("dcl/SQ21"),
    P("dcl/SQ22"),
    P("dcl/SQ23"),
    P("dcl/SQ24"),
    P("dcl/SQ25"),
    P("dcl/SQ26"),
    P("dcl/SQ27"),
    P("dcl/SQ28"),
    P("be/CS01"),
    P("be/CS02"),
    P("be/CS03"),
    P("be/CS04"),
    P("be/CS07"),
    P("dcl/FB01"),
    P("be/FR03"),
    P("be/CP01"),
    P("be/NW02"),
    P("dcl/AL01"),
    P("dcl/DL01"),
    /* subtract, multiply and divide into the data-element itself (SUB2, MUL2, DIV2) */
    P("be/IP01"),
    /* packing by bits (src/planc/be-nd500/packed.inc): components of some bits of packed
     * records (GETBF, PUTBF, GETBI, PUTBI) and elements of rows of bits (the BI
     * instructions) - of the module, in a routine, through a pointer, as a parameter */
    P("dcl/PKR01"),
    P("dcl/PKR03"),
    P("be/PKR06"),
    P("be/PKR07"),
    P("be/PKA01"), /* BYTES over a row of bits, D8 */
    P("be/PKU10"), /* a row of bits inside a record, D8 */
    P("be/PKU25"), /* a row of bits of two dimensions, D8 */
    /* BYTES over a row of bits, longer or shorter than the row, of one or two dimensions,
     * lowest index 1: past the row the bytes of what follows in the data area (2026-12-22) */
    P("be/PKU11"),
    P("be/PKU28"),
    P("be/PKU29"),
    P("be/PKU30"),
    P("be/PKU31"),
    /* a row of bits in a record: lowest index 1, of the frame, behind a pointer (2026-12-22) */
    P("be/PKU32"),
    P("be/PKU33"),
    P("be/PKA02"),
    P("be/PKA03"),
    /* more of the same: ranges with a negative lowest value and a sign bit (PKW03), OR
     * and XOR with an element on the right (PKU06), an enumeration component (PKU07),
     * the start value of a record with components of some bits (PKU09).
     * dcl/PKR05 (16 bits "= an 8-bit component" in a packed record) is in the list since
     * card R8: the real program prints 1 and 515 where the manual's place gives 258 and
     * 772, and ours copies the real compiler's place (BUGS.md A18,
     * docs/be-nd500/byte-differences.md 33); dcl/PKR08 to PKR11 are the other shapes.
     * be/PKU08 (the value of a store into a component of some bits) IS in the list since
     * card R2: ours copies the real compiler and prints 13 and 300 as the real program
     * does, where the manual gives 5 and 4 (docs/be-nd500/byte-differences.md 27). */
    P("dcl/PKW03"),
    /* ranges with a negative bound in the fewer bits PLANC-500 G gives them (BUGS.md A19,
     * owner 2026-12-19: copy G's width): the real program prints -1 after storing 1 into
     * (-1:1), 24 after storing -1000 into (-1000:1000), and so does ours */
    P("dcl/PKW01"),
    P("dcl/PKW02"),
    P("dcl/PKR02"),
    P("dcl/PKD01"),
    P("be/PKU06"),
    P("be/PKU07"),
    P("be/PKU08"),
    P("be/PKU09"),
    P("dcl/PKR05"),
    P("dcl/PKR08"),
    P("dcl/PKR09"),
    P("dcl/PKR10"),
    P("dcl/PKR11"),
    /* "name MOD n" in a record (BUGS.md B12, QF04; layout_record in src/planc/fe/layout.inc) */
    P("dcl/QF04"),
    P("dcl/MD01"),
    P("dcl/MD02"),
    P("dcl/MD03"),
    P("dcl/MD04"),
    P("dcl/MD05"),
    /* round five: a compare of two part results and the register given out behind it
     * (RM11); parts of arrays and whole arrays as parameters, the address of an element
     * as a value, and the words of the frame a descriptor is built in (AP01 to AP03) */
    P("be/RM11"),
    P("be/AP01"),
    P("be/AP02"),
    P("be/AP03"),
    /* what W1 holds behind a RETURN without a value (RM12); the words of the frame for
     * FOR limits, handlers and part results (FL01). NOT in the list, for the reason BE08
     * is not: be/CS09 (a CASE right behind a store of a word that does not fit the
     * one-byte selector: the real program prints 257 and 21 and then jumps to address
     * 0; the manual gives 1 21 31 7, and ours clears the rest of the register - BUGS.md
     * C8). */
    P("be/RM12"),
    P("be/FL01"),
    /* Since the owner's rule "copy the real compiler" (2026-10-13) these three are the
     * real object (tests/bytes/MATCH: be/NW01 and be/TS05 since card Q1B, be/CS09 since
     * card R1), so they are run and compared like every other probe: what was said
     * above about be/NW01 and be/CS09 staying out is no longer true. */
    P("be/NW01"),
    P("be/TS05"),
    P("be/CS09"),
    /* card R4: be/CS08 (no RET behind a CASE without ELSE whose groups all return) is the
     * real object; the real program prints 1 and stops after f(0), and so does ours */
    P("be/CS08"),
    /* more words of the frame: a FOR limit inside a handler, a FOR whose start value has
     * a part result, a CASE selector, FOR over a list (FL02, FL03). be/FL04 is in the
     * list since card R7 - a handler whose own part result waits takes the word the
     * statement it was called from keeps ITS part result in: the real program prints 14
     * where the part result f(m + 10) = 14 and the handler's value 10 give 24, and ours
     * copies the real compiler (BUGS.md C9; docs/be-nd500/byte-differences.md sections 12
     * and 32). be/FL05 has more shapes of the same. */
    P("be/FL02"),
    P("be/FL03"),
    P("be/FL04"),
    P("be/FL05"),
    /* what a register holds after it was stored into a parameter slot (regs.inc,
     * param_store) */
    P("be/RM13"),
    /* which register the next value gets behind a tested BOOLEAN out-value (regs.inc,
     * val_jump) */
    P("be/RM14"),
    /* a wider element stored into a narrower one with an index that is an operation;
     * RETURN of an element (regs.inc, val_store and load_value) */
    P("be/RM15"),
    /* round seven: the temporaries of a frame in their true size and the fill of a
     * BYTES (TS01 to TS03; regs.inc, val_fill, and temp_new in emit.c); a call inside
     * the value of a parameter, with FREES moved up around it (TS04; regs.inc,
     * val_call). NOT in the list, for the reason BE08 is not: be/TS05 - a narrow in-value
     * that is in W1 already when its call comes is not cut by the real compiler: its
     * program prints 300 301 51 300 where the manual gives 44 45 51 44, which ours
     * prints (BUGS.md C8; regs.inc, val_call, "a narrow in-value is cut by the caller"). */
    P("be/TS01"),
    P("be/TS02"),
    P("be/TS03"),
    P("be/TS04"),
    /* round eight: the text move in the register memory (TM01; regs.inc, val_text_move),
     * SHIFT with a count that is narrower, held or an element (SH01; regs.inc, eval), an
     * add or subtract in place with a component as its operand (IP02; in_place_form),
     * the constant 0 beside a narrow value (NW03; src/planc/fe/lower.c, binary) */
    P("be/TM01"),
    P("be/SH01"),
    P("be/IP02"),
    P("be/NW03"),
    /* forms first met in the corpus programs (CO01: MAXINDEX beside constants, the
     * address of an element of an array parameter, a relation with calls as a
     * parameter); a register stored into an element or a component (RM16) */
    P("be/CO01"),
    P("be/RM16"),
    /* round nine: records - a component of an element of an array of records, a record
     * inside a record, an array inside a record behind an address (RC01; regs.inc,
     * is_rladdr and asm_place), a record stored into a record and a record as a
     * parameter (RC02; val_copy, addr_load), an index for a record inside an element
     * (RC03) */
    P("be/RC01"),
    P("be/RC02"),
    P("be/RC03"),
    /* round ten: routines declared inside a routine - their temporaries, values that
     * are worked out as their parameters, a FOR inside one (NR01); a WRITE parameter, an
     * array parameter and an error exit under a handler (NR02); emit.c, frame_plan and
     * nested_statement; regs.inc, val_call */
    P("be/NR01"),
    P("be/NR02"),
    /* card T3 (round eighteen): a routine inside a routine in the positions of section 22.6:
     * first and last of the declarations, without and with a value, with parameters, a
     * RETURN in the middle of a void one (LR01 LR02 LR04 LR05 LR06 LR07 LR08). LR03 (behind a
     * statement) is an error in the real compiler; LR04 (depth 2) is in the list (BUGS.md C17) */
    P("be/LR01"),
    P("be/LR02"),
    P("be/LR04"),
    P("be/LR05"),
    P("be/LR06"),
    P("be/LR07"),
    P("be/LR08"),
    P("be/LR09"),
    /* round ten: FOR that ends with an add and a compare - a control variable that is
     * never negative, of an enumeration, a limit of another size (FR05; lower_for_range
     * in src/planc/fe/lower.c). FR04 (an enumeration IN REVERSE) is run here since card R3: the real
     * program prints 3 5 12 where the manual gives 3 5 8, and ours copies the real compiler
     * (the compare without sign; BUGS.md C12, docs/be-nd500/byte-differences.md 28). FR06 and
     * FR10 (a FOR whose body changes its limit: a plain variable is read at every round,
     * anything else once) print what the real compilers print (BUGS.md C15, C18) */
    P("be/FR04"),
    P("be/FR05"),
    P("be/FR06"),
    P("be/FR10"),
    P("be/PKU24"),
    /* round thirteen: "++" and "--" on a component of a RECORD PACKED (PKI01) and the four
     * statements the old code wrote between its two fences (OC01 to OC04); round fourteen:
     * NEW with a call, an operation or a constant in its bounds (OD01 to OD06) and the
     * parameters of a STANDARD call (OE01; OE02, MONITOR_CALL, is above with BE29) */
    P("be/PKI01"),
    P("be/OC01"),
    P("be/OC02"),
    P("be/OC03"),
    P("be/OC04"),
    P("be/OD01"),
    P("be/OD02"),
    P("be/OD03"),
    P("be/OD04"),
    P("be/OD05"),
    P("be/OD06"),
    P("be/OE01"),
    {NULL, NULL, 0, NULL, NULL, NULL}};
#endif

static const char *planc_lib;
static const char *nd500x;
static const char *sintran_root;
static const char *sintran_user;
static const char *assembler;

/* Read a whole file as text. Returns the bytes with a closing zero (to be freed) and
 * sets *len, or NULL. */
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
        if (n + 1 >= cap)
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
        got = fread(buf + n, 1, cap - n - 1, f);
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

/* Copy a file byte for byte. Returns 0, or -1. */
static int copy_file(const char *from, const char *to)
{
    FILE *in = fopen(from, "rb");
    FILE *out;
    static char block[65536];
    size_t got;
    int ok = 1;

    if (in == NULL)
    {
        return -1;
    }
    out = fopen(to, "wb");
    if (out == NULL)
    {
        fclose(in);
        return -1;
    }
    while ((got = fread(block, 1, sizeof block, in)) > 0)
    {
        if (fwrite(block, 1, got, out) != got)
        {
            ok = 0;
            break;
        }
    }
    fclose(in);
    if (fclose(out) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -1;
}

/* Print the first line where two texts differ. */
static void show_difference(const char *got, const char *want)
{
    int line = 1;
    while (*got != '\0' || *want != '\0')
    {
        size_t gl = strcspn(got, "\n");
        size_t wl = strcspn(want, "\n");
        if (gl != wl || strncmp(got, want, gl) != 0)
        {
            printf("    line %d\n      ours: \"%.*s\"\n      real: \"%.*s\"\n", line, (int)gl, got,
                   (int)wl, want);
            return;
        }
        if ((got[gl] == '\n') != (want[wl] == '\n'))
        {
            printf("    line %d: one ends with a line end, the other does not\n", line);
            return;
        }
        got += gl + (got[gl] == '\n');
        want += wl + (want[wl] == '\n');
        line++;
    }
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

/* 1 if the file can be opened for reading. */
static int readable(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        return 0;
    }
    fclose(f);
    return 1;
}

/* What one_program answers. */
enum
{
    PROGRAM_FAILED = 0,
    PROGRAM_PASSED = 1,
    PROGRAM_NOT_RUN = 2
};

/* The file names of one program's five steps. */
typedef struct
{
    const char *name;
    char work[1024];
    char s_path[1100];
    char o_path[1100];
    char dom_path[1100];
} program_paths;

/* The library the program needs beside PLANC-LIB, named by its environment variable.
 * Returns PROGRAM_NOT_RUN after a message when it is missing, else 0 and *extra_lib
 * (NULL when the program needs none). */
static int find_extra_lib(const program *prog, const char *name, const char **extra_lib)
{
    const char *lib;
    *extra_lib = NULL;
    if (prog->lib_env == NULL)
    {
        return 0;
    }
    lib = getenv(prog->lib_env);
    if (lib == NULL || lib[0] == '\0')
    {
        printf("NOT RUN %s: it needs one more library and %s is not set. "
               "NOT TESTED.\n",
               name, prog->lib_env);
        return PROGRAM_NOT_RUN;
    }
    if (!readable(lib))
    {
        printf("NOT RUN %s: the file %s names cannot be read. NOT TESTED.\n", name,
               prog->lib_env);
        return PROGRAM_NOT_RUN;
    }
    *extra_lib = lib;
    return 0;
}

/* Step 1: planc writes the assembler text. 1 if it did, else 0 after a message. */
static int compile_step(const program *prog, const program_paths *pp)
{
    const char *prog_path = prog->path;
    const char *name = pp->name;
    char src[1024];
    char log[1100];
    char include_dir[1100];
    char names_dir[1100];
    char date_env[96];
    const char *planc_argv[12];
    int na;

    include_dir[0] = '\0';
    names_dir[0] = '\0';
    if (prog->own_include)
    {
        /* the directory part of the probe's path under the probe directory */
        int dir_len = (int)(name - prog_path);
        snprintf(include_dir, sizeof include_dir, "%s/%.*s", E2E_PROBE_DIR,
                 dir_len > 0 ? dir_len - 1 : 0, prog_path);
#ifdef E2E_TUTORIAL
        /* ... and the directory that holds the MON-CALL-NAMES file of the probes */
        snprintf(names_dir, sizeof names_dir, "%s", E2E_NAMES_DIR);
#endif
    }
    snprintf(src, sizeof src, "%s/%s.PLNC", E2E_PROBE_DIR, prog_path);
    snprintf(log, sizeof log, "%s.planc.log", pp->work);
    date_env[0] = '\0';
    if (prog->date != NULL)
    {
        snprintf(date_env, sizeof date_env, "SOURCE_DATE_EPOCH=%s", prog->date);
    }
    na = 0;
    planc_argv[na++] = E2E_PLANCC;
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
    planc_argv[na++] = pp->s_path;
    planc_argv[na] = NULL;
    if (runcmd_to_log(planc_argv, log, date_env[0] != '\0' ? date_env : NULL) != 0)
    {
        printf("%s %s: planc did not compile it\n", fail_word, name);
        show_log(log);
        return 0;
    }
    return 1;
}

/* Our objects of the program being built, one per module, in the order of the modules
 * (tests/common/nd500objs.h). Static: too many bytes for the stack. */
static char e2e_objs[ND500_MAX_OBJECTS][ND500_OBJECT_PATH];
static unsigned e2e_nobjs;

/* Step 2: nd500-as makes the objects, one per module. 1 if it did, else 0 after a message. */
static int assemble_step(const program_paths *pp)
{
    char log[1100];
    char failed[ND500_OBJECT_PATH + 100];
    int rc;

    /* 2. assemble. With -L: without it nd500-as drops every symbol that starts with a
     *    capital L, a global one too, and an exported name like LONGROUTIN is then not
     *    defined for other objects (probe be/BE43; BUGS.md C6; the full note is in
     *    tests/bytes/bytes_nd500.c at the same call). One text per module, one object each
     *    (nd500objs.h). */
    snprintf(log, sizeof log, "%s.as.log", pp->work);
    rc = nd500_assemble_all(assembler, pp->s_path, log, e2e_objs, &e2e_nobjs, failed,
                            sizeof failed);
    if (rc != 0)
    {
        printf("%s %s: nd500-as failed on the text planc wrote (%s)\n", fail_word, pp->name,
               failed);
        if (rc != -1)
        {
            show_log(log);
        }
        return 0;
    }
    return 1;
}

/* Step 3: ndlink makes the domain. 1 if it did, else 0 after a message. */
static int link_step(const program_paths *pp, const char *extra_lib)
{
    char log[1100];
    const char *link_argv[ND500_MAX_OBJECTS + 10];
    unsigned k;
    int na;

    snprintf(log, sizeof log, "%s.ndlink.log", pp->work);
    na = 0;
    link_argv[na++] = E2E_NDLINK;
    link_argv[na++] = "-o";
    link_argv[na++] = pp->dom_path;
    for (k = 0; k < e2e_nobjs; k++) /* in the order of the modules */
    {
        link_argv[na++] = e2e_objs[k];
    }
    if (extra_lib != NULL)
    {
        link_argv[na++] = "-l";
        link_argv[na++] = extra_lib;
    }
    link_argv[na++] = "-l";
    link_argv[na++] = planc_lib;
    link_argv[na] = NULL;
    if (runcmd_to_log(link_argv, log, NULL) != 0)
    {
        printf("%s %s: ndlink did not link it\n", fail_word, pp->name);
        show_log(log);
        return 0;
    }
    return 1;
}

/* The SINTRAN root one program runs in. The real SINTRAN_ROOT keeps its user folder from run
 * to run (the oracle root's GUEST holds thousands of files), so a program that wrote a
 * file left it for the next program and the next run: T19RAND:DATA, H01 to H09 (BUGS.md
 * H22). Each program gets a root of its own under the work directory: SYSTEM is a link to
 * the real one (vendor programs and libraries, only read), the user folder and the other
 * folders are new and empty. Returns 0 and fills root and dom_in, or -1 after a message. */
#ifdef _WIN32
/* symlink() is POSIX only, and nd500x runs on Unix: on Windows check_environment() stops
 * the test as NOT RUN before any program gets here. Reached all the same, this fails, never
 * passes (and tmproot_remove of tests/common/tmproot.h refuses the empty root). */
static int make_private_root(const program_paths *pp, char *root, size_t root_size, char *dom_in,
                             size_t dom_size)
{
    (void)root_size;
    (void)dom_in;
    (void)dom_size;
    root[0] = '\0';
    printf("%s %s: a private SINTRAN root needs POSIX calls (tests/common/tmproot.h)\n", fail_word,
           pp->name);
    return -1;
}
#else
static int make_private_root(const program_paths *pp, char *root, size_t root_size, char *dom_in,
                             size_t dom_size)
{
    static const char *const extra[] = {"SCRATCH", "UTILITY", "DOMAIN-USER", "FLOPPY-USER"};
    char from[1100];
    char to[1300];
    size_t i;

    if (tmproot_make(E2E_WORK_DIR, pp->name, root, root_size) != 0)
    {
        printf("%s %s: cannot make the private root under %s\n", fail_word, pp->name,
               E2E_WORK_DIR);
        return -1;
    }
    /* the user file (tools/sintran-users.json): indexes for 143B, page quotas for 221B and
     * CREATE-FILE with a page count (ndmonlib BUGS.md M23) */
    if (tmproot_users(root) != 0)
    {
        printf("%s %s: cannot write USERS.JSON into %s\n", fail_word, pp->name, root);
        return -1;
    }
    /* the device start values (tools/sintran-devices.json): the terminal type MON 16B reads,
     * as in the oracle's root, so ours sees what the real program saw */
    if (tmproot_devices(root) != 0)
    {
        printf("%s %s: cannot write DEVICES.JSON into %s\n", fail_word, pp->name, root);
        return -1;
    }
    snprintf(from, sizeof from, "%s/SYSTEM", sintran_root);
    snprintf(to, sizeof to, "%s/SYSTEM", root);
    if (symlink(from, to) != 0)
    {
        printf("%s %s: cannot link %s\n", fail_word, pp->name, to);
        return -1;
    }
    for (i = 0; i < sizeof extra / sizeof extra[0]; i++)
    {
        snprintf(to, sizeof to, "%s/%s", root, extra[i]);
        (void)mkdir(to, 0777);
    }
    snprintf(to, sizeof to, "%s/%s", root, sintran_user);
    if (mkdir(to, 0777) != 0 && access(to, W_OK) != 0)
    {
        printf("%s %s: cannot make the user folder %s\n", fail_word, pp->name, to);
        return -1;
    }
    snprintf(dom_in, dom_size, "%s/%s.DOM", to, domain_name);
    return 0;
}
#endif

/* Step 4: the domain goes into the SINTRAN user directory, the emulator's shell gets its name
 * and the input line, if any, then its input ends, as in the oracle harness. Returns what the program printed (inside
 * *run_log, which the caller frees), or NULL after a message. */
static char *run_step(const program *prog, const program_paths *pp, char **run_log)
{
    char log[1100];
    char err_path[1110];
    char stdin_file[1100];
    const char *emu_argv[10];
    runcmd_io io;
    size_t log_len = 0;
    char *got;
    char root[1200];
    char dom_in[1500];

    *run_log = NULL;
    if (make_private_root(pp, root, sizeof root, dom_in, sizeof dom_in) != 0)
    {
        (void)tmproot_remove(E2E_WORK_DIR, root);
        return NULL;
    }
    if (copy_file(pp->dom_path, dom_in) != 0)
    {
        printf("%s %s: cannot copy the domain to %s\n", fail_word, pp->name, dom_in);
        (void)tmproot_remove(E2E_WORK_DIR, root);
        return NULL;
    }
    snprintf(log, sizeof log, "%s.run.log", pp->work);
    if (prog->input != NULL)
    {
        /* a program that reads a line: the name of the domain and the line; then the input
         * ends (no EXIT, as tools/oracle/planc500-oracle.sh step 4; BUGS.md P9, P12) */
        char in_path[1100];
        FILE *in;
        snprintf(in_path, sizeof in_path, "%s.stdin.txt", pp->work);
        in = fopen(in_path, "wb");
        if (in == NULL)
        {
            printf("%s %s: cannot write %s\n", fail_word, pp->name, in_path);
            (void)tmproot_remove(E2E_WORK_DIR, root);
            return NULL;
        }
        fprintf(in, "%s\n%s\n", domain_name, prog->input);
        fclose(in);
        snprintf(stdin_file, sizeof stdin_file, "%s", in_path);
    }
    else
    {
        snprintf(stdin_file, sizeof stdin_file, "%s/stdin.txt", E2E_WORK_DIR);
    }
    snprintf(err_path, sizeof err_path, "%s.err", log);
    emu_argv[0] = nd500x;
    emu_argv[1] = "--monitor";
    emu_argv[2] = "--user";
    emu_argv[3] = sintran_user;
    emu_argv[4] = "--sintran-root";
    emu_argv[5] = root;
    emu_argv[6] = NULL;
    memset(&io, 0, sizeof io);
    io.in_path = stdin_file;
    io.out_path = log;
    io.err_path = err_path;
    io.time_limit = RUN_TIMEOUT;
    (void)runcmd(emu_argv, &io);
    if (tmproot_remove(E2E_WORK_DIR, root) != 0)
    {
        printf("%s %s: cannot remove the private root %s\n", fail_word, pp->name, root);
        return NULL;
    }
    *run_log = read_file(log, &log_len);
    got = *run_log ? nd500_program_output(*run_log, domain_name) : NULL;
    if (got == NULL)
    {
        printf("%s %s: the program did not run to its end under nd500x (%s)\n", fail_word,
               pp->name, log);
        free(*run_log);
        *run_log = NULL;
    }
    return got;
}

/* One program through all five steps. PROGRAM_PASSED if it printed the right text;
 * PROGRAM_NOT_RUN if a library it needs was not given to the test. */
static int one_program(const program *prog)
{
    const char *prog_path = prog->path;
    const char *name = strrchr(prog_path, '/');
    char want_path[1024];
    program_paths pp;
    const char *extra_lib;
    char *want;
    char *run_log;
    char *got;
    size_t want_len = 0;
    int ok;

    name = name ? name + 1 : prog_path;
    if (find_extra_lib(prog, name, &extra_lib) != 0)
    {
        return PROGRAM_NOT_RUN;
    }
    pp.name = name;
    snprintf(want_path, sizeof want_path, "%s/%s.out", E2E_PROBE_DIR, prog_path);
    snprintf(pp.work, sizeof pp.work, "%s/%s", E2E_WORK_DIR, name);
    snprintf(pp.s_path, sizeof pp.s_path, "%s.s", pp.work);
    snprintf(pp.o_path, sizeof pp.o_path, "%s.o", pp.work);
    snprintf(pp.dom_path, sizeof pp.dom_path, "%s.DOM", pp.work);

    want = read_file(want_path, &want_len);
    if (want == NULL)
    {
        printf("%s %s: no %s.out beside the source\n", fail_word, name, name);
        return 0;
    }

    if (!compile_step(prog, &pp) || !assemble_step(&pp) || !link_step(&pp, extra_lib))
    {
        free(want);
        return 0;
    }
    got = run_step(prog, &pp, &run_log);
    if (got == NULL)
    {
        free(want);
        return 0;
    }
    /* 5. compare */
    ok = strlen(got) == want_len && memcmp(got, want, want_len) == 0;
    if (ok)
    {
        printf("passed  %s\n", name);
    }
    else
    {
        printf("%s %s: it prints something else than the real compiler's program\n", fail_word,
               name);
        show_difference(got, want);
    }
    free(run_log);
    free(want);
    return ok;
}

static int not_run(const char *why)
{
    printf("NOT RUN: %s\n"
           "The end-to-end test needs NDLINK_PLANC_LIB (the real PLANC-LIB.NRF), ND500X\n"
           "(the nd500x emulator) and SINTRAN_ROOT (its SINTRAN root directory), and the\n"
           "nd500-as assembler on the PATH or named by ND500_AS. Nothing was tested.\n",
           why);
    return NOT_RUN;
}

#ifdef E2E_TUTORIAL
/*
 * THE TUTORIAL MODE (card T46; PLAN.md phase 8 todo 1)
 *
 * The same five steps for every program of the tutorial "PLANC, step by step"
 * (tests/tutorial/MANIFEST, 174 programs) that has a NAME.out - a program the real
 * PLANC-500 G compiled without a message, the real linker linked and nd500x ran to its end.
 * A program without a NAME.out shows a message of the compiler or does not link: it has
 * nothing to print and is counted as "no output to compare", not as passed.
 *
 * tests/tutorial/OPEN names the programs that do not pass yet, one a line:
 *     ch04/T0405 BUGS.md T2: the standard routine MIN is not built
 * Such a program is run like the others. When it fails it is reported "open" and the test
 * does not fail for it; when it PASSES the test fails until its line is taken out - the
 * list cannot go stale. A line that names no program of the MANIFEST, or cites no entry
 * "BUGS.md Xn", fails the test too. A program that fails and is not on the list fails the
 * test: no number of failures is tolerated, every one is named with its cause.
 */
#define TUT_MAX 512

static char *tut_text;
static char *open_text;

/* The cause the line of `path` in OPEN gives, or NULL. `used[k]` is set for the line. */
static const char *open_cause(const char *path, char **lines, int nlines, char *used)
{
    size_t len = strlen(path);
    int k;
    for (k = 0; k < nlines; k++)
    {
        if (strncmp(lines[k], path, len) == 0 && lines[k][len] == ' ')
        {
            used[k] = 1;
            return lines[k] + len + 1;
        }
    }
    return NULL;
}

/* Cut a text into its lines that are not empty and do not start with #. */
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

/* Fills `prog` from one MANIFEST line: the path, then the words input=, date= and
 * needs=moncalls. The line is cut up in place. */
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
        if (strncmp(f, "input=", 6) == 0)
        {
            prog->input = f + 6;
        }
        else if (strncmp(f, "date=", 5) == 0)
        {
            prog->date = f + 5;
        }
        else if (strcmp(f, "needs=moncalls") == 0)
        {
            prog->lib_env = "NDLINK_MON_LIB";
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
    int skipped;
    int no_out;
} tutorial_counts;

/* Counts the result `r` of one tutorial program and prints the line that goes with it. */
static void tutorial_judge(const program *prog, int r, tutorial_counts *c)
{
    if (r == PROGRAM_NOT_RUN)
    {
        c->skipped++;
    }
    else if (r == PROGRAM_PASSED && prog->open)
    {
        printf("FAILED  %s: it is on tests/tutorial/OPEN and it passes now - take its "
               "line out (%s)\n",
               prog->path, prog->open);
        c->failed++;
    }
    else if (r == PROGRAM_PASSED)
    {
        c->passed++;
    }
    else if (prog->open)
    {
        if (strstr(prog->open, "BUGS.md ") == NULL)
        {
            printf("FAILED  %s: its line in tests/tutorial/OPEN cites no BUGS.md entry\n",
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

static int tutorial_run(void)
{
    static char *man[TUT_MAX];
    static char *opn[TUT_MAX];
    static char used[TUT_MAX];
    char path[1024];
    size_t len = 0;
    int nman;
    int nopn = 0;
    int i;
    tutorial_counts c;

    memset(&c, 0, sizeof c);
    snprintf(path, sizeof path, "%s/MANIFEST", E2E_PROBE_DIR);
    tut_text = read_file(path, &len);
    if (tut_text == NULL)
    {
        printf("FAILED  cannot read %s\n", path);
        return 1;
    }
    nman = split_lines(tut_text, man, TUT_MAX);
    snprintf(path, sizeof path, "%s/OPEN", E2E_PROBE_DIR);
    open_text = read_file(path, &len);
    if (open_text != NULL)
    {
        nopn = split_lines(open_text, opn, TUT_MAX);
    }

    for (i = 0; i < nman; i++)
    {
        program prog;
        char out_path[1024];
        int r;

        tutorial_parse_line(&prog, man[i]);
        prog.open = open_cause(prog.path, opn, nopn, used);
        snprintf(out_path, sizeof out_path, "%s/%s.out", E2E_PROBE_DIR, prog.path);
        if (!readable(out_path))
        {
            if (prog.open)
            {
                printf("FAILED  %s: it is on tests/tutorial/OPEN and has no .out - the real "
                       "program printed nothing to compare with; take its line out\n",
                       prog.path);
                c.failed++;
            }
            else
            {
                c.no_out++;
            }
            continue;
        }
        fail_word = prog.open ? "open   " : "FAILED ";
        r = one_program(&prog);
        fail_word = "FAILED ";
        tutorial_judge(&prog, r, &c);
    }
    for (i = 0; i < nopn; i++)
    {
        if (!used[i])
        {
            printf("FAILED  a line of tests/tutorial/OPEN names no program of the MANIFEST: "
                   "%s\n",
                   opn[i]);
            c.failed++;
        }
    }
    printf("%d tutorial programs: %d print what the real compiler's program prints, %d open "
           "(named in tests/tutorial/OPEN, not passed), %d failed, %d have no output to "
           "compare (a message or no link in the real chain)",
           nman, c.passed, c.open, c.failed, c.no_out);
    if (c.skipped)
    {
        printf(", %d NOT RUN (a library they need was not given)", c.skipped);
    }
    printf("\n");
    free(tut_text);
    free(open_text);
    if (c.failed)
    {
        return 1;
    }
    return c.skipped ? NOT_RUN : 0;
}
#endif

/* Reads the environment and checks every tool the test needs. 0 if all is there, else the
 * exit code (NOT_RUN after the message). */
static int check_environment(void)
{
#ifdef _WIN32
    return not_run("this test runs where nd500x runs, on Unix: each program's private SINTRAN "
                   "root is made with POSIX calls (tests/common/tmproot.h).");
#endif
    planc_lib = getenv("NDLINK_PLANC_LIB");
    nd500x = getenv("ND500X");
    sintran_root = getenv("SINTRAN_ROOT");
    sintran_user = getenv("SINTRAN_USER");
    assembler = getenv("ND500_AS");
    if (sintran_user == NULL || sintran_user[0] == '\0')
    {
        sintran_user = "GUEST";
    }
    make_domain_name();
    if (assembler == NULL || assembler[0] == '\0')
    {
        assembler = "nd500-as";
    }

    if (planc_lib == NULL || planc_lib[0] == '\0')
    {
        return not_run("NDLINK_PLANC_LIB is not set.");
    }
    if (nd500x == NULL || nd500x[0] == '\0')
    {
        return not_run("ND500X is not set.");
    }
    if (sintran_root == NULL || sintran_root[0] == '\0')
    {
        return not_run("SINTRAN_ROOT is not set.");
    }
    if (!readable(planc_lib))
    {
        return not_run("the file NDLINK_PLANC_LIB names cannot be read.");
    }
    if (!readable(nd500x))
    {
        return not_run("the file ND500X names cannot be read.");
    }
    if (!have_program(assembler))
    {
        return not_run("the nd500-as assembler was not found.");
    }
    return 0;
}

/* Checks the SINTRAN user directory is writable and writes the stdin file for the emulator's
 * shell. 0 if done, else the exit code. */
static int prepare_work_files(void)
{
    char path[1024];
    FILE *f;

    /* The SINTRAN user directory must be there and writable: try it with the name the
     * domain will have. */
    snprintf(path, sizeof path, "%s/%s/%s.DOM", sintran_root, sintran_user, domain_name);
    f = fopen(path, "wb");
    if (f == NULL)
    {
        return not_run("cannot write into the SINTRAN user directory.");
    }
    fclose(f);
    remove(path);

    /* What is typed to the emulator's shell: the name of the domain; then the input ends
     * (no EXIT, as tools/oracle/planc500-oracle.sh step 4; BUGS.md P9, P12). */
    snprintf(path, sizeof path, "%s/stdin.txt", E2E_WORK_DIR);
    f = fopen(path, "wb");
    if (f == NULL)
    {
        printf("FAILED  cannot write into the work directory %s\n", E2E_WORK_DIR);
        return 1;
    }
    fprintf(f, "%s\n", domain_name);
    fclose(f);
    return 0;
}

int main(void)
{
    int rc;
    int i;
    int passed = 0;
    int failed = 0;
    int skipped = 0;

    rc = check_environment();
    if (rc != 0)
    {
        return rc;
    }
    rc = prepare_work_files();
    if (rc != 0)
    {
        return rc;
    }

#ifdef E2E_TUTORIAL
    (void)i;
    (void)passed;
    (void)failed;
    (void)skipped;
    return tutorial_run();
#else
    for (i = 0; programs[i].path != NULL; i++)
    {
        switch (one_program(&programs[i]))
        {
        case PROGRAM_PASSED:
            passed++;
            break;
        case PROGRAM_NOT_RUN:
            skipped++;
            break;
        default:
            failed++;
            break;
        }
    }
#endif
    printf("%d programs: %d passed, %d failed", passed + failed + skipped, passed, failed);
    if (skipped)
    {
        printf(", %d NOT RUN (a library they need was not given - see above)", skipped);
    }
    printf("\n");
    /* A program that was not run is not a program that passed: with none failed the test
     * still does not come out as passed, ctest shows it as "Skipped". */
    if (failed)
    {
        return 1;
    }
    return skipped ? NOT_RUN : 0;
}
