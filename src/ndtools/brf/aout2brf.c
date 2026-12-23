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
static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)rd16(p) | ((uint32_t)rd16(p + 2) << 16);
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

/* The state of one conversion; the helpers below each do one step of aout2brf. */
typedef struct
{
    const uint8_t *obj;
    size_t len;
    char *why;
    size_t why_size;
    unsigned ntext;
    unsigned ndata; /* words of the data segment: only in a two-bank object */
    unsigned nsyms;
    int two_bank;   /* a stab AOUT16_N_OPT "two-bank" (aout2brf.h) */
    int in_data;    /* the words being written are the data segment's */
    size_t text_at;
    size_t data_at;
    size_t rel_at;
    size_t sym_at;
    size_t str_at;
    size_t str_len;
    sym *syms;
    const char *main_name;
    uint16_t *run;
    size_t nrun;
    brf_writer w;
    int main_done;
    unsigned nmoved;
    unsigned moved_done; /* stabs AOUT16_N_ENTRY: read, used */
} conv;

/* Gives up a step: writes the reason, returns -1 from the helper. */
#define FAIL(cv, ...)                                                                              \
    do                                                                                             \
    {                                                                                              \
        snprintf((cv)->why, (cv)->why_size, __VA_ARGS__);                                          \
        return -1;                                                                                 \
    } while (0)

/* Reads and checks the header; sets the sizes and the places of the parts in *cv. */
static int read_header(conv *cv)
{
    const uint8_t *obj = cv->obj;
    unsigned nbss;
    unsigned nsymwords;
    unsigned nzp;

    if (cv->len < AOUT16_HEADER_BYTES || rd16(obj + AOUT16_HDR_MAGIC) != AOUT16_MAGIC)
    {
        FAIL(cv, "not an nd100-as object file (the first word is not 407B)");
    }
    cv->ntext = rd16(obj + AOUT16_HDR_TEXT);
    cv->ndata = rd16(obj + AOUT16_HDR_DATA);
    nbss = rd16(obj + AOUT16_HDR_BSS);
    nsymwords = rd16(obj + AOUT16_HDR_SYMS);
    nzp = rd16(obj + AOUT16_HDR_ZEROPAGE);
    if (nbss != 0)
    {
        FAIL(cv, "the object has a bss segment (%u words): PLANC-100 writes no such area", nbss);
    }
    if (nzp != 0)
    {
        FAIL(cv, "the object has a zero page (%u words)", nzp);
    }
    cv->text_at = AOUT16_HEADER_BYTES;
    cv->data_at = cv->text_at + ((size_t)AOUT16_WORD_BYTES * cv->ntext);
    cv->rel_at = cv->data_at + ((size_t)AOUT16_WORD_BYTES * cv->ndata);
    cv->sym_at = cv->rel_at + ((size_t)AOUT16_WORD_BYTES * (cv->ntext + cv->ndata));
    cv->nsyms = nsymwords / AOUT16_SYMBOL_WORDS; /* 8 bytes = 4 words each */
    cv->str_at = cv->sym_at + ((size_t)AOUT16_SYMBOL_BYTES * cv->nsyms);
    if (cv->str_at + AOUT16_STRING_FIRST_NAME > cv->len)
    {
        FAIL(cv, "the object file is shorter than its header says");
    }
    cv->str_len = (size_t)rd32(obj + cv->str_at);
    if (cv->str_len < AOUT16_STRING_FIRST_NAME || cv->str_at + cv->str_len > cv->len ||
        obj[cv->str_at + cv->str_len - 1] != 0)
    {
        FAIL(cv, "the string table of the object file is damaged");
    }
    return 0;
}

