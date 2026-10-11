/*
 * e2e_nd500.c - the whole way for the ND-500: PLANC source in, text on the terminal out.
 *
 * For every program in the list below:
 *
 *   1. plancc    PLANC source          -> assembly text      (this repository)
 *   2. nd500-as  assembly text         -> a.out object       (pcc-nd500 tool chain)
 *   3. ndlink    object + PLANC-LIB    -> domain file        (this repository)
 *   4. nd500x    runs the domain                             (ND-500 emulator)
 *   5. what the program printed is compared with NAME.out beside the source, which is
 *      what the same source printed when the REAL PLANC-500 compiler and the REAL ND
 *      Linker built it (tools/oracle/planc500-oracle.sh).
 *
 * The domain is not compared byte for byte with the real one: our compiler's code is not
 * the real compiler's code. What must be the same is what the program does.
 *
 * What the test needs from outside the repository comes from environment variables:
 *
 *   NDLINK_PLANC_LIB   the real PLANC-LIB.NRF
 *   ND500X             the nd500x emulator program
 *   SINTRAN_ROOT       the emulator's SINTRAN root directory
 *   SINTRAN_USER       the user directory under it to work in (GUEST if not set)
 *   ND500_AS           the assembler (nd500-as on the PATH if not set)
 *
 * If one of the first three is not set, or a tool is not there, the program prints
 * "NOT RUN" with the reason and exits with 77, which ctest shows as "Skipped". Nothing
 * was tested then and nothing counts as passed.
 *
 * Exit status: 0 every program printed the right text, 1 at least one did not, 77 not run.
 *
 * The commands are given to the shell with system(); the test runs where the emulator
 * and the assembler are, which is a Unix shell (the oracle harness is a shell script for
 * the same reason).
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOT_RUN 77

/* The name the domain gets in the SINTRAN user directory while it runs. SINTRAN names:
 * upper case, at most 16 characters. */
#define DOMAIN_NAME "NDLE2E"

/* Seconds one emulator run may take before it is stopped. */
#define RUN_TIMEOUT "120"

/*
 * The programs: paths under tests/oracle, without the file type. Every one of them is
 * compiled by plancc today and has a NAME.out from the real tool chain.
 *
 * A program belongs here as soon as plancc compiles it. One that fails stays in the list
 * and keeps the test red until the cause is fixed - that is what the test is for.
 */
static const char *const programs[] = {
    "be/BE01", "be/BE02", "be/BE03", "be/BE04", "be/BE05", "be/BE06", "be/BE07", "be/BE08",
    "be/BE09", "be/BE10", "be/BE11", "be/BE12", "be/BE13", "be/BE14", "be/BE15", "be/BE16",
    "be/BE17", "be/BE18", "be/BE19", "be/BE20", "be/BE21", "be/BE22", "be/BE23", "be/BE24",
    "be/BE26", "be/BE27", "be/BE28",
    "dcl/DCL01", "dcl/DCL02", "dcl/DCL04", "dcl/DCL07", "dcl/DCL10", "dcl/DCL13", "dcl/DCL15",
    "dcl/DCL17", "dcl/DCL18", "dcl/DCL19", "dcl/DCL30",
    "exp/EXP01", "exp/EXP02", "exp/EXP03", "exp/EXP04", "exp/EXP06", "exp/EXP08", "exp/EXP09",
    "exp/EXP10",
    "gen/GEN03", "gen/GEN04", "gen/GEN05", "gen/GEN07", "gen/GEN08", "gen/GEN09", "gen/GEN10",
    "gen/GEN11",
    "gen/GEN12", "gen/GEN13", "gen/GEN14", "gen/GEN15", "gen/GEN16", "gen/GEN17", "gen/GEN18",
    "gen/GEN19", "gen/GEN20", "gen/GEN27", "gen/GEN30", "gen/GEN31", "gen/GEN32", "gen/GEN33",
    "gen/GEN34", "gen/GEN35",
    "kw/KW01", "kw/KW02", "kw/KW21", "kw/KW27", "kw/KW29", "kw/KW30", "kw/KW40", "kw/KW41",
    "lex/LEX13", "lex/LEX14", "lex/LEX17", "lex/LEX18", "lex/LEX19", "lex/LEX22", "lex/LEX28",
    "lex/LEX29", "lex/LEX30", "lex/LEX34", "lex/LEX35", "lex/LEX36", "lex/LEX37", "lex/LEX38",
    "lex/LEX42", "lex/LEX43", "lex/LEX45", "lex/LEX59",
    "pre/PRE03", "pre/PRE06",
    "traps/TRAP1", "traps/TRAP2", "traps/TRAP3",
    NULL
};

static const char *planc_lib, *nd500x, *sintran_root, *sintran_user, *assembler;

/* Run a command line built like printf. Returns what system() returned. */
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
    return system(cmd);
}

/* Read a whole file as text. Returns the bytes with a closing zero (to be freed) and
 * sets *len, or NULL. */
