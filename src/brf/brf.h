/*
 * brf.h - BRF, the binary relocatable format of the ND-100: a reader and a writer.
 *
 * BRF is what PLANC-100 writes and what the BRF-LINKER loads into a :PROG file. The format
 * is in "ND Relocating Loader", ND-60.066.04, chapter 2 ("RL nnnn" below is a line of that
 * manual). Every rule here was also checked against real files: the objects PLANC-100 F
 * wrote for the probes in tests/oracle100 and the library PLANC-1BANK-F00
 * (docs/be-nd100/brf-decoded.md, "BD n" below is a section of it).
 *
 * A BRF file is a row of groups. A group is one control byte, then for some control
 * numbers a symbol, then a fixed number of 16-bit words, high byte first (RL 1311, BD 1).
 * A unit runs from BEG to END; END is followed by a checksum word.
 */
#ifndef NDBRF_BRF_H
#define NDBRF_BRF_H

#include <stddef.h>
#include <stdint.h>

/* Control numbers (RL 1330-1410). Only the ones met in a real file or written here have a
 * name; brf_group_shape knows the word count of all of them. */
enum {
    BRF_FEED  = 000,    /* nothing: blank tape between units                              */
    BRF_LF    = 001,    /* load one word as it is                                         */
    BRF_LR    = 002,    /* load one word plus the program base of the unit                */
    BRF_LC    = 003,    /* load one word plus the COMMON base                             */
    BRF_AFR   = 006,    /* add W1 to the word already loaded at W2 + program base         */
    BRF_AFL   = 011,    /* move the load address W1 words on                              */
    BRF_SRL   = 012,    /* set the load address to W1 + program base. PLANC-100 F writes
                           it round the ENTR of an exported array whose lowest index is
                           not 0 (docs/be-nd100/module-patterns.md 2)                     */
    BRF_MAIN  = 014,    /* the symbol is the start address of the program                 */
    BRF_LIBR  = 015,    /* the unit is only loaded if the symbol is wanted                */
    BRF_ENTR  = 016,    /* the symbol gets the value of the load address                  */
    BRF_BEG   = 017,    /* a unit begins                                                  */
    BRF_REF   = 020,    /* the word at the load address refers to the symbol              */
    BRF_END   = 021,    /* a unit ends; the checksum word follows                         */
    BRF_EOF   = 023,    /* nothing more to load from this file                            */
    BRF_LNF   = 024,    /* W1 = n, then n words loaded as they are                        */
    BRF_STAMP = 030,    /* not in the manual: W1 = n, then n words of text (BD 4)         */
    BRF_LONGF = 032     /* the symbols of this unit are 6 bytes, not 4                    */
};

/* The most characters a symbol has: seven, in six bytes of six-bit code (RL 1311, BD 2). */
#define BRF_NAME_MAX 7

/* What a control number is followed by. Returns 0 for a control number the manual does
 * not have (and that no real file showed).
 *   *has_symbol  1: a symbol follows the control byte
 *   *nwords      the number of words after that; -1: the first word is a count and that
 *                many more words follow (LNF, the stamp group) */
int brf_group_shape(int control, int *has_symbol, int *nwords);

/* The short name of a control number as the linker's LIST-BRF-CODE prints it, or "?". */
const char *brf_group_name(int control);

/*
 * The six-bit code of a symbol (BD 2): the characters 40B to 137B of ASCII, each cut to its
 * low six bits - 'A' is 01, 'Z' is 32B, '5' is 65B. The name stands at the right end of the
 * field and the bits in front of it are zero.
 *
 * brf_pack_name: `name` into `out` (4 bytes, or 6 with `longf`). Returns 0, or -1 if the
 * name is empty, too long for the field (5 characters in 4 bytes, 7 in 6) or holds a
 * character the code does not have (a small letter, '@', a blank).
 * brf_unpack_name: the other way; `name` needs BRF_NAME_MAX + 2 bytes.
 */
int  brf_pack_name(const char *name, int longf, uint8_t *out);
void brf_unpack_name(const uint8_t *in, int longf, char *name);

/* ---- writer ---------------------------------------------------------------------------- */

