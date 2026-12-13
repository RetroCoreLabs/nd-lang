/*
 * test_types.c - the name and type checks of the front end (declare_how in
 * src/planc/fe/parse.c, src/planc/fe/types.inc).
 *
 * Each case names the probe program the rule was measured with on the real PLANC-500 G
 * (tests/oracle/dcl/DCL32-DCL67, tests/oracle/exp/TYP01-TYP19);
 * docs/measurements/types-2026-10-12.md has the results. The unit test diag_text compares
 * every one of those probes with the real compiler's messages; the cases here are small
 * programs of their own, so that a rule that breaks is named by what it is.
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

/* All messages of a source as "line S text" (S = E or W, O for one of our own), joined
 * by " | ". */
static const char *messages_of(const char *text)
{
    static char buf[1200];
    planc_source *src = planc_source_from_buffer("test", text, strlen(text));
    planc_result *res = planc_analyse(src, NULL);
    size_t i;
    size_t n = 0;
    size_t ndiag;
    const planc_diag *d = planc_diagnostics(res, &ndiag);

    buf[0] = 0;
    for (i = 0; i < ndiag; i++)
    {
        n += (size_t)snprintf(buf + n, sizeof buf - n, "%s%u %c %s", n ? " | " : "",
                              (unsigned)d[i].global_line,
                              !d[i].from_compiler                ? 'O'
                              : d[i].severity == PLANC_SEV_ERROR ? 'E'
                                                                 : 'W',
                              d[i].from_compiler ? d[i].text : "(ours)");
        if (n >= sizeof buf - 1)
        {
            break;
        }
    }
    planc_free(res);
    planc_source_free(src);
    return buf;
}

/* Every main program in the sources of this file has its INISTACK: without it each
 * statement gets INISTACK INVOCATION MISSING (parse_statements in src/planc/fe/parse.c; probes
 * INI01-INI09). The array and the INISTACK stand on lines that were there already, after
 * a ';', so that the line numbers the cases expect did not move. */
/* Lines 1 to 12 declare; the statements under test start at line 14. */
#define HEAD                                                                                       \
    "MODULE m\n"                                                                                   \
    "INTEGER : i, j ; INTEGER ARRAY : stk(0:9)\nINTEGER1 : b1\nBOOLEAN : f\n"                      \
    "TYPE col = ENUMERATION (red, green)\ncol : c\n"                                               \
    "INTEGER POINTER : ip\nINTEGER2 POINTER : hp\n"                                                \
    "TYPE rec = RECORD\n  INTEGER : ra\nENDRECORD\nrec : v1\n"                                     \
    "PROGRAM : main ; INISTACK stk\n"
#define TAIL "ENDROUTINE\nENDMODULE\n"

/* DCL45, DCL46, DCL63: no name hides an outer one. A data-element is warned about, a
 * formal parameter is an error; two routines may use the same local name. */
static void t_no_hiding(void)
{
    CHECK_STR(messages_of("MODULE m\nINTEGER : g\n"
                          "ROUTINE VOID,VOID (INTEGER) : ra(x)\n  INTEGER : loc\nENDROUTINE\n"
                          "ROUTINE VOID,VOID (INTEGER) : rb(x)\n  INTEGER : loc\n"
                          "  INTEGER : g\nENDROUTINE\nENDMODULE\n"),
              "8 W IDENTIFIER ALREADY SPECIFIED/DECLARED \"G\"");
    CHECK_STR(messages_of("MODULE m\nINTEGER : g\n"
                          "ROUTINE VOID,VOID (INTEGER) : ra(g)\nENDROUTINE\nENDMODULE\n"),
              "3 E IDENTIFIER ALREADY SPECIFIED/DECLARED \"G\"");
}

/* DCL39, DCL43, DCL35: the components of a record are names of the scope the record
 * stands in. */
static void t_component_names(void)
{
    CHECK_STR(messages_of(HEAD "5 =: ra\n" TAIL),
              "14 E QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"RA\"");
    CHECK_STR(messages_of("MODULE m\nTYPE r1 = RECORD\n  INTEGER : h\nENDRECORD\n"
                          "TYPE r2 = RECORD\n  INTEGER : h\nENDRECORD\n"
                          "INTEGER : h\nENDMODULE\n"),
              "8 W IDENTIFIER ALREADY SPECIFIED/DECLARED \"H\"");
}

/* DCL37, DCL52, DCL55: the member type of a set starts at 0 or 1 and ends at 255 or
 * below; DCL57, DCL59: members written twice or outside 0 to 255. */
