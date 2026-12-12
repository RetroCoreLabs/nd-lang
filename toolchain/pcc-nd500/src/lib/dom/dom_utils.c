/*
 * DOM/SEG File Utilities Implementation
 *
 * Library for reading and parsing ND-500 Domain and Segment files.
 * Reference: ND-860289-2-EN ND Linker User Guide and Reference Manual
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

#include "dom_utils.h"
#include "nd500/dom.h"

/*============================================================================
 * File type detection
 *============================================================================*/

dom_file_type_t dom_detect_file_type(int fd)
{
    uint8_t header[32];
    off_t orig_pos, fsize;
    ssize_t n;

    /* Save current position */
    orig_pos = lseek(fd, 0, SEEK_CUR);
    if (orig_pos < 0) {
        return DOM_FTYPE_UNKNOWN;
    }

    /* File size, used for descriptor sanity-checking below */
    fsize = lseek(fd, 0, SEEK_END);

    /* Seek to beginning and read the header prefix (incl. the SEG program
     * descriptor at 0x14/0x18) */
    if (lseek(fd, 0, SEEK_SET) < 0) {
        return DOM_FTYPE_UNKNOWN;
    }

    n = read(fd, header, sizeof(header));

    /* Restore original position */
    lseek(fd, orig_pos, SEEK_SET);

    if (n < 16) {
        return DOM_FTYPE_UNKNOWN;
    }

    /* Check flags byte at offset 0x06 */
    uint8_t flags = header[6];

    /* Must have IS_ND500 bit set to be a valid DOM/SEG file */
    if (!(flags & DOM_FLAG_IS_ND500)) {
        return DOM_FTYPE_UNKNOWN;
    }

    /* Check if DOM or SEG based on IS_DOMAIN_FILE bit */
    if (flags & DOM_FLAG_IS_DOMAIN_FILE) {
        return DOM_FTYPE_DOM;
    }

    /* SEG: the IS_ND500 flag byte alone is a weak signature and false-positives
     * on non-linker ND-500 images - e.g. a SINTRAN in-memory segment carved
     * from SEGFIL0, whose byte 6 (0xAA) has bit 7 set but which carries no
     * linker header. Reject when the program descriptor (LB @0x14, SZ @0x18,
     * big-endian) cannot fit inside the file; a genuine linker SEG file always
     * has LB + SZ <= file size. Rejected files fall through to RAW disassembly. */
    if (n >= 0x1c && fsize > 0) {
        uint32_t prog_lb = dom_read32(header + 0x14);
        uint32_t prog_sz = dom_read32(header + 0x18);
        if ((uint64_t)prog_lb > (uint64_t)fsize ||
            (uint64_t)prog_sz > (uint64_t)fsize ||
            (uint64_t)prog_lb + (uint64_t)prog_sz > (uint64_t)fsize) {
            return DOM_FTYPE_UNKNOWN;
        }
    }

    return DOM_FTYPE_SEG;
}

/*============================================================================
 * Header reading
 *============================================================================*/

int dom_read_header(int fd, dom_header_t *hdr)
{
    if (lseek(fd, 0, SEEK_SET) < 0) {
        return -1;
    }

    if (read(fd, hdr->raw, DOM_HEADER_SIZE) != DOM_HEADER_SIZE) {
        return -1;
    }

    return 0;
}

int dom_header_is_dom(const dom_header_t *hdr)
{
    return dom_is_dom_file(hdr);
}

/*============================================================================
 * Entry point and metadata
 *============================================================================*/

uint32_t dom_get_entry_point(const dom_header_t *hdr)
{
    /* Start address is at offset 0xD8 (big-endian) */
    return dom_read32(hdr->raw + DOM_STADDR_OFFSET);
}

void dom_get_linker_version(const dom_header_t *hdr, uint8_t *version, uint8_t *revision)
{
    if (version) *version = hdr->raw[4];
    if (revision) *revision = hdr->raw[5];
}

uint8_t dom_get_flags(const dom_header_t *hdr)
{
    return hdr->raw[6];
}

/*============================================================================
 * Segment information - DOM files
 *============================================================================*/

int dom_get_segment_count(const dom_header_t *hdr)
{
    int count = 0;

    /* Only valid for DOM files */
    if (!dom_is_dom_file(hdr)) {
        return 1;  /* SEG files have exactly 1 segment */
    }

    /* Count segments with SEGMENT_USED bit set */
    for (int i = 0; i < DOM_MAX_SEGMENTS; i++) {
        const uint8_t *seg_raw = dom_get_segment_raw(hdr, i);
        /* Program ATT is at offset 8 within segment descriptor */
        const uint8_t *prog_att = seg_raw + 8;
        if (dom_seg_is_used(prog_att)) {
            count++;
        }
    }

    return count;
}

