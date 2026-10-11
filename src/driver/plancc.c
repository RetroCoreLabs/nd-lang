/*
 * plancc.c - the compiler driver, as far as the compiler goes today.
 *
 *     plancc [-I DIR]... [--target 100|500] [--emit c] [--max-illegal-characters N]
 *            SOURCE.PLNC -o OUT.s
 *
 * Reads one PLANC source, runs the front end on it, turns the result into the
 * intermediate form and that into ND-500 assembly text for nd500-as.
 *
 *     -I DIR          a directory in which $INCLUDE looks for its file; may be given
 *                     several times, the directories are tried in the order given. The
 *                     SINTRAN name after $INCLUDE is turned into a host file name:
 *                         (TCP-IP)SLIB:IMPT   ->  SLIB.IMPT     "(user)" is dropped
 *                         XMP-B02:DEFS        ->  XMP-B02.DEFS
 *                         SCREEN              ->  SCREEN.SYMB   the default type is SYMB
 *                                                               (RM 10695)
 *                     with the letters in upper case, as SINTRAN has them.
 *     --target N      what $TARGET-MACHINE gives in the source: 100 or 500 (RM 11180).
 *                     Without it: 500. The code that is written is ND-500 code either
 *                     way; the option only chooses what the source sees.
 *     --max-illegal-characters N
 *                     how many ILLEGAL CHARACTER errors in a row are reported before the
 *                     compiler says nothing more for the rest of the source. Without the
 *                     option: 4, which is what PLANC-500 G does (probes LEX48, LEX65,
 *                     LEX66; docs/measurements/lexer-2026-10-11.md). 0: no limit, every
 *                     message is printed.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emit.h"
#include "emit_c.h"
#include "planc.h"
#include "planc_lower.h"

/* What PLANC-500 G does: four ILLEGAL CHARACTER errors in a row, then nothing more. */
#define PLANCC_DEFAULT_MAX_ILLEGAL_CHARACTERS 4

