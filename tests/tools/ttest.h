/*
 * ttest.h - the unit-test "framework" of the tools: a list of named cases and three
 * checks, the same shape as tests/unit/ptest.h. A failed check prints file, line and
 * both values, and the case counts as failed. The runner (test_main.c) returns
 * non-zero if any case failed.
 */
#ifndef TTEST_H
#define TTEST_H

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*ttest_fn)(void);
typedef struct
{
    const char *name;
    ttest_fn fn;
} ttest_case;

extern int ttest_failed_checks; /* in the case that is running */

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            ttest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

#define CHECK_INT(got, want)                                                                       \
    do                                                                                             \
    {                                                                                              \
        int64_t g_ = (int64_t)(got);                                                               \
        int64_t w_ = (int64_t)(want);                                                              \
        if (g_ != w_)                                                                              \
        {                                                                                          \
            printf("    %s:%d: %s = %" PRId64 ", want %" PRId64 "\n", __FILE__, __LINE__, #got,    \
                   g_, w_);                                                                        \
            ttest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

/* A NULL on either side is a failure, printed as "(null)". */
#define CHECK_STR(got, want)                                                                       \
    do                                                                                             \
    {                                                                                              \
        const char *g_ = (got), *w_ = (want);                                                      \
        if (g_ == NULL || w_ == NULL || strcmp(g_, w_) != 0)                                       \
        {                                                                                          \
            printf("    %s:%d: %s = \"%s\", want \"%s\"\n", __FILE__, __LINE__, #got,              \
                   g_ ? g_ : "(null)", w_ ? w_ : "(null)");                                        \
            ttest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

/* Each test file exports one table, ended by a {NULL, NULL} entry. */
extern const ttest_case json_cases[];
extern const ttest_case lint_cases[];
extern const ttest_case frame_cases[];
extern const ttest_case lsp_cases[];

#endif /* TTEST_H */
