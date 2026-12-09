/*
 * planc_io.c - OUTPUT: the routines #UTI4, #UTBY and #UTBO of the ND-500 PLANC library
 * and what they call.
 *
 * WHERE THE BEHAVIOUR COMES FROM
 *   The algorithms below are the ones of the real library PLANC-LIB-F00, read from its
 *   machine code as the ND Linker put it into the domains of the probes GEN24, BE18 and
 *   BE19 (docs/host/measurements.md section 5, "HM 5", with the addresses of the
 *   instructions that show each step). "LIB name" names the real routine. The PLANC
 *   Reference Manual chapter 9 ("RM n") describes the formats; where the real routine
 *   does something else than the manual says, the real routine is followed and the
 *   place is marked DIFFERS FROM THE MANUAL. Each such place is checked by the probes
 *   HSF01 and HSF02 (tests/host/probes), which the real library printed.
 *   The twelve differences are listed in one place: docs/host/measurements.md section 5,
 *   "Where the real library differs from the manual". A change that makes a routine
 *   here "agree with the manual" breaks the gate: the oracle is what the real library
 *   printed. Not read from the library and not here: #UTRE (REAL, refused: BUGS.md B3).
 *   The input routines #INI4 and #INBY are at the end of this file, read from the
 *   domain of probe IN01.
 *
 * WHAT IS NOT THE SAME
 *   The real routines are entered with ENTS and have frames of their own on the PLANC
 *   stack; these C routines read their parameters where the caller put them and keep
 *   everything else in C variables. A program cannot see the difference except in what
 *   an uninitialised local of a later frame happens to hold.
 *
 * THE TERMINAL
 *   Device 1 is the terminal: standard output. The library sends every character with
 *   monitor call 2B, OutByte (LIB #OUTBYT, MON2), one call per byte, bytes as they are
 *   (no parity bit, nothing masked). A '$' in a text is sent as the two bytes 15B, 12B
 *   (carriage return, line feed). The host writes the bytes as they come, with one
 *   change: a carriage return that is followed at once by a line feed is not written.
 *   The pair is the ND terminal's line end and the host's line end is the line feed
 *   alone (the C library turns it into the host's own form on hosts that have another).
 *   A carriage return that is not followed by a line feed is written.
 *   A second change: the byte 0 is not written (see planc_outbt). Both are rules of the
 *   host (docs/host/design.md 6). The gate takes every carriage return out of our
 *   output and adds one line feed at its end before it compares, because the oracle's
 *   .out files were cut that way out of the emulator's log (tests/host/e2e_host.c;
 *   docs/host/measurements.md 6) - so the gate cannot see a carriage return that is
 *   wrong or missing.
 */
#include "planc_rt.h"
#include "planc_mon_ndmon.h" /* planc_mon_inbyte: #INBYT reads with monitor call 1B */

#include <inttypes.h>
#include <stdio.h>

static void (*sink)(uint8_t byte);
static int pending_cr;

static void put(uint8_t byte)
{
#if defined(PLANC_SNX)
    /* a .snx program has no standard output: its terminal is device 1 behind the door
     * (planc_mon_snx.c), through monitor call 2B OutByte */
    if (sink)
    {
        sink(byte);
    }
    else
    {
        (void)planc_mon_outbyte(1u, byte);
    }
#else
    if (sink)
    {
        sink(byte);
    }
    else
    {
        putc(byte, stdout);
    }
#endif
}

void planc_terminal_sink(void (*s)(uint8_t byte))
{
    sink = s;
}

void planc_terminal_flush(void)
{
    if (pending_cr)
    {
        pending_cr = 0;
        put(0x0D);
    }
#if !defined(PLANC_SNX)
    if (!sink)
    {
        fflush(stdout);
    }
#endif
}

/*
 * Monitor call 2B, OutByte: "Writes one byte to a character device ... Logical device
 * number ... Use 1 for your own terminal" (SINTRAN III Monitor Calls, OutByte).
 *
 * CORRECTED 2026-10-12. This comment said: "A file number comes from OPEN, which the
 * host runtime does not have: any device but 1 stops the program with a message." The
 * runtime has OPEN now (monitor call 50B, through #MON_P and ndmonlib), and this
 * routine is no longer what MONITOR_CALL(2B, ...) reaches: that goes to ndmonlib's
 * handler, which sends a terminal's bytes to the console of planc_mon_ndmon.c
 * (con_write), and that calls this routine with device 1. The stop that the old code
 * made for a monitor call with another device "was an invention"
 * (docs/host/ndmonlib-review.md 5.3).
 * Who calls this routine today: the OUTPUT routines below, with the device the program
 * gave, and con_write. So the stop for a device other than 1 now only meets
 * OUTPUT(n, ...) with n not 1 - the real library would make monitor call 2B with that
 * device, and a file number would write to the file. That is NOT done here: the program
 * stops (docs/host/design.md 6). Under nd500x devices 0 and 2 print on the terminal
 * like device 1 (tutorial program ch04/T0411; emulator only). No BUGS.md entry.
 */
