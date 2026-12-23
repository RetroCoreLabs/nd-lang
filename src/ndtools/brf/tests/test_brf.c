/*
 * test_brf.c - unit tests of the BRF reader and writer and of the object converter.
 *
 * The real bytes these tests compare with:
 *   hello_brf    the whole object PLANC-100 F wrote for tests/oracle100/HELLO.PLNC
 *                (2026-10-12; the same bytes as tests/brf/HELLO.BRF)
 *   quit_unit    the unit 5QUIT of the library PLANC-1BANK-F00, bytes 6608H to 6648H of
 *                that file: a unit without LONGF, so its names are 4 bytes
 *   tests/brf/   HELLO.BRF, BE02.BRF, N100A.BRF: objects PLANC-100 F wrote for the probes of
 *                the same names
 *
 * Exit status: 0 if every check held, 1 otherwise.
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout2brf.h"
#include "loadlog.h"
#include "brf.h"

static int failed, cases;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            failed++;                                                                              \
        }                                                                                          \
    } while (0)

static void check_bytes(int line, const uint8_t *got, size_t ngot, const uint8_t *want,
                        size_t nwant)
{
    size_t i;
    if (ngot != nwant)
    {
        printf("    %s:%d: %" PRIu64 " bytes, want %" PRIu64 "\n", __FILE__, line, (uint64_t)ngot,
               (uint64_t)nwant);
        failed++;
    }
    for (i = 0; i < ngot && i < nwant; i++)
    {
        if (got[i] != want[i])
        {
            printf("    %s:%d: byte %" PRIX64 "H is %02X, want %02X\n", __FILE__, line, (uint64_t)i,
                   got[i], want[i]);
            failed++;
            return;
        }
    }
}

static const uint8_t hello_brf[134] = {
    0x0f, 0x1a, 0x09, 0x01, 0x2d, 0x14, 0x00, 0x06, 0x48, 0x45, 0x4c, 0x4c, 0x4f, 0x2c, 0x20,
    0x57, 0x4f, 0x52, 0x4c, 0x44, 0x09, 0x00, 0x08, 0x0c, 0x00, 0x00, 0x00, 0x34, 0x12, 0x4e,
    0x14, 0x00, 0x03, 0xf3, 0x00, 0xba, 0x14, 0x00, 0x00, 0x02, 0x00, 0x01, 0x14, 0x00, 0x11,
    0x01, 0x2d, 0x00, 0x00, 0x00, 0x00, 0xf1, 0x01, 0x59, 0x82, 0x0c, 0x06, 0xf1, 0x02, 0xc8,
    0x69, 0x50, 0x0a, 0x34, 0x07, 0xf1, 0x0b, 0xc8, 0x69, 0x50, 0x07, 0x34, 0x0a, 0xba, 0x06,
    0xba, 0x06, 0xba, 0x06, 0x10, 0x00, 0x00, 0x35, 0x24, 0xe2, 0x54, 0x02, 0x00, 0x00, 0x02,
    0x01, 0x2e, 0x10, 0x00, 0x00, 0x35, 0x55, 0x40, 0x99, 0x10, 0x00, 0x00, 0x35, 0x15, 0x21,
    0x54, 0x10, 0x00, 0x00, 0x35, 0x45, 0x52, 0x54, 0x06, 0x01, 0x57, 0x01, 0x52, 0x14, 0x00,
    0x02, 0x41, 0x31, 0x32, 0x00, 0x06, 0x00, 0x00, 0x01, 0x3e, 0x11, 0xb9, 0xfd, 0x13};

static const uint8_t quit_unit[65] = {
    0x0f, 0x0d, 0x35, 0x45, 0x52, 0x54, 0x10, 0x31, 0x08, 0x13, 0x8b, 0x0e, 0x35,
    0x45, 0x52, 0x54, 0x01, 0xfd, 0x80, 0x01, 0xf8, 0x00, 0x01, 0x4a, 0xfd, 0x01,
    0xfa, 0x95, 0x01, 0xa7, 0xfa, 0x01, 0xf9, 0x80, 0x01, 0x47, 0xf8, 0x01, 0xcc,
    0x6c, 0x01, 0xd6, 0x84, 0x01, 0x00, 0x00, 0x06, 0x00, 0x0c, 0x00, 0x06, 0x01,
    0xd6, 0x00, 0x02, 0x00, 0x0c, 0x06, 0x00, 0x0d, 0x00, 0x08, 0x11, 0x0e, 0x30};

/* Reads every group of `in` and writes it again with the writer. */
static void rewrite(const uint8_t *in, size_t n, brf_writer *w, int *units, int *bad_sums)
{
    brf_reader r;
    brf_record rec;
    int rc;

    brf_reader_init(&r, in, n);
    brf_writer_init(w);
    *units = *bad_sums = 0;
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        uint16_t words[4096];
        size_t i;
        CHECK(rec.nwords <= 4096);
        if (rec.nwords > 4096)
        {
            return;
        }
        for (i = 0; i < rec.nwords; i++)
        {
            words[i] = (uint16_t)((rec.words[2 * i] << 8) | rec.words[2 * i + 1]);
        }
        switch (rec.control)
        {
        case BRF_BEG:
            brf_begin_unit(w, 0);
            (*units)++;
            break;
        case BRF_LONGF:
            w->longf = 1;
            brf_group(w, BRF_LONGF, NULL, 0);
            break;
        case BRF_END:
            if (!rec.checksum_ok)
            {
                (*bad_sums)++;
            }
            brf_end_unit(w);
            break;
        case BRF_EOF:
            brf_eof(w);
            break;
        case BRF_LNF:
            brf_load_words(w, words, rec.nwords);
            break;
        case BRF_MAIN:
        case BRF_LIBR:
        case BRF_ENTR:
        case BRF_REF:
            brf_group_symbol(w, rec.control, rec.name);
            break;
        default:
            brf_group(w, rec.control, words, rec.nwords);
            break;
        }
    }
    CHECK(rc == 0);
}

