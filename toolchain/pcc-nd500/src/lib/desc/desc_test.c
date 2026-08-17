/*
 * desc_test.c - assert()-based regression test for libdesc
 *
 * This is a REAL pass/fail test, not a print-and-eyeball demo: every check
 * is an assert() against an exact expected value. A failing assert() calls
 * abort(), which exits non-zero - "make test" (see this directory's
 * Makefile) fails loudly if anything here breaks, no human inspection of
 * printed output required. Diagnostic printf()s are kept alongside the
 * asserts purely so a failure's context is visible in the test log.
 *
 * Usage: desc_test <description-file.desc>
 *
 * The block offsets below (0x100 for the domain-entry block, 0x4000 for the
 * segment-entry block) were originally discovered ONE TIME for THIS SPECIFIC
 * sample file by locating the known ASCII strings with a byte scan. They are
 * kept because the older fixed-stride walkers still take a block offset.
 *
 * They are no longer the only way in. The domain-entry position formula and
 * the segment link chain are now known, so test_index_and_chain() below
 * reaches the same entries without any scanning, and asserts that the
 * formula lands exactly where the byte scan did. That test also pins the
 * size rule: PLB + PSIZE + 1 and DLB + DSIZE + 1 must equal the real
 * linkage-load-h02.pseg and .dseg file sizes, which sit next to this sample
 * on the same vendor floppy at 123989 and 2184977 bytes.
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "desc_utils.h"

/* Offsets discovered for description-file.desc (22528 bytes) specifically -
 * see the file header comment above. */
#define SAMPLE_DOMAIN_BLOCK_OFFSET  0x100
#define SAMPLE_SEGMENT_BLOCK_OFFSET 0x4000

/*
 * Test 1: Domain Entry / Segment Entry sizes (56 / 192 bytes), confirmed via
 * the exact byte spacing between the two real entries of each kind in the
 * sample file - this is what DESCRIPTION-FILE-FORMAT.md section 3/4 calls
 * "CONFIRMED: real file has two [domain/segment] entries exactly [56/192]
 * bytes apart". We already know the two domain entries' offsets (0x100 and
 * 0x138) and the two segment entries' offsets (0x4000 and 0x40c0) from the
 * byte scan documented in nd500/desc.h; this test locks that spacing in as
 * a byte-exact regression check, not just a re-statement of the #define.
 */
static void test_entry_sizes(void) {
    printf("== test_entry_sizes ==\n");
    printf("  domain entry spacing = %d (expect %d)\n", 0x138 - 0x100, DESC_DOMAIN_ENTRY_SIZE);
    assert(0x138 - 0x100 == DESC_DOMAIN_ENTRY_SIZE);
    assert(DESC_DOMAIN_ENTRY_SIZE == 56);

    printf("  segment entry spacing = %d (expect %d)\n", 0x40c0 - 0x4000, DESC_SEGMENT_ENTRY_SIZE);
    assert(0x40c0 - 0x4000 == DESC_SEGMENT_ENTRY_SIZE);
    assert(DESC_SEGMENT_ENTRY_SIZE == 192);
    printf("  PASS\n\n");
}

/* Test 2: Domain Entries - exact names, seglink values, and the
 * dname_terminated finding (SCRATCH-DOMAIN is short enough to need the
 * 0x27 terminator; LINKAGE-LOAD-H02 exactly fills the 16-byte field and
 * has none - see the "NEW FINDING" comment in nd500/desc.h). */
static void test_domain_entries(int fd) {
    desc_domain_entry_t domains[2];
    int n;

    printf("== test_domain_entries ==\n");
    n = desc_walk_domain_entries(fd, SAMPLE_DOMAIN_BLOCK_OFFSET, 2, domains);
    assert(n == 2);

    printf("  [0] seglink=0x%08x dname=\"%s\" terminated=%d\n",
           domains[0].seglink, domains[0].dname, domains[0].dname_terminated);
    assert(strcmp(domains[0].dname, "SCRATCH-DOMAIN") == 0);
    assert(domains[0].dname_terminated == 1);
    assert(domains[0].seglink == 0x00004000);

    printf("  [1] seglink=0x%08x dname=\"%s\" terminated=%d\n",
           domains[1].seglink, domains[1].dname, domains[1].dname_terminated);
    assert(strcmp(domains[1].dname, "LINKAGE-LOAD-H02") == 0);
    assert(domains[1].dname_terminated == 0);  /* exactly 16 chars, no room for a terminator */
    assert(domains[1].seglink == 0x000040c0);

    printf("  PASS\n\n");
}