void (*planc_outbt_note)(uint8_t byte) = NULL;

void planc_outbt(uint32_t device, uint32_t byte)
{
    uint8_t c = (uint8_t)(byte & 0xFFu);
    if (device == 1u && planc_outbt_note != NULL)
    {
        planc_outbt_note(c); /* the byte as sent, before the 0 drop (planc_rt.h) */
    }
    if (device != 1u)
    {
        /* Another device: the real #OUTBYT makes monitor call 2B OutByte with it (HM 5,
         * MON2), and so does this - what the device is, is the monitor's business
         * (ndmonlib: logical devices 0 to 77B are the one console, review D5; under
         * nd500x devices 0 and 2 print on the terminal too, tutorial ch04/T0411). Until
         * 2026-10-14 the host stopped here by a rule of its own (BUGS.md A10).
         * An error of the call would come back with K set through the IF K RET behind
         * every byte of the real routines; these C routines do not return early per
         * byte, so the host stops by name there rather than go on. */
        if (planc_mon_outbyte(device, c) != 0)
        {
            char text[120];
            planc_format(text, sizeof text,
                         "output to device %u: monitor call 2B came back with an error",
                         (unsigned)device);
            planc_stop(text);
        }
        return;
    }
    /* The byte 0 shows nothing on an ND terminal (it is the padding character). In the
     * oracle's log of probe BE14 the two zero bytes the program sends after "ab" (BYTES
     * t(1:4) printed with 'A4') are not there. So the terminal does not write it. Which
     * part of the emulator leaves it out was not found (HM 6).
     * EMULATOR ONLY: no manual line says a terminal drops the byte 0, and a real
     * terminal was not looked at. The same drop hides the one open point of monitor
     * call 32B (BUGS.md H1, last paragraph): whether SINTRAN sends zero bytes inside a
     * text makes no difference to what is seen here. */
    if (c == 0u)
    {
        return;
    }
#if defined(PLANC_SNX)
    /* A .snx program's terminal is an ND terminal in sintranx, the same one an ND-100 or
     * ND-500 program writes to, so every byte goes as the library sends it: '$' is CR LF,
     * as in the runs of the same program as :PROG and :DOM. Dropping the CR (the host rule
     * below) made the ND terminal start each line in the column the last one ended in
     * (chat codec test CHATTS in sintranx, 2026-12-05). */
    put(c);
    return;
#endif
    if (pending_cr)
    {
        pending_cr = 0;
        if (c != 0x0A)
        {
            put(0x0D);
        }
    }
    if (c == 0x0D)
    {
        pending_cr = 1;
    }
    else
    {
        put(c);
    }
}

/* The parameters of OUTPUT as the caller stored them (CP 8): the frame the library
 * routine would have lies at the caller's B.10B. */
typedef struct
{
    uint32_t dev;
    uint32_t fmt, fmt_lo, fmt_hi; /* the descriptor of the format text (CP 1.5) */
    uint32_t at;                  /* address of the value slot */
} parameters;

static parameters fetch(uint32_t pb)
{
    uint32_t r = planc_ld4(pb + 8u);
    parameters p;
    p.dev = planc_ld4(r + 20u);
    p.fmt = planc_ld4(r + 24u);
    p.fmt_lo = planc_ld4(r + 28u);
    p.fmt_hi = planc_ld4(r + 32u);
    p.at = r + 36u;
    return p;
}

