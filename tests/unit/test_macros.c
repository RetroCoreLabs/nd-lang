/*
 * test_macros.c - $MACRO, $ENDMACRO and macro calls (src/planc/fe/macros.inc).
 *
 * Each case names the probe program (tests/oracle/pre/MACnn.PLNC) the rule was measured
 * with on the real PLANC-500 G; the results are written down in
 * docs/measurements/macros-using-2026-10-12.md section 1. The probes themselves are
 * compared message for message by diag_text and, where they run, by the end-to-end test;
 * the cases here hold the single rules, so that a failure names the rule.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

typedef struct
{
    planc_source *src;
    planc_result *res;
    const planc_token *tok;
    size_t ntok;
    const planc_diag *diag;
    size_t ndiag;
} parsed;

static parsed parse(const char *text)
{
    parsed r;
    planc_options opt;
    memset(&opt, 0, sizeof opt);
    r.src = planc_source_from_buffer("test", text, strlen(text));
    r.res = planc_analyse(r.src, &opt);
    r.tok = planc_tokens(r.res, &r.ntok);
    r.diag = planc_diagnostics(r.res, &r.ndiag);
    return r;
}

static void done(parsed *r)
{
    planc_free(r->res);
    planc_source_free(r->src);
}

/* The tokens that came out of macro calls, in the order of the token list: the text of
 * each, a blank between two, "/" for a line end. Such a token is not in file 0. */
static const char *made(const parsed *r)
{
    static char buf[600];
    size_t i;
    size_t n = 0;
    buf[0] = 0;
    for (i = 0; i < r->ntok; i++)
    {
        const planc_token *t = &r->tok[i];
        const char *s;
        char one[2];
        if (t->file == 0)
        {
            continue;
        }
        if (t->kind == PLANC_TOK_EOS)
        {
            s = "/";
        }
        else if (t->kind == PLANC_TOK_PUNCT)
        {
            one[0] = (char)t->sub;
            one[1] = 0;
            s = one;
        }
        else
        {
            s = t->text ? t->text : "?";
        }
        n += (size_t)snprintf(buf + n, sizeof buf - n, "%s%s", n ? " " : "", s);
        if (n >= sizeof buf - 1)
        {
            break;
        }
    }
    return buf;
}

/* All messages as "line S text" (S = E or W, O for one of our own), joined by " | ". */
static const char *messages(const parsed *r)
{
    static char buf[1200];
    size_t i;
    size_t n = 0;
    buf[0] = 0;
    for (i = 0; i < r->ndiag; i++)
    {
        const planc_diag *d = &r->diag[i];
        n += (size_t)snprintf(buf + n, sizeof buf - n, "%s%u %c %s", n ? " | " : "",
                              (unsigned)d->global_line,
                              !d->from_compiler                ? 'O'
                              : d->severity == PLANC_SEV_ERROR ? 'E'
                                                               : 'W',
                              d->from_compiler ? d->text : "(ours)");
        if (n >= sizeof buf - 1)
        {
            break;
        }
    }
    return buf;
}

/* Every main program in the sources of this file has its INISTACK: without it each
 * statement gets INISTACK INVOCATION MISSING (parse_statements in src/planc/fe/parse.c; probes
 * INI01-INI09). The array and the INISTACK stand on lines that were there already, after
 * a ';', so that the line numbers the cases expect did not move. */
#define HEAD "MODULE m\nINTEGER : a,b ; INTEGER ARRAY : stk(0:9)\n"
#define MAIN "PROGRAM : main ; INISTACK stk\n"
#define TAIL "ENDROUTINE\nENDMODULE\n"

/* MAC20: the parameters are put into the text, and the text is read as source: INTEGER
 * and 2 make the one word INTEGER2. The '&' joins the body line to the $ENDMACRO, so no
 * line end is in the text. */
