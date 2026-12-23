/*
 * aout2brf.h - an object file from the assembler nd100-as, turned into one BRF unit.
 *
 * Why this exists: docs/be-nd100/design.md. The compiler writes assembly text; nd100-as makes
 * an object in its own format (16-bit a.out); the real BRF-LINKER only loads BRF. This is
 * the step between the two. The assembler is used as it is.
 *
 * The object format, read from the assembler's own source (aout16.c, nd100-defs.h, ofile.c
 * of the nd100-as repository) and checked on objects it wrote (design.md section 3):
 *
 *   everything is 16-bit words, LOW byte first
 *   header, 8 words: magic 407B, text words, data words, bss words, symbol table words,
 *                    entry (always 0), zero-page words, flag
 *   text, data
 *   one relocation word for every zero-page, text and data word, in that order:
 *       0            the word is loaded as it is
 *       bit 0        the instruction's 8-bit displacement was relocated, not the word
 *       bits 1-3     the kind, shifted left by one: 004 text, 006 data, 010 bss, 012
 *                    absolute, 014 undefined external
 *       bits 4-15    the number of the symbol (only meaningful for 014)
 *   symbols, 8 bytes each: offset of the name in the string table (4 bytes), type (2),
 *                    value (2). Type: 0 undefined, 1 absolute, 2 text, 3 data, 4 bss,
 *                    + 40B global. A ".stabs" line gives an entry whose type is the
 *                    stab's own number.
 *   string table: its length in 4 bytes, then the names, each ended by a zero byte
 */
#ifndef NDBRF_AOUT2BRF_H
#define NDBRF_AOUT2BRF_H

#include <stddef.h>
#include <stdint.h>

/*
 * BYTE LAYOUT, as the 16-bit words are stored (LOW byte first) - no NDInsight document
 * exists for a.out16 (docs/ndlink/measurements.md section 17.1), so these tables come
 * from the assembler's source and from objects it wrote (design.md section 3):
 *
 *   header, 16 bytes (enum aout16_header):
 *     offset  size  field
 *      0      2     magic       407B (AOUT16_MAGIC)
 *      2      2     text        words of text
 *      4      2     data        words of data (refused here unless 0)
 *      6      2     bss         words of bss (refused here unless 0)
 *      8      2     syms        words of symbol table (4 words = 8 bytes per symbol)
 *     10      2     entry       always 0
 *     12      2     zero page   words (refused here unless 0)
 *     14      2     flag        not read
 *   text        `text` words, then
 *   relocation  one word for every zero-page, text and data word, in that order (the
 *               AOUT16_REL_ constants below)
 *   symbols     8 bytes each (enum aout16_symbol): string table offset (4 bytes), type (2),
 *               value (2)
 *   strings     a 4-byte length (counting itself), then the names, each ended by 0
 */
enum aout16_header
{
    AOUT16_HDR_MAGIC = 0,
    AOUT16_HDR_TEXT = 2,
    AOUT16_HDR_DATA = 4,
    AOUT16_HDR_BSS = 6,
    AOUT16_HDR_SYMS = 8,
    AOUT16_HDR_ENTRY = 10,
    AOUT16_HDR_ZEROPAGE = 12,
    AOUT16_HDR_FLAG = 14,
    AOUT16_HEADER_BYTES = 16,
    AOUT16_WORD_BYTES = 2 /* every number of the format is 16 bits, low byte first */
};

/* One symbol, 8 bytes. */
enum aout16_symbol
{
    AOUT16_SYM_STRX = 0,  /* 4 bytes: offset of the name in the string table            */
    AOUT16_SYM_TYPE = 4,  /* 2 bytes: type, see AOUT16_N_...                            */
    AOUT16_SYM_VALUE = 6, /* 2 bytes: value (a word address in the text, or a stab's
                               number)                                                    */
    AOUT16_SYMBOL_BYTES = 8,
    AOUT16_SYMBOL_WORDS = 4,
    AOUT16_STRING_FIRST_NAME = 4 /* the string table starts with its own 4-byte length  */
};

