/*
 * test_be_c.c - the host back end (src/planc/be-c): the #line lines of planc -g --emit c.
 *
 * The rule tested (src/planc/be-c/emit_c.h, c_emit_lines): a `#line N "SOURCE"` in front of every
 * C line of the code of source line N; after each routine body, and after the INISTACK line,
 * a `#line K "C FILE"` with K the number of the line after it; without the file names the
 * text is the -g text with the #line lines taken out, byte for byte.
 */
#include "ptest.h"
#include "planc.h"
#include "planc_lower.h"
#include "emit_c.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The program of t_line_entries in test_be_nd500.c, line for line. */
static const char lines_g[] = "MODULE lines\n"                         /* 1 */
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

/* Takes out of a -g C text what only the debugger views add: each block from a line
 * "/" "* -g: " to the line "};" (with the empty line in front of it), and each line that
 * declares or sets DATA or LOCALS. */
static void strip_views(char *t)
{
    char *p = t;
    while (*p)
    {
        char *eol = strchr(p, '\n');
        char *next = eol ? eol + 1 : p + strlen(p);
        if (strncmp(p, "/* -g: ", 7) == 0)
        {
            char *end = strstr(p, "\n};\n");
            char *from = (p > t + 1 && p[-1] == '\n' && p[-2] == '\n') ? p - 1 : p;
            if (end == NULL)
            {
                return;
            }
            memmove(from, end + 4, strlen(end + 4) + 1);
            p = from;
            continue;
        }
        if (strncmp(p, "    LOCALS = ", 13) == 0 || strncmp(p, "    DATA = ", 11) == 0 ||
            strncmp(p, "    struct planc_dbg_", 21) == 0 || strncmp(p, "    (void)LOCALS;", 17) == 0 ||
            strncmp(p, "    (void)DATA;", 15) == 0)
        {
            memmove(p, next, strlen(next) + 1);
            continue;
        }
        p = next;
    }
}

