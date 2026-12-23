/*
 * brf.c - BRF groups: their shapes, the six-bit names, the checksum; a writer and a reader.
 * See brf.h for the sources ("RL nnnn" = a line of ND-60.066.04, "BD n" = a section of
 * docs/be-nd100/brf-decoded.md).
 */
#include "brf.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The table of RL 1330-1410: for each control number whether a symbol follows and how many
 * words. -1 words: a count word and then that many words. shape 0: not a control number. */
typedef struct
{
    const char *name;   /* the short name the linker's LIST-BRF-CODE prints                  */
    signed char known;  /* 1: the control number exists and is read here; 0: refused          */
    signed char symbol; /* 1: a symbol (2 or 3 words, brf_pack_name) follows the control byte  */
    signed char words;  /* 16-bit words after the symbol; -1: first word is a count n, then
                           n more words                                                       */
} shape;

static const shape shapes[BRF_CONTROL_COUNT] = {
    /* 00 */ {"FEED", 1, 0, 0},
    {"LF", 1, 0, 1},
    {"LR", 1, 0, 1},
    {"LC", 1, 0, 1},
    /* 04 */ {"AFF", 1, 0, 2},
    {"ARF", 1, 0, 2},
    {"AFR", 1, 0, 2},
    {"ARR", 1, 0, 2},
    /* 10 */ {"SFL", 1, 0, 1},
    {"AFL", 1, 0, 1},
    {"SRL", 1, 0, 1},
    {"?", 0, 0, 0},
    /* 14 */ {"MAIN", 1, 1, 0},
    {"LIBR", 1, 1, 0},
    {"ENTR", 1, 1, 0},
    {"BEG", 1, 0, 0},
    /* 20 */ {"REF", 1, 1, 0},
    {"END", 1, 0, 1},
    {"INHB", 1, 0, 0},
    {"EOF", 1, 0, 0},
    /* 24 */ {"LNF", 1, 0, -1},
    {"RT", 1, 0, 1},
    {"ASF", 1, 1, 1},
    {"ADS", 1, 1, 0},
    /* 30: "not used" in the manual; PLANC-1BANK-F00 has one, shaped like LNF (BD 4) */
    /* 30 */ {"STAMP", 1, 0, -1},
    {"?", 0, 0, 0},
    {"LONG", 1, 0, 0},
    {"?", 0, 0, 0},
    /* 34 */ {"INL", 1, 0, 2},
    {"DBL", 1, 0, 3},
    {"RLL", 1, 0, 4},
    {"CXL", 1, 0, 7},
    /* 40 */ {"INC", 1, 1, 2},
    {"DBC", 1, 1, 3},
    {"RLC", 1, 1, 4},
    {"CXC", 1, 1, 7},
    /* 44 */ {"BYL", 1, 0, 2},
    {"BYC", 1, 1, 3},
    {"NWL", 1, 0, 1},
    {"DBG", 1, 0, 0},
    /* 50 */ {"PMO", 1, 0, 0},
    {"DMO", 1, 0, 0},
    {"LRP", 1, 0, 1},
    {"LRD", 1, 0, 1},
    /* 54: DIC, a table that ends with a word of -1, is not read here: no file with one
     * has been taken apart */
    /* 54 */ {"DIC", 0, 0, 0}};

int brf_group_shape(int control, int *has_symbol, int *nwords)
{
    if (control < 0 || control >= (int)(sizeof shapes / sizeof shapes[0]) || !shapes[control].known)
    {
        return 0;
    }
    *has_symbol = shapes[control].symbol;
    *nwords = shapes[control].words;
    return 1;
}

const char *brf_group_name(int control)
{
    if (control < 0 || control >= (int)(sizeof shapes / sizeof shapes[0]))
    {
        return "?";
    }
    return shapes[control].name;
}

int brf_pack_name(const char *name, int longf, uint8_t *out)
{
    size_t n = strlen(name);
    size_t i;
    size_t bytes = longf ? BRF_LONG_NAME_BYTES : BRF_SHORT_NAME_BYTES;
    size_t max =
        longf ? BRF_NAME_MAX : BRF_SHORT_NAME_MAX; /* 32 bits hold 5 characters and 2 spare bits */
    uint64_t bits = 0;

    if (n == 0 || n > max)
    {
        return -1;
    }
    for (i = 0; i < n; i++)
    {
        unsigned c = (unsigned char)name[i];
        /* 41B..137B without '@' (which would be the code 0, the filler) */
        if (c <= 0x20 || c > 0x5f || c == 0x40) /* not blank, not above 137B, not @ */
        {
            return -1;
        }
        bits = (bits << BRF_CHAR_BITS) | ((unsigned)c & BRF_CHAR_MASK);
    }
    for (i = 0; i < bytes; i++)
    {
        out[i] = (uint8_t)(bits >> (8 * (bytes - 1 - i)));
    }
    return 0;
}

