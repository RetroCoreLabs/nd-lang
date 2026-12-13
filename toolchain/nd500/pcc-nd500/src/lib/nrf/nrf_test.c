/*
 * nrf_test.c - assert()-based regression test for libnrf
 *
 * This is a REAL pass/fail test, not a print-and-eyeball demo: every check
 * is an assert() against an exact expected value. A failing assert() calls
 * abort(), which exits non-zero - "make test" (see this directory's
 * Makefile) fails loudly if anything here breaks, no human inspection of
 * printed output required. Diagnostic printf()s are kept alongside the
 * asserts purely so a failure's context is visible in the test log.
 *
 * Ground truth comes from two places:
 *   - NRF-FILE-FORMAT.md's "Validation" section, which hand-traces the
 *     first ~50 bytes of the real file byte-by-byte (control byte -> control
 *     number/NL decode -> symbol bytes) - the exact values asserted below
 *     for the first four groups come directly from that table.
 *   - This session's own nd500-dump -N output against the same file, which
 *     was eyeballed once and is now locked in as a regression baseline
 *     (module count, specific known symbol names).
 *
 * Usage: nrf_test <file.nrf>
 * (the Makefile's "test" target runs this against the real sample,
 * nd-500-apf-lib-e.nrf - see NRF_SAMPLE there)
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nrf_utils.h"

static uint8_t *read_whole_file(const char *filename, size_t *out_size) {
    FILE *f;
    long size;
    uint8_t *buf;
    size_t n;

    f = fopen(filename, "rb");
    if (!f) { perror(filename); exit(1); }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) { fprintf(stderr, "empty or unreadable file\n"); exit(1); }

    buf = malloc((size_t)size);
    if (!buf) { fprintf(stderr, "out of memory\n"); exit(1); }
    n = fread(buf, 1, (size_t)size, f);
    fclose(f);
    if (n != (size_t)size) { fprintf(stderr, "short read\n"); exit(1); }

    *out_size = n;
    return buf;
}

/*
 * Test 1: control-byte bit-order decode for the first four groups, against
 * the exact byte-by-byte trace in NRF-FILE-FORMAT.md's Validation table.
 * This is the test that actually exercises the control-byte packing
 * formula (controlNumber<<3 | NL) end to end.
 */
static void test_first_groups(const uint8_t *buf, size_t len) {
    nrf_iter_t it;
    nrf_group_t g;

    printf("== test_first_groups ==\n");
    nrf_iter_init(&it, buf, len);

    /* Group 0: MSG, NL=0, SL=17, "ND-500-APF-LIB-E$" (offset 0x00 in the file) */
    assert(nrf_read_group(&it, &g) == 1);
    printf("  [0] ctl=%u NL=%u sym=\"%s\"\n", g.control_number, g.numeric_length, g.symbol);
    assert(g.offset == 0x00);
    assert(g.control_number == NRF_MSG);
    assert(g.numeric_length == 0);
    assert(g.has_symbol == 1);
    assert(g.symbol_length == 17);
    assert(strcmp(g.symbol, "ND-500-APF-LIB-E$") == 0);
    assert(g.symbol_hidden == 0);

    /* Group 1: BEG, NL=2, priority=0, language=0 (ASSEMBLY) (offset 0x13) */
    assert(nrf_read_group(&it, &g) == 1);
    printf("  [1] ctl=%u NL=%u raw[0]=%u raw[1]=%u\n", g.control_number, g.numeric_length,
           g.numeric_raw[0], g.numeric_raw[1]);
    assert(g.offset == 0x13);
    assert(g.control_number == NRF_BEG);
    assert(g.numeric_length == 2);
    assert(g.numeric_raw[0] == 0);  /* priority */
    assert(g.numeric_raw[1] == 0);  /* language = ASSEMBLY */
    assert(g.has_symbol == 0);

    /* Group 2: LIB, NL=0, SL=7, "VADDXXX" (offset 0x16) */
    assert(nrf_read_group(&it, &g) == 1);
    printf("  [2] ctl=%u sym=\"%s\"\n", g.control_number, g.symbol);
    assert(g.offset == 0x16);
    assert(g.control_number == NRF_LIB);
    assert(g.numeric_length == 0);
    assert(g.has_symbol == 1);
    assert(g.symbol_length == 7);
    assert(strcmp(g.symbol, "VADDXXX") == 0);
    assert(g.symbol_hidden == 0);

    /* Group 3: DEF, NL=0, SL=10, "#(+PROG0+)" - hidden (leading '#') (offset 0x1f) */
    assert(nrf_read_group(&it, &g) == 1);
    printf("  [3] ctl=%u sym=\"%s\" hidden=%d\n", g.control_number, g.symbol, g.symbol_hidden);
    assert(g.offset == 0x1f);
    assert(g.control_number == NRF_DEF);
    assert(g.numeric_length == 0);
    assert(g.has_symbol == 1);
    assert(g.symbol_length == 10);
    assert(strcmp(g.symbol, "#(+PROG0+)") == 0);
    assert(g.symbol_hidden == 1);

    printf("  PASS\n\n");
}

