/*
 * nd500-dis - ND-500/ND-5000 Disassembler
 * 
 * Disassembles ND-500 machine code back to assembly with full addressing mode support
 * 
 * Usage: nd500-dis [-a] [-j] [-s offset] [-n count] file.o
 *   -a         Show addresses and hex bytes
 *   -j         Output JSON format (for automated testing)
 *   -s offset  Start disassembly at offset (hex)
 *   -n count   Disassemble count instructions
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>
#include <cjson/cJSON.h>
#include "nd500/a.out.h"
#include "nd500/dom.h"
#include "aout_utils.h"
#include "dom_utils.h"
#include "nd500_instructions.h"
#include "nd500_color.h"

/* Maximum operands per instruction */
#define MAX_OPERANDS 4

/* File type detection */
typedef enum {
    FTYPE_AOUT,     /* a.out format with header */
    FTYPE_RAW,      /* Raw binary (PSEG/DSEG) */
    FTYPE_DOM,      /* ND-500 Domain file */
    FTYPE_SEG       /* ND-500 Segment file */
} FileType;

/* Address mapping for display */
typedef struct {
    uint32_t virtual_base;   /* Base address for display (default: 0) */
    uint32_t file_offset;    /* Current offset in file */
    size_t   size;           /* Total size of segment */
} AddressMap;

/* Symbol table entry */
typedef struct {
    char *name;
    uint32_t value;
    uint8_t type;
} Symbol;

/* Global symbol table */
Symbol *symbols = NULL;
int symbol_count = 0;

/* Undefined external symbols */
Symbol *undefined_externals = NULL;
int undefined_count = 0;

/* Full symbol table (all symbols in file order for relocation lookups) */
Symbol *all_symbols = NULL;
int all_symbol_count = 0;

/* Relocation entries */
typedef struct {
    uint32_t address;      /* Address in segment being relocated */
    int symbol_index;      /* Index into symbol table */
    char *symbol_name;     /* Symbol name (if available) */
    uint8_t is_undefined;  /* 1 if symbol is undefined external */
} Relocation;

Relocation *text_relocations = NULL;
int text_reloc_count = 0;

/* Number format for display */
typedef enum {
    FMT_HEX = 0,     /* -x flag: all numbers in hexadecimal */
    FMT_OCTAL = 1,   /* -o flag: all numbers in octal */
    FMT_DECIMAL = 2  /* -d flag: all numbers in decimal */
} NumFormat;

/* Command line options */
int show_addresses = 0;
int start_offset = 0;
int start_offset_set = 0;  /* 1 if user explicitly set start offset with -s */
int instruction_count = -1;
int json_output = 0;
NumFormat num_format = FMT_HEX;  /* Default to hex */
int show_symbols = 1;  /* 1 = show symbols (default on) */
size_t max_bytes = 0;  /* 0 = no limit, otherwise max bytes to disassemble */
FILE *output_fp = NULL;  /* Output file pointer (NULL = stdout) */
AddressMap addr_map = {0, 0, 0};  /* Address mapping for display */
int selected_segment = -1;  /* DOM/SEG: -1 = all segments, >= 0 = specific segment */
int base_addr_set = 0;  /* 1 if user explicitly set base address with -b */

/* MON call lookup table - common SINTRAN III monitor calls */
typedef struct {
    uint32_t number;    /* MON number (octal value in decimal) */
    const char *octal;  /* Octal string (e.g., "3B") */
    const char *name;   /* Short name */
    const char *desc;   /* Description */
} MonCallInfo;

static const MonCallInfo mon_calls[] = {
    /* Basic I/O */
    {0x00, "0B",   "EXITT",   "Exit to monitor (terminate)"},
    {0x01, "1B",   "INBT",    "Read byte from terminal"},
    {0x02, "2B",   "OUTBT",   "Write byte to terminal"},
    {0x03, "3B",   "EXIT",    "Exit from program"},
    {0x04, "4B",   "LEAVE",   "Leave to monitor"},
    {0x05, "5B",   "WAITF",   "Wait for operator"},
    {0x06, "6B",   "TRACE",   "Trace mode control"},
    {0x07, "7B",   "ERRMON",  "Set error monitor"},
    {0x08, "10B",  "WRBK",    "Write block"},
    {0x09, "11B",  "TIME",    "Get basic time"},
    {0x0A, "12B",  "CMDBU",   "Set command buffer"},
    {0x0B, "13B",  "CIBUF",   "Clear input buffer"},
    {0x0C, "14B",  "COBUF",   "Clear output buffer"},
    {0x0D, "15B",  "BRKMD",   "Break mode control"},
    {0x0E, "16B",  "GTRM",    "Get terminal type"},
    {0x0F, "17B",  "STRM",    "Set terminal type"},
    /* File operations */
    {0x21, "41B",  "OPEN",    "Open file (sequential)"},
    {0x22, "42B",  "OPENA",   "Open file (random access)"},
    {0x23, "43B",  "CLOSE",   "Close file"},
    {0x24, "44B",  "SETPS",   "Set file position"},
    {0x25, "45B",  "GETPS",   "Get file position"},
    {0x26, "46B",  "SETBL",   "Set block size"},
    {0x27, "47B",  "GETBL",   "Get block size"},
    {0x28, "50B",  "CRALF",   "Create alphabetic file"},
    {0x29, "51B",  "DELF",    "Delete file"},
    {0x2A, "52B",  "ENTRF",   "Enter file"},
    {0x2B, "53B",  "GETF",    "Get file information"},
    {0x2C, "54B",  "SETF",    "Set file information"},
    {0x2D, "55B",  "CRBIF",   "Create binary file"},
    /* Read/Write */
    {0x4C, "114B", "TUSED",   "Get time used"},
    {0x4F, "117B", "RFILE",   "Read from file"},
    {0x50, "120B", "WFILE",   "Write to file"},
    {0x52, "122B", "RESRV",   "Reserve resource"},
    {0x53, "123B", "RELES",   "Release resource"},
    /* Current time */
    {0x4B, "113B", "CLOCK",   "Get current time"},
    {0x62, "142B", "ERMON",   "To error device"},
    {0x63, "143B", "RSIO",    "Execution info"},
    /* Memory/Segment */
    {0x67, "147B", "CAMAC",   "CAMAC function"},
    {0x6D, "155B", "GRFNC",   "Graphic function"},
    {0x71, "161B", "INSTR",   "Input string"},
    {0x75, "165B", "GETIR",   "Get interrupt registers"},
    {0x77, "167B", "ATSEG",   "Attach segment"},
    /* User functions */
    {0x78, "170B", "USR0",    "User defined 0"},
    {0x79, "171B", "USR1",    "User defined 1"},
    {0x7A, "172B", "USR2",    "User defined 2"},
    {0x7B, "173B", "USR3",    "User defined 3"},
    {0x7C, "174B", "USR4",    "User defined 4"},
    {0x7D, "175B", "USR5",    "User defined 5"},
    {0x7E, "176B", "USR6",    "User defined 6"},
    {0x7F, "177B", "USR7",    "User defined 7"},
    /* Real-time */
    {0x40, "100B", "STRTP",   "Start RT program"},
    {0x41, "101B", "DLYST",   "Delay start"},
    {0x42, "102B", "STTIM",   "Startup time"},
    {0x43, "103B", "STINT",   "Startup interval"},
    {0x44, "104B", "SUSPN",   "Suspend program"},
    {0x45, "105B", "STOPP",   "Stop RT program"},
    /* Device control */
    {0x61, "141B", "DVCTR",   "Device control"},
    {0x64, "144B", "DVFNC",   "Device function"},
    /* More I/O */
    {0x11, "21B",  "IN8BY",   "Input up to 8 bytes"},
    {0x13, "23B",  "IN8B",    "Input 8 bytes"},
    {0x16, "26B",  "GLBYT",   "Get last byte"},
    {0x18, "30B",  "ECHOM",   "Echo mode control"},
    {0x1A, "32B",  "RDBK",    "Read block"},
    {0x32, "62B",  "RMAX",    "Get max bytes in file"},
    {0x34, "64B",  "ERMSG",   "Error message"},
    {0x3B, "73B",  "SMAX",    "Set max bytes in file"},
    {0x3E, "76B",  "GFILE",   "Get file info"},
    /* Extended file ops */
    {0x90, "220B", "DOPEN",   "Direct open"},
    {0x91, "221B", "CRALF",   "Create alphabetic file"},
    {0x9D, "235B", "SCROP",   "Scratch open"},
    {0xCF, "317B", "UECOM",   "Execute command"},
    /* File info */
    {0xAD, "255B", "PIOCF",   "PIOC function"},
    {0xAE, "256B", "FNAME",   "Full file name"},
    {0xB3, "263B", "GDVTP",   "Get device type"},
    {0xB7, "267B", "TIMOT",   "Timeout"},
    /* ROBJE - Read object entry */
    {0x8D, "215B", "ROBJE",   "Read object entry"},
    /* Extended MON calls (400B range - decimal 256+) */
    {0x10A, "412B", "FSCNT",  "File as segment"},
    {0x10B, "413B", "FSCDNT", "File not as segment"},
    {0x112, "422B", "GSWSP",  "Get scratch segment"},
    {0x140, "500B", "STAPR",  "Start process"},
    {0x141, "501B", "STOPR",  "Stop process"},
    {0x142, "502B", "SWIPR",  "Switch process"},
    {0x143, "503B", "DVINST", "Input string from device"},
    {0x144, "504B", "DVOUTS", "Output string to device"},
    {0x145, "505B", "GTRAP",  "Get trap reason"},
    {0x147, "507B", "SPRPR",  "Set process priority"},
    {0x14C, "514B", "TMOUT",  "ND-500 timeout"},
    /* Extended file info */
    {0x0B2, "262B", "CPUST",  "Get system info"},
    {0x0CA, "312B", "MOINF",  "Check MON call"},
    {0x0D1, "321B", "UEADM",  "UE administrator"},
    {0, NULL, NULL, NULL}  /* Sentinel */
};

/* Look up MON call info by number */
static const MonCallInfo* lookup_mon_call(uint32_t mon_number) {
    for (int i = 0; mon_calls[i].octal != NULL; i++) {
        if (mon_calls[i].number == mon_number) {
            return &mon_calls[i];
        }
    }
    return NULL;
}

/* Format MON call comment from target address
 * Returns 1 if MON call detected, 0 otherwise
 * MON calls are calls to segment 31 (0xF8000000-0xFFFFFFFF)
 */
static int format_mon_comment(uint32_t target_addr, char *out, size_t out_size) {
    /* Check if target is in segment 31 (MON call segment) */
    uint32_t segment = target_addr >> 27;
    if (segment != 31) {
        out[0] = '\0';
        return 0;
    }

    /* Extract MON number (lower 27 bits) */
    uint32_t mon_number = target_addr & 0x07FFFFFF;

    /* Look up MON call */
    const MonCallInfo *info = lookup_mon_call(mon_number);

    if (info) {
        snprintf(out, out_size, " ; MON %s %s", info->octal, info->name);
    } else {
        /* Unknown MON call - show octal */
        snprintf(out, out_size, " ; MON %oB", mon_number);
    }

    return 1;
}