static void t_text_is_joined(void)
{
    parsed r = parse("MODULE m\n"
                     "$MACRO ex (p1,p2)\n\"p1\"\"p2\"&\n$ENDMACRO\n"
                     "ex(INTEGER,2) : i\n"
                     "ENDMODULE\n");
    size_t i;
    CHECK_STR(made(&r), "INTEGER2");
    CHECK_STR(messages(&r), "");
    for (i = 0; i < r.ntok; i++)
    {
        if (r.tok[i].file != 0)
        {
            CHECK(r.tok[i].kind == PLANC_TOK_KEYWORD);
            CHECK_INT(r.tok[i].sub, PLANC_KW_INTEGER2);
        }
    }
    done(&r);
}

/* MAC01: a body line keeps its line end. So the manual's own example (RM 10818), written
 * as the manual prints it, ends the statement after INTEGER2. */
static void t_body_keeps_its_line_end(void)
{
    parsed r = parse(HEAD "$MACRO two\n2\n$ENDMACRO\n" MAIN "two =: a\n" TAIL);
    CHECK_STR(made(&r), "2 /");
    /* "2" alone stores nothing; "=: a" cannot start a statement */
    CHECK_STR(messages(&r), "7 W EXPRESSION DOES NOT STORE A VALUE | 7 E ILLEGAL SYNTAX \"=:\"");
    done(&r);
}

/* MAC07: $ENDMACRO on the last line of the body: no line end in the text, the call can
 * stand inside an expression. */
static void t_endmacro_on_the_body_line(void)
{
    parsed r = parse(HEAD "$MACRO m2 (x)\n(\"x\"+2) $ENDMACRO\n" MAIN "m2(5) * 2 =: a\n" TAIL);
    CHECK_STR(made(&r), "( 5 + 2 )");
    CHECK_STR(messages(&r), "");
    done(&r);
}

/* MAC03: every token of the text and every message about it has the line of the call,
 * and the lines of the text are not counted. */
static void t_lines_are_those_of_the_call(void)
{
    parsed r = parse(HEAD "$MACRO bad (x)\n\"x\" =: a\nundef2 =: a\n3 =: a\n$ENDMACRO\n" MAIN
                          "0 =: a\nbad(1)\nundef3 =: a\n" TAIL);
    size_t i;
    CHECK_STR(messages(&r), "10 E ILLEGAL SYNTAX \"UNDEF2\" | 11 E ILLEGAL SYNTAX \"UNDEF3\"");
    for (i = 0; i < r.ntok; i++)
    {
        if (r.tok[i].file != 0)
        {
            CHECK_INT(r.tok[i].line, 10);
            CHECK_INT(r.tok[i].global_line, 10);
        }
    }
    CHECK_INT(r.tok[r.ntok - 1].global_line, 14); /* end of file: 13 lines were read */
    done(&r);
}

/* MAC13: blanks belong to a parameter; one in double quotes may hold ',' and ')'; the
 * letters of a string keep their case. MAC10: "()" is one empty parameter. */
static void t_actual_parameters(void)
{
    parsed r = parse(HEAD "$MACRO p (x,y)\n\"x\" =: a\n\"y\" =: b\n$ENDMACRO\n"
                          "$MACRO sh (v)\nOUTPUT(1,'A',\"v\")\n$ENDMACRO\n"
                          "$MACRO one (x)\n2\"x\" =: b\n$ENDMACRO\n" MAIN
                          "p( 7 , 2 )\nsh(\"'a,b)'\")\none()\n" TAIL);
    CHECK_STR(made(&r), "7 =: A / 2 =: B / OUTPUT ( 1 , A , a,b) ) / 2 =: B /");
    CHECK_STR(messages(&r), "");
    done(&r);
}

/* MAC10: a macro without parameters is called by its name alone; a "()" after it stays
 * in the source. MAC15: only the first ten characters of the name count. */
static void t_call_without_parameters(void)
{
    parsed r = parse(HEAD "$MACRO verylongname1\n1 =: a\n$ENDMACRO\n" MAIN
                          "verylongname2\nverylongname1()\n" TAIL);
    CHECK_STR(made(&r), "1 =: A / 1 =: A /");
    CHECK_STR(messages(&r), "8 E ILLEGAL SYNTAX \")\"");
    done(&r);
}

