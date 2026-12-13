/*
 * vtm_planc.c - the VTM routines the chat client calls, as host C: VTPCUR, VTDSCR, VTCREC,
 * VTWBUF and VTINBT. See vt100.h for where each behaviour comes from.
 *
 * All five are `ROUTINE VOID, INTEGER (...)` in the client (CHAT.PLNC 148 to 176): the
 * out-value is a status, 0 when it went well (VTM-API-REFERENCE.md: "Status came back 0
 * on every one of about forty calls"). The frame is read as in src/planc/runtime/ndlibxmsg/xmp_planc.c:
 * parameters at R + 20, four bytes each.
 */
#include "ndlibscreen.h"

#include "planc_mon_ndmon.h"
#include "planc_rt.h"
#include "vt100.h"

enum
{
    ARG_BASE = 20
};

static uint32_t frame_of(uint32_t pb)
{
    return planc_ld4(pb + 8u);
}
static int arg(uint32_t r, unsigned i)
{
    return (int)planc_s4(planc_ld4(r + ARG_BASE + (4u * i)));
}

static void finish(uint32_t status)
{
    planc_w1 = status;
    planc_k = 0;
}

/* VTPCUR(line, position): the cursor to line `line`, position `position`, counted from the
 * top left of the viewport. "VTPCUR is (LINE, POSITION) - row first. MEASURED; two vendor
 * programs name the arguments the other way round and the machine disagrees"
 * (CHAT.PLNC 147). */
void planc_p_VTPCUR(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    vt_begin();
    vt_move(arg(r, 0), arg(r, 1));
    finish(0u);
}

/* VTDSCR(row1, column1, row2, column2): the viewport. "It moves VTM's origin, it CLIPS, and
 * it does NOT nest - a second call replaces the first and reads its rectangle against the
 * physical screen" (CHAT.PLNC 152). (1, 1, -1, -1) gives the whole screen back (CHAT.PLNC
 * 2400). No bytes are sent: the stream of the real client has none for it. */
void planc_p_VTDSCR(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int r1 = arg(r, 0);
    int c1 = arg(r, 1);
    int r2 = arg(r, 2);
    int c2 = arg(r, 3);
    vt_begin();
    if (r2 < 0 || c2 < 0)
    {
        vt_viewport_full();
    }
    else
    {
        vt_viewport_set(r1, c1, r2, c2);
    }
    finish(0u);
}

/* VTCREC(row1, column1, row2, column2): clears a rectangle, counted from the viewport. One
 * cursor move and a run of blanks for each row (measured: VTCREC(2, 2, 2, 79) is
 * ESC [ 2 ; 2 H and 78 blanks). */
void planc_p_VTCREC(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int row1 = arg(r, 0);
    int col1 = arg(r, 1);
    int row2 = arg(r, 2);
    int col2 = arg(r, 3);
    int row;
    int i;
    int width;
    vt_begin();
    for (row = row1; row <= row2; row++)
    {
        if (!vt_move(row, col1))
        {
            continue;
        }
        width = col2 - col1 + 1;
        if (width > vt_viewport_columns() - col1 + 1)
        {
            width = vt_viewport_columns() - col1 + 1;
        }
        for (i = 0; i < width; i++)
        {
            vt_put(' ');
        }
    }
    finish(0u);
}

/* VTWBUF: "FLUSHES. No arguments. Without it, anything drawn without a keystroke behind it
 * sits in VTM's buffer and the program looks dead" (CHAT.PLNC 157). The bytes of this
 * library go to the runtime's terminal buffer, so that is what is flushed. */
void planc_p_VTWBUF(uint32_t pb)
{
    (void)pb;
    vt_begin();
    planc_terminal_flush();
    finish(0u);
}

static int key_get(void)
{
    return planc_mon_inbyte(1u);
}
static int key_waiting(void)
{
    return planc_mon_input_waiting();
}

/* VTINBT(device, mode, key WRITE, argument 4): one key, decoded (VTM-API-REFERENCE.md,
 * measured with KEYPROB.PLNC). Argument 3 is the key and the only out-value; the others
 * are not used ("the 2 and the 3 are STAR-TREK's, still not understood"). The call waits
 * if no key is there; the client asks MON66 first. */
void planc_p_VTINBT(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    vt_begin();
    planc_st4(r + ARG_BASE + 8u, (uint32_t)vt_read_key(key_get, key_waiting));
    finish(0u);
}
