/*
 * planc.c - the planc program: the one program of the PLANC language.
 *
 *     planc [-I DIR]... [--target 100|500] [--emit c|nd500] [--no-main] [--max-illegal-characters N]
 *           [-g] [--counts] [--order-shadow] SOURCE.PLNC -o OUT.s   the compiler (this file)
 *     --emit nd500 is the default (assembly text for the --target machine); --no-main counts
 *     only with --emit c; --order-shadow is internal (plan K3: the real order check beside
 *     the parser).
 *     planc --lsp                                 the editor mode: the language server
 *                                                 on standard input and output
 *                                                 (planc_lsp_serve, src/planc/lsp/serve.c)
 *     planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...
 *                                                 the linter (planc_lint_run,
 *                                                 src/planc/lint/planc_lint.c)
 *     planc --grammar                             the words of the language as JSON
 *                                                 (planc_grammar_json, src/planc/fe/grammar.c);
 *                                                 the editor's colouring grammar is
 *                                                 generated from it
 *
 * --lsp, --lint and --grammar must be the first argument; what follows --lint is the
 * linter's.
 *
 * The compiler:
 *
 * Reads one PLANC source, runs the front end on it, turns the result into the
 * intermediate form and that into ND-500 assembly text for nd500-as.
 *
 *     -I DIR          a directory in which $INCLUDE looks for its file; may be given
 *                     several times, the directories are tried in the order given. DIR
 *                     is a plain directory of include files or a SINTRAN root with one
 *                     directory per user. The SINTRAN name after $INCLUDE becomes
 *                         (TCP-IP)SLIB:IMPT   ->  DIR/TCP-IP/SLIB.IMPT, then DIR/SLIB.IMPT
 *                         XMP-B02:DEFS        ->  DIR/XMP-B02.DEFS, then
 *                                                 DIR/SYSTEM/XMP-B02.DEFS
 *                         SCREEN              ->  ... SCREEN.SYMB (the default type is
 *                                                 SYMB, RM 10695)
 *                     with the letters in upper case, as SINTRAN has them (the rule is
 *                     planc_include_find in src/planc/fe/planc.h).
 *     -g              source line entries in the ND-100 and ND-500 text and in the C text.
 *                     C (--emit c): `#line N "SOURCE"` in front of every C line of the
 *                     code of source line N, and after each routine body a #line back to
 *                     the C file itself (src/planc/be-c/emit_c.h, c_emit_lines).
 *                     ND-500: `.stabd 0104,0,N` (N in octal) in front of the code of each
 *                     source line, the form nd500-cc -g -S writes. ND-100: in front of
 *                     every statement a `.stabn 68` entry and the `.stabs` / `.file` of the
 *                     source file, the forms ccom -g writes (nd100-as makes line records of
 *                     them, nd100-ld -m a source map for the debugger of nd100x). Without -g
 *                     the text is the same as ever.
 *     --target N      the machine the code is made for: 100 or 500. Without it: 500.
 *                     It is also what $TARGET-MACHINE gives in the source (RM 11180).
 *                     500: ND-500 assembly text for nd500-as.
 *                     100: data is laid out with the sizes of the ND-100 (src/planc/fe/layout.inc)
 *                     and the text is ND-100 assembly for nd100-as (src/planc/be-nd100); it goes
 *                     on through nd100-as and aout2brf to the BRF-LINKER
 *                     (docs/be-nd100/design.md). "--emit c" with it is refused: the host
 *                     back end has the ND-500 sizes.
 *     --max-illegal-characters N
 *                     0: every message is printed. Any other N (and without the option):
 *                     nothing more is printed from where PLANC-500 G leaves the compile -
 *                     in a routine body after the fourth ILLEGAL CHARACTER in a row
 *                     (planc_options.max_chained_illegal_characters in planc.h;
 *                     docs/measurements/recovery-2026-10-15.md). N is no count: the name
 *                     of the option is older than the reading of the real compiler.
 *     --counts        after the compile, one line on standard output (the compiler writes
 *                     nothing else there):
 *                         planc-counts errors=E warnings=W
 *                     W is the number of warning diagnostics, E the number of error
 *                     diagnostics; when the compile fails without an error diagnostic
 *                     (a back end refuses the unit, the source cannot be read, the
 *                     output file cannot be written) E is 1. So E is 0 exactly when the exit status is 0. Not
 *                     printed after a usage mistake. For build scripts: they decide on
 *                     these numbers, never on the text of the messages
 *                     (docs/how-it-builds.md, "Error and warning counts").
 *
 * Every diagnostic of the front end goes to stderr as
 *
 *     <file>:<line>: <text>
 *
 * Exit status: 0 if the assembly text was written; 1 if the source could not be compiled
 * (an error in it, or a part of the language that is not compiled yet - the diagnostic
 * says which) or a file could not be read or written. No output file is left behind
 * in that case.
 */
