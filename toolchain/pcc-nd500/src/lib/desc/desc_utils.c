/*
 * desc_utils.c - ND-500 DESCRIPTION-FILE:DESC utility library implementation
 *
 * See desc_utils.h for the verification-status disclaimer - this file only
 * ever decodes fields that were confirmed byte-exact against a real file,
 * or (for the segment entry's ten fields from offset 88 on) against the
 * ND-500 Loader/Debug Monitor's own field-printing code.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "desc_utils.h"

/* ========================================================================
 * Single-entry readers
 * ======================================================================== */

int desc_read_process_entry(int fd, uint32_t file_offset, desc_process_entry_t *out) {
    uint8_t byte;

    if (lseek(fd, file_offset, SEEK_SET) < 0) {
        return -1;
    }
    if (read(fd, &byte, 1) != 1) {
        return -1;
    }

    out->first_domain_number = byte;
    return 0;
}

int desc_read_domain_entry(int fd, uint32_t file_offset, desc_domain_entry_t *out) {
    uint8_t raw[DESC_DOMAIN_ENTRY_SIZE];
    const uint8_t *dname_raw;
    int i;

    if (lseek(fd, file_offset, SEEK_SET) < 0) {
        return -1;
    }
    if (read(fd, raw, sizeof(raw)) != (ssize_t)sizeof(raw)) {
        return -1;
    }

    out->seglink = desc_read32(raw + DESC_DOMAIN_SEGLINK_OFFSET);

    /* dname is a 16-byte ASCII field. Like sname, a name shorter than the
     * field is terminated by 0x27 (apostrophe) then zero-padded; a name
     * exactly 16 characters long fills the field with no terminator (see
     * the "NEW FINDING" comment in nd500/desc.h). Find the terminator and
     * copy up to it; if none is found, copy the full 16 bytes and flag
     * dname_terminated=0. */
    dname_raw = raw + DESC_DOMAIN_DNAME_OFFSET;
    out->dname_terminated = 0;
    for (i = 0; i < DESC_DOMAIN_DNAME_SIZE; i++) {
        if (dname_raw[i] == DESC_DOMAIN_DNAME_TERMINATOR) {
            out->dname_terminated = 1;
            break;
        }
    }
    memcpy(out->dname, dname_raw, (size_t)i < DESC_DOMAIN_DNAME_SIZE ? (size_t)i : DESC_DOMAIN_DNAME_SIZE);
    out->dname[i] = '\0';

    /* The rest of the entry. Every offset here is code-proven from the
     * monitor's domain-entry printer; the flag/priority word is packed and is
     * NOT decomposed into bytes, whatever the manual's field list suggests. */
    memcpy(out->childdomains, raw + DESC_DOMAIN_CHILDDOMAINS_OFFSET,
           DESC_DOMAIN_CHILDDOMAINS_SIZE);
    out->mother     = raw[DESC_DOMAIN_MOTHER_OFFSET];
    out->childindex = raw[DESC_DOMAIN_CHILDINDEX_OFFSET];
    out->flagprior  = desc_read16(raw + DESC_DOMAIN_FLAGPRIOR_OFFSET);
    out->stadr      = desc_read32(raw + DESC_DOMAIN_STADR_OFFSET);
    out->enableint  = desc_read32(raw + DESC_DOMAIN_ENABLEINT_OFFSET);
    out->tha        = desc_read32(raw + DESC_DOMAIN_THA_OFFSET);
    out->sysenabl   = desc_read32(raw + DESC_DOMAIN_SYSENABL_OFFSET);
    out->pbitmap    = desc_read32(raw + DESC_DOMAIN_PBITMAP_OFFSET);
    out->dbitmap    = desc_read32(raw + DESC_DOMAIN_DBITMAP_OFFSET);
    out->in_use     = (int)DESC_DOMAIN_FLAG_DINUSE(out->flagprior);

    return 0;
}

