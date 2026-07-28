/*
 * aout_utils.c - ND-500 a.out file utility library implementation
 *
 * Provides shared functions for parsing and analyzing ND-500 a.out format files.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "aout_utils.h"

/* ========================================================================
 * File Type Detection
 * ======================================================================== */

aout_file_type_t aout_detect_file_type(int fd, const struct exec *hdr) {
    /*
     * PROPER DETECTION ALGORITHM:
     *
     * 1. Check relocations FIRST (most reliable indicator)
     *    If file has relocations → OBJECT FILE (needs linking)
     *
     * 2. Check for true undefined externals (UNDF|EXT with n_value == 0)
     *    These are references to external functions/variables that need resolution
     *    If any exist → OBJECT FILE (needs linking)
     *
     * 3. Check symbol table presence
     *    If no symbol table → STRIPPED EXECUTABLE
     *
     * 4. Otherwise → EXECUTABLE (fully linked)
     *
     * NOTE: Common symbols (UNDF|EXT with n_value != 0) indicate BSS space
     * reservation but still need linking, so they're treated as object files.
     */

    /* Step 1: Check for relocations (definitive indicator) */
    if (aout_has_relocations(hdr)) {
        return AOUT_TYPE_OBJECT;
    }

    /* Step 2: Check for undefined externals (including common symbols) */
    if (aout_has_undefined_externals(fd, hdr)) {
        return AOUT_TYPE_OBJECT;
    }

    /* Step 3: Check if symbol table is present */
    if (hdr->a_syms == 0) {
        return AOUT_TYPE_STRIPPED;
    }

    /* Step 4: Fully linked executable with symbols */
    return AOUT_TYPE_EXECUTABLE;
}

int aout_has_relocations(const struct exec *hdr) {
    return (hdr->a_trsize > 0 || hdr->a_drsize > 0);
}

int aout_has_undefined_externals(int fd, const struct exec *hdr) {
    unsigned char *raw;
    int nsyms, i;
    int has_undef = 0;
    off_t saved_pos;

    if (hdr->a_syms == 0) {
        return 0;  /* No symbols = no undefined externals */
    }

    /* On-disk symbol records are a fixed 12 bytes each (big-endian). */
    nsyms = hdr->a_syms / AOUT_NLIST_DISK_SIZE;
    raw = malloc(hdr->a_syms);
    if (!raw) {
        return 0;  /* Can't tell, assume no undefined */
    }

    /* Save current position and read symbol table */
    saved_pos = lseek(fd, 0, SEEK_CUR);
    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, raw, hdr->a_syms) != (ssize_t)hdr->a_syms) {
        free(raw);
        lseek(fd, saved_pos, SEEK_SET);
        return 0;
    }
    lseek(fd, saved_pos, SEEK_SET);

    /* Check for ANY undefined external symbols (including common symbols) */
    for (i = 0; i < nsyms; i++) {
        struct nlist_ondisk ds;
        unsigned char type;
        aout_unpack_nlist(raw + i * AOUT_NLIST_DISK_SIZE, &ds);
        type = ds.n_type & N_TYPE;
        if (type == N_UNDF && (ds.n_type & N_EXT)) {
            /* Found UNDF|EXT symbol - could be:
             * - True undefined external (n_value == 0)
             * - Common symbol (n_value != 0, size for BSS allocation)
             * Both indicate the file needs linking */
            has_undef = 1;
            break;
        }
    }

    free(raw);
    return has_undef;
}

const char *aout_magic_name(unsigned long magic) {
    switch(magic) {
        case OMAGIC: return "OMAGIC (0407 - old impure)";
        case NMAGIC: return "NMAGIC (0410 - read-only text)";
        case ZMAGIC: return "ZMAGIC (0413 - demand paged)";
        case IMAGIC: return "IMAGIC (0411 - ND-500 specific)";
        default:     return "UNKNOWN";
    }
}

const char *aout_file_type_name(aout_file_type_t type) {
    switch(type) {
        case AOUT_TYPE_OBJECT:      return "OBJECT FILE";
        case AOUT_TYPE_EXECUTABLE:  return "EXECUTABLE";
        case AOUT_TYPE_STRIPPED:    return "STRIPPED EXECUTABLE";
        default:                    return "UNKNOWN";
    }
}

/* ========================================================================
 * Symbol Table Operations
 * ======================================================================== */