#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emit.h"
#include "emit100.h"
#include "emit_c.h"
#include "lint.h"
#include "lsp.h"
#include "planc.h"
#include "planc_lower.h"

/* What PLANC-500 G does: it leaves the compile, and prints nothing more, when an error
 * chain after malformed tokens goes past the module's error catcher - in a routine body
 * the fourth ILLEGAL CHARACTER in a row (probes LEX48, LEX65, LEX66; at module level never,
 * LEX71; docs/measurements/recovery-2026-10-15.md). It looks like a fault of the real
 * compiler, not a rule of the language. DECIDED by the owner 2026-10-12: the COMPILER gives
 * up the same way by default; the linter and the language server leave the option 0 and
 * keep reporting. So this belongs to the driver alone - do not move it into the front
 * end's default. Any value but 0 has the same effect (planc.h). The real compiler also
 * prints ILLEGAL MODULE TERMINATION after going quiet; ours does not. */
#define PLANCC_DEFAULT_MAX_ILLEGAL_CHARACTERS 4

/* Read a whole file. Returns the bytes (to be freed) and sets *len, or NULL. */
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
        if (n == cap)
        {
            size_t want = cap ? cap * 2 : 16384;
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
        got = fread(buf + n, 1, cap - n, f);
        n += got;
        if (got == 0)
        {
            break;
        }
    }
    if (ferror(f))
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *len = n;
    return buf;
}

#define MAX_INCLUDE_DIRS 32

/* The directories given with -I, in the order given. */
typedef struct
{
    const char *dir[MAX_INCLUDE_DIRS];
    int n;
} include_dirs;

/* The $INCLUDE look-up of the compiler: planc_include_find (src/planc/fe/planc.h) over the
 * directories given with -I. The mapping from a SINTRAN name to a host file and the order
 * of the places is written there, once, for the compiler, the linter, the language server
 * and the tests (BUGS.md A12, closed 2026-10-12; until then this file had its own copy,
 * which dropped "(user)" and cut a name that was too long).
 * The front end asks for the names file of MONITOR_CALL through this same function,
 * under the name (SYSTEM)MON-CALL-NAMES:DATA - so with -I DIR that is
 * DIR/SYSTEM/MON-CALL-NAMES.DATA or DIR/MON-CALL-NAMES.DATA
 * (docs/measurements/backend-2026-10-11.md 1.19). Without it a MONITOR_CALL by name gives
 * the real compiler's message THE MON-CALL-NAMES FILE WAS NOT FOUND.
 * A file that is not found comes back as NULL - what the front end then says is its
 * business (the real compiler stops the compile, probe PRE05). */
static char *read_for_include(void *ctx, const char *path, size_t *len)
{
    (void)ctx;
    return read_file(path, len);
}

static planc_source *find_include(void *user, const char *name)
{
    const include_dirs *dirs = user;
    return planc_include_find(name, (const char *const *)dirs->dir, (size_t)dirs->n,
                              read_for_include, NULL, NULL, 0);
}

static void usage(void)
{
    fputs("usage: planc [-I DIR]... [--target 100|500] [--emit c|nd500] [--no-main]\n"
          "             [--max-illegal-characters N] [-g] [--counts] [--order-shadow]\n"
          "             SOURCE.PLNC -o OUT\n"
          "       planc --lsp\n"
          "       planc --grammar\n"
          "       planc --lint [-I DIR]... [--target 100|500] [--format text|json] FILE...\n"
          "  --emit c       C text for the host; --emit nd500 (the default): assembly text\n"
          "                 for the --target machine\n"
          "  --no-main      with --emit c: the unit's PROGRAM gets no main()\n"
          "  --order-shadow internal: the real order check runs beside the parser\n",
          stderr);
}

