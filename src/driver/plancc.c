/*
 * plancc.c - the compiler driver, as far as the compiler goes today.
 *
 *     plancc SOURCE.PLNC -o OUT.s
 *
 * Reads one PLANC source, runs the front end on it, turns the result into the
 * intermediate form and that into ND-500 assembly text for nd500-as.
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emit.h"
#include "planc.h"
#include "planc_lower.h"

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

static void usage(void)
{
    fputs("usage: plancc SOURCE.PLNC -o OUT.s\n", stderr);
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
    int               a;

    for (a = 1; a < argc; a++) {
        if (strcmp(argv[a], "-o") == 0) {
            if (++a >= argc) {
                usage();
                return 1;
            }
            out_path = argv[a];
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
    res = src ? planc_analyse(src, NULL) : NULL;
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

    assembly = nd500_emit(unit, &assembly_len);
    if (assembly == NULL) {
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
