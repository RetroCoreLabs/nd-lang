/*
 * test_planc_run.c - the test of planc-run (src/planc/run/planc_run.c).
 *
 * 1. planc-run on probes of tests/oracle whose NAME.out holds what the REAL PLANC-500
 *    compiler's program printed on the ND-500: what planc-run prints must be that text,
 *    compared as tests/host/e2e_host.c compares (every carriage return taken out, one line
 *    feed added at the end: the emulator shell's, see the head of e2e_host.c). Standard
 *    input holds "EXIT", as the oracle's harness typed it.
 * 2. A source with an error: status 3, and planc's message reaches the terminal.
 * 3. --on 500 and --on 100 with an emulator that is not there name it and stop with status 5
 *    (on Windows: status 2, Linux only).
 * 4. runcmd's time limit (tests/common/runcmd.h, io.time_limit), which planc-run --on 500 and
 *    the e2e tests use in place of the GNU timeout program: a program that would sleep 30
 *    seconds is killed after 1, and a program that ends at once is not touched (POSIX only).
 *
 * With the argument 500 (ctest planc_run_500): planc-run --on 500 on probes with a real
 * output, run under nd500x with the gate's setup (ND500X, SINTRAN_ROOT, NDLINK_PLANC_LIB, and
 * nd500-as on the PATH or ND500_AS, as for src/ndtools/ndlink/tests/e2e_nd500.c). What it prints must be
 * NAME.out exactly: the gate compares the text cut out of the log with it as it is. Without that
 * setup it prints NOT RUN and exits with 77, which ctest shows as Skipped, as e2e_nd500 does:
 * nothing was tested then.
 *
 * With the argument 100 (ctest planc_run_100): planc-run --on 100 on probes of tests/oracle100
 * with a real output, under SINTRAN on nd100x with the setup of e2e_nd100 (ND100X, ND100_IMAGE,
 * nd100-as on the PATH or ND100_AS, ndtool and bash). What it prints must be NAME.out exactly, as
 * in that gate. It prints how long each run took. Without the setup: NOT RUN, 77.
 *
 * Exit status 0 when every check passed, 1 when one failed, 77 not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifndef _WIN32
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "runcmd.h"

static int failed;
static int checks;

static void check(int ok, const char *what)
{
    checks++;
    if (!ok)
    {
        failed++;
        printf("FAIL %s\n", what);
    }
}

static int code_of(int status)
{
#ifdef _WIN32
    return status;
#else
    return (status != -1 && WIFEXITED(status)) ? WEXITSTATUS(status) : -1;
#endif
}

#ifndef _WIN32
static double seconds_since(const struct timespec *start)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)(now.tv_sec - start->tv_sec) + (double)(now.tv_nsec - start->tv_nsec) / 1e9;
}

static void time_limit(void)
{
    const char *sleeper[3] = {"sleep", "30", NULL};
    const char *quick[2] = {"true", NULL};
    runcmd_io io;
    struct timespec start;
    double took;
    int status;

    memset(&io, 0, sizeof io);
    io.time_limit = 1;
    clock_gettime(CLOCK_MONOTONIC, &start);
    status = runcmd(sleeper, &io);
    took = seconds_since(&start);
    check(status != -1 && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL,
          "time limit: sleep 30 with a limit of 1 second was not killed by SIGKILL");
    check(took >= 0.9 && took < 10.0, "time limit: sleep 30 with a limit of 1 second did not end after about 1 second");

    clock_gettime(CLOCK_MONOTONIC, &start);
    status = runcmd(quick, &io);
    took = seconds_since(&start);
    check(code_of(status) == 0, "time limit: true with a limit of 1 second did not exit 0");
    check(took < 0.9, "time limit: true with a limit of 1 second was held until the limit");
}
#endif

/* The whole file (malloc, *len), or NULL. */
static char *read_all(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;

    if (f == NULL)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    buf = malloc((size_t)n + 2);
    if (buf != NULL && fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf != NULL)
    {
        buf[n] = '\0';
        *len = (size_t)n;
    }
    return buf;
}

/* Runs planc-run with the arguments; its standard output into NAME.stdout and its
 * standard error into NAME.stderr in the work folder. Returns the exit code. */
