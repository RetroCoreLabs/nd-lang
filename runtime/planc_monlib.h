/*
 * planc_monlib.h - the monitor call routines MON1 ... MN120 of the PLANC runtime
 * (planc_monlib.c). Compiled PLANC code declares and calls them itself; this header is
 * for the unit tests. Each is `void planc_p_NAME(uint32_t pb)`: `pb` is the frame of the
 * caller, the parameters are in the frame the caller prepared, the in-value is in
 * planc_w1, the out-value comes back in planc_w1 with planc_k clear, and an error leaves
 * planc_k set with the code in planc_w1.
 */
#ifndef PLANC_MONLIB_H
#define PLANC_MONLIB_H

#include <stdint.h>

/** @brief INBIT: one byte from a device. @param pb the frame of the caller. */
void planc_p_MON1(uint32_t pb);
/** @brief OUTBIT: one byte to a device. @param pb the frame of the caller. */
void planc_p_MON2(uint32_t pb);
/** @brief ECHOM: echo strategy. @param pb the frame of the caller. */
void planc_p_MON3(uint32_t pb);
/** @brief BRKM: break strategy. @param pb the frame of the caller. */
void planc_p_MON4(uint32_t pb);
/** @brief TIME: basic time units. @param pb the frame of the caller. */
void planc_p_MON11(uint32_t pb);
/** @brief MGTIY: terminal type. @param pb the frame of the caller. */
void planc_p_MON16(uint32_t pb);
/** @brief MSTIY: set terminal type. @param pb the frame of the caller. */
void planc_p_MON17(uint32_t pb);
/** @brief CLOSE. @param pb the frame of the caller. */
void planc_p_MON43(uint32_t pb);
/** @brief OPEN. @param pb the frame of the caller. */
void planc_p_MON50(uint32_t pb);
/** @brief ISIZE: bytes waiting in the input buffer. @param pb the frame of the caller. */
void planc_p_MON66(uint32_t pb);
/** @brief DESCF: take the escape key away from SINTRAN. @param pb the frame of the caller. */
void planc_p_MON71(uint32_t pb);
/** @brief EESCF: give the escape key back. @param pb the frame of the caller. */
void planc_p_MON72(uint32_t pb);
/** @brief HOLD: suspend the program. @param pb the frame of the caller. */
void planc_p_MN104(uint32_t pb);
/** @brief CLOCK: the date and time. @param pb the frame of the caller. */
void planc_p_MN113(uint32_t pb);
/** @brief RFILE: read from a file. @param pb the frame of the caller. */
void planc_p_MN117(uint32_t pb);
/** @brief WFILE: write to a file. @param pb the frame of the caller. */
void planc_p_MN120(uint32_t pb);

#endif
