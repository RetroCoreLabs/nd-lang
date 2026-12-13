/*
 * test_mon_binding.c - unit tests of src/planc/runtime/planc_mon_ndmon.c: the routine #MON_P and
 * the binding of the host runtime to ndmonlib.
 *
 * Where a value is expected it is one of these:
 *   - what the real #MON_P did in the instruction trace of probe BE29 (the text 'HIJ'
 *     and seven zero bytes handed to the monitor as 11 bytes ending in an apostrophe;
 *     W1 = 0 and K clear after a call that went well; the time of call 11B stored into
 *     the first parameter) - docs/host/ndmonlib-review.md section 5;
 *   - an error code of the manual SINTRAN III Monitor Calls, appendix A, as ndmonlib
 *     gives it (30B no such device name, 132B no file opened with this number);
 *   - 76B, the code #MON_P itself gives for a call its table marks as not to be made.
 *
 * A call that must stop the program is tested through planc_mon_stop_hook: the hook
 * takes the message and leaves with longjmp, so the test program goes on.
 */
/* POSIX: tests/common/tmproot.h (lstat) */
#define _POSIX_C_SOURCE 200809L

#include "planc_mon_ndmon.h"
#include "planc_rt.h"

#include <ndmon/mon.h>
#include <ndmon/mon_config.h>
#include <ndmon/mon_terminal_state.h>

#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#include "tmproot.h"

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

/* ---- what the runtime sent to the terminal, and what the terminal sends ------------- */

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

/* ---- a call that stops the program -------------------------------------------------- */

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

/* ---- a PLANC caller ------------------------------------------------------------------ */

static uint32_t area;         /* storage of the test "program"                */
#define CALLER  (area)        /* the frame of the caller                      */
#define FRAME   (area + 256u) /* where the frame of #MON_P comes to lie       */
#define CELL(i) (area + 4096u + (4u * (uint32_t)(i))) /* words of data                */
#define DATA_TEXT    (area + 6000u) /* bytes of data                                */

/* MONITOR_CALL(number, ...): `n` operand addresses behind the number, put where the
 * CALL instruction puts them (the count in B.20B of the new frame, the addresses from
 * B.24B on), then #MON_P. */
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

static void put_text(const char *bytes, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
    {
        planc_st1(DATA_TEXT + i, (uint8_t)bytes[i]);
    }
}

/* ---- the tests ---------------------------------------------------------------------- */

/* The registry of ndmonlib, counted by the library itself: the numbers the review
 * gives (docs/host/ndmonlib-review.md section 1).
 * These four numbers belong to one revision of the submodule external/ndmonlib. When
 * the submodule moves on and a stub becomes a handler, this test fails ON PURPOSE: the
 * new handler has to be read (does it fit what #MON_P hands over? does it need
 * something a native program has not?) and the review's table brought up to date
 * before the numbers here are changed. Do not just edit the numbers. */
