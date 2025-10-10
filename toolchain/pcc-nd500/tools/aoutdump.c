/*
 * aoutdump - ND-500 a.out file inspector
 * 
 * Displays metadata from ND-500/ND-5000 object files and executables
 * Similar to 'nm', 'objdump', and 'readelf' for a.out format
 * 
 * Usage: aoutdump [-hsrtd] file.o
 *   -h  Show header information (default)
 *   -s  Show symbol table
 *   -r  Show relocation information
 *   -t  Show string table
 *   -d  Show detailed/debug information
 *   -a  Show all (equivalent to -hsrt)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include "../src/include/nd500/a.out.h"

/* Command line flags */
int show_header = 0;
int show_symbols = 0;
int show_reloc = 0;
int show_strings = 0;
int show_debug = 0;

/* Magic number names */
const char* magic_name(unsigned long magic) {
    switch(magic) {
        case OMAGIC: return "OMAGIC (0407 - old impure)";
        case NMAGIC: return "NMAGIC (0410 - read-only text)";
        case ZMAGIC: return "ZMAGIC (0413 - demand paged)";
        case IMAGIC: return "IMAGIC (0411 - ND-500 specific)";
        default: return "UNKNOWN";
    }
}

/* Symbol type names */
const char* symbol_type(unsigned char type) {
    unsigned char base_type = type & N_TYPE;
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
    
    if (type & N_EXT) strcat(buf, "|EXT");
    if (type & N_STAB) strcat(buf, "|STAB");
    
    return buf;
}

/* Display header information */
void dump_header(struct exec *hdr) {
    printf("=== A.OUT HEADER ===\n");
    printf("Magic number:   0x%04lx  %s\n", hdr->a_magic, magic_name(hdr->a_magic));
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
    struct nlist *symbols;
    char *strings;
    int nsyms, strsize;
    int i;
    
    if (hdr->a_syms == 0) {
        printf("=== SYMBOL TABLE ===\n");
        printf("(no symbols)\n\n");
        return;
    }
    
    /* Read symbol table */
    nsyms = hdr->a_syms / sizeof(struct nlist);
    symbols = malloc(hdr->a_syms);
    if (!symbols) {
        fprintf(stderr, "Error: Cannot allocate memory for symbols\n");
        return;
    }
    
    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, symbols, hdr->a_syms) != hdr->a_syms) {
        fprintf(stderr, "Error: Cannot read symbol table\n");
        free(symbols);
        return;
    }
    
    /* Read string table */
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, &strsize, sizeof(strsize)) != sizeof(strsize)) {
        fprintf(stderr, "Error: Cannot read string table size\n");
        free(symbols);
        return;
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
               symbol_type(symbols[i].n_type),
               symbols[i].n_value,
               symbols[i].n_desc);
    }
    printf("\n");
    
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

/* Display string table */
void dump_strings(int fd, struct exec *hdr) {
    char *strings;
    int strsize, pos;
    
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, &strsize, sizeof(strsize)) != sizeof(strsize)) {
        fprintf(stderr, "Error: Cannot read string table size\n");
        return;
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
    fprintf(stderr, "Usage: %s [-hsrtda] file.o\n", prog);
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -h  Show header information\n");
    fprintf(stderr, "  -s  Show symbol table\n");
    fprintf(stderr, "  -r  Show relocation information\n");
    fprintf(stderr, "  -t  Show string table\n");
    fprintf(stderr, "  -d  Show detailed/debug information\n");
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
    while ((opt = getopt(argc, argv, "hsrtda")) != -1) {
        switch (opt) {
            case 'h': show_header = 1; break;
            case 's': show_symbols = 1; break;
            case 'r': show_reloc = 1; break;
            case 't': show_strings = 1; break;
            case 'd': show_debug = 1; break;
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
    if (!show_header && !show_symbols && !show_reloc && !show_strings) {
        show_header = 1;
    }
    
    /* Open file */
    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        return 1;
    }
    
    /* Read header */
    if (read(fd, &hdr, sizeof(hdr)) != sizeof(hdr)) {
        fprintf(stderr, "Error: Cannot read a.out header from '%s'\n", filename);
        close(fd);
        return 1;
    }
    
    /* Validate magic number */
    if (N_BADMAG(hdr)) {
        fprintf(stderr, "Error: '%s' is not a valid a.out file (bad magic: 0x%04lx)\n", 
                filename, hdr.a_magic);
        close(fd);
        return 1;
    }
    
    /* Display file information */
    printf("\nFile: %s\n", filename);
    printf("========================================\n\n");
    
    if (show_header) dump_header(&hdr);
    if (show_symbols) dump_symbols(fd, &hdr);
    if (show_reloc) dump_reloc(fd, &hdr);
    if (show_strings) dump_strings(fd, &hdr);
    
    close(fd);
    return 0;
}

