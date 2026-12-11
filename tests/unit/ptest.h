/*
 * ptest.h - the whole unit-test "framework": a list of named cases and two checks.
 * A failed check prints file, line and both values, and the case counts as failed.
 * The runner (test_main.c) returns non-zero if any case failed.
 */
#ifndef PTEST_H
#define PTEST_H

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef void (*ptest_fn)(void);
typedef struct
{
    const char *name;
    ptest_fn fn;
} ptest_case;

extern int ptest_failed_checks; /* in the case that is running */

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            ptest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

#define CHECK_INT(got, want)                                                                       \
    do                                                                                             \
    {                                                                                              \
        int64_t g_ = (int64_t)(got), w_ = (int64_t)(want);                                         \
        if (g_ != w_)                                                                              \
        {                                                                                          \
            printf("    %s:%d: %s = %" PRId64 ", want %" PRId64 "\n", __FILE__, __LINE__, #got,    \
                   g_, w_);                                                                        \
            ptest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

#define CHECK_STR(got, want)                                                                       \
    do                                                                                             \
    {                                                                                              \
        const char *g_ = (got), *w_ = (want);                                                      \
        if (strcmp(g_, w_) != 0)                                                                   \
        {                                                                                          \
            printf("    %s:%d: %s = \"%s\", want \"%s\"\n", __FILE__, __LINE__, #got, g_, w_);     \
            ptest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

/* Each test file exports one table, ended by a {NULL, NULL} entry. */
extern const ptest_case lexer_cases[];
extern const ptest_case be_c_cases[];
extern const ptest_case tree_cases[];
extern const ptest_case lexer_oracle_cases[];
extern const ptest_case corpus_cases[];
extern const ptest_case corpus_compile_cases[];
extern const ptest_case parser_oracle_cases[];
extern const ptest_case diag_text_cases[];
extern const ptest_case layout_cases[];
extern const ptest_case be_nd500_cases[];
extern const ptest_case be_nd100_cases[];
extern const ptest_case jumps_nd500_cases[];
extern const ptest_case macro_cases[];
extern const ptest_case using_cases[];
extern const ptest_case types_cases[];
extern const ptest_case symbols_cases[];
extern const ptest_case order_cases[];
extern const ptest_case stmt_cases[];
extern const ptest_case realnum_cases[];
extern const ptest_case realnum100_cases[];

/* test_files.c */
struct planc_source;
char *test_read_file(const char *path, size_t *len);
struct planc_source *test_include(void *user, const char *name);

#endif /* PTEST_H */
