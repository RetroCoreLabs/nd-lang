/*
 * planc_mon_bind.h - layer 2 of MONITOR_CALL: how a monitor call made by #MON_P (layer 1,
 * planc_monp.c) or by a library routine reaches the monitor.
 *
 * Two implementations, one per kind of program, linked in its place:
 *   planc_mon_ndmon.c  a native program: ndmonlib in the same process (mon_dispatch);
 *   planc_mon_snx.c    a .snx program: the one door of sintranx (docs/snx-format.md),
 *                      which serves the call with the same ndmonlib on its kernel thread.
 * Layer 1 knows only these three routines.
 */
#ifndef PLANC_MON_BIND_H
#define PLANC_MON_BIND_H

#include <stdint.h>

/**
 * @brief Carries out monitor call `number` with `count` operand addresses (PLANC
 * addresses). Comes back with planc_k and planc_w1 set as the monitor left them.
 */
void planc_mon_bind_call(uint32_t number, uint32_t count, const uint32_t *addr);

/**
 * @brief Stops the program, with a message naming the call, when call `number` cannot be
 * carried out properly here; comes back when it can.
 */
void planc_mon_bind_check(uint32_t number);

/**
 * @brief Stops the program with `why`, naming call `number` when `known` is not 0. Does not
 * come back.
 */
void planc_mon_bind_refuse(int known, uint32_t number, const char *why);

/**
 * @brief .snx only (planc_mon_snx.c): ends the program with monitor call 0 through the door.
 * Does not come back.
 */
void planc_mon_snx_end(int status);

#endif /* PLANC_MON_BIND_H */
