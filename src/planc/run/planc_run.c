/*
 * planc-run - compile one PLANC program and run it, so that what it prints is seen at once.
 *
 *   planc-run [--on host|500|100] [-I DIR]... [--work DIR] [options of the target] FILE.PLNC
 *
 * --on host (the default): the program runs on this machine (x86 / x64, the host back end):
 *   1. planc --emit c   FILE.PLNC          -> WORK/NAME.c
 *   2. the C compiler    WORK/NAME.c + libplanc -> WORK/NAME (NAME.exe on Windows)
 *   3. WORK/NAME is run with this process's terminal: what it prints appears here, and what
 *      it reads comes from here.
 *   The same three steps as the gate tests/host/e2e_host.c, which compares the output of
 *   every probe with what the real PLANC-500 program printed on the ND-500. That gate is the
 *   evidence that the output is the ND-500's; this program adds nothing to it.
 *   With --debug PORT: step 1 with -g (the #line lines and the DATA / LOCALS views a C
 *   debugger shows, src/planc/be-c/emit_c.c), step 2 with -g -O0, and step 3 under gdbserver on
 *   localhost:PORT: the program waits at its first instruction until gdb has connected
 *   ("file WORK/NAME", "target remote localhost:PORT") and continues. gdbserver says
 *   "Listening on port PORT" on stderr when it is ready. The program still uses this
 *   terminal. tests/host/gdb_host.sh checks it with gdb in batch mode.
 *
 * --on 500: the program runs on the ND-500, under the emulator nd500x (POSIX only: the
 *   assembler and the emulator are built for Linux, and the SINTRAN root is linked):
 *   1. planc --target 500  FILE.PLNC               -> WORK/NAME.s
 *   2. nd500-as -L         WORK/NAME.s             -> WORK/NAME.o
 *   3. ndlink              WORK/NAME.o, libraries  -> WORK/NAME.DOM
 *   4. nd500x --monitor in a SINTRAN root of its own (SYSTEM is a link to the real one, the
 *      user folder is new and empty): its shell is given the name of the domain, the lines of
 *      --input, then EXIT, as the oracle harness types them;
 *   5. what the program printed is cut out of the emulator's log (tests/common/nd500log.h) and
 *      printed here.
 *   The same five steps as the gate src/ndtools/ndlink/tests/e2e_nd500.c, which compares the output
 *   of every probe with what the REAL compiler's and linker's program printed.
 *   With --debug PORT: step 1 with -g, step 3 with -m WORK/NAME.map (the source map of the
 *   domain, src/ndtools/ndlink/srcmap.h), and step 4 with --dap PORT --dap-wait: nd500x starts
 *   nothing until a debug client has attached on PORT (attach with mapFile WORK/NAME.map)
 *   and sent configurationDone. The line "planc-run: attach now" comes on stderr when
 *   nd500x is started; the attach arguments are on the line before it.
 *   The program reads the --input lines and then EXIT, as under the oracle harness. With
 *   --terminal (no --input) it reads this terminal instead, while it runs, and what it prints
 *   is shown as it prints it (see "--terminal" below, before run_on_500).
 *
 * --on 100: the program runs on the ND-100, under SINTRAN III on the emulator nd100x (POSIX
 *   only, as for 500):
 *   1. planc --target 100 -g  FILE.PLNC   -> WORK/NAME.100.s (-g: the line entries; the
 *                                            object without them is the same, design.md 7b)
 *   2. nd100-as -u         WORK/NAME.100.s -> WORK/NAME.100.o
 *   3. aout2brf -S -b BASE WORK/NAME.100.o -> WORK/NAME.BRF and the source map of the unit
 *      for the debugger of nd100x at the address the BRF-LINKER loads it at. A program of
 *      several units is given as several source files, the one with the main program first:
 *      steps 1 to 3 are made for each, the linker loads them in that order, and their maps
 *      are joined into WORK/NAME.srcmap (NAME of the first). The first unit is loaded at 0,
 *      every next one at the first free word behind the one before: measured with MA1 + MA2
 *      (docs/measurements/nd100-two-units-2026-11-23.md), "LOAD MA1" then "FREE: P 001004",
 *      and MA2's first word (GV) at 1004. So BASE is the sum of the lengths of the units in
 *      front (the words of their BRF, brf_load_image). After the load, every address is read
 *      again off the linker's load.log (brf_load_base, src/ndtools/brf/loadlog.h); a run where a unit
 *      was loaded elsewhere is refused with status 6, the map would be wrong.
 *   4. tools/oracle/planc100-oracle.sh boots SINTRAN from a copy of the pack image, puts the
 *      object on it, loads it with the REAL BRF-LINKER and the real PLANC-1BANK library, runs
 *      the program and writes what it printed to output.txt; that is printed here.
 *   The same steps as the gate src/planc/be-nd100/tests/e2e_nd100.c, which compares the output of
 *   every probe with what the real PLANC-100 compiler's program printed. The script runs in
 *   nd100x's shell mode by default (ORACLE_SHELL=1: no SINTRAN boot, the monitor calls
 *   answered by ndmonlib) and boots SINTRAN only when it falls back to the SINTRAN lane
 *   (its header says when; --keep-machine, --debug and --terminal always take the SINTRAN
 *   lane). Measured 2026-12-12 on the tutorial's T0101: about 2 to 2.5 s a run on the shell
 *   lane. A run with a SINTRAN boot was measured earlier at 18 to 31 s.
 *   The --input lines are typed at the program after it starts (ORACLE_INPUT of the script,
 *   each line ended with a carriage return). With --terminal (no --input) what is typed at this
 *   terminal goes to SINTRAN while the program runs, and its text is shown as it comes (the
 *   script's ORACLE_LIVE notes, see "--terminal" below).
 *
 * Where the tools come from (an option wins over the environment, the environment over the
 * default; the defaults of the build are compile definitions, src/planc/run/CMakeLists.txt):
 *   --planc PATH      the planc compiler          default: the one this build made
 *   host:
 *   --cc PATH         the C compiler              default: the one CMake found for this build
 *   --runtime DIR     the folder with planc_rt.h  default: src/planc/runtime/ of this source tree
 *   --lib FILE        libplanc                    default: the one this build made
 *   --debug PORT      run under gdbserver on localhost:PORT (see --on host above)
 *   --gdbserver PATH  GDBSERVER                   default: gdbserver on the PATH
 *   host and 500:
 *   --users FILE      PLANC_RUN_USERS             the user file a SINTRAN root gets as
 *                     USERS.JSON (indexes for 143B, page quotas for 221B and CREATE-FILE with
 *                     a page count; ndmonlib stops those calls by name without it, its BUGS.md
 *                     M23). Default: sintran-users.json in the --runtime folder when it is
 *                     there (the VS Code package puts it there, vscode-npl/scripts/package.js),
 *                     else tools/sintran-users.json of this source tree. Host: written into
 *                     the program's root (PLANC_SINTRAN_ROOT, else the current folder) only
 *                     when that root has no USERS.JSON; one that is there is never changed by
 *                     planc-run. 500: the private root gets the --sintran-root's own
 *                     USERS.JSON when it has one, else this file.
 *   500:
 *   --as PATH         ND500_AS                    default: nd500-as on the PATH
 *   --ndlink PATH                                 default: the one this build made
 *   --nd500x PATH     ND500X                      no default
 *   --sintran-root D  SINTRAN_ROOT                no default
 *   --user NAME       SINTRAN_USER                default: GUEST
 *   --planc-lib FILE  NDLINK_PLANC_LIB            no default (the real PLANC-LIB.NRF)
 *   -l FILE           one more library, given to ndlink before PLANC-LIB (MON-CALL-LIB for a
 *                     program with MONITOR_CALL, as the gate gives it); may be repeated
 *   --input LINE      a line the program reads; may be repeated
 *   --terminal        the program reads this terminal while it runs (500 and 100; not with
 *                     --input or --debug; host: the program always reads this terminal)
 *   --timeout SECONDS how long nd500x may run      default: 120, the gate's
 *   --debug PORT      compile with -g, link with -m WORK/NAME.map and start nd500x with
 *                     --dap PORT --dap-wait: nothing runs until a client has attached and
 *                     sent configurationDone (the line "planc-run: attach now" on stderr)
 *   100:
 *   --nd100-as PATH   ND100_AS                    default: nd100-as on the PATH
 *   --nd100x PATH     ND100X                      no default
 *   --image FILE      ND100_IMAGE                 no default (a pack with SINTRAN, BRF-LINKER
 *                                                 and PLANC-1BANK; only read, the script
 *                                                 works on a copy)
 *   --input LINE      as for 500
 *   --debug PORT      nd100x is started with its debugger on PORT (--debugger-no-pause -p
 *                     PORT). SINTRAN boots and the program is loaded as without --debug; then
 *                     the line "planc100-oracle: attach now" comes on stderr, a debug client
 *                     attaches (mapFile WORK/NAME.srcmap, sourceFile FILE.PLNC,
 *                     programFromFirstStop: the program whose breakpoint stops first is the
 *                     one the session follows) and the program starts when the client has
 *                     sent configurationDone. Attaching before that line would let a
 *                     breakpoint stop in SINTRAN's boot (BUGS.md P4). The attach arguments
 *                     are printed on stderr.
 *   --keep-machine    the run uses a SINTRAN that stays up between runs, in WORK/nd100-machine
 *                     (the script's ND100_KEEP_MACHINE): the first run boots it as always, the
 *                     next ones do not boot (about 5 s a run in place of 18 to 41 s, measured
 *                     2026-11-23). After every run the files the run left under the user are
 *                     deleted and the list of the user's files must be what it was after the
 *                     first log in, or the machine is stopped and the next run boots a new
 *                     one. It lives at most ND100_KEEP_LIFE s (3600); stop it earlier with
 *                     ND100_KEEP_MACHINE=WORK/nd100-machine planc100-oracle.sh --stop-kept.
 *                     Not with --debug. The gates and the oracle do not use it.
 *
 * WORK: --work DIR, or the folder planc-run in the temporary folder (TMPDIR, TEMP or TMP;
 * /tmp when none is set). The files there are written again on every run and kept after
 * it, so the C text, the assembly and the emulator's log can be looked at.
 *
 * Exit status: host: the program's own exit status; 500: 0 when the program came to its
 * end. 2 a wrong command line or a target not built; 3 planc did not compile the source (its
 * messages were printed); 4 the next tool did not take what planc wrote (the C compiler or
 * nd500-as, nd100-as, aout2brf: a fault of planc), or ndlink did not link it; 5 a step could
 * not be started or something it needs is missing; 6 the program did not come to its end
 * under the emulator.
 */
