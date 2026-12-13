/*
 * nrf_utils.h - ND-500 NRF (ND Relocatable Format) utility library
 *
 * Shared functions for walking NRF object files - the relocatable
 * object-code format produced by ND-500(0) compilers/assemblers and
 * consumed by the old Linkage-Loader (NLL) and the ND Linker.
 *
 * Reference: <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\NRF-FILE-FORMAT.md
 *            <drive-E>/Dev\Ronny\NDInsight\SINTRAN\File-Formats\nrf-format.json
 *
 * This library provides three layers, each built on the one before it:
 *
 *   1. nrf_iter_t / nrf_read_group()  - the group iterator. Walks the raw
 *      byte stream one NRF group at a time (control byte -> numeric field
 *      -> optional symbolic field). This is the primitive; everything else
 *      is built on it.
 *
 *   2. nrf_scan_modules()             - the symbol/structure walker. Uses
 *      the iterator to build a list of modules (BEG..END spans), each with
 *      its language and the LIB/DEF/REF/DDF/DRF/MSG symbols it carries.
 *      This is what a "nd500-dump -N" listing mode needs.
 *
 *   3. nrf_reconstruct()              - the linear buffer reconstructor.
 *      Uses the iterator to simulate the PP/DP/XP/BP byte-pointer model
 *      (see the .md "Loading model" section) and rebuild what NLL would
 *      have written into :PSEG/:DSEG. This is what nd500-dis needs before
 *      it can disassemble NRF-embedded code.
 *
 * IMPORTANT - what the reconstructor does NOT do (first pass, see TODO.md):
 *   - No symbol resolution. REF/DRF/LRF reserve space (BP advances by the
 *     right number of bytes) but the bytes stored there are left as zero -
 *     a real loader would patch in the resolved symbol's value.
 *   - MIS ADD/SUB/MUL/DIV (symbol arithmetic) are recognized and SKIPPED
 *     (parsed, not applied) - counted in nrf_reconstructed_t.unhandled_count.
 *   - MIS CGR0/CGR1 (compound group, used together with REP) are recognized
 *     and their *inner* groups are still walked/applied once, but a REP
 *     wrapping a compound group is NOT expanded - only REP wrapping a
 *     single simple group is expanded. Counted as unhandled when a REP
 *     targets a compound group.
 *   - LBB/LMB (fast-load vector) entries are recognized and skipped (their
 *     numeric field is a byte offset into the file for a later loader
 *     pass, not something to apply to PSEG/DSEG directly).
 *   - IHB (execution inhibit) is recognized but does not stop reconstruction
 *     - the caller should check for it if source-completeness matters.
 *   Everything else (BEG/END/MSA/LIB/DEF/DDF/SLA/AJS/PMO/DMO/FMO/LDI/ADI/
 *   APA/ADA/EOF/DBG/MSG/LDN) is applied for real.
 */

#ifndef _NRF_UTILS_H_
#define _NRF_UTILS_H_

#include <stddef.h>
#include <stdint.h>
#include "nd500/nrf.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * Layer 1: group iterator
 *============================================================================*/

/* Maximum symbol length is 255 (SL is a uint8_t); +1 for NUL termination. */
#define NRF_MAX_SYMBOL_LEN 255

/* One decoded NRF group. */
typedef struct {
    uint8_t  control_number;              /* 0-31, see nrf_control_number_t */
    uint8_t  numeric_length;              /* NL, 0-7 */
    uint8_t  numeric_raw[7];              /* raw big-endian bytes, NL of them */
    int64_t  numeric_value;               /* numeric_raw sign-extended to 64 bits (2's complement) */

    int      has_symbol;                  /* 1 if this control number carries a symbolic field */
    uint8_t  symbol_length;               /* SL, 0-255 */
    char     symbol[NRF_MAX_SYMBOL_LEN + 1]; /* NUL-terminated copy of the symbol bytes */
    int      symbol_hidden;               /* 1 if symbol[0] == '#' (hidden symbol per spec) */

    size_t   offset;                      /* byte offset in the source buffer where this group starts */
    size_t   length;                      /* total bytes consumed (control + numeric + symbolic) */
} nrf_group_t;

