/*
 * vt100.c - the terminal model of ndlibscreen. See vt100.h for what it is and where its
 * behaviour comes from.
 */
#include "vt100.h"

#include "planc_rt.h"

#include <ndmon/mon_terminal_state.h>

#include <stdio.h>
#include <stdlib.h>

/* The key codes VTM gives for type 6 (VTM-KEY-CODES.md section 2, measured on D100
 * 2026-08-25 with KEYPROB.PLNC). */
enum vt_key
{
    KEY_BACKSPACE_SENT = 8, /* the byte the terminal sends                       */
    KEY_BACKSPACE = 127,    /* "Ctrl-H / Backspace: 8 -> TRANSLATED to 127"      */
    KEY_UP = 28,
    KEY_DOWN = 11,
    KEY_RIGHT = 24,
    KEY_LEFT = 8,
    KEY_FIND = 130,        /* ESC [ 1 ~ */
    KEY_INSERT_HERE = 133, /* ESC [ 2 ~ */
    KEY_REMOVE = 129,      /* ESC [ 3 ~ */
    KEY_SELECT = 160,      /* ESC [ 4 ~ */
    KEY_PREV_SCREEN = 201, /* ESC [ 5 ~, page up   */
    KEY_NEXT_SCREEN = 197, /* ESC [ 6 ~, page down */
    KEY_PF1 = 29,          /* ESC O P: "ESC O P gave 29" (the other three were
                                       inconsistent and are NOT decoded) */
    KEY_ESCAPE = 27
};

enum
{
    PARITY_MASK = 0x7F,
    MAX_SEQUENCE = 8
};

static int started;
static int view_row1 = 1, view_col1 = 1, view_row2 = VT_ROWS, view_col2 = VT_COLUMNS;

void vt_put(uint8_t byte)
{
    planc_outbt(1u, byte);
}

static void put_text(const char *s)
{
    while (*s)
    {
        vt_put((uint8_t)*s++);
    }
}

static void put_number(int n)
{
    char digits[12];
    int count = 0;
    if (n < 0)
    {
        n = 0;
    }
    do
    {
        digits[count++] = (char)('0' + (n % 10));
        n /= 10;
    } while (n);
    while (count > 0)
    {
        vt_put((uint8_t)digits[--count]);
    }
}

void vt_move_physical(int row, int column)
{
    vt_put(VT_ESC);
    vt_put('[');
    put_number(row);
    vt_put(';');
    put_number(column);
    vt_put('H');
}

void vt_graphic(uint8_t letter)
{
    vt_put(VT_SO);
    vt_put(letter);
    vt_put(VT_SI);
}

void vt_begin(void)
{
    int32_t type;
    if (started)
    {
        return;
    }
    /* the terminal type: what the monitor library says (ND500X_TERMINAL_TYPE, else 6), or
     * the word VTM stored on an earlier run in this program */
    type = mon_get_terminal_type(1);
    if (type == 0)
    {
        const char *e = getenv("ND500X_TERMINAL_TYPE");
        type = e && e[0] ? (int32_t)strtol(e, NULL, 0) : VT_TYPE_VT100;
    }
    if ((type & 0xFF) != VT_TYPE_VT100)
    {
        char why[160];
        snprintf(why, sizeof why,
                 "terminal type %d: the host screen library knows only type 6 (DEC VT100, "
                 "80 columns)",
                 (int)(type & 0xFF));
        planc_stop(why);
    }
    /* VTM "completes" the word on its first call: the attribute bits are added to the model
     * (PLANC-VTM-PROGRAMMING-GUIDE.md 4.3). 0xEC06 as a signed 16-bit number is -5114,
     * what MON16 gave on the real VT100 line. */
    mon_set_terminal_type(1, (int32_t)(int16_t)(VT_CTYTP_VT100_ATTRIBUTES | VT_TYPE_VT100));
    /* measured start-up: ESC < , ESC [ ? 3 l , ESC = , ESC ( B , ESC ) 0 , ESC [ 1 ; 1 H
     *   ESC <       ANSI mode (leave VT52 mode)
     *   ESC [?3l    80 columns
     *   ESC =       keypad in application mode
     *   ESC ( B     G0 is ASCII
     *   ESC ) 0     G1 is the line drawing set
     *   ESC [1;1H   cursor to the top left */
    vt_put(VT_ESC);
    vt_put('<');
    put_text("\033[?3l");
    put_text("\033=");
    put_text("\033(B");
    put_text("\033)0");
    vt_move_physical(1, 1);
    started = 1;
}

