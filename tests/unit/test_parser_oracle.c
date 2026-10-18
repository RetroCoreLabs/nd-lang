/*
 * test_parser_oracle.c - the parser against what the real PLANC-500 G compiler said.
 *
 * tests/oracle/MANIFEST lists every probe program (path without ".PLNC", relative to
 * tests/oracle/). Beside each is NAME.diag with the real compiler's messages (written by
 * tools/oracle/run-probes.sh).
 *
 * Two things are compared for every probe:
 *   1. whether the program is in error. The real compiler: any "*** ERROR" line. Ours: any
 *      diagnostic of severity error. When the real compiler never finished (no summary
 *      line: it hung or read past the end of the file, see docs/measurements/) and printed
 *      no error before that, it gave no verdict, and nothing is compared for that probe.
 *   2. the source line of the first error, when both report one and the real compiler
 *      finished.
 * Message texts and follow-on errors are not compared HERE. This comment used to say they
 * "are not compared yet; that needs the checker phase ... PLAN.md carries it". They are
 * compared now, word for word, by the case diag_text (test_diag_text.c), with
 * tests/oracle/TEXT-OPEN naming the probes that may still differ and why (BUGS.md B1, B2).
 * This case stays as the coarser check that holds for EVERY probe, the ones in TEXT-OPEN
 * too: in error or not, and the line of the first error.
 *
 * Why "no verdict" is not a pass that hides something: a probe the real compiler never
 * finished (KW07 and the other redeclared words, MAC05, MAC24, DCL58 ...) has no summary
 * line, and what it would have said is not known. That is a fault of the real compiler
 * and ours does not copy it.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

static char *slurp(const char *path, size_t *len)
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

/* Returns the line of the first "*** ERROR" message, or 0. */
static int golden_first_error(const char *diag, int *finished)
{
    const char *p = diag;
    *finished = strstr(diag, "LINES COMPILED") != NULL;
    while (*p)
    {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[256];
        if (len >= sizeof line)
        {
            len = sizeof line - 1;
        }
        memcpy(line, p, len);
        line[len] = 0;
        if (strstr(line, "*** ERROR"))
        {
            return atoi(line);
        }
        if (!eol)
        {
            break;
        }
        p = eol + 1;
    }
    return 0;
}

static void check_probe(const char *name)
{
    char path[1024];
    char *text;
    char *diag;
    size_t text_len;
    size_t diag_len;
    size_t ndiag;
    size_t i;
    int want_line;
    int finished;
    int want_error;
    int got_line = 0;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;

    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, name);
    text = slurp(path, &text_len);
    snprintf(path, sizeof path, "%s/oracle/%s.diag", PLANC_TEST_DATA_DIR, name);
    diag = slurp(path, &diag_len);
    if (!text || !diag)
    {
        printf("    %s: cannot read the probe or its .diag\n", name);
        ptest_failed_checks++;
        free(text);
        free(diag);
        return;
    }
    want_line = golden_first_error(diag, &finished);
    want_error = want_line != 0;
    if (!finished && !want_error)
    { /* no verdict from the real compiler */
        free(text);
        free(diag);
        return;
    }

    src = planc_source_from_buffer(name, text, text_len);
    {
        /* $INCLUDE files of a probe lie beside it */
        planc_options opt;
        char dir[1024];
        char *slash;
        memset(&opt, 0, sizeof opt);
        snprintf(dir, sizeof dir, "%s/oracle/%s", PLANC_TEST_DATA_DIR, name);
        slash = strrchr(dir, '/');
        if (slash)
        {
            *slash = 0;
        }
        opt.include = test_include;
        opt.include_user = dir;
        res = planc_analyse(src, &opt);
    }
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
    {
        if (d[i].severity == PLANC_SEV_ERROR)
        {
            got_line = (int)d[i].global_line;
            break;
        }
    }
    if (want_error && !got_line)
    {
        printf("    %s: real compiler reports an error%s, we report none\n", name,
               finished ? "" : " (it never finished)");
        ptest_failed_checks++;
    }
    else if (!want_error && got_line)
    {
        printf("    %s: real compiler accepts it, we report line %d: %s\n", name, got_line,
               d[i].text);
        ptest_failed_checks++;
    }
    else if (want_line && finished && got_line != want_line)
    {
        printf("    %s: first error on line %d (%s), real compiler line %d\n", name, got_line,
               d[i].text, want_line);
        ptest_failed_checks++;
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    free(diag);
}

static void t_all_probes(void)
{
    char path[1024];
    char name[256];
    FILE *m;
    int n = 0;

    snprintf(path, sizeof path, "%s/oracle/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m)
    {
        return;
    }
    while (fgets(name, sizeof name, m))
    {
        name[strcspn(name, "\r\n")] = 0;
        if (name[0])
        {
            check_probe(name);
            n++;
        }
    }
    fclose(m);
    CHECK(n >= 100);
}

const ptest_case parser_oracle_cases[] = {
    {"parser_oracle.accept_reject_and_first_error_line", t_all_probes}, {NULL, NULL}};