/* The six-bit names of the real object: MAIN is 00 00 00 34 12 4E, 5INIT 00 00 35 24 E2 54. */
static void test_names(void)
{
    static const uint8_t main6[6] = {0x00, 0x00, 0x00, 0x34, 0x12, 0x4e};
    static const uint8_t init6[6] = {0x00, 0x00, 0x35, 0x24, 0xe2, 0x54};
    static const uint8_t quit4[4] = {0x35, 0x45, 0x52, 0x54};
    uint8_t b[6];
    char name[BRF_NAME_MAX + 2];

    CHECK(brf_pack_name("MAIN", 1, b) == 0);
    check_bytes(__LINE__, b, 6, main6, 6);
    CHECK(brf_pack_name("5INIT", 1, b) == 0);
    check_bytes(__LINE__, b, 6, init6, 6);
    CHECK(brf_pack_name("5QUIT", 0, b) == 0);
    check_bytes(__LINE__, b, 4, quit4, 4);
    brf_unpack_name(init6, 1, name);
    CHECK(strcmp(name, "5INIT") == 0);
    brf_unpack_name(quit4, 0, name);
    CHECK(strcmp(name, "5QUIT") == 0);
    CHECK(brf_pack_name("ABCDEFG", 1, b) == 0);
    brf_unpack_name(b, 1, name);
    CHECK(strcmp(name, "ABCDEFG") == 0);
    CHECK(brf_pack_name("ABCDEFGH", 1, b) == -1); /* eight characters */
    CHECK(brf_pack_name("ABCDEF", 0, b) == -1);   /* six in a 4-byte field */
    CHECK(brf_pack_name("", 1, b) == -1);
    CHECK(brf_pack_name("main", 1, b) == -1); /* small letters are not in the code */
    CHECK(brf_pack_name("A@", 1, b) == -1);
}

/* The groups of the real HELLO object, one after the other. */
static void test_read_hello(void)
{
    static const struct
    {
        int control;
        unsigned clc;
        const char *name;
        unsigned w0;
    } want[] = {
        {BRF_BEG, 0, "", 0},          {BRF_LONGF, 0, "", 0},       {BRF_AFL, 0, "", 0455},
        {BRF_LNF, 0455, "", 044105},  {BRF_AFL, 0463, "", 010},    {BRF_MAIN, 0473, "MAIN", 0},
        {BRF_LNF, 0473, "", 0171400}, {BRF_LR, 0476, "", 1},       {BRF_LNF, 0477, "", 0455},
        {BRF_REF, 0520, "5INIT", 0},  {BRF_LR, 0521, "", 0},       {BRF_LR, 0522, "", 0456},
        {BRF_REF, 0523, "5UTBY", 0},  {BRF_REF, 0524, "5ERET", 0}, {BRF_REF, 0525, "5QUIT", 0},
        {BRF_AFR, 0526, "", 0527},    {BRF_LNF, 0526, "", 040461}, {BRF_AFR, 0530, "", 0},
        {BRF_END, 0530, "", 0134775}, {BRF_EOF, 0530, "", 0}};
    brf_reader r;
    brf_record rec;
    size_t i;

    brf_reader_init(&r, hello_brf, sizeof hello_brf);
    for (i = 0; i < sizeof want / sizeof want[0]; i++)
    {
        CHECK(brf_next(&r, &rec) == 1);
        CHECK(rec.control == want[i].control);
        CHECK(rec.load_address == want[i].clc);
        CHECK(strcmp(rec.name, want[i].name) == 0);
        if (rec.nwords > 0)
        {
            CHECK((unsigned)((rec.words[0] << 8) | rec.words[1]) == want[i].w0);
        }
        if (rec.control == BRF_END)
        {
            CHECK(rec.checksum_ok);
        }
    }
    CHECK(brf_next(&r, &rec) == 0);
}