static void t_sets(void)
{
    CHECK_STR(messages_of("MODULE m\nTYPE a = INTEGER RANGE (0:255) SET\n"
                          "TYPE b = INTEGER RANGE (1:20) SET\n"
                          "TYPE c = INTEGER RANGE (2:20) SET\nENDMODULE\n"),
              "4 W OUT OF RANGE | 4 W OUT OF RANGE");
    CHECK_STR(messages_of("MODULE m\nTYPE s = INTEGER RANGE (0:40) SET\n"
                          "s : a := (1, 1, 1)\ns : b := (41)\ns : c := (256)\nENDMODULE\n"),
              "3 W SET MEMBER OVERLAP | 3 W SET MEMBER OVERLAP | 5 W SET MEMBER OVERLAP");
}

/* DCL40, DCL49, DCL54: the selector of a CASE and the values of its INCASE lists. */
static void t_case(void)
{
    CHECK_STR(messages_of(HEAD "CASE i\nINCASE 1\n1 =: j\nENDCASE\n" TAIL), "14 W OUT OF RANGE");
    CHECK_STR(messages_of(HEAD "CASE b1\nINCASE 1\n1 =: j\nENDCASE\n" TAIL), "14 W OUT OF RANGE");
    CHECK_STR(
        messages_of("MODULE m\nINTEGER RANGE (0:7) : r\nINTEGER : j ; INTEGER ARRAY : stk(0:9)\n"
                    "PROGRAM : main ; INISTACK stk\n"
                    "CASE r\nINCASE 1\n1 =: j\nINCASE 1\n2 =: j\nINCASE 2\n3 =: j\n"
                    "ELSE\n4 =: j\nENDCASE\n" TAIL),
        "8 E INCASE CONTAINS INVALID VALUE | 10 E ILLEGAL SYNTAX \"INCASE\" | "
        "12 E ILLEGAL SYNTAX \"ELSE\" | 14 E ILLEGAL SYNTAX \"ENDCASE\"");
    /* TYP16, TYP18: a number for an enumeration; no ELSE and not every literal */
    CHECK_STR(messages_of(HEAD "CASE c\nINCASE 1\n1 =: j\nENDCASE\n" TAIL),
              "15 E ILLEGAL DATA TYPE \"INTEGER1\" | "
              "17 W REQUIRE ELSE OR ALL POSSIBLE VALUES USED IN INCASE PARTS");
    CHECK_STR(messages_of(HEAD "CASE c\nINCASE red, green\n1 =: j\nENDCASE\n" TAIL), "");
}

/* TYP01, TYP02: what may be stored into what. The message names the target. */
static void t_stores(void)
{
    CHECK_STR(messages_of(HEAD "i =: b1\nb1 =: i\n300 =: b1\nNIL =: ip\n#A =: i\n" TAIL), "");
    CHECK_STR(messages_of(HEAD "f =: i\n" TAIL), "14 E ILLEGAL DATA TYPE \"I\"");
    CHECK_STR(messages_of(HEAD "1 =: f\n" TAIL), "14 E ILLEGAL DATA TYPE \"F\"");
    CHECK_STR(messages_of(HEAD "1 =: c\n" TAIL), "14 E ILLEGAL DATA TYPE \"C\"");
    CHECK_STR(messages_of(HEAD "ip =: hp\n" TAIL), "14 E ILLEGAL DATA TYPE \"HP\"");
    CHECK_STR(messages_of(HEAD "0 =: ip\n" TAIL), "14 E ILLEGAL DATA TYPE \"IP\"");
    /* TYP10: a component is named by its own name */
    CHECK_STR(messages_of(HEAD "f =: v1.ra\n" TAIL), "14 E ILLEGAL DATA TYPE \"RA\"");
}

/* DCL41, DCL44: ADDR takes the name alone; a component after it is applied to the
 * address. */
static void t_addr(void)
{
    CHECK_STR(messages_of(HEAD "ADDR v1.ra =: i\nADDR(v1.ra) =: ip\n" TAIL), "");
    CHECK_STR(messages_of(HEAD "ADDR v1.ra =: ip\n" TAIL), "14 E ILLEGAL DATA TYPE \"IP\"");
    CHECK_STR(messages_of(HEAD "ADDR(v1.ra) =: hp\n" TAIL), "14 E ILLEGAL DATA TYPE \"HP\"");
}

/* TYP04, TYP05: operands. The message names the operator. */
static void t_operands(void)
{
    CHECK_STR(messages_of(HEAD "i + b1 =: i\ni = b1 =: f\nip = hp =: f\n" TAIL), "");
    CHECK_STR(messages_of(HEAD "i + f =: i\n" TAIL), "14 E ILLEGAL DATA TYPE \"+\"");
    CHECK_STR(messages_of(HEAD "i AND f =: i\n" TAIL), "14 E ILLEGAL DATA TYPE \"AND\"");
    CHECK_STR(messages_of(HEAD "i = f =: f\n" TAIL), "14 E ILLEGAL DATA TYPE \"=\"");
    CHECK_STR(messages_of(HEAD "NOT c =: c\n" TAIL), "14 E ILLEGAL DATA TYPE \"NOT\"");
    CHECK_STR(messages_of(HEAD "i MOD f =: i\n" TAIL), "14 E ILLEGAL DATA TYPE \"MOD\"");
}

