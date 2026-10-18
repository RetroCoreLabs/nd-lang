/*
 * screen_planc.c - the PLANC-SCREEN-H routines the chat client calls (SCREEN:SYMB): BYTDIS,
 * INTDIS, FRAME, FULLBAR, BLANKSCREEN and RESETSCREEN, as host C on top of vt100.c.
 *
 * What is behind them. PLANC-SCREEN-H is a small library ND shipped on a floppy
 * (NDInsight, Installation/Software/ND-PLANC-SCREEN-H/README.md); its code is INTERF.NRF /
 * INTRF1B.BRF and it calls VTM. There is no source and no manual. The behaviour here is
 * read from the bytes the real INTERF sent to a VT100 on real SINTRAN: the console stream
 * of the real chat client (docs/chat/status.md section 12), decoded in order. Each routine
 * says what was measured. A parameter the chat never gives a value other than the one it
 * does give is only as good as that.
 *
 * Coordinates are counted from the viewport (vt100.h), 1,1 at its top left.
 */
#include "ndlibscreen.h"

#include "planc_rt.h"
#include "vt100.h"

enum
{
    ARG_BASE = 20,
    MAX_TEXT = 512
};

static uint32_t frame_of(uint32_t pb)
{
    return planc_ld4(pb + 8u);
}
static uint32_t arg(uint32_t r, unsigned i)
{
    return planc_ld4(r + ARG_BASE + (4u * i));
}
static int iarg(uint32_t r, unsigned i)
{
    return (int)planc_s4(arg(r, i));
}

static void finish(void)
{
    planc_w1 = 0u;
    planc_k = 0;
}

/* A BYTES parameter at word `i`: address of element 0, lowest index, highest index. */
static void bytes_of(uint32_t r, unsigned i, uint32_t *at, int *length)
{
    uint32_t low = arg(r, i + 1u);
    uint32_t high = arg(r, i + 2u);
    *at = arg(r, i) + low;
    *length = planc_s4(high) >= planc_s4(low) ? (int)(high - low) + 1 : 0;
}

/* The bytes of a BYTES parameter, at most MAX_TEXT of them. */
static int fetch(uint32_t r, unsigned i, uint8_t *out)
{
    uint32_t at;
    int n;
    int k;
    bytes_of(r, i, &at, &n);
    if (n > MAX_TEXT)
    {
        n = MAX_TEXT;
    }
    for (k = 0; k < n; k++)
    {
        out[k] = (uint8_t)planc_ld1(at + (uint32_t)k);
    }
    return n;
}

/* Does the format text of a frame say SPACE-FILL? (the only one the chat gives) */
static int is_space_fill(uint32_t r, unsigned i)
{
    static const char want[] = "SPACE-FILL";
    uint8_t text[MAX_TEXT];
    int n = fetch(r, i, text);
    int k;
    if (n != (int)sizeof want - 1)
    {
        return 0;
    }
    for (k = 0; k < n; k++)
    {
        if (text[k] != (uint8_t)want[k])
        {
            return 0;
        }
    }
    return 1;
}

/* BYTDIS(row, column, width, text, format): the text at the position. Width 0 is the length
 * of the text; a width greater than the text pads with blanks, a smaller one cuts (measured:
 * the lines of the chat are padded by the program itself, and bytdis(2, 3, 0, ' NDCHAT
 * 2.1 ', '') writes just the text). The format text is empty in every call of the chat. A
 * text that does not start inside the viewport is not drawn. */
void planc_p_BYTDIS(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    uint8_t text[MAX_TEXT + 1];
    int row = iarg(r, 0);
    int column = iarg(r, 1);
    int width = iarg(r, 2);
    int n = fetch(r, 3, text);
    int i;
    vt_begin();
    if (width == 0)
    {
        width = n;
    }
    if (width > MAX_TEXT)
    {
        width = MAX_TEXT;
    }
    for (i = n; i < width; i++)
    {
        text[i] = ' ';
    }
    if (vt_move(row, column))
    {
        vt_write(text, width, column);
    }
    finish();
}

/* INTDIS(row, column, width, value, format): the number in decimal, right aligned in the
 * width (measured: intdis(2, 26, 4, 0) is ESC [ 2 ; 2 6 H and "   0"). Width 0 is as many
 * as the number takes. A number wider than the width: all digits, NOT MEASURED. */