static void t_line_marks(void)
{
    planc_source *src = planc_source_from_buffer("LINES.PLNC", lines_g, strlen(lines_g));
    planc_result *res = planc_analyse(src, NULL);
    const ir_unit *unit = planc_lower(res);
    const char source_mark[] = "#line ";
    const char source_name[] = " \"dir\\\\LINES.PLNC\"\n"; /* the backslash doubled */
    const char c_name[] = " \"OUT.c\"\n";
    char *with = NULL;
    char *plain = NULL;
    char *named = NULL;
    char got[256];
    size_t used = 0;
    long last = -1;
    int asm_line = 1;  /* the number of the line p is on */
    int back_ok = 1;   /* every #line to the C file names the line after it */
    int backs = 0;
    const char *p;

    CHECK(unit != NULL);
    if (unit)
    {
        with = c_emit_lines(unit, NULL, NULL, NULL, "dir\\LINES.PLNC", "OUT.c");
        plain = c_emit_facts(unit, NULL, NULL, NULL);
        named = c_emit_lines(unit, NULL, NULL, NULL, NULL, "OUT.c");
    }
    CHECK(with != NULL && plain != NULL && named != NULL);
    if (with && plain && named)
    {
        char *w;
        got[0] = '\0';
        for (p = with; *p; asm_line++)
        {
            const char *eol = strchr(p, '\n');
            size_t n = eol ? (size_t)(eol - p) : strlen(p);
            if (strncmp(p, source_mark, sizeof source_mark - 1) == 0)
            {
                char *end = NULL;
                long num = strtol(p + sizeof source_mark - 1, &end, 10);
                if (strncmp(end, source_name, sizeof source_name - 1) == 0)
                {
                    if (num != last && used + 4 < sizeof got)
                    {
                        used += (size_t)snprintf(got + used, sizeof got - used, "%ld ", num);
                    }
                    last = num;
                }
                else
                {
                    CHECK(strncmp(end, c_name, sizeof c_name - 1) == 0);
                    back_ok = back_ok && num == asm_line + 1;
                    backs++;
                }
            }
            p += eol ? n + 1 : n;
        }
        /* the lines of the statements as lowering gave them: the line entries of the ND-500
         * text of this program (t_line_entries in test_be_nd500.c: 06 012 013 014 015 016
         * 017 023 024 025 026 025 027 030, in octal) but 23. The ENDFOR line has only the
         * three labels after the loop (L5: L2: L3: in the ND-500 text); no goto of the C text
         * names them, so put_body drops them and line 23 has no C line to carry a #line. */
        CHECK_STR(got, "6 10 11 12 13 14 15 19 20 21 22 21 24 ");
        CHECK(back_ok);
        CHECK_INT(backs, 4); /* three bodies, and the INISTACK line */
        CHECK(strstr(with, "#line 19 \"dir\\\\LINES.PLNC\"\n    B = planc_init(") != NULL);
        /* no file name: the text without -g */
        CHECK_STR(named, plain);
        CHECK(strstr(plain, "#line") == NULL);
        /* take the #line lines out of the -g text: what is left is the text without -g */
        for (w = strstr(with, source_mark); w; w = strstr(w, source_mark))
        {
            char *eol = strchr(w, '\n');
            memmove(w, eol + 1, strlen(eol + 1) + 1);
        }
        /* and the views of the debugger (emit_c.c, "-g: the names a C debugger shows"):
         * the struct types, the pointers DATA and LOCALS and the lines that set them */
        CHECK(strstr(with, "struct planc_dbg_d0 *DATA = 0;") != NULL);
        CHECK(strstr(with, "    planc_dbg_i32 TOTAL;\n") != NULL);
        CHECK(strstr(with, "struct PLANC_DBG_VIEW planc_dbg_d0\n") != NULL);
        strip_views(with);
        CHECK_STR(with, plain);
    }
    free(with);
    free(plain);
    free(named);
    planc_free(res);
    planc_source_free(src);
}

/* Every code line of the code of a source line has its own #line in front: the C compiler
 * numbers the lines after a #line on from its number (C99 6.10.4), so the line in front of a
 * code line is a #line, or the code line is outside every body. Checked on the text: between
 * the first source #line of a body and the #line back to the C file, no two lines that are
 * not #line lines follow each other. */
static void t_line_every_line(void)
{
    planc_source *src = planc_source_from_buffer("LINES.PLNC", lines_g, strlen(lines_g));
    planc_result *res = planc_analyse(src, NULL);
    const ir_unit *unit = planc_lower(res);
    char *with = NULL;
    int inside = 0;   /* between a source #line and the #line back to the C file */
    int prev_code = 0; /* the line before was a code line */
    int pairs = 0;     /* two code lines after each other inside a body */
    int code = 0;      /* code lines inside bodies */
    const char *p;

    CHECK(unit != NULL);
    if (unit)
    {
        with = c_emit_lines(unit, NULL, NULL, NULL, "LINES.PLNC", "OUT.c");
    }
    CHECK(with != NULL);
    for (p = with; p && *p;)
    {
        const char *eol = strchr(p, '\n');
        size_t n = eol ? (size_t)(eol - p) + 1 : strlen(p);
        if (strncmp(p, "#line ", 6) == 0)
        {
            inside = strstr(p, "\"LINES.PLNC\"") != NULL && strstr(p, "\"LINES.PLNC\"") < p + n;
            prev_code = 0;
        }
        else if (inside)
        {
            pairs += prev_code;
            code++;
            prev_code = 1;
        }
        p += n;
    }
    CHECK_INT(pairs, 0);
    CHECK(code > 20);
    free(with);
    planc_free(res);
    planc_source_free(src);
}

const ptest_case be_c_cases[] = {
    {"be_c_line_marks", t_line_marks},
    {"be_c_line_every_line", t_line_every_line},
    {NULL, NULL},
};
