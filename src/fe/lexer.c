/*
 * lexer.c - source reader and lexer of the PLANC front end.
 *
 * Every rule here is either from chapter 2 of the PLANC Reference Manual ND-60.117.5
 * ("RM <line>") or was measured on the real PLANC-500 G compiler and written down in
 * docs/measurements/lexer-2026-10-11.md ("probe LEXnn" names the test program in
 * tests/oracle/lex/). Where neither says anything, the lexer reports a diagnostic of its
 * own (id >= 1000) instead of picking a behaviour.
 *
 * Two layers, as in the real compiler (the string and comment measurements only make sense
 * with this split):
 *
 *   1. the character reader  - knows line ends, '%' comments, '&' continuation and the
 *                              doubled forms '%%' and '&&';
 *   2. the tokeniser         - builds tokens from what the reader hands it.
 */
#include "fe_internal.h"

#include <stdlib.h>
#include <string.h>

/* ---- character reader ------------------------------------------------------------- */

typedef enum {
    C_CHAR,   /* an ordinary character                                              */
    C_LIT,    /* a literal '%' or '&' that came from '%%' or '&&': never special     */
    C_EOL,    /* end of a source line                                                */
    C_EOF,
    C_BAD     /* a single '&' followed by something other than blanks or a comment   */
} cc_kind;

typedef struct {
    cc_kind  kind;
    int      c;
    uint32_t offset, line, column;   /* where it started in the source */
} cchar;

typedef struct {
    uint32_t pos, line, column, line_start;
} rd_state;

typedef struct {
    const planc_source *src;
    planc_result       *res;
    rd_state            st;
    int                 quiet;       /* 1 while peeking: do not record comment tokens */
    int                 file;        /* index of this source in res->files */
    uint32_t            gbase;       /* lines the compiler read before this source */
    int                 stop;        /* 1: no more of this source is read */
    int                 expansion;   /* 1: the source is the text a macro call stands for */
} lexer;

/* Marks a token with the file it is in and the line number the real compiler would print. */
static void stamp(const lexer *lx, planc_token *t)
{
    t->file = (uint16_t)lx->file;
    t->global_line = lx->gbase + t->line;
}

/* One source byte without its parity bit. SINTRAN text files have the parity bit set on
 * some systems; the real compiler reads 7-bit and parity text alike (measured: the oracle
 * harness feeds 7-bit). */
static int raw_at(const lexer *lx, uint32_t pos)
{
    if (pos >= lx->src->len)
        return -1;
    return (unsigned char)lx->src->text[pos] & 0x7F;
}

static int is_eol_char(int c) { return c == '\r' || c == '\n'; }

/* Consumes one line end: CR LF, LF or CR. */
static void take_eol(lexer *lx)
{
    int c = raw_at(lx, lx->st.pos);
    lx->st.pos++;
    if (c == '\r' && raw_at(lx, lx->st.pos) == '\n')
        lx->st.pos++;
    lx->st.line++;
    lx->st.column = 1;
    lx->st.line_start = lx->st.pos;
}

static void advance(lexer *lx, uint32_t n)
{
    lx->st.pos += n;
    lx->st.column += n;
}

/* Skips from the current '%' to (not including) the end of the line and records the
 * comment as a token for the editor. */
static void take_comment(lexer *lx)
{
    uint32_t start = lx->st.pos, line = lx->st.line, col = lx->st.column;
    while (raw_at(lx, lx->st.pos) >= 0 && !is_eol_char(raw_at(lx, lx->st.pos)))
        advance(lx, 1);
    if (!lx->quiet && lx->res->opt.keep_comments) {
        planc_token t;
        memset(&t, 0, sizeof t);
        t.kind = PLANC_TOK_COMMENT;
        t.offset = start;
        t.length = lx->st.pos - start;
        t.line = line;
        t.column = col;
        t.text = fe_strndup(lx->res, lx->src->text + start, t.length);
        t.text_len = t.length;
        stamp(lx, &t);
        fe_push_token(lx->res, &t);
    }
}