#ifndef _WIN32
/* strict C99 hides fork, setenv and symlink, which runcmd.h and this file need */
#define _POSIX_C_SOURCE 200809L
#endif

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

#include "brf.h"
#include "loadlog.h"
#include "nd500log.h"
#include "runcmd.h"
#include "tmproot.h"
#include "../be-nd500/objpath.h"

/* libplanc asks a socket with select (src/planc/runtime/planc_term.c); on Windows that is in ws2_32,
 * which the program must link too (the same as tests/host/e2e_host.c). ndmonlib's mon_password.c,
 * carried in libplanc, calls BCryptGenRandom, which is in bcrypt. */
#ifdef _WIN32
#define SYSLIB "-lws2_32"
#define SYSLIB2 "-lbcrypt" /* a second argument: one argv element each */
#define EXE_SUFFIX ".exe"
#else
#define SYSLIB NULL
#define SYSLIB2 NULL
#define EXE_SUFFIX ""
#endif

#define MAX_INCLUDE 16
#define MAX_UNITS 8 /* source files of one program (--on 100) */
#define MAX_LIBS 8
#define MAX_OBJECTS 64 /* module texts of one source (objpath.h); more are refused */
#define MAX_INPUT 32

/* The name the domain has in the user folder while it runs. SINTRAN names: upper case
 * letters and digits, at most 16 characters. One name is enough: every run has a SINTRAN
 * root of its own. */
#define DOMAIN_NAME "PLANCRUN"

/* --timeout when none is given: the gate's 120 seconds. With --terminal and no --timeout a run on the ND-500 may
 * take an hour (a person types the input); the pointer tells the two apart. */
static const char DEFAULT_TIMEOUT[] = "120";

typedef struct
{
    const char *on;
    const char *include[MAX_INCLUDE];
    int ninclude;
    const char *work;
    const char *planc;
    const char *source; /* the first of sources: the one with the main program */
    const char *sources[MAX_UNITS];
    int nsources;
    /* host */
    const char *cc;
    const char *runtime;
    const char *lib;
    const char *gdbserver; /* --debug PORT on host: the program runs under this gdbserver */
    const char *users;     /* --users FILE: the user file a root gets (host and 500) */
    /* 500 */
    const char *as;
    const char *ndlink;
    const char *nd500x;
    const char *sintran_root;
    const char *user;
    const char *planc_lib;
    const char *libs[MAX_LIBS];
    int nlibs;
    const char *input[MAX_INPUT];
    int ninput;
    const char *timeout;
    /* 100 */
    const char *nd100_as;
    const char *nd100x;
    const char *image;
    const char *debug; /* --debug PORT: nd100x with its debugger on PORT */
    int terminal;      /* --terminal: 500 and 100 read this terminal while the program runs */
    int keep_machine;  /* --keep-machine: 100 runs on the SINTRAN kept up in WORK/nd100-machine */
} run_options;

static void usage(void)
{
    fputs("usage: planc-run [--on host|500|100] [-I DIR]... [--work DIR] [--planc PATH] FILE.PLNC\n"
          "       100 also: FILE.PLNC OTHER.PLNC... (the units of one program, the main one first)\n"
          "  host: [--cc PATH] [--runtime DIR] [--lib FILE] [--debug PORT] [--gdbserver PATH]\n"
          "  500:  [--as PATH] [--ndlink PATH] [--nd500x PATH] [--sintran-root DIR] [--user NAME]\n"
          "        [--planc-lib FILE] [-l FILE]... [--input LINE]... [--timeout SECONDS]\n"
          "        [--debug PORT]\n"
          "  100:  [--nd100-as PATH] [--nd100x PATH] [--image FILE] [--input LINE]...\n"
          "        [--debug PORT] [--keep-machine]\n"
          "  500, 100: [--terminal] the program reads this terminal while it runs (not with --input)\n"
          "  host, 500: [--users FILE] the user file the SINTRAN root gets as USERS.JSON\n"
          "  compiles FILE.PLNC and runs it\n",
          stderr);
}

/* The value of an environment variable, or `fallback` when it is not set or empty. */
static const char *env_or(const char *name, const char *fallback)
{
    const char *v = getenv(name);
    return v != NULL && v[0] != '\0' ? v : fallback;
}

/* Puts `value` into list[*n]. -1 after a message when the list is full. */
static int add_to(const char **list, int *n, int max, const char *value, const char *what)
{
    if (*n >= max)
    {
        fprintf(stderr, "planc-run: more than %d %s\n", max, what);
        return -1;
    }
    list[(*n)++] = value;
    return 0;
}

/* The options into *o. 0 when the command line is right, else -1 after a message. */
static int read_options(int argc, char **argv, run_options *o)
{
    int i;

    memset(o, 0, sizeof *o);
    o->on = "host";
    o->planc = PLANC_RUN_PLANC;
    o->cc = PLANC_RUN_CC;
    o->gdbserver = env_or("GDBSERVER", "gdbserver");
    o->runtime = PLANC_RUN_RUNTIME_INCLUDE;
    o->lib = PLANC_RUN_RUNTIME_LIB;
    o->users = env_or("PLANC_RUN_USERS", NULL);
    o->as = env_or("ND500_AS", "nd500-as");
    o->ndlink = PLANC_RUN_NDLINK;
    o->nd500x = env_or("ND500X", NULL);
    o->sintran_root = env_or("SINTRAN_ROOT", NULL);
    o->user = env_or("SINTRAN_USER", "GUEST");
    o->planc_lib = env_or("NDLINK_PLANC_LIB", NULL);
    o->timeout = DEFAULT_TIMEOUT;
    o->nd100_as = env_or("ND100_AS", "nd100-as");
    o->nd100x = env_or("ND100X", NULL);
    o->image = env_or("ND100_IMAGE", NULL);
    for (i = 1; i < argc; i++)
    {
        static const struct
        {
            const char *name;
            size_t field; /* offset of the const char * member */
        } single[] = {
            {"--on", offsetof(run_options, on)},
            {"--work", offsetof(run_options, work)},
            {"--planc", offsetof(run_options, planc)},
            {"--cc", offsetof(run_options, cc)},
            {"--runtime", offsetof(run_options, runtime)},
            {"--lib", offsetof(run_options, lib)},
            {"--gdbserver", offsetof(run_options, gdbserver)},
            {"--users", offsetof(run_options, users)},
            {"--as", offsetof(run_options, as)},
            {"--ndlink", offsetof(run_options, ndlink)},
            {"--nd500x", offsetof(run_options, nd500x)},
            {"--sintran-root", offsetof(run_options, sintran_root)},
            {"--user", offsetof(run_options, user)},
            {"--planc-lib", offsetof(run_options, planc_lib)},
            {"--timeout", offsetof(run_options, timeout)},
            {"--nd100-as", offsetof(run_options, nd100_as)},
            {"--nd100x", offsetof(run_options, nd100x)},
            {"--image", offsetof(run_options, image)},
            {"--debug", offsetof(run_options, debug)},
        };
        const char *a = argv[i];
        size_t k;
        int done = 0;

        for (k = 0; k < sizeof single / sizeof single[0]; k++)
        {
            if (strcmp(a, single[k].name) == 0)
            {
                if (i + 1 >= argc)
                {
                    fprintf(stderr, "planc-run: %s needs a value\n", a);
                    return -1;
                }
                *(const char **)((char *)o + single[k].field) = argv[++i];
                done = 1;
                break;
            }
        }
        if (done)
        {
            continue;
        }
        if (strcmp(a, "--terminal") == 0)
        {
            o->terminal = 1;
            continue;
        }
        if (strcmp(a, "--keep-machine") == 0)
        {
            o->keep_machine = 1;
            continue;
        }
        if (strcmp(a, "-I") == 0 || strcmp(a, "-l") == 0 || strcmp(a, "--input") == 0)
        {
            int rc;
            if (i + 1 >= argc)
            {
                fprintf(stderr, "planc-run: %s needs a value\n", a);
                return -1;
            }
            i++;
            if (a[1] == 'I')
            {
                rc = add_to(o->include, &o->ninclude, MAX_INCLUDE, argv[i], "-I");
            }
            else if (a[1] == 'l')
            {
                rc = add_to(o->libs, &o->nlibs, MAX_LIBS, argv[i], "-l");
            }
            else
            {
                rc = add_to(o->input, &o->ninput, MAX_INPUT, argv[i], "--input");
            }
            if (rc != 0)
            {
                return -1;
            }
            continue;
        }
        if (a[0] == '-' && a[1] != '\0')
        {
            fprintf(stderr, "planc-run: unknown option %s\n", a);
            usage();
            return -1;
        }
        if (add_to(o->sources, &o->nsources, MAX_UNITS, a, "source files") != 0)
        {
            return -1;
        }
        o->source = o->sources[0];
    }
    if (o->source == NULL)
    {
        usage();
        return -1;
    }
    if (o->terminal && (o->ninput > 0 || o->debug != NULL))
    {
        fprintf(stderr, "planc-run: --terminal is not taken with %s: the program reads either the given lines "
                        "or this terminal\n", o->ninput > 0 ? "--input" : "--debug");
        return -1;
    }
    if (o->nsources > 1 && strcmp(o->on, "100") != 0)
    {
        fprintf(stderr, "planc-run: more than one source file is a program of several units, "
                        "built for --on 100 only (%s and %s)\n",
                o->sources[0], o->sources[1]);
        return -1;
    }
    return 0;
}

