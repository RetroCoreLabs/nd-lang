/*
 * test_diag_text.c - our messages against the real compiler's, word for word.
 *
 * For every probe in tests/oracle/MANIFEST whose .diag ends with the summary line (the
 * real compiler finished), the list of our diagnostics that carry the compiler's own text
 * must equal the real list: same order, same line number, same severity, same text.
 * A real line looks like
 *        8/MAIN  *** ERROR   - ILLEGAL CHARACTER
 *       12     (8)/MAIN  *** ERROR   - ILLEGAL CHARACTER      (after an $INCLUDE)
 * The "/ROUTINE" part and the "(n)" part are not compared yet.
 *
 * Probes that do not match yet are listed by name in tests/oracle/TEXT-OPEN, each with the
 * reason; a probe named there is skipped, and the test FAILS if such a probe starts to
 * match, so the list cannot go stale. Everything else must match.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

static int is_open(const char *open_list, const char *name)
{
    const char *p = open_list;
    size_t n = strlen(name);
    while (p && *p) {
        if (strncmp(p, name, n) == 0 && (p[n] == ' ' || p[n] == '\n' || p[n] == '\r' || !p[n]))
            return 1;
        p = strchr(p, '\n');
        if (p)
            p++;
    }
    return 0;
}

/* Renders one real message line as "line S text" (S = E or W). Returns 0 for other lines. */
static int golden_line(const char *line, char *out, size_t cap)
{
    const char *stars = strstr(line, "*** ");
    const char *dash;
    if (!stars)
        return 0;
    dash = strstr(stars, " - ");
    if (!dash)
        return 0;
    snprintf(out, cap, "%d %c %s", atoi(line), stars[4] == 'E' ? 'E' : 'W', dash + 3);
    return 1;
}

static int compare_probe(const char *name, int report)
{
    char path[1024], dir[1024], want[256], got[256];
    char *text, *diag, *slash;
    size_t text_len, diag_len, ndiag, i = 0;
    planc_source *src;
    planc_result *res;
    const planc_diag *d;
    planc_options opt;
    const char *p;
    int same = 1;

    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, name);
    text = test_read_file(path, &text_len);
    snprintf(path, sizeof path, "%s/oracle/%s.diag", PLANC_TEST_DATA_DIR, name);
    diag = test_read_file(path, &diag_len);
    if (!text || !diag) {
        free(text);
        free(diag);
        return -1;
    }
    if (!strstr(diag, "LINES COMPILED")) {       /* the real compiler never finished */
        free(text);
        free(diag);
        return -1;
    }
    memset(&opt, 0, sizeof opt);
    snprintf(dir, sizeof dir, "%s/oracle/%s", PLANC_TEST_DATA_DIR, name);
    slash = strrchr(dir, '/');
    if (slash)
        *slash = 0;
    opt.include = test_include;
    opt.include_user = dir;
    src = planc_source_from_buffer(name, text, text_len);
    res = planc_analyse(src, &opt);
    d = planc_diagnostics(res, &ndiag);

    for (p = diag; *p;) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[256];
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        if (golden_line(line, want, sizeof want)) {
            while (i < ndiag && !d[i].from_compiler)
                i++;
            if (i < ndiag)
                snprintf(got, sizeof got, "%u %c %s", (unsigned)d[i].global_line,
                         d[i].severity == PLANC_SEV_ERROR ? 'E' : 'W', d[i].text);
            else
                strcpy(got, "(nothing)");
            if (strcmp(got, want) != 0) {
                if (report && same)
                    printf("    %s: real \"%s\"\n    %*s  ours \"%s\"\n", name, want,
                           (int)strlen(name), "", got);
                same = 0;
            }
            if (i < ndiag)
                i++;
        }
        if (!eol)
            break;
        p = eol + 1;
    }
    while (i < ndiag && !d[i].from_compiler)
        i++;
    if (i < ndiag) {
        if (report && same)
            printf("    %s: we report one more: \"%u %s\"\n", name,
                   (unsigned)d[i].global_line, d[i].text);
        same = 0;
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
    free(diag);
    return same;
}

static void t_texts_match(void)
{
    char path[1024], name[256];
    char *open_list;
    size_t open_len;
    FILE *m;
    int compared = 0, open = 0;

    snprintf(path, sizeof path, "%s/oracle/TEXT-OPEN", PLANC_TEST_DATA_DIR);
    open_list = test_read_file(path, &open_len);
    CHECK(open_list != NULL);
    snprintf(path, sizeof path, "%s/oracle/MANIFEST", PLANC_TEST_DATA_DIR);
    m = fopen(path, "r");
    CHECK(m != NULL);
    if (!m || !open_list) {
        free(open_list);
        return;
    }
    while (fgets(name, sizeof name, m)) {
        int listed, same;
        name[strcspn(name, "\r\n")] = 0;
        if (!name[0])
            continue;
        listed = is_open(open_list, name);
        same = compare_probe(name, !listed);
        if (same < 0)
            continue;
        if (listed) {
            open++;
            if (same) {
                printf("    %s matches now: take it out of tests/oracle/TEXT-OPEN\n", name);
                ptest_failed_checks++;
            }
        } else {
            compared++;
            if (!same)
                ptest_failed_checks++;
        }
    }
    fclose(m);
    free(open_list);
    printf("    message texts: %d probes match word for word, %d still open\n", compared, open);
    CHECK(compared >= 50);
}

const ptest_case diag_text_cases[] = {
    { "diag_text.messages_match_planc500_word_for_word", t_texts_match },
    { NULL, NULL }
};
