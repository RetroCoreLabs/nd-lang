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
 *
 * BYTE LAYOUT (docs/be-nd100/brf-decoded.md sections 1 to 5 hold the dumps)
 *
 *     one group:   control byte | [symbol] | words ...
 *       control byte   one byte, the control number, octal 000 to 054 (enum below). There
 *                      are no bit fields: the number is the whole byte.
 *       symbol         only for the control numbers whose shape has one: MAIN, LIBR, ENTR,
 *                      REF, ASF, ADS, INC, DBC, RLC, CXC, BYC: 4 bytes
 *                      (2 words), or 6 bytes (3 words) after LONGF; six-bit characters
 *                      (brf_pack_name), high byte first
 *       words          a fixed number per control number (brf_group_shape), 16 bits each,
 *                      HIGH byte first. LNF and STAMP: the first word is a count n and n
 *                      words follow.
 *     one unit:    BEG [LONGF] groups ... END checksum      (the checksum is one word)
 *     one file:    unit unit ... [EOF]; FEED bytes (000) between units are blank tape
 *
 * THE CHECKSUM (RL 1307, BD 3). The 16-bit sum of everything from the BEG control byte up
 * to and including the END control byte (control bytes count as 8 bits, words as 16, a
 * symbol as 2 or 3 words), then the TWO'S COMPLEMENT of that sum is stored, so that
 * sum + checksum = 0 in 16 bits. Measured in 1313 of 1313 real units (BD 3).
 * WHERE THE OLD DOCUMENT IS WRONG (docs/ndlink/measurements.md section 17.3, doc bug 1):
 * NDInsight SINTRAN/File-Formats/BRF-FILE-FORMAT.md section 5 and section 9 fact 2, and
 * BRF-GHIDRA-LOADER-HANDOFF.md section 2, say the checksum is the ONE'S complement
 * ((sum + checksum) AND 177777 = 177777, "verified against 348 units"). It is not: with
 * that document's own definition of the sum, sum + checksum is 0 in all 1313 units.
 * Example, tests/nd100-golden/HELLO.BRF: the END group at offset 7FH is 11 B9 FD; the sum
 * is 043003 octal and B9FD is 134775 octal, together 200000 octal = 0 in 16 bits.
 *
 * RELATIVE ADDRESSES (BD 5, doc bug 2). A relative word (LR, SRL, AFR's second word) counts
 * the FIRST WORD OF THE UNIT AS 1: "LR W1" loads L + W1 - 1, where L is the load address
 * of the unit's first word. BRF-FILE-FORMAT.md section 3 (and the handoff's linker) say
 * "W1 + PB with PB = the load address at BEG", which puts every word one too high for
 * PLANC-100 F units; 6133 LR words in 370 programs agree with "- 1", none the other way.
 * Not checked: a unit made by the MAC assembler (no real pair at hand).
 */
#ifndef NDBRF_BRF_H
#define NDBRF_BRF_H

#include <stddef.h>
#include <stdint.h>

/* Control numbers (RL 1330-1410). Only the ones met in a real file or written here have a
 * name; brf_group_shape knows the word count of all of them. */
enum
{
    BRF_FEED = 000,  /* nothing: blank tape between units                              */
    BRF_LF = 001,    /* load one word as it is                                         */
    BRF_LR = 002,    /* load one word plus the program base of the unit                */
    BRF_LC = 003,    /* load one word plus the COMMON base                             */
    BRF_AFR = 006,   /* add W1 to the word already loaded at W2 + program base         */
    BRF_AFL = 011,   /* move the load address W1 words on                              */
    BRF_SRL = 012,   /* set the load address to W1 + program base. PLANC-100 F writes
                           it round the ENTR of an exported array whose lowest index is
                           not 0 (docs/be-nd100/module-patterns.md 2)                     */
    BRF_MAIN = 014,  /* the symbol is the start address of the program                 */
    BRF_LIBR = 015,  /* the unit is only loaded if the symbol is wanted                */
    BRF_ENTR = 016,  /* the symbol gets the value of the load address                  */
    BRF_BEG = 017,   /* a unit begins                                                  */
    BRF_REF = 020,   /* the word at the load address refers to the symbol              */
    BRF_END = 021,   /* a unit ends; the checksum word follows                         */
    BRF_EOF = 023,   /* nothing more to load from this file                            */
    BRF_LNF = 024,   /* W1 = n, then n words loaded as they are                        */
    BRF_STAMP = 030, /* not in the manual: W1 = n, then n words of text (BD 4)         */
    BRF_LONGF = 032, /* the symbols of this unit are 6 bytes, not 4                    */
    BRF_PMO = 050,   /* program mode: what follows is loaded into the program area of a
                           two-bank unit, at its own load address (TB1)                  */
    BRF_DMO = 051,   /* data mode: the same for the data area                          */
    BRF_LRP = 052,   /* load one word plus the program base: in a two-bank unit the
                           address of a word of the program area, counted from 1 like LR
                           (TB1: LRP 1 for the routine at the first word)                 */
    BRF_LRD = 053    /* the same for the data area (TB1: LRD 1 for the address of the
                           stack, the first data-element)                                 */
};

