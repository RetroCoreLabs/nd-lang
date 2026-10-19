/*
 * test_corpus.c - runs the front end over real PLANC programs.
 *
 * tests/corpus/MANIFEST lists the files, one per line, relative to tests/corpus/. The
 * programs under ndinsight/ were written for and compiled by the real ND compilers
 * (PLANC-100 and PLANC-500), so a diagnostic from a phase that is finished is a defect
 * in that phase.
 *
 * Two cases: the lexer alone (no lexer diagnostic, no unknown operator), and the whole
 * front end (no error). This comment used to say "Today the finished phase is the lexer";
 * the parser and its checks run over the corpus too since then (t_corpus_parses_clean).
 *
 * The whole front end is run with the ND-100 as target machine, because the programs were
 * written for PLANC-100. That matters for one program: SPLITB imports an array without
 * bounds, which both real compilers refuse with ARRAY BOUNDS MISSING (PLANC-100 F measured
 * 2026-10-19 on the file itself, line 26). Here exactly that one message is expected for
 * it; the ND-500 side of the same rule - exactly that message, no code - is held by
 * test_corpus_compile.c.
 *
 * ndinsight/CHATXMS.PLNC is in the folder and not in the MANIFEST: it is a fragment that
 * uses a type from another file, and the real compiler refuses it too
 * (tests/corpus/README.md).
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

static char *read_all(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    int64_t n;
    if (!f)
    {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n)
    {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf)
    {
        buf[n] = 0;
        *len = (size_t)n;
    }
    return buf;
}

static void t_corpus_lexes_clean(void)
{
    char path[1024];
    char name[512];
    FILE *m;
    int files = 0;

    sprintf(path, "%s/corpus/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
    {
        return;
    }
    while (fgets(name, sizeof name, m))
    {
        char *text;
        size_t len;
        size_t ndiag;
        size_t i;
        planc_source *src;
        planc_result *res;
        const planc_diag *d;

        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
        {
            continue;
        }
        sprintf(path, "%s/corpus/%s", PLANC_TEST_DATA_DIR, name);
        text = read_all(path, &len);
        if (!text)
        {
            printf("    cannot read %s\n", name);
            ptest_failed_checks++;
            continue;
        }
        files++;
        src = planc_source_from_buffer(name, text, len);
        {
            planc_options opt;
            memset(&opt, 0, sizeof opt);
            opt.lexer_only = 1;
            res = planc_analyse(src, &opt);
        }
        d = planc_diagnostics(res, &ndiag);
        for (i = 0; i < ndiag && i < 5; i++)
        {
            printf("    %s:%u:%u: %s\n", name, (unsigned)d[i].line, (unsigned)d[i].column,
                   d[i].text);
            ptest_failed_checks++;
        }
        if (ndiag > 5)
        {
            printf("    %s: ... %u diagnostics in all\n", name, (unsigned)ndiag);
        }
        {
            /* A run of punctuation the lexer does not know is not a lexer diagnostic (the
             * parser reports it), so it is counted here: a compiled program has none. */
            size_t ntok;
            size_t k;
            const planc_token *t = planc_tokens(res, &ntok);
            for (k = 0; k < ntok; k++)
            {
                if (t[k].kind == PLANC_TOK_OP && t[k].sub == PLANC_OP_UNKNOWN)
                {
                    printf("    %s:%u:%u: unknown operator \"%s\"\n", name, (unsigned)t[k].line,
                           (unsigned)t[k].column, t[k].text);
                    ptest_failed_checks++;
                }
            }
        }
        planc_free(res);
        planc_source_free(src);
        free(text);
    }
    fclose(m);
    CHECK(files >= 19);
}


/* The whole front end over the corpus. The $INCLUDE files the programs name are in
 * tests/corpus/include/. These programs compiled with the real compilers, so every ERROR
 * here is a defect of ours - or a difference between the compiler versions, which then has
 * to be named in BUGS.md. Warnings are not counted: the real compilers give some too. */
static void t_corpus_parses_clean(void)
{
    char path[1024];
    char name[512];
    char incdir[1024];
    FILE *m;
    int files = 0;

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
        size_t len;
        size_t ndiag;
        size_t i;
        size_t shown = 0;
        size_t errors = 0;
        planc_source *src;
        planc_result *res;
        const planc_diag *d;
        planc_options opt;
        int splitb_seen = 0;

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
        opt.target_machine = 100; /* these programs were written for the ND-100 */
        src = planc_source_from_buffer(name, text, len);
        res = planc_analyse(src, &opt);
        d = planc_diagnostics(res, &ndiag);
        for (i = 0; i < ndiag; i++)
        {
            if (d[i].severity != PLANC_SEV_ERROR)
            {
                continue;
            }
            /* SPLITB has its one error on both machines: the real PLANC-100 F gives
             * ARRAY BOUNDS MISSING "SHRTXT" on its line 26 (measured 2026-10-19 on the
             * file as it is, and by probe BE34 of tests/oracle100-fe) */
            if (strstr(name, "SPLITB.PLNC") != NULL && d[i].line == 26 &&
                strstr(d[i].text, "ARRAY BOUNDS MISSING \"SHRTXT\"") != NULL)
            {
                splitb_seen++;
                continue;
            }
            errors++;
            if (shown++ < 3)
            {
                printf("    %s: %s:%u:%u: %s\n", name, d[i].file, (unsigned)d[i].line,
                       (unsigned)d[i].column, d[i].text);
            }
        }
        CHECK(strstr(name, "SPLITB.PLNC") == NULL || splitb_seen == 1);
        if (errors)
        {
            printf("    %s: %u errors\n", name, (unsigned)errors);
            ptest_failed_checks++;
        }
        planc_free(res);
        planc_source_free(src);
        free(text);
    }
    fclose(m);
    CHECK(files >= 19);
}

const ptest_case corpus_cases[] = {{"corpus.lexes_clean", t_corpus_lexes_clean},
                                   {"corpus.parses_clean", t_corpus_parses_clean},
                                   {NULL, NULL}};