/* Find symbol by address and segment type */
Symbol *find_symbol_by_address(uint32_t address, uint8_t segment_type) {
    #ifdef DEBUG_SYMBOLS
    fprintf(stderr, "FIND: Looking for address=0x%x, segment_type=0x%x, symbol_count=%d\n",
            address, segment_type, symbol_count);
    #endif

    for (int i = 0; i < symbol_count; i++) {
        uint8_t sym_type = symbols[i].type & N_TYPE;

        #ifdef DEBUG_SYMBOLS
        fprintf(stderr, "  Check symbol[%d]: name=%s, value=0x%x, type=0x%x, sym_type=0x%x\n",
                i, symbols[i].name, symbols[i].value, symbols[i].type, sym_type);
        #endif

        /* Skip undefined symbols */
        if (sym_type == N_UNDF) {
            #ifdef DEBUG_SYMBOLS
            fprintf(stderr, "    -> SKIP: undefined\n");
            #endif
            continue;
        }

        /* If segment_type is 0, match any segment (for compatibility) */
        /* Otherwise, only match symbols in the requested segment */
        if (segment_type != 0 && sym_type != segment_type) {
            #ifdef DEBUG_SYMBOLS
            fprintf(stderr, "    -> SKIP: wrong segment (want 0x%x, got 0x%x)\n",
                    segment_type, sym_type);
            #endif
            continue;
        }

        if (symbols[i].value == address) {
            #ifdef DEBUG_SYMBOLS
            fprintf(stderr, "    -> MATCH! Returning symbol %s\n", symbols[i].name);
            #endif
            return &symbols[i];
        }
    }

    #ifdef DEBUG_SYMBOLS
    fprintf(stderr, "  No match found\n");
    #endif
    return NULL;
}

/* Find symbol by name */
Symbol *find_symbol_by_name(const char *name) {
    for (int i = 0; i < symbol_count; i++) {
        if (symbols[i].name && strcmp(symbols[i].name, name) == 0) {
            return &symbols[i];
        }
    }
    return NULL;
}

/* Format signed integer according to selected number format */
void format_signed(char *buf, size_t size, int64_t value) {
    switch (num_format) {
        case FMT_HEX:
            /* Hex is always unsigned - show two's complement for negatives */
            snprintf(buf, size, "$0x%llX", (unsigned long long)value);
            break;
        case FMT_OCTAL:
            /* Octal is always unsigned - show two's complement for negatives */
            snprintf(buf, size, "$%llo", (unsigned long long)value);
            break;
        case FMT_DECIMAL:
            /* Decimal can show negative sign */
            snprintf(buf, size, "$%lld", (long long)value);
            break;
    }
}

/* Format unsigned integer according to selected number format */
void format_unsigned(char *buf, size_t size, uint64_t value) {
    switch (num_format) {
        case FMT_HEX:
            snprintf(buf, size, "$0x%llX", (unsigned long long)value);
            break;
        case FMT_OCTAL:
            snprintf(buf, size, "$%llo", (unsigned long long)value);
            break;
        case FMT_DECIMAL:
            snprintf(buf, size, "$%llu", (unsigned long long)value);
            break;
    }
}

/* Format offset (no $ prefix, used for addressing modes like b.offset) */
void format_offset(char *buf, size_t size, int64_t value) {
    switch (num_format) {
        case FMT_HEX:
            /* Hex is always unsigned - show two's complement for negatives */
            snprintf(buf, size, "0x%llX", (unsigned long long)value);
            break;
        case FMT_OCTAL:
            /* Octal is always unsigned - show two's complement for negatives */
            snprintf(buf, size, "%llo", (unsigned long long)value);
            break;
        case FMT_DECIMAL:
            /* Decimal can show negative sign */
            snprintf(buf, size, "%lld", (long long)value);
            break;
    }
}

/* Read symbol table from file */
int read_symbols(int fd, struct exec *hdr) {
    #ifdef DEBUG_SYMBOLS
    fprintf(stderr, "read_symbols: called with fd=%d, a_syms=0x%x (%d bytes)\n",
            fd, hdr->a_syms, hdr->a_syms);
    #endif

    if (hdr->a_syms == 0) {
        #ifdef DEBUG_SYMBOLS
        fprintf(stderr, "read_symbols: NO SYMBOLS in file (a_syms=0)\n");
        #endif
        return 0;  /* No symbols */
    }
    
    /* Read symbol table */
    int nsyms = hdr->a_syms / NLIST_SIZE;  /* Use on-disk size (12 bytes) */
    struct nlist_ondisk *nlist_table = malloc(hdr->a_syms);
    if (!nlist_table) {
        fprintf(stderr, "Warning: Cannot allocate memory for symbols\n");
        return -1;
    }

    lseek(fd, N_SYMOFF(*hdr), SEEK_SET);
    if (read(fd, nlist_table, hdr->a_syms) != hdr->a_syms) {
        fprintf(stderr, "Warning: Cannot read symbol table\n");
        free(nlist_table);
        return -1;
    }
    
    /* Read string table */
    char *string_table = NULL;
    uint32_t str_size = 0;
    
    lseek(fd, N_STROFF(*hdr), SEEK_SET);
    if (read(fd, &str_size, sizeof(str_size)) == sizeof(str_size) && str_size > 4) {
        string_table = malloc(str_size);
        if (string_table) {
            lseek(fd, N_STROFF(*hdr), SEEK_SET);
            if (read(fd, string_table, str_size) != str_size) {
                free(string_table);
                string_table = NULL;
            }
        }
    }
    
    /* Build ALL symbols array (for relocation lookups) */
    all_symbols = malloc(nsyms * sizeof(Symbol));
    if (!all_symbols) {
        free(nlist_table);
        if (string_table) free(string_table);
        return -1;
    }
    
    /* Build symbol array (for display) */
    symbols = malloc(nsyms * sizeof(Symbol));
    if (!symbols) {
        free(all_symbols);
        free(nlist_table);
        if (string_table) free(string_table);
        return -1;
    }
    
    symbol_count = 0;
    all_symbol_count = 0;
    int undefc = 0;
    
    /* First pass: count undefined externals and populate all_symbols */
    for (int i = 0; i < nsyms; i++) {
        /* Get symbol name */
        char *name = NULL;
        if (string_table && nlist_table[i].n_strx > 0 &&
            nlist_table[i].n_strx < str_size) {
            name = strdup(string_table + nlist_table[i].n_strx);
        }
        
        /* Store ALL symbols in file order (for relocation index lookups) */
        all_symbols[all_symbol_count].name = name ? strdup(name) : NULL;
        all_symbols[all_symbol_count].value = nlist_table[i].n_value;
        all_symbols[all_symbol_count].type = nlist_table[i].n_type;
        all_symbol_count++;
        
        int type = nlist_table[i].n_type & N_TYPE;
        if (type == N_UNDF && (nlist_table[i].n_type & N_EXT)) {
            undefc++;
        }
        
        if (name) free(name);  /* Will re-duplicate in next pass */
    }
    
    /* Allocate undefined externals array */
    if (undefc > 0) {
        undefined_externals = malloc(undefc * sizeof(Symbol));
        if (!undefined_externals) {
            fprintf(stderr, "Warning: Cannot allocate memory for undefined symbols\n");
        }
    }
    
    /* Second pass: populate filtered symbol arrays */
    for (int i = 0; i < nsyms; i++) {
        /* Get symbol name */
        char *name = NULL;
        if (string_table && nlist_table[i].n_strx > 0 &&
            nlist_table[i].n_strx < str_size) {
            name = strdup(string_table + nlist_table[i].n_strx);
        }

        int type = nlist_table[i].n_type & N_TYPE;

        #ifdef DEBUG_SYMBOLS
        fprintf(stderr, "PASS2: symbol[%d] name=%s, n_type=0x%x, type=0x%x, N_TEXT=0x%x, N_DATA=0x%x\n",
                i, name ? name : "(null)", nlist_table[i].n_type, type, N_TEXT, N_DATA);
        #endif
        
        /* Check for undefined external */
        if (type == N_UNDF && (nlist_table[i].n_type & N_EXT)) {
            if (undefined_externals && undefined_count < undefc) {
                undefined_externals[undefined_count].name = name;
                undefined_externals[undefined_count].value = nlist_table[i].n_value;
                undefined_externals[undefined_count].type = nlist_table[i].n_type;
                undefined_count++;
            } else if (name) {
                free(name);
            }
        }
        /* Include TEXT, DATA, BSS symbols */
        else if (type == N_TEXT || type == N_DATA || type == N_BSS) {
            symbols[symbol_count].name = name;
            symbols[symbol_count].value = nlist_table[i].n_value;
            symbols[symbol_count].type = nlist_table[i].n_type;
            #ifdef DEBUG_SYMBOLS
            fprintf(stderr, "LOAD: symbol[%d] name=%s, value=0x%x, type=0x%x\n",
                    symbol_count, name, nlist_table[i].n_value, nlist_table[i].n_type);
            #endif
            symbol_count++;
        } else if (name) {
            free(name);
        }
    }
    
    free(nlist_table);
    if (string_table) free(string_table);
    
    return symbol_count;
}

/* Read relocation table and match with symbols */
int read_relocations(int fd, struct exec *hdr) {
    if (hdr->a_trsize == 0) {
        return 0;  /* No relocations */
    }
    
    int nrelocs = hdr->a_trsize / sizeof(struct relocation_info);
    struct relocation_info *reloc_table = malloc(hdr->a_trsize);
    if (!reloc_table) {
        fprintf(stderr, "Warning: Cannot allocate memory for relocations\n");
        return -1;
    }
    
    /* Read relocation table */
    lseek(fd, N_TXTOFF(*hdr) + hdr->a_text + hdr->a_data, SEEK_SET);
    if (read(fd, reloc_table, hdr->a_trsize) != hdr->a_trsize) {
        fprintf(stderr, "Warning: Cannot read relocation table\n");
        free(reloc_table);
        return -1;
    }
    
    /* Allocate relocation array */
    text_relocations = malloc(nrelocs * sizeof(Relocation));
    if (!text_relocations) {
        free(reloc_table);
        return -1;
    }
    
    /* Build simplified relocation array */
    text_reloc_count = 0;
    for (int i = 0; i < nrelocs; i++) {
        text_relocations[text_reloc_count].address = reloc_table[i].r_address;
        text_relocations[text_reloc_count].symbol_index = reloc_table[i].r_symbolnum;
        text_relocations[text_reloc_count].symbol_name = NULL;
        text_relocations[text_reloc_count].is_undefined = 0;
        
        /* If it's an external reference, find the symbol name */
        if (reloc_table[i].r_extern) {
            int sym_idx = reloc_table[i].r_symbolnum;
            
            /* Look up symbol name from all_symbols array */
            if (sym_idx >= 0 && sym_idx < all_symbol_count) {
                if (all_symbols[sym_idx].name) {
                    text_relocations[text_reloc_count].symbol_name = strdup(all_symbols[sym_idx].name);
                }
                
                /* Check if it's undefined */
                int type = all_symbols[sym_idx].type & N_TYPE;
                if (type == N_UNDF) {
                    text_relocations[text_reloc_count].is_undefined = 1;
                }
            }
        }
        
        text_reloc_count++;
    }
    
    free(reloc_table);
    return text_reloc_count;
}

