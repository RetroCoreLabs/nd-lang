/*
 * test_real_ieee.c - unit tests of REAL as IEEE (src/planc/runtime/planc_real_ieee.inc): the runtime's
 * planc_real.c built with -DPLANC_REAL_IEEE, on its own (tests/host/CMakeLists.txt, test
 * host_unit_real_ieee). The ND-exact forms are tested by test_real.c in the default build.
 *
 * planc_stop is this file's: it records the message and jumps back, so that a stop by name
 * can be checked.
 */
#include "planc_rt.h"

#include <setjmp.h>
#include <stdio.h>
#include <string.h>

static int checks;
static int failures;
static jmp_buf back;
static char stopped[400];

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("FAILED line %d: %s\n", __LINE__, #cond);                                       \
        }                                                                                          \
    } while (0)

void planc_stop(const char *why)
{
    snprintf(stopped, sizeof stopped, "%s", why);
    longjmp(back, 1);
}

/* Checks that `call` stops the program with a message that holds `part`. */
#define CHECK_STOPS(call, part)                                                                    \
    do                                                                                             \
    {                                                                                              \
        stopped[0] = '\0';                                                                         \
        if (setjmp(back) == 0)                                                                     \
        {                                                                                          \
            (void)(call);                                                                          \
            CHECK(!"it did not stop: " #call);                                                     \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            CHECK(strstr(stopped, part) != NULL);                                                  \
        }                                                                                          \
    } while (0)

static uint32_t fb(float f)
{
    uint32_t w;
    memcpy(&w, &f, sizeof w);
    return w;
}

static uint64_t db(double d)
{
    uint64_t w;
    memcpy(&w, &d, sizeof w);
    return w;
}

static void test_single(void)
{
    CHECK(planc_f_add(fb(1.5f), fb(2.25f)) == fb(3.75f));
    CHECK(planc_f_sub(fb(1.0f), fb(0.25f)) == fb(0.75f));
    CHECK(planc_f_mul(fb(0.1f), fb(3.0f)) == fb(0.1f * 3.0f));
    CHECK(planc_f_div(fb(1.0f), fb(3.0f)) == fb(1.0f / 3.0f));
    CHECK(planc_f_div(fb(1.0f), fb(0.0f)) == 0x7F800000u); /* an infinity, as on the PC */
    CHECK(planc_f_neg(fb(2.0f)) == fb(-2.0f) && planc_f_abs(fb(-2.0f)) == fb(2.0f));
    CHECK(planc_f_cmp(fb(1.0f), fb(2.0f)) < 0 && planc_f_cmp(fb(-0.0f), fb(0.0f)) == 0);
    CHECK(planc_f_from_int(4, 16777217u) == fb(16777216.0f)); /* rounded to nearest even */
    CHECK(planc_f_from_int(1, 0xFFu) == fb(-1.0f));
    CHECK(planc_f_to_int(4, fb(-2.75f)) == (uint32_t)-2); /* the fraction dropped */
    CHECK(planc_f_to_int(1, fb(-3.5f)) == 0xFDu);
    CHECK_STOPS(planc_f_to_int(4, fb(3e9f)), "does not fit the INTEGER");
    CHECK_STOPS(planc_f_to_int(1, fb(200.0f)), "does not fit the INTEGER");
    CHECK_STOPS(planc_f_cmp(0x7FC00000u, fb(1.0f)), "not a number");
    CHECK(planc_f_axi(fb(2.0f), 10) == fb(1024.0f) && planc_f_axi(fb(2.0f), -2) == fb(0.25f));
    CHECK(planc_f_axi(fb(5.0f), 0) == fb(1.0f));
}

static void test_double(void)
{
    CHECK(planc_d_add(db(0.1), db(0.2)) == db(0.1 + 0.2));
    CHECK(planc_d_div(db(10.0), db(3.0)) == db(10.0 / 3.0));
    CHECK(planc_d_from_int(4, 0x80000000u) == db(-2147483648.0));
    CHECK(planc_d_to_int(4, db(-2147483648.9)) == 0x80000000u);
    CHECK_STOPS(planc_d_to_int(4, db(2147483648.0)), "does not fit the INTEGER");
    CHECK(planc_d_from_f(fb(0.1f)) == db((double)0.1f));
    CHECK(planc_d_to_f(db(0.1)) == fb(0.1f));
    CHECK(planc_d_cmp(db(2.0), db(1.0)) > 0);
    CHECK(planc_d_axi(db(2.0), 10) == db(1024.0) && planc_d_axi(db(2.0), -2) == db(0.25));
    CHECK(planc_d_axi(db(1.5), 2) == db(2.25) && planc_d_axi(db(5.0), 0) == db(1.0));
}

static void test_edges(void)
{
    /* constants: the compiler writes ND bits (1.0 is 40400000, 7.2.5) */
    CHECK(planc_f_k(0x40400000u) == fb(1.0f));
    CHECK(planc_d_k(planc_fx_from_int(-3, 1, 0)) == db(-3.0));
    CHECK_STOPS(planc_f_k(0x7FC00000u), "outside the normal range");
    /* output: the IEEE single as the ND double, exactly; an infinity stops */
    CHECK(planc_real_out_value(fb(-5.0f)) == planc_fx_from_int(-5, 1, 0));
    CHECK_STOPS(planc_real_out_value(0x7F800000u), "infinity");
    /* input: the ND double read as the IEEE single, rounded once */
    CHECK(planc_real_in_value(planc_fx_from_int(16777219, 1, 0)) == fb(16777220.0f));
}

int main(void)
{
    test_single();
    test_double();
    test_edges();
    printf("%d checks, %d failed\n", checks, failures);
    return failures != 0;
}