void brf_unpack_name(const uint8_t *in, int longf, char *name)
{
    size_t bytes = longf ? BRF_LONG_NAME_BYTES : BRF_SHORT_NAME_BYTES;
    size_t chars = longf ? BRF_LONG_NAME_CHARS : BRF_SHORT_NAME_CHARS;
    size_t i;
    size_t n = 0;
    uint64_t bits = 0;

    for (i = 0; i < bytes; i++)
    {
        bits = (bits << 8) | in[i];
    }
    for (i = 0; i < chars; i++)
    {
        unsigned c = (unsigned)(bits >> (BRF_CHAR_BITS * (chars - 1 - i))) & BRF_CHAR_MASK;
        if (c == BRF_CHAR_FILLER)
        {
            continue; /* the filler in front of the name */
        }
        name[n++] = (char)(c < BRF_CHAR_LOWEST_ASCII ? c + BRF_CHAR_ASCII_OFFSET : c);
    }
    name[n] = 0;
}

/* ---- writer ---------------------------------------------------------------------------- */

void brf_writer_init(brf_writer *w)
{
    memset(w, 0, sizeof *w);
}

static void put(brf_writer *w, unsigned byte)
{
    if (w->failed)
    {
        return;
    }
    if (w->len == w->cap)
    {
        size_t cap = w->cap ? w->cap * 2 : 256;
        uint8_t *d = (uint8_t *)realloc(w->data, cap);
        if (d == NULL)
        {
            w->failed = 1;
            return;
        }
        w->data = d;
        w->cap = cap;
    }
    w->data[w->len++] = (uint8_t)byte;
}

/* A control byte counts as eight bits in the checksum (RL 1307). */
static void put_control(brf_writer *w, int control)
{
    put(w, (unsigned)control);
    w->sum = (uint16_t)(w->sum + control);
}

/* A word, high byte first, counts as sixteen bits. */
static void put_word(brf_writer *w, uint16_t v)
{
    put(w, v >> 8);
    put(w, v & 0xffu);
    w->sum = (uint16_t)(w->sum + v);
}

void brf_begin_unit(brf_writer *w, int longf)
{
    w->sum = 0;
    w->longf = longf;
    put_control(w, BRF_BEG);
    if (longf)
    {
        put_control(w, BRF_LONGF);
    }
}

void brf_group(brf_writer *w, int control, const uint16_t *words, size_t nwords)
{
    size_t i;
    put_control(w, control);
    for (i = 0; i < nwords; i++)
    {
        put_word(w, words[i]);
    }
}

void brf_group_symbol(brf_writer *w, int control, const char *name)
{
    uint8_t b[BRF_LONG_NAME_BYTES];
    size_t i;
    size_t n = w->longf ? BRF_LONG_NAME_BYTES : BRF_SHORT_NAME_BYTES;

    if (brf_pack_name(name, w->longf, b) != 0)
    {
        w->failed = 1;
        return;
    }
    put_control(w, control);
    /* a symbol counts as two or three words (RL 1307) */
    for (i = 0; i < n; i += 2)
    {
        put_word(w, (uint16_t)((b[i] << 8) | b[i + 1]));
    }
}

void brf_load_words(brf_writer *w, const uint16_t *words, size_t nwords)
{
    size_t i;
    if (nwords == 0)
    {
        return;
    }
    if (nwords > BRF_LNF_MAX_WORDS)
    { /* the count is one word */
        w->failed = 1;
        return;
    }
    put_control(w, BRF_LNF);
    put_word(w, (uint16_t)nwords);
    for (i = 0; i < nwords; i++)
    {
        put_word(w, words[i]);
    }
}

