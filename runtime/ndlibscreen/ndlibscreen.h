/*
 * ndlibscreen.h - the VTM and PLANC-SCREEN-H routines of the host runtime. Compiled PLANC
 * code declares them itself (CHAT.PLNC lines 148 to 176 for VTM, SCREEN:SYMB for the
 * screen routines) and calls them as `void planc_p_NAME(uint32_t pb)`; this header is for
 * the tests. The calling convention is that of the XMP routines (xmp_planc.h): `pb` is
 * the frame of the caller, the parameters are at R + 20, the out-value is in planc_w1 with
 * planc_k clear.
 */
#ifndef NDLIBSCREEN_H
#define NDLIBSCREEN_H

#include <stdint.h>

/* VTM */
void planc_p_VTPCUR(uint32_t pb);       /* cursor position                                */
void planc_p_VTDSCR(uint32_t pb);       /* viewport                                       */
void planc_p_VTCREC(uint32_t pb);       /* clear a rectangle                              */
void planc_p_VTWBUF(uint32_t pb);       /* flush                                          */
void planc_p_VTINBT(uint32_t pb);       /* read one key                                   */

/* PLANC-SCREEN-H (SCREEN:SYMB) */
void planc_p_BYTDIS(uint32_t pb);       /* display bytes at a position                    */
void planc_p_INTDIS(uint32_t pb);       /* display an integer                             */
void planc_p_FRAME(uint32_t pb);        /* a frame of line drawing characters             */
void planc_p_FULLBAR(uint32_t pb);      /* a bar of dashes                                */
void planc_p_BLANKSCREEN(uint32_t pb);  /* clear the screen                               */
void planc_p_RESETSCREEN(uint32_t pb);  /* give the terminal back                         */

#endif