/* Find relocation at a given address */
Relocation *find_relocation_at_address(uint32_t address) {
    for (int i = 0; i < text_reloc_count; i++) {
        if (text_relocations[i].address == address) {
            return &text_relocations[i];
        }
    }
    return NULL;
}

/* Check if instruction is a branch/jump/call */
int is_branch_instruction(const char *mnemonic) {
    if (!mnemonic) return 0;
    return (strncmp(mnemonic, "if", 2) == 0 ||
            strcmp(mnemonic, "go") == 0 ||
            strcmp(mnemonic, "call") == 0 ||
            strcmp(mnemonic, "callg") == 0 ||
            strncmp(mnemonic, "loop", 4) == 0);
}

/* Free symbol table */
void free_symbols(void) {
    if (symbols) {
        for (int i = 0; i < symbol_count; i++) {
            if (symbols[i].name) free(symbols[i].name);
        }
        free(symbols);
        symbols = NULL;
    }
    symbol_count = 0;
    
    if (undefined_externals) {
        for (int i = 0; i < undefined_count; i++) {
            if (undefined_externals[i].name) free(undefined_externals[i].name);
        }
        free(undefined_externals);
        undefined_externals = NULL;
    }
    undefined_count = 0;
    
    if (all_symbols) {
        for (int i = 0; i < all_symbol_count; i++) {
            if (all_symbols[i].name) free(all_symbols[i].name);
        }
        free(all_symbols);
        all_symbols = NULL;
    }
    all_symbol_count = 0;
    
    if (text_relocations) {
        for (int i = 0; i < text_reloc_count; i++) {
            if (text_relocations[i].symbol_name) free(text_relocations[i].symbol_name);
        }
        free(text_relocations);
        text_relocations = NULL;
    }
    text_reloc_count = 0;
}

/* Detect file type by reading header */
FileType detect_file_type(int fd) {
    struct exec hdr;

    /* First check for DOM/SEG file (has priority - different magic location) */
    dom_file_type_t dom_type = dom_detect_file_type(fd);
    if (dom_type == DOM_FTYPE_DOM) {
        lseek(fd, 0, SEEK_SET);
        return FTYPE_DOM;
    }
    if (dom_type == DOM_FTYPE_SEG) {
        lseek(fd, 0, SEEK_SET);
        return FTYPE_SEG;
    }

    /* Try to read a.out header */
    lseek(fd, 0, SEEK_SET);
    if (read(fd, &hdr, sizeof(hdr)) != sizeof(hdr)) {
        /* Can't read header, assume raw binary */
        lseek(fd, 0, SEEK_SET);
        return FTYPE_RAW;
    }

    /* Check for valid a.out magic */
    if (N_BADMAG(hdr)) {
        /* Not a valid a.out magic, assume raw binary */
        lseek(fd, 0, SEEK_SET);
        return FTYPE_RAW;
    }

    /* Valid a.out file */
    lseek(fd, 0, SEEK_SET);
    return FTYPE_AOUT;
}

/* Get data part size for an address code */
int get_data_part_size(uint8_t addr_code) {
    /* Short codes: no data part */
    if (addr_code < 0xC0) return 0;
    
    /* Special codes: no data part */
    if (addr_code == 0xC8) return 0;  /* ALTERNATIVE */
    if (addr_code >= 0xD0 && addr_code <= 0xD3) return 0;  /* REGISTER */
    if (addr_code >= 0xF0 && addr_code <= 0xF3) return 0;  /* DESCRIPTOR */
    
    /* Byte modes */
    if (addr_code == 0xC1 || addr_code == 0xC5 || addr_code == 0xC9 || addr_code == 0xCD ||
        (addr_code >= 0xD4 && addr_code <= 0xD7) ||
        (addr_code >= 0xE4 && addr_code <= 0xE7) ||
        (addr_code >= 0xF4 && addr_code <= 0xF7)) {
        return 1;
    }
    
    /* Halfword modes */
    if (addr_code == 0xC2 || addr_code == 0xC6 || addr_code == 0xCA || addr_code == 0xCE ||
        (addr_code >= 0xD8 && addr_code <= 0xDB) ||
        (addr_code >= 0xE8 && addr_code <= 0xEB) ||
        (addr_code >= 0xF8 && addr_code <= 0xFB)) {
        return 2;
    }
    
    /* Double mode */
    if (addr_code == 0xCC) return 8;
    
    /* Word modes (everything else in 0xC0-0xFF range) */
    return 4;
}

/* Read signed 16-bit word (BIG-ENDIAN for ND-500 target) */
int16_t read_signed_word(uint8_t *code, size_t offset) {
    uint16_t val = (code[offset] << 8) | code[offset + 1];
    return (int16_t)val;
}

/* Read signed 32-bit dword (BIG-ENDIAN for ND-500 target) */
int32_t read_signed_dword(uint8_t *code, size_t offset) {
    uint32_t val = (code[offset] << 24) | (code[offset + 1] << 16) |
                   (code[offset + 2] << 8) | code[offset + 3];
    return (int32_t)val;
}

/* Read unsigned 16-bit word (BIG-ENDIAN for ND-500 target) */
uint16_t read_word(uint8_t *code, size_t offset) {
    return (code[offset] << 8) | code[offset + 1];
}

/* Read unsigned 32-bit dword (BIG-ENDIAN for ND-500 target) */
uint32_t read_dword(uint8_t *code, size_t offset) {
    return (code[offset] << 24) | (code[offset + 1] << 16) |
           (code[offset + 2] << 8) | code[offset + 3];
}

/* Decode addressing mode - returns data part size consumed */
int decode_addressing_mode(uint8_t addr_code, uint8_t *code, size_t offset, 
                          size_t code_size, char *output, size_t out_size) {
    int reg = (addr_code & 0x03) + 1;
    int data_size = get_data_part_size(addr_code);
    
    /* Check if we have enough bytes */
    if (offset + data_size > code_size) {
        snprintf(output, out_size, "[INCOMPLETE:0x%02X]", addr_code);
        return 0;
    }
    
    /* Classify by bits 7-6 */
    int mode_class = (addr_code >> 6) & 0x03;
    
    /* SHORT CODES (0x00-0xBF) */
    if (mode_class == 0) {  /* 0x00-0x3F: Constant short */
        char val[32];
        format_signed(val, sizeof(val), addr_code & 0x3F);
        snprintf(output, out_size, "%s", val);
        return 0;
    }
    if (mode_class == 1) {  /* 0x40-0x7F: Local short */
        char off[32];
        format_offset(off, sizeof(off), (addr_code & 0x3F) * 4);
        snprintf(output, out_size, "b.%s", off);
        return 0;
    }
    if (mode_class == 2) {  /* 0x80-0xBF: Record short */
        char off[32];
        format_offset(off, sizeof(off), (addr_code & 0x3F) * 4);
        snprintf(output, out_size, "r.%s", off);
        return 0;
    }
    
    /* FULL CODES (0xC0-0xFF) */
    
    /* Register mode */
    if (addr_code >= 0xD0 && addr_code <= 0xD3) {
        snprintf(output, out_size, "r%d", reg);
        return 0;
    }
    
    /* Alternative/Descriptor (should be handled as prefix, but show anyway) */
    if (addr_code == 0xC8) {
        snprintf(output, out_size, "ALT");
        return 0;
    }
    if (addr_code >= 0xF0 && addr_code <= 0xF3) {
        snprintf(output, out_size, "DESC(r%d)", reg);
        return 0;
    }
    
    /* LOCAL modes */
    if (addr_code == 0xC1) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "b.%s", off);
        return 1;
    }
    if (addr_code == 0xC2) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "b.%s", off);
        return 2;
    }
    if (addr_code == 0xC3) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "b.%s", off);
        return 4;
    }
    
    /* LOCAL POST-INDEXED */
    if (addr_code >= 0xD4 && addr_code <= 0xD7) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "b.%s+", off);
        return 1;
    }
    if (addr_code >= 0xD8 && addr_code <= 0xDB) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "b.%s+", off);
        return 2;
    }
    if (addr_code >= 0xDC && addr_code <= 0xDF) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "b.%s+", off);
        return 4;
    }

    /* LOCAL INDIRECT */
    if (addr_code == 0xC5) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "@b.%s", off);
        return 1;
    }
    if (addr_code == 0xC6) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "@b.%s", off);
        return 2;
    }
    if (addr_code == 0xC7) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "@b.%s", off);
        return 4;
    }

    /* LOCAL INDIRECT POST-INDEXED */
    if (addr_code >= 0xE4 && addr_code <= 0xE7) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "@b.%s+", off);
        return 1;
    }
    if (addr_code >= 0xE8 && addr_code <= 0xEB) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "@b.%s+", off);
        return 2;
    }
    if (addr_code >= 0xEC && addr_code <= 0xEF) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "@b.%s+", off);
        return 4;
    }
    
    /* RECORD modes */
    if (addr_code == 0xC9) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "r.%s", off);
        return 1;
    }
    if (addr_code == 0xCA) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "r.%s", off);
        return 2;
    }
    if (addr_code == 0xCB) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "r.%s", off);
        return 4;
    }

    /* PRE-INDEXED */
    if (addr_code >= 0xF4 && addr_code <= 0xF7) {
        char off[32];
        format_offset(off, sizeof(off), (int8_t)code[offset]);
        snprintf(output, out_size, "r%d.(%s)", reg, off);
        return 1;
    }
    if (addr_code >= 0xF8 && addr_code <= 0xFB) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_word(code, offset));
        snprintf(output, out_size, "r%d.(%s)", reg, off);
        return 2;
    }
    if (addr_code >= 0xFC && addr_code <= 0xFF) {
        char off[32];
        format_offset(off, sizeof(off), read_signed_dword(code, offset));
        snprintf(output, out_size, "r%d.(%s)", reg, off);
        return 4;
    }

    /* ABSOLUTE */
    if (addr_code == 0xC4) {
        char val[32];
        format_unsigned(val, sizeof(val), read_dword(code, offset));
        snprintf(output, out_size, "%s", val);
        return 4;
    }

    /* ABSOLUTE POST-INDEXED */
    if (addr_code >= 0xE0 && addr_code <= 0xE3) {
        char val[32];
        format_unsigned(val, sizeof(val), read_dword(code, offset));
        snprintf(output, out_size, "%s+", val);
        return 4;
    }

    /* CONSTANT modes */
    if (addr_code == 0xCD) {
        char val[32];
        format_unsigned(val, sizeof(val), code[offset]);
        snprintf(output, out_size, "%s", val);
        return 1;
    }
    if (addr_code == 0xCE) {
        char val[32];
        format_unsigned(val, sizeof(val), read_word(code, offset));
        snprintf(output, out_size, "%s", val);
        return 2;
    }
    if (addr_code == 0xCF) {
        char val[32];
        format_unsigned(val, sizeof(val), read_dword(code, offset));
        snprintf(output, out_size, "%s", val);
        return 4;
    }
    if (addr_code == 0xCC) {
        snprintf(output, out_size, "$<double>");
        return 8;
    }
    
    /* Unknown */
    snprintf(output, out_size, "[UNKNOWN:0x%02X]", addr_code);
    return 0;
}

