/*
 * jumps.c - ND-500 back end: which jumps get the one-byte distance and which the
 * two-byte one.
 *
 * WHY THIS FILE EXISTS
 *   Every jump of the ND-500 (GO, IF rel GO, LOOPI, LOOPD) has a form with a one-byte
 *   distance and a form with a two-byte distance. nd500-as does not choose: the text
 *   must say ":b" or ":h" (docs/be-nd500/code-patterns.md section 10). PLANC-500 G
 *   chooses, by a method of its own that is NOT "the short form whenever the distance
 *   fits": a forward jump over 127 bytes fits in one byte and is written long. To give
 *   the same bytes this pass does what the real compiler does, step by step.
 *
 * WHAT PLANC-500 G DOES (read in nd500/planc-500-g00.asm, the real compiler's own code)
 *   It does not write an instruction to the object file when it makes it. The pieces of
 *   the code go into a list, and the list is two windows of at most 127 bytes each:
 *
 *       written out <- [ behind window ] middle [ ahead window ] <- new pieces
 *                      0800B6C4         0800B6C8                 0800B6CC   list pointers
 *                      0800B6D0         0800B6D4                 0800B6D8   byte positions
 *
 *   - 0801C521, 0801C68B, 0801C7AE put a new piece at the end, add its length (table at
 *     0800B874: piece kinds 89..8F are 1..7 bytes, an address is 4, a jump mark E0 and a
 *     label mark E8 are 0) and then, WHILE the ahead window is longer than 127 bytes
 *     (0801C670: "W1 COMP 177B; IF <= GO"), call 0801CED3.
 *   - 0801CED3 moves ONE piece from the ahead window to the behind window. First it
 *     writes pieces out of the behind window until that is no longer than 127 bytes
 *     (0801CED9-0801CEF1). Then, if the piece at the middle is a jump mark (E0):
 *       a. the pieces ahead are searched for the label of the jump, the very last piece
 *          left out (0801CF71-0801CFE8). Found: the jump becomes the short form - its
 *          distance piece is made one byte, the opcode is changed and the end position
 *          0800B6D8 goes down by one (0801CF97).
 *       b. if not found, the behind window is searched (0801CFEA-0801D089). Found: the
 *          short form too, and the distance is filled in.
 *       c. found in neither: the jump stays in the long form for good (0801D08C makes
 *          the mark F0).
 *   - Every jump is first made in the LONG form: opcode and a two-byte distance
 *     (GENJUMP 08019AE2 puts a mark E0, a one-byte piece and a two-byte piece). So GO is
 *     three bytes in the long form; the four-byte GO (C2) is never written.
 *   - 0801C968 empties the windows: every piece that is left goes through the middle the
 *     same way, with no test of the 127 bytes. It is called from two places of the code
 *     generator (08013D3F, 08014157) and from the main program; that these are the end
 *     of a routine and of a module was not read, only that no probe shows the windows
 *     emptied between a jump and its label.
 *
 * WHAT FOLLOWS FROM THAT (and was then measured, see below)
 *   forward   short exactly when the label comes within 127 bytes of the start of the
 *             jump, counted while this jump and every jump after it are still in the
 *             long form. A plain IF over n bytes of statements: short up to n = 124
 *             (distance 126), long from n = 125 on, though 127 would fit in a byte.
 *   backward  short exactly when the label lies at most 127 bytes before the start of
 *             the jump. -127 is short, -128 is long, though -128 would fit.
 *   order     jumps are decided in the order they stand, each one when 127 bytes have
 *             been made after it or the routine ends. A jump inside a forward jump is
 *             still long when the outer one is decided, so the outer one can come out
 *             long with a final distance of 127.
 *   LOOPI and LOOPD go the same way; the distance counts from the first byte of the
 *   instruction.
 *
 * EVIDENCE
 *   Probes tests/oracle/be/JMP01 to JMP05 (real listings in tests/bytes/golden), made
 *   to put a jump just under and just over each limit:
 *     JMP01  IF over 123, 124, 125, 126 bytes: distances 125, 126 short; 128, 129 long
 *     JMP02  GO back: -126, -127 short; -128, -129 long
 *     JMP03  an IF inside an IF, outer distance with both long 127, 128, 129: short,
 *            long (final distance 127), long; the GO over an ELSE part: 126 short, 128
 *            long
 *     JMP04  W LOOPI and W LOOPD back: -119 to -127 short, -128 long
 *     JMP05  an IF over two calls; DO WHILE ENDDO: the jump out and the GO back
 *   The method was also run over all 491 jumps of the 132 real listings that were there
 *   before, and gave the real form for every one (docs/be-nd500/byte-differences.md
 *   section 8).
 *
 * HOW THIS PASS DOES IT
 *   It reads the assembly text the emitter made, works out the length in bytes of every
 *   instruction line (instruction_length()), and runs the two windows over the lines of
 *   the text part (decide()). Whole instructions are moved where the real compiler
 *   moves pieces of them; that gives the same result, because a label never stands
 *   inside an instruction and the search for a label is the only thing a move decides.
 *   The whole file is one run with the windows emptied once, at its end. If the real
 *   compiler empties them at the end of every routine that changes nothing: a jump and
 *   its label are always in the same routine, and a jump that is still undecided when
 *   the windows are emptied finds its label either way.
 *
 * LIMITS - what a later change must keep in mind
 *   - The lengths are those nd500-as gives the operand forms listed at
 *     operand_length(). Each row of the tables below was assembled and its length read
 *     from the object (2026-10-12). A line that is not in the tables STOPS the compiler
 *     with the line in the message. Never add a row without assembling it.
 *   - tests/bytes/lengths_nd500.c holds this length function against the addresses
 *     nd500-as gives every label of every probe. A wrong length is found there, not by
 *     a byte that differs from the real compiler.
 *   - A jump longer than 32767 bytes cannot be written in the two-byte form. The real
 *     compiler writes the distance modulo 65536 (probes MJ01 to MJ06). Forward, this
 *     pass leaves the jump to nd500-as, which does the same; backward (below -32768)
 *     nd500-as cannot write it and the pass writes the bytes itself, see raw_jump().
 *   - Only the size of a jump is chosen here. Nothing in this file changes what an
 *     instruction does; a wrong choice could only make the assembler fail (nd500-as
 *     ends with a fault of its own when a ":b" distance does not fit - measured with
 *     "go L1:b" over 133 bytes), never a program that computes something else.
 */
#include "jumps.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WINDOW 127 /* 0801C670, 0801CEE5: "COMP 177B" */

/* ---- messages ----------------------------------------------------------------------- */

typedef struct
{
    char *err;
    size_t cap;
    int failed;
} report;

static void fail(report *r, const char *line, size_t line_len, const char *fmt, ...)
{
    va_list ap;
    int n;

    if (r->failed)
    {
        return;
    }
    r->failed = 1;
    if (!r->err || !r->cap)
    {
        return;
    }
    va_start(ap, fmt);
    n = vsnprintf(r->err, r->cap, fmt, ap);
    va_end(ap);
    if (n > 0 && (size_t)n < r->cap && line)
    {
        snprintf(r->err + n, r->cap - (size_t)n, ": \"%.*s\"", (int)line_len, line);
    }
}

/* ---- text helpers ------------------------------------------------------------------- */

typedef struct
{
    const char *p;
    size_t n;
} span;

static span trim(const char *p, size_t n)
{
    span s;
    while (n && (*p == ' ' || *p == '\t' || *p == '\r'))
    {
        p++;
        n--;
    }
    while (n && (p[n - 1] == ' ' || p[n - 1] == '\t' || p[n - 1] == '\r'))
    {
        n--;
    }
    s.p = p;
    s.n = n;
    return s;
}

static int is(span s, const char *word)
{
    size_t n = strlen(word);
    return s.n == n && memcmp(s.p, word, n) == 0;
}

/* The next word of a line: up to the next blank. `rest` moves behind it. */
static span word(span *rest)
{
    span w;
    *rest = trim(rest->p, rest->n);
    w.p = rest->p;
    w.n = 0;
    while (w.n < rest->n && w.p[w.n] != ' ' && w.p[w.n] != '\t')
    {
        w.n++;
    }
    rest->p += w.n;
    rest->n -= w.n;
    *rest = trim(rest->p, rest->n);
    return w;
}

/* The next operand of an operand list: up to the next comma that is not inside
 * brackets. Returns 0 when the list is used up. */
