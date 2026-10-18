/*
 * aout2brf - turns an object file written by the assembler nd100-as into a BRF file that
 * the BRF-LINKER of SINTRAN III loads.
 *
 *     aout2brf OBJECT.o -o NAME.BRF
 *
 * The rules are in aout2brf.h, the reasons in docs/be-nd100/design.md.
 * Exit status: 0 the BRF file was written; 1 it was not, and stderr says why. No output
 * file is left behind in that case.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout2brf.h"

int main(int argc, char **argv)
{
    const char *in = NULL;
    const char *out = NULL;
    uint8_t *obj;
    uint8_t *brf;
    size_t len;
    size_t brf_len = 0;
    char why[400];
    FILE *f;
    int a;

    for (a = 1; a < argc; a++)
    {
        if (strcmp(argv[a], "-o") == 0 && a + 1 < argc)
        {
            out = argv[++a];
        }
        else if (argv[a][0] != '-' && in == NULL)
        {
            in = argv[a];
        }
        else
        {
            in = out = NULL, a = argc;
        }
    }
    if (in == NULL || out == NULL)
    {
        fputs("usage: aout2brf OBJECT.o -o NAME.BRF\n", stderr);
        return 1;
    }
    f = fopen(in, "rb");
    obj = (uint8_t *)malloc(1u << 18); /* 64K words of text and as many relocation words */
    if (f == NULL || obj == NULL)
    {
        fprintf(stderr, "aout2brf: cannot read %s\n", in);
        return 1;
    }
    len = fread(obj, 1, 1u << 18, f);
    fclose(f);
    brf = aout2brf(obj, len, &brf_len, why, sizeof why);
    free(obj);
    if (brf == NULL)
    {
        fprintf(stderr, "aout2brf: %s: %s\n", in, why);
        return 1;
    }
    f = fopen(out, "wb");
    if (f == NULL || fwrite(brf, 1, brf_len, f) != brf_len || fclose(f) != 0)
    {
        fprintf(stderr, "aout2brf: cannot write %s\n", out);
        if (f != NULL)
        {
            remove(out);
        }
        free(brf);
        return 1;
    }
    free(brf);
    return 0;
}
