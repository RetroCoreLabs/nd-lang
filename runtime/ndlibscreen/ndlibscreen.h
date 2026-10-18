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

/** @brief VTPCUR: cursor position. @param pb the frame of the caller. */
void planc_p_VTPCUR(uint32_t pb);
/** @brief VTDSCR: viewport. @param pb the frame of the caller. */
void planc_p_VTDSCR(uint32_t pb);
/** @brief VTCREC: clear a rectangle. @param pb the frame of the caller. */
void planc_p_VTCREC(uint32_t pb);
/** @brief VTWBUF: flush. @param pb the frame of the caller. */
void planc_p_VTWBUF(uint32_t pb);
/** @brief VTINBT: read one key. @param pb the frame of the caller. */
void planc_p_VTINBT(uint32_t pb);

/* PLANC-SCREEN-H (SCREEN:SYMB) */

/** @brief BYTDIS: display bytes at a position. @param pb the frame of the caller. */
void planc_p_BYTDIS(uint32_t pb);
/** @brief INTDIS: display an integer. @param pb the frame of the caller. */
void planc_p_INTDIS(uint32_t pb);
/** @brief FRAME: a frame of line drawing characters. @param pb the frame of the caller. */
void planc_p_FRAME(uint32_t pb);
/** @brief FULLBAR: a bar of dashes. @param pb the frame of the caller. */
void planc_p_FULLBAR(uint32_t pb);
/** @brief BLANKSCREEN: clear the screen. @param pb the frame of the caller. */
void planc_p_BLANKSCREEN(uint32_t pb);
/** @brief RESETSCREEN: give the terminal back. @param pb the frame of the caller. */
void planc_p_RESETSCREEN(uint32_t pb);

#endif