aout_symbol_table_t *aout_read_symbol_table(int fd, const struct exec *hdr) {
    aout_symbol_table_t *symtab;
    unsigned char *raw;
    int strsize;
    int i;

    if (hdr->a_syms == 0) {
        return NULL;  /* No symbol table */
    }

    /* Allocate symbol table structure */
    symtab = malloc(sizeof(aout_symbol_table_t));
    if (!symtab) {
        return NULL;
    }
    memset(symtab, 0, sizeof(aout_symbol_table_t));

    /* Calculate symbol count - on-disk records are a fixed 12 bytes each */
    symtab->count = hdr->a_syms / AOUT_NLIST_DISK_SIZE;

    /* Read raw on-disk symbol bytes (big-endian) */
    raw = malloc(hdr->a_syms);
    if (!raw) {
        free(symtab);
        return NULL;
    }

    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, raw, hdr->a_syms) != (ssize_t)hdr->a_syms) {
        free(raw);
        free(symtab);
        return NULL;
    }

    /* Allocate in-memory symbol array and unpack each big-endian record */
    symtab->symbols = malloc(symtab->count * sizeof(struct nlist));
    if (!symtab->symbols) {
        free(raw);
        free(symtab);
        return NULL;
    }
    for (i = 0; i < symtab->count; i++) {
        struct nlist_ondisk ds;
        aout_unpack_nlist(raw + i * AOUT_NLIST_DISK_SIZE, &ds);
        symtab->symbols[i].n_un.n_strx = ds.n_strx;
        symtab->symbols[i].n_type = ds.n_type;
        symtab->symbols[i].n_other = ds.n_other;
        symtab->symbols[i].n_desc = ds.n_desc;
        symtab->symbols[i].n_value = ds.n_value;
        symtab->symbols[i].n_hash = 0;
    }
    free(raw);

    /* Read string table size prefix (stored big-endian, target order) */
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    {
        unsigned char szbuf[4];
        if (read(fd, szbuf, sizeof(szbuf)) != (ssize_t)sizeof(szbuf)) {
            free(symtab->symbols);
            free(symtab);
            return NULL;
        }
        strsize = (int)aout_be_get32(szbuf);
    }

    symtab->string_size = strsize;
    symtab->strings = malloc(strsize);
    if (!symtab->strings) {
        free(symtab->symbols);
        free(symtab);
        return NULL;
    }

    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, symtab->strings, strsize) != strsize) {
        free(symtab->strings);
        free(symtab->symbols);
        free(symtab);
        return NULL;
    }

    return symtab;
}

void aout_free_symbol_table(aout_symbol_table_t *symtab) {
    if (!symtab) return;

    if (symtab->symbols) free(symtab->symbols);
    if (symtab->strings) free(symtab->strings);
    free(symtab);
}

const char *aout_symbol_name(const aout_symbol_table_t *symtab, const struct nlist *sym) {
    if (!symtab || !sym) return NULL;

    if (sym->n_un.n_strx == 0) {
        return "(null)";
    }
    if (sym->n_un.n_strx >= symtab->string_size) {
        return "(invalid)";
    }

    return symtab->strings + sym->n_un.n_strx;
}

const char *aout_symbol_type_string(unsigned char n_type) {
    unsigned char base_type = n_type & N_TYPE;
    static char buf[64];

    switch(base_type) {
        case N_UNDF: strcpy(buf, "UNDF"); break;
        case N_ABS:  strcpy(buf, "ABS"); break;
        case N_TEXT: strcpy(buf, "TEXT"); break;
        case N_DATA: strcpy(buf, "DATA"); break;
        case N_BSS:  strcpy(buf, "BSS"); break;
        case N_COMM: strcpy(buf, "COMM"); break;
        default:     sprintf(buf, "0x%02x", base_type); break;
    }

    if (n_type & N_EXT) strcat(buf, "|EXT");
    if (n_type & N_STAB) strcat(buf, "|STAB");

    return buf;
}