/* The symbol types: 0 undefined, 1 absolute, 2 text, 3 data, 4 bss, plus 040B (AOUT16_N_EXT)
 * for a global symbol. A stab line has the stab's own number (AOUT16_N_MAIN, AOUT16_N_ENTRY). */
enum aout16_type
{
    AOUT16_N_UNDF = 0,
    AOUT16_N_ABS = 1,
    AOUT16_N_DATA = 3,
    AOUT16_N_BSS = 4
};
#define AOUT16_MAGIC  0407u
#define AOUT16_N_TEXT 0x02u
#define AOUT16_N_EXT  0x20u
/* The stab that names the main routine of a program (N_MAIN of the stabs format, 2AH).
 * In the assembly text: .stabs "NAME",0x2a,0,0,0 */
#define AOUT16_N_MAIN 0x2au
/* The stab that moves the address an entry gets (N_ENTRY of the stabs format, A4H: "an
 * alternate entry point"). Its name is the name of a global symbol in the text, its value
 * the number of words, with sign, from the place of that symbol to the address the entry
 * stands for. In the assembly text, for an array that lies at the label and whose index
 * 0 would lie ten words in front of it:
 *     .globl _HI10
 *     .stabs "_HI10",0xa4,0,0,-10
 * _HI10:
 * Why a stab: nd100-as has no way to give a name a value that is not the place of a
 * label ("NAME = label - 10" is a syntax error, measured 2026-10-12), and PLANC-100 F
 * gives an exported array with a lowest index other than 0 exactly such a value. */
#define AOUT16_N_ENTRY 0xa4u
/* The stabs of the source lines that `planc -g` writes, the forms of ccom -g: N_SO (64H) and
 * N_SOL (84H) with the name of the source file, N_SLINE (44H, `.stabn 68,0,LINE,label`) for each
 * statement. nd100-as keeps the line number in the high byte of the type word (line 5 gives
 * 544H), so only the low byte is the stab. They hold no code and no name that a BRF file has,
 * so they are passed over and the BRF file is the one of a compile without -g. */
#define AOUT16_N_SO    0x64u
#define AOUT16_N_SOL   0x84u
#define AOUT16_N_SLINE 0x44u
/* The stab of a data-element of the module that `planc -g` writes (N_STSYM of the stabs format,
 * 26H: a static symbol in data), placed at the element's label:
 *     .stabs "NAME:TYPE",0x26,0,0,Lv3
 * NAME is the PLANC name, TYPE what the back end knows of it (word, byte, N bytes, an array with
 * its bounds; the IR holds sizes, not the PLANC type). Passed over for the BRF file; the source
 * map gets `GLOBAL:NAME:TYPE -> ADDRESS` for the nd100x debugger. */
#define AOUT16_N_STSYM 0x26u
/* The stabs of a routine that `planc -g` writes for the debugger: N_FUN (24H) with the routine's
 * name at its label, and N_LSYM (80H) for each named one-word local, "ROUTINE:NAME:word" with the
 * B displacement of its word as the value (a number, not an address):
 *     .stabs "SUM",0x24,0,0,Lr2
 *     .stabs "SUM:TOTAL:word",0x80,0,0,-170
 * Passed over for the BRF file; the source map gets FUNC:ROUTINE -> ADDRESS and
 * LOCAL:ROUTINE:NAME:word -> DISPLACEMENT (decimal, with sign), the lines nd100x reads. */
/* The stab that marks a two-bank object (N_OPT of the stabs format, 3CH: "options for the
 * compiler"), written by the ND-100 back end for $SEPARATE-DATA ON:
 *     .stabs "two-bank",0x3c,0,0,0
 * The data-elements and the texts are then in the data segment (.data) and the code in the
 * text segment, and aout2brf writes the data segment in data mode (DMO) and the text in
 * program mode (PMO), each counted from its own first word: a text address is LRP, a data
 * address LRD (aout2brf below). No other option name is taken. */
