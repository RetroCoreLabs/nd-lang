/*
 * aout2brf - turns an object file written by the assembler nd100-as into a BRF file that
 * the BRF-LINKER of SINTRAN III loads.
 *
 *     aout2brf OBJECT.o -o NAME.BRF [-S NAME.srcmap [-b BASE]]
 *
 * -S also writes the source map of the object (the planc -g line entries) in the form the
 * debugger of nd100x reads: "FILE:LINE -> ADDRESS" and "FUNC:NAME -> ADDRESS"
 * (aout2brf_srcmap). The addresses are the offsets in the unit plus BASE (octal, default 0),
 * the address the linker loads the unit at.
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
    const char *map_out = NULL;
    unsigned long base = 0;
    char *endp;
    char *map;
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
        else if (strcmp(argv[a], "-S") == 0 && a + 1 < argc)
        {
            map_out = argv[++a];
        }
        else if (strcmp(argv[a], "-b") == 0 && a + 1 < argc)
        {
            base = strtoul(argv[++a], &endp, 8);
            if (*endp != '\0' || base > 0177777ul)
            {
                in = out = NULL, a = argc;
            }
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
        fputs("usage: aout2brf OBJECT.o -o NAME.BRF [-S NAME.srcmap [-b BASE]]\n", stderr);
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
    map = NULL;
    if (brf != NULL && map_out != NULL)
    {
        map = aout2brf_srcmap(obj, len, (unsigned)base, why, sizeof why);
        if (map == NULL)
        {
            free(brf);
            brf = NULL;
        }
    }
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
    if (map != NULL)
    {
        f = fopen(map_out, "w");
        if (f == NULL || fputs(map, f) < 0 || fclose(f) != 0)
        {
            fprintf(stderr, "aout2brf: cannot write %s\n", map_out);
            if (f != NULL)
            {
                remove(map_out);
            }
            remove(out);
            free(map);
            return 1;
        }
        free(map);
    }
    return 0;
}