static void test_registry(void)
{
    /* ndmonlib de96316: 21B, 36B, 66B and 307B have handlers now (in progress) - read
     * and held to SINTRAN III below (test_settled), 66B refused (test_refused). */
    CHECK(mon_get_total_count() == 242);
    /* ndmonlib 430df6d: 214B GetUserName and 67B OutBufferSpace went from in progress to
     * not implemented (their answers were made up: ndmonlib BUGS.md M3,
     * docs/measurements/moncalls-m7-122b-214b-2026-11-30.md section 4). */
    /* ndmonlib 1cb5aec: 320B UELogin went from not implemented to validated: one
     * parameter holding 36 gives 153B, any other form stops by name (probe MC36,
     * docs/measurements/moncalls-m9-2026-11-30.md section 3). Read for the host: it reads
     * one parameter word and needs nothing a native program lacks; from PLANC #MON_P does
     * not reach it (-2, MC31). 144B function 0 (still in progress) reads an open file
     * through the file table and writes DeviceParam2, which #MON_P hands over as an
     * address like every other parameter. */
    /* ndmonlib (M10): 70B CallCommand went from not implemented to validated. Read for the
     * host: it reads one BYTES descriptor and hands the text to the runner the frontend
     * registered (mon_set_call_command); the host registers host_call_command, which runs
     * ndmonlib's mon_command_run - CREATE-FILE as SINTRAN III, anything else stops by name
     * (test_callcommand_m10). */
    /* ndmonlib a11c971: 421B GetActiveSegment went from not implemented (a stub) to in
     * progress. Read for the host: it answers from the domain the front end names with
     * mon_config_set_domain; the host runtime names none, so on the host the call stops the
     * program by name ("the front end has set no running domain") and never gives a made-up
     * answer. */
    /* ndmonlib c2bce3f to 0dbb05f, each measured on lane 2: 7B ReadBlock, 10B WriteBlock,
     * 75B GetStartByte, 104B SuspendProgram, 214B GetUserName and 217B GetAllFileIndexes went
     * from not implemented to in progress; 263B GetDeviceType from in progress to validated.
     * 0dbb05f to cd08ce0: 334B GetErrorMessage and 400B ErrorReturn from not implemented to
     * validated. Counted from the registry (src/core/mon_registry.c of external/ndmonlib).
     * ndmonlib b55229d: 220B DirectOpen from not implemented to in progress (for a public user
     * it runs the 50B path, as SINTRAN III answered nd-lang probe G220 on lane 2).
     * ndmonlib 1db9f06 to bf79280: 15B, 20B, 25B and 42B new and in progress, 65B from not
     * implemented to in progress; all five stop by name from an ND-500 program, the host's
     * form (docs/host/ndmonlib-review.md section 1).
     * ndmonlib 9352fa0 to 097c039: 27B GetRTDescr (the ND-100 form runs, the part that needs
     * SINTRAN's RT tables stops by name), 237B SetFileAccess (the access word kept in the
     * file's .xat side file) and 310B In8AndFlag (ND-100 form built, ND-500 form stops by
     * name) went from not implemented to in progress; metadata/mon_status.json of ndmonlib
     * gives the same 50, 34, 154.
     * ndmonlib 1955c9f to 91382ed: 242 calls (260B, 343B, 512B, 513B new); 66cfed3 moved 27
     * calls from validated to in progress "as the evidence stands", and 24 stubs got handlers
     * (14B 44B 105B 124B 140B 200B 227B 230B 241B 242B 267B 276B 277B 302B 303B 306B 322B 323B
     * 330B 332B, with the four new ones). Read for this host: none uses the emulator's machine,
     * each stops by name on a form it does not carry out (docs/host/ndmonlib-review.md
     * section 1). metadata/mon_status.json of ndmonlib gave the same 24, 84, 134.
     * ndmonlib c811217 to 87a27ef: metadata/mon_status.json of ndmonlib gives 21, 105, 116
     * (242 calls; its README gives the same numbers, commit 93f2c81). */
    CHECK(mon_count_by_status(MON_STATUS_VALIDATED) == 21);
    CHECK(mon_count_by_status(MON_STATUS_IN_PROGRESS) == 105);
    CHECK(mon_count_by_status(MON_STATUS_NOT_IMPLEMENTED) == 116);
}

/* An integer in, an integer out. */
static void test_integers(void)
{
    uint32_t op[6];

    /* 2B OutByte(device, byte): two values in */
    forget();
    planc_st4(CELL(0), 1u);
    planc_st4(CELL(1), 'A');
    op[0] = CELL(0);
    op[1] = CELL(1);
    planc_w1 = 77u;
    planc_k = 1;
    monitor_call(2u, 2u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "A") == 0);
    CHECK(planc_k == 0);
    CHECK(planc_w1 == 0u); /* trace of BE29: W1 := B.14B, which is 0       */

    /* only the low byte of the word is written (MC, OutByte: "the byte to write") */
    forget();
    planc_st4(CELL(1), 0x12345642u);
    monitor_call(2u, 2u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "B") == 0);

    /* 1B InByte(device, value): one value in, one out, the terminal is the hook */
    typed = "x\n";
    planc_st4(CELL(1), 0xFFFFFFFFu);
    monitor_call(1u, 2u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 'x');
    /* the host's line end comes in as the carriage return of an ND terminal */
    monitor_call(1u, 2u, op);
    CHECK(planc_ld4(CELL(1)) == 0x0Du);

    /* 11B GetBasicTime(time): the monitor gives the time in W1 and #MON_P stores it
     * into the first parameter (trace of BE29; MC: "CALLG GetBasicTime, 0; W1 =:
     * BasicTime"). The test program has run for less than an hour: 180000 units. */
    planc_st4(CELL(2), 0xFFFFFFFFu);
    op[0] = CELL(2);
    monitor_call(9u, 1u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(2)) < 180000u);
    CHECK(planc_w1 == 0u);
}