/* Lookup instruction by opcode - prefer lower variant numbers */
const struct nd500_instruction *lookup_instruction(uint16_t opcode) {
    const struct nd500_instruction *best_match = NULL;
    int best_variant = 999;
    
    /* Find all matches, prefer instruction with lowest variant */
    for (int i = 0; i < ND500_INSTRUCTION_COUNT; i++) {
        if (nd500_instructions[i].opcode == opcode) {
            if (nd500_instructions[i].variants < best_variant) {
                best_match = &nd500_instructions[i];
                best_variant = nd500_instructions[i].variants;
            }
        }
    }
    
    return best_match;
}

/* Determine data type prefix from variant and prefix string */
const char* get_data_type_prefix(const struct nd500_instruction *instr) {
    /* Parse what data types are available (assembler uses D_BI, D_BY, etc.) */
    int has_bi = (strstr(instr->prefixes, "D_BI") != NULL || strstr(instr->prefixes, "bi") != NULL);
    int has_by = (strstr(instr->prefixes, "D_BY") != NULL || strstr(instr->prefixes, "by") != NULL);
    int has_h = (strstr(instr->prefixes, "D_H") != NULL || strstr(instr->prefixes, "h") != NULL);
    int has_w = (strstr(instr->prefixes, "D_W") != NULL || strstr(instr->prefixes, "w") != NULL);
    int has_f = (strstr(instr->prefixes, "D_F") != NULL || strstr(instr->prefixes, "f") != NULL);
    int has_d = (strstr(instr->prefixes, "D_D") != NULL || strstr(instr->prefixes, "d") != NULL);
    
    /* Count data types */
    int type_count = has_bi + has_by + has_h + has_w + has_f + has_d;
    if (type_count == 0) return "";
    
    /* Variant maps to data type */
    int variant = instr->variants;
    
    /* Build type list and index into it */
    int type_idx = 0;
    if (has_bi && variant == type_idx++) return "bi";
    if (has_by && variant == type_idx++) return "by";
    if (has_h && variant == type_idx++) return "h";
    if (has_w && variant == type_idx++) return "w";
    if (has_f && variant == type_idx++) return "f";
    if (has_d && variant == type_idx++) return "d";
    
    return "";
}

/* Build mnemonic string with prefix and register */
/* Fix spacing in conditional branch mnemonics (if>=go → if >= go) */
void fix_branch_spacing(char *mnemonic, size_t size) {
    /* Check if this is a conditional branch (starts with "if") */
    if (strncmp(mnemonic, "if", 2) != 0) {
        return;  /* Not a conditional branch */
    }

    /* Find comparison operator and "go" */
    char *go_pos = strstr(mnemonic, "go");
    if (!go_pos) return;

    /* Insert spaces: "if>=go" → "if >= go" */
    char temp[64];
    strncpy(temp, mnemonic, sizeof(temp) - 1);
    temp[sizeof(temp) - 1] = '\0';

    /* Extract condition part between "if" and "go" */
    size_t cond_len = go_pos - (mnemonic + 2);
    char condition[16];
    strncpy(condition, mnemonic + 2, cond_len);
    condition[cond_len] = '\0';

    /* Rebuild with spaces: "if <condition> go" */
    snprintf(mnemonic, size, "if %s go", condition);
}

void build_mnemonic_string(char *output, size_t size,
                          const struct nd500_instruction *instr,
                          uint16_t opcode) {
    /* Check for register variant (R_N in assembler constants, r1-4 in readable format) */
    int has_reg_variant = (strstr(instr->prefixes, "R_N") != NULL ||
                          strstr(instr->prefixes, "r1-4") != NULL);
    const char *data_type = get_data_type_prefix(instr);

    if (has_reg_variant) {
        /* Extract register from opcode bits 1-0 */
        int reg = (opcode & 0x03) + 1;

        if (data_type[0]) {
            /* Has both data type and register: "w1 :=" */
            snprintf(output, size, "%s%d %s", data_type, reg, instr->mnemonic);
        } else {
            /* Just register: "r1" (for register-only instructions) */
            snprintf(output, size, "%s", instr->mnemonic);
        }
    } else {
        /* No register variant */
        if (data_type[0]) {
            /* Just data type: "w move" */
            snprintf(output, size, "%s %s", data_type, instr->mnemonic);
        } else {
            /* Plain mnemonic: "ret" */
            snprintf(output, size, "%s", instr->mnemonic);
        }
    }

    /* Fix spacing for conditional branches (if>=go → if >= go) */
    fix_branch_spacing(output, size);
}

