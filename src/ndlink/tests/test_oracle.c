/*
 * test_oracle.c - ndlink against the real ND Linker B01, whole files.
 *
 * For each program below, tests/ndlink holds the object file PLANC-500 G made (X.NRF) and
 * the domain the real linker made from it and the real PLANC library (X.DOM); both come
 * from tools/oracle/planc500-oracle.sh. The case links X.NRF with ndlink against the same
 * library and compares the result with X.DOM.
 *
 * The library is not in this repository. Its path comes from the environment variable
 * NDLINK_PLANC_LIB; test_main.c does not run these cases without it, and says so.
 * The real link used (SYSTEM)PLANC-LIB, which is PLANC-LIB-F00 (the library prints that
 * name when loaded; link.log of the oracle run shows it).
 *
 *   TRAP2   a plain PLANC program: output of strings and integers.
 *   LEX46   output of a REAL: pulls in library modules written in assembly, with
 *           checksums, SLA, AJS and RMV groups; the language mask gets the assembly bit.
 */
#include <stdlib.h>

#include "ntest.h"

/* Link `name`.NRF against the library and return the bytes of the domain file ndlink
 * writes (to be freed), or NULL after printing why. */
static uint8_t *link_program(const char *name, size_t *len)
{
    char        file[64];
    size_t      nrf_len = 0, lib_len = 0;
    uint8_t    *nrf, *lib, *out = NULL;
    ndl_linker *l;
    ndl_domain  d;
    FILE       *f;

    snprintf(file, sizeof file, "%s.NRF", name);
    nrf = ntest_read_data(file, &nrf_len);
    lib = ntest_read_file(getenv("NDLINK_PLANC_LIB"), &lib_len);
    if (nrf == NULL || lib == NULL) {
        printf("    cannot read %s\n", nrf == NULL ? file : "the file NDLINK_PLANC_LIB names");
        free(nrf);
        free(lib);
        return NULL;
    }
    l = ndl_create(NULL, NULL);
    if (ndl_load(l, file, nrf, nrf_len, NDL_LOAD) != 0 ||
        ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) != 0 ||
        ndl_close(l, &d) != 0) {
        printf("    link failed: %s\n", ndl_error(l));
    } else if ((f = tmpfile()) != NULL) {
        if (dom_write(f, &d) == 0) {
            size_t size = dom_file_size(&d);
            out = (uint8_t *)malloc(size);
            rewind(f);
            if (out != NULL && fread(out, 1, size, f) == size) {
                *len = size;
            } else {
                printf("    cannot read the domain file back\n");
                free(out);
                out = NULL;
            }
        }
        fclose(f);
    }
    ndl_destroy(l);
    free(nrf);
    free(lib);
    return out;
}

/* Count the bytes in [from, to) that differ; print the first few. */
static unsigned long differences(const uint8_t *ours, const uint8_t *real,
                                 size_t from, size_t to)
{
    unsigned long n = 0;
    size_t        i;
    for (i = from; i < to; i++) {
        if (ours[i] != real[i]) {
            if (n < 5)
                printf("    byte %lXH is %02X, the real linker wrote %02X\n",
                       (unsigned long)i, ours[i], real[i]);
            n++;
        }
    }
    return n;
}

/* Everything except the link information: the header, the debug area, the program
 * segment, the data segment with the trap area, and the length of the file. */
static void all_but_link_information(const char *name)
{
    char     file[64];
    size_t   len = 0, real_len = 0;
    uint8_t *ours = link_program(name, &len);
    uint8_t *real;

    snprintf(file, sizeof file, "%s.DOM", name);
    real = ntest_read_data(file, &real_len);
    CHECK(ours != NULL);
    CHECK(real != NULL);
    if (ours != NULL && real != NULL) {
        CHECK_HEX(len, real_len);
        if (len == real_len) {
            CHECK_HEX(differences(ours, real, 0, DOM_OFF_LINK_SZ), 0);
            CHECK_HEX(differences(ours, real, DOM_OFF_LINK_SZ + 4, DOM_LINK_AT), 0);
            CHECK_HEX(differences(ours, real, DOM_PROGRAM_AT, len), 0);
        }
    }
    free(ours);
    free(real);
}

/*
 * NOT DONE - these cases fail, and are meant to: BUGS.md "ndlink N14".
 * The link information: its size in the header and the area from 202000H to 402000H.
 */
static void link_information(const char *name)
{
    char     file[64];
    size_t   len = 0, real_len = 0;
    uint8_t *ours = link_program(name, &len);
    uint8_t *real;

    snprintf(file, sizeof file, "%s.DOM", name);
    real = ntest_read_data(file, &real_len);
    CHECK(ours != NULL);
    CHECK(real != NULL);
    if (ours != NULL && real != NULL && len == real_len) {
        printf("    link information is not written yet: BUGS.md, ndlink N14\n");
        CHECK_HEX(differences(ours, real, DOM_OFF_LINK_SZ, DOM_OFF_LINK_SZ + 4), 0);
        CHECK_HEX(differences(ours, real, DOM_LINK_AT, DOM_PROGRAM_AT), 0);
    }
    free(ours);
    free(real);
}

static void trap2_all_but_link_information(void) { all_but_link_information("TRAP2"); }
static void lex46_all_but_link_information(void) { all_but_link_information("LEX46"); }
static void trap2_link_information(void)         { link_information("TRAP2"); }
static void lex46_link_information(void)         { link_information("LEX46"); }

const ntest_case oracle_cases[] = {
    { "TRAP2: same as the real domain outside the link information",
      trap2_all_but_link_information },
    { "LEX46: same as the real domain outside the link information",
      lex46_all_but_link_information },
    { "TRAP2: link information (BUGS.md ndlink N14)", trap2_link_information },
    { "LEX46: link information (BUGS.md ndlink N14)", lex46_link_information },
    { NULL, NULL }
};