/* A text parameter: three operands, the words of the descriptor. */
static void test_text(void)
{
    uint32_t op[3];
    uint32_t copy = FRAME + 0x10Cu; /* the first room behind the frame of #MON_P    */

    /* BYTES : msg(0:9) holding HIJ and seven zero bytes - probe BE29 */
    forget();
    put_text("HIJ\0\0\0\0\0\0\0", 10u);
    op[0] = DATA_TEXT;              /* the address for index 0                      */
    op[1] = 0u;                /* the lowest index                             */
    op[2] = 9u;                /* the highest index                            */
    monitor_call(26u, 3u, op); /* 32B OutMessage                               */
    planc_terminal_flush();
    CHECK(strcmp(seen, "HIJ") == 0);
    CHECK(planc_k == 0);
    /* what the monitor was handed, as in the trace: the address of two words, the
     * length with the apostrophe and the address of the copy */
    CHECK(planc_ld4(FRAME + 0x60u) == FRAME + 0x64u);
    CHECK(planc_ld4(FRAME + 0x64u) == 11u);
    CHECK(planc_ld4(FRAME + 0x68u) == copy);
    CHECK(planc_ld1(copy) == 'H' && planc_ld1(copy + 3u) == 0u);
    CHECK(planc_ld1(copy + 10u) == 0x27u);
    /* the room was taken from the stack: 10 + 2 bytes, put up to a whole word */
    CHECK(planc_ld4(FRAME + 8u) == copy + 12u);

    /* blanks at the end are cut before the apostrophe; a lowest index that is not 0 */
    forget();
    put_text("..KL M   ", 9u);
    op[0] = DATA_TEXT - 3u; /* index 5 is the K                             */
    op[1] = 5u;
    op[2] = 11u;
    monitor_call(26u, 3u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "KL M") == 0);
    CHECK(planc_ld4(FRAME + 0x64u) == 5u);

    /* no room on the stack for the copy: K is set and no monitor call is made */
    forget();
    {
        uint32_t tos = planc_tos;
        planc_tos = FRAME + 0x10Cu + 8u;
        put_text("HIJKLMNOPQ", 10u);
        op[0] = DATA_TEXT;
        op[1] = 0u;
        op[2] = 9u;
        monitor_call(26u, 3u, op);
        planc_tos = tos;
    }
    planc_terminal_flush();
    CHECK(planc_k == 1);
    CHECK(seen[0] == 0);
}

/* The error exit: K set and the code in W1. */
static void test_errors(void)
{
    uint32_t op[2];

    forget();
    op[0] = CELL(0);
    op[1] = CELL(1);
    planc_st4(CELL(1), 'A');

    /* SINTRAN III answers both with 123B Not open for sequential write: 777B and a file
     * number nobody opened (101B), from both CPUs (probes MONP1, MONP4, MC47, MC48;
     * docs/measurements/moncalls-m10b-errors-2026-11-30.md, ndmonlib BUGS.md M10). */
    planc_st4(CELL(0), 0777u); /* no terminal, no file, no character device    */
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0123u); /* 123B Not open for sequential write         */

    planc_st4(CELL(0), 70u); /* file number 106B, which nobody opened        */
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0123u); /* 123B Not open for sequential write         */

    /* a call the table of #MON_P marks as not to be made (5B, ReadScratchFile): the
     * real routine gives 76B without calling the monitor */
    monitor_call(5u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 62u);

    planc_terminal_flush();
    CHECK(seen[0] == 0);
}

/* Calls SINTRAN III was measured on (lane 2: SINTRAN III VSX/500 L on nd100x with its
 * ND-5000), held to its answers. The BYTES operand is three words: the address of index
 * 0, the lowest and the highest index (test_text). */