/* Reads the next character through the comment/continuation layer. */
static cchar rd(lexer *lx)
{
    cchar r;
    for (;;) {
        int c = raw_at(lx, lx->st.pos);
        r.offset = lx->st.pos;
        r.line = lx->st.line;
        r.column = lx->st.column;
        r.c = c;
        if (c < 0) {
            r.kind = C_EOF;
            return r;
        }
        if (is_eol_char(c)) {
            take_eol(lx);
            r.kind = C_EOL;
            r.c = '\n';
            return r;
        }
        if (c == '%') {
            /* '%%' is one literal percent (RM 3516, 3782). A single '%' is a comment to
             * the end of the line (RM 3502) - also inside a string (probe LEX20). */
            if (raw_at(lx, lx->st.pos + 1) == '%') {
                advance(lx, 2);
                r.kind = C_LIT;
                return r;
            }
            take_comment(lx);
            continue;               /* the line end (or end of file) comes next */
        }
        if (c == '&') {
            uint32_t p;
            int d;
            /* '&&' is one literal ampersand (RM 3782). */
            if (raw_at(lx, lx->st.pos + 1) == '&') {
                advance(lx, 2);
                r.kind = C_LIT;
                return r;
            }
            /* A single '&' continues the statement on the next line (RM 3485). Only
             * blanks or a comment may follow it on its line (probes LEX01, LEX33). */
            p = lx->st.pos + 1;
            while ((d = raw_at(lx, p)) == ' ' || d == '\t')
                p++;
            if (d < 0 || is_eol_char(d) || (d == '%' && raw_at(lx, p + 1) != '%')) {
                advance(lx, p - lx->st.pos);
                if (d == '%')
                    take_comment(lx);
                if (raw_at(lx, lx->st.pos) >= 0)
                    take_eol(lx);   /* the line end is swallowed: the lines are joined */
                continue;
            }
            advance(lx, 1);
            r.kind = C_BAD;
            return r;
        }
        advance(lx, 1);
        r.kind = C_CHAR;
        return r;
    }
}

static cchar peek(lexer *lx)
{
    rd_state save = lx->st;
    int q = lx->quiet;
    cchar r;
    lx->quiet = 1;
    r = rd(lx);
    lx->quiet = q;
    lx->st = save;
    return r;
}

/* ---- character classes ------------------------------------------------------------ */

/* Folding to upper case as the real compiler does it: 40B is subtracted from every
 * character in 140B..176B, not only from letters. Measured: '~' is reported as "^" and
 * '{' as "[" (probe LEX39). */
static int fold(int c)
{
    return (c >= 0x60 && c <= 0x7E) ? c - 0x20 : c;
}

static int is_letter(int c) { return c >= 'A' && c <= 'Z'; }   /* after fold() */
static int is_digit(int c)  { return c >= '0' && c <= '9'; }
static int is_blank(int c)  { return c == ' ' || c == '\t'; }  /* tab: probe LEX13 */

/* Characters that never join a run of operator characters. '.' and ',' measured in
 * probe LEX54; '(' ')' ';' by the same probe and the grammar; '\'' '#' '$' start their own
 * token kinds; '@' is the in-value identifier (RM 14040); '_' alone is ILLEGAL CHARACTER
 * (probe LEX39).
 *
 * The double quote is NOT one of them: it is an operator character like '+'. Measured in
 * probe MAC11, where the text 3+"Y" gives ILLEGAL SYNTAX "+"" - the run '+' '"' is one
 * token - and in probe MAC12, where a quote standing alone is named as the token """
 * (docs/measurements/macros-using-2026-10-12.md 1.6). Its only meaning is inside a macro
 * definition and a macro call, and those are read from the source text, not from tokens. */
static int is_solo(int c)
{
    return c == '(' || c == ')' || c == ',' || c == '.' || c == ';' || c == '\'' ||
           c == '#' || c == '$' || c == '@' || c == '_';
}

