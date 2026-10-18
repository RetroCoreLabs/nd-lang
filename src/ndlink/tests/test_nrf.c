/*
 * test_nrf.c - cutting NRF bytes into groups (nrf.c).
 *
 * LM nnnn = ND Linker manual ND-860289-2 EN, line nnnn of its Markdown copy.
 */
#include <stdlib.h>

#include "ntest.h"

/* The manual's own example, LM 8121-8133: the first LBB of a fast load vector is
 * "304B 0 0 0 0 1 0" - control 30B with NL 4, the number 0, a symbol of one NUL byte. */
static void manual_example_first_lbb(void)
{
    static const uint8_t bytes[] = {0304, 0, 0, 0, 0, 1, 0};
    nrf_group g;
    CHECK(nrf_read_group(bytes, sizeof bytes, 0, &g) == 0);
    CHECK_HEX(g.control, NRF_LBB);
    CHECK_HEX(g.nl, 4);
    CHECK_HEX(g.value, 0);
    CHECK(g.has_sym == 1);
    CHECK_HEX(g.sl, 1);
    CHECK_HEX(g.sym[0], 0);
    CHECK_HEX(g.length, 7);
}

/* The first bytes of the real TRAP2.NRF: BEG with priority 0 and language 2 (PLANC),
 * 0AH 00H 02H: the control byte 00001 010 is BEG with NL 2 (nrf.h, enum nrf_control_byte),
 * then its two numeric bytes. 70H = 01110 000 is DMO with NL 0. 84H = 10000 100 is REP with
 * NL 4, and its numeric bytes 00 00 03 24 are the count 324H. */
static void real_file_first_groups(void)
{
    static const uint8_t bytes[] = {0x0A, 0x00, 0x02, 0x70, 0x84, 0x00, 0x00, 0x03, 0x24};
    nrf_group g;
    CHECK(nrf_read_group(bytes, sizeof bytes, 0, &g) == 0);
    CHECK_HEX(g.control, NRF_BEG);
    CHECK_HEX(g.nl, 2);
    CHECK_HEX(g.num[1], NRF_LANG_PLANC);
    CHECK_HEX(g.length, 3);
    CHECK(nrf_read_group(bytes, sizeof bytes, 3, &g) == 0);
    CHECK_HEX(g.control, NRF_DMO);
    CHECK_HEX(g.length, 1);
    CHECK(nrf_read_group(bytes, sizeof bytes, 4, &g) == 0);
    CHECK_HEX(g.control, NRF_REP);
    CHECK_HEX(g.value, 0x324);
}

/* "The bytes are signed using 2's complement form" (LM 8115). */
static void numeric_field_is_signed(void)
{
    /* ADA with FF FF FC C8, as in TRAP2.NRF at 28H: -338H. */
    static const uint8_t ada[] = {0xA4, 0xFF, 0xFF, 0xFC, 0xC8};
    /* One byte FF is -1; one byte 7F is 127. */
    static const uint8_t neg1[] = {NRF_CONTROL_BYTE(NRF_AJS, 1), 0xFF};
    static const uint8_t pos[] = {NRF_CONTROL_BYTE(NRF_AJS, 1), 0x7F};
    /* Seven bytes: the longest numeric field. */
    static const uint8_t seven[] = {NRF_CONTROL_BYTE(NRF_LDI, 7), 0x80, 0, 0, 0, 0, 0, 1};
    nrf_group g;

    CHECK(nrf_read_group(ada, sizeof ada, 0, &g) == 0);
    CHECK_HEX(g.control, NRF_ADA);
    CHECK(g.value == -0x338);
    CHECK(g.uvalue == 0xFFFFFCC8u);

    CHECK(nrf_read_group(neg1, sizeof neg1, 0, &g) == 0);
    CHECK(g.value == -1);
    CHECK(nrf_read_group(pos, sizeof pos, 0, &g) == 0);
    CHECK(g.value == 127);

    CHECK(nrf_read_group(seven, sizeof seven, 0, &g) == 0);
    CHECK(g.value < 0);
    CHECK_HEX(g.length, 8);
}

/* A group with a symbolic field: REF "#UTBY" as in TRAP2.NRF at 5AH. */
static void symbolic_field(void)
{
    static const uint8_t bytes[] = {0x30, 5, '#', 'U', 'T', 'B', 'Y'};
    nrf_group g;
    CHECK(nrf_read_group(bytes, sizeof bytes, 0, &g) == 0);
    CHECK_HEX(g.control, NRF_REF);
    CHECK_HEX(g.nl, 0);
    CHECK_HEX(g.sl, 5);
    CHECK(memcmp(g.sym, "#UTBY", 5) == 0);
    CHECK_HEX(g.length, 7);
}

/* Which groups have a symbolic field: the ones marked (S) in LM 8241-8398. */
static void which_groups_have_a_symbol(void)
{
    CHECK(nrf_has_symbol(NRF_LIB));
    CHECK(nrf_has_symbol(NRF_DEF));
    CHECK(nrf_has_symbol(NRF_REF));
    CHECK(nrf_has_symbol(NRF_LRF));
    CHECK(nrf_has_symbol(NRF_DDF));
    CHECK(nrf_has_symbol(NRF_DRF));
    CHECK(nrf_has_symbol(NRF_RMV));
    CHECK(nrf_has_symbol(NRF_SLA));
    CHECK(nrf_has_symbol(NRF_FMO));
    CHECK(nrf_has_symbol(NRF_LBB));
    CHECK(nrf_has_symbol(NRF_MSG));
    /* AJS has none: the real PLANC-LIB-F00 has "60 04" (AJS, NL 1, 4) at 38DCH followed
     * directly by the next group. */
    CHECK(!nrf_has_symbol(NRF_AJS));
    CHECK(!nrf_has_symbol(NRF_BEG));
    CHECK(!nrf_has_symbol(NRF_END));
    CHECK(!nrf_has_symbol(NRF_LDI));
    CHECK(!nrf_has_symbol(NRF_LDN));
    CHECK(!nrf_has_symbol(NRF_MIS));
}