/*
 * LIB #GETNO: the number written in a text from index `idx` on.
 *      acc = 0; limit = (high - low + 1) + 1
 *      loop: c = text(idx) AND 177B
 *            stop if c is not a digit, or if idx >= limit
 *            acc = (acc + (text(idx) AND 17B)) * 10; idx + 1
 *      the number is acc / 10
 * The byte is read BEFORE the index is tested, and the limit is the length + 1 against
 * the plain index: with a lowest index of 0 one byte after the text is still taken if it
 * is a digit. That is the real routine's doing and is kept. No digits give 0.
 * Read from the domain of probe GEN24, program segment 0B27 (HM 5; point 11 of the
 * list of differences). The odd sum - add the digit, THEN multiply by ten, divide by
 * ten at the end - is the real routine's and overflows where it does; do not write it
 * as acc * 10 + digit.
 * Because of the byte past the text, WHERE A FORMAT TEXT LIES in the data matters: see
 * module_size in src/be-c/emit_c.c for where the host's layout is not the ND-500's.
 */
static uint32_t getno_adv(const parameters *p, uint32_t *at)
{
    uint32_t idx = *at;
    uint32_t acc = 0;
    uint32_t limit = (p->fmt_hi - p->fmt_lo + 1u) + 1u;
    for (;;)
    {
        uint32_t c = planc_ld1(p->fmt + idx) & 0x7Fu;
        if (c <= 0x2Fu || c >= 0x3Au)
        {
            break;
        }
        if (planc_s4(idx) >= planc_s4(limit))
        {
            break;
        }
        acc = (acc + (planc_ld1(p->fmt + idx) & 0x0Fu)) * 10u;
        idx++;
    }
    *at = idx; /* the real routine leaves the index it stopped at in its frame; #UTRE reads it */
    return planc_div(4, acc, 10u);
}

static uint32_t getno(const parameters *p, uint32_t idx)
{
    return getno_adv(p, &idx);
}

/*
 * LIB #ERROR: the field of a value that does not fit - ONE BLANK and then width - 1
 * asterisks. DIFFERS FROM THE MANUAL, which says "the output field will be filled with
 * asterisk (*) characters" (RM 10060): the real 'I8' field is " *******".
 *      n = width - 1; if n > 0: a blank;  while n >< 0: an asterisk, n - 1
 * A width of 1 prints nothing. A width of 0 starts at -1 and counts down through every
 * 32-bit number: the real routine prints 4294967295 asterisks, and so does this one.
 * Gives the number of characters written.
 * Read from GEN24, program segment 0AEC (HM 5). Printed by the real library: 'I8' of
 * 123456789 is " *******", 'I2' of -15 is " *" (probe HSF01, HM 2); 'I4' of 12345
 * prints " ***" and OUTPUT returns -4 (tutorial program ch04/T0405).
 */
uint32_t planc_star_field(uint32_t dev, uint32_t width)
{
    uint32_t n = width - 1u;
    uint32_t count = 0;
    if (planc_s4(n) > 0)
    {
        planc_outbt(dev, ' ');
        count++;
    }
    while (n != 0u)
    {
        planc_outbt(dev, '*');
        count++;
        n--;
    }
    return count;
}

/*
 * LIB #SPASI: the blanks in front of a value and its sign.
 *      need = digits, + 1 if there is a sign
 *      if need > width: the star field; the answer is MINUS the characters it wrote
 *      width - need blanks, then the sign if there is one
 * Gives the number of characters written (as a 32-bit number with a sign).
 */
static uint32_t spasi(uint32_t dev, uint32_t width, uint32_t sign, uint32_t digits)
{
    uint32_t need = digits + (sign != ' ' ? 1u : 0u);
    uint32_t count = 0;
    uint32_t i;
    if (planc_s4(need) > planc_s4(width))
    {
        return 0u - planc_star_field(dev, width);
    }
    for (i = need; planc_s4(i) < planc_s4(width); i++)
    {
        planc_outbt(dev, ' ');
        count++;
    }
    if (sign != ' ')
    {
        planc_outbt(dev, sign);
        count++;
    }
    return count;
}

/* The normal exit of a library routine: RET, with the out-value in W1 (ND5 8154). */
static void ret(uint32_t w1)
{
    planc_w1 = w1;
    planc_k = 0;
}

/* The powers of ten the real routine has as a table of ten words (data 5ECH of GEN24). */
static const uint32_t ten[10] = {1000000000u, 100000000u, 10000000u, 1000000u, 100000u,
                                 10000u,      1000u,      100u,      10u,      1u};

/* #UTI4 for the letters O, o and Z: the value in octal. Sends the digits and gives the
 * count back through ret(). */
