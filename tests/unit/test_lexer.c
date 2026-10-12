/*
 * test_lexer.c - one case per token rule. Each case names the manual line ("RM n") or the
 * probe program ("LEXnn", in tests/oracle/lex/) the rule comes from; the measured results
 * are in docs/measurements/lexer-2026-10-11.md.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

/* ---- helpers ---------------------------------------------------------------------- */

typedef struct {
    planc_source      *src;
    planc_result      *res;
    const planc_token *tok;
    size_t             ntok;
    const planc_diag  *diag;
    size_t             ndiag;
} lexed;

static lexed lex_n(const char *text, size_t len, int keep_comments)
{
    lexed l;
    planc_options opt;
    memset(&opt, 0, sizeof opt);
    opt.keep_comments = keep_comments;
    opt.lexer_only = 1;
    l.src = planc_source_from_buffer("test", text, len);
    l.res = planc_analyse(l.src, &opt);
    l.tok = planc_tokens(l.res, &l.ntok);
    l.diag = planc_diagnostics(l.res, &l.ndiag);
    return l;
}

static lexed lex(const char *text) { return lex_n(text, strlen(text), 0); }

static void done(lexed *l)
{
    planc_free(l->res);
    planc_source_free(l->src);
}

/* Writes the token kinds as a compact string, so a whole line can be checked at once:
 * i identifier, k keyword, n integer, r real, c character, s string, o operator,
 * p punctuation, d directive, % comment, ! error, ; end of statement, . end of file. */
static const char *shape(const lexed *l)
{
    static char buf[256];
    size_t i;
    for (i = 0; i < l->ntok && i < sizeof buf - 1; i++)
        buf[i] = "!;iknrcsopd%!"[l->tok[i].kind == PLANC_TOK_EOF ? 0 : l->tok[i].kind];
    if (i > 0 && l->tok[i - 1].kind == PLANC_TOK_EOF)
        buf[i - 1] = '.';
    buf[i] = 0;
    return buf;
}

/* ---- case and identifiers --------------------------------------------------------- */

static void t_keywords_any_case(void)       /* RM 3354; LEX01 */
{
    lexed l = lex("integer Integer INTEGER");
    CHECK_STR(shape(&l), "kkk.");
    CHECK_INT(l.tok[0].sub, PLANC_KW_INTEGER);
    CHECK_INT(l.tok[1].sub, PLANC_KW_INTEGER);
    CHECK_STR(l.tok[1].text, "INTEGER");
    done(&l);
}

