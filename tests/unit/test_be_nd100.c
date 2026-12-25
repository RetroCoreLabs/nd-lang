/*
 * test_be_nd100.c - the ND-100 back end (src/planc/be-nd100), pieces of its text.
 *
 * The whole way - our object and program file against the real PLANC-100 F's, and what the
 * program prints - is src/planc/be-nd100/tests/e2e_nd100.c. Here: the text the back end writes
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
    static char incdir[1024];

    memset(&opt, 0, sizeof opt);
    /* the include folder of e2e_nd100 (-I tests/corpus/include): MON-CALL-NAMES for the
     * MONITOR_CALL of the probes FO3 and FO4 */
    snprintf(incdir, sizeof incdir, "%s/corpus/include", PLANC_TEST_DATA_DIR);
    opt.include = test_include;
    opt.include_user = incdir;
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

/* INPUT into an element of an INTEGER ARRAY of the module (NIN6 513-522): 5INI4, 5ERET, the
 * word for A, the number's low word, LDX I i ; STA ,X I ia. The text is decimal. */
static void t_input_elem(void)
{
    char *as = compile_probe("NIN6");
    if (!as)
    {
        return;
    }
    expect_run("NIN6", as,
               "\tjpl i Lp3\n\tjpl i Lp4\n\tsta ,b -122\n\tldx ,b -126\n\tldd ,x 10\n"
               "\tcopy sd da\n\tldx i Lp1\n\tsta ,x i Lp5\n");
    expect_run("NIN6", as, "\tcopy sd da\n\tsax 1\n\tsta ,x i Lp5\n");
    free(as);
}

/* INPUT into an INTEGER4 of the module (NIN7 600-605): both words, STD I q. */
static void t_input_int4(void)
{
    char *as = compile_probe("NIN7");
    if (!as)
    {
        return;
    }
    expect_run("NIN7", as, "\tsta ,b -122\n\tldx ,b -126\n\tldd ,x 10\n\tstd i Lp15\n");
    free(as);
}

/* INPUT into a REAL8 of the module (NIN8 510-513): its address at X+12, 5INRE, 5ERET and
 * nothing stored behind it. */
static void t_input_real8(void)
{
    char *as = compile_probe("NIN8");
    if (!as)
    {
        return;
    }
    expect_run("NIN8", as, "\tlda Lp2\n\tsta ,x 10\n\tjpl i Lp3\n\tjpl i Lp4\n\tsaa 1\n");
    CHECK(strstr(as, "Lp3:\t.word _5INRE\n") != NULL);
    free(as);
}

/* What was not measured is refused by name (BUGS.md nd100 D46). */
/* INPUT of a REAL of the module (tests/oracle100 NIN5 503-535): the REAL made a REAL8 in the
 * stack element, 5INRE, the count behind the four words, then 5DCVR and STF I g. */
static void t_input_real(void)
{
    const char *why = NULL;
    char *text = probe_text("NIN5");
    char *as;
    CHECK(text != NULL);
    if (!text)
    {
        return;
    }
    as = compile100("NIN5", text, &why);
    free(text);
    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    CHECK(strstr(as, "\tldf i Lp2\n\tjpl i Lp3\n\tjpl i Lp4\n\tcopy sa dx\n\tldf ,x 0\n"
                     "\tstf ,b -122\n\tlda ,x 3\n\tsta ,b -119\n\tcopy sb da\n\taaa -122\n"
                     "\tldx ,b -126\n\tsta ,x 10\n\tjpl i Lp5\n\tjpl i Lp4\n\tsta ,b -118\n"
                     "\tldx ,b -126\n\tlda ,x 10\n\tjpl i Lp6\n\tjpl i Lp4\n\tstf i Lp2\n") != NULL);
    CHECK(strstr(as, "Lp5:\t.word _5INRE\n") != NULL && strstr(as, "Lp6:\t.word _5DCVR\n") != NULL);
    free(as);
}

/* INPUT into ia(i + 1) (NING 515-525): the index into X behind 5ERET, before the count is
 * saved, and kept in a second word; and into a component of a record of the module (NINF
 * 512-517): LDX * r ; STA ,X 1 */