/* Allocates the symbol table and the run of words, and reads and checks the symbols. */
static int read_symbols(conv *cv)
{
    const uint8_t *obj = cv->obj;
    sym *syms;
    unsigned i;

    cv->syms = (sym *)calloc(cv->nsyms ? cv->nsyms : 1u, sizeof *cv->syms);
    cv->run = (uint16_t *)malloc((cv->ntext + cv->ndata ? cv->ntext + cv->ndata : 1u) *
                                 sizeof *cv->run);
    if (cv->syms == NULL || cv->run == NULL)
    {
        FAIL(cv, "out of memory");
    }
    syms = cv->syms;
    for (i = 0; i < cv->nsyms; i++)
    {
        const uint8_t *e = obj + cv->sym_at + ((size_t)AOUT16_SYMBOL_BYTES * i);
        uint32_t strx = rd32(e + AOUT16_SYM_STRX);
        if (strx < AOUT16_STRING_FIRST_NAME || strx >= cv->str_len)
        {
            FAIL(cv, "symbol %u of the object file has no name", i);
        }
        syms[i].name = (const char *)obj + cv->str_at + strx;
        syms[i].type = rd16(e + AOUT16_SYM_TYPE);
        syms[i].value = rd16(e + AOUT16_SYM_VALUE);
        /* a relocation word names an undefined symbol by its number in 12 bits: nd100-as writes
         * the wrong symbol, without a message, for one numbered 4096 or more (measured on
         * CHATSV). Other symbols are never named that way, so there may be more of them (the
         * line entries of planc -g; planc names every undefined one first, emit100.c
         * dbg_names). */
        if (i >= AOUT16_MAX_SYMBOLS && syms[i].type == (AOUT16_N_UNDF | AOUT16_N_EXT))
        {
            FAIL(cv, "the undefined symbol %s has the number %u; nd100-as numbers them in 12 bits"
                 " and writes the wrong symbol into a relocation word above %u", syms[i].name, i,
                 AOUT16_MAX_SYMBOLS - 1u);
        }
        if (syms[i].type == AOUT16_N_MAIN)
        {
            if (cv->main_name != NULL)
            {
                FAIL(cv, "two stabs name a main routine: %s and %s", cv->main_name,
                     syms[i].name);
            }
            cv->main_name = syms[i].name;
        }
        else if (syms[i].type == AOUT16_N_ENTRY)
        {
            cv->nmoved++; /* looked up by name where the entry is written */
        }
        else if (syms[i].type == AOUT16_N_OPT)
        {
            if (strcmp(syms[i].name, AOUT16_OPT_TWO_BANK) != 0)
            {
                FAIL(cv, "the option stab \"%s\" is not known", syms[i].name);
            }
            cv->two_bank = 1;
        }
        else if ((syms[i].type & 0xffu) == AOUT16_N_SO || (syms[i].type & 0xffu) == AOUT16_N_SOL ||
                 (syms[i].type & 0xffu) == AOUT16_N_SLINE || syms[i].type == AOUT16_N_STSYM ||
                 syms[i].type == AOUT16_N_FUN || syms[i].type == AOUT16_N_LSYM)
        {
            /* planc -g: source file and line entries, for the debugger only */
        }
        else if ((syms[i].type & ~AOUT16_N_EXT) > AOUT16_N_BSS)
        {
            FAIL(cv, "symbol %s has the type %XH, which is not handled", syms[i].name,
                 syms[i].type);
        }
        else if ((syms[i].type & AOUT16_N_EXT) && (syms[i].type & ~AOUT16_N_EXT) != 0 &&
                 (syms[i].type & ~AOUT16_N_EXT) != AOUT16_N_TEXT)
        {
            FAIL(cv, "the global symbol %s is not in the text segment (type %XH)", syms[i].name,
                 syms[i].type);
        }
    }
    if (cv->ndata != 0 && !cv->two_bank)
    {
        FAIL(cv,
             "the object has a data segment (%u words) but no two-bank stab: a one-bank "
             "PLANC-100 unit is one area with data and code in it, so the compiler writes "
             "everything into the text segment",
             cv->ndata);
    }
    return 0;
}

