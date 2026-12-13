/*
 * ntest.h - the whole unit-test "framework" of ndlink: a list of named cases and a few
 * checks. A failed check prints file, line and both values, and the case counts as
 * failed. The runner (test_main.c) returns non-zero if any case failed.
 *
 * Also here: a small writer for NRF groups, so that a test can say exactly which bytes
 * it feeds the loader.
 */
#ifndef NDLINK_NTEST_H
#define NDLINK_NTEST_H

#include <stddef.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "dom.h"
#include "link.h"
#include "nrf.h"

typedef void (*ntest_fn)(void);
typedef struct
{
    const char *name;
    ntest_fn fn;
} ntest_case;

extern int ntest_failed_checks; /* in the case that is running */
extern int ntest_not_run;       /* cases that said NOT RUN: a file they need was not given */

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            ntest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

/* Compare two numbers; print both in hex when they differ. */
#define CHECK_HEX(got, want)                                                                       \
    do                                                                                             \
    {                                                                                              \
        uint64_t g_ = (uint64_t)(got);                                                             \
        uint64_t w_ = (uint64_t)(want);                                                            \
        if (g_ != w_)                                                                              \
        {                                                                                          \
            printf("    %s:%d: %s = %" PRIX64 "H, want %" PRIX64 "H\n", __FILE__, __LINE__, #got,  \
                   g_, w_);                                                                        \
            ntest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

/* Compare `n` bytes; print the first place they differ. */
#define CHECK_BYTES(got, want, n)                                                                  \
    ntest_check_bytes(__FILE__, __LINE__, #got, (const uint8_t *)(got), (const uint8_t *)(want),   \
                      (size_t)(n))

/* The text must contain `part`. */
#define CHECK_CONTAINS(text, part)                                                                 \
    do                                                                                             \
    {                                                                                              \
        const char *t_ = (text), *p_ = (part);                                                     \
        if (strstr(t_, p_) == NULL)                                                                \
        {                                                                                          \
            printf("    %s:%d: \"%s\" does not contain \"%s\"\n", __FILE__, __LINE__, t_, p_);     \
            ntest_failed_checks++;                                                                 \
        }                                                                                          \
    } while (0)

void ntest_check_bytes(const char *file, int line, const char *what, const uint8_t *got,
                       const uint8_t *want, size_t n);

/* Read a whole file from the test data directory (tests/ndlink in the repository).
 * Returns the bytes (to be freed) and sets *len, or NULL. */
uint8_t *ntest_read_data(const char *name, size_t *len);
/* The same for any path. */
uint8_t *ntest_read_file(const char *path, size_t *len);

/* ---- Writing NRF groups by hand ---- */

typedef struct nrf_writer
{
    uint8_t b[8192];
    size_t n;
} nrf_writer;

void nw_reset(nrf_writer *w);
/* A group with a numeric field of `nl` bytes holding `value`. `sym` is the symbolic field
 * (NULL for a group that has none; "" for an empty one). */
void nw_group(nrf_writer *w, unsigned control, unsigned nl, uint32_t value, const char *sym);
/* LDN: a one-byte count and the raw bytes. */
void nw_ldn(nrf_writer *w, const uint8_t *bytes, unsigned count);
/* LDI of 1 to 4 bytes given as one number, most significant byte first. */
void nw_ldi(nrf_writer *w, unsigned nl, uint32_t bytes);
/* BEG with priority 0 and the given language, the form PLANC-500 writes. */
void nw_beg(nrf_writer *w, unsigned language);
/* END without a checksum. */
void nw_end(nrf_writer *w);

/* Each test file exports one table, ended by a {NULL, NULL} entry. */
extern const ntest_case nrf_cases[];
extern const ntest_case link_cases[];
extern const ntest_case aout_cases[];
extern const ntest_case emit_cases[];
extern const ntest_case dom_cases[];
extern const ntest_case linkinfo_cases[];
extern const ntest_case oracle_cases[];
extern const ntest_case lists_cases[];
extern const ntest_case nrfdump_cases[];

#endif /* NDLINK_NTEST_H */
