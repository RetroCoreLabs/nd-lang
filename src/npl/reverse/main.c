/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* main.c - npl-rev: MAC text as the NPL compiler writes it, back to NPL source (docs/npl/reverse-npl.md).
 *
 *   npl-rev [--words] [--outside N] [--names N1,N2] IN.mac [OUT.npl]
 *                              --words: MAC text written from ND-100 words (tools/npl/disk-reverse.py, nplrev.h);
 *                              --outside: lines outside the SUBR after the first empty line; --names: the SUBR names
 *   npl-rev IN.mac [OUT.npl]   the NPL text on OUT.npl or standard output; exit 0
 *                              refused: the reason on standard error, exit 1; a file or memory fault: exit 2
 * The counts (lines given NPL, lines written as * lines) go to standard error. */
#include "nplrev.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    npl_rev_ctx ctx;
    int rc, a = 1;
    FILE *out = stdout;
    memset(&ctx, 0, sizeof ctx);
    /* --words [--outside N] [--names N1,N2]: MAC text written from words (nplrev.h, ctx.words) */
    while (a < argc && argv[a][0] == '-' && argv[a][1] == '-')
    {
        if (!strcmp(argv[a], "--words"))
        {
            ctx.words = 1;
            a++;
        }
        else if (!strcmp(argv[a], "--outside") && a + 1 < argc)
        {
            ctx.outside_lines = (size_t)strtoul(argv[a + 1], NULL, 10);
            a += 2;
        }
        else if (!strcmp(argv[a], "--names") && a + 1 < argc)
        {
            ctx.subr_names = argv[a + 1];
            a += 2;
        }
        else
        {
            break;
        }
    }
    if (argc - a < 1 || argc - a > 2)
    {
        fprintf(stderr, "usage: npl-rev [--words] [--outside N] [--names N1,N2] IN.mac [OUT.npl]\n");
        return 2;
    }
    mac = read_all(argv[a], &len);
    if (!mac)
    {
        fprintf(stderr, "npl-rev: cannot read %s\n", argv[a]);
        return 2;
    }
    rc = npl_reverse_ctx(mac, len, &ctx, &r);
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
    if (argc - a == 2)
    {
        out = fopen(argv[a + 1], "wb");
        if (!out)
        {
            fprintf(stderr, "npl-rev: cannot write %s\n", argv[a + 1]);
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
