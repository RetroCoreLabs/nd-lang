/*
 * symbol.h - Global symbol table for the ND-100 linker.
 *
 * Simple hash table with separate chaining.  Sufficient for
 * ND-100 programs (max 64K words, typically <1000 symbols).
 */

#ifndef SYMBOL_H
#define SYMBOL_H

#include <stdint.h>

/* Hash table size (prime number) */
#define SYM_HTSIZE  251

/*
 * Global linker symbol.
 *
 * Each unique symbol name has exactly one ld_symbol entry.
 * Undefined symbols have defined==0 and may accumulate
 * common-block size requests in common_size.
 */
struct ld_symbol {
    char *name;             /* symbol name (allocated copy) */
    uint16_t type;          /* N_UNDF/N_ABS/N_TEXT/N_DATA/N_BSS | N_EXT */
    uint16_t value;         /* resolved word address (= thunk VA for
                             * overlay TEXT syms; callers see this) */
    int defined;            /* 0=undefined, 1=defined */
    int obj_index;          /* which object file defined it (-1 if undef) */
    uint16_t common_size;   /* common block: largest requested size */

    /* Auto-overlay: PDP-11 ld `-Z` scheme.
     *   overlay_no = 0  : BASE symbol, value is its final VA.
     *   overlay_no >= 1 : symbol is defined in that overlay group.
     *                     `value` holds the THUNK address in BASE
     *                     so callers resolve to the thunk.
     *                     `sovalue` holds the symbol's actual VA in
     *                     the overlay window (used by thunk emission
     *                     as the .word <overlay_va> operand). */
    uint8_t overlay_no;
    uint16_t sovalue;

    int common_allocated;   /* 1 if placed in BSS by alloc_common_sym */

    struct ld_symbol *next; /* hash chain pointer */
};

/* Initialize the global symbol table. */
void sym_init(void);

/* Look up a symbol by name.  Returns NULL if not found. */
struct ld_symbol *sym_lookup(const char *name);

/* Look up a symbol by its overlay sovalue (original overlay VA)
 * and overlay group.  The overlay_no parameter prevents false matches
 * when two groups have functions at the same overlay VA. */
struct ld_symbol *sym_lookup_by_sovalue(uint16_t sovalue, uint8_t overlay_no);

/*
 * Enter or update a symbol in the global table.
 *
 * If the symbol is new, create it.  If it already exists:
 *   - If both old and new are defined: error (multiply defined).
 *   - If old is undefined and new is defined: update.
 *   - If both are undefined with nonzero value (common): keep max size.
 *
 * Returns the symbol entry, or NULL on error (multiply defined).
 */
struct ld_symbol *sym_enter(const char *name, uint16_t type,
                            uint16_t value, int obj_index);

/*
 * Check for unresolved symbols.
 * Returns the count of undefined symbols (0 = all resolved).
 * Prints error messages for each unresolved symbol.
 */
int sym_check_unresolved(void);

/* Iterate over all symbols.  fn is called for each symbol. */
void sym_foreach(void (*fn)(struct ld_symbol *sym, void *arg), void *arg);

/* Free all symbol table memory. */
void sym_free(void);

#endif /* SYMBOL_H */