/* Read a whole file. Returns the bytes (to be freed) and sets *len, or NULL. */
static char *read_file(const char *path, size_t *len)
{
    FILE  *f = fopen(path, "rb");
    char  *buf = NULL;
    size_t cap = 0, n = 0;

    if (f == NULL)
        return NULL;
    for (;;) {
        size_t got;
        if (n == cap) {
            size_t want = cap ? cap * 2 : 16384;
            char  *nb   = (char *)realloc(buf, want);
            if (nb == NULL) {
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
            break;
    }
    if (ferror(f)) {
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
typedef struct {
    const char *dir[MAX_INCLUDE_DIRS];
    int         n;
} include_dirs;

/* The $INCLUDE look-up: the name mapping described at the top of this file. */
static planc_source *find_include(void *user, const char *name)
{
    const include_dirs *dirs = user;
    char   file[300], path[1400];
    size_t n = 0, len = 0;
    int    has_type = 0, d;

    if (name[0] == '(') {
        const char *close = strchr(name, ')');
        if (close)
            name = close + 1;
    }
    for (; *name && n < sizeof file - 6; name++) {
        if (*name == ':') {
            file[n++] = '.';
            has_type = 1;
        } else
            file[n++] = (char)toupper((unsigned char)*name);
    }
    file[n] = 0;
    if (!has_type)
        strcat(file, ".SYMB");
    for (d = 0; d < dirs->n; d++) {
        char *text;
        snprintf(path, sizeof path, "%s/%s", dirs->dir[d], file);
        text = read_file(path, &len);
        if (text) {
            planc_source *src = planc_source_from_buffer(file, text, len);
            free(text);
            return src;
        }
    }
    return NULL;
}

static void usage(void)
{
    fputs("usage: plancc [-I DIR]... [--target 100|500] [--emit c]\n"
          "              [--max-illegal-characters N] SOURCE.PLNC -o OUT\n", stderr);
}

int main(int argc, char **argv)
{
    const char       *in_path = NULL, *out_path = NULL;
    char             *text, *assembly;
    size_t            len = 0, assembly_len = 0, ndiags = 0, i;
    planc_source     *src;
    planc_result     *res;
    const planc_diag *diags;
    const ir_unit    *unit;
    FILE             *out;
    int               a, emit_c = 0;
    const char       *why = NULL;
    include_dirs      dirs;
    planc_options     opt;

    memset(&dirs, 0, sizeof dirs);
    memset(&opt, 0, sizeof opt);
    /* the compiler gives up the way PLANC-500 G does: silence after the fourth ILLEGAL
     * CHARACTER in a row (decided 2026-10-12; planc.h) */
    opt.max_chained_illegal_characters = PLANCC_DEFAULT_MAX_ILLEGAL_CHARACTERS;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "-o") == 0) {
            if (++a >= argc) {
                usage();
                return 1;
            }
            out_path = argv[a];
        } else if (strcmp(argv[a], "-I") == 0) {
            if (++a >= argc || dirs.n == MAX_INCLUDE_DIRS) {
                usage();
                return 1;
            }
            dirs.dir[dirs.n++] = argv[a];
        } else if (strcmp(argv[a], "--target") == 0) {
            if (++a >= argc || (strcmp(argv[a], "100") != 0 && strcmp(argv[a], "500") != 0)) {
                usage();
                return 1;
            }
            opt.target_machine = atoi(argv[a]);
        } else if (strcmp(argv[a], "--max-illegal-characters") == 0) {
            char *end = NULL;
            long  n;
            if (++a >= argc) {
                usage();
                return 1;
            }
            n = strtol(argv[a], &end, 10);
            if (end == argv[a] || *end != 0 || n < 0 || n > 1000000) {
                usage();
                return 1;
            }
            opt.max_chained_illegal_characters = (int)n;
        } else if (strcmp(argv[a], "--emit") == 0) {
            /* --emit c: C text for the host (src/be-c); --emit nd500: the default */
            if (++a >= argc || (strcmp(argv[a], "c") != 0 && strcmp(argv[a], "nd500") != 0)) {
                usage();
                return 1;
            }
            emit_c = strcmp(argv[a], "c") == 0;
        } else if (argv[a][0] == '-' || in_path != NULL) {
            usage();
            return 1;
        } else {
            in_path = argv[a];
        }
    }
    if (in_path == NULL || out_path == NULL) {
        usage();
        return 1;
    }

    text = read_file(in_path, &len);
    if (text == NULL) {
        fprintf(stderr, "plancc: cannot read %s\n", in_path);
        return 1;
    }
    src = planc_source_from_buffer(in_path, text, len);   /* copies the text */
    free(text);
    opt.include = find_include;
    opt.include_user = &dirs;
    res = src ? planc_analyse(src, &opt) : NULL;
    if (res == NULL) {
        fputs("plancc: out of memory\n", stderr);
        planc_source_free(src);
        return 1;
    }

    /* Lower before printing: a construct that is not compiled yet is reported as one
     * more diagnostic, added by planc_lower. */
    unit  = planc_lower(res);
    diags = planc_diagnostics(res, &ndiags);
    for (i = 0; i < ndiags; i++)
        fprintf(stderr, "%s:%lu: %s\n", diags[i].file ? diags[i].file : in_path,
                (unsigned long)diags[i].line, diags[i].text);
    if (unit == NULL) {
        planc_free(res);
        planc_source_free(src);
        return 1;
    }

    assembly = emit_c ? c_emit(unit, &assembly_len, &why) : nd500_emit(unit, &assembly_len);
    if (assembly == NULL) {
        if (emit_c)
            fprintf(stderr, "plancc: %s\n", why ? why : "the host back end gave no text");
        else
            fputs("plancc: the ND-500 back end gave no text\n", stderr);
        planc_free(res);
        planc_source_free(src);
        return 1;
    }
    out = fopen(out_path, "wb");
    if (out == NULL || fwrite(assembly, 1, assembly_len, out) != assembly_len ||
        fclose(out) != 0) {
        fprintf(stderr, "plancc: cannot write %s\n", out_path);
        if (out != NULL)
            remove(out_path);
        free(assembly);
        planc_free(res);
        planc_source_free(src);
        return 1;
    }
    free(assembly);
    planc_free(res);
    planc_source_free(src);
    return 0;
}
