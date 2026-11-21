/*
 * test_be_nd100.c - the ND-100 back end (src/be-nd100), pieces of its text.
 *
 * The whole way - our object and program file against the real PLANC-100 F's, and what the
 * program prints - is src/be-nd100/tests/e2e_nd100.c. Here: the text the back end writes
 * for a probe, checked line by line against the real compiler's code for that probe (the
 * listing named at each case), and the forms it must refuse by name.
 */
#include "ptest.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit100.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The ND-100 text of a probe of tests/oracle100, or NULL. *why gets the reason of a refusal
 * (front end or back end). */
static char *compile100(const char *name, const char *text, const char **why)
{
    planc_options opt;
    planc_source *src = planc_source_from_buffer(name, text, strlen(text));
    planc_result *res;
    const ir_unit *unit;
    char *as = NULL;
    static char diag[256];

    memset(&opt, 0, sizeof opt);
    opt.target_machine = 100;
    opt.data_layout = 100;
    res = planc_analyse(src, &opt);
    unit = planc_lower(res);
    *why = NULL;
    if (unit)
    {
        as = nd100_emit(unit, NULL, why);
    }
    else
    {
        size_t n;
        const planc_diag *d = planc_diagnostics(res, &n);
        snprintf(diag, sizeof diag, "%s", n > 0 ? d[0].text : "not lowered");
        *why = diag;
    }
    planc_free(res);
    planc_source_free(src);
    return as;
}

static char *probe_text(const char *probe)
{
    char path[1024];
    size_t len;
    snprintf(path, sizeof path, "%s/oracle100/%s.PLNC", PLANC_TEST_DATA_DIR, probe);
    return test_read_file(path, &len);
}

/* Every line of `lines` (each ending with "\n") is found in `as`, in that order, one right
 * behind the other. */
static void expect_run(const char *probe, const char *as, const char *lines)
{
    const char *at = strstr(as, lines);
    if (at == NULL)
    {
        printf("    %s: the lines\n%s    are not in the text, one behind the other\n", probe,
               lines);
        ptest_failed_checks++;
    }
}

static char *compile_probe(const char *probe)
{
    const char *why;
    char *text = probe_text(probe);
    char *as;
    CHECK(text != NULL);
    if (!text)
    {
        return NULL;
    }
    as = compile100(probe, text, &why);
    free(text);
    if (!as)
    {
        printf("    %s: refused: %s\n", probe, why ? why : "?");
        ptest_failed_checks++;
    }
    return as;
}

/* INPUT of a number into an INTEGER of the module, and its value stored (tests/oracle100
 * NIN1, real code 477-516): JPL I (5INI4 ; JPL I (5ERET ; STA ,B -172 ; LDX ,B -176 ;
 * LDD ,X 12 ; COPY SD DA ; STA I n ; LDA ,B -172 ; STA I got. The text is decimal. */
static void t_input_int_value(void)
{
    char *as = compile_probe("NIN1");
    if (!as)
    {
        return;
    }
    expect_run("NIN1", as,
               "\tjpl i Lp2\n\tjpl i Lp3\n\tsta ,b -122\n\tldx ,b -126\n\tldd ,x 10\n"
               "\tcopy sd da\n\tsta i Lp4\n\tlda ,b -122\n\tsta i Lp5\n");
    CHECK(strstr(as, "Lp2:\t.word _5INI4\n") != NULL);
    free(as);
}

/* INPUT of a text into a BYTES (1:8) of the module, its value stored (NIN2 520-536): the
 * BYTES as for OUTPUT, SAA 10 ; COPY SA DD ; SAA 1 ; LDT ; STF ,X 12, then 5INBY, 5ERET and
 * STA I got. */
static void t_input_text_value(void)
{
    char *as = compile_probe("NIN2");
    if (!as)
    {
        return;
    }
    expect_run("NIN2", as,
               "\tsaa 8\n\tcopy sa dd\n\tsaa 1\n\tldt Lp2\n\tstf ,x 10\n\tjpl i Lp7\n"
               "\tjpl i Lp5\n\tsta i Lp8\n");
    CHECK(strstr(as, "Lp7:\t.word _5INBY\n") != NULL);
    free(as);
}

/* INPUT into a local INTEGER and a local BYTES of a routine (NIN4 464-515): the word for A
 * is the first behind the locals (STA ,B -170), the number goes to STA ,B -172. */
static void t_input_frame(void)
{
    char *as = compile_probe("NIN4");
    if (!as)
    {
        return;
    }
    expect_run("NIN4", as,
               "\tsta ,b -120\n\tldx ,b -126\n\tldd ,x 10\n\tcopy sd da\n\tsta ,b -122\n");
    CHECK(strstr(as, "\t.word _5INBY\n") != NULL);
    free(as);
}