static void test_settled(void)
{
    uint32_t op[8];
    uint32_t i;

    planc_st4(CELL(0), 1u); /* the own terminal                             */

    /* 22B and 24B with BYTES s4(0:3) 'WXYZ' and big(0:11) 'ABCDEFGHIJKL': the text, at
     * most 8 bytes (probe MC24) */
    op[0] = CELL(0);
    op[1] = DATA_TEXT;
    op[2] = 0u;
    op[3] = 3u;
    put_text("WXYZ", 4u);
    forget();
    monitor_call(18u, 4u, op); /* 22B OutUpTo8Bytes                            */
    planc_terminal_flush();
    CHECK(strcmp(seen, "WXYZ") == 0);
    CHECK(planc_k == 0);
    forget();
    monitor_call(20u, 4u, op); /* 24B Out8Bytes                                */
    planc_terminal_flush();
    CHECK(strcmp(seen, "WXYZ") == 0);
    put_text("ABCDEFGHIJKL", 12u);
    op[3] = 11u;
    forget();
    monitor_call(18u, 4u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "ABCDEFGH") == 0);
    forget();
    monitor_call(20u, 4u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "ABCDEFGH") == 0);

    /* 162B OutString(dev, msg, 5, st) with msg 'ABCDEFGH': ABCDE and status 0 (MC22) */
    put_text("ABCDEFGH", 8u);
    planc_st4(CELL(1), 5u);
    planc_st4(CELL(2), 0xFFFFFFF9u); /* -7                                          */
    op[3] = 7u;
    op[4] = CELL(1);
    op[5] = CELL(2);
    forget();
    monitor_call(114u, 6u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "ABCDE") == 0);
    CHECK(planc_ld4(CELL(2)) == 0u);
    CHECK(planc_k == 0);

    /* 21B InUpTo8Bytes(dev, nb, big) after SetBreak 1, "ABCDEFGHIJ" CR typed: 8 bytes,
     * nothing behind them, no error return; then "XY" CR: 3 bytes, the CR the last (MC26).
     * The break strategy is set straight in ndmonlib, as 4B SetBreak(1, 1) leaves it. */
    CHECK(mon_set_break_strategy(1u, 1, NULL, 0u) == 0);
    for (i = 0; i < 16u; i++)
    {
        planc_st1(DATA_TEXT + i, '.');
    }
    planc_st4(CELL(1), 0xFFFFFFF9u);
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = DATA_TEXT;
    op[3] = 0u;
    op[4] = 15u;
    typed = "ABCDEFGHIJ\n";
    monitor_call(17u, 5u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 8u);
    CHECK(planc_ld1(DATA_TEXT) == 'A' && planc_ld1(DATA_TEXT + 7u) == 'H');
    CHECK(planc_ld1(DATA_TEXT + 8u) == '.');
    for (i = 0; i < 16u; i++)
    {
        planc_st1(DATA_TEXT + i, '.');
    }
    monitor_call(17u, 5u, op); /* the rest of the line: I, J and the CR         */
    CHECK(planc_ld4(CELL(1)) == 3u);
    CHECK(planc_ld1(DATA_TEXT) == 'I' && planc_ld1(DATA_TEXT + 2u) == 0x0Du);
    CHECK(planc_ld1(DATA_TEXT + 3u) == '.');

    /* 13B ClearInBuffer(dev): the bytes typed ahead are gone (MC26) - the next 1B reads
     * what is typed after it */
    typed = "AB\nC";
    op[0] = CELL(0);
    monitor_call(11u, 1u, op);
    CHECK(planc_k == 0);
    typed = "Z";
    op[1] = CELL(1);
    monitor_call(1u, 2u, op);
    CHECK(planc_ld4(CELL(1)) == 'Z');

    /* 36B NoWaitSwitch and 307B TerminalNoWait (dev, 0, 1): with nothing typed 1B takes
     * the error return with error 3 and leaves its parameter alone; switched off again,
     * 1B reads (MC27) */
    {
        static const uint32_t calls[2] = {30u, 199u}; /* 36B, 307B                      */
        uint32_t c;
        for (c = 0; c < 2u; c++)
        {
            planc_st4(CELL(3), 0u);
            planc_st4(CELL(4), 1u);
            op[0] = CELL(0);
            op[1] = CELL(3);
            op[2] = CELL(4);
            typed = "";
            monitor_call(calls[c], 3u, op);
            CHECK(planc_k == 0);
            planc_st4(CELL(1), 0xFFFFFFF9u);
            op[1] = CELL(1);
            monitor_call(1u, 2u, op);
            CHECK(planc_k == 1);
            CHECK(planc_w1 == 3u);
            CHECK(planc_ld4(CELL(1)) == 0xFFFFFFF9u);
            planc_st4(CELL(4), 0u);
            op[1] = CELL(3);
            monitor_call(calls[c], 3u, op);
            CHECK(planc_k == 0);
            typed = "q";
            op[1] = CELL(1);
            monitor_call(1u, 2u, op);
            CHECK(planc_k == 0);
            CHECK(planc_ld4(CELL(1)) == 'q');
        }
    }
}

/* 313B InBufferState and 66B InBufferSpace count the bytes waiting, as SINTRAN III does:
 * MONITOR_CALL(313B, 1, n1, n2) with "QW" typed ahead gave n1 2, n2 1 (probe MC23); 66B gave
 * the bytes waiting and 0 when they were read (probe MC27,
 * docs/measurements/moncalls-lane2-break-2026-11-30.md). ndmonlib BUGS.md M7. */
