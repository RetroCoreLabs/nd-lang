/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 RetroCore Labs */
/* test_brf.c - the BRF output of mac (-B) against the objects the real MAC wrote.
 *
 *   mac_brf_tests PROBE-DIR [MIN-PAIRS]
 *
 * PROBE-DIR (tests/npl/probes) holds NAME.mac, the MAC text the NPL compiler wrote, and NAME.brf, the BRF the real MAC made of it on
 * the oracle lane (tools/npl/object-check.sh). The names are those of MANIFEST. Every pair is assembled here and the two objects
 * must be equal byte for byte; the count must be the 622 pairs there are, or MIN-PAIRS when it is given (tests/mac/origin: MAC
 * texts of their own with location lines, and the BRF the real MAC made of each). A MANIFEST line "NAME N" also checks that mac
 * counted N diagnostics, as the real MAC did (tests/mac/range).
 */
#include "mac.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIN_PAIRS 622

static unsigned char *read_file(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *p = NULL;
    size_t cap = 0, len = 0, got;
    if (f == NULL)
    {
        return NULL;
    }
    for (;;)
    {
        if (len + 4096 > cap)
        {
            unsigned char *grown;
            cap = cap ? cap * 2 : 8192;
            grown = (unsigned char *)realloc(p, cap);
            if (grown == NULL)
            {
                free(p);
                fclose(f);
                return NULL;
            }
            p = grown;
        }
        got = fread(p + len, 1, cap - len, f);
        if (got == 0)
        {
            break;
        }
        len += got;
    }
    fclose(f);
    *n = len;
    return p;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    int min_pairs = argc > 2 ? atoi(argv[2]) : MIN_PAIRS;
    char path[1024], line[256], tmp[300];
    const char *base = strrchr(dir, '/');
    FILE *mf;
    int pairs = 0, bad = 0;
    mac_state *st = (mac_state *)malloc(sizeof *st);

    /* one object file per probe folder: the three mac_brf tests share a working folder and may run at once */
    snprintf(tmp, sizeof tmp, "mac_brf_%s.tmp", base != NULL ? base + 1 : dir);

    snprintf(path, sizeof path, "%s/MANIFEST", dir);
    mf = fopen(path, "r");
    if (mf == NULL || st == NULL)
    {
        printf("FAIL: cannot read %s\n", path);
        return 1;
    }
    while (fgets(line, sizeof line, mf) != NULL)
    {
        size_t n = strcspn(line, "\r\n");
        char mac_path[1100], brf_path[1100];
        unsigned char *want, *got;
        size_t nw = 0, ng = 0;
        long want_diag = -1;
        char *sp;
        line[n] = '\0';
        if (n == 0 || line[0] == '#')
        {
            continue;
        }
        /* an optional second column: the number of diagnostics the real MAC printed (tests/mac/range) */
        sp = strchr(line, ' ');
        if (sp != NULL)
        {
            *sp = '\0';
            want_diag = strtol(sp + 1, NULL, 10);
        }
        snprintf(brf_path, sizeof brf_path, "%s/%s.brf", dir, line);
        want = read_file(brf_path, &nw);
        if (want == NULL)
        {
            continue; /* a probe with no object: most of them */
        }
        snprintf(mac_path, sizeof mac_path, "%s/%s.mac", dir, line);
        mac_init(st);
        if (!mac_open_brf(st, tmp) || !mac_assemble_file(st, mac_path))
        {
            printf("FAIL: %s: cannot assemble\n", line);
            bad++;
            free(want);
            continue;
        }
        mac_close_streams(st);
        if (want_diag >= 0 && (long)st->errors != want_diag)
        {
            printf("FAIL: %s: %ld diagnostics, the real MAC printed %ld\n", line, (long)st->errors,
                   want_diag);
            bad++;
        }
        mac_free(st);
        got = read_file(tmp, &ng);
        pairs++;
        if (got == NULL || ng != nw || memcmp(got, want, nw) != 0)
        {
            printf("FAIL: %s: the BRF differs (%lu bytes, the real MAC wrote %lu)\n", line,
                   (unsigned long)ng, (unsigned long)nw);
            bad++;
        }
        free(got);
        free(want);
    }
    fclose(mf);
    remove(tmp);
    free(st);
    if (pairs < min_pairs)
    {
        printf("FAIL: only %d pairs of MAC text and BRF, expected %d\n", pairs, min_pairs);
        bad++;
    }
    printf("%d pairs, %d failed\n", pairs, bad);
    return bad ? 1 : 0;
}