/* Writing the same groups again gives the real bytes, checksum included. */
static void test_rewrite_embedded(void)
{
    brf_writer w;
    int units;
    int bad;

    rewrite(hello_brf, sizeof hello_brf, &w, &units, &bad);
    CHECK(!w.failed && units == 1 && bad == 0);
    check_bytes(__LINE__, w.data, w.len, hello_brf, sizeof hello_brf);
    free(w.data);

    rewrite(quit_unit, sizeof quit_unit, &w, &units, &bad);
    CHECK(!w.failed && units == 1 && bad == 0);
    check_bytes(__LINE__, w.data, w.len, quit_unit, sizeof quit_unit);
    free(w.data);
}

static uint8_t *read_file(const char *name, size_t *len)
{
    char path[1024];
    FILE *f;
    uint8_t *buf = (uint8_t *)malloc(1 << 16);

    snprintf(path, sizeof path, "%s/%s", BRF_TEST_DATA_DIR, name);
    f = fopen(path, "rb");
    if (f == NULL || buf == NULL)
    {
        printf("    cannot read %s\n", path);
        failed++;
        free(buf);
        if (f)
        {
            fclose(f);
        }
        return NULL;
    }
    *len = fread(buf, 1, 1 << 16, f);
    fclose(f);
    return buf;
}

static void test_rewrite_files(void)
{
    static const char *const names[] = {"HELLO.BRF", "BE02.BRF", "N100A.BRF", "TB1.BRF"};
    size_t i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
    {
        size_t n = 0;
        uint8_t *in = read_file(names[i], &n);
        brf_writer w;
        int units;
        int bad;
        if (in == NULL)
        {
            continue;
        }
        rewrite(in, n, &w, &units, &bad);
        CHECK(!w.failed && units == 1 && bad == 0);
        check_bytes(__LINE__, w.data, w.len, in, n);
        free(w.data);
        free(in);
    }
}

/* A damaged checksum is seen; data that stops inside a group is an error. */
static void test_bad_input(void)
{
    uint8_t copy[sizeof hello_brf];
    brf_reader r;
    brf_record rec;
    int rc;
    int ok = 1;

    memcpy(copy, hello_brf, sizeof copy);
    copy[8] ^= 1; /* the 'H' of HELLO */
    brf_reader_init(&r, copy, sizeof copy);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        if (rec.control == BRF_END)
        {
            ok = rec.checksum_ok;
        }
    }
    CHECK(rc == 0 && ok == 0);

    brf_reader_init(&r, hello_brf, 10); /* stops inside the LNF group */
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
        ;
    CHECK(rc == -1);

    copy[0] = 013; /* "not used" in the manual */
    brf_reader_init(&r, copy, sizeof copy);
    CHECK(brf_next(&r, &rec) == -1);
}

/* ---- the converter --------------------------------------------------------------------- */

/* Builds an nd100-as object in memory: text words with their relocation words, symbols. */
typedef struct
{
    uint8_t b[65536]; /* room for the 4097 symbols of test_convert_too_many_symbols */
    size_t n;
} obj;

static void o16(obj *o, unsigned v)
{
    o->b[o->n++] = (uint8_t)v;
    o->b[o->n++] = (uint8_t)(v >> 8);
}

static void make_obj(obj *o, const uint16_t *text, const uint16_t *rel, unsigned ntext,
                     const char *const *names, const unsigned *types, const unsigned *values,
                     unsigned nsyms, unsigned ndata)
{
    unsigned i;
    unsigned strx = 4;
    size_t len_at;

    o->n = 0;
    o16(o, 0407);
    o16(o, ntext);
    o16(o, ndata);
    o16(o, 0);
    o16(o, nsyms * 4);
    o16(o, 0);
    o16(o, 0);
    o16(o, 0);
    for (i = 0; i < ntext; i++)
    {
        o16(o, text[i]);
    }
    for (i = 0; i < ntext; i++)
    {
        o16(o, rel[i]);
    }
    for (i = 0; i < nsyms; i++)
    {
        o16(o, strx);
        o16(o, 0);
        o16(o, types[i]);
        o16(o, values[i]);
        strx += (unsigned)strlen(names[i]) + 1;
    }
    len_at = o->n;
    o16(o, strx);
    o16(o, 0);
    for (i = 0; i < nsyms; i++)
    {
        memcpy(o->b + o->n, names[i], strlen(names[i]) + 1);
        o->n += strlen(names[i]) + 1;
    }
    (void)len_at;
}

/* The last words of the HELLO program as nd100-as assembles them (the object of
 * docs/be-nd100/design.md section 3, cut down): three calls through address words, the
 * address words, and a text.
 *
 *   MAIN:  jpl i a1 ; jpl i a2 ; ldt a3
 *   a1:    .word _5INIT          REF 5INIT
 *   a2:    .word _5QUIT          REF 5QUIT
 *   a3:    .word text            LR  (5 + 1)
 *   text:  .ascii "A12"
 */