typedef struct {
    uint8_t *data;      /* the file so far; the caller frees it */
    size_t   len, cap;
    uint16_t sum;       /* of the unit that is open (RL: checksum; BD 3) */
    int      longf;     /* the unit that is open has 6-byte symbols */
    int      failed;    /* out of memory, or a name that could not be packed */
} brf_writer;

void brf_writer_init(brf_writer *w);
void brf_begin_unit(brf_writer *w, int longf);                      /* BEG and, if asked, LONGF */
void brf_group(brf_writer *w, int control, const uint16_t *words, size_t nwords);
void brf_group_symbol(brf_writer *w, int control, const char *name);   /* MAIN, LIBR, ENTR, REF */
void brf_load_words(brf_writer *w, const uint16_t *words, size_t nwords);   /* one LNF group */
void brf_end_unit(brf_writer *w);                                   /* END and the checksum */
void brf_eof(brf_writer *w);

/* ---- reader ---------------------------------------------------------------------------- */

typedef struct {
    size_t   at;            /* byte offset of the control byte in the file */
    int      control;
    char     name[BRF_NAME_MAX + 2];   /* the symbol, or "" */
    const uint8_t *words;   /* the words of the group, high byte first; for LNF and the
                               stamp group the count word is NOT included */
    size_t   nwords;
    uint16_t load_address;  /* where the unit's load address stood before this group,
                               counted from 0 at BEG */
    int      checksum_ok;   /* END only: 1 if the sum of the unit and the checksum is 0 */
} brf_record;

typedef struct {
    const uint8_t *data;
    size_t   len, pos;
    int      longf;
    uint16_t sum;
    uint16_t clc;
} brf_reader;

void brf_reader_init(brf_reader *r, const uint8_t *data, size_t len);
/* The next group that is not FEED. Returns 1, 0 at the end of the data, -1 if the data
 * stops inside a group or holds a control number that is not known. */
int  brf_next(brf_reader *r, brf_record *rec);

/* ---- what a unit stands for ------------------------------------------------------------ */

/*
 * One unit, loaded the way the loader would load it at address 0 - but with every word
 * still saying what KIND of word it is. Two objects that give the same image make the
 * same program in every link, whatever groups they are written with:
 *
 *   BRF_W_PLAIN     the word is loaded as it is                 (LF, LNF, the zeros of AFL)
 *   BRF_W_RELATIVE  the word plus the place of the unit         (LR)
 *   BRF_W_EXTERNAL  the address of the symbol `name`            (REF)
 *
 * A relative word keeps the number the file gives it, which counts the first word of the
 * unit as 1 (brf-decoded.md section 5). AFR adds to a word already loaded and leaves its
 * kind as it is: "LR 0" with "AFR 527,522" is the same word as "LR 527".
 */
enum { BRF_W_PLAIN, BRF_W_RELATIVE, BRF_W_EXTERNAL };

typedef struct {
    uint16_t value;
    uint8_t  kind;
    char     name[BRF_NAME_MAX + 2];   /* BRF_W_EXTERNAL */
} brf_word;

typedef struct {
    char     name[BRF_NAME_MAX + 2];
    uint16_t address;                  /* from 0; an entry in front of the unit's first
                                          word (SRL) counts down from 0 in 16 bits */
    int      is_main;
} brf_entry;

typedef struct {
    brf_word  *words;
    size_t     nwords;
    brf_entry *entries;
    size_t     nentries;
} brf_image;

/* Loads the first unit of a BRF file. Returns 0, or -1 with a message in `why`: the data
 * is not BRF, the checksum is wrong, or the unit holds a group that is not built here
 * (only BEG, LONGF, LF, LR, LNF, AFL, AFR, REF, MAIN, ENTR, END are - the groups PLANC-100
 * F writes for a one-bank unit that is not a library - and SRL where it only moves the
 * address an ENTR gets: words loaded behind an SRL that moved the load address away
 * from the end of the unit are refused). */
int  brf_load_image(const uint8_t *data, size_t len, brf_image *img, char *why, size_t why_size);
void brf_free_image(brf_image *img);
/* 1 if the two images are the same word for word and entry for entry; else 0, and `why`
 * names the first difference. */
int  brf_same_image(const brf_image *a, const brf_image *b, char *why, size_t why_size);

#endif /* NDBRF_BRF_H */
