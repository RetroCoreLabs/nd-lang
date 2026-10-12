/*
 * e2e_nd100.c - the whole way for the ND-100, and the comparison with the real tool chain.
 *
 * For every probe NAME of the two lists below:
 *   1. plancc --target 100, nd100-as, aout2brf: our object, O<NAME>.BRF
 *   2. BRF LEVEL: our object against the object the real PLANC-100 F wrote for the same
 *      source (tests/nd100-golden/NAME.BRF). The two are compared by what they stand for
 *      (brf_load_image, src/brf/brf.h): every word of the unit with its kind - loaded as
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
 * NOT RUN: without ND100X (the nd100x binary) and ND100_IMAGE (a pack with SINTRAN,
 * BRF-LINKER and PLANC-1BANK on it, see tools/oracle/README-ND100.md) in the environment,
 * or without nd100-as (ND100_AS, default: found on the PATH), ndtool and bash, the
 * program says NOT RUN and exits with 77, which ctest shows as "Skipped".
 *
 * Exit status: 0 every `must` probe matched and every `open` probe ran right and still
 * differs; 1 otherwise; 77 not run.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"

#define NOT_RUN 77

static const char *const must[] = {
    "HELLO",
    /* routines with parameters, an in-value, a WRITE parameter, an out-value, and a call
     * inside the number of OUTPUT, written so that nothing depends on what the real
     * compiler remembers from the statement before */
    "N100G"
};
/* BUGS.md nd100 D1: the real compiler remembers what is in A and X and does not load
 * them again, and it places its address words differently. */
static const char *const open_d1[] = {
    "N100A", "N100B", "N100C", "N100D",
    /* routines, parameters, locals and calls (emit100_routines.inc). The instruction
     * sequences are the real compiler's; what differs is again what it remembers to be
     * in A and X from the statement before, its forms for a comparison with 0, and
     * where it puts its address words (D1). */
    "BE01", "BE02", "BE03", "BE04", "GEN05", "N100E", "N100F", "N100H"
};
/* room for this many probes in the tables of main() */
#define MAX_PROBES 64

static int run(const char *fmt, const char *a, const char *b, const char *c, const char *d)
{
    char cmd[24000];
    snprintf(cmd, sizeof cmd, fmt, a, b, c, d);
    return system(cmd);
}

static unsigned char *slurp(const char *dir, const char *name, const char *ext, size_t *len)
{
    char           path[1024];
    FILE          *f;
    unsigned char *buf = (unsigned char *)malloc(1u << 18);

    snprintf(path, sizeof path, "%s/%s%s", dir, name, ext);
    f = fopen(path, "rb");
    if (f == NULL || buf == NULL) {
        free(buf);
        if (f)
            fclose(f);
        return NULL;
    }
    *len = fread(buf, 1, 1u << 18, f);
    fclose(f);
    return buf;
}

/* 1 if the two program files have the same header and the same program words. */
static int same_prog(const unsigned char *a, size_t na, const unsigned char *b, size_t nb,
                     char *why, size_t why_size)
{
    size_t upper, end, i;
    if (na < 512 || nb < 512) {
        snprintf(why, why_size, "a program file shorter than its header");
        return 0;
    }
    for (i = 0; i < 512; i++)
        if (a[i] != b[i]) {
            snprintf(why, why_size, "header byte %lu: %02X, the real one %02X",
                     (unsigned long)i, a[i], b[i]);
            return 0;
        }
    upper = ((size_t)a[6] << 8) | a[7];         /* header word 3: the last address used */
    end = 512 + 2 * (upper + 1);
    if (end > na || end > nb) {
        snprintf(why, why_size, "a program file shorter than its upper address says");
        return 0;
    }
    for (i = 512; i < end; i++)
        if (a[i] != b[i]) {
            snprintf(why, why_size, "word %lo differs", (unsigned long)((i - 512) / 2));
            return 0;
        }
    return 1;
}

typedef struct { int built, brf_same, ran, output_same, prog_same; char note[400]; } result;

