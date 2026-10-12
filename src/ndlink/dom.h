/*
 * dom.h - writing a domain file (:DOM), the file the ND-500 monitor places and runs.
 *
 * Sources, and how they are cited:
 *   LM nnnn   ND Linker manual ND-860289-2 EN, appendix E "The new domain format", line
 *             nnnn of the Markdown copy in the NDInsight repository. The manual gives the
 *             header in OCTAL byte numbers.
 *   DOM.md    NDInsight SINTRAN/File-Formats/DOM-FILE-FORMAT.md (hex offsets, taken from
 *             the dom.h of the pcc-nd500 tool chain).
 *   measured  read out of domains the real ND Linker B01 wrote; docs/ndlink/measurements.md
 *             section 3 has the dump.
 *
 * Every number in a domain header is stored most significant byte first (DOM.md 23).
 *
 * The file, as the real linker lays it out when no area size has been changed
 * (measured; DOM.md 29-44; the table at LM 8511-8523 has the same areas but its
 * addresses are printed one octal digit short):
 *
 *     000000H  domain header, 2 pages of 2048 bytes; 2 more pages are kept free (LM 873)
 *     002000H  debug information, 2 MB
 *     202000H  link information, 2 MB
 *     402000H  program segment, 2 MB
 *     602000H  data segment, 32 MB
 *
 * Only what is used is written; the rest of each area is a hole in the file. The file
 * ends with the last byte of the data segment.
 */
#ifndef NDLINK_DOM_H
#define NDLINK_DOM_H

#include <stdint.h>
#include <stdio.h>

#include "link.h"

/* ---- The file ---- */
#define DOM_HEADER_BYTES  0x1000u    /* 2 pages of 2048 bytes (LM 8513)                  */
#define DOM_DEBUG_AT      0x002000u  /* measured; DOM.md 32                              */
#define DOM_LINK_AT       NDL_LINK_AREA_AT /* 202000H: measured; DOM.md 33                 */
#define DOM_PROGRAM_AT    0x402000u  /* measured; DOM.md 34                              */
#define DOM_DATA_AT       0x602000u  /* measured; DOM.md 35                              */

/* ---- File header, the same in :DOM and :SEG (LM 8587-8609, DOM.md 51-62) ---- */
#define DOM_OFF_LINKLOCK  0x00u      /* 0000B: "Magic number. Link keys in other domains
                                        should match this lock"; a random number
                                        (LM 8589, 8958-8964)                             */
#define DOM_OFF_VERSION   0x04u      /* 0004B: version of the linker that made the file  */
#define DOM_OFF_REVISION  0x05u      /*        and its revision (LM 8591)                */
#define DOM_OFF_FLAGS     0x06u      /* 0006B: FLAGS, the high byte of the flag word     */
#define DOM_OFF_MACHINE   0x07u      /* 0007B: MACHINE, the low byte (LM 8966-9000)      */
#define DOM_OFF_OSID      0x08u      /* 0010B: operating system (LM 9008-9014)           */
#define DOM_OFF_PRIVILEGES 0x10u     /* 0020B: domain privileges, 4 words (LM 9016-9036) */

/* FLAGS. The manual numbers the bits of the 16-bit word FLAGS+MACHINE (LM 8996-9000);
 * FLAGS is its high byte, so bit 15 of the word is bit 7 of the byte. */
#define DOM_FLAG_TRAP_BLOCK_VALID 0x08u /* word bit 11: "TrapBlock (TB) is valid"        */
#define DOM_FLAG_IS_DOMAIN        0x10u /* word bit 12: "TRUE if :DOM file"              */
#define DOM_FLAG_ROOT_DOMAIN      0x20u /* word bit 13: "Root-domain. (Multidomain)"     */
#define DOM_FLAG_SINTRAN_III      0x40u /* word bit 14: "SIN-III domain"                 */
#define DOM_FLAG_ND500            0x80u /* word bit 15: "TRUE if ND-500/5000"            */

/* ---- Common part, at the same place in :DOM and :SEG (LM 8644-8694, DOM.md 81-99) ---- */
#define DOM_OFF_FREIND    0xC6u      /* 0306B: free pointer in the name pool             */
#define DOM_OFF_DEBUG_LB  0xC8u      /* 0310B: where the debug information starts        */
#define DOM_OFF_DEBUG_SZ  0xCCu      /* 0314B: its size                                  */
#define DOM_OFF_LINK_LB   0xD0u      /* 0320B: where the link information starts         */
#define DOM_OFF_LINK_SZ   0xD4u      /* 0324B: its size                                  */
#define DOM_OFF_STADDR    0xD8u      /* 0330B: start address                             */
#define DOM_OFF_RESTADDR  0xDCu      /* 0334B: restart address                           */
#define DOM_OFF_THA       0xE0u      /* 0340B: trap handler vector address               */
#define DOM_OFF_MTE2      0xE4u      /* 0344B: mother traps enabled, most significant    */
#define DOM_OFF_MTE1      0xE8u      /* 0350B: ... least significant                     */
#define DOM_OFF_OTE2      0xECu      /* 0354B: own traps enabled                         */
#define DOM_OFF_OTE1      0xF0u      /* 0360B                                            */
#define DOM_OFF_CTE2      0xF4u      /* 0364B: child traps enabled                       */
#define DOM_OFF_CTE1      0xF8u      /* 0370B                                            */
#define DOM_OFF_TEMM2     0xFCu      /* 0374B: trap enable modification mask             */
#define DOM_OFF_TEMM1     0x100u     /* 0400B                                            */
#define DOM_OFF_PRIORITY  0x104u     /* 0404B: process priority, "future extension"      */

