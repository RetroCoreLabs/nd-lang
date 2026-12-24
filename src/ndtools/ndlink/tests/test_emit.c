/*
 * test_emit.c - the converter from an nd500-as object to an NRF module (emitnrf.c).
 *
 * Two kinds of proof, neither needs the real linker (the real linker is run by the ctest
 * realnrf_nd500, tools/oracle/realnrf-check.sh):
 *
 *   the bytes     the NRF module of the hand-made object rel_o (test_aout.c), group by
 *                 group, worked out by hand from nrf.h and link.c
 *   the round trip  an object loaded as an object, and the NRF module made of it loaded
 *                 as NRF, give the same domain: program, data, start address, language and
 *                 the link information. LEX22.o and TRUELEN.o (made by planc and nd500-as
 *                 on 2026-10-11) and KW01.o (2026-10-20; it has the marks of the order and
 *                 the true lengths).
 */
#include <stdlib.h>

#include "aout.h"
#include "emitnrf.h"
#include "ntest.h"

/* The hand-made object of test_aout.c. */
extern const uint8_t aout_test_rel_o[256];

/*
 * The module of rel_o, every group (nrf.h for the control bytes: control number * 8 + NL).
 * A reference to an address that is not written yet is the base of the part (the field is
 * zero) and is patched when the stream reaches the address: PMO, FMO back to the field, ADI
 * the address, then the mode the stream was in (docs/measurements/emit-nrf-2026-10-20.md).
 *
 *   BEG 0,2                           0A 00 02
 *   PMO, MSA                          68  18             planc_start is at text 0
 *   text 0: two bytes                 8A 0C C4           LDI 2
 *   text 2: data address 4            A4 00 00 00 00     ADA, base - data position 0 (patched)
 *   text 6: two bytes, then 8: 14H    8A 0C C4  A4 00 00 00 00        (patched)
 *   text 0CH: C3, then REF ext        89 C3  30 03 'ext'
 *   text 11H: 00, C3 (one run)        8A 00 C3
 *   text 13H: text address 6          9C FF FF FF F3     APA, 6 - text position 13H
 *   text 17H: 00                      89 00
 *   DMO                               70
 *   data 0: 7                         8C 00 00 00 07
 *   data 4 is reached: patch text 2   68  7C FF FF FF EA 00  94 00 00 00 04  70
 *                                     PMO, FMO -16H (text position 18H - 2), ADI 4, DMO
 *   data 4: text address 6            9C FF FF FF EE     APA, 6 - text position 18H
 *   data 8: data address 2            A4 FF FF FF FA     ADA, 2 - data position 8
 *   data 0CH: ext+8                   34 00 00 00 08 03 'ext'      REF, NL 4, add 8
 *   data 10H: ext                     30 03 'ext'
 *   data 14H is reached: patch text 8 68  7C FF FF FF F0 00  94 00 00 00 14  70
 *   data 14H: gdat, then 1            40 04 'gdat'  8C 00 00 00 01      DDF
 *   END                               10
 */
static const uint8_t rel_nrf[] = {
    0x0A, 0x00, 0x02, 0x68, 0x18, 0x8A, 0x0C, 0xC4, 0xA4, 0x00, 0x00, 0x00, 0x00, 0x8A, 0x0C, 0xC4,
    0xA4, 0x00, 0x00, 0x00, 0x00, 0x89, 0xC3, 0x30, 0x03, 'e',  'x',  't',  0x8A, 0x00, 0xC3, 0x9C,
    0xFF, 0xFF, 0xFF, 0xF3, 0x89, 0x00, 0x70, 0x8C, 0x00, 0x00, 0x00, 0x07, 0x68, 0x7C, 0xFF, 0xFF,
    0xFF, 0xEA, 0x00, 0x94, 0x00, 0x00, 0x00, 0x04, 0x70, 0x9C, 0xFF, 0xFF, 0xFF, 0xEE, 0xA4, 0xFF,
    0xFF, 0xFF, 0xFA, 0x34, 0x00, 0x00, 0x00, 0x08, 0x03, 'e',  'x',  't',  0x30, 0x03, 'e',  'x',
    't',  0x68, 0x7C, 0xFF, 0xFF, 0xFF, 0xF0, 0x00, 0x94, 0x00, 0x00, 0x00, 0x14, 0x70, 0x40, 0x04,
    'g',  'd',  'a',  't',  0x8C, 0x00, 0x00, 0x00, 0x01, 0x10};

static void groups_of_a_hand_made_object(void)
{
    uint8_t *out = NULL;
    size_t outlen = 0;
    char err[256];

    CHECK(ndl_emit_nrf(aout_test_rel_o, 256, "rel.o", NRF_LANG_PLANC, &out, &outlen, err,
                       sizeof err) == 0);
    if (out == NULL)
    {
        printf("    %s\n", err);
        return;
    }
    CHECK_HEX(outlen, sizeof rel_nrf);
    if (outlen == sizeof rel_nrf)
    {
        CHECK_BYTES(out, rel_nrf, sizeof rel_nrf);
    }
    free(out);
}

