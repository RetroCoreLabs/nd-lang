/*
 * desc_utils.c - ND-500 DESCRIPTION-FILE:DESC utility library implementation
 *
 * See desc_utils.h for the verification-status disclaimer - this file only
 * ever decodes the fields that were confirmed byte-exact against a real
 * file (Domain Entry seglink/dname, Segment Entry seglink/sname).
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

    return 0;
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