static void uti4_octal(const parameters *p, uint32_t value, uint32_t width, uint32_t letter)
{
    uint32_t count = 0;
    uint32_t digits;
    uint32_t r;
    uint32_t i;
    /* digits = (number of the highest bit that is set) / 3 + 1 */
    int top = 0;
    int b;
    for (b = 31; b > 0; b--)
    {
        if (value & (1u << b))
        {
            top = b;
            break;
        }
    }
    digits = ((uint32_t)top / 3u) + 1u;
    if (width == 0u)
    {
        width = digits;
    }
    if (letter == 'Z')
    {
        for (i = digits; planc_s4(i) < planc_s4(width); i++)
        {
            planc_outbt(p->dev, '0');
            count++;
        }
        if (planc_s4(width) < planc_s4(digits))
        {
            digits = width;
        }
    }
    else
    {
        r = spasi(p->dev, width, ' ', digits);
        count += r;
        if (planc_s4(r) < 0)
        {
            ret(count);
            return;
        }
    }
    if (digits == 11u)
    { /* the top digit holds two bits only */
        planc_outbt(p->dev, '0' + ((value >> 30) & 3u));
        count++;
        digits = 10u;
    }
    for (i = digits; i > 0; i--)
    {
        planc_outbt(p->dev, '0' + ((value >> (3u * (i - 1u))) & 7u));
        count++;
    }
    ret(count);
}

/*
 * #UTI4 - OUTPUT(device, format, integer). LIB #UTI4; RM 10103-10156.
 *
 *      width = the number after the first character of the format; L = that character
 *      L is B or b:   the 1 to 4 low bytes of the value are sent as they are
 *      the value is -2147483648:   the 11 characters of that number, whatever the
 *                                  width and the letter
 *      L is O, o or Z:   octal, see below
 *      a negative value: made positive, the sign is '-'
 *      the format is empty or L is not I or i:   width = 0
 *      digits = how many the value has (1 for zero)
 *      width = 0:   the sign and the digits, nothing in front
 *      else:        #SPASI; if the value did not fit, the star field is all there is
 *      the digits
 *   The out-value is the number of characters, or minus the length of the star field.
 *
 * DIFFERS FROM THE MANUAL:
 *   - there is no error exit for a value that does not fit (RM 9738 promises
 *     ROUTINEERROR for "errors in any of the input/output ... routines"): the routine
 *     returns the normal way with a negative count;
 *   - with a width of 1 the star field is empty, #SPASI answers 0, and the digits are
 *     printed after all, without the sign: 'I1' of -15 prints 15;
 *   - a letter the routine does not know (H, A, ...) prints the value in decimal
 *     without a field;
 *   - O and Z print the 32 bits as they are, never a minus sign (the manual's table has
 *     -5 in 'O6' as 177773, a 16-bit number);
 *   - Z with too few positions prints the low digits, no asterisks;
 *   - B (raw bytes) is not in the manual at all.
 * Z is taken only as a capital (`z4` of 8 prints `8`: decimal, no field), while I, O
 * and B are taken in either case - the real routine masks with 337B for those three
 * and compares Z as it is (GEN24, program segment 03AD; probe HSF01). That is why the
 * tests below are written two ways; do not "tidy" them into one.
 */
void planc_uti4(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t value = planc_ld4(p.at);
    uint32_t width = getno(&p, p.fmt_lo + 1u);
    uint32_t letter = planc_ld1(p.fmt + p.fmt_lo);
    uint32_t count = 0;
    uint32_t sign = ' ';
    uint32_t digits;
    uint32_t r;
    uint32_t i;
    int zero = 0;

    if ((letter & 0xDFu) == 'B')
    {
        /* the width, held between 1 and 4, is the number of bytes; high byte first */
        uint32_t n = planc_s4(width) < 1 ? 1u : planc_s4(width) > 4 ? 4u : width;
        for (i = n; i > 0; i--)
        {
            planc_outbt(p.dev, (value >> (8u * (i - 1u))) & 0xFFu);
        }
        ret(n);
        return;
    }
    if (value == 0x80000000u)
    {
        static const char lowest[] = "-2147483648"; /* a text in the real library */
        for (i = 0; i < 11; i++)
        {
            planc_outbt(p.dev, (uint8_t)lowest[i]);
        }
        ret(11u);
        return;
    }
    if ((letter & 0xDFu) == 'O' || letter == 'Z')
    {
        uti4_octal(&p, value, width, letter);
        return;
    }
    if (planc_s4(value) < 0)
    {
        value = 0u - value;
        sign = '-';
    }
    if (p.fmt_hi == 0xFFFFFFFFu || (letter & 0xDFu) != 'I')
    {
        width = 0u;
    }
    for (digits = 10u; digits > 0u && value < ten[10u - digits]; digits--)
        ;
    if (digits == 0u)
    {
        digits = 1u;
        zero = 1;
    }
    if (width == 0u)
    {
        if (sign != ' ')
        {
            planc_outbt(p.dev, sign);
            count++;
        }
    }
    else
    {
        r = spasi(p.dev, width, sign, digits);
        count += r;
        if (planc_s4(r) < 0)
        {
            ret(count);
            return;
        }
    }
    if (zero)
    {
        planc_outbt(p.dev, '0');
        count++;
    }
    else
    {
        /* one digit for each power of ten, the highest first (W DIV4 in the real one) */
        for (i = 10u - digits; i < 10u; i++)
        {
            planc_outbt(p.dev, '0' + planc_udiv(4, value, ten[i]));
            value = planc_umod(4, value, ten[i]);
            count++;
        }
    }
    ret(count);
}