/* MAC13, MAC16: the text of a call is read as source, so a call in it is carried out
 * too - also a call of the macro itself, inside a $IF that ends it. */
static void t_calls_in_the_text(void)
{
    parsed r = parse(HEAD "$MACRO cnt (n)\n$IF \"n\" > 0 $THEN\na + \"n\" =: a\ncnt(\"n\"-1)\n"
                          "$ENDIF\n$ENDMACRO\n" MAIN "cnt(2)\n" TAIL);
    CHECK_STR(messages(&r), "");
    /* the three texts are in the list; the last one is skipped by its $IF */
    CHECK(strstr(made(&r), "A + 2 =: A") != NULL);
    CHECK(strstr(made(&r), "A + 2 - 1 =: A") != NULL);
    done(&r);
}

/* MAC21: fifteen calls inside each other are carried out, the sixteenth is refused. */
static void t_nesting_limit(void)
{
    parsed r =
        parse(HEAD "$MACRO r (n)\na + 1 =: a\nr(\"n\")\n$ENDMACRO\n" MAIN "0 =: a\nr(1)\n" TAIL);
    const char *m = made(&r);
    int bodies = 0;
    CHECK_STR(messages(&r), "9 E TOO MANY NESTED INCLUDES, MACRO/INLINE EXPANSIONS | "
                            "9 E ILLEGAL CHARACTER");
    for (; (m = strstr(m, "A + 1 =: A")) != NULL; m++)
    {
        bodies++;
    }
    CHECK_INT(bodies, 15);
    done(&r);
}

/* MAC17, MAC18: too few or too many parameters. (A statement follows each call, as in
 * the probes: what a malformed token does to the line after it is BUGS.md B1.) */
/* INVALID PARAMETER LIST is a WARNING; the error is the ILLEGAL CHARACTER after it. The
 * real compiler also compiles part of the body ("7 =: A" for p(7)); ours compiles none of
 * it, because which parameter is lost was not worked out (measurement file 1.5). */
static void t_wrong_number_of_parameters(void)
{
    parsed r = parse(HEAD "$MACRO p (x,y)\n\"x\" =: a\n\"y\" =: b\n$ENDMACRO\n" MAIN
                          "0 =: a\np(7)\n0 =: a\np(7,8,9)\n0 =: a\n" TAIL);
    CHECK_STR(messages(&r), "9 W INVALID PARAMETER LIST | 9 E ILLEGAL CHARACTER | "
                            "11 W INVALID PARAMETER LIST | 11 E ILLEGAL CHARACTER");
    done(&r);
}

/* MAC14: a parameter list that is not closed on its line. MAC05: a macro with parameters
 * called without them. */
static void t_parameter_list_not_there(void)
{
    parsed r = parse(HEAD "$MACRO f (x)\n(\"x\"+100) $ENDMACRO\n" MAIN
                          "0 =: a\nf(2\n0 =: a\nf\n0 =: a\n" TAIL);
    CHECK_STR(messages(&r), "7 E ILLEGAL CHARACTER | "
                            "9 E EXPECTS \"(\" ILLEGAL SYNTAX \"END OF STATEMENT\"");
    done(&r);
}

/* MAC04: a macro cannot have a name that is taken. The error, and then the command line,
 * the body and the $ENDMACRO are compiled as the source text they are. */
static void t_name_is_taken(void)
{
    parsed r = parse("MODULE m\nINTEGER : a, abc\n$MACRO abc\n5\n$ENDMACRO\nENDMODULE\n");
    CHECK_STR(messages(&r),
              "3 E IDENTIFIER ALREADY SPECIFIED/DECLARED \"ABC\" | "
              "3 E MISPLACED STATEMENT \"ABC\" | 3 W EXPRESSION DOES NOT STORE A VALUE | "
              "4 E MISPLACED STATEMENT \"\" | 4 W EXPRESSION DOES NOT STORE A VALUE | "
              "5 E MISPLACED ENDMACRO COMMAND");
    done(&r);
}