/* Disassemble one instruction - returns bytes consumed */
int disassemble_instruction(uint8_t *code, size_t code_size, size_t start_offset) {
    size_t offset = start_offset;
    char mnemonic[64] = "";
    char operands_str[256] = "";
    char hex_bytes[128] = "";
    
    /* Check minimum size */
    if (offset >= code_size) return 0;
    
    /* === STEP 1: READ OPCODE === */
    uint16_t opcode;
    uint8_t first_byte = code[offset];
    
    /* ===================================================================
     * CRITICAL: Big-endian byte order for ND-500 target
     * ===================================================================
     * ND-500 CPU: Big-endian
     * Binary files: Big-endian (for ND-500 target)
     * Host machine: Little-endian (x86), but we READ big-endian data
     *
     * OPCODE FORMAT (ND-500 big-endian):
     *   1-byte opcodes: 0x00-0xFB (first byte < 0xFC)
     *   2-byte opcodes: 0xFC00-0xFFFF (first byte >= 0xFC)
     *
     * IN MEMORY (big-endian file):
     *   2-byte opcode 0xFDBB: [FD][BB] (high byte first)
     *   1-byte opcode 0xBB:   [BB] (single byte)
     *
     * DETECTION:
     *   Check FIRST byte: if >= 0xFC, it's a 2-byte opcode
     *   Otherwise, it's a 1-byte opcode
     * ===================================================================
     */
    int is_long_opcode = 0;
    if (offset + 1 < code_size) {
        is_long_opcode = (first_byte >= 0xFC);  /* Check FIRST byte for big-endian */
    }

    if (is_long_opcode) {
        /* Long opcode (2 bytes) - read big-endian */
        opcode = (code[offset] << 8) | code[offset + 1];  /* Big-endian: high byte first */
        if (show_addresses) {
            uint32_t display_addr = addr_map.virtual_base + offset;
            if (num_format == FMT_OCTAL) {
                sprintf(hex_bytes, "%08o: %03o %03o ", display_addr, code[offset], code[offset + 1]);
            } else {
                sprintf(hex_bytes, "%08X: %02X %02X ", display_addr, code[offset], code[offset + 1]);
            }
        }
        offset += 2;
    } else {
        /* Short opcode (1 byte) */
        opcode = first_byte;
        if (show_addresses) {
            uint32_t display_addr = addr_map.virtual_base + offset;
            if (num_format == FMT_OCTAL) {
                sprintf(hex_bytes, "%08o: %03o ", display_addr, first_byte);
            } else {
                sprintf(hex_bytes, "%08X: %02X ", display_addr, first_byte);
            }
        }
        offset += 1;
    }
    
    /* === STEP 2: LOOKUP INSTRUCTION === */
    const struct nd500_instruction *instr = lookup_instruction(opcode);
    if (!instr) {
        if (show_addresses) {
            fprintf(output_fp, "%-24s", hex_bytes);
        }
        fprintf(output_fp, "        ??? ; opcode 0x%04X\n", opcode);
        return offset - start_offset;
    }
    
    /* === STEP 3: BUILD MNEMONIC === */
    build_mnemonic_string(mnemonic, sizeof(mnemonic), instr, opcode);
    
    /* === STEP 4: DECODE OPERANDS === */
    int num_operands = instr->operands;
    int arg_count = 0;  /* For variable operand instructions (CALL, CALLG, POLY) */
    uint8_t arg_count_addr_code = 0;  /* Save address code for operand 1 */
    size_t arg_count_offset = 0;  /* Save offset of operand 1 data */
    int arg_count_data_size = 0;  /* Save data size of operand 1 */
    int is_var_op_instr = instr->has_variable_operands;  /* Use metadata, not hardcoded strcmp */
    
    for (int i = 0; i < num_operands; i++) {
        if (offset >= code_size) {
            strcat(operands_str, "[TRUNCATED]");
            break;
        }
        
        char operand[64] = "";
        int data_size = 0;  /* Track data size for this operand */
        
        /* Check if THIS SPECIFIC operand is DIRECT (check bit i in bitmask) */
        int is_direct_operand = (instr->direct_operand_mask & (1 << i)) != 0;
        
        if (is_direct_operand) {
            /* DIRECT operand: no address code, just raw bytes */
            /* Size determination:
               - CALL, INIT, ENTM, ENTF: operand 0 is always 4 bytes (word address)
               - Branch instructions (GO, IF*GO): variant determines size (0=byte, 1=half, 2=word)
               - Other direct operands: use variant */
            
            int disp_size;
            if (strcmp(instr->mnemonic, "call") == 0 || 
                strcmp(instr->mnemonic, "callg") == 0 ||
                strcmp(instr->mnemonic, "init") == 0 ||
                strcmp(instr->mnemonic, "entm") == 0 ||
                strcmp(instr->mnemonic, "entf") == 0) {
                /* These always use 4-byte absolute addresses for operand 0 */
                disp_size = 4;
            } else if (instr->variants == 2) {
                disp_size = 4;  /* Word */
            } else if (instr->variants == 1) {
                disp_size = 2;  /* Halfword */
            } else {
                disp_size = 1;  /* Byte */
            }
            
            if (disp_size == 4 && offset + 3 < code_size) {
                /* Word displacement */
                int32_t disp = read_signed_dword(code, offset);
                
                /* For branch instructions, calculate target and check for symbol */
                if (show_symbols && (strncmp(instr->mnemonic, "if", 2) == 0 ||
                    strcmp(instr->mnemonic, "go") == 0 || strncmp(instr->mnemonic, "loop", 4) == 0)) {
                    uint32_t target = start_offset + disp;
                    Symbol *target_sym = find_symbol_by_address(target, N_TEXT);
                    if (target_sym && target_sym->name) {
                        char val[32];
                        format_signed(val, sizeof(val), disp);
                        snprintf(operand, sizeof(operand), "%s  ; %s", target_sym->name, val);
                    } else {
                        format_signed(operand, sizeof(operand), disp);
                    }
                } else {
                    format_signed(operand, sizeof(operand), disp);
                }

                if (show_addresses) {
                    if (num_format == FMT_OCTAL) {
                        sprintf(hex_bytes + strlen(hex_bytes), "%03o %03o %03o %03o ",
                                code[offset], code[offset + 1], code[offset + 2], code[offset + 3]);
                    } else {
                        sprintf(hex_bytes + strlen(hex_bytes), "%02X %02X %02X %02X ",
                                code[offset], code[offset + 1], code[offset + 2], code[offset + 3]);
                    }
                }
                data_size = 4;
                offset += 4;
            } else if (instr->variants == 1 && offset + 1 < code_size) {
                /* Halfword displacement */
                int16_t disp = read_signed_word(code, offset);

                /* For branch instructions, calculate target and check for symbol */
                if (show_symbols && (strncmp(instr->mnemonic, "if", 2) == 0 ||
                    strcmp(instr->mnemonic, "go") == 0 || strncmp(instr->mnemonic, "loop", 4) == 0)) {
                    uint32_t target = start_offset + disp;
                    Symbol *target_sym = find_symbol_by_address(target, N_TEXT);
                    if (target_sym && target_sym->name) {
                        char val[32];
                        format_signed(val, sizeof(val), disp);
                        snprintf(operand, sizeof(operand), "%s  ; %s", target_sym->name, val);
                    } else {
                        format_signed(operand, sizeof(operand), disp);
                    }
                } else {
                    format_signed(operand, sizeof(operand), disp);
                }

                if (show_addresses) {
                    if (num_format == FMT_OCTAL) {
                        sprintf(hex_bytes + strlen(hex_bytes), "%03o %03o ",
                                code[offset], code[offset + 1]);
                    } else {
                        sprintf(hex_bytes + strlen(hex_bytes), "%02X %02X ",
                                code[offset], code[offset + 1]);
                    }
                }
                data_size = 2;
                offset += 2;
            } else if (offset < code_size) {
                /* Byte displacement */
                int8_t disp = (int8_t)code[offset];

                /* For branch instructions, calculate target and check for symbol */
                if (show_symbols && (strncmp(instr->mnemonic, "if", 2) == 0 ||
                    strcmp(instr->mnemonic, "go") == 0 || strncmp(instr->mnemonic, "loop", 4) == 0)) {
                    uint32_t target = start_offset + disp;
                    Symbol *target_sym = find_symbol_by_address(target, N_TEXT);
                    if (target_sym && target_sym->name) {
                        char val[32];
                        format_signed(val, sizeof(val), disp);
                        snprintf(operand, sizeof(operand), "%s  ; %s", target_sym->name, val);
                    } else {
                        format_signed(operand, sizeof(operand), disp);
                    }
                } else {
                    format_signed(operand, sizeof(operand), disp);
                }

                if (show_addresses) {
                    if (num_format == FMT_OCTAL) {
                        sprintf(hex_bytes + strlen(hex_bytes), "%03o ", code[offset]);
                    } else {
                        sprintf(hex_bytes + strlen(hex_bytes), "%02X ", code[offset]);
                    }
                }
                data_size = 1;
                offset += 1;
            } else {
                strcpy(operand, "[INCOMPLETE]");
                data_size = 0;
            }
        } else {
            /* GENERAL operand: standard address code + data part */
            
            /* Handle prefix bytes (ALT, DESC) */
            char op_prefix[32] = "";
            while (offset < code_size) {
                uint8_t byte = code[offset];
                if (byte == 0xC8) {  /* ALT */
                    strcat(op_prefix, "ALT ");
                    if (show_addresses) {
                        if (num_format == FMT_OCTAL) {
                            sprintf(hex_bytes + strlen(hex_bytes), "%03o ", byte);
                        } else {
                            sprintf(hex_bytes + strlen(hex_bytes), "%02X ", byte);
                        }
                    }
                    offset++;
                } else if (byte >= 0xF0 && byte <= 0xF3) {  /* DESC */
                    int desc_reg = (byte & 0x03) + 1;
                    char desc[16];
                    sprintf(desc, "DESC(r%d) ", desc_reg);
                    strcat(op_prefix, desc);
                    if (show_addresses) {
                        if (num_format == FMT_OCTAL) {
                            sprintf(hex_bytes + strlen(hex_bytes), "%03o ", byte);
                        } else {
                            sprintf(hex_bytes + strlen(hex_bytes), "%02X ", byte);
                        }
                    }
                    offset++;
                } else {
                    break;  /* Not a prefix */
                }
            }

            /* Read address code */
            if (offset >= code_size) {
                strcat(operands_str, "[NO_ADDR_CODE]");
                break;
            }
            uint8_t addr_code = code[offset];

            /* Save for variable operand instructions (arg count in operand 1) */
            if (is_var_op_instr && i == 1) {
                arg_count_addr_code = addr_code;
                arg_count_offset = offset + 1;  /* After address code byte */
            }
            if (show_addresses) {
                if (num_format == FMT_OCTAL) {
                    sprintf(hex_bytes + strlen(hex_bytes), "%03o ", addr_code);
                } else {
                    sprintf(hex_bytes + strlen(hex_bytes), "%02X ", addr_code);
                }
            }
            offset++;

            /* Decode addressing mode */
            data_size = decode_addressing_mode(addr_code, code, offset, code_size,
                                              operand, sizeof(operand));

            /* Save data size for variable operand instructions (arg count in operand 1) */
            if (is_var_op_instr && i == 1) {
                arg_count_data_size = data_size;
            }

            /* Show data bytes */
            if (show_addresses && data_size > 0) {
                for (int j = 0; j < data_size && j < 8; j++) {
                    if (offset + j < code_size) {
                        if (num_format == FMT_OCTAL) {
                            sprintf(hex_bytes + strlen(hex_bytes), "%03o ", code[offset + j]);
                        } else {
                            sprintf(hex_bytes + strlen(hex_bytes), "%02X ", code[offset + j]);
                        }
                    }
                }
            }
            
            offset += data_size;
            
            /* Add prefix to operand string */
            if (op_prefix[0]) {
                char prefixed[96];
                snprintf(prefixed, sizeof(prefixed), "%s%s", op_prefix, operand);
                strcpy(operand, prefixed);
            }
        }
        
        /* Build operands string */
        if (i > 0) strcat(operands_str, ",");
        strcat(operands_str, operand);
        
        /* SPECIAL HANDLING FOR VARIABLE OPERAND INSTRUCTIONS (CALL/CALLG/POLY):
           After operand 1 (arg count), extract the count and add that many more operands to decode */
        if (is_var_op_instr && i == 1) {
            /* Operand 1 should be argument count - extract the value */
            /* For short constant (0x00-0x3F): value is in lower 6 bits */
            /* For constant byte (0xCD + byte): read the byte */
            if (arg_count_addr_code < 0x40) {
                /* Short constant */
                arg_count = arg_count_addr_code & 0x3F;
            } else if (arg_count_addr_code == 0xCD && arg_count_data_size == 1 && 
                       arg_count_offset < code_size) {
                /* Constant byte */
                arg_count = code[arg_count_offset];
            } else {
                /* Other addressing mode - can't determine count statically */
                arg_count = 0;  /* Will show as unknown */
            }
            /* Add argument operands to decode */
            num_operands += arg_count;
        }
    }
    
    /* === STEP 5: CHECK FOR RELOCATIONS/UNRESOLVED EXTERNALS AND BRANCH TARGETS === */
    char reloc_comment[256] = "";

    /* Check if there's a relocation within this instruction's range */
    Relocation *reloc = NULL;
    for (uint32_t check_addr = start_offset; check_addr < offset; check_addr++) {
        reloc = find_relocation_at_address(check_addr);
        if (reloc && reloc->symbol_name) {
            if (reloc->is_undefined) {
                snprintf(reloc_comment, sizeof(reloc_comment), "  ; %s (UNRESOLVED)", reloc->symbol_name);
            } else {
                snprintf(reloc_comment, sizeof(reloc_comment), "  ; -> %s", reloc->symbol_name);
            }
            break;  /* Only show first relocation */
        }
    }

    /* For CALL/BRANCH instructions without relocations, try to resolve target symbols */
    if (!reloc && show_symbols && instr && is_branch_instruction(instr->mnemonic)) {
        /* Calculate target address for direct operands */
        uint32_t target = 0;
        int found_target = 0;

        /* Check if first operand is a direct operand (branch displacement or call address) */
        int is_direct = (instr->direct_operand_mask & 1) != 0;

        if (is_direct && num_operands > 0) {
            /* Determine if this is PC-relative (branch) or absolute (call) */
            int is_pc_relative = (strcmp(instr->mnemonic, "call") != 0 &&
                                strcmp(instr->mnemonic, "callg") != 0);

            if (is_pc_relative) {
                /* PC-relative: target = current_pc + instruction_length + displacement */
                /* Displacement is already in operands_str, but we need to calculate from raw bytes */
                int32_t disp = 0;
                /* Get displacement from the direct operand we already processed */
                /* Look at variant to determine size */
                int disp_size = (instr->variants == 2) ? 4 : ((instr->variants == 1) ? 2 : 1);

                /* Read displacement from code starting after opcode */
                size_t disp_offset = start_offset + (is_long_opcode ? 2 : 1);
                if (disp_size == 4 && disp_offset + 3 < code_size) {
                    disp = read_signed_dword(code, disp_offset);
                    found_target = 1;
                } else if (disp_size == 2 && disp_offset + 1 < code_size) {
                    disp = read_signed_word(code, disp_offset);
                    found_target = 1;
                } else if (disp_size == 1 && disp_offset < code_size) {
                    disp = (int8_t)code[disp_offset];
                    found_target = 1;
                }

                if (found_target) {
                    /* Calculate PC-relative target */
                    target = (uint32_t)((int32_t)start_offset + (int32_t)(offset - start_offset) + disp);
                }
            } else {
                /* Absolute address (call): target is in first operand */
                /* Read absolute address from code starting after opcode */
                size_t addr_offset = start_offset + (is_long_opcode ? 2 : 1);
                if (addr_offset + 3 < code_size) {
                    target = read_dword(code, addr_offset);
                    found_target = 1;
                }
            }

            /* Look up symbol at target address */
            if (found_target) {
                Symbol *target_sym = find_symbol_by_address(target, N_TEXT);
                if (target_sym && target_sym->name && !reloc_comment[0]) {
                    snprintf(reloc_comment, sizeof(reloc_comment), "  ; -> <%s>", target_sym->name);
                }
                /* Check for MON call (call to segment 31) */
                if (!reloc_comment[0] && !is_pc_relative) {
                    char mon_comment[64];
                    if (format_mon_comment(target, mon_comment, sizeof(mon_comment))) {
                        snprintf(reloc_comment, sizeof(reloc_comment), "%s", mon_comment);
                    }
                }
            }
        }
    }

    /* === STEP 6: PRINT INSTRUCTION WITH COLORS === */
    /* Determine instruction color (branch=red, regular=green) */
    const char *instr_color = instr && is_branch_instruction(instr->mnemonic) ?
                              color_branch() : color_instr();

    /* Print address and hex bytes */
    if (show_addresses) {
        /* Parse hex_bytes to separate address from bytes */
        /* Format is "00000000: XX XX XX " */
        char *colon = strchr(hex_bytes, ':');
        if (colon) {
            *colon = '\0';  /* Temporarily split */
            fprintf(output_fp, "%s%s:%s %s%s%s",
                   color_address(), hex_bytes, color_reset(),
                   color_bytes(), colon + 2, color_reset());  /* +2 skips ": " */
            *colon = ':';  /* Restore */
            /* Add padding */
            size_t hex_len = strlen(hex_bytes + (colon - hex_bytes + 2));
            if (hex_len < 40) {
                fprintf(output_fp, "%-*s", (int)(40 - (colon - hex_bytes + 2) - hex_len), "");
            }
        } else {
            fprintf(output_fp, "%-40s", hex_bytes);
        }
    }

    /* Print mnemonic with color */
    if (operands_str[0]) {
        fprintf(output_fp, "%s%-12s%s %s%s%s",
               instr_color, mnemonic, color_reset(),
               color_oper(), operands_str, color_reset());
    } else {
        fprintf(output_fp, "%s%s%s", instr_color, mnemonic, color_reset());
    }

    /* Print relocation/branch target comment with color */
    if (reloc_comment[0]) {
        /* Check if it's UNRESOLVED or a symbol reference */
        if (strstr(reloc_comment, "UNRESOLVED")) {
            /* Show UNRESOLVED in red */
            char *unresolved_pos = strstr(reloc_comment, " (UNRESOLVED)");
            if (unresolved_pos) {
                *unresolved_pos = '\0';
                fprintf(output_fp, " %s%s%s %s(UNRESOLVED)%s",
                       color_comment(), reloc_comment + 5, color_reset(),  /* +5 skips "  ; " */
                       color_branch(), color_reset());
                *unresolved_pos = ' ';
            } else {
                fprintf(output_fp, "%s%s%s", color_comment(), reloc_comment, color_reset());
            }
        } else if (strstr(reloc_comment, "->")) {
            /* Symbol reference - use meta color */
            fprintf(output_fp, "%s%s%s", color_meta(), reloc_comment, color_reset());
        } else {
            /* Regular comment */
            fprintf(output_fp, "%s%s%s", color_comment(), reloc_comment, color_reset());
        }
    }

    fprintf(output_fp, "\n");

    return offset - start_offset;
}