/*
 * #UTBY - OUTPUT(device, format, text). LIB #UTBY; RM 10237-10256.
 *
 *      length = number of bytes of the text (from its descriptor)
 *      the format is "free" - the text is printed as it is - when it is empty, does
 *      not start with A or a, is one character long, or is "AL" and nothing more
 *      else: an L after the A means: blanks after the text; the width is the number
 *            that follows (no digits: 0)
 *            without L and with width > length: width - length blanks first
 *      the text, at most `width` positions of it (without L: at most the length)
 *            '$' followed by '$':  one '$', two positions
 *            '$' alone:            the bytes 15B and 12B, ONE position
 *      with L and length >< width:  #SPASI - the blanks after the text, or, if the
 *            text is longer than the width, the star field
 *   The out-value is the number of characters written ('$' as a line end counts 2).
 *
 * DIFFERS FROM THE MANUAL:
 *   - the manual has the two forms the other way round in one sentence ("right-
 *     justified ... and trailing character positions blank filled", RM 10241) and right
 *     in its table: A puts the blanks in front, AL after;
 *   - a text longer than the width is cut to the width with A, and with AL it is cut
 *     and FOLLOWED by a star field of `width` characters;
 *   - a line end made from '$' fills one position of the width but is two characters.
 */
void planc_utby(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t text = planc_ld4(p.at);
    uint32_t lo = planc_ld4(p.at + 4u);
    uint32_t hi = planc_ld4(p.at + 8u);
    uint32_t length = hi - lo + 1u;
    uint32_t width = length;
    uint32_t count = 0;
    uint32_t n;
    uint32_t i;
    uint32_t at;
    uint32_t fmt_len = p.fmt_hi - p.fmt_lo + 1u;
    int right = 1;
    int is_free;

    is_free = p.fmt_hi == 0xFFFFFFFFu || (planc_ld1(p.fmt + p.fmt_lo) & 0xDFu) != 'A' ||
              fmt_len == 1u || (fmt_len == 2u && (planc_ld1(p.fmt + p.fmt_lo + 1u) & 0xDFu) == 'L');
    if (!is_free)
    {
        uint32_t idx = p.fmt_lo + 1u;
        if ((planc_ld1(p.fmt + idx) & 0xDFu) == 'L')
        {
            right = 0;
            idx++;
        }
        width = getno(&p, idx);
        if (right && planc_s4(width) > planc_s4(length))
        {
            count += spasi(p.dev, width, ' ', length);
            width = length;
        }
    }
    n = right || planc_s4(width) < planc_s4(length) ? width : length;
    for (i = 0, at = lo; planc_s4(i) < planc_s4(n);)
    {
        uint32_t c = planc_ld1(text + at);
        if (c == '$')
        {
            if (planc_s4(at + 1u) <= planc_s4(hi) && planc_ld1(text + at + 1u) == '$')
            {
                planc_outbt(p.dev, '$');
                count++;
                at += 2u;
                i += 2u;
            }
            else
            {
                planc_outbt(p.dev, 0x0D);
                planc_outbt(p.dev, 0x0A);
                count += 2u;
                at++;
                i++;
            }
        }
        else
        {
            planc_outbt(p.dev, c);
            count++;
            at++;
            i++;
        }
    }
    if (!right && length != width)
    {
        count += spasi(p.dev, width, ' ', length);
    }
    ret(count);
}