static int next_operand(span *rest, span *op)
{
    size_t i;
    int depth = 0;

    *rest = trim(rest->p, rest->n);
    if (!rest->n)
    {
        return 0;
    }
    for (i = 0; i < rest->n; i++)
    {
        char c = rest->p[i];
        if (c == '(')
        {
            depth++;
        }
        else if (c == ')')
        {
            depth--;
        }
        else if (c == ',' && depth == 0)
        {
            break;
        }
    }
    *op = trim(rest->p, i);
    if (i < rest->n)
    {
        i++;
    }
    rest->p += i;
    rest->n -= i;
    return 1;
}

/* A whole number at the start of s: sign and decimal digits. Returns how many characters
 * it took, 0 when there is none. */
static size_t number(span s, int64_t *value)
{
    size_t i = 0;
    int neg = 0;
    int64_t v = 0;

    if (i < s.n && s.p[i] == '-')
    {
        neg = 1;
        i++;
    }
    if (i >= s.n || !isdigit((unsigned char)s.p[i]))
    {
        return 0;
    }
    for (; i < s.n && isdigit((unsigned char)s.p[i]); i++)
    {
        /* a value of ten digits or more is counted as "big" and no further (a long may
         * be 32 bits): every size limit below is far smaller */
        if (v < 100000000)
        {
            v = (v * 10) + (s.p[i] - '0');
        }
    }
    *value = neg ? -v : v;
    return i;
}

static int name_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}
static int name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

/* "(rN)" - the register a place is indexed by - at the end of s: cut off, 1 returned. */
static int cut_index(span *s)
{
    if (s->n >= 4 && s->p[s->n - 1] == ')' && s->p[s->n - 4] == '(' && s->p[s->n - 3] == 'r' &&
        s->p[s->n - 2] >= '1' && s->p[s->n - 2] <= '4')
    {
        s->n -= 4;
        return 1;
    }
    return 0;
}

/*
 * THE LENGTH OF ONE OPERAND
 *
 * Rule: the number of bytes nd500-as writes for an operand follows from how the operand
 *   is written and, for a constant, from the data type the instruction reads it in:
 *
 *     $n   -32..31                      1   (short constant)
 *     $n   in a BY operand              2   (CD and one byte, whatever n is)
 *     $n   in an H operand              2 for -128..127, else 3 (CE and two bytes)
 *     $n   in a W operand               2 for -128..127, 3 for -32768..32767, else 5
 *     $n:b / $n:h / $n:w                2 / 3 / 5, as the text says
 *     $NAME, $NAME+n                    5   (an address as a word constant, CF)
 *     rN                                1   (register, D0..D3)
 *     b.n, r.n   n a multiple of 4, 0..252      1   (short displacement)
 *                n 0..255                       2   (C1 / C9 and a byte)
 *                n 256..65535                   3   (C2 / CA and two bytes)
 *     b.n(rN)    n 0..255 / 256..65535          2 / 3
 *     ind(b.n), ind(b.n)(rN)   the same         2 / 3
 *     rN.n       n 0..255 / 256..65535          2 / 3
 *     r.n, rN.n  n below 0                      5   (the four-byte displacement: nd500-as
 *                                                   writes it for -1, -128, -129 and
 *                                                   -40000 alike, assembled 2026-10-12;
 *                                                   PLANC-500 G has it for the array of a
 *                                                   record whose index 0 lies in front of
 *                                                   the record - W1 LADDR R.37777777774B is
 *                                                   seven bytes, tests/oracle/be RC01 line 48)
 *     NAME, NAME+n, NAME-n, the same with (rN)  5   (absolute address)
 * Why: the pass must know where every instruction starts to choose the jump forms.
 * Evidence: each row assembled with nd500-as and the length read from the object, with
 *   the values on both sides of every limit in the table (2026-10-12; the lines are of
 *   the kind "w1 := b.252" 2 bytes, "w1 := b.256" 4 bytes, "h1 := $65535" 4 bytes,
 *   "by1 := $255" 3 bytes). tests/bytes/lengths_nd500.c checks all of it again on every
 *   probe.
 *     b.n, b.n(rN)  n below 0                   5   (C3 / DD and four bytes: nd500-as
 *                                                   for b.-4, b.-4(r2) and b.-129(r2),
 *                                                   assembled 2026-11-29; PLANC-500 G has
 *                                                   BY RLADDR B.37777777774B(W2), seven
 *                                                   bytes, for an element of an array of
 *                                                   records with two dimensions in a
 *                                                   routine, tests/oracle/be RAR1 line 10)
 * Limit: anything not in the table - a displacement above
 *   65535, "r.n(rN)" (nd500-as refuses it), a constant where the instruction writes a
 *   result - gives -1, and the caller stops with the line. `cls` is the data type of
 *   the operand: 'B', 'H', 'W'; 'D' a place that is written to or an address (no
 *   constant); 'X' a constant that must carry its size (INIT, ENTM).
 */
static int displacement(int64_t n)
{
    if (n < 0 || n > 65535)
    {
        return -1;
    }
    return n <= 255 ? 2 : 3;
}

/* The length of NAME, NAME+n or NAME-n (s starts with a name character): the address
 * takes four bytes after the mode byte, so 5; -1 if the text is none of the three. */
static int name_offset_length(span s)
{
    int64_t v;
    size_t k;

    for (k = 1; k < s.n && name_char(s.p[k]); k++)
        ;
    if (k < s.n)
    {
        span t;
        if (s.p[k] != '+' && s.p[k] != '-')
        {
            return -1;
        }
        t.p = s.p + k + 1;
        t.n = s.n - k - 1;
        if (!t.n || number(t, &v) != t.n || v < 0)
        {
            return -1;
        }
    }
    return 5;
}

/* The length of an operand that starts with '$' (c is the text behind the '$'): a
 * constant, a constant with its size, or an address as a value. */
static int immediate_length(span c, char cls)
{
    int64_t v;
    size_t k;
    /* 'S': the operand of "X =: operand" for a special register (plain_forms, below); a
     * place as 'D', and a constant of any size (probe ASP37) */
    int special = cls == 'S';
    if (special)
    {
        cls = 'D';
    }

    /* the float word of a REAL literal, "$0xHHHHHHHH" (eight hex digits, above 65535): a
     * constant of four bytes, 5 with the mode byte, in a W or F operand (BUGS.md B3,
     * src/planc/be-nd500/regs.inc src_text) */
    if ((c.n == 10 || (c.n == 12 && c.p[10] == ':' && c.p[11] == 'w')) && c.p[0] == '0' &&
        c.p[1] == 'x')
    {
        /* (a word above 0xFFFF8000 is written with ":w": nd500-as takes 0xFFFFFFFF for the short
         * constant -1 otherwise, RL32) */
        size_t h;
        for (h = 2; h < 10 && isxdigit((unsigned char)c.p[h]); h++)
            ;
        if (h == 10)
        {
            return cls == 'W' ? 5 : -1;
        }
    }
    k = number(c, &v);
    if (k)
    {
        if (k + 2 == c.n && c.p[k] == ':')
        {
            switch (c.p[k + 1])
            {
            case 'b':
                return 2;
            case 'h':
                return 3;
            case 'w':
                return 5;
            default:
                return -1;
            }
        }
        /* a short constant as a place that is written to ("w1 =: $5", "w stz $6"): one byte, the
         * constant in the operand byte, as the real PLANC-500 G object has it (ASM53, ASP11:
         * 20 05 and 4A 06; docs/real-compiler-faults.md 1.29, 1.47). -128..127 outside that
         * takes two bytes ("w1 =: $40", "f1 =: $40", "d1 =: $-100": probe ASP24). After a
         * special register a longer constant takes three bytes to 16 bits and five beyond,
         * as a W operand ("ced =: $1000" three, "ote2 =: $-40000" five: probe ASP37);
         * after the W, H, BY, F and D registers and W STZ and W MOVE the front end writes
         * the size into the text, ":h" or ":w" (probe ASP57, src/planc/fe/asm500.inc
         * a5_written_number), and the sized constant above gives its length. */
        if (k == c.n && cls == 'D' && v >= -32 && v <= 31)
        {
            return 1;
        }
        if (k == c.n && cls == 'D' && v >= -128 && v <= 127)
        {
            return 2;
        }
        if (k == c.n && special)
        {
            return v >= -32768 && v <= 32767 ? 3 : 5;
        }
        if (k != c.n || cls == 'D' || cls == 'X')
        {
            return -1;
        }
        if (v >= -32 && v <= 31)
        {
            return 1;
        }
        if (cls == 'B')
        {
            return 2;
        }
        if (v >= -128 && v <= 127)
        {
            return 2;
        }
        if (cls == 'H')
        {
            return 3;
        }
        return v >= -32768 && v <= 32767 ? 3 : 5;
    }
    /* an address as a value: $NAME, $NAME+n, $NAME-n */
    if (!c.n || !name_start(c.p[0]) || cls == 'D' || cls == 'X')
    {
        return -1;
    }
    return name_offset_length(c);
}

