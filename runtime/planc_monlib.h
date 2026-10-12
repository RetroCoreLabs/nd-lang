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

void planc_p_MON1(uint32_t pb);     /* INBIT:  one byte from a device                  */
void planc_p_MON2(uint32_t pb);     /* OUTBIT: one byte to a device                    */
void planc_p_MON3(uint32_t pb);     /* ECHOM:  echo strategy                           */
void planc_p_MON4(uint32_t pb);     /* BRKM:   break strategy                          */
void planc_p_MON11(uint32_t pb);    /* TIME:   basic time units                        */
void planc_p_MON16(uint32_t pb);    /* MGTIY:  terminal type                           */
void planc_p_MON17(uint32_t pb);    /* MSTIY:  set terminal type                       */
void planc_p_MON43(uint32_t pb);    /* CLOSE                                           */
void planc_p_MON50(uint32_t pb);    /* OPEN                                            */
void planc_p_MON66(uint32_t pb);    /* ISIZE:  bytes waiting in the input buffer       */
void planc_p_MON71(uint32_t pb);    /* DESCF:  take the escape key away from SINTRAN   */
void planc_p_MON72(uint32_t pb);    /* EESCF:  give it back                            */
void planc_p_MN104(uint32_t pb);    /* HOLD:   suspend the program                     */
void planc_p_MN113(uint32_t pb);    /* CLOCK:  the date and time                       */
void planc_p_MN117(uint32_t pb);    /* RFILE:  read from a file                        */
void planc_p_MN120(uint32_t pb);    /* WFILE:  write to a file                         */

#endif
