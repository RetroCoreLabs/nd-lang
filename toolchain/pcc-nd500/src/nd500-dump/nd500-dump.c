/*
 * aoutdump - ND-500 a.out file inspector
 *
 * Displays metadata from ND-500/ND-5000 object files and executables
 * Similar to 'nm', 'objdump', and 'readelf' for a.out format
 *
 * Usage: nd500-dump [-hsrtdaxuN] file.o
 *   -h  Show header information (default)
 *   -s  Show symbol table
 *   -u  Show unresolved symbols only
 *   -r  Show relocation information
 *   -t  Show string table
 *   -d  Show detailed/debug information
 *   -x  Show hex dump of text and data sections
 *   -a  Show all (equivalent to -hsrt)
 *   -N  Force NRF mode (also auto-detected from a ".nrf" filename extension)
 *
 * DESCRIPTION-FILE:DESC files are auto-detected by filename (a ".desc"
 * extension, or "DESCRIPTION-FILE" appearing in the name, case-insensitive)
 * and routed to a separate domain/segment listing - no flag needed, since
 * none of the a.out flags above make sense for that format.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include "nd500/a.out.h"
#include "aout_utils.h"
#include "nrf_utils.h"
#include "desc_utils.h"

/* Command line flags */
int show_header = 0;
int show_symbols = 0;
int show_reloc = 0;
int show_strings = 0;
int show_debug = 0;
int show_hex = 0;
int show_unresolved = 0;
int show_nrf = 0;

/* Use shared library function for magic names */

/* Use shared library functions for symbol types and file detection */

/* Display header information */
void dump_header(int fd, struct exec *hdr) {
    printf("=== A.OUT HEADER ===\n");
    printf("Magic number:   0x%04lx  %s\n", (unsigned long)hdr->a_magic, aout_magic_name(hdr->a_magic));

    /* Detect and display file type using shared library */
    aout_file_type_t file_type = aout_detect_file_type(fd, hdr);

    printf("File type:      %s", aout_file_type_name(file_type));
    if (file_type == AOUT_TYPE_OBJECT) {
        printf(" (needs linking)\n");
        if (aout_has_relocations(hdr)) {
            printf("                Has relocations (text=%u, data=%u bytes)\n",
                   hdr->a_trsize, hdr->a_drsize);
        }
        if (aout_has_undefined_externals(fd, hdr)) {
            printf("                Has unresolved external symbols\n");
        }
    } else if (file_type == AOUT_TYPE_EXECUTABLE) {
        printf(" (ready to run)\n");
        printf("                All symbols resolved\n");
        if (hdr->a_entry != 0) {
            printf("                Entry point: 0x%x\n", hdr->a_entry);
        }
    } else {
        printf("\n");
        printf("                No symbol table\n");
    }
    
    printf("Text size:      %u bytes (0x%x)\n", hdr->a_text, hdr->a_text);
    printf("Data size:      %u bytes (0x%x)\n", hdr->a_data, hdr->a_data);
    printf("BSS size:       %u bytes (0x%x)\n", hdr->a_bss, hdr->a_bss);
    printf("Symbol table:   %u bytes (0x%x)\n", hdr->a_syms, hdr->a_syms);
    printf("Entry point:    0x%x\n", hdr->a_entry);
    printf("Text reloc:     %u bytes (0x%x)\n", hdr->a_trsize, hdr->a_trsize);
    printf("Data reloc:     %u bytes (0x%x)\n", hdr->a_drsize, hdr->a_drsize);
    printf("\n");
    
    /* Calculate file offsets */
    printf("=== FILE LAYOUT ===\n");
    printf("Header:         0x0000 - 0x%04lx (%ld bytes)\n", 
           sizeof(struct exec), sizeof(struct exec));
    printf("Text segment:   0x%04x - 0x%04x (%u bytes)\n",
           N_TXTOFF(*hdr), N_TXTOFF(*hdr) + hdr->a_text, hdr->a_text);
    printf("Data segment:   0x%04x - 0x%04x (%u bytes)\n",
           N_TXTOFF(*hdr) + hdr->a_text,
           N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data,
           hdr->a_data);
    printf("Text reloc:     0x%04x - 0x%04x (%u bytes)\n",
           N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data,
           N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data + hdr->a_trsize,
           hdr->a_trsize);
    printf("Data reloc:     0x%04x - 0x%04x (%u bytes)\n",
           N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data + hdr->a_trsize,
           N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data + hdr->a_trsize + hdr->a_drsize,
           hdr->a_drsize);
    printf("Symbol table:   0x%04x - 0x%04x (%u bytes)\n",
           N_SYMOFF(*hdr), N_SYMOFF(*hdr) + hdr->a_syms, hdr->a_syms);
    printf("String table:   0x%04x - (size at offset)\n", N_STROFF(*hdr));
    printf("\n");
}