static int run_tool(const char *name, const char *const *args, char *out_path, char *err_path,
                    size_t cap)
{
    char in_path[1200];
    const char *argv[16];
    runcmd_io io;
    FILE *in;
    int n = 0;

    snprintf(in_path, sizeof in_path, "%s/%s.stdin", PLANC_RUN_WORK, name);
    snprintf(out_path, cap, "%s/%s.stdout", PLANC_RUN_WORK, name);
    snprintf(err_path, cap, "%s/%s.stderr", PLANC_RUN_WORK, name);
    in = fopen(in_path, "wb");
    if (in == NULL)
    {
        return -1;
    }
    fputs("EXIT\n", in);
    fclose(in);
    argv[n++] = PLANC_RUN_EXE;
    while (*args != NULL && n < 15)
    {
        argv[n++] = *args++;
    }
    argv[n] = NULL;
    memset(&io, 0, sizeof io);
    io.in_path = in_path;
    io.out_path = out_path;
    io.err_path = err_path;
    return code_of(runcmd(argv, &io));
}

/* 1. one probe with a real output */
static void probe_output(const char *probe)
{
    char src[1200];
    char want_path[1200];
    char work[1200];
    char out_path[1200];
    char err_path[1200];
    char what[1400];
    const char *args[6];
    char *want;
    char *got;
    size_t want_len = 0;
    size_t got_len = 0;
    size_t i;
    size_t k = 0;
    int code;

    snprintf(src, sizeof src, "%s/%s.PLNC", PLANC_RUN_PROBES, probe);
    snprintf(want_path, sizeof want_path, "%s/%s.out", PLANC_RUN_PROBES, probe);
    snprintf(work, sizeof work, "%s/work", PLANC_RUN_WORK);
    args[0] = "--work";
    args[1] = work;
    args[2] = src;
    args[3] = NULL;
    code = run_tool("probe", args, out_path, err_path, sizeof out_path);
    snprintf(what, sizeof what, "%s: planc-run ended with %d", probe, code);
    check(code == 0, what);
    want = read_all(want_path, &want_len);
    got = read_all(out_path, &got_len);
    snprintf(what, sizeof what, "%s: the real output %s and what planc-run printed can be read",
             probe, want_path);
    check(want != NULL && got != NULL, what);
    if (want != NULL && got != NULL)
    {
        /* the comparison of e2e_host.c: carriage returns out, one line feed at the end */
        for (i = 0; i < got_len; i++)
        {
            if (got[i] != '\r')
            {
                got[k++] = got[i];
            }
        }
        got[k++] = '\n';
        got[k] = '\0';
        snprintf(what, sizeof what, "%s: printed what the real ND-500 program printed", probe);
        check(k == want_len && memcmp(got, want, k) == 0, what);
    }
    free(want);
    free(got);
}

/* 2. an error in the source: status 3 and the message on the terminal */
static void source_with_error(void)
{
    char src[1200];
    char work[1200];
    char out_path[1200];
    char err_path[1200];
    const char *args[4];
    FILE *f;
    char *out;
    char *err;
    size_t n1 = 0;
    size_t n2 = 0;
    int code;

    snprintf(src, sizeof src, "%s/BAD.PLNC", PLANC_RUN_WORK);
    snprintf(work, sizeof work, "%s/work", PLANC_RUN_WORK);
    f = fopen(src, "wb");
    check(f != NULL, "the source with an error can be written");
    if (f == NULL)
    {
        return;
    }
    /* the same error as probe tests/oracle/pre/ASB03: ILLEGAL SYNTAX is enough here */
    fputs("MODULE bad\nINTEGER ARRAY : stack(0:300)\nPROGRAM : main\nINISTACK stack\n"
          "1 =: 2\nENDROUTINE\nENDMODULE\n",
          f);
    fclose(f);
    args[0] = "--work";
    args[1] = work;
    args[2] = src;
    args[3] = NULL;
    code = run_tool("bad", args, out_path, err_path, sizeof out_path);
    check(code == 3, "a source with an error: status 3");
    out = read_all(out_path, &n1);
    err = read_all(err_path, &n2);
    check((out != NULL && strstr(out, "BAD.PLNC") != NULL) ||
              (err != NULL && strstr(err, "BAD.PLNC") != NULL),
          "a source with an error: planc's message names the file");
    free(out);
    free(err);
}

