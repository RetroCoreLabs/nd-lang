/*
 * e2e_host.c - the gate of the host path: PLANC source in, text on standard output out.
 *
 * For every program in the list below:
 *
 *   1. plancc --emit c   PLANC source      -> C text            (this repository)
 *   2. the C compiler    C text + libplanc -> a program         (the compiler CMake found)
 *   3. the program is run on this machine
 *   4. what it printed is compared, byte for byte, with NAME.out beside the source:
 *      what the same source printed when the REAL PLANC-500 compiler and the REAL ND
 *      Linker built it and it ran on the ND-500 (tools/oracle/planc500-oracle.sh).
 *
 * The list is the one of src/ndlink/tests/e2e_nd500.c - the programs that run on the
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
 *   all - the runtime's terminal does not write it (runtime/planc_io.c planc_outbt;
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
 * HOW LONG IT TAKES: about 8 minutes on a build tree on a Windows disk seen from WSL,
 *   since libplanc.a holds ndmonlib; it took about 70 seconds before (BUGS.md H5, open).
 *
 * Needs nothing from outside: the paths of plancc, the C compiler, the runtime library
 * and the probes are compile definitions (tests/host/CMakeLists.txt).
 *
 * Exit status: 0 every program printed the right text; 1 at least one did not, or was
 * refused by the host back end (it is named, with the reason plancc gave). A program
 * that is refused is a failure: nothing is skipped and no number of failures is let
 * through.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *path;       /* under the probe directory, without the file type */
    int         own_include; /* plancc gets "-I <directory of the probe>" (BE29: the
                                names file of MONITOR_CALL lies beside it) */
    int         host_probe; /* it lies in tests/host/probes */
} program;

#define P(path) { path, 0, 0 }
#define H(path) { path, 0, 1 }

/* be/BE08 is NOT in the list, by decision (2026-10-12): it is the one documented
 * difference from PLANC-500 G (docs/measurements/backend-2026-10-11.md section 2).
 * The real compiler prints 300 there through a fault of its register memory; ours
 * follows the manual and prints 44. The probe and its .out stay in the oracle's
 * folder. Do not put BE08 back and do not change the compiler to print 300.
 *
 * MUST STAY IN STEP with the list in src/ndlink/tests/e2e_nd500.c: a probe added there
 * belongs here too, or this comment must say why not. Not in either list: a probe with
 * a diagnostic (the harness makes no .out for it) and everything with REAL (BUGS.md
 * B3). BE29 needs the names file of MONITOR_CALL beside it (own_include); unlike the
 * ND-500 test it needs no library from outside, so here it always runs. */
