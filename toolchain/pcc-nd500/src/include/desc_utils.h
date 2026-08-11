/*
 * desc_utils.h - ND-500 DESCRIPTION-FILE:DESC utility library
 *
 * Shared functions for reading the old ND-500(0) domain format's
 * per-SINTRAN-user index file (Process/Domain/Segment/Symbol entries).
 *
 * Reference: <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\DESCRIPTION-FILE-FORMAT.md
 *            <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\desc-format.json
 *
 * VERIFICATION STATUS - READ BEFORE TRUSTING ANY OUTPUT FROM THIS LIBRARY:
 *
 *   Only three facts about this format are confirmed against a real file:
 *     1. Domain Entry size = 56 bytes.
 *     2. Domain Entry's seglink (offset 0, u32) and dname (offset 4, 16
 *        bytes ASCII) fields.
 *     3. Segment Entry size = 192 bytes, and its seglink (offset 0, u32)
 *        and sname (offset 4, 54 bytes, "(directory:user)filename" + a
 *        0x27 terminator byte + zero padding) fields.
 *
 *   This pass additionally found that Domain Entry's dname field uses the
 *   SAME undocumented 0x27 terminator convention as sname (not previously
 *   noted in desc-format.json/.md, whose one checked example happened to
 *   be exactly 16 characters long, leaving no room to notice) - see
 *   nd500/desc.h for the byte evidence. This library's domain reader
 *   handles it; the NDInsight spec files should be updated to match.
 *
 *   Everything else in the format - Process Entry's internal layout beyond
 *   "1 byte", Domain Entry fields past dname (childDomains/mother/.../
 *   dbitmap), Segment Entry fields past sname (segtype/PLB/PSIZE/DLB/
 *   DSIZE/the cross-domain-ref array), and the entire Symbol Entry layout
 *   - is transcribed from the manual's prose only and has NOT been checked
 *   against a real file. An exhaustive byte-scan of the one real Segment
 *   Entry available (LINKAGE-LOAD-H02) against its known real .pseg/.dseg
 *   file sizes found NO match for PLB/PSIZE/DLB/DSIZE at any offset - see
 *   DESCRIPTION-FILE-FORMAT.md section 5.
 *
 *   Consequently this library ONLY exposes the confirmed fields in its
 *   structs (desc_domain_entry_t, desc_segment_entry_t). There is
 *   deliberately no "best-effort PLB/PSIZE" field with a guessed offset -
 *   presenting an unverified byte-offset as a number invites a caller to
 *   trust it. If/when the offsets are pinned down (see TODO.md "Verify
 *   DESC field offsets"), extend the structs then, not before.
 *
 * BLOCK LAYOUT: the file is 4 blocks in order - process entries, domain
 * entries, segment entries, symbol entries. The manual does not state the
 * fixed size of the process/domain entry areas (only that they ARE fixed
 * size, "to keep new-domain-number search fast") - so this library does
 * NOT hardcode where the domain or segment entry blocks start. Callers
 * must supply the starting file offset for each block themselves (e.g.
 * found once for a given SINTRAN/NLL version, or discovered by scanning
 * for a known domain/segment name - see desc_test.c for exactly that).
 */

#ifndef _DESC_UTILS_H_
#define _DESC_UTILS_H_

#include <stddef.h>
#include <stdint.h>
#include "nd500/desc.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Process Entry (1 byte) - CONFIRMED size only; internal layout untouched
 * since the manual describes just the one field, which trivially IS the
 * whole entry.
 *============================================================================*/
typedef struct {
    uint8_t first_domain_number;   /* domain number of this process's first domain */
} desc_process_entry_t;

/*============================================================================
 * Domain Entry (56 bytes) - only the CONFIRMED fields are exposed.
 *============================================================================*/
typedef struct {
    uint32_t seglink;              /* CONFIRMED: link location of the domain's first segment */
    char     dname[DESC_DOMAIN_DNAME_SIZE + 1]; /* CONFIRMED: domain name, NUL-terminated copy,
                                                  * truncated at the 0x27 terminator byte if present
                                                  * (see nd500/desc.h "NEW FINDING" comment) */
    int      dname_terminated;     /* 1 if a 0x27 terminator byte was found within the field; 0 if
                                     * the name ran the full 16 bytes with no terminator (expected
                                     * when the name is exactly 16 characters, e.g. LINKAGE-LOAD-H02) */
} desc_domain_entry_t;

/*============================================================================
 * Segment Entry (192 bytes) - only the CONFIRMED fields are exposed.
 *============================================================================*/
typedef struct {
    uint32_t seglink;              /* CONFIRMED: link to next segment in the domain (0 = last/only) */
    char     sname[DESC_SEGMENT_SNAME_SIZE + 1]; /* CONFIRMED: "(directory:user)filename", NUL-terminated,
                                                   * truncated at the 0x27 terminator byte if present */
    int      sname_terminated;     /* 1 if a 0x27 terminator byte was found within the field (the
                                     * documented/expected case); 0 if the name ran the full 54 bytes
                                     * with no terminator seen (unexpected - flagged rather than silently
                                     * accepted, since that would mean a name longer than any sample seen) */
} desc_segment_entry_t;

/*============================================================================
 * Single-entry readers - read one entry at a given absolute file offset.
 * Each returns 0 on success, -1 on I/O error or short read.
 *============================================================================*/

int desc_read_process_entry(int fd, uint32_t file_offset, desc_process_entry_t *out);
int desc_read_domain_entry(int fd, uint32_t file_offset, desc_domain_entry_t *out);
int desc_read_segment_entry(int fd, uint32_t file_offset, desc_segment_entry_t *out);

/*============================================================================
 * Block walkers - read `count` consecutive entries starting at
 * `block_start_offset` (caller-supplied, see the file header comment above
 * for why this library does not hardcode it). Stops early and returns the
 * number of entries actually read if a read fails partway through (e.g.
 * count runs past end of file).
 *============================================================================*/

/* Walk `count` Process Entries. `out` must have room for `count` entries.
 * Returns the number of entries successfully read (0..count). */
int desc_walk_process_entries(int fd, uint32_t block_start_offset, int count,
                               desc_process_entry_t *out);

/* Walk `count` Domain Entries. `out` must have room for `count` entries.
 * Returns the number of entries successfully read (0..count). */
int desc_walk_domain_entries(int fd, uint32_t block_start_offset, int count,
                              desc_domain_entry_t *out);

/* Walk `count` Segment Entries. `out` must have room for `count` entries.
 * Returns the number of entries successfully read (0..count). */
int desc_walk_segment_entries(int fd, uint32_t block_start_offset, int count,
                               desc_segment_entry_t *out);

#ifdef __cplusplus
}
#endif

#endif /* _DESC_UTILS_H_ */
