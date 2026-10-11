/*
 * aout.h - reading the object files the nd500-as assembler writes ("a.out" files).
 *
 * This is the object format of the pcc-nd500 tool chain, which our own compiler goes
 * through: plancc writes assembly text, nd500-as turns it into such a file.
 *
 * Sources, and how they are cited:
 *   a.out.h   src/include/nd500/a.out.h in the pcc-nd500 repository: the layout and the
 *             byte order.
 *   pass2.c   src/nd500-as/pass2.c there: what the assembler really writes.
 *   ld.c      src/nd500-ld/ld.c there: how its own linker applies a relocation.
 *   measured  read out of objects made by nd500-as; the dumps are in
 *             docs/ndlink/measurements.md section 12.
 *
 * The file, every number most significant byte first (a.out.h "Big-endian on-disk
 * serialization"):
 *
 *     header            32 bytes: eight 32-bit numbers
 *     text              a_text bytes   the code
 *     data              a_data bytes   the data
 *     text relocations  a_trsize bytes, 8 bytes each
 *     data relocations  a_drsize bytes, 8 bytes each
 *     symbol table      a_syms bytes, 12 bytes each
 *     string table      a 32-bit size (which counts itself), then the names, each
 *                       ended by a zero byte
 *
 * This file only takes the object apart. What is done with it is in link.c.
 */
#ifndef NDLINK_AOUT_H
#define NDLINK_AOUT_H

#include <stddef.h>
#include <stdint.h>

/* The magic number nd500-as writes: "hdr.a_magic = IMAGIC" (pass2.c, mk_header).
 * a.out.h: IMAGIC 0411, "ND-500 specific". It is a 32-bit field, so the file starts with
 * the bytes 00 00 01 09. */
#define AOUT_IMAGIC 0411u

#define AOUT_HEADER_BYTES 32u
#define AOUT_SYMBOL_BYTES 12u   /* a.out.h NLIST_SIZE */
#define AOUT_RELOC_BYTES  8u    /* a.out.h AOUT_RELOC_DISK_SIZE */

/* Symbol types (a.out.h). The low bit says the symbol is external (global). */
#define AOUT_N_UNDF 0x00u
#define AOUT_N_ABS  0x02u
#define AOUT_N_TEXT 0x04u
#define AOUT_N_DATA 0x06u
#define AOUT_N_BSS  0x08u
#define AOUT_N_EXT  0x01u
#define AOUT_N_TYPE 0x1Eu       /* the bits that hold the type */
#define AOUT_N_STAB 0xE0u       /* any of these set: a debugger symbol */

/* The header (a.out.h struct exec). */
typedef struct aout_header {
    uint32_t magic;
    uint32_t text;     /* bytes of text; nd500-as rounds it up to an even number, adding
                          one zero byte (pass2.c: "(SEG_SIZE(T_SEG) + 1) & ~1")           */
    uint32_t data;     /* bytes of data, rounded the same way                             */
    uint32_t bss;      /* bytes of data that are only reserved, not in the file           */
    uint32_t syms;     /* bytes of symbol table                                           */
    uint32_t entry;    /* nd500-as always writes 4 here (pass2.c "hdr.a_entry = 4"); it
                          says nothing about the program                                  */
    uint32_t trsize;   /* bytes of text relocations                                       */
    uint32_t drsize;   /* bytes of data relocations                                       */
} aout_header;

/* One symbol (a.out.h struct nlist_ondisk). */
typedef struct aout_symbol {
    const char *name;   /* in the string table, ended by a zero byte                      */
    unsigned    type;   /* AOUT_N_...                                                     */
    uint32_t    value;  /* text symbol: offset in this file's text. Data symbol: offset in
                           this file's DATA, counted from 0 - not from the end of the
                           text as in the classic format (measured).                      */
} aout_symbol;

/*
 * One relocation: "the four bytes at `address` hold an address that has to be moved".
 * (a.out.h struct relocation_info and aout_unpack_reloc: a 32-bit address, then one
 * 32-bit word with symbolnum in bits 31..8, pcrel in bit 7, length in bits 6..5, extern
 * in bit 4 and four unused bits.)
 */
typedef struct aout_reloc {
    uint32_t address;    /* offset of the field inside its own segment (text or data)     */
    uint32_t symbolnum;  /* is_extern 1: index into the symbol table.
                            is_extern 0: the TYPE of the segment the field refers to,
                            AOUT_N_TEXT / AOUT_N_DATA / ..., with or without the external
                            bit (pass2.c proc_rel_file: "r_symbolnum is actually a n_type
                            for relocation")                                              */
    unsigned pcrel;      /* 1: relative to the place of the field                         */
    unsigned length;     /* 0 one byte, 1 two bytes, 2 four bytes                         */
    unsigned is_extern;  /* 1: refers to a symbol this file does not define               */
    unsigned pad;        /* the four unused bits                                          */
} aout_reloc;

/* An object file taken apart. The pointers point into the file buffer. */
typedef struct aout_file {
    aout_header    header;
    const uint8_t *text;
    const uint8_t *data;
    const uint8_t *text_relocs;
    const uint8_t *data_relocs;
    const uint8_t *symbols;
    const uint8_t *strings;       /* the string table, from its size field on */
    size_t         nsymbols;
    size_t         ntext_relocs;
    size_t         ndata_relocs;
    size_t         strings_size;
} aout_file;

/* 1 if the bytes start with the magic number of an nd500-as object. No NRF file can:
 * read as NRF the third byte, 01, would be a NUL group with a numeric field, which is
 * illegal. */
int aout_is_object(const uint8_t *buf, size_t len);

/*
 * Take the object in `buf` apart. Returns 0 and fills `f`, or -1 and sets *why to a text
 * that says what is wrong with the file.
 */
int aout_open(const uint8_t *buf, size_t len, aout_file *f, const char **why);

/* Symbol number `i`. Returns 0, or -1 if its name lies outside the string table. */
int aout_symbol_at(const aout_file *f, size_t i, aout_symbol *s);

/* Relocation number `i` of the text (in_data 0) or of the data (in_data 1). */
void aout_reloc_at(const aout_file *f, int in_data, size_t i, aout_reloc *r);

#endif /* NDLINK_AOUT_H */