/* Display symbol table */
void dump_symbols(int fd, struct exec *hdr) {
    struct nlist_ondisk *symbols_disk;
    struct nlist *symbols;
    char *strings;
    int nsyms, strsize;
    int i;

    if (hdr->a_syms == 0) {
        printf("=== SYMBOL TABLE ===\n");
        printf("(no symbols)\n\n");
        return;
    }

    /* Read symbol table - use on-disk format */
    nsyms = hdr->a_syms / NLIST_SIZE;
    symbols_disk = malloc(hdr->a_syms);
    if (!symbols_disk) {
        fprintf(stderr, "Error: Cannot allocate memory for symbols\n");
        return;
    }

    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, symbols_disk, hdr->a_syms) != hdr->a_syms) {
        fprintf(stderr, "Error: Cannot read symbol table\n");
        free(symbols_disk);
        return;
    }

    /* Convert to in-memory format */
    symbols = malloc(nsyms * sizeof(struct nlist));
    if (!symbols) {
        fprintf(stderr, "Error: Cannot allocate memory for converted symbols\n");
        free(symbols_disk);
        return;
    }
    for (i = 0; i < nsyms; i++) {
        struct nlist_ondisk ds;
        aout_unpack_nlist((unsigned char *)symbols_disk + i * AOUT_NLIST_DISK_SIZE, &ds);
        symbols[i].n_un.n_strx = ds.n_strx;
        symbols[i].n_type = ds.n_type;
        symbols[i].n_other = ds.n_other;
        symbols[i].n_desc = ds.n_desc;
        symbols[i].n_value = ds.n_value;
    }
    free(symbols_disk);

    /* Read string table size prefix (stored big-endian, target order) */
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    {
        unsigned char szbuf[4];
        if (read(fd, szbuf, sizeof(szbuf)) != (ssize_t)sizeof(szbuf)) {
            fprintf(stderr, "Error: Cannot read string table size\n");
            free(symbols);
            return;
        }
        strsize = (int)aout_be_get32(szbuf);
    }
    
    strings = malloc(strsize);
    if (!strings) {
        fprintf(stderr, "Error: Cannot allocate memory for strings\n");
        free(symbols);
        return;
    }
    
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, strings, strsize) != strsize) {
        fprintf(stderr, "Error: Cannot read string table\n");
        free(symbols);
        free(strings);
        return;
    }
    
    /* Display symbols */
    printf("=== SYMBOL TABLE ===\n");
    printf("Total symbols: %d\n", nsyms);
    printf("String table size: %d bytes\n\n", strsize);
    printf("%-4s %-20s %-12s %-10s %s\n", "Idx", "Name", "Type", "Value", "Desc");
    printf("%-4s %-20s %-12s %-10s %s\n", "---", "----", "----", "-----", "----");
    
    for (i = 0; i < nsyms; i++) {
        const char *name;
        
        if (symbols[i].n_un.n_strx == 0) {
            name = "(null)";
        } else if (symbols[i].n_un.n_strx >= strsize) {
            name = "(invalid)";
        } else {
            name = strings + symbols[i].n_un.n_strx;
        }
        
        printf("%-4d %-20s %-12s 0x%08x %d\n",
               i,
               name,
               aout_symbol_type_string(symbols[i].n_type),
               symbols[i].n_value,
               symbols[i].n_desc);
    }
    printf("\n");
    
    free(symbols);
    free(strings);
}

/* Display unresolved symbols only */
void dump_unresolved_symbols(int fd, struct exec *hdr) {
    struct nlist *symbols;
    char *strings;
    int nsyms, strsize;
    int i, count_undef = 0, count_common = 0;

    if (hdr->a_syms == 0) {
        printf("=== UNRESOLVED SYMBOLS ===\n");
        printf("(no symbols)\n\n");
        return;
    }

    /* Read symbol table - use on-disk format */
    struct nlist_ondisk *symbols_disk;
    nsyms = hdr->a_syms / NLIST_SIZE;
    symbols_disk = malloc(hdr->a_syms);
    if (!symbols_disk) {
        fprintf(stderr, "Error: Cannot allocate memory for symbols\n");
        return;
    }

    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, symbols_disk, hdr->a_syms) != hdr->a_syms) {
        fprintf(stderr, "Error: Cannot read symbol table\n");
        free(symbols_disk);
        return;
    }

    /* Convert to in-memory format */
    symbols = malloc(nsyms * sizeof(struct nlist));
    if (!symbols) {
        fprintf(stderr, "Error: Cannot allocate memory for converted symbols\n");
        free(symbols_disk);
        return;
    }
    for (i = 0; i < nsyms; i++) {
        struct nlist_ondisk ds;
        aout_unpack_nlist((unsigned char *)symbols_disk + i * AOUT_NLIST_DISK_SIZE, &ds);
        symbols[i].n_un.n_strx = ds.n_strx;
        symbols[i].n_type = ds.n_type;
        symbols[i].n_other = ds.n_other;
        symbols[i].n_desc = ds.n_desc;
        symbols[i].n_value = ds.n_value;
    }
    free(symbols_disk);

    /* Read string table size prefix (stored big-endian, target order) */
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    {
        unsigned char szbuf[4];
        if (read(fd, szbuf, sizeof(szbuf)) != (ssize_t)sizeof(szbuf)) {
            fprintf(stderr, "Error: Cannot read string table size\n");
            free(symbols);
            return;
        }
        strsize = (int)aout_be_get32(szbuf);
    }

    strings = malloc(strsize);
    if (!strings) {
        fprintf(stderr, "Error: Cannot allocate memory for strings\n");
        free(symbols);
        return;
    }

    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, strings, strsize) != strsize) {
        fprintf(stderr, "Error: Cannot read string table\n");
        free(symbols);
        free(strings);
        return;
    }

    /* Display unresolved symbols */
    printf("=== UNRESOLVED SYMBOLS ===\n\n");

    /* First pass: count undefined externals and common symbols */
    for (i = 0; i < nsyms; i++) {
        unsigned char type = symbols[i].n_type & N_TYPE;
        if (type == N_UNDF && (symbols[i].n_type & N_EXT)) {
            if (symbols[i].n_value == 0) {
                count_undef++;
            } else {
                count_common++;
            }
        }
    }

    /* Display undefined externals */
    if (count_undef > 0) {
        printf("Undefined externals (%d):\n", count_undef);
        printf("%-4s %-30s %s\n", "Idx", "Symbol Name", "Type");
        printf("%-4s %-30s %s\n", "---", "-----------", "----");

        for (i = 0; i < nsyms; i++) {
            unsigned char type = symbols[i].n_type & N_TYPE;
            if (type == N_UNDF && (symbols[i].n_type & N_EXT) && symbols[i].n_value == 0) {
                const char *name;

                if (symbols[i].n_un.n_strx == 0) {
                    name = "(null)";
                } else if (symbols[i].n_un.n_strx >= strsize) {
                    name = "(invalid)";
                } else {
                    name = strings + symbols[i].n_un.n_strx;
                }

                printf("%-4d %-30s %s\n",
                       i,
                       name,
                       aout_symbol_type_string(symbols[i].n_type));
            }
        }
        printf("\n");
    } else {
        printf("Undefined externals: (none)\n\n");
    }

    /* Display common symbols */
    if (count_common > 0) {
        printf("Common symbols (%d):\n", count_common);
        printf("%-4s %-30s %-12s %s\n", "Idx", "Symbol Name", "Type", "Size");
        printf("%-4s %-30s %-12s %s\n", "---", "-----------", "----", "----");

        for (i = 0; i < nsyms; i++) {
            unsigned char type = symbols[i].n_type & N_TYPE;
            if (type == N_UNDF && (symbols[i].n_type & N_EXT) && symbols[i].n_value != 0) {
                const char *name;

                if (symbols[i].n_un.n_strx == 0) {
                    name = "(null)";
                } else if (symbols[i].n_un.n_strx >= strsize) {
                    name = "(invalid)";
                } else {
                    name = strings + symbols[i].n_un.n_strx;
                }

                printf("%-4d %-30s %-12s %u\n",
                       i,
                       name,
                       aout_symbol_type_string(symbols[i].n_type),
                       symbols[i].n_value);
            }
        }
        printf("\n");
    } else {
        printf("Common symbols: (none)\n\n");
    }

    /* Summary */
    printf("Summary: %d undefined external%s, %d common symbol%s\n",
           count_undef, (count_undef == 1) ? "" : "s",
           count_common, (count_common == 1) ? "" : "s");
    printf("Total unresolved: %d\n\n", count_undef + count_common);

    free(symbols);
    free(strings);
}