void aout_analyze_symbols(const aout_symbol_table_t *symtab, aout_symbol_stats_t *stats) {
    int i;

    if (!symtab || !stats) return;

    memset(stats, 0, sizeof(aout_symbol_stats_t));
    stats->total_symbols = symtab->count;

    for (i = 0; i < symtab->count; i++) {
        unsigned char type = symtab->symbols[i].n_type;
        unsigned char base_type = type & N_TYPE;

        /* Count by segment type */
        switch(base_type) {
            case N_TEXT:
                stats->text_symbols++;
                break;
            case N_DATA:
                stats->data_symbols++;
                break;
            case N_BSS:
                stats->bss_symbols++;
                break;
            case N_UNDF:
                /* Distinguish between true undefined and common symbols */
                if (type & N_EXT) {
                    if (symtab->symbols[i].n_value == 0) {
                        stats->undefined_externals++;  /* True undefined */
                    } else {
                        stats->common_symbols++;       /* Common/BSS allocation */
                    }
                }
                break;
        }

        /* Count external symbols */
        if (type & N_EXT) {
            stats->external_symbols++;
        }
    }
}

/* ========================================================================
 * Relocation Table Operations
 * ======================================================================== */

aout_reloc_table_t *aout_read_text_relocations(int fd, const struct exec *hdr) {
    aout_reloc_table_t *reloctab;

    if (hdr->a_trsize == 0) {
        return NULL;  /* No relocations */
    }

    reloctab = malloc(sizeof(aout_reloc_table_t));
    if (!reloctab) {
        return NULL;
    }
    memset(reloctab, 0, sizeof(aout_reloc_table_t));

    reloctab->count = hdr->a_trsize / AOUT_RELOC_DISK_SIZE;
    reloctab->relocations = malloc(hdr->a_trsize);
    if (!reloctab->relocations) {
        free(reloctab);
        return NULL;
    }

    /* Text relocations come after text and data segments */
    lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data, SEEK_SET);
    if (read(fd, reloctab->relocations, hdr->a_trsize) != (ssize_t)hdr->a_trsize) {
        free(reloctab->relocations);
        free(reloctab);
        return NULL;
    }

    /* Records are stored big-endian on disk; unpack each in place */
    {
        int i;
        unsigned char *rawr = (unsigned char *)reloctab->relocations;
        for (i = 0; i < reloctab->count; i++) {
            struct relocation_info tmp;
            aout_unpack_reloc(rawr + i * AOUT_RELOC_DISK_SIZE, &tmp);
            reloctab->relocations[i] = tmp;
        }
    }

    return reloctab;
}

aout_reloc_table_t *aout_read_data_relocations(int fd, const struct exec *hdr) {
    aout_reloc_table_t *reloctab;

    if (hdr->a_drsize == 0) {
        return NULL;  /* No relocations */
    }

    reloctab = malloc(sizeof(aout_reloc_table_t));
    if (!reloctab) {
        return NULL;
    }
    memset(reloctab, 0, sizeof(aout_reloc_table_t));

    reloctab->count = hdr->a_drsize / AOUT_RELOC_DISK_SIZE;
    reloctab->relocations = malloc(hdr->a_drsize);
    if (!reloctab->relocations) {
        free(reloctab);
        return NULL;
    }

    /* Data relocations come after text relocations */
    lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data + hdr->a_trsize, SEEK_SET);
    if (read(fd, reloctab->relocations, hdr->a_drsize) != (ssize_t)hdr->a_drsize) {
        free(reloctab->relocations);
        free(reloctab);
        return NULL;
    }

    /* Records are stored big-endian on disk; unpack each in place */
    {
        int i;
        unsigned char *rawr = (unsigned char *)reloctab->relocations;
        for (i = 0; i < reloctab->count; i++) {
            struct relocation_info tmp;
            aout_unpack_reloc(rawr + i * AOUT_RELOC_DISK_SIZE, &tmp);
            reloctab->relocations[i] = tmp;
        }
    }

    return reloctab;
}

void aout_free_reloc_table(aout_reloc_table_t *reloctab) {
    if (!reloctab) return;

    if (reloctab->relocations) free(reloctab->relocations);
    free(reloctab);
}

/* ========================================================================
 * Header Validation
 * ======================================================================== */

int aout_valid_magic(const struct exec *hdr) {
    return !N_BADMAG(*hdr);
}

int aout_read_header(int fd, struct exec *hdr) {
    unsigned char buf[AOUT_EXEC_DISK_SIZE];

    if (read(fd, buf, sizeof(buf)) != (ssize_t)sizeof(buf)) {
        return -1;
    }

    /* The a.out header is stored big-endian (ND-500 target order) */
    aout_unpack_exec(buf, hdr);

    if (!aout_valid_magic(hdr)) {
        return -1;
    }

    return 0;
}
