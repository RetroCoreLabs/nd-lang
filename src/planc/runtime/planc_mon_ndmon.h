/*
 * planc_mon_ndmon.h - monitor calls of a native PLANC program: the library routine
 * #MON_P as ND wrote it, on top of ndmonlib, which stands in for the SINTRAN III monitor.
 *
 * Design and sources: the comment at the top of planc_mon_ndmon.c, docs/host/design.md
 * section "Monitor calls" and docs/host/ndmonlib-review.md.
 *
 * Only planc_lib.c and the tests use this file. Compiled PLANC code keeps calling
 * planc_mon_p and planc_leave of planc_rt.h.
 */
#ifndef PLANC_MON_NDMON_H
#define PLANC_MON_NDMON_H

#include <stdint.h>

/**
 * @brief Starts the monitor library. planc_start calls it (through planc_clock_start of
 * planc_lib.c) before any code of the program runs. A second call while it is running
 * does nothing. After planc_mon_stop it starts the library again from nothing.
 * Settings come from five environment variables, read here once: PLANC_SINTRAN_ROOT,
 * PLANC_SINTRAN_USER, PLANC_COMMAND_LINE, PLANC_SCRATCH_FILE, PLANC_MON_LOG
 * (docs/host/design.md 5a has what each means and what holds without it).
 */
void planc_mon_start(void);

/**
 * @brief Closes every file the program opened through a monitor call, deletes its
 * scratch files and gives the monitor library's storage back. planc_mon_start registers
 * it with atexit, so it runs at every way a program ends through the C library: the end
 * of the main program, monitor call 0, and planc_stop. A second call does nothing.
 */
void planc_mon_stop(void);

/**
 * @brief The state of the monitor library.
 * @return 0 before the first start, 1 while running, 2 after a stop.
 */
int planc_mon_state(void);

/**
 * @brief The number of bytes of terminal input there are now, without waiting (what 66B
 * InBufferSpace gives). Used by the host handlers of planc_monx.c.
 * @return the number of bytes.
 */
int planc_mon_input_waiting(void);

/**
 * @brief One byte from a logical device (monitor call 1B). The byte has its parity bit
 * as the monitor gives it. Waits as 1B does.
 * @param device the logical device number.
 * @return the byte, or -1 on an error.
 */
int planc_mon_inbyte(uint32_t device);

/**
 * @brief One byte to a logical device (monitor call 2B OutByte).
 * @param device the logical device number.
 * @param byte the byte to send.
 * @return 0, or -1 on an error.
 */
int planc_mon_outbyte(uint32_t device, uint32_t byte);

/**
 * @brief Asks that `hook` be run at the end of every planc_mon_start, after ndmonlib's
 * table of handlers is made: an extension library uses it to register host handlers for
 * monitor calls ndmonlib has only a stub for (src/planc/runtime/planc_monx.c). Not run before
 * start; adding the same function twice adds it once.
 * @param hook the function to run.
 */
void planc_mon_add_start_hook(void (*hook)(void));

/**
 * @brief Says that a monitor call is carried out by a host handler that the caller has
 * put into ndmonlib's table with mon_register (src/planc/runtime/planc_monx.c): the checks for
 * "only a stub", "cannot be supplied" and "not settled" are not made for it.
 * @param number the number of the monitor call.
 */
void planc_mon_host_served(uint32_t number);

/**
 * @brief #MON_P: MONITOR_CALL(number, parameters). The count and the operands lie where
 * the CALL instruction of the ND-500 puts them. Comes back with K clear and W1 = 0, or
 * with K set and the error code in W1. Does NOT come back - the program is stopped with
 * a message that names the call - when the call is only a stub in ndmonlib, needs
 * something a native program does not have, or is one of the calls of BUGS.md H1 (66B,
 * 122B, 214B, 313B).
 * It never gives a made-up result.
 * @param pb the frame of the caller.
 */
void planc_mon_call(uint32_t pb);

/**
 * @brief A monitor call made directly, as a library routine of PLANC-LIB makes it with
 * CALL 37'0B+n: the operands are the addresses the routine prepared. Comes back with K
 * clear, or K set and the error code in W1. Stops the program, as planc_mon_call does,
 * for a call that is only a stub in ndmonlib.
 * @param number the number of the monitor call, DECIMAL (50B is 40).
 * @param count how many operand addresses there are.
 * @param addr the operand addresses, as PLANC addresses.
 */
void planc_mon_direct(uint32_t number, uint32_t count, const uint32_t *addr);

/**
 * @brief CALL 37'0B,0B: monitor call 0 with no operands, as the main program and the
 * routines #APPD, #REMV and #FATA of the PLANC library make it. Does not come back.
 */
void planc_mon_leave(void);

/* ---- for the tests only ------------------------------------------------------------- */

/**
 * @brief When set, a monitor call that must stop the program hands the message to
 * `hook` in place of planc_stop. The hook must not come back (the tests leave with
 * longjmp).
 * @param hook the function that gets the message; NULL puts planc_stop back.
 */
void planc_mon_stop_hook(void (*hook)(const char *why));

/**
 * @brief When set, input for the terminal comes from `next` in place of standard input.
 * @param next gives one byte for each call, or -1 when there is no more; NULL puts
 *        standard input back.
 */
void planc_mon_input_hook(int (*next)(void));

#endif /* PLANC_MON_NDMON_H */
