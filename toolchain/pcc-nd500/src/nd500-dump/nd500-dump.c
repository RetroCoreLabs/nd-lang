/*
 * aoutdump - ND-500 a.out file inspector
 *
 * Displays metadata from ND-500/ND-5000 object files and executables
 * Similar to 'nm', 'objdump', and 'readelf' for a.out format
 *
 * Usage: nd500-dump [-hsrtdaxu] file.o
 *   -h  Show header information (default)
 *   -s  Show symbol table
 *   -u  Show unresolved symbols only
 *   -r  Show relocation information
 *   -t  Show string table
 *   -d  Show detailed/debug information
 *   -x  Show hex dump of text and data sections
 *   -a  Show all (equivalent to -hsrt)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "nd500/a.out.h"
#include "aout_utils.h"

/* Command line flags */
int show_header = 0;
int show_symbols = 0;
int show_reloc = 0;
int show_strings = 0;
int show_debug = 0;
int show_hex = 0;
int show_unresolved = 0;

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

/* Usage information */
void usage(const char *prog) {
    fprintf(stderr, "Usage: %s [-hsrtdaxu] file.o\n", prog);
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -h  Show header information\n");
    fprintf(stderr, "  -s  Show symbol table\n");
    fprintf(stderr, "  -u  Show unresolved symbols only\n");
    fprintf(stderr, "  -r  Show relocation information\n");
    fprintf(stderr, "  -t  Show string table\n");
    fprintf(stderr, "  -d  Show detailed/debug information\n");
    fprintf(stderr, "  -x  Show hex dump of text and data sections\n");
    fprintf(stderr, "  -a  Show all (equivalent to -hsrt)\n");
    fprintf(stderr, "\nIf no options specified, shows header by default.\n");
    exit(1);
}

int main(int argc, char *argv[]) {
    struct exec hdr;
    int fd;
    int opt;
    const char *filename = NULL;
    
    /* Parse command line options */
    while ((opt = getopt(argc, argv, "hsrtdaxu")) != -1) {
        switch (opt) {
            case 'h': show_header = 1; break;
            case 's': show_symbols = 1; break;
            case 'u': show_unresolved = 1; break;
            case 'r': show_reloc = 1; break;
            case 't': show_strings = 1; break;
            case 'd': show_debug = 1; break;
            case 'x': show_hex = 1; break;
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