/* TYP06: a condition is a BOOLEAN. The message names the expression. */
static void t_conditions(void)
{
    CHECK_STR(messages_of(HEAD "IF f THEN 1 =: j ENDIF\n" TAIL), "");
    CHECK_STR(messages_of(HEAD "IF i THEN 1 =: j ENDIF\n" TAIL),
              "14 E INVALID CONDITIONAL EXPRESSION \"I\"");
    CHECK_STR(messages_of(HEAD "IF i + 1 THEN 1 =: j ENDIF\n" TAIL),
              "14 E INVALID CONDITIONAL EXPRESSION \"+\"");
    CHECK_STR(messages_of(HEAD "IF 1 THEN 1 =: j ENDIF\n" TAIL),
              "14 E INVALID CONDITIONAL EXPRESSION \"\"");
    /* TYP13: after the error of a FOR its ENDFOR is not read */
    CHECK_STR(messages_of(HEAD "FOR f IN 1:3 DO 1 =: j ENDFOR\n2 =: j\n" TAIL),
              "14 E ILLEGAL DATA TYPE \"IN\" | "
              "16 E MISSING KEYWORD, ENDIF/ENDCASE/ENDFOR/ENDDO OR ENDON");
}

/* TYP07, TYP08, TYP09: parameters, their number, in-values and RETURN. */
static void t_calls(void)
{
#define ROUTINES                                                                                   \
    "MODULE m\nINTEGER : i ; INTEGER ARRAY : stk(0:9)\nBOOLEAN : f\n"                              \
    "ROUTINE VOID,VOID (INTEGER) : p1(a)\nENDROUTINE\n"                                            \
    "ROUTINE VOID,VOID (INTEGER, INTEGER) : p2(a, e)\nENDROUTINE\n"                                \
    "ROUTINE VOID,VOID (INTEGER WRITE) : pw(a)\nENDROUTINE\n"                                      \
    "ROUTINE INTEGER,VOID : ri\nENDROUTINE\n"                                                      \
    "PROGRAM : main ; INISTACK stk\n" /* the statements start at line 13 */
    CHECK_STR(messages_of(ROUTINES "p1(i)\np2(1,2)\npw(i)\ni ri\n" TAIL), "");
    CHECK_STR(messages_of(ROUTINES "p1(f)\n" TAIL), "13 E ILLEGAL DATA TYPE \"P1\"");
    CHECK_STR(messages_of(ROUTINES "p2(1)\n" TAIL), "13 E INVALID PARAMETER LIST \"P2\"");
    CHECK_STR(messages_of(ROUTINES "p2(1,2,3)\n" TAIL), "13 E INVALID PARAMETER LIST \"P2\"");
    CHECK_STR(messages_of(ROUTINES "pw(1)\n" TAIL),
              "13 E INVALID ACTUAL PARAMETER, FORMAL PARAMETER DECLARED AS WRITE");
    CHECK_STR(messages_of(ROUTINES "f ri\n" TAIL), "13 E ILLEGAL DATA TYPE \"RI\"");
    CHECK_STR(messages_of("MODULE m\nBOOLEAN : f\nINTEGER : i\n"
                          "ROUTINE VOID,INTEGER : q1\n  f RETURN\nENDROUTINE\n"
                          "ROUTINE VOID,INTEGER : q2\n  1 =: i\nENDROUTINE\n"
                          "ROUTINE VOID,INTEGER : q3\n  IF f THEN 1 RETURN ELSE 2 RETURN ENDIF\n"
                          "ENDROUTINE\nENDMODULE\n"),
              "5 E ILLEGAL DATA TYPE \"RETURN\" | "
              "9 W ROUTINE WITH AN OUT-VALUE REQUIRES A RETURN");
}

/* DCL66: bounds at the outer level of a module. */
static void t_bounds(void)
{
    CHECK_STR(messages_of("MODULE m\nINTEGER ARRAY : zz\nENDMODULE\n"),
              "2 E ARRAY BOUNDS MISSING \"ZZ\" | 3 W NOT PREVIOUSLY DECLARED \"ZZ\"");
    CHECK_STR(messages_of("MODULE m\nINTEGER ARRAY ARRAY : m2(1:2,1:3)\n"
                          "BYTES : hs := ''\nENDMODULE\n"),
              "");
}

const ptest_case types_cases[] = {
    {"types.no_name_hides_an_outer_one", t_no_hiding},
    {"types.component_names_are_names_of_the_scope", t_component_names},
    {"types.set_ranges_and_members", t_sets},
    {"types.case_selector_and_incase_values", t_case},
    {"types.stores", t_stores},
    {"types.addr_takes_the_name_alone", t_addr},
    {"types.operands", t_operands},
    {"types.conditions_and_for", t_conditions},
    {"types.calls_and_return", t_calls},
    {"types.array_bounds", t_bounds},
    {NULL, NULL}};
