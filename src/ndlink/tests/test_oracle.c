/*
 * test_oracle.c - ndlink against the real ND Linker B01, whole files.
 *
 * Every case links an object file PLANC-500 G made with ndlink, against the same libraries
 * the real link had, and compares the domain file with the one ND Linker B01 wrote: EVERY
 * byte of it - header, link information (the list and the bytes the real linker leaves
 * behind it), program segment, data segment with the trap area - and its length.
 *
 * Two sets of real files:
 *
 *   TRAP2, LEX46   tests/ndlink holds the object (X.NRF) and the real domain as it is
 *                  (X.DOM, 6 MB with its holes); both from tools/oracle/planc500-oracle.sh.
 *                    TRAP2   a plain PLANC program: output of strings and integers.
 *                    LEX46   output of a REAL: pulls in library modules written in
 *                            assembly, with checksums, SLA, AJS and RMV groups; the
 *                            language mask gets the assembly bit.
 *   the list       tests/ndlink/whole/LIST names 205 probes of tests/oracle. For each the
 *                  real object is tests/bytes/golden/X.NRF (the file bytes_nd500 compares
 *                  our compiler with) and the real domain is tests/ndlink/whole/X.packed -
 *                  the same domain file packed to about 2 KB (packed.h; 408 KB for all).
 *                  The list says which libraries the real link had.
 *
 * The libraries are not in this repository. NDLINK_PLANC_LIB names PLANC-LIB.NRF;
 * test_main.c does not run these cases without it, and says so. The real links used
 * (SYSTEM)PLANC-LIB, which is PLANC-LIB-F00 (the library prints that name when loaded;
 * link.log of the oracle run shows it). The probe with MONITOR_CALL (BE29) also had
 * MON-CALL-LIB-A00 in front of it: NDLINK_MON_LIB names that file, and without it that
 * probe is reported NOT RUN (the program then ends with the status for "skipped").
 */
#include <stdlib.h>

#include "ntest.h"
#include "packed.h"

/* Read the file an environment variable names. */
static uint8_t *read_library(const char *variable, size_t *len)
{
    const char *path = getenv(variable);
    return path == NULL ? NULL : ntest_read_file(path, len);
}

/*
 * Link the object in `nrf` against the libraries and return the bytes of the domain file
 * ndlink writes (to be freed), or NULL after printing why. `mon` may be NULL.
 */
static uint8_t *link_bytes(const char *name, const uint8_t *nrf, size_t nrf_len,
                           const uint8_t *mon, size_t mon_len, const uint8_t *lib,
                           size_t lib_len, size_t *len)
{
    uint8_t    *out = NULL;
    ndl_linker *l;
    ndl_domain  d;
    FILE       *f;

    l = ndl_create(NULL, NULL);
    if (l == NULL)
        return NULL;
    if (ndl_load(l, name, nrf, nrf_len, NDL_LOAD) != 0 ||
        (mon != NULL && ndl_load(l, "MON-CALL-LIB", mon, mon_len, NDL_LOAD_LIBRARY) != 0) ||
        ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) != 0 ||
        ndl_close(l, &d) != 0) {
        printf("    %s: link failed: %s\n", name, ndl_error(l));
    } else if ((f = tmpfile()) != NULL) {
        if (dom_write(f, &d) == 0) {
            size_t size = dom_file_size(&d);
            out = (uint8_t *)malloc(size);
            rewind(f);
            if (out != NULL && fread(out, 1, size, f) == size) {
                *len = size;
            } else {
                printf("    %s: cannot read the domain file back\n", name);
                free(out);
                out = NULL;
            }
        }
        fclose(f);
    }
    ndl_destroy(l);
    return out;
}

/* Link `name`.NRF of tests/ndlink against the PLANC library. */
static uint8_t *link_program(const char *name, size_t *len)
{
    char     file[64];
    size_t   nrf_len = 0, lib_len = 0;
    uint8_t *nrf, *lib, *out = NULL;

    snprintf(file, sizeof file, "%s.NRF", name);
    nrf = ntest_read_data(file, &nrf_len);
    lib = read_library("NDLINK_PLANC_LIB", &lib_len);
    if (nrf == NULL || lib == NULL)
        printf("    cannot read %s\n", nrf == NULL ? file : "the file NDLINK_PLANC_LIB names");
    else
        out = link_bytes(file, nrf, nrf_len, NULL, 0, lib, lib_len, len);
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

/* The whole file: every byte and the length. */
static void whole_file(const char *name)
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
        if (len == real_len)
            CHECK_HEX(differences(ours, real, 0, len), 0);
    }
    free(ours);
    free(real);
}