/* Display relocation information */
void dump_reloc(int fd, struct exec *hdr) {
    struct relocation_info *reloc;
    int nreloc, i;
    
    printf("=== RELOCATION INFORMATION ===\n");
    
    /* Text relocations */
    if (hdr->a_trsize > 0) {
        nreloc = hdr->a_trsize / sizeof(struct relocation_info);
        reloc = malloc(hdr->a_trsize);
        if (!reloc) {
            fprintf(stderr, "Error: Cannot allocate memory for text relocation\n");
            return;
        }
        
        lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data, SEEK_SET);
        if (read(fd, reloc, hdr->a_trsize) != hdr->a_trsize) {
            fprintf(stderr, "Error: Cannot read text relocation\n");
            free(reloc);
            return;
        }

        /* Records are stored big-endian on disk; unpack each in place */
        for (i = 0; i < nreloc; i++) {
            struct relocation_info tmp;
            aout_unpack_reloc((unsigned char *)reloc + i * AOUT_RELOC_DISK_SIZE, &tmp);
            reloc[i] = tmp;
        }

        printf("\nText Relocations: %d entries\n", nreloc);
        printf("%-10s %-10s %-8s %-8s %-8s\n", "Address", "Symbol", "PCrel", "Length", "Extern");
        printf("%-10s %-10s %-8s %-8s %-8s\n", "-------", "------", "-----", "------", "------");
        
        for (i = 0; i < nreloc; i++) {
            printf("0x%08x %-10u %-8d %-8d %-8d\n",
                   reloc[i].r_address,
                   reloc[i].r_symbolnum,
                   reloc[i].r_pcrel,
                   reloc[i].r_length,
                   reloc[i].r_extern);
        }
        
        free(reloc);
    } else {
        printf("\nText Relocations: (none)\n");
    }
    
    /* Data relocations */
    if (hdr->a_drsize > 0) {
        nreloc = hdr->a_drsize / sizeof(struct relocation_info);
        reloc = malloc(hdr->a_drsize);
        if (!reloc) {
            fprintf(stderr, "Error: Cannot allocate memory for data relocation\n");
            return;
        }
        
        lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data + hdr->a_trsize, SEEK_SET);
        if (read(fd, reloc, hdr->a_drsize) != hdr->a_drsize) {
            fprintf(stderr, "Error: Cannot read data relocation\n");
            free(reloc);
            return;
        }

        /* Records are stored big-endian on disk; unpack each in place */
        for (i = 0; i < nreloc; i++) {
            struct relocation_info tmp;
            aout_unpack_reloc((unsigned char *)reloc + i * AOUT_RELOC_DISK_SIZE, &tmp);
            reloc[i] = tmp;
        }

        printf("\nData Relocations: %d entries\n", nreloc);
        printf("%-10s %-10s %-8s %-8s %-8s\n", "Address", "Symbol", "PCrel", "Length", "Extern");
        printf("%-10s %-10s %-8s %-8s %-8s\n", "-------", "------", "-----", "------", "------");
        
        for (i = 0; i < nreloc; i++) {
            printf("0x%08x %-10u %-8d %-8d %-8d\n",
                   reloc[i].r_address,
                   reloc[i].r_symbolnum,
                   reloc[i].r_pcrel,
                   reloc[i].r_length,
                   reloc[i].r_extern);
        }
        
        free(reloc);
    } else {
        printf("\nData Relocations: (none)\n");
    }
    
    printf("\n");
}

/* Display hex dump of a memory section */
void dump_hex(const char *label, unsigned char *data, uint32_t size, uint32_t base_addr) {
    printf("=== %s ===\n", label);
    printf("Size: %u bytes (0x%x)\n\n", size, size);
    
    if (size == 0) {
        printf("(empty)\n\n");
        return;
    }
    
    /* Hexdump format: address | hex bytes (16 per line) | ASCII */
    for (uint32_t i = 0; i < size; i += 16) {
        /* Address */
        printf("%08x  ", base_addr + i);
        
        /* Hex bytes */
        for (int j = 0; j < 16; j++) {
            if (i + j < size) {
                printf("%02x ", data[i + j]);
            } else {
                printf("   ");
            }
            if (j == 7) printf(" ");  /* Extra space in middle */
        }
        
        printf(" |");
        
        /* ASCII representation */
        for (int j = 0; j < 16 && i + j < size; j++) {
            unsigned char c = data[i + j];
            printf("%c", (c >= 32 && c < 127) ? c : '.');
        }
        
        printf("|\n");
    }
    printf("\n");
}

/* Display string table */
void dump_strings(int fd, struct exec *hdr) {
    char *strings;
    int strsize, pos;
    
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    {
        /* String table size prefix is stored big-endian (target order) */
        unsigned char szbuf[4];
        if (read(fd, szbuf, sizeof(szbuf)) != (ssize_t)sizeof(szbuf)) {
            fprintf(stderr, "Error: Cannot read string table size\n");
            return;
        }
        strsize = (int)aout_be_get32(szbuf);
    }

    strings = malloc(strsize);
    if (!strings) {
        fprintf(stderr, "Error: Cannot allocate memory for strings\n");
        return;
    }
    
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, strings, strsize) != strsize) {
        fprintf(stderr, "Error: Cannot read string table\n");
        free(strings);
        return;
    }
    
    printf("=== STRING TABLE ===\n");
    printf("Total size: %d bytes\n\n", strsize);
    printf("%-6s %s\n", "Offset", "String");
    printf("%-6s %s\n", "------", "------");
    
    /* First 4 bytes are the size */
    pos = 4;
    while (pos < strsize) {
        if (strings[pos] != '\0') {
            printf("%-6d %s\n", pos, strings + pos);
            pos += strlen(strings + pos) + 1;
        } else {
            pos++;
        }
    }
    printf("\n");
    
    free(strings);
}