static int operand_length(span op, char cls)
{
    int64_t v;
    int indexed;

    if (!op.n)
    {
        return -1;
    }
    if (op.n > 5 && memcmp(op.p, "alt(", 4) == 0 && op.p[op.n - 1] == ')' && op.p[4] != '$')
    {
        /* alt(X): the ALT prefix byte C8, then the operand X (nd500-as parse.y _alt_op;
         * PLANC-500 G's ROUTINE DOMAIN, probe dcl/K4P128: "r := alt(r.8)" is 18 C8 82,
         * "tos := alt(r.0)" FD BD C8 80) */
        span t;
        int inner;
        t.p = op.p + 4;
        t.n = op.n - 5;
        inner = operand_length(t, cls);
        return inner < 0 ? -1 : inner + 1;
    }
    if (op.p[0] == '$')
    {
        span c;
        c.p = op.p + 1;
        c.n = op.n - 1;
        return immediate_length(c, cls);
    }
    indexed = cut_index(&op);
    if (op.n == 2 && op.p[0] == 'r' && op.p[1] >= '1' && op.p[1] <= '4')
    {
        return indexed ? -1 : 1; /* a register */
    }
    if (op.n > 2 && (op.p[0] == 'b' || op.p[0] == 'r') && op.p[1] == '.')
    {
        span t;
        t.p = op.p + 2;
        t.n = op.n - 2;
        if (number(t, &v) != t.n)
        {
            return -1;
        }
        if (v < 0 && op.p[0] == 'b')
        {
            return 5; /* b.-n and b.-n(rN): C3 / DD and four bytes (see the table above) */
        }
        if (indexed)
        {
            return op.p[0] == 'b' ? displacement(v) : -1;
        }
        if (v >= 0 && v <= 252 && v % 4 == 0)
        {
            return 1;
        }
        if (v < 0 && op.p[0] == 'r')
        {
            return 5; /* r.-n: CB and four bytes (see the table above) */
        }
        return displacement(v);
    }
    if (op.n > 7 && memcmp(op.p, "ind(b.", 6) == 0 && op.p[op.n - 1] == ')')
    {
        span t;
        t.p = op.p + 6;
        t.n = op.n - 7;
        if (number(t, &v) != t.n)
        {
            return -1;
        }
        return displacement(v);
    }
    if (op.n > 3 && op.p[0] == 'r' && op.p[1] >= '1' && op.p[1] <= '4' && op.p[2] == '.')
    {
        span t;
        t.p = op.p + 3;
        t.n = op.n - 3;
        if (indexed || number(t, &v) != t.n)
        {
            return -1;
        }
        if (v < 0)
        {
            return 5; /* rN.-n: FD and four bytes (see the table above) */
        }
        return displacement(v);
    }
    /* an absolute address: NAME, NAME+n, NAME-n */
    if (!name_start(op.p[0]))
    {
        return -1;
    }
    return name_offset_length(op);
}

/*
 * THE LENGTH OF THE OPCODE, AND THE DATA TYPE OF EACH OPERAND
 *
 * Rule: one row per mnemonic. `len` is the number of opcode bytes for the data types BI,
 *   BY, H, W in that order (0: the form does not exist or was not assembled); `ops` has
 *   one letter per operand: T the data type of the instruction, B / H / W a fixed one,
 *   D a place that is written to or an address.
 * Why: an opcode is one byte, or two when it starts with FC, FD, FE or FF, and that
 *   differs between the data types of one mnemonic (W STZ is 4A, BI STZ is FC 85); the
 *   count of a shift is read as a byte whatever the instruction's type is, the count of
 *   BMOVE as a word.
 * Evidence: every row was assembled with nd500-as for each data type - once with plain
 *   operands, and once per operand with the constants 200 and 40000, which come out as
 *   2 and 2 bytes in a BY operand, 3 and 3 in an H operand, 3 and 5 in a W operand
 *   (2026-10-12). The register rows were assembled for registers 1 and 4.
 * Limit: registers 2 and 3 were not assembled one by one (their opcodes lie between
 *   those of 1 and 4); tests/bytes/lengths_nd500.c would show a wrong one. A mnemonic
 *   that is not here stops the compiler - add the row only after assembling it.
 */
typedef struct
{
    const char *name;
    uint8_t len[6]; /* BI, BY, H, W, F, D (F: 32-bit REAL, D: REAL8, BUGS.md B3) */
    const char *ops;
    /* generated rows: one character per operand, "x" where nd500-as refuses a register; or NULL */
    const char *noreg;
} form;

/* The fifth column, F (the 32-bit REAL, BUGS.md B3), was assembled with nd500-as for each
 * row that has it, two copies of the line so that an odd length shows (nd500-as rounds the
 * text up to an even length): f1 := d (1 + 5), f1 neg 1, f1 abs 2, f comp2 1 + 5 + 5,
 * f add2 2 + 5 + 5, w fconv d,r1 2 + 5 + 1, f wconv d,r1 2 + 5 + 1. A constant in an F
 * operand has the lengths of a W constant (assembled 2026-10-19: $5 1, $100 2, $128 3,
 * $-129 3, $32767 3, $0x40600000 5). */
/* "TY mnemonic operands": by, h, w, bi */
// clang-format off
static const form typed_forms[] = {
    { "stz",   { 2, 1, 1, 1, 1, 1 }, "D", NULL},
    { "set1",  { 2, 2, 2, 1 }, "D", NULL},
    { "move",  { 2, 1, 2, 1, 1, 1 }, "TD", NULL},
    { "comp2", { 2, 1, 2, 1, 1, 1 }, "TT", NULL},
    { "test",  { 1, 1, 1, 1 }, "T", NULL},
    { "incr",  { 0, 2, 1, 1, 1, 2 }, "D", NULL},
    { "decr",  { 0, 2, 2, 1, 2, 2 }, "D", NULL},
    { "add2",  { 0, 2, 2, 1, 2, 2 }, "DT", NULL},
    { "sub2",  { 0, 2, 2, 1, 2, 2 }, "DT", NULL},
    { "mul2",  { 0, 2, 2, 2, 2, 2 }, "DT", NULL},
    { "div2",  { 0, 2, 2, 2, 2, 2 }, "DT", NULL},
    { "add3",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "sub3",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "mul3",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "div3",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "swap",  { 2, 2, 2, 1, 2 }, "DD", NULL},
    { "sha",   { 0, 2, 2, 2 }, "DB", NULL},
    { "shl",   { 0, 2, 2, 2 }, "DB", NULL},
    { "wconv", { 2, 2, 2, 0, 2, 2 }, "TD", NULL},
    { "fconv", { 0, 2, 2, 2, 0 }, "TD", NULL},   /* BY, H, W FCONV int,Fn: assembled 2026-10-19 (BUGS.md B3) */
    { "dconv", { 0, 2, 2, 2, 2, 0 }, "TD", NULL},  /* BY, H, W DCONV int,Dn and F DCONV Fn,Dn: assembled 2026-10-19 (BUGS.md B3, REAL8) */
    { "fconr", { 0, 0, 0, 0, 0, 2 }, "TD", NULL},  /* D FCONR Dn,Fn: assembled 2026-10-19 */
    { "byconv", { 0, 0, 0, 0, 2, 2 }, "TD", NULL},  /* F BYCONV Fn,BYn, D BYCONV Dn,BYn: assembled 2026-10-19 */
    { "biconv", { 0, 0, 0, 2 }, "TD", NULL},     /* W BICONV word,bit(Wn): FD 53 (ND5 9301);
                                               assembled for W only, 2026-10-13 */
    { "hconv", { 2, 2, 0, 2, 2, 2 }, "TD", NULL},
    { "bmove", { 0, 2, 2, 2 }, "TDW", NULL},
    { "smove", { 2, 2, 2, 2 }, "TT", NULL},
    { "scopa", { 2, 2, 2, 2 }, "TTT", NULL},     /* BY SCOPA d1,d2,fill: the listing of the
                                               tutorial program T0809 has the instruction
                                               and its first operand as three bytes, like
                                               SMOVE; assembled 2026-10-14 (BUGS.md T8) */
    { "rladdr", { 0, 2, 0, 1 }, "D", NULL},      /* BY RLADDR place: FC 5A (assembled for BY,
                                               2026-10-12; tests/oracle/be RC01). W RLADDR
                                               place: one byte (the real listing of
                                               tests/oracle/be RM07F line 20 has the
                                               instruction and the first byte of its
                                               operand as two bytes; assembled 2026-10-13) */
};
// clang-format on