static void test_convert(void)
{
    static const uint16_t text[7] = {0135003, 0135003, 0050003, 0, 0, 5, 040461};
    /* 5: 8-bit text; 0354: undefined external, symbol 1 (1 << 4 | 014); 4: text address */
    static const uint16_t rel[7] = {5, 5, 5, (1 << 4) | 014, (2 << 4) | 014, 4, 0};
    static const char *const names[] = {"MAIN", "_5INIT", "_5QUIT", "MAIN"};
    static const unsigned types[] = {0x22, 0x20, 0x20, 0x2a};
    static const unsigned values[] = {0, 0, 0, 0};
    /* what the converter must write, group by group */
    static const uint8_t want[] = {
        017, 032,                                            /* BEG LONGF */
        014, 0x00, 0x00, 0x00, 0x34, 0x12, 0x4e,             /* MAIN "MAIN" */
        024, 0,    3,    0xba, 0x03, 0xba, 0x03, 0x50, 0x03, /* LNF 3 */
        020, 0x00, 0x00, 0x35, 0x24, 0xe2, 0x54,             /* REF 5INIT */
        020, 0x00, 0x00, 0x35, 0x45, 0x52, 0x54,             /* REF 5QUIT */
        002, 0,    6,                                        /* LR 6 */
        024, 0,    1,    0x41, 0x31                          /* LNF 1 */
    };
    obj o;
    size_t n = 0;
    char why[300] = "";
    uint8_t *brf;
    brf_reader r;
    brf_record rec;
    int rc;
    int ends = 0;

    make_obj(&o, text, rel, 7, names, types, values, 4, 0);
    brf = aout2brf(o.b, o.n, &n, why, sizeof why);
    CHECK(brf != NULL);
    if (brf == NULL)
    {
        printf("    %s\n", why);
        return;
    }
    CHECK(n == sizeof want + 4); /* + END, checksum word, EOF */
    check_bytes(__LINE__, brf, sizeof want, want, sizeof want);
    CHECK(brf[n - 1] == BRF_EOF && brf[n - 4] == BRF_END);
    brf_reader_init(&r, brf, n);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        if (rec.control == BRF_END)
        {
            ends += rec.checksum_ok;
        }
    }
    CHECK(rc == 0 && ends == 1);
    free(brf);
}

/* Several objects, one BRF file (aout2brf_units; BUGS.md B44): the shape PLANC-100 F writes
 * for a source of two modules (tests/nd100-golden/T1401.BRF): BEG .. END of the first module,
 * straight behind it BEG .. END of the second, one EOF at the end. Unit k loads as the file
 * aout2brf makes of object k alone; brf_unit_at finds each unit and no third one. A bad second
 * object is refused with its number. */
static void test_convert_two_units(void)
{
    static const uint16_t text1[2] = {0, 0};
    static const uint16_t rel1[2] = {0, 0};
    static const char *const names1[] = {"_COUNT"};
    static const unsigned types1[] = {0x22};
    static const unsigned values1[] = {0};
    static const uint16_t text2[3] = {0135003, 0, 1};
    static const uint16_t rel2[3] = {5, (1 << 4) | 014, 4};
    static const char *const names2[] = {"MAIN", "_COUNT", "MAIN"};
    static const unsigned types2[] = {0x22, 0x20, 0x2a};
    static const unsigned values2[] = {0, 0, 0};
    static obj o1;
    static obj o2;
    const uint8_t *objs[2];
    size_t lens[2];
    size_t n = 0;
    size_t n2 = 0;
    size_t at = 0;
    char why[300] = "";
    uint8_t *brf;
    uint8_t *alone;
    brf_reader r;
    brf_record rec;
    brf_image a;
    brf_image b;
    int rc;
    int begs = 0;
    int ends = 0;
    int eofs = 0;
    int last = -1;
    int end_then_beg = 0;

    make_obj(&o1, text1, rel1, 2, names1, types1, values1, 1, 0);
    make_obj(&o2, text2, rel2, 3, names2, types2, values2, 3, 0);
    objs[0] = o1.b;
    objs[1] = o2.b;
    lens[0] = o1.n;
    lens[1] = o2.n;
    brf = aout2brf_units(objs, lens, 2, &n, why, sizeof why);
    CHECK(brf != NULL);
    if (brf == NULL)
    {
        printf("    %s\n", why);
        return;
    }
    brf_reader_init(&r, brf, n);
    for (rc = brf_next(&r, &rec); rc == 1; rc = brf_next(&r, &rec))
    {
        begs += rec.control == BRF_BEG;
        ends += rec.control == BRF_END && rec.checksum_ok;
        eofs += rec.control == BRF_EOF;
        end_then_beg += last == BRF_END && rec.control == BRF_BEG;
        last = rec.control;
    }
    CHECK(rc == 0 && begs == 2 && ends == 2 && eofs == 1 && end_then_beg == 1);
    CHECK(brf[n - 1] == BRF_EOF);
    CHECK(brf_unit_at(brf, n, 0, &at) == 1 && at == 0);
    CHECK(brf_unit_at(brf, n, 2, &at) == 0);
    CHECK(brf_unit_at(brf, n, 1, &at) == 1);
    alone = aout2brf(o2.b, o2.n, &n2, why, sizeof why);
    CHECK(alone != NULL);
    memset(&a, 0, sizeof a);
    memset(&b, 0, sizeof b);
    if (alone != NULL && brf_load_image(brf + at, n - at, &a, why, sizeof why) == 0 &&
        brf_load_image(alone, n2, &b, why, sizeof why) == 0)
    {
        CHECK(brf_same_image(&a, &b, why, sizeof why));
        /* the bytes too: unit 2 is the file of object 2 alone, with nothing in front */
        CHECK(n - at == n2 && memcmp(brf + at, alone, n2) == 0);
    }
    else
    {
        printf("    %s\n", why);
        CHECK(0);
    }
    brf_free_image(&a);
    brf_free_image(&b);
    free(alone);
    free(brf);

    o2.b[0] = 0; /* not an object any more */
    brf = aout2brf_units(objs, lens, 2, &n, why, sizeof why);
    CHECK(brf == NULL && strncmp(why, "object 2 of 2: ", 15) == 0);
    free(brf);
}