static int is_run_char(const cchar *ch)
{
    int c;
    if (ch->kind == C_LIT)
        return 1;                    /* a literal '%' or '&' outside a string */
    if (ch->kind != C_CHAR)
        return 0;
    c = fold(ch->c);
    if (c <= ' ' || c >= 0x7F)
        return 0;
    return !is_letter(c) && !is_digit(c) && !is_solo(c);
}

/* ---- tables ----------------------------------------------------------------------- */

static const char *const kw_names[PLANC_KW_COUNT] = {
    "",
    "ALIAS", "ARRAY", "ASSERT", "ASSERTFALSE", "BITS", "BOOLEAN", "BYTE", "BYTES", "CASE",
    "CONSTANT", "DO", "ELSE", "ELSIF", "ENDCASE", "ENDDO", "ENDFOR", "ENDIF",
    "ENDMODULE", "ENDON", "ENDRECORD", "ENDROUTINE", "ENUMERATION", "ERRCODE", "ERRETURN",
    "EXITFOR", "EXITWHILE", "EXPORT", "FALSE", "FOR", "GO", "IF", "IMPORT", "INCASE",
    "INTEGER", "INTEGER1", "INTEGER2", "INTEGER4", "LABEL", "MODULE", "NIL", "ON",
    "OVERFLOW", "PACKED", "POINTER", "POINTERERROR", "PRECISION", "PROGRAM", "RANGE",
    "RANGEERROR", "READ", "REAL", "REAL8", "RECORD", "RETURN", "REVERSE",
    "ROUTINE", "ROUTINEERROR", "SET", "STACKERROR", "THEN",
    "TRUE", "TYPE", "VOID", "WHILE", "WRITE"
};

static const char *const op_names[PLANC_OP_COUNT] = {
    "", "+", "-", "*", "/", "**", "=", "><", ">", "<", ">=", "<=", "=:", ":=:", "++", "--",
    ":", ":=", "?", "ABS", "MOD", "SHIFT", "AND", "OR", "XOR", "NOT", "IN"
};

const char *planc_keyword_name(planc_keyword kw)
{
    return (kw > 0 && kw < PLANC_KW_COUNT) ? kw_names[kw] : "";
}

const char *planc_op_name(planc_op op)
{
    return (op > 0 && op < PLANC_OP_COUNT) ? op_names[op] : "";
}

/* A whole identifier is compared, not its first ten characters: no reserved word is
 * longer than... ROUTINEERROR and POINTERERROR are 12, so the full spelling is needed to
 * tell them from a user's name. Whether the real compiler takes ROUTINEERR as the keyword
 * is not measured; see PLAN.md 0b. */
static planc_keyword find_keyword(const char *s, uint32_t n)
{
    int i;
    for (i = 1; i < PLANC_KW_COUNT; i++)
        if (strlen(kw_names[i]) == n && memcmp(kw_names[i], s, n) == 0)
            return (planc_keyword)i;
    return PLANC_KW_NONE;
}

static planc_op find_run(const char *s, uint32_t n)
{
    int i;
    for (i = PLANC_OP_PLUS; i <= PLANC_OP_QUESTION; i++)
        if (strlen(op_names[i]) == n && memcmp(op_names[i], s, n) == 0)
            return (planc_op)i;
    return PLANC_OP_UNKNOWN;
}

/* ---- token building --------------------------------------------------------------- */

static void start_token(planc_token *t, planc_tok_kind kind, const cchar *first)
{
    memset(t, 0, sizeof *t);
    t->kind = kind;
    t->offset = first->offset;
    t->line = first->line;
    t->column = first->column;
}

static void finish_token(lexer *lx, planc_token *t)
{
    t->length = lx->st.pos - t->offset;
    stamp(lx, t);
    fe_push_token(lx->res, t);
}

/* The real compiler's answer to a malformed token is one "ILLEGAL CHARACTER" and nothing
 * else for that statement. What it does with the input was read from three probes:
 *   LEX31  IF a=2THEN 5=:a ENDIF   -> the next message is on the FOLLOWING line and says
 *                                     EXPECTS "THEN" ... "END OF STATEMENT"
 *   LEX02  INTEGER : abc_          -> the next line (PROGRAM : main) is swallowed
 *   LEX21  listing                 -> no code for the line after the bad one
 * All three fit: the rest of the source line is dropped TOGETHER WITH its line end, so the
 * statement carries on with the next line. That is what is done here. */
