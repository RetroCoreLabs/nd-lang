/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* main.c - npl-rev: MAC text as the NPL compiler writes it, back to NPL source (docs/npl/reverse-npl.md).
 *
 *   npl-rev IN.mac [OUT.npl]   the NPL text on OUT.npl or standard output; exit 0
 *                              refused: the reason on standard error, exit 1; a file or memory fault: exit 2
 * The counts (lines given NPL, lines written as * lines) go to standard error. */
#include "nplrev.h"

#include <stdio.h>
#include <stdlib.h>

static char *read_all(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *b = NULL;
    size_t cap = 0, n = 0;
    if (!f)
    {
        return NULL;
    }
    for (;;)
    {
        size_t got;
        if (n + 4096 + 1 > cap)
        {
            char *nb;
            cap = cap ? cap * 2 : 8192;
            nb = (char *)realloc(b, cap);
            if (!nb)
            {
                free(b);
                fclose(f);
                return NULL;
            }
            b = nb;
        }
        got = fread(b + n, 1, 4096, f);
        n += got;
        if (got < 4096)
        {
            break;
        }
    }
    fclose(f);
    b[n] = 0;
    *len = n;
    return b;
}

int main(int argc, char **argv)
{
    size_t len = 0;
    char *mac;
    npl_rev_result r;
    int rc;
    FILE *out = stdout;
    if (argc < 2 || argc > 3)
    {
        fprintf(stderr, "usage: npl-rev IN.mac [OUT.npl]\n");
        return 2;
    }
    mac = read_all(argv[1], &len);
    if (!mac)
    {
        fprintf(stderr, "npl-rev: cannot read %s\n", argv[1]);
        return 2;
    }
    rc = npl_reverse(mac, len, &r);
    free(mac);
    if (rc < 0)
    {
        fprintf(stderr, "npl-rev: out of memory\n");
        return 2;
    }
    if (rc > 0)
    {
        fprintf(stderr, "npl-rev: refused, %s\n", r.reason);
        npl_rev_free(&r);
        return 1;
    }
    if (argc == 3)
    {
        out = fopen(argv[2], "wb");
        if (!out)
        {
            fprintf(stderr, "npl-rev: cannot write %s\n", argv[2]);
            npl_rev_free(&r);
            return 2;
        }
    }
    fwrite(r.npl, 1, r.npl_len, out);
    if (out != stdout)
    {
        fclose(out);
    }
    fprintf(stderr,
            "npl-rev: %d lines as NPL, %d as * lines; the round trip gives the same MAC text\n",
            r.lines_npl, r.lines_star);
    npl_rev_free(&r);
    return 0;
}