/*
 * #UTBO - OUTPUT(device, format, BOOLEAN). LIB #UTBO; RM 10257-10283.
 *      with the letter L or l: `width` blanks (#SPASI with no digits)
 *      then T if the value is not 0, else F
 * DIFFERS FROM THE MANUAL: 'Lw' is w + 1 characters, not w (RM 10261 has the letter in
 * the right-most of w positions); any other letter - B as well - prints the one letter.
 */
void planc_utbo(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t width = getno(&p, p.fmt_lo + 1u);
    uint32_t count = 0;
    if (p.fmt_hi != 0xFFFFFFFFu && (planc_ld1(p.fmt + p.fmt_lo) & 0xDFu) == 'L')
    {
        count += spasi(p.dev, width, ' ', 0u);
    }
    planc_outbt(p.dev, planc_ld4(p.at) != 0u ? 'T' : 'F');
    ret(count + 1u);
}

/*
 * #UTRE - OUTPUT(device, format, REAL). LIB #UTRE; RM chapter 9, 'Fw.d', 'Ew.d', 'Dw.d'.
 * Read from its machine code in the domain of probe RL12 (program segment 0656 to 0C50,
 * the tables in the data segment at 0658 to 0900): the routine reads the REAL as a DOUBLE
 * - the caller stored only the four bytes of the float word at R.44B, and the routine
 * moves eight (D MOVE B.44B,R.44B), so the second word is whatever the stack held behind.
 * Here that word is the host memory behind the value. The work is in planc_real_out.c.
 *      width = the number after the letter (#GETNO), decimals = the number after the next
 *      character
 */
void planc_utre(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t hi = planc_ld4(p.at);
    uint32_t lo = planc_ld4(p.at + 4u);
    uint32_t letter = planc_ld1(p.fmt + p.fmt_lo);
    uint32_t at = p.fmt_lo + 1u;
    uint32_t width = getno_adv(&p, &at);
    uint32_t decimals;
    uint32_t count = 0u;
    at++;
    decimals = getno_adv(&p, &at);
#if defined(PLANC_REAL_IEEE)
    {
        /* the REAL is an IEEE single: the routine works on its ND double, made exactly
         * (planc_real_ieee.inc); the word behind the REAL plays no part */
        uint64_t nd = planc_real_out_value(hi);
        hi = (uint32_t)(nd >> 32);
        lo = (uint32_t)nd;
    }
#endif
    if (!planc_real_out(p.dev, letter, width, decimals, hi, lo, &count))
    {
        planc_k = 1; /* IF K RET: the routine leaves at once with the flag set */
        return;
    }
    ret(count);
}

/* ---- INPUT ---------------------------------------------------------------------------
 *
 * #INI4 and #INBY of PLANC-LIB, read from their machine code as the ND Linker put them
 * into the domain of probe IN01 (oracle-out/IN01/IN01.DOM, nd500-dis; "IN xxxx" is the
 * address of an instruction in its program segment). nd500-dis lost its place at
 * IN 0418 to 042E; those bytes were decoded by hand (E1 4E 54 FF7E is LOOPI with a
 * halfword displacement back to IN 0396, then W INCR B.34B, W MOVE B.4CB,B.24B,
 * W TEST B.40B, IF = GO, W1 := B.24B, W1 NEG, W1 =: B.24B, GO IN 04B4).
 * The bytes a program reads under nd500x when the harness types one line were measured
 * with probe IN04 (the line 21: 62B 61B 15B, then the next line) - the line end is a
 * carriage return and no line feed comes before or after it. The host's console hands a
 * line feed of standard input on as a carriage return (planc_mon_ndmon.c, fetch).
 * Checked against the real programs: tutorial ch04/T0407 (21 with 'I8': 21, value 2),
 * ch08/T0811 (Kari with 'A8': "Kari    ", value 4), probe IN02 ('I4' on EXIT: 4).
 */

/* LIB #INBYT (IN 08B7): one byte through MON1 (IN 08D8: monitor call 1B InByte), AND 177B.
 * -1 when the monitor call came back with K set (IF K RET in every routine above it). */
static int inbyt(uint32_t dev)
{
    int c = planc_mon_inbyte(dev);
    if (c < 0)
    {
        planc_k = 1;
        return -1;
    }
    return c & 0x7F;
}

