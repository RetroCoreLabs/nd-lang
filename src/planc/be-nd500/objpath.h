/*
 * objpath.h - the names of the assembly texts planc writes for the ND-500, one per module.
 *
 * Rule: "planc ... -o OUT.s" writes the text of the first module to OUT.s and the text of
 *   module k (k from 2) to OUT.k.s; an output name that does not end in ".s" gets ".k"
 *   behind it. Every caller that assembles planc's text (the driver, planc-run, the tests)
 *   takes the names from here, so that the rule is written once.
 * Why: one nd500-as object per module (emit.h, ND500_OBJECT_SEPARATOR).
 *
 * Header only (static inline): the tests and tools that use it do not link the back end.
 */
#ifndef PLANC_BE_ND500_OBJPATH_H
#define PLANC_BE_ND500_OBJPATH_H

#include <stdio.h>
#include <string.h>

/**
 * @brief The name of the text of module k of a file.
 *
 * @param out  the output name given to planc with -o (the name of module 1).
 * @param k    the number of the module, from 1.
 * @param buf  where the name is written.
 * @param cap  the size of buf in bytes.
 * @return 0, or -1 when the name does not fit in buf (buf then holds an empty string).
 */
static inline int nd500_object_text_path(const char *out, unsigned k, char *buf, size_t cap)
{
    size_t n = strlen(out);
    int w;

    if (cap == 0)
    {
        return -1;
    }
    if (k <= 1)
    {
        w = snprintf(buf, cap, "%s", out);
    }
    else if (n >= 2 && strcmp(out + n - 2, ".s") == 0)
    {
        w = snprintf(buf, cap, "%.*s.%u.s", (int)(n - 2), out, k);
    }
    else
    {
        w = snprintf(buf, cap, "%s.%u", out, k);
    }
    if (w < 0 || (size_t)w >= cap)
    {
        buf[0] = 0;
        return -1;
    }
    return 0;
}

/**
 * @brief How many module texts planc wrote for an output name: module 1 and then every
 *        module k whose file is there, up to the first that is not.
 *
 * planc removes the texts of further modules an earlier run left behind, so the count is
 * the count of the last run.
 *
 * @param out  the output name given to planc with -o.
 * @return the number of texts, 0 when not even OUT is there or a name does not fit.
 */
static inline unsigned nd500_object_text_count(const char *out)
{
    unsigned k;
    char path[4096];

    for (k = 1; k < 100000u; k++)
    {
        FILE *f;
        if (nd500_object_text_path(out, k, path, sizeof path) != 0)
        {
            return 0;
        }
        f = fopen(path, "rb");
        if (f == NULL)
        {
            break;
        }
        fclose(f);
    }
    return k - 1;
}

#endif /* PLANC_BE_ND500_OBJPATH_H */