/* An exported array whose index 0 is not its first word: the stab AOUT16_N_ENTRY moves
 * the entry, the converter writes SRL ; ENTR ; SRL as PLANC-100 F does, and the image
 * loader gives the entry the moved address. The numbers are those of the real object of
 * tests/oracle100 MD2: "hi10(10:12)" at the first word is SRL 177767 ; ENTR HI10 ; SRL 1,
 * "bt2(2:7)" at the fourth is SRL 3 ; ENTR BT2 ; SRL 4.
 *
 *          .globl _HI10 ; .stabs "_HI10",0xa4,0,0,-10
 *   _HI10: .word 1, 2, 3
 *          .globl _BT2 ; .stabs "_BT2",0xa4,0,0,-1
 *   _BT2:  .word 5
 */
static void test_convert_moved_entry(void)
{
    static const uint16_t text[4] = {1, 2, 3, 5};
    static const uint16_t rel[4] = {0, 0, 0, 0};
    static const char *const names[] = {"_HI10", "_HI10", "_BT2", "_BT2"};
    static const unsigned types[] = {0xa4, 0x22, 0xa4, 0x22};
    static const unsigned values[] = {0xfff6, 0, 0xffff, 3};
    static const int want_control[] = {BRF_BEG, BRF_LONGF, BRF_SRL, BRF_ENTR, BRF_SRL, BRF_LNF,
                                       BRF_SRL, BRF_ENTR,  BRF_SRL, BRF_LNF,  BRF_END};
    static const unsigned want_word[] = {0, 0, 0177767, 0, 1, 1, 3, 0, 4, 5, 0};
    obj o;
    size_t n = 0;
    size_t k = 0;
    char why[300] = "";
    uint8_t *brf;
    brf_reader r;
    brf_record rec;
    brf_image img;
    int rc;

    make_obj(&o, text, rel, 4, names, types, values, 4, 0);
    brf = aout2brf(o.b, o.n, &n, why, sizeof why);
    CHECK(brf != NULL);
    if (brf == NULL)
    {
        printf("    %s\n", why);
        return;
    }
    brf_reader_init(&r, brf, n);
    for (rc = brf_next(&r, &rec); rc == 1 && rec.control != BRF_EOF; rc = brf_next(&r, &rec))
    {
        CHECK(k < sizeof want_control / sizeof want_control[0] && rec.control == want_control[k]);
        if (k < sizeof want_control / sizeof want_control[0] &&
            (rec.control == BRF_SRL || rec.control == BRF_LNF))
        {
            CHECK(rec.nwords >= 1 &&
                  (unsigned)((rec.words[0] << 8) | rec.words[1]) == want_word[k]);
        }
        if (rec.control == BRF_ENTR)
        {
            CHECK(strcmp(rec.name, k == 3 ? "HI10" : "BT2") == 0);
        }
        k++;
    }
    CHECK(k == sizeof want_control / sizeof want_control[0]);
    CHECK(brf_load_image(brf, n, &img, why, sizeof why) == 0);
    CHECK(img.nwords == 4 && img.nentries == 2);
    if (img.nentries == 2)
    {
        CHECK(strcmp(img.entries[0].name, "HI10") == 0 && img.entries[0].address == 0xfff6);
        CHECK(strcmp(img.entries[1].name, "BT2") == 0 && img.entries[1].address == 2);
    }
    brf_free_image(&img);
    free(brf);
}