static void t_identifier_upper_cased(void)  /* RM 3812; LEX01 */
{
    lexed l = lex("Counter_VARIABLE a_b_c x1");
    CHECK_STR(shape(&l), "iii.");
    CHECK_STR(l.tok[0].text, "COUNTER_VARIABLE");
    CHECK_STR(l.tok[1].text, "A_B_C");
    CHECK_STR(l.tok[2].text, "X1");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_fold_is_not_only_letters(void) /* LEX39: '~' reported as "^", '{' as "[" */
{
    lexed l = lex("a ~ b { c");
    CHECK_STR(shape(&l), "ioioi.");
    CHECK_STR(l.tok[1].text, "^");
    CHECK_STR(l.tok[3].text, "[");
    CHECK_INT(l.tok[1].sub, PLANC_OP_UNKNOWN);
    done(&l);
}

static void t_trailing_underscore(void)     /* RM 3801; LEX02, LEX47 */
{
    lexed l = lex("abc_ =: b\n");
    CHECK_INT(l.ndiag, 1);
    CHECK_STR(l.diag[0].text, "ILLEGAL CHARACTER");
    CHECK_INT(l.diag[0].from_compiler, 1);
    CHECK_INT(l.diag[0].line, 1);
    CHECK_INT(l.diag[0].column, 1);
    done(&l);
}

static void t_double_underscore(void)       /* RM 3801; LEX03 */
{
    lexed l = lex("a__b");
    CHECK_INT(l.ndiag, 1);
    CHECK_INT(l.diag[0].id, PLANC_D_ILLEGAL_CHARACTER);
    done(&l);
}

static void t_lone_underscore(void)         /* LEX39: "a _ 2" */
{
    lexed l = lex("a _ 2");
    CHECK_INT(l.ndiag, 1);
    CHECK_INT(l.diag[0].id, PLANC_D_ILLEGAL_CHARACTER);
    CHECK_INT(l.diag[0].column, 3);
    done(&l);
}

static void t_word_operators_are_names(void) /* LEX58: MOD, ABS, IN, AND may be redeclared */
{
    lexed l = lex("a MOD b AND c IN d");
    CHECK_STR(shape(&l), "iiiiiii.");
    CHECK_STR(l.tok[1].text, "MOD");
    done(&l);
}

static void t_all_keywords_known(void)      /* RM 3389-3407 */
{
    int k;
    /* the manual lists 71; six of them are plain names in the real compiler (probes KW01,
     * KW02, KW21, KW27, KW29, KW30) and are not keywords here */
    CHECK_INT(PLANC_KW_COUNT - 1, 65);
    for (k = 1; k < PLANC_KW_COUNT; k++) {
        lexed l = lex(planc_keyword_name((planc_keyword)k));
        CHECK_INT(l.tok[0].kind, PLANC_TOK_KEYWORD);
        CHECK_INT(l.tok[0].sub, k);
        done(&l);
    }
}

/* ---- numbers ---------------------------------------------------------------------- */

static void t_decimal(void)                 /* RM 3539 */
{
    lexed l = lex("0 123 123456");
    CHECK_STR(shape(&l), "nnn.");
    CHECK_INT(l.tok[1].ivalue, 123);
    CHECK_INT(l.tok[1].sub, 10);
    CHECK_INT(l.tok[2].ivalue, 123456);
    done(&l);
}

static void t_octal(void)                   /* RM 3566; LEX01, LEX30 */
{
    lexed l = lex("777B 10b 0B");
    CHECK_STR(shape(&l), "nnn.");
    CHECK_INT(l.tok[0].ivalue, 511);
    CHECK_INT(l.tok[0].sub, 8);
    CHECK_INT(l.tok[1].ivalue, 8);
    CHECK_INT(l.tok[2].ivalue, 0);
    done(&l);
}

static void t_octal_with_8_or_9(void)       /* LEX04, LEX51 */
{
    lexed a = lex("78B"), b = lex("9B");
    CHECK_INT(a.ndiag, 1);
    CHECK_STR(a.diag[0].text, "ILLEGAL CHARACTER");
    CHECK_INT(b.ndiag, 1);
    done(&a);
    done(&b);
}

static void t_integer_wraps_at_32_bits(void) /* LEX37, LEX38, LEX45 */
{
    lexed l = lex("2147483648 99999999999 4294967297 37777777777B 40000000000B");
    CHECK_INT(l.ndiag, 0);
    CHECK_INT((int32_t)l.tok[0].ivalue, -2147483647 - 1);
    CHECK_INT(l.tok[1].ivalue, 1215752191u);
    CHECK_INT(l.tok[2].ivalue, 1);
    CHECK_INT((int32_t)l.tok[3].ivalue, -1);
    CHECK_INT(l.tok[4].ivalue, 0);
    done(&l);
}

static void t_minus_is_an_operator(void)    /* LEX42: "a -5" is a minus 5 */
{
    lexed l = lex("a -5");
    CHECK_STR(shape(&l), "ion.");
    CHECK_INT(l.tok[1].sub, PLANC_OP_MINUS);
    CHECK_INT(l.tok[2].ivalue, 5);
    done(&l);
}

/* Only the token is checked: kind and text. A REAL has no value in the front end, and no
 * back end converts one - everything with REAL is refused, because the real compiler
 * under nd500x makes wrong real constants and there is no oracle (BUGS.md B3; LEX46
 * prints 0.00). "1E5", with no point, is not a form the manual lists (RM 3617); the real
 * compiler takes it where a REAL is wanted (LEX24). */
static void t_reals(void)                   /* RM 3596-3611; LEX01, LEX10, LEX24, LEX46, LEX53 */
{
    lexed l = lex("0.0 11. 3.1415927 1.23E2 1.32E-4 2.5e1 1.E2 1E5");
    CHECK_STR(shape(&l), "rrrrrrrr.");
    CHECK_INT(l.ndiag, 0);
    CHECK_STR(l.tok[1].text, "11.");
    CHECK_STR(l.tok[4].text, "1.32E-4");
    CHECK_STR(l.tok[5].text, "2.5E1");
    CHECK_STR(l.tok[7].text, "1E5");
    done(&l);
}

static void expect_one_illegal(const char *text)
{
    lexed l = lex(text);
    if (l.ndiag != 1 || l.diag[0].id != PLANC_D_ILLEGAL_CHARACTER) {
        printf("    \"%s\": %d diagnostics, want one ILLEGAL CHARACTER\n", text, (int)l.ndiag);
        ptest_failed_checks++;
    }
    done(&l);
}

static void t_malformed_numbers(void)       /* LEX05, LEX16, LEX25, LEX26, LEX31, LEX48-52 */
{
    expect_one_illegal("1.6E+2");
    expect_one_illegal("1.5E 2");
    expect_one_illegal("1.5E");
    expect_one_illegal("1.5E-");
    expect_one_illegal("1.5.2");
    expect_one_illegal("1..2");
    expect_one_illegal("5abc");
    expect_one_illegal("12B3");
    expect_one_illegal("12AB");
    expect_one_illegal("1B2B");
    expect_one_illegal("0.5B");
    expect_one_illegal("2THEN");
}

static void t_point_without_digit(void)     /* LEX07: ".5" is ILLEGAL SYNTAX ".", not a number */
{
    lexed l = lex(".5");
    CHECK_STR(shape(&l), "pn.");
    CHECK_INT(l.tok[0].sub, '.');
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

/* ---- character and string literals ------------------------------------------------ */

static void t_char_literals(void)           /* RM 3754-3766; LEX01, LEX14 */
{
    lexed l = lex("#a #Z #( #% #& #' # =: ch");
    CHECK_STR(shape(&l), "cccccccoi.");
    CHECK_INT(l.tok[0].ivalue, 'a');
    CHECK_INT(l.tok[1].ivalue, 'Z');
    CHECK_INT(l.tok[2].ivalue, '(');
    CHECK_INT(l.tok[3].ivalue, '%');
    CHECK_INT(l.tok[4].ivalue, '&');
    CHECK_INT(l.tok[5].ivalue, '\'');
    CHECK_INT(l.tok[6].ivalue, ' ');
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_string_plain(void)            /* RM 3770; LEX01: case kept */
{
    lexed l = lex("'this is a STRING' 'MiXd'");
    CHECK_STR(shape(&l), "ss.");
    CHECK_STR(l.tok[0].text, "this is a STRING");
    CHECK_INT(l.tok[0].text_len, 16);
    CHECK_STR(l.tok[1].text, "MiXd");
    done(&l);
}

static void t_string_doubling(void)         /* RM 3786-3791; LEX01 */
{
    lexed l = lex("'his && hers' 'two %%%% characters' 'Tom''s 5 %% share' ''''");
    CHECK_STR(shape(&l), "ssss.");
    CHECK_STR(l.tok[0].text, "his & hers");
    CHECK_STR(l.tok[1].text, "two %% characters");
    CHECK_STR(l.tok[2].text, "Tom's 5 % share");
    CHECK_STR(l.tok[3].text, "'");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_string_dollar_is_plain(void)  /* LEX18: object data 61 24 62 24 24 63 */
{
    lexed l = lex("'a$b$$c'");
    CHECK_STR(l.tok[0].text, "a$b$$c");
    CHECK_INT(l.tok[0].text_len, 6);
    done(&l);
}

/* The comment beside this case says "prints abcdef". That is what the eye sees, and it is
 * where the first reading of probe LEX19 went wrong: it concluded that a line end inside a
 * string adds nothing. It adds ONE carriage return - the real object file holds
 * 61 62 63 0D 64 65 66 - and a carriage return does not show when printed. Found when our
 * program was run against the real one (docs/measurements/lexer-2026-10-11.md, "Character
 * and string literals", the row corrected 2026-10-11). The check below is on the bytes;
 * never go back to "abcdef". */
static void t_string_over_lines(void)       /* LEX19: 'abc<line end>def' prints abcdef */
{
    lexed l = lex("'abc\r\ndef' x\n");
    CHECK_STR(shape(&l), "si;.");
    CHECK_STR(l.tok[0].text, "abc\rdef");      /* object bytes 61 62 63 0D 64 65 66 */
    CHECK_INT(l.tok[0].text_len, 7);
    CHECK_INT(l.tok[1].line, 2);
    done(&l);
}

static void t_string_comment_inside(void)   /* LEX20: a single '%' in a string is a comment */
{
    lexed l = lex("'a%b')\nc' x");
    CHECK_STR(shape(&l), "si.");
    CHECK_STR(l.tok[0].text, "a\rc");
    done(&l);
}

static void t_string_single_ampersand(void) /* LEX21 */
{
    lexed l = lex("'a&b')\nx");
    CHECK_INT(l.ndiag, 1);
    CHECK_INT(l.diag[0].id, PLANC_D_ILLEGAL_CHARACTER);
    done(&l);
}

/* LEX12: the real compiler prints no message, swallows the rest of the file and reads its
 * command input as source. There is nothing to copy, so the message checked here is one
 * of our own (from_compiler = 0). */
static void t_string_unterminated(void)     /* LEX12: the real compiler says nothing */
{
    lexed l = lex("x 'abc\ny\n");
    CHECK_INT(l.ndiag, 1);
    CHECK_INT(l.diag[0].id, PLANC_D_UNTERMINATED_STRING);
    CHECK_INT(l.diag[0].from_compiler, 0);
    CHECK_INT(l.diag[0].column, 3);
    done(&l);
}

/* ---- comments, continuation, separators ------------------------------------------- */

static void t_comment(void)                 /* RM 3502; LEX17 */
{
    lexed l = lex("a % comment with 'quote and & amp\nb");
    CHECK_STR(shape(&l), "i;i.");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_comment_kept_for_editor(void)
{
    lexed l = lex_n("a % note\nb", 10, 1);
    CHECK_STR(shape(&l), "i%;i.");
    CHECK_STR(l.tok[1].text, "% note");
    CHECK_INT(l.tok[1].column, 3);
    done(&l);
}

static void t_continuation(void)            /* RM 3485; LEX01 */
{
    lexed l = lex("1 + & % continued\n2 =: a\n");
    CHECK_STR(shape(&l), "nonoi;.");
    CHECK_INT(l.tok[2].line, 2);
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_continuation_then_text(void)  /* LEX33 */
{
    lexed l = lex("1 + & 2 =: a\nb");
    CHECK_INT(l.ndiag, 1);
    CHECK_INT(l.diag[0].id, PLANC_D_ILLEGAL_CHARACTER);
    CHECK_INT(l.diag[0].column, 5);
    done(&l);
}

static void t_continuation_empty_line(void) /* LEX32: '&' joins the empty line only */
{
    lexed l = lex("1 + &\n\n2");
    CHECK_STR(shape(&l), "no;n.");
    done(&l);
}

static void t_continuation_alone(void)      /* LEX35 */
{
    lexed l = lex("a\n&\nb");
    CHECK_STR(shape(&l), "i;i.");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_semicolons(void)              /* RM 3473; LEX34 */
{
    lexed l = lex("2 =: a;;; 3 =: b;");
    CHECK_STR(shape(&l), "noi;;;noi;.");
    CHECK_INT(l.tok[3].sub, ';');
    done(&l);
}

static void t_line_ends(void)               /* CR LF, LF and CR all end a line */
{
    lexed l = lex("a\r\nb\nc\rd");
    CHECK_STR(shape(&l), "i;i;i;i.");
    CHECK_INT(l.tok[6].line, 4);
    CHECK_INT(l.tok[6].column, 1);
    CHECK_INT(l.tok[1].sub, '\n');
    done(&l);
}

static void t_parity_bit_ignored(void)      /* SINTRAN text may carry bit 7 */
{
    const char text[] = { (char)('a' | 0x80), ' ', (char)('=' | 0x80), ':', ' ', 'b', 0 };
    lexed l = lex(text);
    CHECK_STR(shape(&l), "ioi.");
    CHECK_STR(l.tok[0].text, "A");
    CHECK_INT(l.tok[1].sub, PLANC_OP_STORE);
    done(&l);
}

static void t_tab_is_blank(void)            /* LEX13 */
{
    lexed l = lex("INTEGER\t:\ta,\tb");
    CHECK_STR(shape(&l), "koipi.");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

/* This case pins what OUR lexer does after a malformed token: the rest of the line goes,
 * together with its line end. It fits probes LEX02, LEX21 and LEX31. It does not fit
 * everything the real compiler does (LEX04: an ENDROUTINE on the next line is still
 * honoured) - that is BUGS.md B1, open, and the probes that differ are named in
 * tests/oracle/TEXT-OPEN. When B1 is settled this case changes with the lexer. */
static void t_illegal_drops_line_and_its_end(void)  /* LEX02, LEX21 listing, LEX31 */
{
    lexed l = lex("IF a=2THEN 5=:a ENDIF\nb\nc");
    /* IF a = <error to end of line, line end swallowed> b ; c */
    CHECK_STR(shape(&l), "kio!i;i.");
    CHECK_INT(l.tok[4].line, 2);
    done(&l);
}

/* ---- '$' -------------------------------------------------------------------------- */

static void t_directive_line(void)          /* RM 3384; LEX28 */
{
    lexed l = lex("  $LIST OFF\na");
    CHECK_STR(shape(&l), "d;i.");
    CHECK_STR(l.tok[0].text, "OFF");
    CHECK_INT(l.tok[0].sub, PLANC_CMD_LIST);
    CHECK_INT(l.tok[0].column, 3);
    done(&l);
}

static void t_directive_after_statement(void) /* LEX59 */
{
    lexed l = lex("1 =: a $LIST OFF\nb");
    CHECK_STR(shape(&l), "noid;i.");
    done(&l);
}

static void t_dollar_blank_ends_statement(void) /* LEX43 */
{
    lexed l = lex("1 =: a $ 2 =: b");
    CHECK_STR(shape(&l), "noi;noi.");
    CHECK_INT(l.tok[3].sub, '$');
    done(&l);
}

static void t_inline_assembly_line(void)    /* RM 10533 */
{
    lexed l = lex("$* W1 := 5\n");
    CHECK_STR(shape(&l), "d;.");
    CHECK_STR(l.tok[0].text, "W1 := 5");
    CHECK_INT(l.tok[0].sub, PLANC_CMD_ASM);
    done(&l);
}

/* ---- operators -------------------------------------------------------------------- */

static void t_valid_runs(void)              /* LEX01, LEX42, LEX44 */
{
    static const struct { const char *s; planc_op op; } v[] = {
        { "+", PLANC_OP_PLUS }, { "-", PLANC_OP_MINUS }, { "*", PLANC_OP_STAR },
        { "/", PLANC_OP_SLASH }, { "**", PLANC_OP_POWER }, { "=", PLANC_OP_EQ },
        { "><", PLANC_OP_NE }, { ">", PLANC_OP_GT }, { "<", PLANC_OP_LT },
        { ">=", PLANC_OP_GE }, { "<=", PLANC_OP_LE }, { "=:", PLANC_OP_STORE },
        { ":=:", PLANC_OP_CHANGE }, { "++", PLANC_OP_PLUSPLUS },
        { "--", PLANC_OP_MINUSMINUS }, { ":", PLANC_OP_COLON }, { ":=", PLANC_OP_INIT },
        { "?", PLANC_OP_QUESTION }
    };
    size_t i;
    for (i = 0; i < sizeof v / sizeof v[0]; i++) {
        lexed l = lex(v[i].s);
        CHECK_INT(l.tok[0].kind, PLANC_TOK_OP);
        CHECK_INT(l.tok[0].sub, v[i].op);
        CHECK_STR(l.tok[0].text, v[i].s);
        CHECK_STR(planc_op_name(v[i].op), v[i].s);
        done(&l);
    }
}

static void t_unknown_runs_are_one_token(void) /* LEX11, LEX15, LEX27, LEX41, LEX44, LEX54 */
{
    static const char *const v[] = { "=<", "<>", "+-", "=-", "*-", "**-", "=:-", "><-",
                                     "=:=:", "<=>", "!!", "!+", "+!", "]]", "??", "//",
                                     "::", "==:", "***", ">>" };
    size_t i;
    for (i = 0; i < sizeof v / sizeof v[0]; i++) {
        char text[32];
        lexed l;
        sprintf(text, "a%sb", v[i]);
        l = lex(text);
        CHECK_STR(shape(&l), "ioi.");
        CHECK_STR(l.tok[1].text, v[i]);
        CHECK_INT(l.tok[1].sub, PLANC_OP_UNKNOWN);
        CHECK_INT(l.ndiag, 0);      /* the parser reports ILLEGAL SYNTAX "<run>" */
        done(&l);
    }
}

static void t_no_blanks_needed(void)        /* LEX22: 3=:a;a+4=:b */
{
    lexed l = lex("3=:a;a+4=:b");
    CHECK_STR(shape(&l), "noi;ionoi.");
    done(&l);
}

static void t_blank_splits_a_run(void)      /* LEX40: "= :" */
{
    lexed l = lex("2 = : b");
    CHECK_STR(shape(&l), "nooi.");
    CHECK_INT(l.tok[1].sub, PLANC_OP_EQ);
    CHECK_INT(l.tok[2].sub, PLANC_OP_COLON);
    done(&l);
}

static void t_solo_characters(void)         /* LEX54: ".." is two ".", ",," two "," */
{
    lexed l = lex("a..b,,c((d))@");
    CHECK_STR(shape(&l), "ippippippippp.");
    CHECK_INT(l.tok[1].sub, '.');
    CHECK_INT(l.tok[4].sub, ',');
    CHECK_INT(l.tok[12].sub, '@');
    done(&l);
}

/* The double quote is an operator character: it joins a run. MAC11: the text 3+"Y" is
 * reported as ILLEGAL SYNTAX "+"" - the '+' and the quote are one token. MAC12: a quote
 * alone is the token """. */
static void t_double_quote_joins_a_run(void)
{
    lexed l = lex("3+\"y\" \" =: a");
    CHECK_STR(shape(&l), "noioooi.");
    CHECK_STR(l.tok[1].text, "+\"");
    CHECK_INT(l.tok[1].sub, PLANC_OP_UNKNOWN);
    CHECK_STR(l.tok[3].text, "\"");
    CHECK_STR(l.tok[4].text, "\"");
    CHECK_INT(l.tok[5].sub, PLANC_OP_STORE);
    done(&l);
}

static void t_predeclaration_mark(void)     /* RM 3383, 14138 */
{
    lexed l = lex("INTEGER : later?");
    CHECK_STR(shape(&l), "koio.");
    CHECK_INT(l.tok[3].sub, PLANC_OP_QUESTION);
    done(&l);
}

/* ---- positions -------------------------------------------------------------------- */

static void t_positions(void)
{
    lexed l = lex("ab =: c\n  'x'  77B");
    CHECK_INT(l.tok[0].offset, 0);
    CHECK_INT(l.tok[0].length, 2);
    CHECK_INT(l.tok[1].offset, 3);
    CHECK_INT(l.tok[1].length, 2);
    CHECK_INT(l.tok[1].column, 4);
    CHECK_INT(l.tok[3].kind, PLANC_TOK_EOS);
    CHECK_INT(l.tok[4].line, 2);
    CHECK_INT(l.tok[4].column, 3);
    CHECK_INT(l.tok[4].length, 3);
    CHECK_INT(l.tok[5].column, 8);
    CHECK_INT(l.tok[5].length, 3);
    done(&l);
}

static void t_empty_source(void)
{
    lexed l = lex("");
    CHECK_STR(shape(&l), ".");
    CHECK_INT(l.ndiag, 0);
    done(&l);
}

static void t_never_crashes_on_any_bytes(void)   /* frontend-design.md 8: must always end */
{
    unsigned seed = 12345;
    int round;
    for (round = 0; round < 2000; round++) {
        char buf[64];
        size_t n, i;
        lexed l;
        seed = seed * 1103515245u + 12345u;
        n = (seed >> 16) % sizeof buf;
        for (i = 0; i < n; i++) {
            seed = seed * 1103515245u + 12345u;
            buf[i] = (char)(seed >> 16);
        }
        l = lex_n(buf, n, 1);
        CHECK(l.ntok >= 1);
        CHECK_INT(l.tok[l.ntok - 1].kind, PLANC_TOK_EOF);
        for (i = 1; i < l.ntok; i++)
            CHECK(l.tok[i - 1].offset <= l.tok[i].offset);
        done(&l);
    }
}

const ptest_case lexer_cases[] = {
    { "lexer.keywords_any_case", t_keywords_any_case },
    { "lexer.identifier_upper_cased", t_identifier_upper_cased },
    { "lexer.fold_is_not_only_letters", t_fold_is_not_only_letters },
    { "lexer.trailing_underscore", t_trailing_underscore },
    { "lexer.double_underscore", t_double_underscore },
    { "lexer.lone_underscore", t_lone_underscore },
    { "lexer.word_operators_are_names", t_word_operators_are_names },
    { "lexer.all_keywords_known", t_all_keywords_known },
    { "lexer.decimal", t_decimal },
    { "lexer.octal", t_octal },
    { "lexer.octal_with_8_or_9", t_octal_with_8_or_9 },
    { "lexer.integer_wraps_at_32_bits", t_integer_wraps_at_32_bits },
    { "lexer.minus_is_an_operator", t_minus_is_an_operator },
    { "lexer.reals", t_reals },
    { "lexer.malformed_numbers", t_malformed_numbers },
    { "lexer.point_without_digit", t_point_without_digit },
    { "lexer.char_literals", t_char_literals },
    { "lexer.string_plain", t_string_plain },
    { "lexer.string_doubling", t_string_doubling },
    { "lexer.string_dollar_is_plain", t_string_dollar_is_plain },
    { "lexer.string_over_lines", t_string_over_lines },
    { "lexer.string_comment_inside", t_string_comment_inside },
    { "lexer.string_single_ampersand", t_string_single_ampersand },
    { "lexer.string_unterminated", t_string_unterminated },
    { "lexer.comment", t_comment },
    { "lexer.comment_kept_for_editor", t_comment_kept_for_editor },
    { "lexer.continuation", t_continuation },
    { "lexer.continuation_then_text", t_continuation_then_text },
    { "lexer.continuation_empty_line", t_continuation_empty_line },
    { "lexer.continuation_alone", t_continuation_alone },
    { "lexer.semicolons", t_semicolons },
    { "lexer.line_ends", t_line_ends },
    { "lexer.parity_bit_ignored", t_parity_bit_ignored },
    { "lexer.tab_is_blank", t_tab_is_blank },
    { "lexer.illegal_drops_line_and_its_end", t_illegal_drops_line_and_its_end },
    { "lexer.directive_line", t_directive_line },
    { "lexer.directive_after_statement", t_directive_after_statement },
    { "lexer.dollar_blank_ends_statement", t_dollar_blank_ends_statement },
    { "lexer.inline_assembly_line", t_inline_assembly_line },
    { "lexer.valid_runs", t_valid_runs },
    { "lexer.unknown_runs_are_one_token", t_unknown_runs_are_one_token },
    { "lexer.no_blanks_needed", t_no_blanks_needed },
    { "lexer.blank_splits_a_run", t_blank_splits_a_run },
    { "lexer.solo_characters", t_solo_characters },
    { "lexer.double_quote_joins_a_run", t_double_quote_joins_a_run },
    { "lexer.predeclaration_mark", t_predeclaration_mark },
    { "lexer.positions", t_positions },
    { "lexer.empty_source", t_empty_source },
    { "lexer.never_crashes_on_any_bytes", t_never_crashes_on_any_bytes },
    { NULL, NULL }
};
