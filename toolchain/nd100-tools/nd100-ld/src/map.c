/*
 * map.c - Map file generation for the ND-100 linker.
 *
 * Generates two output files:
 *   1. A human-readable .map file showing memory layout and symbols
 *   2. A .srcmap file compatible with the nd100x emulator's DAP debugger
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout16.h"
#include "symbol.h"
#include "util.h"

/*
 * Helper: collect symbols into a sortable array.
 */
struct sym_entry {
    const char *name;
    uint16_t value;
    uint16_t type;
    int obj_index;
};

static struct sym_entry *sym_array;
static int sym_count;
static int sym_cap;

static void
collect_sym(struct ld_symbol *sym, void *arg)
{
    (void)arg;

    if (sym_count >= sym_cap) {
        sym_cap = sym_cap ? sym_cap * 2 : 256;
        sym_array = xrealloc(sym_array,
                             sym_cap * sizeof(struct sym_entry));
    }
    sym_array[sym_count].name = sym->name;
    sym_array[sym_count].value = sym->value;
    sym_array[sym_count].type = sym->type;
    sym_array[sym_count].obj_index = sym->obj_index;
    sym_count++;
}

static int
cmp_sym_by_value(const void *a, const void *b)
{
    const struct sym_entry *sa = a;
    const struct sym_entry *sb = b;
    if (sa->value != sb->value)
        return (sa->value < sb->value) ? -1 : 1;
    return strcmp(sa->name, sb->name);
}

static const char *
type_str(uint16_t type)
{
    switch (type & N_TYPE_MASK) {
    case N_UNDF: return "UNDEF";
    case N_ABS:  return "ABS  ";
    case N_TEXT: return "TEXT ";
    case N_DATA: return "DATA ";
    case N_BSS:  return "BSS  ";
    default:     return "???? ";
    }
}

/*
 * Generate the human-readable map file.
 */
void
map_generate(const char *mapfile,
             struct obj_file **objs, int nobj,
             uint16_t text_org, uint16_t text_size,
             uint16_t data_org, uint16_t data_size,
             uint16_t bss_org, uint16_t bss_size)
{
    FILE *f;

    f = fopen(mapfile, "w");
    if (!f) {
        warning("cannot create map file %s", mapfile);
        return;
    }

    fprintf(f, "ND-100 Linker Map File\n");
    fprintf(f, "======================\n\n");

    fprintf(f, "Segment Layout:\n");
    fprintf(f, "  Text segment: %06o - %06o (size: %06o words)\n",
            text_org, text_org + text_size - 1, text_size);
    if (data_size > 0)
        fprintf(f, "  Data segment: %06o - %06o (size: %06o words)\n",
                data_org, data_org + data_size - 1, data_size);
    if (bss_size > 0)
        fprintf(f, "  BSS segment:  %06o - %06o (size: %06o words)\n",
                bss_org, bss_org + bss_size - 1, bss_size);
    fprintf(f, "\n");

    /* Per-file breakdown */
    fprintf(f, "Object Files:\n");
    {
        int i;
        for (i = 0; i < nobj; i++) {
            fprintf(f, "  [%d] %-30s text=%06o data=%06o bss=%06o "
                    "(t=%u d=%u b=%u)\n",
                    i, objs[i]->filename,
                    objs[i]->text_base, objs[i]->data_base,
                    objs[i]->bss_base,
                    objs[i]->hdr.a_text, objs[i]->hdr.a_data,
                    objs[i]->hdr.a_bss);
        }
    }
    fprintf(f, "\n");

    /* Symbol table sorted by address */
    sym_array = NULL;
    sym_count = 0;
    sym_cap = 0;
    sym_foreach(collect_sym, NULL);

    if (sym_count > 0) {
        int i;
        qsort(sym_array, sym_count, sizeof(struct sym_entry),
              cmp_sym_by_value);

        fprintf(f, "SYMBOL TABLE:\n");
        fprintf(f, "%-8s %-6s %-5s %-30s %s\n",
                "Address", "Type", "Ext", "Source", "Name");
        fprintf(f, "----------------------------------------------"
                "------------------------------\n");

        for (i = 0; i < sym_count; i++) {
            const char *src = "<unknown>";
            if (sym_array[i].obj_index >= 0 &&
                sym_array[i].obj_index < 256) {
                /* We can't easily get the filename here without
                 * passing objs, so use the index */
                src = "";
            }
            (void)src;
            fprintf(f, "%06o   %-6s %-5s %-30s %s\n",
                    sym_array[i].value,
                    type_str(sym_array[i].type),
                    (sym_array[i].type & N_EXT) ? "EXT" : "loc",
                    (sym_array[i].obj_index >= 0 &&
                     sym_array[i].obj_index < nobj) ?
                        objs[sym_array[i].obj_index]->filename : "",
                    sym_array[i].name);
        }
    }

    free(sym_array);
    sym_array = NULL;
    sym_count = 0;

    fclose(f);

    if (verbose_flag)
        fprintf(stderr, "wrote map file %s\n", mapfile);
}