/* planc --lint ...: the linter. argv[0] is "--lint", the rest are its arguments. */
static int run_lint(int argc, char **argv)
{
    sbuf out;
    sbuf err;
    int status;

    sbuf_init(&out);
    sbuf_init(&err);
    status = planc_lint_run(argc, argv, &out, &err);
    fwrite(out.data, 1, out.len, stdout);
    fwrite(err.data, 1, err.len, stderr);
    if (fflush(stdout) != 0 && status == 0)
    {
        status = 2; /* the output could not be written */
    }
    sbuf_free(&out);
    sbuf_free(&err);
    return status;
}

/* The command line of the compiler proper, as parse_args leaves it. */
typedef struct
{
    const char *in_path;
    const char *out_path;
    int emit_c;
    int debug;  /* -g */
    int counts; /* --counts */
    include_dirs dirs;
    planc_options opt;
} cli_args;

/* planc --grammar: the words of the language as JSON on standard output. */
static int run_grammar(int argc)
{
    char *json;
    if (argc != 2)
    {
        usage();
        return 1;
    }
    json = planc_grammar_json();
    if (json == NULL)
    {
        fputs("planc: out of memory\n", stderr);
        return 1;
    }
    fputs(json, stdout);
    free(json);
    return fflush(stdout) == 0 ? 0 : 1;
}

/* Reads the options of the compiler into *c. Returns 0, or 1 after printing the usage. */
static int parse_args(int argc, char **argv, cli_args *c)
{
    int a;

    memset(c, 0, sizeof *c);
    /* the compiler gives up the way PLANC-500 G does: silence after the fourth ILLEGAL
     * CHARACTER in a row (decided 2026-10-12; planc.h) */
    c->opt.max_chained_illegal_characters = PLANCC_DEFAULT_MAX_ILLEGAL_CHARACTERS;

    for (a = 1; a < argc; a++)
    {
        if (strcmp(argv[a], "-o") == 0)
        {
            if (++a >= argc)
            {
                usage();
                return 1;
            }
            c->out_path = argv[a];
        }
        else if (strcmp(argv[a], "-I") == 0)
        {
            if (++a >= argc || c->dirs.n == MAX_INCLUDE_DIRS)
            {
                usage();
                return 1;
            }
            c->dirs.dir[c->dirs.n++] = argv[a];
        }
        else if (strcmp(argv[a], "--target") == 0)
        {
            if (++a >= argc || (strcmp(argv[a], "100") != 0 && strcmp(argv[a], "500") != 0))
            {
                usage();
                return 1;
            }
            /* the value is "100" or "500": checked in the test above */
            c->opt.target_machine = (strcmp(argv[a], "100") == 0) ? 100 : 500;
            /* Two options on purpose: target_machine is what $TARGET-MACHINE gives in
             * the source, data_layout picks the sizes and offsets (src/planc/fe/layout.inc).
             * The driver always sets both to the same machine; nothing learnt on the
             * ND-500 holds for the ND-100 (docs/be-nd100/nd100-vs-nd500.md). */
            c->opt.data_layout = c->opt.target_machine; /* the sizes of that machine too */
        }
        else if (strcmp(argv[a], "--max-illegal-characters") == 0)
        {
            char *end = NULL;
            int64_t n;
            if (++a >= argc)
            {
                usage();
                return 1;
            }
            n = strtol(argv[a], &end, 10);
            if (end == argv[a] || *end != 0 || n < 0 || n > 1000000)
            {
                usage();
                return 1;
            }
            c->opt.max_chained_illegal_characters = (int)n;
        }
        else if (strcmp(argv[a], "--order-shadow") == 0)
        {
            c->opt.order_shadow = 1; /* internal: plan K3, the real order check beside the parser */
        }
        else if (strcmp(argv[a], "--counts") == 0)
        {
            c->counts = 1;
        }
        else if (strcmp(argv[a], "-g") == 0)
        {
            c->debug = 1;
        }
        else if (strcmp(argv[a], "--no-main") == 0)
        {
            /* --emit c only: the unit is loaded after the program's first one, and its
             * PROGRAM gets no main() (src/planc/be-c/emit_c.h, c_emit_set_no_main) */
            c_emit_set_no_main(1);
        }
        else if (strcmp(argv[a], "--emit") == 0)
        {
            /* --emit c: C text for the host (src/planc/be-c); --emit nd500: the default */
            if (++a >= argc || (strcmp(argv[a], "c") != 0 && strcmp(argv[a], "nd500") != 0))
            {
                usage();
                return 1;
            }
            c->emit_c = strcmp(argv[a], "c") == 0;
        }
        else if (argv[a][0] == '-' || c->in_path != NULL)
        {
            usage();
            return 1;
        }
        else
        {
            c->in_path = argv[a];
        }
    }
    if (c->in_path == NULL || c->out_path == NULL)
    {
        usage();
        return 1;
    }
    return 0;
}

