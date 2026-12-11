/*
 * test_main.c - runs every unit-test case. Usage:
 *     planc_unit_tests            run everything
 *     planc_unit_tests <text>     run the cases whose name contains <text>
 * Exit status 0 only if every case that ran passed.
 */
#include "ptest.h"

int ptest_failed_checks;

static const ptest_case *const tables[] = {
    lexer_cases,         lexer_oracle_cases, corpus_cases, corpus_compile_cases,
    parser_oracle_cases, diag_text_cases,    layout_cases, be_nd500_cases,
    jumps_nd500_cases,   macro_cases,        using_cases,  types_cases,
    symbols_cases,       order_cases,        stmt_cases,   realnum_cases, realnum100_cases, be_nd100_cases, be_c_cases, tree_cases, NULL};

int main(int argc, char **argv)
{
    const char *filter = argc > 1 ? argv[1] : NULL;
    int ran = 0;
    int failed = 0;
    int t;

    for (t = 0; tables[t]; t++)
    {
        const ptest_case *c;
        for (c = tables[t]; c->name; c++)
        {
            if (filter && !strstr(c->name, filter))
            {
                continue;
            }
            ptest_failed_checks = 0;
            c->fn();
            ran++;
            if (ptest_failed_checks)
            {
                failed++;
                printf("FAIL %s\n", c->name);
            }
        }
    }
    printf("%d cases, %d passed, %d failed\n", ran, ran - failed, failed);
    return failed ? 1 : 0;
}
