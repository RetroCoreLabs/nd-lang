/*
 * test_realnum100.c - the REAL literal of PLANC-100 F (src/planc/fe/realnum100.c) against the words the
 * real compiler wrote. Every row of realnum100_table.inc is a measurement: the DATA words of a
 * REAL start value in the object the real PLANC-100 F made for tests/oracle100 RJ01, RJ02, RK03
 * and RK04 (docs/measurements/real-nd100-2026-10-19.md). None is worked out by the code under
 * test.
 */
#include <string.h>

#include "ptest.h"
#include "realnum100.h"

typedef struct
{
    const char *probe;
    const char *text;
    uint16_t w0;
    uint16_t w1;
    uint16_t w2;
} row;

static const row rows[] = {
#include "realnum100_table.inc"
};

/* The literals where the real compiler's object is wrong (a divisor of 10^77 or more gives zero,
 * a value from 2^255 up loses its exponent): the routine must refuse them, not copy the words. */
static int real_compiler_is_wrong(const char *text)
{
    static const char *const bad[] = {"7.0E-76", "7.0E76", "9.9E76", "1.0E-76", "9.9E-76"};
    size_t i;
    for (i = 0; i < sizeof bad / sizeof bad[0]; i++)
    {
        if (strcmp(text, bad[i]) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static void literal_words_equal_the_real_compilers(void)
{
    size_t i;
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        uint16_t w[3] = {1, 1, 1};
        const char *text = rows[i].text;
        int neg = text[0] == '-';
        int r;
        if (neg)
        {
            text++;
        }
        r = nd100_real_words(text, neg, w);
        if (real_compiler_is_wrong(rows[i].text))
        {
            CHECK(r == -1);
            continue;
        }
        CHECK(r == 1);
        CHECK(w[0] == rows[i].w0);
        CHECK(w[1] == rows[i].w1);
        CHECK(w[2] == rows[i].w2);
    }
}

typedef struct
{
    const char *probe;
    const char *text;
    uint16_t w[4];
    int expect; /* 1: the words; -1: the routine refuses the text */
} wide_row;

static const wide_row wide_rows[] = {
#include "realnum100_wide_table.inc"
};

static void four_words_equal_the_real_compilers(void)
{
    size_t i;
    for (i = 0; i < sizeof wide_rows / sizeof wide_rows[0]; i++)
    {
        uint16_t w[4] = {1, 1, 1, 1};
        const char *text = wide_rows[i].text;
        int neg = text[0] == '-';
        int r;
        if (neg)
        {
            text++;
        }
        r = nd100_real_wide(text, neg, w);
        CHECK(r == wide_rows[i].expect);
        if (wide_rows[i].expect == 1)
        {
            CHECK(w[0] == wide_rows[i].w[0]);
            CHECK(w[1] == wide_rows[i].w[1]);
            CHECK(w[2] == wide_rows[i].w[2]);
            CHECK(w[3] == wide_rows[i].w[3]);
        }
    }
}

typedef struct
{
    const char *a;
    const char *b;
    uint16_t w[4];
} mul_row;

static const mul_row mul_rows[] = {
#include "realnum100_mul_table.inc"
};

/* a * b of two literals: nd100_real_fold gives the words the real compiler put in the list,
 * all 732 measured products (the * rule, real-nd100-fold-2026-10-21.md section 5) */
static void the_fold_of_a_product_equals_the_real_compilers(void)
{
    size_t i;
    for (i = 0; i < sizeof mul_rows / sizeof mul_rows[0]; i++)
    {
        uint16_t a[4];
        uint16_t b[4];
        uint16_t r[4] = {1, 1, 1, 1};
        CHECK(nd100_real_wide(mul_rows[i].a, 0, a) == 1);
        CHECK(nd100_real_wide(mul_rows[i].b, 0, b) == 1);
        CHECK(nd100_real_fold('*', a, b, r) == 1);
        CHECK(r[0] == mul_rows[i].w[0]);
        CHECK(r[1] == mul_rows[i].w[1]);
        CHECK(r[2] == mul_rows[i].w[2]);
        CHECK(r[3] == mul_rows[i].w[3]);
    }
}

static void texts_it_cannot_read(void)
{
    uint16_t w[3];
    CHECK(nd100_real_words("", 0, w) == 0);
    CHECK(nd100_real_words("1.2.3", 0, w) == 0);
    CHECK(nd100_real_words("1E", 0, w) == 0);
    CHECK(nd100_real_words("1X", 0, w) == 0);
}

const ptest_case realnum100_cases[] = {
    {"realnum100: literal words equal the real PLANC-100 F's",
     literal_words_equal_the_real_compilers},
    {"realnum100: the four words of OUTPUT equal the real PLANC-100 F's",
     four_words_equal_the_real_compilers},
    {"realnum100: the fold of a product of two literals equals the real PLANC-100 F's",
     the_fold_of_a_product_equals_the_real_compilers},
    {"realnum100: a text it cannot read", texts_it_cannot_read},
    {NULL, NULL}};
