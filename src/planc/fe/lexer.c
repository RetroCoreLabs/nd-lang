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
 *
 * Things a reader may look for here and that are left out on purpose:
 *
 *   - There is no column limit. Text beyond column 72 is compiled (probe LEX08: an
 *     undeclared name at column 93 is reported).
 *   - A '-' in front of a number is never part of the number: it is the minus operator
 *     (probe LEX42, "a -5" with a = 9 gives 4).
 *   - The word operators (MOD, ABS, AND, IN ...) and the standard routines (SIZE, OUTPUT
 *     ...) are NOT keywords. A program may declare them and the real compiler only warns
 *     (probe LEX58), so the lexer hands them out as identifiers and the parser finds them
 *     as names of the outermost scope.
 *
 * What is not measured, and gets a diagnostic of our own or is marked at its place below
 * (the list "Not measured here" at the end of the measurement file; PLAN.md 0b): '%%' and
 * '&&' outside a string, '$' followed by something that is neither a letter, '*' nor a
 * blank, control characters other than tab and the line ends, '#' as the last character
 * of a line, a reserved word cut to ten characters.
 *
 * What happens AFTER a malformed token: see illegal_character.
 */
#include "fe_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- character reader ------------------------------------------------------------- */

typedef enum
{
    C_CHAR, /* an ordinary character                                              */
    C_LIT,  /* a literal '%' or '&' that came from '%%' or '&&': never special     */
    C_EOL,  /* end of a source line                                                */
    C_EOF,
    C_BAD /* a single '&' followed by something other than blanks or a comment   */
} cc_kind;

typedef struct
{
    cc_kind kind;
    int c;
    /* where it started in the source */
    uint32_t offset;
    uint32_t line;
    uint32_t column;
} cchar;

typedef struct
{
    uint32_t pos;
    uint32_t line;
    uint32_t column;
    uint32_t line_start;
    uint32_t vcol; /* column of the next character in the real compiler's line buffer, where a
                      tab has become blanks (1 = first); `column` stays the byte column of the
                      tools */
    uint32_t pad;  /* blanks of the tab at `pos` still to be handed out */
} rd_state;

typedef struct
{
    const planc_source *src;
    planc_result *res;
    rd_state st;
    int quiet;             /* 1 while peeking: do not record comment tokens */
    int file;              /* index of this source in res->files */
    uint32_t gbase;        /* lines the compiler read before this source */
    int stop;              /* 1: no more of this source is read */
    int exit_stop;         /* 1: it stopped at a $EXIT; the end token then has sub 1 */
    int expansion;         /* 1: the source is the text a macro call stands for */
    uint32_t checked_line; /* the last line whose length was checked */
    int recheck;           /* 1: the text at st.pos is the carried-over rest of a PLANC-100 F
                              line that was too long; its length is checked as a line's */
    int macro_body;        /* 1: between a $MACRO and its $ENDMACRO (the real compiler's flag
                              08008F6C, set at 0800C302, cleared at 0800321D) */
} lexer;

/* Marks a token with the file it is in and the line number the real compiler would print. */
static void stamp(const lexer *lx, planc_token *t)
{
    t->file = (uint16_t)lx->file;
    t->global_line = lx->gbase + t->line;
}

/* One source byte without its parity bit. SINTRAN text files have the parity bit set on
 * some systems; the real compiler reads 7-bit and parity text alike (measured: the oracle
 * harness feeds 7-bit).
 *
 * Limit: that is measured for PLANC-500 G. PLANC-100 F compiles text without parity bits
 * too, but its summary line then says "(PARITY ERRORS)" (docs/be-nd100/nd100-vs-nd500.md);
 * nothing here tells the two cases apart.
 *
 * Every reader of source text must take the bit off the same way: text_at() in macros.inc
 * and source_piece() in support.c read the same bytes without going through here. */
static int raw_at(const lexer *lx, uint32_t pos)
{
    if (pos >= lx->src->len)
    {
        return -1;
    }
    return (uint8_t)lx->src->text[pos] & 0x7F;
}

static int is_eol_char(int c)
{
    return c == '\r' || c == '\n';
}

/* Consumes one line end: CR LF, LF or CR. */
static void take_eol(lexer *lx)
{
    int c = raw_at(lx, lx->st.pos);
    lx->st.pos++;
    if (c == '\r' && raw_at(lx, lx->st.pos) == '\n')
    {
        lx->st.pos++;
    }
    lx->st.line++;
    lx->st.column = 1;
    lx->st.vcol = 1;
    lx->st.pad = 0;
    lx->st.line_start = lx->st.pos;
}

static void advance(lexer *lx, uint32_t n)
{
    lx->st.pos += n;
    lx->st.column += n;
    lx->st.vcol += n;
}

/* The tab stops of the real compiler's line reader (the table at 08007B14, read 080017EF-
 * 08001848): a tab at column c becomes blanks up to the first stop above c, and the next
 * character lands in the column of the stop. Past the last stop a tab gives no blank. 0: none. */
static uint32_t tab_stop_after(uint32_t vcol)
{
    static const uint32_t stops[] = {8, 14, 30, 40, 50, 60, 70, 80};
    size_t i;
    for (i = 0; i < sizeof stops / sizeof stops[0]; i++)
    {
        if (stops[i] > vcol)
        {
            return stops[i];
        }
    }
    return 0;
}

/* Skips from the current '%' to (not including) the end of the line and records the
 * comment as a token for the editor. */
