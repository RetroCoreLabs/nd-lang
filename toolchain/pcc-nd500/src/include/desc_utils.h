/*
 * desc_utils.h - ND-500 DESCRIPTION-FILE:DESC utility library
 *
 * Shared functions for reading the old ND-500(0) domain format's
 * per-SINTRAN-user index file (Process/Domain/Segment/Symbol entries).
 *
 * Reference: NDInsight repository, SINTRAN/File-Formats/DESCRIPTION-FILE-FORMAT.md
 *            and SINTRAN/File-Formats/desc-format.json
 *
 * VERIFICATION STATUS - READ BEFORE TRUSTING ANY OUTPUT FROM THIS LIBRARY:
 *
 *   Confirmed against real files, and for the segment entry also against
 *   the ND-500 Loader/Debug Monitor's own field-printing code (see the
 *   per-field instruction addresses in nd500/desc.h):
 *     1. Domain Entry size = 56 bytes; its seglink (offset 0, u32) and
 *        dname (offset 4, 16 bytes ASCII) fields.
 *     2. Segment Entry size = 192 bytes; its seglink (offset 0, u32) and
 *        sname (offset 4, 54 bytes) fields, and the ten fields from offset
 *        88 to 129 (PLB, PSIZE, DLB, DSIZE, DEBUGINFO, DLINKDATE,
 *        ABSFIXAD, LOWLOGFIX, PLOLOGFIX, PUPLOGFIX).
 *     3. The file geometry - 2048-byte pages of a 256-byte header plus 32
 *        domain entries - and therefore the position of any domain entry
 *        from its index.
 *     4. That segment entries form a singly linked list rather than an
 *        array: word 0 of a domain entry is the file byte position of its
 *        first segment entry, word 0 of each segment entry points at the
 *        next, and 0 ends the chain.
 *
 *   The size fields hold the LAST BYTE INDEX, not a count:
 *   PLB + PSIZE + 1 = .pseg file size, DLB + DSIZE + 1 = .dseg file size.
 *   desc_check_sizes() below applies that rule.
 *
 *   Domain Entry's dname uses the same undocumented 0x27 terminator
 *   convention as sname, which is absent when the name fills all 16 bytes.
 *
 *   As of 2026-08-17 the Domain Entry is fully decoded too, from the same
 *   monitor's domain-entry printer, and the segment entry's common-segment
 *   arrays are adjudicated in favour of the manual - COMSEGNO at byte 62 is
 *   a count of common segments, not the character count an earlier reading
 *   took it for. Both are exposed below. Two of the manual's domain-entry
 *   field placements are wrong: PBITMAP/DBITMAP are at 48/52, and procPrior
 *   and flag are one packed word. See nd500/desc.h.
 *
 *   Still NOT checked against a real file, and therefore still absent from
 *   the structs below: Process Entry internals beyond "1 byte", Segment
 *   Entry bytes 58-61 and 86-129 other than the fields listed above, the
 *   segment flags word at byte 60, the 12-byte ADDSGELEM elements at 132,
 *   and the entire Symbol Entry layout. There is deliberately no
 *   "best-effort" field with a guessed offset - presenting an unverified
 *   offset as a number invites a caller to trust it.
 *
 * BLOCK LAYOUT: the file is 4 blocks in order - process entries, domain
 * entries, segment entries, symbol entries. Domain entries can now be
 * addressed by index through desc_read_domain_by_index(), and segment
 * entries reached by following the chain, so neither needs a caller-supplied
 * block offset any more. The older desc_walk_*_entries() functions, which do
 * take one, are kept for callers that want a raw fixed-stride sweep.
 */

#ifndef _DESC_UTILS_H_
#define _DESC_UTILS_H_

#include <stddef.h>
#include <stdint.h>
#include "nd500/desc.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Upper bound on how many segment entries desc_walk_segment_chain() will
 * follow, and the size of its cycle-guard table. Real chains seen so far are
 * one entry long; this is a safety limit on malformed input, not a format
 * constant. */
#define DESC_WALK_CHAIN_MAX 256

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

    /* The rest of the 56-byte entry, code-proven from the monitor's own
     * domain-entry printer - per-field instruction addresses in nd500/desc.h.
     * childdomains holds childindex valid entries. */
    uint8_t  childdomains[DESC_DOMAIN_CHILDDOMAINS_SIZE]; /* offset 20 */
    uint8_t  mother;               /* offset 26 - 0xFF on every root domain seen */
    uint8_t  childindex;           /* offset 27 - also the child-list count */
    uint16_t flagprior;            /* offset 28 - packed: use the DESC_DOMAIN_FLAG_*
                                    * and DESC_DOMAIN_PRIOR macros, NOT two bytes */
    uint32_t stadr;                /* offset 30 - start address */
    uint32_t enableint;            /* offset 34 */
    uint32_t tha;                  /* offset 38 */
    uint32_t sysenabl;             /* offset 42 */
    uint32_t pbitmap;              /* offset 48 - bit N = program segment N in use */
    uint32_t dbitmap;              /* offset 52 - bit N = data segment N in use */
    int      in_use;               /* convenience: the dinuse flag bit of flagprior, which is
                                    * set on every used entry and no unused one across all 13
                                    * sample files - the way to tell an occupied slot apart
                                    * from an empty one */
} desc_domain_entry_t;