static void t_input_index_comp(void)
{
    char *as = compile_probe("NING");
    CHECK(as != NULL);
    if (as)
    {
        expect_run("NING", as,
                   "\tldx i Lp1\n\taax 1\n\tsta ,b -122\n\tstx ,b -121\n\tldx ,b -126\n"
                   "\tldd ,x 10\n\tcopy sd da\n\tldx ,b -121\n");
        free(as);
    }
    as = compile_probe("NINF");
    CHECK(as != NULL);
    if (as)
    {
        expect_run("NINF", as, "\tldd ,x 10\n\tcopy sd da\n\tldx Lp");
        expect_run("NINF", as, "\n\tsta ,x 1\n");
        free(as);
    }
}

static void t_input_refused(void)
{
    static const char *const src[] = {
        /* an element with an index that is worked out other than "i + c" (NIN6 measured a
         * constant and a data-element, NING "i + 1") */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nINTEGER ARRAY : a(0:3)\nINTEGER : i\n"
        "PROGRAM : main\nINISTACK stack\nINPUT(1,'I4',a(i * 2))\nENDROUTINE\nENDMODULE\n",
        /* a local BOOLEAN (NIND measured a BOOLEAN of the module only) */
        "MODULE m\nINTEGER ARRAY : stack(0:300)\nPROGRAM : main\nBOOLEAN : r\n"
        "INISTACK stack\nINPUT(1,'L1',r)\nENDROUTINE\nENDMODULE\n",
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

/* planc -g --target 100 of probe `probe` (tests/oracle100), or NULL */
static char *compile_probe_g(const char *probe)
{
    planc_options opt;
    char name[32];
    char *text = probe_text(probe);
    planc_source *src;
    planc_result *res;
    const ir_unit *unit;
    const char *why = NULL;
    char *as = NULL;
    CHECK(text != NULL);
    if (!text)
    {
        return NULL;
    }
    snprintf(name, sizeof name, "%s.PLNC", probe);
    src = planc_source_from_buffer(name, text, strlen(text));
    memset(&opt, 0, sizeof opt);
    opt.target_machine = 100;
    opt.data_layout = 100;
    res = planc_analyse(src, &opt);
    unit = planc_lower(res);
    CHECK(unit != NULL);
    if (unit)
    {
        as = nd100_emit_g(unit, NULL, &why, name);
    }
    CHECK(as != NULL);
    planc_free(res);
    planc_source_free(src);
    free(text);
    return as;
}

/* planc -g: the type and layout of each data-element and local, for the debugger
 * (docs/debug-types.md), from the front end's layout. BE14: a record, a RECORD PACKED (Q1 is
 * the top 8 bits of its first word), BYTES with an odd lowest index (+1: the first byte is the
 * second of its word), local BYTES (the frame word holds the address for index 0). DA3: array
 * and BYTES parameters (three words of a descriptor at B-122, -121, -120). DR3: a record
 * parameter (a word with its address) and a record in the frame. LY4: an array of packed
 * records. */
static void t_debug_types(void)
{
    static const char *const want[][2] = {
        {"BE14", "\t.stabs \"PR:{8;K1@0:word,K2@2:word,K4@4:word,K5@6:word}\",0x26,0,0,Lv2\n"},
        {"BE14", "\t.stabs \"QR:{6;Q1@0:bits(8:8),Q2@2:word,Q4@4:word}\",0x26,0,0,Lv3\n"},
        {"BE14", "\t.stabs \"T:byte(1:4)+1\",0x26,0,0,Lv5\n"},
        {"BE14", "\t.stabs \"HA:word(1:3)\",0x26,0,0,Lv8\n"},
        {"BE14", "\t.stabs \"LOC:NM:ptr byte(0:5)\",0x80,0,0,-122\n"},
        {"BE14", "\t.stabs \"LOC:SH:ptr byte(1:2)\",0x80,0,0,-121\n"},
        {"DA3", "\t.stabs \"EL:V:desc word\",0x80,0,0,-122\n"},
        {"DA3", "\t.stabs \"AT:B:desc byte\",0x80,0,0,-122\n"},
        {"DA3", "\t.stabs \"S:byte(0:9)\",0x26,0,0,Lv3\n"},
        {"DR3", "\t.stabs \"LREC:R:ref {6;CA@0:word,CB@2:word,CC@4:word}\",0x80,0,0,-121\n"},
        {"DR3", "\t.stabs \"LREC:LR:{6;CA@0:word,CB@2:word,CC@4:word}\",0x80,0,0,-119\n"},
        {"LY4", "\t.stabs \"A6:{4;A@0:word,B@2:bits(15:1),C@2:bits(12:3)}(1:3)\",0x26,0,0,Lv12\n"},
    };
    size_t i;
    for (i = 0; i < sizeof want / sizeof want[0]; i++)
    {
        char *as = compile_probe_g(want[i][0]);
        if (as)
        {
            if (strstr(as, want[i][1]) == NULL)
            {
                printf("    %s: no line %s", want[i][0], want[i][1]);
                ptest_failed_checks++;
            }
            free(as);
        }
    }
}

/* OPEN in a routine of its own (tests/oracle100 FO2, real code 470-514): an ordinary call of
 * 5OPFI - the three texts as descriptors in words 7, 12 and 15 of the new element, nothing
 * stored for the WRITE file number, JPL I (5OPFI ; JPL I (5ERET, then the copy back
 * LDX ,B -176 ; LDA ,X 6 ; STA I f. The text is decimal. */
static void t_file_open(void)
{
    char *as = compile_probe("FO2");
    if (!as)
    {
        return;
    }
    expect_run("FO2", as,
               "\tldx ,b -126\n\tstf ,x 7\n\tsaa 6\n\tswap cld sa dd\n\tldt Lp2\n\tstf ,x 10\n"
               "\tsaa 3\n\tswap cld sa dd\n\tldt Lp3\n\tstf ,x 13\n\tjpl i Lp4\n\tjpl i Lp5\n"
               "\tldx ,b -126\n\tlda ,x 6\n\tsta i Lp6\n\tjpl i Lp7\n");
    CHECK(strstr(as, "Lp4:\t.word _5OPFI\n") != NULL);
    CHECK(strstr(as, "_#OPFI") == NULL);
    free(as);
}

/* CLOSE(f) (FO2 601-607): the number by value in word 6, JPL I (5CLFI ; JPL I (5ERET; and
 * CLOSE(77) (636-644): SAA 77 ; LDX ,B -176 ; STA ,X 6. */
static void t_file_close(void)
{
    char *as = compile_probe("FO2");
    if (!as)
    {
        return;
    }
    expect_run("FO2", as,
               "\tlda i Lp17\n\tldx ,b -126\n\tsta ,x 6\n\tjpl i Lp18\n\tjpl i Lp19\n"
               "\tjpl i Lp20\nLp16:\t.word _5ENTR\nLp17:\t.word Lv1\nLp18:\t.word _5CLFI\n");
    expect_run("FO2", as, "\tsaa 77\n\tldx ,b -126\n\tsta ,x 6\n");
    free(as);
}

/* FILESIZE (tests/oracle100 FO3, real code 650-660 and 671-701): an ordinary call of 5FILO, the
 * number by value in word 6; the size comes back in A,D: COPY SD DA ; STA for an INTEGER, STD
 * for an INTEGER4. */
static void t_file_size(void)
{
    char *as = compile_probe("FO3");
    if (!as)
    {
        return;
    }
    expect_run("FO3", as,
               "\tldx ,b -126\n\tsta ,x 6\n\tjpl i Lp25\n\tjpl i Lp26\n\tcopy sd da\n"
               "\tsta i Lp27\n");
    expect_run("FO3", as, "\tjpl i Lp31\n\tjpl i Lp32\n\tstd i Lp33\n");
    CHECK(strstr(as, "Lp25:\t.word _5FILO\n") != NULL);
    free(as);
}

/* n BLOCKSIZE(f) (FO3 712-727 and 732-750): the number in word 6, then the in-value in A,
 * JPL I (5BLACK ; JPL I (5ERET. */
static void t_file_blocksize(void)
{
    char *as = compile_probe("FO3");
    if (!as)
    {
        return;
    }
    expect_run("FO3", as,
               "\tsta ,x 6\n\tlda Lp37\n\tjpl i Lp38\n\tjpl i Lp39\n\tjpl i Lp40\n"
               "Lp35:\t.word _5ENTR\nLp36:\t.word Lv3\nLp37:\t.word 512\nLp38:\t.word _5BLACK\n");
    expect_run("FO3", as, "\tsta ,x 6\n\tlda i Lp43\n\tjpl i Lp44\n");
    free(as);
}

/* OUTPUT and INPUT with a record number (tests/oracle100 FO4, real code 627-653 and 704-730):
 * the file number in word 6, the record number in word 7, the BYTES descriptor in words 8 to
 * 10 (decimal), JPL I (5UTFI or (5INFI ; JPL I (5ERET; the count in A, stored when it is used. */
static void t_file_random_io(void)
{
    char *as = compile_probe("FO4");
    if (!as)
    {
        return;
    }
    expect_run("FO4", as,
               "\tsta ,x 7\n\tsaa 15\n\tswap cld sa dd\n\tldt Lp18\n\tstf ,x 8\n"
               "\tjpl i Lp19\n\tjpl i Lp20\n\tsta i Lp21\n");
    CHECK(strstr(as, "Lp19:\t.word _5UTFI\n") != NULL);
    CHECK(strstr(as, "Lp33:\t.word _5INFI\n") != NULL);
    CHECK(strstr(as, "_#UTFI") == NULL && strstr(as, "_#INFI") == NULL);
    free(as);
}

/* OUTPUT / INPUT with a record number of an INTEGER ARRAY: PLANC-100 F gives ILLEGAL DATA TYPE
 * "OUTPUT" and "INPUT" (tests/oracle100 FO5.diag); so does ours, from the front end (the
 * message texts are checked word for word in test_diag_text.c). */
static void t_file_random_int_array_refused(void)
{
    const char *why = NULL;
    char *text = probe_text("FO5");
    char *as;
    CHECK(text != NULL);
    if (!text)
    {
        return;
    }
    as = compile100("FO5", text, &why);
    free(text);
    CHECK(as == NULL);
    CHECK(why != NULL && strstr(why, "ILLEGAL DATA TYPE") != NULL);
    free(as);
}

/* Inline assembly of PLANC-100 F, the words that add their operands (BUGS.md A1;
 * src/planc/fe/asm100.inc, a1_sum and a1_const; docs/measurements/inline-asm100-2026-10-18.md
 * section 7). The words are those of the real objects of the probes: IS05 SKP with its
 * symbols, IOX 305; IT33 SHA ZIN SHR 3 = 156575B; IW23 COPY SA DD 5 = 146156B; IN25 SAA 5-1 =
 * 170404B; IW12 LDA 5 5 = 044012B. */
static void t_asm_sum_words(void)
{
    static const struct
    {
        const char *probe;
        const char *lines;
    } rows[] = {
        {"IS05", "\t.word 0140005\n\t.word 0141005\n\t.word 0143056\n\t.word 0140000\n"
                 "\t.word 0150401\n\t.word 0150402\n\t.word 0150404\n\t.word 0150410\n"
                 "\t.word 0151077\n\t.word 0164305\n"},
        {"IT33", "\t.word 0156575\n"},
        {"IW23", "\t.word 0146156\n"},
        {"IN25", "\t.word 0170404\n"},
        {"IW12", "\t.word 044012\n"},
    };
    size_t i;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        char *as = compile_probe(rows[i].probe);
        if (as)
        {
            expect_run(rows[i].probe, as, rows[i].lines);
            free(as);
        }
    }
}

/* Inline assembly of PLANC-100 F, ",B" behind a PLANC name of the module (BUGS.md A1;
 * src/planc/be-nd100/emit100_asm.inc). The real object of tests/oracle100 IO27 ("20 =: n",
 * "$* LDA ,B n") has STA I 20 at 477B and LDA I ,B 17 (045417B) at 500B: both reach the
 * same address word at 517B. So the word is the ordinary "lda i" to the word of the list
 * with the B bit added, the displacement still the distance from P; nd100-as writes that
 * as "lda i ,b Lp-.". */
static void t_asm_b_behind_name(void)
{
    char want[64];
    const char *sta;
    int lp = -1;
    char *as = compile_probe("IO27");
    if (!as)
    {
        return;
    }
    sta = strstr(as, "\tsta i Lp");
    CHECK(sta != NULL);
    if (sta != NULL && sscanf(sta, "\tsta i Lp%d", &lp) == 1)
    {
        snprintf(want, sizeof want, "\tsta i Lp%d\n\tlda i ,b Lp%d-.\n", lp, lp);
        expect_run("IO27", as, want);
    }
    free(as);
}

/* Inline assembly of PLANC-100 F, the forms built on 2026-12-23 (BUGS.md A1;
 * src/planc/fe/asm100.inc, src/planc/be-nd100/emit100_asm.inc; the rules and probes:
 * docs/BUGS.md B42). The words are those of the real objects:
 * AXS6 "WAIT -1" 150777B, AXTB "SHA -1" 154577B, IN26 "SAA 2*3" 170405B, IE10 "AAA k" and
 * "LDA k" (k = 3) 172403B and 170403B; text: JA25 "JPL n" uses the word of the list of the
 * STA I before it, IR01 "JAP n" is written as "jaz" to the same word, IX01 "LDA l,X" adds
 * ,X to the frame word, AXTE "STA k" goes to a word of the list without I. */
static void t_asm_round_1223(void)
{
    static const struct
    {
        const char *probe;
        const char *lines;
    } rows[] = {
        {"AXS6", "\t.word 0150777\n"},
        {"AXTB", "\t.word 0154577\n"},
        {"IN26", "\t.word 0170405\n"},
        {"IE10", "\t.word 0172403\n"},
    };
    static const struct
    {
        const char *probe;
        const char *fmt; /* %d: the Lp number of the STA I of "20 =: n" */
    } shared[] = {
        {"JA25", "\tsta i Lp%d\n\tjpl i Lp%d\n"},
        {"IR01", "\tjxn Lp%d\n\tjxz Lp%d\n"},
    };
    size_t i;
    char *as;

    for (i = 0; i < sizeof rows / sizeof rows[0]; i++)
    {
        as = compile_probe(rows[i].probe);
        CHECK(as != NULL);
        if (as)
        {
            expect_run(rows[i].probe, as, rows[i].lines);
            free(as);
        }
    }
    for (i = 0; i < sizeof shared / sizeof shared[0]; i++)
    {
        int lp = -1;
        const char *sta;
        char want[96];
        as = compile_probe(shared[i].probe);
        CHECK(as != NULL);
        if (!as)
        {
            continue;
        }
        sta = strstr(as, "\tsta i Lp");
        CHECK(sta != NULL);
        if (sta != NULL && sscanf(sta, "\tsta i Lp%d", &lp) == 1)
        {
            snprintf(want, sizeof want, shared[i].fmt, lp, lp);
            expect_run(shared[i].probe, as, want);
        }
        free(as);
    }
    as = compile_probe("IX01");
    CHECK(as != NULL);
    if (as)
    {
        CHECK(strstr(as, "\tlda ,x ,b ") != NULL);
        free(as);
    }
    as = compile_probe("AXTE");
    CHECK(as != NULL);
    if (as)
    {
        expect_run("AXTE", as, "\tsta Lp");
        free(as);
    }
}

/* Start values with lists inside lists on the ND-100 (BUGS.md T5; src/planc/fe/lower.c,
 * init_nested). The words are the data words of the real PLANC-100 F objects of the probes
 * (NAME.CODE of tools/oracle/planc100-oracle.sh, words 456 on): SVA an array of arrays in the
 * order of the first index, SVB an array of records, SVD rows of BYTES behind the unused byte
 * in front (000117B 071554B ... 067400B), SVC a record with BYTES (1:12), a record of an
 * INTEGER2 and two INTEGER1 (a word each, from the next word on) and an INTEGER (measured
 * 2026-12-24; layout.inc, TY_RECORD). */
static void t_start_values_nested(void)
{
    char *as = compile_probe("SVA");
    if (as)
    {
        expect_run("SVA", as,
                   "\t.word 0x0001\n\t.word 0x0002\n\t.word 0x0003\n\t.word 0x0004\n"
                   "\t.word 0x0005\n\t.word 0x0006\n");
        free(as);
    }
    as = compile_probe("SVB");
    if (as)
    {
        expect_run("SVB", as, "\t.word 0x0001\n\t.word 0x0002\n\t.word 0x0003\n\t.word 0x0004\n");
        free(as);
    }
    as = compile_probe("SVD");
    if (as)
    {
        expect_run("SVD", as,
                   "\t.word 0x004f\n\t.word 0x736c\n\t.word 0x6f20\n\t.word 0x2042\n"
                   "\t.word 0x6572\n\t.word 0x6765\n\t.word 0x6e54\n\t.word 0x726f\n"
                   "\t.word 0x6d73\n\t.word 0x6f00\n");
        free(as);
    }
    as = compile_probe("SVC");
    if (as)
    {
        expect_run("SVC", as,
                   "\t.word 0x0050\n\t.word 0x4c41\n\t.word 0x4e43\n\t.word 0x206d\n"
                   "\t.word 0x616e\n\t.word 0x7561\n\t.word 0x6c00\n\t.word 0x07c2\n"
                   "\t.word 0x0005\n\t.word 0x0011\n\t.word 0x0136\n");
        free(as);
    }
}

/* A data-element of the module as the index inside a record of an array of records whose
 * index is worked out (tests/oracle100 DRQ1, real code 1424-1452): the inner index is
 * loaded twice, into T for a word load and into X for a BYTES store, as PLANC-100 F does
 * (docs/real-compiler-faults.md 2.29). */
static void t_velem_var_inner_index(void)
{
    const char *why = NULL;
    char *text = probe_text("DRQ1");
    char *as;
    CHECK(text != NULL);
    if (!text)
    {
        return;
    }
    as = compile100("DRQ1", text, &why);
    free(text);
    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    CHECK(strstr(as, "\tldt i Lp39\n\tldt ,b -122\n\tldx Lp31\n\tradd st dx\n\tldt i Lp39\n"
                     "\taax 3\n\tradd st dx\n\tlda ,x 0\n") != NULL);
    CHECK(strstr(as, "\tldx i Lp39\n\tldt Lp31\n\tldx ,b -122\n\tradd sx dt\n\taat 1\n"
                     "\tldx i Lp39\n\tsbyt\n") != NULL);
    free(as);
}

/* A value worked out plus or times a word of an array inside an element of an array of
 * records whose index is worked out (tests/oracle100 DRU2, real code 524-540 and 555-570):
 * the value and the product of the index each wait in a word of the stack element, A is
 * loaded back from the first and the element is the operand through X. */
static void t_velem_binop(void)
{
    char *as = compile_probe("DRU2");
    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    expect_run("DRU2", as,
               "\taaa 1\n\tsta ,b -122\n\tlda i Lp1\n\tsha 2\n\tsta ,b -121\n"
               "\tlda ,b -122\n\tldt ,b -121\n\tldx Lp3\n\tradd st dx\n\taax 2\n\tadd ,x 0\n");
    expect_run("DRU2", as,
               "\taaa -1\n\tsta ,b -122\n\tlda i Lp1\n\tsha 2\n\tsta ,b -121\n"
               "\tlda ,b -122\n\tldt ,b -121\n\tldx Lp3\n\tradd st dx\n\taax 2\n\tmpy ,x 0\n");
    free(as);
}

/* TWO MODULES IN ONE SOURCE FILE (BUGS.md B44; tests/oracle100 T1401). PLANC-100 F writes ONE
 * BRF file with a BEG .. END unit per module, the modules in the order of the source. The text
 * is one assembly text per module, joined with ND100_OBJECT_SEPARATOR (emit100.h): every
 * module is its own nd100-as object, so the local labels (Lv0 ...) of one cannot clash with
 * the other's, and a name one module imports from the other is an external of its object
 * (REF COUNT in F's unit 2), not a word of the same object. */
static void t_two_modules(void)
{
    char *as = compile_probe("T1401");
    const char *sep;
    CHECK(as != NULL);
    if (!as)
    {
        return;
    }
    sep = strstr(as, ND100_OBJECT_SEPARATOR);
    CHECK(sep != NULL);
    if (sep != NULL)
    {
        const char *second = sep + strlen(ND100_OBJECT_SEPARATOR);
        CHECK(strncmp(as, "# module COUNTER:", 17) == 0);
        CHECK(strncmp(second, "# module USER:", 14) == 0);
        CHECK(strstr(second, ND100_OBJECT_SEPARATOR) == NULL); /* two modules, two texts */
        CHECK(strstr(second, "_COUNT:") == NULL);              /* imported: no definition */
        CHECK(strstr(second, ".word _COUNT") != NULL);         /* ... but a reference */
        CHECK(strstr(as, "_MAIN:") > sep);                     /* the main program in unit 2 */
    }
    free(as);
}

/* OUTPUT of a BYTES (1:4) component of a record of the module, the component at word 1
 * (tests/oracle100 RLY5, real code 534-541): SAA 4 ; COPY SA DD ; SAA 1 ; LDT * r1 ; AAT 1 ;
 * STF ,X 12 ; JPL I (5UTBY. */
static void t_output_record_bytes_low1(void)
{
    char *as = compile_probe("RLY5");
    if (!as)
    {
        return;
    }
    expect_run("RLY5", as, "\tsaa 4\n\tcopy sa dd\n\tsaa 1\n");
    CHECK(strstr(as, "\taat 1\n\tstf ,x 10\n") != NULL);
    free(as);
}

/* REAL literals at the ends of the range compile to F's words (RK04: 9.9E76, whose exponent
 * field wrapped, and 1.0E-76, zero; RK07: 4.0E76 with bit 15 set). */
static void t_real_literal_ends(void)
{
    char *as = compile_probe("RK04");
    free(as);
    as = compile_probe("RK07");
    free(as);
}

const ptest_case be_nd100_cases[] = {{"be_nd100.line_entries", t_line_entries},
                                     {"be_nd100.output_record_bytes_low1", t_output_record_bytes_low1},
                                     {"be_nd100.real_literal_ends", t_real_literal_ends},
                                     {"be_nd100.two_modules", t_two_modules},
                                     {"be_nd100.debug_types", t_debug_types},
                                     {"be_nd100.input_int_value", t_input_int_value},
                                     {"be_nd100.input_text_value", t_input_text_value},
                                     {"be_nd100.input_frame", t_input_frame},
                                     {"be_nd100.input_elem", t_input_elem},
                                     {"be_nd100.input_int4", t_input_int4},
                                     {"be_nd100.input_real8", t_input_real8},
                                     {"be_nd100.input_real", t_input_real},
                                     {"be_nd100.input_index_comp", t_input_index_comp},
                                     {"be_nd100.input_refused", t_input_refused},
                                     {"be_nd100.file_open", t_file_open},
                                     {"be_nd100.file_close", t_file_close},
                                     {"be_nd100.file_size", t_file_size},
                                     {"be_nd100.file_blocksize", t_file_blocksize},
                                     {"be_nd100.file_random_io", t_file_random_io},
                                     {"be_nd100.velem_var_inner_index", t_velem_var_inner_index},
                                     {"be_nd100.velem_binop", t_velem_binop},
                                     {"be_nd100.file_random_int_array_refused",
                                      t_file_random_int_array_refused},
                                     {"be_nd100.start_values_nested", t_start_values_nested},
                                     {"be_nd100.asm_sum_words", t_asm_sum_words},
                                     {"be_nd100.asm_b_behind_name", t_asm_b_behind_name},
                                     {"be_nd100.asm_round_1223", t_asm_round_1223},
                                     {NULL, NULL}};
