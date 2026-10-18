/*
 * test_screen.c - unit tests of ndlibscreen: the VTM routines and the PLANC-SCREEN-H
 * routines of the chat client, for a VT100 (terminal type 6).
 *
 * EVERY EXPECTED BYTE STRING HERE IS READ FROM A REAL RUN. The real chat client ran on
 * real SINTRAN (emulated ND-100/ND-5000, real VTM and PLANC-SCREEN-H) on a terminal of
 * type 6, and its console stream was kept (docs/chat/status.md section 12). The stream
 * was decoded token by token, in order; the sequences below are what it holds:
 *   start of the program    ESC < ESC [ ? 3 l ESC = ESC ( B ESC ) 0 ESC [ 1 ; 1 H, then
 *                           ESC [ 2 J ESC [ 1 ; 1 H           (the first call: blankscreen)
 *   frame(1,1,24,80,'SPACE-FILL')  see test_frame
 *   fullbar(3,2,1,78)       ESC [ 3 ; 2 H and 78 hyphens
 *   intdis(2,26,4,0,'')     ESC [ 2 ; 2 6 H and "   0"
 *   VTCREC(2,2,2,79)        ESC [ 2 ; 2 H and 78 blanks
 *   the panel of "who is here": VTDSCR(9,25,15,55), then frame(1,1,7,31): the corners at
 *                           physical (9,25) and (15,25), 29 horizontals, the sides at
 *                           rows 10 to 14
 *   the end of the program  ESC [ 2 J ESC [ 1 ; 1 H, then (resetscreen) ESC > ESC [ q
 * The key codes are those of VTM-KEY-CODES.md (measured on D100 with KEYPROB).
 */
#include "ndlibscreen.h"
#include "planc_mon_ndmon.h"
#include "planc_rt.h"
#include "vt100.h"

#include <ndmon/mon_terminal_state.h>

#include <stdio.h>
#include <string.h>

static int failures;
static int checks;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("FAILED line %d: %s\n", __LINE__, #cond);                                       \
        }                                                                                          \
    } while (0)

/* what was sent to the terminal */
static char seen[16384];
static size_t nseen;

static void catch_byte(uint8_t byte)
{
    if (nseen + 1 < sizeof seen)
    {
        seen[nseen++] = (char)byte;
    }
    seen[nseen] = 0;
}

static void forget(void)
{
    planc_terminal_flush();
    nseen = 0;
    seen[0] = 0;
}

static int same(const char *want)
{
    planc_terminal_flush();
    return strcmp(seen, want) == 0;
}

/* Appends `s` to the text in `to`, which has room for `room` bytes; the result ends in 0. */
static void put(char *to, size_t room, const char *s)
{
    size_t used = strlen(to);

    if (used < room)
    {
        snprintf(to + used, room - used, "%s", s);
    }
}

/* a string that ends where the tests of this file want: `n` copies of `s` */
static void repeat(char *to, size_t room, const char *s, int n)
{
    int i;
    to[0] = 0;
    for (i = 0; i < n; i++)
    {
        put(to, room, s);
    }
}

static uint32_t area;
#define CALLER   (area)
#define FRAME    (area + 256u)
#define DATA     (area + 2048u)
#define PARAM(i) (FRAME + 20u + (4u * (uint32_t)(i)))

static void call(void (*routine)(uint32_t))
{
    planc_st4(CALLER + 8u, FRAME);
    planc_k = 1;
    planc_w1 = 99u;
    routine(CALLER);
    CHECK(planc_k == 0);
    CHECK(planc_w1 == 0u);
}

static void bytes_param(unsigned i, const char *text, uint32_t at)
{
    uint32_t n = (uint32_t)strlen(text);
    uint32_t k;
    for (k = 0; k < n; k++)
    {
        planc_st1(at + k, (uint8_t)text[k]);
    }
    planc_st4(PARAM(i), at);
    planc_st4(PARAM(i + 1), 0u);
    planc_st4(PARAM(i + 2), n - 1u);
}

/* an empty BYTES: highest below lowest */
static void no_bytes(unsigned i)
{
    planc_st4(PARAM(i), DATA);
    planc_st4(PARAM(i + 1), 0u);
    planc_st4(PARAM(i + 2), 0xFFFFFFFFu);
}

static void four(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    planc_st4(PARAM(0), a);
    planc_st4(PARAM(1), b);
    planc_st4(PARAM(2), c);
    planc_st4(PARAM(3), d);
}

