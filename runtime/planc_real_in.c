/*
 * planc_real_in.c - the body of #INRE, the INPUT routine for a REAL of the ND-500 PLANC
 * library.
 *
 * WHERE THE BEHAVIOUR COMES FROM
 *   The steps below are those of the real library routine PLANC-LIB-F00 #INRE, read from its
 *   machine code as the ND Linker put it into the domain of probe RX03 (tests/oracle/real;
 *   nd500-dis; "U xxxx" is the address of an instruction in its program segment). #INRE is
 *   U 0542 (a wrapper) and U 07A6 to 09AB (the body), with the inner routines U 0587, 058F,
 *   0656, 06DA, 073F, 0766 and 094A (entered with CALL, ENTD and L =: B.x, left with
 *   JUMPG B.x through that slot) and the library routines U 0E12 (#GETNO), 0E73 (one byte
 *   through monitor call 1B, AND 177B), 0F55 (a 64-bit number times ten) and 0F3A (a word
 *   added to a 64-bit number). The path the routine takes for 12.5 was checked against an
 *   instruction trace of nd500x (TRACEF of tools/oracle/planc500-oracle.sh); that trace is
 *   also what showed that a short operand 3FH is -1 (a 6-bit constant with sign), so
 *   "W MOVE $3F,B.94B" puts -1 into the character, not '?'.
 *
 *   The number is gathered as a 64-bit whole number in two words (B.98B high, B.9CB low),
 *   then made a double with the D instructions of the machine (W DCONV, D ADD2, D MUL, D ADD)
 *   and scaled by a power of ten (D MUL or D DIV with the table of #UTRE). Each of those
 *   instructions is carried out by the routine of the same meaning in planc_real.c (the
 *   ND-500's own format and rounding). Nothing here uses a host float.
 *
 * THE STEPS (U addresses)
 *   0542  wrapper: calls 07A6, then moves the eight bytes of the double into the caller's
 *         value slot (R.44B) and W1 into R.60B (planc_inre in planc_io.c)
 *   07A6  the format: the width (#GETNO), the letter; a letter other than E or F, or a width
 *         of 0, give a width of 16 (planc_inre). The number after the point is read
 *         (B.70B) and never used again.
 *   0817  the line: bytes are read into a buffer of the frame (B.240B) up to a carriage
 *         return or ',' (both stored), or until 137 bytes are in; a line feed as the very
 *         first byte is skipped. W1 at the end is the number of bytes read.
 *   0861  the number: 0587 reads sign and digits from the buffer, at most `width`
 *         characters; a point moves to the fraction, E, D, '+' or '-' to the exponent
 *   08E6  the 64-bit whole number made a double, the sign, the exponent read (06DA)
 *   0969  the double times or divided by 10 ** (exponent - digits after the point);
 *         an exponent above 75 gives the largest double, one below -75 gives 0
 *
 * THE INNER ROUTINES
 *   0766  one character from the buffer: the field count B.48B is made one less; below 0
 *         the character is that count (-1, -2, ...); a buffer index of 136 or more makes
 *         the count 0 first. AND 177B.
 *   0656  one digit: a blank is the digit 0; carriage return and ',' end the field (count
 *         0, character -1); the end, and any other character that is not a digit, leave
 *         with K set (the end also sets B.88B). A digit other than 0 sets B.88B.
 *   0587  sign and digits: blanks before the first digit skipped (only while B.88B is 0),
 *         '+' and '-' taken; then digits into the 64-bit number (number * 10 + digit)
 *         until the high word has one of its top four bits set; the digits after that are
 *         read and dropped (counted while before the point, and the number before the last
 *         digit is put back then). Leaves through 058F when a digit routine left with K.
 *   058F  the way out of 0587 when a routine it called left with K: W1 =: B.14B (a word
 *         nothing in #INRE reads), K cleared, back through 0587's slot.
 *   06DA  the exponent: 0587 with sign and count cleared; more than 31 bits gives
 *         7FFFFFFFH (80000000H with '-', negated once more after); the rest of the field
 *         must be digits or blanks (073F), else K.
 *   073F  the rest of the field: digits and blanks are read until the count is 0; then the
 *         64-bit number is set to 0 and the character to -1. Any other character: K.
 *   094A  the way out of 06DA when it left with K: W1 =: B.14B, on at U 0868.
 */