/* planc-run --on 500 on one probe: exactly NAME.out */
static void probe_output_500(const char *probe)
{
    char src[1200];
    char want_path[1200];
    char work[1200];
    char out_path[1200];
    char err_path[1200];
    char what[1400];
    const char *args[8];
    char *want;
    char *got;
    size_t want_len = 0;
    size_t got_len = 0;
    int code;

    snprintf(src, sizeof src, "%s/%s.PLNC", PLANC_RUN_PROBES, probe);
    snprintf(want_path, sizeof want_path, "%s/%s.out", PLANC_RUN_PROBES, probe);
    snprintf(work, sizeof work, "%s/work500", PLANC_RUN_WORK);
    args[0] = "--on";
    args[1] = "500";
    args[2] = "--work";
    args[3] = work;
    args[4] = src;
    args[5] = NULL;
    code = run_tool("probe500", args, out_path, err_path, sizeof out_path);
    snprintf(what, sizeof what, "%s on the ND-500: planc-run ended with %d", probe, code);
    check(code == 0, what);
    want = read_all(want_path, &want_len);
    got = read_all(out_path, &got_len);
    snprintf(what, sizeof what, "%s on the ND-500: printed what the real compiler's program printed",
             probe);
    check(want != NULL && got != NULL && got_len == want_len && memcmp(got, want, got_len) == 0,
          what);
    free(want);
    free(got);
}

/* --on 500 / --on 100 with an emulator that is not there */
static void emulator_missing(const char *on, const char *option, const char *emulator)
{
    char out_path[1200];
    char err_path[1200];
    const char *args[6];
    char *err;
    size_t n = 0;
    int code;

    args[0] = "--on";
    args[1] = on;
    args[2] = option;
    args[3] = "no-such-folder/emulator";
    args[4] = "X.PLNC";
    args[5] = NULL;
    code = run_tool("missing", args, out_path, err_path, sizeof out_path);
    err = read_all(err_path, &n);
#ifdef _WIN32
    (void)emulator;
    check(code == 2, "on Windows: status 2");
    check(err != NULL && strstr(err, "Linux only") != NULL, "on Windows: says Linux only");
#else
    check(code == 5, "without the emulator: status 5");
    check(err != NULL && strstr(err, emulator) != NULL, "without the emulator: names it");
#endif
    free(err);
}

/* planc-run --on 100 on one probe of tests/oracle100: exactly NAME.out; the time it took */
static void probe_output_100(const char *probe)
{
    char src[1200];
    char want_path[1200];
    char work[1200];
    char out_path[1200];
    char err_path[1200];
    char what[1400];
    const char *args[8];
    char *want;
    char *got;
    size_t want_len = 0;
    size_t got_len = 0;
    time_t start = time(NULL);
    int code;

    snprintf(src, sizeof src, "%s/%s.PLNC", PLANC_RUN_PROBES100, probe);
    snprintf(want_path, sizeof want_path, "%s/%s.out", PLANC_RUN_PROBES100, probe);
    snprintf(work, sizeof work, "%s/work100", PLANC_RUN_WORK);
    args[0] = "--on";
    args[1] = "100";
    args[2] = "--work";
    args[3] = work;
    args[4] = src;
    args[5] = NULL;
    code = run_tool("probe100", args, out_path, err_path, sizeof out_path);
    printf("planc_run_100: %s took %ld seconds\n", probe, (long)(time(NULL) - start));
    snprintf(what, sizeof what, "%s on the ND-100: planc-run ended with %d", probe, code);
    check(code == 0, what);
    want = read_all(want_path, &want_len);
    got = read_all(out_path, &got_len);
    snprintf(what, sizeof what, "%s on the ND-100: printed what the real compiler's program printed",
             probe);
    check(want != NULL && got != NULL && got_len == want_len && memcmp(got, want, got_len) == 0,
          what);
    free(want);
    free(got);
}

#ifndef _WIN32
/* planc-run --on 100 on one probe, fresh (one boot) or on the kept machine (--keep-machine);
 * what it printed in *text, the seconds it took as the result, -1 when planc-run failed */
static long run_100(const char *probe, int keep, const char *work, char **text, size_t *len)
{
    char src[1200];
    char out_path[1200];
    char err_path[1200];
    char name[200];
    const char *args[10];
    int n = 0;
    time_t start = time(NULL);
    int code;

    snprintf(src, sizeof src, "%s/%s.PLNC", PLANC_RUN_PROBES100, probe);
    snprintf(name, sizeof name, "keep100-%s-%s", keep ? "kept" : "fresh", probe);
    args[n++] = "--on";
    args[n++] = "100";
    args[n++] = "--work";
    args[n++] = work;
    if (keep)
    {
        args[n++] = "--keep-machine";
    }
    args[n++] = src;
    args[n] = NULL;
    code = run_tool(name, args, out_path, err_path, sizeof out_path);
    *text = read_all(out_path, len);
    return code == 0 ? (long)(time(NULL) - start) : -1;
}

