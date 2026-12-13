/*
 * nd500log.h - what a PLANC program printed, cut out of the log of one nd500x run.
 *
 * nd500x --monitor is given the name of the domain and then EXIT on its standard input; its
 * standard output holds the shell's lines around what the program printed. Used by the gate
 * src/ndtools/ndlink/tests/e2e_nd500.c and by planc-run --on 500 (src/planc/run/planc_run.c), so that both
 * cut the text the same way, the way the oracle harness does.
 *
 * Every program finds this file through the include directory tests/common.
 */
#ifndef ND500LOG_H
#define ND500LOG_H

#include <stdio.h>
#include <string.h>

/*
 * Cut what the program printed out of the emulator's log, the way the oracle harness
 * does (tools/oracle/planc500-oracle.sh, steps "run_shell" and 4):
 *
 *   - escape sequences ESC [ digits-and-semicolons letter are taken out, and every CR;
 *   - the program's text is the lines after the one that starts "-- NAME placed" and
 *     before the one that starts "-- program exited".
 *
 * Works in place. Returns the text, or NULL if the program did not come to its end
 * (no "-- program exited" line).
 */
static inline char *nd500_program_output(char *log, const char *domain_name)
{
    static const char exited[] = "-- program exited";
    char placed[40];
    char *r = log;
    char *w = log;
    char *line;
    char *out_start = NULL;
    char *out_end = NULL;

    snprintf(placed, sizeof placed, "-- %s placed", domain_name);

    while (*r != '\0')
    {
        if (r[0] == 0x1B && r[1] == '[')
        {
            char *p = r + 2;
            while ((*p >= '0' && *p <= '9') || *p == ';')
            {
                p++;
            }
            if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))
            {
                r = p + 1;
                continue;
            }
        }
        if (*r == '\r')
        {
            r++;
            continue;
        }
        *w++ = *r++;
    }
    *w = '\0';

    for (line = log; *line != '\0';)
    {
        char *next = strchr(line, '\n');
        next = next ? next + 1 : line + strlen(line);
        if (out_start == NULL)
        {
            if (strncmp(line, placed, strlen(placed)) == 0)
            {
                out_start = next;
            }
        }
        else if (strncmp(line, exited, sizeof exited - 1) == 0)
        {
            out_end = line;
            break;
        }
        line = next;
    }
    if (out_start == NULL || out_end == NULL)
    {
        return NULL;
    }
    *out_end = '\0';
    /* The emulator says why it stopped with "[STOP] ...": on a line of its own, or behind
     * the last bytes the program printed when it trapped (CS09). That is not program
     * output and is cut, as the oracle harness cuts it; the emulator's messages on
     * standard error go to LOG.err and never reach here. */
    {
        char prev = '\n'; /* the last byte kept: a line starts after '\n' */
        for (r = w = out_start; *r != '\0';)
        {
            if (strncmp(r, "[STOP] ", 7) == 0)
            {
                int alone = prev == '\n';
                while (*r != '\0' && *r != '\n')
                {
                    r++;
                }
                if (alone && *r == '\n')
                {
                    r++;
                }
                continue;
            }
            prev = *r;
            *w++ = *r++;
        }
        *w = '\0';
    }
    return out_start;
}

#endif /* ND500LOG_H */