#include "planc_rt.h"

#include <string.h>

/* The constants of the real routine, data segment 0598 to 05B7 (domain of probe RX03, file
 * offset 602598H), copied byte for byte. */
#define K_ZERO UINT64_C(0x0000000000000000) /* 0598: 0.0 */
#define K_MAX  UINT64_C(0x7F586F329C466457) /* 05A0: the largest double, the same as #UTRE's */
#define K_2_32 UINT64_C(0x4840000000000000) /* 05A8: 2 ** 32 */
#define K_2_31 UINT64_C(0x4800000000000000) /* 05B0: 2 ** 31 */

/* The buffer of the frame, B.240B to B.447B (136 bytes; LOOPI lets the index reach 136, so
 * the routine can store 137 bytes, the last one at B.450B, a word nothing else uses). The
 * displacement is printed by nd500-dis as -60H (the byte A0H with sign); A0H to 127H is
 * the part of the 164H-byte frame that no other instruction of #INRE uses, and both the
 * store (U 084B) and the read (U 078E) use the same operand, so the routine sees one
 * buffer either way. */
#define BUF_SIZE 140

/* The words of the frame of U 07A6 that the routine uses, by their offset. */
typedef struct
{
    uint32_t dev;    /* B.24B   the device                                          */
    int32_t b48;     /* B.110B  what is left of the field                           */
    uint32_t b4c;    /* B.114B  digits before the point (set at the point only)     */
    int32_t b50;     /* B.120B  digits counted                                      */
    int32_t b54;     /* B.124B  index of the next byte read from the buffer         */
    int32_t b58;     /* B.130B  0 before the point, 1 after it, 2 in the exponent   */
    int32_t b5c;     /* B.134B  minus the digits after the point                    */
    int32_t b64;     /* B.144B  the bytes read from the device                      */
    int32_t b6c;     /* B.154B  index of the next byte stored into the buffer       */
    int32_t b78;     /* B.170B  the state, counted down at U 089E and 08B4           */
    int32_t b80;     /* B.200B  the digits after the point                          */
    uint32_t b84;    /* B.204B  '-' seen                                            */
    uint32_t b88;    /* B.210B  a digit other than 0, or the end, seen              */
    uint32_t b8c;    /* B.214B  the number ended with '+' or '-'                    */
    int32_t b94;     /* B.224B  the character, or the digit                         */
    uint32_t b98;    /* B.230B  the 64-bit number, high word                        */
    uint32_t b9c;    /* B.234B  the 64-bit number, low word                         */
    uint32_t b134h;  /* B.464B  the 64-bit number before the last digit, high word  */
    uint32_t b134l;  /*         ... and its low word                                */
    uint64_t b38;    /* B.70B   the double                                          */
    uint32_t w1;     /* W1                                                          */
    uint8_t buf[BUF_SIZE];
} inre;

/* U 0766: one character from the buffer; always leaves with K clear. */
static void getch(inre *f)
{
    if (f->b54 >= 136) /* W COMP2 B.54,$88 (a halfword constant); IF < GO */
    {
        f->b48 = 0;
    }
    f->b48 = f->b48 - 1;
    if (f->b48 < 0)
    {
        f->b94 = f->b48; /* W1 =: B.94: the count itself, -1 the first time */
        f->w1 = (uint32_t)f->b48;
        return;
    }
    /* W1 := B.54 + 1; W SWAP B.54,R1; BY MOVE buffer(R1),B.15C; AND 7F */
    f->b94 = (int32_t)(f->buf[f->b54] & 0x7Fu);
    f->b54 = f->b54 + 1;
    f->w1 = (uint32_t)f->b94;
}