int dom_get_segment_info(const dom_header_t *hdr, int seg_num, dom_segment_info_t *info)
{
    if (seg_num < 0 || seg_num >= DOM_MAX_SEGMENTS) {
        return -1;
    }

    if (!info) {
        return -1;
    }

    memset(info, 0, sizeof(*info));

    /* Get raw pointer to segment descriptor */
    const uint8_t *seg_raw = dom_get_segment_raw(hdr, seg_num);

    /* Program part starts at offset 0, Data part at offset 28 */
    const uint8_t *prog_raw = seg_raw;
    const uint8_t *data_raw = seg_raw + 28;

    /* Parse program part */
    info->prog_file_offset = dom_read32(prog_raw + 0);   /* LB */
    info->prog_size = dom_read32(prog_raw + 4);          /* SZ */
    info->prog_att = dom_read32(prog_raw + 8);           /* ATT */
    info->prog_vaddr = dom_read32(prog_raw + 12);        /* FLA */

    /* Parse data part */
    info->data_file_offset = dom_read32(data_raw + 0);   /* LB */
    info->data_size = dom_read32(data_raw + 4);          /* SZ */
    info->data_att = dom_read32(data_raw + 8);           /* ATT */
    info->data_vaddr = dom_read32(data_raw + 12);        /* FLA */

    /* Set status flags */
    info->is_used = (info->prog_att & DOM_SEG_ATT_SEGMENT_USED) != 0;

    int prog_linked = (info->prog_att & DOM_SEG_ATT_LINKED_SEGMENT) != 0;
    int data_linked = (info->data_att & DOM_SEG_ATT_LINKED_SEGMENT) != 0;
    info->is_linked = prog_linked || data_linked;

    /* Has program data if size > 0 and not linked */
    info->has_program = (info->prog_size > 0) && !prog_linked;

    /* Has data section if size > 0 and not linked */
    info->has_data = (info->data_size > 0) && !data_linked;

    return 0;
}

const char* dom_get_segment_name(const dom_header_t *hdr, int seg_num)
{
    if (seg_num < 0 || seg_num >= DOM_MAX_SEGMENTS) {
        return NULL;
    }

    const uint8_t *seg_raw = dom_get_segment_raw(hdr, seg_num);

    /* For linked segments, the name is in minp/maxp fields */
    /* minp is at offset 24 (uint16), maxp at offset 26 */
    const uint8_t *minp_ptr = seg_raw + 24;
    const uint8_t *maxp_ptr = seg_raw + 26;

    return dom_resolve_name(hdr->raw, minp_ptr, maxp_ptr,
                           !dom_is_dom_file(hdr));
}

/*============================================================================
 * Segment information - SEG files
 *============================================================================*/

int dom_seg_get_segment_info(const dom_header_t *hdr, dom_segment_info_t *info)
{
    if (!info) {
        return -1;
    }

    memset(info, 0, sizeof(*info));

    /* SEG file has segment info at fixed offsets in seg-specific part */
    /* Program at 0x14, Data at 0x30 */
    const uint8_t *prog_raw = hdr->raw + 0x14;
    const uint8_t *data_raw = hdr->raw + 0x30;

    /* Parse program part */
    info->prog_file_offset = dom_read32(prog_raw + 0);   /* LB */
    info->prog_size = dom_read32(prog_raw + 4);          /* SZ */
    info->prog_att = dom_read32(prog_raw + 8);           /* ATT */
    info->prog_vaddr = dom_read32(prog_raw + 12);        /* FLA */

    /* Parse data part */
    info->data_file_offset = dom_read32(data_raw + 0);   /* LB */
    info->data_size = dom_read32(data_raw + 4);          /* SZ */
    info->data_att = dom_read32(data_raw + 8);           /* ATT */
    info->data_vaddr = dom_read32(data_raw + 12);        /* FLA */

    /* Set status flags - SEG file is always "used" */
    info->is_used = 1;

    int prog_linked = (info->prog_att & DOM_SEG_ATT_LINKED_SEGMENT) != 0;
    int data_linked = (info->data_att & DOM_SEG_ATT_LINKED_SEGMENT) != 0;
    info->is_linked = prog_linked || data_linked;

    /* Has program data if size > 0 and not linked */
    info->has_program = (info->prog_size > 0) && !prog_linked;

    /* Has data section if size > 0 and not linked */
    info->has_data = (info->data_size > 0) && !data_linked;

    return 0;
}

