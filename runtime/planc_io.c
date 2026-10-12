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
 *   printed. Not read from the library and not here: #UTRE (REAL, refused: BUGS.md B3)
 *   and the input routines (INPUT is refused by the front end).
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

#include <stdio.h>

static void (*sink)(uint8_t byte);
static int pending_cr;

static void put(uint8_t byte)
{
    if (sink)
        sink(byte);
    else
        putc(byte, stdout);
}

void planc_terminal_sink(void (*s)(uint8_t byte)) { sink = s; }

void planc_terminal_flush(void)
{
    if (pending_cr) {
        pending_cr = 0;
        put(0x0D);
    }
    if (!sink)
        fflush(stdout);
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
void planc_outbt(uint32_t device, uint32_t byte)
{
    uint8_t c = (uint8_t)(byte & 0xFFu);
    if (device != 1u) {
        char text[120];
        snprintf(text, sizeof text,
                 "output to device %lu: the host runtime only has device 1, the terminal",
                 (unsigned long)device);
        planc_stop(text);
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
        return;
    if (pending_cr) {
        pending_cr = 0;
        if (c != 0x0A)
            put(0x0D);
    }
    if (c == 0x0D)
        pending_cr = 1;
    else
        put(c);
}

/* The parameters of OUTPUT as the caller stored them (CP 8): the frame the library
 * routine would have lies at the caller's B.10B. */
typedef struct {
    uint32_t dev;
    uint32_t fmt, fmt_lo, fmt_hi;       /* the descriptor of the format text (CP 1.5) */
    uint32_t at;                        /* address of the value slot */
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
static uint32_t getno(const parameters *p, uint32_t idx)
{
    uint32_t acc = 0, limit = (p->fmt_hi - p->fmt_lo + 1u) + 1u;
    for (;;) {
        uint32_t c = planc_ld1(p->fmt + idx) & 0x7Fu;
        if (c <= 0x2Fu || c >= 0x3Au)
            break;
        if (planc_s4(idx) >= planc_s4(limit))
            break;
        acc = (acc + (planc_ld1(p->fmt + idx) & 0x0Fu)) * 10u;
        idx++;
    }
    return planc_div(4, acc, 10u);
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
static uint32_t star_field(uint32_t dev, uint32_t width)
{
    uint32_t n = width - 1u, count = 0;
    if (planc_s4(n) > 0) {
        planc_outbt(dev, ' ');
        count++;
    }
    while (n != 0u) {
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
    uint32_t need = digits + (sign != ' ' ? 1u : 0u), count = 0, i;
    if (planc_s4(need) > planc_s4(width))
        return 0u - star_field(dev, width);
    for (i = need; planc_s4(i) < planc_s4(width); i++) {
        planc_outbt(dev, ' ');
        count++;
    }
    if (sign != ' ') {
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
static const uint32_t ten[10] = { 1000000000u, 100000000u, 10000000u, 1000000u, 100000u,
                                  10000u,      1000u,      100u,      10u,      1u };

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
    uint32_t count = 0, sign = ' ', digits, r, i;
    int zero = 0;

    if ((letter & 0xDFu) == 'B') {
        /* the width, held between 1 and 4, is the number of bytes; high byte first */
        uint32_t n = planc_s4(width) < 1 ? 1u : planc_s4(width) > 4 ? 4u : width;
        for (i = n; i > 0; i--)
            planc_outbt(p.dev, (value >> (8u * (i - 1u))) & 0xFFu);
        ret(n);
        return;
    }
    if (value == 0x80000000u) {
        static const char lowest[] = "-2147483648";     /* a text in the real library */
        for (i = 0; i < 11; i++)
            planc_outbt(p.dev, (uint8_t)lowest[i]);
        ret(11u);
        return;
    }
    if ((letter & 0xDFu) == 'O' || letter == 'Z') {
        /* digits = (number of the highest bit that is set) / 3 + 1 */
        int top = 0, b;
        for (b = 31; b > 0; b--)
            if (value & (1u << b)) {
                top = b;
                break;
            }
        digits = (uint32_t)top / 3u + 1u;
        if (width == 0u)
            width = digits;
        if (letter == 'Z') {
            for (i = digits; planc_s4(i) < planc_s4(width); i++) {
                planc_outbt(p.dev, '0');
                count++;
            }
            if (planc_s4(width) < planc_s4(digits))
                digits = width;
        } else {
            r = spasi(p.dev, width, ' ', digits);
            count += r;
            if (planc_s4(r) < 0) {
                ret(count);
                return;
            }
        }
        if (digits == 11u) {            /* the top digit holds two bits only */
            planc_outbt(p.dev, '0' + ((value >> 30) & 3u));
            count++;
            digits = 10u;
        }
        for (i = digits; i > 0; i--) {
            planc_outbt(p.dev, '0' + ((value >> (3u * (i - 1u))) & 7u));
            count++;
        }
        ret(count);
        return;
    }
    if (planc_s4(value) < 0) {
        value = 0u - value;
        sign = '-';
    }
    if (p.fmt_hi == 0xFFFFFFFFu || (letter & 0xDFu) != 'I')
        width = 0u;
    for (digits = 10u; digits > 0u && value < ten[10u - digits]; digits--)
        ;
    if (digits == 0u) {
        digits = 1u;
        zero = 1;
    }
    if (width == 0u) {
        if (sign != ' ') {
            planc_outbt(p.dev, sign);
            count++;
        }
    } else {
        r = spasi(p.dev, width, sign, digits);
        count += r;
        if (planc_s4(r) < 0) {
            ret(count);
            return;
        }
    }
    if (zero) {
        planc_outbt(p.dev, '0');
        count++;
    } else {
        /* one digit for each power of ten, the highest first (W DIV4 in the real one) */
        for (i = 10u - digits; i < 10u; i++) {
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
    uint32_t text = planc_ld4(p.at), lo = planc_ld4(p.at + 4u), hi = planc_ld4(p.at + 8u);
    uint32_t length = hi - lo + 1u, width = length, count = 0, n, i, at;
    uint32_t fmt_len = p.fmt_hi - p.fmt_lo + 1u;
    int right = 1, is_free;

    is_free = p.fmt_hi == 0xFFFFFFFFu || (planc_ld1(p.fmt + p.fmt_lo) & 0xDFu) != 'A' ||
              fmt_len == 1u ||
              (fmt_len == 2u && (planc_ld1(p.fmt + p.fmt_lo + 1u) & 0xDFu) == 'L');
    if (!is_free) {
        uint32_t idx = p.fmt_lo + 1u;
        if ((planc_ld1(p.fmt + idx) & 0xDFu) == 'L') {
            right = 0;
            idx++;
        }
        width = getno(&p, idx);
        if (right && planc_s4(width) > planc_s4(length)) {
            count += spasi(p.dev, width, ' ', length);
            width = length;
        }
    }
    n = right || planc_s4(width) < planc_s4(length) ? width : length;
    for (i = 0, at = lo; planc_s4(i) < planc_s4(n);) {
        uint32_t c = planc_ld1(text + at);
        if (c == '$') {
            if (planc_s4(at + 1u) <= planc_s4(hi) && planc_ld1(text + at + 1u) == '$') {
                planc_outbt(p.dev, '$');
                count++;
                at += 2u;
                i += 2u;
            } else {
                planc_outbt(p.dev, 0x0D);
                planc_outbt(p.dev, 0x0A);
                count += 2u;
                at++;
                i++;
            }
        } else {
            planc_outbt(p.dev, c);
            count++;
            at++;
            i++;
        }
    }
    if (!right && length != width)
        count += spasi(p.dev, width, ' ', length);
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
    uint32_t width = getno(&p, p.fmt_lo + 1u), count = 0;
    if (p.fmt_hi != 0xFFFFFFFFu && (planc_ld1(p.fmt + p.fmt_lo) & 0xDFu) == 'L')
        count += spasi(p.dev, width, ' ', 0u);
    planc_outbt(p.dev, planc_ld4(p.at) != 0u ? 'T' : 'F');
    ret(count + 1u);
}