/* "TYn mnemonic operands": by1..by4, h1..h4, w1..w4, bi1..bi4 */
// clang-format off
static const form register_forms[] = {
    { ":=",    { 2, 1, 1, 1, 1, 1 }, "T", NULL},
    { "=:",    { 2, 1, 2, 1, 1, 1 }, "D", NULL},
    { "+",     { 0, 2, 2, 1, 1, 1 }, "T", NULL},
    { "-",     { 0, 2, 2, 1, 1, 1 }, "T", NULL},
    { "*",     { 0, 2, 2, 1, 1, 1 }, "T", NULL},
    { "/",     { 0, 2, 2, 1, 1, 1 }, "T", NULL},
    { "and",   { 2, 2, 2, 1 }, "T", NULL},
    { "or",    { 2, 2, 2, 1 }, "T", NULL},
    { "xor",   { 2, 2, 2, 1 }, "T", NULL},
    { "comp",  { 2, 1, 2, 1, 1, 1 }, "T", NULL},
    { "neg",   { 0, 2, 2, 1, 1, 1 }, "", NULL},
    { "abs",   { 0, 2, 2, 2, 2, 2 }, "", NULL},
    { "inv",   { 2, 2, 2, 1 }, "", NULL},
    { "clr",   { 1, 1, 1, 1 }, "", NULL},
    { "laddr", { 2, 2, 2, 2 }, "D", NULL},
    { "udiv",  { 0, 0, 0, 2 }, "WWD", NULL},
    { "umul",  { 0, 0, 0, 2 }, "WWD", NULL},
    { "div4",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "mul4",  { 0, 2, 2, 2 }, "TTD", NULL},
    { "ixi",   { 0, 2, 2, 2 }, "TT", NULL},
    { "axi",   { 0, 0, 0, 0, 2, 2 }, "TW", NULL},     /* Fn AXI Fm,exponent: measured on the real listing of tests/oracle/real RX01 (opcode 2 bytes), 2026-10-19 */
    { "sfill", { 2, 2, 2, 2 }, "T", NULL},
    { "getbi", { 0, 2, 2, 2 }, "TB", NULL},
    { "putbi", { 0, 2, 2, 2 }, "DB", NULL},
    { "getbf", { 0, 2, 2, 2 }, "TBB", NULL},
    { "putbf", { 0, 2, 2, 2 }, "DBB", NULL},
};
// clang-format on

/* The rows for the words of the inline assembler that the tables above do not have (or have
 * not for a type), made by tools/oracle/gen-lengths.py from nd500-as. */
#include "jumps_forms.inc"

/* The loops: the opcode has the same length in the short and in the long form
 * (W LOOPI is BF / E1, W LOOPD is FD 25 / FD 2A, H LOOPI is FC DF / FD 1F ...).
 * F and D, and LOOP with its three operands (count, step, limit), read from nd500-as
 * (2026-11-29): F LOOPI FD 1C, D LOOPI FD 1D, F LOOPD FD 26, D LOOPD FD 27, LOOP BY FD 2D,
 * H FD 2E, W FD 2F, F FD 30, D FD 31; the real objects of probes ASP01 to ASP05
 * (tests/oracle/pre) are matched by tests/bytes. */
static const form loop_forms[] = {
    {"loopi", {0, 2, 2, 1, 2, 2}, "DT", NULL},
    {"loopd", {0, 2, 2, 2, 2, 2}, "DT", NULL},
    {"loop", {0, 2, 2, 2, 2, 2}, "DTT", NULL},
};

/* "X := operand" and "X =: operand" for the registers that have no number */
static const struct
{
    const char *reg, *op;
    int len;
    char cls;
} plain_forms[] = {
    {"r", ":=", 1, 'W'}, {"r", "=:", 2, 'D'}, {"tos", ":=", 2, 'W'}, {"tos", "=:", 2, 'D'},
    {"l", ":=", 2, 'W'}, {"l", "=:", 2, 'D'}, {"b", ":=", 2, 'W'},
    /* "B =: k" in an inline assembly line: two bytes of opcode, the real listing of probe
     * tests/oracle/pre ASP15 line 10 (LDI,2) */
    {"b", "=:", 2, 'D'},
    /* "HL =: a" ... "OTE2 =: g": two bytes of opcode each, the real listing of probe
     * tests/oracle/pre ASP16 lines 7 to 13 (LDI,2) */
    {"hl", "=:", 2, 'D'}, {"ll", "=:", 2, 'D'}, {"st1", "=:", 2, 'D'}, {"tha", "=:", 2, 'D'},
    {"cad", "=:", 2, 'D'}, {"ote1", "=:", 2, 'D'}, {"ote2", "=:", 2, 'D'},
    /* "HL := a" ... "OTE2 := g": two bytes of opcode each, as R := one, TOS L B := two
     * (the rows above): the real listing of probe tests/oracle/pre ASP17 lines 9 to 29 */
    {"hl", ":=", 2, 'W'}, {"ll", ":=", 2, 'W'}, {"st1", ":=", 2, 'W'}, {"tha", ":=", 2, 'W'},
    {"cad", ":=", 2, 'W'}, {"ote1", ":=", 2, 'W'}, {"ote2", ":=", 2, 'W'},
    /* "CED =: n" ... "TEMM2 =: n", the registers that only take =:: two bytes of opcode
     * each, the real listing of probe tests/oracle/pre ASP26 lines 7 to 17 (LDI,2) */
    {"ced", "=:", 2, 'D'}, {"ces", "=:", 2, 'D'}, {"cas", "=:", 2, 'D'}, {"ps", "=:", 2, 'D'},
    {"p", "=:", 2, 'D'}, {"mte1", "=:", 2, 'D'}, {"mte2", "=:", 2, 'D'}, {"cte1", "=:", 2, 'D'},
    {"cte2", "=:", 2, 'D'}, {"temm1", "=:", 2, 'D'}, {"temm2", "=:", 2, 'D'},
};

/* The conditions of "if C go": each is a one-byte opcode in both forms (C4..CF, D0..DB;
 * assembled 2026-10-12). */
static const char *const conditions[] = {
    "=", "><", ">", "<", ">=", "<=", ">>", "<<", ">>=", "<<=", "k", "-k",
    /* the other names of the real table (its records give z the code of =, -z of ><, s of <, -s
     * of >=, c of >>=, -c of <<): one byte opcodes too, assembled 2026-10-21 */
    "z", "-z", "s", "-s", "c", "-c"};

static int data_type(span w, int *reg)
{
    static const char *const names[] = {"bi", "by", "h", "w", "f", "d"};
    int t;
    for (t = 0; t < 6; t++)
    {
        size_t n = strlen(names[t]);
        if (w.n == n && memcmp(w.p, names[t], n) == 0)
        {
            *reg = 0;
            return t;
        }
        if (w.n == n + 1 && memcmp(w.p, names[t], n) == 0 && w.p[n] >= '1' && w.p[n] <= '4')
        {
            *reg = w.p[n] - '0';
            return t;
        }
    }
    return -1;
}

static const form *find_form(const form *table, size_t count, span name)
{
    size_t i;
    for (i = 0; i < count; i++)
    {
        if (is(name, table[i].name))
        {
            return &table[i];
        }
    }
    return NULL;
}

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* The operands of `rest`, each of the class its letter in `ops` says ('T' is the type
 * `t` of the instruction). When `ops` runs out, `more` is the class of every further
 * operand (0: there may be none). Returns the bytes, or -1. */
static int operands_length(span rest, const char *ops, int t, char more)
{
    /* F: a constant is allowed since the REAL literals (BUGS.md B3, third slice): a whole
     * number as for W, the float word as $0xHHHHHHHH */
    static const char type_class[] = {'B', 'B', 'H', 'W', 'W', 'W'}; /* D: the lengths of a W constant too (assembled 2026-10-19: d move $5 1, $100 2, $128 3, $32768 5) */
    span op;
    int total = 0;
    int n;

    while (next_operand(&rest, &op))
    {
        char cls = *ops ? *ops++ : more;
        if (!cls)
        {
            return -1;
        }
        if (cls == 'T')
        {
            cls = type_class[t];
        }
        n = operand_length(op, cls);
        if (n < 0)
        {
            return -1;
        }
        total += n;
    }
    return *ops ? -1 : total;
}

/* ---- the lines of the text ----------------------------------------------------------- */

enum
{
    K_COPY,
    K_LABEL,
    K_CODE,
    K_JUMP
};