static char *read_file(const char *path, size_t *len)
{
    FILE  *f = fopen(path, "rb");
    char  *buf = NULL;
    size_t cap = 0, n = 0;

    if (f == NULL)
        return NULL;
    for (;;) {
        size_t got;
        if (n + 1 >= cap) {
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
        got = fread(buf + n, 1, cap - n - 1, f);
        n += got;
        if (got == 0)
            break;
    }
    fclose(f);
    buf[n] = '\0';
    *len   = n;
    return buf;
}

/* Copy a file byte for byte. Returns 0, or -1. */
static int copy_file(const char *from, const char *to)
{
    FILE         *in = fopen(from, "rb");
    FILE         *out;
    static char   block[65536];
    size_t        got;
    int           ok = 1;

    if (in == NULL)
        return -1;
    out = fopen(to, "wb");
    if (out == NULL) {
        fclose(in);
        return -1;
    }
    while ((got = fread(block, 1, sizeof block, in)) > 0) {
        if (fwrite(block, 1, got, out) != got) {
            ok = 0;
            break;
        }
    }
    fclose(in);
    if (fclose(out) != 0)
        ok = 0;
    return ok ? 0 : -1;
}

/*
 * Cut what the program printed out of the emulator's log, the way the oracle harness
 * does (tools/oracle/planc500-oracle.sh, steps "run_shell" and 4):
 *
 *   - escape sequences ESC [ digits-and-semicolons letter are taken out, and every CR;
 *   - the program's text is the lines after the one that starts "-- NAME placed" and
 *     before the one that starts "-- program exited".
 *
 * Works in place. Returns the text, or NULL if the program did not come to its end
 * (no "-- program exited" line).
 */
static char *program_output(char *log)
{
    static const char placed[] = "-- " DOMAIN_NAME " placed";
    static const char exited[] = "-- program exited";
    char  *r = log, *w = log;
    char  *line, *out_start = NULL, *out_end = NULL;

    while (*r != '\0') {
        if (r[0] == 0x1B && r[1] == '[') {
            char *p = r + 2;
            while ((*p >= '0' && *p <= '9') || *p == ';')
                p++;
            if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) {
                r = p + 1;
                continue;
            }
        }
        if (*r == '\r') {
            r++;
            continue;
        }
        *w++ = *r++;
    }
    *w = '\0';

    for (line = log; *line != '\0';) {
        char *next = strchr(line, '\n');
        next = next ? next + 1 : line + strlen(line);
        if (out_start == NULL) {
            if (strncmp(line, placed, sizeof placed - 1) == 0)
                out_start = next;
        } else if (strncmp(line, exited, sizeof exited - 1) == 0) {
            out_end = line;
            break;
        }
        line = next;
    }
    if (out_start == NULL || out_end == NULL)
        return NULL;
    *out_end = '\0';
    return out_start;
}

/* Print the first line where two texts differ. */
static void show_difference(const char *got, const char *want)
{
    int line = 1;
    while (*got != '\0' || *want != '\0') {
        size_t gl = strcspn(got, "\n"), wl = strcspn(want, "\n");
        if (gl != wl || strncmp(got, want, gl) != 0) {
            printf("    line %d\n      ours: \"%.*s\"\n      real: \"%.*s\"\n", line,
                   (int)gl, got, (int)wl, want);
            return;
        }
        got  += gl + (got[gl] == '\n');
        want += wl + (want[wl] == '\n');
        line++;
    }
}