/* ========================================================================
 * NRF mode (-N / ".nrf" extension) - full control-group listing
 * ======================================================================== */

/* Case-insensitive suffix match. */
static int has_extension_ci(const char *filename, const char *ext) {
    size_t flen = strlen(filename);
    size_t elen = strlen(ext);
    size_t i;

    if (flen < elen) return 0;
    for (i = 0; i < elen; i++) {
        char a = filename[flen - elen + i];
        char b = ext[i];
        if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
        if (a != b) return 0;
    }
    return 1;
}

/* Case-insensitive substring match. */
static int contains_ci(const char *haystack, const char *needle) {
    size_t hlen = strlen(haystack);
    size_t nlen = strlen(needle);
    size_t i, j;

    if (nlen == 0 || hlen < nlen) return 0;
    for (i = 0; i + nlen <= hlen; i++) {
        int match = 1;
        for (j = 0; j < nlen; j++) {
            char a = haystack[i + j];
            char b = needle[j];
            if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
            if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
            if (a != b) { match = 0; break; }
        }
        if (match) return 1;
    }
    return 0;
}

/* Load an entire file into a malloc'd buffer. Returns NULL on error. */
static uint8_t *read_whole_file(const char *filename, size_t *out_size) {
    FILE *f;
    long size;
    uint8_t *buf;

    f = fopen(filename, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    size = ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }

    buf = malloc((size_t)size > 0 ? (size_t)size : 1);
    if (!buf) { fclose(f); return NULL; }
    if (size > 0 && fread(buf, 1, (size_t)size, f) != (size_t)size) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_size = (size_t)size;
    return buf;
}

/*
 * Dump every field nrf_read_group() decodes, for every group in the file -
 * this is the raw, ungrouped view. Also tracks BP (via the same PP/DP/XP
 * pointer model documented in NRF-FILE-FORMAT.md section 2) purely for
 * DISPLAY purposes, so an MSA group's resolved start address can be shown -
 * this duplicates a small slice of the pointer bookkeeping already in
 * nrf_reconstruct() (libnrf itself is not touched; this is CLI-only display
 * logic, not a new format fact).
 */
static void dump_nrf_groups(const uint8_t *buf, size_t len) {
    nrf_iter_t it;
    nrf_group_t g;
    int rc, idx;
    size_t pp, dp, xp;
    typedef enum { BP_PMO, BP_DMO, BP_FMO } bp_mode_t;
    bp_mode_t mode;
    int adl;

    pp = dp = xp = 0;
    mode = BP_PMO;
    adl = 1;

    printf("=== NRF CONTROL GROUPS ===\n\n");

    nrf_iter_init(&it, buf, len);
    idx = 0;
    while ((rc = nrf_read_group(&it, &g)) == 1) {
        const nrf_control_info_t *info = nrf_control_lookup(g.control_number);
        size_t *bpp = (mode == BP_PMO) ? &pp : (mode == BP_DMO) ? &dp : &xp;
        int i;

        printf("[%5d] 0x%06zx  %-4s NL=%d", idx, g.offset, info ? info->name : "?", g.numeric_length);
        if (g.numeric_length > 0) {
            printf(" raw=");
            for (i = 0; i < g.numeric_length; i++) printf("%02x", g.numeric_raw[i]);
            printf(" val=%lld", (long long)g.numeric_value);
        }
        if (g.has_symbol) {
            printf(" sym(%d)=\"%s\"%s", g.symbol_length, g.symbol, g.symbol_hidden ? " [hidden]" : "");
        }
        printf("\n");

        /* Extra decode for the groups the coordinator specifically called out. */
        switch (g.control_number) {
        case NRF_BEG: {
            uint8_t pri = (g.numeric_length >= 1) ? g.numeric_raw[0] : 0;
            uint8_t lang = (g.numeric_length >= 2) ? g.numeric_raw[1] : 0;
            uint8_t adlv = (g.numeric_length >= 3) ? g.numeric_raw[2] : 1;
            printf("           BEG: priority=%u language=%s(%u) ADL=%u\n",
                   pri, nrf_language_name(lang), lang, adlv ? adlv : 1);
            pp = dp = xp = 0;
            mode = BP_PMO;
            adl = adlv ? adlv : 1;
            break;
        }
        case NRF_END:
            printf("           END: checksum size=%d bytes (%s)\n",
                   g.numeric_length, g.numeric_length == 0 ? "no check performed" : "checksum present");
            break;
        case NRF_MSA: {
            size_t resolved = *bpp + (size_t)g.numeric_value;
            printf("           MSA: start address = BP(0x%zx) + %lld = 0x%zx\n",
                   *bpp, (long long)g.numeric_value, resolved);
            break;
        }
        case NRF_MSG:
            printf("           MSG text: \"");
            for (i = 0; i < g.symbol_length; i++) {
                if (g.symbol[i] == '$') printf("\\n");  /* $ renders as CR+LF per spec */
                else putchar(g.symbol[i]);
            }
            printf("\"\n");
            break;
        default:
            break;
        }

        /* BP bookkeeping (display-only - see function comment above). */
        switch (g.control_number) {
        case NRF_PMO:
            pp = (size_t)((int64_t)pp + g.numeric_value);
            mode = BP_PMO;
            break;
        case NRF_DMO:
            dp = (size_t)((int64_t)dp + g.numeric_value);
            mode = BP_DMO;
            break;
        case NRF_FMO:
            xp = (size_t)((int64_t)(*bpp) + g.numeric_value);
            mode = BP_FMO;
            break;
        case NRF_AJS:
            *bpp = (size_t)((int64_t)*bpp + g.numeric_value);
            break;
        case NRF_SLA:
            *bpp = (size_t)g.numeric_value;
            break;
        case NRF_REF:
        case NRF_LRF:
        case NRF_DRF: {
            size_t n = g.numeric_length ? (size_t)g.numeric_length : (size_t)adl;
            *bpp += n;
            break;
        }
        case NRF_LDI:
        case NRF_LDN:
        case NRF_ADI:
            *bpp += g.numeric_length;
            break;
        case NRF_APA:
        case NRF_ADA:
            *bpp += (size_t)adl;
            break;
        default:
            break;
        }

        idx++;
        if (g.control_number == NRF_EOF) break;
    }
    if (rc < 0) {
        printf("[malformed group at file offset 0x%06zx - stopped]\n", it.pos);
    }
    printf("\nTotal groups: %d\n\n", idx);
}