/* Disassemble segment in JSON format */
void disassemble_segment_json(uint8_t *code, size_t code_size, size_t start, size_t length) {
    cJSON *root = cJSON_CreateObject();
    cJSON *instructions = cJSON_CreateArray();
    
    size_t offset = start;
    size_t end = start + length;
    int count = 0;
    
    while (offset < end && offset < code_size) {
        if (instruction_count > 0 && count >= instruction_count) break;
        
        size_t start_offset = offset;
        
        /* Read opcode */
        uint16_t opcode;
        int opcode_len;
        
        /* Big-endian opcode reading for ND-500 target (see detailed comment in disassemble_segment) */
        int is_long_opcode = 0;
        uint8_t first_byte = code[offset];
        if (offset + 1 < code_size) {
            is_long_opcode = (first_byte >= 0xFC);  /* Check FIRST byte for big-endian */
        }

        if (is_long_opcode) {
            opcode = (code[offset] << 8) | code[offset + 1];  /* Big-endian: high byte first */
            opcode_len = 2;
        } else {
            opcode = code[offset];
            opcode_len = 1;
        }
        offset += opcode_len;
        
        /* Lookup instruction */
        const struct nd500_instruction *instr = lookup_instruction(opcode);
        if (!instr) {
            offset++;
            continue;
        }
        
        /* Build mnemonic */
        char mnemonic[64];
        build_mnemonic_string(mnemonic, sizeof(mnemonic), instr, opcode);
        
        /* Create JSON object for this instruction */
        cJSON *inst_obj = cJSON_CreateObject();
        cJSON_AddNumberToObject(inst_obj, "address", start_offset);
        cJSON_AddNumberToObject(inst_obj, "opcode", opcode);
        cJSON_AddStringToObject(inst_obj, "mnemonic", instr->mnemonic);
        cJSON_AddStringToObject(inst_obj, "full_mnemonic", mnemonic);
        cJSON_AddNumberToObject(inst_obj, "opcode_length", opcode_len);
        cJSON_AddNumberToObject(inst_obj, "operand_count", instr->operands);
        
        /* Decode operands */
        cJSON *operands_array = cJSON_CreateArray();
        for (int i = 0; i < instr->operands; i++) {
            if (offset >= code_size) break;
            
            uint8_t addr_code = code[offset++];
            cJSON *op_obj = cJSON_CreateObject();
            cJSON_AddNumberToObject(op_obj, "address_code", addr_code);
            
            /* Decode addressing mode */
            char operand[128];
            int operand_bytes = decode_addressing_mode(addr_code, code, offset, code_size, operand, sizeof(operand));
            offset += operand_bytes;
            cJSON_AddStringToObject(op_obj, "text", operand);
            cJSON_AddNumberToObject(op_obj, "bytes", operand_bytes);
            
            cJSON_AddItemToArray(operands_array, op_obj);
        }
        cJSON_AddItemToObject(inst_obj, "operands", operands_array);
        
        int total_length = offset - start_offset;
        cJSON_AddNumberToObject(inst_obj, "total_length", total_length);
        
        /* Add hex bytes */
        char hex_bytes[128] = "";
        for (int i = 0; i < total_length && i < 16; i++) {
            char byte_str[8];
            sprintf(byte_str, "%s%02X", i > 0 ? " " : "", code[start_offset + i]);
            strcat(hex_bytes, byte_str);
        }
        cJSON_AddStringToObject(inst_obj, "hex_bytes", hex_bytes);
        
        /* Build full assembly string */
        char assembly[256] = "";
        strcpy(assembly, mnemonic);
        if (instr->operands > 0) {
            strcat(assembly, " ");
            for (int i = 0; i < cJSON_GetArraySize(operands_array); i++) {
                if (i > 0) strcat(assembly, ",");
                cJSON *op = cJSON_GetArrayItem(operands_array, i);
                strcat(assembly, cJSON_GetObjectItem(op, "text")->valuestring);
            }
        }
        cJSON_AddStringToObject(inst_obj, "assembly", assembly);
        
        cJSON_AddItemToArray(instructions, inst_obj);
        count++;
    }
    
    cJSON_AddItemToObject(root, "instructions", instructions);
    cJSON_AddNumberToObject(root, "count", count);

    char *json_str = cJSON_Print(root);
    fprintf(output_fp, "%s\n", json_str);
    free(json_str);
    cJSON_Delete(root);
}

/* Disassemble segment */
void disassemble_segment(uint8_t *code, size_t code_size, size_t start, size_t length) {
    size_t offset = start;
    size_t end = start + length;
    int count = 0;
    
    while (offset < end && offset < code_size) {
        int bytes;
        
        if (instruction_count > 0 && count >= instruction_count) break;
        
        /* Check for symbol at this address */
        if (show_symbols) {
            Symbol *sym = find_symbol_by_address(offset, N_TEXT);
            #ifdef DEBUG_SYMBOLS
            fprintf(stderr, "DEBUG: offset=0x%x, sym=%p\n", offset, (void*)sym);
            if (sym) fprintf(stderr, "  name=%s, type=0x%x\n", sym->name, sym->type);
            #endif
            if (sym && sym->name) {
                /* Print symbol label with color */
                if (show_addresses) {
                    uint32_t display_addr = addr_map.virtual_base + offset;
                    if (num_format == FMT_OCTAL) {
                        fprintf(output_fp, "%s%08o:%s                                   %s%s:%s\n",
                               color_address(), display_addr, color_reset(),
                               color_label(), sym->name, color_reset());
                    } else {
                        fprintf(output_fp, "%s%08X:%s                                   %s%s:%s\n",
                               color_address(), display_addr, color_reset(),
                               color_label(), sym->name, color_reset());
                    }
                } else {
                    fprintf(output_fp, "%s%s:%s\n", color_label(), sym->name, color_reset());
                }
            }
        }
        
        bytes = disassemble_instruction(code, code_size, offset);
        if (bytes == 0) break;
        
        offset += bytes;
        count++;
    }
}

