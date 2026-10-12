/*
 * planc_term.h - the terminal of a native PLANC program: input that can be asked "is a
 * byte there?" without waiting, and a sleep that ends early when a key is pressed or
 * a message arrives.
 *
 * WHY IT EXISTS
 *   Input used to come from the C library's getc(stdin) alone (planc_mon_ndmon.c). That
 *   can only wait. A full-screen program like the chat client has to look at the
 *   keyboard and at the message port together: it asks the monitor "how many bytes are
 *   waiting?" (66B InBufferSpace) and sleeps for a short time when there is nothing to
 *   do (267B TimeOut). Both need the terminal to be asked without blocking, and the
 *   sleep needs to be cut short by an event from outside. So the byte source is one
 *   module with three questions: get a byte (wait), how many are there, sleep.
 *
 * ONE READER. After this module is used, nothing else may read standard input (not
 * getc, not scanf): bytes it has taken from the operating system are in its own queue.
 *
 * PORTABILITY. POSIX hosts (Linux, macOS) are done with poll(2) and read(2). The
 * Windows (MinGW) branch uses PeekNamedPipe for a pipe and _kbhit for a console and has
 * been compiled but never run (docs/host/windows-macos.md). A real terminal (a tty) is
 * put into raw mode on POSIX: no echo, no line editing, so that a key reaches the
 * program at once; the echo is the program's or the monitor's business, as on a
 * SINTRAN terminal. That branch has NOT been run on a tty yet, only on pipes.
 */
#ifndef PLANC_TERM_H
#define PLANC_TERM_H

#include <stdint.h>

/* How a sleep ended. The numbers are the restart causes of monitor call 267B
 * (SINTRAN III Monitor Calls, TimeOut): 0 the time elapsed, 1 a break restarted the
 * program, -1 the program was scheduled again. */
enum planc_wake {
    PLANC_WAKE_ELAPSED = 0,     /* the time ran out                                    */
    PLANC_WAKE_KEY = 1,         /* a byte arrived on standard input (a break)          */
    PLANC_WAKE_BELL = -1        /* a watched descriptor became readable (a message)    */
};

/* One byte of standard input, waiting for it. -1 at the end of the input. */
int planc_term_get(void);

/* How many bytes can be read now without waiting (0 when none, and at the end of the
 * input). The bytes are not taken. */
int planc_term_pending(void);

/* Sleep up to `ms` milliseconds. Ends early with PLANC_WAKE_KEY when a byte of
 * standard input is there and `stop_on_key` is not 0, and with PLANC_WAKE_BELL when a
 * descriptor given to planc_term_watch is readable. Standard input at its end does not
 * wake a sleep (it would spin). */
int planc_term_sleep(uint32_t ms, int stop_on_key);

/* Watch a descriptor (a socket) for planc_term_sleep. The caller keeps it open and
 * reads it itself; `drain`, when not NULL, is called each time the descriptor was readable
 * (before the sleep returns), to read what is there so that the next sleep does not end at
 * once for the same bytes. `fd` < 0 stops watching. One descriptor is enough: the program has
 * one connection to the message system. */
void planc_term_watch(int fd, void (*drain)(void));

/* Raw mode on a tty (POSIX): called at the start of the monitor library, undone at its
 * stop. Does nothing when standard input is not a terminal. */
void planc_term_raw(int on);

/* For the tests: bytes come from `next` (one byte for each call, -1 at the end) in place
 * of standard input. `pending` tells how many there are now. NULL puts standard input
 * back. */
void planc_term_hook(int (*next)(void), int (*pending)(void));

#endif
