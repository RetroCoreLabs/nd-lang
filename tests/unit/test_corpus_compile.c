/*
 * test_corpus_compile.c - the compiler over the real PLANC programs of tests/corpus.
 *
 * Every program of tests/corpus/MANIFEST must go through the front end, the lowering and
 * the ND-500 emitter, and the real assembler nd500-as must take the text without a
 * message. The programs are compiled for the machine the code is made for: the $INCLUDE
 * files from tests/corpus/include, and 500 as what $TARGET-MACHINE gives. (They were
 * written for the ND-100; compiling them as ND-100 source and writing ND-500 code from
 * that would test a compiler that does not exist - tests/corpus/README.md.)
 *
 * One program is in error for the ND-500, and the test expects exactly that error and
 * nothing else: SPLITB, see splitb_error below. That is the measured answer of the real
 * PLANC-500 G for this source, not a failure that is put up with. Nothing else here is
 * allowed to fail: there is no list of programs that may be refused. A program that is
 * refused keeps this case red, and BUGS.md names it.
 *
 * If nd500-as is not on the PATH the second half says NOT RUN and nothing was assembled;
 * the first half (every program compiles) is checked all the same.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include "ptest.h"
#include "runcmd.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit.h"

#include <stdlib.h>

/* The file name without directories and without its type: "ndinsight/CHAT.PLNC" -> CHAT. */
static void base_name(const char *name, char *out, size_t cap)
{
    const char *slash = strrchr(name, '/');
    size_t n;
    if (slash)
    {
        name = slash + 1;
    }
    n = strcspn(name, ".");
    if (n >= cap)
    {
        n = cap - 1;
    }
    memcpy(out, name, n);
    out[n] = 0;
}

/*
 * SPLITB imports an array without bounds, "IMPORT (BYTES : shrTxt)" on its line 26.
 * Neither real compiler takes that (PLANC-100 F: measured 2026-10-19 on the file itself,
 * the same message on line 26). Measured by running the file as it is through
 * the real compiler (the oracle harness) and by probe tests/oracle/be/BE34.PLNC
 * (docs/measurements/backend-2026-10-11.md 1.21, "An imported array must have its bounds"):
 *
 *      26  *** ERROR   - ARRAY BOUNDS MISSING "SHRTXT"
 *      61 LINES COMPILED.       1 DIAGNOSTICS.
 *
 * So the right result for this program on the ND-500 is this one message on this line, no
 * other message, and no code. The test below holds our compiler to exactly that.
 */
static const char splitb_name[] = "ndinsight/SPLITB.PLNC";
static const char splitb_error[] = "ARRAY BOUNDS MISSING \"SHRTXT\"";
enum
{
    splitb_error_line = 26
};

/* SPLITB must give exactly the real compiler's one message and no code. */
static void check_splitb_result(const ir_unit *unit, const planc_result *res)
{
    size_t ndiag;
    const planc_diag *d = planc_diagnostics(res, &ndiag);
    CHECK(unit == NULL);
    CHECK_INT((int)ndiag, 1);
    if (ndiag >= 1)
    {
        CHECK(d[0].severity == PLANC_SEV_ERROR);
        CHECK(d[0].from_compiler == 1);
        CHECK_INT((int)d[0].line, splitb_error_line);
        CHECK_STR(d[0].text, splitb_error);
    }
}

/* A program that was refused or is in error: say why, with the first messages. */
static void report_not_compiled(const char *name, const planc_result *res)
{
    size_t ndiag;
    size_t i;
    size_t shown = 0;
    const planc_diag *d;
    printf("    %s: not compiled\n", name);
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
    {
        if (d[i].severity == PLANC_SEV_ERROR && shown++ < 4)
        {
            printf("      %s:%u: %s\n", d[i].file, (unsigned)d[i].line, d[i].text);
        }
    }
    ptest_failed_checks++;
}

/* Writes the assembler text of one program and runs nd500-as on it, one text per module
 * (emit.h, ND500_OBJECT_SEPARATOR; each module is an object of its own); counts a success
 * in *assembled when every module assembled. */