/* Print the first lines of a log file, indented. */
static void show_log(const char *path)
{
    size_t len = 0;
    char  *text = read_file(path, &len);
    char  *p;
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

/* One program through all five steps. Returns 1 if it printed the right text. */
static int one_program(const char *program)
{
    const char *name = strrchr(program, '/');
    char        src[1024], want_path[1024], work[1024], log[1100], dom_in_sintran[1024];
    char       *want, *run_log, *got;
    size_t      want_len = 0, log_len = 0;
    int         ok;

    name = name ? name + 1 : program;
    snprintf(src, sizeof src, "%s/%s.PLNC", E2E_PROBE_DIR, program);
    snprintf(want_path, sizeof want_path, "%s/%s.out", E2E_PROBE_DIR, program);
    snprintf(work, sizeof work, "%s/%s", E2E_WORK_DIR, name);
    snprintf(dom_in_sintran, sizeof dom_in_sintran, "%s/%s/%s.DOM", sintran_root,
             sintran_user, DOMAIN_NAME);

    want = read_file(want_path, &want_len);
    if (want == NULL) {
        printf("FAILED  %s: no %s.out beside the source\n", name, name);
        return 0;
    }

    /* 1. compile */
    snprintf(log, sizeof log, "%s.plancc.log", work);
    if (run("\"%s\" \"%s\" -o \"%s.s\" > \"%s\" 2>&1", E2E_PLANCC, src, work, log) != 0) {
        printf("FAILED  %s: plancc did not compile it\n", name);
        show_log(log);
        free(want);
        return 0;
    }
    /* 2. assemble */
    snprintf(log, sizeof log, "%s.as.log", work);
    if (run("\"%s\" -o \"%s.o\" \"%s.s\" > \"%s\" 2>&1", assembler, work, work, log) != 0) {
        printf("FAILED  %s: nd500-as failed on the text plancc wrote (%s.s)\n", name, work);
        show_log(log);
        free(want);
        return 0;
    }
    /* 3. link */
    snprintf(log, sizeof log, "%s.ndlink.log", work);
    if (run("\"%s\" -o \"%s.DOM\" \"%s.o\" -l \"%s\" > \"%s\" 2>&1", E2E_NDLINK, work, work,
            planc_lib, log) != 0) {
        printf("FAILED  %s: ndlink did not link it\n", name);
        show_log(log);
        free(want);
        return 0;
    }
    /* 4. run: the domain goes into the SINTRAN user directory, the emulator's shell gets
     *    its name and then EXIT, as in the oracle harness. */
    if (copy_file(strcat(strcpy(log, work), ".DOM"), dom_in_sintran) != 0) {
        printf("FAILED  %s: cannot copy the domain to %s\n", name, dom_in_sintran);
        free(want);
        return 0;
    }
    snprintf(log, sizeof log, "%s.run.log", work);
    run("timeout " RUN_TIMEOUT " \"%s\" --monitor --user \"%s\" --sintran-root \"%s\" "
        "< \"%s/stdin.txt\" > \"%s\" 2>&1",
        nd500x, sintran_user, sintran_root, E2E_WORK_DIR, log);
    remove(dom_in_sintran);
    run_log = read_file(log, &log_len);
    got     = run_log ? program_output(run_log) : NULL;
    if (got == NULL) {
        printf("FAILED  %s: the program did not run to its end under nd500x (%s)\n", name,
               log);
        free(run_log);
        free(want);
        return 0;
    }
    /* 5. compare */
    ok = strlen(got) == want_len && memcmp(got, want, want_len) == 0;
    if (ok) {
        printf("passed  %s\n", name);
    } else {
        printf("FAILED  %s: it prints something else than the real compiler's program\n",
               name);
        show_difference(got, want);
    }
    free(run_log);
    free(want);
    return ok;
}

/* 1 if the file can be opened for reading. */
static int readable(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return 0;
    fclose(f);
    return 1;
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

int main(void)
{
    char  path[1024];
    FILE *f;
    int   i, passed = 0, failed = 0;

    planc_lib    = getenv("NDLINK_PLANC_LIB");
    nd500x       = getenv("ND500X");
    sintran_root = getenv("SINTRAN_ROOT");
    sintran_user = getenv("SINTRAN_USER");
    assembler    = getenv("ND500_AS");
    if (sintran_user == NULL || sintran_user[0] == '\0')
        sintran_user = "GUEST";
    if (assembler == NULL || assembler[0] == '\0')
        assembler = "nd500-as";

    if (planc_lib == NULL || planc_lib[0] == '\0')
        return not_run("NDLINK_PLANC_LIB is not set.");
    if (nd500x == NULL || nd500x[0] == '\0')
        return not_run("ND500X is not set.");
    if (sintran_root == NULL || sintran_root[0] == '\0')
        return not_run("SINTRAN_ROOT is not set.");
    if (!readable(planc_lib))
        return not_run("the file NDLINK_PLANC_LIB names cannot be read.");
    if (!readable(nd500x))
        return not_run("the file ND500X names cannot be read.");
    if (run("command -v \"%s\" > /dev/null 2>&1", assembler) != 0)
        return not_run("the nd500-as assembler was not found.");
    if (run("command -v timeout > /dev/null 2>&1") != 0)
        return not_run("the 'timeout' command was not found.");

    /* The SINTRAN user directory must be there and writable: try it with the name the
     * domain will have. */
    snprintf(path, sizeof path, "%s/%s/%s.DOM", sintran_root, sintran_user, DOMAIN_NAME);
    f = fopen(path, "wb");
    if (f == NULL)
        return not_run("cannot write into the SINTRAN user directory.");
    fclose(f);
    remove(path);

    /* What is typed to the emulator's shell: the name of the domain, then EXIT. */
    snprintf(path, sizeof path, "%s/stdin.txt", E2E_WORK_DIR);
    f = fopen(path, "wb");
    if (f == NULL) {
        printf("FAILED  cannot write into the work directory %s\n", E2E_WORK_DIR);
        return 1;
    }
    fputs(DOMAIN_NAME "\nEXIT\n", f);
    fclose(f);

    for (i = 0; programs[i] != NULL; i++) {
        if (one_program(programs[i]))
            passed++;
        else
            failed++;
    }
    printf("%d programs: %d passed, %d failed\n", passed + failed, passed, failed);
    return failed == 0 ? 0 : 1;
}