static void build(const char *name, const char *as, result *r)
{
    char           why[300] = "";
    unsigned char *ours, *real;
    size_t         no = 0, nr = 0;
    brf_image      io, ir;

    if (run("\"" E2E100_PLANCC "\" --target 100 \"" E2E100_PROBE_DIR "/%s.PLNC\" -o \""
            E2E100_WORK_DIR "/%s.s\" 2> \"" E2E100_WORK_DIR "/%s.plancc.log\"",
            name, name, name, NULL) != 0) {
        snprintf(r->note, sizeof r->note, "plancc refused it (see %s.plancc.log)", name);
        return;
    }
    if (run("\"%s\" -u -o \"" E2E100_WORK_DIR "/%s.o\" \"" E2E100_WORK_DIR "/%s.s\" > \""
            E2E100_WORK_DIR "/%s.as.log\" 2>&1", as, name, name, name) != 0) {
        snprintf(r->note, sizeof r->note, "nd100-as failed (see %s.as.log)", name);
        return;
    }
    if (run("\"" E2E100_AOUT2BRF "\" \"" E2E100_WORK_DIR "/%s.o\" -o \"" E2E100_WORK_DIR
            "/O%s.BRF\" 2> \"" E2E100_WORK_DIR "/%s.brf.log\"", name, name, name, NULL) != 0) {
        snprintf(r->note, sizeof r->note, "aout2brf failed (see %s.brf.log)", name);
        return;
    }
    if (run("cp \"" E2E100_GOLDEN_DIR "/%s.BRF\" \"" E2E100_WORK_DIR "/R%s.BRF\"",
            name, name, NULL, NULL) != 0) {
        snprintf(r->note, sizeof r->note, "no golden object tests/nd100-golden/%s.BRF", name);
        return;
    }
    r->built = 1;

    {
        char oname[64];
        snprintf(oname, sizeof oname, "O%s", name);
        ours = slurp(E2E100_WORK_DIR, oname, ".BRF", &no);
    }
    real = slurp(E2E100_GOLDEN_DIR, name, ".BRF", &nr);
    if (ours && real && brf_load_image(ours, no, &io, why, sizeof why) == 0) {
        if (brf_load_image(real, nr, &ir, why, sizeof why) == 0) {
            r->brf_same = brf_same_image(&io, &ir, why, sizeof why);
            brf_free_image(&ir);
        }
        brf_free_image(&io);
    }
    if (!r->brf_same)
        snprintf(r->note, sizeof r->note, "object: %s", why);
    free(ours);
    free(real);
}

static void check_run(const char *name, result *r)
{
    char           dir[1024], oname[64], rname[64], why[300] = "";
    unsigned char *out, *want, *po, *pr, *pg;
    size_t         nout = 0, nwant = 0, npo = 0, npr = 0, npg = 0;

    snprintf(oname, sizeof oname, "O%s", name);
    snprintf(rname, sizeof rname, "R%s", name);
    snprintf(dir, sizeof dir, "%s/run/%s", E2E100_WORK_DIR, oname);
    out = slurp(dir, "output", ".txt", &nout);
    want = slurp(E2E100_PROBE_DIR, name, ".out", &nwant);
    r->ran = out != NULL;
    r->output_same = out && want && nout == nwant && memcmp(out, want, nout) == 0;
    po = slurp(dir, oname, ".PROG", &npo);
    snprintf(dir, sizeof dir, "%s/run/%s", E2E100_WORK_DIR, rname);
    pr = slurp(dir, rname, ".PROG", &npr);
    pg = slurp(E2E100_GOLDEN_DIR, name, ".PROG", &npg);
    if (po && pr && pg) {
        /* the real object, loaded now, must give the checked-in real program file */
        if (!same_prog(pr, npr, pg, npg, why, sizeof why)) {
            char keep[300];
            snprintf(keep, sizeof keep, "%s", why);
            snprintf(r->note, sizeof r->note, "the real object no longer gives the "
                     "checked-in program file: %s", keep);
            r->ran = 0;
        } else {
            r->prog_same = same_prog(po, npo, pr, npr, why, sizeof why);
            if (!r->prog_same && r->brf_same)
                snprintf(r->note, sizeof r->note, "program file: %s", why);
        }
    } else if (r->ran)
        snprintf(r->note, sizeof r->note, "a program file is missing (ours, the real "
                 "object's, or tests/nd100-golden/%s.PROG)", name);
    if (r->ran && !r->output_same)
        snprintf(r->note, sizeof r->note, "it does not print what the real program printed");
    free(out); free(want); free(po); free(pr); free(pg);
}

