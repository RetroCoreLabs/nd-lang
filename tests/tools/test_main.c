/*
 * test_main.c - runs every unit-test case of the tools (linter, language server). Usage:
 *     tools_unit_tests            run everything
 *     tools_unit_tests <text>     run the cases whose name contains <text>
 * Exit status 0 only if every case that ran passed.
 */
#include "ttest.h"

int ttest_failed_checks;

static const ttest_case *const tables[] = {json_cases, lint_cases, frame_cases, lsp_cases, NULL};

int main(int argc, char **argv)
{
    const char *filter = argc > 1 ? argv[1] : NULL;
    int ran = 0;
    int failed = 0;
    int t;

    for (t = 0; tables[t]; t++)
    {
        const ttest_case *c;
        for (c = tables[t]; c->name; c++)
        {
            if (filter && !strstr(c->name, filter))
            {
                continue;
            }
            ttest_failed_checks = 0;
            c->fn();
            ran++;
            if (ttest_failed_checks)
            {
                failed++;
                printf("FAIL %s\n", c->name);
            }
        }
    }
    printf("%d cases, %d passed, %d failed\n", ran, ran - failed, failed);
    return failed ? 1 : 0;
}
