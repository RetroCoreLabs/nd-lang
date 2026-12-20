/*
 * nd500objs.h - assemble every module text planc wrote for one ND-500 source.
 *
 * planc writes one assembly text per module (src/planc/be-nd500/objpath.h: OUT.s, OUT.2.s,
 * OUT.3.s ...). Each is assembled with "nd500-as -L" into its own object (OUT.o, OUT.2.o
 * ...), and the objects go to the loader in that order: the order of the modules, as the
 * real compiler's one object holds them, so that the first definition of a name and the
 * first main start address count, as in ND Linker B01 (BUGS.md B35).
 *
 * -L: without it nd500-as leaves every symbol whose name starts with a capital L out of the
 * symbol table (BUGS.md C6; tests/bytes/bytes_nd500.c, "nd500-as IS CALLED WITH -L").
 *
 * Header only (static inline), next to runcmd.h, which a file that includes this must
 * include first (with _POSIX_C_SOURCE as runcmd.h says).
 */
#ifndef ND500OBJS_H
#define ND500OBJS_H

#include <stdio.h>
#include <string.h>

#include "../../src/planc/be-nd500/objpath.h"

/* The most modules one source may have here, and the room for the name of one object. */
#define ND500_MAX_OBJECTS 64
#define ND500_OBJECT_PATH 1400

/**
 * @brief Marks a message that snprintf had to cut: its last three characters become "...",
 *        so a cut name is never read as a whole one.
 *
 * @param buf  the message.
 * @param cap  the size of buf.
 * @param w    what snprintf returned for it.
 */
static inline void nd500_cut_mark(char *buf, size_t cap, int w)
{
    if (w >= 0 && (size_t)w >= cap && cap >= 4)
    {
        memcpy(buf + cap - 4, "...", 4);
    }
}

/**
 * @brief Assembles the module texts of one planc output, one object each.
 *
 * @param assembler  the nd500-as program.
 * @param s_path     the output name given to planc with -o; it must end in ".s".
 * @param log        where nd500-as writes its messages (overwritten for each text; after a
 *                   failure it holds the messages about the text that failed).
 * @param objs       gets the names of the objects, in the order of the modules.
 * @param count      gets the number of objects.
 * @param failed     gets the name of the text that failed (or the reason), when the return
 *                   value is not 0; may be NULL.
 * @param fcap       the size of failed.
 * @return 0; the status of nd500-as when it failed on a text; -1 when there is no text, more
 *         than ND500_MAX_OBJECTS, or a name does not fit.
 */
static inline int nd500_assemble_all(const char *assembler, const char *s_path, const char *log,
                                     char objs[ND500_MAX_OBJECTS][ND500_OBJECT_PATH],
                                     unsigned *count, char *failed, size_t fcap)
{
    unsigned n = nd500_object_text_count(s_path);
    unsigned k;
    size_t slen = strlen(s_path);

    *count = 0;
    if (n == 0 || n > ND500_MAX_OBJECTS || slen < 2 || strcmp(s_path + slen - 2, ".s") != 0)
    {
        if (failed != NULL && fcap > 0)
        {
            int w = snprintf(failed, fcap,
                             "%s: %u module texts (1 to %d are taken, the name must end in .s)",
                             s_path, n, ND500_MAX_OBJECTS);
            nd500_cut_mark(failed, fcap, w);
        }
        return -1;
    }
    for (k = 1; k <= n; k++)
    {
        char text[ND500_OBJECT_PATH];
        const char *argv[6];
        int rc;
        size_t len;

        if (nd500_object_text_path(s_path, k, text, sizeof text) != 0 ||
            nd500_object_text_path(s_path, k, objs[k - 1], ND500_OBJECT_PATH) != 0)
        {
            if (failed != NULL && fcap > 0)
            {
                int w = snprintf(failed, fcap, "%s: the name of module text %u does not fit",
                                 s_path, k);
                nd500_cut_mark(failed, fcap, w);
            }
            return -1;
        }
        len = strlen(objs[k - 1]);
        objs[k - 1][len - 1] = 'o'; /* NAME.s -> NAME.o, NAME.k.s -> NAME.k.o */
        remove(objs[k - 1]);
        argv[0] = assembler;
        argv[1] = "-L";
        argv[2] = "-o";
        argv[3] = objs[k - 1];
        argv[4] = text;
        argv[5] = NULL;
        rc = runcmd_to_log(argv, log, NULL);
        if (rc != 0)
        {
            if (failed != NULL && fcap > 0)
            {
                int w = snprintf(failed, fcap, "%s", text);
                nd500_cut_mark(failed, fcap, w);
            }
            return rc;
        }
    }
    *count = n;
    return 0;
}

#endif /* ND500OBJS_H */