/* The first call of a program: the terminal is started, then the screen is cleared. */
static void test_start_and_end(void)
{
    forget();
    call(planc_p_BLANKSCREEN);
    CHECK(same("\033<\033[?3l\033=\033(B\033)0\033[1;1H\033[2J\033[1;1H"));
    /* the word CTYTP is complete after the first call: 0xEC06 as a 16-bit number is -5114,
     * what MON16 gave on the real VT100 line, with the bits VDU (16384) and CPOS (2048) set -
     * what the client reads to decide it can draw */
    CHECK(mon_get_terminal_type(1) == -5114);
    forget();
    call(planc_p_BLANKSCREEN); /* a second call: no start-up again     */
    CHECK(same("\033[2J\033[1;1H"));
    forget();
    call(planc_p_RESETSCREEN);
    CHECK(same("\033>\033[q"));
    forget();
    call(planc_p_RESETSCREEN); /* nothing started: nothing to end      */
    CHECK(same(""));
    call(planc_p_BLANKSCREEN); /* started again after the end          */
    CHECK(strncmp(seen, "\033<", 2) == 0);
}

/* frame(1,1,24,80,'SPACE-FILL'): top line, bottom line, then rows 2 to 23. */
static void test_frame(void)
{
    char want[16384];
    char part[512];
    char row[32];
    int y;

    forget();
    planc_st4(PARAM(0), 1u);
    planc_st4(PARAM(1), 1u);
    planc_st4(PARAM(2), 24u);
    planc_st4(PARAM(3), 80u);
    bytes_param(4, "SPACE-FILL", DATA);
    call(planc_p_FRAME);
    snprintf(want, sizeof want, "%s", "\033[1;1H\016l\017");
    repeat(part, sizeof part, "\016q\017", 78);
    put(want, sizeof want, part);
    put(want, sizeof want, "\016k\017\033[24;1H\016m\017");
    put(want, sizeof want, part);
    put(want, sizeof want, "\016j\017");
    for (y = 2; y <= 23; y++)
    {
        snprintf(row, sizeof row, "\033[%d;1H\016x\017", y);
        put(want, sizeof want, row);
        repeat(part, sizeof part, " ", 78);
        put(want, sizeof want, part);
        put(want, sizeof want, "\016x\017");
    }
    CHECK(same(want));
}

static void test_bar_and_text(void)
{
    char want[256];
    char part[512];

    forget();
    four(3u, 2u, 1u, 78u);
    call(planc_p_FULLBAR);
    repeat(part, sizeof part, "-", 78);
    snprintf(want, sizeof want, "%s", "\033[3;2H");
    put(want, sizeof want, part);
    CHECK(same(want));

    /* intdis(2,26,4,0,''): right aligned in 4 */
    forget();
    planc_st4(PARAM(0), 2u);
    planc_st4(PARAM(1), 26u);
    planc_st4(PARAM(2), 4u);
    planc_st4(PARAM(3), 0u);
    no_bytes(4);
    call(planc_p_INTDIS);
    CHECK(same("\033[2;26H   0"));

    /* bytdis with width 0: just the text; with a width: padded */
    forget();
    planc_st4(PARAM(0), 1u);
    planc_st4(PARAM(1), 4u);
    planc_st4(PARAM(2), 0u);
    bytes_param(3, " NDCHAT 2.1 ", DATA + 100u);
    no_bytes(6);
    call(planc_p_BYTDIS);
    CHECK(same("\033[1;4H NDCHAT 2.1 "));
    forget();
    planc_st4(PARAM(2), 8u);
    bytes_param(3, "ab", DATA + 100u);
    call(planc_p_BYTDIS);
    CHECK(same("\033[1;4Hab      "));
    forget();
    planc_st4(PARAM(2), 2u); /* a width smaller than the text cuts   */
    bytes_param(3, "abcdef", DATA + 100u);
    call(planc_p_BYTDIS);
    CHECK(same("\033[1;4Hab"));

    /* VTCREC(2,2,2,79): one move and 78 blanks; VTPCUR(22,4): a move */
    forget();
    four(2u, 2u, 2u, 79u);
    call(planc_p_VTCREC);
    repeat(part, sizeof part, " ", 78);
    snprintf(want, sizeof want, "%s", "\033[2;2H");
    put(want, sizeof want, part);
    CHECK(same(want));
    forget();
    planc_st4(PARAM(0), 22u);
    planc_st4(PARAM(1), 4u);
    call(planc_p_VTPCUR);
    CHECK(same("\033[22;4H"));
}