void brf_end_unit(brf_writer *w)
{
    uint16_t check;
    put_control(w, BRF_END);
    /* "Added together, complemented" (RL 1307). In every real unit looked at - all 117 of
     * PLANC-1BANK-F00 and the objects of the probes - the sum of everything from BEG to
     * END plus the checksum word is 0 in sixteen bits (BD 3): the complement is the two's
     * complement. (Counted again over 1313 of 1313 real units, 2026-10-12.)
     *
     * Our output must equal the real compiler's bytes here: every real unit has this
     * word. The NDInsight document BRF-FILE-FORMAT.md section 5 says "one's complement,
     * sum + checksum = 177777" - WRONG (doc bug 1 of docs/ndlink/measurements.md section 17). Do
     * not "fix" this line to ~sum. */
    check = (uint16_t)(0u - w->sum);
    put(w, check >> 8);
    put(w, check & 0xffu);
}

void brf_eof(brf_writer *w)
{
    put(w, BRF_EOF);
}

/* ---- reader ---------------------------------------------------------------------------- */

void brf_reader_init(brf_reader *r, const uint8_t *data, size_t len)
{
    memset(r, 0, sizeof *r);
    r->data = data;
    r->len = len;
}

static int take_word(brf_reader *r, uint16_t *v)
{
    if (r->len - r->pos < 2)
    {
        return 0;
    }
    *v = (uint16_t)((r->data[r->pos] << 8) | r->data[r->pos + 1]);
    r->pos += 2;
    r->sum = (uint16_t)(r->sum + *v);
    return 1;
}

/* Reads the symbol of a group (2 or 3 words, which count in the sum) into rec->name.
 * Returns 0, or -1 if the data ends inside it. */
static int take_symbol(brf_reader *r, brf_record *rec)
{
    size_t n = r->longf ? BRF_LONG_NAME_BYTES : BRF_SHORT_NAME_BYTES;
    size_t i;
    uint16_t v;
    if (r->len - r->pos < n)
    {
        return -1;
    }
    brf_unpack_name(r->data + r->pos, r->longf, rec->name);
    for (i = 0; i < n; i += 2)
    {
        if (!take_word(r, &v))
        {
            return -1;
        }
    }
    return 0;
}

/* How far the group moves the load address (RL 1330-1348). */
static void advance_load_address(brf_reader *r, const brf_record *rec, int control, int nwords)
{
    switch (control)
    {
    case BRF_LF:
    case BRF_LR:
    case BRF_LC:
    case BRF_REF:
    case BRF_LRP:
    case BRF_LRD:
        r->clc = (uint16_t)(r->clc + 1);
        break;
    case BRF_LNF:
        r->clc = (uint16_t)(r->clc + nwords);
        break;
    case BRF_AFL:
        r->clc = (uint16_t)(r->clc + ((rec->words[0] << 8) | rec->words[1]));
        break;
    default:
        break;
    }
}

/*
 * THE ORDER OF THE STEPS
 *
 * Rule: skip FEED bytes; read the control byte; look its shape up (an unknown control
 *   number stops the reader); at BEG reset the unit (4-byte symbols, sum 0, load address
 *   0); add the control byte to the sum; read the symbol, if any, as 2 or 3 words that
 *   count in the sum; for END read the checksum word WITHOUT adding it to the sum and
 *   compare; for LNF and STAMP read the count word first, then that many words; at the
 *   end move the load address as the group does.
 * Why this order: the checksum is over the bytes of the file in the order they lie, so
 *   the sum has to be taken as each part is read, and the END word must be left out of it.
 * Where: RL 1307 (what counts and how), RL 1330-1348 (how far each group moves the load
 *   address); the rest of the format is in the head of brf.h.
 * Limit: a unit's symbols are 6 bytes only after LONGF; a LONGF that comes later in the
 *   unit than a symbol would not be seen. 110 of the 117 units of PLANC-1BANK-F00 have a
 *   LONGF (brf-decoded.md section 5); in HELLO.BRF it is the group right after BEG.
 */