/* MAC09: a definition ends at the first $ENDMACRO; a $MACRO inside it is found when the
 * outer macro is called, and the rest of that text is not read. */
static void t_nested_definition(void)
{
    parsed r = parse(HEAD "$MACRO outer (x)\n$MACRO inner\n1 =: b\n$ENDMACRO\n$ENDMACRO\n" MAIN
                          "0 =: a\nouter(4)\n" TAIL);
    CHECK_STR(messages(&r), "7 E MISPLACED ENDMACRO COMMAND | "
                            "10 E ILLEGAL NESTED MACRO DEFINITION");
    done(&r);
}

/* MAC15: a macro defined inside a routine is gone after its ENDROUTINE. MAC22: a
 * definition and a call in text that $IF skips are not there. */
static void t_scope(void)
{
    parsed r = parse(HEAD "ROUTINE VOID,VOID : r1\n$MACRO loc (x)\n\"x\" =: a\n$ENDMACRO\n"
                          "loc(1)\nENDROUTINE\n"
                          "$IF 1 = 2 $THEN\n$MACRO m\n1 =: a\n$ENDMACRO\n$ELSE\n"
                          "$MACRO m\n2 =: a\n$ENDMACRO\n$ENDIF\n" MAIN
                          "0 =: a\n$IF 1 = 2 $THEN\nm(1,2\n$ENDIF\nm\nloc(2)\n" TAIL);
    CHECK_STR(made(&r), "1 =: A / 2 =: A /");
    CHECK_STR(messages(&r), "24 E ILLEGAL SYNTAX \"LOC\"");
    done(&r);
}

/* MAC12: "q" with q no formal parameter. MAC11: a quote directly after an operator
 * character goes on that run and is no reference; the quote in front of the ')' then
 * gives both warnings. Both carry the line of the body line. */
static void t_references_that_are_none(void)
{
    parsed r = parse(HEAD "$MACRO t2 (x)\n\"q\" =: a\n$ENDMACRO\n"
                          "$MACRO t1 (x,y)\n(\"x\"+\"y\") =: a\n$ENDMACRO\n" MAIN
                          "0 =: a\nt1(3,4)\n" TAIL);
    CHECK_STR(made(&r), "( 3 +\" Y \" =: A /");
    CHECK_STR(messages(&r), "4 W ILLEGAL FORMAL PARAMETER IN MACRO | "
                            "7 W ILLEGAL FORMAL PARAMETER IN MACRO | "
                            "7 W ILLEGAL PARAMETER REFERENCE IN MACRO BODY | "
                            "11 E EXPECTS \")\" ILLEGAL SYNTAX \"+\"\" | "
                            "11 W EXPRESSION DOES NOT STORE A VALUE | 11 E ILLEGAL SYNTAX \"+\"\"");
    done(&r);
}

/* MAC25: the end of the text of a call is a token boundary: 12 and then 3, not 123. */
static void t_no_joining_after_the_call(void)
{
    parsed r = parse(HEAD "$MACRO ex (p1,p2)\n\"p1\"\"p2\"&\n$ENDMACRO\n" MAIN
                          "0 =: a\nex(1,2)3 =: a\n" TAIL);
    CHECK_STR(made(&r), "12");
    CHECK_STR(messages(&r), "8 W EXPRESSION DOES NOT STORE A VALUE");
    done(&r);
}

/* What was not measured is refused with a message of our own, never guessed: a double
 * quote in a string of a body, and a body whose last operator character touches the
 * $ENDMACRO (MAC24: the real compiler never finishes on that).
 *
 * The first half is overtaken: a double quote in a string of a body HAS been run on the
 * real compiler since (tutorial program ch15/T1510, docs/tutorial/new-findings.md B.12):
 * "name" inside a string is not replaced, and the macro compiles. Our front end still
 * refuses it, and this case still checks that it does. When copy_body() in
 * src/planc/fe/macros.inc is taught the measured rule, the first half of this case has to
 * change with it. */