static void test_counts_waiting(void)
{
    uint32_t op[4];
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    op[3] = CELL(3);
    mon_terminal_state_reset();
    planc_st4(CELL(0), 1u);
    planc_st4(CELL(1), (uint32_t)-5);
    planc_st4(CELL(2), (uint32_t)-6);
    typed = "QW";
    monitor_call(203u, 3u, op); /* 313B                                  */
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 2u);
    CHECK(planc_ld4(CELL(2)) == 1u);
    planc_st4(CELL(1), (uint32_t)-7);
    monitor_call(54u, 2u, op); /* 66B: the two bytes still wait           */
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 2u);
    monitor_call(1u, 2u, op); /* 1B reads Q                               */
    CHECK((planc_ld4(CELL(1)) & 0x7Fu) == 'Q');
    monitor_call(1u, 2u, op); /* 1B reads W                               */
    CHECK((planc_ld4(CELL(1)) & 0x7Fu) == 'W');
    monitor_call(54u, 2u, op); /* 66B: nothing waits                      */
    CHECK(planc_ld4(CELL(1)) == 0u);
}

/* Calls that cannot be carried out stop the program and say which call it was.
 * Tested: a stub (102B; 267B was the stub here until ndmonlib built it, cdef7f0), a call a native program cannot give what it needs (30B), a
 * number above the table of #MON_P (515B), and the four calls of BUGS.md H1 that
 * src/planc/runtime/planc_mon_ndmon.c not_settled refuses (122B, 214B). (Input that has
 * ended is no refusal any more: test_end_of_input.) */
/* Settled with ndmonlib e9d8feb and e6c1877 (its BUGS.md M2, M8;
 * docs/measurements/moncalls-m8-2026-11-30.md):
 * 143B ExecutionInfo gives the directory and user index of the user file - user M8C, in
 * slot 13B of the lane-2 pack, got 0 1 1 11 under SINTRAN III (probe MC31); ndmonlib reads
 * the indexes from USERS.JSON in the SINTRAN root and stops the call for a user the
 * file does not name (ndmonlib docs/users-json.md). 100B StartRTProgram from an ND-500 program: error 1013B (523), as
 * SINTRAN III gave (MC31). */
static void test_settled_m8(void)
{
    char path[600];
    uint32_t op[4];

    mon_config_set_sintran_root(MON_TEST_ROOT);
    snprintf(path, sizeof path, "%s/USERS.JSON", MON_TEST_ROOT);
    /* tools/sintran-users.json: M8C in slot 13B = 11, and every user's page quota */
    CHECK(tmproot_users(MON_TEST_ROOT) == 0);
    mon_config_set_current_user("M8C");
    planc_st4(CELL(0), 0xFFFFFFF9u);
    planc_st4(CELL(1), 0xFFFFFFF9u);
    planc_st4(CELL(2), 0xFFFFFFF9u);
    planc_st4(CELL(3), 0xFFFFFFF9u);
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    op[3] = CELL(3);
    monitor_call(99u, 4u, op); /* 143B ExecutionInfo                           */
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(0)) == 0u);
    CHECK(planc_ld4(CELL(1)) == 1u);
    CHECK(planc_ld4(CELL(2)) == 1u);
    CHECK(planc_ld4(CELL(3)) == 11u);

    mon_config_set_current_user("NOBODY"); /* not in the list: stopped by name */
    MUST_STOP(monitor_call(99u, 4u, op));
    CHECK(strstr(stopped, "143B") != NULL);
    remove(path);
    mon_config_set_current_user("GUEST");

    planc_st4(CELL(0), 0u);
    monitor_call(64u, 1u, op); /* 100B StartRTProgram(0)                       */
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 523u); /* 1013B Illegal monitor call number             */

    /* 122B ReserveResource(dev, io, 1, st), released with 123B: the own terminal, output
     * part, status 0; 511 (no device there) status -1, no error return (probes MC24,
     * MC32); above the last number measured the call stops by name. */
    planc_st4(CELL(0), 1u);
    planc_st4(CELL(1), 1u);
    planc_st4(CELL(2), 1u);
    planc_st4(CELL(3), 0xFFFFFFF9u);
    monitor_call(82u, 4u, op); /* 122B                                         */
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(3)) == 0u);
    monitor_call(83u, 2u, op); /* 123B ReleaseResource                         */
    CHECK(planc_k == 0);
    planc_st4(CELL(0), 511u);
    planc_st4(CELL(3), 0xFFFFFFF9u);
    monitor_call(82u, 4u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(3)) == 0xFFFFFFFFu);
    planc_st4(CELL(0), 1800u);
    MUST_STOP(monitor_call(82u, 4u, op));
    CHECK(strstr(stopped, "122B") != NULL);
}