int brf_next(brf_reader *r, brf_record *rec)
{
    int control;
    int has_symbol;
    int nwords;
    uint16_t v;
    size_t i;

    while (r->pos < r->len && r->data[r->pos] == BRF_FEED)
    {
        r->pos++;
    }
    if (r->pos >= r->len)
    {
        return 0;
    }
    memset(rec, 0, sizeof *rec);
    rec->at = r->pos;
    control = r->data[r->pos++];
    if (!brf_group_shape(control, &has_symbol, &nwords))
    {
        return -1;
    }
    rec->control = control;
    if (control == BRF_BEG)
    { /* a unit starts with 4-byte symbols and a new sum */
        r->longf = 0;
        r->sum = 0;
        r->clc = 0;
    }
    if (control == BRF_LONGF)
    {
        r->longf = 1;
    }
    r->sum = (uint16_t)(r->sum + control);
    rec->load_address = r->clc;

    if (has_symbol && take_symbol(r, rec) != 0)
    {
        return -1;
    }
    if (control == BRF_END)
    {
        uint16_t sum = r->sum; /* the checksum word itself is not part of the sum */
        if (r->len - r->pos < 2)
        {
            return -1;
        }
        rec->words = r->data + r->pos;
        rec->nwords = 1;
        v = (uint16_t)((r->data[r->pos] << 8) | r->data[r->pos + 1]);
        r->pos += 2;
        rec->checksum_ok = (uint16_t)(sum + v) == 0;
        return 1;
    }
    if (nwords < 0)
    {
        if (!take_word(r, &v))
        {
            return -1;
        }
        nwords = v;
    }
    rec->words = r->data + r->pos;
    rec->nwords = (size_t)nwords;
    for (i = 0; i < (size_t)nwords; i++)
    {
        if (!take_word(r, &v))
        {
            return -1;
        }
    }

    advance_load_address(r, rec, control, nwords);
    return 1;
}

/* ---- what a unit stands for ------------------------------------------------------------ */

static brf_word *image_room(brf_image *img, size_t n)
{
    brf_word *w = (brf_word *)realloc(img->words, (n ? n : 1) * sizeof *w);
    if (w == NULL)
    {
        return NULL;
    }
    if (n > img->nwords)
    {
        memset(w + img->nwords, 0, (n - img->nwords) * sizeof *w);
    }
    img->words = w;
    return w;
}

/* Adds the entry (or main) of rec at the given address. Returns 0, or -1 with the reason. */
static int add_entry(brf_image *img, const brf_record *rec, uint16_t address, char *why,
                     size_t why_size)
{
    brf_entry *e = (brf_entry *)realloc(img->entries, (img->nentries + 1) * sizeof *e);
    if (e == NULL)
    {
        snprintf(why, why_size, "out of memory");
        return -1;
    }
    img->entries = e;
    e += img->nentries++;
    memset(e, 0, sizeof *e);
    snprintf(e->name, sizeof e->name, "%s", rec->name); /* same size as rec->name */
    e->address = address;
    e->is_main = rec->control == BRF_MAIN;
    return 0;
}

/* Two-bank: the area being loaded (words) and the one waiting (dwords) change places. */
static void swap_area(brf_image *img)
{
    brf_word *w = img->words;
    size_t n = img->nwords;
    img->words = img->dwords;
    img->nwords = img->ndwords;
    img->dwords = w;
    img->ndwords = n;
}

/* Sets the n words of rec that were just made room for at index at; w0 is the first word
 * of the group. */
static void fill_words(brf_image *img, const brf_record *rec, size_t at, size_t n, unsigned w0)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        brf_word *w = &img->words[at + i];
        if (rec->control == BRF_LNF)
        {
            w->value = (uint16_t)((rec->words[2 * i] << 8) | rec->words[(2 * i) + 1]);
        }
        else if (rec->control == BRF_LF)
        {
            w->value = (uint16_t)w0;
        }
        else if (rec->control == BRF_LR)
        {
            w->value = (uint16_t)w0;
            w->kind = BRF_W_RELATIVE;
        }
        else if (rec->control == BRF_LRP || rec->control == BRF_LRD)
        {
            w->value = (uint16_t)w0;
            w->kind = rec->control == BRF_LRP ? BRF_W_PROGRAM : BRF_W_DATA;
        }
        else if (rec->control == BRF_REF)
        {
            w->kind = BRF_W_EXTERNAL;
            snprintf(w->name, sizeof w->name, "%s", rec->name); /* same size as rec->name */
        }
    }
}

/* AFR: w0 is added to the word at w1, and w1 counts the first word as 1. Returns 0, or -1
 * with the reason (the group at byte `at`). */
static int apply_afr(brf_image *img, size_t at, unsigned w0, unsigned w1, char *why,
                     size_t why_size)
{
    if (w1 == 0 || w1 > img->nwords)
    {
        snprintf(why, why_size,
                 "AFR at byte %" PRIX64 "H changes word %o, which is not "
                 "loaded yet",
                 (uint64_t)at, w1);
        return -1;
    }
    img->words[w1 - 1].value = (uint16_t)(img->words[w1 - 1].value + w0);
    return 0;
}

