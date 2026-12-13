/*
 * test_monlib.c - unit tests of src/planc/runtime/planc_monlib.c: the monitor call routines MON1,
 * MON2, MON3, MON11, MON16, MON43, MON50, MN113, MN120 (the ones with a working handler
 * in ndmonlib) and the refusal of the ones it has only a stub for (MON66, MON71, MN104).
 *
 * The caller is played by this file: it writes the parameters where the compiled code
 * of PLANC-500 puts them (R + 20 on, R = B.10B of its frame; four bytes for a value,
 * twelve for BYTES: address, lowest index, highest index), puts the in-value into W1,
 * and calls the routine with the frame of the caller - exactly what the C text of the
 * host back end does (docs/host/design.md section 3).
 *
 * Expected values come from: ND-60.117.5 appendix E 0.2 (what each routine takes and
 * gives), the manual SINTRAN III Monitor Calls ND-860228.2 (what the call does), and
 * the error code 90 decimal = 132B "no file opened with this number" (the same value
 * tests/host/test_mon_binding.c uses).
 */
#include "planc_mon_ndmon.h"
#include "planc_monlib.h"
#include "planc_rt.h"

#include <ndmon/mon.h>
#include <ndmon/mon_clock.h>
#include <ndmon/mon_config.h>

#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static int failures;
static int checks;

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

static char seen[4096];
static size_t nseen;

static void catch_byte(uint8_t byte)
{
    if (nseen + 1 < sizeof seen)
    {
        seen[nseen++] = (char)byte;
    }
    seen[nseen] = 0;
}

static void forget(void)
{
    planc_terminal_flush();
    nseen = 0;
    seen[0] = 0;
}

static const char *typed = "";

static int next_typed(void)
{
    if (!*typed)
    {
        return -1;
    }
    return (unsigned char)*typed++;
}

static jmp_buf back;
static char stopped[400];

static void on_stop(const char *why)
{
    snprintf(stopped, sizeof stopped, "%s", why);
    longjmp(back, 1);
}

#define MUST_STOP(statement)                                                                       \
    do                                                                                             \
    {                                                                                              \
        stopped[0] = 0;                                                                            \
        if (setjmp(back) == 0)                                                                     \
        {                                                                                          \
            statement;                                                                             \
            checks++;                                                                              \
            failures++;                                                                            \
            printf("FAILED line %d: the program was not stopped\n", __LINE__);                     \
        }                                                                                          \
    } while (0)

/* ---- the caller --------------------------------------------------------------------- */

static uint32_t area;
#define CALLER  (area)        /* the frame of the caller                      */
#define RFRAME  (area + 256u) /* R: where the parameters are put              */
#define CELL(i) (area + 4096u + (4u * (uint32_t)(i)))
#define TEXT    (area + 6000u)

/* The caller's side of a call: B.10B of its frame points at R, the parameters are
 * stored from R + 20 on by the test, the in-value is in W1. */
static void call(void (*routine)(uint32_t), uint32_t in_value)
{
    planc_st4(CALLER + 8u, RFRAME);
    planc_w1 = in_value;
    planc_k = 0;
    routine(CALLER);
}

/* Parameter number `i` (counted in words from 0) of the routine, where the routine
 * will read it. */
#define PARAM(i) (RFRAME + 20u + (4u * (uint32_t)(i)))

static void put_text(uint32_t at, const char *s)
{
    uint32_t i;
    for (i = 0; s[i]; i++)
    {
        planc_st1(at + i, (uint8_t)s[i]);
    }
}

/* ---- the tests ---------------------------------------------------------------------- */

/* MON2 sends the in-value, a byte, to the device; device 1 is the terminal. */
static void test_out_and_in(void)
{
    forget();
    planc_st4(PARAM(0), 1u); /* dev = 1                               */
    call(planc_p_MON2, 'Z');
    planc_terminal_flush();
    CHECK(planc_k == 0);
    CHECK(strcmp(seen, "Z") == 0);

    /* MON1 gives the byte typed, as its out-value (BYTE: the low 8 bits) */
    typed = "k";
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON1, 0u);
    CHECK(planc_k == 0);
    CHECK((planc_w1 & 0x7Fu) == 'k');
    CHECK(planc_w1 <= 0xFFu);

    /* a line feed from the host arrives as a carriage return, the ND line end key */
    typed = "\n";
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON1, 0u);
    CHECK((planc_w1 & 0x7Fu) == 0x0Du);
}