/* Module/symbol summary (BEG..END spans with their LIB/DEF/REF/LRF/DDF/DRF/MSG groups),
 * on top of the raw group listing above - both views are printed, not one or the other,
 * per "expose everything, don't filter down to a subset." */
static void dump_nrf_modules(const uint8_t *buf, size_t len) {
    nrf_module_list_t *list;
    int i, j;

    list = nrf_scan_modules(buf, len);
    if (!list) {
        printf("=== NRF MODULES ===\n(allocation failure)\n\n");
        return;
    }

    printf("=== NRF MODULES (%d) ===\n\n", list->count);
    for (i = 0; i < list->count; i++) {
        nrf_module_t *m = &list->modules[i];
        printf("Module %d: language=%s(%u), BEG@0x%06zx", i, nrf_language_name(m->language),
               m->language, m->beg_offset);
        if (m->end_offset == (size_t)-1) {
            printf(" END=(unclosed)\n");
        } else {
            printf(" END@0x%06zx\n", m->end_offset);
        }
        for (j = 0; j < m->symbol_count; j++) {
            nrf_symbol_ref_t *s = &m->symbols[j];
            const nrf_control_info_t *info = nrf_control_lookup(s->control_number);
            printf("    %-4s %s%s\n", info ? info->name : "?", s->name, s->hidden ? " [hidden]" : "");
        }
    }
    printf("\n");

    nrf_free_module_list(list);
}

/* Reconstruction summary (PSEG/DSEG sizes, how much of the file libnrf's
 * reconstructor had to approximate). See nd500-dis for actually
 * disassembling the reconstructed PSEG bytes - nd500-dump only reports the
 * sizes/caveats here. */
static void dump_nrf_reconstruction_summary(const uint8_t *buf, size_t len) {
    nrf_reconstructed_t *r;

    r = nrf_reconstruct(buf, len);
    if (!r) {
        printf("=== NRF RECONSTRUCTION ===\n(allocation failure)\n\n");
        return;
    }

    printf("=== NRF RECONSTRUCTION SUMMARY ===\n");
    printf("Reconstructed PSEG: %zu bytes\n", r->pseg_size);
    printf("Reconstructed DSEG: %zu bytes\n", r->dseg_size);
    printf("Approximated/skipped groups: %d (unresolved refs, MIS arithmetic, LBB, ...)\n",
           r->unhandled_count);
    printf("Truncated (malformed tail): %s\n", r->truncated ? "yes" : "no");
    printf("(use nd500-dis on this file to disassemble the reconstructed PSEG)\n\n");

    nrf_free_reconstructed(r);
}

static void dump_nrf_file(const char *filename) {
    uint8_t *buf;
    size_t len;

    buf = read_whole_file(filename, &len);
    if (!buf) {
        fprintf(stderr, "Error: Cannot read '%s': %s\n", filename, strerror(errno));
        return;
    }

    printf("\nFile: %s\n", filename);
    printf("File Type:      NRF (ND Relocatable Format)\n");
    printf("Size:           %zu bytes\n", len);
    printf("========================================\n\n");

    dump_nrf_groups(buf, len);
    dump_nrf_modules(buf, len);
    dump_nrf_reconstruction_summary(buf, len);

    free(buf);
}

/* ========================================================================
 * DESC mode (auto-detected by filename) - domain/segment tree
 * ======================================================================== */

/*
 * DESCRIPTION-FILE:DESC has no fixed, documented offset for where the
 * Domain Entry and Segment Entry blocks start (the manual only says the
 * process/domain areas are "fixed size", not how big) - see desc_utils.h.
 * libdesc deliberately requires the caller to supply block-start offsets
 * rather than guess. Since this CLI has no such offset for an arbitrary
 * file, it locates the blocks itself with a HEURISTIC scan: walk the file
 * looking for byte spans that look like a plausible Domain/Segment Entry
 * name field (printable ASCII, optionally 0x27-terminated then zero
 * padded, per the confirmed byte layout), then lock onto the entry stride
 * (56 or 192 bytes) once the first plausible entry is found and keep
 * reading forward while entries keep looking plausible (including tolerating
 * all-zero "unused slot" entries as gaps, since the manual states entries
 * are unlinked rather than compacted when removed).
 *
 * THIS IS A HEURISTIC, NOT A VERIFIED OFFSET - it happens to locate the
 * real sample file's blocks correctly (domain block at 0x100, segment
 * block at 0x4000), but has not been checked against a second real DESC
 * file. It is printed as such in the output.
 */

#define DESC_SCAN_MAX_ENTRIES 4096  /* sanity bound, not a format fact */

/*
 * True if `len` bytes look like a plausible name field: every byte up to
 * an 0x27 terminator (or a plain 0x00) is printable ASCII (0x20-0x7e). An
 * all-zero field also counts (an unused/empty slot). If `require_first_byte`
 * is non-zero, a NON-empty field must start with that byte (used for
 * Segment Entry sname, which is documented to always start with '(' - see
 * DESCRIPTION-FILE-FORMAT.md section 4).
 *
 * NOTE: this does NOT require the bytes AFTER the terminator to be zero,
 * even though DESCRIPTION-FILE-FORMAT.md describes the field as
 * "zero-padded to fill the field". A real check against the sample file
 * found that's only true when the name nearly fills the field (as with
 * LINKAGE-LOAD-H02); for a much shorter name (SCRATCH-SEG-01), the bytes
 * between the terminator and the field's documented 54-byte end already
 * contain what looks like the START of the next (unverified) field
 * (SEGTYPE etc. - matches the raw bytes shown in that .md's own section 5
 * worked example, `00 00 00 00 00 01 00 1f b0 01 ...`), landing several
 * bytes earlier than the field's nominal end. Whether that is stale
 * leftover data, a documentation inaccuracy about the padding, or a
 * genuinely earlier SEGTYPE offset is unresolved - flagged here rather
 * than silently assumed either way. Since libdesc's own field reader
 * (desc_read_segment_entry) already only cares about the printable prefix
 * up to the terminator (not what follows), this heuristic now matches
 * that same, more robust behavior. */