/* Iterator state - walks a caller-owned buffer, does not copy or own it. */
typedef struct {
    const uint8_t *buf;
    size_t          len;
    size_t          pos;
} nrf_iter_t;

/* Initialize an iterator over an in-memory NRF buffer. Does not validate
 * anything up front - errors surface from nrf_read_group(). */
void nrf_iter_init(nrf_iter_t *it, const uint8_t *buf, size_t len);

/*
 * Read the next NRF group from the iterator.
 * Returns:
 *   1  - a group was read; *group is filled in.
 *   0  - end of buffer reached cleanly (no more bytes).
 *  -1  - malformed data (control byte present but numeric/symbolic field
 *        would run past the end of the buffer). The iterator position is
 *        left at the start of the bad group so the caller can inspect
 *        it->pos for diagnostics.
 */
int nrf_read_group(nrf_iter_t *it, nrf_group_t *group);

/*============================================================================
 * Layer 2: symbol/structure walker
 *============================================================================*/

/* One symbol-carrying group (LIB/DEF/REF/LRF/DDF/DRF/RMV/FMO/LBB/MSG) seen
 * inside a module. */
typedef struct {
    uint8_t control_number;               /* which control number produced this entry */
    char    name[NRF_MAX_SYMBOL_LEN + 1]; /* symbol text (or MSG's message text) */
    int     hidden;                       /* leading '#' */
    size_t  offset;                       /* byte offset of the owning group */
} nrf_symbol_ref_t;

/* One BEG..END span. */
typedef struct {
    uint8_t  language;            /* raw language code from BEG numeric byte 2 */
    size_t   beg_offset;          /* byte offset of the BEG group */
    size_t   end_offset;          /* byte offset of the matching END group, or (size_t)-1 if never closed */

    nrf_symbol_ref_t *symbols;    /* dynamically-grown array */
    int                symbol_count;
    int                symbol_capacity;
} nrf_module_t;

/* A parsed list of modules, in file order. */
typedef struct {
    nrf_module_t *modules;
    int            count;
    int            capacity;
} nrf_module_list_t;

/*
 * Scan an NRF buffer and build the list of modules and the symbols each
 * one carries (LIB/DEF/REF/LRF/DDF/DRF/RMV/FMO/LBB/MSG). Stops at EOF or
 * end of buffer, whichever comes first.
 * Returns a heap-allocated list (never NULL, even if empty - check ->count),
 * or NULL only on allocation failure. Caller must call nrf_free_module_list().
 */
nrf_module_list_t *nrf_scan_modules(const uint8_t *buf, size_t len);

void nrf_free_module_list(nrf_module_list_t *list);

/*============================================================================
 * Layer 3: linear buffer reconstruction
 *============================================================================*/

/* Result of reconstructing :PSEG/:DSEG content from an NRF stream. */
typedef struct {
    uint8_t *pseg;             /* reconstructed program-segment bytes, malloc'd */
    size_t   pseg_size;        /* high-water mark of PP seen */
    uint8_t *dseg;             /* reconstructed data-segment bytes, malloc'd */
    size_t   dseg_size;        /* high-water mark of DP seen */

    int      unhandled_count;  /* number of groups this pass did not fully apply
                                 * (MIS ADD/SUB/MUL/DIV, REP-of-compound-group, LBB) -
                                 * see the header comment above for exactly what's skipped */
    int      truncated;        /* 1 if the walk stopped early due to malformed data */
} nrf_reconstructed_t;

/*
 * Reconstruct the linear :PSEG/:DSEG buffers an NRF stream would produce
 * when loaded by NLL, by walking control groups and applying LDI (and the
 * PMO/DMO/FMO/AJS/SLA/APA/ADA/REP pointer-movement groups) in order.
 * See the file header comment for exactly which control numbers are
 * approximated or skipped in this first pass.
 * Returns a heap-allocated result (never NULL except on allocation failure).
 * Caller must call nrf_free_reconstructed().
 */
nrf_reconstructed_t *nrf_reconstruct(const uint8_t *buf, size_t len);

void nrf_free_reconstructed(nrf_reconstructed_t *r);

#ifdef __cplusplus
}
#endif

#endif /* _NRF_UTILS_H_ */