/* A run of more than 255 bytes is several LDN groups with a one-byte count (the real files
 * have no other LDN); a run of 7 or fewer is an LDI. KW01.o has 1204 zero bytes of stack. */
static void runs_are_cut_like_the_real_files(void)
{
    size_t len = 0;
    uint8_t *obj = ntest_read_data("KW01.o", &len);
    uint8_t *out = NULL;
    size_t outlen = 0;
    char err[256];
    size_t pos = 0;
    unsigned ldn = 0;
    unsigned ldn_two_byte = 0;

    CHECK(obj != NULL);
    if (obj == NULL)
    {
        return;
    }
    CHECK(ndl_emit_nrf(obj, len, "KW01.o", NRF_LANG_PLANC, &out, &outlen, err, sizeof err) == 0);
    while (out != NULL && pos < outlen)
    {
        nrf_group g;
        if (nrf_read_group(out, outlen, pos, &g) != 0)
        {
            CHECK(0);
            break;
        }
        if (g.control == NRF_LDN)
        {
            ldn++;
            ldn_two_byte += g.nl != 1;
        }
        pos += g.length;
    }
    /* the 1204 zero bytes of the stack: 4 groups of 255 and one of 184 */
    CHECK(ldn >= 5);
    CHECK_HEX(ldn_two_byte, 0);
    free(out);
    free(obj);
}

/* The domain two ways must be the same file. */
static void same_domain(const char *name, const uint8_t *obj, size_t len, int with_ext)
{
    uint8_t *nrf = NULL;
    size_t nrf_len = 0;
    char err[256];
    ndl_linker *a = ndl_create(NULL, NULL);
    ndl_linker *b = ndl_create(NULL, NULL);
    ndl_domain da;
    ndl_domain db;
    nrf_writer w;

    CHECK(ndl_emit_nrf(obj, len, name, NRF_LANG_PLANC, &nrf, &nrf_len, err, sizeof err) == 0);
    if (nrf == NULL)
    {
        printf("    %s: %s\n", name, err);
        ndl_destroy(a);
        ndl_destroy(b);
        return;
    }
    CHECK(ndl_load_aout(a, name, obj, len, NRF_LANG_PLANC) == 0);
    CHECK(ndl_load(b, name, nrf, nrf_len, NDL_LOAD) == 0);
    if (with_ext)
    {
        /* the object refers to "ext": define it in a second module to both linkers */
        nw_reset(&w);
        nw_beg(&w, NRF_LANG_PLANC);
        nw_group(&w, NRF_DEF, 0, 0, "ext");
        nw_ldi(&w, 3, 0x111213);
        nw_end(&w);
        CHECK(ndl_load(a, "ext", w.b, w.n, NDL_LOAD) == 0);
        CHECK(ndl_load(b, "ext", w.b, w.n, NDL_LOAD) == 0);
    }
    CHECK(ndl_close(a, &da) == 0);
    CHECK(ndl_close(b, &db) == 0);
    CHECK_HEX(db.program_size, da.program_size);
    CHECK_HEX(db.data_size, da.data_size);
    CHECK_HEX(db.start_address, da.start_address);
    CHECK_HEX(db.language_mask, da.language_mask);
    CHECK_HEX(db.msa_language, da.msa_language);
    CHECK_HEX(db.undefined, da.undefined);
    CHECK_HEX(db.undefined_data, da.undefined_data);
    CHECK_HEX(db.link_info_size, da.link_info_size);
    if (db.program_size == da.program_size)
    {
        CHECK_BYTES(db.program, da.program, da.program_size);
    }
    if (db.data_size == da.data_size)
    {
        CHECK_BYTES(db.data, da.data, da.data_size);
    }
    if (db.link_info_size == da.link_info_size && da.link_info != NULL && db.link_info != NULL)
    {
        CHECK_BYTES(db.link_info, da.link_info, da.link_info_size);
    }
    ndl_destroy(a);
    ndl_destroy(b);
    free(nrf);
}

