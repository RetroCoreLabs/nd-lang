/*
 * aout16.h - a.out16 format definitions for the ND-100 linker.
 *
 * Matches the assembler at norsk_data/nd100-as/aout16.c.
 * All sizes in the header are in 16-bit words (the minimum
 * addressable unit on the ND-100).  File I/O offsets are in bytes.
 */

#ifndef AOUT16_H
#define AOUT16_H

#include <stdint.h>

/* a.out magic numbers */
#define A_MAGIC1    0407    /* combined text+data (OMAGIC) */
#define A_MAGIC3    0411    /* separate text and data (split I/D) */
#define A_MAGIC     A_MAGIC1

/* On-disk sizes in bytes */
#define AOUTHDRSZ   16      /* header: 8 x 16-bit words */
#define AOUTSYMSZ   8       /* one symbol entry in bytes */

/*
 * a.out16 file header -- 8 words, all little-endian on disk.
 *
 * Layout on disk (byte offsets):
 *   0-1   a_magic
 *   2-3   a_text
 *   4-5   a_data
 *   6-7   a_bss
 *   8-9   a_syms    (symbol table size in WORDS, = nsyms * 4)
 *  10-11  a_entry
 *  12-13  a_zp
 *  14-15  a_flag
 */
struct aout16_header {
    uint16_t a_magic;       /* magic number: 0407 */
    uint16_t a_text;        /* text segment size (words) */
    uint16_t a_data;        /* data segment size (words) */
    uint16_t a_bss;         /* bss segment size (words) */
    uint16_t a_syms;        /* symbol table size (words) = nsyms * 4 */
    uint16_t a_entry;       /* entry point (word address) */
    uint16_t a_zp;          /* zero-page size (words), 0 on ND-100 */
    uint16_t a_flag;        /* flags: nonzero = reloc info stripped */
};

/*
 * Symbol type constants (assembler encoding, NOT PDP-11/2.11BSD).
 * Low 5 bits = type, bit 5 = external flag.
 */
#define N_UNDF      0x00    /* undefined */
#define N_ABS       0x01    /* absolute */
#define N_TEXT      0x02    /* text segment */
#define N_DATA      0x03    /* data segment */
#define N_BSS       0x04    /* bss segment */
#define N_ZREL      0x05    /* zero-page (not used on ND-100) */
#define N_EXT       0x20    /* external (global) flag */

#define N_TYPE_MASK 0x1F    /* mask for base type */

/*
 * On-disk symbol entry (8 bytes, all fields little-endian).
 *
 * n_type low byte:
 *   For regular symbols: base_type | N_EXT
 *   For stabs symbols:   stabs_type | (desc << 8) packed into 16 bits
 */
struct aout16_sym {
    uint32_t n_strx;        /* string table byte offset */
    uint16_t n_type;        /* type and flags */
    uint16_t n_value;       /* symbol value (word address) */
};

/*
 * Relocation word format (one per text/data word, parallel array).
 *
 * Bits 0:     REL_8 flag (8-bit PC-relative)
 * Bits 1-3:   relocation type
 * Bits 4-15:  symbol number (only for REL_UNDEXT)
 */
#define REL_8       001     /* 8-bit relocation */
#define REL_ZP      002     /* zero-page reference (not used on ND-100) */
#define REL_TEXT    004     /* text segment reference */
#define REL_DATA    006     /* data segment reference */
#define REL_BSS     010     /* bss segment reference */
#define REL_ABS     012     /* absolute (no relocation needed) */
#define REL_UNDEXT  014     /* undefined external (symbol in bits 4-15) */
#define REL_BPTR    016     /* byte pointer (address doubled) */
#define RELMSK      016     /* mask for type bits 1-3 */

/*
 * Object file in memory.  All segment data is word arrays.
 */
struct obj_file {
    char *filename;
    struct aout16_header hdr;

    uint16_t *text;         /* text segment words */
    uint16_t *data;         /* data segment words */
    uint16_t *trel;         /* text relocation words */
    uint16_t *drel;         /* data relocation words */

    struct aout16_sym *syms;/* symbol table entries */
    char *strtab;           /* string table (raw bytes, including 4-byte size) */
    uint32_t strtab_size;   /* string table total size in bytes */
    int nsyms;              /* number of symbol entries */

    /* Assigned base addresses in output (set during Pass 1) */
    uint16_t text_base;
    uint16_t data_base;
    uint16_t bss_base;

    /* Set when this object was loaded from an archive library.
     * Multiply-defined symbols from archive members are not fatal;
     * the first definition (from an earlier .o or archive member)
     * takes precedence, matching traditional Unix ld semantics. */
    int from_archive;
};

/*
 * Linker-defined symbol (synthesized, not from any object file).
 */
struct ld_defsym {
    const char *name;
    uint16_t type;
    uint16_t value;
};

/* aout16.c functions */
struct obj_file *aout16_read(const char *filename);
int aout16_write_exec(const char *outfile,
                      struct obj_file **objs, int nobj,
                      uint16_t text_size, uint16_t data_size,
                      uint16_t bss_size, uint16_t entry,
                      int strip_syms, uint16_t magic,
                      struct ld_defsym *defsyms, int ndefsyms);
int aout16_write_reloc(const char *outfile,
                       struct obj_file **objs, int nobj,
                       uint16_t text_size, uint16_t data_size,
                       uint16_t bss_size);
const char *aout16_sym_name(struct obj_file *obj, int symidx);
void aout16_free(struct obj_file *obj);

#endif /* AOUT16_H */
