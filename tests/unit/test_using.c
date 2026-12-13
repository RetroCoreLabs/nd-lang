/*
 * test_using.c - USING ... ENDUSING in the front end (parse_using in src/planc/fe/parse.c).
 *
 * Each case names the probe program (tests/oracle/exp/USEnn.PLNC) the rule was measured
 * with on the real PLANC-500 G; docs/measurements/macros-using-2026-10-12.md section 2
 * has the results. The probes that run are also run end to end (USE01, USE02, USE06); the
 * code for a USING is checked in test_be_nd500.c.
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
#define HEAD                                                                                       \
    "MODULE m\n"                                                                                   \
    "TYPE arec = RECORD\n  INTEGER : f\n  INTEGER : g\nENDRECORD\n"                                \
    "TYPE brec = RECORD\n  INTEGER : f\n  INTEGER : h\nENDRECORD\n"                                \
    "arec : v1\nbrec : v2\narec POINTER : pp\nINTEGER : i ; INTEGER ARRAY : stk(0:9)\n"            \
    "PROGRAM : main ; INISTACK stk\n0 =: i\n" /* "0 =: i" is line 15 */
#define TAIL "ENDROUTINE\nENDMODULE\n"

/* USE01, USE02: a record, a record pointer, a list; the names of the components are
 * known inside and take part in expressions like any data-element. */
static void t_components_are_named_alone(void)
{
    CHECK_STR(messages_of(HEAD "USING v1\n5 =: f\nf + g =: i\nENDUSING\n"
                               "USING pp\n6 =: g\nENDUSING\n"
                               "USING v1, v2\n7 =: h\n8 =: g\n9 =: f\n10 =: v1.f\nENDUSING\n" TAIL),
              "");
}

/* USE02: the names stand for "pointer.component" only between USING and ENDUSING. Outside,
 * the name of a component standing alone is QUALIFIER REQUIRED FOR THIS RECORD COMPONENT
 * (probe DCL43, "5 =: ca"). */
static void t_names_end_with_the_block(void)
{
    CHECK_STR(messages_of(HEAD "USING v1\n5 =: f\nENDUSING\n6 =: f\n" TAIL),
              "19 E QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"F\"");
    /* a component of a record that is not in the list is not known inside either */
    CHECK_STR(messages_of(HEAD "USING v1\n5 =: h\nENDUSING\n" TAIL),
              "17 E QUALIFIER REQUIRED FOR THIS RECORD COMPONENT \"H\"");
}

/* USE03: an item that is no record and no record pointer is a warning that names its
 * type; the statements inside are compiled as they stand. */
static void t_item_must_be_a_record(void)
{
    CHECK_STR(messages_of(HEAD "USING i\n5 =: i\nENDUSING\n" TAIL),
              "16 W MUST BE A RECORD OR RECORD POINTER \"INTEGER\"");
}

/* USE04: ENDUSING without USING. USE05: USING without ENDUSING - the warning is on the
 * line of the word that ends the block. */
static void t_nesting(void)
{
    CHECK_STR(messages_of(HEAD "5 =: v1.f\nENDUSING\n1 =: i\n" TAIL),
              "17 W ILLEGAL USING-ENDUSING NESTING");
    CHECK_STR(messages_of(HEAD "USING v1\n5 =: f\n1 =: i\n" TAIL),
              "19 W ILLEGAL USING-ENDUSING NESTING");
}

/* KW38, KW39: a program may declare USING or ENDUSING as a name of its own (with the
 * warning the real compiler gives); the word is then that name, not the statement. */
static void t_words_can_be_declared(void)
{
    CHECK_STR(messages_of("MODULE m\nINTEGER : USING ; INTEGER ARRAY : stk(0:9)\n"
                          "PROGRAM : main ; INISTACK stk\n7 =: USING\n" TAIL),
              "2 W IDENTIFIER ALREADY SPECIFIED/DECLARED \"USING\"");
}

const ptest_case using_cases[] = {
    {"using.components_are_named_alone", t_components_are_named_alone},
    {"using.names_end_with_the_block", t_names_end_with_the_block},
    {"using.item_must_be_a_record", t_item_must_be_a_record},
    {"using.nesting", t_nesting},
    {"using.words_can_be_declared", t_words_can_be_declared},
    {NULL, NULL}};