/* The real two-bank object TB1 (PLANC-100 F, $SEPARATE-DATA ON) loaded into its two areas:
 * the program area 135B words with MAIN at 21B, the data area 466B words, the first word of
 * main's 5INIT block LRD 1 (the stack), the address of the routine LRP 1, the format words
 * 044464 of the texts at data words 463B to 465B (the real listing TB1:CODE). */
static void test_load_two_bank(void)
{
    size_t n = 0;
    char why[300] = "";
    brf_image img;
    uint8_t *brf = read_file("TB1.BRF", &n);
    if (brf == NULL)
    {
        return;
    }
    CHECK(brf_load_image(brf, n, &img, why, sizeof why) == 0);
    CHECK(img.two_bank == 1);
    CHECK(img.nwords == 0135 && img.ndwords == 0466);
    if (img.nwords == 0135 && img.ndwords == 0466)
    {
        CHECK(img.words[024].kind == BRF_W_DATA && img.words[024].value == 1);
        CHECK(img.words[0133].kind == BRF_W_PROGRAM && img.words[0133].value == 1);
        CHECK(img.dwords[0463].kind == BRF_W_PLAIN && img.dwords[0463].value == 044464);
        CHECK(img.dwords[0465].value == 044464);
    }
    CHECK(img.nentries == 1 && strcmp(img.entries[0].name, "MAIN") == 0 &&
          img.entries[0].address == 021 && img.entries[0].in_data == 0);
    brf_free_image(&img);
    free(brf);
}

static void expect_refused(int line, obj *o, const char *part)
{
    size_t n = 0;
    char why[300] = "";
    uint8_t *brf = aout2brf(o->b, o->n, &n, why, sizeof why);
    if (brf != NULL || strstr(why, part) == NULL)
    {
        printf("    %s:%d: not refused with \"%s\" (got \"%s\")\n", __FILE__, line, part, why);
        failed++;
    }
    free(brf);
}

/* planc -g adds source stabs to the text: N_SO (64H) and N_SOL (84H) with the file name, and
 * one N_SLINE (44H) per statement, which nd100-as writes with the line number in the high byte
 * of the type word (line 5 is 544H, line 300 is 2C44H). The BRF file must be the one of the
 * object without them. */
static void test_convert_line_stabs(void)
{
    static const uint16_t text[3] = {1, 2, 3};
    static const uint16_t rel[3] = {0, 0, 0};
    static const char *const plain_names[] = {"_MAIN"};
    static const unsigned plain_types[] = {0x22};
    static const unsigned plain_values[] = {0};
    static const char *const g_names[] = {"f.plnc", "f.plnc", "_MAIN", "", "", ""};
    static const unsigned g_types[] = {0x64, 0x84, 0x22, 0x544, 0x2c44, 0x4c44};
    static const unsigned g_values[] = {0, 0, 0, 0, 1, 2};
    obj a;
    obj b;
    size_t na = 0;
    size_t nb = 0;
    char why[300] = "";
    uint8_t *brf_plain;
    uint8_t *brf_g;

    make_obj(&a, text, rel, 3, plain_names, plain_types, plain_values, 1, 0);
    make_obj(&b, text, rel, 3, g_names, g_types, g_values, 6, 0);
    brf_plain = aout2brf(a.b, a.n, &na, why, sizeof why);
    CHECK(brf_plain != NULL);
    brf_g = aout2brf(b.b, b.n, &nb, why, sizeof why);
    CHECK(brf_g != NULL);
    if (brf_g == NULL)
    {
        printf("    %s\n", why);
    }
    if (brf_plain != NULL && brf_g != NULL)
    {
        CHECK(na == nb && memcmp(brf_plain, brf_g, na) == 0);
    }
    free(brf_plain);
    free(brf_g);
}

/* The source map of the start of N100A as planc -g and nd100-as write it (nd100-dump -s of
 * N100A.o, docs/measurements/nd100-debug-path-2026-11-21.md section 1): MAIN at 470, line 5 at
 * 470, line 12 at 540. The line is the stab's name when that is a number (line 300 below has
 * the high byte 2CH), else the high byte of the type (the unnamed stab: line 7). With base 1241
 * every address moves by 1241. */