typedef struct
{
    const char *line; /* the line as it stands, without its line end */
    size_t line_len;
    int kind;
    int64_t size;     /* bytes; for a jump the LONG form */
    span label;       /* K_LABEL: its name; K_JUMP: the label it goes to */
    size_t label_end; /* K_JUMP: where the label ends in the line */
    char suffix;      /* K_JUMP: the size that stands in the text: b, h, w or 0 */
    int is_go;        /* K_JUMP: a plain GO (the only jump with a four-byte form) */
    int is_short;     /* K_JUMP: what decide() chose */
    int raw;          /* K_JUMP: written as bytes, see raw_jump() */
    int64_t dist;     /* K_JUMP: the distance, from the first byte of the jump */
    int64_t at;       /* offset in the text part */
    size_t target;    /* K_JUMP: index of the K_LABEL item it goes to (set by place()) */
} item;

/* The label of a jump: the last operand, with ":b", ":h" or ":w" behind it or not. */
static int jump_label(item *it, span target)
{
    it->suffix = 0;
    if (target.n > 2 && target.p[target.n - 2] == ':')
    {
        it->suffix = target.p[target.n - 1];
        if (it->suffix != 'b' && it->suffix != 'h' && it->suffix != 'w')
        {
            return -1;
        }
        target.n -= 2;
    }
    if (!target.n || !name_start(target.p[0]))
    {
        return -1;
    }
    it->label = target;
    it->label_end = (size_t)(target.p + target.n - it->line);
    return 0;
}

/* "if COND go L" or "if k ret": rest is the text behind "if". Same result as
 * instruction_length. */
static int if_length(item *it, span rest)
{
    span cond = word(&rest);
    span what = word(&rest);
    size_t i;

    for (i = 0; i < COUNT(conditions); i++)
    {
        if (is(cond, conditions[i]))
        {
            break;
        }
    }
    if (i == COUNT(conditions))
    {
        return -1;
    }
    if (is(what, "ret"))
    {
        if (!is(cond, "k") || rest.n)
        {
            return -1;
        }
        it->size = 1;
        return 0;
    }
    if (!is(what, "go"))
    {
        return -1;
    }
    it->kind = K_JUMP;
    it->size = 3;
    return jump_label(it, rest);
}

static int no_operand_length(item *it, span w0);

/* The lines with a mnemonic of their own: call, init, entm, callg, jumpg, ents, entd, ret,
 * retk, clrk, setk. w0 is the mnemonic, rest the text behind it. Same result as
 * instruction_length. */
static int special_length(item *it, span w0, span rest)
{
    span op;
    int n;

    if (is(w0, "call") || is(w0, "init") || is(w0, "entm"))
    {
        /* the first operand is an address of four bytes, not an operand of the usual
         * kind: "call 0xf8000000,$0" is C3 F8 00 00 00 00 */
        if (!next_operand(&rest, &op))
        {
            return -1;
        }
        n = is(w0, "call") ? operands_length(rest, "B", 0, 'D') : operands_length(rest, "XX", 0, 0);
        if (n < 0)
        {
            return -1;
        }
        it->size = 1 + 4 + n;
        return 0;
    }
    if (is(w0, "callg"))
    {
        n = operands_length(rest, "DB", 0, 'D');
        if (n < 0)
        {
            return -1;
        }
        it->size = 1 + n;
        return 0;
    }
    if (is(w0, "jumpg"))
    {
        n = operands_length(rest, "D", 0, 0);
        if (n < 0)
        {
            return -1;
        }
        it->size = 1 + n;
        return 0;
    }
    if (is(w0, "ents"))
    {
        n = operands_length(rest, "W", 0, 0);
        if (n < 0)
        {
            return -1;
        }
        it->size = 1 + n;
        return 0;
    }
    if (rest.n)
    {
        return -1;
    }
    if (is(w0, "entd") || is(w0, "ret") || is(w0, "retk"))
    {
        it->size = 1;
        return 0;
    }
    if (is(w0, "clrk") || is(w0, "setk"))
    {
        it->size = 2;
        return 0;
    }
    return no_operand_length(it, w0);
}

/* The instructions of one word that take no operand, besides the ones above: assembled with
 * nd500-as and the length read from the object (2026-10-21, four copies minus two copies).
 * One byte: noop, retd, rett, bp. Two bytes (the opcode starts with FE): retb, retbk, solo,
 * tutti, pcc, dcc, dmon, pmon, dmof, pmof, cpgu, cwip, pctsb, dctsb. */
static int no_operand_length(item *it, span w0)
{
    static const char *const one[] = {"noop", "retd", "rett", "bp"};
    static const char *const two[] = {"retb", "retbk", "solo", "tutti", "pcc",  "dcc",   "dmon",
                                      "pmon", "dmof",  "pmof", "cpgu",  "cwip", "pctsb", "dctsb"};
    size_t i;
    for (i = 0; i < COUNT(one); i++)
    {
        if (is(w0, one[i]))
        {
            it->size = 1;
            return 0;
        }
    }
    for (i = 0; i < COUNT(two); i++)
    {
        if (is(w0, two[i]))
        {
            it->size = 2;
            return 0;
        }
    }
    return -1;
}

/* 1 when an operand is a register "rN" in a place where nd500-as refuses one (the "x" of the
 * noreg string of the generated row; assembled 2026-10-21, for example "w bmove n,r2,n",
 * "w rladdr r2", "w1 laddr r2", "by smvtr n,m,r2"). */
static int place_has_register(span rest, const char *noreg)
{
    span op;
    while (noreg && *noreg && next_operand(&rest, &op))
    {
        if (*noreg == 'x' && op.n == 2 && op.p[0] == 'r' && op.p[1] >= '1' && op.p[1] <= '4')
        {
            return 1;
        }
        noreg++;
    }
    return 0;
}

/* "TY mnemonic operands" and "TYn mnemonic operands" (data type t, reg set for a register
 * form) and the loop forms; rest is the text behind the first word. Same result as
 * instruction_length. */
static int typed_length(item *it, span rest, int t, int reg)
{
    span w1;
    span op;
    const form *f = NULL;
    const form *g;
    int n;

    w1 = word(&rest);
    if (!reg)
    {
        f = find_form(loop_forms, COUNT(loop_forms), w1);
    }
    if (f != NULL)
    {
        /* the label is the last operand; the ones before it are sized as usual */
        span list = rest;
        span last;
        size_t cut = 0;
        if (!f->len[t])
        {
            return -1;
        }
        last.p = NULL;
        last.n = 0;
        while (next_operand(&list, &op))
        {
            last = op;
            cut = (size_t)(op.p - rest.p);
        }
        if (!last.p)
        {
            return -1;
        }
        rest.n = cut;
        rest = trim(rest.p, rest.n);
        if (rest.n && rest.p[rest.n - 1] == ',')
        {
            rest.n--;
        }
        n = operands_length(rest, f->ops, t, 0);
        if (n < 0)
        {
            return -1;
        }
        it->kind = K_JUMP;
        it->size = f->len[t] + n + 2;
        return jump_label(it, last);
    }
    f = reg ? find_form(register_forms, COUNT(register_forms), w1)
            : find_form(typed_forms, COUNT(typed_forms), w1);
    g = reg ? find_form(generated_register_forms, COUNT(generated_register_forms), w1)
            : find_form(generated_typed_forms, COUNT(generated_typed_forms), w1);
    if (!f || !f->len[t])
    {
        f = g;
    }
    if (!f || !f->len[t])
    {
        return -1;
    }
    if (g && place_has_register(rest, g->noreg))
    {
        return -1; /* nd500-as refuses a register in this place */
    }
    n = operands_length(rest, f->ops, t, 0);
    if (n < 0)
    {
        return -1;
    }
    it->size = f->len[t] + n;
    return 0;
}

/*
 * THE LENGTH OF ONE INSTRUCTION LINE
 *
 * Rule: opcode bytes plus the bytes of every operand. The shapes, as the emitter writes
 *   them:
 *     go L                    1 + distance              (long form: 3)
 *     if C go L               1 + distance              (long form: 3)
 *     if k ret                1
 *     TY loopi a,b,L          opcode + operands + distance
 *     TY mnemonic operands    typed_forms
 *     TYn mnemonic operands   register_forms
 *     r := x, tos := x, l =: x ...   plain_forms
 *     call NAME,$n,operands   1 + 4 (the address) + the count as a byte + operands
 *     callg place,$n,operands 1 + place + count + operands
 *     jumpg place             1 + place
 *     init NAME,$n:w,$m:h     1 + 4 + the two constants in the size the text gives
 *     entm NAME,$n:w,$m:h     the same
 *     ents $n:w               1 + the constant
 *     entd, ret, retk         1
 *     clrk, setk              2 (FE 03, FE 02)
 * Evidence: assembled with nd500-as, lengths read from the object (2026-10-12);
 *   docs/be-nd500/code-patterns.md section 10 has many of the same lines with their
 *   bytes.
 * Limit: see the head of the file. Returns 0 and fills `it`, or -1 for a line that is
 *   not one of these shapes.
 */