static const program programs[] = {
    P("be/BE01"), P("be/BE02"), P("be/BE03"), P("be/BE04"), P("be/BE05"), P("be/BE06"), P("be/BE07"),
    P("be/BE09"), P("be/BE10"), P("be/BE11"), P("be/BE12"), P("be/BE13"), P("be/BE14"), P("be/BE15"), P("be/BE16"),
    P("be/BE17"), P("be/BE18"), P("be/BE19"), P("be/BE20"), P("be/BE21"), P("be/BE22"), P("be/BE23"), P("be/BE24"),
    P("be/BE26"), P("be/BE27"), P("be/BE28"),
    { "be/BE29", 1, 0 },
    P("be/BE33"), P("be/BE35"),
    P("dcl/DCL01"), P("dcl/DCL02"), P("dcl/DCL04"), P("dcl/DCL07"), P("dcl/DCL10"), P("dcl/DCL13"), P("dcl/DCL15"),
    P("dcl/DCL17"), P("dcl/DCL18"), P("dcl/DCL19"), P("dcl/DCL30"),
    P("exp/EXP01"), P("exp/EXP02"), P("exp/EXP03"), P("exp/EXP04"), P("exp/EXP06"), P("exp/EXP08"), P("exp/EXP09"),
    P("exp/EXP10"),
    P("gen/GEN03"), P("gen/GEN04"), P("gen/GEN05"), P("gen/GEN07"), P("gen/GEN08"), P("gen/GEN09"), P("gen/GEN10"),
    P("gen/GEN11"),
    P("gen/GEN12"), P("gen/GEN13"), P("gen/GEN14"), P("gen/GEN15"), P("gen/GEN16"), P("gen/GEN17"), P("gen/GEN18"),
    P("gen/GEN19"), P("gen/GEN20"), P("gen/GEN22"), P("gen/GEN27"), P("gen/GEN30"), P("gen/GEN31"), P("gen/GEN32"), P("gen/GEN33"),
    P("gen/GEN34"), P("gen/GEN35"),
    P("kw/KW01"), P("kw/KW02"), P("kw/KW21"), P("kw/KW27"), P("kw/KW29"), P("kw/KW30"), P("kw/KW40"), P("kw/KW41"),
    P("lex/LEX13"), P("lex/LEX14"), P("lex/LEX17"), P("lex/LEX18"), P("lex/LEX19"), P("lex/LEX22"), P("lex/LEX28"),
    P("lex/LEX29"), P("lex/LEX30"), P("lex/LEX34"), P("lex/LEX35"), P("lex/LEX36"), P("lex/LEX37"), P("lex/LEX38"),
    P("lex/LEX42"), P("lex/LEX43"), P("lex/LEX45"), P("lex/LEX59"),
    P("pre/PRE03"), P("pre/PRE06"),
    P("pre/MAC06"), P("pre/MAC07"), P("pre/MAC08"), P("pre/MAC13"), P("pre/MAC16"),
    P("pre/MAC20"), P("pre/MAC22"), P("pre/MAC23"), P("pre/MAC26"),
    P("exp/USE01"), P("exp/USE02"), P("exp/USE06"),
    P("traps/TRAP1"), P("traps/TRAP2"), P("traps/TRAP3"),
    P("be/BE36"),
    P("be/BE37"),
    P("be/BE38"),
    P("be/BE39"),
    P("be/BE40"),
    P("be/BE41"),
    P("be/BE42"),
    /* packing by bits (src/be-c/packed.inc): components of some bits of a RECORD PACKED
     * and elements of a BOOLEAN ARRAY PACKED - the six the ND-500 test runs */
    P("dcl/PKR01"), P("dcl/PKR03"), P("be/PKR06"), P("be/PKR07"), P("be/PKA02"), P("be/PKA03"),
    /* ... and the four that came after them. dcl/PKR05 and dcl/PKR08 to PKR11 are in
     * the list since card R8: where a component of a packed record declared "= another"
     * lies is the real compiler's place now, in the front end, so the host program
     * prints what the real ND-500 program prints (BUGS.md A18) */
    P("dcl/PKR05"), P("dcl/PKR08"), P("dcl/PKR09"), P("dcl/PKR10"), P("dcl/PKR11"),
    /* start values with lists inside lists (BUGS.md T5): made in the front end, so the
     * host program has the same data */
    P("dcl/SV01"),
    /* SUCC and PRED, FORCE of a word to an enumeration, FOR IN REVERSE over a list
     * (BUGS.md T2, T3, T4): all three are made in the front end */
    P("be/SU01"),
    /* the value of OUTPUT (BUGS.md T1): the number of characters the host runtime's
     * #UTI4 and #UTBY give back. INPUT is refused on the host (be/IN01, be/IN02 are not
     * here): #INI4 and #INBY are not in the host runtime */
    P("be/SU02"),
    /* one row of an array of BYTES as a text (BUGS.md T15) */
    P("be/BR01"), P("be/BR02"),
    /* FOR over the members of a set; CONVERT of an enumeration (BUGS.md T9) */
    P("be/FS01"), P("be/CV01"),
    /* an array with fewer start values than elements: the rest are 0 (BUGS.md T14) */
    P("dcl/RS04"),
    /* an expression that stores nothing is worked out and dropped (probe NS01, T0309) */
    P("be/NS01"),
    /* pointers: the address of a record component, "++" and "--" on a pointer, FOR with
     * a pointer over an array (BUGS.md T12, T16) */
    P("be/AD01"), P("be/AD02"), P("be/AD03"),
    /* be/PKU08 is in the list since card R2: ours copies the real compiler there (the
     * uncut register is the value of a store into a component of some bits) and prints
     * 13 and 300 as the real program does. */
    P("dcl/PKW03"), P("be/PKU06"), P("be/PKU07"), P("be/PKU08"), P("be/PKU09"),
    /* the host path's own probes: arithmetic at its edges, OUTPUT formats */
    H("HST01"), H("HST02"), H("HST03"), H("HST04"), H("HSF01"), H("HSF02"),
    H("HST05"),
    { NULL, 0, 0 }
};