/* Makes room for n words at index at and counts them in. Returns 0, or -1 with the reason
 * (the group at byte `rec_at`); words cannot be loaded while the load address is moved. */
static int make_room(brf_image *img, size_t at, size_t n, int moved, size_t rec_at, char *why,
                     size_t why_size)
{
    if (moved)
    {
        snprintf(why, why_size,
                 "words are loaded behind an SRL that moved the load "
                 "address away from the end of the unit (byte %" PRIX64 "H): not built into "
                 "the image loader",
                 (uint64_t)rec_at);
        return -1;
    }
    if (at + n > BRF_IMAGE_MAX_WORDS || image_room(img, at + n) == NULL)
    {
        snprintf(why, why_size, "the unit is longer than 64K words, or out of memory");
        return -1;
    }
    img->nwords = at + n;
    return 0;
}

/* The load address, counted from 0, that the SRL group with the word w0 asks for.
 *
 * RULE: SRL W1 sets the load address to W1, which counts the first word of
 * the unit as 1 like LR does. Here it is only followed as far as PLANC-100 F
 * uses it: to give an ENTR an address that is not the place of the words
 * that follow, and then to come back.
 * WHY: an exported array whose lowest index is not 0 is known to other
 * units by the address its index 0 WOULD have. "INTEGER ARRAY : hi10(10:12)"
 * as the first data-element of a module is SRL 177767 ; ENTR HI10 ; SRL 1 ;
 * LNF 3 (tests/oracle100 MD2, the first lines of the listing), and the
 * linker's map puts HI10 ten words in front of the array
 * (docs/be-nd100/module-patterns.md 2).
 * LIMIT: loading words at a moved address is not built - the check is in
 * brf_load_image, behind its switch.
 */
static uint16_t set_load_address(unsigned w0)
{
    return (uint16_t)(w0 - 1u);
}

int brf_load_image(const uint8_t *data, size_t len, brf_image *img, char *why, size_t why_size)
{
    brf_reader r;
    brf_record rec;
    int rc;
    int begun = 0;
    /* SRL: the load address was set to a place that is not the end of what is loaded.
     * `moved` is 1 while that holds and `loc` is the place, counted from 0. Only an ENTR
     * may stand there (see BRF_SRL below). */
    int moved = 0;
    uint16_t loc = 0;
    /* two-bank: 1 while the words go to the data area. The area being loaded is always
     * img->words; the other one waits in img->dwords and the two are swapped at a change
     * of mode (swap_area), and back at the END. */
    int in_data = 0;

    memset(img, 0, sizeof *img);
    brf_reader_init(&r, data, len);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        size_t at = img->nwords;
        size_t n = 0;
        unsigned w0 = rec.nwords > 0 ? (unsigned)((rec.words[0] << 8) | rec.words[1]) : 0;
        unsigned w1 = rec.nwords > 1 ? (unsigned)((rec.words[2] << 8) | rec.words[3]) : 0;

        if (!begun && rec.control != BRF_BEG)
        {
            snprintf(why, why_size, "the file does not start with BEG");
            return -1;
        }
        switch (rec.control)
        {
        case BRF_BEG:
            begun = 1;
            break;
        case BRF_LONGF:
            break;
        case BRF_LF:
        case BRF_LR:
        case BRF_LRP:
        case BRF_LRD:
        case BRF_REF:
            n = 1;
            break;
        case BRF_PMO:
        case BRF_DMO:
            img->two_bank = 1;
            if (in_data != (rec.control == BRF_DMO))
            {
                swap_area(img);
                in_data = !in_data;
            }
            break;
        case BRF_LNF:
            n = rec.nwords;
            break;
        case BRF_AFL: /* the load address moves on over zero words */
            n = w0;
            break;
        case BRF_SRL: /* see set_load_address; the check for moved words is behind this switch */
            if (img->two_bank)
            {
                snprintf(why, why_size, "SRL in a two-bank unit: not built into the image loader");
                return -1;
            }
            loc = set_load_address(w0);
            moved = (size_t)loc != img->nwords;
            break;
        case BRF_AFR:
            if (in_data)
            {
                snprintf(why, why_size,
                         "AFR in data mode at byte %" PRIX64 "H: not built into the image loader",
                         (uint64_t)rec.at);
                return -1;
            }
            if (apply_afr(img, rec.at, w0, w1, why, why_size) != 0)
            {
                return -1;
            }
            break;
        case BRF_MAIN:
        case BRF_ENTR:
            if (add_entry(img, &rec, moved ? loc : (uint16_t)img->nwords, why, why_size) != 0)
            {
                return -1;
            }
            img->entries[img->nentries - 1].in_data = in_data;
            break;
        case BRF_END:
            if (in_data)
            {
                swap_area(img); /* words is the program area again */
            }
            if (!rec.checksum_ok)
            {
                snprintf(why, why_size, "the checksum of the unit is wrong");
                return -1;
            }
            return 0;
        default:
            snprintf(why, why_size,
                     "group %s (%oB) at byte %" PRIX64 "H: not built into the image "
                     "loader",
                     brf_group_name(rec.control), (unsigned)rec.control, (uint64_t)rec.at);
            return -1;
        }
        if (n == 0)
        {
            continue;
        }
        if (make_room(img, at, n, moved, rec.at, why, why_size) != 0)
        {
            return -1;
        }
        fill_words(img, &rec, at, n, w0);
    }
    if (rc < 0)
    {
        snprintf(why, why_size, "the data is not BRF past byte %" PRIX64 "H", (uint64_t)r.pos);
    }
    else
    {
        snprintf(why, why_size, "the unit has no END");
    }
    return -1;
}

