/*
 * test_mon_binding.c - unit tests of runtime/planc_mon_ndmon.c: the routine #MON_P and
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
#include "planc_mon_ndmon.h"
#include "planc_rt.h"

#include <ndmon/mon.h>
#include <ndmon/mon_config.h>

#include <setjmp.h>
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
#define TEXT    (area + 6000u) /* bytes of data                                */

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
        planc_st1(TEXT + i, (uint8_t)bytes[i]);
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
    CHECK(mon_get_total_count() == 234);
    CHECK(mon_count_by_status(MON_STATUS_VALIDATED) == 45);
    CHECK(mon_count_by_status(MON_STATUS_IN_PROGRESS) == 17);
    CHECK(mon_count_by_status(MON_STATUS_NOT_IMPLEMENTED) == 172);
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
    op[0] = TEXT;              /* the address for index 0                      */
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
    op[0] = TEXT - 3u; /* index 5 is the K                             */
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
        op[0] = TEXT;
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

    planc_st4(CELL(0), 1000u); /* no terminal, no file, no character device    */
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 24u); /* 30B No such device name                      */

    planc_st4(CELL(0), 70u); /* file number 106B, which nobody opened        */
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 90u); /* 132B No file opened with this number         */

    /* a call the table of #MON_P marks as not to be made (5B, ReadScratchFile): the
     * real routine gives 76B without calling the monitor */
    monitor_call(5u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 62u);

    planc_terminal_flush();
    CHECK(seen[0] == 0);
}

/* Calls that cannot be carried out stop the program and say which call it was.
 * Tested: a stub (267B), a call a native program cannot give what it needs (30B), a
 * number above the table of #MON_P (515B). (Input that has ended is no refusal any more:
 * test_end_of_input.)
 * NOT TESTED: the seven calls of BUGS.md H1 (22B, 24B, 122B, 162B, 214B, 313B, 327B),
 * which runtime/planc_mon_ndmon.c not_settled refuses. Nothing here would notice if
 * one of them were taken off that list. */
static void test_refused(void)
{
    uint32_t op[3];
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = CELL(2);
    planc_st4(CELL(0), 1u);

    MUST_STOP(monitor_call(183u, 3u, op)); /* 267B TimeOut: a stub         */
    CHECK(strstr(stopped, "267B") != NULL);
    CHECK(strstr(stopped, "TimeOut") != NULL);
    CHECK(strstr(stopped, "stub") != NULL);

    MUST_STOP(monitor_call(24u, 1u, op)); /* 30B GetOwnRTAddress          */
    CHECK(strstr(stopped, "30B") != NULL);
    CHECK(strstr(stopped, "GetOwnRTAddress") != NULL);
    CHECK(strstr(stopped, "segment") != NULL);

    MUST_STOP(monitor_call(333u, 1u, op)); /* above the table of #MON_P    */
    CHECK(strstr(stopped, "515B") != NULL);
}

/* Standard input that has ended (a pipe whose writer closed it, a file read to its end):
 * InByte gives the bytes that came, then the error return with Standard Error Code 3, end
 * of file - what SINTRAN III does at the end of a file (probe EOF01,
 * docs/measurements/end-of-input-2026-10-14.md; BUGS.md H16). The program goes on. Asked
 * again, it is the end of the file again; input that comes later is read. */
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
    CHECK(planc_w1 == 3u);                /* 003B End of file                             */
    CHECK(planc_ld4(CELL(1)) == 0xFFFFu); /* nothing written: not the byte 0          */

    planc_w1 = 0u;
    monitor_call(1u, 2u, op); /* and again                                    */
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 3u);

    typed = "r";
    monitor_call(1u, 2u, op); /* input that comes later is read               */
    CHECK(planc_k == 0);
    CHECK(planc_ld4(CELL(1)) == 'r');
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
            planc_st1(TEXT + i, (uint8_t)name[i]);
        }
        for (i = 0; i < 4u; i++)
        {
            planc_st1(TEXT + 16u + i, (uint8_t)"DATA"[i]);
        }
    }
    op[0] = CELL(0);
    op[1] = CELL(1);
    op[2] = TEXT;
    op[3] = 0u;
    op[4] = 8u;
    op[5] = TEXT + 16u;
    op[6] = 0u;
    op[7] = 3u;
    monitor_call(40u, 8u, op);
    CHECK(planc_k == 0);
    file_number = planc_ld4(CELL(0));
    CHECK(file_number >= 64u && file_number <= 127u);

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
    CHECK(mon_get_total_count() == 234);
    monitor_call(2u, 2u, op);
    CHECK(planc_k == 1);
    CHECK(planc_w1 == 90u); /* 132B No file opened with this number         */
    remove(path);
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
    test_refused();
    test_end_of_input();
    test_edges();
    test_start_and_stop();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