/* libplanc asks a socket with select (runtime/planc_term.c); on Windows that is in
 * ws2_32, which the program must link too (runtime/CMakeLists.txt does it for the library). */
#ifdef _WIN32
#define SYSLIBS "-lws2_32"
#else
#define SYSLIBS ""
#endif

static int run(const char *fmt, ...)
{
    char    cmd[4096];
    va_list ap;
    int     n;
    va_start(ap, fmt);
    n = vsnprintf(cmd, sizeof cmd, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof cmd)
        return -1;
#ifdef _WIN32
    /* system() runs "cmd /c <text>". When the text starts with a quote and holds more
     * quotes, cmd strips the first and the last one and the line is broken ("The
     * filename, directory name, or volume label syntax is incorrect"). One more pair of
     * quotes round the whole line is the documented cure (cmd /?). */
    {
        char wrapped[4096 + 4];
        n = snprintf(wrapped, sizeof wrapped, "\"%s\"", cmd);
        if (n < 0 || (size_t)n >= sizeof wrapped)
            return -1;
        return system(wrapped);
    }
#else
    return system(cmd);
#endif
}

/* Read a whole file. Returns the bytes with a closing zero (to be freed), sets *len. */
static char *read_file(const char *path, size_t *len)
{
    FILE  *f = fopen(path, "rb");
    char  *buf = NULL;
    size_t cap = 0, n = 0;

    if (f == NULL)
        return NULL;
    for (;;) {
        size_t got;
        if (n + 2 >= cap) {
            size_t want = cap ? cap * 2 : 65536;
            char  *nb   = (char *)realloc(buf, want);
            if (nb == NULL) {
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
            break;
    }
    fclose(f);
    buf[n] = '\0';
    *len   = n;
    return buf;
}

/* Print the first lines of a log file, indented. */
static void show_log(const char *path)
{
    size_t len = 0;
    char  *text = read_file(path, &len), *p;
    int    lines = 0;
    if (text == NULL)
        return;
    for (p = text; *p != '\0' && lines < 6; lines++) {
        size_t n = strcspn(p, "\n");
        printf("      %.*s\n", (int)n, p);
        p += n + (p[n] == '\n');
    }
    free(text);
}

/* Print the first line where two texts differ. */
static void show_difference(const char *got, size_t got_len, const char *want, size_t want_len)
{
    const char *ge = got + got_len, *we = want + want_len;
    int line = 1;
    while (got < ge || want < we) {
        size_t gl = 0, wl = 0;
        while (got + gl < ge && got[gl] != '\n')
            gl++;
        while (want + wl < we && want[wl] != '\n')
            wl++;
        if (gl != wl || memcmp(got, want, gl) != 0) {
            printf("    line %d\n      ours: \"%.*s\"\n      real: \"%.*s\"\n", line,
                   (int)(gl > 300 ? 300 : gl), got, (int)(wl > 300 ? 300 : wl), want);
            return;
        }
        got  += gl + (got + gl < ge);
        want += wl + (want + wl < we);
        line++;
    }
}

/* One program through the four steps. 1 if it printed the right text. */
static int one_program(const program *prog)
{
    const char *dir = prog->host_probe ? E2E_HOST_PROBE_DIR : E2E_PROBE_DIR;
    const char *name = strrchr(prog->path, '/');
    char        src[1024], want_path[1024], work[1024], log[1100], include_opt[1100];
    char        printed[1100];
    char       *want, *got;
    size_t      want_len = 0, got_len = 0, r, w;
    int         ok;

    name = name ? name + 1 : prog->path;
    include_opt[0] = '\0';
    if (prog->own_include) {
        int dir_len = (int)(name - prog->path);
        snprintf(include_opt, sizeof include_opt, "-I \"%s/%.*s\" ", dir,
                 dir_len > 0 ? dir_len - 1 : 0, prog->path);
    }
    snprintf(src, sizeof src, "%s/%s.PLNC", dir, prog->path);
    snprintf(want_path, sizeof want_path, "%s/%s.out", dir, prog->path);
    snprintf(work, sizeof work, "%s/%s", E2E_WORK_DIR, name);

    want = read_file(want_path, &want_len);
    if (want == NULL) {
        printf("FAILED  %s: no %s.out beside the source\n", name, name);
        return 0;
    }
    /* 1. compile to C */
    snprintf(log, sizeof log, "%s.plancc.log", work);
    if (run("\"%s\" --emit c %s\"%s\" -o \"%s.c\" > \"%s\" 2>&1", E2E_PLANCC, include_opt, src,
            work, log) != 0) {
        printf("REFUSED %s: plancc --emit c did not compile it\n", name);
        show_log(log);
        free(want);
        return 0;
    }
    /* 2. compile the C text and link it with the runtime library. The warnings the
     *    repository's own C is held to are errors here too. */
    snprintf(log, sizeof log, "%s.cc.log", work);
    ok = run("\"%s\" %s -std=c99 -Wall -Wextra -Wpedantic -Werror -I\"%s\" \"%s.c\" \"%s\" "
             "-o \"%s.exe\" " SYSLIBS " > \"%s\" 2>&1",
             E2E_CC, E2E_CFLAGS, E2E_RUNTIME_INCLUDE, work, E2E_RUNTIME_LIB, work, log);
    if (ok != 0) {
        printf("FAILED  %s: the C compiler did not take the text plancc wrote (%s.c)\n", name,
               work);
        show_log(log);
        free(want);
        return 0;
    }
    /* 3. run */
    snprintf(log, sizeof log, "%s.stderr.log", work);
    snprintf(printed, sizeof printed, "%s.stdout", work);
    ok = run("\"%s.exe\" > \"%s\" 2> \"%s\"", work, printed, log);
    got = read_file(printed, &got_len);
    if (ok != 0 || got == NULL) {
        printf("FAILED  %s: the program did not run to its end\n", name);
        show_log(log);
        free(got);
        free(want);
        return 0;
    }
    /* 4. compare: carriage returns out, the emulator shell's line end added */
    for (r = 0, w = 0; r < got_len; r++)
        if (got[r] != '\r')
            got[w++] = got[r];
    got[w++] = '\n';
    got_len = w;
    ok = got_len == want_len && memcmp(got, want, want_len) == 0;
    if (ok)
        printf("passed  %s\n", name);
    else {
        printf("FAILED  %s: it prints something else than the real compiler's program\n", name);
        show_difference(got, got_len, want, want_len);
    }
    free(got);
    free(want);
    return ok;
}

int main(void)
{
    int i, passed = 0, failed = 0;
    for (i = 0; programs[i].path != NULL; i++) {
        if (one_program(&programs[i]))
            passed++;
        else
            failed++;
    }
    printf("%d programs: %d passed natively, %d failed or refused\n", passed + failed, passed,
           failed);
    return failed ? 1 : 0;
}
