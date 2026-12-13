/*
 * test_monx.c - unit tests of src/planc/runtime/planc_monx.c: the host handlers for monitor calls
 * 36B NoWaitSwitch, 66B InBufferSpace, 214B GetUserName, 267B TimeOut and 307B
 * TerminalNoWait. They are tested THROUGH #MON_P (planc_mon_call), the way a PLANC
 * program reaches them with MONITOR_CALL, so that what #MON_P hands over (how many
 * parameters, where W1 goes) is part of what is tested.
 *
 * Expected values: the manual SINTRAN III Monitor Calls ND-860228.2 for each call
 * (quoted in planc_monx.c), and for 214B the string as the real client printed it,
 * "SYSTEM" (docs/chat/status.md 5.5).
 */
#include "planc_mon_ndmon.h"
#include "planc_rt.h"
#include "planc_term.h"

#include <ndmon/mon.h>
#include <ndmon/mon_config.h>

#include <stdio.h>
#include <string.h>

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

/* The terminal: bytes the test "types", asked by planc_term. */
static const char *typed = "";
static int typed_at;

static int term_next(void)
{
    if (!typed[typed_at])
    {
        return -1;
    }
    return (unsigned char)typed[typed_at++];
}

static int term_pending(void)
{
    return (int)strlen(typed) - typed_at;
}

static uint32_t area;
#define CALLER  (area)
#define FRAME   (area + 256u)
#define CELL(i) (area + 4096u + (4u * (uint32_t)(i)))
#define TEXT    (area + 6000u)

static void monitor_call(uint32_t number, uint32_t n, const uint32_t *operands)
{
    uint32_t i;
    planc_st4(CALLER + 8u, FRAME);
    planc_st4(CELL(60), number);
    planc_st4(FRAME + 16u, n + 1u);
    planc_st4(FRAME + 20u, CELL(60));
    for (i = 0; i < n; i++)
    {
        planc_st4(FRAME + 24u + (4u * i), operands[i]);
    }
    planc_mon_call(CALLER);
}

/* 66B InBufferSpace: the number of bytes waiting; #MON_P hands ONE parameter and stores
 * W1 into the second operand. */
static void test_in_buffer_space(void)
{
    uint32_t op[2];
    op[0] = CELL(0);
    op[1] = CELL(1);
    planc_st4(CELL(0), 1u);

    typed = "";
    typed_at = 0;
    planc_st4(CELL(1), 0xFFFFu);
    monitor_call(54u, 2u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 0u);

    typed = "hej";
    typed_at = 0;
    monitor_call(54u, 2u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 3u);
    /* One byte taken by the program with 1B InByte: two are left. The byte must be taken
     * through the monitor call, not by moving the test's typing cursor: 66B has already
     * taken the three bytes into the host's read-ahead buffer (src/planc/runtime/planc_mon_ndmon.c),
     * as SINTRAN III holds them in its terminal buffer. SINTRAN III counted 3, then 0
     * after three 1B calls (probe MC27, docs/measurements/moncalls-lane2-break-2026-11-30.md
     * section 3b). */
    {
        uint32_t in_op[2];
        in_op[0] = CELL(0);
        in_op[1] = CELL(2);
        planc_st4(CELL(2), 0u);
        monitor_call(1u, 2u, in_op);
        CHECK(planc_k == 0);
        /* Bit 7 not checked: SINTRAN III gave the byte with the even-parity bit
         * (probe MC27), whether that bit came from the emulated terminal was not
         * measured. */
        CHECK((planc_ld4(CELL(2)) & 0x7Fu) == (uint32_t)'h');
    }
    monitor_call(54u, 2u, op);
    CHECK(planc_ld4(CELL(1)) == 2u);

    planc_st4(CELL(0), 100u); /* a file is not a terminal            */
    monitor_call(54u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 24u); /* 030B no such device name            */
    planc_st4(CELL(0), 1u);
}