static int instruction_length(item *it, span s)
{
    span rest = s;
    span w0;
    span w1;
    int t;
    int reg;
    int n;
    size_t i;

    w0 = word(&rest);
    it->kind = K_CODE;

    if (is(w0, "go"))
    {
        it->kind = K_JUMP;
        it->is_go = 1;
        it->size = 3;
        return jump_label(it, rest);
    }
    if (is(w0, "if"))
    {
        return if_length(it, rest);
    }
    t = data_type(w0, &reg);
    if (t >= 0)
    {
        return typed_length(it, rest, t, reg);
    }
    for (i = 0; i < COUNT(plain_forms); i++)
    {
        span r2 = rest;
        if (!is(w0, plain_forms[i].reg))
        {
            continue;
        }
        w1 = word(&r2);
        if (!is(w1, plain_forms[i].op))
        {
            continue;
        }
        /* every "=:" row of plain_forms is a special register: its constants may be long */
        n = operand_length(r2, plain_forms[i].cls == 'D' && strcmp(plain_forms[i].op, "=:") == 0
                                   ? 'S'
                                   : plain_forms[i].cls);
        if (n < 0)
        {
            return -1;
        }
        it->size = plain_forms[i].len + n;
        return 0;
    }
    return special_length(it, w0, rest);
}

typedef struct
{
    item *v;
    size_t n, cap;
} items;

/* Room for one more item at the end of the list; NULL (and a message) when memory is out. */
static item *items_append(items *out, report *r)
{
    if (out->n == out->cap)
    {
        item *grown;
        out->cap = out->cap ? out->cap * 2 : 256;
        grown = realloc(out->v, out->cap * sizeof *grown);
        if (!grown)
        {
            fail(r, NULL, 0, "out of memory");
            return NULL;
        }
        out->v = grown;
    }
    return &out->v[out->n++];
}

/* A line that starts with '.': .text and .data switch the part, the .byte / .long lines of
 * a written-out jump get their length, .globl, .stabd (the line entry of planc -g,
 * emit.c debug_line) and .stabs (the names of planc -g, emit.c dbg_routine_names; each a
 * symbol of the object, no byte of the text) have none, any other
 * directive in the text part is refused.
 * Returns -1 after a message, else 0. */
static int scan_directive(item *it, span s, int *in_text, report *r)
{
    span rest = s;
    span d = word(&rest);

    if (is(d, ".text"))
    {
        *in_text = 1;
    }
    else if (is(d, ".data"))
    {
        *in_text = 0;
    }
    else if (*in_text && (is(d, ".byte") || is(d, ".long")))
    {
        /* the bytes of a jump that raw_jump() wrote: one byte per value, four per
         * .long */
        span op;
        int64_t count = 0;
        while (next_operand(&rest, &op))
        {
            count++;
        }
        it->kind = K_CODE;
        it->size = count * (is(d, ".long") ? 4 : 1);
    }
    else if (*in_text && !is(d, ".globl") && !is(d, ".stabd") &&
             !is(d, ".stabs"))
    {
        fail(r, it->line, it->line_len,
             "nd500 back end, jump sizes: a directive in the text part "
             "that has no known length");
        return -1;
    }
    return 0;
}

/* Cuts the text into lines and sizes those of the text part. A line of the data part,
 * a comment and a directive are only copied. */
static int scan(const char *text, size_t len, items *out, report *r)
{
    size_t at = 0;
    int in_text = 0;

    out->v = NULL;
    out->n = out->cap = 0;
    while (at < len)
    {
        const char *line = text + at;
        size_t n = 0;
        span s;
        item *it;

        while (at + n < len && line[n] != '\n')
        {
            n++;
        }
        at += n + (at + n < len ? 1 : 0);
        it = items_append(out, r);
        if (!it)
        {
            return -1;
        }
        memset(it, 0, sizeof *it);
        it->line = line;
        it->line_len = n;
        it->kind = K_COPY;
        s = trim(line, n);
        if (!s.n || s.p[0] == '#')
        {
            continue;
        }
        if (s.p[0] == '.')
        {
            if (scan_directive(it, s, &in_text, r) != 0)
            {
                return -1;
            }
            continue;
        }
        if (!in_text)
        {
            continue;
        }
        if (s.p[s.n - 1] == ':')
        {
            size_t i;
            for (i = 0; i + 1 < s.n; i++)
            {
                if (!name_char(s.p[i]))
                {
                    break;
                }
            }
            if (i + 1 == s.n && s.n > 1)
            {
                it->kind = K_LABEL;
                it->label.p = s.p;
                it->label.n = s.n - 1;
                continue;
            }
        }
        if (instruction_length(it, s) != 0)
        {
            fail(r, line, n,
                 "nd500 back end, jump sizes: the length of this line is not known "
                 "(src/planc/be-nd500/jumps.c has the forms that were assembled)");
            return -1;
        }
    }
    return 0;
}

static int same(span a, span b)
{
    return a.n == b.n && memcmp(a.p, b.p, a.n) == 0;
}

/*
 * THE TWO WINDOWS
 *
 * Rule: see the head of the file. `mid` is the first line of the ahead window, `end` the
 *   position behind the last line made so far, `pmid` the position of `mid`.
 * Why: this is the loop of 0801C624-0801C688 (add a piece, then move pieces while the
 *   ahead window is longer than 127 bytes) and the body of 0801CED3 (decide the jump at
 *   the middle), in the same order, so that the result is the same where one jump being
 *   short or long pushes another one over the limit.
 * Evidence: probes JMP01 to JMP05 and the 491 jumps of the older listings (head of file).
 * Limit: do not turn this into "short when the distance fits". That gives other bytes
 *   for every forward jump of 127 and every backward jump of -128, and for a jump whose
 *   distance only fits because a jump inside it turned out short.
 */
typedef struct
{
    item *v;
    size_t n;
    size_t mid;   /* the first line of the ahead window (0800B6C8) */
    int64_t end;  /* the position behind the last line made (0800B6D8) */
    int64_t pmid; /* the position of `mid` (0800B6D4) */
} windows;

/* Moves the line at the middle into the behind window (0801CED3). `last` is the number
 * of the first line that is NOT searched ahead: the line made last while lines are
 * still being made (0801CF7F stops AT the last piece), the end of the text when the
 * windows are emptied. */
static void move_one(windows *w, size_t last)
{
    item *v = w->v;
    item *x = &v[w->mid];
    size_t y;
    int found = 0;

    if (x->kind != K_COPY)
    {
        x->at = w->pmid;
        if (x->kind == K_JUMP)
        {
            /* a. ahead of the jump */
            for (y = w->mid + 1; y < last && !found; y++)
            {
                found = v[y].kind == K_LABEL && same(v[y].label, x->label);
            }
            /* b. behind it, as far as the behind window reaches: pieces are written
             *    out of it while it is longer than 127 bytes (0801CED9-0801CEF1) */
            for (y = w->mid; y-- > 0 && !found;)
            {
                if (v[y].kind == K_COPY)
                {
                    continue;
                }
                if (w->pmid - v[y].at > WINDOW)
                {
                    break;
                }
                found = v[y].kind == K_LABEL && same(v[y].label, x->label);
            }
            if (found)
            {
                x->is_short = 1;
                x->size -= 1;
                w->end -= 1; /* 0801CF97, 0801D011: W DECR 0800B6D8 */
            }
        }
        w->pmid += x->size;
    }
    w->mid++;
}

static void decide(items *list)
{
    windows w;
    size_t i;

    w.v = list->v;
    w.n = list->n;
    w.mid = 0;
    w.end = w.pmid = 0;
    for (i = 0; i < w.n; i++)
    {
        if (w.v[i].kind == K_COPY)
        {
            continue;
        }
        w.end += w.v[i].size;
        while (w.mid <= i && w.end - w.pmid > WINDOW)
        {
            move_one(&w, i);
        }
    }
    while (w.mid < w.n) /* 0801C968: the end, everything goes through */
    {
        move_one(&w, w.n);
    }
}