/* The most characters a symbol has: seven, in six bytes of six-bit code (RL 1311, BD 2). */
#define BRF_NAME_MAX 7

/*
 * THE SIX-BIT NAME CODE (BD 2). A symbol is written as six-bit characters packed into 4
 * bytes (a short symbol) or 6 bytes (after LONGF), high bits first. The characters are the
 * ASCII 40B to 137B each cut to the low six bits, so 'A' is 01, 'Z' is 32B, '5' is 65B and
 * the space is 40B -> 00B (which is also the filler). The name stands at the RIGHT end of
 * the field and the bits in front are zero. The bit positions of the packed value:
 *
 *     short  4 bytes = 32 bits:   2 spare bits | 5 characters x 6 bits (30 bits)
 *     long   6 bytes = 48 bits:   8 characters x 6 bits; ndlink writes at most 7
 */
enum brf_name_code
{
    BRF_CHAR_BITS = 6,           /* bits in one character of the code                   */
    BRF_CHAR_MASK = 077,         /* the low six bits of an ASCII character              */
    BRF_CHAR_FILLER = 0,         /* code 0 in front of the name; also '@' (which is why
                                      an '@' in a name is refused)                        */
    BRF_CHAR_LOWEST_ASCII = 040, /* codes below 040 stand for ASCII 100 to 137 (letters,
                                      '[' ... '_'): their ASCII is the code + 0100        */
    BRF_CHAR_ASCII_OFFSET = 0100,
    BRF_SHORT_NAME_BYTES = 4, /* a symbol without LONGF: 2 words                     */
    BRF_LONG_NAME_BYTES = 6,  /* a symbol after LONGF: 3 words                       */
    BRF_SHORT_NAME_MAX = 5,   /* characters in 4 bytes (32 bits hold 5, 2 bits spare) */
    BRF_SHORT_NAME_CHARS = 5, /* characters the reader unpacks from 4 bytes          */
    BRF_LONG_NAME_CHARS = 8   /* characters the reader unpacks from 6 bytes          */
};

/* Control numbers 000 to 054 octal have a row in the shape table (brf.c): 055 rows. */
#define BRF_CONTROL_COUNT 055

/* A unit loaded as an image cannot be longer than the 64K words an ND-100 can address,
 * and the word count of an LNF group is one 16-bit word. */
#define BRF_IMAGE_MAX_WORDS 0x10000u
#define BRF_LNF_MAX_WORDS   0xffffu

/**
 * @brief What a control number is followed by.
 *
 * @param control     the control number (000 to 054 octal have a row in the shape table)
 * @param has_symbol  out: 1 if a symbol follows the control byte
 * @param nwords      out: the number of words after that; -1: the first word is a count
 *                    and that many more words follow (LNF, the stamp group)
 * @return 1 on success; 0 for a control number the manual does not have (and that no real
 *         file showed), and then the two outputs are not written.
 */
int brf_group_shape(int control, int *has_symbol, int *nwords);

/**
 * @brief The short name of a control number as the linker's LIST-BRF-CODE prints it.
 *
 * @param control  the control number
 * @return the name, or "?" for a number outside the shape table; never NULL.
 */
const char *brf_group_name(int control);

/**
 * @brief The six-bit code of a symbol (BD 2).
 *
 * The characters 40B to 137B of ASCII, each cut to its low six bits - 'A' is 01, 'Z' is
 * 32B, '5' is 65B. The name stands at the right end of the field and the bits in front of
 * it are zero.
 *
 * @param name   the symbol
 * @param longf  1: a 6-byte field (7 characters at most), 0: a 4-byte field (5 at most)
 * @param out    out: the field, 4 bytes, or 6 with `longf`
 * @return 0 on success; -1 if the name is empty, too long for the field or holds a
 *         character the code does not have (a small letter, '@', a blank).
 */
