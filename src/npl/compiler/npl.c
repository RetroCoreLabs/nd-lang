/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* npl.c - the NPL compiler. See npl.h.
 *
 * Every rule here was measured on the real compiler (tests/npl/probes/NAME.npl and the
 * golden NAME.mac / NAME.diag next to it) or read from its binary (docs/npl/compiler-internals.md).
 * Where a rule is not measured the code says so and the construct is not implemented: it
 * gives an error, it does not guess a text.
 *
 * Structure: the whole source is cut into tokens (with the line of each), then one pass of
 * statements writes the MAC text. Output lines are built as a fixed-column image, as the real
 * compiler's 64-word line record is (compiler-internals.md section 5e): mnemonic at column 0,
 * ",X" at 4, " I" or the shift type or the source register at 6, ",B" or the destination
 * register at 8..10, "(" at 13, the operand at 14.
 */
#include "npl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------------------------------------------------------------- growing text buffer */
/* the most names and generated labels a routine may leave to be killed at its RBUS (the real compiler printed 465 generated labels in one routine, U30) */
#define MAXKILL 4096

/* The smallest text buffer any caller of rfield, octal and labname passes (a field of a MAC line,
 * an 8-byte name buffer). The longest text they write is 6 octal digits, or a comma and 6 digits,
 * so 7 characters and the end mark always fit. */
#define FIELD_CAP 8
/* size of a name buffer: five characters, or a comma and four, and the end mark; the same 8 as
 * every char name[8] below */
#define NAME_CAP 8

/* Copy src into the cap-byte buffer dst. Always ends the text, never writes past cap; a longer
 * src is cut. Replaces strcpy and strncpy. */
static void str_set(char *dst, size_t cap, const char *src)
{
    size_t n = strlen(src);
    if (n > cap - 1)
    {
        n = cap - 1;
    }
    memcpy(dst, src, n);
    dst[n] = 0;
}

/* Append src to the text in the cap-byte buffer dst; cut to fit. Replaces strcat. */
static void str_cat(char *dst, size_t cap, const char *src)
{
    size_t l = strlen(dst);
    if (l < cap)
    {
        str_set(dst + l, cap - l, src);
    }
}

/* Set when a memory request fails. The code that asked goes on with what it has (it never writes past a block
 * it did not get), and npl_compile_ex then throws the whole result away and returns -1. The flag is a plain
 * static (the build is C99, which has no thread-local storage), so two compiles must not run at the same time in
 * one process; the command line and the language server run one at a time. */
static int s_oom;

/* realloc that remembers a failure in s_oom. On failure the old block is still valid and still the caller's. */
static void *grow_block(void *p, size_t bytes)
{
    void *q = realloc(p, bytes);
    if (!q)
    {
        s_oom = 1;
    }
    return q;
}

typedef struct
{
    char *p;
    size_t n, cap;
} Buf;