/* Makes the assembly (or C) text of the unit for the chosen back end. NULL after printing
 * why; the result is to be freed. */
static char *generate_text(const ir_unit *unit, const cli_args *c, size_t *assembly_len)
{
    char *assembly;
    const char *why = NULL;

    /* The host back end and its runtime have the ND-500's sizes and frame layout built
     * in (decided 2026-10-12: a native program keeps the ND-500's memory picture). With
     * the ND-100's offsets the C text would compile and compute something else, so the
     * mix is refused here. A native build with ND-100 sizes does not exist (PLAN.md,
     * "Monitor calls"). */
    /* REAL8 on the host: the C emitter builds the D arithmetic, the conversions and the
     * OUTPUT through D FCONR, and refuses by name what it does not build (src/planc/be-c/emit_c.c,
     * BUGS.md H21) */
    if (c->emit_c && c->opt.data_layout == 100)
    {
        fputs("planc: --emit c with --target 100: the host back end has the ND-500 sizes\n",
              stderr);
        return NULL;
    }
    if (c->emit_c)
    {
        /*
         * THE HOST PROGRAM PRINTS WHAT THE REAL ND-500 PROGRAM PRINTS (owner, PLAN.md Q21)
         *
         * The ND-500 back end runs first over the same unit; its text is thrown away and
         * its register memory leaves facts where the real compiler's code gives another
         * value than the plain meaning (src/planc/ir/ir_facts.h; docs/host/register-memory-on-
         * host.md). When it refuses the program the host refuses it too: without the
         * ND-500 code nobody knows what the real program prints.
         */
        ir_facts facts;
        char *nd500_text;
        memset(&facts, 0, sizeof facts);
        nd500_text = nd500_emit_facts(unit, NULL, &facts);
        if (nd500_text == NULL)
        {
            fputs("planc: the ND-500 back end does not compile this, so the host back end "
                  "cannot know what the real program prints\n",
                  stderr);
            ir_facts_free(&facts);
            return NULL;
        }
        free(nd500_text);
        /* -g: the #line lines name the source as given and the output file (emit_c.h) */
        assembly = c->debug ? c_emit_lines(unit, assembly_len, &why, &facts, c->in_path,
                                           c->out_path)
                            : c_emit_facts(unit, assembly_len, &why, &facts);
        ir_facts_free(&facts);
    }
    else
    {
        assembly = c->opt.data_layout == 100 ? nd100_emit_g(unit, assembly_len, &why, c->debug ? c->in_path : NULL)
                                             : c->debug ? nd500_emit_src(unit, assembly_len, c->in_path)
                                                        : nd500_emit_g(unit, assembly_len, 0);
    }
    if (assembly == NULL)
    {
        if (c->opt.data_layout == 100)
        {
            fprintf(stderr, "planc: the ND-100 back end does not compile this yet: %s\n",
                    why ? why : "no reason given");
        }
        else if (c->emit_c)
        {
            fprintf(stderr, "planc: %s\n", why ? why : "the host back end gave no text");
        }
        else
        {
            fputs("planc: the ND-500 back end gave no text\n", stderr);
        }
    }
    return assembly;
}

