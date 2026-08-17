/*
 * DESCRIPTION-FILE:DESC - byte-level entry layout
 *
 * Source: NDInsight repository, SINTRAN/File-Formats/DESCRIPTION-FILE-FORMAT.md
 *         and SINTRAN/File-Formats/desc-format.json, whose segment-entry
 *         offsets come from NDInsight
 *         SINTRAN/ND500/nd-500-mon/CARVE-ANSWER-DESC-FIELD-OFFSETS-2026-08-11.md
 *
 * DESCRIPTION-FILE:DESC is a per-SINTRAN-user index for the OLD ND-500(0)
 * domain format (:PSEG/:DSEG/:LINK files, not the newer self-contained
 * :DOM format - see nd500/dom.h for that one). It lets the old Linkage-
 * Loader (NLL) resolve a bare domain name to its files and bookkeeping.
 *
 * VERIFICATION STATUS (2026-08-17)
 *
 * The segment-entry field offsets below are no longer guesses. They were
 * read out of the ND-500 Loader/Debug Monitor's own code (MON-DEBUG:PROG
 * J04), which reads one raw 192-byte segment entry into a fixed buffer at
 * bank-1 word 037705B and then prints each field immediately after
 * printing that field's own name. Each label print is followed by exactly
 * one field load, so the label-to-offset pairing is not open to
 * interpretation. Each entry in the table below cites the loading
 * instruction's address in that program.
 *
 * An earlier version of this header said an exhaustive byte scan had found
 * no match for PLB/PSIZE/DLB/DSIZE at any offset. That scan could not have
 * worked, and the reason is the single most important fact about this
 * format:
 *
 *     THE SIZE FIELDS STORE THE LAST BYTE INDEX, NOT A BYTE COUNT.
 *
 *     PLB + PSIZE + 1 = .pseg file size
 *     DLB + DSIZE + 1 = .dseg file size
 *
 * Satisfied by all six segment entries across four DESC files from three
 * independently produced product installs (NLL H02, LED B03, COBOL-85 K01),
 * each checked against the real .pseg/.dseg file sitting beside it. The
 * COBOL install was found after the offsets were already fixed, so it is a
 * witness the conclusion was not fitted to, and it agrees.
 *
 * The scan was looking for the file sizes themselves,
 * which are never present. The same inclusive-last-index convention appears
 * twice more in the monitor's own reader (it reads the 192-byte segment
 * record with a length word of 277B = 191, and the 56-byte domain entry
 * with 67B = 55), so this is the house style of the program that owns the
 * file rather than a coincidence.
 *
 * Note that the monitor only ever displays these fields - it never adjusts
 * them. The +1 above is derived from the files, not from read-side code.
 * The writer is NLL, which has not been carved.
 *
 * What is still NOT verified, and is therefore still omitted below:
 *   - Domain-entry fields past DNAME (childDomains, mother, ..., dbitmap).
 *     The manual's field order is all there is. The monitor does print
 *     domain-entry doubles at words 0, 17B, 21B, 23B, 25B, 30B and 32B, so
 *     the same method would settle them.
 *   - Segment-entry bytes 74-84. The manual calls these the COMSEGSIZE /
 *     N100SEGNO arrays; the monitor prints two byte strings there, using a
 *     character count at word 37B (byte 62). Both cannot be right. This is
 *     recorded as unadjudicated in the NDInsight spec files and must stay
 *     that way until it is settled.
 *   - Process Entry internals beyond "1 byte", and the entire Symbol Entry
 *     layout.
 *
 * Do NOT add unverified offsets below without also updating desc-format.json's
 * "verified" markers - the point of the split is that callers can trust every
 * field this header exposes.
 */

#ifndef ND500_DESC_H
#define ND500_DESC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Read big-endian values from a byte pointer (same convention as nd500/dom.h) */
static inline uint32_t desc_read32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static inline uint16_t desc_read16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

/*============================================================================
 * Entry sizes - CONFIRMED, and now also confirmed from the monitor's own
 * record readers (segment record length word 277B = 191 = 192-1, domain
 * entry length word 67B = 55 = 56-1).
 *============================================================================*/
#define DESC_PROCESS_ENTRY_SIZE  1     /* size stated by the manual, not independently verified */
#define DESC_DOMAIN_ENTRY_SIZE   56    /* CONFIRMED */
#define DESC_SEGMENT_ENTRY_SIZE  192   /* CONFIRMED */

/*============================================================================
 * File geometry - CONFIRMED from READ-DOMAIN-ENTRY at 013454B, which
 * computes a domain entry's file position from its index as
 *
 *     position = 56*index + 256*(index div 32 + 1)
 *
 * (multiply constant 70B = 56 at 013520B, divide by 40B = 32 and add 1 at
 * 013473B-013475B, shift left 8 = *256 at 013476B). That is 2048-byte pages,
 * each one a 256-byte header followed by 32 domain entries of 56 bytes:
 * 56*32 + 256 = 2048 exactly. Entry 0 therefore starts at byte 256.
 *
 * This also explains the old puzzle that the documented domain-entry fields
 * sum to 54 while real entries sit 56 bytes apart - the entry is 56 because
 * 32 of them plus the page header fill a page.
 *
 * The walker in the monitor loops indexes 0..253 (limit 376B = 254 at
 * 016504B).
 *============================================================================*/
#define DESC_PAGE_SIZE            2048
#define DESC_PAGE_HEADER_SIZE     256
#define DESC_DOMAINS_PER_PAGE     32
#define DESC_MAX_DOMAIN_INDEX     253   /* monitor's own loop limit is 254 exclusive */