/* ctest planc_run_keep_100 (docs/TODO.md B5): two programs on ONE kept SINTRAN, each output byte
 * for byte what the same program printed on a fresh boot and what the real compiler's program
 * printed (NAME.out); the second program must not boot (it takes less than half the time of
 * its fresh run); then the kept machine is stopped and the user's files and pages on its pack
 * must be what they were before its boot (pack-before.txt against pack-after.txt). */
static void keep_100(void)
{
    static const char *const probes[2] = {"HELLO", "N100A"};
    char work[1200];
    char kept[1300];
    char cmd[3000];
    char what[3000];
    char *fresh[2];
    char *got[2];
    size_t fresh_len[2];
    size_t got_len[2];
    long fresh_s[2];
    long kept_s[2];
    int i;

    snprintf(work, sizeof work, "%s/work100keep", PLANC_RUN_WORK);
    snprintf(kept, sizeof kept, "%s/nd100-machine", work);
    /* a machine left by an earlier, broken run of this test is stopped first */
    snprintf(cmd, sizeof cmd, "ND100_KEEP_MACHINE='%s' bash '%s' --stop-kept; rm -rf '%s'", kept,
             PLANC_RUN_ND100_SCRIPT, kept);
    check(system(cmd) == 0, "keep 100: the old kept machine stopped");
    /* The fresh runs boot SINTRAN, as the kept machine does: the time check below compares one
     * SINTRAN boot against none. Since the shell lane (nd100x's fast console mode, no SINTRAN
     * boot) became the default of planc100-oracle.sh (ORACLE_SHELL=1, 2026-12-11), a fresh run
     * took 1 s and the kept machine's 5 s failed the check (gate run 2026-12-12). */
    check(setenv("ORACLE_SHELL", "0", 1) == 0, "keep 100: the fresh runs set to the SINTRAN lane");
    for (i = 0; i < 2; i++)
    {
        fresh_s[i] = run_100(probes[i], 0, work, &fresh[i], &fresh_len[i]);
        printf("planc_run_keep_100: %s fresh boot took %ld seconds\n", probes[i], fresh_s[i]);
    }
    for (i = 0; i < 2; i++)
    {
        kept_s[i] = run_100(probes[i], 1, work, &got[i], &got_len[i]);
        printf("planc_run_keep_100: %s on the kept machine took %ld seconds%s\n", probes[i], kept_s[i],
               i == 0 ? " (it boots the machine)" : "");
    }
    for (i = 0; i < 2; i++)
    {
        char want_path[1200];
        size_t want_len = 0;
        char *want;
        snprintf(want_path, sizeof want_path, "%s/%s.out", PLANC_RUN_PROBES100, probes[i]);
        want = read_all(want_path, &want_len);
        snprintf(what, sizeof what, "keep 100: %s ran on the fresh boot and on the kept machine", probes[i]);
        check(fresh_s[i] >= 0 && kept_s[i] >= 0, what);
        snprintf(what, sizeof what, "keep 100: %s printed the same bytes on the kept machine as on a fresh boot",
                 probes[i]);
        check(fresh[i] != NULL && got[i] != NULL && fresh_len[i] == got_len[i] &&
                  memcmp(fresh[i], got[i], got_len[i]) == 0,
              what);
        snprintf(what, sizeof what, "keep 100: %s printed what the real compiler's program printed", probes[i]);
        check(want != NULL && got[i] != NULL && want_len == got_len[i] && memcmp(want, got[i], want_len) == 0,
              what);
        free(want);
        free(fresh[i]);
        free(got[i]);
    }
    snprintf(what, sizeof what, "keep 100: the second program did not boot (%ld s on the kept machine, %ld s fresh)",
             kept_s[1], fresh_s[1]);
    check(kept_s[1] >= 0 && fresh_s[1] > 0 && kept_s[1] * 2 < fresh_s[1], what);
    unsetenv("ORACLE_SHELL");
    /* stop it; the PIDs it recorded must be gone, and the user's part of the pack unchanged */
    snprintf(cmd, sizeof cmd,
             "d='%s'; p=$(cat \"$d/pids\" 2>/dev/null); ND100_KEEP_MACHINE=\"$d\" bash '%s' --stop-kept || exit 1;"
             " for x in $p; do kill -0 $x 2>/dev/null && exit 2; done;"
             " u=\"${ND100_USER:-NPC}\";"
             /* the user's line of the user list, and the list of the user's files */
             " b=$(grep -a -E \"\\] +$u +\" \"$d/pack-before.txt\"; sed -n \"/^USER: $u/,\\$p\" \"$d/pack-before.txt\");"
             " a=$(grep -a -E \"\\] +$u +\" \"$d/pack-after.txt\"; sed -n \"/^USER: $u/,\\$p\" \"$d/pack-after.txt\");"
             " [ -n \"$p\" ] && [ -n \"$b\" ] && [ \"$b\" = \"$a\" ] || exit 3",
             kept, PLANC_RUN_ND100_SCRIPT);
    snprintf(what, sizeof what, "keep 100: the kept machine stopped by its PIDs, and the user's files and "
                                "pages on its pack as before its boot (%s)", kept);
    check(system(cmd) == 0, what);
}