/* The name of the source without its folder and without its file type: "T0201" for
 * ".../ch02/T0201.PLNC". Written into out (cap bytes). */
static void base_name(const char *path, char *out, size_t cap)
{
    const char *p = path;
    const char *s;
    size_t n;

    for (s = path; *s != '\0'; s++)
    {
        if (*s == '/' || *s == '\\')
        {
            p = s + 1;
        }
    }
    n = strlen(p);
    s = strrchr(p, '.');
    if (s != NULL && s != p)
    {
        n = (size_t)(s - p);
    }
    if (n >= cap)
    {
        n = cap - 1;
    }
    memcpy(out, p, n);
    out[n] = '\0';
}

/* Makes the folder; one that is there already is fine. 0 when it is there and can be
 * written to. */
static int make_folder(const char *path)
{
    FILE *probe;
    char test[1200];

#ifdef _WIN32
    (void)_mkdir(path);
#else
    (void)mkdir(path, 0777);
#endif
    /* whether it is there and can be written to: a file is made in it and removed */
    snprintf(test, sizeof test, "%s/.planc-run", path);
    probe = fopen(test, "wb");
    if (probe == NULL)
    {
        return -1;
    }
    fclose(probe);
    remove(test);
    return 0;
}

/* The work folder into `work`. 0, or 5 after a message. */
static int work_folder(const run_options *o, char *work, size_t cap)
{
    const char *tmp;

    if (o->work != NULL)
    {
        snprintf(work, cap, "%s", o->work);
    }
    else
    {
        tmp = env_or("TMPDIR", NULL);
        if (tmp == NULL)
        {
            tmp = env_or("TEMP", NULL);
        }
        if (tmp == NULL)
        {
            tmp = env_or("TMP", "/tmp");
        }
        snprintf(work, cap, "%s/planc-run", tmp);
    }
    if (make_folder(work) != 0)
    {
        fprintf(stderr, "planc-run: cannot write in the folder %s\n", work);
        return 5;
    }
    return 0;
}

/* The exit status of a child as a number: runcmd gives the wait status on POSIX and the
 * exit code on Windows (runcmd.h). -1 when the child did not end by itself. */
static int exit_code(int status)
{
#ifdef _WIN32
    return status;
#else
    if (status == -1 || !WIFEXITED(status))
    {
        return -1;
    }
    return WEXITSTATUS(status);
#endif
}

/* Runs one step with this terminal. 0 when it ended with 0; 5 after a message when it could
 * not be started; else `failed`. */
static int step(const char *const *argv, int failed)
{
    int status = runcmd(argv, NULL);
    int code = exit_code(status);

    if (status == -1 || code == 127)
    {
        fprintf(stderr, "planc-run: %s could not be started\n", argv[0]);
        return 5;
    }
    return code == 0 ? 0 : failed;
}

/* planc on the source with the -I folders and the arguments in `extra` (NULL-ended), into
 * `out`. 0, or 3 / 5. planc's messages go to this terminal as they are. */
static int compile_step(const run_options *o, const char *source, const char *const *extra,
                        const char *out)
{
    const char *argv[MAX_INCLUDE * 2 + 16];
    int na = 0;
    int i;

    argv[na++] = o->planc;
    for (i = 0; extra[i] != NULL; i++)
    {
        argv[na++] = extra[i];
    }
    for (i = 0; i < o->ninclude; i++)
    {
        argv[na++] = "-I";
        argv[na++] = o->include[i];
    }
    argv[na++] = source;
    argv[na++] = "-o";
    argv[na++] = out;
    argv[na] = NULL;
    return step(argv, 3);
}

/* 0 when the file can be read. */
static int readable(const char *path)
{
    FILE *f = path != NULL ? fopen(path, "rb") : NULL;
    if (f == NULL)
    {
        return -1;
    }
    fclose(f);
    return 0;
}

/* The user file a root gets (--users): the one given, else sintran-users.json in the
 * --runtime folder (the VS Code package), else tools/sintran-users.json of the source tree
 * this was built from (SINTRAN_USERS_JSON). Into `out`; 0, or 5 after a message. */
static int users_file(const run_options *o, char *out, size_t cap)
{
    if (o->users != NULL)
    {
        snprintf(out, cap, "%s", o->users);
    }
    else
    {
        if (snprintf(out, cap, "%s/sintran-users.json", o->runtime) >= (int)cap || readable(out) != 0)
        {
            snprintf(out, cap, "%s", SINTRAN_USERS_JSON);
        }
    }
    if (readable(out) != 0)
    {
        fprintf(stderr, "planc-run: cannot read the user file %s (--users or PLANC_RUN_USERS)\n", out);
        return 5;
    }
    return 0;
}

/* Host: the program's SINTRAN root (PLANC_SINTRAN_ROOT, else the current folder, as
 * src/planc/runtime/planc_mon_ndmon.c takes it) gets the user file when it has no USERS.JSON. A
 * USERS.JSON that is there is the root's own (ndmonlib writes the used pages into it) and is
 * left alone. 0, or 5 after a message. */
static int host_users(const run_options *o)
{
    const char *root = env_or("PLANC_SINTRAN_ROOT", ".");
    char have[1200];
    char from[1200];
    int rc;

    if (snprintf(have, sizeof have, "%s/USERS.JSON", root) >= (int)sizeof have)
    {
        fprintf(stderr, "planc-run: the path of the SINTRAN root is too long: %s\n", root);
        return 5;
    }
    if (readable(have) == 0)
    {
        return 0;
    }
    rc = users_file(o, from, sizeof from);
    if (rc != 0)
    {
        return rc;
    }
    if (tmproot_users_from(from, root) != 0)
    {
        fprintf(stderr, "planc-run: cannot write %s\n", have);
        return 5;
    }
    fprintf(stderr, "planc-run: %s made from %s (the root had no user file)\n", have, from);
    return 0;
}