static void assemble_text(const char *name, const char *as, int *assembled)
{
    char path[1400];
    char base[64];
    char obj[1400];
    char logpath[1400];
    const char *sep = ND500_OBJECT_SEPARATOR;
    size_t sep_len = strlen(sep);
    const char *from = as;
    unsigned k = 1;
    int all = 1;

    base_name(name, base, sizeof base);
    for (;;)
    {
        const char *hit = strstr(from, sep);
        size_t piece = hit != NULL ? (size_t)(hit - from) : strlen(from);
        FILE *f;

        snprintf(path, sizeof path, "%s/corpus_%s.%u.s", PLANC_TEST_WORK_DIR, base, k);
        snprintf(obj, sizeof obj, "%s/corpus_%s.%u.o", PLANC_TEST_WORK_DIR, base, k);
        snprintf(logpath, sizeof logpath, "%s/corpus_%s.%u.log", PLANC_TEST_WORK_DIR, base, k);
        f = fopen(path, "wb");
        CHECK(f != NULL);
        if (f == NULL)
        {
            return;
        }
        {
            const char *const as_argv[] = {"nd500-as", "-o", obj, path, NULL};
            fwrite(from, 1, piece, f);
            fclose(f);
            if (runcmd_to_log(as_argv, logpath, NULL) != 0)
            {
                char *log;
                size_t loglen;
                log = test_read_file(logpath, &loglen);
                printf("    %s: nd500-as rejects our text of module %u:\n%.600s\n", name, k,
                       log ? log : "");
                free(log);
                ptest_failed_checks++;
                all = 0;
            }
        }
        if (hit == NULL)
        {
            break;
        }
        from = hit + sep_len;
        k++;
    }
    if (all)
    {
        (*assembled)++;
    }
}

static void t_corpus_compiles_and_assembles(void)
{
    char path[1400];
    char name[512];
    char incdir[1024];
    FILE *m;
    int files = 0;
    int compiled = 0;
    int assembled = 0;
    int in_error = 0;
    int have_as;

    have_as = have_program("nd500-as");
    snprintf(incdir, sizeof incdir, "%s/corpus/include", PLANC_TEST_DATA_DIR);
    snprintf(path, sizeof path, "%s/corpus/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
    {
        return;
    }
    while (fgets(name, sizeof name, m))
    {
        char *text;
        char *as = NULL;
        size_t len;
        planc_source *src;
        planc_result *res;
        const ir_unit *unit;
        planc_options opt;

        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
        {
            continue;
        }
        snprintf(path, sizeof path, "%s/corpus/%s", PLANC_TEST_DATA_DIR, name);
        text = test_read_file(path, &len);
        if (!text)
        {
            printf("    cannot read %s\n", name);
            ptest_failed_checks++;
            continue;
        }
        files++;
        memset(&opt, 0, sizeof opt);
        opt.include = test_include;
        opt.include_user = incdir;
        opt.target_machine = 500; /* the machine the code below is made for */
        src = planc_source_from_buffer(name, text, len);
        res = planc_analyse(src, &opt);
        unit = planc_lower(res);
        if (strcmp(name, splitb_name) == 0)
        {
            /* the one program that is in error for the ND-500: exactly the real
             * compiler's one message, and no code */
            in_error++;
            check_splitb_result(unit, res);
            planc_free(res);
            planc_source_free(src);
            free(text);
            continue;
        }
        if (unit)
        {
            as = nd500_emit(unit, NULL);
        }
        if (!as)
        {
            report_not_compiled(name, res);
        }
        else
        {
            compiled++;
        }
        planc_free(res);
        planc_source_free(src);
        free(text);
        if (!as || !have_as)
        {
            free(as);
            continue;
        }
        assemble_text(name, as, &assembled);
        free(as);
    }
    fclose(m);
    CHECK(files >= 19);
    CHECK_INT(in_error, 1); /* SPLITB was met, once */
    CHECK_INT(compiled, files - in_error);
    if (!have_as)
    {
        printf("    NOT RUN: nd500-as is not on the PATH - %d of %d corpus programs "
               "compiled, NONE was assembled\n",
               compiled, files);
    }
    else
    {
        CHECK_INT(assembled, files - in_error);
    }
}

const ptest_case corpus_compile_cases[] = {
    {"corpus.compiles_and_assembles", t_corpus_compiles_and_assembles}, {NULL, NULL}};
