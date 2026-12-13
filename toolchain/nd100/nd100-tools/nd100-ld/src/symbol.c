/*
 * symbol.c - Global symbol table for the ND-100 linker.
 *
 * Hash table with separate chaining, using djb2 hash.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol.h"
#include "aout16.h"
#include "util.h"

static struct ld_symbol *hashtab[SYM_HTSIZE];

/*
 * djb2 hash function.
 */
static unsigned int
hash(const char *s)
{
    unsigned int h = 5381;
    int c;

    while ((c = (unsigned char)*s++) != 0)
        h = ((h << 5) + h) + c;
    return h % SYM_HTSIZE;
}

void
sym_init(void)
{
    memset(hashtab, 0, sizeof(hashtab));
}

struct ld_symbol *
sym_lookup(const char *name)
{
    struct ld_symbol *sp;
    unsigned int h = hash(name);

    for (sp = hashtab[h]; sp; sp = sp->next) {
        if (strcmp(sp->name, name) == 0)
            return sp;
    }
    return NULL;
}

/*
 * Lookup a symbol by its overlay sovalue (original overlay VA)
 * and overlay group number.
 *
 * Used to find thunk VA for function pointers in DATA sections.
 * The overlay_no parameter restricts the match to symbols in the
 * same overlay group, preventing false matches when two overlay
 * groups have functions at the same overlay VA (which is common --
 * every group's first function starts at OVBASE).
 *
 * Returns the symbol with matching sovalue + overlay_no, or NULL.
 */
struct ld_symbol *
sym_lookup_by_sovalue(uint16_t sovalue, uint8_t overlay_no)
{
    int i;
    struct ld_symbol *sp;

    for (i = 0; i < SYM_HTSIZE; i++) {
        for (sp = hashtab[i]; sp; sp = sp->next) {
            if (sp->overlay_no == overlay_no &&
                sp->sovalue == sovalue)
                return sp;
        }
    }
    return NULL;
}

/*
 * Create a new symbol entry and insert into the hash table.
 */
static struct ld_symbol *
sym_create(const char *name, uint16_t type, uint16_t value, int obj_index)
{
    struct ld_symbol *sp;
    unsigned int h = hash(name);

    sp = xmalloc(sizeof(*sp));
    sp->name = xstrdup(name);
    sp->type = type;
    sp->value = value;
    sp->defined = ((type & N_TYPE_MASK) != N_UNDF);
    sp->obj_index = obj_index;
    sp->common_size = 0;
    sp->common_allocated = 0;
    sp->overlay_no = 0;
    sp->sovalue = 0;
    sp->next = hashtab[h];
    hashtab[h] = sp;

    return sp;
}