static void test_srcmap(void)
{
    static uint16_t text[0600];
    static uint16_t rel[0600];
    static const char *const names[] = {"N100A.PLNC", "N100A.PLNC", "_MAIN", "_MAIN", "5",
                                        "6", "", "12", "_5INIT", "300"};
    static const unsigned types[] = {0x64, 0x64, 0x22, 0x2a, 0x544, 0x644, 0x744, 0xc44, 0x20,
                                     0x2c44};
    static const unsigned values[] = {0, 0, 0470, 0, 0470, 0477, 0501, 0540, 0, 0557};
    static const char want0[] = "# Source map for nd100x DAP debugger\n"
                                "# Format: filename:line -> address\n"
                                "FUNC:MAIN -> 000470\n"
                                "N100A.PLNC:5 -> 000470\n"
                                "CODE:000470 -> 146117 134412\n"
                                "N100A.PLNC:6 -> 000477\n"
                                "CODE:000477 -> 000000 000000 000000 000000\n"
                                "N100A.PLNC:7 -> 000501\n"
                                "CODE:000501 -> 000000 000000 000000 000000\n"
                                "N100A.PLNC:12 -> 000540\n"
                                "CODE:000540 -> 044606 124003 000000 000000\n"
                                "N100A.PLNC:300 -> 000557\n"
                                "CODE:000557 -> 000000 000000 000000 000000\n";
    static const char want1241[] = "# Source map for nd100x DAP debugger\n"
                                   "# Format: filename:line -> address\n"
                                   "FUNC:MAIN -> 001731\n"
                                   "N100A.PLNC:5 -> 001731\n"
                                   "CODE:001731 -> 146117 134412\n"
                                   "N100A.PLNC:6 -> 001740\n"
                                   "CODE:001740 -> 000000 000000 000000 000000\n"
                                   "N100A.PLNC:7 -> 001742\n"
                                   "CODE:001742 -> 000000 000000 000000 000000\n"
                                   "N100A.PLNC:12 -> 002001\n"
                                   "CODE:002001 -> 044606 124003 000000 000000\n"
                                   "N100A.PLNC:300 -> 002020\n"
                                   "CODE:002020 -> 000000 000000 000000 000000\n";
    obj o;
    char why[300] = "";
    char *map;

    /* the words of the CODE lines: at line 5 two words, then a word the linker fills (a
     * reference to symbol 0) ends the line; at line 12 a jump with an 8-bit displacement against
     * the text is loaded as it is, so it stays in the line. The words do not move with the base. */
    text[0470] = 0146117;
    text[0471] = 0134412;
    rel[0472] = 014;
    text[0540] = 0044606;
    text[0541] = 0124003;
    rel[0541] = 005;
    make_obj(&o, text, rel, 0600, names, types, values, 10, 0);
    map = aout2brf_srcmap(o.b, o.n, 0, why, sizeof why);
    CHECK(map != NULL && strcmp(map, want0) == 0);
    if (map != NULL && strcmp(map, want0) != 0)
    {
        printf("%s", map);
    }
    free(map);
    map = aout2brf_srcmap(o.b, o.n, 01241, why, sizeof why);
    CHECK(map != NULL && strcmp(map, want1241) == 0);
    if (map != NULL && strcmp(map, want1241) != 0)
    {
        printf("%s", map);
    }
    free(map);
    /* not an object: refused with the converter's reason */
    map = aout2brf_srcmap((const uint8_t *)"xx", 2, 0, why, sizeof why);
    CHECK(map == NULL && strstr(why, "407B") != NULL);
}

/* The load address off the BRF-LINKER's console text: the load.log of N100A as the oracle
 * recorded it (docs/measurements/nd100-debug-path-2026-11-21.md section 2), and a second unit
 * behind it. */
static void test_load_base(void)
{
    static const char log[] = "Brl: PROGRAM-FILE \"N100A\"\r\n"
                              "Brl: LOAD N100A\r\n"
                              "FREE: P 001241-177777\r\n"
                              "Brl: LOAD N100B\r\n"
                              "FREE: P 002000-177777\r\n"
                              "Brl: LIBRARY-MODE ON\r\n"
                              "Brl: LOAD PLANC-1BANK-F00\r\n"
                              "FREE: P 004307-177777\r\n";
    unsigned base = 99;
    CHECK(brf_load_base(log, "N100A", &base) == 0 && base == 0);
    CHECK(brf_load_base(log, "N100B", &base) == 0 && base == 01241);
    CHECK(brf_load_base(log, "PLANC-1BANK-F00", &base) == 0 && base == 02000);
    CHECK(brf_load_base(log, "N100", &base) == -1);         /* the whole name only */
    CHECK(brf_load_base("FREE: P x\nBrl: LOAD A\n", "A", &base) == -1); /* unreadable FREE */
}

/* nd100-as names an undefined symbol in a relocation word by its number in 12 bits and writes
 * the wrong symbol above 4095 without a message (measured on CHATSV with the line entries of
 * planc -g); the converter refuses an object with an undefined symbol numbered 4096 or more.
 * More symbols of other kinds are taken: the line entries are never named in a relocation. */
