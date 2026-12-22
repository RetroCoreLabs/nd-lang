/*
 * test_layout.c - where module data lies, against the addresses the real PLANC-500 G
 * compiler printed in its listings for the same programs.
 *
 * The expected numbers are the octal addresses in docs/be-nd500/code-patterns.md section 1
 * (listings of probes GEN01 and GEN02, tests/oracle/gen/).
 */
#include "ptest.h"
#include "planc.h"
#include "planc_lower.h"

#include <inttypes.h>
#include <stdlib.h>

typedef struct
{
    const char *name;
    unsigned offset;
    unsigned size;
} want;

static void check_layout_on(const char *folder, const char *probe, int machine, const want *w,
                            size_t nw)
{
    planc_options opt;
    char path[1024];
    char *text;
    size_t len;
    size_t i;
    size_t n;
    planc_source *src;
    planc_result *res;

    snprintf(path, sizeof path, "%s/%s/%s.PLNC", PLANC_TEST_DATA_DIR, folder, probe);
    text = test_read_file(path, &len);
    CHECK(text != NULL);
    if (!text)
    {
        return;
    }
    src = planc_source_from_buffer(probe, text, len);
    memset(&opt, 0, sizeof opt);
    opt.target_machine = machine;
    opt.data_layout = machine;
    res = planc_analyse(src, &opt);
    n = planc_data_count(res);
    for (i = 0; i < nw; i++)
    {
        size_t k;
        planc_data_info d;
        int found = 0;
        for (k = 0; k < n && !found; k++)
        {
            if (planc_data_get(res, k, &d) && strcmp(d.name, w[i].name) == 0)
            {
                found = 1;
            }
        }
        if (!found)
        {
            printf("    %s: %s has no place\n", probe, w[i].name);
            ptest_failed_checks++;
        }
        else if (d.offset != w[i].offset || d.size != w[i].size)
        {
            printf("    %s: %s at %oB size %u, real compiler %oB size %u\n", probe, w[i].name,
                   (unsigned)d.offset, (unsigned)d.size, w[i].offset, w[i].size);
            ptest_failed_checks++;
        }
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
}

static void check_layout(const char *probe, const want *w, size_t nw)
{
    check_layout_on("oracle", probe, 500, w, nw);
}

/* Facts of the real compiler these numbers pin, each of which looks wrong and is right
 * (CP 1.1; the table at the head of src/planc/fe/layout.inc must stay in step with this test):
 *   - REAL8 (R2) is 8 bytes but starts on a multiple of FOUR, not eight: 2334B;
 *   - INTEGER1, BYTE and a one-byte range lie on any byte (C1 2321B, C2 2322B);
 *   - an INTEGER RANGE takes the smallest of 1, 2, 4 bytes that holds it (G1 to G8).
 * These are ND-500 sizes. On the ND-100 every simple data-element takes a whole word
 * (docs/be-nd100/nd100-vs-nd500.md); nothing here may be assumed for that target. */
static void t_simple_types(void) /* GEN01 */
{
    static const want w[] = {
        {"STACK", 0, 1204}, {"B1", 02264, 1}, {"W1", 02270, 4}, {"B2", 02274, 1},  {"H1", 02276, 2},
        {"B3", 02300, 1},   {"W2", 02304, 4}, {"B4", 02310, 1}, {"F1", 02314, 4},  {"B5", 02320, 1},
        {"C1", 02321, 1},   {"C2", 02322, 1}, {"R1", 02324, 4}, {"B6", 02330, 1},  {"R2", 02334, 8},
        {"B7", 02344, 1},   {"E1", 02350, 4}, {"B8", 02354, 1}, {"G1", 02355, 1},  {"G2", 02356, 2},
        {"G3", 02360, 4},   {"G4", 02364, 1}, {"G5", 02365, 1}, {"G6", 02366, 2},  {"G7", 02370, 1},
        {"G8", 02372, 2},   {"B9", 02374, 1}, {"P1", 02400, 4}, {"B10", 02404, 1}, {"W3", 02410, 4},
        {"H2", 02414, 2}};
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
static void t_composite_types(void) /* GEN02 */
{
    static const want w[] = {
        {"M1", 02264, 1},  {"IA", 02270, 12}, {"M2", 02304, 1},   {"HA", 02306, 6},
        {"BA", 02314, 3},  {"IB", 02320, 24}, {"M3", 02350, 1},   {"BS", 02351, 5},
        {"M4", 02356, 1},  {"BT", 02357, 3},  {"PR", 02362, 12},  {"M5", 02376, 1},
        {"QR", 02377, 8},  {"M6", 02407, 1},  {"WEEK", 02410, 4}, {"M7", 02414, 1},
        {"BIG", 02420, 8}, {"M8", 02430, 1},  {"PP", 02434, 4},   {"AP", 02440, 12},
        {"BP", 02454, 12}, {"M9", 02470, 1}};
    check_layout("gen/GEN02", w, sizeof w / sizeof w[0]);
}

/* PACKING BY BITS (layout_record, pack_width and bit_array_bytes in src/planc/fe/layout.inc;
 * docs/measurements/packed-2026-10-13.md). The places and sizes are the ones in the data
 * lines of the real PLANC-500 G listings of the probes (REP records).
 * The bit number and width of a single component and the place of a single element are
 * the cases further down (t_packed_components_nd500 and its neighbours). */
static void t_packed_records(void)
{
    /* PKR01: BOOLEAN, a range, BOOLEAN - 3 to 7 bits are one byte, 9 to 11 two, 18 and 19
     * three (listing lines 71 to 83) */
    static const want w1[] = {
        {"VA", 02264, 1}, {"VB", 02265, 1}, {"VC", 02266, 1}, {"VD", 02267, 1}, {"VE", 02270, 1},
        {"VF", 02271, 1}, {"VG", 02272, 1}, {"VH", 02273, 1}, {"VI", 02274, 2}, {"VJ", 02276, 2},
        {"VK", 02300, 2}, {"VL", 02302, 3}, {"VM", 02305, 3}};
    /* PKR04: a new pack word at the next byte (VA, VC, VL), a full word (VB), plain bytes
     * (VD, VK), BYTES, a packed record, a record, an INTEGER ARRAY, a row of bits and a
     * pointer inside (VE to VJ) - listing lines 92 to 103 */
    static const want w4[] = {{"VA", 02274, 6},  {"VB", 02302, 5},  {"VC", 02307, 6},
                              {"VD", 02315, 9},  {"VE", 02326, 5},  {"VF", 02333, 3},
                              {"VG", 02336, 10}, {"VH", 02350, 10}, {"VI", 02362, 4},
                              {"VJ", 02366, 6},  {"VK", 02374, 7},  {"VL", 02403, 6}};
    check_layout("dcl/PKR01", w1, sizeof w1 / sizeof w1[0]);
    check_layout("dcl/PKR04", w4, sizeof w4 / sizeof w4[0]);
}

static void t_packed_arrays(void) /* PKA01, listing lines 5 to 12 */
{
    static const want w[] = {
        {"PA", 03124, 2}, {"PB", 03126, 3}, {"PD", 03131, 2}, {"PE", 03133, 2}, {"PI", 03135, 1}};
    check_layout("be/PKA01", w, sizeof w / sizeof w[0]);
}

/* The ND-100: the sizes are what the program built by PLANC-100 F printed with SIZE
 * (tests/oracle100/PKL1.out); the places follow from them, every data-element of the
 * module starting on a word. The places in the real object were not compared. */
static void t_packed_nd100(void)
{
    static const want w[] = {{"VA", 606, 2},  {"VB", 608, 8},  {"VC", 616, 4}, {"VD", 620, 4},
                             {"VE", 624, 6},  {"VF", 630, 12}, {"PA", 642, 2}, {"PB", 644, 4},
                             {"PC", 648, 16}, {"PD", 664, 2}};
    check_layout_on("oracle100", "PKL1", 100, w, sizeof w / sizeof w[0]);
}

/*
 * ONE COMPONENT AND ONE ELEMENT (planc_component_get, planc_bit_element_get in planc.h).
 *
 * The numbers are the measured ones of docs/measurements/packed-2026-10-13.md:
 *   ND-500 - the operands of the real PLANC-500 G instructions: "W1 PUTBF R.0B:S,34B,3B"
 *     is a component in the pack word at offset 0, lowest bit 34B, 3 bits; a component
 *     reached as plain bytes ("H2 =: R.3B") has width 0, the offset and the size of the
 *     instruction's data type;
 *   ND-100 - the bytes the program built by PLANC-100 F printed after its stores
 *     (tests/oracle100/PKL1.out): which bit of which pack word of 16 bits each value
 *     landed in.
 * `placed` 0 is not used here; the equivalences have a case of their own below.
 */
typedef struct
{
    const char *data;
    const char *component;
    unsigned offset;
    unsigned size;
    unsigned bit_first;
    unsigned bit_width;
} want_component;

typedef struct
{
    const char *data;
    int index;
    unsigned byte; /* the byte from the start of the array */
    unsigned bit;  /* the bit from its top */
} want_element;

static planc_result *analyse_probe(const char *folder, const char *probe, int machine,
                                   planc_source **src, char **text)
{
    planc_options opt;
    char path[1024];
    size_t len;

    snprintf(path, sizeof path, "%s/%s/%s.PLNC", PLANC_TEST_DATA_DIR, folder, probe);
    *text = test_read_file(path, &len);
    CHECK(*text != NULL);
    if (!*text)
    {
        return NULL;
    }
    *src = planc_source_from_buffer(probe, *text, len);
    memset(&opt, 0, sizeof opt);
    opt.target_machine = machine;
    opt.data_layout = machine;
    return planc_analyse(*src, &opt);
}

static void check_components(const char *folder, const char *probe, int machine,
                             const want_component *w, size_t nw, const want_element *e, size_t ne)
{
    planc_source *src = NULL;
    char *text = NULL;
    planc_result *res = analyse_probe(folder, probe, machine, &src, &text);
    size_t i;

    if (!res)
    {
        return;
    }
    for (i = 0; i < nw; i++)
    {
        planc_component_info c;
        if (!planc_component_get(res, w[i].data, w[i].component, &c) || !c.placed)
        {
            printf("    %s: %s.%s has no place\n", probe, w[i].data, w[i].component);
            ptest_failed_checks++;
        }
        else if (c.offset != w[i].offset || c.size != w[i].size || c.bit_first != w[i].bit_first ||
                 c.bit_width != w[i].bit_width)
        {
            printf("    %s: %s.%s at %u size %u bit %oB width %u, measured %u size %u bit %oB "
                   "width %u\n",
                   probe, w[i].data, w[i].component, (unsigned)c.offset, (unsigned)c.size,
                   c.bit_first, c.bit_width, w[i].offset, w[i].size, w[i].bit_first,
                   w[i].bit_width);
            ptest_failed_checks++;
        }
    }
    for (i = 0; i < ne; i++)
    {
        uint32_t byte = 0;
        unsigned bit = 0;
        if (!planc_bit_element_get(res, e[i].data, e[i].index, &byte, &bit))
        {
            printf("    %s: %s(%d) has no place\n", probe, e[i].data, e[i].index);
            ptest_failed_checks++;
        }
        else if (byte != e[i].byte || bit != e[i].bit)
        {
            printf("    %s: %s(%d) in byte %u bit %u, measured byte %u bit %u\n", probe, e[i].data,
                   e[i].index, (unsigned)byte, bit, e[i].byte, e[i].bit);
            ptest_failed_checks++;
        }
    }
    planc_free(res);
    planc_source_free(src);
    free(text);
}

/* ND-500, tests/oracle/be PKR06 and PKR07 (sections 6 and 10 of the measurement file):
 * the bit numbers are those of the real GETBF / PUTBF / GETBI / PUTBI operands. */
static void t_packed_components_nd500(void)
{
    static const want_component w6[] = {{"V", "PZ", 0, 4, 037, 1},
                                        {"V", "PY", 0, 4, 034, 3},
                                        {"V", "PS", 0, 4, 030, 4},
                                        {"V", "PW", 0, 4, 016, 012},
                                        {"V", "PQ", 0, 4, 015, 1}};
    static const want_component w7[] = {{"V", "PZ", 0, 4, 037, 1},   {"V", "PY", 0, 4, 034, 3},
                                        {"V", "PS", 0, 4, 030, 4},   {"V", "PC", 0, 4, 027, 1},
                                        {"V", "PW", 0, 4, 014, 013}, {"V", "PI", 0, 4, 04, 010}};
    /* PKR04 (section 3 and 4): a new pack word at the next byte, a word that is full,
     * components reached as plain bytes (width 0), what follows BYTES and a pointer */
    static const want_component w4[] = {
        {"VA", "A1", 0, 4, 014, 024},
        {"VA", "A2", 3, 2, 0, 0},
        {"VA", "A3", 3, 4, 017, 1},
        {"VA", "A4", 3, 4, 016, 1},
        {"VB", "B2", 0, 4, 0, 014},
        {"VB", "B3", 4, 4, 037, 1},
        {"VC", "C2", 3, 4, 014, 024},
        {"VC", "C3", 3, 4, 013, 1},
        {"VD", "D1", 0, 1, 0, 0},
        {"VD", "D2", 1, 1, 0, 0},
        {"VD", "D3", 2, 1, 0, 0},
        {"VD", "D4", 3, 1, 0, 0},
        {"VD", "D5", 4, 2, 0, 0},
        {"VD", "D6", 6, 2, 0, 0},
        {"VD", "D7", 8, 4, 037, 1},
        {"VE", "E2", 1, 3, 0, 0},
        {"VE", "E3", 4, 4, 037, 1},
        {"VJ", "J2", 1, 4, 0, 0},
        {"VJ", "J3", 5, 4, 037, 1},
        {"VK", "K1", 0, 1, 0, 0},
        {"VK", "K2", 1, 2, 0, 0},
        {"VK", "K3", 3, 1, 0, 0},
        {"VK", "K4", 4, 2, 0, 0},
        /* the BOOLEAN behind INTEGER1, INTEGER2, INTEGER1, INTEGER2 lies in the pack
         * word the last INTEGER2 started, at byte 4: W2 PUTBI R.4B:S,17B (listing 1612B) -
         * the top bit of byte 6 */
        {"VK", "K5", 4, 4, 017, 1}};
    /* PKW03 (section 9): a negative lowest value and a highest value with more binary
     * digits - one bit more than the digits of the highest value. (-1:3) 3 bits,
     * (-100:128) 9, (-1:32768) 17; the BOOLEAN behind each lies right under it. The real
     * object of PKW03 holds these numbers (tests/bytes/MATCH). */
    static const want_component w3[] = {
        {"R00", "B00", 0, 4, 034, 3},   {"R00", "C00", 0, 4, 033, 1},
        {"R15", "B15", 0, 4, 026, 011}, {"R15", "C15", 0, 4, 025, 1},
        {"R19", "B19", 0, 4, 016, 021}, {"R19", "C19", 0, 4, 015, 1}};
    check_components("oracle", "dcl/PKW03", 500, w3, sizeof w3 / sizeof w3[0], NULL, 0);
    check_components("oracle", "be/PKR06", 500, w6, sizeof w6 / sizeof w6[0], NULL, 0);
    check_components("oracle", "be/PKR07", 500, w7, sizeof w7 / sizeof w7[0], NULL, 0);
    check_components("oracle", "dcl/PKR04", 500, w4, sizeof w4 / sizeof w4[0], NULL, 0);
}

/* ND-500, BUGS.md A19 (owner 2026-12-19: copy PLANC-500 G's width): every range with a
 * negative bound of tests/oracle/dcl PKW01 and PKW02, one record "BOOLEAN aNN, range bNN,
 * BOOLEAN cNN" each, gets the width of the measured table (section 9 of
 * docs/measurements/packed-2026-10-13.md, read from G's bit numbers) - also the ranges whose
 * values those bits cannot all hold ((-1:1) 1 bit, (-1000:1000) 10). aNN is bit 37B, bNN the
 * w bits under it, cNN the bit under those. */
static void t_packed_short_ranges_nd500(void)
{
    /* the widths of b00, b01 ... in the order of the probe's records */
    static const unsigned w01[] = {1, 1, 2, 2, 2, 2, 3, 3, 3,  3,  4, 4,  4, 7, 8,
                                   8, 8, 8, 8, 9, 9, 9, 16, 16, 2, 3, 10, 11, 3, 5};
    static const unsigned w02[] = {3, 4, 4, 5, 2, 4, 4, 4, 4,  5,  3,
                                   5, 8, 9, 7, 9, 9, 10, 16, 17, 3, 3};
    const unsigned *ws[2] = {w01, w02};
    size_t ns[2] = {sizeof w01 / sizeof w01[0], sizeof w02 / sizeof w02[0]};
    const char *probes[2] = {"dcl/PKW01", "dcl/PKW02"};
    static char names[3 * 30][2][8];
    want_component w[3 * 30];
    size_t k;
    size_t i;

    for (k = 0; k < 2; k++)
    {
        size_t n = 0;
        for (i = 0; i < ns[k]; i++)
        {
            unsigned width = ws[k][i];
            snprintf(names[n][0], sizeof names[n][0], "R%02u", (unsigned)i);
            snprintf(names[n][1], sizeof names[n][1], "A%02u", (unsigned)i);
            w[n].data = names[n][0];
            w[n].component = names[n][1];
            w[n].offset = 0;
            w[n].size = 4;
            w[n].bit_first = 037;
            w[n].bit_width = 1;
            n++;
            snprintf(names[n][0], sizeof names[n][0], "R%02u", (unsigned)i);
            snprintf(names[n][1], sizeof names[n][1], "B%02u", (unsigned)i);
            w[n].data = names[n][0];
            w[n].component = names[n][1];
            w[n].offset = 0;
            w[n].size = 4;
            w[n].bit_first = 037 - width;
            w[n].bit_width = width;
            n++;
            snprintf(names[n][0], sizeof names[n][0], "R%02u", (unsigned)i);
            snprintf(names[n][1], sizeof names[n][1], "C%02u", (unsigned)i);
            w[n].data = names[n][0];
            w[n].component = names[n][1];
            w[n].offset = 0;
            w[n].size = 4;
            w[n].bit_first = 036 - width;
            w[n].bit_width = 1;
            n++;
        }
        check_components("oracle", probes[k], 500, w, n, NULL, 0);
    }
}

/* ND-500, tests/oracle/be PKA01 (section 7): TRUE into pa(3) and pa(15) of (0:15) printed
 * the bytes 16 and 1; into pb(1), pb(7), pb(16) of (1:16) 65, 0, 128; into pd(-8), pd(-1),
 * pd(7) of (-8:7) 129 and 1. */
static void t_packed_elements_nd500(void)
{
    static const want_element e[] = {{"PA", 3, 0, 3},  {"PA", 15, 1, 7}, {"PA", 0, 0, 0},
                                     {"PB", 1, 0, 1},  {"PB", 7, 0, 7},  {"PB", 16, 2, 0},
                                     {"PD", -8, 0, 0}, {"PD", -1, 0, 7}, {"PD", 7, 1, 7}};
    check_components("oracle", "be/PKA01", 500, NULL, 0, e, sizeof e / sizeof e[0]);
}

/* ND-100, tests/oracle100/PKL1 (section 8): the pack word is 16 bits.
 *   va  TRUE, 5, -8, TRUE          printed 216 128: bits 15, 14-12, 11-8, 7
 *   vb  -8, 3, TRUE, third value   printed 128 60: 4 bits, the BYTE in bits 11-4, bit 3,
 *                                  2 bits, one bit left; the BYTES from the next word
 *   vc  four RANGE (0:255)         1 2 3 4: two to a word; the 16 bits "= c1" and "= c3"
 *                                  read 258 and 772 (the words at 0 and 2), the 32 bits
 *                                  "= c1" lie at 0
 *   vd  4095, 3, TRUE              255 240 3 128: 12 bits, the BYTE in the next word
 *   ve  1, 2, 3, TRUE, TRUE, 5     1 0 0 2 3 232
 *   vf  TRUE, 2, TRUE, 4, TRUE     128 0 0 2 128 0 0 0 0 4 128 0
 *   pa(3), pa(15) of (0:15)        16 1;   pb(1), pb(16) of (1:16)   64 0 128 0 */
static void t_packed_components_nd100(void)
{
    static const want_component w[] = {
        {"VA", "A1", 0, 2, 15, 1}, {"VA", "A2", 0, 2, 12, 3}, {"VA", "A3", 0, 2, 8, 4},
        {"VA", "A4", 0, 2, 7, 1},  {"VB", "B1", 0, 2, 12, 4}, {"VB", "B2", 0, 2, 4, 8},
        {"VB", "B3", 0, 2, 3, 1},  {"VB", "B4", 0, 2, 1, 2},  {"VB", "B5", 2, 5, 0, 0},
        {"VC", "C1", 0, 2, 8, 8},  {"VC", "C2", 0, 2, 0, 8},  {"VC", "C3", 2, 2, 8, 8},
        {"VC", "C4", 2, 2, 0, 8},  {"VC", "C5", 0, 2, 0, 0},  {"VC", "C6", 2, 2, 0, 0},
        {"VC", "C7", 0, 4, 0, 0},  {"VD", "D1", 0, 2, 4, 12}, {"VD", "D2", 2, 2, 8, 8},
        {"VD", "D3", 2, 2, 7, 1},  {"VE", "E1", 0, 2, 8, 8},  {"VE", "E2", 2, 2, 0, 0},
        {"VE", "E3", 4, 2, 8, 8},  {"VE", "E4", 4, 2, 7, 1},  {"VE", "E5", 4, 2, 6, 1},
        {"VE", "E6", 4, 2, 3, 3},  {"VF", "F1", 0, 2, 15, 1}, {"VF", "F2", 2, 2, 0, 0},
        {"VF", "F3", 4, 2, 15, 1}, {"VF", "F4", 6, 4, 0, 0},  {"VF", "F5", 10, 2, 15, 1}};
    static const want_element e[] = {
        {"PA", 3, 0, 3}, {"PA", 15, 1, 7}, {"PB", 1, 0, 1}, {"PB", 16, 2, 0}};
    check_components("oracle100", "PKL1", 100, w, sizeof w / sizeof w[0], e,
                     sizeof e / sizeof e[0]);
}

/* ND-100, tests/oracle100/PKN8 (BUGS.md A19): a negative lowest value and a highest value
 * with more binary digits get one bit more than the digits of the highest value, as on the
 * ND-500. BOOLEAN, (-1:2), BOOLEAN printed 40 0 after 2 and TRUE were stored: 3 bits at
 * 14-12, the BOOLEAN at bit 11; BOOLEAN, (-100:128), BOOLEAN printed 32 32 after 128 and
 * TRUE: 9 bits at 14-6, the BOOLEAN at bit 5 (PKN8.out, PKN4.out). */
static void t_packed_signed_ranges_nd100(void)
{
    static const want_component w[] = {{"V3", "A3", 0, 2, 15, 1}, {"V3", "B3", 0, 2, 12, 3},
                                       {"V3", "C3", 0, 2, 11, 1}, {"V4", "A4", 0, 2, 15, 1},
                                       {"V4", "B4", 0, 2, 6, 9},  {"V4", "C4", 0, 2, 5, 1}};
    check_components("oracle100", "PKN8", 100, w, sizeof w / sizeof w[0], NULL, 0);
}

/* ND-100, tests/oracle100/PKM9: rows of bits whose lowest index is no multiple of 16,
 * printed byte by byte by the program PLANC-100 F built (PKM9.out).
 *   pd(8:15), 2 bytes, 8 and 15 set          0 129
 *   pe(5:20), 4 bytes, 5, 16 and 20 set      4 0 136 0
 *   pg(17:40), 4 bytes, 17, 32 and 40 set    64 0 128 128 */
/* ND-500: where a component of a RECORD PACKED declared "= another component" lies (card
 * R8; src/planc/fe/layout.inc, rule 6). Measured on PLANC-500 G with tests/oracle/dcl PKR05 and
 * PKR08 to PKR11: 8 or 16 bits END on the last byte of the component they name - so 16
 * bits over the first byte of a record start one byte in FRONT of the record (the offset
 * is -1, the 32-bit number 37777777777B of the real object) - and 32 bits over a byte are
 * the four-byte pack word that holds the byte. The manual (RM 4541) has the two start at
 * the same place; ours copies the real compiler (owner's rule of 2026-10-13,
 * docs/be-nd500/byte-differences.md 33). */
static void t_packed_equivalence_nd500(void)
{
    static const char text[] = "MODULE m\n"
                               "TYPE uc = INTEGER RANGE (0:255)\n"
                               "TYPE us = INTEGER RANGE (0:65535)\n"
                               "TYPE ul = INTEGER RANGE (0:37777777777B)\n"
                               "TYPE eight = RECORD PACKED\n"
                               "  uc : b1, b2, b3, b4, b5, b6, b7, b8\n"
                               "  us : wa = b1\n"
                               "  us : wc = b3\n"
                               "  us : we = b5\n"
                               "  ul : la = b1\n"
                               "  ul : lc = b3\n"
                               "  ul : lf = b6\n"
                               "ENDRECORD\n"
                               "eight : v\n"
                               "ENDMODULE\n";
    /* PKR08: wa bytes -1..0, wc bytes 1..2; PKR10: we H2 := R.3B, lf W2 := R.4B;
     * PKR09: la and lc both the first word */
    static const struct
    {
        const char *name;
        uint32_t offset;
        uint32_t size;
    } want[] = {{"WA", 0xFFFFFFFFu, 2}, {"WC", 1, 2}, {"WE", 3, 2},
                {"LA", 0, 4},           {"LC", 0, 4}, {"LF", 4, 4}};
    /* PKR11: over an INTEGER4 and an INTEGER2 the narrower one is the LOW end
     * (H2 := R.2B, R.6B; BY2 := R.3B, R.7B; BY3 := R.13B; BY2 := R.11B) */
    static const want_component w11[] = {{"R", "X1", 2, 2, 0, 0}, {"R", "X2", 6, 2, 0, 0},
                                         {"R", "Y1", 3, 1, 0, 0}, {"R", "Y2", 7, 1, 0, 0},
                                         {"R", "S2", 6, 2, 0, 0}, {"R", "S1", 11, 1, 0, 0},
                                         {"R", "Z1", 9, 1, 0, 0}};
    planc_options opt;
    planc_source *src = planc_source_from_buffer("eqv", text, sizeof text - 1);
    planc_result *res;
    size_t i;

    memset(&opt, 0, sizeof opt);
    opt.target_machine = 500;
    opt.data_layout = 500;
    res = planc_analyse(src, &opt);
    CHECK(res != NULL);
    for (i = 0; res && i < sizeof want / sizeof want[0]; i++)
    {
        planc_component_info c;
        if (!planc_component_get(res, "V", want[i].name, &c) || !c.placed)
        {
            printf("    V.%s has no place\n", want[i].name);
            ptest_failed_checks++;
        }
        else if (c.offset != want[i].offset || c.size != want[i].size || c.bit_width != 0)
        {
            printf("    V.%s at %" PRId32 " size %u width %u, measured %" PRId32 " size %u\n",
                   want[i].name, (int32_t)c.offset, (unsigned)c.size, c.bit_width,
                   (int32_t)want[i].offset, (unsigned)want[i].size);
            ptest_failed_checks++;
        }
    }
    planc_free(res);
    planc_source_free(src);
    check_components("oracle", "dcl/PKR11", 500, w11, sizeof w11 / sizeof w11[0], NULL, 0);
}

/* A variant of a record that is not packed, "base RECORD PACKED ...": the base part keeps
 * the base record's layout and the variant's own components follow behind it (layout_record,
 * the comment at the variant). PLANC-500 G, tests/oracle/dcl QM11: vb (REP,1 20B) at 2264B,
 * v (REP,1 21B) at 2304B, p (REP,1 1B) at 2325B, n at 2330B - bytes 1204, 1220 (17), 1237,
 * 1240. PLANC-100 F, tests/oracle100-fe QM11 (the same source): SIZE prints 8 10 2; the
 * places are the words one after the other behind stack's 602 bytes. */
static void t_variant_of_record_keeps_base_layout(void)
{
    static const want w500[] = {{"VB", 1204, 16}, {"V", 1220, 17}, {"P", 1237, 1}, {"N", 1240, 4}};
    static const want w100[] = {{"VB", 602, 8}, {"V", 610, 10}, {"P", 620, 2}, {"N", 622, 2}};
    check_layout_on("oracle", "dcl/QM11", 500, w500, sizeof w500 / sizeof w500[0]);
    check_layout_on("oracle100-fe", "QM11", 100, w100, sizeof w100 / sizeof w100[0]);
}

/* ND-500: an empty INTEGER RANGE (lowest bound above the highest) and a VOID data-element
 * are one word of 4 bytes (layout.inc, the columns EMPTY and VOID). The places are the
 * (REP,1 ..) lines of the real PLANC-500 G listings, as bytes of the data area: QD23 VOID
 * at 2264B; QG04 VOID READ at 2264B; QD25 (5:1) at 2264B; QV02 (5:1), (300:1), (-1 : -5),
 * (200:100) at 2264B, 2270B, 2274B, 2300B, a record of (5:1) and INTEGER1 (REP,1 5B) at
 * 2304B, the INTEGER behind it at 2314B. */
static void t_empty_range_and_void_nd500(void)
{
    static const want qd23[] = {{"V1", 1204, 4}};
    static const want qg04[] = {{"V", 1204, 4}};
    static const want qd25[] = {{"R1", 1204, 4}};
    static const want qv02[] = {{"A", 1204, 4}, {"B", 1208, 4}, {"C", 1212, 4},
                                {"D", 1216, 4}, {"E", 1220, 5}, {"N", 1228, 4}};
    check_layout_on("oracle", "dcl/QD23", 500, qd23, 1);
    check_layout_on("oracle", "dcl/QG04", 500, qg04, 1);
    check_layout_on("oracle", "dcl/QD25", 500, qd25, 1);
    check_layout_on("oracle", "dcl/QV02", 500, qv02, sizeof qv02 / sizeof qv02[0]);
}

static void t_packed_elements_nd100(void)
{
    static const want_element e[] = {{"PD", 8, 1, 0},  {"PD", 15, 1, 7}, {"PE", 5, 0, 5},
                                     {"PE", 16, 2, 0}, {"PE", 20, 2, 4}, {"PG", 17, 0, 1},
                                     {"PG", 32, 2, 0}, {"PG", 40, 3, 0}};
    check_components("oracle100", "PKM9", 100, NULL, 0, e, sizeof e / sizeof e[0]);
}

/* ND-100, BYTES whose lowest index is odd (fe_bytes_pad in src/planc/fe/layout.inc): one unused
 * byte in front, so the data-element takes the words from the one with its lowest index
 * to the one with its highest. The places are the listing addresses of the real PLANC-100
 * F object of tests/oracle100/DA10 (docs/be-nd100/place-patterns.md section 1: m1 at 456,
 * b1 457, m2 462, b6 463, m3 465, c2 466, m4 475, c3 476, m5 502, b7 503, m6 506 - octal
 * words counted from 1), written here as bytes; the size is the bytes of the elements
 * and the unused byte. */
static void t_bytes_odd_lowest_index_nd100(void)
{
    static const want w[] = {{"M1", 602, 2}, {"B1", 604, 5},  {"M2", 610, 2}, {"B6", 612, 4},
                             {"M3", 616, 2}, {"C2", 618, 13}, {"M4", 632, 2}, {"C3", 634, 7},
                             {"M5", 642, 2}, {"B7", 644, 6},  {"M6", 650, 2}};
    check_layout_on("oracle100", "DA10", 100, w, sizeof w / sizeof w[0]);
}

/* A row of bits of two dimensions, "BOOLEAN ARRAY ARRAY PACKED : pm(0:2,0:9)": PLANC-500 G
 * gives it 4 bytes (SIZE(pm) prints 4, tests/oracle/be PKU11). Until 2026-12-10 ours gave
 * it the 120 bytes of an array of BOOLEAN without PACKED and compiled the program; the bit
 * code is measured but not built, so it must have no place and the lowering must refuse it
 * (docs/measurements/bit-rows-2026-12-10.md). */
/* A row of bits of two dimensions on the ND-500 layout: 4 bytes for pm(0:2,0:9), the 30 bits
 * row by row (probes tests/oracle/be PKU11, PKU25; docs/measurements/bit-rows-2026-12-10.md),
 * and it compiles. With a lowest index that is not 0 (not measured) it is refused. */
static int bit_row2_case(const char *decl, uint64_t *size)
{
    char text[256];
    planc_options opt;
    planc_source *src;
    planc_result *res;
    planc_data_info d;
    size_t i;
    size_t n;
    int lowered;

    snprintf(text, sizeof text,
             "MODULE m\nINTEGER ARRAY : stack(0:400)\n%s\n"
             "PROGRAM : main\nINISTACK stack\nTRUE =: pm(1,3)\nENDROUTINE\nENDMODULE\n",
             decl);
    src = planc_source_from_buffer("PKU25", text, strlen(text));
    memset(&opt, 0, sizeof opt);
    opt.target_machine = 500;
    opt.data_layout = 500;
    res = planc_analyse(src, &opt);
    *size = 0;
    n = planc_data_count(res);
    for (i = 0; i < n; i++)
    {
        if (planc_data_get(res, i, &d) && strcmp(d.name, "PM") == 0)
        {
            *size = d.size;
        }
    }
    lowered = planc_lower(res) != NULL;
    planc_free(res);
    planc_source_free(src);
    return lowered;
}

static void t_bit_row_two_dimensions_nd500(void)
{
    uint64_t size;
    CHECK(bit_row2_case("BOOLEAN ARRAY ARRAY PACKED : pm(0:2,0:9)", &size) == 1);
    CHECK(size == 4);
    CHECK(bit_row2_case("BOOLEAN ARRAY ARRAY PACKED : pm(1:3,0:9)", &size) == 0);
    CHECK(size != 120);
}

/* A record component named like a CONSTANT takes no word on PLANC-100 F: in FDKQ05 the record
 * of a1, k1 (CONSTANT k1 = 4 before it), c1 is 2 words and the INTEGER after it lies at word
 * 460B; in FDKQ06, the same with k2, 3 words and 461B (the BRF of both, written by the real
 * compiler: AFL 2 / AFL 3 at 456B, and c1 stored at word 1 / word 2 of the record). Bytes. */
static void t_component_named_like_constant_nd100(void)
{
    static const want a[] = {{"V", 602, 4}, {"W", 606, 2}};
    static const want b[] = {{"V", 602, 6}, {"W", 608, 2}};
    check_layout_on("oracle100-fe", "FDKQ05", 100, a, sizeof a / sizeof a[0]);
    check_layout_on("oracle100-fe", "FDKQ06", 100, b, sizeof b / sizeof b[0]);
}

const ptest_case layout_cases[] = {
    {"layout.component_named_like_a_constant_nd100", t_component_named_like_constant_nd100},
    {"layout.bit_row_two_dimensions_nd500", t_bit_row_two_dimensions_nd500},
    {"layout.simple_types_lie_where_planc500_puts_them", t_simple_types},
    {"layout.arrays_records_sets_pointers", t_composite_types},
    {"layout.packed_records_nd500", t_packed_records},
    {"layout.packed_boolean_arrays_nd500", t_packed_arrays},
    {"layout.packed_nd100", t_packed_nd100},
    {"layout.packed_signed_ranges_nd100", t_packed_signed_ranges_nd100},
    {"layout.packed_components_nd500", t_packed_components_nd500},
    {"layout.packed_short_ranges_nd500", t_packed_short_ranges_nd500},
    {"layout.packed_elements_nd500", t_packed_elements_nd500},
    {"layout.packed_equivalence_nd500", t_packed_equivalence_nd500},
    {"layout.packed_components_and_elements_nd100", t_packed_components_nd100},
    {"layout.packed_elements_nd100_lowest_index_inside_a_word", t_packed_elements_nd100},
    {"layout.bytes_with_an_odd_lowest_index_nd100", t_bytes_odd_lowest_index_nd100},
    {"layout.variant_of_record_keeps_base_layout", t_variant_of_record_keeps_base_layout},
    {"layout.empty_range_and_void_nd500", t_empty_range_and_void_nd500},
    {NULL, NULL}};
