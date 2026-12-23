/*
 * aout2brf - turns an object file written by the assembler nd100-as into a BRF file that
 * the BRF-LINKER of SINTRAN III loads.
 *
 *     aout2brf OBJECT.o -o NAME.BRF [-S NAME.srcmap [-b BASE]]
 *     aout2brf OBJECT.o OBJECT2.o ... -o NAME.BRF
 *
 * With several objects the BRF file holds one unit per object, in the order given, and one
 * EOF at the end (aout2brf_units in aout2brf.h): the file PLANC-100 F writes for a source of
 * several modules, one object per module (BUGS.md B44).
 *
 * -S also writes the source map of the object (the planc -g line entries) in the form the
 * debugger of nd100x reads: "FILE:LINE -> ADDRESS" and "FUNC:NAME -> ADDRESS"
 * (aout2brf_srcmap). The addresses are the offsets in the unit plus BASE (octal, default 0),
 * the address the linker loads the unit at. With several objects -S is refused: each unit
 * has a load address of its own, and one BASE cannot give them (not built).
 *
 * The rules are in aout2brf.h, the reasons in docs/be-nd100/design.md.
 * Exit status: 0 the BRF file was written; 1 it was not, and stderr says why. No output
 * file is left behind in that case.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout2brf.h"

/* the most objects of one call: a source file of more modules than this is refused */
#define AOUT2BRF_MAX_OBJECTS 64
/* the most bytes read of one object: 64K words of text and as many relocation words */
#define AOUT2BRF_MAX_OBJECT_BYTES (1u << 18)

static void free_objects(uint8_t **objs, size_t n)
{
    size_t k;
    for (k = 0; k < n; k++)
    {
        free(objs[k]);
    }
}

int main(int argc, char **argv)
{
    const char *in[AOUT2BRF_MAX_OBJECTS];
    size_t nin = 0;
    const char *out = NULL;
    const char *map_out = NULL;
    unsigned long base = 0;
    char *endp;
    char *map;
    uint8_t *objs[AOUT2BRF_MAX_OBJECTS];
    size_t lens[AOUT2BRF_MAX_OBJECTS];
    uint8_t *brf;
    size_t brf_len = 0;
    size_t k;
    char why[400];
    FILE *f;
    int a;
    int bad = 0;

    for (a = 1; a < argc && !bad; a++)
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
            bad = *endp != '\0' || base > 0177777ul;
        }
        else if (argv[a][0] != '-' && nin < AOUT2BRF_MAX_OBJECTS)
        {
            in[nin++] = argv[a];
        }
        else
        {
            bad = 1;
        }
    }
    if (bad || nin == 0 || out == NULL || (map_out != NULL && nin > 1))
    {
        fputs("usage: aout2brf OBJECT.o -o NAME.BRF [-S NAME.srcmap [-b BASE]]\n"
              "       aout2brf OBJECT.o OBJECT2.o ... -o NAME.BRF   (one unit per object)\n",
              stderr);
        return 1;
    }
    for (k = 0; k < nin; k++)
    {
        f = fopen(in[k], "rb");
        objs[k] = (uint8_t *)malloc(AOUT2BRF_MAX_OBJECT_BYTES);
        if (f == NULL || objs[k] == NULL)
        {
            fprintf(stderr, "aout2brf: cannot read %s\n", in[k]);
            if (f != NULL)
            {
                fclose(f);
            }
            free_objects(objs, k + 1);
            return 1;
        }
        lens[k] = fread(objs[k], 1, AOUT2BRF_MAX_OBJECT_BYTES, f);
        fclose(f);
    }
    brf = aout2brf_units((const uint8_t *const *)objs, lens, nin, &brf_len, why, sizeof why);
    map = NULL;
    if (brf != NULL && map_out != NULL)
    {
        map = aout2brf_srcmap(objs[0], lens[0], (unsigned)base, why, sizeof why);
        if (map == NULL)
        {
            free(brf);
            brf = NULL;
        }
    }
    free_objects(objs, nin);
    if (brf == NULL)
    {
        fprintf(stderr, "aout2brf: %s: %s\n", in[0], why);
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