/* U 0656: one digit. Gives 1 for K set, 0 for K clear. */
static int digit(inre *f)
{
    int32_t d;
    getch(f); /* 0766 never sets K: IF -K GO always taken */
    if (planc_s4(f->w1) < 0)
    {
        goto end; /* U 066A */
    }
    if (f->b94 == 0x0D || f->b94 == ',') /* U 066C, 0671 (0684 repeats the ',' test) */
    {
        f->b48 = 0;
        f->b94 = -1; /* W MOVE $3F,B.94: the 6-bit constant -1 */
        goto end;
    }
    if (f->b94 == ' ') /* U 068B: a blank is the digit 0 */
    {
        f->w1 = 0u;
        f->b94 = 0;
        return 0;
    }
    d = f->b94 - 0x30; /* U 069D; W2 =: B.148 */
    if (d < 0 || d > 9)
    {
        f->w1 = (uint32_t)f->b94; /* U 06C0 */
        return 1;
    }
    if (d != 0)
    {
        f->b88 = 1u; /* W SET1 */
    }
    f->b94 = d;
    f->w1 = (uint32_t)d;
    return 0;
end:
    f->b88 = 1u; /* U 06C8 */
    f->w1 = (uint32_t)f->b94;
    return 1;
}

/*
 * U 0F3A: the word w added to the 64-bit number h:l: W2 := w, W SHA W2,-31 (the sign of w
 * into every bit), W ADD2 low,w, W2 ADDC high, then IF ST GO 3 to RETK. Bit 3 of the status
 * register is not one of the data status bits of Table 7 of the manual and what sets it was
 * not found (BUGS.md H21, as #UTRE U 0C34). The digit added is 0 to 9 and the high word is
 * below A0000000H here: neither a carry out of the high word nor an overflow of it can
 * come but for a high word of FFFFFFFFH or 7FFFFFFFH; either stops the program.
 */
static void add_word(uint32_t *h, uint32_t *l, uint32_t w)
{
    uint32_t hi_ext = (w & 0x80000000u) != 0u ? 0xFFFFFFFFu : 0u;
    uint32_t nl = *l + w;
    uint32_t carry = nl < *l ? 1u : 0u;
    uint64_t sum = (uint64_t)*h + hi_ext + carry;
    uint32_t nh = (uint32_t)sum;
    int over = ((~(*h ^ hi_ext) & (*h ^ nh)) & 0x80000000u) != 0u;
    if ((sum >> 32) != 0u || over)
    {
        planc_stop("#INRE: carry or overflow out of the high word (U 0F4C): bit 3 of the "
                   "status register is not known (BUGS.md H21)");
    }
    *h = nh;
    *l = nl;
}

/* U 0587: sign and digits into the 64-bit number. Always leaves with K clear (058F clears
 * it), so it gives nothing back. */
static void number(inre *f)
{
    if (f->b88 == 0u) /* U 05A3 */
    {
        for (;;)
        {
            getch(f); /* U 05A7 */
            if (f->w1 != 0x20u)
            {
                break;
            }
        }
        if (f->b94 < 0)
        {
            f->w1 = (uint32_t)f->b94; /* U 05C0: clrk, back */
            return;
        }
        if (f->b94 == '+')
        {
            /* U 05CC: on to the digits */
        }
        else if (f->b94 == '-')
        {
            f->b84 = 1u; /* U 05D4 */
        }
        else
        {
            f->b48 = f->b48 + 1; /* U 05D8: the character is given back */
            f->b54 = f->b54 - 1;
        }
    }
    for (;;) /* U 05DC */
    {
        if (digit(f))
        {
            return; /* 058F: W1 =: B.14B, clrk, back through 0587's slot */
        }
        f->b134h = f->b98; /* U 05EA: D MOVE B.98,B.134 */
        f->b134l = f->b9c;
        if (!planc_real_mul10(&f->b98, &f->b9c)) /* U 05F6: CALL 0F55 */
        {
            return; /* RETK of 0F55, then 058F */
        }
        add_word(&f->b98, &f->b9c, (uint32_t)f->b94); /* U 060D: CALL 0F3A */
        if (f->b88 != 0u || f->b94 != 0)
        {
            f->b50 = f->b50 + 1; /* U 0623 */
        }
        if ((f->b98 & 0xF0000000u) != 0u) /* U 0625 */
        {
            break;
        }
    }
    for (;;) /* U 0633: the digits that do not fit any more */
    {
        if (digit(f))
        {
            return; /* 058F */
        }
        if (f->b58 == 0)
        {
            f->b50 = f->b50 + 1; /* U 0645 */
            f->b98 = f->b134h;   /* U 0647: D MOVE B.134,B.98 */
            f->b9c = f->b134l;
        }
    }
}