static void buf_add(Buf *b, const char *s, size_t n)
{
    if (b->n + n + 1 > b->cap)
    {
        size_t c = b->cap ? b->cap * 2 : 1024;
        while (c < b->n + n + 1)
        {
            c *= 2;
        }
        char *np = (char *)grow_block(b->p, c);
        if (!np)
        {
            return; /* out of memory: the old text stays and this piece is not added */
        }
        b->p = np;
        b->cap = c;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}
static void buf_str(Buf *b, const char *s)
{
    buf_add(b, s, strlen(s));
}

/* A new empty string that the caller owns (the text of a token is freed with free). Plain C99 has no strdup. */
static char *empty_string(void)
{
    char *p = (char *)malloc(1);
    if (p)
    {
        p[0] = 0;
    }
    return p;
}

/* ---------------------------------------------------------------- registers */
enum
{
    R_NONE = 0,
    R_A,
    R_X,
    R_T,
    R_B,
    R_L,
    R_D,
    R_P,
    R_AD,
    R_TAD,
    R_K,
    R_Z,
    R_Q,
    R_O,
    R_C,
    R_M
};
static const char *const REGNAME[] = {"",   "A",   "X", "T", "B", "L", "D", "P",
                                      "AD", "TAD", "K", "Z", "Q", "O", "C", "M"};

/* The operators of the lexer, longest first (the lexer takes the first that matches). Shared by the lexer and by
 * npl --grammar, so the editor colours exactly what the compiler reads as an operator. */
static const char *const OPS[] = {":=:", ">>=", "<<=", ":=", "=:", "-,", "/\\", "\\/", ">>",
                                  "<<",  ">=",  "<=",  "><", "+",  "-",  "*",   "/",   "=",
                                  ">",   "<",   "(",   ")",  ",",  ".",  ":",   NULL};

static int reg_is16(int r)
{
    return r >= R_A && r <= R_P;
}
static int reg_is1bit(int r)
{
    return r >= R_K && r <= R_M;
}

/* ---------------------------------------------------------------- tokens */
/* TK_FLOAT: the element 3D, a floating constant; text as the scanner writes it into the element buffer (a # is E) */
enum
{
    TK_LONG,
    TK_EOF,
    TK_EOL,
    TK_SEMI,
    TK_ID,
    TK_NUM,
    TK_OP,
    TK_QUOTE,
    TK_STR,
    TK_STAR,
    TK_CMD,
    TK_MACBLK,
    TK_ELEMERR,
    TK_FLOAT
};

typedef struct
{
    int type;
    int line; /* 1-based source line; the line the compiler counts the token to (a #A at a line end: the next one) */
    int src_line; /* 1-based line the text of the token starts on, for the editor (npl --tokens) */
    int extra; /* the lexer's extra_lines when the token was made: line less extra is the line in the file */
    int col,
        ecol; /* start and end column in the line (0-based, end exclusive); the text of a MAC line or command runs to the end of the line */
    long val; /* TK_NUM */
    char text
        [96]; /* TK_ID: upper case, as written; TK_OP: the operator; TK_QUOTE/STR/STAR/MACBLK: payload */
    char *big; /* TK_MACBLK: the lines, owned */
    int *
        ev; /* TK_MACBLK: what the compiler said about its lines, pairs (kind, source line): 1 TOO LONG INPUT LINE, 2 BUFFER FULL */
    int nev;  /* the number of ints in ev */
    int cost; /* TK_NUM: the bytes the number takes in the statement buffer (digits and one more) */
    int wide; /* TK_NUM: the number does not fit 16 bits; val holds the low 16 bits (the editor warning NPL026) */
    int closed; /* TK_QUOTE: the closing quote was found on the line */
    int lost; /* TK_CMD: read inside a declaration that had not ended (@ICR): it has no effect (Y623 Y628 Y631) */
    size_t
        next_off; /* TK_CMD: where the line after the command starts in the source, and the lexer's line counter and */
    int next_line; /* modes before the command, so the rest can be read again when the command line is lost */
    int next_extra; /* TK_CMD: the lexer's extra_lines before the command, read again with it */
    int lexdec, lexicr;
} Tok;

typedef struct
{
    Tok *t;
    int n, cap;
    int open_mac; /* the source ended inside an @MAC block */
    int open_cmd; /* the source ended inside a command under @ICR that was waiting for its ; (Y624) */
    int open_hash; /* the source ended inside a ### text that found no closing # (Y701) */
    int in_quote; /* set by the caller: the text is the inside of a quote, so it follows the quote element 3F and a
                        * '*' in it is the multiply, never a MAC line (LEXER_FILL_ELEMENT_BUFFER 0x5D89) */
    int pcol; /* column where the token that is being read starts (set by the lexer) */
    int extra_lines; /* lines the compiler counts that are not lines of the file: the leftover of each line of 128 or more
                      * characters (U21); a token's src_line is its line less these */
} Toks;

static Tok *tok_new(Toks *ts, int type, int line)
{
    if (ts->n == ts->cap)
    {
        int nc = ts->cap ? ts->cap * 2 : 256;
        Tok *g = (Tok *)grow_block(ts->t, (size_t)nc * sizeof(Tok));
        if (!g)
        {
            /* out of memory: the last token is used once more (lex_source_from has made room for 256 first, so
             * there is one); the compile is thrown away, see s_oom */
            return &ts->t[ts->n - 1];
        }
        ts->t = g;
        ts->cap = nc;
    }
    Tok *k = &ts->t[ts->n++];
    memset(k, 0, sizeof *k);
    k->type = type;
    k->line = line;
    k->src_line = line - ts->extra_lines;
    k->extra = ts->extra_lines;
    k->col = ts->pcol;
    k->ecol = -1;
    return k;
}

/* An inline MAC line loses its % comment and its trailing blanks (measured: a unit line ending in
 * "% ENTRY POINT..." is written without the comment). */
static void star_clean(char *t)
{
    char *pc = strchr(t, '%');
    size_t n;
    if (pc)
    {
        *pc = 0;
    }
    n = strlen(t);
    while (n && t[n - 1] == ' ')
    {
        t[--n] = 0;
    }
}

static int is_idch(int c)
{
    return isalnum(c) != 0;
}

static void lex_source(const char *src, size_t len, Toks *ts);
static void lex_source_from(const char *src, size_t len, Toks *ts, size_t start, int line0,
                            int dec0, int icr0);
static int word_of(const char *id);
static int is_decl_word(const char *id);

/* The bytes an element takes in the compiler's statement buffer (128 bytes for a statement up to its ; or its end of line).
 * Measured with probes that overflow it on purpose (Y428.., and the T, B, E, F, G series of 2026-10-14): a name or word takes
 * its first five characters and one more; a number every digit and one more (an octal & is the one more); an operator, a
 * bracket, a comma or a point one byte, and the two and three character operators (:= =: >>= /\ ...) one byte; a quote one
 * byte for each quote and its inner elements between; blanks and comments nothing. */
static int tok_cost(const Tok *t)
{
    switch (t->type)
    {
    case TK_ID:
    {
        size_t n = strlen(t->text);
        return (int)(n > 5 ? 5 : n) + 1;
    }
    case TK_NUM:
        return t->cost ? t->cost : 2;
    case TK_FLOAT:
        return (int)strlen(t->text) + 1; /* the code byte and the characters written (5E2D, 5E30) */
    case TK_OP:
        return 1;
    case TK_STR:
    {
        size_t n = strlen(t->text);
        return (int)(n >= 2 ? n - 2 : 0) + 1;
    }
    case TK_QUOTE:
    {
        if (t->cost)
        {
            return t
                ->cost; /* worked out in the lexer from the whole text: text[] keeps 95 characters only */
        }
        Toks sub = {0};
        int sum = 1 + (t->closed ? 1 : 0);
        lex_source(t->text, strlen(t->text), &sub);
        for (int i = 0; i < sub.n; i++)
        {
            sum += tok_cost(&sub.t[i]);
        }
        free(sub.t);
        return sum;
    }
    default:
        return 0;
    }
}

/* The lexer works on one source line at a time. dec = the @DEC number mode. */
/* A character of a statement that the real lexer has no element for: not A-Z, not 0-9, not a blank or a tab, and not one
 * of the characters of LEXER_CHAR_TABLE (0x5E8A) that has an entry ('!' and '$' have FFFF there). Lowercase letters are
 * illegal too: the lexer compares with 'A'..'Z' only (0x5D53..0x5D58). Measured: Y659..Y663, Y670. */
static int lex_illegal_char(unsigned char c)
{
    if (c >= 'A' && c <= 'Z')
    {
        return 0;
    }
    if (c >= '0' && c <= '9')
    {
        return 0;
    }
    if (c == ' ' || c == '\t')
    {
        return 0;
    }
    return strchr("\"#%&'()*+,-./:;<=>?@\\", c) == NULL || c == 0;
}

/* ERROR IN ELEMENT for an illegal character: the tokens of the statement it is in are dropped, the error token is written,
 * and the next source line (from i on) is lost unless it is a command line (as after a line that is too long, F05).
 * Measured: Y659..Y663, Y670; Y665 in a quote. */
static void lex_element_error(Toks *ts, const char *src, size_t len, size_t i, int line,
                              int *skip_next_line)
{
    size_t q = i;
    while (ts->n > 0)
    {
        int ty = ts->t[ts->n - 1].type;
        if (ty == TK_SEMI || ty == TK_EOL || ty == TK_STR || ty == TK_STAR || ty == TK_MACBLK ||
            ty == TK_LONG || ty == TK_ELEMERR)
        {
            break;
        }
        ts->n--;
    }
    tok_new(ts, TK_ELEMERR, line);
    while (q < len && (src[q] == ' ' || src[q] == '\t'))
    {
        q++;
    }
    if (!(q < len && src[q] == '@'))
    {
        *skip_next_line = 2; /* 2: the lost line is still read for a bad character */
    }
}

/* The rest of a number after its digits, as NAME_SCANNER_STATE_TABLE (0x5EA3, entry 7*state + class) reads it. Classes:
 * 0 A-Z, 1 0-9, 2 &, 3 ., 4 #, 5 -, 6 other. Actions: write the character (5E2D), write E for the # (5E30), end the
 * element 3D (5E3E, the character is read again), ERROR IN ELEMENT (5E83).
 *   state 2, the digits:   . -> 3 write   # -> 4 write E   & -> error   (a letter, - and other are handled by the caller)
 *   state 3, the fraction: 0-9 -> 3 write   # -> 4 write E   A-Z & . -> error   - other -> end
 *   state 4, after the #:  0-9 - -> 5 write   any other -> error
 *   state 5, the exponent: 0-9 -> 5 write   - other -> end   A-Z & . # -> error
 * ln[*p] is the character after the digits. Returns 0 when it is no part of the number (the number ends there), 1 for a
 * floating constant (text in out, *p past it), -1 for ERROR IN ELEMENT. Measured: Y666 Y676..Y699. */
static int lex_number_tail(const char *ln, size_t *p, char *out, size_t cap)
{
    size_t q = *p, w = strlen(out);
    int state = 2;
    for (;;)
    {
        unsigned char ch = (unsigned char)ln[q];
        int cls = ch >= 'A' && ch <= 'Z'   ? 0
                  : ch >= '0' && ch <= '9' ? 1
                  : ch == '&'              ? 2
                  : ch == '.'              ? 3
                  : ch == '#'              ? 4
                  : ch == '-'              ? 5
                                           : 6;
        int put = 0;
        switch (state)
        {
        case 2:
            if (cls == 2)
            {
                return -1;
            }
            if (cls == 3)
            {
                put = '.';
                state = 3;
            }
            else if (cls == 4)
            {
                put = 'E';
                state = 4;
            }
            else
            {
                return 0;
            }
            break;
        case 3:
            if (cls == 1)
            {
                put = ch;
            }
            else if (cls == 4)
            {
                put = 'E';
                state = 4;
            }
            else if (cls == 0 || cls == 2 || cls == 3)
            {
                return -1;
            }
            break;
        case 4:
            if (cls == 1 || cls == 5)
            {
                put = ch;
                state = 5;
            }
            else
            {
                return -1;
            }
            break;
        case 5:
            if (cls == 1)
            {
                put = ch;
            }
            else if (cls == 0 || cls == 2 || cls == 3 || cls == 4)
            {
                return -1;
            }
            break;
        default:
            break;
        }
        if (!put)
        {
            break;
        }
        if (w < cap - 1)
        {
            out[w++] = (char)put;
        }
        q++;
    }
    out[w] = 0;
    *p = q;
    return 1;
}

static void lex_source(const char *src, size_t len, Toks *ts)
{
    lex_source_from(src, len, ts, 0, 0, 0, 0);
}

/* Reads the source from the byte start on, with the line counter and the @DEC and @ICR modes given. The real compiler reads a
 * line when the statement before it is done; ours reads the whole source first, so a line that is lost after it was read
 * (a command line swallowed by an error) is undone by reading the rest again from the line after it (see lose_command). */
static void lex_source_from(const char *src, size_t len, Toks *ts, size_t start, int line0,
                            int dec0, int icr0)
{
    int dec = dec0, icr = icr0, line = line0, icr_cost = 0;
    size_t i = start;
    int in_mac = 0;
    Buf macbuf = {0, 0, 0};
    int mac_line = 0;
    int skip_next_line = 0;
    int cmd_tok =
        -1; /* the TK_CMD token whose text goes on to a ; on a later line (its val: the line where it ends) */
    int cmd_wait = -1; /* the TK_CMD token, read under @ICR with no ;, that takes effect at the next ; (SL24) */
    int cmd_open =
        0; /* under @ICR a command line with no ; goes on over the next lines up to a ; (Y624..Y628, M08) */
    int *mac_ev = NULL, mac_nev = 0, mac_drop = 0; /* the events of the block being read */
    int str_open =
        -1; /* the TK_STR token of a 'text' that did not end on its line: it goes on over the next lines */
    int hash_tok = -1,
        hash_need = 0; /* a # constant that still needs a character from the next line */
    int eol_used =
        0; /* a # constant took this line's end as its CR: the line gives no end of statement */
    int hash3_open = 0; /* a ### text with no # after it ran to the end of the source */
    char *rest = NULL;  /* the leftover of a too long line: the next line read */
    if (ts->cap == 0)
    {
        /* room for the first 256 tokens now, so that tok_new always has a token to fall back on */
        ts->t = (Tok *)grow_block(NULL, 256 * sizeof(Tok));
        if (!ts->t)
        {
            return;
        }
        ts->cap = 256;
    }
    while (i < len || rest)
    {
        char *ln;
        size_t ll;
        if (rest)
        {
            /* The leftover of a too long line (from the 129th character on) is read as a line of its own, the way every
             * line is read: a statement, a MAC line, a comment, or an error with its own recovery (measured: LT01..LT14,
             * round 23 LL04 and LL16). Its line number was counted at the end of the long line. */
            ln = rest;
            rest = NULL;
            ll = strlen(ln);
        }
        else
        {
            size_t e = i;
            while (e < len && src[e] != '\n')
            {
                e++;
            }
            ll = e - i;
            ln = (char *)malloc(ll + 1);
            if (!ln)
            {
                s_oom = 1;
                break;
            }
            memcpy(ln, src + i, ll);
            ln[ll] = 0;
            while (ll && ln[ll - 1] == '\r')
            {
                ln[--ll] = 0;
            }
            for (size_t k = 0; k < ll; k++)
            {
                ln[k] &= 0x7F;
            }
            i = e < len ? e + 1 : e;
            line++;
        }
        int long_line = 0, rem_chars = 0;
        char *tail = NULL; /* this line's leftover when it is too long */
        int rest_bytes = 0; /* the bytes the leftover of a too long line (from the 128th character on) takes in the buffer */
        if (cmd_open)
        {
            /* the lines up to the ; belong to the command before them and are not read as source (measured: Y624 Y625
             * Y626, @CR then RBUS and the appended @EOF; are its text, END OF FILE; Y628, @CR then A:=1; writes no code) */
            char *semi = strchr(ln, ';');
            if (!semi)
            {
                free(ln);
                continue;
            }
            cmd_open = 0;
            if (cmd_tok >= 0)
            {
                ts->t[cmd_tok].val = line;
            }
            memmove(ln, semi + 1, strlen(semi + 1) + 1);
            ll = strlen(ln);
        }
        if (skip_next_line)
        {
            /* the line after a long line with a leftover of 2 or more characters is lost with it (Y167, Y168) */
            int scan = skip_next_line == 2;
            skip_next_line = 0;
            if (scan)
            {
                /* the line after an ERROR IN ELEMENT is lost, but its first statement (up to the first ;) is read through the
                 * element scanner, as the error recovery reads one statement into its buffer: a bad character there is an
                 * ERROR IN ELEMENT of its own, and then the line after it is lost the same way (measured: EE01 EE03 EE07 EE09
                 * EE10 EE11; DF$NUM in J01, RU$NR in J03). A bad character after the first ; gives nothing (EE12; J05 line 38,
                 * J24 line 2817), nor does a lost line with none (EE02 EE04 EE05 EE06 EE08). A % comment is not read. */
                size_t q = 0;
                while (ln[q] == ' ' || ln[q] == '\t')
                {
                    q++;
                }
                if (ln[q] == '*')
                {
                    q = strlen(
                        ln); /* a MAC line is copied, not read as elements (unit J02 line 360) */
                }
                while (ln[q] && ln[q] != ';' && ln[q] != '%' &&
                       !lex_illegal_char((unsigned char)ln[q]))
                {
                    q++;
                }
                if (ln[q] && lex_illegal_char((unsigned char)ln[q]))
                {
                    tok_new(ts, TK_ELEMERR, line);
                    tok_new(ts, TK_EOL, line);
                    {
                        size_t r = i;
                        while (r < len && (src[r] == ' ' || src[r] == '\t'))
                        {
                            r++;
                        }
                        if (!(r < len && src[r] == '@'))
                        {
                            skip_next_line = 2;
                        }
                    }
                }
            }
            free(ln);
            continue;
        }
        eol_used = 0;
        if (hash_tok >= 0 && ll > 0)
        {
            /* # at the end of the line before: its second character is the first one of this line (Y719) */
            Tok *k = &ts->t[hash_tok];
            k->val = (k->val << 8) | (unsigned char)ln[0];
            hash_need = 0;
            hash_tok = -1;
            memmove(ln, ln + 1, ll);
            ll--;
        }
        if (str_open >= 0)
        {
            /* a 'text' copies every character up to the next ', the line end too (5E6A): the CR is part of the text and
             * the MAC file gets the text over two lines, 'AB / CD' (measured: Y683, Y668) */
            Tok *k = &ts->t[str_open];
            size_t w = strlen(k->text);
            const char *q = strchr(ln, '\'');
            size_t n = q ? (size_t)(q - ln) : ll;
            if (w < sizeof k->text - 2)
            {
                k->text[w++] = '\n';
            }
            for (size_t j = 0; j < n && w < sizeof k->text - 2; j++)
            {
                k->text[w++] = ln[j];
            }
            if (!q)
            {
                k->text[w] = 0;
                free(ln);
                continue;
            }
            k->text[w++] = '\'';
            k->text[w] = 0;
            str_open = -1;
            memmove(ln, q + 1, strlen(q + 1) + 1);
            ll = strlen(ln);
        }
        if (ll >= 128 && !in_mac)
        {
            rem_chars = (int)ll - 127;
            /* the real compiler reads a line of at most 127 characters (measured: U02, U06): "***** TOO LONG INPUT LINE" */
            long_line =
                1; /* the rest of the line counts as a line of its own for the numbers in the messages (U21) */
            tok_new(ts, TK_LONG, line);
            {
                Toks sub = {0};
                rest_bytes = 1; /* its end */
                /* the 128th character is not read again: the leftover is the line from the 129th on (a leftover of one
                 * character is harmless, Y166; the edge of the second BUFFER FULL is 129 bytes no, 130 yes: LF236, LF237) */
                lex_source(ln + 128, ll - 128, &sub);
                for (int si = 0; si < sub.n; si++)
                {
                    if (sub.t[si].type != TK_EOL && sub.t[si].type != TK_EOF)
                    {
                        rest_bytes += tok_cost(&sub.t[si]);
                    }
                }
                free(sub.t);
            }
            if (ll > 128)
            {
                size_t tn = ll - 128;
                tail = (char *)malloc(tn + 1);
                if (tail)
                {
                    memcpy(tail, ln + 128, tn + 1);
                }
                else
                {
                    s_oom = 1;
                }
            }
            ln[127] = 0;
            ll = 127;
        }

        if (in_mac)
        {
            /* @MAC ... : raw lines up to a line that holds only @ */
            size_t s = 0;
            while (ln[s] == ' ')
            {
                s++;
            }
            if (ln[s] == '@' && ln[s + 1] == 0)
            {
                Tok *k = tok_new(ts, TK_MACBLK, mac_line);
                k->big = macbuf.p ? macbuf.p : empty_string();
                k->ev = mac_ev;
                k->nev = mac_nev;
                mac_ev = NULL;
                mac_nev = 0;
                mac_drop = 0;
                macbuf.p = NULL;
                macbuf.n = macbuf.cap = 0;
                in_mac = 0;
            }
            else if (mac_drop)
            {
                mac_drop = 0; /* the line after a line that overflowed the buffer is lost with it */
            }
            else
            {
                /* The lines of a block go through the same reading as every other line (measured: unit U06): a line of 128
                 * or more characters gives TOO LONG INPUT LINE and is cut to 127; a line of 127 gives ERROR, BUFFER FULL
                 * (the line and its end do not fit in the 128 bytes); such a line is written as an empty one, and after a
                 * line of exactly 127 the next line is lost too. */
                size_t rl = strlen(ln);
                if (rl >= 127)
                {
                    /* the line is not copied: its place in the text is the empty line that the error itself writes, so the
                     * events carry the place in the text where they happened (kind, line, offset) */
                    int *grown = (int *)grow_block(mac_ev, (size_t)(mac_nev + 6) * sizeof(int));
                    int line0 = line;
                    if (grown)
                    {
                        mac_ev = grown; /* out of memory: the events are not kept */
                    }
                    if (rl >= 128)
                    {
                        if (grown)
                        {
                            mac_ev[mac_nev++] = 1;
                            mac_ev[mac_nev++] = line;
                            mac_ev[mac_nev++] = (int)macbuf.n;
                        }
                        line++; /* the rest counts as a line of its own, as elsewhere */
                        ts->extra_lines++;
                    }
                    else
                    {
                        mac_drop = 1;
                    }
                    if (grown)
                    {
                        mac_ev[mac_nev++] = 2;
                        mac_ev[mac_nev++] = line0;
                        mac_ev[mac_nev++] = (int)macbuf.n;
                    }
                }
                else
                {
                    buf_str(&macbuf, ln);
                    buf_str(&macbuf, "\n");
                }
            }
            free(ln);
            continue;
        }

        size_t p = 0;
        int first_tok = ts->n; /* the tokens of this line start here */
        ts->pcol = 0;
        while (ln[p] == ' ' || ln[p] == '\t')
        {
            p++;
        }
        ts->pcol = (int)p;
        if (ln[p] == '*' && !ts->in_quote &&
            !(icr && ts->n > 0 && ts->t[ts->n - 1].type != TK_SEMI &&
              ts->t[ts->n - 1].type != TK_STAR && ts->t[ts->n - 1].type != TK_STR &&
              ts->t[ts->n - 1].type != TK_CMD && ts->t[ts->n - 1].type != TK_EOL &&
              !(ts->t[ts->n - 1].type == TK_OP && !strcmp(ts->t[ts->n - 1].text, ":"))))
        {
            /* inline MAC line: the rest of the line, as it stands. Under @ICR a line break does not end the statement,
             * so a * at the start of a line is only a MAC line when the statement before it has ended with a ; (or a
             * MAC line or a command); else the * belongs to that statement (measured: Y272, Y273, Y276; U38) */
            Tok *k = tok_new(ts, TK_STAR, line);
            str_set(k->text, sizeof k->text, ln + p + 1);
            star_clean(k->text);
            if (tail)
            {
                /* a too long MAC line: its leftover is the next line read, and counts as a line (measured: LT01..LT06,
                 * LT13, round 23 LL04) */
                rest = tail;
                line++;
                ts->extra_lines++;
            }
            free(ln);
            continue;
        }
        if (ln[p] == '@')
        {
            Tok *k = tok_new(ts, TK_CMD, line);
            size_t q = p + 1, w = 0;
            while (ln[q] && ln[q] != ' ' && ln[q] != ';' && w < 20)
            {
                k->text[w++] = (char)toupper((unsigned char)ln[q++]);
            }
            k->text[w] = 0;
            /* rest of the line in a second token of type TK_STR; tok_new may move the token array, so k is taken again
             * by its index afterwards */
            while (ln[q] == ' ')
            {
                q++;
            }
            int ki = (int)(k - ts->t);
            Tok *r = tok_new(ts, TK_STR, line);
            k = &ts->t[ki];
            size_t rw = 0;
            while (ln[q] && rw < sizeof r->text - 1)
            {
                r->text[rw++] = ln[q++];
            }
            while (rw && (r->text[rw - 1] == ' ' || r->text[rw - 1] == ';'))
            {
                rw--;
            }
            r->text[rw] = 0;
            int was_icr = icr, has_semi = strchr(ln + p, ';') != NULL;
            k->next_off = i;
            k->next_line = line;
            k->next_extra = ts->extra_lines;
            k->lexdec = dec;
            k->lexicr = icr;
            if (icr)
            {
                /* under @ICR a command inside a declaration list that has not ended is lost with the error it makes: it does
                 * nothing (measured: Y623 and Y628 @CR, Y631 @DEC, after INTEGER V, + line break + W) */
                int s = ts->n - 3; /* the token before the command (k and r are the last two) */
                while (s >= 0 && ts->t[s].type != TK_SEMI && ts->t[s].type != TK_STR &&
                       ts->t[s].type != TK_STAR && ts->t[s].type != TK_EOL &&
                       ts->t[s].type != TK_MACBLK)
                {
                    s--;
                }
                if (s + 1 < ts->n - 2 && ts->t[s + 1].type == TK_ID)
                {
                    if (is_decl_word(ts->t[s + 1].text))
                    {
                        k->lost = 1;
                    }
                }
            }
            if (k->lost)
            { /* no effect */
            }
            else if (was_icr && !has_semi && strcmp(k->text, "MAC"))
            {
                /* under @ICR a command with no ; takes effect at the next ; in the source, and the lines up to it are
                 * read as source all the same: @CR, then S: V:=1; EXIT compiles S, and the line ends count again after
                 * the ; (measured for @CR: SL23 SL24 SL25 SL28; with no ; to the end, END OF FILE: SL26, Y624 Y625 Y626) */
                cmd_wait = (int)(k - ts->t);
                k->val = line;
                free(tail);
                free(ln);
                continue;
            }
            else if (!strcmp(k->text, "DEC"))
            {
                dec = 1;
            }
            else if (!strcmp(k->text, "OCT"))
            {
                dec = 0;
            }
            else if (!strcmp(k->text, "ICR"))
            {
                icr = 1;
            }
            else if (!strcmp(k->text, "CR"))
            {
                icr = 0;
            }
            else if (!strcmp(k->text, "MAC"))
            {
                in_mac = 1;
                mac_line = line;
            }
            k->val = line;
            if (was_icr && !has_semi && !in_mac)
            {
                cmd_open = 1;
                cmd_tok = (int)(k - ts->t);
            }
            free(tail); /* a too long command line: its leftover is not read (not measured) */
            free(ln);
            continue;
        }

        while (ln[p])
        {
            unsigned char c = (unsigned char)ln[p];
            if (ts->n > 0 && ts->t[ts->n - 1].line == line && ts->t[ts->n - 1].ecol < 0)
            {
                ts->t[ts->n - 1].ecol =
                    (int)p; /* the token before ends where this one is looked for */
            }
            ts->pcol = (int)p;
            if (c == ' ' || c == '\t')
            {
                p++;
                continue;
            }
            if (c == '%')
            {
                break; /* comment to end of line */
            }
            if (lex_illegal_char(c))
            {
                /* A character the real lexer has no element for (LEXER_CHAR_TABLE 0x5E8A gives FFFF for ! and $, and
                 * lowercase letters, [ ] ^ _ and the rest go to 0x5DE0): ERROR IN ELEMENT. The statement it is in is dropped
                 * (A:=1! writes no SAA 1) and the next line is lost with it, as after a line that is too long (measured:
                 * Y659 a:=1, Y661 !, Y662 $, Y663 [, Y670 _; the RBUS after them is gone). Tab is a blank (Y660). */
                lex_element_error(ts, src, len, i, line, &skip_next_line);
                break;
            }
            if (c == ';')
            {
                tok_new(ts, TK_SEMI, line);
                p++;
                continue;
            }
            if (c == '@' && ts->n > 0 && ts->t[ts->n - 1].type == TK_SEMI &&
                ts->t[ts->n - 1].line == line)
            {
                /* a command right after a ; is a command too, and the line ends with it: ;@CR; (measured: Y269, Y270, U35) */
                Tok *k = tok_new(ts, TK_CMD, line);
                size_t q = p + 1, w = 0;
                while (ln[q] && ln[q] != ' ' && ln[q] != ';' && w < 20)
                {
                    k->text[w++] = (char)toupper((unsigned char)ln[q++]);
                }
                k->text[w] = 0;
                while (ln[q] == ' ')
                {
                    q++;
                }
                {
                    int ki =
                        (int)(k -
                              ts->t); /* tok_new may move the token array: k is taken again by index */
                    Tok *r = tok_new(ts, TK_STR, line);
                    k = &ts->t[ki];
                    size_t rw = 0;
                    while (ln[q] && rw < sizeof r->text - 1)
                    {
                        r->text[rw++] = ln[q++];
                    }
                    while (rw && (r->text[rw - 1] == ' ' || r->text[rw - 1] == ';'))
                    {
                        rw--;
                    }
                    r->text[rw] = 0;
                }
                if (!strcmp(k->text, "DEC"))
                {
                    dec = 1;
                }
                else if (!strcmp(k->text, "OCT"))
                {
                    dec = 0;
                }
                else if (!strcmp(k->text, "ICR"))
                {
                    icr = 1;
                }
                else if (!strcmp(k->text, "CR"))
                {
                    icr = 0;
                }
                break;
            }
            if (c == '*' && !ts->in_quote &&
                (ts->n == 0 || ts->t[ts->n - 1].type == TK_SEMI ||
                 ts->t[ts->n - 1].type == TK_EOL ||
                 (ts->t[ts->n - 1].type == TK_OP && !strcmp(ts->t[ts->n - 1].text, ":"))))
            {
                /* an inline MAC statement after a semicolon or a label: the rest of the line (manual 2.4) */
                Tok *k = tok_new(ts, TK_STAR, line);
                str_set(k->text, sizeof k->text, ln + p + 1);
                star_clean(k->text);
                break;
            }
            if (c == '"')
            {
                Tok *k = tok_new(ts, TK_QUOTE, line);
                size_t w = 0;
                p++;
                size_t qstart = p;
                /* the text of a quote runs to the closing quote, or to the semicolon that ends the statement, or to the end of
                 * the line (measured: Q08, Z1, Z7) */
                while (ln[p] && ln[p] != '"' && ln[p] != ';' && ln[p] != '%')
                {
                    /* the inside of a quote is read with the same character rules as any element: a character with no
                     * element is ERROR IN ELEMENT here too (measured: Y665, a control character in a quote) */
                    if (lex_illegal_char((unsigned char)ln[p]))
                    {
                        break;
                    }
                    if (w < sizeof k->text - 1)
                    {
                        k->text[w++] = ln[p];
                    }
                    p++;
                }
                if (ln[p] && lex_illegal_char((unsigned char)ln[p]))
                {
                    lex_element_error(ts, src, len, i, line, &skip_next_line);
                    break;
                }
                if (ln[p] == '"')
                {
                    p++;
                    k->closed = 1;
                }
                k->text[w] = 0;
                {
                    /* the bytes the quote takes in the 128 byte statement buffer follow the WHOLE text, not the 95 characters
                     * text[] keeps (J03 line 454: 127 characters of names give BUFFER FULL) */
                    size_t tl = p - qstart - (k->closed ? 1 : 0);
                    if (tl > w)
                    {
                        char *full = (char *)malloc(tl + 1);
                        Toks sub = {0};
                        int sum = 1 + (k->closed ? 1 : 0);
                        if (!full)
                        {
                            s_oom = 1; /* the cost of the long quote is not counted */
                        }
                        else
                        {
                            memcpy(full, ln + qstart, tl);
                            full[tl] = 0;
                            lex_source(full, tl, &sub);
                            for (int si = 0; si < sub.n; si++)
                            {
                                sum += tok_cost(&sub.t[si]);
                            }
                            free(sub.t);
                            free(full);
                            k->cost = sum;
                        }
                    }
                }
                if (!k->closed)
                {
                    /* not closed: a comment after it is a comment (U01 FLDNO; "FLDNO;FLDNO=277;"  % ... "FTX" ...), and the blanks
                     * before the end are nothing (Z6) */
                    while (w && k->text[w - 1] == ' ')
                    {
                        k->text[--w] = 0;
                    }
                }
                continue;
            }
            if (c == '\'')
            {
                Tok *k = tok_new(ts, TK_STR, line);
                size_t w = 0;
                k->text[w++] = '\'';
                p++;
                while (ln[p] && ln[p] != '\'')
                {
                    if (w < sizeof k->text - 2)
                    {
                        k->text[w++] = ln[p];
                    }
                    p++;
                }
                if (ln[p] == '\'')
                {
                    p++;
                    k->text[w++] = '\'';
                }
                else
                {
                    str_open = (int)(k - ts->t); /* goes on at the next line */
                }
                k->text[w] = 0;
                continue;
            }
            if (c == '#' && p + 2 < ll && ln[p + 1] == '#' && ln[p + 2] == '#' &&
                !memchr(ln + p + 3, '#', ll - p - 3) && !memchr(src + i, '#', len - i))
            {
                /* ### starts a text that ends at the next # (5E46, T = 0 then 2: element 3C), line ends included. With no #
                 * after it the text runs to the end of the source and takes the @EOF line the oracle appends with it: the
                 * statement is never complete, nothing of it is compiled, and the compile ends at END OF FILE (measured:
                 * Y701). A ### text that is closed is not measured and not built. */
                while (ts->n > 0 && ts->t[ts->n - 1].type != TK_SEMI && ts->t[ts->n - 1].type != TK_EOL &&
                       ts->t[ts->n - 1].type != TK_STAR && ts->t[ts->n - 1].type != TK_MACBLK &&
                       ts->t[ts->n - 1].type != TK_CMD)
                {
                    ts->n--;
                    free(ts->t[ts->n].big);
                    free(ts->t[ts->n].ev);
                    ts->t[ts->n].big = NULL;
                    ts->t[ts->n].ev = NULL;
                }
                hash3_open = 1;
                break;
            }
            if (c == '#')
            {
                /* #AB two characters, ##A one (5E46): they are taken from the source as they come, the line end too, as
                 * CR (015). Then the line end has been used and the statement goes on at the next line: #A at the end
                 * of a line is 40415, ## is 15, and # alone takes CR and the first character of the next line
                 * (measured: Y703, Y717, Y718, Y719; #A# is 40443, Y700) */
                Tok *k = tok_new(ts, TK_NUM, line);
                int one = p + 1 < ll && ln[p + 1] == '#';
                size_t q = p + 1 + (size_t)one;
                k->cost = 3;
                k->val = 0;
                hash_need = one ? 1 : 2;
                while (hash_need > 0)
                {
                    int ch = q < ll ? (unsigned char)ln[q] : '\r';
                    k->val = (k->val << 8) | ch;
                    hash_need--;
                    if (q >= ll)
                    {
                        /* the constant ends after the line end, so it belongs to the next line: an error at it names that
                         * line (#AB# and #AB#C: 4 IN S, the second constant on line 2; measured Y702, Y711) */
                        eol_used = 1;
                        k->line = line + 1;
                        break;
                    }
                    q++;
                }
                if (hash_need > 0)
                {
                    hash_tok = (int)(k - ts->t); /* the rest comes from the next line */
                }
                p = q;
                continue;
            }
            if (c == '&')
            {
                size_t q = p + 1;
                char fl[96] = "";
                size_t fw = 0;
                int tail;
                while (ln[q] >= '0' && ln[q] <= '9')
                {
                    if (fw < sizeof fl - 1)
                    {
                        fl[fw++] = ln[q];
                    }
                    q++;
                }
                fl[fw] = 0;
                tail = lex_number_tail(ln, &q, fl, sizeof fl);
                if (tail < 0)
                {
                    lex_element_error(ts, src, len, i, line, &skip_next_line);
                    break;
                }
                if (tail > 0)
                {
                    /* &1.5 : the & only sets the octal mode (5E20), the element is the floating constant (Y698) */
                    Tok *k = tok_new(ts, TK_FLOAT, line);
                    snprintf(k->text, sizeof k->text, "%s", fl);
                    p = q;
                    continue;
                }
                Tok *k = tok_new(ts, TK_NUM, line);
                p++;
                long v = 0;
                k->cost = 1; /* the & itself */
                while (ln[p] >= '0' && ln[p] <= '7')
                {
                    v = v * 8 + (ln[p++] - '0');
                    k->cost++;
                }
                k->val = v;
                continue;
            }
            if (isdigit(c))
            {
                size_t q = p;
                int hasalpha = 0;
                while (is_idch((unsigned char)ln[q]))
                {
                    if (isalpha((unsigned char)ln[q]))
                    {
                        hasalpha = 1;
                    }
                    q++;
                }
                if (hasalpha)
                {
                    Tok *k = tok_new(ts, TK_ID, line);
                    size_t w = 0;
                    for (; p < q && w < sizeof k->text - 1; p++)
                    {
                        k->text[w++] = (char)toupper((unsigned char)ln[p]);
                    }
                    k->text[w] = 0;
                }
                else
                {
                    char fl[96];
                    size_t fq = q;
                    int tail;
                    snprintf(fl, sizeof fl, "%.*s", (int)(q - p), ln + p);
                    tail = lex_number_tail(ln, &fq, fl, sizeof fl);
                    if (tail < 0)
                    {
                        lex_element_error(ts, src, len, i, line, &skip_next_line);
                        break;
                    }
                    if (tail > 0)
                    {
                        Tok *f = tok_new(ts, TK_FLOAT, line);
                        snprintf(f->text, sizeof f->text, "%s", fl);
                        p = fq;
                        continue;
                    }
                    Tok *k = tok_new(ts, TK_NUM, line);
                    unsigned long v =
                        0; /* unsigned: a number of a hundred digits wraps, it does not overflow */
                    k->cost = (int)(q - p) + 1; /* every digit and one more (measured: T1..T7) */
                    for (; p < q; p++)
                    {
                        v = v * (dec ? 10u : 8u) + (unsigned long)(ln[p] - '0');
                        if (v > 0xFFFFu)
                        {
                            k->wide = 1; /* stays set: v may wrap round after a hundred digits */
                        }
                    }
                    k->val =(long)(v & 0xFFFFu); /* the real compiler keeps 16 bits of a number: 200000 is 0, A:=200000 is COPY DA (measured: BG03, BG04) */
                }
                continue;
            }
            if (isalpha(c))
            {
                Tok *k = tok_new(ts, TK_ID, line);
                size_t w = 0;
                while (is_idch((unsigned char)ln[p]))
                {
                    if (w < sizeof k->text - 1)
                    {
                        k->text[w++] = (char)toupper((unsigned char)ln[p]);
                    }
                    p++;
                }
                k->text[w] = 0;
                continue;
            }
            /* operators (the table OPS, shared with npl --grammar) */
            int found = 0;
            for (int o = 0; OPS[o]; o++)
            {
                size_t ol = strlen(OPS[o]);
                if (!strncmp(ln + p, OPS[o], ol))
                {
                    Tok *k = tok_new(ts, TK_OP, line);
                    str_set(k->text, sizeof k->text, OPS[o]);
                    p += ol;
                    found = 1;
                    break;
                }
            }
            if (!found)
            {
                Tok *k = tok_new(ts, TK_OP, line);
                k->text[0] = (char)c;
                k->text[1] = 0;
                p++;
            }
        }
        if (hash3_open)
        {
            free(tail);
            free(ln);
            break;
        }
        if (ts->n > 0 && ts->t[ts->n - 1].line == line && ts->t[ts->n - 1].ecol < 0 &&
            ts->t[ts->n - 1].type != TK_STAR && ts->t[ts->n - 1].type != TK_CMD &&
            ts->t[ts->n - 1].type != TK_STR)
        {
            ts->t[ts->n - 1].ecol =
                (int)p; /* a MAC line or a command runs to the end of the line: ecol stays -1 */
        }
        ts->pcol = (int)ll;
        if (cmd_wait >= 0)
        {
            /* the command that waited for its ; (above) takes effect at the first ; of this line */
            for (int ti = first_tok; ti < ts->n; ti++)
            {
                if (ts->t[ti].type == TK_SEMI)
                {
                    const char *ct = ts->t[cmd_wait].text;
                    dec = !strcmp(ct, "DEC") ? 1 : !strcmp(ct, "OCT") ? 0 : dec;
                    icr = !strcmp(ct, "ICR") ? 1 : !strcmp(ct, "CR") ? 0 : icr;
                    ts->t[cmd_wait].val = line;
                    cmd_wait = -1;
                    break;
                }
            }
        }
        int carry0 =
            icr ? icr_cost
                : 0; /* the bytes of a statement begun on an earlier line, before this line adds its own */
        if (icr)
        {
            /* Under @ICR a statement may run over many lines. When one does not fit the 128 bytes of the statement buffer
             * the compiler resets its reader, and a reset puts the line ends back: the lines after it are read in the @CR way
             * (measured: probe W1, unit U38). The parser reports the overflow itself (buffer_full in stmt.inc) from the same
             * costs; here only the mode is changed. */
            for (int ti = first_tok; ti < ts->n; ti++)
            {
                const Tok *t = &ts->t[ti];
                int comma = t->type == TK_OP && t->text[0] == ',' && !t->text[1];
                if (t->type == TK_SEMI || comma)
                {
                    if (icr_cost + 1 > 128)
                    {
                        icr = 0;
                        icr_cost = 0;
                        break;
                    }
                    icr_cost = 0;
                    continue;
                }
                if (t->type == TK_CMD || t->type == TK_STAR || t->type == TK_EOL)
                {
                    icr_cost = 0;
                    continue;
                }
                icr_cost += tok_cost(t);
                if (icr_cost > 128)
                {
                    icr = 0;
                    icr_cost = 0;
                    break;
                }
            }
        }
        /* inside a 'text', or taken by a # constant, the line end is a character, not the end of the statement */
        if (!icr && str_open < 0 && !eol_used)
        {
            tok_new(ts, TK_EOL, line);
        }
        if (long_line && rem_chars >= 2)
        {
            /* When the 127 characters that were read already overflow the 128 byte statement buffer, the leftover is what
             * the BUFFER FULL throws away (buffer_full in stmt.inc): no ERROR IN ELEMENT for it and no line lost after it
             * (measured: probes AC series, J03 line 454: the next line is read and written) */
            int bytes = carry0, over = 0;
            for (int ti = first_tok; ti < ts->n && !over; ti++)
            {
                const Tok *t = &ts->t[ti];
                int comma = t->type == TK_OP && t->text[0] == ',' && !t->text[1];
                if (t->type == TK_SEMI || t->type == TK_EOL || comma)
                {
                    if (bytes + 1 > 128)
                    {
                        over = 1;
                    }
                    bytes = 0;
                    continue;
                }
                if (t->type == TK_CMD || t->type == TK_STAR || t->type == TK_MACBLK ||
                    t->type == TK_LONG || t->type == TK_ELEMERR)
                {
                    bytes = 0;
                    continue;
                }
                bytes += tok_cost(t);
                if (bytes > 128)
                {
                    over = 1;
                }
            }
            if (over)
            {
                rem_chars = 0;
                /* The BUFFER FULL throws the leftover away as the line after it, but the leftover still goes through the
                 * statement buffer: when it alone is more than 128 bytes (its end counts one) that is a second BUFFER FULL,
                 * on the leftover's own line, and the line after it is lost too (measured: Y513, a leftover of 117
                 * characters; Y506..Y512, up to 93, give one BUFFER FULL and keep the next line). That a command line
                 * after it is kept is taken from the ERROR IN ELEMENT case (F05) and not measured here. */
                {
                    if (rest_bytes > 128)
                    {
                        Tok *k = tok_new(ts, TK_ELEMERR, line + 1);
                        k->val = 1; /* a BUFFER FULL, not an ERROR IN ELEMENT */
                        tok_new(ts, TK_EOL, line + 1);
                        size_t q = i;
                        while (q < len && (src[q] == ' ' || src[q] == '\t'))
                        {
                            q++;
                        }
                        if (!(q < len && src[q] == '@'))
                        {
                            skip_next_line = 1;
                        }
                    }
                }
            }
        }
        if (long_line && rem_chars >= 2)
        {
            /* the leftover (from the 129th character on) is the next line read (a 128 character line has none, Y166):
             * "xx" there is ERROR IN ELEMENT and loses the line after it, "A:=5" compiles (measured: Y167, Y168,
             * LT01..LT14) */
            rest = tail;
            tail = NULL;
        }
        free(tail);
        if (long_line)
        {
            line++;
            ts->extra_lines++;
        }
        free(ln);
    }
    free(rest);
    if (str_open >= 0)
    {
        /* the source ended inside a 'text': it is closed here (what the real compiler does at the end is not measured) */
        Tok *k = &ts->t[str_open];
        size_t w = strlen(k->text);
        if (w < sizeof k->text - 1)
        {
            k->text[w++] = '\'';
            k->text[w] = 0;
        }
        tok_new(ts, TK_EOL, line);
    }
    if (in_mac)
    {
        Tok *k = tok_new(ts, TK_MACBLK, mac_line);
        k->big = macbuf.p ? macbuf.p : empty_string();
        k->ev = mac_ev;
        k->nev = mac_nev;
        mac_ev = NULL;
        macbuf.p = NULL;
        ts->open_mac = 1;
    }
    free(mac_ev);
    /* the oracle appends the line @EOF with no ; : under @ICR it is a command that waits for its ; (measured: Y623, M08) */
    if (cmd_open && cmd_tok >= 0)
    {
        ts->t[cmd_tok].val = -1; /* its text ran to the end of the source */
    }
    if (cmd_wait >= 0)
    {
        ts->t[cmd_wait].val = -1; /* no ; came: the command ran to the end of the source (icr is still set) */
    }
    if (cmd_open || icr)
    {
        ts->open_cmd = 1;
    }
    if (hash3_open)
    {
        ts->open_hash = 1;
    }
    tok_new(ts, TK_EOF, line + 1);
    free(macbuf.p);
}

/* ---------------------------------------------------------------- symbols */
enum
{
    SK_VAR = 1,
    SK_CONST,
    SK_LABEL,
    SK_ENTRY,
    SK_DISP,
    SK_BASEHDR
};
enum
{
    AT_GLOBAL = 1,
    AT_LOCAL,
    AT_BASE,
    AT_DISP
};

typedef struct
{
    char name[8]; /* first five characters, upper case; a comma in front for a MAC word */
    int kind;
    int words; /* 1 INTEGER, 2 DOUBLE, 3 TRIPLE/REAL */
    int attr;
    int isarr, isptr;
    long val;
    int base;    /* index of the base header symbol */
    int local;   /* dies at RBUS (and is listed in )KILL) */
    int defined; /* a label that has been printed */
    int quote_only; /* entered by a quoted name only: not listed in )KILL while it is never defined (Y174) */
    int carried; /* a quote_only name that outlived the RBUS of its SUBR (KP, J25); a GO to it in a later SUBR lists it in
                  * that SUBR's )KILL (KL01..KL14), a CALL does not */
    int pending; /* declared with =? : the room comes with a later declaration */
    int novalue; /* SK_DISP: the name of a DISP whose value failed: known, but it has no value (Y641 Y645) */
    int dline, dcol,
        dend; /* where the name stood when it was entered (1-based; 0: unknown), for the editor */
    char routine[24]; /* the SUBR it was entered in */
    int dead_label; /* a label defined while the declaration mode was 0: not in )KILL, so it outlives the RBUS of its SUBR; a
                     * later SUBR cannot jump to it or define it again (unit U38: ERR of WRDMT in RDDMH and WRDMH) */
    int dead; /* declared while the declaration mode was 0 (after PSID of a DISP that failed): printed as usual, but no name for an expression (D1..D4, E1..E6, U38) */
} Sym;

/* Reserved words, by the first five characters. */
enum
{
    W_NONE = 0,
    W_INTEG,
    W_DOUBL,
    W_TRIPL,
    W_REAL,
    W_ARRAY,
    W_POINT,
    W_SYMBO,
    W_DATA,
    W_BASE,
    W_ESAB,
    W_DISP,
    W_PSID,
    W_SUBR,
    W_RBUS,
    W_GO,
    W_CALL,
    W_IF,
    W_THEN,
    W_ELSE,
    W_FI,
    W_WHILE,
    W_AND,
    W_OR,
    W_FOR,
    W_STEP,
    W_TO,
    W_DO,
    W_OD,
    W_EXIT,
    W_EXITA,
    W_FAR,
    W_XOR,
    W_MIN,
    W_BONE,
    W_BZERO,
    W_SHZ,
    W_SH,
    W_SHR,
    W_SHL,
    W_GOSW,
    W_BIT,
    W_NBIT
};
static const struct
{
    const char *n;
    int w;
} WORDS[] = {{"INTEG", W_INTEG}, {"DOUBL", W_DOUBL}, {"TRIPL", W_TRIPL}, {"REAL", W_REAL},
             {"ARRAY", W_ARRAY}, {"POINT", W_POINT}, {"SYMBO", W_SYMBO}, {"DATA", W_DATA},
             {"BASE", W_BASE},   {"ESAB", W_ESAB},   {"DISP", W_DISP},   {"PSID", W_PSID},
             {"SUBR", W_SUBR},   {"RBUS", W_RBUS},   {"GO", W_GO},       {"CALL", W_CALL},
             {"IF", W_IF},       {"THEN", W_THEN},   {"ELSE", W_ELSE},   {"FI", W_FI},
             {"WHILE", W_WHILE}, {"AND", W_AND},     {"OR", W_OR},       {"FOR", W_FOR},
             {"STEP", W_STEP},   {"TO", W_TO},       {"DO", W_DO},       {"OD", W_OD},
             {"EXIT", W_EXIT},   {"EXITA", W_EXITA}, {"FAR", W_FAR},     {"XOR", W_XOR},
             {"MIN", W_MIN},     {"BONE", W_BONE},   {"BZERO", W_BZERO}, {"SHZ", W_SHZ},
             {"SH", W_SH},       {"SHR", W_SHR},     {"SHL", W_SHL},     {"GOSW", W_GOSW},
             {"BIT", W_BIT},     {"NBIT", W_NBIT},   {NULL, 0}};

/* What kind of word each reserved word is, for the editor (npl --grammar): the compiler itself does not need the class,
 * it only tells an editor how to colour the word. Indexed by the W_ number. */
enum
{
    WC_TYPE = 1,
    WC_DECL,
    WC_CONTROL,
    WC_OPWORD
};
static const unsigned char WORD_CLASS[] = {
    [W_INTEG] = WC_TYPE,    [W_DOUBL] = WC_TYPE,    [W_TRIPL] = WC_TYPE,   [W_REAL] = WC_TYPE,
    [W_ARRAY] = WC_TYPE,    [W_POINT] = WC_TYPE,    [W_SYMBO] = WC_TYPE,   [W_DATA] = WC_DECL,
    [W_BASE] = WC_DECL,     [W_ESAB] = WC_DECL,     [W_DISP] = WC_DECL,    [W_PSID] = WC_DECL,
    [W_SUBR] = WC_DECL,     [W_RBUS] = WC_DECL,     [W_GO] = WC_CONTROL,   [W_CALL] = WC_CONTROL,
    [W_IF] = WC_CONTROL,    [W_THEN] = WC_CONTROL,  [W_ELSE] = WC_CONTROL, [W_FI] = WC_CONTROL,
    [W_WHILE] = WC_CONTROL, [W_AND] = WC_CONTROL,   [W_OR] = WC_CONTROL,   [W_FOR] = WC_CONTROL,
    [W_STEP] = WC_CONTROL,  [W_TO] = WC_CONTROL,    [W_DO] = WC_CONTROL,   [W_OD] = WC_CONTROL,
    [W_EXIT] = WC_CONTROL,  [W_EXITA] = WC_CONTROL, [W_FAR] = WC_CONTROL,  [W_GOSW] = WC_CONTROL,
    [W_XOR] = WC_OPWORD,    [W_MIN] = WC_OPWORD,    [W_BONE] = WC_OPWORD,  [W_BZERO] = WC_OPWORD,
    [W_SHZ] = WC_OPWORD,    [W_SH] = WC_OPWORD,     [W_SHR] = WC_OPWORD,   [W_SHL] = WC_OPWORD,
    [W_BIT] = WC_OPWORD,    [W_NBIT] = WC_OPWORD,
};

/* The @ commands the compiler acts on, and how many letters of the name it compares (0: the whole name). Any other
 * @ line is still a command line to the lexer; it is read and has no effect. */
static const struct
{
    const char *n;
    int letters;
} COMMANDS[] = {{"DEC", 0}, {"OCT", 0},   {"ICR", 0}, {"CR", 0}, {"MAC", 0}, /* the lexer (lex) */
                {"EOF", 3}, {"STLIB", 3}, {"NSL", 3}, /* do_command (stmt.inc) */
                {"LIB", 3}, {"ELIB", 3},              /* the @LIB skip (stmt.inc) */
                {NULL, 0}};

static void canon5(const char *in, char out[6])
{
    int i = 0;
    while (in[i] && i < 5)
    {
        out[i] = (char)toupper((unsigned char)in[i]);
        i++;
    }
    out[i] = 0;
}

#include "macwords.inc"

/* A name that is also a word of MAC is entered with a comma in front, so MAC sees another symbol
 * (measured: a unit that declares IOF gets ",IOF=*;0"; the 207 words are the compiler's own table).
 * The name stays five characters, so a five-letter word loses its last letter: MCDEF is ",MCDE",
 * also as MCDEFX, in a declaration, an operand, a label, a SUBR name, GO FAR and a message
 * (measured: probes MW01-MW10, units J01 J21 J22). */
static int is_macword(const char *name)
{
    for (int i = 0; MACWORDS[i]; i++)
    {
        if (!strcmp(MACWORDS[i], name))
        {
            return 1;
        }
    }
    return 0;
}

static void symkey(const char *in, char out[8])
{
    char k[6];
    canon5(in, k);
    if (is_macword(k))
    {
        snprintf(out, 8, ",%.4s", k);
    }
    else
    {
        str_set(out, NAME_CAP, k);
    }
}

static int word_of(const char *id)
{
    char c[6];
    canon5(id, c);
    for (int i = 0; WORDS[i].n; i++)
    {
        if (!strcmp(WORDS[i].n, c))
        {
            return WORDS[i].w;
        }
    }
    return W_NONE;
}

/* a word that starts a declaration list of variables (INTEGER, DOUBLE, TRIPLE, REAL) */
static int is_decl_word(const char *id)
{
    int w = word_of(id);
    return w == W_INTEG || w == W_DOUBL || w == W_TRIPL || w == W_REAL;
}

static int reg_of(const char *id)
{
    for (int r = R_A; r <= R_M; r++)
    {
        if (!strcmp(REGNAME[r], id))
        {
            return r;
        }
    }
    return R_NONE;
}

/* ---------------------------------------------------------------- compiler state */
enum
{
    N_IF = 1,
    N_DO,
    N_FOR
};

typedef struct
{
    int type;
    int fl, tl, el; /* IF: false label, true label (OR), end label (ELSE); DO/FOR: el = end label */
    int sl;         /* DO/FOR: start label */
    int ctrlreg;    /* FOR */
    int ctrlsym;    /* FOR: symbol index of a variable control, or -1 */
    long step;
    int deadctrl; /* FOR V DO with V declared in the declaration mode 0: the loop is opened, its OD fails (unit U38) */
} Nest;

typedef struct
{
    Toks ts;
    int pos;
    Buf mac, diag;
    int errors;
    int console_dirty; /* an error message has been printed already */
    int last_simple; /* the statement before was an expression statement or a GO: the TOO LONG message then stands after 14 blanks (LB, LC probes) */
    int seen_rbus; /* a SUBR has ended: the first message then has no empty line in front of it (U02, U09, U21, U23, U26, U27, U34) */
    int eof_report; /* the message for the end of the file is being written (it keeps the empty line, U24) */
    int modern; /* option: write the console text in plain modern form (file:line: error: ...) and not as NPL-1896D does */
    const char *fname; /* the file name shown in the modern messages */
    const char
        *src; /* the source and its length, for reading the rest again after a lost command line */
    size_t srclen;
    npl_diag *dg;  /* the records of the messages (see report) */
    npl_sym *srec; /* the names for the editor (npl_result.syms) */
    int nsrec, capsrec;
    int subr_line; /* the line of the SUBR statement being compiled, and its first name (npl_sym SUBR) */
    char subr_first[8];
    int ndg, capdg;
    Sym *sym;
    int nsym, capsym;
    int in_subr;
    int ghost; /* after an executable statement outside a SUBR was refused, the compiler reads on as if inside one: statements are taken, SUBR is refused, RBUS ends it (measured: V1..V6, U01) */
    int saved_mode; /* B-0x44: the mode (1 in a SUBR, 2 outside) that the last successful DISP saved; 0 until there is one */
    int decl_dead; /* the declaration mode is 0: PSID after a DISP that failed restores the saved mode, which is 0 when none was saved */
    char subr[6];
    int nlab; /* generated label counter */
    int genlabs[MAXKILL];
    int ngen;
    int userkill[MAXKILL]; /* symbol indexes listed in )KILL */
    int nkill;
    Nest nest[32];
    int nnest;
    int curbase; /* index of the open BASE header or -1 */
    int indisp;
    int disp_open;
    unsigned char *
        nolist; /* per source line: 1 when the line was read inside text skipped by a false @LIB (not listed) */
    int nolist_cap;
    int last_instr;
    char elemerr_name[8];    /* the name an ERROR IN ELEMENT in a lost statement shows (set by skip_stmt, used once) */          /* the last line of text written was an instruction (from the line image), not a label, a MAC line,
                              * a declaration or the empty line of an error */           /* a DISP was read (it worked or failed) and its PSID has not come: a PSID without one is ILL. STATEMENT (PS01..PS05) */
    int disp_err; /* an ILL. DISP was reported: the statement after it is an ILL. STATEMENT (Y72, Y213, Y224..Y227) */
    int psid_refused; /* a DISP was ended by a statement it does not take: the next PSID is an ILL. STATEMENT (Y634, Y635) */
    long dispval;
    int lib_skip; /* > 0 while @LIB is false */
    int lib_depth;
    struct lib_flag
    {
        char n[6];
        int v;
    } *flags; /* the @LIB flag of every name met so far (flag_set, flag_ref in stmt.inc); freed at the end */
    int nflags, capflags;
    int lastlabel; /* symbol index of the latest label in the open SUBR */
    int lastlabel_line;
    char lastlabel_name[8]; /* stays after RBUS, when the symbol is gone */
    int prim_reg;           /* the primary register of the statement just compiled */
    int loop_depth;
    int force_prim; /* the primary register of the next expression statement (a limit goes to T) */
    char dexpr_name
        [8]; /* the name ERROR IN DATA EXPR shows: the last name looked up (B-0x30 of NPL-1896D) */
    char dexpr_outer[8]; /* for a quote: the last name of the statement before the quote */
    int dexpr_float;     /* the data expression was a floating constant (type 3, written [1.5) */
    int *
        lst_line; /* every message for the listing: the line counter when it came, and its text after the place */
    char (*lst_text)[128];
    int *
        lst_raw; /* 1: a line of its own in the listing (%****UNDEF: NAME), not a message; 2: the entry warning; 3: an RBUS */
    int nlst, caplst;
    int quote_kept; /* the quote reader stopped at = in a quote that is not closed: ILL. ELEM, and the rest of the line is not lost (Y622) */
    int quiet_next; /* the error of the next report() has been written already (the unclosed quote) */
    int swallow_next; /* an error was found on the line end: that end is passed and the next statement is lost with it */
    int eof_lost; /* the swallowed statement was the last one: the @EOF line the oracle appends is lost in it (END OF FILE, Z01) */
    int stmt_over; /* a swallow ended the statement on a whole MAC line: no leftover check for it */
    int prev_go,
        cur_go; /* the statement before this one was a GO (the handler the compiler keeps in B-0x63): ELSE then writes no jump over the else part */
    int term_eaten; /* skip_stmt stopped on the end of the statement: the compiler read that end while it skipped, so it is no statement of its own */
    int in_mac_event; /* console_toolong is told about a line of an @MAC block: no blanks in front of it (L128) */
    int num_start; /* the expression statement being read starts with a number: no name is read for an ILL. OPERATION (OP01..OP03) */
    int last_err_expr; /* the last message was ERROR IN EXPR. (the name after GO was still entered, U39) */
    int no_compare; /* the test of a WHILE with no DO: the loads are written, the compare is not (U37, Y78) */
    char bad_sym
        [32]
        [8]; /* SYMBOL names whose definition failed; a later SYMBOL that uses one names it in the error (U03) */
    int nbad_sym;
    const char *cond_word; /* "IF" or "WHILE" while its condition is read */
    const char *force_ctx; /* the text for the next ERROR IN message made by err_expr */
    int force_op; /* parse_operand refused a known name (a pointer after a period): ILL. OPERATION, not ILL. ELEM (ZO07, ZP02) */
    const char *cond_ctx; /* "IF" or "WHILE" while the condition of that statement is read */
    int reuse_sym;     /* NAME=? seen before: the later declaration keeps the first place (U19) */
    int pre_jmp_label; /* IF a OR b GO X : the OR label is written in front of the last JMP (U07) */
    int go_defined;    /* IF cond GO NAME: NAME is a label already seen */
    int curline;       /* line in the file of the statement being compiled (its token line less extra) */
    int *lmap;         /* source line of each output line */
    size_t nl, capl;
} C;

static Tok *cur(C *c)
{
    return &c->ts.t[c->pos];
}
static Tok *peek_at(C *c, int k)
{
    int i = c->pos + k;
    if (i >= c->ts.n)
    {
        i = c->ts.n - 1;
    }
    return &c->ts.t[i];
}
static void adv(C *c)
{
    if (c->pos < c->ts.n - 1)
    {
        c->pos++;
    }
}

static int is_op(C *c, const char *s)
{
    return cur(c)->type == TK_OP && !strcmp(cur(c)->text, s);
}
static int is_op_at(C *c, int k, const char *s)
{
    Tok *t = peek_at(c, k);
    return t->type == TK_OP && !strcmp(t->text, s);
}
static int is_word(C *c, int w)
{
    return cur(c)->type == TK_ID && word_of(cur(c)->text) == w;
}

static int find_sym(C *c, const char *name)
{
    char k[8];
    symkey(name, k);
    for (int i = c->nsym - 1; i >= 0; i--)
    {
        if (!c->sym[i].dead && !strcmp(c->sym[i].name, k))
        {
            return i;
        }
    }
    return -1;
}

/* Where a name stands: the nearest token before the parse position (the compiler has read the name and perhaps more) that
 * has this name, for the editor. */
static void sym_place(C *c, Sym *s)
{
    s->dline = s->dcol = s->dend = 0;
    s->routine[0] = 0;
    if (c->in_subr)
    {
        snprintf(s->routine, sizeof s->routine, "%s", c->subr);
    }
    for (int k = c->pos; k >= 0 && k > c->pos - 12; k--)
    {
        const Tok *t;
        char key[8];
        if (k >= c->ts.n)
        {
            continue;
        }
        t = &c->ts.t[k];
        if (t->type == TK_EOL || t->type == TK_SEMI)
        {
            if (k < c->pos)
            {
                break;
            }
            else
            {
                continue;
            }
        }
        if (t->type != TK_ID)
        {
            continue;
        }
        symkey(t->text, key);
        if (strcmp(key, s->name))
        {
            continue;
        }
        s->dline = t->line - t->extra; /* the line in the file, as the messages (diag_range) */
        s->dcol = t->col + 1;
        s->dend = (t->ecol > t->col ? t->ecol : t->col + (int)strlen(t->text)) + 1;
        return;
    }
}

static void flag_ref(C *c, const char *name);

static int add_sym(C *c, const char *name, int kind)
{
    if (c->nsym == c->capsym)
    {
        int nc = c->capsym ? c->capsym * 2 : 64;
        Sym *g = (Sym *)grow_block(c->sym, (size_t)nc * sizeof(Sym));
        if (!g)
        {
            /* out of memory: the last name stands in for the new one (npl_compile_ex gives c->sym room for 64 names
             * first, so there is one); the compile is thrown away, see s_oom */
            return c->nsym - 1;
        }
        c->sym = g;
        c->capsym = nc;
    }
    Sym *s = &c->sym[c->nsym];
    memset(s, 0, sizeof *s);
    symkey(name, s->name);
    s->kind = kind;
    s->words = 1;
    s->base = -1;
    sym_place(c, s);
    if (kind == SK_LABEL || kind == SK_ENTRY)
    {
        /* a jump target or entry name enters the table undefined, and an undefined name is true for @LIB (measured:
         * LX01 CALL ZZ, LY10 GO LL, LX03 SUBR S) */
        flag_ref(c, name);
    }
    return c->nsym++;
}

/* The next record of the editor's symbol list. When memory is out the caller gets a scratch record that is
 * never handed on (the compile is thrown away, see s_oom). */
static npl_sym *srec_slot(C *c)
{
    static npl_sym scratch;
    npl_sym *r;
    if (c->nsrec == c->capsrec)
    {
        int nc = c->capsrec ? c->capsrec * 2 : 64;
        npl_sym *g = (npl_sym *)grow_block(c->srec, (size_t)nc * sizeof *c->srec);
        if (!g)
        {
            memset(&scratch, 0, sizeof scratch);
            return &scratch;
        }
        c->srec = g;
        c->capsrec = nc;
    }
    r = &c->srec[c->nsrec++];
    memset(r, 0, sizeof *r);
    return r;
}

/* The record for the editor of a name that dies (RBUS) or is left at the end of the text. */
static void srec_push(C *c, const Sym *s)
{
    npl_sym *r;
    int kind;
    if (!s->name[0])
    {
        return;
    }
    if (s->kind == SK_VAR)
    {
        kind = s->attr == AT_DISP ? NPL_SYM_FIELD : NPL_SYM_VAR;
    }
    else if (s->kind == SK_CONST)
    {
        kind = NPL_SYM_SYMBOL;
    }
    else if (s->kind == SK_LABEL)
    {
        kind = NPL_SYM_LABEL;
    }
    else if (s->kind == SK_ENTRY)
    {
        kind = NPL_SYM_ENTRY;
    }
    else
    {
        return;
    }
    r = srec_slot(c);
    memset(r, 0, sizeof *r);
    r->kind = kind;
    snprintf(r->name, sizeof r->name, "%s", s->name);
    r->line = s->dline;
    r->col = s->dcol;
    r->end_col = s->dend;
    r->words = s->words;
    r->is_array = s->isarr;
    r->is_pointer = s->isptr;
    r->defined = s->defined;
    r->value = s->val;
    snprintf(r->routine, sizeof r->routine, "%s", s->routine);
}

/* ---------------------------------------------------------------- output */
static void note_lines(C *c, size_t count)
{
    while (count--)
    {
        if (c->nl == c->capl)
        {
            size_t ncap = c->capl ? c->capl * 2 : 1024;
            int *g = (int *)grow_block(c->lmap, ncap * sizeof(int));
            if (!g)
            {
                return; /* out of memory: the rest of the line map is not kept */
            }
            c->lmap = g;
            c->capl = ncap;
        }
        c->lmap[c->nl++] = c->curline;
    }
}

static void out_line(C *c, const char *s)
{
    c->last_instr = 0;
    note_lines(c, 1);
    buf_str(&c->mac, s);
    buf_str(&c->mac, "\n");
}

/* A fixed-column line image: the columns of a MAC line as the real compiler writes it (text-format.md).
 *   0 mnemonic, 4 the X field (",X"), 6 the indirect field (" I") or a source register ("SA"), 8 the B field (",B"),
 *   10 a destination register ("DA") or a condition, 13 the literal mark "(", 14 the operand */
enum
{
    COL_MN = 0,
    COL_X = 4,
    COL_I = 6,
    COL_B = 8,
    COL_CC = 10,
    COL_PAREN = 13,
    COL_ARG = 14
};
typedef struct
{
    char b[80];
} Img;
static void img_clear(Img *m)
{
    memset(m->b, ' ', sizeof m->b);
    m->b[79] = 0;
}
static void img_put(Img *m, int col, const char *s)
{
    for (int i = 0; s[i] && col + i < 78; i++)
    {
        m->b[col + i] = s[i];
    }
}
static void img_out(C *c, Img *m)
{
    int e = 78;
    while (e > 0 && m->b[e - 1] == ' ')
    {
        e--;
    }
    m->b[e] = 0;
    out_line(c, m->b);
    c->last_instr = 1;
}

static void octal(char *dst, long v)
{
    snprintf(dst, FIELD_CAP, "%lo", (unsigned long)(v & 0xFFFF));
}

static int small(long v)
{
    long s = v;
    if (s > 32767)
    {
        s -= 65536;
    }
    return s >= -128 && s <= 127;
}

/* the compiler's own labels are numbered in octal: ,0007 then ,0010 (measured: P13) */
static void labname(char *dst, int n)
{
    snprintf(dst, FIELD_CAP, ",%04o", (unsigned)n & 0xFFFFu);
} /* a label number is 16 bits, so at most 6 digits */

static int newgen(C *c)
{
    int n = ++c->nlab;
    if (c->ngen < MAXKILL)
    {
        c->genlabs[c->ngen++] = n;
    }
    return n;
}

static void print_gen_label(C *c, int n)
{
    char nm[16], ln[40];
    labname(nm, n);
    snprintf(ln, sizeof ln, "              %s=*", nm);
    out_line(c, ln);
}

/* ---------------------------------------------------------------- errors */
/* kind: 0 "ERROR, <text>", 1 "ERROR IN <text>", 2 "ERROR, ILL. <text>" ; elem: name shown as "  -ELEM-" or NULL */
static void blank_mac(C *c)
{
    out_line(c, "");
}

/* ---------------------------------------------------------------- the error table and the central console handler */
/* ONE table holds every message the compiler can give: its fixed code, the text of the real compiler (NPL-1896D) and the
 * plain modern text. The compiler raises an error by its enum E_..., which is the index into the table; nothing looks a
 * message up by its text. The result carries the code (NPL001 ...), where the compiler found the fault and how bad it is;
 * an editor, a test or a log works from the code, and the two texts are written from the table.
 * kind: 0 "ERROR, <text>", 1 "ERROR IN <text>", 2 "ERROR, ILL. <text>" (the texts are in the binary at 5915..592D and the
 * subjects after each call of the reporter; measured in the probes named at each use).
 * The plain texts are written from what the real compiler does (probes and the code of NPL-1896D). */
enum
{
    E_STATEMENT,
    E_ELEM,
    E_DECL,
    E_DATA_EXPR,
    E_DOUBLE_DEF,
    E_JUMP,
    E_EXPR,
    E_RELATION,
    E_OPERATION,
    E_ELSE_FI_OD,
    E_ELSE_FI,
    E_WHILE,
    E_DISP,
    E_FOR,
    E_ELEMENT,
    E_NO_FI_OD,
    E_NO_PAREN,
    E_OD_NESTING,
    E_IF_COND,
    E_WHILE_COND,
    E_LIB_COND,
    E_BUFFER_FULL,
    E_COUNT
};
static const struct
{
    int kind;
    const char *text;
    const char *code;
    const char *plain;
} ERR[E_COUNT] = {
    [E_STATEMENT] = {2, "STATEMENT", "NPL001", "this is not a statement NPL understands here"},
    [E_ELEM] = {2, "ELEM", "NPL002", "unknown name or element used here"},
    [E_DECL] = {1, "DECL", "NPL003", "invalid declaration"},
    [E_DATA_EXPR] = {1, "DATA EXPR", "NPL004", "invalid expression in a data or initial value"},
    [E_DOUBLE_DEF] = {0, "DOUBLE DEF", "NPL005", "the name is defined twice"},
    [E_JUMP] = {1, "JUMP", "NPL006", "invalid jump target"},
    [E_EXPR] = {1, "EXPR.", "NPL007", "invalid expression"},
    [E_RELATION] = {2, "RELATION", "NPL008", "invalid comparison in a condition"},
    [E_OPERATION] = {2, "OPERATION", "NPL009", "this operation cannot be done with this operand"},
    [E_ELSE_FI_OD] = {2, "ELSE/FI/OD", "NPL010", "ELSE, FI or OD with no IF or DO open"},
    [E_ELSE_FI] = {1, "ELSE/FI", "NPL011", "ELSE or FI does not match the construct that is open"},
    [E_WHILE] = {2, "WHILE", "NPL012", "WHILE with no DO or FOR open"},
    [E_DISP] = {2, "DISP", "NPL013", "DISP needs a constant value"},
    [E_FOR] = {1, "FOR", "NPL014", "invalid FOR statement"},
    [E_ELEMENT] = {1, "ELEMENT", "NPL015", "invalid element"},
    [E_NO_FI_OD] = {0, "NO FI/OD", "NPL016",
                    "an IF or DO is still open at the end of the routine (FI or OD is missing)"},
    [E_NO_PAREN] = {0, "NO )", "NPL017", "a right parenthesis is missing"},
    [E_OD_NESTING] = {2, "OD (IMPROPER IF-FI/DO-OD NESTING)", "NPL018",
                      "OD does not close a DO or FOR: an IF or ELSE is still open"},
    [E_IF_COND] = {1, "IF", "NPL019", "invalid condition in the IF statement"},
    [E_WHILE_COND] = {1, "WHILE", "NPL020", "invalid condition in the WHILE statement"},
    [E_LIB_COND] = {2, "CONDITION", "NPL021", "invalid condition in the @LIB command"},
    [E_BUFFER_FULL] = {0, "BUFFER FULL", "NPL024",
                       "the statement is longer than the 128 bytes the compiler keeps for it (see "
                       "docs/npl/diagnostics.md)"},
};
/* The two messages that are not errors of a statement have codes of their own, written by console_toolong and console_eof. */
#define CODE_TOO_LONG    "NPL022"
#define CODE_EOF         "NPL023"
#define CLASSIC_TOO_LONG "***** TOO LONG INPUT LINE"
#define CLASSIC_EOF      "END OF FILE"
#define PLAIN_TOO_LONG   "input line longer than 127 characters: the rest of the line is not read"
#define PLAIN_EOF "the file ended inside text skipped by a false @LIB or inside an @MAC block"
/* A SUBR name that is a word of MAC is entered with a comma in front and cut to five characters, and the compiler says so
 * (measured: probes MW08, MW11-MW20); a warning, not counted in ERRORS DETECTED. */
#define CODE_ENTRY    "NPL025"
#define CLASSIC_ENTRY "WARNING: SUBROUTINE ENTRYPOINT CHANGED TO"
/* A number of more than 16 bits. The real compiler keeps the low 16 bits and says nothing (measured: NW01, NW03, NW04 and the
 * OV probes), so this is NOT a message of the real compiler: it goes to the editor only (npl_diag records, --lsp, json),
 * never to the console text, the listing or the MAC text, and it does not count as an error. */
#define CODE_WIDE  "NPL026"
#define PLAIN_WIDE "the number does not fit in 16 bits: only its low 16 bits are kept (the real compiler says nothing)"
#define PLAIN_ENTRY                                                                                \
    "the SUBR name is also a MAC word: the entry point gets a comma in front and is cut to five "  \
    "characters"

/* The text of the real compiler for an error code, without the line number and the element: "ERROR, ILL. STATEMENT". */
static void classic_text(int code, char *out, size_t n)
{
    snprintf(out, n, "%s%s",
             ERR[code].kind == 1   ? "ERROR IN "
             : ERR[code].kind == 2 ? "ERROR, ILL. "
                                   : "ERROR, ",
             ERR[code].text);
}

/* The table for a tool (npl --list-errors, the editor extension, the documentation): entry i, 0 <= i < npl_error_count(). */
size_t npl_error_count(void)
{
    return (size_t)E_COUNT + 4;
} /* the table, TOO LONG INPUT LINE, END OF FILE, the entry warning, the 16-bit number warning */
void npl_error_info_at(size_t i, npl_error_info *out)
{
    memset(out, 0, sizeof *out);
    /* NPL001..NPL021 are the table, NPL022 and NPL023 the two console messages, NPL024 the last statement error (BUFFER FULL,
     * the last entry of the enum), NPL025 the entry point warning, so the codes run in order */
    if (i < (size_t)E_BUFFER_FULL)
    {
        out->code = ERR[i].code;
        classic_text((int)i, out->classic, sizeof out->classic);
        out->plain = ERR[i].plain;
    }
    else if (i == (size_t)E_BUFFER_FULL)
    {
        out->code = CODE_TOO_LONG;
        snprintf(out->classic, sizeof out->classic, "%s", CLASSIC_TOO_LONG);
        out->plain = PLAIN_TOO_LONG;
    }
    else if (i == (size_t)E_BUFFER_FULL + 1)
    {
        out->code = CODE_EOF;
        snprintf(out->classic, sizeof out->classic, "%s", CLASSIC_EOF);
        out->plain = PLAIN_EOF;
    }
    else if (i == (size_t)E_BUFFER_FULL + 2)
    {
        out->code = ERR[E_BUFFER_FULL].code;
        classic_text(E_BUFFER_FULL, out->classic, sizeof out->classic);
        out->plain = ERR[E_BUFFER_FULL].plain;
    }
    else if (i == (size_t)E_BUFFER_FULL + 3)
    {
        out->code = CODE_ENTRY;
        snprintf(out->classic, sizeof out->classic, "%s", CLASSIC_ENTRY);
        out->plain = PLAIN_ENTRY;
    }
    else if (i == (size_t)E_BUFFER_FULL + 4)
    {
        out->code = CODE_WIDE;
        snprintf(out->classic, sizeof out->classic, "%s", "(none: the real compiler says nothing)");
        out->plain = PLAIN_WIDE;
    }
}

/* ---------------------------------------------------------------- editor metadata (npl --grammar) */
/* A JSON string with the quotes, for the grammar text below (the words are plain 7-bit ASCII, but a backslash is in
 * the operators). */
static void grammar_string(Buf *b, const char *s)
{
    buf_str(b, "\"");
    for (; *s; s++)
    {
        if (*s == '"' || *s == '\\')
        {
            buf_add(b, "\\", 1);
        }
        buf_add(b, s, 1);
    }
    buf_str(b, "\"");
}

/* Everything the compiler knows about the words of NPL, as one JSON text, from the compiler's own tables: the reserved
 * words with their class, the registers, the operators, the @ commands, the words of MAC (a name that is one of them
 * gets a comma in the text), the messages. The editor colouring is made from this (D6 of docs/plan-npl-mac-editor.md),
 * so it cannot drift from what the compiler reads. The caller frees the text. */
char *npl_grammar_json(void)
{
    static const char *const class_name[] = {"", "type", "declaration", "control", "operator"};
    Buf b = {NULL, 0, 0};
    char num[32];

    buf_str(&b, "{\n  \"language\": \"npl\",\n");
    /* canon5: a name is its first five characters; a reserved word of five letters therefore also matches every
     * longer name that starts with it (INTEGER is INTEG), a shorter one only the whole name. */
    buf_str(&b, "  \"nameLetters\": 5,\n  \"comment\": \"%\",\n  \"commandChar\": \"@\",\n  "
                "\"macLineChar\": \"*\",\n");
    buf_str(&b, "  \"words\": [");
    for (int i = 0; WORDS[i].n; i++)
    {
        buf_str(&b, i ? ",\n    " : "\n    ");
        buf_str(&b, "{\"text\": ");
        grammar_string(&b, WORDS[i].n);
        buf_str(&b, ", \"class\": ");
        grammar_string(&b, class_name[WORD_CLASS[WORDS[i].w]]);
        buf_str(&b, "}");
    }
    buf_str(&b, "\n  ],\n  \"registers\": [");
    for (int r = R_A; r <= R_M; r++)
    {
        buf_str(&b, r > R_A ? ", " : "");
        grammar_string(&b, REGNAME[r]);
    }
    buf_str(&b, "],\n  \"operators\": [");
    for (int o = 0; OPS[o]; o++)
    {
        buf_str(&b, o ? ", " : "");
        grammar_string(&b, OPS[o]);
    }
    buf_str(&b, "],\n  \"commands\": [");
    for (int i = 0; COMMANDS[i].n; i++)
    {
        buf_str(&b, i ? ", " : "");
        buf_str(&b, "{\"text\": ");
        grammar_string(&b, COMMANDS[i].n);
        snprintf(num, sizeof num, ", \"letters\": %d}", COMMANDS[i].letters);
        buf_str(&b, num);
    }
    buf_str(&b, "],\n  \"macWords\": [");
    for (int i = 0; MACWORDS[i]; i++)
    {
        buf_str(&b, i ? ", " : "");
        grammar_string(&b, MACWORDS[i]);
    }
    buf_str(&b, "],\n  \"messages\": [");
    for (size_t i = 0; i < npl_error_count(); i++)
    {
        npl_error_info e;
        npl_error_info_at(i, &e);
        buf_str(&b, i ? ",\n    " : "\n    ");
        buf_str(&b, "{\"code\": ");
        grammar_string(&b, e.code);
        buf_str(&b, ", \"classic\": ");
        grammar_string(&b, e.classic);
        buf_str(&b, ", \"plain\": ");
        grammar_string(&b, e.plain);
        buf_str(&b, "}");
    }
    buf_str(&b, "\n  ]\n}\n");
    return b.p;
}

static const char *const GRAMMAR_CLASS[] = {"", "type", "declaration", "control", "operator"};

char *npl_tokens_json(const char *src, size_t len)
{
    Toks ts = {0};
    Buf b = {NULL, 0, 0};
    char num[96];
    int first = 1;
    lex_source(src, len, &ts);
    buf_str(&b, "[");
    for (int i = 0; i < ts.n; i++)
    {
        const Tok *t = &ts.t[i];
        const char *cls = NULL;
        char cbuf[32];
        int end = t->ecol;
        switch (t->type)
        {
        case TK_ID:
        {
            int w = word_of(t->text);
            if (reg_of(t->text))
            {
                cls = "register";
            }
            else if (w != W_NONE)
            {
                snprintf(cbuf, sizeof cbuf, "word:%s", GRAMMAR_CLASS[WORD_CLASS[w]]);
                cls = cbuf;
            }
            else
            {
                cls = "name";
            }
            if (end <= t->col)
            {
                end = t->col + (int)strlen(t->text);
            }
            break;
        }
        case TK_NUM:
            cls = "number";
            if (end <= t->col)
            {
                end = t->col + (t->cost > 0 ? t->cost - 1 : 1);
            }
            break;
        case TK_FLOAT:
            cls = "float";
            break;
        case TK_OP:
            cls = "operator";
            if (end <= t->col)
            {
                end = t->col + (int)strlen(t->text);
            }
            break;
        case TK_QUOTE:
            cls = "quote";
            break;
        case TK_STR:
            cls = t->line >= 0 && i > 0 && ts.t[i - 1].type == TK_CMD ? "commandArg" : "string";
            break;
        case TK_CMD:
            cls = "command";
            break;
        case TK_STAR:
            cls = "mac";
            break;
        default:
            break;
        }
        if (cls == NULL)
        {
            continue;
        }
        snprintf(num, sizeof num,
                 "%s{\"line\":%d,\"col\":%d,\"end\":%d,\"class\":", first ? "\n" : ",\n", t->src_line,
                 t->col, end);
        buf_str(&b, num);
        grammar_string(&b, cls);
        buf_str(&b, "}");
        first = 0;
    }
    buf_str(&b, "\n]\n");
    for (int i = 0; i < ts.n; i++)
    {
        free(ts.t[i].big);
        free(ts.t[i].ev);
    }
    free(ts.t);
    return b.p;
}
size_t npl_word_count(void)
{
    size_t n = 0;
    while (WORDS[n].n)
    {
        n++;
    }
    return n;
}
void npl_word_at(size_t i, npl_word *out)
{
    /* the table keeps the first five letters; the editor offers the word as it is written */
    static const struct
    {
        const char *cut, *full;
    } FULL[] = {{"INTEG", "INTEGER"}, {"DOUBL", "DOUBLE"}, {"TRIPL", "TRIPLE"},
                {"POINT", "POINTER"}, {"SYMBO", "SYMBOL"}, {NULL, NULL}};
    out->text = WORDS[i].n;
    for (int k = 0; FULL[k].cut; k++)
    {
        if (!strcmp(WORDS[i].n, FULL[k].cut))
        {
            out->text = FULL[k].full;
        }
    }
    out->cls = GRAMMAR_CLASS[WORD_CLASS[WORDS[i].w]];
}
size_t npl_register_count(void)
{
    return (size_t)(R_M - R_A + 1);
}
const char *npl_register_at(size_t i)
{
    return REGNAME[R_A + (int)i];
}
int npl_is_mac_word(const char *name)
{
    return is_macword(name);
}

static void report(C *c, int code, const char *elem, const Tok *at, int line, int statement_level);
/* An error found at token `at`: the line of the console text is the line of that token plus one (the compiler has read
 * ahead, measured throughout the probes), and the position in the record is the token itself. */
/* The line of the end of the statement the token is in: a ; or the end of a line. Under @ICR a statement may run over several
 * lines, and the compiler has read all of it when it finds the fault (measured: probes Y444.., J1..J8, L1, L2, L4). */
static int stmt_end_line(const C *c, const Tok *at)
{
    const Tok *end = c->ts.t + c->ts.n;
    const Tok *e = at;
    if (at < c->ts.t || at >= end)
    {
        return at->line;
    }
    /* the compiler fills its buffer up to a ; the end of a line or a comma (see buffer_full), so the line is that of the first */
    while (e < end && e->type != TK_SEMI && e->type != TK_EOL && e->type != TK_EOF &&
           e->type != TK_CMD && !(e->type == TK_OP && e->text[0] == ',' && !e->text[1]))
    {
        e++;
    }
    /* a command line (and the @EOF the oracle puts at the end) ends the fill at the start of its line: the statement ends on the
     * line before it (measured: unit U38, probes P245..P251) */
    if (e < end && (e->type == TK_CMD || e->type == TK_EOF) && e > at)
    {
        return (e - 1)->line;
    }
    return e < end ? e->line : at->line;
}
static void error_at(C *c, int code, const char *elem, const Tok *at)
{
    report(c, code, elem, at, stmt_end_line(c, at) + 1, 1);
}

/* The error of an expression, in the context that was open when it was found: the condition of an IF or a WHILE, a data
 * expression, or a plain expression. */
static int ctx_error(const char *word)
{
    if (word && !strcmp(word, "IF"))
    {
        return E_IF_COND;
    }
    if (word && !strcmp(word, "WHILE"))
    {
        return E_WHILE_COND;
    }
    if (word && !strcmp(word, "DATA EXPR"))
    {
        return E_DATA_EXPR;
    }
    return E_EXPR;
}

static void diag_add(C *c, const npl_diag *d)
{
    if (c->ndg == c->capdg)
    {
        int nc = c->capdg ? c->capdg * 2 : 16;
        npl_diag *g = (npl_diag *)grow_block(c->dg, (size_t)nc * sizeof(npl_diag));
        if (!g)
        {
            return; /* out of memory: this message is not kept */
        }
        c->dg = g;
        c->capdg = nc;
    }
    c->dg[c->ndg++] = *d;
}

/* The range of a message: from the token the compiler blames to the end of its statement. Lines and columns are 1-based;
 * end_col is one past the last character, or 0 for "to the end of the line". */
static void diag_range(const C *c, const Tok *at, npl_diag *d)
{
    const Tok *e = at, *end = c->ts.t + c->ts.n;
    d->line = at->line;
    d->col = at->col + 1;
    if (at >= c->ts.t && at < end)
    {
        /* the line in the file, for the editor and the tools; the console text counts the leftover of a line of 128 or
         * more characters as a line of its own (U21) and has its own numbers */
        d->line = at->line - at->extra;
    }
    if (at < c->ts.t || at >= end)
    { /* a token made up for a line inside a @MAC block */
        d->end_line = at->line;
        d->end_col = 0;
        return;
    }
    while (e + 1 < end && e[1].type != TK_SEMI && e[1].type != TK_EOL && e[1].type != TK_EOF)
    {
        e++;
    }
    d->end_line = e->line - e->extra;
    d->end_col = e->ecol < 0 ? 0 : e->ecol + 1;
}

/* The modern text: one line, file:line:col: severity: plain words [code; NPL-1896D: the real text]. */
static void diag_text_modern(C *c, const npl_diag *d)
{
    char msg[640], who[96] = "";
    const char *sev = d->severity == NPL_DIAG_ERROR     ? "error"
                      : d->severity == NPL_DIAG_WARNING ? "warning"
                                                        : "note";
    if (d->routine[0])
    {
        snprintf(who, sizeof who, " (in routine %s)", d->routine);
    }
    if (d->element[0])
    {
        snprintf(msg, sizeof msg, "%s:%d:%d: %s: %s: '%s'%s [%s; NPL-1896D: %s]\n",
                 c->fname ? c->fname : "<input>", d->line, d->col, sev, d->message, d->element, who,
                 d->code, d->classic);
    }
    else
    {
        snprintf(msg, sizeof msg, "%s:%d:%d: %s: %s%s [%s; NPL-1896D: %s]\n",
                 c->fname ? c->fname : "<input>", d->line, d->col, sev, d->message, who, d->code,
                 d->classic);
    }
    buf_str(&c->diag, msg);
}

static void listing_add(C *c, int line, const char *text, int raw);

static void console_toolong(C *c, const Tok *at)
{
    npl_diag d;
    memset(&d, 0, sizeof d);
    d.severity = NPL_DIAG_WARNING;
    snprintf(d.code, sizeof d.code, "%s", CODE_TOO_LONG);
    snprintf(d.message, sizeof d.message, "%s", PLAIN_TOO_LONG);
    snprintf(d.classic, sizeof d.classic, "%s", CLASSIC_TOO_LONG);
    snprintf(d.routine, sizeof d.routine, "%s", c->subr);
    d.line = d.end_line = at->line;
    d.col = 128; /* the real compiler reads 127 characters of a line */
    d.end_col = 0;
    diag_add(c, &d);
    if (!c->in_mac_event)
    {
        listing_add(c, at->line + 1, CLASSIC_TOO_LONG,
                    4); /* the listing has it under the cut line (BF probes) */
    }
    if (c->modern)
    {
        diag_text_modern(c, &d);
    }
    else
    {
        /* no empty line in front of this one (measured: F05); as the first message inside a SUBR it stands after 14
         * blanks (Y163..Y168); no empty line goes into the text (Y165) */
        if (!c->console_dirty && c->in_subr && c->last_simple && !c->in_mac_event)
        {
            buf_str(&c->diag, "              ");
        }
        buf_str(&c->diag, CLASSIC_TOO_LONG "\n\n");
    }
    c->console_dirty = 1;
}

static void console_eof(C *c)
{
    npl_diag d;
    memset(&d, 0, sizeof d);
    d.severity = NPL_DIAG_NOTE;
    snprintf(d.code, sizeof d.code, "%s", CODE_EOF);
    snprintf(d.message, sizeof d.message, "%s", PLAIN_EOF);
    snprintf(d.classic, sizeof d.classic, "%s", CLASSIC_EOF);
    d.line = d.end_line = c->ts.n > 0 ? c->ts.t[c->ts.n - 1].line - c->ts.t[c->ts.n - 1].extra : 1;
    d.col = 1;
    diag_add(c, &d);
    if (c->modern)
    {
        diag_text_modern(c, &d);
    }
    else
    {
        buf_str(&c->diag, c->errors ? CLASSIC_EOF "\n\n@EOF;\n" : CLASSIC_EOF "\n\n\n@EOF;\n");
    }
}

static void listing_add(C *c, int line, const char *text, int raw);

/* WARNING: SUBROUTINE ENTRYPOINT CHANGED TO ,MCDE for a SUBR name that is a MAC word (name: the comma form). On the console a
 * blank, the text and an empty line, with no empty line in front even as the first message (MW11, MW17); in the listing
 * after the SUBR line (MW16, MW17, MW20). */
static void console_entry(C *c, const char *name, const Tok *at)
{
    npl_diag d;
    char ln[96];
    memset(&d, 0, sizeof d);
    d.severity = NPL_DIAG_WARNING;
    snprintf(d.code, sizeof d.code, "%s", CODE_ENTRY);
    snprintf(d.message, sizeof d.message, "%s", PLAIN_ENTRY);
    snprintf(d.classic, sizeof d.classic, "%s %s", CLASSIC_ENTRY, name);
    snprintf(d.element, sizeof d.element, "%s", name);
    snprintf(d.routine, sizeof d.routine, "%s", name);
    d.line = d.end_line = at->line - at->extra; /* the line in the file (diag_range) */
    d.col = at->col + 1;
    d.end_col = at->ecol < 0 ? 0 : at->ecol + 1;
    diag_add(c, &d);
    snprintf(ln, sizeof ln, "***** %s %s", CLASSIC_ENTRY, name);
    listing_add(c, at->line + 1, ln, 2);
    if (c->modern)
    {
        diag_text_modern(c, &d);
    }
    else
    {
        snprintf(ln, sizeof ln, " %s %s\n\n", CLASSIC_ENTRY, name);
        buf_str(&c->diag, ln);
    }
    c->console_dirty = 1;
}

/* NPL026 for every number token of more than 16 bits: a record for the editor only, no console text, no listing line. */
static void warn_wide_numbers(C *c)
{
    for (int i = 0; i < c->ts.n; i++)
    {
        const Tok *t = &c->ts.t[i];
        npl_diag d;
        if (t->type != TK_NUM || !t->wide)
        {
            continue;
        }
        memset(&d, 0, sizeof d);
        d.severity = NPL_DIAG_WARNING;
        snprintf(d.code, sizeof d.code, "%s", CODE_WIDE);
        snprintf(d.message, sizeof d.message, "%s", PLAIN_WIDE);
        snprintf(d.classic, sizeof d.classic, "%s", "(none)");
        snprintf(d.routine, sizeof d.routine, "%s", c->subr);
        d.line = d.end_line = t->line - t->extra; /* the line in the file (diag_range) */
        d.col = t->col + 1;
        d.end_col = t->ecol < 0 ? 0 : t->ecol + 1;
        diag_add(c, &d);
    }
}

static void console_end(C *c)
{
    char ln[64];
    if (c->modern)
    {
        snprintf(ln, sizeof ln, "%d error%s\n", c->errors, c->errors == 1 ? "" : "s");
        buf_str(&c->diag, ln);
        return;
    }
    buf_str(&c->diag, "- END OF COMPILATION\n");
    /* the count is printed in octal like every number of the compiler (measured: the counts of 44 units are the
     * octal form of the number of messages; the "TOO LONG INPUT LINE" message is not counted) */
    snprintf(ln, sizeof ln, "%o ERRORS DETECTED\n", (unsigned)c->errors);
    buf_str(&c->diag, ln);
}

/* The one place where an error of a statement is written, for every code of the table. `at` is the token the compiler
 * blames; `line` is the number the console text of the real compiler shows. */
/* one entry of the listing beyond the source lines: a message (raw 0) or a line of its own (raw 1), with the line counter
 * of the compiler when it was written */
static void listing_add(C *c, int line, const char *text, int raw)
{
    if (c->nlst == c->caplst)
    {
        int nc = c->caplst ? c->caplst * 2 : 32;
        int *g_line = (int *)grow_block(c->lst_line, (size_t)nc * sizeof *c->lst_line);
        if (g_line)
        {
            c->lst_line =
                g_line; /* a block that grew has moved: keep it, it is big enough for the old count too */
        }
        char (*g_text)[128] =
            (char (*)[128])grow_block(c->lst_text, (size_t)nc * sizeof *c->lst_text);
        if (g_text)
        {
            c->lst_text = g_text;
        }
        int *g_raw = (int *)grow_block(c->lst_raw, (size_t)nc * sizeof *c->lst_raw);
        if (g_raw)
        {
            c->lst_raw = g_raw;
        }
        if (!g_line || !g_text || !g_raw)
        {
            return; /* out of memory: this entry is not kept */
        }
        c->caplst = nc;
    }
    c->lst_line[c->nlst] = line;
    snprintf(c->lst_text[c->nlst], sizeof c->lst_text[0], "%s", text);
    c->lst_raw[c->nlst] = raw;
    c->nlst++;
}

static void report(C *c, int code, const char *elem, const Tok *at, int line, int statement_level)
{
    char hdr[96], msg[256], ctext[96];
    npl_diag d;
    /* the quote reader has written its own error for this statement: the one the statement code would write is the same fault seen
     * twice, and the real compiler writes one */
    if (c->quiet_next)
    {
        c->quiet_next = 0;
        return;
    }
    if (elem && !elem[0])
    {
        elem = NULL; /* no name read in this statement: the message has none */
    }
    char spelled[8];
    if (elem && elem[0] != ',' && is_macword(elem))
    {
        /* a name the assembler also knows is held with a comma in front, and the message shows it so (-,IF-: measured P1 P5 P12;
         * -,MCDE- for MCDEF: measured MW05 MW10, the name kept to five characters as in symkey) */
        snprintf(spelled, sizeof spelled, ",%.4s", elem);
        elem = spelled;
    }
    const char *mid = ERR[code].kind == 1   ? " ERROR IN "
                      : ERR[code].kind == 2 ? " ERROR, ILL. "
                                            : " ERROR, ";
    const char *text = ERR[code].text;
    c->errors++;
    c->last_err_expr = code == E_EXPR;
    if (!c->subr[0] && c->lastlabel >= 0)
    {
        /* no SUBR yet, but a label made outside one (after a refused statement): L1+2 ERROR (measured: GL09) */
        snprintf(hdr, sizeof hdr, "%s+%o", c->lastlabel_name,
                 (unsigned)(line - 1 - c->lastlabel_line));
    }
    else if (c->subr[0])
    { /* the SUBR name and the last label stay after RBUS (measured: Q11, Q12) */
        if (c->lastlabel >= 0)
        {
            /* lines since the label (measured: N26 L1+1, N27 L1+3) */
            snprintf(hdr, sizeof hdr, "%s+%o IN %s", c->lastlabel_name,
                     (unsigned)(line - 1 - c->lastlabel_line),
                     c->subr); /* octal, like every number the compiler prints (measured: U03) */
        }
        else
        {
            snprintf(hdr, sizeof hdr, "%o IN %s", (unsigned)line, c->subr);
        }
    }
    else
    {
        snprintf(hdr, sizeof hdr, "%o", (unsigned)line);
    }
    if (elem)
    {
        snprintf(msg, sizeof msg, "%s%s%s%s-%s-", hdr, mid, text,
                 code == E_DATA_EXPR ? "   " : "  ",
                 elem); /* DATA EXPR has three blanks (measured: U44) */
    }
    else
    {
        snprintf(msg, sizeof msg, "%s%s%s", hdr, mid, text);
    }
    {
        /* the listing has the message without its place: ***** ERROR IN DECL  -R- (measured: Y676, Y693, U44) */
        char lt[128];
        snprintf(lt, sizeof lt, "*****%s", msg + strlen(hdr));
        listing_add(c, line, lt, 0);
    }
    memset(&d, 0, sizeof d);
    d.severity = NPL_DIAG_ERROR;
    snprintf(d.code, sizeof d.code, "%s", ERR[code].code);
    snprintf(d.message, sizeof d.message, "%s", ERR[code].plain);
    classic_text(code, ctext, sizeof ctext);
    if (elem)
    {
        snprintf(d.classic, sizeof d.classic, "%s  -%s-", ctext, elem);
    }
    else
    {
        snprintf(d.classic, sizeof d.classic, "%s", ctext);
    }
    snprintf(d.routine, sizeof d.routine, "%s", c->subr);
    if (elem)
    {
        snprintf(d.element, sizeof d.element, "%s", elem);
    }
    if (at)
    {
        diag_range(c, at, &d);
    }
    else
    {
        d.line = d.end_line = line > 1 ? line - 1 : 1;
        d.col = 1;
    }
    diag_add(c, &d);
    if (c->modern)
    {
        diag_text_modern(c, &d);
    }
    else
    {
        /* the empty line before the first message: not after an RBUS (measured: X03, X08, Q11, Q12) */
        if (statement_level && !c->console_dirty && (c->in_subr || !c->subr[0]) &&
            (!c->seen_rbus || c->eof_report || !c->in_subr))
        {
            buf_str(&c->diag, "\n");
        }
        buf_str(&c->diag, msg);
        buf_str(&c->diag, "\n\n");
    }
    c->console_dirty = 1;
    blank_mac(c);
}

/* A command line that an error swallows has no effect: a command is element 0A, carried out by the main loop when it reaches
 * it as a statement (5AFD), and the error reporter throws the statement away first (measured: QC01 QC02 QC05 QC06 QC07 QC09,
 * @MAC and @EOF after a lone " are lost and the line after them is read). Our lexer acts on @MAC, @DEC, @OCT, @ICR and @CR
 * while it reads, so the tokens after the command are read again from the line after it with the modes from before it. */
static void flag_set(C *c, const char *name, int v);

/* A command line that an error loses is still read by the command reader as far as the names of an @LIB: every name in its
 * expression is set, whatever the minus after it says (measured: LQ01 LQ02 LQ05 LR01..LR05, unit J17 line 407). */
static void lost_lib_flags(C *c, const char *text)
{
    const char *p = text;
    while (*p)
    {
        if (isalnum((unsigned char)*p))
        {
            char nm[16];
            int w = 0;
            while (isalnum((unsigned char)*p) && w < 15)
            {
                nm[w++] = *p++;
            }
            nm[w] = 0;
            flag_set(c, nm, 1);
        }
        else
        {
            p++;
        }
    }
}

static void lose_command(C *c)
{
    Tok *k = cur(c);
    if (!strncmp(k->text, "LIB", 3) && c->pos + 1 < c->ts.n && c->ts.t[c->pos + 1].type == TK_STR)
    {
        lost_lib_flags(c, c->ts.t[c->pos + 1].text);
    }
    size_t off = k->next_off;
    int line0 = k->next_line, dec0 = k->lexdec, icr0 = k->lexicr;
    Toks sub = {0};
    sub.extra_lines = k->next_extra;
    for (int q = c->pos; q < c->ts.n; q++)
    {
        free(c->ts.t[q].big);
        free(c->ts.t[q].ev);
    }
    c->ts.n = c->pos;
    lex_source_from(c->src, c->srclen, &sub, off, line0, dec0, icr0);
    for (int q = 0; q < sub.n; q++)
    {
        Tok *d = tok_new(&c->ts, sub.t[q].type, sub.t[q].line);
        *d = sub.t[q];
    }
    c->ts.open_mac = sub.open_mac;
    c->ts.open_cmd = sub.open_cmd;
    c->ts.open_hash = sub.open_hash;
    free(sub.t);
}

/* After an error the rest of the statement is skipped: the error reporter of the binary (5990) reads elements until
 * the ; that ends the statement in its buffer (a line break is a ; unless @ICR is on). Measured: U03 a FI after the
 * error is gone with it; Y276 a label after the error on the same statement is gone too. */
static void skip_stmt(C *c)
{
    /* A list may not go on at the next line outside @ICR: the element after a , at the end of the line is the line end,
     * which the compiler has read, so the error loses the next statement with it, a command line too. A , then ; loses
     * nothing (measured: SL01, SL07..SL11, SL13, SL14, SL17, SL18, SL19, SL22; SL15, SL16 for the ;). */
    if (!c->swallow_next && c->pos > 0 && cur(c)->type == TK_EOL)
    {
        const Tok *pt = &c->ts.t[c->pos - 1];
        if (pt->type == TK_OP && pt->text[0] == ',' && !pt->text[1])
        {
            c->swallow_next = 1;
        }
    }
    if (c->swallow_next)
    {
        /* the error was found on the end of the line, which the compiler had already read: the end is passed here, so the
         * whole next statement is lost (measured: unclosed quote, Q02 R05 R09) */
        Tok *e = cur(c);
        c->swallow_next = 0;
        if (e->type == TK_EOL || e->type == TK_SEMI)
        {
            adv(c);
        }
        /* nothing is left but the end of the file: the swallowed statement was the @EOF line the oracle puts at the end */
        if (cur(c)->type == TK_EOF)
        {
            c->eof_lost = 1;
        }
        /* a MAC line (*...) is one whole statement: it is lost and nothing else with it (N6) */
        if (cur(c)->type == TK_STAR)
        {
            adv(c);
            c->quiet_next = 0;
            c->stmt_over = 1;
            return;
        }
        /* a statement with a character that has no element is still read through the element scanner when it is lost: its
         * ERROR IN ELEMENT is reported, and the line after it is lost as after any ERROR IN ELEMENT (measured: units J01
         * line 655 and J02 line 326, a ] after a lone ") */
        if (cur(c)->type == TK_ELEMERR)
        {
            /* the message names the last name read, which is still the one of the statement whose error lost the line:
             * A:=1" then ] is ERROR IN ELEMENT -A- (measured: QD02; a lone " names none, QD01) */
            snprintf(c->elemerr_name, sizeof c->elemerr_name, "%s", c->dexpr_name);
            c->quiet_next = 0;
            c->stmt_over = 1;
            return;
        }
        /* a command line is lost the same way (QC01..QC09); under @ICR a line end is no statement end, not measured there */
        if (cur(c)->type == TK_CMD && !cur(c)->lost && !cur(c)->lexicr)
        {
            lose_command(c);
            c->quiet_next = 0;
            c->stmt_over = 1;
            return;
        }
    }
    c->quiet_next = 0;
    for (;;)
    {
        Tok *t = cur(c);
        if (t->type == TK_EOL || t->type == TK_EOF)
        {
            if (t->type == TK_EOL)
            {
                c->term_eaten = 1;
            }
            return;
        }
        if (t->type == TK_SEMI)
        {
            c->term_eaten = 1;
            return;
        } /* the next statement is read (measured: U02) */
        adv(c);
    }
}

/* The failing code had read one element past the separator, so the statement after it is in the compiler's statement
 * buffer and is lost with the error: GO; A:=B (Y211), D0; A:=B (Y208), GO at the end of a line (Y210, Y215).
 * The separator is passed and the statement after it skipped; an empty statement after it loses nothing (Y221). */
/* The name an error shows when the compiler blames "the last name it read": the last identifier of the statement before the
 * current element, as the compiler spells it (measured: C6 K3 K4 P12 P15). Empty when the
 * statement has none. */
static void last_name_read(C *c, char out[8])
{
    out[0] = 0;
    for (int k = c->pos - 1; k >= 0; k--)
    {
        Tok *t = &c->ts.t[k];
        if (t->type == TK_EOL || t->type == TK_SEMI || t->type == TK_EOF || t->type == TK_CMD)
        {
            break;
        }
        if (t->type == TK_ID)
        {
            canon5(t->text, out);
            return;
        }
    }
}

/* as last_name_read, but a quote met on the way back counts with the last name its reader looked up (c->dexpr_name) */
static void last_name_read_q(C *c, char out[8])
{
    out[0] = 0;
    for (int k = c->pos - 1; k >= 0; k--)
    {
        Tok *t = &c->ts.t[k];
        if (t->type == TK_EOL || t->type == TK_SEMI || t->type == TK_EOF || t->type == TK_CMD)
        {
            break;
        }
        if (t->type == TK_ID)
        {
            canon5(t->text, out);
            return;
        }
        if (t->type == TK_QUOTE && t->text[0] && c->dexpr_name[0])
        {
            str_set(out, 8, c->dexpr_name);
            return;
        }
    }
}

static void eat_next_stmt(C *c)
{
    Tok *t = cur(c);
    if (t->type != TK_SEMI && t->type != TK_EOL)
    {
        return;
    }
    adv(c);
    /* nothing but the end of the file stands after the name: the statement it reads ahead is the @EOF line the oracle puts
     * at the end, and it is lost (END OF FILE; measured: EO02, EO04, BF04) */
    if (cur(c)->type == TK_EOF)
    {
        c->eof_lost = 1;
    }
    if (cur(c)->type == TK_STAR)
    {
        /* a MAC line (*...) is one whole statement: it is the one lost, the line after it stays (measured: LT15, LT14) */
        adv(c);
        c->quiet_next = 0;
        c->stmt_over = 1;
        return;
    }
    skip_stmt(c);
}

/* ---------------------------------------------------------------- operands */
enum
{
    O_NONE,
    O_REG,
    O_CONST,
    O_ZERO,
    O_VAR,
    O_ARRAY,
    O_ADDR,
    O_PTRSELF,
    O_CHAIN,
    O_FLOAT
};

typedef struct
{
    int kind;
    long val;
    int sym;       /* O_VAR, O_ARRAY, O_PTRSELF, O_CHAIN (the last name) */
    int reg;       /* O_REG; O_CHAIN: the register before the first period */
    char text[96]; /* O_ADDR: data expression text; O_FLOAT: the constant as written after ([ */
    int ix_kind;   /* O_ARRAY: O_REG, O_CONST, O_VAR */
    long ix_val;
    int ix_reg;
    int ix_sym;
    char name[8]; /* the element as written, for error messages */
    int chain[8]; /* O_CHAIN: the symbols after the periods, in order */
    int nchain;
    int prelude_done; /* O_CHAIN from a variable: the load of X has been written */
} Opnd;

static void emit_var(C *c, const char *mn, int si, int indexed_chain, int force_literal_addr);
static void emit_literal(C *c, const char *mn, long v);
static void emit_zero_cmd(C *c, const char *mn, const char *f6, const char *f10, const char *arg);
static void do_gosw(C *c, int reg);
static void emit_lit_addr(C *c, const char *mn, const char *text);

static int tok_is_stmt_end(Tok *t)
{
    return t->type == TK_EOL || t->type == TK_SEMI || t->type == TK_EOF;
}

/* Data expression, as EVAL_DATA_EXPR (0x6510) of NPL-1896D reads it.
 *
 * Each element is put in one of four classes (equal list 0x64F9, class words 0x6502):
 *   0 operator  + - * \            (element codes 47 48 49 6C)
 *   1 constant  a number, or the name of a constant or a DISP field with a value (code 3B)
 *   2 name      any other name: an address for MAC (codes 03 05 04)
 *   3 other     everything else, also a register and the name of a DISP that failed (no value)
 * The state table at 0x65BE (entry 4*state+class) drives it. It starts in state 0 with the operator preset to + and the
 * value 0 (B+0x4F, B+0x50):
 *   s0: operator -> s1 keep it   constant -> s2 apply   name -> s3 write it   other -> error
 *   s1: operator -> error        constant -> s2 apply   name -> s3 write it   other -> error
 *   s2: operator -> s1 keep it   constant -> error      name -> error         other -> end, a constant
 *   s3: operator -> s4 keep it   constant -> error      name -> error         other -> end, an address
 *   s4: operator -> error        constant -> s3 write sign and number   name -> s3 write sign and name   other -> error
 * "apply" (0x656B) does value + v, value - v, value * v (MPY, 16 bits) or value shifted left 8 plus v (SHA 8, ADD).
 * "write it" (0x6585): a value that is not 0 is written first; then the name goes out with its sign, or bare when the
 * value is 0 and the operator is +. The sign (WRITE_DATA_SIGN 0x65A2) is + or -; any other operator is
 * ERROR IN DATA EXPR (0x65B3).
 * ERROR IN DATA EXPR names B-0x30, the last name the compiler looked up. That belongs to the statement, so when the
 * expression itself read no name it is the name read before the expression (c->dexpr_outer for a quote).
 * Before the state machine the first element is tested (0x6518): a floating constant 3D, or - and then one, is written
 * with a [ before it ([1.5, [-1.5) and is the whole expression, a constant of type 3; what follows it is left to the
 * caller (measured: Y677 Y679 Y680 Y693 Y699). Not done: the element 3C there (type 2, from the # forms) and the
 * cross-reference record (0x6679, only when B-0x23 is set). */
static void dexpr_last_name(C *c, Toks *ts, int start)
{
    if (c->dexpr_name[0])
    {
        return;
    }
    /* no name read in the expression: the last one read before it in the statement */
    for (int k = start - 1; k >= 0; k--)
    {
        int ty = ts->t[k].type;
        if (ty == TK_EOL || ty == TK_SEMI || ty == TK_EOF || ty == TK_CMD)
        {
            break;
        }
        if (ty == TK_ID)
        {
            symkey(ts->t[k].text, c->dexpr_name);
            break;
        }
    }
    if (!c->dexpr_name[0] && ts->in_quote)
    {
        str_set(c->dexpr_name, sizeof c->dexpr_name, c->dexpr_outer);
    }
}

static int dexpr(C *c, Toks *ts, int *pi, long *val, char *text, size_t tsz, int *isconst)
{
    static const unsigned char next_state[5][4] = {
        {1, 2, 3, 0}, {0, 2, 3, 0}, {1, 0, 0, 0}, {4, 0, 0, 0}, {0, 3, 3, 0}};
    /* what each table entry does: 0 error, 1 keep the operator, 2 apply the constant, 3 write the name, 4 end constant,
     * 5 end address, 6 write sign and number, 7 write sign and name */
    static const unsigned char action[5][4] = {
        {1, 2, 3, 0}, {0, 2, 3, 0}, {1, 0, 0, 4}, {1, 0, 0, 5}, {0, 6, 7, 0}};
    long acc = 0;
    int op = '+';
    int state = 0;
    char tx[200] = "";
    int start = *pi;
    c->dexpr_name[0] = 0;
    c->dexpr_float = 0;
    {
        int neg = ts->t[*pi].type == TK_OP && !strcmp(ts->t[*pi].text, "-") &&
                  ts->t[*pi + 1].type == TK_FLOAT;
        Tok *f = &ts->t[*pi + neg];
        if (f->type == TK_FLOAT)
        {
            c->dexpr_float = 1;
            *isconst = 0;
            *val = 0;
            if (text && tsz > 0)
            {
                snprintf(text, tsz, "[%s%.80s", neg ? "-" : "", f->text);
            }
            *pi += neg + 1;
            dexpr_last_name(c, ts, start);
            return 0;
        }
    }
    for (;;)
    {
        Tok *t = &ts->t[*pi];
        int cls = 3;
        long v = 0;
        char nm[8] = "";
        if (t->type == TK_OP && (!strcmp(t->text, "+") || !strcmp(t->text, "-") ||
                                 !strcmp(t->text, "*") || !strcmp(t->text, "\\")))
        {
            cls = 0;
        }
        else if (t->type == TK_NUM)
        {
            cls = 1;
            v = t->val;
        }
        else if (t->type == TK_ID)
        {
            int si;
            symkey(t->text, nm);
            str_set(c->dexpr_name, sizeof c->dexpr_name,
                    nm); /* B-0x30: the name has been looked up */
            if (reg_of(t->text))
            {
                cls = 3; /* a register has no value here (measured: X4) */
            }
            else if (word_of(t->text))
            {
                cls = 3; /* a key word is a statement code, it ends the expression (Y234) */
            }
            else
            {
                si = find_sym(c, t->text);
                if (si >= 0 && c->sym[si].kind == SK_CONST)
                {
                    cls = 1;
                    v = c->sym[si].val;
                }
                else if (si >= 0 && c->sym[si].kind == SK_DISP && c->sym[si].novalue)
                {
                    cls = 3; /* Y641, Y602 */
                }
                else if (si >= 0 && c->sym[si].kind == SK_DISP)
                {
                    cls = 1;
                    v = c->sym[si].val;
                }
                else
                {
                    cls = 2; /* a name not seen yet is an address to MAC (measured: U05) */
                }
            }
        }
        int a = action[state][cls];
        size_t l = strlen(tx);
        char b[24];
        switch (a)
        {
        case 0:
            goto fail;
        case 1:
            op = t->text[0];
            break;
        case 2:
            if (op == '+')
            {
                acc += v;
            }
            else if (op == '-')
            {
                acc -= v;
            }
            else if (op == '*')
            {
                acc = (acc * v) & 0xFFFF;
            }
            else
            {
                acc = ((acc << 8) + v) & 0xFFFF;
            }
            break;
        case 3:
            if (acc != 0)
            {
                octal(b, acc);
                snprintf(tx + l, sizeof tx - l, "%s", b);
                l = strlen(tx);
            }
            if (acc == 0 && op == '+')
            {
                snprintf(tx + l, sizeof tx - l, "%s", nm);
            }
            else if (op == '+' || op == '-')
            {
                snprintf(tx + l, sizeof tx - l, "%c%s", op, nm);
            }
            else
            {
                goto fail;
            }
            break;
        case 4:
        case 5:
            *isconst = a == 4;
            *val = acc;
            if (text && tsz > 0)
            {
                size_t n = a == 4 ? 0 : strlen(tx);
                if (n >= tsz)
                {
                    n = tsz - 1; /* cut to the caller's buffer */
                }
                memcpy(text, tx, n);
                text[n] = 0;
            }
            return 0;
        case 6:
        case 7:
            if (op != '+' && op != '-')
            {
                goto fail;
            }
            if (a == 6)
            {
                octal(b, v);
                snprintf(tx + l, sizeof tx - l, "%c%s", op, b);
            }
            else
            {
                snprintf(tx + l, sizeof tx - l, "%c%s", op, nm);
            }
            break;
        default:
            break;
        }
        state = next_state[state][cls];
        (*pi)++;
    }
fail:
    dexpr_last_name(c, ts, start);
    return -1;
}

static int parse_quoted(C *c, Tok *q, Opnd *o)
{
    Toks sub = {0};
    if (!q->text[0])
    {
        /* a quote opened and not closed, with nothing in it: ERROR IN DATA EXPR names the last name the compiler read
         * (measured: R08, A:=1" after a name) */
        /* "the last name read" belongs to the statement: it is forgotten at the start of every statement (the compiler
         * clears it in its main loop), so a quote that opens a statement names nothing (measured: Z3 Z4) */
        c->dexpr_name[0] = 0;
        for (long k = (q - c->ts.t) - 1; k >= 0; k--)
        {
            int ty = c->ts.t[k].type;
            if (ty == TK_EOL || ty == TK_SEMI || ty == TK_EOF || ty == TK_CMD)
            {
                break;
            }
            if (ty == TK_ID)
            {
                symkey(c->ts.t[k].text, c->dexpr_name);
                break;
            }
        }
        if (!q->closed)
        {
            c->swallow_next =
                1; /* a closed one ("") ends at its own quote: nothing is lost (M2 M3) */
        }
        return -4;
    }
    c->quote_kept = 0;
    /* the last name the statement read before the quote: what ERROR IN DATA EXPR shows when the quote itself reads none
     * ("*" and "*+1" after A:= name A: Y618 Y619; Z04) */
    c->dexpr_outer[0] = 0;
    for (long k = (q - c->ts.t) - 1; k >= 0; k--)
    {
        int ty = c->ts.t[k].type;
        if (ty == TK_EOL || ty == TK_SEMI || ty == TK_EOF || ty == TK_CMD)
        {
            break;
        }
        if (ty == TK_ID)
        {
            symkey(c->ts.t[k].text, c->dexpr_outer);
            break;
        }
    }
    sub.in_quote = 1;
    lex_source(q->text, strlen(q->text), &sub);
    int pi = 0, isconst = 0;
    long v = 0;
    char tx[96];
    if (c->in_subr)
    {
        /* a name met in a quote is entered at its first mention, which fixes its place in )KILL (Y174, U03) */
        for (int q = 0; q < sub.n; q++)
        {
            if (sub.t[q].type == TK_ID && !reg_of(sub.t[q].text) && !word_of(sub.t[q].text) &&
                find_sym(c, sub.t[q].text) < 0)
            {
                char qn[8];
                int gi;
                symkey(sub.t[q].text, qn);
                gi = add_sym(c, qn, SK_LABEL);
                c->sym[gi].local = 1;
                c->sym[gi].quote_only = 1;
                if (c->nkill < MAXKILL)
                {
                    c->userkill[c->nkill++] = gi;
                }
            }
        }
    }
    if (dexpr(c, &sub, &pi, &v, tx, sizeof tx, &isconst) < 0)
    {
        /* the data expression of the quote failed: ERROR IN DATA EXPR, with no name when none was read (measured: QB01..QB09,
         * QB12, " *)KILL A B and " *" are ERROR IN DATA EXPR with no element, in a SUBR and outside one) */
        free(sub.t);
        return -4;
    }
    if (sub.t[pi].type == TK_ID || sub.t[pi].type == TK_NUM)
    {
        /* two terms with no operator between: ERROR IN DATA EXPR names the last name read, the one that came with the
         * second term, or the first when the second is a number (measured: Q01 Q03 Q04 Q05 R01 R02 R10) */
        for (int k = pi; k >= 0; k--)
        {
            if (sub.t[k].type == TK_ID)
            {
                symkey(sub.t[k].text, c->dexpr_name);
                break;
            }
        }
        free(sub.t);
        return c->dexpr_name[0] ? -4 : -1;
    }
    if (!q->closed && sub.t[pi].type == TK_OP)
    {
        /* a quote that is not closed stops at an operator the data expression cannot take (= : , ( . / > < ...): ILL. ELEM
         * names the last name before it, and the rest of the line is not lost (measured: Y622, " CH5CP=TEXIT names CH5CP and
         * the RBUS after it is read; QU01..QU13, J14 " OUT: BREG=:B) */
        int have = 0;
        for (int k = pi; k >= 0; k--)
        {
            if (sub.t[k].type == TK_ID)
            {
                symkey(sub.t[k].text, c->dexpr_name);
                have = 1;
                break;
            }
        }
        free(sub.t);
        if (!have)
        {
            c->dexpr_name[0] = 0;
            return -1;
        }
        c->quote_kept = 1;
        return -5;
    }
    if (sub.t[pi].type != TK_EOL)
    {
        free(sub.t);
        return -1;
    }
    if (!q->closed)
    {
        /* the quote ends with the line: ILL. ELEM names the last name in it, and the end of the line is lost (measured:
         * Q02 Q06 Q08 R05 R09 R11 R12) */
        int have = 0;
        for (int k = pi; k >= 0; k--)
        {
            if (sub.t[k].type == TK_ID)
            {
                symkey(sub.t[k].text, c->dexpr_name);
                have = 1;
                break;
            }
        }
        free(sub.t);
        if (have)
        {
            return -5;
        }
        c->dexpr_name[0] = 0;
        return -1;
    }
    if (c->dexpr_float)
    {
        /* "1.5" : the quote's text [1.5 is the operand, a floating constant, so the line writer puts ([ before it:
         * TAD:="1.5" is LDF ([[1.5 (measured: Y697) */
        o->kind = O_FLOAT;
        snprintf(o->text, sizeof o->text, "%s", tx);
    }
    else if (isconst)
    {
        o->kind = O_CONST;
        o->val = v;
    }
    else
    {
        /* "PT" for a pointer is the pointer's own word */
        if (sub.t[0].type == TK_ID && sub.t[1].type == TK_EOL)
        {
            int si = find_sym(c, sub.t[0].text);
            if (si >= 0 && c->sym[si].kind == SK_VAR && c->sym[si].isptr)
            {
                o->kind = O_PTRSELF;
                o->sym = si;
                free(sub.t);
                return 0;
            }
        }
        o->kind = O_ADDR;
        snprintf(o->text, sizeof o->text, "%s", tx);
    }
    free(sub.t);
    return 0;
}

/* a chain that fails at a name: the names read so far are loaded first (U14); defined in expr.inc */
static void chain_fail(C *c, Opnd *o);
/* a value into a register (the constant-load rules); defined in expr.inc */
static int do_load(C *c, int R, Opnd *o);

/* The names that may stand after a period (REG.NAME, "NAME".NAME, SYMBOL.NAME, VAR.NAME): a DISP variable, and a
 * variable of a BASE block, written ,X NAME-BASE (measured: probes BS01, BS02, BS05..BS10; K13 for DISP). Any other
 * name is ERROR IN EXPR (measured: K01, K11, K12, K14, Y59). */
static int field_after_period(const C *c, int si)
{
    const Sym *s = &c->sym[si];
    return s->kind == SK_VAR && (s->attr == AT_DISP || s->attr == AT_BASE);
}

/* A quote after a period, REG."NAME": the name of a DISP is read as the quote reads it, and the base register only decides the
 * index register. A pointer is a field of the base like a name after the period (LDA ,X NAME); an INTEGER or an array is its
 * address as a literal (LDA (NAME). Any other quote is ERROR IN EXPR as before (measured: ZO01..ZO10, ZP01..ZP12, ZQ04..ZQ09).
 * Returns 1 when the quote was taken: the operand is O_ADDR (finished) or still the chain (a pointer was added); 2 when the name is refused (ILL. OPERATION, o->name set). */
static int chain_quote(C *c, Opnd *o)
{
    Tok *q = cur(c);
    const char *p = q->text;
    int si;
    if (!q->closed || !*p)
    {
        return 0;
    }
    for (const char *s = p; *s; s++)
    {
        if (!isalnum((unsigned char)*s))
        {
            return 0;
        }
    }
    si = find_sym(c, p);
    if (si < 0 || c->sym[si].kind != SK_VAR || c->sym[si].attr != AT_DISP)
    {
        return 0;
    }
    if (c->sym[si].isptr)
    {
        o->sym = si;
        if (o->nchain < 8)
        {
            o->chain[o->nchain++] = si;
        }
        canon5(p, o->name);
        adv(c);
        return 1;
    }
    if (!c->sym[si].isarr && c->sym[si].words != 1)
    {
        /* a DOUBLE or TRIPLE has no address of one word: ILL. OPERATION naming it with its comma (measured: ZP06) */
        snprintf(o->name, sizeof o->name, "%s", c->sym[si].name);
        c->force_op = 1;
        adv(c);
        return 2;
    }
    canon5(p, o->name);
    o->kind = O_ADDR;
    snprintf(o->text, sizeof o->text, "%s", o->name);
    adv(c);
    return 1;
}

/* returns 0 ok, -1 error (error already reported when the name is undefined) */
static int parse_operand(C *c, Opnd *o)
{
    memset(o, 0, sizeof *o);
    c->force_op = 0;
    o->sym = -1;
    o->ix_sym = -1;
    Tok *t = cur(c);
    if (t->type == TK_FLOAT)
    {
        /* a floating constant: element class 0 like a number (0x61B4), type 3 for the line writer (Y685) */
        o->kind = O_FLOAT;
        snprintf(o->text, sizeof o->text, "%s", t->text);
        adv(c);
        return 0;
    }
    if (t->type == TK_NUM)
    {
        o->kind = t->val == 0 ? O_ZERO : O_CONST;
        o->val = t->val;
        adv(c);
        return 0;
    }
    if (t->type == TK_OP && !strcmp(t->text, "-") && peek_at(c, 1)->type == TK_NUM)
    {
        o->kind = O_CONST;
        o->val = -peek_at(c, 1)->val;
        adv(c);
        adv(c);
        return 0;
    }
    if (t->type == TK_OP && !strcmp(t->text, "-") && peek_at(c, 1)->type == TK_ID && !is_op_at(c, 2, "."))
    {
        /* -SYMBOL : the negated constant, as -NUMBER (measured: probes KB12..KB15, A SHZ -FIVE is SHA ZIN SHR 3 and
         * A:=-FIVE is SAA 177775 with FIVE=3) */
        int sn = find_sym(c, peek_at(c, 1)->text);
        if (sn >= 0 && c->sym[sn].kind == SK_CONST && word_of(peek_at(c, 1)->text) == W_NONE &&
            !reg_of(peek_at(c, 1)->text))
        {
            o->kind = O_CONST;
            o->val = -c->sym[sn].val;
            adv(c);
            adv(c);
            return 0;
        }
    }
    if (t->type == TK_QUOTE)
    {
        {
            int qrc = parse_quoted(c, t, o);
            if (qrc == -4)
            {
                str_set(o->name, sizeof o->name, c->dexpr_name);
                c->force_ctx = "DATA EXPR";
                adv(c);
                return -3;
            }
            if (qrc == -5)
            {
                /* the quote reader itself finds the missing closing quote: ILL. ELEM, whatever the statement was doing */
                error_at(c, E_ELEM, c->dexpr_name, t);
                c->quiet_next = 1;
                if (!c->quote_kept)
                {
                    c->swallow_next =
                        1; /* a quote stopped at = keeps the rest of the line (Y622) */
                }
                adv(c);
                return -1;
            }
            if (qrc < 0)
            {
                return -1;
            }
        }
        adv(c);
        if ((o->kind == O_ADDR || o->kind == O_CONST) && is_op(c, ".") &&
            peek_at(c, 1)->type == TK_ID)
        {
            /* "NAME".D1 : the address into X, then the names (measured: U07 LDX (DFDIL) */
            Opnd base = *o;
            if (base.kind == O_ADDR)
            {
                emit_lit_addr(c, "LDX", base.text);
            }
            else
            {
                emit_literal(c, "LDX", base.val);
            }
            memset(o, 0, sizeof *o);
            o->sym = -1;
            o->ix_sym = -1;
            o->kind = O_CHAIN;
            o->reg = R_NONE;
            o->prelude_done = 1;
            while (is_op(c, "."))
            {
                int si2;
                adv(c);
                if (cur(c)->type == TK_QUOTE)
                {
                    {
                        int cq = chain_quote(c, o);
                        if (cq == 2)
                        {
                            return -2;
                        }
                        if (cq)
                        {
                            if (o->kind == O_ADDR)
                            {
                                return 0;
                            }
                            continue;
                        }
                    }
                    canon5(cur(c)->text, o->name);
                    adv(c);
                    return -3;
                }
                if (cur(c)->type != TK_ID)
                {
                    return -1;
                }
                si2 = find_sym(c, cur(c)->text);
                canon5(cur(c)->text, o->name);
                if (si2 < 0)
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (!field_after_period(c, si2))
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (c->sym[si2].isptr)
                {
                    c->force_op = 1;
                    return -2;
                } /* a pointer is no field after a period: ILL. OPERATION -NAME- (measured: ZO07, ZP02, ZP03, ZP09, ZQ10) */
                o->sym = si2;
                if (o->nchain < 8)
                {
                    o->chain[o->nchain++] = si2;
                }
                adv(c);
            }
            return 0;
        }
        return 0;
    }
    if (t->type == TK_ID)
    {
        int w = word_of(t->text);
        if (w != W_NONE)
        {
            return -1;
        }
        canon5(t->text, o->name);
        int r = reg_of(t->text);
        if (r)
        {
            if (is_op_at(c, 1, "."))
            {
                /* X.D1 : a register, then names after periods */
                o->kind = O_CHAIN;
                o->reg = r;
                adv(c);
                if (r != R_X)
                {
                    /* T.NAME : the register is copied to X before the names are looked at (measured: R01) */
                    char f6[8];
                    snprintf(f6, sizeof f6, "S%s", REGNAME[r]);
                    emit_zero_cmd(c, "COPY", f6, "DX", NULL);
                    o->prelude_done = 1;
                }
                while (is_op(c, "."))
                {
                    adv(c);
                    if (cur(c)->type == TK_QUOTE)
                    {
                        {
                            int cq = chain_quote(c, o);
                            if (cq == 2)
                            {
                                return -2;
                            }
                            if (cq)
                            {
                                if (o->kind == O_ADDR)
                                {
                                    return 0;
                                }
                                continue;
                            }
                        }
                        canon5(cur(c)->text, o->name);
                        adv(c);
                        return -3;
                    }
                    if (cur(c)->type != TK_ID)
                    {
                        return -1;
                    }
                    int si = find_sym(c, cur(c)->text);
                    if (si < 0)
                    {
                        canon5(cur(c)->text, o->name);
                        {
                            chain_fail(c, o);
                            return -3;
                        } /* a name after the period that is not known: ERROR IN EXPR. (Y59) */
                    }
                    canon5(cur(c)->text, o->name);
                    if (!field_after_period(c, si))
                    {
                        chain_fail(c, o);
                        return -3;
                    }
                    if (c->sym[si].isptr)
                    {
                        c->force_op = 1;
                        return -2;
                    } /* a pointer is no field after a period: ILL. OPERATION -NAME- (measured: ZO07, ZP02, ZP03, ZP09, ZQ10) */ /* a DISP name only: a SYMBOL after the period is ERROR IN EXPR (measured: probes K01, K11, K12, K14; DISP name K13) */
                    if (c->sym[si].words != 1 && is_op_at(c, 1, "."))
                    {
                        /* a field of more than one word with another period after it: ILL. OPERATION -NAME- (measured:
                         * probe KB02, B.RT.ACT with RT a DISP DOUBLE) */
                        c->force_op = 1;
                        return -2;
                    }
                    o->sym = si;
                    if (o->nchain < 8)
                    {
                        o->chain[o->nchain++] = si;
                    }
                    adv(c);
                }
                return 0;
            }
            o->kind = O_REG;
            o->reg = r;
            adv(c);
            return 0;
        }
        int si = find_sym(c, t->text);
        if (si < 0)
        {
            return -2; /* undefined */
        }
        Sym *s = &c->sym[si];
        if (s->kind == SK_CONST && is_op_at(c, 1, ".") && peek_at(c, 2)->type == TK_ID)
        {
            /* SYMBOL.NAME : the constant is the head of the chain, so it goes into X first, the way a constant goes into X
             * (measured: K10, T:=DFOPP.PORTN with DFOPP=12 writes SAX 12), then the names after the periods, which must
             * be DISP names like any chain (PORTN is a SYMBOL there: ERROR IN EXPR naming -PORTN-, K10). */
            Opnd head;
            memset(&head, 0, sizeof head);
            head.kind = O_CONST;
            head.val = s->val;
            head.sym = -1;
            head.ix_sym = -1;
            adv(c);
            do_load(c, R_X, &head);
            memset(o, 0, sizeof *o);
            o->sym = -1;
            o->ix_sym = -1;
            o->kind = O_CHAIN;
            o->reg = R_NONE;
            o->prelude_done = 1;
            while (is_op(c, "."))
            {
                int si2;
                adv(c);
                if (cur(c)->type == TK_QUOTE)
                {
                    {
                        int cq = chain_quote(c, o);
                        if (cq == 2)
                        {
                            return -2;
                        }
                        if (cq)
                        {
                            if (o->kind == O_ADDR)
                            {
                                return 0;
                            }
                            continue;
                        }
                    }
                    canon5(cur(c)->text, o->name);
                    adv(c);
                    return -3;
                }
                if (cur(c)->type != TK_ID)
                {
                    return -1;
                }
                si2 = find_sym(c, cur(c)->text);
                canon5(cur(c)->text, o->name);
                if (si2 < 0)
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (!field_after_period(c, si2))
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (c->sym[si2].isptr)
                {
                    c->force_op = 1;
                    return -2;
                } /* a pointer is no field after a period: ILL. OPERATION -NAME- (measured: ZO07, ZP02, ZP03, ZP09, ZQ10) */
                o->sym = si2;
                if (o->nchain < 8)
                {
                    o->chain[o->nchain++] = si2;
                }
                adv(c);
            }
            return 0;
        }
        if (s->kind == SK_CONST)
        {
            o->kind = o->val == 0 ? O_CONST : O_CONST;
            o->val = s->val;
            adv(c);
            return 0;
        }
        if (s->kind == SK_DISP && s->novalue)
        {
            /* the name of a DISP that failed, in an expression: ILL. ELEM -NAME- (measured: Y645) */
            char en[8];
            canon5(t->text, en);
            error_at(c, E_ELEM, en, t);
            c->quiet_next = 1;
            return -1;
        }
        if (s->kind == SK_DISP)
        {
            o->kind = O_CONST;
            o->val = s->val;
            adv(c);
            return 0;
        }
        if (s->kind != SK_VAR)
        {
            return -2;
        }
        o->sym = si;
        adv(c);
        if (!s->isarr && c->cond_word && is_op(c, "("))
        {
            canon5(t->text, o->name);
            o->kind = O_VAR;
            c->force_ctx = c->cond_word;
            return -3;
        }
        if (!s->isarr && is_op(c, ".") &&
            (peek_at(c, 1)->type == TK_ID || peek_at(c, 1)->type == TK_QUOTE))
        {
            /* VAR.D1 : the variable goes to X first, then the names after the periods (measured: U02) */
            if (s->words != 1 || (s->isptr && !s->local))
            {
                /* only a one-word variable heads a chain: a DOUBLE, TRIPLE or REAL, global, local or DISP, and an INTEGER
                 * or DOUBLE POINTER declared outside a SUBR is ILL. OPERATION -NAME- (measured: probes KB01, KB03..KB09,
                 * KB11, PK06..PK08, PK13; an INTEGER compiles, KB10). An INTEGER POINTER declared in the SUBR heads it as
                 * an INTEGER does, LDX I NAME, with or without a value (PK01..PK05, PK09, PK10, PK15, PK16; units U37
                 * PPTTIF.FLAGB, U42 TTIF."LRSA"); a DOUBLE POINTER there is ILL. OPERATION (PK11) */
                c->force_op = 1;
                return -2;
            }
            emit_var(c, "LDX", si, 0, 0);
            o->kind = O_CHAIN;
            o->reg = R_NONE;
            o->prelude_done = 1;
            while (is_op(c, "."))
            {
                int si2;
                adv(c);
                if (cur(c)->type == TK_QUOTE)
                {
                    {
                        int cq = chain_quote(c, o);
                        if (cq == 2)
                        {
                            return -2;
                        }
                        if (cq)
                        {
                            if (o->kind == O_ADDR)
                            {
                                return 0;
                            }
                            continue;
                        }
                    }
                    canon5(cur(c)->text, o->name);
                    adv(c);
                    return -3;
                }
                if (cur(c)->type != TK_ID)
                {
                    return -1;
                }
                si2 = find_sym(c, cur(c)->text);
                canon5(cur(c)->text, o->name);
                if (si2 < 0)
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (!field_after_period(c, si2))
                {
                    chain_fail(c, o);
                    return -3;
                }
                if (c->sym[si2].isptr)
                {
                    c->force_op = 1;
                    return -2;
                } /* a pointer is no field after a period: ILL. OPERATION -NAME- (measured: ZO07, ZP02, ZP03, ZP09, ZQ10) */
                o->sym = si2;
                if (o->nchain < 8)
                {
                    o->chain[o->nchain++] = si2;
                }
                adv(c);
            }
            return 0;
        }
        if (s->isarr && !s->isptr && !is_op(c, "("))
        {
            /* an ARRAY named on its own, with no index: not an element (manual 3.2.3, an element is ARRAYNAME(expression)):
             * ILL. ELEM -A1-, no code, for a local, a global and a DISP array (measured: Y648 Y649 Y640 Y638). When the name
             * ends the statement the compiler has looked past it for the ( and the next statement is lost with it (measured:
             * Y650, A:=A1 loses the RBUS after it) */
            char en[8];
            canon5(t->text, en);
            error_at(c, E_ELEM, en, t);
            c->quiet_next = 1;
            if (cur(c)->type == TK_EOL || cur(c)->type == TK_SEMI || cur(c)->type == TK_EOF)
            {
                c->swallow_next = 1;
            }
            return -1;
        }
        if (s->isarr && is_op(c, "("))
        {
            adv(c);
            Opnd ix;
            if (parse_operand(c, &ix) < 0)
            {
                return -1;
            }
            if (!is_op(c, ")"))
            {
                return -1;
            }
            adv(c);
            if (s->isptr && s->attr == AT_GLOBAL)
            {
                return -2; /* a global ARRAY POINTER cannot be indexed: ILL. OPERATION -PTR1- (measured: Y10, Y12) */
            }
            o->kind = O_ARRAY;
            o->ix_kind = ix.kind;
            o->ix_val = ix.val;
            o->ix_reg = ix.reg;
            o->ix_sym = ix.sym;
            return 0;
        }
        /* a global POINTER followed: ILL. OPERATION -RP-, as for a global ARRAY POINTER (measured: GP05 GP06 A:=RP and RP:=A;
         * the pointer's own word is reached as "RP", GP01..GP04) */
        if (s->isptr && s->attr == AT_GLOBAL)
        {
            return -2;
        }
        o->kind = O_VAR;
        return 0;
    }
    return -1;
}

/* ---------------------------------------------------------------- instruction building */
static void emit_zero_cmd(C *c, const char *mn, const char *f6, const char *f10, const char *arg)
{
    Img m;
    img_clear(&m);
    img_put(&m, COL_MN, mn);
    if (f6)
    {
        img_put(&m, COL_I, f6);
    }
    if (f10)
    {
        img_put(&m, COL_CC, f10);
    }
    if (arg)
    {
        img_put(&m, COL_ARG, arg);
    }
    img_out(c, &m);
}

/* a one-line instruction with the operand at column 14 */
static void emit_arg(C *c, const char *mn, const char *arg)
{
    emit_zero_cmd(c, mn, NULL, NULL, arg);
}

static void emit_literal(C *c, const char *mn, long v)
{
    Img m;
    char b[24];
    img_clear(&m);
    img_put(&m, COL_MN, mn);
    img_put(&m, COL_PAREN, "(");
    octal(b, v);
    img_put(&m, COL_ARG, b);
    img_out(c, &m);
}

static const char *regletter(int r)
{
    switch (r)
    {
    case R_A:
        return "A";
    case R_X:
        return "X";
    case R_T:
        return "T";
    case R_B:
        return "B";
    default:
        return NULL;
    }
}

/* The operand form of a variable in a memory instruction: which fields of the line are filled. One row per form the
 * real compiler writes; the first row whose conditions hold is used (ANY = not looked at). Measured: R11 (a DISP name
 * is relative to B), U40 (a DISP pointer is followed), U34 (an element of a DISP array), U19 (an ARRAY POINTER holds
 * the address), U36. */
enum
{
    ANY = -1
};
static const struct
{
    int forced_literal;                /* the caller asks for (NAME */
    int indexed_chain;                 /* the caller asks for ,X NAME */
    int attr;                          /* AT_* or ANY */
    int isarr, isptr;                  /* 0, 1 or ANY */
    const char *fx, *fi, *fb, *fparen; /* the X, I, B and literal fields, NULL = empty */
    int base_suffix;                   /* the operand is NAME-BASE */
} OPND_FORM[] = {
    {1, ANY, ANY, ANY, ANY, NULL, NULL, NULL, "(", 0},         /* LDX          (NAME */
    {ANY, 1, AT_BASE, ANY, ANY, ",X", NULL, NULL, NULL, 1},    /* LDA ,X       NAME-BASE  (a chain, BS01) */
    {ANY, 1, ANY, ANY, ANY, ",X", NULL, NULL, NULL, 0},        /* LDA ,X       NAME  (a chain) */
    {ANY, ANY, AT_DISP, 1, 1, ",X", " I", ",B", NULL, 0},      /* a DISP array pointer element */
    {ANY, ANY, AT_DISP, 1, 0, ",X", NULL, ",B", NULL, 0},      /* LDA ,X  ,B   BACCO */
    {ANY, ANY, AT_DISP, 0, 1, NULL, " I", ",B", NULL, 0},      /* LDD   I,B    DP0 */
    {ANY, ANY, AT_DISP, 0, 0, NULL, NULL, ",B", NULL, 0},      /* LDA     ,B   D0 */
    {ANY, ANY, ANY, 1, 1, ",X", " I", NULL, NULL, 0},          /* STA ,X I     P0BUF */
    {ANY, ANY, ANY, 1, 0, ",X", " I", NULL, "(", 0},           /* LDA ,X I    (AR */
    {ANY, ANY, AT_GLOBAL, ANY, ANY, NULL, " I", NULL, "(", 0}, /* LDA    I    (V */
    {ANY, ANY, AT_BASE, ANY, ANY, NULL, NULL, ",B", NULL, 1},  /* LDA     ,B   NAME-BASE */
    {ANY, ANY, ANY, ANY, 1, NULL, " I", NULL, NULL, 0},        /* LDA    I     PT */
    {ANY, ANY, ANY, ANY, ANY, NULL, NULL, NULL, NULL, 0},      /* LDA          V */
};

static int form_ok(int want, int have)
{
    return want == ANY || want == have;
}

static void emit_var(C *c, const char *mn, int si, int indexed_chain, int force_literal_addr)
{
    Img m;
    Sym *s = &c->sym[si];
    img_clear(&m);
    img_put(&m, COL_MN, mn);
    for (size_t i = 0; i < sizeof OPND_FORM / sizeof OPND_FORM[0]; i++)
    {
        if (!form_ok(OPND_FORM[i].forced_literal, force_literal_addr) ||
            !form_ok(OPND_FORM[i].indexed_chain, indexed_chain) ||
            !form_ok(OPND_FORM[i].attr, s->attr) || !form_ok(OPND_FORM[i].isarr, s->isarr) ||
            !form_ok(OPND_FORM[i].isptr, s->isptr))
        {
            continue;
        }
        if (OPND_FORM[i].fx)
        {
            img_put(&m, COL_X, OPND_FORM[i].fx);
        }
        if (OPND_FORM[i].fi)
        {
            img_put(&m, COL_I, OPND_FORM[i].fi);
        }
        if (OPND_FORM[i].fb)
        {
            img_put(&m, COL_B, OPND_FORM[i].fb);
        }
        if (OPND_FORM[i].fparen)
        {
            img_put(&m, COL_PAREN, OPND_FORM[i].fparen);
        }
        if (OPND_FORM[i].base_suffix)
        {
            char nm[32];
            snprintf(nm, sizeof nm, "%s-%s", s->name, c->sym[s->base].name);
            img_put(&m, COL_ARG, nm);
        }
        else
        {
            img_put(&m, COL_ARG, s->name);
        }
        break;
    }
    img_out(c, &m);
}

/* The memory instruction of a register and an operation: 'L' load, 'S' store, '+', '-', '*', '/', '&' and, '|' or.
 * One row per (register, operation) the real compiler writes (measured in the L*, A*, H* probes). */
static const struct
{
    int reg;
    char op;
    const char *mn;
} MEM_MN[] = {
    {R_A, 'L', "LDA"},   {R_A, 'S', "STA"},   {R_A, '+', "ADD"},   {R_A, '-', "SUB"},
    {R_A, '*', "MPY"},   {R_A, '&', "AND"},   {R_A, '|', "ORA"},   {R_T, 'L', "LDT"},
    {R_T, 'S', "STT"},   {R_X, 'L', "LDX"},   {R_X, 'S', "STX"},   {R_AD, 'L', "LDD"},
    {R_AD, 'S', "STD"},  {R_AD, '+', "FAD"},  {R_AD, '-', "FSB"},  {R_AD, '*', "FMU"},
    {R_AD, '/', "FDV"},  {R_TAD, 'L', "LDF"}, {R_TAD, 'S', "STF"}, {R_TAD, '+', "FAD"},
    {R_TAD, '-', "FSB"}, {R_TAD, '*', "FMU"}, {R_TAD, '/', "FDV"},
};

static const char *mem_mn(int reg, int op)
{
    for (size_t i = 0; i < sizeof MEM_MN / sizeof MEM_MN[0]; i++)
    {
        if (MEM_MN[i].reg == reg && MEM_MN[i].op == op)
        {
            return MEM_MN[i].mn;
        }
    }
    return NULL;
}

/* The instruction for a floating constant operand. The line writer (6B06) looks the mnemonic up with the key
 * ((register - 0x0D) * 4 + type - 1) * 128 + operator (6BE1); a floating constant is type 3, so the key's high byte is 13
 * for TAD and no other register has a group there: the TAD group of the emitter table (6A28) is LDF STF FAD FSB FMU FDV.
 * =: is refused before the lookup (6B94). Any other register: no entry, ILL. OPERATION (measured: Y685 LDF, Y688 FAD,
 * Y686 AD, Y687 X, Y666 A). */
static const struct
{
    int reg;
    char op;
    const char *mn;
} FLOAT_MN[] = {
    {R_TAD, 'L', "LDF"}, {R_TAD, '+', "FAD"}, {R_TAD, '-', "FSB"},
    {R_TAD, '*', "FMU"}, {R_TAD, '/', "FDV"},
};

/* writes MN ([1.5 : the piece ([ (6C08, for the element 3D) at character 12, then the constant; -1 when the register has
 * no instruction for it */
static int emit_float(C *c, int reg, int op, const char *text)
{
    Img im;
    const char *mn = NULL;
    for (size_t i = 0; i < sizeof FLOAT_MN / sizeof FLOAT_MN[0]; i++)
    {
        if (FLOAT_MN[i].reg == reg && FLOAT_MN[i].op == op)
        {
            mn = FLOAT_MN[i].mn;
        }
    }
    if (!mn)
    {
        return -1;
    }
    img_clear(&im);
    img_put(&im, COL_MN, mn);
    img_put(&im, COL_PAREN - 1, "([");
    img_put(&im, COL_ARG, text);
    img_out(c, &im);
    return 0;
}


#include "expr.inc"
#include "stmt.inc"

/* a literal address operand: LDX          (NAME */
static void emit_lit_addr(C *c, const char *mn, const char *text)
{
    Img im;
    img_clear(&im);
    img_put(&im, COL_MN, mn);
    img_put(&im, COL_PAREN, "(");
    img_put(&im, COL_ARG, text);
    img_out(c, &im);
}

/* ---------------------------------------------------------------- the tables for the reverse program */
/* The reverse program (src/npl/reverse) reads these tables backwards; it keeps no copy of its own (docs/npl/reverse-npl.md). */
size_t npl_mem_form_count(void)
{
    return sizeof MEM_MN / sizeof MEM_MN[0];
}
void npl_mem_form_at(size_t i, npl_mem_form *out)
{
    out->reg = REGNAME[MEM_MN[i].reg];
    out->op = MEM_MN[i].op;
    out->mn = MEM_MN[i].mn;
}
int npl_reg_words(const char *reg)
{
    for (size_t i = 0; i < sizeof REG_WIDTH / sizeof REG_WIDTH[0]; i++)
    {
        if (!strcmp(REGNAME[REG_WIDTH[i].reg], reg))
        {
            return REG_WIDTH[i].words;
        }
    }
    return 0;
}
size_t npl_rel_form_count(void)
{
    return sizeof REL_FORM / sizeof REL_FORM[0];
}
void npl_rel_form_at(size_t i, npl_rel_form *out)
{
    out->rel = REL_FORM[i].rel;
    out->cc_true = REL_FORM[i].cc_true;
    out->cc_false = REL_FORM[i].cc_false;
    out->swap = REL_FORM[i].swap;
}
size_t npl_jump_form_count(void)
{
    return sizeof JUMP_FORM / sizeof JUMP_FORM[0];
}
void npl_jump_form_at(size_t i, npl_jump_form *out)
{
    out->reg = REGNAME[JUMP_FORM[i].reg];
    out->on_true = JUMP_FORM[i].on_true;
    out->rel = JUMP_FORM[i].rel;
    out->near_only = JUMP_FORM[i].tgt != T_ANY;
    out->mn = JUMP_FORM[i].mn;
}
