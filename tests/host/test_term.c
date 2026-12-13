/*
 * test_term.c - unit tests of src/planc/runtime/planc_term.c with a real pipe as standard input: the
 * queue ("how many bytes are there" without waiting), reading, the end of the input, and the
 * sleep that a key or a watched descriptor ends. POSIX only; on Windows it says NOT RUN and
 * ends with 77 (the Windows branch has no unit test, docs/host/windows-macos.md).
 *
 * Expected values: the numbers of monitor call 267B TimeOut for how a sleep ended (0 the
 * time elapsed, 1 a key, -1 a bell) are those of SINTRAN III Monitor Calls, TimeOut.
 */
/* strict C99 hides the POSIX calls (pipe, dup2, read, write) */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>

#ifdef _WIN32

int main(void)
{
    printf("NOT RUN: test_term uses a POSIX pipe\n");
    return 77;
}

#else

#include "planc_term.h"

#include <string.h>
#include <unistd.h>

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

static int bell_fd;
static int drains;

/* The drain function of the watched descriptor: reads the bell byte, as xcl_drain reads the
 * bell frame, so that the next sleep does not end for the same byte. */
static void drain(void)
{
    char sink;
    drains++;
    if (read(bell_fd, &sink, 1) != 1)
    {
        drains += 1000;
    }
}

int main(void)
{
    int in[2];
    int bell[2];
    char one;

    CHECK(pipe(in) == 0);
    CHECK(pipe(bell) == 0);
    bell_fd = bell[0];
    dup2(in[0], 0); /* the pipe is standard input                   */
    close(in[0]);

    /* nothing there: no bytes, and a sleep of 30 ms runs out */
    CHECK(planc_term_pending() == 0);
    CHECK(planc_term_sleep(30u, 1) == PLANC_WAKE_ELAPSED);

    /* three bytes: counted without being taken, read in order */
    CHECK(write(in[1], "abc", 3) == 3);
    CHECK(planc_term_pending() == 3);
    CHECK(planc_term_pending() == 3); /* asking does not take them                    */
    CHECK(planc_term_get() == 'a');
    CHECK(planc_term_pending() == 2);

    /* a key ends the sleep only when the program asked to be woken by one (no-wait on) */
    CHECK(planc_term_sleep(2000u, 1) == PLANC_WAKE_KEY);
    CHECK(planc_term_get() == 'b');
    CHECK(planc_term_get() == 'c');
    CHECK(planc_term_pending() == 0);
    CHECK(write(in[1], "x", 1) == 1);
    CHECK(planc_term_sleep(40u, 0) == PLANC_WAKE_ELAPSED); /* not asked: the time runs out */
    CHECK(planc_term_get() == 'x');

    /* a watched descriptor ends the sleep with the bell, and the drain function runs */
    planc_term_watch(bell[0], drain);
    CHECK(planc_term_sleep(30u, 0) == PLANC_WAKE_ELAPSED);
    CHECK(drains == 0);
    one = 'b';
    CHECK(write(bell[1], &one, 1) == 1);
    CHECK(planc_term_sleep(2000u, 0) == PLANC_WAKE_BELL);
    CHECK(drains == 1);
    planc_term_watch(-1, NULL);

    /* the end of the input: no bytes, a read gives -1, and the end does not wake a sleep */
    close(in[1]);
    CHECK(planc_term_pending() == 0);
    CHECK(planc_term_get() == -1);
    CHECK(planc_term_sleep(30u, 1) == PLANC_WAKE_ELAPSED);
    CHECK(planc_term_get() == -1);

    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}

#endif