static void take_comment(lexer *lx)
{
    uint32_t start = lx->st.pos;
    uint32_t line = lx->st.line;
    uint32_t col = lx->st.column;
    while (raw_at(lx, lx->st.pos) >= 0 && !is_eol_char(raw_at(lx, lx->st.pos)))
    {
        advance(lx, 1);
    }
    if (!lx->quiet && lx->res->opt.keep_comments)
    {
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

/* A tab: the blanks up to the next tab stop, one at a time. Returns 1 when r holds a blank, 0
 * when the tab was dropped (past the last stop). */
static int rd_tab(lexer *lx, cchar *r)
{
    uint32_t stop = tab_stop_after(lx->st.vcol);
    if (lx->st.pad == 0)
    {
        if (stop == 0)
        { /* past the last stop: no blank at all */
            advance(lx, 1);
            lx->st.vcol--;
            return 0;
        }
        lx->st.pad = stop - lx->st.vcol;
    }
    lx->st.pad--;
    lx->st.vcol++;
    if (lx->st.pad == 0)
    {
        lx->st.pos++;
        lx->st.column++;
    }
    r->kind = C_CHAR;
    r->c = ' ';
    return 1;
}

/* An '&': one literal ampersand, a continuation of the statement on the next line, or a bad
 * character. Returns 1 when r holds a character, 0 when the lines were joined and the next
 * character is to be read. */
static int rd_amp(lexer *lx, cchar *r)
{
    uint32_t p;
    int d;
    /* '&&' is one literal ampersand (RM 3782). */
    if (raw_at(lx, lx->st.pos + 1) == '&')
    {
        advance(lx, 2);
        r->kind = C_LIT;
        return 1;
    }
    /* A single '&' continues the statement on the next line (RM 3485). Only
     * blanks or a comment may follow it on its line (probes LEX01, LEX33).
     *
     * Exactly ONE line end is taken. So '&' followed by an empty line joins that
     * empty line and the statement ends there, not on the line after (probe LEX32:
     * ILLEGAL SYNTAX "END OF STATEMENT" on the line after). A line that holds only
     * '&' is harmless for the same reason (probe LEX35). Do not make this skip
     * empty lines.
     *
     * This runs inside a string as well, because lex_string reads through rd():
     * a single '&' followed by text in a string is C_BAD (probe LEX21). */
    p = lx->st.pos + 1;
    while ((d = raw_at(lx, p)) == ' ' || d == '\t')
    {
        p++;
    }
    if (d < 0 || is_eol_char(d) || d == '%')
    {
        /* A '%' after the blanks starts a comment whatever follows it, "%%" too
         * (08001550; probe LEX92). */
        advance(lx, p - lx->st.pos);
        if (d == '%')
        {
            take_comment(lx);
        }
        if (raw_at(lx, lx->st.pos) >= 0)
        {
            take_eol(lx); /* the line end is swallowed: the lines are joined */
        }
        /* The first character of the line that is joined on is read raw: a '%', an
         * '&' or a control character there is not a comment, a continuation or
         * dropped, it is the literal character, which is ILLEGAL CHARACTER outside a
         * string (08001571; probes LEX91 and LEX93). NUL and DEL are dropped when the
         * line is read; a tab is blanks. */
        d = raw_at(lx, lx->st.pos);
        if (d == '%' || d == '&' || (d > 0 && d < ' ' && d != '\t' && !is_eol_char(d)))
        {
            r->offset = lx->st.pos;
            r->line = lx->st.line;
            r->column = lx->st.column;
            r->c = d;
            advance(lx, 1);
            r->kind = C_LIT;
            return 1;
        }
        return 0;
    }
    advance(lx, 1);
    r->kind = C_BAD;
    return 1;
}

/* Reads the next character through the comment/continuation layer. */
static cchar rd(lexer *lx)
{
    cchar r;
    for (;;)
    {
        int c = raw_at(lx, lx->st.pos);
        r.offset = lx->st.pos;
        r.line = lx->st.line;
        r.column = lx->st.column;
        r.c = c;
        if (c < 0)
        {
            r.kind = C_EOF;
            return r;
        }
        if (is_eol_char(c))
        {
            take_eol(lx);
            r.kind = C_EOL;
            r.c = '\n';
            return r;
        }
        if ((c < ' ' && c != '\t') || c == 0x7F)
        {
            /* A control character below 20H (except CR, handled above, and the tab) and DEL
             * are dropped without a message: the real compiler's line reader drops NUL, LF
             * and DEL and its character reader every other control character
             * (nd500/planc-500-g00.asm 080017DE, 080014F3; docs/measurements/
             * lexer-real-2026-10-15.md 1.1, 1.2; probes LEX74, LEX75). Until 2026-10-15 ours
             * gave an error of its own for these. This also holds inside a string. */
            advance(lx, 1);
            continue;
        }
        if (c == '\t')
        {
            /* A tab becomes blanks up to the next tab stop (see tab_stop_after; probe LEX86:
             * 'x<tab>y' printed as x, 14 blanks, y). The blanks are handed out one at a time
             * with `pad`; the tab itself is left when the last one has gone. */
            if (rd_tab(lx, &r))
            {
                return r;
            }
            continue;
        }
        if (c == '%')
        {
            /* '%%' is one literal percent (RM 3516, 3782). A single '%' is a comment to
             * the end of the line (RM 3502) - also inside a string (probe LEX20). */
            if (raw_at(lx, lx->st.pos + 1) == '%')
            {
                advance(lx, 2);
                r.kind = C_LIT;
                return r;
            }
            take_comment(lx);
            continue; /* the line end (or end of file) comes next */
        }
        if (c == '&')
        {
            if (rd_amp(lx, &r))
            {
                return r;
            }
            continue;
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

static int is_letter(int c)
{
    return c >= 'A' && c <= 'Z';
} /* after fold() */
static int is_digit(int c)
{
    return c >= '0' && c <= '9';
}
static int is_blank(int c)
{
    return c == ' ' || c == '\t';
} /* tab: probe LEX13 */

/* Characters that never join a run of operator characters. '.' and ',' measured in
 * probe LEX54; '(' ')' ';' by the same probe and the grammar; '\'' '#' '$' start their own
 * token kinds; '@' is the in-value identifier (RM 14040); '_' alone is ILLEGAL CHARACTER
 * (probe LEX39).
 *
 * The double quote is NOT one of them: it is an operator character like '+'. Measured in
 * probe MAC11, where the text 3+"Y" gives ILLEGAL SYNTAX "+"" - the run '+' '"' is one
 * token - and in probe MAC12, where a quote standing alone is named as the token """
 * (docs/measurements/macros-using-2026-10-12.md 1.6). Its only meaning is inside a macro
 * definition and a macro call, and those are read from the source text, not from tokens.
 *
 * Must stay in step with is_operator_char() in macros.inc, which repeats this list to know
 * whether a double quote in a macro body goes on a run of operator characters. A character
 * added or taken out here has to be added or taken out there. */
static int is_solo(int c)
{
    return c == '(' || c == ')' || c == ',' || c == '.' || c == ';' || c == '\'' || c == '#' ||
           c == '$' || c == '@' || c == '_';
}

/* A character that goes on with a run of operator characters: class 3 or class 9 of the real
 * compiler's table (nd500/planc-500-g00.asm 08000F3B-08000F87: the loop goes on while the class
 * is 3 or 9). '.' starts a run (lex_source) but never goes on with one. '$' (class 9) never
 * starts a run - at the start of a token it is a command (lex_source) - but goes on with one:
 * "+$" is ONE token (probe LEX77; "+$+", "+$X" and "<$" measured the same way, BUGS.md K2-1).
 * The literal % or & (C_LIT, class 0) ends a run: it is ILLEGAL CHARACTER on its own (probe
 * LEX73).
 *
 * That "...&" and a next line that starts with $ENDMACRO do not join into one run comes from
 * the macro body mode (lexer.macro_body, lex_run): there a double quote at the start of a token
 * is a token of its own, as in the real scanner (08000E4D), so "p1""p2"& ends in a lone quote
 * and the $ENDMACRO is a command (probe MAC20). */
static int is_run_char(const cchar *ch)
{
    int c;
    if (ch->kind != C_CHAR)
    {
        return 0;
    }
    c = fold(ch->c);
    if (c <= ' ' || c >= 0x7F)
    {
        return 0;
    }
    if (c == '$')
    {
        return 1;
    }
    return !is_letter(c) && !is_digit(c) && !is_solo(c);
}

/* ---- tables ----------------------------------------------------------------------- */

/* The keywords, in the order of planc_keyword in planc.h (the index IS the enum value: the
 * two must stay in step).
 *
 * The manual lists 71 keywords (RM 3389-3407). Six of them are missing here on purpose:
 * COMMON, INLINE, REFERENCE, SPECIAL, STANDARD and SYSTEM are ordinary names in the real
 * compiler - declaring one gives no message at all and the program runs (probes KW01,
 * KW02, KW21, KW27, KW29, KW30, DCL30; docs/measurements/preprocessor-keywords-2026-10-11.md).
 * The parser knows them by their text where the grammar wants them. Do not add them: a
 * program with a parameter named `system` would stop compiling. UNSIGNED and PUBLIC (words
 * of later compiler versions) are ordinary names too (probes KW40, KW41).
 *
 * The 65 that are here are not truly reserved either: in the real compiler each is a
 * predeclared name, and declaring it gives only the warning IDENTIFIER ALREADY
 * SPECIFIED/DECLARED (probes DCL31, KW03-KW36). PACK, USING and ENDUSING are predeclared
 * in version G the same way (probes KW37-KW39) and are not in this table; the parser
 * takes them as names.
 *
 * Limit: what a redeclared keyword means in the lines after it is not measured, except
 * that PROGRAM, MODULE and TYPE keep working at the start of a statement (probes KW06,
 * KW14, KW33). Declaring NIL, TRUE, OVERFLOW, POINTERERROR, RANGEERROR, ROUTINEERROR,
 * STACKERROR or INTEGER1 makes the real compiler never finish (a fault of that compiler),
 * so there is nothing to copy for those. */
static const char *const kw_names[PLANC_KW_COUNT] = {
    "",          "ALIAS",      "ARRAY",     "ASSERT",       "ASSERTFALSE", "BITS",
    "BOOLEAN",   "BYTE",       "BYTES",     "CASE",         "CONSTANT",    "DO",
    "ELSE",      "ELSIF",      "ENDCASE",   "ENDDO",        "ENDFOR",      "ENDIF",
    "ENDMODULE", "ENDON",      "ENDRECORD", "ENDROUTINE",   "ENUMERATION", "ERRCODE",
    "ERRETURN",  "EXITFOR",    "EXITWHILE", "EXPORT",       "FALSE",       "FOR",
    "GO",        "IF",         "IMPORT",    "INCASE",       "INTEGER",     "INTEGER1",
    "INTEGER2",  "INTEGER4",   "LABEL",     "MODULE",       "NIL",         "ON",
    "OVERFLOW",  "PACKED",     "POINTER",   "POINTERERROR", "PRECISION",   "PROGRAM",
    "RANGE",     "RANGEERROR", "READ",      "REAL",         "REAL8",       "RECORD",
    "RETURN",    "REVERSE",    "ROUTINE",   "ROUTINEERROR", "SET",         "STACKERROR",
    "THEN",      "TRUE",       "TYPE",      "VOID",         "WHILE",       "WRITE"};

static const char *const op_names[PLANC_OP_COUNT] = {
    "",   "+",  "-", "*",  "/", "**",  "=",   "><",    ">",   "<",  ">=",  "<=",  "=:", ":=:",
    "++", "--", ":", ":=", "?", "ABS", "MOD", "SHIFT", "AND", "OR", "XOR", "NOT", "IN"};

const char *planc_keyword_name(planc_keyword kw)
{
    return (kw > 0 && kw < PLANC_KW_COUNT) ? kw_names[kw] : "";
}

const char *planc_op_name(planc_op op)
{
    return (op > 0 && op < PLANC_OP_COUNT) ? op_names[op] : "";
}

/* A whole identifier is compared, not its first ten characters. Some reserved words are
 * longer than ten (ROUTINEERROR and POINTERERROR are 12, ENUMERATION and ASSERTFALSE 11),
 * so the full spelling is needed to tell them from a user's name. Whether the real compiler
 * takes ROUTINEERR as the keyword is not measured; see PLAN.md 0b.
 *
 * (This comment once broke off in the middle of its first sentence - "no reserved word is
 * longer than..." - which is the opposite of the fact; rewritten 2026-10-12.)
 *
 * Only the first ten characters of a name are looked up: the real compiler copies ten
 * characters of a name and finds its symbol-table entry by them (nd500/planc-500-g00.asm
 * 0800BF6E, 0800BD99; docs/measurements/lexer-real-2026-10-15.md section 2). So ENUMERATIO,
 * ENUMERATIONX, ROUTINEERR and ENDROUTINEX are the keywords ENUMERATION, ROUTINEERROR and
 * ENDROUTINE (probe LEX89: ENUMERATIO and ASSERTFALS give IDENTIFIER ALREADY SPECIFIED/DECLARED
 * when declared). A token keeps its full text. */
static planc_keyword find_keyword(const char *s, uint32_t n)
{
    int i;
    size_t nn = n < 10 ? n : 10;
    for (i = 1; i < PLANC_KW_COUNT; i++)
    {
        size_t kn = strlen(kw_names[i]);
        if (kn > 10)
        {
            kn = 10;
        }
        if (kn == nn && memcmp(kw_names[i], s, nn) == 0)
        {
            return (planc_keyword)i;
        }
    }
    return PLANC_KW_NONE;
}

/* Looks a run of operator characters up as a whole. Only the entries up to '?' are
 * searched: the names after it in op_names (ABS, MOD, SHIFT, AND, OR, XOR, NOT, IN) are
 * words, and words reach the parser as identifiers (probe LEX58) - op_names only holds
 * their spelling for planc_op_name().
 *
 * The valid runs are the ones seen to compile on PLANC-500 G (probes LEX01, LEX42, LEX44).
 * They are NOT taken from the operator table of the scanned manual, which is damaged right
 * there: it prints '=:' as '=' and ':=:' as ':=' (RM 3423-3424). Any other run is one
 * token with PLANC_OP_UNKNOWN. So "a=-1" is an error (the run is '=-') and a unary minus
 * must be kept apart from the operator before it (probes LEX41, LEX42); do not split
 * unknown runs into known operators to be helpful. */
static planc_op find_run(const char *s, uint32_t n)
{
    int i;
    for (i = PLANC_OP_PLUS; i <= PLANC_OP_QUESTION; i++)
    {
        if (strlen(op_names[i]) == n && memcmp(op_names[i], s, n) == 0)
        {
            return (planc_op)i;
        }
    }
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
    if (t->kind == PLANC_TOK_EOS && t->sub == '\n' && t->length > 1)
    {
        /* A line end is one character of the source whatever bytes end the line: CR LF (a file
         * checked out on Windows) and LF give the same token. Without this a message placed
         * on a line end inside a macro expansion, which carries the call's position but the
         * body's length, was one column wider on Windows (tutorial ch15/T1505, modern marker
         * "^~" instead of "^"). */
        t->length = 1;
    }
    stamp(lx, t);
    if (t->kind == PLANC_TOK_DIRECTIVE && t->sub == PLANC_CMD_MACRO)
    {
        lx->macro_body = 1;
    }
    else if (t->kind == PLANC_TOK_DIRECTIVE && t->sub == PLANC_CMD_ENDMACRO)
    {
        lx->macro_body = 0;
    }
    fe_push_token(lx->res, t);
}

/* The real compiler's answer to a malformed token: one "ILLEGAL CHARACTER", and its scanner
 * then drops the rest of the source line TOGETHER WITH its line end (08000DF7 sets the line
 * position and length to 0), so the next symbol comes from the next line; in an included
 * file it also leaves that file (PRE04). That is what is done here. What follows is decided
 * by the error catchers of the parser (parse.c, catcher_skip and the functions around it;
 * read in nd500/planc-500-g00.asm and checked against probes LEX02, LEX04, LEX31, LEX62,
 * LEX65-LEX67, LEX69, LEX71, LEX72: docs/measurements/recovery-2026-10-15.md).
 *
 * bad_call() in macros.inc turns a macro call that cannot be carried out into the same
 * thing: one error token that takes the rest of its line and the line end. The parser
 * finds a token's message by the token's file and offset, as set here. */
static void scanner_error(lexer *lx, planc_token *t, planc_diag_id id, const char *text)
{
    int c;
    while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
    {
        advance(lx, 1);
    }
    t->kind = PLANC_TOK_ERROR;
    t->sub = id;
    t->length = lx->st.pos - t->offset;
    t->text = fe_strndup(lx->res, lx->src->text + t->offset, t->length);
    t->text_len = t->length;
    stamp(lx, t);
    fe_diag(lx->res, PLANC_SEV_ERROR, id, 1, t, text);
    if (c >= 0)
    {
        take_eol(lx);
    }
    /* In an included file the real compiler reads no more of that file after this error:
     * the listing goes straight on with the line after the $INCLUDE (probe PRE04). The
     * text of a macro call is not a file: what the real compiler does there with the rest
     * of an included file is not measured, and nothing is stopped.
     * ILLEGAL CHARACTER in an included file: the file stops when the PARSER reads the
     * token, not here, because a $IF may skip the line, and then PLANC-500 G gives no
     * message and reads the rest of the file (probe tests/oracle/pre/LKN20: output 7 77).
     * include_file in directives.inc marks the token and stop_included_file ends the file.
     * The other scanner errors are not measured in skipped included text and still stop
     * the file here. */
    if (lx->file != 0 && !lx->expansion &&
        !(id == PLANC_D_ILLEGAL_CHARACTER && lx->res->include_stop_later))
    {
        lx->stop = 1;
    }
    fe_push_token(lx->res, t);
}

static void illegal_character(lexer *lx, planc_token *t)
{
    scanner_error(lx, t, PLANC_D_ILLEGAL_CHARACTER, planc_message_text(PLANC_D_ILLEGAL_CHARACTER));
}

/* A diagnostic of our own (from_compiler = 0), for a case where neither the manual nor a
 * probe says what PLANC-500 G does. It is an error on purpose: the lexer never picks a
 * behaviour for something that was not measured. The word-for-word comparison with the
 * real compiler (tests/unit/test_diag_text.c) leaves these messages out. Unlike
 * illegal_character() nothing more of the line is dropped. */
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
    int prev_us = 0;
    int bad = 0;
    planc_keyword kw;

    start_token(&t, PLANC_TOK_IDENT, first);
    fe_buf_init(&b);
    fe_buf_put(&b, fold(first->c));
    for (;;)
    {
        cchar n = peek(lx);
        int c = fold(n.c);
        if (n.kind != C_CHAR || !(is_letter(c) || is_digit(c) || c == '_'))
        {
            break;
        }
        rd(lx);
        if (c == '_' && prev_us)
        {
            bad = 1;
        }
        prev_us = (c == '_');
        fe_buf_put(&b, c);
    }
    if (prev_us)
    {
        bad = 1;
    }
    if (bad)
    {
        fe_buf_free(&b);
        illegal_character(lx, &t);
        return;
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    kw = find_keyword(b.p, b.n);
    if (kw != PLANC_KW_NONE)
    {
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

static int is_B(int c)
{
    return c == 'B';
}
static int is_E(int c)
{
    return c == 'E';
}
static int is_point(int c)
{
    return c == '.';
}
static int is_minus(int c)
{
    return c == '-';
}
static int is_glue(int c)
{
    return is_letter(c) || is_digit(c) || c == '.' || c == '_';
}
static int is_hash(int c)
{
    return c == '#';
}

/* Only the first 17 digits of a number count; later digits are ignored (nd500/planc-500-g00.asm
 * 08000FED; probe LEX79: 123456789012345678 is 12345678901234567). An exponent above 76 is an
 * error (08001200; probe LEX82: 1.0E77, not 1.0E76). */
#define NUMBER_DIGITS 17
#define EXPONENT_MAX  76
/* After the B of an octal number only a letter or a digit is glued to it; "7B." and "7B_" end
 * the number at the B (08001063-080010A4; probe LEX78). */
static int is_glue_B(int c)
{
    return is_letter(c) || is_digit(c);
}

/* What a helper of lex_number tells it: the token is complete (NUM_OK), a message was given and
 * the buffer freed (NUM_DONE), or the number is ILLEGAL CHARACTER (NUM_BAD, the caller frees
 * the buffer and gives the message). */
enum
{
    NUM_OK,
    NUM_DONE,
    NUM_BAD
};

/* A based number base#digits# (08001 15D-080011F9; probe LEX80: 2#101# is 5, 16#FF# is
 * 255, 36#Z# is 35). The base is the decimal number before the #, 2 to 36 (LEX81: 37#1#
 * and 1#0# are "Illegal number base"). A digit is c-'0' for a digit and c-'A'+10 for
 * anything else; a value below 0 or not below the base is ILLEGAL CHARACTER (LEX81:
 * 8#9#). LIMIT: what the real scanner does after the closing # (its number loop goes
 * on) is not read to the end; here the number ends there. */
static int lex_number_based(lexer *lx, planc_token *t, fe_buf *b, uint32_t dec)
{
    uint32_t base = dec;
    uint32_t value = 0;

    rd(lx);
    fe_buf_put(b, '#');
    if (base < 2 || base > 36)
    {
        fe_buf_free(b);
        scanner_error(lx, t, PLANC_D_ILLEGAL_NUMBER_BASE,
                      planc_message_text(PLANC_D_ILLEGAL_NUMBER_BASE));
        return NUM_DONE;
    }
    for (;;)
    {
        cchar n = peek(lx);
        int ch = fold(n.c);
        int d;
        if (n.kind == C_CHAR && ch == '#')
        {
            rd(lx);
            fe_buf_put(b, '#');
            break;
        }
        d = is_digit(ch) ? ch - '0' : ch - 'A' + 10;
        if (n.kind != C_CHAR || d < 0 || (uint32_t)d >= base)
        {
            fe_buf_free(b);
            illegal_character(lx, t);
            return NUM_DONE;
        }
        rd(lx);
        fe_buf_put(b, ch);
        value = (value * base) + (uint32_t)d;
    }
    t->sub = 10;
    t->ivalue = value;
    if (peek_is(lx, is_glue_B))
    {
        return NUM_BAD;
    }
    return NUM_OK;
}

/* The exponent of a real, from the 'E' on: 'E' ['-'] digits. */
static int lex_number_exponent(lexer *lx, planc_token *t, fe_buf *b)
{
    int digits = 0;
    uint32_t exponent = 0;

    rd(lx);
    fe_buf_put(b, 'E');
    if (peek_is(lx, is_minus))
    {
        rd(lx);
        fe_buf_put(b, '-');
    }
    while (peek_is(lx, is_digit))
    {
        int d = rd(lx).c;
        fe_buf_put(b, d);
        digits++;
        if (exponent <= 1000u)
        {
            exponent = (exponent * 10u) + (uint32_t)(d - '0');
        }
    }
    if (digits == 0)
    {
        return NUM_BAD;
    }
    if (exponent > EXPONENT_MAX)
    {
        fe_buf_free(b);
        scanner_error(lx, t, PLANC_D_EXPONENT_TOO_LARGE,
                      planc_message_text_for(PLANC_D_EXPONENT_TOO_LARGE,
                                             lx->res->opt.target_machine));
        return NUM_DONE;
    }
    return NUM_OK;
}

/* A decimal integer or a real: digits ['.' [digits]] [exponent]. */
static int lex_number_decimal(lexer *lx, planc_token *t, fe_buf *b, uint32_t dec)
{
    int is_real = 0;

    t->sub = 10;
    t->ivalue = dec;
    if (peek_is(lx, is_point))
    {
        is_real = 1;
        rd(lx);
        fe_buf_put(b, '.');
        while (peek_is(lx, is_digit))
        {
            fe_buf_put(b, rd(lx).c);
        }
    }
    if (peek_is(lx, is_E))
    {
        int r;
        is_real = 1;
        r = lex_number_exponent(lx, t, b);
        if (r != NUM_OK)
        {
            return r;
        }
    }
    if (peek_is(lx, is_glue))
    {
        return NUM_BAD;
    }
    if (is_real)
    {
        t->kind = PLANC_TOK_REAL;
        t->sub = 0;
        t->ivalue = 0;
    }
    return NUM_OK;
}

/* Numbers (RM 3537-3621 and the "Numbers" table of the measurement file):
 *   decimal   digits
 *   octal     digits 'B'                      8 or 9 in it: ILLEGAL CHARACTER
 *   real      digits '.' [digits] [exponent]   or   digits exponent
 *   exponent  'E' ['-'] digits                 no '+', no blank
 * Anything alphanumeric or a '.' glued to the end is ILLEGAL CHARACTER.
 * An integer is taken modulo 2^32 without any message (probes LEX37, LEX38, LEX45), which
 * is what unsigned 32-bit arithmetic in C does.
 *
 * Evidence for the single rows ("Numbers" table of the measurement file):
 *   - 8 or 9 in an octal number: probes LEX04, LEX51;
 *   - something glued to the end (5abc, 12B3, 2THEN, 12AB, 1B2B, 0.5B): probes LEX16,
 *     LEX26, LEX31, LEX49, LEX50, LEX52;
 *   - "11." with an empty fraction is a real (probes LEX10, LEX53);
 *   - '+' in the exponent, no exponent digits, a second '.': probes LEX05, LEX48; a blank
 *     inside ("1.5E 2"): probe LEX25;
 *   - ".5" is not a number at all: the '.' is punctuation and the parser reports
 *     ILLEGAL SYNTAX "." (probe LEX07);
 *   - "1E5", an exponent without a point, is taken where a REAL is wanted (probe LEX24).
 *     The manual does not list that form (RM 3617); it is read as a real because the real
 *     compiler takes it.
 *
 * Limits:
 *   - The 2^32 wrap is the ND-500's. On the ND-100 INTEGER is 16 bits and a constant that
 *     does not fit is cut with no message (docs/be-nd100/nd100-vs-nd500.md); that cut is
 *     not made here - the token always carries the 32-bit value.
 *   - A REAL token keeps only its text (upper case), no value. Nothing converts it yet,
 *     and everything with REAL is refused later on every target: the real compiler under
 *     nd500x makes wrong real constants, so there is no oracle (BUGS.md B3). Do not
 *     convert it with the host's strtod() here: the ND-500's real format and rounding are
 *     the machine's, not the host's. */
static void lex_number(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;
    uint32_t dec = 0;
    uint32_t oct = 0;
    int has89 = 0;
    int c;
    int counted = 0;
    int r;

    start_token(&t, PLANC_TOK_INT, first);
    fe_buf_init(&b);
    c = first->c;
    for (;;)
    {
        fe_buf_put(&b, c);
        if (counted < NUMBER_DIGITS)
        {
            counted++;
            dec = (dec * 10u) + (uint32_t)(c - '0');
            oct = (oct * 8u) + (uint32_t)(c - '0');
            if (c > '7')
            {
                has89 = 1;
            }
        }
        if (!peek_is(lx, is_digit))
        {
            break;
        }
        c = rd(lx).c;
    }
    if (lx->res->opt.target_machine != 100 && peek_is(lx, is_hash))
    {
        /* PLANC-100 F has no based numbers: a # behind a number starts a character constant
         * (probe FLEX80, FLEX81). */
        r = lex_number_based(lx, &t, &b, dec);
    }
    else if (peek_is(lx, is_B))
    {
        rd(lx);
        t.sub = 8;
        t.ivalue = oct;
        r = (has89 || peek_is(lx, is_glue_B)) ? NUM_BAD : NUM_OK;
    }
    else
    {
        r = lex_number_decimal(lx, &t, &b, dec);
    }
    if (r == NUM_DONE)
    {
        return;
    }
    if (r == NUM_BAD)
    {
        fe_buf_free(&b);
        illegal_character(lx, &t);
        return;
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    fe_buf_free(&b);
    finish_token(lx, &t);
}

/* '#' takes the next source character as it is: no case folding, and '%', '&', '\'' are
 * written once (RM 3754-3766; probes LEX01, LEX14). It bypasses the character reader.
 * A blank counts: "# " is 32 (probe LEX14). The parity bit is taken off (raw_at).
 *
 * Not measured: '#' as the last character of a line (measurement file, "Not measured
 * here"). It is an error of our own, not a guess at a value. */
static void lex_char(lexer *lx, const cchar *first)
{
    planc_token t;
    int c = raw_at(lx, lx->st.pos);

    start_token(&t, PLANC_TOK_CHAR, first);
    if (c < 0)
    {
        own_error(lx, &t, PLANC_D_CHAR_LITERAL_AT_LINE_END,
                  "'#' at the end of the file: no character follows it");
        return;
    }
    if (is_eol_char(c))
    {
        /* At a line end the value is 13 (CR) and the line end is used up: the statement goes
         * on with the next line (08001290; probe LEX85: OUTPUT(1,'I4',# <line end> ) prints 13). */
        t.ivalue = 13;
        take_eol(lx);
        finish_token(lx, &t);
        return;
    }
    if (c == '\t')
    {
        c = ' '; /* the real line buffer holds the first blank of the tab (08001290) */
    }
    advance(lx, 1);
    t.ivalue = (uint32_t)c;
    finish_token(lx, &t);
}

/* Strings (RM 3770-3791 and the measurement file): the value keeps its case; "''" is one
 * apostrophe; '%%' and '&&' arrive from the reader as literals; a line end inside the
 * string does not end it and is kept as one carriage return (probe LEX19); '$' is an
 * ordinary character here - OUTPUT gives it its meaning at run time (probe LEX18).
 *
 * The string is read through rd(), the comment and continuation layer. That is why
 *   - a single '%' in a string starts a comment and the string goes on on the next line
 *     (probe LEX20: the string swallowed the following lines);
 *   - a single '&' followed by text in a string is ILLEGAL CHARACTER, and the string ends
 *     at the error (probes LEX21, LEX57).
 * Do not read strings with raw_at() "to keep '%' and '&' as they are": the real compiler
 * does not.
 *
 * '$' is kept as it stands, also '$$' (probe LEX18: the object holds 61 24 62 24 24 63 for
 * 'a$b$$c'). Turning '$' into a line end and '$$' into one '$' is the work of the OUTPUT
 * routine at run time (#UTBY; src/planc/runtime/planc_io.c for the host); doing it here would break
 * every string that is not printed.
 *
 * A string that is not closed: the real compiler prints nothing, swallows the rest of the
 * file and goes on reading its command input as source (probe LEX12). There is nothing to
 * copy there, so it is an error of our own. */
#define STRING_MAX                                                                                 \
    140 /* a 141st character: INSUFFICIENT BUFFER SPACE FOR COMPILER (0800764C; LEX88) */

static void lex_string(lexer *lx, const cchar *first)
{
    planc_token t;
    fe_buf b;

    start_token(&t, PLANC_TOK_STRING, first);
    fe_buf_init(&b);
    for (;;)
    {
        cchar ch = rd(lx);
        if (ch.kind == C_EOF)
        {
            fe_buf_free(&b);
            own_error(lx, &t, PLANC_D_UNTERMINATED_STRING,
                      "string is not closed before the end of the file "
                      "(PLANC-500 prints nothing and reads on)");
            return;
        }
        if (ch.kind == C_EOL)
        {
            /* A line end inside a string puts ONE character into it: carriage return.
             * Measured in the object file of probe LEX19: 'abc<line end>def' is stored
             * as 61 62 63 0D 64 65 66. (Printed, it looks like "abcdef", which is why the
             * first reading of that probe missed it; the run of our own program against
             * the real one found it.)
             *
             * What was believed before: "the line end adds nothing". That was read from
             * the printed output and is wrong. The carriage return must stay: without it
             * the data of every program with such a string is one byte short and the
             * final file cannot match the real one (PLAN.md, "the final files must
             * match"). One character whatever the host's line end is - CR LF, LF or CR
             * (rd() hands all three over as one C_EOL).
             *
             * Not measured: a line end inside a string in PLANC-100 (nothing learnt on the
             * ND-500 may be assumed for the ND-100). */
            if (b.n >= STRING_MAX)
            {
                goto full;
            }
            fe_buf_put(&b, '\r');
            continue;
        }
        if (ch.kind == C_BAD)
        {
            fe_buf_free(&b);
            illegal_character(lx, &t); /* probe LEX21 */
            return;
        }
        if (ch.kind == C_CHAR && ch.c == '\'')
        {
            cchar n = peek(lx);
            if (n.kind == C_CHAR && n.c == '\'')
            {
                if (b.n >= STRING_MAX)
                {
                    goto full;
                }
                rd(lx);
                fe_buf_put(&b, '\'');
                continue;
            }
            break;
        }
        if (b.n >= STRING_MAX)
        {
            goto full;
        }
        fe_buf_put(&b, ch.c);
    }
    t.text = fe_strndup(lx->res, b.p, b.n);
    t.text_len = b.n;
    fe_buf_free(&b);
    finish_token(lx, &t);
    return;
full:
    fe_buf_free(&b);
    scanner_error(lx, &t, PLANC_D_BUFFER_SPACE, planc_message_text(PLANC_D_BUFFER_SPACE));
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
    /* Between $MACRO and $ENDMACRO a double quote at the start of a token is a token of its own
     * (nd500/planc-500-g00.asm 08000E4D: kind 7 while 08008F6C is set; the run reader is not
     * entered). Inside a run it goes on with the run as anywhere else (08000F6A). */
    while (!(lx->macro_body && first->c == '"'))
    {
        cchar n = peek(lx);
        if (!is_run_char(&n))
        {
            break;
        }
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
 * usual, 0 = by the rest of its line, taken as it is. `not_on`: the one real compiler that
 * was MEASURED not to have the command (100 = PLANC-100 F, 500 = PLANC-500 G), 0 = none.
 *
 * Where the names come from: the list PLANC-500 G itself prints with HELP is
 * CALL-HIERARCHY, COMPILE, CONSTANT, CROSS-REFERENCE, DEBUG-MODE, EXIT, INCLUDE,
 * LIBRARY-MODE, LINE-BIAS, LINKAGE-REFERENCE, LIST, MODULE-LIBRARY-MODE,
 * MESSAGE-TO-TERMINAL, CPU-EXTENSION, OPTION, REAL-PRECISION
 * (docs/measurements/preprocessor-keywords-2026-10-11.md). IF, ELSIF, ELSE,
 * ENDIF, THEN, TARGET-MACHINE, INCLUDE, EOF, MACRO and ENDMACRO are measured in source
 * text (probes PRE01-PRE06, MACnn). DATE is not in the HELP list but works in version G
 * (tutorial program ch15/T1509, docs/tutorial/new-findings.md B.12).
 *
 * Measured 2026-10-12 (docs/measurements/commands-2026-10-12.md; the probes are
 * tests/oracle/pre/CMDnn for PLANC-500 G and tests/oracle100-fe/CHnn for PLANC-100 F).
 * Believed before: "no measurement and no manual line for KILL, EJECT, SEPARATE-DATA and
 * ND100-EXTENDED; that they exist in PLANC-500 G is not checked".
 *   - KILL (RM 10721), EJECT (RM 10970), SEPARATE-DATA (RM 10984): both compilers take
 *     them (CMD20, CMD19, CMD01; CH08, CH09, CH01).
 *   - ND100-EXTENDED (RM 10998): PLANC-100 F takes it (CH02); PLANC-500 G answers
 *     INVALID COMMAND (CMD02). So for the ND-500 it is not in the table.
 *   - CPU-EXTENSION (UG 7709): PLANC-500 G takes it (CMD03, CMD13-CMD15); PLANC-100 F
 *     answers INVALID COMMAND (CH03).
 *   - COMPILE, EXIT and HELP are commands of the compiler's own prompt. They are in the
 *     table because the real compiler matches a short name against them too: "$CO" is
 *     AMBIGUOUS COMMAND (CONSTANT or COMPILE, probe CMD30). "$HELP" in a source is taken
 *     without a message (CMD31) and "$EXIT" after the last ENDMODULE too (CMD32).
 *
 * What the parser does with each command is command() in directives.inc. */
static const struct
{
    const char *name;
    planc_cmd id;
    int planc_text;
    int not_on;
    int whole; /* 1: the name is taken only when written in full (see find_command) */
} commands[] = {{"IF", PLANC_CMD_IF, 1, 0, 1},
                {"ELSIF", PLANC_CMD_ELSIF, 1, 0, 1},
                {"ELSE", PLANC_CMD_ELSE, 1, 0, 1},
                {"ENDIF", PLANC_CMD_ENDIF, 1, 0, 1},
                {"THEN", PLANC_CMD_THEN, 1, 0, 1},
                {"CONSTANT", PLANC_CMD_CONSTANT, 1, 0, 0},
                {"KILL", PLANC_CMD_KILL, 1, 0, 0},
                {"TARGET-MACHINE", PLANC_CMD_TARGET_MACHINE, 1, 0, 0},
                {"DATE", PLANC_CMD_DATE, 1, 0, 0},
                {"EOF", PLANC_CMD_EOF, 1, 0, 0},
                {"INCLUDE", PLANC_CMD_INCLUDE, 0, 0, 0},
                {"MACRO", PLANC_CMD_MACRO, 0, 0, 0},
                {"ENDMACRO", PLANC_CMD_ENDMACRO, 0, 0, 0},
                {"LIST", PLANC_CMD_LIST, 0, 0, 0},
                {"OPTION", PLANC_CMD_OPTION, 0, 0, 0},
                {"EJECT", PLANC_CMD_EJECT, 0, 0, 0},
                {"LINE-BIAS", PLANC_CMD_LINE_BIAS, 0, 0, 0},
                {"CALL-HIERARCHY", PLANC_CMD_CALL_HIERARCHY, 0, 0, 0},
                {"CROSS-REFERENCE", PLANC_CMD_CROSS_REFERENCE, 0, 0, 0},
                {"LINKAGE-REFERENCE", PLANC_CMD_LINKAGE_REFERENCE, 0, 0, 0},
                {"DEBUG-MODE", PLANC_CMD_DEBUG_MODE, 0, 0, 0},
                {"LIBRARY-MODE", PLANC_CMD_LIBRARY_MODE, 0, 0, 0},
                {"MODULE-LIBRARY-MODE", PLANC_CMD_MODULE_LIBRARY_MODE, 0, 0, 0},
                {"MESSAGE-TO-TERMINAL", PLANC_CMD_MESSAGE_TO_TERMINAL, 0, 0, 0},
                {"CPU-EXTENSION", PLANC_CMD_CPU_EXTENSION, 0, 100, 0},
                {"REAL-PRECISION", PLANC_CMD_REAL_PRECISION, 0, 0, 0},
                {"SEPARATE-DATA", PLANC_CMD_SEPARATE_DATA, 0, 0, 0},
                {"ND100-EXTENDED", PLANC_CMD_ND100_EXTENDED, 0, 500, 0},
                {"COMPILE", PLANC_CMD_COMPILE, 0, 0, 0},
                {"EXIT", PLANC_CMD_EXIT, 0, 0, 0},
                {"HELP", PLANC_CMD_HELP, 0, 0, 0},
                /* Rows read in the real tables 2026-12-12 (BUGS.md B26). G's table 08007C1C
                 * and F's (rows from byte 2304CH of nd100/PLANC-100-F00.PROG, five words:
                 * flag, code, text, 0, last index) give the same codes to the same names:
                 * XREF 4, NOLIST 0FH, OBLIST 1FH, LOAD 5, PROG-FILE 7, DEFINE 24H,
                 * OVERLAY 27H, LINK-TO 28H. In G's jump table 08008778 XREF goes to the
                 * handler of CROSS-REFERENCE (code 8) and LINKAGE-REFERENCE (26H),
                 * 08002E6E, which tells the codes apart only by 26H (08002F04): so XREF
                 * is CROSS-REFERENCE. NOLIST (08002CB4) sets what LIST OFF sets
                 * (08002C3D-08002CAA) and reads no parameter. OBLIST (08002943) sets what
                 * OPTION OBLIST ON sets (08002B01-08002B0C) and reads no parameter.
                 * Probes tests/oracle/pre/QP27-QP40 and tests/oracle100-fe/QP27-QP40. */
                {"XREF", PLANC_CMD_CROSS_REFERENCE, 0, 0, 0},
                {"NOLIST", PLANC_CMD_NOLIST, 0, 0, 0},
                {"OBLIST", PLANC_CMD_OBLIST, 0, 0, 0},
                {"DEFINE", PLANC_CMD_DEFINE, 0, 500, 0},
                {"LINK-TO", PLANC_CMD_LINK_TO, 0, 500, 0},
                {"LOAD", PLANC_CMD_LOAD, 0, 500, 0},
                {"OVERLAY", PLANC_CMD_OVERLAY, 0, 500, 0},
                {"PROG-FILE", PLANC_CMD_PROG_FILE, 0, 500, 0}};

/* Does `given` name `full`? Each part between dashes may be cut short on its own
 * (RM 10555: "$Ta-Ma" is TARGET-MACHINE, probe PRE03; UG 5264). */
static int names_command(const char *given, size_t n, const char *full)
{
    size_t g = 0;
    for (;;)
    {
        size_t part = 0;
        while (g < n && given[g] != '-' && *full && *full != '-')
        {
            if (given[g] != *full)
            {
                return 0;
            }
            g++;
            full++;
            part++;
        }
        if (part == 0)
        {
            return 0;
        }
        while (*full && *full != '-') /* the rest of this part was cut off */
        {
            full++;
        }
        if (g == n)
        {
            return 1; /* later parts may be left out too */
        }
        if (given[g] != '-')
        {
            return 0;
        }
        g++;
        if (*full != '-')
        {
            return 0;
        }
        full++;
    }
}

/* One row of the table above, for planc --grammar (planc.h). */
const char *planc_command_name(size_t index, int *not_on)
{
    if (index >= sizeof commands / sizeof commands[0])
    {
        return NULL;
    }
    if (not_on)
    {
        *not_on = commands[index].not_on;
    }
    return commands[index].name;
}

/* Finds the command a name stands for: its place in the table, -1 when the name fits no
 * command (the real compiler's INVALID COMMAND, probes CMD16 and CH13), -2 when it fits
 * more than one (AMBIGUOUS COMMAND: "$L" and "$CO", probes CMD17, CMD30, CH14). `machine`
 * is the compiler asked for (planc_options.target_machine: 100, or anything else for the
 * ND-500): a command that compiler was measured not to have is not looked at.
 *
 * An exact spelling wins. With the names of the table that never decides anything (no
 * command name is the start of another one's first part); it is kept so that a later row
 * cannot make a full name ambiguous.
 *
 * Measured: the short forms $TA-MA (probe PRE03), $LIS and $EJ (CMD18, CMD19), and the two
 * messages above.
 *
 * The $IF words (IF, THEN, ELSIF, ELSE, ENDIF) are taken only when written in full. Read in
 * PLANC-500 G: the command table at 08007C1C (35 rows of five words: flag, code, text,
 * 0, last index of the text) is searched by 08002094; when the given name stops before the
 * end of a row's name (the next character of the row is not a blank, 080021AB-080021C5)
 * and the row's code is 16H-1AH (the five $IF words, 080021CB-080021D9), the row does not
 * fit. Measured on G and PLANC-100 F alike (BUGS.md B22): $TH, $ENDI and $ELS are INVALID
 * COMMAND (probes QP10, QP17, QP18), $I is $INCLUDE (QP06), $EO is $EOF (QP02).
 *
 * The rows are those of the real tables (G's at 08007C1C, F's from byte 2304CH of
 * nd100/PLANC-100-F00.PROG; BUGS.md B26), so a short name fits what it fits there: "$O" is
 * AMBIGUOUS COMMAND (OBLIST, OPTION; on F OVERLAY too, probe QP27), "$N" is NOLIST on G and
 * AMBIGUOUS on F (ND100-EXTENDED, QP31). Not here: the row "*" (code 1BH), which only the
 * name "*" fits and which lex_directive takes before the search, and G's and F's first row,
 * a blank (code 23H), which no name of letters fits. */
static int find_command(const char *given, size_t n, int machine)
{
    int i;
    int found = -1;
    int count = 0;
    if (machine != 100)
    {
        machine = 500;
    }
    for (i = 0; i < (int)(sizeof commands / sizeof commands[0]); i++)
    {
        if (commands[i].not_on == machine)
        {
            continue;
        }
        if (strlen(commands[i].name) == n && memcmp(commands[i].name, given, n) == 0)
        {
            return i;
        }
        if (!commands[i].whole && names_command(given, n, commands[i].name))
        {
            found = i;
            count++;
        }
    }
    return count == 1 ? found : count > 1 ? -2 : -1;
}

/* A '$' followed directly by a command name starts a compiler command (RM 3384, RM 11188
 * "a space must follow it"). Measured: with blanks before it (probe LEX28) and after a
 * statement on the same line (probe LEX59, "1 =: a $LIST OFF"). A '$' followed by a blank
 * is not a command: it ends the statement and the rest of the line is compiled (probe
 * LEX43, "1 =: a $ 2 =: b"). '$*' is an inline assembly line (RM 10533).
 *
 * Not measured (measurement file, "Not measured here"; PLAN.md 0b):
 *   - '$' followed by a blank at the START of a line;
 *   - (measured since: '$' followed by a word that is no command is INVALID COMMAND,
 *     probe CMD16; the directive token gets PLANC_CMD_UNKNOWN and the parser gives the
 *     message. Believed before: "not measured, an error of our own".)
 *   - (measured since, probes LEX96 to LEX102, LEX115 to LEX121, LEX124, PLANC-500 G and
 *     PLANC-100 F alike: '$' followed by a digit or a class-3 character ("$1", "$+") is a
 *     command word as well, so INVALID COMMAND; '$' followed by any other character
 *     ("$)", "$(", "$,", "$.", "$@", "$;", "$#") ends the statement and the character is
 *     dropped with it; '$' at the end of a line ends the statement.)
 * Inside a string '$' never comes here: it is an ordinary character (probe LEX18). */
static int is_class3(int c);
static int dollar_starts_command(const lexer *lx)
{
    int c = fold(raw_at(lx, lx->st.pos));
    return is_letter(c) || is_digit(c) || is_class3(c);
}

/*
 * $DATE - THE DAY OF THE COMPILE AS A TEXT (BUGS.md B6)
 *
 * Rule: the month in capital letters, a blank, the day with no leading zero or blank, a
 *   comma and a blank, the year with four digits: "JANUARY 2, 2026". The text is as long
 *   as it is - a BYTES given it as its start value is that long.
 * Evidence: PLANC-500 G, probe tests/oracle/pre/DT01 compiled with the emulator's clock
 *   fixed (ND500X_PIN_CLOCK): "JANUARY 2, 2026", "SEPTEMBER 30, 2026", "DECEMBER 31, 1999"
 *   in the data of the object; the tutorial program T1509, "OCTOBER 12, 2026". The manual
 *   prints "month dd, 19yy" (two digits for the year).
 * The day: from SOURCE_DATE_EPOCH when it is set (seconds since 1970, read as UTC - the
 *   variable reproducible builds use, so two compiles on two days can give the same
 *   bytes), else today's date on this machine, as the real compiler takes the date of
 *   the machine it runs on.
 * PLANC-100 F gives the same form (probes tests/oracle100-fe/DT01 to DT03: "JUNE 8, 1988", the
 *   date of the SINTRAN clock of the nd100x oracle machine, whose pack holds 1988-06-08; the
 *   text is 6 words in the object, the same 12 bytes). The day cannot be set in the oracle
 *   machine (SINTRAN has no SET-DATE file), so a day below 10 is the only one measured on
 *   the ND-100; the other days are not verified there.
 */
static int date_text(char *buf, size_t cap)
{
    static const char *const month[12] = {"JANUARY",   "FEBRUARY", "MARCH",    "APRIL",
                                          "MAY",       "JUNE",     "JULY",     "AUGUST",
                                          "SEPTEMBER", "OCTOBER",  "NOVEMBER", "DECEMBER"};
    const char *fixed = getenv("SOURCE_DATE_EPOCH");
    time_t now;
    struct tm *tm;
    if (fixed && *fixed)
    {
        now = (time_t)strtoll(fixed, NULL, 10);
        tm = gmtime(&now);
    }
    else
    {
        now = time(NULL);
        tm = localtime(&now);
    }
    if (!tm)
    {
        return 0; /* no date: $DATE stays a command and is refused (parse.c) */
    }
    snprintf(buf, cap, "%s %d, %d", month[tm->tm_mon], tm->tm_mday, tm->tm_year + 1900);
    return 1;
}

/* The characters of class 3 of the real compiler's table (after folding): the ones of a run of
 * operator characters. A $ command word is read from letters, digits and these (08002094; probe
 * LEX94: "$EJECT+" is the word EJECT+, INVALID COMMAND). */
static int is_class3(int c)
{
    return c == '!' || c == '"' || c == '*' || c == '+' || c == '-' || c == '/' || c == ':' ||
           c == '<' || c == '=' || c == '>' || c == '?' || c == '[' || c == '\\' || c == ']' ||
           c == '^';
}

/* PLANC-100 F: $EOF and $EXIT in the main source file (not in an included file, not in the
 * text of a macro call) do not end the reading in the lexer; the token gets ivalue 1 and the
 * parser decides (end_command_on_f in parse.c). Read in nd100/PLANC-100-F00.PROG: the command
 * reader 0DDD jumps to a row's handler through a table in the data segment (0E2B-0E30: X = the
 * row's code, X = (data 1AE0 + X), JMP ,X); EOF (code 0DH, row data 1753) and EXIT (code 0, row
 * data 1758) both have the handler 0E6F. With no included file open (data 1536 = 0) and no
 * macro text open (the depth word data 1416 not above 0) it tests data word 1BE2 (0E8A-0E92):
 * not 0 gives ILLEGAL MODULE TERMINATION (code 1AH, text data 19DC) through the raiser 1599
 * (0E93-0E97), whose error exit goes back to the command reader's error exit 0DE6 (0E98,
 * pointer 0EE0), the path of an INVALID COMMAND (0E1A-0E1F); the reading goes on. Measured:
 * inside a module the message comes and the next lines are compiled (tests/oracle100-fe QP02,
 * QP55-QP57, QP59); before MODULE and after the last ENDMODULE the compile ends with no
 * message (QP58, QP60, QP61). Data 1BE2 is the count of open modules (directives.inc,
 * end_command_on_f, has the addresses); its -1 is set only between compiles, so the -1 test at
 * 0E8B-0E90 never meets a source (traced: the EXIT typed at the compiler's prompt after the
 * compile of QP57 finds -1 and goes from 0E90 to 0E99; the compiler is left). */
static int main_file_end_on_f(const lexer *lx)
{
    return lx->res->opt.target_machine == 100 && lx->file == 0 && !lx->expansion;
}

static void lex_directive(lexer *lx, const cchar *first)
{
    planc_token t;
    char name[40];
    char date[40];
    size_t n = 0;
    int c;
    int cmd;
    uint32_t body;
    uint32_t after_word;

    start_token(&t, PLANC_TOK_DIRECTIVE, first);
    if (raw_at(lx, lx->st.pos) == '*')
    {
        advance(lx, 1);
        t.sub = PLANC_CMD_ASM;
    }
    else
    {
        while ((c = fold(raw_at(lx, lx->st.pos))) >= 0 &&
               (is_letter(c) || is_digit(c) || is_class3(c)))
        {
            if (n < sizeof name - 1)
            {
                name[n++] = (char)c;
            }
            advance(lx, 1);
        }
        name[n] = 0;
        cmd = find_command(name, n, lx->res->opt.target_machine);
        if (cmd >= 0 && commands[cmd].id == PLANC_CMD_DATE && date_text(date, sizeof date))
        {
            /* $DATE is a TEXT: the token becomes a string (date_text has the form) */
            t.kind = PLANC_TOK_STRING;
            t.sub = PLANC_CMD_DATE; /* the parser knows the text came from $DATE (parse.c) */
            t.text = fe_strndup(lx->res, date, strlen(date));
            t.text_len = (uint32_t)strlen(date);
            finish_token(lx, &t);
            return;
        }
        if (cmd >= 0 && commands[cmd].planc_text)
        {
            t.sub = commands[cmd].id;
            t.text = fe_strndup(lx->res, commands[cmd].name, strlen(commands[cmd].name));
            t.text_len = (uint32_t)strlen(commands[cmd].name);
            finish_token(lx, &t);
            /* $EOF ends the reading of this source (RM 10627): reading goes on in the
             * file that included it. An included file that ends WITHOUT $EOF ends the
             * whole source - lex_source notes it (include_ran_out) and include_file in
             * directives.inc drops the rest of the including file (probes PRE07, PRE09,
             * PRE11; BUGS.md A8, closed 2026-10-12). Believed before: "taken as if $EOF
             * stood there".
             * In the main source file $EOF is $EXIT: PLANC-500 G's command table gives
             * both the handler 0800239D (code 0DH for EOF, 0 for EXIT, jump table at
             * 08008778), so in the middle of a routine it is ILLEGAL MODULE TERMINATION
             * on its line (probe QP02, "$EO"; $EXIT: CMD35). In the text of a macro call
             * it is not measured and stays as it was. */
            if (t.sub == PLANC_CMD_EOF && main_file_end_on_f(lx))
            {
                /* the command reader took the whole line: a word behind $EOF gives no
                 * message (probe tests/oracle100-fe QP64, "$EOF now", as QP55) */
                int c;
                lx->res->tokens[lx->res->ntokens - 1].ivalue = 1;
                while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
                {
                    advance(lx, 1);
                }
            }
            else if (t.sub == PLANC_CMD_EOF)
            {
                lx->stop = 1;
                if (lx->file == 0 && !lx->expansion)
                {
                    lx->exit_stop = 1;
                }
            }
            return;
        }
        t.sub = cmd >= 0    ? (int)commands[cmd].id
                : cmd == -2 ? PLANC_CMD_AMBIGUOUS
                            : PLANC_CMD_UNKNOWN;
        if (cmd < 0)
        { /* keep the name: the parser reports it */
            lx->st.column -= (uint32_t)(lx->st.pos - (t.offset + 1));
            lx->st.pos = t.offset + 1;
        }
    }
    after_word = lx->st.pos;
    while (is_blank(raw_at(lx, lx->st.pos)))
    {
        advance(lx, 1);
    }
    if (t.sub == PLANC_CMD_ASM && lx->res->opt.target_machine != 100 && lx->st.pos == after_word &&
        is_eol_char(raw_at(lx, lx->st.pos)))
    {
        /* PLANC-500 G: a "$*" with nothing behind it, not even a blank, takes the NEXT line as
         * its text, and a message for it carries the number of that line (probes ASM13, Z01
         * to Z14 of docs/measurements/inline-asm500-2026-10-21.md). Without a next line
         * there is nothing to take (not measured) and the token stays as it was. */
        rd_state keep = lx->st;
        take_eol(lx);
        if (raw_at(lx, lx->st.pos) < 0)
        {
            lx->st = keep;
        }
        else
        {
            t.line = lx->st.line;
            t.column = lx->st.column;
        }
    }
    body = lx->st.pos;
    if (t.sub == PLANC_CMD_CPU_EXTENSION && (c = fold(raw_at(lx, lx->st.pos))) >= 0 &&
        (is_class3(c) || c == '.'))
    {
        /* PLANC-500 G: the parameter of $CPU-EXTENSION is ONE call of the scanner
         * (0800328E calls 08000DEF). An integer (kind 3) is kept as the number
         * (080032A4-080032A8); any other token is read, dropped with no message, and the
         * reading goes on behind it (08003464 ends the command). So in
         * "$CPU-EXTENSION =: a" the run "=:" is the parameter and "a" is a statement of
         * its own: WARNING EXPRESSION DOES NOT STORE A VALUE (instruction trace of probe
         * exp/QF26). Built for a run of operator characters (classes 3 and 5, 08000F3B);
         * a name or another token as the parameter is not measured and keeps the whole
         * line (refused in directives.inc). */
        while ((c = fold(raw_at(lx, lx->st.pos))) >= 0 && (is_class3(c) || c == '.'))
        {
            advance(lx, 1);
        }
        t.text = fe_strndup(lx->res, lx->src->text + body, lx->st.pos - body);
        t.text_len = lx->st.pos - body;
        finish_token(lx, &t);
        return;
    }
    if (t.sub == PLANC_CMD_ASM && lx->res->opt.target_machine != 100)
    {
        /* A single '&' with only blanks after it on its line carries the "$*" line on to
         * the next line, as for any statement (RM 3485): PLANC-500 G takes "$* W1 := n &"
         * and "; W1 =: m" on the next line as one line, and the program stores n in m
         * (probe pre/QK35). The '&' and the line end are left out of the text. A '%' after
         * the '&', an '&' at the end of the file and PLANC-100 F were not measured here:
         * there the text stays as it is written, as before. */
        fe_buf joined;
        int any = 0;
        uint32_t from = body;
        uint32_t k;
        fe_buf_init(&joined);
        while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
        {
            if (c == '&' && raw_at(lx, lx->st.pos + 1) == '&')
            {
                advance(lx, 2); /* '&&': one literal '&', kept as written */
                continue;
            }
            if (c == '&')
            {
                uint32_t q = lx->st.pos + 1;
                int d;
                while ((d = raw_at(lx, q)) == ' ' || d == '\t')
                {
                    q++;
                }
                if (d >= 0 && is_eol_char(d))
                {
                    for (k = from; k < lx->st.pos; k++)
                    {
                        fe_buf_put(&joined, lx->src->text[k]);
                    }
                    any = 1;
                    advance(lx, q - lx->st.pos);
                    take_eol(lx);
                    from = lx->st.pos;
                    continue;
                }
            }
            advance(lx, 1);
        }
        if (any)
        {
            for (k = from; k < lx->st.pos; k++)
            {
                fe_buf_put(&joined, lx->src->text[k]);
            }
            t.text = fe_strndup(lx->res, joined.p ? joined.p : "", joined.n);
            t.text_len = joined.n;
            fe_buf_free(&joined);
            finish_token(lx, &t);
            return;
        }
        fe_buf_free(&joined);
    }
    while ((c = raw_at(lx, lx->st.pos)) >= 0 && !is_eol_char(c))
    {
        advance(lx, 1);
    }
    t.text = fe_strndup(lx->res, lx->src->text + body, lx->st.pos - body);
    t.text_len = lx->st.pos - body;
    if (t.sub == PLANC_CMD_EXIT && main_file_end_on_f(lx))
    {
        /* PLANC-100 F: see main_file_end_on_f. The EXIT row has flag 1 (data 1758), and for
         * such a row the command reader 0DDD first calls 14FE (0DFB-0DFD): with text from the
         * main file (data 1417 = 0, 1501-1507) it puts the character that ended the command
         * name, data 134E, back into the put-back cell data 134F (150C-150D), which the
         * character reader 07A7 takes first (07E6). After ILLEGAL MODULE TERMINATION the rest
         * of the line is gone, but that character is read again (nd100x traces of QP57 and
         * QP82: 134F = 15B, CR, and 40B, blank). So ivalue says what stands right behind the
         * name: 1 a blank (it is skipped and the next line joins: QP63, QP82-QP84), 2 the line
         * end, ";" or "%" (the statement ends there and the next lines are read as they are:
         * QP57, QP62, QP85-QP90), 3 anything else or the end of the file (not measured;
         * directives.inc end_command_on_f refuses it by name). */
        int behind = raw_at(lx, after_word);
        if (is_blank(behind))
        {
            t.ivalue = 1;
        }
        else if ((behind >= 0 && is_eol_char(behind)) || behind == ';' || behind == '%')
        {
            t.ivalue = 2;
        }
        else
        {
            t.ivalue = 3;
        }
        finish_token(lx, &t);
        return;
    }
    finish_token(lx, &t);
    /* $EXIT "closes all files and returns to SINTRAN" (RM 10619). In the source file
     * itself the real compiler reads nothing after it: in the middle of a routine the
     * message is ILLEGAL MODULE TERMINATION on the line of the $EXIT (probe CMD35), after
     * the last ENDMODULE there is no message (CMD32). So the reading of the file stops
     * here, as for $EOF, and the parser finds the end of the source where the $EXIT
     * stands. In an included file and in the text of a macro call it is not measured:
     * there the token is left for the parser, which gives an error of our own
     * (directives.inc, command). */
    if (t.sub == PLANC_CMD_EXIT && lx->file == 0 && !lx->expansion)
    {
        lx->stop = lx->exit_stop = 1;
    }
}

static void lex_simple(lexer *lx, const cchar *first, planc_tok_kind kind, int sub)
{
    planc_token t;
    start_token(&t, kind, first);
    t.sub = sub;
    finish_token(lx, &t);
}

/* The end-of-file token for a source that stops ($EOF, or an error in an included file). */
static void lex_stop_token(lexer *lx)
{
    planc_result *res = lx->res;

    planc_token t;
    memset(&t, 0, sizeof t);
    t.kind = PLANC_TOK_EOF;
    t.sub = lx->exit_stop; /* 1: the end of the source is a $EXIT (probes CMD35, EOF03) */
    t.offset = lx->st.pos;
    t.line = lx->st.line;
    t.column = lx->st.column;
    stamp(lx, &t);
    fe_push_token(res, &t);
}

/* The check at the start of a line: a line that is too long is dropped with the error.
 * Returns 1 when it was dropped. */
static int line_too_long(lexer *lx)
{
    planc_result *res = lx->res;

    uint32_t len = 0;
    uint32_t vlen = 0; /* the length in the real compiler's line buffer, a tab as its blanks */
    uint32_t cut = 0;  /* PLANC-100 F: bytes before the character at buffer place 152 (0: none) */
    int cut_seen = 0;
    lx->checked_line = lx->st.line;
    lx->recheck = 0;
    while (raw_at(lx, lx->st.pos + len) >= 0 && !is_eol_char(raw_at(lx, lx->st.pos + len)))
    {
        if (!cut_seen && vlen + 1 >= 152u)
        {
            cut = len;
            cut_seen = 1;
        }
        if (raw_at(lx, lx->st.pos + len) == '\t')
        {
            uint32_t stop = tab_stop_after(vlen + 1);
            if (stop != 0)
            {
                vlen = stop - 1;
            }
        }
        else
        {
            vlen++;
        }
        len++;
    }
    /* PLANC-100 F cuts at 150 (probes FLN15 and FLM09: 149 is read, 150 is not; 25 lengths
     * from 80 to 150 tried), the same for a comment line and a line with no trailing blank
     * (probes LLC149, LLC150, LLN149, LLN150). It counts a tab as the blanks it becomes
     * (probes LLT143-LLT150, LLU143-LLU149, LLV137-LLV143:
     * docs/measurements/planc100-f-line-limit-2026-12-09.md). PLANC-500 G: the source's
     * length, a tab as one (LIMIT: G was measured with no tab, probe LEX87). */
    if (res->opt.target_machine == 100 ? vlen >= 150u : len >= 256u)
    {
        cchar at;
        planc_token t;
        at.kind = C_CHAR;
        at.c = raw_at(lx, lx->st.pos);
        at.offset = lx->st.pos;
        at.line = lx->st.line;
        at.column = lx->st.column;
        start_token(&t, PLANC_TOK_ERROR, &at);
        if (res->opt.target_machine == 100 && vlen >= 151u && lx->file == 0)
        {
            /* PLANC-100 F, 151 places or more: the first 151 are dropped with the message and
             * the line end is NOT; the rest, from place 152, is read as a line of its own,
             * with the next line number, and every later line is numbered one higher and
             * counted in LINES COMPILED (probes LLA150-LLA300, LLB150-LLB300, LLW152-LLW158,
             * LLD150, LLD151, LLD155: at 151 the rest is empty, the line end alone is line 7
             * and the real line 7 is reported as line 8). That rest is checked again as a
             * line (LLE301: a rest of 150 is LINE IS TOO LONG on line 7; LLE450). At exactly
             * 150 the line end goes with the line, as for PLANC-500 G (LLA150, LLD150).
             * docs/measurements/planc100-f-line-limit-2026-12-09.md.
             * LIMIT, not measured: a tab inside the rest (here its stops count from the
             * rest's first place, as for a new line), and a too-long line in an included
             * file (that keeps the old way below: dropped with its line end, the file
             * stops). */
            uint32_t drop = cut_seen ? cut : len;
            advance(lx, drop);
            t.kind = PLANC_TOK_ERROR;
            t.sub = PLANC_D_LINE_TOO_LONG;
            t.length = lx->st.pos - t.offset;
            t.text = fe_strndup(res, lx->src->text + t.offset, t.length);
            t.text_len = t.length;
            stamp(lx, &t);
            fe_diag(res, PLANC_SEV_ERROR, PLANC_D_LINE_TOO_LONG, 1, &t,
                    planc_message_text(PLANC_D_LINE_TOO_LONG));
            fe_push_token(res, &t);
            lx->gbase++;
            lx->st.vcol = 1;
            lx->st.pad = 0;
            lx->recheck = cut_seen;
            return 1;
        }
        scanner_error(lx, &t, PLANC_D_LINE_TOO_LONG, planc_message_text(PLANC_D_LINE_TOO_LONG));
        return 1;
    }
    return 0;
}

/* One character that starts a token: a blank is skipped, anything else makes its token. */
static void lex_character(lexer *lx, cchar *ch)
{
    int c;

    c = fold(ch->c);
    if (is_blank(c))
    {
        return;
    }
    if (is_letter(c))
    {
        lex_word(lx, ch);
    }
    else if (is_digit(c))
    {
        lex_number(lx, ch);
    }
    else if (c == '\'')
    {
        lex_string(lx, ch);
    }
    else if (c == '#')
    {
        lex_char(lx, ch);
    }
    else if (c == ';')
    {
        lex_simple(lx, ch, PLANC_TOK_EOS, ';');
    }
    else if (c == '$')
    {
        if (dollar_starts_command(lx))
        {
            lex_directive(lx, ch);
        }
        else
        {
            cchar n = peek(lx);
            lex_simple(lx, ch, PLANC_TOK_EOS, '$'); /* probes LEX43, LEX59 */
            if (n.kind == C_CHAR && !is_blank(fold(n.c)))
            { /* the character after '$' goes with it (probes LEX115 to LEX121) */
                rd(lx);
            }
        }
    }
    else if (c == '_')
    { /* probe LEX39 */
        planc_token t;
        start_token(&t, PLANC_TOK_ERROR, ch);
        illegal_character(lx, &t);
    }
    else if (c == '.')
    {
        /* '.' starts a run of operator characters but never continues one (class 5 of
         * the real compiler's table, 08000F3B): ".+" is ONE token (probe LEX76). Alone
         * it is the dot of a component. */
        cchar n = peek(lx);
        if (is_run_char(&n))
        {
            lex_run(lx, ch);
        }
        else
        {
            lex_simple(lx, ch, PLANC_TOK_PUNCT, c);
        }
    }
    else if (is_solo(c))
    {
        lex_simple(lx, ch, PLANC_TOK_PUNCT, c);
    }
    else
    {
        lex_run(lx, ch);
    }
}

/* Turns the whole of lx->src into tokens, ending with an end-of-file token. */
static void lex_source(lexer *lx)
{
    planc_result *res = lx->res;
    size_t first_token = res->ntokens;

    for (;;)
    {
        cchar ch;

        if (lx->stop)
        { /* $EOF, or an error in an included file */
            lex_stop_token(lx);
            break;
        }
        if ((lx->recheck || (lx->st.column == 1 && lx->st.line != lx->checked_line)) &&
            !lx->expansion)
        {
            /* A line of 256 characters or more is LINE IS TOO LONG (08001633, 08007B40; probe
             * LEX87: 255 is read, 256 is not) and the line is dropped as after ILLEGAL
             * CHARACTER. PLANC-100 F: 150, a tab counted as its blanks, and from 151 on the rest
             * after place 151 is read as a line of its own (see line_too_long; lx->recheck).
             * LIMIT: for PLANC-500 G the length is the source's, with a tab as one character
             * (the real compiler counts the blanks it makes), and a line joined with '&' is not
             * measured. */
            if (line_too_long(lx))
            {
                continue;
            }
        }
        ch = rd(lx);

        if (ch.kind == C_EOF)
        {
            int ran_out = lx->file != 0 && !lx->expansion;
            if (ran_out)
            {
                res->include_ran_out = 1; /* an included file with no $EOF: see $EOF */
            }
            /* sub 1: ILLEGAL MODULE TERMINATION is given where this token stands (probes PRE07,
             * PRE08); the end of the main file gives none (EOF01) */
            lex_simple(lx, &ch, PLANC_TOK_EOF, ran_out);
            break;
        }
        if (ch.kind == C_EOL)
        {
            /* the token covers the line end itself */
            planc_token t;
            start_token(&t, PLANC_TOK_EOS, &ch);
            t.sub = '\n';
            finish_token(lx, &t);
            continue;
        }
        if (ch.kind == C_BAD)
        { /* '&' followed by text: probe LEX33 */
            planc_token t;
            start_token(&t, PLANC_TOK_ERROR, &ch);
            illegal_character(lx, &t);
            continue;
        }
        if (ch.kind == C_LIT)
        { /* '%%' or '&&' outside a string */
            /* The literal % or & is class 0 of the real compiler's character table: ILLEGAL
             * CHARACTER (nd500/planc-500-g00.asm 0800140E; probe LEX73). It ends a run of
             * operator characters (is_run_char) and is no part of a name or a number. */
            planc_token t;
            start_token(&t, PLANC_TOK_ERROR, &ch);
            illegal_character(lx, &t);
            continue;
        }
        lex_character(lx, &ch);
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
    lx->st.vcol = 1;
}

uint32_t fe_lex(planc_result *res, const planc_source *src, int file, uint32_t global_base)
{
    lexer lxs;
    lexer *lx = &lxs;

    lexer_init(lx, res, src, file);
    lx->gbase = global_base;
    res->lexing++;
    lex_source(lx);
    res->lexing--;
    /* The number of lines read is what include_file() in directives.inc adds to the line
     * numbers of everything after the $INCLUDE: the real compiler counts every line it
     * reads, through includes (probe PRE02: include on line 3, its 4 lines are 4-7, the
     * next line of the main file is 8). After $EOF or an error that stopped the reading
     * this is the number of lines read up to there, not the length of the file. */
    /* lines read: the one being read counts unless nothing of it was read yet; a rest of a
     * PLANC-100 F line carried over as a line of its own counts as one more (line_too_long) */
    return lx->st.line - (lx->st.column == 1 ? 1u : 0u) + (lx->gbase - global_base);
}

/* The text a macro call stands for. It is not a file of lines: the real compiler gives
 * every message about it the line number of the call, and its lines are not counted
 * (probe MAC03: an error in the second line of a body is reported on the line of each
 * call, and the count of lines compiled is that of the source). So every token made here -
 * and every message - gets the line and the column of the call. The offset stays the place
 * in `src`: the parser needs it to read the parameters of a call that stands in this
 * text. */
void fe_lex_expansion(planc_result *res, const planc_source *src, int file, const planc_token *call)
{
    lexer lxs;
    lexer *lx = &lxs;
    size_t first_token = res->ntokens;
    size_t first_diag = res->ndiags;
    size_t i;

    lexer_init(lx, res, src, file);
    lx->expansion = 1;
    res->lexing++;
    lex_source(lx);
    res->lexing--;
    for (i = first_token; i < res->ntokens; i++)
    {
        res->tokens[i].line = call->line;
        res->tokens[i].column = call->column;
        res->tokens[i].global_line = call->global_line;
    }
    for (i = first_diag; i < res->ndiags; i++)
    {
        res->diags[i].line = call->line;
        res->diags[i].column = call->column;
        res->diags[i].global_line = call->global_line;
    }
}