/* MON16: the terminal type of device 1; ndmonlib gives 0 when none was set, as SINTRAN III did
 * (ndmonlib 9175053, BUGS M24; it gave 6, DEC VT100, before; this test has no SINTRAN root, so no
 * DEVICES.JSON gives a start type)
 * (ndmonlib-review D13 described the old 6). MON17 sets it, MON16 gives what was set. */
static void test_terminal_type(void)
{
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON16, 0u);
    CHECK(planc_k == 0);
    CHECK(planc_w1 == 0u);

    planc_st4(PARAM(0), 1u);
    call(planc_p_MON17, 3u); /* the type is the in-value             */
    CHECK(planc_k == 0);
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON16, 0u);
    CHECK(planc_w1 == 3u);
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON17, 6u);
    CHECK(planc_k == 0);
}

/* MON11: basic time units, never negative; two readings do not go back. */
static void test_time(void)
{
    uint32_t first;
    call(planc_p_MON11, 0u);
    CHECK(planc_k == 0);
    first = planc_w1;
    CHECK(planc_s4(first) >= 0);
    call(planc_p_MON11, 0u);
    CHECK(planc_k == 0);
    CHECK(planc_w1 >= first);
}

/* MN113: the seven words of the date and time; the year is the full year (ndmonlib 113B,
 * "inferred, not proven"; the chat client relies on it). */
static void test_clock(void)
{
    uint32_t i;
    for (i = 0; i < 7u; i++)
    {
        planc_st4(CELL(10 + i), 0xFFFFFFFFu);
    }
    planc_st4(PARAM(0), CELL(10)); /* the array: address, lowest, highest  */
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), 6u);
    call(planc_p_MN113, 0u);
    CHECK(planc_k == 0);
    CHECK(planc_s4(planc_ld4(CELL(10 + 1))) >= 0 && planc_s4(planc_ld4(CELL(10 + 1))) <= 59);
    CHECK(planc_s4(planc_ld4(CELL(10 + 2))) >= 0 && planc_s4(planc_ld4(CELL(10 + 2))) <= 59);
    CHECK(planc_s4(planc_ld4(CELL(10 + 3))) >= 0 && planc_s4(planc_ld4(CELL(10 + 3))) <= 23);
    CHECK(planc_s4(planc_ld4(CELL(10 + 4))) >= 1 && planc_s4(planc_ld4(CELL(10 + 4))) <= 31);
    CHECK(planc_s4(planc_ld4(CELL(10 + 5))) >= 1 && planc_s4(planc_ld4(CELL(10 + 5))) <= 12);
    /* The year is the full year (four digits, not two): the host's year MON_DATE_YEARS_BACK (30)
     * years back, fixed, and never before MON_DATE_FIRST_YEAR (1982) (ndmonlib mon_clock.h, one
     * date rule; owner's decision 2026-12-02). 9 December 2026 is 9 December 1996. A test that
     * runs across midnight on 31 December can see the year change between the two readings. */
    {
        time_t now = time(NULL);
        const struct tm *host = localtime(&now); /* one thread: localtime's buffer is safe */
        int32_t year = planc_s4(planc_ld4(CELL(10 + 6)));
        int32_t want = 0;
        CHECK(host != NULL);
        if (host != NULL)
        {
            want = (int32_t)(host->tm_year + 1900) - MON_DATE_YEARS_BACK;
            if (want < MON_DATE_FIRST_YEAR)
            {
                want = MON_DATE_FIRST_YEAR;
            }
        }
        CHECK(year == want);
    }
}

/* MON3: the echo strategy of a terminal. -1 is "no echo" (the chat client). */
static void test_echo(void)
{
    planc_st4(PARAM(0), 1u);          /* dev                                  */
    planc_st4(PARAM(1), 0xFFFFFFFFu); /* mode -1                              */
    planc_st4(PARAM(2), CELL(20));    /* table: address, lowest, highest      */
    planc_st4(PARAM(3), 0u);
    planc_st4(PARAM(4), 31u);
    call(planc_p_MON3, 0u);
    CHECK(planc_k == 0);
    planc_st4(PARAM(1), 0u); /* back to full echo                    */
    call(planc_p_MON3, 0u);
    CHECK(planc_k == 0);
}