static void test_convert_too_many_symbols(void)
{
    static const uint16_t text[1] = {0};
    static const uint16_t rel[1] = {0};
    static const char *names[4097];
    static unsigned types[4097];
    static unsigned values[4097];
    obj o;
    unsigned i;

    for (i = 0; i < 4097; i++)
    {
        names[i] = "_S";
        types[i] = 0x22;
        values[i] = 0;
    }
    /* 4096 line entries, then an undefined symbol numbered 4096: refused */
    for (i = 0; i < 4096; i++)
    {
        names[i] = "5";
        types[i] = 0x544;
    }
    names[4096] = "_EXT";
    types[4096] = 0x20;
    make_obj(&o, text, rel, 1, names, types, values, 4097, 0);
    expect_refused(__LINE__, &o, "12 bits");
    /* the undefined symbol first, then the 4096 line entries: taken */
    names[0] = "_EXT";
    types[0] = 0x20;
    names[4096] = "5";
    types[4096] = 0x544;
    make_obj(&o, text, rel, 1, names, types, values, 4097, 0);
    {
        size_t n = 0;
        char why[300] = "";
        uint8_t *b = aout2brf(o.b, o.n, &n, why, sizeof why);
        CHECK(b != NULL);
        if (b == NULL)
        {
            printf("refused: %s\n", why);
        }
        free(b);
    }
}

/* What the converter cannot carry into BRF is refused, with the reason. */
static void test_convert_refuses(void)
{
    static const uint16_t text[2] = {0, 2};
    static const char *const n1[] = {"TOOLONGNAME"};
    static const char *const n2[] = {"_EXT"};
    static const char *const n3[] = {"NOWHERE"};
    static const unsigned t_glob[] = {0x22};
    static const unsigned t_und[] = {0x20};
    static const unsigned t_main[] = {0x2a};
    static const unsigned v0[] = {0};
    static const unsigned t_moved[] = {0xa4};
    uint16_t rel[2] = {0, 0};
    obj o;

    make_obj(&o, text, rel, 2, n1, t_glob, v0, 1, 0);
    expect_refused(__LINE__, &o, "cannot be written into BRF");
    rel[1] = 014; /* _EXT + 2 */
    make_obj(&o, text, rel, 2, n2, t_und, v0, 1, 0);
    expect_refused(__LINE__, &o, "cannot carry a number");
    rel[1] = 015; /* 8-bit displacement to an external */
    make_obj(&o, text, rel, 2, n2, t_und, v0, 1, 0);
    expect_refused(__LINE__, &o, "8-bit displacement");
    rel[1] = 006; /* a data address */
    make_obj(&o, text, rel, 2, n2, t_und, v0, 1, 0);
    expect_refused(__LINE__, &o, "not handled");
    rel[1] = 0;
    /* a header that says 3 data words with none behind it: the data segment is read since
     * two-bank objects have one, so the object is too short (the refusal of a data segment
     * without the two-bank stab is the case of e2e: every one-bank probe has none) */
    make_obj(&o, text, rel, 2, n2, t_und, v0, 1, 3);
    expect_refused(__LINE__, &o, "shorter than its header");
    make_obj(&o, text, rel, 2, n3, t_main, v0, 1, 0);
    expect_refused(__LINE__, &o, "no global symbol");
    make_obj(&o, text, rel, 2, n3, t_moved, v0, 1, 0); /* a stab that moves no entry */
    expect_refused(__LINE__, &o, "moves an entry that is no global symbol");
    o.b[0] = 0;
    expect_refused(__LINE__, &o, "not an nd100-as object");
}

int main(void)
{
    static const struct
    {
        const char *name;
        void (*fn)(void);
    } tests[] = {
        {"six-bit names equal the real bytes", test_names},
        {"the groups of the real HELLO object", test_read_hello},
        {"reading and writing gives the real bytes (HELLO, unit 5QUIT)", test_rewrite_embedded},
        {"reading and writing gives the real bytes (files)", test_rewrite_files},
        {"a bad checksum, cut data and an unknown control number are seen", test_bad_input},
        {"an object from the assembler becomes the expected groups", test_convert},
        {"several objects become one BRF file, one unit each, one EOF", test_convert_two_units},
        {"a moved entry is SRL, ENTR, SRL and loads at the moved address",
         test_convert_moved_entry},
        {"the source stabs of planc -g leave the BRF file as it is", test_convert_line_stabs},
        {"the source map of the line stabs, at base 0 and moved by a base", test_srcmap},
        {"the load address of a unit off the linker's console text", test_load_base},
        {"a two-bank unit loads into a program area and a data area (TB1)", test_load_two_bank},
        {"an object with more than 4096 symbols is refused", test_convert_too_many_symbols},
        {"the converter refuses what BRF cannot carry", test_convert_refuses}};
    size_t i;
    int bad_cases = 0;
    for (i = 0; i < sizeof tests / sizeof tests[0]; i++)
    {
        int before = failed;
        tests[i].fn();
        cases++;
        printf("%s  %s\n", failed == before ? "ok  " : "FAIL", tests[i].name);
        if (failed != before)
        {
            bad_cases++;
        }
    }
    printf("%d cases, %d failed\n", cases, bad_cases);
    return bad_cases ? 1 : 0;
}