void vt_end(void)
{
    if (!started)
    {
        return; /* nothing was started: nothing to end           */
    }
    /* measured, RESETSCREEN: ESC > (keypad back to numbers) and ESC [ q (lamps off) */
    put_text("\033>");
    put_text("\033[q");
    started = 0;
}

/* ---- the viewport -------------------------------------------------------------------- */

void vt_viewport_set(int row1, int column1, int row2, int column2)
{
    view_row1 = row1;
    view_col1 = column1;
    view_row2 = row2;
    view_col2 = column2;
}

void vt_viewport_full(void)
{
    vt_viewport_set(1, 1, VT_ROWS, VT_COLUMNS);
}
int vt_viewport_rows(void)
{
    return view_row2 - view_row1 + 1;
}
int vt_viewport_columns(void)
{
    return view_col2 - view_col1 + 1;
}

int vt_physical(int row, int column, int *physical_row, int *physical_column)
{
    if (row < 1 || column < 1 || row > vt_viewport_rows() || column > vt_viewport_columns())
    {
        return 0;
    }
    *physical_row = view_row1 + row - 1;
    *physical_column = view_col1 + column - 1;
    return 1;
}

int vt_move(int row, int column)
{
    int pr;
    int pc;
    if (!vt_physical(row, column, &pr, &pc))
    {
        return 0;
    }
    vt_move_physical(pr, pc);
    return 1;
}

void vt_write(const uint8_t *text, int length, int start_column)
{
    int room = vt_viewport_columns() - start_column + 1;
    int i;
    if (length > room)
    {
        length = room; /* cut at the right edge: VTM CLIPS            */
    }
    for (i = 0; i < length; i++)
    {
        vt_put(text[i]);
    }
}

/* ---- keys ----------------------------------------------------------------------------- */

/* Bytes read ahead and found not to belong to a sequence VTM knows: they are given out
 * one by one afterwards ("ESC then a gave two codes, 27 then 97"). */
static int pushback[MAX_SEQUENCE];
static int pushed;

int vt_read_key(int (*get)(void), int (*waiting)(void))
{
    int b;
    int seq[MAX_SEQUENCE];
    int n = 0;
    int i;
    int number = 0;
    int have_number = 0;

    if (pushed > 0)
    {
        b = pushback[0];
        for (i = 1; i < pushed; i++)
        {
            pushback[i - 1] = pushback[i];
        }
        pushed--;
        return b;
    }
    b = get();
    if (b < 0)
    {
        return 0;
    }
    b &= PARITY_MASK; /* "parity already stripped"                  */
    if (b == KEY_BACKSPACE_SENT)
    {
        return KEY_BACKSPACE;
    }
    if (b != KEY_ESCAPE || waiting() <= 0)
    {
        return b;
    }

    /* an escape sequence: read it all, then give ONE code ("VTINBT consumes all of them
     * in one call", VTM-API-REFERENCE.md) */
    i = get();
    if (i < 0)
    {
        return b;
    }
    seq[n++] = i & PARITY_MASK;
    if (seq[0] == 'O' && waiting() > 0)
    { /* SS3: ESC O P is PF1                */
        i = get();
        if (i >= 0)
        {
            seq[n++] = i & PARITY_MASK;
            if (seq[1] == 'P')
            {
                return KEY_PF1;
            }
        }
    }
    else if (seq[0] == '[')
    { /* CSI                                */
        while (waiting() > 0 && n < MAX_SEQUENCE)
        {
            i = get();
            if (i < 0)
            {
                break;
            }
            i &= PARITY_MASK;
            seq[n++] = i;
            if (i >= '0' && i <= '9')
            {
                number = (number * 10) + (i - '0');
                have_number = 1;
                continue;
            }
            if (i == ';')
            {
                continue;
            }
            if (i == 'A')
            {
                return KEY_UP;
            }
            if (i == 'B')
            {
                return KEY_DOWN;
            }
            if (i == 'C')
            {
                return KEY_RIGHT;
            }
            if (i == 'D')
            {
                return KEY_LEFT;
            }
            if (i == '~' && have_number)
            {
                switch (number)
                {
                case 1:
                    return KEY_FIND;
                case 2:
                    return KEY_INSERT_HERE;
                case 3:
                    return KEY_REMOVE;
                case 4:
                    return KEY_SELECT;
                case 5:
                    return KEY_PREV_SCREEN;
                case 6:
                    return KEY_NEXT_SCREEN;
                default:
                    break;
                }
            }
            break; /* a final byte that is not known     */
        }
    }
    /* not a sequence VTM knows: the escape, and then the bytes that followed it */
    for (i = 0; i < n; i++)
    {
        pushback[pushed++] = seq[i];
    }
    return KEY_ESCAPE;
}
