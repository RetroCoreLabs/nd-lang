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
 *
 * THE HEADER, ONE LINE PER FIELD (offsets in hex; the manual's octal in brackets)
 *
 *     0000H  4  LINKLOCK        random lock; 0 from ndlink (see DOM_LINKLOCK)
 *     0004H  1  VERSION         ASCII letter of the linker, 'B' = 42H
 *     0005H  1  REVISION        number, 1
 *     0006H  1  FLAGS           the high byte of the 16-bit word FLAGS+MACHINE (DOM_FLAG_*)
 *     0007H  1  MACHINE         0 in every one of 15 real domains
 *     0008H  1  OSID            0 in every one of 15 real domains
 *     0009H  1  (reserved)      0
 *     000AH  6  SUBSYSTEM_KEY   0 (DOM.md; not written by ndlink)
 *     0010H  8  PRIVILEGES      four 16-bit words; word 0 is 4000H
 *     0026H  8  MOTHER          domain reference; 0 (ndlink makes no mother domain)
 *     002EH  128 CHILDREN       16 domain references; 0
 *     00C6H  2  FREIND          free byte pointer into the name pool; 0
 *     00C8H  4  DEBUG_LB        file offset of the debug information (2000H)
 *     00CCH  4  DEBUG_SZ        its size; 0 (BUGS.md N9)
 *     00D0H  4  LINK_LB         file offset of the link information (202000H)
 *     00D4H  4  LINK_SZ         its size
 *     00D8H  4  STADDR          start address, FFFFFFFFH if none
 *     00DCH  4  RESTADDR        restart address, FFFFFFFFH
 *     00E0H  4  THA             trap handler address
 *     00E4H  32 MTE2 MTE1 OTE2 OTE1 CTE2 CTE1 TEMM2 TEMM1   four 64-bit trap masks, each
 *                               as a high word then a low word
 *     0104H  4  PRIORITY        0
 *     0248H  4  language word   source languages (bits 31..22) + language of the MSA (7..0)
 *     0254H  56 x 32            the segment table: per logical segment, one program part
 *                               and one data part of 28 bytes (DOM_SEG_*)
 *     0954H  ... name pool      empty
 *
 * WHERE DOM-FILE-FORMAT.md (NDInsight SINTRAN/File-Formats) IS INCOMPLETE. Its offsets,
 * the segment table at 254H + 56 * N, attribute bits 13 and 28 and the FLAGS bits were
 * checked on 15 real domains: no bug found (docs/ndinsight-format-review.md section 1).
 * Three things it does not say, all measured and used below:
 *   - VERSION and REVISION hold an ASCII letter and a number: 42H 01H ("B", 1 = B01) in
 *     TRAP2, LEX46 and TEST-REAL; other values in the vendor domains (section 3 fact 5 of
 *     the review);
 *   - its "random lock value" for LINKLOCK is too loose: the lower 16 bits are 0 in every
 *     real non-zero value, and FFFF0000H is the value in 9 of 13 vendor domains.
 *   - FLAGS is F0H when the load session had no SET-TRAP-CONDITION, F8H with one (10 of 15
 *     domains have F8H, 5 have F0H): the document's section 10 shows only F8H.
 */
#ifndef NDLINK_DOM_H
#define NDLINK_DOM_H

#include <stdint.h>
#include <stdio.h>

#include "link.h"

/* ---- The file ---- */
#define DOM_PAGE_BYTES     2048u       /* the page of the ND-500 file system            */
#define DOM_HEADER_PAGES   2u          /* the header takes 2 pages (LM 8513) ...         */
#define DOM_FREE_PAGES     2u          /* ... and 2 more are kept free (LM 873)          */
#define DOM_AREA_BYTES_2MB 0x00200000u /* debug, link information and program area      */
#define DOM_HEADER_BYTES   (DOM_HEADER_PAGES * DOM_PAGE_BYTES) /* 1000H                */
#define DOM_DEBUG_AT                                                                               \
    ((DOM_HEADER_PAGES + DOM_FREE_PAGES) * DOM_PAGE_BYTES) /* 2000H: measured; DOM.md 32 */
#define DOM_LINK_AT    NDL_LINK_AREA_AT /* 202000H: measured; DOM.md 33             */
#define DOM_PROGRAM_AT (DOM_LINK_AT + DOM_AREA_BYTES_2MB)    /* 402000H: measured; DOM.md 34 */
#define DOM_DATA_AT    (DOM_PROGRAM_AT + DOM_AREA_BYTES_2MB) /* 602000H: measured; DOM.md 35 */

/* ---- File header, the same in :DOM and :SEG (LM 8587-8609, DOM.md 51-62) ---- */
#define DOM_OFF_LINKLOCK                                                                           \
    0x00u                        /* 0000B: "Magic number. Link keys in other domains
                                        should match this lock"; a random number
                                        (LM 8589, 8958-8964)                             */
#define DOM_OFF_VERSION    0x04u /* 0004B: version of the linker that made the file  */
#define DOM_OFF_REVISION   0x05u /*        and its revision (LM 8591)                */
#define DOM_OFF_FLAGS      0x06u /* 0006B: FLAGS, the high byte of the flag word     */
#define DOM_OFF_MACHINE    0x07u /* 0007B: MACHINE, the low byte (LM 8966-9000)      */
#define DOM_OFF_OSID       0x08u /* 0010B: operating system (LM 9008-9014)           */
#define DOM_OFF_PRIVILEGES 0x10u /* 0020B: domain privileges, 4 words (LM 9016-9036) */

/*
 * FLAGS. The manual numbers the bits of the 16-bit word FLAGS+MACHINE (LM 8996-9000);
 * FLAGS is its high byte, so bit 15 of the word is bit 7 of the byte. The enum gives the
 * bit number INSIDE THE BYTE; the DOM_FLAG_ masks below are built from it.
 *
 *     byte bit   word bit   name (LM / DOM.md)                  ndlink writes
 *        7          15      "TRUE if ND-500/5000"                1
 *        6          14      "SIN-III domain"                     1
 *        5          13      "Root-domain. (Multidomain)"         1
 *        4          12      "TRUE if :DOM file" (not :SEG)       1
 *        3          11      "TrapBlock (TB) is valid"            0 (see dom_build_header)
 *      2..0        10..8    not named                            0
 *
 * So ndlink writes F0H. Measured: F0H in 5 of 15 real domains, F8H in the other 10 (the
 * ones whose load session had SET-TRAP-CONDITION).
 */
enum dom_flag_bit
{
    DOM_FLAGBIT_TRAP_BLOCK_VALID = 3,
    DOM_FLAGBIT_IS_DOMAIN = 4,
    DOM_FLAGBIT_ROOT_DOMAIN = 5,
    DOM_FLAGBIT_SINTRAN_III = 6,
    DOM_FLAGBIT_ND500 = 7
};
#define DOM_FLAG_TRAP_BLOCK_VALID (1u << DOM_FLAGBIT_TRAP_BLOCK_VALID) /* 08H */
#define DOM_FLAG_IS_DOMAIN        (1u << DOM_FLAGBIT_IS_DOMAIN)        /* 10H */
#define DOM_FLAG_ROOT_DOMAIN      (1u << DOM_FLAGBIT_ROOT_DOMAIN)      /* 20H */
#define DOM_FLAG_SINTRAN_III      (1u << DOM_FLAGBIT_SINTRAN_III)      /* 40H */
#define DOM_FLAG_ND500            (1u << DOM_FLAGBIT_ND500)            /* 80H */

/* ---- Common part, at the same place in :DOM and :SEG (LM 8644-8694, DOM.md 81-99) ---- */
#define DOM_OFF_FREIND   0xC6u /* 0306B: free pointer in the name pool             */
#define DOM_OFF_DEBUG_LB 0xC8u /* 0310B: where the debug information starts        */
#define DOM_OFF_DEBUG_SZ 0xCCu /* 0314B: its size                                  */
#define DOM_OFF_LINK_LB  0xD0u /* 0320B: where the link information starts         */
#define DOM_OFF_LINK_SZ  0xD4u /* 0324B: its size                                  */
#define DOM_OFF_STADDR   0xD8u /* 0330B: start address                             */
#define DOM_OFF_RESTADDR 0xDCu /* 0334B: restart address                           */
#define DOM_OFF_THA      0xE0u /* 0340B: trap handler vector address               */
#define DOM_OFF_MTE2                                                                               \
    0xE4u                       /* 0344B: mother traps enabled, most significant. DOM.md
                                        calls it "Memory Trap Enable"; the manual (LM 8644-8694)
                                        says mother, as its neighbours own (OTE), child (CTE)
                                        fit. Not verified: no real domain has a mother.  */
#define DOM_OFF_MTE1     0xE8u  /* 0350B: ... least significant                     */
#define DOM_OFF_OTE2     0xECu  /* 0354B: own traps enabled                         */
#define DOM_OFF_OTE1     0xF0u  /* 0360B                                            */
#define DOM_OFF_CTE2     0xF4u  /* 0364B: child traps enabled                       */
#define DOM_OFF_CTE1     0xF8u  /* 0370B                                            */
#define DOM_OFF_TEMM2    0xFCu  /* 0374B: trap enable modification mask             */
#define DOM_OFF_TEMM1    0x100u /* 0400B                                            */
#define DOM_OFF_PRIORITY 0x104u /* 0404B: process priority, "future extension"      */

/* ---- Domain part ---- */
/*
 * The language word at 1110B (LM 8719-8720, 9038-9055), 32 bits:
 *
 *     bits 31..22   one bit per source language that was loaded, bit 31 = code 0
 *                   (assembly) down to bit 22 = code 9 (BASIC): NRF_LANGUAGE_MASK_BIT()
 *     bits 21..8    not used (0)
 *     bits  7..0    the language code of the module that gave the main start address
 *                   (MSA); FFH when there is no start address (NDL_NO_MSA_LANGUAGE)
 *
 * Measured: 20000002H for a PLANC program (bit 29, MSA language 2); A0000002H for one
 * that also took an assembly module out of the library (bits 31 and 29); 200000FFH for a
 * module that only exports.
 */
enum dom_language_word
{
    DOM_LANG_MSA_MASK = 0xFF, /* bits 7..0: language of the main start address  */
    DOM_LANG_MSA_SHIFT = 0,
    DOM_LANG_BITS_FIRST = 22, /* the lowest bit that stands for a language (BASIC) */
    DOM_LANG_BITS_LAST = 31   /* the highest (assembly)                          */
};

/*
 * The traps of SET-TRAP-CONDITION (LM 7212-7260), numbered as in the manual; trap number n
 * is bit n of each 64-bit trap mask (MTE, OTE, CTE, TEMM). The manual's list, grouped by
 * what a program may do with the trap:
 *
 *     9        OVERFLOW                                       ignorable
 *     11-29    INVALID-OPERATION ... PROGRAMMED-TRAP          ignorable
 *     30-36    DISABLE-PROCESS-SWITCH-TIMEOUT ...
 *              PROTECT-VIOLATION                              non-ignorable
 *     37-41    TRAP-HANDLER-MISSING ... HARDWARE-FAULT        fatal (always reset)
 *
 * dom_trap_modification_mask() sets the bits of the first three groups.
 */
enum dom_trap
{
    DOM_TRAP_OVERFLOW = 9,
    DOM_TRAP_FIRST_IGNORABLE = 11,    /* INVALID-OPERATION */
    DOM_TRAP_LAST_NON_IGNORABLE = 36, /* PROTECT-VIOLATION */
    DOM_TRAP_FIRST_FATAL = 37         /* TRAP-HANDLER-MISSING */
};

#define DOM_OFF_LANGUAGE_MSAL                                                                      \
    0x248u                           /* 1110B: source language mask and MSA language
                                        (LM 8719-8720, 9038-9055)                        */
#define DOM_OFF_SEGMENT_TABLE 0x254u /* 1124B: segment 0 (LM 9107)                       */
#define DOM_SEGMENT_ENTRY     56u    /* program part + data part: 1124B, 1214B, 1304B... */
#define DOM_SEGMENT_PART      28u    /* 34B bytes each (LM 8730-8766)                    */
#define DOM_SEGMENTS          32u    /* LM 8726: "repeated for 32 segments"              */
#define DOM_OFF_NAME_POOL     0x954u /* 4524B (LM 8772)                                  */

/* Inside one segment part (LM 8730-8746). */
#define DOM_SEG_LB   0u  /* 00B: where the segment starts in the file                  */
#define DOM_SEG_SZ   4u  /* 04B: its size in bytes                                     */
#define DOM_SEG_ATT  8u  /* 10B: attributes                                            */
#define DOM_SEG_FLA  12u /* 14B: fixed lower address                                   */
#define DOM_SEG_FUA  16u /* 20B: fixed upper address                                   */
#define DOM_SEG_AFA  20u /* 24B: absolute fix address                                  */
#define DOM_SEG_MINP 24u /* 30B: least number of pages                                 */
#define DOM_SEG_MAXP 26u /* 32B: greatest number of pages                              */

/*
 * Segment attribute bits (LM 9063-9093), the 32-bit ATT word of a segment part.
 * DOM_ATTBIT_ is the bit number, DOM_ATT_ the mask. The names of the bits ndlink does not
 * write are the ones of NDInsight SINTRAN/File-Formats/DOM-FILE-FORMAT.md section 6; they
 * are listed so that a domain can be read bit by bit. Bits 0 to 9 are not named anywhere.
 * The last column is what ndlink writes in the program part and in the data part of a plain
 * LOAD (measured: 10002000H and E1002000H, 74 domains).
 *
 *     bit  name                       ndlink writes it in   note
 *      10  FIXED_ABSOLUTE               -                  fixed segment: FLA/FUA/AFA stay 0
 *      11  FIXED_CONTIGUOUS             -                  (same)
 *      12  FIXED_SCATTERED              -                  (same)
 *      13  SEGMENT_USED                both               "Segment used": test before a read
 *      14  LINKED_SEGMENT              -                  LB/SZ: name pool index and link key
 *      15  ROUTINE_VECTOR              -                  set in 4 of 13 vendor domains (1000A000H)
 *      16  INSUFF_LOADED              when names wait    "Insuff loaded segment" (dom_build_header)
 *      17  FORTRAN_COMMON              -
 *      18  OTHER_MACHINE               -
 *      19  START_VECTOR                -                  start vector on this segment
 *      20  INDIRECT                    -
 *      21  SHARED_ND100                -
 *      22  COPY_CAPABILITY             -
 *      23  CLEAR_CAPABILITY            -
 *      24  CACHE                       data part          "Cache"
 *      25  FILE_AS_SEGMENT             -
 *      26  EMPTY_DATA                  -
 *      27  SHARED_DATA                 -
 *      28  PROGRAM_SEGMENT             program part       "Program segment"
 *      29  SWAP_ON_SWAPFILE            data part          "Swap on swap file"
 *      30  PARAMETER_ACCESS            data part          "Parameter access"
 *      31  WRITE_PERMIT                data part          "Write permit"
 */
enum dom_att_bit
{
    DOM_ATTBIT_FIXED_ABSOLUTE = 10,
    DOM_ATTBIT_FIXED_CONTIGUOUS = 11,
    DOM_ATTBIT_FIXED_SCATTERED = 12,
    DOM_ATTBIT_SEGMENT_USED = 13,
    DOM_ATTBIT_LINKED_SEGMENT = 14,
    DOM_ATTBIT_ROUTINE_VECTOR = 15,
    DOM_ATTBIT_INSUFF_LOADED = 16,
    DOM_ATTBIT_FORTRAN_COMMON = 17,
    DOM_ATTBIT_OTHER_MACHINE = 18,
    DOM_ATTBIT_START_VECTOR = 19,
    DOM_ATTBIT_INDIRECT = 20,
    DOM_ATTBIT_SHARED_ND100 = 21,
    DOM_ATTBIT_COPY_CAPABILITY = 22,
    DOM_ATTBIT_CLEAR_CAPABILITY = 23,
    DOM_ATTBIT_CACHE = 24,
    DOM_ATTBIT_FILE_AS_SEGMENT = 25,
    DOM_ATTBIT_EMPTY_DATA = 26,
    DOM_ATTBIT_SHARED_DATA = 27,
    DOM_ATTBIT_PROGRAM_SEGMENT = 28,
    DOM_ATTBIT_SWAP_ON_SWAPFILE = 29,
    DOM_ATTBIT_PARAMETER_ACCESS = 30,
    DOM_ATTBIT_WRITE_PERMIT = 31
};
#define DOM_ATT_FIXED_ABSOLUTE   ((uint32_t)1 << DOM_ATTBIT_FIXED_ABSOLUTE)
#define DOM_ATT_FIXED_CONTIGUOUS ((uint32_t)1 << DOM_ATTBIT_FIXED_CONTIGUOUS)
#define DOM_ATT_FIXED_SCATTERED  ((uint32_t)1 << DOM_ATTBIT_FIXED_SCATTERED)
#define DOM_ATT_SEGMENT_USED     ((uint32_t)1 << DOM_ATTBIT_SEGMENT_USED)
#define DOM_ATT_LINKED_SEGMENT   ((uint32_t)1 << DOM_ATTBIT_LINKED_SEGMENT)
#define DOM_ATT_ROUTINE_VECTOR   ((uint32_t)1 << DOM_ATTBIT_ROUTINE_VECTOR)
#define DOM_ATT_INSUFF_LOADED    ((uint32_t)1 << DOM_ATTBIT_INSUFF_LOADED)
#define DOM_ATT_CACHE            ((uint32_t)1 << DOM_ATTBIT_CACHE)
#define DOM_ATT_PROGRAM_SEGMENT  ((uint32_t)1 << DOM_ATTBIT_PROGRAM_SEGMENT)
#define DOM_ATT_SWAP_ON_SWAPFILE ((uint32_t)1 << DOM_ATTBIT_SWAP_ON_SWAPFILE)
#define DOM_ATT_PARAMETER_ACCESS ((uint32_t)1 << DOM_ATTBIT_PARAMETER_ACCESS)
#define DOM_ATT_WRITE_PERMIT     ((uint32_t)1 << DOM_ATTBIT_WRITE_PERMIT)

/*
 * What the real linker gives a slave segment it loads with LOAD, and nothing else said
 * (measured on 74 domains, all the same): program 10002000H, data E1002000H.
 */
#define DOM_ATT_PROGRAM_DEFAULT (DOM_ATT_PROGRAM_SEGMENT | DOM_ATT_SEGMENT_USED)
#define DOM_ATT_DATA_DEFAULT                                                                       \
    (DOM_ATT_WRITE_PERMIT | DOM_ATT_PARAMETER_ACCESS | DOM_ATT_SWAP_ON_SWAPFILE | DOM_ATT_CACHE |  \
     DOM_ATT_SEGMENT_USED)

/*
 * VERSION and REVISION say which linker made the file (LM 8591). ndlink writes the layout
 * of ND Linker B01 and says so: 'B' and 1, the two bytes B01 itself writes (measured:
 * 42H 01H).
 */
#define DOM_VERSION_B01  0x42u
#define DOM_REVISION_B01 0x01u

/*
 * LINKLOCK. The manual calls it a random number (LM 8962). ND Linker B01 under the nd500x
 * emulator wrote 0 in all 74 domains measured. ndlink writes 0 as well, so that the same
 * input always gives the same file. The lock only matters when another file links to this
 * one (LM 8623), which ndlink cannot do.
 * On a real SINTRAN III the same linker writes a number that is not zero and is another
 * one for every link - measured 2026-10-12: 06360000H, 06350000H, 08040000H, 09C40000H
 * (tests/ndlink/sintran/LIST). Where it takes it from was not read.
 */
#define DOM_LINKLOCK 0u

/*
 * The first privilege word. Measured: 4000H in every domain; the other three words are 0.
 * The manual names two privileges, "Enable escape" and "Privileged instruction allowed"
 * (LM 9018-9019), but the drawing that says which bit is which is lost in the copy of the
 * manual we have. So this is the value B01 writes for a plain domain, not a decoded bit.
 */
#define DOM_PRIVILEGES_WORD0_BIT 14u /* the one bit B01 sets; its name is not known */
#define DOM_PRIVILEGES_WORD0_B01 (1u << DOM_PRIVILEGES_WORD0_BIT) /* 4000H */

/* "Restart address: None" is all ones (measured: FFFFFFFFH; LM 9780 shows the text). */
#define DOM_NO_ADDRESS 0xFFFFFFFFu

/**
 * @brief Fill in a domain header.
 *
 * The size of the link information is d->link_info_size. The debug information area is
 * empty (size 0): BUGS.md "ndlink N9".
 *
 * @param d       the closed domain
 * @param header  receives the header; DOM_HEADER_BYTES long
 */
void dom_build_header(const ndl_domain *d, uint8_t *header);

/**
 * @brief Give the trap enable modification mask.
 *
 * One bit for every trap a program may switch on or off, numbered as in the trap list of
 * SET-TRAP-CONDITION (LM 7212-7260).
 *
 * @return the mask
 */
uint64_t dom_trap_modification_mask(void);

/**
 * @brief Write the whole domain file.
 *
 * @param f  the output, opened "wb"
 * @param d  the closed domain
 * @return 0, or -1 if a write failed
 */
int dom_write(FILE *f, const ndl_domain *d);

/**
 * @brief Give the length of the file dom_write() makes.
 *
 * That is the data area start plus the data size.
 *
 * @param d  the closed domain
 * @return the length in bytes
 */
uint32_t dom_file_size(const ndl_domain *d);

/*
 * THE COMPRESSED LAYOUT - what the COMPRESS command of the Linker's service program makes
 * out of a domain file (LM 3906-3945: "Packs the contents of a segment or domain file,
 * resulting in a file without holes"). ND Linker B01 does NOT write it when it closes a
 * domain; the sparse layout above is what CLOSE writes, and COMPRESS is a separate command
 * run afterwards. Measured on lane 2 (SINTRAN III VSX/500 L on nd100x, LINKER-B01
 * COMPRESS with its defaults: debug and link information kept, not contiguous) on TRAP2,
 * BE29 and PKR01, 2026-12-02; docs/ndlink/measurements.md section 15:
 *
 *     000000H  the header, 2 pages, as before
 *     001000H  debug information (DEBUG_LB = 1000H; its size is 0 in every domain measured)
 *     001000H  link information, LINK_SZ bytes, then zeros to the next 2048-byte page
 *              (the bytes the sparse file has behind the list are NOT copied)
 *     next     for every segment part with SEGMENT_USED, program part before data part:
 *              SZ bytes, then zeros to the next page; LB in the segment table = this place
 *     end      the file ends on a page boundary ("compressed into N pages", N = 2 for the
 *              header + the pages of each area)
 *
 * Nothing else in the header changes: LINKLOCK, sizes, attributes, the unused segment
 * entries stay as they were. In the link information every ELINK (the address of the next
 * entry) is rebased: in the sparse file it is an address in the real linker's address space,
 * (file segment << 27) + 202000H + offset; after COMPRESS it is the plain file address,
 * new LINK_LB + offset, with segment number 0. Measured with file segment 1 only (SINTRAN
 * III); that the segment bits are dropped whatever they were is inferred, not measured.
 */
#define DOM_COMPRESS_PAGE_BYTES 2048u /* the areas start on 2048-byte pages ("Copying ... -
                                         3 pages", BE29: program 1020H bytes = 3 pages)    */

/**
 * @brief Build the sparse domain file (the one dom_write() writes) in memory.
 *
 * @param d    the closed domain
 * @param out  receives the bytes (malloc; the caller frees them)
 * @param len  receives the length, dom_file_size(d)
 * @return 0, or -1 if there is no memory
 */
int dom_image(const ndl_domain *d, uint8_t **out, size_t *len);

/**
 * @brief Do what the Linker service program's COMPRESS does to a sparse domain file.
 *
 * Refuses (returns -1 and sets `why`) what was not measured: debug information that is not
 * empty, a used segment part of size 0, a link entry whose ELINK points outside the list.
 * An area of size 0 takes no page (measured: debug information in every file, link
 * information in TRAP2N).
 *
 * @param in       the sparse domain file
 * @param in_len   its length
 * @param out      receives the compressed file (malloc; the caller frees it)
 * @param out_len  receives its length, a whole number of 2048-byte pages
 * @param why      receives the reason on a refusal
 * @return 0, or -1
 */
int dom_compress(const uint8_t *in, size_t in_len, uint8_t **out, size_t *out_len,
                 const char **why);

#endif /* NDLINK_DOM_H */