static int looks_like_desc_name(const uint8_t *buf, int len, int require_first_byte, uint8_t first_byte) {
    int i;
    int all_zero = 1;
    int printable_len = 0;
    int close_paren_idx = -1;

    for (i = 0; i < len; i++) {
        if (buf[i] != 0) { all_zero = 0; break; }
    }
    if (all_zero) return 1;  /* unused slot - tolerated as a gap */

    /* The field must START with a printable character (or the required
     * first byte) - a field beginning with an embedded NUL followed by
     * unrelated bytes is not a name, it is just leading garbage that
     * happens to break out of the scan loop immediately below. Without
     * this check the scanner false-matched on entry SEGLINK fields (which
     * legitimately start with 0x00) 4 bytes before the real name field. */
    if (require_first_byte) {
        if (buf[0] != first_byte) return 0;
    } else {
        if (buf[0] < 0x20 || buf[0] > 0x7e) return 0;
    }

    for (i = 0; i < len; i++) {
        uint8_t b = buf[i];
        if (b == 0x27 || b == 0) break;  /* terminator or plain NUL - stop checking, matches libdesc's own reader */
        if (b < 0x20 || b > 0x7e) return 0;
        if (b == ')' && close_paren_idx < 0) close_paren_idx = i;
        printable_len++;
    }

    if (require_first_byte) {
        /* Segment SNAME is documented as "(directory:user)filename" - require
         * a closing paren with at least one character after it (the filename),
         * not just a bare "(...)" fragment. Without this, the scanner
         * false-matched on the literal text "(210319H02:FLOPPY-USER)" that
         * appears standalone in a miscellaneous-info gap area (per
         * DESCRIPTION-FILE-FORMAT.md: "gaps between blocks" hold auto-load
         * file list / monitor name info) - not a real Segment Entry at all. */
        if (close_paren_idx < 0) return 0;
        if (close_paren_idx >= printable_len - 1) return 0;
    } else {
        /* Generic (Domain Entry) case: require at least 4 printable
         * characters. A single stray printable byte inside an otherwise
         * mostly-zero 4-byte field (e.g. SEGLINK 0x00004000 contains the
         * printable byte 0x40 '@' with zeros on both sides) would otherwise
         * pass as a plausible 1-character "name" - a real domain name is
         * never that short. Without this, the scanner false-matched 2 bytes
         * into the neighboring SEGLINK field. */
        if (printable_len < 4) return 0;
    }
    return 1;
}

/*
 * Scan the file for the first offset that looks like a valid, NON-EMPTY
 * name field of the given size/shape, then walk forward at `stride` bytes
 * collecting entries for as long as they keep looking like real, non-empty
 * names. Returns the number of entries found and fills `*out_start`.
 *
 * Deliberately stops at the FIRST unused (all-zero) slot rather than
 * tolerating gaps and continuing - the real Domain/Segment Entry areas are
 * large, mostly-empty fixed tables (per DESCRIPTION-FILE-FORMAT.md, "fixed
 * size to keep new-domain-number search fast"), and a scan that tolerates
 * unlimited zero-gaps has no way to tell "still inside the real table,
 * just sparsely used" apart from "drifted past the table into unrelated
 * file content" - tried tolerating gaps first and it walked straight
 * through into the segment-entry area, misreading fragments of SNAME text
 * as bogus extra "domain" entries. Stopping at the first gap is honest
 * about the limitation (a domain/segment table with real GAPS between
 * assigned entries would only have its leading contiguous run listed) but
 * does not fabricate entries that aren't really there. */
static int desc_scan_block(const uint8_t *buf, size_t len, int name_field_offset, int name_field_size,
                            int stride, int require_first_byte, uint8_t first_byte, size_t *out_start) {
    size_t off;
    int found_start = -1;

    if ((size_t)(name_field_offset + name_field_size) > (size_t)stride) return 0;

    for (off = 0; off + (size_t)stride <= len; off++) {
        const uint8_t *name = buf + off + name_field_offset;
        int all_zero = 1;
        int i;
        for (i = 0; i < name_field_size; i++) if (name[i] != 0) { all_zero = 0; break; }
        if (all_zero) continue;  /* skip empty slots when looking for the FIRST real entry */
        if (looks_like_desc_name(name, name_field_size, require_first_byte, first_byte)) {
            found_start = (int)off;
            break;
        }
    }
    if (found_start < 0) return 0;

    *out_start = (size_t)found_start;
    int count = 0;
    off = (size_t)found_start;
    while (off + (size_t)stride <= len && count < DESC_SCAN_MAX_ENTRIES) {
        const uint8_t *name = buf + off + name_field_offset;
        int all_zero = 1;
        int i;
        for (i = 0; i < name_field_size; i++) if (name[i] != 0) { all_zero = 0; break; }
        if (all_zero) break;  /* stop at the first unused slot - see function comment */
        if (!looks_like_desc_name(name, name_field_size, require_first_byte, first_byte)) break;
        count++;
        off += (size_t)stride;
    }
    return count;
}