/*
 * #INI4 - INPUT of an INTEGER (IN 032C). The format: its first letter (AND 337B) O reads
 * octal, I decimal, any other letter decimal with a width of 100; the width is the number
 * behind the letter (#GETNO), 0 or none giving 100. At most `width` bytes are taken:
 *      the very first byte a line feed: skipped, not counted as a position
 *      before the first digit: '-' sets the sign (decimal only), blank and '+' ('+'
 *          decimal only) and every other byte that is no digit are skipped
 *      carriage return or ',': the end
 *      after the first digit, any byte that is no digit: the end
 * The number goes into the third word of the block (R.44B), negated when '-' was seen.
 * W1 is the count of bytes read, less one for the byte that ended the number - and as
 * the real routine counts: the count is made one less twice when the end was a carriage
 * return or ',' before any digit or after a skipped line feed (IN 03E6 and IN 04B4), and
 * once when the width ran out (IN 041D adds one, IN 04B4 takes it away). No overflow test.
 */
void planc_ini4(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t fmt_lo = p.fmt_lo;
    int32_t width;
    int32_t last;
    int32_t i = 0;
    int32_t count = 0;
    uint32_t acc = 0;
    uint32_t letter;
    int started = 0;
    int minus = 0;
    int lf = 0;
    int octal;
    int c;

    width = planc_s4(getno(&p, fmt_lo + 1u)); /* IN 0348 to 035D  */
    if (width == 0)
    {
        width = 100; /* IN 0363          */
    }
    letter = planc_ld1(p.fmt + fmt_lo) & 0xDFu;
    octal = letter == 'O'; /* IN 036C to 0375  */
    if (!octal && letter != 'I')
    {
        width = 100; /* IN 0384          */
    }
    last = width - 1;
    if (i > last)
    {
        goto ran_out; /* IN 0393, 0439    */
    }
    for (;;)
    {
        c = inbyt(p.dev); /* IN 0396, 043C    */
        if (c < 0)
        {
            return;
        }
        count++;
        if (count == 1 && c == 0x0A)
        { /* IN 03A1, 0447    */
            lf = 1;
            continue;
        }
        if (!octal && c == '-' && !started)
        { /* IN 03AF          */
            minus = 1;
            goto next;
        }
        if ((c == ' ' || (!octal && c == '+')) && !started) /* IN 03BE, 0455    */
        {
            goto next;
        }
        if (c == 0x0D || c == ',')
        { /* IN 03D0, 0461    */
            if (started == 1 && !lf)
            {
                goto done;
            }
            if (count > 0)
            {
                count--; /* IN 03E6, 0477    */
            }
            goto done;
        }
        if (c < '0' || c > (octal ? '7' : '9'))
        { /* IN 03EE, 047F    */
            if (!started)
            {
                goto next; /* IN 0402, 0493    */
            }
            goto done;
        }
        started = 1; /* IN 0408, 0499    */
        acc = octal ? (acc << 3) + ((uint32_t)c & 7u) : (acc * 10u) + ((uint32_t)c & 0xFu);
    next:
        if (++i > last) /* IN 0418, 04AB    */
        {
            break;
        }
    }
ran_out:
    count++; /* IN 041D, 04AF    */
done:
    planc_st4(p.at, minus ? 0u - acc : acc); /* IN 041F to 0429  */
    if (count > 0)
    {
        count--; /* IN 04B4          */
    }
    ret((uint32_t)count);
}

/*
 * #INBY - INPUT of a text into BYTES (IN 00FE). The width is the number behind the
 * format's letter (#GETNO). A letter other than A: the length of the BYTES. 'A' alone
 * (no number): the length of the BYTES, at most 136, and no blanks are added.
 *      the very first byte a line feed: skipped
 *      the very first byte a carriage return, when blanks are added: skipped
 *      a carriage return: the end; with blanks added the BYTES is filled with blanks up
 *          to the width
 *      every other byte goes into the BYTES, one after the other from its lowest index,
 *          until the width is full (the rest of the line stays for the next INPUT)
 * The bytes are written from the lowest index on for `width` positions: a width larger
 * than the BYTES writes past its end, as the real routine does (IN 019F, IN 01BF).
 * W1 is the count of bytes read, less the carriage return and a skipped line feed.
 */