/* U 073F: the rest of the field. 1 for K set. */
static int rest(inre *f)
{
    while (f->b48 != 0)
    {
        if (digit(f))
        {
            return 1; /* U 0751: back with K set */
        }
    }
    f->b98 = 0u; /* U 0757 */
    f->b9c = 0u;
    f->b94 = -1;
    return 0;
}

/* U 06DA: the exponent into B.9CB. 1 for K set. */
static int exponent(inre *f)
{
    f->b88 = 0u;
    f->b84 = 0u;
    number(f); /* U 06E4: 0587 leaves with K clear */
    if (f->b98 != 0u || planc_s4(f->b9c) < 0)
    {
        f->b9c = f->b84 != 0u ? 0x80000000u : 0x7FFFFFFFu; /* U 06F8 */
        if (f->b48 > 0)
        {
            f->b54 = f->b54 + f->b48; /* U 0710 */
        }
        f->b48 = 0;
    }
    if (f->b84 != 0u)
    {
        f->b9c = 0u - f->b9c; /* U 0719: W2 NEG */
    }
    if (f->b48 <= 0)
    {
        return 0; /* U 0739 */
    }
    if (f->b94 != '.')
    {
        if (rest(f)) /* U 0728 */
        {
            return 1;
        }
    }
    f->b54 = f->b54 + f->b48; /* U 0734 */
    f->b48 = 0;
    return 0;
}