int brf_unit_at(const uint8_t *data, size_t len, size_t index, size_t *offset)
{
    brf_reader r;
    brf_record rec;
    size_t seen = 0;
    int rc;

    brf_reader_init(&r, data, len);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        if (rec.control != BRF_BEG)
        {
            continue;
        }
        if (seen == index)
        {
            *offset = rec.at;
            return 1;
        }
        seen++;
    }
    return rc < 0 ? -1 : 0;
}

void brf_free_image(brf_image *img)
{
    free(img->words);
    free(img->dwords);
    free(img->entries);
    memset(img, 0, sizeof *img);
}

/* Compares one area of two images; `area` names it in the message. */
static int same_words(const brf_word *aw, size_t an, const brf_word *bw, size_t bn,
                      const char *area, char *why, size_t why_size)
{
    static const char *const kinds[] = {"plain", "relative", "external", "program", "data"};
    size_t i;
    for (i = 0; i < an && i < bn; i++)
    {
        const brf_word *x = &aw[i];
        const brf_word *y = &bw[i];
        if (x->kind != y->kind || x->value != y->value || strcmp(x->name, y->name) != 0)
        {
            snprintf(why, why_size, "%sword %" PRIo64 ": %s %06o %s, the other has %s %06o %s",
                     area, (uint64_t)i, kinds[x->kind], (unsigned)x->value, x->name,
                     kinds[y->kind], (unsigned)y->value, y->name);
            return 0;
        }
    }
    if (an != bn)
    {
        snprintf(why, why_size, "%s%" PRIo64 " words, the other has %" PRIo64, area, (uint64_t)an,
                 (uint64_t)bn);
        return 0;
    }
    return 1;
}

int brf_same_image(const brf_image *a, const brf_image *b, char *why, size_t why_size)
{
    size_t i;
    if (a->two_bank != b->two_bank)
    {
        snprintf(why, why_size, "%s unit, the other is a %s one",
                 a->two_bank ? "a two-bank" : "a one-bank", b->two_bank ? "two-bank" : "one-bank");
        return 0;
    }
    if (!same_words(a->words, a->nwords, b->words, b->nwords, a->two_bank ? "program area " : "",
                    why, why_size) ||
        !same_words(a->dwords, a->ndwords, b->dwords, b->ndwords, "data area ", why, why_size))
    {
        return 0;
    }
    if (a->nentries != b->nentries)
    {
        snprintf(why, why_size, "%" PRIu64 " entries, the other has %" PRIu64,
                 (uint64_t)a->nentries, (uint64_t)b->nentries);
        return 0;
    }
    for (i = 0; i < a->nentries; i++)
    {
        const brf_entry *x = &a->entries[i];
        const brf_entry *y = &b->entries[i];
        if (strcmp(x->name, y->name) != 0 || x->address != y->address ||
            x->is_main != y->is_main || x->in_data != y->in_data)
        {
            snprintf(why, why_size, "entry %s at %o, the other has %s at %o", x->name,
                     (unsigned)x->address, y->name, (unsigned)y->address);
            return 0;
        }
    }
    return 1;
}
