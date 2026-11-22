/*
 * loadlog.c - the load address of a unit off the BRF-LINKER's console text. See loadlog.h.
 */
#include "loadlog.h"

#include <stdlib.h>
#include <string.h>

int brf_load_base(const char *log, const char *name, unsigned *base)
{
    static const char load[] = "Brl: LOAD ";
    static const char free_p[] = "FREE: P ";
    const char *line = log;
    unsigned last = 0;
    size_t nlen = strlen(name);

    while (*line != '\0')
    {
        const char *end = strchr(line, '\n');
        size_t len = end != NULL ? (size_t)(end - line) : strlen(line);
        while (len > 0 && line[len - 1] == '\r')
        {
            len--;
        }
        if (len >= sizeof free_p - 1 && strncmp(line, free_p, sizeof free_p - 1) == 0)
        {
            char *after;
            unsigned long lo = strtoul(line + sizeof free_p - 1, &after, 8);
            if (after == line + sizeof free_p - 1 || *after != '-' || lo > 0177777ul)
            {
                return -1;
            }
            last = (unsigned)lo;
        }
        else if (len == sizeof load - 1 + nlen && strncmp(line, load, sizeof load - 1) == 0 &&
                 strncmp(line + sizeof load - 1, name, nlen) == 0)
        {
            *base = last;
            return 0;
        }
        if (end == NULL)
        {
            break;
        }
        line = end + 1;
    }
    return -1;
}