static void dump_desc_file(const char *filename) {
    int fd;
    struct stat st;
    uint8_t *buf;
    size_t len;
    size_t domain_start = 0, segment_start = 0;
    int domain_count, segment_count;
    int i;

    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        return;
    }
    if (fstat(fd, &st) < 0) {
        fprintf(stderr, "Error: Cannot stat '%s': %s\n", filename, strerror(errno));
        close(fd);
        return;
    }
    len = (size_t)st.st_size;
    buf = malloc(len > 0 ? len : 1);
    if (!buf || (len > 0 && read(fd, buf, len) != (ssize_t)len)) {
        fprintf(stderr, "Error: Cannot read '%s'\n", filename);
        free(buf);
        close(fd);
        return;
    }

    printf("\nFile: %s\n", filename);
    printf("File Type:      DESCRIPTION-FILE:DESC (old-format domain index)\n");
    printf("Size:           %zu bytes\n", len);
    printf("========================================\n\n");
    printf("Domain entries are addressed by index using the ND-500 Loader/Debug Monitor's\n");
    printf("own formula, position = 56*index + 256*(index div 32 + 1), and each domain's\n");
    printf("segments are reached by following the link chain rather than by scanning. The\n");
    printf("size fields hold the LAST BYTE INDEX, so a segment's .pseg file size is\n");
    printf("PLB + PSIZE + 1 and its .dseg is DLB + DSIZE + 1 - both shown below.\n\n");

    printf("=== DOMAINS AND THEIR SEGMENTS ===\n\n");
    domain_count = 0;
    segment_count = 0;
    for (i = 0; i <= DESC_MAX_DOMAIN_INDEX; i++) {
        desc_domain_entry_t d;
        desc_segment_entry_t segs[DESC_WALK_CHAIN_MAX];
        uint32_t off = DESC_DOMAIN_ENTRY_POSITION(i);
        int nsegs, j;

        if ((size_t)off + DESC_DOMAIN_ENTRY_SIZE > len) {
            break;  /* past end of file - this file holds fewer pages than the monitor's limit */
        }
        if (desc_read_domain_entry(fd, off, &d) != 0) {
            printf("  [%3d] (read error at 0x%06x)\n", i, off);
            continue;
        }
        if (d.dname[0] == '\0') {
            continue;  /* unused slot - the table is fixed-size and mostly empty by design */
        }

        domain_count++;
        printf("  [%3d] %s%s\n", i, d.dname,
               d.dname_terminated ? "" : "  [full 16 bytes, no terminator]");
        printf("        entry at 0x%06x, first segment at 0x%08x\n", off, d.seglink);
        printf("        start address 0x%08x   PSEG use 0x%08x   DSEG use 0x%08x\n",
               d.stadr, d.pbitmap, d.dbitmap);
        printf("        owner %u  childindex %u  prior %u  flags:%s%s%s\n",
               d.mother, d.childindex, DESC_DOMAIN_PRIOR(d.flagprior),
               DESC_DOMAIN_FLAG_ALTON(d.flagprior)  ? " alton"  : "",
               DESC_DOMAIN_FLAG_DINUSE(d.flagprior) ? " dinuse" : "",
               DESC_DOMAIN_FLAG_OCCUP(d.flagprior)  ? " occup"  : "");
        if (d.childindex > 0) {
            int c;
            printf("        child domains:");
            for (c = 0; c < (int)d.childindex && c < DESC_DOMAIN_CHILDDOMAINS_SIZE; c++) {
                printf(" %u", d.childdomains[c]);
            }
            printf("\n");
        }
        if (d.enableint || d.tha || d.sysenabl) {
            printf("        enableint 0x%08x  THA 0x%08x  sysenable 0x%08x\n",
                   d.enableint, d.tha, d.sysenabl);
        }

        if (d.seglink == 0) {
            printf("        (no segments)\n\n");
            continue;
        }

        nsegs = desc_walk_segment_chain(fd, &d, segs, DESC_WALK_CHAIN_MAX);
        if (nsegs < 0) {
            printf("        (malformed segment chain - unreadable entry or a repeated link)\n\n");
            continue;
        }

        for (j = 0; j < nsegs; j++) {
            const desc_segment_entry_t *s = &segs[j];
            printf("        segment %d: %s%s\n", j, s->sname,
                   s->sname_terminated ? "" : "  [full 54 bytes, no terminator]");
            printf("            PLB   %-12u  PSIZE %-12u  -> .pseg %llu bytes\n",
                   s->plb, s->psize,
                   (unsigned long long)DESC_PSEG_FILE_SIZE(s->plb, s->psize));
            printf("            DLB   %-12u  DSIZE %-12u  -> .dseg %llu bytes\n",
                   s->dlb, s->dsize,
                   (unsigned long long)DESC_DSEG_FILE_SIZE(s->dlb, s->dsize));
            /* Offsets proven, meanings not - these are the monitor's own
             * labels. Every real sample reads zero for all but DEBUGINFO,
             * so no interpretation is printed alongside them. */
            printf("            DEBUGINFO 0x%08x  DLINKDATE 0x%08x\n",
                   s->debuginfo, s->dlinkdate);
            printf("            ABSFIXAD %u  LOWLOGFIX %u  PLOLOGFIX %u  PUPLOGFIX %u\n",
                   s->absfixad, s->lowlogfix, s->plologfix, s->puplogfix);
            if (s->comsegno > 0) {
                int c;
                printf("            COMSEGNO %u", s->comsegno);
                for (c = 0; c < (int)s->comsegno && c < DESC_SEGMENT_MAX_COMMON_SEGMENTS; c++) {
                    printf("  [%d] addr %u size %u n100seg %u",
                           c, s->comsegaddr[c], s->comsegsize[c], s->n100segno[c]);
                }
                printf("\n");
            }
            if (s->logfix) {
                printf("            INDPLOG %u  INDDLOG %u\n",
                       DESC_SEGMENT_INDPLOG(s->logfix), DESC_SEGMENT_INDDLOG(s->logfix));
            }
            printf("            next link 0x%08x\n", s->seglink);
            segment_count++;
        }
        printf("\n");
    }

    if (domain_count == 0) {
        printf("  (no domain entries - every slot in this file is unused)\n\n");
    } else {
        printf("%d domain entr%s, %d segment entr%s reached through the chains.\n\n",
               domain_count, domain_count == 1 ? "y" : "ies",
               segment_count, segment_count == 1 ? "y" : "ies");
    }

    /* Cross-check: are there segment entries in the file that no domain chain
     * reaches? The scan below is a heuristic (it looks for plausible printable
     * sname fields), so a discrepancy is a prompt to look, not a defect on its
     * own. Reporting it is how an unreferenced or orphaned entry becomes
     * visible instead of being silently skipped by the chain walk. */
    {
        int scanned = desc_scan_block(buf, len, DESC_SEGMENT_SNAME_OFFSET, DESC_SEGMENT_SNAME_SIZE,
                                      DESC_SEGMENT_ENTRY_SIZE, 1, (uint8_t)'(', &segment_start);
        if (scanned > segment_count) {
            printf("NOTE: a heuristic name scan finds %d segment-shaped entr%s from file offset\n",
                   scanned, scanned == 1 ? "y" : "ies");
            printf("0x%06zx, which is more than the %d reached by following the chains. Some entries\n",
                   segment_start, segment_count);
            printf("may be unreferenced, or the scan may be matching text that is not an entry.\n\n");
        }
    }

    (void)domain_start;

    free(buf);
    close(fd);
}