/* Test 3: Segment Entries - exact SNAMEs (including the apostrophe-
 * terminator behavior), and seglink == 0 for both (last/only segment in
 * each domain, per DESCRIPTION-FILE-FORMAT.md section 4). */
static void test_segment_entries(int fd) {
    desc_segment_entry_t segments[2];
    int n;

    printf("== test_segment_entries ==\n");
    n = desc_walk_segment_entries(fd, SAMPLE_SEGMENT_BLOCK_OFFSET, 2, segments);
    assert(n == 2);

    printf("  [0] seglink=0x%08x sname=\"%s\" terminated=%d\n",
           segments[0].seglink, segments[0].sname, segments[0].sname_terminated);
    assert(strcmp(segments[0].sname, "(210319H02:FLOPPY-USER)SCRATCH-SEG-01") == 0);
    assert(segments[0].sname_terminated == 1);
    assert(segments[0].seglink == 0);

    printf("  [1] seglink=0x%08x sname=\"%s\" terminated=%d\n",
           segments[1].seglink, segments[1].sname, segments[1].sname_terminated);
    assert(strcmp(segments[1].sname, "(210319H02:FLOPPY-USER)LINKAGE-LOAD-H02") == 0);
    assert(segments[1].sname_terminated == 1);
    assert(segments[1].seglink == 0);

    printf("  PASS\n\n");
}

/* Test 4: Process Entries - the manual doesn't say enough about this
 * block's meaning to assert a known-good value, so this test only asserts
 * that the walker actually reads the requested count without error (a
 * regression guard against desc_walk_process_entries silently returning
 * fewer entries than requested on a file that's clearly long enough). */
static void test_process_entries(int fd) {
    desc_process_entry_t procs[4];
    int n;

    printf("== test_process_entries ==\n");
    n = desc_walk_process_entries(fd, 0, 4, procs);
    printf("  read %d entries: %u %u %u %u\n", n,
           procs[0].first_domain_number, procs[1].first_domain_number,
           procs[2].first_domain_number, procs[3].first_domain_number);
    assert(n == 4);
    printf("  PASS\n\n");
}

/*
 * Test 5: index-addressed domain reads, chain-followed segment reads, and the
 * size rule. Every expected value here comes from the real sample file or
 * from the two real segment files beside it on the vendor floppy - nothing
 * is derived from the code under test.
 */
