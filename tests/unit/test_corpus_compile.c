/*
 * test_corpus_compile.c - the compiler over the real PLANC programs of tests/corpus.
 *
 * Every program of tests/corpus/MANIFEST must go through the front end, the lowering and
 * the ND-500 emitter, and the real assembler nd500-as must take the text without a
 * message. The programs were written for the ND-100 and are compiled the way plancc is
 * run on them: the $INCLUDE files from tests/corpus/include, and 100 as what
 * $TARGET-MACHINE gives.
 *
 * Nothing here is allowed to fail: there is no list of programs that may be refused. A
 * program that is refused keeps this case red, and BUGS.md names it.
 *
 * If nd500-as is not on the PATH the second half says NOT RUN and nothing was assembled;
 * the first half (every program compiles) is checked all the same.
 */
#include "ptest.h"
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
        name = slash + 1;
    n = strcspn(name, ".");
    if (n >= cap)
        n = cap - 1;
    memcpy(out, name, n);
    out[n] = 0;
}

static void t_corpus_compiles_and_assembles(void)
{
    char path[1400], name[512], incdir[1024], base[64], cmd[4400];
    FILE *m;
    int files = 0, compiled = 0, assembled = 0, have_as;

    have_as = system("nd500-as --version > /dev/null 2>&1") == 0 ||
              system("command -v nd500-as > /dev/null 2>&1") == 0;
    snprintf(incdir, sizeof incdir, "%s/corpus/include", PLANC_TEST_DATA_DIR);
    snprintf(path, sizeof path, "%s/corpus/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
        return;
    while (fgets(name, sizeof name, m)) {
        char *text, *as = NULL;
        size_t len, ndiag, i, shown = 0;
        planc_source *src;
        planc_result *res;
        const ir_unit *unit;
        const planc_diag *d;
        planc_options opt;
        FILE *f;

        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
            continue;
        snprintf(path, sizeof path, "%s/corpus/%s", PLANC_TEST_DATA_DIR, name);
        text = test_read_file(path, &len);
        if (!text) {
            printf("    cannot read %s\n", name);
            ptest_failed_checks++;
            continue;
        }
        files++;
        memset(&opt, 0, sizeof opt);
        opt.include = test_include;
        opt.include_user = incdir;
        opt.target_machine = 100;            /* these programs were written for the ND-100 */
        src = planc_source_from_buffer(name, text, len);
        res = planc_analyse(src, &opt);
        unit = planc_lower(res);
        if (unit)
            as = nd500_emit(unit, NULL);
        if (!as) {
            /* refused, or in error: say why, with the first messages */
            printf("    %s: not compiled\n", name);
            d = planc_diagnostics(res, &ndiag);
            for (i = 0; i < ndiag; i++)
                if (d[i].severity == PLANC_SEV_ERROR && shown++ < 4)
                    printf("      %s:%u: %s\n", d[i].file, (unsigned)d[i].line, d[i].text);
            ptest_failed_checks++;
        } else
            compiled++;
        planc_free(res);
        planc_source_free(src);
        free(text);
        if (!as || !have_as) {
            free(as);
            continue;
        }
        base_name(name, base, sizeof base);
        snprintf(path, sizeof path, "%s/corpus_%s.s", PLANC_TEST_WORK_DIR, base);
        f = fopen(path, "wb");
        CHECK(f != NULL);
        if (f) {
            fputs(as, f);
            fclose(f);
            snprintf(cmd, sizeof cmd,
                     "nd500-as -o '%s/corpus_%s.o' '%s' > '%s/corpus_%s.log' 2>&1",
                     PLANC_TEST_WORK_DIR, base, path, PLANC_TEST_WORK_DIR, base);
            if (system(cmd) != 0) {
                char *log;
                size_t loglen;
                snprintf(path, sizeof path, "%s/corpus_%s.log", PLANC_TEST_WORK_DIR, base);
                log = test_read_file(path, &loglen);
                printf("    %s: nd500-as rejects our text:\n%.600s\n", name, log ? log : "");
                free(log);
                ptest_failed_checks++;
            } else
                assembled++;
        }
        free(as);
    }
    fclose(m);
    CHECK(files >= 19);
    CHECK_INT(compiled, files);
    if (!have_as)
        printf("    NOT RUN: nd500-as is not on the PATH - %d of %d corpus programs "
               "compiled, NONE was assembled\n", compiled, files);
    else
        CHECK_INT(assembled, files);
}

const ptest_case corpus_compile_cases[] = {
    { "corpus.compiles_and_assembles", t_corpus_compiles_and_assembles },
    { NULL, NULL }
};