static void illegal_character(lexer *lx, planc_token *t)
{
    int c;
    while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
        advance(lx, 1);
    t->kind = PLANC_TOK_ERROR;
    t->sub = PLANC_D_ILLEGAL_CHARACTER;
    t->length = lx->st.pos - t->offset;
    t->text = fe_strndup(lx->res, lx->src->text + t->offset, t->length);
    t->text_len = t->length;
    stamp(lx, t);
    fe_diag(lx->res, PLANC_SEV_ERROR, PLANC_D_ILLEGAL_CHARACTER, 1, t, "ILLEGAL CHARACTER");
    if (c >= 0)
        take_eol(lx);
    /* In an included file the real compiler reads no more of that file after this error:
     * the listing goes straight on with the line after the $INCLUDE (probe PRE04). The
     * text of a macro call is not a file: what the real compiler does there with the rest
     * of an included file is not measured, and nothing is stopped. */
    if (lx->file != 0 && !lx->expansion)
        lx->stop = 1;
    fe_push_token(lx->res, t);
}

static void own_error(lexer *lx, planc_token *t, planc_diag_id id, const char *text)
{
    t->kind = PLANC_TOK_ERROR;
    t->sub = id;
    t->length = lx->st.pos - t->offset;
    t->text = fe_strndup(lx->res, lx->src->text + t->offset, t->length);
    t->text_len = t->length;
    stamp(lx, t);
    fe_diag(lx->res, PLANC_SEV_ERROR, id, 0, t, text);
    fe_push_token(lx->res, t);
}

/* letter { letter | digit | '_' }, no '__', no trailing '_' (RM 3801; probes LEX02,
 * LEX03, LEX47). The text is upper-cased (RM 3354). */