#define AOUT16_N_OPT        0x3cu
#define AOUT16_OPT_TWO_BANK "two-bank"
#define AOUT16_N_FUN   0x24u
#define AOUT16_N_LSYM  0x80u

/*
 * The relocation word of one text word (the AOUT16_REL_ constants):
 *
 *     bit    15..4            3 2 1     0
 *     field  symbol number    kind      the 8-bit displacement was relocated, not the word
 *
 * The kind is the three bits 3..1 (mask AOUT16_REL_MASK, so kind values are shifted left
 * by one: 004 text, 006 data, 010 bss, 012 absolute, 014 undefined external). The symbol
 * number has a meaning for AOUT16_REL_UNDEXT only. A word with relocation 0 is loaded as
 * it is.
 */
#define AOUT16_REL_8      001u     /* bit 0: only the 8-bit displacement of the instruction */
#define AOUT16_REL_MASK   016u     /* bits 3..1: the kind                                    */
#define AOUT16_REL_TEXT   004u     /* the word holds a text address                          */
#define AOUT16_REL_DATA   006u     /* a data address: the assembler counts it from the start
                                      of the TEXT (data word k is the text's word count + k,
                                      measured 2026-11-29); only in a two-bank object      */
#define AOUT16_REL_BSS    010u     /* a bss address (refused here)                           */
#define AOUT16_REL_ABS    012u     /* absolute (refused here)                                */
#define AOUT16_REL_UNDEXT 014u     /* an undefined external symbol; the symbol number says which */
#define AOUT16_REL_SYMBOL_SHIFT 4u /* bits 15..4: the number of the symbol                  */

/* The most words a CODE line of the source map holds (aout2brf_srcmap): the words nd100x
 * compares with memory at a breakpoint stop, to know the stop is in this program. */
#define AOUT16_CODE_WORDS 4u
/* The symbols an object can name in a relocation word: 12 bits. nd100-as writes the number modulo this,
 * without a message (measured with the line entries of planc -g, CHATSV). */
#define AOUT16_MAX_SYMBOLS 4096u

/**
 * @brief Turns an a.out object into a BRF file with one unit and an EOF group.
 *
 *   text word without relocation       loaded as it is (LNF groups)
 *   word that holds a text address     LR, with 1 added (see below)
 *   word that refers to an external    REF with the name; the word itself must be 0,
 *                                      a REF group cannot carry a number to add
 *   global symbol in the text          ENTR at its address - or MAIN, if a stab 2AH
 *                                      names it. With a stab A4H of its name: SRL to
 *                                      the address the stab's value moves it to, ENTR,
 *                                      SRL back (AOUT16_N_ENTRY above)
 *   a name                             one leading '_' is taken off (design.md 4.1: the
 *                                      assembler cannot read a name that starts with a
 *                                      digit, and the library's names do: 5INIT). What
 *                                      is left must fit BRF: at most 7 characters of
 *                                      the six-bit code.
 *
 * Why LR gets 1 added: the real linker loads "LR w" as w + (address of the unit's first
 * word) - 1. Measured on two units of one program, at load addresses 0 and 530B
 * (docs/be-nd100/brf-decoded.md section 5). The assembler counts from 0. The NDInsight
 * document BRF-FILE-FORMAT.md section 3 says "W1 + PB" with PB the load address, with no
 * "- 1": doc bug 2 of docs/ndlink/measurements.md section 17, wrong for PLANC-100 F units (6133 LR
 * words in 370 programs). Our output must equal the real tool's bytes, so the 1 stays.
 *
 * A TWO-BANK object (the stab AOUT16_N_OPT "two-bank"): BEG, LONGF, DMO, the words of the
 * data segment, PMO, the text as above, END. A word that holds a text address is LRP, one
 * that holds a data address LRD, each with 1 added like LR (word 1 of its area is the first).
 * WHY: PLANC-100 F writes TB1 so (tests/oracle100 TB1: DMO, AFL 455 ..., PMO, LNF 6 for the
 * first routine at word 1 of the program area; LRD 1 for the address of the stack, LRP 1 for
 * the address of the routine; docs/measurements/two-bank-nd100-2026-11-29.md). The real
 * object goes back and forth between the modes (the texts of a routine in DMO behind it);
 * the loader puts every word at its own area's address, so the image is the same.
 *
 * Everything else is refused: a bss segment, a data segment without the two-bank stab, a
 * zero page, an 8-bit relocation against anything but the text, an absolute global symbol,
 * a global symbol in the data segment, an unknown symbol type.
 *
 * @param obj       the object
 * @param len       its length in bytes
 * @param out_len   out: the length of the BRF file
 * @param why       out: a message when the call fails
 * @param why_size  the size of `why` in bytes
 * @return the BRF bytes (the caller frees them) and sets *out_len; or NULL, with a message
 *         in `why`.
 */
