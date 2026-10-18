/*
 * aout.h - reading the object files the nd500-as assembler writes ("a.out" files).
 *
 * This is the object format of the pcc-nd500 tool chain, which our own compiler goes
 * through: planc writes assembly text, nd500-as turns it into such a file.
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

/*
 * WHERE THE FORMAT IS WRITTEN DOWN, AND WHERE THAT IS WRONG OR MISSING
 *
 * a.out.h and pass2.c of the pcc-nd500 repository are the only documents. NDInsight has NO
 * document for a.out or a.out16 (docs/ndinsight-format-review.md section 1: the only search
 * hit for "a.out" is a PLANC manual). So everything below that says "measured" was read out
 * of objects nd500-as wrote (docs/ndlink/measurements.md section 12).
 *
 * BYTE LAYOUT (every number most significant byte first, a.out.h "Big-endian on-disk
 * serialization"). The header is eight 32-bit numbers:
 *
 *     offset  size  field      meaning
 *     0       4     a_magic    0411 octal (AOUT_IMAGIC): 00 00 01 09 on disk
 *     4       4     a_text     bytes of text, rounded up to an even number
 *     8       4     a_data     bytes of data, rounded the same way
 *     12      4     a_bss      bytes reserved, not in the file
 *     16      4     a_syms     bytes of symbol table (12 per symbol)
 *     20      4     a_entry    always 4 from nd500-as, says nothing about the program
 *     24      4     a_trsize   bytes of text relocations (8 per record)
 *     28      4     a_drsize   bytes of data relocations (8 per record)
 *
 * One symbol, 12 bytes (a.out.h struct nlist_ondisk):
 *
 *     0       4     n_strx     offset of the name in the string table; counts the 4 size
 *                              bytes at its start, so the first name is at 4
 *     4       1     n_type     enum aout_type: kind of symbol plus the external bit
 *     5       1     n_other    not used here
 *     6       2     n_desc     not used here
 *     8       4     n_value    the value (see aout_symbol.value)
 *
 * One relocation, 8 bytes (a.out.h struct relocation_info):
 *
 *     0       4     r_address  offset of the field inside its own segment
 *     4       4     r_info     bit-packed, enum aout_reloc_info:
 *                              bits 31..8  r_symbolnum
 *                              bit  7      r_pcrel
 *                              bits 6..5   r_length (enum aout_reloc_length)
 *                              bit  4      r_extern
 *                              bits 3..0   unused, must be 0
 */

/* The magic number nd500-as writes: "hdr.a_magic = IMAGIC" (pass2.c, mk_header).
 * a.out.h: IMAGIC 0411, "ND-500 specific". It is a 32-bit field, so the file starts with
 * the bytes 00 00 01 09. */
#define AOUT_IMAGIC 0411u

#define AOUT_HEADER_BYTES 32u
#define AOUT_SYMBOL_BYTES 12u /* a.out.h NLIST_SIZE */
#define AOUT_RELOC_BYTES  8u  /* a.out.h AOUT_RELOC_DISK_SIZE */

/* Offsets inside the 32-byte header (a.out.h aout_unpack_exec). */
enum aout_header_offset
{
    AOUT_HDR_MAGIC = 0,
    AOUT_HDR_TEXT = 4,
    AOUT_HDR_DATA = 8,
    AOUT_HDR_BSS = 12,
    AOUT_HDR_SYMS = 16,
    AOUT_HDR_ENTRY = 20,
    AOUT_HDR_TRSIZE = 24,
    AOUT_HDR_DRSIZE = 28
};

/* Offsets inside one 12-byte symbol (a.out.h aout_unpack_nlist). */
enum aout_symbol_offset
{
    AOUT_SYM_STRX = 0,  /* 4 bytes: offset of the name in the string table            */
    AOUT_SYM_TYPE = 4,  /* 1 byte:  n_type                                            */
    AOUT_SYM_OTHER = 5, /* 1 byte:  n_other, not read                                 */
    AOUT_SYM_DESC = 6,  /* 2 bytes: n_desc, not read                                  */
    AOUT_SYM_VALUE = 8  /* 4 bytes: n_value                                           */
};

/* The first name of a string table starts behind its own 4-byte size field. */
#define AOUT_STRING_TABLE_FIRST_NAME 4u

/* Symbol types (a.out.h): the n_type byte. Bit 0 is the external (global) bit; bits 4..1
 * hold the kind (AOUT_N_TYPE); any of bits 7..5 set means a debugger (stab) symbol. */
#define AOUT_N_UNDF 0x00u /* kind 0: undefined, a reference to another file           */
#define AOUT_N_ABS  0x02u /* kind 1: absolute                                         */
#define AOUT_N_TEXT 0x04u /* kind 2: defined in the text                              */
#define AOUT_N_DATA 0x06u /* kind 3: defined in the data                              */
#define AOUT_N_BSS  0x08u /* kind 4: defined in the bss; ndlink refuses objects with bss */
#define AOUT_N_EXT  0x01u /* bit 0: external, visible to other files                  */
#define AOUT_N_TYPE 0x1Eu /* the bits that hold the type */
#define AOUT_N_STAB 0xE0u /* any of these set: a debugger symbol */

/* Offsets inside one 8-byte relocation record (a.out.h aout_unpack_reloc). */
enum aout_reloc_offset
{
    AOUT_REL_ADDRESS = 0, /* 4 bytes: r_address */
    AOUT_REL_INFO = 4     /* 4 bytes: r_info, laid out as enum aout_reloc_info */
};

