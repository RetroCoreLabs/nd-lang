/*
 * test_nrfout.c - unit tests of the NRF writer (nrfout.h). Each case writes groups and
 * compares the bytes with the bytes worked out by hand from nrf.h (control byte = control
 * number * 8 + NL), and reads them back with nrf_read_group.
 *
 * Exit status: 0 all cases passed, 1 a case failed.
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nrf.h"
#include "nrfout.h"

static int failed_checks = 0;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            failed_checks++;                                                                       \
        }                                                                                          \
    } while (0)

/* The stream must hold exactly `want`. */
static void check_stream(int line, const nrf_out *o, const uint8_t *want, size_t n)
{
    size_t i;
    if (o->len != n)
    {
        printf("    line %d: %zu bytes written, want %zu\n", line, o->len, n);
        failed_checks++;
        return;
    }
    for (i = 0; i < n; i++)
    {
        if (o->buf[i] != want[i])
        {
            printf("    line %d: byte %zu is %02X, want %02X\n", line, i, o->buf[i], want[i]);
            failed_checks++;
            return;
        }
    }
}
#define CHECK_STREAM(o, want) check_stream(__LINE__, (o), (want), sizeof(want))

/* BEG, DMO, a load of 3 and of 9 bytes, END. */
static void test_module(void)
{
    static const uint8_t three[3] = {1, 2, 3};
    static const uint8_t nine[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    static const uint8_t want[] = {
        0x0A, 0x00, 0x02,                         /* BEG NL 2: priority 0, PLANC     */
        0x70,                                     /* DMO                             */
        0x8B, 1, 2, 3,                            /* LDI NL 3                        */
        0xD9, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9,       /* LDN count 9                     */
        0x10                                      /* END NL 0                        */
    };
    nrf_out o;
    nrf_out_init(&o);
    CHECK(nrf_out_beg(&o, NRF_LANG_PLANC) == NRF_OUT_OK);
    CHECK(o.mode == NRF_MODE_NONE);
    CHECK(nrf_out_mode(&o, NRF_MODE_DATA) == NRF_OUT_OK);
    CHECK(nrf_out_mode(&o, NRF_MODE_DATA) == NRF_OUT_OK); /* already there: nothing */
    CHECK(o.mode == NRF_MODE_DATA);
    CHECK(nrf_out_load(&o, three, 3) == NRF_OUT_OK);
    CHECK(nrf_out_load(&o, nine, 9) == NRF_OUT_OK);
    CHECK(nrf_out_end(&o) == NRF_OUT_OK);
    CHECK_STREAM(&o, want);
    nrf_out_free(&o);
}

/* Symbolic groups: the name is any byte; FMO with no name has SL 0; a name on a group
 * without a symbolic field is refused. */
static void test_symbols(void)
{
    static const uint8_t name[2] = {'+', '!'};
    static const uint8_t want[] = {
        0x28, 2, '+', '!',              /* DEF NL 0 "+!"         */
        0x7C, 0xFF, 0xFF, 0xFF, 0xF8, 0, /* FMO NL 4 -8, SL 0     */
        0x91, 0x10                      /* ADI NL 1 16           */
    };
    nrf_out o;
    nrf_out_init(&o);
    CHECK(nrf_out_group(&o, NRF_DEF, 0, 0, name, 2) == NRF_OUT_OK);
    CHECK(nrf_out_group(&o, NRF_FMO, 4, -8, NULL, 0) == NRF_OUT_OK);
    CHECK(nrf_out_group(&o, NRF_ADI, 1, 16, NULL, 0) == NRF_OUT_OK);
    CHECK(nrf_out_group(&o, NRF_ADI, 1, 16, name, 2) == NRF_OUT_BAD_GROUP);
    CHECK_STREAM(&o, want);
    nrf_out_free(&o);
}

/* REP: NL 1 up to 127, NL 4 from 128, then LDI of one zero byte. */
static void test_storage(void)
{
    static const uint8_t want[] = {
        0x81, 127, 0x89, 0,            /* REP NL 1 127, LDI 1 0 */
        0x84, 0, 0, 0, 128, 0x89, 0    /* REP NL 4 128, LDI 1 0 */
    };
    nrf_out o;
    nrf_out_init(&o);
    CHECK(nrf_out_storage(&o, 127) == NRF_OUT_OK);
    CHECK(nrf_out_storage(&o, 128) == NRF_OUT_OK);
    CHECK(nrf_out_storage(&o, 0) == NRF_OUT_BAD_GROUP);
    CHECK_STREAM(&o, want);
    nrf_out_free(&o);
}

/* What does not fit is refused and writes nothing. */
static void test_refused(void)
{
    static const uint8_t b[256] = {0};
    nrf_out o;
    nrf_out_init(&o);
    CHECK(nrf_out_load(&o, b, 0) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_load(&o, b, 256) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_group(&o, NRF_LDI, 8, 0, NULL, 0) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_group(&o, NRF_LDI, 1, 256, NULL, 0) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_group(&o, NRF_LDI, 1, -129, NULL, 0) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_beg(&o, 10) == NRF_OUT_BAD_GROUP);
    CHECK(nrf_out_mode(&o, 2) == NRF_OUT_BAD_GROUP);
    CHECK(o.len == 0);
    nrf_out_free(&o);
}

/* What the writer writes, the reader reads back. */
static void test_read_back(void)
{
    static const uint8_t name[3] = {'#', 'U', 'T'};
    nrf_group g;
    size_t len;
    uint8_t *buf;
    nrf_out o;
    nrf_out_init(&o);
    CHECK(nrf_out_group(&o, NRF_REF, 4, -2, name, 3) == NRF_OUT_OK);
    buf = nrf_out_take(&o, &len);
    CHECK(o.len == 0 && o.buf == NULL);
    CHECK(buf != NULL && nrf_read_group(buf, len, 0, &g) == 0);
    if (buf != NULL)
    {
        CHECK(g.control == NRF_REF && g.nl == 4 && g.value == -2 && g.sl == 3);
        CHECK(g.length == len && memcmp(g.sym, name, 3) == 0);
    }
    free(buf);
}

/* A library module, as PLANC-500 G wrote it for EXPORT xb, xr, xa under $LIBRARY-MODE ON
 * (measured 2026-12-23, first 16 bytes of its NRF: 0a 00 02 70 20 02 58 42 20 02 58 52 20
 * 02 58 41); and CMD11's first module (0a 00 02 70 20 06 "SHARED"). */
static void test_library(void)
{
    static const uint8_t want_qwx[] = {0x0A, 0x00, 0x02, 0x70, 0x20, 0x02, 'X', 'B',
                                       0x20, 0x02, 'X',  'R',  0x20, 0x02, 'X', 'A'};
    static const uint8_t want_cmd11[] = {0x0A, 0x00, 0x02, 0x70, 0x20, 0x06,
                                         'S',  'H',  'A',  'R',  'E',  'D'};
    static const uint8_t xb[2] = {'X', 'B'}, xr[2] = {'X', 'R'}, xa[2] = {'X', 'A'};
    static const uint8_t shared[6] = {'S', 'H', 'A', 'R', 'E', 'D'};
    const uint8_t *names[3];
    unsigned lens[3] = {2, 2, 2};
    nrf_out o;

    names[0] = xb;
    names[1] = xr;
    names[2] = xa;
    nrf_out_init(&o);
    CHECK(nrf_out_beg_library(&o, NRF_LANG_PLANC, names, lens, 3) == NRF_OUT_OK);
    CHECK(o.mode == NRF_MODE_DATA);
    CHECK_STREAM(&o, want_qwx);
    nrf_out_free(&o);

    names[0] = shared;
    lens[0] = 6;
    nrf_out_init(&o);
    CHECK(nrf_out_beg_library(&o, NRF_LANG_PLANC, names, lens, 1) == NRF_OUT_OK);
    CHECK_STREAM(&o, want_cmd11);
    nrf_out_free(&o);

    /* A name of length 0 is refused, and nothing is written. */
    lens[0] = 0;
    nrf_out_init(&o);
    CHECK(nrf_out_beg_library(&o, NRF_LANG_PLANC, names, lens, 1) == NRF_OUT_BAD_GROUP);
    CHECK(o.len == 0);
    nrf_out_free(&o);
}

typedef struct
{
    const char *name;
    void (*fn)(void);
} test_case;

static const test_case cases[] = {
    {"module", test_module},       {"symbols", test_symbols}, {"storage", test_storage},
    {"refused", test_refused},     {"read back", test_read_back}, {"library", test_library},
    {NULL, NULL}};

int main(int argc, char **argv)
{
    int failed = 0;
    int run = 0;
    int i;
    for (i = 0; cases[i].name != NULL; i++)
    {
        if (argc > 1 && strstr(cases[i].name, argv[1]) == NULL)
        {
            continue;
        }
        failed_checks = 0;
        cases[i].fn();
        run++;
        if (failed_checks != 0)
        {
            printf("FAILED  %s\n", cases[i].name);
            failed++;
        }
    }
    printf("ndnrf: %d cases, %d failed\n", run, failed);
    return failed != 0 ? 1 : 0;
}