/* LDN: the numeric field is a count and the raw bytes follow (LM 8417-8419). From
 * TRAP2.NRF at 262H: DMO, then LDN 0CH "AL9OVERFLOW ", then PMO. */
static void ldn_takes_raw_bytes(void)
{
    static const uint8_t bytes[] = {0xD9, 0x0C, 'A', 'L', '9', 'O', 'V', 'E',
                                    'R',  'F',  'L', 'O', 'W', ' ', 0x68};
    nrf_group g;
    CHECK(nrf_read_group(bytes, sizeof bytes, 0, &g) == 0);
    CHECK_HEX(g.control, NRF_LDN);
    CHECK_HEX(g.nraw, 12);
    CHECK(memcmp(g.raw, "AL9OVERFLOW ", 12) == 0);
    CHECK_HEX(g.length, 14);
    /* The group after it is found at the right place. */
    CHECK(nrf_read_group(bytes, sizeof bytes, 14, &g) == 0);
    CHECK_HEX(g.control, NRF_PMO);
}

/* A group that runs past the end of the file is refused, wherever it is cut. */
static void cut_short_groups_are_refused(void)
{
    static const uint8_t num[] = {(NRF_LDI << 3) | 4, 1, 2};
    static const uint8_t sym[] = {(NRF_REF << 3) | 0, 5, 'A', 'B'};
    static const uint8_t nosl[] = {(NRF_REF << 3) | 0};
    static const uint8_t raw[] = {(NRF_LDN << 3) | 1, 4, 1, 2};
    nrf_group g;
    CHECK(nrf_read_group(num, sizeof num, 0, &g) == -1);
    CHECK(nrf_read_group(sym, sizeof sym, 0, &g) == -1);
    CHECK(nrf_read_group(nosl, sizeof nosl, 0, &g) == -1);
    CHECK(nrf_read_group(raw, sizeof raw, 0, &g) == -1);
    CHECK(nrf_read_group(raw, sizeof raw, sizeof raw, &g) == -1);
}

static void names(void)
{
    CHECK(strcmp(nrf_control_name(NRF_BEG), "BEG") == 0);
    CHECK(strcmp(nrf_control_name(NRF_DDF), "DDF") == 0);
    CHECK(strcmp(nrf_control_name(NRF_LDN), "LDN") == 0);
    CHECK(strcmp(nrf_control_name(037), "IL4") == 0);
    CHECK(strcmp(nrf_language_name(NRF_LANG_PLANC), "PLANC") == 0);
    CHECK(strcmp(nrf_language_name(NRF_LANG_BASIC), "BASIC") == 0);
    CHECK(strcmp(nrf_language_name(10), "?") == 0);
}

/*
 * The real TRAP2.NRF from PLANC-500 G, cut into groups from the first byte to the last.
 * The numbers of groups of each kind are the ones nrfdump.py (nd500x tools) prints for the
 * same file. The file is 1235 bytes and ends with its END group; there is no EOF group.
 */
static void real_trap2_nrf_group_counts(void)
{
    size_t len = 0;
    size_t pos = 0;
    uint8_t *buf = ntest_read_data("TRAP2.NRF", &len);
    unsigned count[32];
    unsigned total = 0;
    nrf_group g;

    CHECK(buf != NULL);
    if (buf == NULL)
    {
        return;
    }
    CHECK_HEX(len, 1235);
    memset(count, 0, sizeof count);
    memset(&g, 0, sizeof g);
    while (pos < len)
    {
        if (nrf_read_group(buf, len, pos, &g) != 0)
        {
            break; /* a group cut short: the check on pos below fails */
        }
        count[g.control]++;
        total++;
        pos += g.length;
    }
    CHECK_HEX(pos, len);
    CHECK_HEX(g.control, NRF_END); /* the last group */
    CHECK_HEX(g.nl, 0);            /* and it has no checksum */
    CHECK_HEX(count[NRF_BEG], 1);
    CHECK_HEX(count[NRF_END], 1);
    CHECK_HEX(count[NRF_MSA], 1);
    CHECK_HEX(count[NRF_DMO], 22);
    CHECK_HEX(count[NRF_PMO], 21);
    CHECK_HEX(count[NRF_REP], 6);
    CHECK_HEX(count[NRF_LDI], 45);
    CHECK_HEX(count[NRF_LDN], 31);
    CHECK_HEX(count[NRF_ADA], 56);
    CHECK_HEX(count[NRF_REF], 11);
    CHECK_HEX(count[NRF_FMO], 20);
    CHECK_HEX(count[NRF_ADI], 20);
    CHECK_HEX(total, 235);
    free(buf);
}

const ntest_case nrf_cases[] = {{"manual example: first LBB of a vector", manual_example_first_lbb},
                                {"first groups of a real file", real_file_first_groups},
                                {"numeric field is signed", numeric_field_is_signed},
                                {"symbolic field", symbolic_field},
                                {"which groups have a symbol", which_groups_have_a_symbol},
                                {"LDN takes raw bytes", ldn_takes_raw_bytes},
                                {"cut short groups are refused", cut_short_groups_are_refused},
                                {"names", names},
                                {"real TRAP2.NRF group counts", real_trap2_nrf_group_counts},
                                {NULL, NULL}};