static int run_on_host(const run_options *o)
{
    static const char *const emit_c[] = {"--emit", "c", NULL};
    /* --debug: the #line lines and the DATA / LOCALS views of src/planc/be-c (emit_c.c, -g) */
    static const char *const emit_c_g[] = {"--emit", "c", "-g", NULL};
    char listen[64]; /* --debug: the address gdbserver listens on */
    char name[256];
    char work[1024];
    char c_path[1400];
    char exe_path[1400];
    char runtime_include[1100];
    const char *argv[16];
    int na;
    int rc;
    int status;

    base_name(o->source, name, sizeof name);
    rc = work_folder(o, work, sizeof work);
    if (rc != 0)
    {
        return rc;
    }
    snprintf(c_path, sizeof c_path, "%s/%s.c", work, name);
    snprintf(exe_path, sizeof exe_path, "%s/%s%s", work, name, EXE_SUFFIX);

    /* 1. PLANC to C */
    rc = compile_step(o, o->source, o->debug != NULL ? emit_c_g : emit_c, c_path);
    if (rc != 0)
    {
        return rc;
    }

    /* 2. C to a program, with the runtime library */
    snprintf(runtime_include, sizeof runtime_include, "-I%s", o->runtime);
    na = 0;
    argv[na++] = o->cc;
    argv[na++] = "-std=c99";
    if (o->debug != NULL)
    {
        /* the debug information, and no optimisation: every C line keeps its code, so a
         * PLANC line keeps the place a breakpoint stops at */
        argv[na++] = "-g";
        argv[na++] = "-O0";
    }
    argv[na++] = runtime_include;
    argv[na++] = c_path;
    argv[na++] = o->lib;
    argv[na++] = "-o";
    argv[na++] = exe_path;
    if (SYSLIB != NULL)
    {
        argv[na++] = SYSLIB;
    }
    if (SYSLIB2 != NULL)
    {
        argv[na++] = SYSLIB2;
    }
    argv[na] = NULL;
    rc = step(argv, 4);
    if (rc == 4)
    {
        fprintf(stderr, "planc-run: the C compiler did not take %s (a fault of planc)\n", c_path);
    }
    if (rc != 0)
    {
        return rc;
    }

    /* the root's user file (--users) */
    rc = host_users(o);
    if (rc != 0)
    {
        return rc;
    }

    /* 3. run it, with this terminal. --debug: under gdbserver, which starts the program
     * stopped at its first instruction and waits for gdb on PORT ("target remote
     * localhost:PORT" with the program file WORK/NAME); it runs on when gdb continues */
    na = 0;
    if (o->debug != NULL)
    {
        snprintf(listen, sizeof listen, "localhost:%s", o->debug);
        argv[na++] = o->gdbserver;
        argv[na++] = listen;
        fprintf(stderr,
                "planc-run: the program waits for gdb on port %s; in gdb: file %s, then "
                "target remote localhost:%s\n",
                o->debug, exe_path, o->debug);
        /* no "attach now" of our own here: gdbserver writes "Listening on port PORT" on
         * stderr when it does listen, and that line is the one to wait for */
        fflush(stderr);
    }
    argv[na++] = exe_path;
    argv[na] = NULL;
    status = runcmd(argv, NULL);
    if (status == -1 || exit_code(status) == -1)
    {
        fprintf(stderr, "planc-run: %s did not end by itself\n", exe_path);
        return 5;
    }
    return exit_code(status);
}

#ifndef _WIN32
/* Copies a file. 0 on success. */
static int copy_file(const char *from, const char *to)
{
    char block[8192];
    FILE *in = fopen(from, "rb");
    FILE *out;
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

/* The whole file (malloc), or NULL. */
static char *read_all(const char *path)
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
    buf = malloc((size_t)n + 1);
    if (buf != NULL && fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf != NULL)
    {
        buf[n] = '\0';
    }
    return buf;
}

/* The whole file as bytes (malloc) and its length in bytes into *len, or NULL. */
static uint8_t *read_bytes(const char *path, size_t *len)
{
    char *text = read_all(path);
    FILE *f;
    long n;

    if (text == NULL)
    {
        return NULL;
    }
    f = fopen(path, "rb");
    if (f == NULL || fseek(f, 0, SEEK_END) != 0 || (n = ftell(f)) < 0)
    {
        if (f != NULL)
        {
            fclose(f);
        }
        free(text);
        return NULL;
    }
    fclose(f);
    *len = (size_t)n;
    return (uint8_t *)text;
}

/* The SINTRAN root of this run, as the gate makes it (e2e_nd500.c, make_private_root):
 * SYSTEM a link to the real one (vendor programs and libraries, only read), the other
 * folders new and empty, and the domain in the user folder. 0, or 5 after a message. */
static int make_root(const run_options *o, const char *work, const char *dom, char *root,
                     size_t cap)
{
    static const char *const extra[] = {"SCRATCH", "UTILITY", "DOMAIN-USER", "FLOPPY-USER"};
    char from[1100];
    char to[1600];
    size_t i;
    int fits = 1;

    if (tmproot_make(work, "nd500", root, cap) != 0)
    {
        fprintf(stderr, "planc-run: cannot make a SINTRAN root under %s\n", work);
        return 5;
    }
    /* Every path is checked: a path cut short by snprintf would make the link, the folders and the copy land in the wrong place
     * (gcc -O2 warned about these four in the Linux Release build, 2026-11-03). */
    fits &= snprintf(from, sizeof from, "%s/SYSTEM", o->sintran_root) < (int)sizeof from;
    fits &= snprintf(to, sizeof to, "%s/SYSTEM", root) < (int)sizeof to;
    if (!fits)
    {
        fprintf(stderr, "planc-run: the path of the SINTRAN root is too long: %s\n", o->sintran_root);
        return 5;
    }
    if (symlink(from, to) != 0)
    {
        fprintf(stderr, "planc-run: cannot link %s\n", to);
        return 5;
    }
    for (i = 0; i < sizeof extra / sizeof extra[0]; i++)
    {
        if (snprintf(to, sizeof to, "%s/%s", root, extra[i]) >= (int)sizeof to)
        {
            fprintf(stderr, "planc-run: the path of the run folder is too long: %s\n", root);
            return 5;
        }
        (void)mkdir(to, 0777);
    }
    if (snprintf(to, sizeof to, "%s/%s", root, o->user) >= (int)sizeof to)
    {
        fprintf(stderr, "planc-run: the path of the user folder is too long: %s/%s\n", root, o->user);
        return 5;
    }
    if (mkdir(to, 0777) != 0)
    {
        fprintf(stderr, "planc-run: cannot make the user folder %s\n", to);
        return 5;
    }
    if (snprintf(to, sizeof to, "%s/%s/%s.DOM", root, o->user, DOMAIN_NAME) >= (int)sizeof to)
    {
        fprintf(stderr, "planc-run: the path of the domain is too long: %s/%s\n", root, o->user);
        return 5;
    }
    if (copy_file(dom, to) != 0)
    {
        fprintf(stderr, "planc-run: cannot copy the domain to %s\n", to);
        return 5;
    }
    /* the user file: the --sintran-root's own when it has one, else --users */
    if (snprintf(from, sizeof from, "%s/USERS.JSON", o->sintran_root) >= (int)sizeof from)
    {
        fprintf(stderr, "planc-run: the path of the SINTRAN root is too long: %s\n", o->sintran_root);
        return 5;
    }
    if (readable(from) != 0 && users_file(o, from, sizeof from) != 0)
    {
        return 5;
    }
    if (tmproot_users_from(from, root) != 0)
    {
        fprintf(stderr, "planc-run: cannot write the user file into %s\n", root);
        return 5;
    }
    return 0;
}

/* ---- --terminal: the program reads this terminal while it runs ---------------------------------
 *
 * Without --terminal the program reads the --input lines, typed at it by a file (500) or by the
 * script (100), and what it printed is cut out of the emulator's log when the run is over. With
 * --terminal planc-run stays between this terminal and the emulator while the program runs:
 *   - what is typed here goes to the emulator's keyboard as it comes: on the ND-500 to the
 *     standard input of nd500x --monitor, which reads the program's input from it one byte at a
 *     time as the program asks (measured 2026-11-23: the program's prompt was in the log before
 *     the line was given, and the line given three seconds later was read); on the ND-100 to the
 *     keyboard fifo of the script (tools/oracle/planc100-oracle.sh, ORACLE_LIVE), a line feed made
 *     a carriage return, as the script types its lines;
 *   - the emulator's log is read again every 50 ms and the part of it that is the program's text
 *     is printed here at once. That part is cut by the same rules as the batch path (nd500log.h
 *     for 500, the run stage of the script for 100), so the text that comes is the text the batch
 *     path prints; only a last line that is not complete and could still become the line that
 *     ends the program's text is held back until the next look.
 * On the ND-100 SINTRAN echoes what is typed (the echo is part of the program's text in the
 * real compiler's outputs too, tests/oracle100/NIN1.out), so when this terminal is a terminal
 * its own echo and line editing are turned off while the program runs: every key goes to
 * SINTRAN as it is pressed, as on an ND terminal. On the ND-500 nd500x does not echo the
 * program's input (measured), so there the terminal keeps its own echo and line editing. */

static struct termios live_saved_tty;
static int live_tty_changed;

static void live_restore_tty(void)
{
    if (live_tty_changed)
    {
        (void)tcsetattr(0, TCSANOW, &live_saved_tty);
        live_tty_changed = 0;
    }
}

static void live_on_signal(int sig)
{
    live_restore_tty();
    signal(sig, SIG_DFL);
    raise(sig);
}

/* Keys one at a time, no echo here (the ND-100's SINTRAN echoes), when standard input is a
 * terminal. Ctrl-C still stops planc-run (ISIG is kept). */
static void live_keys_one_by_one(void)
{
    struct termios t;

    if (!isatty(0) || tcgetattr(0, &live_saved_tty) != 0)
    {
        return;
    }
    t = live_saved_tty;
    t.c_lflag &= ~(tcflag_t)(ICANON | ECHO);
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    if (tcsetattr(0, TCSANOW, &t) == 0)
    {
        live_tty_changed = 1;
        atexit(live_restore_tty);
        signal(SIGINT, live_on_signal);
        signal(SIGTERM, live_on_signal);
        signal(SIGHUP, live_on_signal);
    }
}

/* The log text as the batch path sees it, written to out (room for n bytes): every ESC [
 * digits-and-semicolons letter taken out, and every CR; with nul_bel also every NUL and BEL (the
 * script's "clean" for the ND-100). An ESC sequence that is not complete at the end stops the copy
 * there: the rest of it is not written yet. Returns the length written. */
