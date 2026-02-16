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
        if (value > sp->common_size)
            sp->common_size = value;
        return sp;
    }

    /* Undefined reference to already-defined symbol: no action needed */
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