/* ---- Domain part ---- */
#define DOM_OFF_LANGUAGE_MSAL 0x248u /* 1110B: source language mask and MSA language
                                        (LM 8719-8720, 9038-9055)                        */
#define DOM_OFF_SEGMENT_TABLE 0x254u /* 1124B: segment 0 (LM 9107)                       */
#define DOM_SEGMENT_ENTRY     56u    /* program part + data part: 1124B, 1214B, 1304B... */
#define DOM_SEGMENT_PART      28u    /* 34B bytes each (LM 8730-8766)                    */
#define DOM_SEGMENTS          32u    /* LM 8726: "repeated for 32 segments"              */
#define DOM_OFF_NAME_POOL     0x954u /* 4524B (LM 8772)                                  */

/* Inside one segment part (LM 8730-8746). */
#define DOM_SEG_LB    0u   /* 00B: where the segment starts in the file                  */
#define DOM_SEG_SZ    4u   /* 04B: its size in bytes                                     */
#define DOM_SEG_ATT   8u   /* 10B: attributes                                            */
#define DOM_SEG_FLA   12u  /* 14B: fixed lower address                                   */
#define DOM_SEG_FUA   16u  /* 20B: fixed upper address                                   */
#define DOM_SEG_AFA   20u  /* 24B: absolute fix address                                  */
#define DOM_SEG_MINP  24u  /* 30B: least number of pages                                 */
#define DOM_SEG_MAXP  26u  /* 32B: greatest number of pages                              */

/* Segment attribute bits (LM 9063-9093). */
#define DOM_ATT_SEGMENT_USED     ((uint32_t)1 << 13) /* "Segment used"                   */
#define DOM_ATT_INSUFF_LOADED    ((uint32_t)1 << 16) /* "Insuff loaded segment"          */
#define DOM_ATT_CACHE            ((uint32_t)1 << 24) /* "Cache"                          */
#define DOM_ATT_PROGRAM_SEGMENT  ((uint32_t)1 << 28) /* "Program segment"                */
#define DOM_ATT_SWAP_ON_SWAPFILE ((uint32_t)1 << 29) /* "Swap on swap file"              */
#define DOM_ATT_PARAMETER_ACCESS ((uint32_t)1 << 30) /* "Parameter access"               */
#define DOM_ATT_WRITE_PERMIT     ((uint32_t)1 << 31) /* "Write permit"                   */

/*
 * What the real linker gives a slave segment it loads with LOAD, and nothing else said
 * (measured on 74 domains, all the same): program 10002000H, data E1002000H.
 */
#define DOM_ATT_PROGRAM_DEFAULT (DOM_ATT_PROGRAM_SEGMENT | DOM_ATT_SEGMENT_USED)
#define DOM_ATT_DATA_DEFAULT    (DOM_ATT_WRITE_PERMIT | DOM_ATT_PARAMETER_ACCESS | \
                                 DOM_ATT_SWAP_ON_SWAPFILE | DOM_ATT_CACHE | \
                                 DOM_ATT_SEGMENT_USED)

/*
 * VERSION and REVISION say which linker made the file (LM 8591). ndlink writes the layout
 * of ND Linker B01 and says so: 'B' and 1, the two bytes B01 itself writes (measured:
 * 42H 01H).
 */
#define DOM_VERSION_B01   0x42u
#define DOM_REVISION_B01  0x01u

/*
 * LINKLOCK. The manual calls it a random number (LM 8962). ND Linker B01 under the nd500x
 * emulator wrote 0 in all 74 domains measured. ndlink writes 0 as well, so that the same
 * input always gives the same file. The lock only matters when another file links to this
 * one (LM 8623), which ndlink cannot do.
 * On a real SINTRAN III the same linker writes a number that is not zero and is another
 * one for every link - measured 2026-10-12: 06360000H, 06350000H, 08040000H, 09C40000H
 * (tests/ndlink/sintran/LIST). Where it takes it from was not read.
 */
#define DOM_LINKLOCK      0u

/*
 * The first privilege word. Measured: 4000H in every domain; the other three words are 0.
 * The manual names two privileges, "Enable escape" and "Privileged instruction allowed"
 * (LM 9018-9019), but the drawing that says which bit is which is lost in the copy of the
 * manual we have. So this is the value B01 writes for a plain domain, not a decoded bit.
 */
#define DOM_PRIVILEGES_WORD0_B01 0x4000u

/* "Restart address: None" is all ones (measured: FFFFFFFFH; LM 9780 shows the text). */
#define DOM_NO_ADDRESS    0xFFFFFFFFu

/*
 * Fill in a domain header for `d`. `header` is DOM_HEADER_BYTES long.
 * The size of the link information is d->link_info_size. The debug information area is
 * empty (size 0): BUGS.md "ndlink N9".
 */
void dom_build_header(const ndl_domain *d, uint8_t *header);

/*
 * The trap enable modification mask: one bit for every trap a program may switch on or
 * off, numbered as in the trap list of SET-TRAP-CONDITION (LM 7212-7260).
 */
uint64_t dom_trap_modification_mask(void);

/*
 * Write the whole domain file to `f` (opened "wb"). Returns 0, or -1 if a write failed.
 */
int dom_write(FILE *f, const ndl_domain *d);

/* How long the file dom_write() makes is: the data area start plus the data size. */
uint32_t dom_file_size(const ndl_domain *d);

#endif /* NDLINK_DOM_H */