/*
 * A JUMP BACK OVER MORE THAN 32768 BYTES, WRITTEN AS ITS BYTES
 *
 * Rule: the instruction is written as .byte lines (and a .long for the address of a
 *   data symbol), with the distance modulo 65536 in the last two bytes - the bytes
 *   PLANC-500 G writes (docs/real-compiler-faults.md 2.22). The distance counts from the
 *   first byte of the instruction.
 *     go L              C1, distance
 *     TY loopi a,k,L    opcode, a, k, distance;  TY loopd the same
 *   opcode of loopi / loopd: BY FD 1E / FD 28, H FD 1F / FD 29, W E1 / FD 2A
 *   a  (the loop variable)
 *       NAME, NAME+n   C4, then the 4-byte address (a .long, so that the address keeps
 *                      its relocation)
 *       b.n            n a multiple of 4, 0..252:  40 + n/4;  other n up to 255: C1, n;
 *                      256..65535: C2 and two bytes
 *   k  $k, -32..31     one byte, k modulo 64
 * Evidence: "go L1:h" and ".byte 0xc1,hi,lo" give the same object at a distance that
 *   nd500-as can write (cmp, 2026-10-19); the loop opcodes and operand bytes were read
 *   from objects assembled by nd500-as with every combination above; the real objects of
 *   the probes MJ03 (W LOOPI, data symbol), MJ05 and MJ06 (GO) are matched byte for byte
 *   by tests/bytes (docs/measurements/nd500-d9b-d13b-2026-10-19.md).
 * Limit: "if C go" back and a loop variable or constant of another form return -1; the
 *   caller stops the compile by name. The result has to be the same size as the jump.
 */
/* The first operand of a loop jump when it is "b.n": the operand bytes into `first`.
 * Returns -1 when n is out of range. */
static int raw_jump_base(span a, char *first, size_t cap)
{
    int64_t v;
    span nn = trim(a.p + 2, a.n - 2);

    /* an empty n ("b.") is refused here: number() then reads nothing and sets no value */
    if (nn.n == 0 || number(nn, &v) != nn.n || v < 0 || v > 65535)
    {
        return -1;
    }
    if (v <= 252 && v % 4 == 0)
    {
        snprintf(first, cap, "0x%02x", (unsigned)(0x40 + (v / 4)));
    }
    else if (v <= 255)
    {
        snprintf(first, cap, "0xc1,0x%02x", (unsigned)v);
    }
    else
    {
        snprintf(first, cap, "0xc2,0x%02x,0x%02x", (unsigned)(v >> 8), (unsigned)(v & 0xFF));
    }
    return 0;
}

/* The first operand of a loop jump when it is NAME, NAME+n or NAME-n: checks the form and
 * copies the text into `name` (room for 96). Returns -1 when the form is not one of them. */
static int raw_jump_name(span a, char *name, size_t cap)
{
    int64_t v;
    size_t q;

    if (!(a.n && name_start(a.p[0]) && a.n < cap &&
          !(a.n == 2 && a.p[0] == 'r' && a.p[1] >= '1' && a.p[1] <= '4')))
    {
        return -1;
    }
    for (q = 1; q < a.n && name_char(a.p[q]); q++)
        ;
    if (q < a.n)
    {
        span nn;
        if (a.p[q] != '+' && a.p[q] != '-')
        {
            return -1;
        }
        nn = trim(a.p + q + 1, a.n - q - 1);
        if (!nn.n || number(nn, &v) != nn.n || v < 0)
        {
            return -1;
        }
    }
    memcpy(name, a.p, a.n);
    name[a.n] = 0;
    return 0;
}

static int raw_jump(const item *it, int64_t d, char *buf, size_t cap)
{
    static const char *const op_i[] = {"0xfd,0x1e", "0xfd,0x1f", "0xe1"};
    static const char *const op_d[] = {"0xfd,0x28", "0xfd,0x29", "0xfd,0x2a"};
    span rest = trim(it->line, it->label_end);
    span w0 = word(&rest);
    unsigned dist = (unsigned)((uint64_t)d & 0xFFFFu);
    span w1;
    span a;
    span k;
    span lab;
    span tail;
    const char *opc;
    char first[64];
    char tailb[32];
    char name[96];
    int64_t v;
    int t;
    int reg;
    int n;

    if (is(w0, "go"))
    {
        n = snprintf(buf, cap, "        .byte 0xc1,0x%02x,0x%02x", dist >> 8, dist & 0xFFu);
        return n > 0 && (size_t)n < cap ? 0 : -1;
    }
    t = data_type(w0, &reg);
    if (t < 1 || reg)
    {
        return -1;
    }
    w1 = word(&rest);
    if (is(w1, "loopi"))
    {
        opc = op_i[t - 1];
    }
    else if (is(w1, "loopd"))
    {
        opc = op_d[t - 1];
    }
    else
    {
        return -1;
    }
    if (!next_operand(&rest, &a) || !next_operand(&rest, &k) || !next_operand(&rest, &lab) ||
        next_operand(&rest, &tail))
    {
        return -1;
    }
    /* the constant: -32..31 in one byte */
    if (k.n < 2 || k.p[0] != '$' || number(trim(k.p + 1, k.n - 1), &v) != k.n - 1 || v < -32 ||
        v > 31)
    {
        return -1;
    }
    snprintf(tailb, sizeof tailb, "0x%02x,0x%02x,0x%02x", (unsigned)(v & 0x3F), dist >> 8,
             dist & 0xFFu);
    name[0] = 0;
    first[0] = 0;
    if (a.n > 2 && a.p[0] == 'b' && a.p[1] == '.')
    {
        if (raw_jump_base(a, first, sizeof first) != 0)
        {
            return -1;
        }
        n = snprintf(buf, cap, "        .byte %s,%s,%s", opc, first, tailb);
        return n > 0 && (size_t)n < cap ? 0 : -1;
    }
    /* NAME, NAME+n, NAME-n: an address with a relocation */
    if (raw_jump_name(a, name, sizeof name) == 0)
    {
        n = snprintf(buf, cap, "        .byte %s,0xc4\n        .long %s\n        .byte %s", opc,
                     name, tailb);
        return n > 0 && (size_t)n < cap ? 0 : -1;
    }
    return -1;
}

/* Gives every line of the text part its final offset and checks that every jump can be
 * written in the form chosen for it. */
static int place(items *list, report *r)
{
    item *v = list->v;
    size_t i;
    size_t y;
    int64_t at = 0;

    for (i = 0; i < list->n; i++)
    {
        v[i].at = at;
        if (v[i].kind == K_CODE || v[i].kind == K_JUMP)
        {
            at += v[i].size;
        }
    }
    for (i = 0; i < list->n; i++)
    {
        int64_t d;
        if (v[i].kind != K_JUMP)
        {
            continue;
        }
        for (y = 0; y < list->n; y++)
        {
            if (v[y].kind == K_LABEL && same(v[y].label, v[i].label))
            {
                break;
            }
        }
        if (y == list->n)
        {
            fail(r, v[i].line, v[i].line_len,
                 "nd500 back end, jump sizes: a jump to a label that is not in the text");
            return -1;
        }
        v[i].target = y;
        d = v[y].at - v[i].at;
        if (v[i].is_short && (d < -128 || d > 127))
        {
            /* cannot happen with the windows above */
            fail(r, v[i].line, v[i].line_len,
                 "nd500 back end, jump sizes: the distance %" PRId64
                 " does not fit the one-byte form",
                 d);
            return -1;
        }
        /*
         * A TWO-BYTE JUMP OVER MORE THAN 32767 BYTES KEEPS THE LOW 16 BITS
         *
         * Rule: a FORWARD long-form jump whose distance is above 32767 is written with
         *   the distance modulo 65536, no message. The program then jumps to a wrong
         *   place (a real-compiler fault, docs/real-compiler-faults.md 2.22).
         * Evidence: probes be/MJ01, MJ02, MJ04: the real object has "ADI,2 DATA (#DCLC)+
         *   146644B" (52644) for the IF over a body of that length, and the program run
         *   traps at 0x07FFCDCA; nd500-as writes the same low 16 bits for ":h".
         * A BACKWARD jump below -32768: nd500-as cannot write it (it writes opcode BF for
         *   a W LOOPI, where the real compiler writes E1, and ends with a fault of its
         *   own for "go L:h", measured 2026-10-18 with 32770 bytes back). The jump is
         *   written as its bytes instead, with the low 16 bits of the distance, see
         *   raw_jump(). A form that raw_jump() does not know stops the compiler by name.
         */
        if (d < -32768)
        {
            char probe[256];
            if (raw_jump(&v[i], d, probe, sizeof probe) != 0)
            {
                fail(r, v[i].line, v[i].line_len,
                     "not compiled yet: a jump back over more than 32768 bytes of this form "
                     "(the real compiler writes the distance modulo 65536; nd500-as cannot "
                     "write that form, and the bytes of this form are not known, BUGS.md C7)");
                return -1;
            }
            v[i].raw = 1;
            v[i].dist = d;
        }
    }
    return 0;
}