int brf_pack_name(const char *name, int longf, uint8_t *out);

/**
 * @brief The other way: the symbol of a six-bit field.
 *
 * @param in     the field, 4 bytes, or 6 with `longf`
 * @param longf  1: a 6-byte field, 0: a 4-byte field
 * @param name   out: the text, ending in a zero byte; needs BRF_NAME_MAX + 2 bytes
 */
void brf_unpack_name(const uint8_t *in, int longf, char *name);

/* ---- writer ---------------------------------------------------------------------------- */

typedef struct
{
    uint8_t *data; /* the file so far; the caller frees it */
    size_t len;
    size_t cap;
    uint16_t sum; /* of the unit that is open (RL: checksum; BD 3) */
    int longf;    /* the unit that is open has 6-byte symbols */
    int failed;   /* out of memory, or a name that could not be packed */
} brf_writer;

/*
 * The writer reports no error by return value: out of memory, a name that cannot be
 * packed and an LNF group of too many words set `failed`, and every later call does
 * nothing. The caller tests `failed` once, after the last call.
 */

/**
 * @brief Starts a writer with no data.
 *
 * @param w  out: the writer; the caller frees `w->data` when done
 */
void brf_writer_init(brf_writer *w);

/**
 * @brief Starts a unit: BEG and, if asked, LONGF; the checksum starts at 0.
 *
 * @param w      the writer
 * @param longf  1: symbols of the unit have 6 bytes
 */
void brf_begin_unit(brf_writer *w, int longf);

/**
 * @brief Writes one group of fixed words.
 *
 * @param w        the writer
 * @param control  the control number of the group
 * @param words    the words, written high byte first
 * @param nwords   how many
 */
void brf_group(brf_writer *w, int control, const uint16_t *words, size_t nwords);

/**
 * @brief Writes one group that holds a symbol (MAIN, LIBR, ENTR, REF).
 *
 * @param w        the writer
 * @param control  the control number of the group
 * @param name     the symbol; a name brf_pack_name refuses sets `w->failed`
 */
void brf_group_symbol(brf_writer *w, int control, const char *name);

/**
 * @brief Writes the words of a unit as one LNF group.
 *
 * @param w       the writer
 * @param words   the words
 * @param nwords  how many; 0 writes nothing; more than BRF_LNF_MAX_WORDS sets `w->failed`
 */
void brf_load_words(brf_writer *w, const uint16_t *words, size_t nwords);

/**
 * @brief Ends the unit: END and the checksum word.
 *
 * @param w  the writer
 */
void brf_end_unit(brf_writer *w);

/**
 * @brief Writes the EOF byte that ends the file.
 *
 * @param w  the writer
 */
void brf_eof(brf_writer *w);

/* ---- reader ---------------------------------------------------------------------------- */

typedef struct
{
    size_t at; /* byte offset of the control byte in the file */
    int control;
    char name[BRF_NAME_MAX + 2]; /* the symbol, or "" */
    const uint8_t *words;        /* the words of the group, high byte first; for LNF and the
                               stamp group the count word is NOT included */
    size_t nwords;
    uint16_t load_address; /* where the unit's load address stood before this group,
                               counted from 0 at BEG */
    int checksum_ok;       /* END only: 1 if the sum of the unit and the checksum is 0 */
} brf_record;

typedef struct
{
    const uint8_t *data;
    size_t len;
    size_t pos;
    int longf;
    uint16_t sum;
    uint16_t clc;
} brf_reader;

/**
 * @brief Starts a reader at the first byte of a file.
 *
 * @param r     out: the reader
 * @param data  the file; it must stay valid while the reader and its records are used
 * @param len   its length in bytes
 */
void brf_reader_init(brf_reader *r, const uint8_t *data, size_t len);

/**
 * @brief Reads the next group that is not FEED.
 *
 * @param r    the reader
 * @param rec  out: the group; `rec->words` points into the data of the file
 * @return 1 if a group was read; 0 at the end of the data; -1 if the data stops inside a
 *         group or holds a control number that is not known.
 */
int brf_next(brf_reader *r, brf_record *rec);

/* ---- what a unit stands for ------------------------------------------------------------ */