struct ld_symbol *
sym_enter(const char *name, uint16_t type, uint16_t value, int obj_index)
{
    struct ld_symbol *sp;
    uint8_t base_type = type & N_TYPE_MASK;
    int is_defined = (base_type != N_UNDF);

    sp = sym_lookup(name);
    if (!sp) {
        /* New symbol */
        sp = sym_create(name, type, value, obj_index);
        if (!is_defined && value != 0) {
            /* Common symbol: undefined with nonzero value = size request */
            sp->common_size = value;
        }
        if (trace_flag)
            fprintf(stderr, "  %s: %s %s (value=0%o, obj=%d)\n",
                    name, is_defined ? "defined" : "undefined",
                    is_defined ? "" : (value ? "(common)" : ""),
                    value, obj_index);
        return sp;
    }

    /* Symbol already exists */
    if (is_defined && sp->defined) {
        /* Multiply defined */
        warning("symbol '%s' multiply defined (first in obj %d, also in obj %d)",
                name, sp->obj_index, obj_index);
        return NULL;
    }

    if (is_defined && !sp->defined) {
        /* Was undefined, now defined: update */
        /*
         * If the previous (undefined) reference was a common with
         * a nonzero size request, warn if the defined symbol's size
         * does not match.  This is the class of bug that produces
         * a silently-corrupted kernel image: one .c file declares
         *   extern struct inode inode[];          -> .comm _inode 0
         * another declares
         *   struct inode inode[NINODE];           -> .bss 256 words
         * If the two sizes disagree (or if the real def appears
         * AFTER the commons), the linker may pick the common size
         * and leave a dangling reference baked into text relocs.
         */
        if (sp->common_size != 0) {
            /*
             * We cannot check the defined symbol's real size from
             * here (that information lives in the emitting object
             * file's BSS segment, not in the symbol entry).  Log
             * the promotion in verbose mode so the user can spot
             * unexpected common-to-defined conversions.
             */
            if (trace_flag)
                fprintf(stderr,
                        "  %s: common (size=%u) replaced by "
                        "definition in obj %d (value=0%o)\n",
                        name, sp->common_size, obj_index, value);
        }
        sp->type = type;
        sp->value = value;
        sp->defined = 1;
        sp->obj_index = obj_index;
        if (trace_flag)
            fprintf(stderr, "  %s: resolved -> 0%o (obj=%d)\n",
                    name, value, obj_index);
        return sp;
    }

    if (!is_defined && !sp->defined && value != 0) {
        /* Both undefined, common symbol: keep max size */
        /*
         * Size-mismatch warning: if two .comm declarations of the
         * same name disagree on size, the larger one wins but this
         * almost always indicates a header/source inconsistency.
         * Typical cause: `struct X foo` (1 instance) in one file vs
         * `struct X foo[N]` (array) in another.  Downstream code
         * that expects the smaller interpretation will read past
         * its intended bounds.
         */
        if (sp->common_size != 0 && value != sp->common_size) {
            warning("common symbol '%s' size mismatch: "
                    "obj %d requests %u words, previous was %u; "
                    "using larger",
                    name, obj_index, value, sp->common_size);
        }
        if (value > sp->common_size)
            sp->common_size = value;
        return sp;
    }

    /* Undefined reference to already-defined symbol: no action needed.
     * But if the incoming undefined symbol is a common with a nonzero
     * size, warn: the existing definition may be smaller than the
     * storage the caller expects.  This catches the classic K&R bug
     * where one file has `int foo = 0;` (1 word DATA) and another
     * has `struct big foo[N];` (.comm _foo, LARGE).  The 1-word def
     * wins, and writes through the large struct clobber neighbours. */
    if (!is_defined && sp->defined && value != 0) {
        uint8_t sp_base = sp->type & N_TYPE_MASK;
        const char *seg = (sp_base == N_DATA) ? "DATA" :
                          (sp_base == N_BSS)  ? "BSS"  :
                          (sp_base == N_TEXT) ? "TEXT" : "ABS";
        warning("symbol '%s': common (size=%u words, obj %d) "
                "ignored; already defined as %s in obj %d "
                "(value=0%o) -- if the definition is smaller "
                "than the common, runtime corruption will occur",
                name, value, obj_index, seg, sp->obj_index,
                sp->value);
    }
    return sp;
}

int
sym_check_unresolved(void)
{
    int count = 0;
    int i;
    struct ld_symbol *sp;

    for (i = 0; i < SYM_HTSIZE; i++) {
        for (sp = hashtab[i]; sp; sp = sp->next) {
            if (!sp->defined) {
                fprintf(stderr, "%s: undefined symbol '%s'\n",
                        progname, sp->name);
                count++;
            }
        }
    }
    return count;
}

void
sym_foreach(void (*fn)(struct ld_symbol *sym, void *arg), void *arg)
{
    int i;
    struct ld_symbol *sp;

    for (i = 0; i < SYM_HTSIZE; i++) {
        for (sp = hashtab[i]; sp; sp = sp->next)
            fn(sp, arg);
    }
}

void
sym_free(void)
{
    int i;
    struct ld_symbol *sp, *next;

    for (i = 0; i < SYM_HTSIZE; i++) {
        for (sp = hashtab[i]; sp; sp = next) {
            next = sp->next;
            free(sp->name);
            free(sp);
        }
        hashtab[i] = NULL;
    }
}