void planc_inby(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t t = planc_ld4(p.at);
    uint32_t idx = planc_ld4(p.at + 4u);
    int32_t len = planc_s4(planc_ld4(p.at + 8u) - idx + 1u);
    int32_t width;
    int32_t last;
    int32_t i = 0;
    int32_t count = 0;
    int free_form = 0;
    int lf = 0;
    int c;

    width = planc_s4(getno(&p, p.fmt_lo + 1u)); /* IN 0116 to 012B  */
    if ((planc_ld1(p.fmt + p.fmt_lo) & 0xDFu) != 'A')
    {
        width = len; /* IN 013B          */
    }
    if (width == 0)
    { /* IN 0143          */
        width = len;
        if (width > 135)
        {
            width = 136; /* IN 0155          */
        }
        free_form = 1; /* IN 015A          */
    }
    last = width - 1;
    if (i > last)
    {
        goto end; /* IN 0169          */
    }
    for (;;)
    {
        c = inbyt(p.dev); /* IN 016B          */
        if (c < 0)
        {
            return;
        }
        count++;
        if (count == 1 && c == 0x0A)
        { /* IN 0176          */
            lf = 1;
            continue;
        }
        if (count == 1 && !free_form && c == 0x0D)
        { /* IN 0184          */
            count--;
            continue;
        }
        if (c == 0x0D) /* IN 0196          */
        {
            break;
        }
        planc_st1(t + idx++, (uint32_t)c); /* IN 019B to 01A2  */
        if (++i > last)                    /* IN 01A4          */
        {
            goto end;
        }
    }
    if (count < width && !free_form)
    {                              /* IN 01AA, 01AF    */
        for (i++; i <= width; i++) /* IN 01B3 to 01C4  */
        {
            planc_st1(t + idx++, ' ');
        }
    }
    if (count > 0)
    {
        count--; /* IN 01C8          */
    }
end:
    if (lf)
    {
        count--; /* IN 01CE          */
    }
    ret((uint32_t)count);
}

/* LIB U 0E73 of the domain of probe RX03, called by #INRE: the same as #INBYT above (one
 * byte through monitor call 1B, AND 177B; -1 with K set when the call came back with K). */
int planc_lib_inbyt(uint32_t dev)
{
    return inbyt(dev);
}

/*
 * #INRE - INPUT of a REAL (U 0542 and U 07A6 to 0815 of the domain of probe RX03; the rest
 * of the body is planc_real_in.c, which says where every step comes from).
 *      U 07AC  idx = lowest index + 1; the width = #GETNO from idx (U 0E12, getno_adv
 *              here: the same code)
 *      U 07D3  the letter AND 337B: E, or F, with a width that is not 0: the width stays and
 *              the number after the next character is read (#GETNO, B.70B), which nothing
 *              uses after; any other letter, or a width of 0: the width is 16 (and B.70B 6)
 *      U 0555  the body, then (U 0561 to 0566) the eight bytes of the double it gives go into
 *              the caller's value slot R.44B and W1 into R.60B. The REAL is the high word: the
 *              code behind the call reads four bytes at R.44B (F MOVE), so the double is cut,
 *              not rounded.
 * K set (IF K RET, U 055E): nothing is stored, W1 is what the body left in it.
 */
void planc_inre(uint32_t pb)
{
    parameters p = fetch(pb);
    uint32_t idx = p.fmt_lo + 1u;
    uint32_t width = getno_adv(&p, &idx);
    uint32_t letter = planc_ld1(p.fmt + p.fmt_lo) & 0xDFu;
    uint32_t hi = 0u;
    uint32_t lo = 0u;
    uint32_t w1 = 0u;
    int r;
    if ((letter == 'E' || letter == 'F') && width != 0u)
    {
        idx++;                      /* U 07FF: W INCR B.6C */
        (void)getno_adv(&p, &idx); /* U 0809: the decimals into B.70B, never read again */
    }
    else
    {
        width = 16u; /* U 07F7 */
    }
    r = planc_real_in(p.dev, width, planc_lib_inbyt, &hi, &lo, &w1);
    if (r < 0)
    {
        return; /* K from the monitor call (inbyt set it) */
    }
    if (r == 0)
    {
        planc_w1 = w1; /* the body left with K set by its own test */
        planc_k = 1;
        return;
    }
#if defined(PLANC_REAL_IEEE)
    /* the number read, as an IEEE single rounded once (planc_real_ieee.inc); the eight bytes
     * the routine stores are that single and a zero word */
    hi = planc_real_in_value(((uint64_t)hi << 32) | lo);
    lo = 0u;
#endif
    planc_st4(p.at, hi);
    planc_st4(p.at + 4u, lo);
    planc_st4(p.at + 12u, w1); /* W1 =: B.30B of the wrapper: R.60B of the caller */
    ret(w1);
}
