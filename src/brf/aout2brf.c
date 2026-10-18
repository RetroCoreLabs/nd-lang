/*
 * aout2brf.c - an nd100-as object file into one BRF unit. See aout2brf.h.
 */
#include "aout2brf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"

static unsigned rd16(const uint8_t *p)
{
    return (unsigned)p[0] | ((unsigned)p[1] << 8);
}
static unsigned long rd32(const uint8_t *p)
{
    return (unsigned long)rd16(p) | ((unsigned long)rd16(p + 2) << 16);
}

typedef struct
{
    const char *name; /* as in the object */
    unsigned type;
    unsigned value;
} sym;

/* The name as BRF has it: without one leading underscore. NULL if it does not fit. */
static const char *brf_name(const char *name)
{
    uint8_t packed[6];
    if (name[0] == '_')
    {
        name++;
    }
    return brf_pack_name(name, 1, packed) == 0 ? name : NULL;
}

uint8_t *aout2brf(const uint8_t *obj, size_t len, size_t *out_len, char *why, size_t why_size)
{
    unsigned ntext;
    unsigned ndata;
    unsigned nbss;
    unsigned nsymwords;
    unsigned nzp;
    unsigned nsyms;
    unsigned i;
    size_t text_at;
    size_t rel_at;
    size_t sym_at;
    size_t str_at;
    size_t str_len;
    sym *syms = NULL;
    const char *main_name = NULL;
    uint16_t *run = NULL;
    size_t nrun = 0;
    brf_writer w;
    int main_done = 0;
    unsigned nmoved = 0;
    unsigned moved_done = 0; /* stabs AOUT16_N_ENTRY: read, used */

    brf_writer_init(&w);
#define FAIL(...)                                                                                  \
    do                                                                                             \
    {                                                                                              \
        snprintf(why, why_size, __VA_ARGS__);                                                      \
        free(syms);                                                                                \
        free(run);                                                                                 \
        free(w.data);                                                                              \
        return NULL;                                                                               \
    } while (0)

    if (len < AOUT16_HEADER_BYTES || rd16(obj + AOUT16_HDR_MAGIC) != AOUT16_MAGIC)
    {
        FAIL("not an nd100-as object file (the first word is not 407B)");
    }
    ntext = rd16(obj + AOUT16_HDR_TEXT);
    ndata = rd16(obj + AOUT16_HDR_DATA);
    nbss = rd16(obj + AOUT16_HDR_BSS);
    nsymwords = rd16(obj + AOUT16_HDR_SYMS);
    nzp = rd16(obj + AOUT16_HDR_ZEROPAGE);
    if (ndata != 0 || nbss != 0)
    {
        FAIL("the object has a data or bss segment (%u and %u words): only the text segment "
             "is turned into BRF. A one-bank PLANC-100 unit is one area with data and code "
             "in it, so the compiler writes everything into the text segment",
             ndata, nbss);
    }
    if (nzp != 0)
    {
        FAIL("the object has a zero page (%u words)", nzp);
    }
    text_at = AOUT16_HEADER_BYTES;
    rel_at = text_at + ((size_t)AOUT16_WORD_BYTES * ntext);
    sym_at = rel_at + ((size_t)AOUT16_WORD_BYTES * ntext);
    nsyms = nsymwords / AOUT16_SYMBOL_WORDS; /* 8 bytes = 4 words each */
    str_at = sym_at + ((size_t)AOUT16_SYMBOL_BYTES * nsyms);
    if (str_at + AOUT16_STRING_FIRST_NAME > len)
    {
        FAIL("the object file is shorter than its header says");
    }
    str_len = (size_t)rd32(obj + str_at);
    if (str_len < AOUT16_STRING_FIRST_NAME || str_at + str_len > len ||
        obj[str_at + str_len - 1] != 0)
    {
        FAIL("the string table of the object file is damaged");
    }

    syms = (sym *)calloc(nsyms ? nsyms : 1u, sizeof *syms);
    run = (uint16_t *)malloc((ntext ? ntext : 1u) * sizeof *run);
    if (syms == NULL || run == NULL)
    {
        FAIL("out of memory");
    }
    for (i = 0; i < nsyms; i++)
    {
        const uint8_t *e = obj + sym_at + ((size_t)AOUT16_SYMBOL_BYTES * i);
        unsigned long strx = rd32(e + AOUT16_SYM_STRX);
        if (strx < AOUT16_STRING_FIRST_NAME || strx >= str_len)
        {
            FAIL("symbol %u of the object file has no name", i);
        }
        syms[i].name = (const char *)obj + str_at + strx;
        syms[i].type = rd16(e + AOUT16_SYM_TYPE);
        syms[i].value = rd16(e + AOUT16_SYM_VALUE);
        if (syms[i].type == AOUT16_N_MAIN)
        {
            if (main_name != NULL)
            {
                FAIL("two stabs name a main routine: %s and %s", main_name, syms[i].name);
            }
            main_name = syms[i].name;
        }
        else if (syms[i].type == AOUT16_N_ENTRY)
        {
            nmoved++; /* looked up by name where the entry is written */
        }
        else if ((syms[i].type & ~AOUT16_N_EXT) > AOUT16_N_BSS)
        {
            FAIL("symbol %s has the type %XH, which is not handled", syms[i].name, syms[i].type);
        }
        else if ((syms[i].type & AOUT16_N_EXT) && (syms[i].type & ~AOUT16_N_EXT) != 0 &&
                 (syms[i].type & ~AOUT16_N_EXT) != AOUT16_N_TEXT)
        {
            FAIL("the global symbol %s is not in the text segment (type %XH)", syms[i].name,
                 syms[i].type);
        }
    }

    brf_begin_unit(&w, 1); /* LONGF: 7-character names, as PLANC-100 writes them */
    for (i = 0; i <= ntext; i++)
    {
        unsigned s;
        unsigned word;
        unsigned rel;
        unsigned kind;

        /* the entries that stand at this address */
        for (s = 0; s < nsyms; s++)
        {
            const char *bn;
            int is_main;
            if (syms[s].type != (AOUT16_N_TEXT | AOUT16_N_EXT) || syms[s].value != i)
            {
                continue;
            }
            brf_load_words(&w, run, nrun);
            nrun = 0;
            bn = brf_name(syms[s].name);
            if (bn == NULL)
            {
                FAIL("the name %s cannot be written into BRF (1 to 7 characters, capital "
                     "letters, digits and signs)",
                     syms[s].name);
            }
            is_main = main_name != NULL && strcmp(main_name, syms[s].name) == 0;
            if (is_main)
            {
                main_done = 1;
            }
            /*
             * RULE: a stab AOUT16_N_ENTRY with the name of this symbol moves the
             * address the entry gets by the stab's value, in words: SRL to that
             * address, the ENTR, SRL back to here.
             * WHY: that is what PLANC-100 F writes for an exported array whose lowest
             * index is not 0 - the name stands for the address index 0 would have:
             * "hi10(10:12)" as the first data-element is SRL 177767 ; ENTR HI10 ; SRL 1 ;
             * LNF 3, "bt2(2:7)" at word 4 is SRL 3 ; ENTR BT2 ; SRL 4 (tests/oracle100
             * MD2; docs/be-nd100/module-patterns.md 2). The assembler cannot give a
             * name a value that is not the place of a label, so the compiler says the
             * distance in a stab (aout2brf.h).
             * LIMIT: SRL counts the first word of the unit as 1, like LR (the address
             * 177767 above is ten words in front of word 1). A main entry is not moved.
             */
            {
                unsigned m;
                int found = 0;
                uint16_t there = 0;
                uint16_t here = (uint16_t)(i + 1u);
                for (m = 0; m < nsyms; m++)
                {
                    if (syms[m].type == AOUT16_N_ENTRY && strcmp(syms[m].name, syms[s].name) == 0)
                    {
                        if (found)
                        {
                            FAIL("two stabs move the entry %s", syms[s].name);
                        }
                        found = 1;
                        moved_done++;
                        there = (uint16_t)(i + 1u + syms[m].value);
                    }
                }
                if (found && is_main)
                {
                    FAIL("a stab moves the entry of the main routine %s", syms[s].name);
                }
                if (found && there != here)
                {
                    brf_group(&w, BRF_SRL, &there, 1);
                    brf_group_symbol(&w, BRF_ENTR, bn);
                    brf_group(&w, BRF_SRL, &here, 1);
                    continue;
                }
            }
            brf_group_symbol(&w, is_main ? BRF_MAIN : BRF_ENTR, bn);
        }
        if (i == ntext)
        {
            break;
        }

        word = rd16(obj + text_at + ((size_t)AOUT16_WORD_BYTES * i));
        rel = rd16(obj + rel_at + ((size_t)AOUT16_WORD_BYTES * i));
        kind = rel & AOUT16_REL_MASK;
        if (rel == 0 || (rel & AOUT16_REL_8))
        {
            /* An instruction whose displacement is the distance to a label in the text
             * (lda label, jmp label): the distance does not change when the unit is moved,
             * so the word is loaded as it is. Against anything else it cannot be right. */
            if ((rel & AOUT16_REL_8) && kind != AOUT16_REL_TEXT)
            {
                FAIL("text word %oB: an 8-bit displacement relocated against something "
                     "other than the text segment (relocation word %oB)",
                     i, rel);
            }
            run[nrun++] = (uint16_t)word;
            continue;
        }
        brf_load_words(&w, run, nrun);
        nrun = 0;
        if (kind == AOUT16_REL_TEXT)
        {
            uint16_t v = (uint16_t)(word + 1u); /* see aout2brf.h: the linker takes 1 off */
            brf_group(&w, BRF_LR, &v, 1);
        }
        else if (kind == AOUT16_REL_UNDEXT)
        {
            unsigned n = rel >> AOUT16_REL_SYMBOL_SHIFT;
            const char *bn;
            if (n >= nsyms)
            {
                FAIL("text word %oB refers to symbol %u, which the object does not have", i, n);
            }
            if (word != 0)
            {
                FAIL("text word %oB: %s plus %u - a BRF reference cannot carry a number "
                     "to add",
                     i, syms[n].name, word);
            }
            bn = brf_name(syms[n].name);
            if (bn == NULL)
            {
                FAIL("the name %s cannot be written into BRF (1 to 7 characters, capital "
                     "letters, digits and signs)",
                     syms[n].name);
            }
            brf_group_symbol(&w, BRF_REF, bn);
        }
        else
        {
            FAIL("text word %oB has the relocation word %oB, which is not handled", i, rel);
        }
    }
    brf_load_words(&w, run, nrun);
    if (main_name != NULL && !main_done)
    {
        FAIL("a stab names the main routine %s, but no global symbol in the text has that "
             "name",
             main_name);
    }
    if (moved_done != nmoved)
    {
        FAIL("a stab moves an entry that is no global symbol in the text (%u stabs, %u "
             "entries found)",
             nmoved, moved_done);
    }
    brf_end_unit(&w);
    brf_eof(&w);
    if (w.failed)
    {
        FAIL("out of memory");
    }
#undef FAIL
    free(syms);
    free(run);
    *out_len = w.len;
    return w.data;
}