/* The panel of "who is here": the viewport moves the origin, and nothing is sent for it. */
static void test_viewport(void)
{
    char want[2048];
    char part[512];
    char row[32];
    int y;

    forget();
    four(9u, 25u, 15u, 55u);
    call(planc_p_VTDSCR);
    CHECK(same(""));
    planc_st4(PARAM(0), 1u);
    planc_st4(PARAM(1), 1u);
    planc_st4(PARAM(2), 7u);
    planc_st4(PARAM(3), 31u);
    bytes_param(4, "SPACE-FILL", DATA);
    call(planc_p_FRAME);
    snprintf(want, sizeof want, "%s", "\033[9;25H\016l\017");
    repeat(part, sizeof part, "\016q\017", 29);
    put(want, sizeof want, part);
    put(want, sizeof want, "\016k\017\033[15;25H\016m\017");
    put(want, sizeof want, part);
    put(want, sizeof want, "\016j\017");
    for (y = 10; y <= 14; y++)
    {
        snprintf(row, sizeof row, "\033[%d;25H\016x\017", y);
        put(want, sizeof want, row);
        repeat(part, sizeof part, " ", 29);
        put(want, sizeof want, part);
        put(want, sizeof want, "\016x\017");
    }
    CHECK(same(want));

    /* inside the viewport a position is counted from its corner: VTPCUR(2,3) is (10,27) */
    forget();
    planc_st4(PARAM(0), 2u);
    planc_st4(PARAM(1), 3u);
    call(planc_p_VTPCUR);
    CHECK(same("\033[10;27H"));
    /* and what lies outside is not drawn */
    forget();
    planc_st4(PARAM(0), 8u);
    planc_st4(PARAM(1), 1u);
    call(planc_p_VTPCUR);
    CHECK(same(""));
    /* (1, 1, -1, -1) gives the whole screen back */
    four(1u, 1u, 0xFFFFFFFFu, 0xFFFFFFFFu);
    call(planc_p_VTDSCR);
    forget();
    planc_st4(PARAM(0), 8u);
    planc_st4(PARAM(1), 1u);
    call(planc_p_VTPCUR);
    CHECK(same("\033[8;1H"));
}

/* VTWBUF flushes what was written. */
static void test_flush(void)
{
    forget();
    planc_st4(PARAM(0), 5u);
    planc_st4(PARAM(1), 5u);
    call(planc_p_VTPCUR);
    call(planc_p_VTWBUF);
    CHECK(strcmp(seen, "\033[5;5H") == 0); /* on its way out without a flush      */
}

/* The keys: the bytes the terminal sends and the code VTINBT gives. */
static const unsigned char *keys_at;
static const unsigned char *keys_end;

static int next_key(void)
{
    return keys_at < keys_end ? *keys_at++ : -1;
}

static int keys_waiting(void)
{
    return (int)(keys_end - keys_at);
}

static int read_key(const char *bytes, size_t n)
{
    keys_at = (const unsigned char *)bytes;
    keys_end = keys_at + n;
    return vt_read_key(next_key, keys_waiting);
}

static void test_keys(void)
{
    CHECK(read_key("A", 1) == 65);
    CHECK(read_key("\r", 1) == 13);
    CHECK(read_key("\010", 1) == 127); /* backspace is translated              */
    CHECK(read_key("\301", 1) == 65);  /* the parity bit is taken off          */
    CHECK(read_key("\033[A", 3) == 28);
    CHECK(read_key("\033[B", 3) == 11);
    CHECK(read_key("\033[C", 3) == 24);
    CHECK(read_key("\033[D", 3) == 8);    /* left arrow is 8, backspace 127       */
    CHECK(read_key("\033[5~", 4) == 201); /* page up                              */
    CHECK(read_key("\033[6~", 4) == 197); /* page down                            */
    CHECK(read_key("\033OP", 3) == 29);
    CHECK(read_key("\033", 1) == 27); /* a lone escape                        */
    /* ESC and a: two codes, 27 and then 97 */
    keys_at = (const unsigned char *)"\033a";
    keys_end = keys_at + 2;
    CHECK(vt_read_key(next_key, keys_waiting) == 27);
    CHECK(vt_read_key(next_key, keys_waiting) == 'a');
}

int main(void)
{
    planc_start();
    planc_terminal_sink(catch_byte);
    area = planc_place(8192u);
    test_start_and_end();
    test_frame();
    test_bar_and_text();
    test_viewport();
    test_flush();
    test_keys();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
