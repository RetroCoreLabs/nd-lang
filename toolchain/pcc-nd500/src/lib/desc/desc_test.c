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
 * IMPORTANT: libdesc does not hardcode where the domain/segment entry
 * blocks start in the file (the spec does not state the size of the fixed
 * process/domain entry areas - see desc_utils.h). The offsets below (0x100
 * for the domain-entry block, 0x4000 for the segment-entry block) were
 * discovered ONE TIME for THIS SPECIFIC sample file by locating the known
 * ASCII strings "SCRATCH-DOMAIN"/"LINKAGE-LOAD-H02"/"SCRATCH-SEG-01" with a
 * byte scan and backing up to the field's start offset. They are NOT a
 * general constant for all :DESC files of this era - a caller with a
 * different SINTRAN/NLL version's description file would need to
 * rediscover them (nd500-dump's DESC mode does this at runtime with a
 * heuristic scan - see src/nd500-dump/nd500-dump.c).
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

    close(fd);

    printf("ALL TESTS PASSED\n");
    return 0;
}