static void round_trip(void)
{
    static const char *const files[] = {"LEX22.o", "TRUELEN.o", "KW01.o"};
    size_t i;

    for (i = 0; i < sizeof files / sizeof files[0]; i++)
    {
        size_t len = 0;
        uint8_t *obj = ntest_read_data(files[i], &len);
        CHECK(obj != NULL);
        if (obj != NULL)
        {
            same_domain(files[i], obj, len, 0);
            free(obj);
        }
    }
    /* the hand-made object: no marks, so the link information may differ (aorder.h), but
     * the bytes of both segments and the start address may not */
    {
        uint8_t *nrf = NULL;
        size_t nrf_len = 0;
        char err[256];
        ndl_linker *a = ndl_create(NULL, NULL);
        ndl_linker *b = ndl_create(NULL, NULL);
        ndl_domain da;
        ndl_domain db;
        nrf_writer w;

        CHECK(ndl_emit_nrf(aout_test_rel_o, 256, "rel.o", NRF_LANG_PLANC, &nrf, &nrf_len, err,
                           sizeof err) == 0);
        nw_reset(&w);
        nw_beg(&w, NRF_LANG_PLANC);
        nw_group(&w, NRF_DEF, 0, 0, "ext");
        nw_ldi(&w, 3, 0x111213);
        nw_end(&w);
        CHECK(ndl_load_aout(a, "rel.o", aout_test_rel_o, 256, NRF_LANG_PLANC) == 0);
        CHECK(ndl_load(b, "rel.o", nrf, nrf_len, NDL_LOAD) == 0);
        CHECK(ndl_load(a, "ext", w.b, w.n, NDL_LOAD) == 0);
        CHECK(ndl_load(b, "ext", w.b, w.n, NDL_LOAD) == 0);
        CHECK(ndl_close(a, &da) == 0);
        CHECK(ndl_close(b, &db) == 0);
        CHECK_HEX(db.program_size, da.program_size);
        CHECK_HEX(db.data_size, da.data_size);
        CHECK_HEX(db.start_address, da.start_address);
        if (db.program_size == da.program_size && db.data_size == da.data_size)
        {
            CHECK_BYTES(db.program, da.program, da.program_size);
            CHECK_BYTES(db.data, da.data, da.data_size);
        }
        ndl_destroy(a);
        ndl_destroy(b);
        free(nrf);
    }
}

/*
 * Two forward jumps to two DIFFERENT labels that lie at one address: PLANC-500 G patches
 * each with PMO, FMO, ADI and sets the mode again after EACH label (PMO), so two PMOs stand
 * together; jumps to ONE label share that last PMO (probe be/BE50: three jumps to one
 * ENDIF). BE45.o: planc + nd500-as of tests/oracle/be/BE45.PLNC (DO WHILE ... ENDDO straight
 * before ENDIF), made 2026-12-24 with the jump marks planc_jmpN_lL_t. Its module must be the
 * one G wrote, tests/bytes/golden/BE45.NRF, byte for byte
 * (docs/measurements/cross-compiler-gaps-2026-12-17.md, section of 2026-12-24).
 */
static void one_mode_restore_per_label(void)
{
    size_t len = 0;
    size_t glen = 0;
    uint8_t *obj = ntest_read_data("BE45.o", &len);
    uint8_t *gold = ntest_read_data("../bytes/golden/BE45.NRF", &glen);
    uint8_t *out = NULL;
    size_t outlen = 0;
    char err[256];

    CHECK(obj != NULL);
    CHECK(gold != NULL);
    if (obj != NULL && gold != NULL)
    {
        CHECK(ndl_emit_nrf(obj, len, "BE45.o", NRF_LANG_PLANC, &out, &outlen, err, sizeof err) ==
              0);
        CHECK_HEX(outlen, glen);
        if (out != NULL && outlen == glen)
        {
            CHECK_BYTES(out, gold, glen);
        }
    }
    free(out);
    free(gold);
    free(obj);
}

static void refused_objects(void)
{
    uint8_t *out = NULL;
    size_t outlen = 0;
    char err[256];
    uint8_t not_an_object[16] = {1, 2, 3};
    uint8_t with_bss[256];

    CHECK(ndl_emit_nrf(not_an_object, sizeof not_an_object, "x", NRF_LANG_PLANC, &out, &outlen, err,
                       sizeof err) != 0);
    CHECK(out == NULL);
    /* bss is refused as the loader refuses it (BUGS.md ndlink N16) */
    memcpy(with_bss, aout_test_rel_o, sizeof with_bss);
    with_bss[15] = 4; /* a_bss = 4 */
    CHECK(ndl_emit_nrf(with_bss, sizeof with_bss, "bss.o", NRF_LANG_PLANC, &out, &outlen, err,
                       sizeof err) != 0);
    CHECK(out == NULL);
    CHECK(strstr(err, "bss") != NULL);
}

const ntest_case emit_cases[] = {
    {"the groups of a hand-made object", groups_of_a_hand_made_object},
    {"runs are cut like the real files", runs_are_cut_like_the_real_files},
    {"an object and its NRF module give one domain", round_trip},
    {"one mode restore per label at one address", one_mode_restore_per_label},
    {"objects that are refused", refused_objects},
    {NULL, NULL}};
