/*
 * ND-500/ND-5000 a.out format header
 * 
 * Created from: NDIX-C code analysis + BSD format
 * Date: October 10, 2025
 * Source: Reverse engineered from NDIX-C assembler/linker field usage
 * 
 * This defines the TARGET (ND-500) executable format,
 * NOT the host (Linux) format!
 */

#ifndef _ND500_AOUT_H_
#define _ND500_AOUT_H_

#include <sys/types.h>
#include <stdint.h>

/* 
 * Header for ND-500 a.out files
 * Fields derived from pass2.c and ld.c usage
 * 
 * NOTE: Using explicit int types for cross-platform compatibility
 * ND-500 is 32-bit, but we may compile tools on 64-bit hosts
 */
/*
 * ND-500 a.out header. This MUST mirror, byte-for-byte, the header the NDIX
 * kernel reads on exec: kernel/MASTER/h/user.h `struct Ux_A` is eight 32-bit
 * big-endian words { Ux_mag, Ux_tsize, Ux_dsize, Ux_bsize, Ux_ssize, Ux_entloc,
 * Ux_unused, Ux_relflg }. In particular the magic is a 32-BIT field at offset 0
 * (kern_exec.c does `switch (ux_mag) { case 0413: }`), so the first four bytes
 * of an executable must be the big-endian magic 0x0000010b (ZMAGIC) etc. A
 * 16-bit magic + 16-bit pad would put the value in the wrong word and the
 * kernel would read 0x010b0000 -> ENOEXEC. The fields below map 1:1 to Ux_A
 * (a_syms=Ux_ssize, a_entry=Ux_entloc, a_trsize=Ux_unused, a_drsize=Ux_relflg).
 */
struct exec {
    uint32_t   a_magic;    /* Magic number (32-bit, = Ux_mag) */
    uint32_t   a_text;     /* Size of text segment (Ux_tsize) */
    uint32_t   a_data;     /* Size of initialized data (Ux_dsize) */
    uint32_t   a_bss;      /* Size of uninitialized data (Ux_bsize) */
    uint32_t   a_syms;     /* Size of symbol table (Ux_ssize) */
    uint32_t   a_entry;    /* Entry point (Ux_entloc) */
    uint32_t   a_trsize;   /* Size of text relocation (Ux_unused) */
    uint32_t   a_drsize;   /* Size of data relocation (Ux_relflg) */
} __attribute__((packed));

/* Magic numbers */
#define OMAGIC  0407        /* Object file (old impure) */
#define NMAGIC  0410        /* Read-only text */
#define ZMAGIC  0413        /* Demand paged */
#define IMAGIC  0411        /* ND-500 specific */

/* Check if magic number is valid */
#define N_BADMAG(x) \
    ((x).a_magic != OMAGIC && (x).a_magic != NMAGIC && \
     (x).a_magic != ZMAGIC && (x).a_magic != IMAGIC)

/* Text segment file offset.
 * ZMAGIC (0413, demand-paged executables) places text at the first NBPG
 * (2048-byte) page boundary: the NDIX kernel maps text pages directly from
 * file pages starting at page 1 (sys/vm_pt.c vgetvm -> vinifod(...,bn=1,...)
 * with CLBYTES=2048) and data at page 1+btoc(tsize).  Everything else
 * (IMAGIC/OMAGIC objects) keeps text immediately after the 32-byte header. */
#define AOUT_PAGSIZ 2048
#define N_TXTOFF(x) \
    ((x).a_magic == ZMAGIC ? AOUT_PAGSIZ : (uint32_t)sizeof(struct exec))

/* Symbol table file offset */
#define N_SYMOFF(x) \
    (N_TXTOFF(x) + (x).a_text + (x).a_data + (x).a_trsize + (x).a_drsize)

/* String table file offset */
#define N_STROFF(x) \
    (N_SYMOFF(x) + (x).a_syms)

/*
 * Symbol table entry - IN-MEMORY FORMAT (used by linker)
 * Fields derived from code usage in pass2.c, stab.c, symtab.c, ld.c
 */
struct nlist {
    union {
        char    *n_name;    /* Symbol name (in memory) */
        int32_t n_strx;     /* String table index (in file) */
    } n_un;
    unsigned char n_type;   /* Type flag */
    char          n_other;  /* Auxiliary type info */
    short         n_desc;   /* Description (used by stabs) */
    uint32_t      n_value;  /* Value/address */
    short         n_hash;   /* Hash table index (linker use ONLY) */
};

/*
 * Symbol table entry - ON-DISK FORMAT (in .o and executable files)
 * This is the actual ND-500 a.out format: exactly 12 bytes, no n_hash
 * MUST use this struct for file I/O, NOT struct nlist!
 */
struct nlist_ondisk {
    int32_t       n_strx;   /* String table index */
    unsigned char n_type;   /* Type flag */
    char          n_other;  /* Auxiliary type info */
    int16_t       n_desc;   /* Description (used by stabs) */
    uint32_t      n_value;  /* Value/address */
} __attribute__((packed));

#define NLIST_SIZE 12  /* Size of on-disk symbol table entry */

/* Symbol type values */
#define N_UNDF  0x00        /* Undefined */
#define N_ABS   0x02        /* Absolute */
#define N_TEXT  0x04        /* Text segment */
#define N_DATA  0x06        /* Data segment */
#define N_BSS   0x08        /* BSS segment */
#define N_COMM  0x12        /* Common symbol (unallocated) */
#define N_EXT   0x01        /* External symbol bit */
#define N_TYPE  0x1e        /* Mask for type bits */
#define N_STAB  0xe0        /* Debugging symbol */

