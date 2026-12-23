/*
 * test_main.c - runs the unit tests of ndlink.
 *
 *     ndlink_unit_tests            the cases that need only files in this repository
 *     ndlink_unit_tests --oracle   the cases that link against the real PLANC library
 *
 * The second form needs the environment variable NDLINK_PLANC_LIB to hold the path of the
 * real PLANC-LIB.NRF (it is not in this repository). If it is not set, the program says so
 * and exits with 77, which ctest reports as "Skipped" - the cases were NOT run and are not
 * counted as passed.
 *
 * Exit status: 0 all cases passed, 1 a case failed, 77 not run.
 */
#include <stdlib.h>

#include "ntest.h"
#include "nrfout.h"

int ntest_failed_checks = 0;
int ntest_not_run = 0;

#define NOT_RUN 77

void ntest_check_bytes(const char *file, int line, const char *what, const uint8_t *got,
                       const uint8_t *want, size_t n)
{
    size_t i;
    for (i = 0; i < n; i++)
    {
        if (got[i] != want[i])
        {
            printf("    %s:%d: %s: byte %" PRIX64 "H is %02X, want %02X\n", file, line, what,
                   (uint64_t)i, got[i], want[i]);
            ntest_failed_checks++;
            return;
        }
    }
}

uint8_t *ntest_read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long size;

    if (f == NULL)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    buf = (uint8_t *)malloc(size > 0 ? (size_t)size : 1);
    if (buf == NULL || fread(buf, 1, (size_t)size, f) != (size_t)size)
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *len = (size_t)size;
    return buf;
}

uint8_t *ntest_read_data(const char *name, size_t *len)
{
    char path[1024];
    /* NDLINK_TEST_DATA_DIR comes from the build (src/ndtools/ndlink/CMakeLists.txt). */
    snprintf(path, sizeof path, "%s/%s", NDLINK_TEST_DATA_DIR, name);
    return ntest_read_file(path, len);
}

/* ---- The NRF writer ---- */

void nw_reset(nrf_writer *w)
{
    w->n = 0;
}

static void nw_byte(nrf_writer *w, unsigned b)
{
    if (w->n < sizeof w->b)
    {
        w->b[w->n++] = (uint8_t)b;
    }
}

void nw_group(nrf_writer *w, unsigned control, unsigned nl, uint32_t value, const char *sym)
{
    /* Through the one NRF encoder (src/ndtools/nrf/nrfout.h). A test may give a name to a
     * group that has no symbolic field (a broken group for the reader), so the symbolic
     * field is written when a name is given, not when the control number has one. */
    uint8_t head[NRF_GROUP_HEAD_MAX];
    size_t len = sym != NULL ? strlen(sym) : 0;
    size_t n = nrf_encode_group(head, control, nl, (int64_t)value, (const uint8_t *)sym,
                                (unsigned)len, sym != NULL);
    size_t i;
    for (i = 0; i < n; i++)
    {
        nw_byte(w, head[i]);
    }
}

void nw_ldn(nrf_writer *w, const uint8_t *bytes, unsigned count)
{
    unsigned i;
    nw_group(w, NRF_LDN, 1, count, NULL);
    for (i = 0; i < count; i++)
    {
        nw_byte(w, bytes[i]);
    }
}

void nw_ldi(nrf_writer *w, unsigned nl, uint32_t bytes)
{
    nw_group(w, NRF_LDI, nl, bytes, NULL);
}

void nw_beg(nrf_writer *w, unsigned language)
{
    nw_group(w, NRF_BEG, 2, language, NULL);
}

void nw_end(nrf_writer *w)
{
    nw_group(w, NRF_END, 0, 0, NULL);
}

/* ---- The runner ---- */

static int run_table(const char *title, const ntest_case *cases, int *run)
{
    int failed = 0;
    int i;
    for (i = 0; cases[i].name != NULL; i++)
    {
        ntest_failed_checks = 0;
        cases[i].fn();
        (*run)++;
        if (ntest_failed_checks != 0)
        {
            printf("FAILED  %s: %s\n", title, cases[i].name);
            failed++;
        }
    }
    return failed;
}

int main(int argc, char **argv)
{
    int failed = 0;
    int run = 0;

    if (argc > 1 && strcmp(argv[1], "--oracle") == 0)
    {
        if (getenv("NDLINK_PLANC_LIB") == NULL)
        {
            printf("NOT RUN: the oracle cases link against the real PLANC library.\n"
                   "Set the environment variable NDLINK_PLANC_LIB to the path of\n"
                   "PLANC-LIB.NRF and run again. Nothing was tested.\n");
            return NOT_RUN;
        }
        failed += run_table("oracle", oracle_cases, &run);
    }
    else
    {
        failed += run_table("nrf", nrf_cases, &run);
        failed += run_table("link", link_cases, &run);
        failed += run_table("aout", aout_cases, &run);
        failed += run_table("emit", emit_cases, &run);
        failed += run_table("dom", dom_cases, &run);
        failed += run_table("link information", linkinfo_cases, &run);
        failed += run_table("lists", lists_cases, &run);
        failed += run_table("nrfdump", nrfdump_cases, &run);
    }
    printf("%d cases run, %d failed", run, failed);
    if (ntest_not_run != 0)
    {
        printf(", %d NOT RUN", ntest_not_run);
    }
    printf("\n");
    if (failed != 0)
    {
        return 1;
    }
    /* A case that could not run is not a pass: the status ctest shows as "Skipped". */
    return ntest_not_run != 0 ? NOT_RUN : 0;
}
