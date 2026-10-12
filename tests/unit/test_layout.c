/*
 * test_layout.c - where module data lies, against the addresses the real PLANC-500 G
 * compiler printed in its listings for the same programs.
 *
 * The expected numbers are the octal addresses in docs/be-nd500/code-patterns.md section 1
 * (listings of probes GEN01 and GEN02, tests/oracle/gen/).
 */
#include "ptest.h"
#include "planc.h"

#include <stdlib.h>

typedef struct { const char *name; unsigned offset, size; } want;

static void check_layout(const char *probe, const want *w, size_t nw)
{
    char path[1024];
    char *text;
    size_t len, i, n;
    planc_source *src;
    planc_result *res;

    snprintf(path, sizeof path, "%s/oracle/%s.PLNC", PLANC_TEST_DATA_DIR, probe);
    text = test_read_file(path, &len);
    CHECK(text != NULL);
    if (!text)
        return;
    src = planc_source_from_buffer(probe, text, len);
    res = planc_analyse(src, NULL);
    n = planc_data_count(res);
    for (i = 0; i < nw; i++) {
        size_t k;
        planc_data_info d;
        int found = 0;
        for (k = 0; k < n && !found; k++)
            if (planc_data_get(res, k, &d) && strcmp(d.name, w[i].name) == 0)
                found = 1;
        if (!found) {
            printf("    %s: %s has no place\n", probe, w[i].name);
            ptest_failed_checks++;
        } else if (d.offset != w[i].offset || d.size != w[i].size) {
            printf("    %s: %s at %oB size %u, real compiler %oB size %u\n", probe, w[i].name,
                   (unsigned)d.offset, (unsigned)d.size, w[i].offset, w[i].size);
            ptest_failed_checks++;
        }
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
}

/* Facts of the real compiler these numbers pin, each of which looks wrong and is right
 * (CP 1.1; the table at the head of src/fe/layout.inc must stay in step with this test):
 *   - REAL8 (R2) is 8 bytes but starts on a multiple of FOUR, not eight: 2334B;
 *   - INTEGER1, BYTE and a one-byte range lie on any byte (C1 2321B, C2 2322B);
 *   - an INTEGER RANGE takes the smallest of 1, 2, 4 bytes that holds it (G1 to G8).
 * These are ND-500 sizes. On the ND-100 every simple data-element takes a whole word
 * (docs/be-nd100/nd100-vs-nd500.md); nothing here may be assumed for that target. */
static void t_simple_types(void)            /* GEN01 */
{
    static const want w[] = {
        { "STACK", 0, 1204 }, { "B1", 02264, 1 }, { "W1", 02270, 4 }, { "B2", 02274, 1 },
        { "H1", 02276, 2 },   { "B3", 02300, 1 }, { "W2", 02304, 4 }, { "B4", 02310, 1 },
        { "F1", 02314, 4 },   { "B5", 02320, 1 }, { "C1", 02321, 1 }, { "C2", 02322, 1 },
        { "R1", 02324, 4 },   { "B6", 02330, 1 }, { "R2", 02334, 8 }, { "B7", 02344, 1 },
        { "E1", 02350, 4 },   { "B8", 02354, 1 }, { "G1", 02355, 1 }, { "G2", 02356, 2 },
        { "G3", 02360, 4 },   { "G4", 02364, 1 }, { "G5", 02365, 1 }, { "G6", 02366, 2 },
        { "G7", 02370, 1 },   { "G8", 02372, 2 }, { "B9", 02374, 1 }, { "P1", 02400, 4 },
        { "B10", 02404, 1 },  { "W3", 02410, 4 }, { "H2", 02414, 2 }
    };
    check_layout("gen/GEN01", w, sizeof w / sizeof w[0]);
}

/* Facts of the real compiler these numbers pin (CP 1.2, 1.5; CP 12 finding 6):
 *   - a record data-element is NOT aligned: PR lies at 2362B, straight after the three
 *     bytes of BT, on no multiple of four. Its components are aligned from the START of
 *     the record (INTEGER1, INTEGER, INTEGER1, INTEGER2 take 12 bytes);
 *   - RECORD PACKED has no gaps: QR, the same four components, is 8 bytes, at 2377B;
 *   - a set takes whole words of 32 members: WEEK (4 names) 4 bytes, BIG (0:40) 8 bytes.
 *     The User Guide's formula gives 1 and 6 and is not what the compiler does;
 *   - a pointer to an array or to BYTES is its 12-byte descriptor (AP, BP).
 * Not pinned here because no probe of this test has them: PACKED with components that
 * are smaller than a byte. A tutorial run showed RECORD PACKED of INTEGER1, INTEGER,
 * INTEGER1, BOOLEAN, BOOLEAN, INTEGER RANGE (0:7) in 7 bytes and BOOLEAN ARRAY PACKED
 * (1:16) in 3 bytes (docs/tutorial/new-findings.md section D, program ch09/T0903). "No
 * gaps" with a 4-byte BOOLEAN would give 15 for that record, so layout.inc does not
 * give those two numbers; no listing was read for them. */
static void t_composite_types(void)         /* GEN02 */
{
    static const want w[] = {
        { "M1", 02264, 1 },  { "IA", 02270, 12 }, { "M2", 02304, 1 },  { "HA", 02306, 6 },
        { "BA", 02314, 3 },  { "IB", 02320, 24 }, { "M3", 02350, 1 },  { "BS", 02351, 5 },
        { "M4", 02356, 1 },  { "BT", 02357, 3 },  { "PR", 02362, 12 }, { "M5", 02376, 1 },
        { "QR", 02377, 8 },  { "M6", 02407, 1 },  { "WEEK", 02410, 4 }, { "M7", 02414, 1 },
        { "BIG", 02420, 8 }, { "M8", 02430, 1 },  { "PP", 02434, 4 },  { "AP", 02440, 12 },
        { "BP", 02454, 12 }, { "M9", 02470, 1 }
    };
    check_layout("gen/GEN02", w, sizeof w / sizeof w[0]);
}

const ptest_case layout_cases[] = {
    { "layout.simple_types_lie_where_planc500_puts_them", t_simple_types },
    { "layout.arrays_records_sets_pointers", t_composite_types },
    { NULL, NULL }
};
