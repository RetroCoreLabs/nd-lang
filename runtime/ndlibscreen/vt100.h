/*
 * vt100.h - the terminal model of ndlibscreen: what the VTM library does for a DEC VT100
 * (terminal type 6, 80 columns), as host C.
 *
 * WHAT VTM IS. VTM (Virtual Terminal Manager) is ND's library for screen programs. It
 * knows the terminal by its type number, looks the type up in a table file
 * (DDBTABLES-E:VTM on SINTRAN) and turns calls like "put the cursor at line 5, position 7"
 * into the bytes that terminal wants. There is no source; its manual number is "Internal"
 * (NDInsight, Developer/Languages/Application/VTM-API-REFERENCE.md).
 *
 * WHERE THIS CODE'S BEHAVIOUR COMES FROM. In this order:
 *   1. THE BYTES THE REAL LIBRARY SENT. The chat client was run on real SINTRAN (emulated
 *      ND-100 and ND-5000, real VTM) on a terminal of type 6, and the console stream was
 *      kept (docs/chat/status.md section 12, files RR.con). Every escape sequence below that
 *      says "measured" is read from that stream, in order, not searched for.
 *   2. The measurements in NDInsight Developer/Languages/Application: VTM-API-REFERENCE.md,
 *      VTM-KEY-CODES.md, VTM-VIEWPORT-HOW-TO-USE-IT.md and PLANC-VTM-PROGRAMMING-GUIDE.md
 *      (the key codes of type 6 and the word CTYTP of a VT100, 0xEC06).
 *   3. The comments in CHAT.PLNC, where the author recorded what he saw.
 * What none of these says is marked NOT MEASURED.
 *
 * ONLY TERMINAL TYPE 6 is written. Another type stops the program with a message that
 * names it; no other terminal gets VT100 bytes by guess.
 */
#ifndef VT100_H
#define VT100_H

#include <stdint.h>

/* Control bytes used by the sequences. */
enum vt_control {
    VT_ESC = 0x1B,
    VT_SO = 0x0E,               /* shift out: use the G1 set, the line drawing characters */
    VT_SI = 0x0F                /* shift in: back to G0, ASCII                            */
};

/* The VT100 line drawing characters, as the letters they are in the G1 set (DEC special
 * graphics). Measured: the frame of the chat is G_CORNER_UL, then G_HORIZONTAL x 78,
 * then G_CORNER_UR; the sides are G_VERTICAL. */
enum vt_graphic {
    VTG_CORNER_UL = 'l',        /* upper left corner  */
    VTG_CORNER_UR = 'k',        /* upper right corner */
    VTG_CORNER_LL = 'm',        /* lower left corner  */
    VTG_CORNER_LR = 'j',        /* lower right corner */
    VTG_HORIZONTAL = 'q',
    VTG_VERTICAL = 'x'
};

/* The model number of the terminal and the word CTYTP VTM stores for it: bits 15 ND, 14 VDU,
 * 13 BS, 11 CPOS, 10 ESC set and 12 FF clear, plus the model (PLANC-VTM-PROGRAMMING-GUIDE.md
 * 4.1, measured -5114 = 0xEC06 on a VT100 line). */
enum vt_terminal {
    VT_TYPE_VT100 = 6,
    VT_CTYTP_VT100_ATTRIBUTES = 0xEC00,
    VT_ROWS = 24,
    VT_COLUMNS = 80
};

/* Starts the terminal the first time any routine of VTM or PLANC-SCREEN-H is called:
 * checks the terminal type, completes the word CTYTP (VTM does that "on the first VTM call"),
 * and sends the start-up sequence
 *      ESC <   ESC [ ? 3 l   ESC =   ESC ( B   ESC ) 0   ESC [ 1 ; 1 H
 * (measured: the stream of the real client at its first screen call). Later calls do
 * nothing. */
void vt_begin(void);

/* The end: ESC >  ESC [ q  (measured, RESETSCREEN). Forgets the start, so that the next
 * routine starts the terminal again. */
void vt_end(void);

/* One byte to the terminal. */
void vt_put(uint8_t byte);

/* ESC [ row ; column H, in PHYSICAL numbers. */
void vt_move_physical(int row, int column);

/* One line drawing character: SO, the letter, SI. Each one is wrapped on its own
 * (measured: "SO l SI SO q SI SO q SI ..."). */
void vt_graphic(uint8_t letter);

/* The viewport (VTDSCR): a rectangle of the physical screen; every position a program
 * gives is counted from its top left corner, and what falls outside is cut off. Whole
 * screen is the start and what VTDSCR(1,1,-1,-1) gives back. */
void vt_viewport_set(int row1, int column1, int row2, int column2);
void vt_viewport_full(void);
int vt_viewport_rows(void);
int vt_viewport_columns(void);

/* A position of the viewport (1,1 is its top left) as a physical position. Returns 0 when
 * it lies outside the viewport (nothing is drawn there). */
int vt_physical(int row, int column, int *physical_row, int *physical_column);

/* Puts the cursor at a viewport position. Returns 0 (and moves nothing) when it lies
 * outside. */
int vt_move(int row, int column);

/* `text` of `length` bytes at the cursor, cut at the right edge of the viewport. */
void vt_write(const uint8_t *text, int length, int column);

/* Reads one key as VTM's VTINBT gives it (type 6, VTM-KEY-CODES.md). `get` returns the next
 * byte of the terminal (-1 at the end), `waiting` how many bytes are there now. */
int vt_read_key(int (*get)(void), int (*waiting)(void));

#endif
