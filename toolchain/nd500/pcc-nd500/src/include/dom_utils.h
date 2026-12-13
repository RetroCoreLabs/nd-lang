/*
 * DOM/SEG File Utilities for ND-500 Toolchain
 *
 * Library for reading and parsing ND-500 Domain and Segment files.
 */

#ifndef DOM_UTILS_H
#define DOM_UTILS_H

#include <stdint.h>
#include "nd500/dom.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * File type detection
 *============================================================================*/

/* DOM file type enumeration */
typedef enum {
    DOM_FTYPE_UNKNOWN = 0,  /* Not a DOM/SEG file */
    DOM_FTYPE_DOM,          /* Domain file (.dom) */
    DOM_FTYPE_SEG           /* Segment file (.seg) */
} dom_file_type_t;

/*
 * Detect if a file is a DOM or SEG file by reading its header.
 * Returns DOM_FTYPE_DOM, DOM_FTYPE_SEG, or DOM_FTYPE_UNKNOWN.
 * Does not change file position.
 */
dom_file_type_t dom_detect_file_type(int fd);

/*============================================================================
 * Header reading
 *============================================================================*/

/*
 * Read the complete 4096-byte header from a DOM/SEG file.
 * Seeks to beginning of file, reads header, leaves file position at 4096.
 * Returns 0 on success, -1 on error.
 */
int dom_read_header(int fd, dom_header_t *hdr);

/*
 * Check if header represents a DOM file (vs SEG).
 * Returns 1 for DOM, 0 for SEG.
 */
int dom_header_is_dom(const dom_header_t *hdr);

/*============================================================================
 * Entry point and metadata
 *============================================================================*/

/*
 * Get the program entry point (start address) from header.
 * Returns virtual address.
 */
uint32_t dom_get_entry_point(const dom_header_t *hdr);

/*
 * Get linker version and revision.
 */
void dom_get_linker_version(const dom_header_t *hdr, uint8_t *version, uint8_t *revision);

/*
 * Get domain flags byte.
 */
uint8_t dom_get_flags(const dom_header_t *hdr);

/*============================================================================
 * Segment information - DOM files
 *============================================================================*/

/*
 * Get the number of used segments in a DOM file.
 * Returns count of segments with SEGMENT_USED bit set.
 */
int dom_get_segment_count(const dom_header_t *hdr);

/*
 * Segment information structure returned by dom_get_segment_info().
 */
typedef struct {
    /* Program part */
    uint32_t prog_file_offset;  /* File offset of program data */
    uint32_t prog_size;         /* Size in bytes */
    uint32_t prog_vaddr;        /* Virtual address (FLA field) */
    uint32_t prog_att;          /* Attributes */

    /* Data part */
    uint32_t data_file_offset;  /* File offset of data */
    uint32_t data_size;         /* Size in bytes */
    uint32_t data_vaddr;        /* Virtual address (FLA field) */
    uint32_t data_att;          /* Attributes */

    /* Status flags */
    int is_used;                /* SEGMENT_USED bit set */
    int is_linked;              /* LINKED_SEGMENT bit set (prog OR data) */
    int has_program;            /* Program part has data (size > 0 and not linked) */
    int has_data;               /* Data part has data (size > 0 and not linked) */
} dom_segment_info_t;

/*
 * Get information about a specific segment in a DOM file.
 * seg_num: Segment number (0-31).
 * info: Output structure to fill.
 * Returns 0 on success, -1 if segment number out of range.
 */
int dom_get_segment_info(const dom_header_t *hdr, int seg_num, dom_segment_info_t *info);

/*
 * Get the name of a segment from the name pool.
 * Returns pointer to name (within header buffer), or NULL if no name.
 * For linked segments, this returns the external segment name.
 */
const char* dom_get_segment_name(const dom_header_t *hdr, int seg_num);

/*============================================================================
 * Segment information - SEG files
 *============================================================================*/

/*
 * Get SEG file segment information (single program+data segment).
 * info: Output structure to fill.
 * Returns 0 on success.
 */
int dom_seg_get_segment_info(const dom_header_t *hdr, dom_segment_info_t *info);

/*
 * Get logical segment numbers for SEG file.
 * Returns program and data logical segment numbers.
 */
void dom_seg_get_logical_segments(const dom_header_t *hdr,
                                  uint8_t *prog_logseg,
                                  uint8_t *data_logseg);

/*============================================================================
 * Segment data reading
 *============================================================================*/

/*
 * Read segment program data from file.
 * Allocates buffer and reads data. Caller must free().
 * Returns pointer to data, or NULL on error.
 */
uint8_t* dom_read_segment_program(int fd, const dom_header_t *hdr, int seg_num, uint32_t *out_size);

/*
 * Read segment data section from file.
 * Allocates buffer and reads data. Caller must free().
 * Returns pointer to data, or NULL on error.
 */
uint8_t* dom_read_segment_data(int fd, const dom_header_t *hdr, int seg_num, uint32_t *out_size);

/*
 * Read SEG file program data.
 * Allocates buffer and reads data. Caller must free().
 * Returns pointer to data, or NULL on error.
 */
uint8_t* dom_seg_read_program(int fd, const dom_header_t *hdr, uint32_t *out_size);

/*
 * Read SEG file data section.
 * Allocates buffer and reads data. Caller must free().
 * Returns pointer to data, or NULL on error.
 */
uint8_t* dom_seg_read_data(int fd, const dom_header_t *hdr, uint32_t *out_size);

/*============================================================================
 * Utility functions
 *============================================================================*/

/*
 * Get human-readable file type string.
 */
const char* dom_file_type_string(dom_file_type_t type);

/*
 * Get description of domain type (SINTRAN III, Root domain, etc.)
 */
const char* dom_get_domain_type_string(const dom_header_t *hdr);

#ifdef __cplusplus
}
#endif

#endif /* DOM_UTILS_H */