static void test_refused(void)
{
    uint32_t op[6];
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    op[3] = CELL(3);
    op[4] = CELL(4);
    op[5] = CELL(5);
    planc_st4(CELL(0), 1u);

    {
        /* #MON_P's shape for 214B is 17, "ASSS" (MP 0681): an array (address, lowest and
         * highest index: three words of the list), three single values, then a text
         * (three words) when the value of the fourth parameter is not 0 (MP 069D). That
         * is the five-parameter form; ndmonlib gets five arguments. */
        uint32_t d[9];
        put_text("A", 1u);
        planc_st4(CELL(20), 0u);
        planc_st4(CELL(21), 0u);
        planc_st4(CELL(22), 1u);
        d[0] = CELL(30); /* the array: four bytes from CELL(30) */
        d[1] = 0u;
        d[2] = 3u;
        d[3] = CELL(20);
        d[4] = CELL(21);
        d[5] = CELL(22); /* not 0: a text follows */
        d[6] = DATA_TEXT;     /* the text: one byte    */
        d[7] = 0u;
        d[8] = 0u;
        MUST_STOP(monitor_call(140u, 9u, d)); /* 214B GetUserName              */
    }
    CHECK(strstr(stopped, "214B") != NULL);
    /* in progress since ndmonlib 5f1b694: only the three-argument form is measured; the
     * five-parameter form stops by name (SINTRAN III gave 21B, not understood). #MON_P
     * hands ndmonlib four arguments for it (the array, three values; the text is taken
     * into the frame), so the message says "4 arguments". */
    if (strstr(stopped, "only the three-argument form is measured") == NULL)
    {
        printf("214B stopped with: %s\n", stopped);
    }
    CHECK(strstr(stopped, "only the three-argument form is measured") != NULL);

    MUST_STOP(monitor_call(66u, 3u, op)); /* 102B StartupTime: a stub     */
    CHECK(strstr(stopped, "102B") != NULL);
    CHECK(strstr(stopped, "StartupTime") != NULL);
    CHECK(strstr(stopped, "stub") != NULL);

    MUST_STOP(monitor_call(24u, 1u, op)); /* 30B GetOwnRTAddress          */
    CHECK(strstr(stopped, "30B") != NULL);
    CHECK(strstr(stopped, "GetOwnRTAddress") != NULL);
    CHECK(strstr(stopped, "segment") != NULL);

    MUST_STOP(monitor_call(333u, 1u, op)); /* above the table of #MON_P    */
    CHECK(strstr(stopped, "515B") != NULL);
}

/* Standard input that has ended (a pipe whose writer closed it, a file read to its end):
 * InByte gives the bytes that came, then the error return with 316B, TERMINAL LINE IS NOT
 * CONNECTED. A terminal has no end of file; SINTRAN III's only end of a terminal's input
 * is a line that is gone, and every read after it gives 316B (TTGET tests 5LSTA first;
 * BUGS.md P12, P14; ndmonlib M40). The program goes on. The line stays gone: input that
 * comes later is not read. Run last, after the restart of test_start_and_stop, since the
 * line is gone for the rest of the session. */
static void test_end_of_input(void)
{
    uint32_t op[2];
    op[0] = CELL(0);
    op[1] = CELL(1);
    planc_st4(CELL(0), 1u);

    typed = "q";
    planc_st4(CELL(1), 0xFFFFu);
    monitor_call(1u, 2u, op);
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 'q');

    planc_st4(CELL(1), 0xFFFFu);
    monitor_call(1u, 2u, op); /* the input has ended: no stop                */
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0316u);             /* 316B terminal line is not connected          */
    CHECK(planc_ld4(CELL(1)) == 0xFFFFu); /* nothing written: not the byte 0          */

    planc_w1 = 0u;
    monitor_call(1u, 2u, op); /* and again                                    */
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0316u);

    typed = "r";
    planc_w1 = 0u;
    planc_st4(CELL(1), 0xFFFFu);
    monitor_call(1u, 2u, op); /* the line stays gone: later input is not read */
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0316u);
    CHECK(planc_ld4(CELL(1)) == 0xFFFFu);
}