/* File byte position of domain entry `index`. */
#define DESC_DOMAIN_ENTRY_POSITION(index) \
    ((uint32_t)(DESC_DOMAIN_ENTRY_SIZE) * (uint32_t)(index) + \
     (uint32_t)(DESC_PAGE_HEADER_SIZE) * ((uint32_t)(index) / (uint32_t)(DESC_DOMAINS_PER_PAGE) + 1u))

/*============================================================================
 * Domain Entry - the CONFIRMED fields
 *
 * Word 0 is not a "link location" in some abstract sense: it is the file
 * byte position of this domain's FIRST segment entry, read at 016412B and
 * passed straight to the record reader as a seek position. Segment entries
 * are a singly linked list, not an indexed array.
 *============================================================================*/
#define DESC_DOMAIN_SEGLINK_OFFSET  0   /* uint32, CONFIRMED - file byte position of first segment entry, 0 = none */
#define DESC_DOMAIN_DNAME_OFFSET    4   /* up to 16 bytes ASCII, CONFIRMED */
#define DESC_DOMAIN_DNAME_SIZE      16
#define DESC_DOMAIN_DNAME_TERMINATOR 0x27  /* apostrophe, undocumented in the manual; absent when the name fills all 16 bytes */

/*============================================================================
 * Segment Entry - the CONFIRMED fields
 *
 * Offsets 88 onward are from MON-DEBUG:PROG J04. Column "load" is the
 * address of the instruction that loads the field, off the segment-entry
 * buffer at 037705B.
 *
 *   byte  word   width   field        label printed   load
 *   ----  -----  ------  -----------  --------------  -------
 *      0    0    32-bit  SEGLINK      (none)          016436B
 *     88   54B   32-bit  PLB          "$PLB:"         014575B
 *     92   56B   32-bit  PSIZE        "  Psize:"      014610B
 *     96   60B   32-bit  DLB          "$DLB:"         014636B
 *    100   62B   32-bit  DSIZE        "  Dsize:"      014651B
 *    104   64B   32-bit  DEBUGINFO    "$Debuginfo:"   014677B
 *    108   66B   32-bit  DLINKDATE    "  Dlinkdate:"  014712B
 *    112   70B   16-bit  ABSFIXAD     "  Absfixad: "  014750B
 *    114   71B   16-bit  LOWLOGFIX    "$Lowlogfix:"   014763B
 *    126   77B   16-bit  PLOLOGFIX    "Plologfix:"    014623B
 *    128  100B   16-bit  PUPLOGFIX    "Puplogfix:"    014664B
 *
 * The odd print order is because the monitor prints three fields per line;
 * "$" in a label string is its new-line marker.
 *
 * Byte 60 (word 36B) is a flags word - individual bits are tested at
 * 015743B-016052B - and byte 62 (word 37B) is a character count used for
 * two byte-string prints at bytes 74 and 80. Neither is exposed here: the
 * flag bit meanings were not decoded, and bytes 74-84 are the unadjudicated
 * region described in the header comment.
 *============================================================================*/
#define DESC_SEGMENT_SEGLINK_OFFSET 0   /* uint32, CONFIRMED - file byte position of the NEXT segment entry, 0 = end of chain */
#define DESC_SEGMENT_SNAME_OFFSET   4   /* up to 54 bytes ASCII, CONFIRMED */
#define DESC_SEGMENT_SNAME_SIZE     54
#define DESC_SEGMENT_SNAME_TERMINATOR 0x27  /* apostrophe, undocumented in the manual, discovered empirically */

#define DESC_SEGMENT_PLB_OFFSET       88   /* uint32 - program segment lower bound */
#define DESC_SEGMENT_PSIZE_OFFSET     92   /* uint32 - LAST BYTE INDEX of the .pseg, not its size */
#define DESC_SEGMENT_DLB_OFFSET       96   /* uint32 - data segment lower bound */
#define DESC_SEGMENT_DSIZE_OFFSET    100   /* uint32 - LAST BYTE INDEX of the .dseg, not its size */
#define DESC_SEGMENT_DEBUGINFO_OFFSET 104  /* uint32 - varies across real entries (0, 4, 157323, 201075) */

/* CAUTION on the five below: the OFFSETS are proven (the monitor loads them
 * at the addresses in the table above), but the MEANINGS are only the
 * monitor's own printed labels. All five read zero in every one of the six
 * real segment entries available, including shipped, linked products where a
 * link date ought to be set. So "DLINKDATE" is what the monitor calls word
 * 66B, not a decoded meaning. Do not present these as understood values. */
#define DESC_SEGMENT_DLINKDATE_OFFSET 108  /* uint32 - labelled "Dlinkdate:"; zero in all six real entries */
#define DESC_SEGMENT_ABSFIXAD_OFFSET  112  /* uint16 - labelled "Absfixad:"; zero in all six real entries */
#define DESC_SEGMENT_LOWLOGFIX_OFFSET 114  /* uint16 - labelled "Lowlogfix:"; zero in all six real entries */
#define DESC_SEGMENT_PLOLOGFIX_OFFSET 126  /* uint16 - labelled "Plologfix:"; zero in all six real entries */
#define DESC_SEGMENT_PUPLOGFIX_OFFSET 128  /* uint16 - labelled "Puplogfix:"; zero in all six real entries */

/* The size rule. Both are exact for every entry checked so far; a caller
 * that has the real .pseg/.dseg file size can use these to confirm it is
 * reading a genuine segment entry rather than unrelated bytes. */
#define DESC_PSEG_FILE_SIZE(plb, psize)  ((uint64_t)(plb) + (uint64_t)(psize) + 1u)
#define DESC_DSEG_FILE_SIZE(dlb, dsize)  ((uint64_t)(dlb) + (uint64_t)(dsize) + 1u)

#ifdef __cplusplus
}
#endif

#endif /* ND500_DESC_H */
