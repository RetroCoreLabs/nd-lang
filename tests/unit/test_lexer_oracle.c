/*
 * test_lexer_oracle.c - the lexer against what the real PLANC-500 G compiler said.
 *
 * tests/oracle/lex/LEXnn.PLNC are the probe programs; LEXnn.diag next to each holds the
 * messages the real compiler printed for it (taken from the oracle harness, see
 * tools/oracle/README.md). Of those messages the lexer owns exactly one: ILLEGAL CHARACTER.
 * For every probe the source lines on which the real compiler reported it must be the
 * lines on which our lexer reports it.
 *
 * One rule of comparison, and why: when the real compiler meets four ILLEGAL CHARACTER
 * errors with no good statement between them it stops printing and reads the rest of the
 * file without a summary line (measured: probes LEX48, LEX65, LEX66). In that case its list
 * is cut short, so ours must BEGIN with it; when the summary line is there, the lists must
 * be equal.
 *
 * This test runs the lexer alone (lexer_only), so the limit on chained errors
 * (planc_options.max_chained_illegal_characters, counted by the parser) plays no part
 * here: our list is always the full one. That the list is CUT like the real compiler's
 * with the limit 4, and not cut without it, is tested in test_diag_text.c (the
 * diag_text.chain_* cases). The decision behind the limit: PLAN.md, "Decided by Ronny",
 * item 2.
 *
 * Only the LINE of each message is compared here. What the real compiler reports AFTER a
 * malformed token is not: that is BUGS.md B1.
 *
 * PLANC_TEST_DATA_DIR is set by the build to the tests/ directory of the checkout.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

#define MAX_LINES 64

static char *read_file(const char *path, size_t *len)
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

/* Collects the line numbers of the ILLEGAL CHARACTER messages in a .diag file.
 * A message line looks like "      8/MAIN  *** ERROR   - ILLEGAL CHARACTER". */
static int golden_lines(const char *diag, int *lines, int *complete)
{
    int n = 0;
    const char *p = diag;
    *complete = strstr(diag, "LINES COMPILED") != NULL;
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
        if (strstr(line, "- ILLEGAL CHARACTER") && n < MAX_LINES)
        {
            lines[n++] = atoi(line);
        }
        if (!eol)
        {
            break;
        }
        p = eol + 1;
    }
    return n;
}

static void check_probe(int number)
{
    char path[1024];
    char *text;
    char *diag;
    size_t text_len;
    size_t diag_len;
    size_t ndiag;
    size_t i;
    int want[MAX_LINES];
    int got[MAX_LINES];
    int nwant;
    int ngot = 0;
    int complete;
    int k;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;

    sprintf(path, "%s/oracle/lex/LEX%02d.PLNC", PLANC_TEST_DATA_DIR, number);
    text = read_file(path, &text_len);
    sprintf(path, "%s/oracle/lex/LEX%02d.diag", PLANC_TEST_DATA_DIR, number);
    diag = read_file(path, &diag_len);
    if (!text || !diag)
    {
        printf("    probe LEX%02d: cannot read %s\n", number, path);
        ptest_failed_checks++;
        free(text);
        free(diag);
        return;
    }
    nwant = golden_lines(diag, want, &complete);

    src = planc_source_from_buffer(path, text, text_len);
    {
        planc_options opt;
        memset(&opt, 0, sizeof opt);
        opt.lexer_only = 1;
        res = planc_analyse(src, &opt);
    }
    d = planc_diagnostics(res, &ndiag);
    for (i = 0; i < ndiag; i++)
    {
        if (d[i].id == PLANC_D_ILLEGAL_CHARACTER && ngot < MAX_LINES)
        {
            got[ngot++] = (int)d[i].line;
        }
    }

    if (complete ? ngot != nwant : ngot < nwant)
    {
        printf("    probe LEX%02d: %d ILLEGAL CHARACTER, real compiler %d%s\n", number, ngot, nwant,
               complete ? "" : " before it gave up");
        ptest_failed_checks++;
    }
    for (k = 0; k < nwant && k < ngot; k++)
    {
        if (got[k] != want[k])
        {
            printf("    probe LEX%02d: ILLEGAL CHARACTER on line %d, real compiler line %d\n",
                   number, got[k], want[k]);
            ptest_failed_checks++;
        }
    }

    planc_free(res);
    planc_source_free(src);
    free(text);
    free(diag);
}

/* The probes LEX01 to LEX70 in tests/oracle/lex/. A probe added there with a higher
 * number is NOT checked by this test until the number here is raised; a number that has
 * no file fails the test ("cannot read"). */
#define PROBE_COUNT 70

static void t_all_probes(void)
{
    int n;
    for (n = 1; n <= PROBE_COUNT; n++)
    {
        check_probe(n);
    }
}

const ptest_case lexer_oracle_cases[] = {
    {"lexer_oracle.illegal_character_lines_match_planc500", t_all_probes}, {NULL, NULL}};