static size_t live_clean(const char *in, size_t n, char *out, int nul_bel)
{
    size_t r = 0;
    size_t w = 0;

    while (r < n)
    {
        if (in[r] == 0x1B)
        {
            size_t p = r + 1;
            if (p >= n)
            {
                break;
            }
            if (in[p] == '[')
            {
                p++;
                while (p < n && ((in[p] >= '0' && in[p] <= '9') || in[p] == ';'))
                {
                    p++;
                }
                if (p >= n)
                {
                    break;
                }
                if ((in[p] >= 'A' && in[p] <= 'Z') || (in[p] >= 'a' && in[p] <= 'z'))
                {
                    r = p + 1;
                    continue;
                }
            }
        }
        if (in[r] == '\r' || (nul_bel && (in[r] == '\0' || in[r] == '\a')))
        {
            r++;
            continue;
        }
        out[w++] = in[r++];
    }
    return w;
}

/* The ND-500 program's text in the cleaned log t (n bytes) so far: from *start (the byte after
 * the line "-- PLANCRUN placed") to the value returned; the rules of nd500_program_output. *ended
 * is 1 when the line "-- program exited" is there (the text ends in front of it). A last line that
 * is not complete and is the start of "-- program exited" is held back. Nothing (0, 0) before the
 * "placed" line is complete. */
static size_t live_cut_500(const char *t, size_t n, size_t *start, int *ended)
{
    static const char exited[] = "-- program exited";
    char placed[40];
    size_t plen;
    size_t line = 0;
    int found = 0;

    *ended = 0;
    *start = 0;
    plen = (size_t)snprintf(placed, sizeof placed, "-- %s placed", DOMAIN_NAME);
    while (line < n)
    {
        const char *nl = memchr(t + line, '\n', n - line);
        if (nl == NULL)
        {
            return 0;
        }
        if ((size_t)(nl - (t + line)) >= plen && strncmp(t + line, placed, plen) == 0)
        {
            line = (size_t)(nl - t) + 1;
            found = 1;
            break;
        }
        line = (size_t)(nl - t) + 1;
    }
    if (!found)
    {
        return 0;
    }
    *start = line;
    while (line < n)
    {
        const char *nl = memchr(t + line, '\n', n - line);
        size_t len = nl != NULL ? (size_t)(nl - (t + line)) : n - line;
        size_t cmp = len < sizeof exited - 1 ? len : sizeof exited - 1;
        if (strncmp(t + line, exited, cmp) == 0)
        {
            if (len >= sizeof exited - 1)
            {
                *ended = 1;
                return line;
            }
            if (nl == NULL)
            {
                return line; /* may still become the line "-- program exited" */
            }
        }
        if (nl == NULL)
        {
            return n;
        }
        line = (size_t)(nl - t) + 1;
    }
    return n;
}

/* The ND-100 program's text in the cleaned run part t (n bytes) of the session log: the script's
 * rule (planc100-oracle.sh, output.txt): without the first line (the echo of the command) and
 * without a last line "@" (SINTRAN's prompt after the program). Before the end (final 0) a last
 * line "@" that is not complete is held back; the program's text may go on. From *start to the
 * value returned. */
static size_t live_cut_100(const char *t, size_t n, size_t *start, int final)
{
    const char *nl = memchr(t, '\n', n);
    size_t last = n;

    (void)final;
    if (nl == NULL)
    {
        *start = 0;
        return 0;
    }
    *start = (size_t)(nl - t) + 1;
    while (last > *start && t[last - 1] != '\n')
    {
        last--;
    }
    if (n - last == 1 && t[last] == '@')
    {
        return last;
    }
    return n;
}

/* The bytes of a file from `from` on (to `to`, or to its end when `to` is (size_t)-1), in a new
 * buffer of *n bytes; NULL when it cannot be read. */
static char *live_read(const char *path, size_t from, size_t to, size_t *n)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long size;
    size_t want;

    *n = 0;
    if (f == NULL)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0)
    {
        fclose(f);
        return NULL;
    }
    if (to == (size_t)-1 || to > (size_t)size)
    {
        to = (size_t)size;
    }
    want = to > from ? to - from : 0;
    buf = malloc(want + 1);
    if (buf == NULL || fseek(f, (long)from, SEEK_SET) != 0)
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    *n = fread(buf, 1, want, f);
    buf[*n] = '\0';
    fclose(f);
    return buf;
}

/* The first line of a small file the script writes (ORACLE_LIVE): 0 when it is there. */
static int live_note(const char *dir, const char *name, char *out, size_t cap)
{
    char path[1400];
    FILE *f;
    size_t len;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "rb");
    if (f == NULL)
    {
        return -1;
    }
    if (fgets(out, (int)cap, f) == NULL)
    {
        fclose(f);
        return -1;
    }
    fclose(f);
    len = strlen(out);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r'))
    {
        out[--len] = '\0';
    }
    return 0;
}

typedef struct
{
    int machine;          /* 500 or 100 */
    const char *log_path; /* 500: the log nd500x writes; 100: the script's own output */
    const char *err_path; /* 500: nd500x's standard error */
    const char *live_dir; /* 100: where the script says where the program's text is (ORACLE_LIVE) */
    unsigned time_limit;  /* 500: seconds, then nd500x is stopped; 0 none */
    int ended;            /* out, 500: the line "-- program exited" came */
} live_run;

/* Starts argv with this terminal fed to the emulator and the program's text shown, as described
 * above, and waits for it. Returns the wait status of argv, -1 when it could not be started. */