/* Writes the entry (or main) group of global symbol number s, which stands at text word i. */
static int emit_entry(conv *cv, unsigned s, unsigned i)
{
    const sym *syms = cv->syms;
    const char *bn;
    int is_main;
    unsigned m;
    int found = 0;
    uint16_t there = 0;
    uint16_t here = (uint16_t)(i + 1u);

    brf_load_words(&cv->w, cv->run, cv->nrun);
    cv->nrun = 0;
    bn = brf_name(syms[s].name);
    if (bn == NULL)
    {
        FAIL(cv,
             "the name %s cannot be written into BRF (1 to 7 characters, capital "
             "letters, digits and signs)",
             syms[s].name);
    }
    is_main = cv->main_name != NULL && strcmp(cv->main_name, syms[s].name) == 0;
    if (is_main)
    {
        cv->main_done = 1;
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
    for (m = 0; m < cv->nsyms; m++)
    {
        if (syms[m].type == AOUT16_N_ENTRY && strcmp(syms[m].name, syms[s].name) == 0)
        {
            if (found)
            {
                FAIL(cv, "two stabs move the entry %s", syms[s].name);
            }
            found = 1;
            cv->moved_done++;
            there = (uint16_t)(i + 1u + syms[m].value);
        }
    }
    if (found && is_main)
    {
        FAIL(cv, "a stab moves the entry of the main routine %s", syms[s].name);
    }
    if (found && there != here)
    {
        brf_group(&cv->w, BRF_SRL, &there, 1);
        brf_group_symbol(&cv->w, BRF_ENTR, bn);
        brf_group(&cv->w, BRF_SRL, &here, 1);
        return 0;
    }
    brf_group_symbol(&cv->w, is_main ? BRF_MAIN : BRF_ENTR, bn);
    return 0;
}

/* Turns word i of the text, or of the data segment when cv->in_data is set, into a loaded
 * word, a LR (LRP, LRD) group or a REF group. */
static int emit_text_word(conv *cv, unsigned i)
{
    const uint8_t *obj = cv->obj;
    size_t from = cv->in_data ? cv->data_at : cv->text_at;
    unsigned relno = cv->in_data ? cv->ntext + i : i; /* the relocation words: text, then data */
    unsigned word = rd16(obj + from + ((size_t)AOUT16_WORD_BYTES * i));
    unsigned rel = rd16(obj + cv->rel_at + ((size_t)AOUT16_WORD_BYTES * relno));
    unsigned kind = rel & AOUT16_REL_MASK;

    if (rel == 0 || (rel & AOUT16_REL_8))
    {
        /* An instruction whose displacement is the distance to a label in the text
         * (lda label, jmp label): the distance does not change when the unit is moved,
         * so the word is loaded as it is. Against anything else it cannot be right. */
        if ((rel & AOUT16_REL_8) && (kind != AOUT16_REL_TEXT || cv->in_data))
        {
            FAIL(cv,
                 "text word %oB: an 8-bit displacement relocated against something "
                 "other than the text segment (relocation word %oB)",
                 i, rel);
        }
        cv->run[cv->nrun++] = (uint16_t)word;
        return 0;
    }
    brf_load_words(&cv->w, cv->run, cv->nrun);
    cv->nrun = 0;
    if (kind == AOUT16_REL_TEXT)
    {
        uint16_t v = (uint16_t)(word + 1u); /* see aout2brf.h: the linker takes 1 off */
        /* two-bank: the address of a word of the program area, LRP (aout2brf.h) */
        brf_group(&cv->w, cv->two_bank ? BRF_LRP : BRF_LR, &v, 1);
    }
    else if (kind == AOUT16_REL_DATA && cv->two_bank)
    {
        /* the assembler counts a data address from the start of the text: the data
         * segment's word k is ntext + k; LRD counts the first word of the data area as 1 */
        uint16_t v = (uint16_t)(word - cv->ntext + 1u);
        if (word < cv->ntext || word > cv->ntext + cv->ndata)
        {
            FAIL(cv, "word %oB holds the data address %oB, which is not in the data segment", i,
                 word);
        }
        brf_group(&cv->w, BRF_LRD, &v, 1);
    }
    else if (kind == AOUT16_REL_UNDEXT)
    {
        unsigned n = rel >> AOUT16_REL_SYMBOL_SHIFT;
        const char *bn;
        if (n >= cv->nsyms)
        {
            FAIL(cv, "text word %oB refers to symbol %u, which the object does not have", i, n);
        }
        if (word != 0)
        {
            FAIL(cv,
                 "text word %oB: %s plus %u - a BRF reference cannot carry a number "
                 "to add",
                 i, cv->syms[n].name, word);
        }
        bn = brf_name(cv->syms[n].name);
        if (bn == NULL)
        {
            FAIL(cv,
                 "the name %s cannot be written into BRF (1 to 7 characters, capital "
                 "letters, digits and signs)",
                 cv->syms[n].name);
        }
        brf_group_symbol(&cv->w, BRF_REF, bn);
    }
    else
    {
        FAIL(cv, "text word %oB has the relocation word %oB, which is not handled", i, rel);
    }
    return 0;
}

/* Writes the whole unit: for every text word the entries that stand at it, then the word.
 * `last`: the unit is the last of the file, EOF follows it. */
static int write_unit(conv *cv, int last)
{
    unsigned i;
    unsigned s;

    brf_begin_unit(&cv->w, 1); /* LONGF: 7-character names, as PLANC-100 writes them */
    if (cv->two_bank)
    {
        /* the data area first, in data mode, then the program area in program mode, each
         * counted from its own first word (aout2brf.h) */
        brf_group(&cv->w, BRF_DMO, NULL, 0);
        cv->in_data = 1;
        for (i = 0; i < cv->ndata; i++)
        {
            if (emit_text_word(cv, i) != 0)
            {
                return -1;
            }
        }
        brf_load_words(&cv->w, cv->run, cv->nrun);
        cv->nrun = 0;
        cv->in_data = 0;
        brf_group(&cv->w, BRF_PMO, NULL, 0);
    }
    for (i = 0; i <= cv->ntext; i++)
    {
        /* the entries that stand at this address */
        for (s = 0; s < cv->nsyms; s++)
        {
            if (cv->syms[s].type != (AOUT16_N_TEXT | AOUT16_N_EXT) || cv->syms[s].value != i)
            {
                continue;
            }
            if (emit_entry(cv, s, i) != 0)
            {
                return -1;
            }
        }
        if (i == cv->ntext)
        {
            break;
        }
        if (emit_text_word(cv, i) != 0)
        {
            return -1;
        }
    }
    brf_load_words(&cv->w, cv->run, cv->nrun);
    if (cv->main_name != NULL && !cv->main_done)
    {
        FAIL(cv,
             "a stab names the main routine %s, but no global symbol in the text has that "
             "name",
             cv->main_name);
    }
    if (cv->moved_done != cv->nmoved)
    {
        FAIL(cv,
             "a stab moves an entry that is no global symbol in the text (%u stabs, %u "
             "entries found)",
             cv->nmoved, cv->moved_done);
    }
    brf_end_unit(&cv->w);
    if (last)
    {
        brf_eof(&cv->w); /* one EOF behind the last unit only (aout2brf_units) */
    }
    if (cv->w.failed)
    {
        FAIL(cv, "out of memory");
    }
    return 0;
}

uint8_t *aout2brf(const uint8_t *obj, size_t len, size_t *out_len, char *why, size_t why_size)
{
    return aout2brf_units(&obj, &len, 1, out_len, why, why_size);
}

uint8_t *aout2brf_units(const uint8_t *const *objs, const size_t *lens, size_t nobjs,
                        size_t *out_len, char *why, size_t why_size)
{
    conv cv;
    brf_writer w;
    size_t k;

    brf_writer_init(&w);
    if (nobjs == 0)
    {
        snprintf(why, why_size, "no object to convert");
        return NULL;
    }
    for (k = 0; k < nobjs; k++)
    {
        memset(&cv, 0, sizeof cv);
        cv.obj = objs[k];
        cv.len = lens[k];
        cv.why = why;
        cv.why_size = why_size;
        cv.w = w; /* the units go one behind the other into the same file */
        if (read_header(&cv) != 0 || read_symbols(&cv) != 0 ||
            write_unit(&cv, k + 1 == nobjs) != 0)
        {
            free(cv.syms);
            free(cv.run);
            free(cv.w.data);
            if (nobjs > 1)
            {
                /* name the object: the reason stays as the step gave it, in front of it */
                char reason[400];
                snprintf(reason, sizeof reason, "%s", why);
                snprintf(why, why_size, "object %u of %u: %s", (unsigned)(k + 1),
                         (unsigned)nobjs, reason);
            }
            return NULL;
        }
        free(cv.syms);
        free(cv.run);
        w = cv.w;
    }
    *out_len = w.len;
    return w.data;
}

/* Adds text to the growing map; returns -1 when memory runs out. */
static int map_add(char **buf, size_t *len, size_t *cap, const char *text)
{
    size_t n = strlen(text);
    if (*len + n + 1 > *cap)
    {
        size_t want = (*cap ? *cap * 2 : 1024) + n;
        char *grown = (char *)realloc(*buf, want);
        if (grown == NULL)
        {
            return -1;
        }
        *buf = grown;
        *cap = want;
    }
    memcpy(*buf + *len, text, n + 1);
    *len += n;
    return 0;
}

/* Does an N_FUN stab (planc -g) stand at this text word? */
static int has_fun_at(const conv *cv, unsigned value)
{
    unsigned i;
    for (i = 0; i < cv->nsyms; i++)
    {
        if (cv->syms[i].type == AOUT16_N_FUN && cv->syms[i].value == value)
        {
            return 1;
        }
    }
    return 0;
}

/* The CODE line of a source line's address: "CODE:ADDRESS -> W1 W2 ..." (octal), the first words
 * of the text from text word `at` on that are loaded as they are (relocation word 0, or only an
 * 8-bit displacement against the text: emit_text_word), at most AOUT16_CODE_WORDS, ended by the
 * first word the linker changes. nd100x compares them with the words in memory when a breakpoint
 * at that address stops, so a stop counts only in this program: SINTRAN runs other programs at
 * the same virtual addresses on the same level with the same PCR (docs/BUGS.md P4). No line when
 * the first word is changed by the linker. */
static int code_row(const conv *cv, unsigned at, unsigned addr, char **map, size_t *mlen,
                    size_t *mcap)
{
    char row[160];
    size_t n;
    unsigned k;

    n = (size_t)snprintf(row, sizeof row, "CODE:%06o ->", addr);
    for (k = 0; k < AOUT16_CODE_WORDS && at + k < cv->ntext; k++)
    {
        unsigned i = at + k;
        unsigned rel = rd16(cv->obj + cv->rel_at + ((size_t)AOUT16_WORD_BYTES * i));
        if (!(rel == 0 || ((rel & AOUT16_REL_8) && (rel & AOUT16_REL_MASK) == AOUT16_REL_TEXT)))
        {
            break;
        }
        n += (size_t)snprintf(row + n, sizeof row - n, " %06o",
                              rd16(cv->obj + cv->text_at + ((size_t)AOUT16_WORD_BYTES * i)));
    }
    if (k == 0)
    {
        return 0;
    }
    snprintf(row + n, sizeof row - n, "\n");
    return map_add(map, mlen, mcap, row);
}

char *aout2brf_srcmap(const uint8_t *obj, size_t len, unsigned base, char *why, size_t why_size)
{
    conv cv;
    char *map = NULL;
    size_t mlen = 0;
    size_t mcap = 0;
    const char *file = "?";
    char row[512]; /* a line of the map: nd100x reads at most 512 bytes of one (libsymbols) */
    unsigned i;
    int bad = 0;

    memset(&cv, 0, sizeof cv);
    cv.obj = obj;
    cv.len = len;
    cv.why = why;
    cv.why_size = why_size;
    if (read_header(&cv) != 0 || read_symbols(&cv) != 0)
    {
        free(cv.syms);
        free(cv.run);
        return NULL;
    }
    /* the comment lines nd100-ld -m writes at the top of its .srcmap (nd100-ld/src/map.c) */
    bad |= map_add(&map, &mlen, &mcap,
                   "# Source map for nd100x DAP debugger\n# Format: filename:line -> address\n");
    for (i = 0; i < cv.nsyms && !bad; i++)
    {
        const sym *y = &cv.syms[i];
        unsigned low = y->type & 0xffu;
        unsigned addr = (base + y->value) & 0177777u;
        if (low == AOUT16_N_SO || low == AOUT16_N_SOL)
        {
            /* the source file of the line entries that follow it */
            if (y->name[0] != '\0')
            {
                file = y->name;
            }
        }
        else if (low == AOUT16_N_SLINE)
        {
            /* the line is the stab's name when that starts with a digit, else the high byte of
             * the type word: the rule of nd100-ld -m (nd100-ld/src/map.c, N_SLINE) */
            unsigned line = (y->name[0] >= '0' && y->name[0] <= '9')
                                ? (unsigned)strtoul(y->name, NULL, 10)
                                : (y->type >> 8) & 0xffu;
            snprintf(row, sizeof row, "%s:%u -> %06o\n", file, line, addr);
            bad |= map_add(&map, &mlen, &mcap, row);
            bad |= code_row(&cv, y->value, addr, &map, &mlen, &mcap);
        }
        else if (y->type == AOUT16_N_FUN)
        {
            /* a routine by its PLANC name at its first word (planc -g) */
            snprintf(row, sizeof row, "FUNC:%s -> %06o\n", y->name, addr);
            bad |= map_add(&map, &mlen, &mcap, row);
        }
        else if (y->type == AOUT16_N_LSYM)
        {
            /* "ROUTINE:NAME:TYPE" and the B displacement of the local's word, a number with sign
             * (the base is not added: it is no address) */
            snprintf(row, sizeof row, "LOCAL:%s -> %d\n", y->name, (int)(int16_t)y->value);
            bad |= map_add(&map, &mlen, &mcap, row);
        }
        else if (y->type == AOUT16_N_STSYM)
        {
            /* a data-element of the module: "NAME:TYPE" at its address, for the debugger's view of
             * the variables (nd100x libsymbols, srcmap_debug.c) */
            snprintf(row, sizeof row, "GLOBAL:%s -> %06o\n", y->name, addr);
            bad |= map_add(&map, &mlen, &mcap, row);
        }
        else if (y->type == (AOUT16_N_TEXT | AOUT16_N_EXT) && !has_fun_at(&cv, y->value))
        {
            /* a global routine (one that has no N_FUN stab of planc -g at the same word; with it,
             * the stab's name is the FUNC line, the name the LOCAL lines use): its name without one leading underscore, as nd100-ld -m and
             * the BRF unit name it */
            snprintf(row, sizeof row, "FUNC:%s -> %06o\n",
                     y->name[0] == '_' ? y->name + 1 : y->name, addr);
            bad |= map_add(&map, &mlen, &mcap, row);
        }
    }
    free(cv.syms);
    free(cv.run);
    if (bad)
    {
        free(map);
        snprintf(why, why_size, "out of memory");
        return NULL;
    }
    return map;
}