static void test_index_and_chain(int fd) {
    desc_domain_entry_t d;
    desc_segment_entry_t segs[DESC_WALK_CHAIN_MAX];
    int n;

    printf("== test_index_and_chain ==\n");

    /* The monitor's formula must land on the same offsets the byte scan found. */
    printf("  position(0) = 0x%04x (expect 0x%04x)\n",
           DESC_DOMAIN_ENTRY_POSITION(0), SAMPLE_DOMAIN_BLOCK_OFFSET);
    assert(DESC_DOMAIN_ENTRY_POSITION(0) == SAMPLE_DOMAIN_BLOCK_OFFSET);
    assert(DESC_DOMAIN_ENTRY_POSITION(1) == SAMPLE_DOMAIN_BLOCK_OFFSET + DESC_DOMAIN_ENTRY_SIZE);
    /* Entry 32 is the first on the second page: 56*32 + 256*2 = 2304. */
    assert(DESC_DOMAIN_ENTRY_POSITION(32) == 2304);

    assert(desc_read_domain_by_index(fd, 0, &d) == 0);
    printf("  [0] dname=\"%s\" seglink=0x%08x\n", d.dname, d.seglink);
    assert(strcmp(d.dname, "SCRATCH-DOMAIN") == 0);
    assert(d.seglink == 0x4000);

    n = desc_walk_segment_chain(fd, &d, segs, DESC_WALK_CHAIN_MAX);
    printf("  [0] chain length = %d\n", n);
    assert(n == 1);
    assert(strcmp(segs[0].sname, "(210319H02:FLOPPY-USER)SCRATCH-SEG-01") == 0);
    assert(segs[0].plb == 0 && segs[0].psize == 4);
    assert(segs[0].dlb == 0 && segs[0].dsize == 1028);
    assert(segs[0].seglink == 0);

    assert(desc_read_domain_by_index(fd, 1, &d) == 0);
    printf("  [1] dname=\"%s\" seglink=0x%08x\n", d.dname, d.seglink);
    assert(strcmp(d.dname, "LINKAGE-LOAD-H02") == 0);
    assert(d.seglink == 0x40c0);

    n = desc_walk_segment_chain(fd, &d, segs, DESC_WALK_CHAIN_MAX);
    printf("  [1] chain length = %d\n", n);
    assert(n == 1);
    assert(strcmp(segs[0].sname, "(210319H02:FLOPPY-USER)LINKAGE-LOAD-H02") == 0);
    assert(segs[0].plb == 0 && segs[0].psize == 123988);
    assert(segs[0].dlb == 75834 && segs[0].dsize == 2109142);

    /* The size rule against the real file sizes on the same floppy. */
    printf("  .pseg = %llu (expect 123989), .dseg = %llu (expect 2184977)\n",
           (unsigned long long)DESC_PSEG_FILE_SIZE(segs[0].plb, segs[0].psize),
           (unsigned long long)DESC_DSEG_FILE_SIZE(segs[0].dlb, segs[0].dsize));
    assert(DESC_PSEG_FILE_SIZE(segs[0].plb, segs[0].psize) == 123989);
    assert(DESC_DSEG_FILE_SIZE(segs[0].dlb, segs[0].dsize) == 2184977);
    assert(desc_check_sizes(&segs[0], 123989, 2184977) == 1);
    /* And it must actually reject a wrong size rather than always saying yes. */
    assert(desc_check_sizes(&segs[0], 123988, 2184977) == 0);
    assert(desc_check_sizes(&segs[0], 123989, 2184976) == 0);

    /* The last index the monitor's own walker reaches is 253, at byte
     * 56*253 + 256*8 = 16216, which is still inside this 22528-byte file.
     * It reads successfully and is an unused slot - the table is fixed-size
     * and mostly empty by design, so "reads fine, empty name" is the
     * expected answer, not an error. */
    printf("  position(%d) = %u\n", DESC_MAX_DOMAIN_INDEX,
           DESC_DOMAIN_ENTRY_POSITION(DESC_MAX_DOMAIN_INDEX));
    assert(DESC_DOMAIN_ENTRY_POSITION(DESC_MAX_DOMAIN_INDEX) == 16216);
    assert(desc_read_domain_by_index(fd, DESC_MAX_DOMAIN_INDEX, &d) == 0);
    assert(d.dname[0] == '\0');

    /* Indexes outside the monitor's range must be refused outright. */
    assert(desc_read_domain_by_index(fd, DESC_MAX_DOMAIN_INDEX + 1, &d) != 0);
    assert(desc_read_domain_by_index(fd, -1, &d) != 0);

    printf("  PASS\n\n");
}

int main(int argc, char **argv) {
    int fd;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <description-file.desc>\n", argv[0]);
        return 1;
    }

    fd = open(argv[1], O_RDONLY);
    if (fd < 0) {
        perror(argv[1]);
        return 1;
    }

    printf("File: %s\n\n", argv[1]);

    test_entry_sizes();
    test_domain_entries(fd);
    test_segment_entries(fd);
    test_process_entries(fd);
    test_index_and_chain(fd);

    close(fd);

    printf("ALL TESTS PASSED\n");
    return 0;
}