/* The relocation info word r_info (the second 32-bit number of a relocation record). */
enum aout_reloc_info
{
    AOUT_RI_SYMBOLNUM_SHIFT = 8,       /* bits 31..8: r_symbolnum                     */
    AOUT_RI_SYMBOLNUM_MASK = 0xFFFFFF, /* 24 bits, after the shift                    */
    AOUT_RI_PCREL_SHIFT = 7,           /* bit 7: r_pcrel, 1 = relative to the place   */
    AOUT_RI_LENGTH_SHIFT = 5,          /* bits 6..5: r_length                         */
    AOUT_RI_LENGTH_MASK = 3,           /* 2 bits, after the shift                     */
    AOUT_RI_EXTERN_SHIFT = 4,          /* bit 4: r_extern, 1 = refers to a symbol     */
    AOUT_RI_UNUSED_MASK = 0xF          /* bits 3..0: not used, 0 in every real object */
};

/* r_length: the field is 1 << r_length bytes long. nd500-as writes only AOUT_RLEN_LONG
 * for the addresses the linker moves (measured, docs/ndlink/measurements.md section 12). */
enum aout_reloc_length
{
    AOUT_RLEN_BYTE = 0, /* one byte   */
    AOUT_RLEN_WORD = 1, /* two bytes  */
    AOUT_RLEN_LONG = 2  /* four bytes */
};

/* The header (a.out.h struct exec). */
typedef struct aout_header
{
    uint32_t magic;
    uint32_t text;   /* bytes of text; nd500-as rounds it up to an even number, adding
                          one zero byte (pass2.c: "(SEG_SIZE(T_SEG) + 1) & ~1")           */
    uint32_t data;   /* bytes of data, rounded the same way                             */
    uint32_t bss;    /* bytes of data that are only reserved, not in the file           */
    uint32_t syms;   /* bytes of symbol table                                           */
    uint32_t entry;  /* nd500-as always writes 4 here (pass2.c "hdr.a_entry = 4"); it
                          says nothing about the program                                  */
    uint32_t trsize; /* bytes of text relocations                                       */
    uint32_t drsize; /* bytes of data relocations                                       */
} aout_header;

/* One symbol (a.out.h struct nlist_ondisk). */
typedef struct aout_symbol
{
    const char *name; /* in the string table, ended by a zero byte                      */
    unsigned type;    /* AOUT_N_...                                                     */
    uint32_t value;   /* text symbol: offset in this file's text. Data symbol: offset in
                           this file's DATA, counted from 0 - not from the end of the
                           text as in the classic format (measured).                      */
} aout_symbol;

/*
 * One relocation: "the four bytes at `address` hold an address that has to be moved".
 * (a.out.h struct relocation_info and aout_unpack_reloc: a 32-bit address, then one
 * 32-bit word with symbolnum in bits 31..8, pcrel in bit 7, length in bits 6..5, extern
 * in bit 4 and four unused bits.)
 */
typedef struct aout_reloc
{
    uint32_t address;   /* offset of the field inside its own segment (text or data)     */
    uint32_t symbolnum; /* is_extern 1: index into the symbol table.
                            is_extern 0: the TYPE of the segment the field refers to,
                            AOUT_N_TEXT / AOUT_N_DATA / ..., with or without the external
                            bit (pass2.c proc_rel_file: "r_symbolnum is actually a n_type
                            for relocation")                                              */
    unsigned pcrel;     /* 1: relative to the place of the field                         */
    unsigned length;    /* 0 one byte, 1 two bytes, 2 four bytes                         */
    unsigned is_extern; /* 1: refers to a symbol this file does not define               */
    unsigned pad;       /* the four unused bits                                          */
} aout_reloc;

/* An object file taken apart. The pointers point into the file buffer. */
typedef struct aout_file
{
    aout_header header;
    const uint8_t *text;
    const uint8_t *data;
    const uint8_t *text_relocs;
    const uint8_t *data_relocs;
    const uint8_t *symbols;
    const uint8_t *strings; /* the string table, from its size field on */
    size_t nsymbols;
    size_t ntext_relocs;
    size_t ndata_relocs;
    size_t strings_size;
} aout_file;

/**
 * @brief Tell whether the bytes start with the magic number of an nd500-as object.
 *
 * No NRF file can: read as NRF the third byte, 01, would be a NUL group with a numeric
 * field, which is illegal.
 *
 * @param buf  the file contents
 * @param len  number of bytes in @p buf
 * @return 1 if the magic number is there, 0 if not
 */
int aout_is_object(const uint8_t *buf, size_t len);

/**
 * @brief Take the object in @p buf apart.
 *
 * @param buf  the file contents; @p f points into it, so it must outlive @p f
 * @param len  number of bytes in @p buf
 * @param f    filled on success
 * @param why  set on failure to a text that says what is wrong with the file
 * @return 0 and @p f filled, or -1 and *why set
 */
int aout_open(const uint8_t *buf, size_t len, aout_file *f, const char **why);

/**
 * @brief Read symbol number @p i.
 *
 * @param f  the object, from aout_open()
 * @param i  symbol number, below f->nsymbols
 * @param s  filled on success
 * @return 0, or -1 if the name of the symbol lies outside the string table
 */
int aout_symbol_at(const aout_file *f, size_t i, aout_symbol *s);

/**
 * @brief Read relocation number @p i of the text or of the data.
 *
 * @param f        the object, from aout_open()
 * @param in_data  0 for a text relocation, 1 for a data relocation
 * @param i        relocation number, below the count for that segment
 * @param r        filled
 */
void aout_reloc_at(const aout_file *f, int in_data, size_t i, aout_reloc *r);

#endif /* NDLINK_AOUT_H */