int planc_real_in(uint32_t dev, uint32_t width, int (*inbyt)(uint32_t), uint32_t *hi, uint32_t *lo,
                  uint32_t *w1)
{
    inre fr;
    inre *f = &fr;
    int c;
    int32_t e;
    uint64_t d1;
    uint64_t d40;

    memset(f, 0, sizeof *f);
    f->dev = dev;
    /* U 0817 */
    f->b50 = 0;
    f->b58 = 0;
    f->b54 = 0;
    f->b98 = 0u;
    f->b9c = 0u;
    f->b48 = (int32_t)width;
    f->b88 = 0u;
    f->b8c = 0u;
    f->b84 = 0u;
    f->b6c = 0;
    f->b64 = 0;

    /* U 0830 to 085B: the line into the buffer */
    for (;;)
    {
        c = inbyt(dev); /* CALL 0E73,2,B.14,B.94; IF K RET */
        if (c < 0)
        {
            return -1; /* K from the monitor call: W1 is not the routine's */
        }
        f->b94 = c;
        f->b64 = f->b64 + 1;
        if (f->b64 == 1 && f->b94 == 0x0A)
        {
            continue; /* U 0845: the line feed in front is not stored */
        }
        f->buf[f->b6c] = (uint8_t)f->b94; /* U 084B */
        if (f->b94 == 0x0D || f->b94 == ',')
        {
            break; /* U 0859 */
        }
        f->b6c = f->b6c + 1; /* U 085B: W LOOPI B.6C,136,... (ND5 7452: up, with sign, <=) */
        if (f->b6c > 136)
        {
            break;
        }
    }

again: /* U 0861 */
    number(f);
after_number: /* U 0868 */
    f->b78 = f->b58;
    if (f->b58 == 0)
    {
        if (f->b94 == '.')
        {
            /* U 08C5: the point */
            f->b4c = (uint32_t)f->b50; /* W SWAP B.50,R1 with R1 = 0; W1 =: B.4C */
            f->b50 = 0;
            f->b88 = 1u;
            f->b58 = f->b58 + 1;
            goto again;
        }
        goto check_end;
    }
    f->b78 = f->b58 - 1; /* U 089E */
    if (f->b78 == 0)
    {
        goto check_end;
    }
    /* U 08A8 */
    if (f->b94 == -1)
    {
        goto count_down;
    }
    goto field_rest;

check_end: /* U 0878 */
    if (f->b94 == '+' || f->b94 == '-')
    {
        f->b8c = 1u;
        goto to_double;
    }
    if (f->b94 == 'E' || f->b94 == 'D' || f->b94 < 0)
    {
        goto to_double;
    }
field_rest: /* U 08AD */
    if (rest(f))
    {
        *w1 = f->w1; /* IF K RET: W1 is the character 0656 stopped at */
        return 0;
    }
count_down: /* U 08B4 */
    f->b78 = f->b78 - 1;
    if (f->b78 == 0)
    {
        goto scale; /* U 08BE: GO 0969 */
    }

to_double: /* U 08D2 */
    if (f->b58 == 0)
    {
        /* U 08DB: B.80B := B.4CB. Without a point B.4CB was never written by #INRE: on the
         * ND-500 it is the word the stack held there before (frame of U 07A6 at R + 3CH, so
         * R + 210B of the caller). The host takes no digits after the point, so the number
         * typed is the whole number: the examples of ND-60.117.5 9.2.3 and 9.2.4 (33 with
         * F10.3 and E10.3 is 33.0, 987654E-3 with E10.3 is 987.654), against the text of
         * 9.2.3 ("the rightmost d digits are interpreted as the fractional part"), which
         * #INRE never does: it does not use d. PLANC-500 G read the same under nd500x, the
         * word was 0 (probe RX23, BUGS.md H21 item 3). */
        f->b80 = 0;
    }
    else
    {
        f->b80 = f->b50; /* U 08D6 */
    }
    f->b50 = 0;      /* U 08E4 */

    /* U 08E6: the 64-bit number as a double, low word and high word each through W DCONV
     * of its lower 31 bits, plus 2 ** 31 when the top bit is set */
    f->b38 = planc_fx_from_int((int32_t)(f->b9c & 0x7FFFFFFFu), 1, 0);
    if (planc_s4(f->b9c) < 0)
    {
        f->b38 = planc_fx_add(f->b38, K_2_31, 1); /* D ADD2 B.38,05B0 */
    }
    d40 = planc_fx_from_int((int32_t)(f->b98 & 0x7FFFFFFFu), 1, 0);
    if (planc_s4(f->b98) < 0)
    {
        d40 = planc_fx_add(d40, K_2_31, 1);
    }
    d1 = planc_fx_mul(d40, K_2_32, 1); /* U 091A: D1 := B.40; D1 * 05A8; D1 + B.38 */
    d1 = planc_fx_add(d1, f->b38, 1);
    f->b38 = d1;
    if (f->b84 != 0u)
    {
        /* U 092A: F1 NEG - the F register is the high word of D1 (as F1 ABS in #UTRE),
         * so the float negation acts on the high word and the low word stays */
        d1 = ((uint64_t)(uint32_t)planc_fx_neg(d1 >> 32, 0) << 32) | (d1 & 0xFFFFFFFFu);
        f->b38 = d1;
    }
    f->b5c = -f->b80;  /* U 092D */
    f->b98 = 0u;       /* U 0932: D MOVE 0598,B.98 */
    f->b9c = 0u;
    if (f->b48 <= 0) /* U 0939 */
    {
        goto scale;
    }
    f->b58 = 2;
    if (f->b8c != 0u)
    {
        f->b48 = f->b48 + 1; /* U 0944: the sign is given back for 06DA */
        f->b54 = f->b54 - 1;
    }
    if (exponent(f)) /* U 095B */
    {
        /* U 0963: CALL 094A - W1 =: B.14B, then GO 0868 with the state 2 (U 0952) */
        goto after_number;
    }

scale: /* U 0969 */
    e = planc_s4(f->b9c + (uint32_t)f->b5c); /* W1 := B.9C; W1 + B.5C: 32 bits, wraps */
    if (e > 75)
    {
        d1 = K_MAX; /* U 0974 */
    }
    else if (e < -75) /* W1 COMP $B5: the byte constant -75 */
    {
        d1 = K_ZERO; /* U 0982 */
    }
    else if (e < 0)
    {
        d1 = planc_fx_div(f->b38, planc_real_pow10[-e], 1); /* U 0990: D1 / 05FC(W1) */
    }
    else
    {
        d1 = planc_fx_mul(f->b38, planc_real_pow10[e], 1); /* U 099C: D2 * 05FC(W1) */
    }
    *hi = (uint32_t)(d1 >> 32); /* U 09A6: D MOVE B.98,B.24 */
    *lo = (uint32_t)d1;
    *w1 = (uint32_t)f->b64; /* U 09A9 */
    return 1;
}