/* Writes the text to the output file; removes a half-written file. Returns 0 or 1. */
static int write_output(const char *out_path, const char *assembly, size_t assembly_len)
{
    FILE *out = fopen(out_path, "wb");
    if (out == NULL || fwrite(assembly, 1, assembly_len, out) != assembly_len || fclose(out) != 0)
    {
        fprintf(stderr, "planc: cannot write %s\n", out_path);
        if (out != NULL)
        {
            remove(out_path);
        }
        return 1;
    }
    return 0;
}

/* --counts: the line build scripts read (see the head of this file). */
static void print_counts(const cli_args *c, size_t errors, size_t warnings)
{
    if (c->counts)
    {
        printf("planc-counts errors=%zu warnings=%zu\n", errors, warnings);
        fflush(stdout);
    }
}

int main(int argc, char **argv)
{
    char *text;
    char *assembly;
    size_t len = 0;
    size_t assembly_len = 0;
    size_t ndiags = 0;
    size_t i;
    planc_source *src;
    planc_result *res;
    const planc_diag *diags;
    const ir_unit *unit;
    int status;
    size_t errors = 0;
    size_t warnings = 0;
    cli_args c;

    if (argc >= 2 && strcmp(argv[1], "--lsp") == 0)
    {
        if (argc != 2)
        {
            usage();
            return 1;
        }
        return planc_lsp_serve();
    }
    if (argc >= 2 && strcmp(argv[1], "--lint") == 0)
    {
        return run_lint(argc - 1, argv + 1);
    }
    if (argc >= 2 && strcmp(argv[1], "--grammar") == 0)
    {
        return run_grammar(argc);
    }
    if (parse_args(argc, argv, &c) != 0)
    {
        return 1;
    }

    text = read_file(c.in_path, &len);
    if (text == NULL)
    {
        fprintf(stderr, "planc: cannot read %s\n", c.in_path);
        print_counts(&c, 1, 0);
        return 1;
    }
    src = planc_source_from_buffer(c.in_path, text, len); /* copies the text */
    free(text);
    c.opt.include = find_include;
    c.opt.include_user = &c.dirs;
    res = src ? planc_analyse(src, &c.opt) : NULL;
    if (res == NULL)
    {
        fputs("planc: out of memory\n", stderr);
        planc_source_free(src);
        print_counts(&c, 1, 0);
        return 1;
    }

    /* Lower before printing: a construct that is not compiled yet is reported as one
     * more diagnostic, added by planc_lower.
     * THE RULE BEHIND IT: what the compiler cannot compile properly it refuses by name
     * ("not compiled yet: ..."); nothing is dropped silently and no output file is
     * written. A back end has the same rule one step later (`why` below). Do not add a
     * way to "compile what we can". */
    unit = planc_lower(res);
    diags = planc_diagnostics(res, &ndiags);
    for (i = 0; i < ndiags; i++)
    {
        fprintf(stderr, "%s:%" PRIu64 ": %s\n", diags[i].file ? diags[i].file : c.in_path,
                (uint64_t)diags[i].line, diags[i].text);
        if (diags[i].severity == PLANC_SEV_ERROR)
        {
            errors++;
        }
        else
        {
            warnings++;
        }
    }
    if (unit == NULL)
    {
        planc_free(res);
        planc_source_free(src);
        print_counts(&c, errors != 0 ? errors : 1, warnings);
        return 1;
    }

    assembly = generate_text(unit, &c, &assembly_len);
    if (assembly == NULL)
    {
        planc_free(res);
        planc_source_free(src);
        print_counts(&c, errors + 1, warnings);
        return 1;
    }
    status = write_output(c.out_path, assembly, assembly_len);
    free(assembly);
    planc_free(res);
    planc_source_free(src);
    /* an error diagnostic always stops the compile in planc_lower (src/planc/fe/lower.c), so
     * errors is 0 here; 1 only when the output file could not be written */
    print_counts(&c, errors + (size_t)(status != 0), warnings);
    return status;
}