/* The memory callbacks at the two ends of the program's storage. */
static void test_edges(void)
{
    uint32_t op[2];
    uint32_t last_word = planc_mem_top - 4u;

    op[0] = CELL(0);
    planc_st4(CELL(0), 1u);

    /* the last word of the storage can be read ... */
    forget();
    planc_st4(last_word, 'Z');
    op[1] = last_word;
    monitor_call(2u, 2u, op);
    planc_terminal_flush();
    CHECK(strcmp(seen, "Z") == 0);
    /* ... and written */
    typed = "y";
    monitor_call(1u, 2u, op);
    CHECK(planc_ld4(last_word) == 'y');

    /* a word that starts inside and ends outside */
    op[1] = planc_mem_top - 3u;
    MUST_STOP(monitor_call(2u, 2u, op));
    CHECK(strstr(stopped, "OutByte") != NULL);
    CHECK(strstr(stopped, "outside the storage") != NULL);
    typed = "z";
    MUST_STOP(monitor_call(1u, 2u, op)); /* the write of the result      */
    CHECK(strstr(stopped, "InByte") != NULL);
    CHECK(strstr(stopped, "outside the storage") != NULL);

    /* the first address behind the storage, and the highest address there is */
    op[1] = planc_mem_top;
    MUST_STOP(monitor_call(2u, 2u, op));
    op[1] = 0xFFFFFFFEu;
    MUST_STOP(monitor_call(2u, 2u, op));
    CHECK(strstr(stopped, "outside the storage") != NULL);

    /* PLANC_FIRST_DATA, the first address of the storage, is inside. (The 256 bytes below
     * it stop the program with PROTECT VIOLATION since 2026-10-15 - planc_rt.h; that stop
     * ends the process, so e2e_host holds it with BE19, BE41, BE42 and ND01.) */
    {
        uint32_t keep = planc_ld4(PLANC_FIRST_DATA);
        forget();
        planc_st4(PLANC_FIRST_DATA, 'N');
        op[1] = PLANC_FIRST_DATA;
        monitor_call(2u, 2u, op);
        planc_terminal_flush();
        CHECK(strcmp(seen, "N") == 0);
        planc_st4(PLANC_FIRST_DATA, keep);
    }
}

/* Start twice, a call after the stop, and a file left open at the stop. */
static void test_start_and_stop(void)
{
    static const char name[] = "\"MONTEST\""; /* in quotes: create the file   */
    char path[600];
    uint32_t op[8];
    uint32_t file_number;
    FILE *f;
    int c;
    int n;

    CHECK(planc_mon_state() == 1);

    /* 50B OpenFile(file number, access, name, type): two values and two texts */
    mon_config_set_sintran_root(MON_TEST_ROOT);
    mon_config_set_current_user("GUEST");
    snprintf(path, sizeof path, "%s/GUEST/MONTEST.DATA", MON_TEST_ROOT);
    remove(path);
    planc_st4(CELL(0), 0u); /* any free file number                         */
    planc_st4(CELL(1), 0u); /* access 0: sequential write                   */
    {                       /* the name, and 16 bytes on the type           */
        uint32_t i;
        for (i = 0; i < 9u; i++)
        {
            planc_st1(DATA_TEXT + i, (uint8_t)name[i]);
        }
        for (i = 0; i < 4u; i++)
        {
            planc_st1(DATA_TEXT + 16u + i, (uint8_t)"DATA"[i]);
        }
    }
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = DATA_TEXT;
    op[3] = 0u;
    op[4] = 8u;
    op[5] = DATA_TEXT + 16u;
    op[6] = 0u;
    op[7] = 3u;
    monitor_call(40u, 8u, op);
    CHECK(planc_k == 0);
    file_number = planc_ld4(CELL(0));
    CHECK(file_number >= 64u && file_number <= 127u);

    /* 327B FileSystemFunction(3, fno, fn) with fn(0:63) blanks: the full name of the
     * open file and an apostrophe, where the descriptor points; the blanks behind it
     * stay (probe MC23 gave "(PACK-ONE:SYSTEM)MC23:PLNC;1'" then the blanks) */
    {
        static const char want[] = "(PACK-ONE:GUEST)MONTEST:DATA;1'";
        uint32_t i;
        int same = 1;
        for (i = 0; i < 64u; i++)
        {
            planc_st1(DATA_TEXT + 100u + i, ' ');
        }
        planc_st4(CELL(5), 3u);
        op[0] = CELL(5);
        op[1] = CELL(0);
        op[2] = DATA_TEXT + 100u;
        op[3] = 0u;
        op[4] = 63u;
        monitor_call(215u, 5u, op);
        CHECK(planc_k == 0);
        for (i = 0; i < sizeof want - 1u; i++)
        {
            same = same && planc_ld1(DATA_TEXT + 100u + i) == (uint8_t)want[i];
        }
        CHECK(same);
        CHECK(planc_ld1(DATA_TEXT + 100u + (uint32_t)(sizeof want - 1u)) == ' ');
    }

    /* a second start while running changes nothing: the file is still open */
    planc_mon_start();
    CHECK(planc_mon_state() == 1);
    planc_st4(CELL(1), 'Q');
    op[0] = CELL(0);
    op[1] = CELL(1);
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 0);
    monitor_call(2u, 2u, op);
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 0);

    /* the stop closes the file: its three bytes are on the disk */
    planc_mon_stop();
    CHECK(planc_mon_state() == 2);
    f = fopen(path, "rb");
    CHECK(f != NULL);
    n = 0;
    if (f)
    {
        while ((c = getc(f)) != EOF)
        {
            CHECK(c == 'Q');
            n++;
        }
        fclose(f);
    }
    CHECK(n == 3);
    planc_mon_stop(); /* a second stop does nothing                   */
    CHECK(planc_mon_state() == 2);

    /* a call after the stop is caught */
    MUST_STOP(monitor_call(2u, 2u, op));
    CHECK(strstr(stopped, "after the monitor library was shut down") != NULL);
    MUST_STOP(planc_mon_leave());
    CHECK(strstr(stopped, "after the monitor library was shut down") != NULL);

    /* started again it works, and the file number of before is not open any more */
    planc_mon_start();
    CHECK(planc_mon_state() == 1);
    mon_config_set_sintran_root(MON_TEST_ROOT);
    CHECK(mon_get_total_count() == 242);
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 0123u); /* 123B: 2B to a file not open (probe MONP4)  */
    remove(path);
}