/* 36B and 307B: the flags are kept and a bad device or flag is refused. */
static void test_no_wait(void)
{
    uint32_t op[4];
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    op[3] = CELL(3);
    planc_st4(CELL(0), 1u);     /* device                              */
    planc_st4(CELL(1), 0u);     /* input                               */
    planc_st4(CELL(2), 1u);     /* on                                  */
    planc_st4(CELL(3), 77u);    /* return status: the caller's word    */
    monitor_call(199u, 4u, op); /* 307B TerminalNoWait                 */
    CHECK(planc_k == 0);
    monitor_call(30u, 3u, op); /* 36B NoWaitSwitch                    */
    CHECK(planc_k == 0);
    planc_st4(CELL(1), 5u); /* neither input (0) nor output (1)    */
    monitor_call(199u, 4u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 124u); /* 174B illegal parameter              */
    planc_st4(CELL(1), 0u);
    planc_st4(CELL(0), 200u);
    monitor_call(199u, 4u, op);
    CHECK(planc_k == 1);
    planc_st4(CELL(0), 1u);
}

/* 267B TimeOut: 1 basic unit is 20 milliseconds; the restart cause is 0 when the time ran
 * out. With no-wait on for input, a byte that is there ends the wait with cause 1. */
static void test_time_out(void)
{
    uint32_t op[3];
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    typed = "";
    typed_at = 0;
    planc_st4(CELL(0), 1u);
    planc_st4(CELL(1), 1u);
    planc_st4(CELL(2), 99u);
    monitor_call(183u, 3u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(2)) == 0u);

    /* no-wait on for input (307B), a key is waiting: the program is restarted by it */
    {
        uint32_t nw[3];
        nw[0] = CELL(10);
        nw[1] = CELL(11);
        nw[2] = CELL(12);
        planc_st4(CELL(10), 1u);
        planc_st4(CELL(11), 0u);
        planc_st4(CELL(12), 1u);
        monitor_call(199u, 3u, nw);
        CHECK(planc_k == 0);
        typed = "x";
        typed_at = 0;
        planc_st4(CELL(2), 99u);
        monitor_call(183u, 3u, op);
        CHECK(planc_ld4(CELL(2)) == 1u);
        planc_st4(CELL(12), 0u); /* no-wait off again                   */
        monitor_call(199u, 3u, nw);
        CHECK(planc_k == 0);
        typed = "";
        typed_at = 0;
    }

    planc_st4(CELL(1), 9u); /* a unit type that does not exist     */
    monitor_call(183u, 3u, op);
    CHECK(planc_k == 1);
}

/* 214B GetUserName: the name is written where the string descriptor points, upper case,
 * ended by an apostrophe when shorter than 16 characters. */
static void test_user_name(void)
{
    uint32_t op[6];
    uint32_t i;
    const char *name = "SYSTEM'";
    for (i = 0; i < 40u; i++)
    {
        planc_st1(TEXT + i, (uint8_t)'#');
    }
    mon_config_set_current_user("system");
    op[0] = TEXT; /* the array: address, lowest, highest */
    op[1] = 0u;
    op[2] = 15u;
    planc_st4(CELL(0), 0u); /* directory index                     */
    planc_st4(CELL(1), 0u); /* user index                          */
    planc_st4(CELL(2), 0u); /* remote flag: 0, so no text follows  */
    op[3] = CELL(0);
    op[4] = CELL(1);
    op[5] = CELL(2);
    monitor_call(140u, 6u, op);
    CHECK(planc_k == 0);
    for (i = 0; i < 7u; i++)
    {
        CHECK(planc_ld1(TEXT + i) == (uint8_t)name[i]);
    }
    CHECK(planc_ld1(TEXT + 7u) == 0x20u); /* blank to the end of the 16          */
    CHECK(planc_ld1(TEXT + 15u) == 0x20u);
    CHECK(planc_ld1(TEXT + 16u) == '#'); /* nothing written past the 16         */
    mon_config_set_current_user("GUEST");
}

/* They are the host's, not ndmonlib's: the registry says a handler is there. */
static void test_registered(void)
{
    CHECK(mon_get_entry(54u) != NULL);
    CHECK(mon_get_entry(54u)->status == MON_STATUS_IN_PROGRESS);
    CHECK(mon_get_entry(183u)->status == MON_STATUS_IN_PROGRESS);
}

int main(void)
{
    planc_term_hook(term_next, term_pending);
    planc_start();
    area = planc_place(8192u);
    planc_tos = area + 4000u;
    test_registered();
    test_in_buffer_space();
    test_no_wait();
    test_time_out();
    test_user_name();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
