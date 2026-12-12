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
    fprintf(f, "# Format: filename:line -> address\n");
    fprintf(f, "# Extended entries: FUNC, PARAM, LOCAL, SCOPE\n\n");

    /*
     * Scan for STABS entries.  We handle:
     *   0x64  N_SO     - source file name
     *   0x44  N_SLINE  - source line -> address
     *   0x24  N_FUN    - function definition
     *   0xa0  N_PSYM   - function parameter
     *   0x80  N_LSYM   - local variable (skip type definitions)
     *   0xc0  N_LBRAC  - scope begin
     *   0xe0  N_RBRAC  - scope end
     *
     * PCC emits N_PSYM and N_LSYM BEFORE the N_FUN they belong to,
     * so we buffer pending entries and emit them after the N_FUN.
     */

    /* Buffer for pending params/locals before their N_FUN */
#define MAX_PENDING 64
    struct pending_var {
        char line[512];
    };
    struct pending_var pending[MAX_PENDING];
    int npending = 0;

    for (i = 0; i < nobj; i++) {
        char current_file[256];
        char current_func[256];

        snprintf(current_file, sizeof(current_file), "%s",
                 objs[i]->filename);
        current_func[0] = '\0';
        npending = 0;
        int func_closed = 1; /* start as closed = buffer vars */
        int has_code_lines = 0; /* set when N_SLINE seen for current func */
        char last_param[256]; /* dedup: PCC emits duplicate N_PSYM */
        uint16_t last_param_offset = 0;
        last_param[0] = '\0';

        for (j = 0; j < objs[i]->nsyms; j++) {
            uint8_t stype = objs[i]->syms[j].n_type & 0xFF;
            uint16_t desc = (objs[i]->syms[j].n_type >> 8) & 0xFF;
            uint16_t value = objs[i]->syms[j].n_value;
            const char *sname = NULL;

            /* Get the string for this symbol if available */
            if (objs[i]->strtab &&
                objs[i]->syms[j].n_strx < objs[i]->strtab_size) {
                sname = objs[i]->strtab + objs[i]->syms[j].n_strx;
            }

            switch (stype) {

            case 0x64: /* N_SO: source file name */
            case 0x84: /* N_SOL: included source file name */
                if (sname && sname[0])
                    snprintf(current_file, sizeof(current_file),
                             "%s", sname);
                continue;

            case 0x44: { /* N_SLINE: source line */
                int line_num;

                if (sname && sname[0] >= '0' && sname[0] <= '9')
                    line_num = atoi(sname);
                else
                    line_num = desc;

                /* Value is text-relative, add base */
                value += objs[i]->text_base;

                fprintf(f, "%s:%d -> %06o\n",
                        current_file, line_num, value);
                count++;
                has_code_lines = 1;
                break;
            }

            case 0x24: { /* N_FUN: function definition */
                /*
                 * PCC emits name like "_sum_to_n:F1"
                 * Strip leading underscore, extract name before ':'
                 */
                char fname[256];
                int k;
                fname[0] = '\0';

                if (sname) {
                    const char *p = sname;
                    if (*p == '_') p++;
                    k = 0;
                    while (*p && *p != ':' &&
                           k < (int)sizeof(fname) - 1)
                        fname[k++] = *p++;
                    fname[k] = '\0';
                }

                snprintf(current_func, sizeof(current_func),
                         "%s", fname);

                value += objs[i]->text_base;
                fprintf(f, "FUNC:%s -> %06o\n", fname, value);
                count++;
                func_closed = 0;
                has_code_lines = 0;
                last_param[0] = '\0';
                last_param_offset = 0;

                /* Flush pending params/locals, substituting %s
                 * with the function name we just discovered */
                for (k = 0; k < npending; k++) {
                    fprintf(f, pending[k].line, fname);
                    fprintf(f, "\n");
                    count++;
                }
                npending = 0;
                break;
            }

            case 0xa0: { /* N_PSYM: function parameter */
                /*
                 * PCC emits params for the NEXT function after the
                 * current function's code. If we've already seen code
                 * lines, these belong to the next function - buffer them.
                 */
                if (has_code_lines && !func_closed) {
                    func_closed = 1;
                    last_param[0] = '\0';
                    last_param_offset = 0;
                }

                /*
                 * PCC emits name like "_n:p1"
                 * Strip leading _, extract name and type
                 */
                char pname[256], ptype[64];
                pname[0] = '\0';
                ptype[0] = '\0';

                if (sname) {
                    const char *p = sname;
                    if (*p == '_') p++;
                    int k = 0;
                    while (*p && *p != ':' &&
                           k < (int)sizeof(pname) - 1)
                        pname[k++] = *p++;
                    pname[k] = '\0';
                    if (*p == ':') {
                        p++;
                        if (*p == 'p') p++;
                        switch (atoi(p)) {
                        case 1:  snprintf(ptype, sizeof(ptype),
                                          "int"); break;
                        case 2:  snprintf(ptype, sizeof(ptype),
                                          "char"); break;
                        case 13: snprintf(ptype, sizeof(ptype),
                                          "unsigned"); break;
                        case 14: snprintf(ptype, sizeof(ptype),
                                          "long"); break;
                        default: snprintf(ptype, sizeof(ptype),
                                          "int"); break;
                        }
                    }
                }

                /*
                 * The STABS value field is the byte offset from
                 * the frame pointer.  Convert to word offset for
                 * ND-100 (word-addressed: word_offset = bytes / 2).
                 * Duplicate stabs (same name + same offset) are
                 * skipped.
                 */
                {
                    int b_offset = (int16_t)value / 2;

                    /* Skip duplicate: same name + same offset */
                    if (pname[0] && strcmp(pname, last_param) == 0
                        && b_offset == (int)last_param_offset)
                        break;
                    snprintf(last_param, sizeof(last_param), "%s", pname);
                    last_param_offset = (uint16_t)b_offset;

                    if (current_func[0] && !func_closed) {
                        fprintf(f, "PARAM:%s:%s:%s -> %d\n",
                                current_func, pname, ptype,
                                b_offset);
                        count++;
                    } else if (npending < MAX_PENDING) {
                        snprintf(pending[npending].line,
                                 sizeof(pending[npending].line),
                                 "PARAM:%%s:%s:%s -> %d",
                                 pname, ptype, b_offset);
                        npending++;
                    }
                }
                break;
            }

            case 0x80: { /* N_LSYM: local variable or type def */
                /*
                 * Filter out type definitions.
                 * Type defs have format "name:t..." or "name:T..."
                 * Variables have format "_name:digits"
                 */
                if (!sname)
                    break;

                /* If we've seen code lines, locals after code belong
                 * to the next function - buffer them. But only for
                 * actual variables (not type defs, checked below). */

                /* Find the ':' separator */
                const char *colon = strchr(sname, ':');
                if (!colon)
                    break;

                /* Skip type definitions (next char is 't' or 'T') */
                if (colon[1] == 't' || colon[1] == 'T')
                    break;

                /* Actual variable: if we've seen code, close func */
                if (has_code_lines && !func_closed) {
                    func_closed = 1;
                }

                char lname[256], ltype[64];
                lname[0] = '\0';
                ltype[0] = '\0';

                {
                    const char *p = sname;
                    if (*p == '_') p++;
                    int k = 0;
                    while (*p && *p != ':' &&
                           k < (int)sizeof(lname) - 1)
                        lname[k++] = *p++;
                    lname[k] = '\0';
                    if (*p == ':') {
                        p++;
                        switch (atoi(p)) {
                        case 1:  snprintf(ltype, sizeof(ltype),
                                          "int"); break;
                        case 2:  snprintf(ltype, sizeof(ltype),
                                          "char"); break;
                        case 13: snprintf(ltype, sizeof(ltype),
                                          "unsigned"); break;
                        case 14: snprintf(ltype, sizeof(ltype),
                                          "long"); break;
                        default: snprintf(ltype, sizeof(ltype),
                                          "int"); break;
                        }
                    }
                }

                /*
                 * PCC emits byte offsets for locals;
                 * convert to word offset (ND-100 is word-addressed).
                 */
                {
                    int word_offset = (int16_t)value / 2;

                    if (current_func[0] && !func_closed) {
                        fprintf(f, "LOCAL:%s:%s:%s -> %d\n",
                                current_func, lname, ltype,
                                word_offset);
                        count++;
                    } else if (npending < MAX_PENDING) {
                        snprintf(pending[npending].line,
                                 sizeof(pending[npending].line),
                                 "LOCAL:%%s:%s:%s -> %d",
                                 lname, ltype, word_offset);
                        npending++;
                    }
                }
                break;
            }

            case 0xc0: /* N_LBRAC: scope begin */
                value += objs[i]->text_base;
                fprintf(f, "LBRAC:%s -> %06o\n",
                        current_func, value);
                count++;
                break;

            case 0xe0: /* N_RBRAC: scope end */
                value += objs[i]->text_base;
                fprintf(f, "RBRAC:%s -> %06o\n",
                        current_func, value);
                count++;
                func_closed = 1;
                break;

            default:
                break;
            }
        }
    }

    /*
     * Second pass: emit FUNC entries for N_TEXT symbols that don't
     * already have one from N_FUN stabs.  This gives assembly-only
     * functions (libc, CRT) proper FUNC entries so the debugger can
     * resolve their names and the end_address fixup can bound them.
     */
    {
        /* Collect addresses that already have FUNC entries */
        uint16_t func_addrs[512];
        int nfunc_addrs = 0;

        /* Re-read the file we just wrote to collect existing FUNC addrs.
         * Instead, just re-scan stabs for N_FUN addresses. */
        for (i = 0; i < nobj; i++) {
            for (j = 0; j < objs[i]->nsyms; j++) {
                uint8_t stype = objs[i]->syms[j].n_type & 0xFF;
                if (stype == 0x24 && nfunc_addrs < 512) {
                    uint16_t addr = objs[i]->syms[j].n_value +
                                    objs[i]->text_base;
                    func_addrs[nfunc_addrs++] = addr;
                }
            }
        }

        /* Collect all global symbols */
        sym_array = NULL;
        sym_count = 0;
        sym_cap = 0;
        sym_foreach(collect_sym, NULL);

        if (sym_count > 0) {
            qsort(sym_array, sym_count, sizeof(struct sym_entry),
                  cmp_sym_by_value);

            for (i = 0; i < sym_count; i++) {
                int k;
                int already;

                /* Only N_TEXT symbols */
                if ((sym_array[i].type & N_TYPE_MASK) != N_TEXT)
                    continue;

                /* Skip if already covered by N_FUN stabs */
                already = 0;
                for (k = 0; k < nfunc_addrs; k++) {
                    if (func_addrs[k] == sym_array[i].value) {
                        already = 1;
                        break;
                    }
                }
                if (already)
                    continue;

                /* Strip leading underscore */
                const char *name = sym_array[i].name;
                if (name[0] == '_')
                    name++;

                fprintf(f, "FUNC:%s -> %06o\n", name,
                        sym_array[i].value);
                count++;
            }
        }

        free(sym_array);
        sym_array = NULL;
        sym_count = 0;
    }

    fclose(f);

    if (verbose_flag)
        fprintf(stderr, "wrote source map %s (%d entries)\n",
                srcmapfile, count);
}