int main(void)
{
    const char *as = getenv("ND100_AS");
    size_t      nmust = sizeof must / sizeof must[0], nopen = sizeof open_d1 / sizeof open_d1[0];
    size_t      i, total = nmust + nopen;
    result      res[MAX_PROBES];
    char        list[20000] = "";
    int         failed = 0, matched = 0, still_open = 0;

    if (as == NULL || as[0] == 0)
        as = "nd100-as";
    if (getenv("ND100X") == NULL || getenv("ND100_IMAGE") == NULL) {
        puts("e2e_nd100: NOT RUN - set ND100X (the nd100x binary) and ND100_IMAGE (a pack "
             "image with SINTRAN, BRF-LINKER-C01 and PLANC-1BANK-F00; "
             "tools/oracle/README-ND100.md)");
        return NOT_RUN;
    }
    if (run("command -v \"%s\" > /dev/null 2>&1 && command -v bash > /dev/null 2>&1 && "
            "command -v \"${NDTOOL:-ndtool}\" > /dev/null 2>&1", as, NULL, NULL, NULL) != 0) {
        puts("e2e_nd100: NOT RUN - nd100-as (ND100_AS), ndtool (NDTOOL) or bash was not found");
        return NOT_RUN;
    }
    if (total > MAX_PROBES) {
        puts("e2e_nd100: FAILED - more probes than MAX_PROBES");
        return 1;
    }
    memset(res, 0, sizeof res);
    (void)run("rm -rf \"" E2E100_WORK_DIR "/run\" && mkdir -p \"" E2E100_WORK_DIR "/run\"",
              NULL, NULL, NULL, NULL);
    for (i = 0; i < total; i++) {
        const char *name = i < nmust ? must[i] : open_d1[i - nmust];
        build(name, as, &res[i]);
        if (res[i].built) {
            size_t n = strlen(list);
            snprintf(list + n, sizeof list - n, " \"" E2E100_WORK_DIR "/O%s.BRF\" \""
                     E2E100_WORK_DIR "/R%s.BRF\"", name, name);
        }
    }
    /* one boot of SINTRAN for every object; the script's own exit status says whether
     * every load and run went well, which the files tell us probe by probe below */
    if (list[0] && run("bash \"" E2E100_SCRIPT "\" --batch \"" E2E100_WORK_DIR "/run\"%s > \""
                       E2E100_WORK_DIR "/session.log\" 2>&1; test $? -ne 2",
                       list, NULL, NULL, NULL) != 0) {
        puts("e2e_nd100: FAILED - the session with the real BRF-LINKER could not be run "
             "(see session.log in the work directory)");
        return 1;
    }
    for (i = 0; i < total; i++) {
        const char *name = i < nmust ? must[i] : open_d1[i - nmust];
        result     *r = &res[i];
        int         is_open = i >= nmust, same;
        if (r->built)
            check_run(name, r);
        same = r->brf_same && r->prog_same;
        if (!r->built || !r->ran || !r->output_same) {
            printf("FAIL  %-8s %s\n", name, r->note);
            failed++;
        } else if (!is_open && !same) {
            printf("FAIL  %-8s runs and prints the right text, but: %s\n", name, r->note);
            failed++;
        } else if (is_open && same) {
            printf("FAIL  %-8s is on the open list and now matches the real object and "
                   "program file: move it to the must list\n", name);
            failed++;
        } else if (is_open) {
            printf("open  %-8s runs and prints the right text; object %s, program file %s "
                   "(BUGS.md nd100 D1)\n", name, r->brf_same ? "same" : "differs",
                   r->prog_same ? "same" : "differs");
            still_open++;
        } else {
            printf("ok    %-8s object and program file are the real compiler's, byte for "
                   "byte; prints the same\n", name);
            matched++;
        }
    }
    printf("e2e_nd100: %d of %lu probes match the real object and program file; %d open "
           "(not counted as passed); %d failed\n", matched, (unsigned long)total, still_open,
           failed);
    return failed ? 1 : 0;
}