/*============================================================================
 * Segment Entry (192 bytes) - only the CONFIRMED fields are exposed.
 *============================================================================*/
typedef struct {
    uint32_t seglink;              /* CONFIRMED: file byte position of the next segment entry (0 = end of chain) */
    char     sname[DESC_SEGMENT_SNAME_SIZE + 1]; /* CONFIRMED: "(directory:user)filename", NUL-terminated,
                                                   * truncated at the 0x27 terminator byte if present */
    int      sname_terminated;     /* 1 if a 0x27 terminator byte was found within the field (the
                                     * documented/expected case); 0 if the name ran the full 54 bytes
                                     * with no terminator seen (unexpected - flagged rather than silently
                                     * accepted, since that would mean a name longer than any sample seen) */

    /* The ten fields carved out of MON-DEBUG:PROG J04. Remember that psize
     * and dsize are LAST BYTE INDEXES - use desc_check_sizes() rather than
     * treating them as lengths. */
    uint32_t plb;                  /* offset 88  - program segment lower bound */
    uint32_t psize;                /* offset 92  - last byte index of the .pseg */
    uint32_t dlb;                  /* offset 96  - data segment lower bound */
    uint32_t dsize;                /* offset 100 - last byte index of the .dseg */
    uint32_t debuginfo;            /* offset 104 - non-zero only for a really linked program */
    uint32_t dlinkdate;            /* offset 108 - link date, likewise */
    uint16_t absfixad;             /* offset 112 */
    uint16_t lowlogfix;            /* offset 114 */
    uint16_t plologfix;            /* offset 126 */
    uint16_t puplogfix;            /* offset 128 */

    /* The common-segment region, adjudicated 2026-08-17 in favour of the
     * manual. comsegno bounds all of these; it is 0 in every sample file
     * available, so these arrays are almost always empty in practice. */
    uint16_t comsegno;                                     /* offset 62 - count, max 5 */
    uint16_t comsegaddr[DESC_SEGMENT_MAX_COMMON_SEGMENTS]; /* offset 64 */
    uint8_t  comsegsize[DESC_SEGMENT_MAX_COMMON_SEGMENTS]; /* offset 74 */
    uint8_t  n100segno[DESC_SEGMENT_MAX_COMMON_SEGMENTS];  /* offset 80 */
    uint16_t logfix;               /* offset 130 - packed, use DESC_SEGMENT_INDPLOG/INDDLOG */
} desc_segment_entry_t;

/*============================================================================
 * Single-entry readers - read one entry at a given absolute file offset.
 * Each returns 0 on success, -1 on I/O error or short read.
 *============================================================================*/

int desc_read_process_entry(int fd, uint32_t file_offset, desc_process_entry_t *out);
int desc_read_domain_entry(int fd, uint32_t file_offset, desc_domain_entry_t *out);
int desc_read_segment_entry(int fd, uint32_t file_offset, desc_segment_entry_t *out);

/*============================================================================
 * Index-addressed and chain-following readers
 *============================================================================*/

/* Read domain entry `index` (0..DESC_MAX_DOMAIN_INDEX), computing its file
 * position the way the monitor's own READ-DOMAIN-ENTRY does. Returns 0 on
 * success, -1 on I/O error, short read or an index past the monitor's own
 * loop limit. An unused slot reads successfully with an empty dname - the
 * caller decides what counts as "present". */
int desc_read_domain_by_index(int fd, int index, desc_domain_entry_t *out);

/* Follow one domain's segment chain: start at domain->seglink, read each
 * segment entry, follow its seglink, stop at 0. Writes up to `max` entries
 * into `out` and returns how many were read, or -1 on I/O error or a
 * malformed chain (a link that repeats a position already visited, or one
 * that is not 4-byte aligned to a plausible entry). A domain with
 * seglink == 0 returns 0, which is not an error. */
int desc_walk_segment_chain(int fd, const desc_domain_entry_t *domain,
                            desc_segment_entry_t *out, int max);

/*============================================================================
 * The size rule: PLB + PSIZE + 1 = .pseg file size, DLB + DSIZE + 1 = .dseg
 * file size. Pass the real file sizes if you have them; pass 0 for either to
 * skip that half. Returns 1 if every size supplied matches, 0 if any does
 * not. This is the cheapest available check that an entry was read from the
 * right place.
 *============================================================================*/
int desc_check_sizes(const desc_segment_entry_t *seg,
                     uint64_t pseg_file_size, uint64_t dseg_file_size);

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