/* planc-run --terminal on one machine (ctest planc_run_terminal_500 / _100): the program of
 * tests/run/LIVE1.PLNC prints "NUMBER? " and reads a number. planc-run is started with a pipe as
 * its standard input and one as its standard output; the line "21" is written to it only AFTER
 * "NUMBER? " has come out of it, so the program can only have read it from the terminal while it
 * ran, and its prompt must have been shown before the run ended. What it printed in all must be
 * what the same program printed with --input 21 (the fixed lines, which the gates compare with
 * the real compiler's output). */
static void terminal_run(const char *on, int wait_seconds)
{
    char src[1200];
    char work[1200];
    char out_path[1200];
    char err_path[1200];
    char what[1400];
    const char *args[10];
    const char *argv[10];
    char got[4096];
    size_t got_len = 0;
    char *want;
    size_t want_len = 0;
    int to_child[2];
    int from_child[2];
    int prompt_seen = 0;
    int status = -1;
    time_t start = time(NULL);
    pid_t pid;
    int code;

    snprintf(src, sizeof src, "%s/LIVE1.PLNC", PLANC_RUN_LIVE);
    snprintf(work, sizeof work, "%s/work_terminal_%s", PLANC_RUN_WORK, on);
    /* 1. the fixed lines */
    args[0] = "--on";
    args[1] = on;
    args[2] = "--work";
    args[3] = work;
    args[4] = "--input";
    args[5] = "21";
    args[6] = src;
    args[7] = NULL;
    code = run_tool("terminal_fixed", args, out_path, err_path, sizeof out_path);
    snprintf(what, sizeof what, "LIVE1 on %s with --input 21: planc-run ended with %d", on, code);
    check(code == 0, what);
    want = read_all(out_path, &want_len);
    /* 2. --terminal, the line given while the program runs */
    argv[0] = PLANC_RUN_EXE;
    argv[1] = "--on";
    argv[2] = on;
    argv[3] = "--work";
    argv[4] = work;
    argv[5] = "--terminal";
    argv[6] = src;
    argv[7] = NULL;
    if (pipe(to_child) != 0 || pipe(from_child) != 0)
    {
        check(0, "terminal: pipe");
        free(want);
        return;
    }
    fflush(stdout);
    pid = fork();
    if (pid == 0)
    {
        dup2(to_child[0], 0);
        dup2(from_child[1], 1);
        close(to_child[1]);
        close(from_child[0]);
        execv(argv[0], (char *const *)argv);
        _exit(127);
    }
    close(to_child[0]);
    close(from_child[1]);
    for (;;)
    {
        struct pollfd p;
        ssize_t n;
        p.fd = from_child[0];
        p.events = POLLIN;
        p.revents = 0;
        if (time(NULL) - start > wait_seconds)
        {
            kill(pid, SIGKILL); /* the planc-run this test started, by its PID */
            break;
        }
        if (poll(&p, 1, 200) <= 0)
        {
            continue;
        }
        n = read(from_child[0], got + got_len, sizeof got - 1 - got_len);
        if (n <= 0)
        {
            break;
        }
        got_len += (size_t)n;
        got[got_len] = '\0';
        if (!prompt_seen && strstr(got, "NUMBER? ") != NULL)
        {
            static const char line[] = "21\n";
            prompt_seen = 1;
            if (write(to_child[1], line, sizeof line - 1) < 0)
            {
                check(0, "terminal: write the line");
            }
        }
    }
    close(to_child[1]);
    close(from_child[0]);
    waitpid(pid, &status, 0);
    printf("planc_run_terminal_%s: took %ld seconds\n", on, (long)(time(NULL) - start));
    snprintf(what, sizeof what, "LIVE1 on %s with --terminal: the prompt was shown while the program ran", on);
    check(prompt_seen, what);
    snprintf(what, sizeof what, "LIVE1 on %s with --terminal: planc-run ended with %d", on, code_of(status));
    check(code_of(status) == 0, what);
    snprintf(what, sizeof what, "LIVE1 on %s with --terminal: printed what --input 21 printed", on);
    check(want != NULL && want_len > 0 && got_len == want_len && memcmp(got, want, got_len) == 0, what);
    snprintf(what, sizeof what, "LIVE1 on %s: the program read 21 (it printed 42)", on);
    check(strstr(got, "42") != NULL, what);
    if (want != NULL && (got_len != want_len || memcmp(got, want, got_len) != 0))
    {
        printf("  --input 21 printed [%s]\n  --terminal printed  [%s]\n", want, got);
    }
    free(want);
}
#endif