/* Relocation information */
struct relocation_info {
    int      r_address;     /* Offset in segment */
    unsigned r_symbolnum:24,/* Symbol index or segment */
             r_pcrel:1,     /* PC relative */
             r_length:2,    /* 0=byte, 1=word, 2=long */
             r_extern:1,    /* External symbol */
             r_pad:4;       /* Padding */
};

/*
 * ===========================================================================
 * Big-endian on-disk serialization
 *
 * The ND-500 is a BIG-ENDIAN 32-bit machine. Its a.out metadata (this header,
 * the symbol table, and relocations) is stored big-endian on disk, exactly as
 * the NDIX kernel's exec (sys/kern_exec.c) and the original ND tools read it.
 * The cross tools run on a little-endian x86_64 host, so file I/O of these
 * structures MUST go through the pack/unpack helpers below rather than a raw
 * read()/write() of the host struct (which would emit little-endian and make
 * the kernel see a byte-swapped magic -> ENOEXEC). The instruction/data PAYLOAD
 * is already emitted big-endian by the assembler; only the metadata is fixed
 * here. Sizes: exec = 32 bytes, nlist_ondisk = 12 bytes, reloc = 8 bytes.
 * ===========================================================================
 */
static inline uint16_t aout_be_get16(const unsigned char *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}
static inline uint32_t aout_be_get32(const unsigned char *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |  (uint32_t)p[3];
}
static inline void aout_be_put16(unsigned char *p, uint16_t v) {
    p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v;
}
static inline void aout_be_put32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v >> 24); p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);  p[3] = (unsigned char)v;
}

#define AOUT_EXEC_DISK_SIZE  32
#define AOUT_NLIST_DISK_SIZE 12
#define AOUT_RELOC_DISK_SIZE 8

static inline void aout_pack_exec(unsigned char buf[AOUT_EXEC_DISK_SIZE], const struct exec *h) {
    aout_be_put32(buf + 0,  h->a_magic);
    aout_be_put32(buf + 4,  h->a_text);
    aout_be_put32(buf + 8,  h->a_data);
    aout_be_put32(buf + 12, h->a_bss);
    aout_be_put32(buf + 16, h->a_syms);
    aout_be_put32(buf + 20, h->a_entry);
    aout_be_put32(buf + 24, h->a_trsize);
    aout_be_put32(buf + 28, h->a_drsize);
}
static inline void aout_unpack_exec(const unsigned char buf[AOUT_EXEC_DISK_SIZE], struct exec *h) {
    h->a_magic  = aout_be_get32(buf + 0);
    h->a_text   = aout_be_get32(buf + 4);
    h->a_data   = aout_be_get32(buf + 8);
    h->a_bss    = aout_be_get32(buf + 12);
    h->a_syms   = aout_be_get32(buf + 16);
    h->a_entry  = aout_be_get32(buf + 20);
    h->a_trsize = aout_be_get32(buf + 24);
    h->a_drsize = aout_be_get32(buf + 28);
}

static inline void aout_pack_nlist(unsigned char buf[AOUT_NLIST_DISK_SIZE], const struct nlist_ondisk *n) {
    aout_be_put32(buf + 0, (uint32_t)n->n_strx);
    buf[4] = (unsigned char)n->n_type;
    buf[5] = (unsigned char)n->n_other;
    aout_be_put16(buf + 6, (uint16_t)n->n_desc);
    aout_be_put32(buf + 8, n->n_value);
}
static inline void aout_unpack_nlist(const unsigned char buf[AOUT_NLIST_DISK_SIZE], struct nlist_ondisk *n) {
    n->n_strx  = (int32_t)aout_be_get32(buf + 0);
    n->n_type  = buf[4];
    n->n_other = (char)buf[5];
    n->n_desc  = (int16_t)aout_be_get16(buf + 6);
    n->n_value = aout_be_get32(buf + 8);
}

/* Relocation: r_address (32) then a big-endian, MSB-first bitfield word:
 * bits 31..8 = r_symbolnum(24), bit 7 = r_pcrel, bits 6..5 = r_length(2),
 * bit 4 = r_extern, bits 3..0 = r_pad(4). */
static inline void aout_pack_reloc(unsigned char buf[AOUT_RELOC_DISK_SIZE], const struct relocation_info *r) {
    aout_be_put32(buf + 0, (uint32_t)r->r_address);
    uint32_t w = ((uint32_t)(r->r_symbolnum & 0xFFFFFF) << 8) |
                 ((uint32_t)(r->r_pcrel  & 0x1) << 7) |
                 ((uint32_t)(r->r_length & 0x3) << 5) |
                 ((uint32_t)(r->r_extern & 0x1) << 4) |
                  (uint32_t)(r->r_pad    & 0xF);
    aout_be_put32(buf + 4, w);
}
static inline void aout_unpack_reloc(const unsigned char buf[AOUT_RELOC_DISK_SIZE], struct relocation_info *r) {
    r->r_address   = (int)aout_be_get32(buf + 0);
    uint32_t w     = aout_be_get32(buf + 4);
    r->r_symbolnum = (w >> 8) & 0xFFFFFF;
    r->r_pcrel     = (w >> 7) & 0x1;
    r->r_length    = (w >> 5) & 0x3;
    r->r_extern    = (w >> 4) & 0x1;
    r->r_pad       = w & 0xF;
}

#endif /* _ND500_AOUT_H_ */

