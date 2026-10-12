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
 *       bits 1-3     004 text, 006 data, 010 bss, 012 absolute, 014 undefined external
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

#define AOUT16_MAGIC   0407u
#define AOUT16_N_TEXT  0x02u
#define AOUT16_N_EXT   0x20u
/* The stab that names the main routine of a program (N_MAIN of the stabs format, 2AH).
 * In the assembly text: .stabs "NAME",0x2a,0,0,0 */
#define AOUT16_N_MAIN  0x2au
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

#define AOUT16_REL_8      001u
#define AOUT16_REL_MASK   016u
#define AOUT16_REL_TEXT   004u
#define AOUT16_REL_UNDEXT 014u

/*
 * Turns the object `obj` (`len` bytes) into a BRF file with one unit and an EOF group.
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
 * (docs/be-nd100/brf-decoded.md section 5). The assembler counts from 0.
 *
 * Everything else is refused: a data or bss segment, a zero page, an 8-bit relocation
 * against anything but the text, an absolute global symbol, an unknown symbol type.
 *
 * Returns the BRF bytes (to be freed) and sets *out_len; or NULL, with a message in `why`.
 */
uint8_t *aout2brf(const uint8_t *obj, size_t len, size_t *out_len, char *why, size_t why_size);

#endif /* NDBRF_AOUT2BRF_H */
