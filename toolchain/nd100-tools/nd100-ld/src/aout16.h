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

    /* Overlay group membership for auto-overlay linking.
     *   0            = BASE text (normal .o)
     *   1..LD_NOVL   = overlay group; text is placed at OVBASE and
     *                  every TEXT|EXT symbol defined here gets a
     *                  thunk synthesized in BASE.
     * Set during argument parsing when an .o follows an
     * --overlay-group flag.  See nd100-ld -Z semantics. */
    int overlay_no;
};

/*
 * Linker-defined symbol (synthesized, not from any object file).
 */
struct ld_defsym {
    const char *name;
    uint16_t type;
    uint16_t value;
};

/* xexec overlay descriptor.
 *
 * Two modes:
 *
 *   --overlay N <file.out>      (pre-linked image, path != NULL)
 *     Reads a previously-linked .out at 050000 and appends its text
 *     after BASE data.  Used for simple self-contained overlays where
 *     the build system pre-links each overlay separately.  No thunks
 *     are generated -- the user runs gen_overlay_thunks.py externally.
 *
 *   --overlay-group N <.o files...> (per-.o placement, one-pass)
 *     .o files are linked TOGETHER with BASE in a single invocation.
 *     Their text is placed at the overlay window VA (OVBASE), the
 *     linker auto-generates thunks in BASE text for every TEXT|EXT
 *     defined in the group, and all symbol references (both intra-
 *     and cross-overlay) resolve to thunk addresses.  Matches the
 *     2.11BSD PDP-11 ld `-Z` semantics.
 *
 *     In this mode, path == NULL.  Group membership is tracked via
 *     obj_file.overlay_no (set during argument parsing).
 *
 * NOVL = 15 matches h/exec.h struct ovlhdr. */
#define LD_NOVL 15
struct ld_overlay {
    const char *path;           /* pre-linked .out, or NULL for -Z mode */
    uint16_t    index;          /* overlay number 1..LD_NOVL */
    uint16_t    a_text;         /* logical text size in words */
    uint16_t    a_text_disk;    /* on-disk text size (may be padded) */
    uint16_t   *text;           /* text bytes (words), malloc'd, owned */
    /* -Z mode only: overlay VA base and running offset into overlay
     * text during layout.  Set to OVBASE for first .o in the group
     * and advanced as more .o's get placed. */
    uint16_t    va_base;        /* first VA for this overlay's text */
    uint16_t    cur_offset;     /* cumulative text size assigned so far */
};

/*
 * Thunk info for auto-overlay output.  When emitting xexec with
 * --overlay-group, the writer appends thunk stubs at the end of
 * BASE text (or at --thunk-base).  Two formats:
 *
 *   overlay_no[t] == 0 (BASE thunk, 2 words):
 *     word 0: JMP I *1   -- jump indirect through next word
 *     word 1: real_addr  -- target function in BASE text
 *
 *   overlay_no[t] > 0 (overlay thunk, 5 words):
 *     word 0: LDA *3     -- load overlay VA from I-space
 *     word 1: SAT N      -- overlay number in T
 *     word 2: JMP I *2   -- jump to _ovhndlr
 *     word 3: sovalue    -- target function overlay VA
 *     word 4: ovhndlr    -- _ovhndlr address
 *
 * overlay_no[], sovalue[], and thunk_va[] are parallel arrays.
 * base_va is the VA of word 0 of thunk 0.
 */
struct ld_thunks {
    uint16_t base_va;           /* first thunk VA (BASE text) */
    uint16_t text_offset;       /* word offset within text section where
                                 * thunks start (= base_va - text_origin).
                                 * The writer zero-pads to this offset
                                 * before emitting thunk words, creating
                                 * a gap when --thunk-base places thunks
                                 * past the end of BASE .o text. */
    int      n;                 /* thunk count */
    uint32_t total_words;       /* total words across all thunks */
    uint16_t ovhndlr_addr;      /* &_ovhndlr in BASE */
    uint8_t  *overlay_no;       /* [n] -- 0 = BASE, >0 = overlay group */
    uint16_t *sovalue;          /* [n] -- target address */
    uint16_t *thunk_va;         /* [n] -- pre-computed VA per thunk */
};

/* aout16.c functions */
struct obj_file *aout16_read(const char *filename);
int aout16_write_exec(const char *outfile,
                      struct obj_file **objs, int nobj,
                      uint16_t text_size, uint16_t data_size,
                      uint16_t bss_size, uint16_t entry,
                      int strip_syms, uint16_t magic,
                      struct ld_defsym *defsyms, int ndefsyms,
                      struct ld_overlay *overlays, int novl,
                      struct ld_thunks *thunks);
int aout16_write_reloc(const char *outfile,
                       struct obj_file **objs, int nobj,
                       uint16_t text_size, uint16_t data_size,
                       uint16_t bss_size);
const char *aout16_sym_name(struct obj_file *obj, int symidx);
void aout16_free(struct obj_file *obj);

/* xexec magic (auto-overlay separate I/D) -- see h/exec.h A_MAGIC6. */
#define A_MAGIC_XEXEC   0431

#endif /* AOUT16_H */