char *nd500_size_jumps(const char *text, size_t len, size_t *out_len, char *err, size_t errcap)
{
    report r;
    items list;
    char *out = NULL;
    size_t used = 0;
    size_t raws = 0;
    size_t i;
    unsigned jump_marks = 0;

    r.err = err;
    r.cap = errcap;
    r.failed = 0;
    if (scan(text, len, &list, &r) != 0 || (decide(&list), place(&list, &r)) != 0)
    {
        free(list.v);
        return NULL;
    }
    /* every line as it stood; a jump up to the end of its label, then the size */
    for (i = 0; i < list.n; i++)
    {
        raws += list.v[i].raw;
    }
    out = malloc(len + (40 * list.n) + (256 * raws) + 1);
    if (!out)
    {
        fail(&r, NULL, 0, "out of memory");
        free(list.v);
        return NULL;
    }
    for (i = 0; i < list.n; i++)
    {
        const item *it = &list.v[i];
        if (it->kind == K_JUMP && it->raw)
        {
            /* the bytes of a jump nd500-as cannot write (raw_jump) */
            char raw[256];
            size_t rn;
            raw_jump(it, it->dist, raw, sizeof raw);
            rn = strlen(raw);
            memcpy(out + used, raw, rn);
            used += rn;
        }
        else if (it->kind == K_JUMP)
        {
            memcpy(out + used, it->line, it->label_end);
            used += it->label_end;
            out[used++] = ':';
            out[used++] = it->is_short ? 'b' : 'h';
            if (!it->is_short)
            {
                /* THE JUMP MARK (BUGS.md N21). Rule: behind every jump with a two-byte
                 * distance, one local text label planc_jmpN_t (N from 0 through the file);
                 * the distance is the last two bytes in front of it. Why: PLANC-500 G
                 * writes the distance of a forward jump as 0001 and patches it with FMO and
                 * ADI when the label is defined; the object holds only the final distance.
                 * The label is no byte. Evidence: probes JMP01, JMP03, JMP05, GEN27, CS03,
                 * CS04 (docs/measurements/emit-nrf-2026-10-20.md). The name is a contract
                 * with src/ndtools/ndlink/aorder.c (aout_read_extras).
                 * The mark is planc_jmpN_lL_t: L numbers the label the jump goes to (the
                 * index of its label line), so that ndlink can tell two labels at one
                 * address from one label jumped to twice. G restores the mode once per
                 * label it defines (probes be/BE45, BE46, BE48, BE49 against BE50, and
                 * TESTUI; docs/measurements/cross-compiler-gaps-2026-12-17.md). */
                out[used++] = '\n';
                used += (size_t)sprintf(out + used, "planc_jmp%u_l%u_t:", jump_marks++,
                                        (unsigned)it->target);
            }
        }
        else
        {
            memcpy(out + used, it->line, it->line_len);
            used += it->line_len;
        }
        /* the last line may have had no line end */
        if ((size_t)(it->line - text) + it->line_len < len)
        {
            out[used++] = '\n';
        }
    }
    out[used] = 0;
    free(list.v);
    if (out_len)
    {
        *out_len = used;
    }
    return out;
}

/* nd500_text_labels (jumps.h): the label offsets and the text size are int64_t. */
int nd500_text_labels(const char *text, size_t len,
                      void (*label)(void *ctx, const char *name, size_t name_len, int64_t offset),
                      void *ctx, int64_t *text_size, char *err, size_t errcap)
{
    report r;
    items list;
    size_t i;
    int64_t at = 0;

    r.err = err;
    r.cap = errcap;
    r.failed = 0;
    if (scan(text, len, &list, &r) != 0)
    {
        free(list.v);
        return -1;
    }
    for (i = 0; i < list.n; i++)
    {
        item *it = &list.v[i];
        if (it->kind == K_LABEL && label)
        {
            label(ctx, it->label.p, it->label.n, (int64_t)at);
        }
        else if (it->kind == K_CODE)
        {
            at += it->size;
        }
        else if (it->kind == K_JUMP)
        {
            /* the size that stands in the text: one, two or - GO only, C2 - four bytes
             * of distance, where it->size is the form with two */
            if (it->suffix == 'b')
            {
                at += it->size - 1;
            }
            else if (it->suffix == 'h')
            {
                at += it->size;
            }
            else if (it->suffix == 'w' && it->is_go && it->size == 3)
            {
                at += 5;
            }
            else
            {
                fail(&r, it->line, it->line_len,
                     "nd500 back end, jump sizes: a jump without a size that is known");
                free(list.v);
                return -1;
            }
        }
    }
    free(list.v);
    if (text_size)
    {
        *text_size = (int64_t)at;
    }
    return 0;
}

/*
 * THE PLACES THAT ARE WRITTEN TO IN A TYPED WORD
 *
 * Rule: for "TY word operands" (TY a type letter, not a register), bit k of the result is
 *   set when operand k is a place that is written to (class 'D' of the word's form row),
 *   for the words whose long constants there were measured. A number outside -128 to 127
 *   in such a place is written by PLANC-500 G as a constant of three bytes to 16 bits and
 *   five beyond, whatever the type letter; nd500-as sizes an unmarked constant by the
 *   type, so the caller writes the size into the text (":h", ":w").
 * Evidence: probe tests/oracle/pre ASP57 ("W STZ -5000", "W MOVE n,-40000"), ASP59
 *   ("H STZ 500", "BY STZ 500", "F STZ 70000", "D MOVE n,500", "H MOVE h,-1000") and ASP65
 *   (each word below but MOVE and STZ, every letter it takes, 500 in each place that is
 *   written to: all 74 lines three bytes in the real listing), ASP69 (CLEBI SETBI with
 *   W H BY, BY TSET; 70000 and -40000 five bytes, -200 three, also in a conversion) and
 *   ASP70 (every conversion BYCONV HCONV WCONV FCONV DCONV BYCONR HCONR WCONR FCONR with
 *   each letter PLANC-500 G takes).
 * Limit: other words give 0: their long constants are not measured and the line keeps an
 *   unsized constant, which the jump pass stops on by name. The string words SMVTR SMVTU
 *   SCOTR SCOPT SSCAN SSPAN and BLADDR RLADDR are measured too (probe ASP71: three bytes,
 *   five beyond 16 bits, as above) but nd500-as refuses a constant in that place
 *   ("Operand 3 - invalid type", "Operand 1 - invalid type"), so they stay out of this
 *   list: a line of theirs with any number is written as bytes (emit.c
 *   raw_long_written_line; ASP71, ASP83, ASP84). PUTBI PUTBF PHYLADR CHAIN
 *   MUL4 DIV4 UMUL UDIV REM with a type letter are OPERATION NOT RECOGNIZED on PLANC-500 G
 *   (measured 2026-12-11, the same message in ours), so there is nothing to size.
 */
int nd500_written_places(const char *line)
{
    static const char *const measured[] = {"move", "stz",  "swap", "add2", "sub2", "mul2",
                                           "div2", "add3", "sub3", "mul3", "div3", "set1",
                                           "incr", "decr", "shl",  "sha",  "shr",  "laddr",
                                           /* probe ASP69 */
                                           "clebi", "setbi", "tset",
                                           /* probe ASP70 */
                                           "byconv", "hconv", "wconv", "fconv", "dconv",
                                           "byconr", "hconr", "wconr", "fconr"};
    span rest;
    span w0;
    span w1;
    const form *f;
    int t;
    int reg;
    int mask = 0;
    size_t i;

    rest = trim(line, strlen(line));
    w0 = word(&rest);
    t = data_type(w0, &reg);
    if (t < 0 || reg)
    {
        return 0;
    }
    w1 = word(&rest);
    for (i = 0; i < COUNT(measured) && !is(w1, measured[i]); i++)
        ;
    if (i == COUNT(measured))
    {
        return 0;
    }
    /* the hand-made rows of jumps.c win, as in typed_length */
    f = find_form(typed_forms, COUNT(typed_forms), w1);
    if (!f || !f->len[t])
    {
        f = find_form(generated_typed_forms, COUNT(generated_typed_forms), w1);
    }
    if (!f || !f->len[t])
    {
        return 0;
    }
    for (i = 0; f->ops[i] && i < 8; i++)
    {
        if (f->ops[i] == 'D')
        {
            mask |= 1 << i;
        }
    }
    return mask;
}