/* BUGS.md A7 (closed 2026-10-12): a double quote in a string or in a comment of a macro
 * body is plain text - nothing is replaced, no message (probes MAC27-MAC30, which the
 * word-for-word test holds; tutorial program ch15/T1510). Here: the text of the string
 * that reaches the compiler still has the quotes and the name. */
static void t_quote_in_a_string_or_comment(void)
{
    parsed r = parse(HEAD "$MACRO q1 (x)\nOUTPUT(1,'A','say \"x\" now')  % a \" here\n"
                          "\"x\" =: b\n$ENDMACRO\n" MAIN "q1(a)\n" TAIL);
    size_t i;
    int seen = 0;
    CHECK_INT(r.ndiag, 0);
    for (i = 0; i < r.ntok; i++)
    {
        if (r.tok[i].kind == PLANC_TOK_STRING && strcmp(r.tok[i].text, "say \"x\" now") == 0)
        {
            seen = 1;
        }
    }
    CHECK(seen);
    done(&r);
}

static void t_not_measured_is_refused(void)
{
    /* a quote in front of a blank: not measured (a quote in a STRING is, see
     * t_quote_in_a_string_or_comment below) */
    parsed r = parse(HEAD "$MACRO q1 (x)\n1 =: a \" 2 =: b\n$ENDMACRO\n" TAIL);
    CHECK_INT(r.ndiag >= 1, 1);
    if (r.ndiag >= 1)
    {
        CHECK_INT(r.diag[0].from_compiler, 0);
        CHECK(r.diag[0].severity == PLANC_SEV_ERROR);
        CHECK_INT(r.diag[0].id, PLANC_D_NOT_SUPPORTED_YET);
        CHECK_INT(r.diag[0].line, 4);
    }
    done(&r);
    /* a quote in front of '(' : the code used to drop the '(' as it does a ')' (probe
     * MAC11 measured ')' only); refused since 2026-10-12 */
    r = parse(HEAD "$MACRO q2 (x)\n1 =: a \"(2)\n$ENDMACRO\n" TAIL);
    CHECK_INT(r.ndiag >= 1, 1);
    if (r.ndiag >= 1)
    {
        CHECK_INT(r.diag[0].from_compiler, 0);
        CHECK_INT(r.diag[0].id, PLANC_D_NOT_SUPPORTED_YET);
    }
    done(&r);
    r = parse(HEAD "$MACRO mi\n-&\n$ENDMACRO\n" MAIN "0 =: a\n" TAIL);
    CHECK_INT(r.ndiag, 1);
    if (r.ndiag == 1)
    {
        CHECK_INT(r.diag[0].from_compiler, 0);
        CHECK_INT(r.diag[0].id, PLANC_D_NOT_SUPPORTED_YET);
        CHECK_INT(r.diag[0].line, 3);
    }
    done(&r);
}

const ptest_case macro_cases[] = {
    {"macro.text_is_joined", t_text_is_joined},
    {"macro.body_keeps_its_line_end", t_body_keeps_its_line_end},
    {"macro.endmacro_on_the_body_line", t_endmacro_on_the_body_line},
    {"macro.lines_are_those_of_the_call", t_lines_are_those_of_the_call},
    {"macro.actual_parameters", t_actual_parameters},
    {"macro.call_without_parameters", t_call_without_parameters},
    {"macro.calls_in_the_text", t_calls_in_the_text},
    {"macro.nesting_limit", t_nesting_limit},
    {"macro.wrong_number_of_parameters", t_wrong_number_of_parameters},
    {"macro.parameter_list_not_there", t_parameter_list_not_there},
    {"macro.name_is_taken", t_name_is_taken},
    {"macro.nested_definition", t_nested_definition},
    {"macro.scope", t_scope},
    {"macro.references_that_are_none", t_references_that_are_none},
    {"macro.no_joining_after_the_call", t_no_joining_after_the_call},
    {"macro.not_measured_is_refused", t_not_measured_is_refused},
    {"macro.quote_in_a_string_or_comment_is_text", t_quote_in_a_string_or_comment},
    {NULL, NULL}};