static void lex_word(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;
    int prev_us = 0, bad = 0;
    planc_keyword kw;

    start_token(&t, PLANC_TOK_IDENT, first);
    fe_buf_init(&b);
    fe_buf_put(&b, fold(first->c));
    for (;;) {
        cchar n = peek(lx);
        int c = fold(n.c);
        if (n.kind != C_CHAR || !(is_letter(c) || is_digit(c) || c == '_'))
            break;
        rd(lx);
        if (c == '_' && prev_us)
            bad = 1;
        prev_us = (c == '_');
        fe_buf_put(&b, c);
    }
    if (prev_us)
        bad = 1;
    if (bad) {
        fe_buf_free(&b);
        illegal_character(lx, &t);
        return;
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    kw = find_keyword(b.p, b.n);
    if (kw != PLANC_KW_NONE) {
        t.kind = PLANC_TOK_KEYWORD;
        t.sub = kw;
    }
    fe_buf_free(&b);
    finish_token(lx, &t);
}

static int peek_is(lexer *lx, int (*pred)(int))
{
    cchar n = peek(lx);
    return n.kind == C_CHAR && pred(fold(n.c));
}

static int is_B(int c)     { return c == 'B'; }
static int is_E(int c)     { return c == 'E'; }
static int is_point(int c) { return c == '.'; }
static int is_minus(int c) { return c == '-'; }
static int is_glue(int c)  { return is_letter(c) || is_digit(c) || c == '.' || c == '_'; }

/* Numbers (RM 3537-3621 and the "Numbers" table of the measurement file):
 *   decimal   digits
 *   octal     digits 'B'                      8 or 9 in it: ILLEGAL CHARACTER
 *   real      digits '.' [digits] [exponent]   or   digits exponent
 *   exponent  'E' ['-'] digits                 no '+', no blank
 * Anything alphanumeric or a '.' glued to the end is ILLEGAL CHARACTER.
 * An integer is taken modulo 2^32 without any message (probes LEX37, LEX38, LEX45), which
 * is what unsigned 32-bit arithmetic in C does. */
static void lex_number(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;
    uint32_t dec = 0, oct = 0;
    int has89 = 0, is_real = 0, c;

    start_token(&t, PLANC_TOK_INT, first);
    fe_buf_init(&b);
    c = first->c;
    for (;;) {
        fe_buf_put(&b, c);
        dec = dec * 10u + (uint32_t)(c - '0');
        oct = oct * 8u + (uint32_t)(c - '0');
        if (c > '7')
            has89 = 1;
        if (!peek_is(lx, is_digit))
            break;
        c = rd(lx).c;
    }
    if (peek_is(lx, is_B)) {
        rd(lx);
        t.sub = 8;
        t.ivalue = oct;
        if (has89 || peek_is(lx, is_glue))
            goto bad;
    } else {
        t.sub = 10;
        t.ivalue = dec;
        if (peek_is(lx, is_point)) {
            is_real = 1;
            rd(lx);
            fe_buf_put(&b, '.');
            while (peek_is(lx, is_digit))
                fe_buf_put(&b, rd(lx).c);
        }
        if (peek_is(lx, is_E)) {
            int digits = 0;
            is_real = 1;
            rd(lx);
            fe_buf_put(&b, 'E');
            if (peek_is(lx, is_minus)) {
                rd(lx);
                fe_buf_put(&b, '-');
            }
            while (peek_is(lx, is_digit)) {
                fe_buf_put(&b, rd(lx).c);
                digits++;
            }
            if (digits == 0)
                goto bad;
        }
        if (peek_is(lx, is_glue))
            goto bad;
        if (is_real) {
            t.kind = PLANC_TOK_REAL;
            t.sub = 0;
            t.ivalue = 0;
        }
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    fe_buf_free(&b);
    finish_token(lx, &t);
    return;
bad:
    fe_buf_free(&b);
    illegal_character(lx, &t);
}

/* '#' takes the next source character as it is: no case folding, and '%', '&', '\'' are
 * written once (RM 3754-3766; probes LEX01, LEX14). It bypasses the character reader. */
static void lex_char(lexer *lx, const cchar *first)
{
    planc_token t;
    int c = raw_at(lx, lx->st.pos);

    start_token(&t, PLANC_TOK_CHAR, first);
    if (c < 0 || is_eol_char(c)) {
        own_error(lx, &t, PLANC_D_CHAR_LITERAL_AT_LINE_END,
                  "'#' at the end of a line: no character follows it");
        return;
    }
    advance(lx, 1);
    t.ivalue = (uint32_t)c;
    finish_token(lx, &t);
}

/* Strings (RM 3770-3791 and the measurement file): the value keeps its case; "''" is one
 * apostrophe; '%%' and '&&' arrive from the reader as literals; a line end inside the
 * string does not end it and is kept as one carriage return (probe LEX19); '$' is an
 * ordinary character here - OUTPUT gives it its meaning at run time (probe LEX18). */
static void lex_string(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;

    start_token(&t, PLANC_TOK_STRING, first);
    fe_buf_init(&b);
    for (;;) {
        cchar ch = rd(lx);
        if (ch.kind == C_EOF) {
            fe_buf_free(&b);
            own_error(lx, &t, PLANC_D_UNTERMINATED_STRING,
                      "string is not closed before the end of the file "
                      "(PLANC-500 prints nothing and reads on)");
            return;
        }
        if (ch.kind == C_EOL) {
            /* A line end inside a string puts ONE character into it: carriage return.
             * Measured in the object file of probe LEX19: 'abc<line end>def' is stored
             * as 61 62 63 0D 64 65 66. (Printed, it looks like "abcdef", which is why the
             * first reading of that probe missed it; the run of our own program against
             * the real one found it.) */
            fe_buf_put(&b, '\r');
            continue;
        }
        if (ch.kind == C_BAD) {
            fe_buf_free(&b);
            illegal_character(lx, &t);      /* probe LEX21 */
            return;
        }
        if (ch.kind == C_CHAR && ch.c == '\'') {
            cchar n = peek(lx);
            if (n.kind == C_CHAR && n.c == '\'') {
                rd(lx);
                fe_buf_put(&b, '\'');
                continue;
            }
            break;
        }
        fe_buf_put(&b, ch.c);
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    fe_buf_free(&b);
    finish_token(lx, &t);
}

/* The longest run of operator characters is one token; an unknown run is reported by the
 * parser as ILLEGAL SYNTAX "<run>" (probes LEX11, LEX15, LEX27, LEX41, LEX44, LEX54). */
static void lex_run(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;

    start_token(&t, PLANC_TOK_OP, first);
    fe_buf_init(&b);
    fe_buf_put(&b, fold(first->c));
    for (;;) {
        cchar n = peek(lx);
        if (!is_run_char(&n))
            break;
        rd(lx);
        fe_buf_put(&b, fold(n.c));
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    t.sub = find_run(b.p, b.n);
    fe_buf_free(&b);
    finish_token(lx, &t);
}

/* The compiler commands and how each is followed: 1 = by PLANC text that is lexed as
 * usual, 0 = by the rest of its line, taken as it is. */
static const struct { const char *name; planc_cmd id; int planc_text; } commands[] = {
    { "IF", PLANC_CMD_IF, 1 },             { "ELSIF", PLANC_CMD_ELSIF, 1 },
    { "ELSE", PLANC_CMD_ELSE, 1 },         { "ENDIF", PLANC_CMD_ENDIF, 1 },
    { "THEN", PLANC_CMD_THEN, 1 },         { "CONSTANT", PLANC_CMD_CONSTANT, 1 },
    { "KILL", PLANC_CMD_KILL, 1 },         { "TARGET-MACHINE", PLANC_CMD_TARGET_MACHINE, 1 },
    { "DATE", PLANC_CMD_DATE, 1 },         { "EOF", PLANC_CMD_EOF, 1 },
    { "INCLUDE", PLANC_CMD_INCLUDE, 0 },   { "MACRO", PLANC_CMD_MACRO, 0 },
    { "ENDMACRO", PLANC_CMD_ENDMACRO, 0 }, { "LIST", PLANC_CMD_LIST, 0 },
    { "OPTION", PLANC_CMD_OPTION, 0 },     { "EJECT", PLANC_CMD_EJECT, 0 },
    { "LINE-BIAS", PLANC_CMD_LINE_BIAS, 0 },
    { "CALL-HIERARCHY", PLANC_CMD_CALL_HIERARCHY, 0 },
    { "CROSS-REFERENCE", PLANC_CMD_CROSS_REFERENCE, 0 },
    { "LINKAGE-REFERENCE", PLANC_CMD_LINKAGE_REFERENCE, 0 },
    { "DEBUG-MODE", PLANC_CMD_DEBUG_MODE, 0 },
    { "LIBRARY-MODE", PLANC_CMD_LIBRARY_MODE, 0 },
    { "MODULE-LIBRARY-MODE", PLANC_CMD_MODULE_LIBRARY_MODE, 0 },
    { "MESSAGE-TO-TERMINAL", PLANC_CMD_MESSAGE_TO_TERMINAL, 0 },
    { "CPU-EXTENSION", PLANC_CMD_CPU_EXTENSION, 0 },
    { "REAL-PRECISION", PLANC_CMD_REAL_PRECISION, 0 },
    { "SEPARATE-DATA", PLANC_CMD_SEPARATE_DATA, 0 },
    { "ND100-EXTENDED", PLANC_CMD_ND100_EXTENDED, 0 }
};

/* Does `given` name `full`? Each part between dashes may be cut short on its own
 * (RM 10555: "$Ta-Ma" is TARGET-MACHINE, probe PRE03; UG 5264). */
static int names_command(const char *given, size_t n, const char *full)
{
    size_t g = 0;
    for (;;) {
        size_t part = 0;
        while (g < n && given[g] != '-' && *full && *full != '-') {
            if (given[g] != *full)
                return 0;
            g++;
            full++;
            part++;
        }
        if (part == 0)
            return 0;
        while (*full && *full != '-')          /* the rest of this part was cut off */
            full++;
        if (g == n)
            return 1;                          /* later parts may be left out too */
        if (given[g] != '-')
            return 0;
        g++;
        if (*full != '-')
            return 0;
        full++;
    }
}

/* Finds the command a name stands for. An exact spelling wins; otherwise the name must fit
 * exactly one command (more than one is the compiler's AMBIGUOUS COMMAND). */
static int find_command(const char *given, size_t n)
{
    int i, found = -1, count = 0;
    for (i = 0; i < (int)(sizeof commands / sizeof commands[0]); i++) {
        if (strlen(commands[i].name) == n && memcmp(commands[i].name, given, n) == 0)
            return i;
        if (names_command(given, n, commands[i].name)) {
            found = i;
            count++;
        }
    }
    return count == 1 ? found : -1;
}

/* A '$' followed directly by a command name starts a compiler command (RM 3384, RM 11188
 * "a space must follow it"). Measured: with blanks before it (probe LEX28) and after a
 * statement on the same line (probe LEX59, "1 =: a $LIST OFF"). A '$' followed by a blank
 * is not a command: it ends the statement and the rest of the line is compiled (probe
 * LEX43, "1 =: a $ 2 =: b"). '$*' is an inline assembly line (RM 10533). */
static int dollar_starts_command(const lexer *lx)
{
    int c = fold(raw_at(lx, lx->st.pos));
    return is_letter(c) || c == '*';
}

static void lex_directive(lexer *lx, const cchar *first)
{
    planc_token t;
    char name[40];
    size_t n = 0;
    int c, cmd;
    uint32_t body;

    start_token(&t, PLANC_TOK_DIRECTIVE, first);
    if (raw_at(lx, lx->st.pos) == '*') {
        advance(lx, 1);
        t.sub = PLANC_CMD_ASM;
    } else {
        while ((c = fold(raw_at(lx, lx->st.pos))) >= 0 &&
               (is_letter(c) || is_digit(c) || c == '-')) {
            if (n < sizeof name - 1)
                name[n++] = (char)c;
            advance(lx, 1);
        }
        name[n] = 0;
        cmd = find_command(name, n);
        if (cmd >= 0 && commands[cmd].planc_text) {
            t.sub = commands[cmd].id;
            t.text = fe_strndup(lx->res, commands[cmd].name, strlen(commands[cmd].name));
            t.text_len = (uint32_t)strlen(commands[cmd].name);
            finish_token(lx, &t);
            /* $EOF ends the reading of this source (RM 10627) */
            if (t.sub == PLANC_CMD_EOF)
                lx->stop = 1;
            return;
        }
        t.sub = cmd >= 0 ? (int)commands[cmd].id : PLANC_CMD_UNKNOWN;
        if (cmd < 0) {                         /* keep the name: the parser reports it */
            lx->st.column -= (uint32_t)(lx->st.pos - (t.offset + 1));
            lx->st.pos = t.offset + 1;
        }
    }
    while (is_blank(raw_at(lx, lx->st.pos)))
        advance(lx, 1);
    body = lx->st.pos;
    while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
        advance(lx, 1);
    t.text = fe_strndup(lx->res, lx->src->text + body, lx->st.pos - body);
    t.text_len = lx->st.pos - body;
    finish_token(lx, &t);
}

static void lex_simple(lexer *lx, const cchar *first, planc_tok_kind kind, int sub)
{
    planc_token t;
    start_token(&t, kind, first);
    t.sub = sub;
    finish_token(lx, &t);
}

/* Turns the whole of lx->src into tokens, ending with an end-of-file token. */
static void lex_source(lexer *lx)
{
    planc_result *res = lx->res;
    size_t first_token = res->ntokens;

    for (;;) {
        cchar ch;
        int c;

        if (lx->stop) {                      /* $EOF, or an error in an included file */
            planc_token t;
            memset(&t, 0, sizeof t);
            t.kind = PLANC_TOK_EOF;
            t.offset = lx->st.pos;
            t.line = lx->st.line;
            t.column = lx->st.column;
            stamp(lx, &t);
            fe_push_token(res, &t);
            break;
        }
        ch = rd(lx);

        if (ch.kind == C_EOF) {
            lex_simple(lx, &ch, PLANC_TOK_EOF, 0);
            break;
        }
        if (ch.kind == C_EOL) {
            /* the token covers the line end itself */
            planc_token t;
            start_token(&t, PLANC_TOK_EOS, &ch);
            t.sub = '\n';
            finish_token(lx, &t);
            continue;
        }
        if (ch.kind == C_BAD) {              /* '&' followed by text: probe LEX33 */
            planc_token t;
            start_token(&t, PLANC_TOK_ERROR, &ch);
            illegal_character(lx, &t);
            continue;
        }
        if (ch.kind == C_LIT) {              /* '%%' or '&&' outside a string */
            lex_run(lx, &ch);
            continue;
        }
        c = fold(ch.c);
        if (is_blank(c))
            continue;
        if (c < ' ' || c == 0x7F) {
            planc_token t;
            start_token(&t, PLANC_TOK_ERROR, &ch);
            own_error(lx, &t, PLANC_D_CONTROL_CHARACTER,
                      "control character in the source (what PLANC-500 does with it "
                      "is not measured)");
            continue;
        }
        if (is_letter(c))
            lex_word(lx, &ch);
        else if (is_digit(c))
            lex_number(lx, &ch);
        else if (c == '\'')
            lex_string(lx, &ch);
        else if (c == '#')
            lex_char(lx, &ch);
        else if (c == ';')
            lex_simple(lx, &ch, PLANC_TOK_EOS, ';');
        else if (c == '$') {
            if (dollar_starts_command(lx))
                lex_directive(lx, &ch);
            else
                lex_simple(lx, &ch, PLANC_TOK_EOS, '$');   /* probes LEX43, LEX59 */
        } else if (c == '_') {               /* probe LEX39 */
            planc_token t;
            start_token(&t, PLANC_TOK_ERROR, &ch);
            illegal_character(lx, &t);
        } else if (is_solo(c))
            lex_simple(lx, &ch, PLANC_TOK_PUNCT, c);
        else
            lex_run(lx, &ch);
    }
    fe_sort_tokens(res, first_token);
}

static void lexer_init(lexer *lx, planc_result *res, const planc_source *src, int file)
{
    memset(lx, 0, sizeof *lx);
    lx->src = src;
    lx->res = res;
    lx->file = file;
    lx->st.line = 1;
    lx->st.column = 1;
}

uint32_t fe_lex(planc_result *res, const planc_source *src, int file, uint32_t global_base)
{
    lexer lxs, *lx = &lxs;

    lexer_init(lx, res, src, file);
    lx->gbase = global_base;
    res->lexing++;
    lex_source(lx);
    res->lexing--;
    /* lines read: the one being read counts unless nothing of it was read yet */
    return lx->st.line - (lx->st.column == 1 ? 1u : 0u);
}

/* The text a macro call stands for. It is not a file of lines: the real compiler gives
 * every message about it the line number of the call, and its lines are not counted
 * (probe MAC03: an error in the second line of a body is reported on the line of each
 * call, and the count of lines compiled is that of the source). So every token made here -
 * and every message - gets the line and the column of the call. The offset stays the place
 * in `src`: the parser needs it to read the parameters of a call that stands in this
 * text. */
void fe_lex_expansion(planc_result *res, const planc_source *src, int file,
                      const planc_token *call)
{
    lexer lxs, *lx = &lxs;
    size_t first_token = res->ntokens, first_diag = res->ndiags, i;

    lexer_init(lx, res, src, file);
    lx->expansion = 1;
    res->lexing++;
    lex_source(lx);
    res->lexing--;
    for (i = first_token; i < res->ntokens; i++) {
        res->tokens[i].line = call->line;
        res->tokens[i].column = call->column;
        res->tokens[i].global_line = call->global_line;
    }
    for (i = first_diag; i < res->ndiags; i++) {
        res->diags[i].line = call->line;
        res->diags[i].column = call->column;
        res->diags[i].global_line = call->global_line;
    }
}