void planc_p_INTDIS(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int row = iarg(r, 0);
    int column = iarg(r, 1);
    int width = iarg(r, 2);
    int32_t value = planc_s4(arg(r, 3));
    uint8_t text[24];
    char digits[12];
    int count = 0;
    int n = 0;
    int i;
    uint32_t magnitude = value < 0 ? 0u - (uint32_t)value : (uint32_t)value;
    vt_begin();
    do
    {
        digits[count++] = (char)('0' + (magnitude % 10u));
        magnitude /= 10u;
    } while (magnitude);
    if (value < 0)
    {
        digits[count++] = '-';
    }
    if (width > 20)
    {
        width = 20;
    }
    for (i = count; i < width; i++)
    {
        text[n++] = ' ';
    }
    while (count > 0)
    {
        text[n++] = (uint8_t)digits[--count];
    }
    if (vt_move(row, column))
    {
        vt_write(text, n, column);
    }
    finish();
}

/* One run of `count` copies of a line drawing letter. */
static void run(uint8_t letter, int count)
{
    int i;
    for (i = 0; i < count; i++)
    {
        vt_graphic(letter);
    }
}

/* FRAME(row, column, height, width, format): a box of line drawing characters whose top
 * left corner is at the position. Measured for frame(1, 1, 24, 80, 'SPACE-FILL'): the top
 * line (the cursor moved there, then corner, 78 horizontals, corner), then the bottom line
 * (cursor moved, corner, 78 horizontals, corner), then each row between: cursor moved to
 * its first column, a vertical, 78 blanks, a vertical. Every line-drawing character is
 * wrapped in SO and SI on its own. "SPACE-FILL" fills the inside with blanks. Another
 * format draws no blanks, and only the two verticals of each row: NOT MEASURED. */
void planc_p_FRAME(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int row = iarg(r, 0);
    int column = iarg(r, 1);
    int height = iarg(r, 2);
    int width = iarg(r, 3);
    int fill = is_space_fill(r, 4);
    int y;
    int i;
    vt_begin();
    if (height >= 2 && width >= 2)
    {
        if (vt_move(row, column))
        {
            vt_graphic(VTG_CORNER_UL);
            run(VTG_HORIZONTAL, width - 2);
            vt_graphic(VTG_CORNER_UR);
        }
        if (vt_move(row + height - 1, column))
        {
            vt_graphic(VTG_CORNER_LL);
            run(VTG_HORIZONTAL, width - 2);
            vt_graphic(VTG_CORNER_LR);
        }
        for (y = row + 1; y < row + height - 1; y++)
        {
            if (!vt_move(y, column))
            {
                continue;
            }
            vt_graphic(VTG_VERTICAL);
            if (fill)
            {
                for (i = 0; i < width - 2; i++)
                {
                    vt_put(' ');
                }
                vt_graphic(VTG_VERTICAL);
            }
            else if (vt_move(y, column + width - 1))
            {
                vt_graphic(VTG_VERTICAL); /* the right side only            */
            }
        }
    }
    finish();
}

/* FULLBAR(row, column, height, width): `height` rows of `width` dashes (measured:
 * fullbar(3, 2, 1, 78) is ESC [ 3 ; 2 H and 78 plain hyphens, not line drawing
 * characters). */
void planc_p_FULLBAR(uint32_t pb)
{
    uint32_t r = frame_of(pb);
    int row = iarg(r, 0);
    int column = iarg(r, 1);
    int height = iarg(r, 2);
    int width = iarg(r, 3);
    int y;
    int i;
    vt_begin();
    for (y = row; y < row + height; y++)
    {
        if (!vt_move(y, column))
        {
            continue;
        }
        if (width > vt_viewport_columns() - column + 1)
        {
            width = vt_viewport_columns() - column + 1;
        }
        for (i = 0; i < width; i++)
        {
            vt_put('-');
        }
    }
    finish();
}

/* BLANKSCREEN: clears the screen. Measured at the end of the real client: ESC [ 2 J, then
 * ESC [ 1 ; 1 H. The first call of all also starts the terminal (vt_begin). With a viewport
 * that is not the whole screen the rectangle is cleared with blanks instead (the manual
 * of VTM-VIEWPORT says blankscreen is counted from the viewport; the bytes are NOT
 * MEASURED). */
void planc_p_BLANKSCREEN(uint32_t pb)
{
    (void)pb;
    vt_begin();
    if (vt_viewport_rows() == VT_ROWS && vt_viewport_columns() == VT_COLUMNS)
    {
        vt_put(VT_ESC);
        vt_put('[');
        vt_put('2');
        vt_put('J');
        vt_move_physical(1, 1);
    }
    else
    {
        int y;
        int i;
        for (y = 1; y <= vt_viewport_rows(); y++)
        {
            vt_move(y, 1);
            for (i = 0; i < vt_viewport_columns(); i++)
            {
                vt_put(' ');
            }
        }
        vt_move(1, 1);
    }
    finish();
}

/* RESETSCREEN: gives the terminal back: ESC > and ESC [ q (measured). */
void planc_p_RESETSCREEN(uint32_t pb)
{
    (void)pb;
    vt_end();
    finish();
}