int desc_read_segment_entry(int fd, uint32_t file_offset, desc_segment_entry_t *out) {
    uint8_t raw[DESC_SEGMENT_ENTRY_SIZE];
    const uint8_t *sname_raw;
    int i;

    if (lseek(fd, file_offset, SEEK_SET) < 0) {
        return -1;
    }
    if (read(fd, raw, sizeof(raw)) != (ssize_t)sizeof(raw)) {
        return -1;
    }

    out->seglink = desc_read32(raw + DESC_SEGMENT_SEGLINK_OFFSET);

    /* sname is "(directory:user)filename" followed by a 0x27 (apostrophe)
     * terminator byte, then zero padding, within a fixed 54-byte field.
     * Find the terminator and copy up to it; if none is found within the
     * field, copy the full 54 bytes and flag sname_terminated=0 so callers
     * know this entry didn't match the documented shape. */
    sname_raw = raw + DESC_SEGMENT_SNAME_OFFSET;
    out->sname_terminated = 0;
    for (i = 0; i < DESC_SEGMENT_SNAME_SIZE; i++) {
        if (sname_raw[i] == DESC_SEGMENT_SNAME_TERMINATOR) {
            out->sname_terminated = 1;
            break;
        }
    }
    memcpy(out->sname, sname_raw, (size_t)i < DESC_SEGMENT_SNAME_SIZE ? (size_t)i : DESC_SEGMENT_SNAME_SIZE);
    out->sname[i] = '\0';

    /* The ten carved fields. Offsets are in nd500/desc.h with the address of
     * the monitor instruction that loads each one. */
    out->plb       = desc_read32(raw + DESC_SEGMENT_PLB_OFFSET);
    out->psize     = desc_read32(raw + DESC_SEGMENT_PSIZE_OFFSET);
    out->dlb       = desc_read32(raw + DESC_SEGMENT_DLB_OFFSET);
    out->dsize     = desc_read32(raw + DESC_SEGMENT_DSIZE_OFFSET);
    out->debuginfo = desc_read32(raw + DESC_SEGMENT_DEBUGINFO_OFFSET);
    out->dlinkdate = desc_read32(raw + DESC_SEGMENT_DLINKDATE_OFFSET);
    out->absfixad  = desc_read16(raw + DESC_SEGMENT_ABSFIXAD_OFFSET);
    out->lowlogfix = desc_read16(raw + DESC_SEGMENT_LOWLOGFIX_OFFSET);
    out->plologfix = desc_read16(raw + DESC_SEGMENT_PLOLOGFIX_OFFSET);
    out->puplogfix = desc_read16(raw + DESC_SEGMENT_PUPLOGFIX_OFFSET);

    /* The common-segment region. comsegno bounds the three arrays; the arrays
     * are read in full regardless, since a stale element past the count is
     * still what the file holds and hiding it would be a lie about the bytes. */
    out->comsegno = desc_read16(raw + DESC_SEGMENT_COMSEGNO_OFFSET);
    for (i = 0; i < DESC_SEGMENT_MAX_COMMON_SEGMENTS; i++) {
        out->comsegaddr[i] = desc_read16(raw + DESC_SEGMENT_COMSEGADDR_OFFSET + 2 * i);
        out->comsegsize[i] = raw[DESC_SEGMENT_COMSEGSIZE_OFFSET + i];
        out->n100segno[i]  = raw[DESC_SEGMENT_N100SEGNO_OFFSET + i];
    }
    out->logfix = desc_read16(raw + DESC_SEGMENT_LOGFIX_OFFSET);

    return 0;
}

/* ========================================================================
 * Index-addressed and chain-following readers
 * ======================================================================== */

int desc_read_domain_by_index(int fd, int index, desc_domain_entry_t *out) {
    if (index < 0 || index > DESC_MAX_DOMAIN_INDEX) {
        return -1;
    }
    return desc_read_domain_entry(fd, DESC_DOMAIN_ENTRY_POSITION(index), out);
}

int desc_walk_segment_chain(int fd, const desc_domain_entry_t *domain,
                            desc_segment_entry_t *out, int max) {
    uint32_t visited[DESC_WALK_CHAIN_MAX];
    uint32_t pos;
    int n = 0;

    pos = domain->seglink;
    while (pos != 0 && n < max) {
        int i;

        /* Cycle guard. A corrupt or misread chain must terminate rather
         * than spin: refuse a position already seen. The bound is small
         * because no real domain has anywhere near this many segments. */
        if (n >= DESC_WALK_CHAIN_MAX) {
            return -1;
        }
        for (i = 0; i < n; i++) {
            if (visited[i] == pos) {
                return -1;
            }
        }
        visited[n] = pos;

        if (desc_read_segment_entry(fd, pos, &out[n]) != 0) {
            return -1;
        }
        pos = out[n].seglink;
        n++;
    }

    return n;
}

int desc_check_sizes(const desc_segment_entry_t *seg,
                     uint64_t pseg_file_size, uint64_t dseg_file_size) {
    if (pseg_file_size != 0 &&
        DESC_PSEG_FILE_SIZE(seg->plb, seg->psize) != pseg_file_size) {
        return 0;
    }
    if (dseg_file_size != 0 &&
        DESC_DSEG_FILE_SIZE(seg->dlb, seg->dsize) != dseg_file_size) {
        return 0;
    }
    return 1;
}

/* ========================================================================
 * Block walkers
 * ======================================================================== */

int desc_walk_process_entries(int fd, uint32_t block_start_offset, int count,
                               desc_process_entry_t *out) {
    int i;

    for (i = 0; i < count; i++) {
        uint32_t off = block_start_offset + (uint32_t)i * DESC_PROCESS_ENTRY_SIZE;
        if (desc_read_process_entry(fd, off, &out[i]) != 0) {
            return i;
        }
    }
    return count;
}

int desc_walk_domain_entries(int fd, uint32_t block_start_offset, int count,
                              desc_domain_entry_t *out) {
    int i;

    for (i = 0; i < count; i++) {
        uint32_t off = block_start_offset + (uint32_t)i * DESC_DOMAIN_ENTRY_SIZE;
        if (desc_read_domain_entry(fd, off, &out[i]) != 0) {
            return i;
        }
    }
    return count;
}

int desc_walk_segment_entries(int fd, uint32_t block_start_offset, int count,
                               desc_segment_entry_t *out) {
    int i;

    for (i = 0; i < count; i++) {
        uint32_t off = block_start_offset + (uint32_t)i * DESC_SEGMENT_ENTRY_SIZE;
        if (desc_read_segment_entry(fd, off, &out[i]) != 0) {
            return i;
        }
    }
    return count;
}