/* Usage */
void usage(const char *prog) {
    fprintf(stderr, "nd500-dis - ND-500/ND-5000 Disassembler\n");
    fprintf(stderr, "==========================================\n\n");
    fprintf(stderr, "A comprehensive disassembler for Norsk Data ND-500/ND-5000 machine code.\n");
    fprintf(stderr, "Supports both a.out object files and raw PSEG/DSEG binary formats.\n\n");

    fprintf(stderr, "USAGE:\n");
    fprintf(stderr, "  %s [options] <input-file>\n\n", prog);

    fprintf(stderr, "FILE FORMATS:\n");
    fprintf(stderr, "  a.out format     - Object/executable files with header, symbols, relocations\n");
    fprintf(stderr, "                     Extensions: .o, .out\n");
    fprintf(stderr, "                     Magic: 0x0107 (OMAGIC), 0x0108 (NMAGIC), 0x010B (ZMAGIC),\n");
    fprintf(stderr, "                            0x0109 (IMAGIC - relocatable)\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "  DOM format       - ND-500 Domain files (linked executables)\n");
    fprintf(stderr, "                     Extensions: .dom\n");
    fprintf(stderr, "                     Contains up to 32 segments with program and data parts\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "  SEG format       - ND-500 Segment files (library segments)\n");
    fprintf(stderr, "                     Extensions: .seg\n");
    fprintf(stderr, "                     Contains single segment with program and data parts\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "  PSEG/DSEG format - Raw binary segments (no header)\n");
    fprintf(stderr, "                     PSEG: Program segment (executable code)\n");
    fprintf(stderr, "                     DSEG: Data segment (initialized data - not disassembled)\n");
    fprintf(stderr, "                     Extensions: .pseg, .dseg, or any raw binary\n");
    fprintf(stderr, "                     Magic: 0x0000 (no magic, raw bytes)\n\n");

    fprintf(stderr, "DISPLAY OPTIONS:\n");
    fprintf(stderr, "  -a               Show addresses and bytes for each instruction\n");
    fprintf(stderr, "  -x               Use hexadecimal format for ALL numbers (addresses, bytes, operands) [default]\n");
    fprintf(stderr, "  -o               Use octal format for ALL numbers (addresses, bytes, operands)\n");
    fprintf(stderr, "  -d               Use decimal format for ALL numbers (addresses, bytes, operands)\n");
    fprintf(stderr, "  -j               Output JSON format (for automated testing and tools integration)\n");
    fprintf(stderr, "  -ansi            Force ANSI color output (even when not connected to TTY)\n");
    fprintf(stderr, "  -noansi          Disable ANSI color output (useful for redirecting to files)\n\n");

    fprintf(stderr, "RANGE OPTIONS:\n");
    fprintf(stderr, "  -s <offset>      Start disassembly at hex offset (e.g., -s 100)\n");
    fprintf(stderr, "                   Default: 0 (start of code segment)\n");
    fprintf(stderr, "  -n <count>       Disassemble only <count> instructions\n");
    fprintf(stderr, "                   Default: all instructions\n");
    fprintf(stderr, "  -l <bytes>       Limit disassembly to first <bytes> bytes\n");
    fprintf(stderr, "                   Accepts decimal (1000) or hex (0x3E8)\n");
    fprintf(stderr, "                   Default: entire segment\n\n");

    fprintf(stderr, "DOM/SEG OPTIONS:\n");
    fprintf(stderr, "  -S <num>         Select specific segment number (0-31) for DOM files\n");
    fprintf(stderr, "                   Default: all segments with program data\n\n");

    fprintf(stderr, "ADDRESS MAPPING:\n");
    fprintf(stderr, "  -b <address>     Override base virtual address for display (hex)\n");
    fprintf(stderr, "                   For DOM/SEG: overrides auto-calculated segment address\n");
    fprintf(stderr, "                   For raw files: maps file offsets to virtual addresses\n");
    fprintf(stderr, "                   DOM default: segment N = N << 27 (seg 1 = 0x08000000)\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "  Common ND-500 virtual address bases:\n");
    fprintf(stderr, "    -b 0x08000000  Kernel TEXT segment (privileged code, Domain 0)\n");
    fprintf(stderr, "    -b 0x00000000  Kernel DATA segment (privileged data, Domain 0)\n");
    fprintf(stderr, "    -b 0xD0000000  User TEXT segment (user code, Domain 1-255)\n");
    fprintf(stderr, "    -b 0xF0000000  User DATA segment (user data, Domain 1-255)\n\n");

    fprintf(stderr, "OUTPUT:\n");
    fprintf(stderr, "  -O <file>        Write disassembly output to <file> instead of stdout\n");
    fprintf(stderr, "                   Error messages and warnings still go to stderr\n\n");

    fprintf(stderr, "FEATURES:\n");
    fprintf(stderr, "  • Full ND-500 instruction set support (all 200+ opcodes)\n");
    fprintf(stderr, "  • Symbol table resolution (a.out files)\n");
    fprintf(stderr, "  • Relocation and external reference tracking\n");
    fprintf(stderr, "  • Enhanced branch target resolution with symbol names\n");
    fprintf(stderr, "  • ANSI color output (auto-detected, configurable)\n");
    fprintf(stderr, "  • Register variant decoding (w1, w2, w3, w4, h1, h2...)\n");
    fprintf(stderr, "  • All addressing modes: direct, indexed, indirect, post-indexed\n");
    fprintf(stderr, "  • Special instruction handling: CALL/CALLG variable operands\n");
    fprintf(stderr, "  • JSON output for tool integration\n\n");

    fprintf(stderr, "EXAMPLES:\n");
    fprintf(stderr, "  Basic Usage:\n");
    fprintf(stderr, "    %s program.o              # Simple disassembly\n", prog);
    fprintf(stderr, "    %s -a program.o           # Show addresses and bytes\n", prog);
    fprintf(stderr, "    %s -a -x program.o        # Hex format (default)\n", prog);
    fprintf(stderr, "    %s -a -o program.o        # Octal format (classic ND-500 style)\n\n", prog);

    fprintf(stderr, "  PSEG/DSEG Files:\n");
    fprintf(stderr, "    %s kernel.pseg                    # Disassemble kernel code (offsets)\n", prog);
    fprintf(stderr, "    %s -a -b 0x08000000 kernel.pseg  # Kernel code (virtual addresses)\n", prog);
    fprintf(stderr, "    %s -a -b 0xD0000000 app.pseg     # User code (virtual addresses)\n", prog);
    fprintf(stderr, "    %s -l 1000 large.pseg            # First 1000 bytes only\n\n", prog);

    fprintf(stderr, "  Range Control:\n");
    fprintf(stderr, "    %s -s 100 -n 10 program.o        # 10 instructions starting at offset 0x100\n", prog);
    fprintf(stderr, "    %s -s A0 -l 200 program.o        # 200 bytes starting at offset 0xA0\n\n", prog);

    fprintf(stderr, "  Output Control:\n");
    fprintf(stderr, "    %s -a -O output.asm program.o    # Save to file\n", prog);
    fprintf(stderr, "    %s -a -noansi -O out.txt prog.o  # No colors in file\n", prog);
    fprintf(stderr, "    %s -j program.o > data.json      # JSON format\n\n", prog);

    fprintf(stderr, "  Advanced:\n");
    fprintf(stderr, "    %s -a -b 0x08000000 -l 0x1000 -O kernel_first4k.asm kernel.pseg\n", prog);
    fprintf(stderr, "    # Disassemble first 4KB of kernel with virtual addresses, save to file\n\n");

    fprintf(stderr, "ADDRESS SPACE LAYOUT (ND-500 Virtual Memory):\n");
    fprintf(stderr, "  Domain 0 (Kernel):\n");
    fprintf(stderr, "    0x00000000 - 0x07FFFFFF  DATA segment (128 MB)\n");
    fprintf(stderr, "    0x08000000 - 0x0FFFFFFF  TEXT segment (128 MB)\n");
    fprintf(stderr, "\n");
    fprintf(stderr, "  Domain 1-255 (User Programs):\n");
    fprintf(stderr, "    0xD0000000 - 0xEFFFFFFF  TEXT segment (512 MB)\n");
    fprintf(stderr, "    0xF0000000 - 0xFFFFFFFF  DATA segment (256 MB)\n\n");

    fprintf(stderr, "COLOR OUTPUT:\n");
    fprintf(stderr, "  When connected to a TTY and TERM supports ANSI:\n");
    fprintf(stderr, "    Gray    - Memory addresses\n");
    fprintf(stderr, "    Yellow  - Hex/octal bytes\n");
    fprintf(stderr, "    Green   - Instruction mnemonics\n");
    fprintf(stderr, "    Red     - Branch/jump instructions\n");
    fprintf(stderr, "    White   - Operands\n");
    fprintf(stderr, "    Cyan    - Symbol labels\n");
    fprintf(stderr, "    Blue    - Comments\n");
    fprintf(stderr, "    Yellow  - Symbol references\n\n");

    fprintf(stderr, "EXIT STATUS:\n");
    fprintf(stderr, "  0  Success\n");
    fprintf(stderr, "  1  Error (invalid file, I/O error, bad arguments)\n\n");

    fprintf(stderr, "NOTES:\n");
    fprintf(stderr, "  • File type is auto-detected by examining magic numbers\n");
    fprintf(stderr, "  • DSEG files are data segments and won't disassemble to valid code\n");
    fprintf(stderr, "  • For a.out files, use objdump or nm to examine data segments\n");
    fprintf(stderr, "  • Virtual addresses are for display only; file remains unchanged\n");
    fprintf(stderr, "  • JSON output includes full instruction metadata for tool integration\n\n");

    fprintf(stderr, "SEE ALSO:\n");
    fprintf(stderr, "  nd500-as(1)    - ND-500 assembler\n");
    fprintf(stderr, "  nd500-dump(1)  - ND-500 object file analyzer\n");
    fprintf(stderr, "  README.md      - Complete documentation with examples\n\n");

    fprintf(stderr, "AUTHORS:\n");
    fprintf(stderr, "  Original PCC ND-500 toolchain by ACE (1985-1988)\n");
    fprintf(stderr, "  Enhanced disassembler with color and PSEG support (2025)\n\n");

    exit(1);
}

int main(int argc, char *argv[]) {
    struct exec hdr;
    uint8_t *code;
    int fd, opt;
    const char *filename = NULL;
    const char *output_filename = NULL;
    int segment_offset, segment_size;
    int ansi_flag = 0;  /* 0=auto, 1=force on, -1=force off */
    FileType file_type;

    /* Parse options (handle long options manually since getopt doesn't support them well) */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-ansi") == 0) {
            ansi_flag = 1;
            /* Remove this argument */
            for (int j = i; j < argc - 1; j++) {
                argv[j] = argv[j + 1];
            }
            argc--;
            i--;
        } else if (strcmp(argv[i], "-noansi") == 0) {
            ansi_flag = -1;
            /* Remove this argument */
            for (int j = i; j < argc - 1; j++) {
                argv[j] = argv[j + 1];
            }
            argc--;
            i--;
        }
    }

    /* Initialize color system */
    nd500_color_init(ansi_flag);

    /* Parse remaining options */
    while ((opt = getopt(argc, argv, "axodjs:n:l:b:O:S:")) != -1) {
        switch (opt) {
            case 'a': show_addresses = 1; break;
            case 'x': num_format = FMT_HEX; show_addresses = 1; break;      /* Hex format */
            case 'o': num_format = FMT_OCTAL; show_addresses = 1; break;    /* Octal format */
            case 'd': num_format = FMT_DECIMAL; show_addresses = 1; break;  /* Decimal format */
            case 'j': json_output = 1; break;
            case 's': start_offset = strtol(optarg, NULL, 16); start_offset_set = 1; break;
            case 'n': instruction_count = atoi(optarg); break;
            case 'l': max_bytes = strtoul(optarg, NULL, 0); break;
            case 'b': addr_map.virtual_base = strtoul(optarg, NULL, 16); base_addr_set = 1; break;
            case 'O': output_filename = optarg; break;
            case 'S': selected_segment = atoi(optarg); break;
            default: usage(argv[0]);
        }
    }
    
    if (optind >= argc) {
        fprintf(stderr, "Error: No input file specified\n");
        usage(argv[0]);
    }
    filename = argv[optind];

    /* Open output file if specified */
    if (output_filename) {
        output_fp = fopen(output_filename, "w");
        if (!output_fp) {
            fprintf(stderr, "Error: Cannot open output file '%s': %s\n",
                    output_filename, strerror(errno));
            return 1;
        }
    } else {
        output_fp = stdout;
    }

    /* Open and read file */
    fd = open(filename, O_RDONLY);
    if (fd < 0) {
        fprintf(stderr, "Error: Cannot open '%s': %s\n", filename, strerror(errno));
        if (output_fp != stdout) fclose(output_fp);
        return 1;
    }

    /* Detect file type */
    file_type = detect_file_type(fd);

    if (file_type == FTYPE_RAW) {
        /* Raw binary file (PSEG/DSEG) */
        struct stat st;
        if (fstat(fd, &st) < 0) {
            fprintf(stderr, "Error: Cannot stat file\n");
            close(fd);
            if (output_fp != stdout) fclose(output_fp);
            return 1;
        }

        segment_size = st.st_size;
        segment_offset = 0;
        addr_map.size = segment_size;

        /* Apply max_bytes limit if specified */
        if (max_bytes > 0 && max_bytes < segment_size) {
            segment_size = max_bytes;
        }

        if (!json_output) {
            fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            fprintf(output_fp, "; ND-500 Disassembly\n");
            fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            fprintf(output_fp, "; File: %s\n", filename);
            fprintf(output_fp, ";\n");
            fprintf(output_fp, "; File Type:    RAW BINARY (PSEG/DSEG format)\n");
            fprintf(output_fp, "; Size:         %u bytes (%.1f KB)\n",
                   (unsigned int)addr_map.size, addr_map.size / 1024.0);
            if (addr_map.virtual_base != 0) {
                fprintf(output_fp, "; Base Address: 0x%08X (virtual mapping)\n", addr_map.virtual_base);
            } else {
                fprintf(output_fp, "; Base Address: 0x00000000 (file offsets)\n");
            }
            fprintf(output_fp, ";\n");
            if (max_bytes > 0 && max_bytes < addr_map.size) {
                fprintf(output_fp, "; Limit:        %zu bytes (partial disassembly)\n", max_bytes);
                fprintf(output_fp, ";\n");
            }
            fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            fprintf(output_fp, ";\n");
        }

        code = malloc(segment_size);
        if (!code) {
            fprintf(stderr, "Error: Out of memory\n");
            close(fd);
            if (output_fp != stdout) fclose(output_fp);
            return 1;
        }

        if (read(fd, code, segment_size) != segment_size) {
            fprintf(stderr, "Error: Cannot read segment\n");
            free(code);
            close(fd);
            if (output_fp != stdout) fclose(output_fp);
            return 1;
        }

        if (json_output) {
            disassemble_segment_json(code, segment_size, start_offset, segment_size - start_offset);
        } else {
            disassemble_segment(code, segment_size, start_offset, segment_size - start_offset);
        }

        free(code);
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 0;
    }

    /* DOM/SEG format file */
    if (file_type == FTYPE_DOM || file_type == FTYPE_SEG) {
        dom_header_t dom_hdr;
        uint8_t *prog_data;
        uint32_t prog_size;
        int is_dom = (file_type == FTYPE_DOM);

        if (dom_read_header(fd, &dom_hdr) < 0) {
            fprintf(stderr, "Error: Cannot read DOM/SEG header\n");
            close(fd);
            if (output_fp != stdout) fclose(output_fp);
            return 1;
        }

        uint32_t entry_point = dom_get_entry_point(&dom_hdr);
        const char *type_str = dom_get_domain_type_string(&dom_hdr);
        uint8_t version, revision;
        dom_get_linker_version(&dom_hdr, &version, &revision);

        if (!json_output) {
            fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            fprintf(output_fp, "; ND-500 Disassembly\n");
            fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            fprintf(output_fp, "; File: %s\n", filename);
            fprintf(output_fp, ";\n");
            fprintf(output_fp, "; File Type:    %s\n", is_dom ? "Domain (DOM)" : "Segment (SEG)");
            fprintf(output_fp, "; Domain Type:  %s\n", type_str);
            fprintf(output_fp, "; Linker:       v%u.%u\n", version, revision);
            if (entry_point != 0) {
                fprintf(output_fp, "; Entry Point:  0x%08X\n", entry_point);
            }
        }

        if (is_dom) {
            /* DOM file: multiple segments */
            int seg_count = dom_get_segment_count(&dom_hdr);
            if (!json_output) {
                fprintf(output_fp, "; Segments:     %d used\n", seg_count);
                fprintf(output_fp, ";\n");

                /* List all segments */
                for (int i = 0; i < DOM_MAX_SEGMENTS; i++) {
                    dom_segment_info_t info;
                    if (dom_get_segment_info(&dom_hdr, i, &info) == 0 && info.is_used) {
                        const char *name = dom_get_segment_name(&dom_hdr, i);
                        fprintf(output_fp, "; Segment %2d", i);
                        if (name) fprintf(output_fp, " (%s)", name);
                        if (info.is_linked) {
                            fprintf(output_fp, " [LINKED - external]\n");
                        } else {
                            fprintf(output_fp, ":\n");
                            if (info.has_program) {
                                fprintf(output_fp, ";   Program: 0x%X bytes at virtual 0x%08X\n",
                                       info.prog_size, info.prog_vaddr);
                            }
                            if (info.has_data) {
                                fprintf(output_fp, ";   Data:    0x%X bytes at virtual 0x%08X\n",
                                       info.data_size, info.data_vaddr);
                            }
                        }
                    }
                }
                fprintf(output_fp, ";\n");
                fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            }

            /* Disassemble segments */
            for (int i = 0; i < DOM_MAX_SEGMENTS; i++) {
                /* Skip if user selected a specific segment */
                if (selected_segment >= 0 && i != selected_segment) {
                    continue;
                }

                dom_segment_info_t info;
                if (dom_get_segment_info(&dom_hdr, i, &info) < 0) {
                    continue;
                }

                if (!info.is_used || info.is_linked || !info.has_program) {
                    continue;
                }

                prog_data = dom_read_segment_program(fd, &dom_hdr, i, &prog_size);
                if (!prog_data || prog_size == 0) {
                    continue;
                }

                /* Set virtual base for this segment */
                if (base_addr_set) {
                    /* User specified -b, use that value */
                    /* (already set in addr_map.virtual_base) */
                } else if (info.prog_vaddr != 0) {
                    /* Use FLA from segment descriptor if non-zero */
                    addr_map.virtual_base = info.prog_vaddr;
                } else {
                    /* Calculate from segment number: segment N = N << 27 */
                    addr_map.virtual_base = (uint32_t)i << 27;
                }

                if (!json_output) {
                    const char *name = dom_get_segment_name(&dom_hdr, i);
                    fprintf(output_fp, "\n");
                    fprintf(output_fp, "; -- Segment %d Program", i);
                    if (name) fprintf(output_fp, " (%s)", name);
                    fprintf(output_fp, " at 0x%08X --\n", addr_map.virtual_base);
                    fprintf(output_fp, ";\n");
                }

                /* Calculate start offset for this segment */
                uint32_t seg_start_offset = 0;
                if (!start_offset_set && entry_point != 0) {
                    /* Check if entry point falls within this segment */
                    uint32_t seg_base = addr_map.virtual_base;
                    uint32_t seg_end = seg_base + prog_size;
                    if (entry_point >= seg_base && entry_point < seg_end) {
                        seg_start_offset = entry_point - seg_base;
                    }
                }

                /* User's -s offset overrides entry point */
                if (start_offset_set) {
                    seg_start_offset = start_offset;
                }

                if (json_output) {
                    disassemble_segment_json(prog_data, prog_size, seg_start_offset, prog_size);
                } else {
                    disassemble_segment(prog_data, prog_size, seg_start_offset, prog_size);
                }

                free(prog_data);
            }
        } else {
            /* SEG file: single segment */
            dom_segment_info_t info;
            dom_seg_get_segment_info(&dom_hdr, &info);

            if (!json_output) {
                if (info.has_program) {
                    fprintf(output_fp, "; Program:      0x%X bytes at virtual 0x%08X\n",
                           info.prog_size, info.prog_vaddr);
                }
                if (info.has_data) {
                    fprintf(output_fp, "; Data:         0x%X bytes at virtual 0x%08X\n",
                           info.data_size, info.data_vaddr);
                }
                fprintf(output_fp, ";\n");
                fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
            }

            if (info.has_program) {
                prog_data = dom_seg_read_program(fd, &dom_hdr, &prog_size);
                if (prog_data && prog_size > 0) {
                    /* Set virtual base for SEG file */
                    if (base_addr_set) {
                        /* User specified -b, use that value */
                    } else if (info.prog_vaddr != 0) {
                        addr_map.virtual_base = info.prog_vaddr;
                    } else {
                        /* SEG files: use logical segment number if available */
                        uint8_t prog_logseg, data_logseg;
                        dom_seg_get_logical_segments(&dom_hdr, &prog_logseg, &data_logseg);
                        addr_map.virtual_base = (uint32_t)prog_logseg << 27;
                    }

                    if (!json_output) {
                        fprintf(output_fp, "\n");
                        fprintf(output_fp, "; -- Program at 0x%08X --\n", addr_map.virtual_base);
                        fprintf(output_fp, ";\n");
                    }

                    /* Calculate start offset for SEG file */
                    uint32_t seg_start_offset = 0;
                    if (!start_offset_set && entry_point != 0) {
                        /* Check if entry point falls within this segment */
                        uint32_t seg_base = addr_map.virtual_base;
                        uint32_t seg_end = seg_base + prog_size;
                        if (entry_point >= seg_base && entry_point < seg_end) {
                            seg_start_offset = entry_point - seg_base;
                        }
                    }

                    /* User's -s offset overrides entry point */
                    if (start_offset_set) {
                        seg_start_offset = start_offset;
                    }

                    if (json_output) {
                        disassemble_segment_json(prog_data, prog_size, seg_start_offset, prog_size);
                    } else {
                        disassemble_segment(prog_data, prog_size, seg_start_offset, prog_size);
                    }

                    free(prog_data);
                }
            }
        }

        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 0;
    }

    /* a.out format file */
    if (read(fd, &hdr, sizeof(hdr)) != sizeof(hdr)) {
        fprintf(stderr, "Error: Cannot read header\n");
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 1;
    }

    if (N_BADMAG(hdr)) {
        fprintf(stderr, "Error: Bad magic: 0x%04x\n", hdr.a_magic);
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 1;
    }
    
    /* Read symbol table if available */
    if (show_symbols) {
        read_symbols(fd, &hdr);
        
        /* Read relocations to identify symbol references */
        read_relocations(fd, &hdr);
    }
    
    /* Read text segment */
    segment_offset = N_TXTOFF(hdr);
    segment_size = hdr.a_text;

    if (!json_output) {
        fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
        fprintf(output_fp, "; ND-500 Disassembly\n");
        fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
        fprintf(output_fp, "; File: %s\n", filename);

        /* Detect and display file type using shared library */
        aout_file_type_t file_type = aout_detect_file_type(fd, &hdr);

        fprintf(output_fp, ";\n");
        fprintf(output_fp, "; File Type:    %s", aout_file_type_name(file_type));
        if (file_type == AOUT_TYPE_OBJECT) {
            fprintf(output_fp, " (needs linking)\n");
            if (aout_has_relocations(&hdr)) {
                fprintf(output_fp, "; Relocations:  text=%u data=%u bytes (not yet resolved)\n",
                       hdr.a_trsize, hdr.a_drsize);
            }
        } else if (file_type == AOUT_TYPE_EXECUTABLE) {
            fprintf(output_fp, " (ready to run)\n");
            fprintf(output_fp, "; All symbols resolved\n");
            if (hdr.a_entry != 0) {
                fprintf(output_fp, "; Entry Point:  0x%x\n", hdr.a_entry);
                /* Use entry point as default start offset if not explicitly set by user */
                if (!start_offset_set) {
                    start_offset = hdr.a_entry;
                }
            }
        } else {
            fprintf(output_fp, "\n");
            fprintf(output_fp, "; No symbol table\n");
        }

        /* Display undefined externals if present */
        if (undefined_count > 0) {
            fprintf(output_fp, ";\n");
            fprintf(output_fp, "; Unresolved Externals: %d\n", undefined_count);
            for (int i = 0; i < undefined_count && i < 10; i++) {
                fprintf(output_fp, ";   - %s\n", undefined_externals[i].name ? undefined_externals[i].name : "(unnamed)");
            }
            if (undefined_count > 10) {
                fprintf(output_fp, ";   ... and %d more\n", undefined_count - 10);
            }
        }

        fprintf(output_fp, ";\n");
        fprintf(output_fp, "; Text size:    %u bytes (0x%x)\n", segment_size, segment_size);
        fprintf(output_fp, "; ═══════════════════════════════════════════════════════════════\n");
        fprintf(output_fp, ";\n");
    }

    if (segment_size == 0) {
        if (!json_output) {
            fprintf(output_fp, "; (empty)\n");
        } else {
            cJSON *root = cJSON_CreateObject();
            cJSON_AddItemToObject(root, "instructions", cJSON_CreateArray());
            cJSON_AddNumberToObject(root, "count", 0);
            char *json_str = cJSON_Print(root);
            fprintf(output_fp, "%s\n", json_str);
            free(json_str);
            cJSON_Delete(root);
        }
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 0;
    }

    code = malloc(segment_size);
    if (!code) {
        fprintf(stderr, "Error: Out of memory\n");
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 1;
    }

    lseek(fd, segment_offset, SEEK_SET);
    if (read(fd, code, segment_size) != segment_size) {
        fprintf(stderr, "Error: Cannot read segment\n");
        free(code);
        close(fd);
        if (output_fp != stdout) fclose(output_fp);
        return 1;
    }

    if (json_output) {
        disassemble_segment_json(code, segment_size, start_offset, segment_size - start_offset);
    } else {
        disassemble_segment(code, segment_size, start_offset, segment_size - start_offset);
    }

    free(code);
    free_symbols();
    close(fd);
    if (output_fp != stdout) fclose(output_fp);
    return 0;
}
