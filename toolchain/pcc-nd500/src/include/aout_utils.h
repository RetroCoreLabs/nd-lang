/*
 * aout_utils.h - ND-500 a.out file utility library
 *
 * Shared functions for parsing and analyzing ND-500 a.out format files.
 * Used by nd500-dump, nd500-dis, and other toolchain utilities.
 *
 * This library provides:
 * - Correct file type detection (object vs executable)
 * - Symbol table reading and analysis
 * - Relocation table access
 * - Header validation and parsing
 */

#ifndef _AOUT_UTILS_H_
#define _AOUT_UTILS_H_

#include "nd500/a.out.h"

/* File type classification */
typedef enum {
    AOUT_TYPE_OBJECT,           /* Object file (needs linking) - has relocations or undefined externals */
    AOUT_TYPE_EXECUTABLE,       /* Executable (ready to run) - fully linked with symbols */
    AOUT_TYPE_STRIPPED          /* Stripped executable - no symbol table */
} aout_file_type_t;

/* Symbol classification for analysis */
typedef struct {
    int total_symbols;          /* Total symbols in file */
    int text_symbols;           /* TEXT segment symbols */
    int data_symbols;           /* DATA segment symbols */
    int bss_symbols;            /* BSS segment symbols */
    int undefined_externals;    /* UNDF|EXT with n_value == 0 (true undefined) */
    int common_symbols;         /* UNDF|EXT with n_value != 0 (common/BSS allocation) */
    int external_symbols;       /* Total external symbols (N_EXT flag set) */
} aout_symbol_stats_t;

/* Symbol table structure (for easy memory management) */
typedef struct {
    struct nlist *symbols;      /* Array of symbol entries */
    char *strings;              /* String table */
    int count;                  /* Number of symbols */
    int string_size;            /* Size of string table */
} aout_symbol_table_t;

/* Relocation table structure */
typedef struct {
    struct relocation_info *relocations;  /* Array of relocation entries */
    int count;                            /* Number of relocations */
} aout_reloc_table_t;

/*
 * File Type Detection
 *
 * Determines whether a file is an object file or executable using the proper algorithm:
 * 1. Check relocations first (most reliable indicator)
 * 2. Check for true undefined externals (UNDF|EXT with n_value == 0)
 * 3. Check symbol table presence
 */
aout_file_type_t aout_detect_file_type(int fd, const struct exec *hdr);

/*
 * Check if file has relocations
 * Returns: 1 if relocations present, 0 if none
 */
int aout_has_relocations(const struct exec *hdr);

/*
 * Check if file has undefined external symbols (true externals, not common symbols)
 * Returns: 1 if undefined externals present, 0 if none
 */
int aout_has_undefined_externals(int fd, const struct exec *hdr);

/*
 * Get human-readable magic number name
 * Returns: String like "OMAGIC (0407 - old impure)" or "IMAGIC (0411 - ND-500 specific)"
 */
const char *aout_magic_name(unsigned long magic);

/*
 * Get human-readable file type name
 * Returns: "OBJECT FILE", "EXECUTABLE", or "STRIPPED EXECUTABLE"
 */
const char *aout_file_type_name(aout_file_type_t type);

/*
 * Symbol Table Operations
 */

/*
 * Read symbol table from file
 * Allocates memory for symbol table structure
 * Returns: Pointer to symbol table, or NULL on error
 * Caller must call aout_free_symbol_table() when done
 */
aout_symbol_table_t *aout_read_symbol_table(int fd, const struct exec *hdr);

/*
 * Free symbol table structure and all allocated memory
 */
void aout_free_symbol_table(aout_symbol_table_t *symtab);

/*
 * Get symbol name from symbol table
 * Returns: Symbol name string, or NULL if invalid
 */
const char *aout_symbol_name(const aout_symbol_table_t *symtab, const struct nlist *sym);

/*
 * Get symbol type string (e.g., "TEXT|EXT", "UNDF|EXT", "BSS")
 * Returns: Static buffer with symbol type description
 */
const char *aout_symbol_type_string(unsigned char n_type);

/*
 * Analyze symbol table and return statistics
 * Fills in provided stats structure
 */
void aout_analyze_symbols(const aout_symbol_table_t *symtab, aout_symbol_stats_t *stats);

/*
 * Relocation Table Operations
 */

/*
 * Read text relocation table from file
 * Allocates memory for relocation table structure
 * Returns: Pointer to relocation table, or NULL on error
 * Caller must call aout_free_reloc_table() when done
 */
aout_reloc_table_t *aout_read_text_relocations(int fd, const struct exec *hdr);

/*
 * Read data relocation table from file
 * Allocates memory for relocation table structure
 * Returns: Pointer to relocation table, or NULL on error
 * Caller must call aout_free_reloc_table() when done
 */
aout_reloc_table_t *aout_read_data_relocations(int fd, const struct exec *hdr);

/*
 * Free relocation table structure and all allocated memory
 */
void aout_free_reloc_table(aout_reloc_table_t *reloctab);

/*
 * Header Validation
 */

/*
 * Validate a.out header magic number
 * Returns: 1 if valid, 0 if invalid
 */
int aout_valid_magic(const struct exec *hdr);

/*
 * Read and validate a.out header from file
 * Returns: 0 on success, -1 on error
 */
int aout_read_header(int fd, struct exec *hdr);

#endif /* _AOUT_UTILS_H_ */