static int live_go(const char *const argv[], live_run *lr)
{
    int keys = -1;    /* where what is typed goes */
    int pipefd[2] = {-1, -1};
    char pend[8192];  /* typed and not yet written (100: before the program is started) */
    size_t npend = 0;
    int stdin_open = 1;
    int exit_sent = 0;
    size_t printed = 0; /* bytes of the program's text printed here */
    char log100[1400] = "";
    size_t start100 = 0;
    size_t end100 = (size_t)-1;
    int have_start = 0;
    int status = -1;
    int done = 0;
    time_t t0 = time(NULL);
    pid_t pid;

    if (lr->machine == 500 && pipe(pipefd) != 0)
    {
        return -1;
    }
    fflush(stdout);
    fflush(stderr);
    pid = fork();
    if (pid < 0)
    {
        return -1;
    }
    if (pid == 0)
    {
        int out = open(lr->log_path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
        int in = lr->machine == 500 ? pipefd[0] : open("/dev/null", O_RDONLY);
        int err = lr->machine == 500 ? open(lr->err_path, O_WRONLY | O_CREAT | O_TRUNC, 0666) : out;
        if (out < 0 || in < 0 || err < 0 || dup2(in, 0) < 0 || dup2(out, 1) < 0 || dup2(err, 2) < 0)
        {
            _exit(127);
        }
        if (pipefd[1] >= 0)
        {
            close(pipefd[1]);
        }
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    if (lr->machine == 500)
    {
        static const char run_it[] = DOMAIN_NAME "\n";
        close(pipefd[0]);
        keys = pipefd[1];
        /* the shell's first line: the name of the domain (the batch path's first line) */
        if (write(keys, run_it, sizeof run_it - 1) < 0)
        {
            keys = -1;
        }
    }
    else
    {
        live_keys_one_by_one();
    }
    signal(SIGPIPE, SIG_IGN);
    lr->ended = 0;
    while (!done)
    {
        struct pollfd p;
        char *raw;
        char *text;
        size_t nraw;
        size_t ntext;
        size_t from = 0;
        size_t upto;
        int final = 0;

        p.fd = 0;
        p.events = POLLIN;
        p.revents = 0;
        if (poll(&p, stdin_open ? 1 : 0, 50) > 0 && stdin_open)
        {
            char buf[1024];
            ssize_t got = read(0, buf, sizeof buf);
            ssize_t k;
            if (got <= 0)
            {
                stdin_open = 0;
            }
            for (k = 0; k < got && npend < sizeof pend; k++)
            {
                /* the ND-100's script types a carriage return at the end of a line */
                pend[npend++] = (lr->machine == 100 && buf[k] == '\n') ? '\r' : buf[k];
            }
        }
        if (lr->machine == 100 && !have_start)
        {
            char keys_path[1400];
            char start[32];
            if (live_note(lr->live_dir, "start", start, sizeof start) == 0 &&
                live_note(lr->live_dir, "log", log100, sizeof log100) == 0 &&
                live_note(lr->live_dir, "keys", keys_path, sizeof keys_path) == 0)
            {
                start100 = (size_t)strtoul(start, NULL, 10);
                keys = open(keys_path, O_WRONLY);
                have_start = 1;
            }
        }
        if (keys >= 0 && npend > 0 && !exit_sent)
        {
            if (write(keys, pend, npend) < 0)
            {
                close(keys);
                keys = -1;
            }
            npend = 0;
        }
        if (waitpid(pid, &status, WNOHANG) == pid)
        {
            final = 1;
            done = 1;
        }
        if (lr->machine == 500 && !done && lr->time_limit > 0 &&
            (unsigned)(time(NULL) - t0) >= lr->time_limit)
        {
            kill(pid, SIGKILL); /* the emulator this run started, by its PID */
        }
        /* the program's text so far */
        if (lr->machine == 500)
        {
            raw = live_read(lr->log_path, 0, (size_t)-1, &nraw);
        }
        else if (have_start)
        {
            char end[32];
            if (live_note(lr->live_dir, "end", end, sizeof end) == 0)
            {
                end100 = (size_t)strtoul(end, NULL, 10);
                final = 1;
            }
            raw = live_read(log100, start100, end100, &nraw);
        }
        else
        {
            raw = NULL;
        }
        if (raw == NULL)
        {
            continue;
        }
        text = malloc(nraw + 2);
        if (text == NULL)
        {
            free(raw);
            continue;
        }
        ntext = live_clean(raw, nraw, text, lr->machine == 100);
        free(raw);
        if (lr->machine == 500)
        {
            upto = live_cut_500(text, ntext, &from, &lr->ended);
        }
        else
        {
            upto = live_cut_100(text, ntext, &from, final);
            /* the script's awk ends the last line with a line feed */
            if (final && end100 != (size_t)-1 && upto > from && text[upto - 1] != '\n' && upto == ntext)
            {
                text[upto++] = '\n';
            }
        }
        if (upto > from + printed)
        {
            fwrite(text + from + printed, 1, upto - from - printed, stdout);
            fflush(stdout);
            printed = upto - from;
        }
        free(text);
        if (lr->machine == 500 && lr->ended && !exit_sent && keys >= 0)
        {
            /* the program has come to its end: the shell's last line */
            static const char leave[] = "EXIT\n";
            if (write(keys, leave, sizeof leave - 1) < 0)
            {
                /* the emulator has gone: waitpid sees it */
            }
            close(keys);
            keys = -1;
            exit_sent = 1;
        }
    }
    if (keys >= 0)
    {
        close(keys);
    }
    live_restore_tty();
    return status;
}

static int run_on_500(const run_options *o)
{
    static const char *const target_500[] = {"--target", "500", NULL};
    static const char *const target_500_g[] = {"--target", "500", "-g", NULL};
    char map_path[1400]; /* --debug: the source map, ndlink -m */
    char name[256];
    char work[1024];
    char s_path[1400];
    char o_paths[MAX_OBJECTS][1400]; /* one object per module, in the order of the modules */
    char dom_path[1400];
    char in_path[1400];
    char log_path[1400];
    char err_path[1400];
    char root[1400];
    char link_log[1400];
    const char *argv[MAX_LIBS * 2 + MAX_OBJECTS + 16];
    unsigned nobjects;
    unsigned k;
    runcmd_io io;
    unsigned time_limit;
    FILE *in;
    char *log;
    char *got;
    int na;
    int i;
    int rc;

    /* what the run needs from outside, named before anything is done */
    if (o->nd500x == NULL || readable(o->nd500x) != 0)
    {
        fprintf(stderr, "planc-run: --on 500 needs the emulator nd500x: --nd500x or ND500X%s%s\n",
                o->nd500x != NULL ? ", cannot read " : "", o->nd500x != NULL ? o->nd500x : "");
        return 5;
    }
    if (o->sintran_root == NULL)
    {
        fprintf(stderr, "planc-run: --on 500 needs a SINTRAN root: --sintran-root or SINTRAN_ROOT\n");
        return 5;
    }
    if (o->planc_lib == NULL || readable(o->planc_lib) != 0)
    {
        fprintf(stderr, "planc-run: --on 500 needs the real PLANC-LIB.NRF: --planc-lib or "
                        "NDLINK_PLANC_LIB%s%s\n",
                o->planc_lib != NULL ? ", cannot read " : "", o->planc_lib != NULL ? o->planc_lib : "");
        return 5;
    }
    if (!have_program(o->as))
    {
        fprintf(stderr, "planc-run: --on 500 needs the assembler nd500-as: --as or ND500_AS (%s "
                        "is not found)\n",
                o->as);
        return 5;
    }

    base_name(o->source, name, sizeof name);
    rc = work_folder(o, work, sizeof work);
    if (rc != 0)
    {
        return rc;
    }
    snprintf(s_path, sizeof s_path, "%s/%s.s", work, name);
    snprintf(dom_path, sizeof dom_path, "%s/%s.DOM", work, name);
    snprintf(in_path, sizeof in_path, "%s/%s.500.stdin", work, name);
    snprintf(log_path, sizeof log_path, "%s/%s.500.log", work, name);
    snprintf(err_path, sizeof err_path, "%s/%s.500.err", work, name);

    /* 1. PLANC to ND-500 assembly */
    snprintf(map_path, sizeof map_path, "%s/%s.map", work, name);
    rc = compile_step(o, o->source, o->debug != NULL ? target_500_g : target_500, s_path);
    if (rc != 0)
    {
        return rc;
    }
    /* 2. assemble. With -L: without it nd500-as drops every symbol that starts with a capital
     *    L, a global one too (BUGS.md C6; the gate does the same). One text per module, one
     *    object each (src/planc/be-nd500/objpath.h): NAME.s -> NAME.o, NAME.k.s -> NAME.k.o. */
    nobjects = nd500_object_text_count(s_path);
    if (nobjects == 0 || nobjects > MAX_OBJECTS)
    {
        fprintf(stderr, "planc-run: planc wrote %u module texts for %s (1 to %d are taken)\n",
                nobjects, s_path, MAX_OBJECTS);
        return 4;
    }
    for (k = 1; k <= nobjects; k++)
    {
        char piece[1400];
        size_t plen;
        if (nd500_object_text_path(s_path, k, piece, sizeof piece) != 0 ||
            nd500_object_text_path(s_path, k, o_paths[k - 1], sizeof o_paths[k - 1]) != 0)
        {
            fprintf(stderr, "planc-run: the work folder name is too long\n");
            return 5;
        }
        plen = strlen(o_paths[k - 1]);
        o_paths[k - 1][plen - 1] = 'o'; /* the name ends in ".s" (s_path does) */
        na = 0;
        argv[na++] = o->as;
        argv[na++] = "-L";
        argv[na++] = "-o";
        argv[na++] = o_paths[k - 1];
        argv[na++] = piece;
        argv[na] = NULL;
        rc = step(argv, 4);
        if (rc == 4)
        {
            fprintf(stderr, "planc-run: nd500-as did not take %s (a fault of planc)\n", piece);
        }
        if (rc != 0)
        {
            return rc;
        }
    }
    /* 3. link: the libraries of -l first, then PLANC-LIB (the order the real linker was
     *    given them: docs/measurements/backend-2026-10-11.md 1.19) */
    na = 0;
    argv[na++] = o->ndlink;
    if (o->debug != NULL)
    {
        argv[na++] = "-m";
        argv[na++] = map_path;
    }
    argv[na++] = "-o";
    argv[na++] = dom_path;
    for (k = 1; k <= nobjects; k++) /* in the order of the modules: the first definition counts */
    {
        argv[na++] = o_paths[k - 1];
    }
    for (i = 0; i < o->nlibs; i++)
    {
        argv[na++] = "-l";
        argv[na++] = o->libs[i];
    }
    argv[na++] = "-l";
    argv[na++] = o->planc_lib;
    argv[na] = NULL;
    /* ndlink tells on its standard output what it linked ("Program: ...B P01 ..."); that goes
     * to a log, so that this program's standard output is the ND-500 program's text only. The
     * log is shown when the link fails. */
    snprintf(link_log, sizeof link_log, "%s/%s.ndlink.log", work, name);
    rc = exit_code(runcmd_to_log(argv, link_log, NULL));
    if (rc != 0)
    {
        char *text = read_all(link_log);
        if (text != NULL)
        {
            fputs(text, stderr);
        }
        free(text);
        fprintf(stderr, "planc-run: ndlink did not link %s%s\n", o_paths[0],
                rc == 127 || rc == -1 ? " (it could not be started)" : "");
        return rc == 127 || rc == -1 ? 5 : 4;
    }
    /* 4. run: the shell gets the domain's name, the input lines, then EXIT */
    in = fopen(in_path, "wb");
    if (in == NULL)
    {
        fprintf(stderr, "planc-run: cannot write %s\n", in_path);
        return 5;
    }
    fprintf(in, "%s\n", DOMAIN_NAME);
    for (i = 0; i < o->ninput; i++)
    {
        fprintf(in, "%s\n", o->input[i]);
    }
    fprintf(in, "EXIT\n");
    fclose(in);
    rc = make_root(o, work, dom_path, root, sizeof root);
    if (rc != 0)
    {
        (void)tmproot_remove(work, root);
        return rc;
    }
    /* the time limit is kept by runcmd itself (io.time_limit), not by the GNU timeout
     * program, which macOS does not have */
    {
        char *end = NULL;
        unsigned long secs = strtoul(o->timeout, &end, 10);
        if (o->timeout[0] < '0' || o->timeout[0] > '9' || end == NULL || *end != '\0' ||
            secs == 0 || secs > 86400)
        {
            fprintf(stderr, "planc-run: --timeout wants whole seconds from 1 to 86400, not %s\n",
                    o->timeout);
            (void)tmproot_remove(work, root);
            return 2;
        }
        time_limit = (unsigned)secs;
    }
    na = 0;
    argv[na++] = o->nd500x;
    argv[na++] = "--monitor";
    argv[na++] = "--user";
    argv[na++] = o->user;
    argv[na++] = "--sintran-root";
    argv[na++] = root;
    if (o->debug != NULL)
    {
        argv[na++] = "--dap";
        argv[na++] = o->debug;
        argv[na++] = "--dap-wait";
        /* what a debug client sends in its attach request (libdap dap_server_cmds.c reads
         * the fields; nd500x src/debugger/dap_adapter.c dap_load_map loads the map) */
        fprintf(stderr,
                "planc-run: the debugger of nd500x listens on port %s; attach with "
                "{\"mapFile\": \"%s\", \"sourceFile\": \"%s\"}; the program starts after "
                "configurationDone\n",
                o->debug, map_path, o->source);
        fputs("planc-run: attach now\n", stderr);
        fflush(stderr);
    }
    argv[na] = NULL;
    if (o->terminal)
    {
        /* the program reads this terminal and its text is shown as it comes (live_go above);
         * the time limit is the one of --timeout, else an hour: a person types the input */
        live_run lr;
        memset(&lr, 0, sizeof lr);
        lr.machine = 500;
        lr.log_path = log_path;
        lr.err_path = err_path;
        lr.time_limit = o->timeout == DEFAULT_TIMEOUT ? 3600u : time_limit;
        (void)live_go(argv, &lr);
        if (tmproot_remove(work, root) != 0)
        {
            fprintf(stderr, "planc-run: cannot remove the SINTRAN root %s\n", root);
        }
        if (!lr.ended)
        {
            fprintf(stderr, "planc-run: the program did not come to its end under nd500x (the log is %s, "
                            "the emulator's messages %s)\n",
                    log_path, err_path);
            return 6;
        }
        return 0;
    }
    memset(&io, 0, sizeof io);
    io.in_path = in_path;
    io.out_path = log_path;
    io.err_path = err_path;
    io.time_limit = time_limit;
    (void)runcmd(argv, &io);
    if (tmproot_remove(work, root) != 0)
    {
        fprintf(stderr, "planc-run: cannot remove the SINTRAN root %s\n", root);
    }
    /* 5. what the program printed */
    log = read_all(log_path);
    got = log != NULL ? nd500_program_output(log, DOMAIN_NAME) : NULL;
    if (got == NULL)
    {
        fprintf(stderr, "planc-run: the program did not come to its end under nd500x (the log is %s, "
                        "the emulator's messages %s)\n",
                log_path, err_path);
        free(log);
        return 6;
    }
    fputs(got, stdout);
    fflush(stdout);
    free(log);
    return 0;
}

/* Sets an environment variable for the steps started after it. 0 on success. */
static int set_env(const char *name, const char *value)
{
    return setenv(name, value, 1) == 0 ? 0 : -1;
}

/* The SINTRAN name the script gives a unit: upper case, any other sign than a letter, a digit
 * or '-' made '-' (planc100-oracle.sh, "SINTRAN file names"). */
static void sintran_name(const char *name, char *out, size_t cap)
{
    size_t i;

    for (i = 0; name[i] != '\0' && i + 1 < cap; i++)
    {
        char c = name[i];
        if (c >= 'a' && c <= 'z')
        {
            c = (char)(c - 'a' + 'A');
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-'))
        {
            c = '-';
        }
        out[i] = c;
    }
    out[i] = '\0';
}

/* Puts the text of the file `from` at the end of the file `to`. 0, or -1. */
static int append_file(const char *to, const char *from)
{
    char *text = read_all(from);
    FILE *f;
    int rc = -1;

    if (text == NULL)
    {
        return -1;
    }
    f = fopen(to, "ab");
    if (f != NULL)
    {
        size_t n = strlen(text);
        rc = fwrite(text, 1, n, f) == n ? 0 : -1;
        if (fclose(f) != 0)
        {
            rc = -1;
        }
    }
    free(text);
    return rc;
}

/* The number of words the unit of a BRF file takes when it is loaded: the words of its image
 * (brf_load_image). The next unit is loaded behind them (measured, the comment at the top). */
static int unit_length(const char *brf, unsigned *length)
{
    char why[256];
    brf_image img;
    size_t len = 0;
    uint8_t *data = read_bytes(brf, &len);
    int rc;

    memset(&img, 0, sizeof img);
    if (data == NULL)
    {
        return -1;
    }
    rc = brf_load_image(data, len, &img, why, sizeof why);
    if (rc == 0)
    {
        *length = (unsigned)img.nwords;
    }
    else
    {
        fprintf(stderr, "planc-run: %s: %s\n", brf, why);
    }
    brf_free_image(&img);
    free(data);
    return rc;
}

static int run_on_100(const run_options *o)
{
    static const char *const target_100[] = {"--target", "100", "-g", NULL};
    char name[256];
    char work[1024];
    char map_path[1400];
    char load_log[1500];
    char brf_list[MAX_UNITS * 1400 + MAX_UNITS]; /* the BRF files joined with "+" (the script's form) */
    char units[MAX_UNITS][256];                  /* their SINTRAN names, as LOAD gives them */
    unsigned bases[MAX_UNITS];                   /* where each was put in the map */
    unsigned base = 0;
    unsigned length = 0;
    unsigned loaded = 0;
    int u;
    char s_path[1400];
    char o_path[1400];
    char brf_path[1400];
    char out_dir[1400];
    char nd100_work[1400];
    char log_path[1400];
    char output[1500];
    char summary[1500];
    char input[2048];
    char live_dir[1400];
    char notice[16]; /* --debug: the descriptor number of a copy of stderr (ND100_DEBUG_NOTICE_FD) */
    const char *argv[16];
    size_t at = 0;
    char *text;
    int na;
    int i;
    int rc;
    int status;

    if (o->nd100x == NULL || readable(o->nd100x) != 0)
    {
        fprintf(stderr, "planc-run: --on 100 needs the emulator nd100x: --nd100x or ND100X\n");
        return 5;
    }
    if (o->image == NULL || readable(o->image) != 0)
    {
        fprintf(stderr, "planc-run: --on 100 needs a pack image with SINTRAN, BRF-LINKER and "
                        "PLANC-1BANK: --image or ND100_IMAGE\n");
        return 5;
    }
    if (!have_program(o->nd100_as))
    {
        fprintf(stderr, "planc-run: --on 100 needs the assembler nd100-as: --nd100-as or ND100_AS "
                        "(%s is not found)\n",
                o->nd100_as);
        return 5;
    }
    if (!have_program("bash"))
    {
        fprintf(stderr, "planc-run: --on 100 needs bash for %s\n", PLANC_RUN_ND100_SCRIPT);
        return 5;
    }

    base_name(o->source, name, sizeof name);
    rc = work_folder(o, work, sizeof work);
    if (rc != 0)
    {
        return rc;
    }
    snprintf(out_dir, sizeof out_dir, "%s/%s.100", work, name);
    snprintf(nd100_work, sizeof nd100_work, "%s/nd100", work);
    snprintf(log_path, sizeof log_path, "%s/%s.100.log", work, name);
    snprintf(map_path, sizeof map_path, "%s/%s.srcmap", work, name);
    snprintf(load_log, sizeof load_log, "%s/load.log", out_dir);
    brf_list[0] = '\0';
    remove(map_path);

    for (u = 0; u < o->nsources; u++)
    {
        char unit_name[256];
        char unit_map[1400];
        char base_text[16];

        base_name(o->sources[u], unit_name, sizeof unit_name);
        snprintf(s_path, sizeof s_path, "%s/%s.100.s", work, unit_name);
        snprintf(o_path, sizeof o_path, "%s/%s.100.o", work, unit_name);
        /* the script takes the SINTRAN name of the program from the first file's name */
        snprintf(brf_path, sizeof brf_path, "%s/%s.BRF", work, unit_name);
        snprintf(unit_map, sizeof unit_map, "%s/%s.unit.srcmap", work, unit_name);
        sintran_name(unit_name, units[u], sizeof units[u]);
        bases[u] = base;
        snprintf(base_text, sizeof base_text, "%o", base);

        /* 1. PLANC to ND-100 assembly */
        rc = compile_step(o, o->sources[u], target_100, s_path);
        if (rc != 0)
        {
            return rc;
        }
        /* A source of several modules is one text per module (src/planc/be-nd100/emit100.h,
         * ND100_OBJECT_SEPARATOR; BUGS.md B44). Not built here: each unit would need its own
         * load address and source map, and this path makes one unit a source. Refused by
         * name, so that the modules behind the first are never silently left out. */
        if (nd500_object_text_count(s_path) > 1)
        {
            fprintf(stderr,
                    "planc-run: %s holds more than one module; --on 100 takes one module a "
                    "source file (give each module its own file)\n",
                    o->sources[u]);
            return 2;
        }
        /* 2. assemble (-u, as the gate does) */
        na = 0;
        argv[na++] = o->nd100_as;
        argv[na++] = "-u";
        argv[na++] = "-o";
        argv[na++] = o_path;
        argv[na++] = s_path;
        argv[na] = NULL;
        rc = step(argv, 4);
        if (rc == 4)
        {
            fprintf(stderr, "planc-run: nd100-as did not take %s (a fault of planc)\n", s_path);
        }
        if (rc != 0)
        {
            return rc;
        }
        /* 3. the a.out object to BRF, and the unit's map at the address it is loaded at */
        na = 0;
        argv[na++] = PLANC_RUN_AOUT2BRF;
        argv[na++] = o_path;
        argv[na++] = "-o";
        argv[na++] = brf_path;
        argv[na++] = "-S";
        argv[na++] = unit_map;
        argv[na++] = "-b";
        argv[na++] = base_text;
        argv[na] = NULL;
        rc = step(argv, 4);
        if (rc == 4)
        {
            fprintf(stderr, "planc-run: aout2brf did not take %s\n", o_path);
        }
        if (rc != 0)
        {
            return rc;
        }
        if (append_file(map_path, unit_map) != 0 || unit_length(brf_path, &length) != 0)
        {
            fprintf(stderr, "planc-run: cannot read %s or %s, or write %s\n", brf_path, unit_map,
                    map_path);
            return 5;
        }
        base += length;
        if (strlen(brf_list) + strlen(brf_path) + 2 >= sizeof brf_list)
        {
            fprintf(stderr, "planc-run: the paths of the units are too long\n");
            return 5;
        }
        if (u > 0)
        {
            strcat(brf_list, "+");
        }
        strcat(brf_list, brf_path);
    }

    /* 4. the session. The script reads its settings from the environment: the emulator, the
     *    image, a work folder of this run's own (the copy of the pack and the fifo; the
     *    script's default is one folder for everybody), no listings (the gate's choice:
     *    nothing that is printed is changed by it), and the input lines. */
    for (i = 0; i < o->ninput && at + strlen(o->input[i]) + 2 < sizeof input; i++)
    {
        /* the script types ORACLE_INPUT and one carriage return (planc100-oracle.sh, "run"):
         * a carriage return between two lines makes them two lines */
        at += (size_t)snprintf(input + at, sizeof input - at, "%s%s", i > 0 ? "\r" : "",
                               o->input[i]);
    }
    input[at] = '\0';
    /* --debug: where the script writes "attach now" - a copy of the standard error of this
     * process, which the client reads (the script's own output goes to the log). A descriptor
     * the script inherits, not /proc/PID/fd/2: when stderr is a socket (node gives its children
     * sockets) that path cannot be opened (ENXIO, measured). Descriptor 9 or above: dup(2) gave 3,
     * which the script reopens on the emulator's keyboard fifo (exec 3<>"$FIFO"), so the notice
     * went to the emulator (measured). --on 100 runs on Linux only. */
    notice[0] = '\0';
    if (o->debug != NULL)
    {
        int keep = fcntl(2, F_DUPFD, 9);
        if (keep >= 0)
        {
            snprintf(notice, sizeof notice, "%d", keep);
        }
    }
    /* --terminal: the folder where the script writes the notes of ORACLE_LIVE, emptied first */
    snprintf(live_dir, sizeof live_dir, "%s/%s.100.live", work, name);
    if (o->terminal)
    {
        static const char *const notes[] = {"start", "log", "keys", "end"};
        size_t k;
        if (make_folder(live_dir) != 0)
        {
            fprintf(stderr, "planc-run: cannot make %s\n", live_dir);
            return 5;
        }
        for (k = 0; k < sizeof notes / sizeof notes[0]; k++)
        {
            char note[1500];
            snprintf(note, sizeof note, "%s/%s", live_dir, notes[k]);
            remove(note);
        }
        if (set_env("ORACLE_LIVE", live_dir) != 0)
        {
            fprintf(stderr, "planc-run: cannot set ORACLE_LIVE\n");
            return 5;
        }
    }
    if (set_env("ND100X", o->nd100x) != 0 || set_env("ND100_IMAGE", o->image) != 0 ||
        set_env("ND100_WORK", nd100_work) != 0 || set_env("ORACLE_NO_LISTS", "1") != 0 ||
        set_env("ORACLE_INPUT", input) != 0 || make_folder(nd100_work) != 0 ||
        (o->debug != NULL && set_env("ND100_DEBUG_PORT", o->debug) != 0) ||
        (o->debug != NULL && notice[0] != '\0' && set_env("ND100_DEBUG_NOTICE_FD", notice) != 0))
    {
        fprintf(stderr, "planc-run: cannot set up the session (environment or %s)\n", nd100_work);
        return 5;
    }
    if (o->keep_machine)
    {
        char kept[1500];
        if (o->debug != NULL)
        {
            fprintf(stderr, "planc-run: --keep-machine is not taken with --debug: a debug run boots "
                            "a machine of its own\n");
            return 2;
        }
        snprintf(kept, sizeof kept, "%s/nd100-machine", work);
        if (set_env("ND100_KEEP_MACHINE", kept) != 0)
        {
            fprintf(stderr, "planc-run: cannot set ND100_KEEP_MACHINE\n");
            return 5;
        }
    }
    na = 0;
    argv[na++] = "bash";
    argv[na++] = PLANC_RUN_ND100_SCRIPT;
    argv[na++] = brf_list;
    argv[na++] = out_dir;
    argv[na] = NULL;
    fprintf(stderr,
            o->keep_machine ? "planc-run: the kept SINTRAN on nd100x runs it (the first run boots it); "
                              "its log is %s\n"
                            : "planc-run: SINTRAN boots on nd100x (this takes a while); its log is %s\n",
            log_path);
    if (o->debug != NULL)
    {
        /* what a debug client sends in its attach request (nd100x src/debugger/debugger.c,
         * cmd_attach_callback; libdap dap_server_cmds.c reads the fields) */
        fprintf(stderr,
                "planc-run: the debugger of nd100x will listen on port %s; when the line "
                "\"planc100-oracle: attach now\" comes (after the boot and the load), attach with "
                "{\"mapFile\": \"%s\", \"sourceFile\": \"%s\", \"programFromFirstStop\": true}; "
                "the program starts after configurationDone\n",
                o->debug, map_path, o->source);
    }
    if (o->terminal)
    {
        /* the script says in this folder where the program's text is and where its keyboard is
         * (ORACLE_LIVE); planc-run feeds this terminal to it and shows the text (live_go) */
        live_run lr;
        memset(&lr, 0, sizeof lr);
        lr.machine = 100;
        lr.log_path = log_path;
        lr.live_dir = live_dir;
        status = exit_code(live_go(argv, &lr));
    }
    else
    {
        status = exit_code(runcmd_to_log(argv, log_path, NULL));
    }
    /* the map holds every unit at the address worked out above; the linker's own text says
     * where each was loaded (no FREE line in front of the first LOAD: 0) */
    text = read_all(load_log);
    for (u = 0; text != NULL && u < o->nsources; u++)
    {
        if (brf_load_base(text, units[u], &loaded) != 0 || loaded != bases[u])
        {
            fprintf(stderr,
                    "planc-run: %s does not show the unit %s loaded at %06o (%s %06o): the source "
                    "map %s is wrong for this run\n",
                    load_log, units[u], bases[u], "loaded at", loaded, map_path);
            free(text);
            return 6;
        }
    }
    free(text);
    /* 5. what the program printed */
    snprintf(output, sizeof output, "%s/output.txt", out_dir);
    text = read_all(output);
    if (status != 0 || text == NULL)
    {
        snprintf(summary, sizeof summary, "%s/summary.txt", out_dir);
        free(text);
        text = read_all(summary);
        if (text != NULL)
        {
            fputs(text, stderr);
        }
        free(text);
        fprintf(stderr, "planc-run: the program did not run to its end on the ND-100 (status %d; "
                        "the session log is %s)\n",
                status, log_path);
        return status == 2 ? 5 : 6;
    }
    if (!o->terminal)
    {
        fputs(text, stdout); /* with --terminal it was shown while the program ran */
    }
    fflush(stdout);
    free(text);
    return 0;
}
#endif

int main(int argc, char **argv)
{
    run_options o;

    if (read_options(argc, argv, &o) != 0)
    {
        return 2;
    }
    if (strcmp(o.on, "host") == 0)
    {
        return run_on_host(&o);
    }
    if (strcmp(o.on, "500") == 0)
    {
#ifdef _WIN32
        fprintf(stderr, "planc-run: --on 500 runs on Linux only (nd500-as and nd500x); in Windows, "
                        "run planc-run inside WSL\n");
        return 2;
#else
        return run_on_500(&o);
#endif
    }
    if (strcmp(o.on, "100") == 0)
    {
#ifdef _WIN32
        fprintf(stderr, "planc-run: --on 100 runs on Linux only (nd100-as, nd100x and bash); in Windows, "
                        "run planc-run inside WSL\n");
        return 2;
#else
        return run_on_100(&o);
#endif
    }
    fprintf(stderr, "planc-run: --on takes host, 500 or 100, not %s\n", o.on);
    return 2;
}