/*
 * The link information alone, so that a difference there has a case of its own: its size
 * in the header (D4H) and the area from 202000H to 402000H. For TRAP2 the size is D7H and
 * the real linker left 18 more bytes behind the list (a copy of the entry MON1 without
 * its first four bytes, 2020D7H to 2020E8H); those are compared too.
 * These were the cases of BUGS.md "ndlink N14" while the area was not written.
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
        CHECK(real[DOM_OFF_LINK_SZ + 3] != 0);   /* the real area is not empty */
        CHECK_HEX(differences(ours, real, DOM_OFF_LINK_SZ, DOM_OFF_LINK_SZ + 4), 0);
        CHECK_HEX(differences(ours, real, DOM_LINK_AT, DOM_PROGRAM_AT), 0);
    }
    free(ours);
    free(real);
}

static void trap2_whole_file(void)       { whole_file("TRAP2"); }
static void lex46_whole_file(void)       { whole_file("LEX46"); }
static void trap2_link_information(void) { link_information("TRAP2"); }
static void lex46_link_information(void) { link_information("LEX46"); }

/*
 * The probes of tests/ndlink/whole/LIST. `with_mon` picks the lines that name the
 * libraries "mon+planc" (1) or "planc" (0).
 */
static void whole_file_list(int with_mon)
{
    size_t   list_len = 0, lib_len = 0, mon_len = 0;
    uint8_t *list = ntest_read_data("whole/LIST", &list_len);
    uint8_t *lib  = read_library("NDLINK_PLANC_LIB", &lib_len);
    uint8_t *mon  = with_mon ? read_library("NDLINK_MON_LIB", &mon_len) : NULL;
    size_t   pos = 0;
    unsigned done = 0, same = 0;

    CHECK(list != NULL);
    CHECK(lib != NULL);
    if (list == NULL || lib == NULL) {
        free(list);
        free(lib);
        free(mon);
        return;
    }
    if (with_mon && mon == NULL) {
        printf("NOT RUN  the probes with MONITOR_CALL: NDLINK_MON_LIB does not name "
               "MON-CALL-LIB-A00.NRF\n");
        ntest_not_run++;
        free(list);
        free(lib);
        return;
    }
    while (pos < list_len) {
        char   line[128], name[32], libs[32], path[1200];
        size_t n = 0;
        while (pos < list_len && list[pos] != '\n') {
            if (n + 1 < sizeof line && list[pos] != '\r')
                line[n++] = (char)list[pos];
            pos++;
        }
        pos++;
        line[n] = '\0';
        if (line[0] == '#' || sscanf(line, "%31s %31s", name, libs) != 2)
            continue;
        if (strcmp(libs, "planc") != 0 && strcmp(libs, "mon+planc") != 0) {
            printf("    %s: the list names the libraries \"%s\"\n", name, libs);
            CHECK(0);
            continue;
        }
        if ((strcmp(libs, "mon+planc") == 0) != (with_mon != 0))
            continue;
        {
            size_t   nrf_len = 0, packed_len = 0, len = 0;
            uint8_t *nrf, *packed, *ours = NULL;
            snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, name);
            nrf = ntest_read_file(path, &nrf_len);
            snprintf(path, sizeof path, "whole/%s.packed", name);
            packed = ntest_read_data(path, &packed_len);
            done++;
            if (nrf == NULL || packed == NULL) {
                printf("    %s: cannot read %s\n", name,
                       nrf == NULL ? "the real object" : "the packed real domain");
                CHECK(0);
            } else {
                ours = link_bytes(name, nrf, nrf_len, mon, mon_len, lib, lib_len, &len);
                if (ours == NULL) {
                    CHECK(ours != NULL);
                } else {
                    unsigned long d = packed_differences(ours, len, packed, packed_len, 3);
                    if (d != 0) {
                        printf("    %s: %lu bytes are not the real linker's\n", name, d);
                        CHECK(d == 0);
                    } else {
                        same++;
                    }
                }
            }
            free(ours);
            free(nrf);
            free(packed);
        }
    }
    printf("    %u of %u probes (%s): the whole domain file is the real one\n", same, done,
           with_mon ? "MON-CALL-LIB and PLANC-LIB" : "PLANC-LIB");
    /* The list is not empty: 204 probes with the one library, 1 with the two. */
    CHECK(done == (with_mon ? 1u : 204u));
    free(list);
    free(lib);
    free(mon);
}

static void whole_files_planc(void) { whole_file_list(0); }
static void whole_files_mon(void)   { whole_file_list(1); }