/* 70B CallCommand from a PLANC program: CREATE-FILE as SINTRAN III carried it out
 * (probes MC41 to MC44, docs/measurements/moncalls-m10-2026-11-30.md): the file is made
 * and nothing printed; a second time FILE ALREADY EXISTS after an empty line; no error
 * return either time. Another command stops the program by name. The text is a BYTES
 * operand (address, lowest and highest index), the way a PLANC program hands it to #MON_P;
 * #MON_P passes ndmonlib the descriptor [count:4][address:4] (MC22). */
static void call_70b(const char *text)
{
    uint32_t op[3];
    uint32_t n = (uint32_t)strlen(text);

    put_text(text, n);
    op[0] = DATA_TEXT;      /* the address for index 0                      */
    op[1] = 0u;        /* the lowest index                             */
    op[2] = n - 1u;    /* the highest index                            */
    forget();
    monitor_call(56u, 3u, op); /* 70B CallCommand                               */
    planc_terminal_flush();
}

static int file_there(const char *path)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL)
    {
        return 0;
    }
    fclose(f);
    return 1;
}

static void test_callcommand_m10(void)
{
    char path[600];

    mon_config_set_sintran_root(MON_TEST_ROOT);
    mon_config_set_current_user("GUEST");
    snprintf(path, sizeof path, "%s/GUEST/M41A.DATA", MON_TEST_ROOT);
    remove(path);
    call_70b("CREATE-FILE M41A:DATA,0'");
    CHECK(planc_k == 0);
    CHECK(nseen == 0);
    CHECK(file_there(path));
    call_70b("CREATE-FILE M41A:DATA,0'");
    CHECK(planc_k == 0);
    CHECK(strcmp(seen, "\nFILE ALREADY EXISTS\n") == 0); /* CR LF goes out as LF (src/planc/runtime/planc_io.c) */
    remove(path);
    MUST_STOP(call_70b("DELETE-FILE M41A:DATA'"));
    CHECK(strstr(stopped, "70B") != NULL);
}

int main(void)
{
    /* a call before the start is caught (no storage is needed to find that out) */
    planc_mon_stop_hook(on_stop);
    CHECK(planc_mon_state() == 0);
    MUST_STOP(planc_mon_leave());
    CHECK(strstr(stopped, "before the runtime was started") != NULL);

    planc_start(); /* starts the monitor library too               */
    planc_terminal_sink(catch_byte);
    planc_mon_input_hook(next_typed);
    area = planc_place(8192u);
    planc_tos = area + 4000u; /* the PLANC stack of the test ends here        */

    test_registry();
    test_integers();
    test_text();
    test_errors();
    test_settled();
    test_counts_waiting();
    test_settled_m8();
    test_callcommand_m10();
    test_refused();
    test_edges();
    test_start_and_stop();
    test_end_of_input(); /* last: the line is gone for the rest of the session */
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
