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
struct exec {
    uint16_t   a_magic;    /* Magic number (16-bit) */
    uint16_t   a_pad;      /* Padding to 32-bit boundary */
    uint32_t   a_text;     /* Size of text segment */
    uint32_t   a_data;     /* Size of initialized data */
    uint32_t   a_bss;      /* Size of uninitialized data */
    uint32_t   a_syms;     /* Size of symbol table */
    uint32_t   a_entry;    /* Entry point */
    uint32_t   a_trsize;   /* Size of text relocation */
    uint32_t   a_drsize;   /* Size of data relocation */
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

/* Text segment file offset  
 * NOTE: NDIX-C assembler writes text immediately after header for all formats
 * The 2048 offset is only used by the linker for final executables
 */
#define N_TXTOFF(x) sizeof(struct exec)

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

#endif /* _ND500_AOUT_H_ */