/* Test 2: module count and specific known symbol names, via nrf_scan_modules(). */
static void test_modules(const uint8_t *buf, size_t len) {
    nrf_module_list_t *list;
    int i, j;
    int found_vaddxxx = 0, found_vsubxxx = 0, found_vmulxxx = 0;

    printf("== test_modules ==\n");
    list = nrf_scan_modules(buf, len);
    assert(list != NULL);

    printf("  module count = %d\n", list->count);
    assert(list->count == 53);

    for (i = 0; i < list->count; i++) {
        nrf_module_t *m = &list->modules[i];
        for (j = 0; j < m->symbol_count; j++) {
            nrf_symbol_ref_t *s = &m->symbols[j];
            if (s->control_number == NRF_DEF && !s->hidden) {
                if (strcmp(s->name, "VADDXXX") == 0) found_vaddxxx = 1;
                if (strcmp(s->name, "VSUBXXX") == 0) found_vsubxxx = 1;
                if (strcmp(s->name, "VMULXXX") == 0) found_vmulxxx = 1;
            }
        }
    }
    printf("  VADDXXX found=%d VSUBXXX found=%d VMULXXX found=%d\n",
           found_vaddxxx, found_vsubxxx, found_vmulxxx);
    assert(found_vaddxxx);
    assert(found_vsubxxx);
    assert(found_vmulxxx);

    /* Module 0 is specifically VADDXXX's module (first in file order). */
    assert(list->modules[0].beg_offset == 0x13);
    assert(list->modules[0].language == 0);  /* ASSEMBLY */

    nrf_free_module_list(list);
    printf("  PASS\n\n");
}

/* Test 3: the reconstructor runs to completion (doesn't crash/leak-detect
 * via ASan if enabled) and produces a non-empty PSEG. Exact byte contents
 * are NOT asserted here - the reconstructor's own documented limitations
 * (see nrf_utils.h) mean the exact bytes depend on approximations that are
 * allowed to change without breaking this test; what must hold is that it
 * runs, produces output, and reports its own caveat count consistently. */
static void test_reconstruction(const uint8_t *buf, size_t len) {
    nrf_reconstructed_t *r;

    printf("== test_reconstruction ==\n");
    r = nrf_reconstruct(buf, len);
    assert(r != NULL);
    printf("  PSEG=%zu bytes DSEG=%zu bytes unhandled=%d truncated=%d\n",
           r->pseg_size, r->dseg_size, r->unhandled_count, r->truncated);
    assert(r->pseg_size > 0);
    assert(r->truncated == 0);  /* the real sample file is well-formed, walk should reach EOF cleanly */

    nrf_free_reconstructed(r);
    printf("  PASS\n\n");
}

int main(int argc, char **argv) {
    uint8_t *buf;
    size_t len;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <file.nrf>\n", argv[0]);
        return 1;
    }

    buf = read_whole_file(argv[1], &len);
    printf("File: %s (%zu bytes)\n\n", argv[1], len);

    test_first_groups(buf, len);
    test_modules(buf, len);
    test_reconstruction(buf, len);

    free(buf);
    printf("ALL TESTS PASSED\n");
    return 0;
}