/* Usage information */
void usage(const char *prog) {
    fprintf(stderr, "Usage: %s [-hsrtdaxuN] file.o\n", prog);
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -h  Show header information\n");
    fprintf(stderr, "  -s  Show symbol table\n");
    fprintf(stderr, "  -u  Show unresolved symbols only\n");
    fprintf(stderr, "  -r  Show relocation information\n");
    fprintf(stderr, "  -t  Show string table\n");
    fprintf(stderr, "  -d  Show detailed/debug information\n");
    fprintf(stderr, "  -x  Show hex dump of text and data sections\n");
    fprintf(stderr, "  -a  Show all (equivalent to -hsrt)\n");
    fprintf(stderr, "  -N  Force NRF (ND Relocatable Format) mode\n");
    fprintf(stderr, "      (auto-detected from a \".nrf\" filename extension too)\n");
    fprintf(stderr, "\nIf no options specified, shows header by default.\n");
    fprintf(stderr, "\nDESCRIPTION-FILE:DESC files are auto-detected by filename\n");
    fprintf(stderr, "(\".desc\" extension, or \"DESCRIPTION-FILE\" in the name) and\n");
    fprintf(stderr, "routed to a domain/segment listing - no flag needed.\n");
    exit(1);
}

int main(int argc, char *argv[]) {
    struct exec hdr;
    int fd;
    int opt;
    const char *filename = NULL;

    /* Parse command line options */
    while ((opt = getopt(argc, argv, "hsrtdaxuN")) != -1) {
        switch (opt) {
            case 'h': show_header = 1; break;
            case 's': show_symbols = 1; break;
            case 'u': show_unresolved = 1; break;
            case 'r': show_reloc = 1; break;
            case 't': show_strings = 1; break;
            case 'd': show_debug = 1; break;
            case 'x': show_hex = 1; break;
            case 'N': show_nrf = 1; break;
            case 'a':
                show_header = 1;
                show_symbols = 1;
                show_reloc = 1;
                show_strings = 1;
                break;
            default: usage(argv[0]);
        }
    }

    /* Get filename */
    if (optind >= argc) {
        fprintf(stderr, "Error: No input file specified\n");
        usage(argv[0]);
    }
    filename = argv[optind];

    /* Default: show header if nothing else specified */
    if (!show_header && !show_symbols && !show_reloc && !show_strings && !show_unresolved) {
        show_header = 1;
    }

    /* DESCRIPTION-FILE:DESC is auto-detected by filename and handled entirely
     * separately - it is not an a.out file at all, so none of the -hsrtdax
     * flags apply to it. */
    if (has_extension_ci(filename, ".desc") || contains_ci(filename, "DESCRIPTION-FILE")) {
        dump_desc_file(filename);
        return 0;
    }

    /* NRF mode: explicit -N, or auto-detected from a ".nrf" extension. */
    if (show_nrf || has_extension_ci(filename, ".nrf")) {
        dump_nrf_file(filename);
        return 0;
    }

    /* Open file */
    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        return 1;
    }
    
    /* Read header (stored big-endian, ND-500 target byte order) */
    {
        unsigned char hdrbuf[AOUT_EXEC_DISK_SIZE];
        if (read(fd, hdrbuf, sizeof(hdrbuf)) != (ssize_t)sizeof(hdrbuf)) {
            fprintf(stderr, "Error: Cannot read a.out header from '%s'\n", filename);
            close(fd);
            return 1;
        }
        aout_unpack_exec(hdrbuf, &hdr);
    }
    
    /* Validate magic number */
    if (N_BADMAG(hdr)) {
        fprintf(stderr, "Error: '%s' is not a valid a.out file (bad magic: 0x%04lx)\n",
                filename, (unsigned long)hdr.a_magic);
        close(fd);
        return 1;
    }
    
    /* Display file information */
    printf("\nFile: %s\n", filename);
    printf("========================================\n\n");
    
    if (show_header) dump_header(fd, &hdr);
    if (show_symbols) dump_symbols(fd, &hdr);
    if (show_unresolved) dump_unresolved_symbols(fd, &hdr);
    if (show_reloc) dump_reloc(fd, &hdr);
    if (show_strings) dump_strings(fd, &hdr);
    
    /* Show hex dump if requested */
    if (show_hex) {
        unsigned char *text_data = NULL;
        unsigned char *data_data = NULL;
        
        /* Read text section */
        if (hdr.a_text > 0) {
            text_data = malloc(hdr.a_text);
            if (text_data) {
                if (lseek(fd, N_TXTOFF(hdr), SEEK_SET) != -1) {
                    if (read(fd, text_data, hdr.a_text) == hdr.a_text) {
                        dump_hex("TEXT SECTION HEX DUMP", text_data, hdr.a_text, 0);
                    } else {
                        fprintf(stderr, "Warning: Failed to read text section\n");
                    }
                }
                free(text_data);
            }
        }
        
        /* Read data section */
        if (hdr.a_data > 0) {
            data_data = malloc(hdr.a_data);
            if (data_data) {
                if (lseek(fd, N_TXTOFF(hdr) + hdr.a_text, SEEK_SET) != -1) {
                    if (read(fd, data_data, hdr.a_data) == hdr.a_data) {
                        dump_hex("DATA SECTION HEX DUMP", data_data, hdr.a_data, hdr.a_text);
                    } else {
                        fprintf(stderr, "Warning: Failed to read data section\n");
                    }
                }
                free(data_data);
            }
        }
    }
    
    close(fd);
    return 0;
}