int main(int argc, char **argv)
{
#ifndef _WIN32
    if (argc > 1 && (strcmp(argv[1], "500terminal") == 0 || strcmp(argv[1], "100terminal") == 0))
    {
        int on500 = argv[1][0] == '5';
        const char *need500[3] = {"ND500X", "SINTRAN_ROOT", "NDLINK_PLANC_LIB"};
        const char *need100[2] = {"ND100X", "ND100_IMAGE"};
        int i;
        for (i = 0; i < (on500 ? 3 : 2); i++)
        {
            const char *name = on500 ? need500[i] : need100[i];
            const char *v = getenv(name);
            if (v == NULL || v[0] == '\0')
            {
                printf("planc_run_terminal: NOT RUN - %s is not set. Nothing was tested.\n", name);
                return 77;
            }
        }
        terminal_run(on500 ? "500" : "100", on500 ? 120 : 600);
        printf("planc_run_terminal_%s: %d checks, %d failed\n", on500 ? "500" : "100", checks, failed);
        return failed != 0 ? 1 : 0;
    }
#endif
    if (argc > 1 && strcmp(argv[1], "500") == 0)
    {
        const char *need[3] = {"ND500X", "SINTRAN_ROOT", "NDLINK_PLANC_LIB"};
        int i;
        for (i = 0; i < 3; i++)
        {
            const char *v = getenv(need[i]);
            if (v == NULL || v[0] == '\0')
            {
                printf("planc_run_500: NOT RUN - %s is not set (the setup of e2e_nd500). Nothing was "
                       "tested.\n",
                       need[i]);
                return 77;
            }
        }
        probe_output_500("be/BE01");
        probe_output_500("be/BE02");
        printf("planc_run_500: %d checks, %d failed\n", checks, failed);
        return failed != 0 ? 1 : 0;
    }
#ifndef _WIN32
    if (argc > 1 && strcmp(argv[1], "100keep") == 0)
    {
        const char *need[2] = {"ND100X", "ND100_IMAGE"};
        int i;
        for (i = 0; i < 2; i++)
        {
            const char *v = getenv(need[i]);
            if (v == NULL || v[0] == '\0')
            {
                printf("planc_run_keep_100: NOT RUN - %s is not set (the setup of e2e_nd100). Nothing was "
                       "tested.\n",
                       need[i]);
                return 77;
            }
        }
        keep_100();
        printf("planc_run_keep_100: %d checks, %d failed\n", checks, failed);
        return failed != 0 ? 1 : 0;
    }
#endif
    if (argc > 1 && strcmp(argv[1], "100") == 0)
    {
        const char *need[2] = {"ND100X", "ND100_IMAGE"};
        int i;
        for (i = 0; i < 2; i++)
        {
            const char *v = getenv(need[i]);
            if (v == NULL || v[0] == '\0')
            {
                printf("planc_run_100: NOT RUN - %s is not set (the setup of e2e_nd100). Nothing was "
                       "tested.\n",
                       need[i]);
                return 77;
            }
        }
        probe_output_100("HELLO");
        probe_output_100("N100A");
        printf("planc_run_100: %d checks, %d failed\n", checks, failed);
        return failed != 0 ? 1 : 0;
    }
    /* probes of the e2e_host list (tests/host/e2e_host.c) with an output of the real one */
    probe_output("be/BE01");
    probe_output("be/BE02");
    probe_output("be/BE03");
    source_with_error();
    emulator_missing("500", "--nd500x", "nd500x");
    emulator_missing("100", "--nd100x", "nd100x");
#ifndef _WIN32
    time_limit();
#endif
    printf("planc_run: %d checks, %d failed\n", checks, failed);
    return failed != 0 ? 1 : 0;
}
