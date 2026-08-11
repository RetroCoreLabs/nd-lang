/*
 * DESCRIPTION-FILE:DESC - byte-level entry layout (verified fields only)
 *
 * Source: <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\DESCRIPTION-FILE-FORMAT.md
 *         <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\desc-format.json
 *
 * DESCRIPTION-FILE:DESC is a per-SINTRAN-user index for the OLD ND-500(0)
 * domain format (:PSEG/:DSEG/:LINK files, not the newer self-contained
 * :DOM format - see nd500/dom.h for that one). It lets the old Linkage-
 * Loader (NLL) resolve a bare domain name to its files and bookkeeping.
 *
 * IMPORTANT - VERIFICATION STATUS (as of 2026-08-10, see desc-format.json):
 *   - File structure: 4 blocks in order (process, domain, segment, symbol
 *     entries) - CONFIRMED.
 *   - Domain Entry: 56 bytes/entry - CONFIRMED (two real entries exactly
 *     56 bytes apart). Within it, only seglink (offset 0, 4 bytes) and
 *     dname (offset 4, 16 bytes ASCII) are CONFIRMED byte-exact. Every
 *     other field (childDomains, mother, ..., dbitmap) is transcribed from
 *     the manual's prose only, is NOT byte-offset verified, and is
 *     DELIBERATELY OMITTED from the struct below - see dom_desc_entry_t.
 *
 *     NEW FINDING (this pass, not yet reflected in desc-format.json/.md):
 *     dname is ALSO terminated by the same undocumented 0x27 (apostrophe)
 *     byte used by Segment Entry's sname, then zero-padded, whenever the
 *     name is shorter than the 16-byte field. Real bytes for the
 *     SCRATCH-DOMAIN entry: `53 43 52 41 54 43 48 2d 44 4f 4d 41 49 4e 27 00`
 *     = "SCRATCH-DOMAIN" + 0x27 + one zero pad byte. The spec's only
 *     previously-checked example (LINKAGE-LOAD-H02) happens to be exactly
 *     16 characters, leaving no room for a terminator, which is why this
 *     was missed before. THIS SHOULD BE FIXED IN desc-format.json/
 *     DESCRIPTION-FILE-FORMAT.md on the NDInsight side.
 *   - Segment Entry: 192 bytes/entry - CONFIRMED (two real entries exactly
 *     192 bytes apart). Within it, only seglink (offset 0, 4 bytes) and
 *     sname (offset 4, 54 bytes, "(directory:user)filename" + a literal
 *     0x27 apostrophe terminator + zero padding) are CONFIRMED byte-exact.
 *     Everything from offset 58 onward (segtype, comsegno, ..., PLB/PSIZE/
 *     DLB/DSIZE, the cross-domain-ref array) is UNVERIFIED - an exhaustive
 *     byte scan against the real .pseg/.dseg file sizes found no match, so
 *     those offsets are not even a confident guess. DELIBERATELY OMITTED.
 *   - Process Entry (1 byte) and Symbol Entry (variable size): field
 *     *names* and *order* come from the manual, but no offsets have been
 *     checked against a real file at all - DELIBERATELY OMITTED beyond the
 *     two fields the manual states unambiguously (Process Entry is a
 *     single byte; Symbol Entry's ELINK/SL are the first two fields with
 *     no ambiguity possible since they're first).
 *
 * Do NOT add unverified offsets to the structs below without also updating
 * desc-format.json's "verified" markers - the whole point of this split is
 * that callers (nd500-dump's future DESC mode) can trust every field this
 * header exposes.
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

/*============================================================================
 * Entry sizes - CONFIRMED against a real file (description-file.desc,
 * 22528 bytes, two domain entries 56 bytes apart, two segment entries
 * 192 bytes apart).
 *============================================================================*/
#define DESC_PROCESS_ENTRY_SIZE  1     /* size stated by the manual, not independently verified */
#define DESC_DOMAIN_ENTRY_SIZE   56    /* CONFIRMED */
#define DESC_SEGMENT_ENTRY_SIZE  192   /* CONFIRMED */

/*============================================================================
 * Domain Entry - only the two CONFIRMED fields
 *============================================================================*/
#define DESC_DOMAIN_SEGLINK_OFFSET  0   /* uint32, CONFIRMED */
#define DESC_DOMAIN_DNAME_OFFSET    4   /* up to 16 bytes ASCII, CONFIRMED */
#define DESC_DOMAIN_DNAME_SIZE      16
#define DESC_DOMAIN_DNAME_TERMINATOR 0x27  /* same undocumented apostrophe terminator as SNAME - see finding above */

/*============================================================================
 * Segment Entry - only the two CONFIRMED fields
 *============================================================================*/
#define DESC_SEGMENT_SEGLINK_OFFSET 0   /* uint32, CONFIRMED (=0 in both real entries seen) */
#define DESC_SEGMENT_SNAME_OFFSET   4   /* up to 54 bytes ASCII, CONFIRMED */
#define DESC_SEGMENT_SNAME_SIZE     54
#define DESC_SEGMENT_SNAME_TERMINATOR 0x27  /* literal apostrophe byte, undocumented in the manual, discovered empirically */

#ifdef __cplusplus
}
#endif

#endif /* ND500_DESC_H */