uint8_t *aout2brf(const uint8_t *obj, size_t len, size_t *out_len, char *why, size_t why_size);

/**
 * @brief Turns several a.out objects into ONE BRF file: the unit of each object, as aout2brf
 *        writes it, in the order given, one behind the other, and one EOF group behind the
 *        last unit only. aout2brf() is this with one object.
 *
 * WHY: PLANC-100 F writes a source file of several modules as one BRF file with one BEG .. END
 * unit per module, the modules in the order of the source, END of one unit followed directly by
 * BEG of the next, and EOF once at the end (measured 2026-12-23: tests/nd100-golden T1401 has
 * BEG .. END of module COUNTER, BEG .. END of module USER, EOF; also T1405, T1406, T1407; BUGS.md
 * B44). ND-60.066.04 (RL 1213): "The object program units begin with control number 17 (BEG),
 * end with control number 21 (END)"; EOF (23) is "nothing more to load from this file" (brf.h).
 * The real library PLANC-1BANK-F00 is one file of 117 units the same way (brf-decoded.md,
 * docs/be-nd100). The planc back end
 * writes one object per module (src/planc/be-nd100/emit100.h, ND100_OBJECT_SEPARATOR).
 *
 * F's own units fix words up later with AFR groups and leave room with AFL groups where these
 * units hold the finished words and zero words: the loader makes the same words of both
 * (RL 1311 and the table of RL 1336-1339: AFR adds W1 to the word at W2 + PB, "AFL ... fill
 * zeros"; brf.h, brf_load_image). So a unit is compared with F's by its image, never by groups.
 *
 * @param objs      the objects, in the order of the units
 * @param lens      their lengths in bytes
 * @param nobjs     how many; at least 1
 * @param out_len   out: the length of the BRF file
 * @param why       out: a message when the call fails; with more than one object it starts
 *                  with "object K of N: "
 * @param why_size  the size of `why` in bytes
 * @return the BRF bytes (the caller frees them), or NULL with a message in `why`.
 */
uint8_t *aout2brf_units(const uint8_t *const *objs, const size_t *lens, size_t nobjs,
                        size_t *out_len, char *why, size_t why_size);

/**
 * @brief The source map of an nd100-as object, in the form the debugger of nd100x reads (its
 *        libsymbols mapfile.c and srcmap_debug.c) and nd100-ld -m writes:
 *        "FILE:LINE -> ADDRESS" for every line stab (planc -g, `.stabn 68,0,LINE,Lgn`) and
 *        "FUNC:NAME -> ADDRESS" for every global symbol of the text (NAME without one leading
 *        underscore). ADDRESS is six octal digits: the stab's value (the word offset in the
 *        unit) plus `base`, the address the linker loads the unit at. FILE is the name of the
 *        last source-file stab (64H or 84H) in front of the line, "?" when there is none. The
 *        object is checked as aout2brf checks it.
 * @param obj       the object
 * @param len       its length in bytes
 * @param base      the load address of the unit, in words
 * @param why       out: a message when the call fails
 * @param why_size  the size of `why` in bytes
 * @return the map text (the caller frees it), or NULL with a message in `why`.
 */
char *aout2brf_srcmap(const uint8_t *obj, size_t len, unsigned base, char *why, size_t why_size);

#endif /* NDBRF_AOUT2BRF_H */