/*
 * One unit, loaded the way the loader would load it at address 0 - but with every word
 * still saying what KIND of word it is. Two objects that give the same image make the
 * same program in every link, whatever groups they are written with:
 *
 *   BRF_W_PLAIN     the word is loaded as it is                 (LF, LNF, the zeros of AFL)
 *   BRF_W_RELATIVE  the word plus the place of the unit         (LR)
 *   BRF_W_EXTERNAL  the address of the symbol `name`            (REF)
 *   BRF_W_PROGRAM   the word plus the place of the program area (LRP, two-bank)
 *   BRF_W_DATA      the word plus the place of the data area    (LRD, two-bank)
 *
 * A TWO-BANK unit (a PMO or DMO group in it, `two_bank` set) has two areas, each counted
 * from 0: `words` is the program area, `dwords` the data area. What is loaded in program
 * mode (PMO) goes to the program area, in data mode (DMO) to the data area, each behind
 * what that area has already (TB1: the data, then the routine in PMO from the program
 * area's word 1, the texts behind it in DMO from where the data had ended).
 *
 * A relative word keeps the number the file gives it, which counts the first word of the
 * unit as 1 (brf-decoded.md section 5). AFR adds to a word already loaded and leaves its
 * kind as it is: "LR 0" with "AFR 527,522" is the same word as "LR 527".
 */
enum
{
    BRF_W_PLAIN,
    BRF_W_RELATIVE,
    BRF_W_EXTERNAL,
    BRF_W_PROGRAM,
    BRF_W_DATA
};

typedef struct
{
    uint16_t value;
    uint8_t kind;
    char name[BRF_NAME_MAX + 2]; /* BRF_W_EXTERNAL */
} brf_word;

typedef struct
{
    char name[BRF_NAME_MAX + 2];
    uint16_t address; /* from 0; an entry in front of the unit's first
                                          word (SRL) counts down from 0 in 16 bits */
    int is_main;
    int in_data; /* two-bank: the entry was given in data mode, its address is in the data
                    area */
} brf_entry;

typedef struct
{
    brf_word *words;
    size_t nwords;
    brf_entry *entries;
    size_t nentries;
    int two_bank;     /* a PMO or DMO group was read */
    brf_word *dwords; /* two-bank: the data area */
    size_t ndwords;
} brf_image;

/**
 * @brief Loads the first unit of a BRF file.
 *
 * Only BEG, LONGF, LF, LR, LNF, AFL, AFR, REF, MAIN, ENTR, END are built - the groups
 * PLANC-100 F writes for a one-bank unit that is not a library - and SRL where it only
 * moves the address an ENTR gets: words loaded behind an SRL that moved the load address
 * away from the end of the unit are refused. For a two-bank unit also PMO, DMO, LRP and
 * LRD; there an AFR in data mode and an SRL are refused (not measured).
 *
 * @param data      the file
 * @param len       its length in bytes
 * @param img       out: the image; free it with brf_free_image, also after a failure
 * @param why       out: a message when the call fails
 * @param why_size  the size of `why` in bytes
 * @return 0 on success; -1 with a message in `why`: the data is not BRF, the checksum is
 *         wrong, the unit holds a group that is not built here, or memory ran out.
 */
int brf_load_image(const uint8_t *data, size_t len, brf_image *img, char *why, size_t why_size);

/**
 * @brief Finds unit `index` (from 0) of a BRF file: the byte offset of its BEG group, to load it
 *        with brf_load_image(data + offset, len - offset, ...).
 *
 * WHY: a file of several modules is one BRF file with one unit per module (aout2brf.h,
 * aout2brf_units; BUGS.md B44), and two such files are the same object only when they have
 * as many units and unit k of one has the image of unit k of the other.
 *
 * @param data    the file
 * @param len     its length in bytes
 * @param index   the number of the unit, from 0
 * @param offset  out: the offset of its BEG group
 * @return 1 found; 0 the file has fewer units; -1 the data is not BRF in front of it.
 */
int brf_unit_at(const uint8_t *data, size_t len, size_t index, size_t *offset);

/**
 * @brief Frees what brf_load_image allocated.
 *
 * @param img  the image; it is cleared and can be freed again
 */
void brf_free_image(brf_image *img);

/**
 * @brief Compares two images word for word and entry for entry.
 *
 * @param a         the first image
 * @param b         the second image
 * @param why       out: names the first difference when the images differ
 * @param why_size  the size of `why` in bytes
 * @return 1 if the two images are the same; 0 if not.
 */
int brf_same_image(const brf_image *a, const brf_image *b, char *why, size_t why_size);

#endif /* NDBRF_BRF_H */