/*
 * Generate a DAP-compatible source map file (.srcmap) for the
 * nd100x emulator's debugger.
 *
 * Format: "filename:line -> address" (octal addresses)
 *
 * This reads N_SLINE stabs symbols from the object files to
 * extract source line information.
 */
void
map_generate_srcmap(const char *srcmapfile,
                    struct obj_file **objs, int nobj)
{
    FILE *f;
    int i, j;
    int count = 0;

    f = fopen(srcmapfile, "w");
    if (!f) {
        warning("cannot create source map file %s", srcmapfile);
        return;
    }

    fprintf(f, "# Source map for nd100x DAP debugger\n");
    fprintf(f, "# Format: filename:line -> address\n\n");

    /*
     * Scan for stabs N_SLINE entries (type byte 0x44).
     * The desc field (high byte of n_type) contains the line number,
     * but for N_SLINE the string is the line number.
     * The n_value is the code address.
     *
     * Also look for N_SO (0x64) entries for source file names.
     */
    for (i = 0; i < nobj; i++) {
        char current_file[256];
        snprintf(current_file, sizeof(current_file), "%s",
                 objs[i]->filename);

        for (j = 0; j < objs[i]->nsyms; j++) {
            uint8_t stype = objs[i]->syms[j].n_type & 0xFF;
            uint16_t desc = (objs[i]->syms[j].n_type >> 8) & 0xFF;
            uint16_t value = objs[i]->syms[j].n_value;
            const char *sname;

            if (stype == 0x64) {
                /* N_SO: source file name */
                if (objs[i]->strtab &&
                    objs[i]->syms[j].n_strx < objs[i]->strtab_size) {
                    sname = objs[i]->strtab + objs[i]->syms[j].n_strx;
                    if (sname[0])
                        snprintf(current_file, sizeof(current_file),
                                 "%s", sname);
                }
                continue;
            }

            if (stype == 0x44) {
                /* N_SLINE: source line */
                int line_num;

                /* The assembler stores line number in the string */
                if (objs[i]->strtab &&
                    objs[i]->syms[j].n_strx < objs[i]->strtab_size) {
                    sname = objs[i]->strtab + objs[i]->syms[j].n_strx;
                    if (sname[0] >= '0' && sname[0] <= '9')
                        line_num = atoi(sname);
                    else
                        line_num = desc;
                } else {
                    line_num = desc;
                }

                /* Value is text-relative, add base */
                value += objs[i]->text_base;

                fprintf(f, "%s:%d -> %06o\n",
                        current_file, line_num, value);
                count++;
            }
        }
    }

    fclose(f);

    if (verbose_flag)
        fprintf(stderr, "wrote source map %s (%d entries)\n",
                srcmapfile, count);
}