/* MON50, MN120, MON43 and an error: a file made in the test root, a block written to
 * it, closed, and a close of a number that is not open. */
static void test_file(void)
{
    char path[600];
    FILE *f;
    char back_[16];
    size_t got = 0;

    mon_config_set_sintran_root(MON_TEST_ROOT);
    mon_config_set_current_user("GUEST");
    snprintf(path, sizeof path, "%s/GUEST/MONLIB.DATA", MON_TEST_ROOT);
    remove(path);

    /* MON50(file, default, code): the name in quotes makes the file; the code 4 is
     * "sequential read or write"; the out-value is the file number (64 to 127) */
    put_text(TEXT, "\"MONLIB\"");
    put_text(TEXT + 16u, "DATA");
    planc_st4(PARAM(0), TEXT); /* file:    address, lowest, highest    */
    planc_st4(PARAM(1), 0u);
    planc_st4(PARAM(2), 7u);
    planc_st4(PARAM(3), TEXT + 16u); /* default: address, lowest, highest    */
    planc_st4(PARAM(4), 0u);
    planc_st4(PARAM(5), 3u);
    planc_st4(PARAM(6), 4u); /* code                                 */
    call(planc_p_MON50, 0u);
    CHECK(planc_k == 0);
    CHECK(planc_w1 >= 64u && planc_w1 <= 127u);
    {
        uint32_t file = planc_w1;
        /* MON2 writes a byte to the file; MON43 closes it */
        planc_st4(PARAM(0), file);
        call(planc_p_MON2, 'x');
        CHECK(planc_k == 0);
        planc_st4(PARAM(0), file);
        call(planc_p_MON2, 'y');
        CHECK(planc_k == 0);
        planc_st4(PARAM(0), file);
        call(planc_p_MON43, 0u);
        CHECK(planc_k == 0);
        /* the number is not open any more: the normal return, as SINTRAN III gives from the
         * ND-500 (tests/moncall M43 cases 01 and 09, and tests/oracle/filelib H03 and H09 run
         * under SINTRAN III; ndmonlib BUGS.md M15) */
        planc_st4(PARAM(0), file);
        call(planc_p_MON43, 0u);
        CHECK(planc_k == 0);
    }
    f = fopen(path, "rb");
    CHECK(f != NULL);
    if (f)
    {
        got = fread(back_, 1, sizeof back_, f);
        fclose(f);
    }
    CHECK(got == 2u);
    CHECK(got == 2u && back_[0] == 'x' && back_[1] == 'y');
    remove(path);
}

/* MON71 and MON72: ndmonlib has handlers ("in progress") for 71B and 72B. */
static void test_escape(void)
{
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON71, 0u);
    CHECK(planc_k == 0);
    planc_st4(PARAM(0), 1u);
    call(planc_p_MON72, 0u);
    CHECK(planc_k == 0);
}

/* What ndmonlib cannot answer as SINTRAN III does stops the program, with the name of the
 * call. The routines must not answer with a made-up value. (66B is answered since ndmonlib
 * 430df6d, BUGS.md M7 there; tests/host/test_mon_binding.c test_counts_waiting holds it.) */
static void test_stubs_stop(void)
{
    /* 104B SuspendProgram with 50 basic time units waits a second and returns, as SINTRAN III
     * did (probe G104, ndmonlib 70e0f63); unit type 0 stopped the program there (ERROR 12
     * ILLEGAL TIME PARAMETER), which ndmonlib does not model and stops by name. */
    planc_st4(PARAM(0), 50u);
    planc_st4(PARAM(1), 1u);
    call(planc_p_MN104, 0u);
    CHECK(planc_k == 0);
    planc_st4(PARAM(0), 1u);
    planc_st4(PARAM(1), 0u);
    MUST_STOP(call(planc_p_MN104, 0u));
}

int main(void)
{
    planc_mon_stop_hook(on_stop);
    planc_start();
    planc_terminal_sink(catch_byte);
    planc_mon_input_hook(next_typed);
    area = planc_place(8192u);
    planc_tos = area + 4000u;
    planc_mon_start();

    test_out_and_in();
    test_terminal_type();
    test_time();
    test_clock();
    test_echo();
    test_escape();
    test_file();
    test_stubs_stop();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