/*
 * The links of tests/ndlink/order/LIST: one or more real objects loaded in the order of
 * the line, then the PLANC library or nothing, and the whole file compared with the one
 * ND Linker B01 wrote. Among them are domains closed with undefined names (the mark
 * "insufficiently loaded", the entries of the waiting places, the number of a reference
 * left in its place) and domains without a main start address - link.c, ndl_close.
 */
static void order_links(void)
{
    size_t   list_len = 0, lib_len = 0;
    uint8_t *list = ntest_read_data("order/LIST", &list_len);
    uint8_t *lib  = read_library("NDLINK_PLANC_LIB", &lib_len);
    size_t   pos = 0;
    unsigned done = 0, same = 0;

    CHECK(list != NULL);
    CHECK(lib != NULL);
    while (list != NULL && lib != NULL && pos < list_len) {
        char        line[256], path[1200];
        char       *word, *domain, *libs;
        size_t      n = 0, len = 0, packed_len = 0;
        ndl_linker *l;
        ndl_domain  d;
        uint8_t    *packed, *ours = NULL;
        int         ok = 1;

        while (pos < list_len && list[pos] != '\n') {
            if (n + 1 < sizeof line && list[pos] != '\r')
                line[n++] = (char)list[pos];
            pos++;
        }
        pos++;
        line[n] = '\0';
        if (line[0] == '#' || (domain = strtok(line, " ")) == NULL ||
            (libs = strtok(NULL, " ")) == NULL)
            continue;
        done++;
        l = ndl_create(NULL, NULL);
        CHECK(l != NULL);
        if (l == NULL)
            break;
        while (ok && (word = strtok(NULL, " ")) != NULL) {
            size_t   nrf_len = 0;
            uint8_t *nrf;
            snprintf(path, sizeof path, "order/%s.NRF", word);
            nrf = ntest_read_data(path, &nrf_len);
            if (nrf == NULL) {
                snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, word);
                nrf = ntest_read_file(path, &nrf_len);
            }
            if (nrf == NULL || ndl_load(l, word, nrf, nrf_len, NDL_LOAD) != 0) {
                printf("    %s: object %s: %s\n", domain, word,
                       nrf == NULL ? "cannot be read" : ndl_error(l));
                ok = 0;
            }
            free(nrf);
        }
        if (ok && strcmp(libs, "planc") == 0 &&
            ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) != 0)
            ok = 0;
        if (ok && strcmp(libs, "planc") != 0 && strcmp(libs, "none") != 0) {
            printf("    %s: the list names the library \"%s\"\n", domain, libs);
            ok = 0;
        }
        if (ok && ndl_close(l, &d) != 0) {
            printf("    %s: %s\n", domain, ndl_error(l));
            ok = 0;
        }
        if (ok) {
            FILE *f = tmpfile();
            len = dom_file_size(&d);
            ours = (uint8_t *)malloc(len);
            if (f == NULL || ours == NULL || dom_write(f, &d) != 0 ||
                (rewind(f), fread(ours, 1, len, f)) != len)
                ok = 0;
            if (f != NULL)
                fclose(f);
        }
        snprintf(path, sizeof path, "order/%s.packed", domain);
        packed = ntest_read_data(path, &packed_len);
        if (ok && packed != NULL) {
            unsigned long diff = packed_differences(ours, len, packed, packed_len, 3);
            if (diff != 0)
                printf("    %s: %lu bytes are not the real linker's\n", domain, diff);
            else
                same++;
        } else {
            printf("    %s: not linked, or no packed real domain\n", domain);
        }
        free(ours);
        free(packed);
        ndl_destroy(l);
    }
    printf("    %u of %u links of tests/ndlink/order: the whole domain file is the real "
           "one\n", same, done);
    CHECK(done >= 19u);      /* the list only grows: tests/bytes/DOMAINS says how */
    CHECK(same == done);
    free(list);
    free(lib);
}

const ntest_case oracle_cases[] = {
    { "TRAP2: the whole file is the real domain", trap2_whole_file },
    { "LEX46: the whole file is the real domain", lex46_whole_file },
    { "TRAP2: link information", trap2_link_information },
    { "LEX46: link information", lex46_link_information },
    { "the probes of tests/ndlink/whole: whole files, PLANC-LIB", whole_files_planc },
    { "the probes of tests/ndlink/whole: whole files, MON-CALL-LIB and PLANC-LIB",
      whole_files_mon },
    { "the links of tests/ndlink/order: several objects, undefined names, no main program",
      order_links },
    { NULL, NULL }
};
