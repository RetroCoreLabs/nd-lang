/*
 * srcmap.c - the source map of a linked domain (ndlink -m). See srcmap.h for the lines.
 */
#include "srcmap.h"

#include "aout.h"

#include <inttypes.h>

/* The stab types planc -g writes (src/planc/be-nd500/emit.h nd500_emit_src, emit.c debug_line). The
 * numbers are those of the stabs format (stab.def of the GNU tools): N_FUN 0x24, N_STSYM 0x26,
 * N_SLINE 0x44, N_SO 0x64, N_LSYM 0x80. nd500-as keeps the type byte as written and puts the
 * desc of .stabd (the line) in the desc field (measured on an object of N100A, 2026-11-22). */
#define SRCMAP_N_FUN   0x24u
#define SRCMAP_N_STSYM 0x26u
#define SRCMAP_N_SLINE 0x44u
#define SRCMAP_N_SO    0x64u
#define SRCMAP_N_LSYM  0x80u

/* The desc field of a symbol (aout.h: 2 bytes at offset 6, big-endian); aout_symbol has no
 * field for it, and it holds the line of an N_SLINE stab. */
static unsigned symbol_desc(const aout_file *f, size_t i)
{
    const uint8_t *p = f->symbols + i * AOUT_SYMBOL_BYTES + 6;
    return ((unsigned)p[0] << 8) | p[1];
}

int ndl_srcmap_object(FILE *out, const uint8_t *buf, size_t len, uint32_t text_base,
                      uint32_t data_base, const char **why)
{
    aout_file f;
    size_t i;
    int rows = 0;
    const char *file = "?";

    if (aout_open(buf, len, &f, why) != 0)
    {
        return -1;
    }
    for (i = 0; i < f.nsymbols; i++)
    {
        aout_symbol s;
        int named = aout_symbol_at(&f, i, &s) == 0;
        switch (s.type)
        {
        case SRCMAP_N_SO:
            if (named && s.name[0] != '\0')
            {
                file = s.name;
            }
            break;
        case SRCMAP_N_SLINE:
            /* the value is the offset in this object's text (nd500-as: the location counter
             * of the text at the .stabd) */
            fprintf(out, "%s:%u -> 0x%08" PRIX32 "\n", file, symbol_desc(&f, i), text_base + s.value);
            rows++;
            break;
        case SRCMAP_N_FUN:
            if (named)
            {
                fprintf(out, "FUNC:%s -> 0x%08" PRIX32 "\n", s.name, text_base + s.value);
                rows++;
            }
            break;
        case SRCMAP_N_LSYM:
            if (named)
            {
                fprintf(out, "LOCAL:%s -> %" PRId32 "\n", s.name, (int32_t)s.value);
                rows++;
            }
            break;
        case SRCMAP_N_STSYM:
            /* the value is the offset in this object's data, counted from 0 (aout.h) */
            if (named)
            {
                fprintf(out, "GLOBAL:%s -> 0x%08" PRIX32 "\n", s.name, data_base + s.value);
                rows++;
            }
            break;
        default:
            break;
        }
    }
    return rows;
}