/* What was not measured is refused by name (BUGS.md nd100 D46). */
static void t_input_refused(void)
{
    static const char *const src[] = {
        /* an element */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER ARRAY : a(0:3)\nPROGRAM : main\n"
        "INISTACK stack\nINPUT(1,'I4',a(1))\nENDROUTINE\nENDMODULE\n",
        /* a REAL */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nREAL : r\nPROGRAM : main\n"
        "INISTACK stack\nINPUT(1,'F8.3',r)\nENDROUTINE\nENDMODULE\n",
        /* the value inside an expression */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : n, g\nPROGRAM : main\n"
        "INISTACK stack\nINPUT(1,'I4',n) + 1 =: g\nENDROUTINE\nENDMODULE\n",
        /* the value into a local */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : n\nPROGRAM : main\nINTEGER : g\n"
        "INISTACK stack\nINPUT(1,'I4',n) =: g\nENDROUTINE\nENDMODULE\n",
        /* the value of OUTPUT */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER : g\nPROGRAM : main\n"
        "INISTACK stack\nOUTPUT(1,'I4',5) =: g\nENDROUTINE\nENDMODULE\n"};
    size_t i;
    for (i = 0; i < sizeof src / sizeof src[0]; i++)
    {
        const char *why;
        char *as = compile100("refused", src[i], &why);
        if (as)
        {
            printf("    case %u was compiled; it must be refused\n", (unsigned)i);
            ptest_failed_checks++;
            free(as);
        }
        CHECK(why != NULL);
    }
}

/* A program with a line for each place that gets a line entry of its own: a routine, an IF
 * with ELSE, INISTACK, a FOR and a call. The same text is in test_be_nd500.c (lines_g). */
static const char lines_src[] = "MODULE lines\n"                         /* 1 */
                                "INTEGER ARRAY : stack(0:300)\n"         /* 2 */
                                "INTEGER : n, total\n"                   /* 3 */
                                "\n"                                     /* 4 */
                                "ROUTINE INTEGER,INTEGER : twice\n"      /* 5 */
                                "  @ * 2 RETURN\n"                       /* 6 */
                                "ENDROUTINE\n"                           /* 7 */
                                "\n"                                     /* 8 */
                                "ROUTINE INTEGER,VOID : show\n"          /* 9 */
                                "  IF @ > 10 THEN\n"                     /* 10 */
                                "    OUTPUT(1,'A',' big')\n"             /* 11 */
                                "  ELSE\n"                               /* 12 */
                                "    OUTPUT(1,'A',' low')\n"             /* 13 */
                                "  ENDIF\n"                              /* 14 */
                                "  OUTPUT(1,'I6',@)\n"                   /* 15 */
                                "ENDROUTINE\n"                           /* 16 */
                                "\n"                                     /* 17 */
                                "PROGRAM : main\n"                       /* 18 */
                                "  INISTACK stack\n"                     /* 19 */
                                "  0 =: total\n"                         /* 20 */
                                "  FOR n IN 1:5 DO\n"                    /* 21 */
                                "    total + n twice =: total\n"         /* 22 */
                                "  ENDFOR\n"                             /* 23 */
                                "  total show\n"                         /* 24 */
                                "ENDROUTINE\n"                           /* 25 */
                                "ENDMODULE\n";                           /* 26 */

/* planc -g --target 100 (BUGS.md P3): INISTACK gets the entry of its line in front of SAX 0
 * and 5INIT (its code is the head of the main program); the jump in front of ELSE and the
 * label behind it stand at the ELSE (12), the labels behind the IF at the ENDIF (14), the
 * labels behind the loop at the ENDFOR (23). Before, INISTACK had no entry and the labels
 * at ENDIF had a second entry for line 10. The step of the loop stays at the FOR (21). */
static void t_line_entries(void)
{
    planc_options opt;
    planc_source *src = planc_source_from_buffer("LINES.PLNC", lines_src, strlen(lines_src));
    planc_result *res;
    const ir_unit *unit;
    const char *why = NULL;
    char *as = NULL;
    char got[256];
    size_t used = 0;
    const char *p;

    memset(&opt, 0, sizeof opt);
    opt.target_machine = 100;
    opt.data_layout = 100;
    res = planc_analyse(src, &opt);
    unit = planc_lower(res);
    CHECK(unit != NULL);
    if (unit)
    {
        as = nd100_emit_g(unit, NULL, &why, "LINES.PLNC");
    }
    CHECK(as != NULL);
    if (as)
    {
        got[0] = '\0';
        for (p = strstr(as, ".stabn 68,0,"); p; p = strstr(p + 1, ".stabn 68,0,"))
        {
            int n = 0;
            while (p[12 + n] >= '0' && p[12 + n] <= '9' && used + 2 < sizeof got)
            {
                got[used++] = p[12 + n];
                n++;
            }
            got[used++] = ' ';
            got[used] = '\0';
        }
        CHECK_STR(got, "6 10 11 12 13 14 15 19 20 21 22 21 23 24 ");
        CHECK(strstr(as, "\t.stabn 68,0,19,Lg7\nLg7:\n\tsax 0\n") != NULL);
        free(as);
    }
    planc_free(res);
    planc_source_free(src);
}

const ptest_case be_nd100_cases[] = {{"be_nd100.line_entries", t_line_entries},
                                     {"be_nd100.input_int_value", t_input_int_value},
                                     {"be_nd100.input_text_value", t_input_text_value},
                                     {"be_nd100.input_frame", t_input_frame},
                                     {"be_nd100.input_refused", t_input_refused},
                                     {NULL, NULL}};