void dom_seg_get_logical_segments(const dom_header_t *hdr,
                                  uint8_t *prog_logseg,
                                  uint8_t *data_logseg)
{
    /* Logical segment numbers at 0x70 and 0x71 */
    if (prog_logseg) *prog_logseg = hdr->raw[0x70];
    if (data_logseg) *data_logseg = hdr->raw[0x71];
}

/*============================================================================
 * Segment data reading
 *============================================================================*/

uint8_t* dom_read_segment_program(int fd, const dom_header_t *hdr, int seg_num, uint32_t *out_size)
{
    dom_segment_info_t info;

    if (dom_get_segment_info(hdr, seg_num, &info) < 0) {
        return NULL;
    }

    if (!info.has_program || info.prog_size == 0) {
        if (out_size) *out_size = 0;
        return NULL;
    }

    uint8_t *data = malloc(info.prog_size);
    if (!data) {
        return NULL;
    }

    if (lseek(fd, info.prog_file_offset, SEEK_SET) < 0) {
        free(data);
        return NULL;
    }

    ssize_t n = read(fd, data, info.prog_size);
    if (n < 0 || (uint32_t)n != info.prog_size) {
        free(data);
        return NULL;
    }

    if (out_size) *out_size = info.prog_size;
    return data;
}

uint8_t* dom_read_segment_data(int fd, const dom_header_t *hdr, int seg_num, uint32_t *out_size)
{
    dom_segment_info_t info;

    if (dom_get_segment_info(hdr, seg_num, &info) < 0) {
        return NULL;
    }

    if (!info.has_data || info.data_size == 0) {
        if (out_size) *out_size = 0;
        return NULL;
    }

    uint8_t *data = malloc(info.data_size);
    if (!data) {
        return NULL;
    }

    if (lseek(fd, info.data_file_offset, SEEK_SET) < 0) {
        free(data);
        return NULL;
    }

    ssize_t n = read(fd, data, info.data_size);
    if (n < 0 || (uint32_t)n != info.data_size) {
        free(data);
        return NULL;
    }

    if (out_size) *out_size = info.data_size;
    return data;
}

uint8_t* dom_seg_read_program(int fd, const dom_header_t *hdr, uint32_t *out_size)
{
    dom_segment_info_t info;

    if (dom_seg_get_segment_info(hdr, &info) < 0) {
        return NULL;
    }

    if (!info.has_program || info.prog_size == 0) {
        if (out_size) *out_size = 0;
        return NULL;
    }

    uint8_t *data = malloc(info.prog_size);
    if (!data) {
        return NULL;
    }

    if (lseek(fd, info.prog_file_offset, SEEK_SET) < 0) {
        free(data);
        return NULL;
    }

    ssize_t n = read(fd, data, info.prog_size);
    if (n < 0 || (uint32_t)n != info.prog_size) {
        free(data);
        return NULL;
    }

    if (out_size) *out_size = info.prog_size;
    return data;
}

uint8_t* dom_seg_read_data(int fd, const dom_header_t *hdr, uint32_t *out_size)
{
    dom_segment_info_t info;

    if (dom_seg_get_segment_info(hdr, &info) < 0) {
        return NULL;
    }

    if (!info.has_data || info.data_size == 0) {
        if (out_size) *out_size = 0;
        return NULL;
    }

    uint8_t *data = malloc(info.data_size);
    if (!data) {
        return NULL;
    }

    if (lseek(fd, info.data_file_offset, SEEK_SET) < 0) {
        free(data);
        return NULL;
    }

    ssize_t n = read(fd, data, info.data_size);
    if (n < 0 || (uint32_t)n != info.data_size) {
        free(data);
        return NULL;
    }

    if (out_size) *out_size = info.data_size;
    return data;
}

/*============================================================================
 * Utility functions
 *============================================================================*/

const char* dom_file_type_string(dom_file_type_t type)
{
    switch (type) {
        case DOM_FTYPE_DOM: return "Domain (DOM)";
        case DOM_FTYPE_SEG: return "Segment (SEG)";
        default: return "Unknown";
    }
}

const char* dom_get_domain_type_string(const dom_header_t *hdr)
{
    uint8_t flags = hdr->raw[6];

    if (!(flags & DOM_FLAG_IS_ND500)) {
        return "Not ND-500";
    }

    if (flags & DOM_FLAG_IS_SINTRAN_III) {
        if (flags & DOM_FLAG_IS_ROOT_DOMAIN) {
            return "SINTRAN III Root Domain";
        }
        return "SINTRAN III Domain";
    }

    if (flags & DOM_FLAG_IS_ROOT_DOMAIN) {
        return "Root Domain (Multidomain)";
    }

    if (flags & DOM_FLAG_IS_DOMAIN_FILE) {
        return "Domain";
    }

    return "Segment";
}
