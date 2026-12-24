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

#include "linkinfo.h"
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
static uint8_t *link_bytes(const char *name, const uint8_t *nrf, size_t nrf_len, const uint8_t *mon,
                           size_t mon_len, const uint8_t *lib, size_t lib_len, int old_nd500x,
                           size_t *len)
{
    uint8_t *out = NULL;
    ndl_linker *l;
    ndl_domain d;
    FILE *f;

    l = ndl_create(NULL, NULL);
    if (l == NULL)
    {
        return NULL;
    }
    /* `old_nd500x`: the real domain was made by ND Linker B01 under nd500x before 57f6143,
     * which gave the linker table segment 2 and domain file segment 3 (TRAP2.DOM and
     * LEX46.DOM). Otherwise ndlink's default, SINTRAN III's 0 and 1 (PLAN.md Q5), which
     * nd500x gives since 57f6143 (tests/ndlink/whole). */
    if ((old_nd500x &&
         ndl_set_linker_segments(l, LIT_ND500X_TABLE_SEGMENT, NDL_ND500X_FILE_SEGMENT) != 0) ||
        ndl_load(l, name, nrf, nrf_len, NDL_LOAD) != 0 ||
        (mon != NULL && ndl_load(l, "MON-CALL-LIB", mon, mon_len, NDL_LOAD_LIBRARY) != 0) ||
        ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) != 0 || ndl_close(l, &d) != 0)
    {
        printf("    %s: link failed: %s\n", name, ndl_error(l));
    }
    else if ((f = tmpfile()) != NULL)
    {
        if (dom_write(f, &d) == 0)
        {
            size_t size = dom_file_size(&d);
            out = (uint8_t *)malloc(size);
            rewind(f);
            if (out != NULL && fread(out, 1, size, f) == size)
            {
                *len = size;
            }
            else
            {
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
    char file[64];
    size_t nrf_len = 0;
    size_t lib_len = 0;
    uint8_t *nrf;
    uint8_t *lib;
    uint8_t *out = NULL;

    snprintf(file, sizeof file, "%s.NRF", name);
    nrf = ntest_read_data(file, &nrf_len);
    lib = read_library("NDLINK_PLANC_LIB", &lib_len);
    if (nrf == NULL || lib == NULL)
    {
        printf("    cannot read %s\n", nrf == NULL ? file : "the file NDLINK_PLANC_LIB names");
    }
    else
    {
        out = link_bytes(file, nrf, nrf_len, NULL, 0, lib, lib_len, 1, len);
    }
    free(nrf);
    free(lib);
    return out;
}

/* Count the bytes in [from, to) that differ; print the first few. */
static uint64_t differences(const uint8_t *ours, const uint8_t *real, size_t from, size_t to)
{
    uint64_t n = 0;
    size_t i;
    for (i = from; i < to; i++)
    {
        if (ours[i] != real[i])
        {
            if (n < 5)
            {
                printf("    byte %" PRIX64 "H is %02X, the real linker wrote %02X\n", (uint64_t)i,
                       ours[i], real[i]);
            }
            n++;
        }
    }
    return n;
}

/* A number most significant byte first (the LINKLOCK at byte 0). */
static uint32_t be32_of(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

/* The whole file: every byte and the length. */
static void whole_file(const char *name)
{
    char file[64];
    size_t len = 0;
    size_t real_len = 0;
    uint8_t *ours = link_program(name, &len);
    uint8_t *real;

    snprintf(file, sizeof file, "%s.DOM", name);
    real = ntest_read_data(file, &real_len);
    CHECK(ours != NULL);
    CHECK(real != NULL);
    if (ours != NULL && real != NULL)
    {
        CHECK_HEX(len, real_len);
        if (len == real_len)
        {
            CHECK_HEX(differences(ours, real, 0, len), 0);
        }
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
    char file[64];
    size_t len = 0;
    size_t real_len = 0;
    uint8_t *ours = link_program(name, &len);
    uint8_t *real;

    snprintf(file, sizeof file, "%s.DOM", name);
    real = ntest_read_data(file, &real_len);
    CHECK(ours != NULL);
    CHECK(real != NULL);
    if (ours != NULL && real != NULL && len == real_len)
    {
        CHECK(real[DOM_OFF_LINK_SZ + 3] != 0); /* the real area is not empty */
        CHECK_HEX(differences(ours, real, DOM_OFF_LINK_SZ, DOM_OFF_LINK_SZ + 4), 0);
        CHECK_HEX(differences(ours, real, DOM_LINK_AT, DOM_PROGRAM_AT), 0);
    }
    free(ours);
    free(real);
}

static void trap2_whole_file(void)
{
    whole_file("TRAP2");
}
static void lex46_whole_file(void)
{
    whole_file("LEX46");
}
static void trap2_link_information(void)
{
    link_information("TRAP2");
}
static void lex46_link_information(void)
{
    link_information("LEX46");
}

/*
 * The probes of tests/ndlink/whole/LIST. `with_mon` picks the lines that name the
 * libraries "mon+planc" (1) or "planc" (0).
 */
static void whole_file_list(int with_mon)
{
    size_t list_len = 0;
    size_t lib_len = 0;
    size_t mon_len = 0;
    uint8_t *list = ntest_read_data("whole/LIST", &list_len);
    uint8_t *lib = read_library("NDLINK_PLANC_LIB", &lib_len);
    uint8_t *mon = with_mon ? read_library("NDLINK_MON_LIB", &mon_len) : NULL;
    size_t pos = 0;
    unsigned done = 0;
    unsigned same = 0;

    CHECK(list != NULL);
    CHECK(lib != NULL);
    if (list == NULL || lib == NULL)
    {
        free(list);
        free(lib);
        free(mon);
        return;
    }
    if (with_mon && mon == NULL)
    {
        printf("NOT RUN  the probes with MONITOR_CALL: NDLINK_MON_LIB does not name "
               "MON-CALL-LIB-A00.NRF\n");
        ntest_not_run++;
        free(list);
        free(lib);
        return;
    }
    while (pos < list_len)
    {
        char line[128];
        char name[32];
        char libs[32];
        char path[1200];
        size_t n = 0;
        while (pos < list_len && list[pos] != '\n')
        {
            if (n + 1 < sizeof line && list[pos] != '\r')
            {
                line[n++] = (char)list[pos];
            }
            pos++;
        }
        pos++;
        line[n] = '\0';
        if (line[0] == '#' || sscanf(line, "%31s %31s", name, libs) != 2)
        {
            continue;
        }
        if (strcmp(libs, "planc") != 0 && strcmp(libs, "mon+planc") != 0)
        {
            printf("    %s: the list names the libraries \"%s\"\n", name, libs);
            CHECK(0);
            continue;
        }
        if ((strcmp(libs, "mon+planc") == 0) != (with_mon != 0))
        {
            continue;
        }
        {
            size_t nrf_len = 0;
            size_t packed_len = 0;
            size_t len = 0;
            uint8_t *nrf;
            uint8_t *packed;
            uint8_t *ours = NULL;
            snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, name);
            nrf = ntest_read_file(path, &nrf_len);
            snprintf(path, sizeof path, "whole/%s.packed", name);
            packed = ntest_read_data(path, &packed_len);
            done++;
            if (nrf == NULL || packed == NULL)
            {
                printf("    %s: cannot read %s\n", name,
                       nrf == NULL ? "the real object" : "the packed real domain");
                CHECK(0);
            }
            else
            {
                ours = link_bytes(name, nrf, nrf_len, mon, mon_len, lib, lib_len, 0, &len);
                if (ours == NULL)
                {
                    CHECK(ours != NULL);
                }
                else
                {
                    uint64_t d = packed_differences(ours, len, packed, packed_len, 3);
                    if (d != 0)
                    {
                        printf("    %s: %" PRIu64 " bytes are not the real linker's\n", name, d);
                        CHECK(d == 0);
                    }
                    else
                    {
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
    /* The list is not empty: 395 probes with the one library, 82 with the two (ASP51 and ASP71 to ASP73 added 2026-12-11, ASP74, ASP75, ASP77, ASP79, ASP80, ASP82 2026-12-11, ASP83, ASP84 2026-12-12, ASP86, ASP88, ASP91 to ASP94, ASP100 to ASP102, ASP104, ASP107, ASP108 2026-12-12, ASP109, ASP112, ASP113, ASP115, ASP116, ASP117, ASP118, ASP120 to ASP122 2026-12-12, ASP123 to ASP125, ASP127 to ASP129, ASP134, ASP136, ASP137 2026-12-12, ASM53, ASP11, ASP14, ASP15, ASP16 added 2026-12-03, ASP17 to ASP28, ASP30 and ASP33 to ASP42 2026-12-04, ASP43 to ASP47 and ASP49 2026-12-05; PKU10 and PKU25 to the first list 2026-12-10, MD01 to MD05 2026-12-11, AQ01 to AQ08, QD47, QD69, QE02, QE58, QE59 2026-12-11, PKI02 2026-12-11; K4P128, QG17, QG18 2026-12-19; 52 probes of plan-cross-compilers step 3 2026-12-19, domains made with the pinned clock, docs/measurements/domain-header-byte-2026-12-19.md; K4P162, K4P165, PKW01, PKW02, PKR02, PKD01, QG26, QR24, QE30, QF05, QF20, QM15, QO05 2026-12-19 the same way; QJ05, QK17, EXS06 2026-12-19 the same way; QH05, QH06 2026-12-19 the same way; QF10 2026-12-19 the same way; K4P397 2026-12-19 the same way; K4P323 2026-12-19 the same way; ASP139, ASP140 2026-12-19 the same way; QF27, LKN15, OPT9 2026-12-19 the same way; QF09 2026-12-19 the same way; QH13, QP01 2026-12-19 the same way; EXS05, QR01 2026-12-20 the same way, one object per module; PKU11, PKU28 to PKU33 2026-12-22 the same way; FWD07, GEN21, GEN23, GEN28, IND03, K4P257, K4P401, NIC03, PKR04, PKR12 to PKR14, PKU03, PKU26, PKU27, QD23, QD25, QD34, QE21, QE45, QF02, QG04, QH09, QH16, QJ12, QK18, QL14, QM11, QM19, QN10, QV01 to QV14 2026-12-22 the same way; QV06 with its 2 undefined entries UNO, as the real linker left them; IL06 to IL13 and IL15 2026-12-22 the same way; IL14, IL16 to IL20 and QF25 2026-12-22 the same way, QF25 compiled with the clock pinned to 2026-01-02 as the bytes tests compile ours; QL06, QM23, QO13, QP24, STJ29, STK29, STL29 to the second list 2026-12-22, linked by tools/oracle/link-nrf.sh with LINK_LIBS=mon+planc and the pinned clock; BE45, BE46, BE48, BE49, BE50 and TESTUI to the first list 2026-12-24). */
    CHECK(done == (with_mon ? 82u : 395u));
    free(list);
    free(lib);
    free(mon);
}

static void whole_files_planc(void)
{
    whole_file_list(0);
}
static void whole_files_mon(void)
{
    whole_file_list(1);
}

/* The library files an order link may load, read once. */
typedef struct
{
    uint8_t *lib;
    size_t lib_len;
    uint8_t *mon;
    size_t mon_len;
} order_libs;

/* A list of library words joined by "+", loaded in the order written (the order of the
 * SPECIAL-LOAD lines of the real link): xmp, screen (INTERF), vtm (COBOL-85-LIB), mon, planc.
 * Each word names an environment variable with the file, as tests/bytes/DOMAINS does; one that
 * is not set is NOT RUN. Returns 1 if the link was skipped (NOT RUN), else 0; *ok is cleared
 * when a word or a load fails. */
static int order_load_library_words(ndl_linker *l, const char *domain, const char *libs, int *ok)
{
    char words[128];
    char *w;
    int skipped = 0;
    snprintf(words, sizeof words, "%s", libs);
    for (w = strtok(words, "+"); *ok && !skipped && w != NULL; w = strtok(NULL, "+"))
    {
        const char *variable = strcmp(w, "planc") == 0    ? "NDLINK_PLANC_LIB"
                               : strcmp(w, "mon") == 0    ? "NDLINK_MON_LIB"
                               : strcmp(w, "xmp") == 0    ? "NDLINK_XMP_LIB"
                               : strcmp(w, "screen") == 0 ? "NDLINK_SCREEN_LIB"
                               : strcmp(w, "vtm") == 0    ? "NDLINK_VTM_LIB"
                                                          : NULL;
        size_t one_len = 0;
        uint8_t *one = variable ? read_library(variable, &one_len) : NULL;
        if (variable == NULL)
        {
            printf("    %s: the list names the library word \"%s\"\n", domain, w);
            *ok = 0;
        }
        else if (one == NULL)
        {
            printf("NOT RUN  %s: %s does not name a library file\n", domain, variable);
            ntest_not_run++;
            skipped = 1;
        }
        else if (ndl_load(l, w, one, one_len, NDL_LOAD_LIBRARY) != 0)
        {
            printf("    %s: the library %s: %s\n", domain, w, ndl_error(l));
            *ok = 0;
        }
        free(one);
    }
    return skipped;
}

/* Any other library word: the library order/WORD.NRF of the folder, written by hand. */
static int order_load_own_library(ndl_linker *l, const char *domain, const char *libs)
{
    char path[1200];
    size_t own_len = 0;
    uint8_t *own;
    int ok = 1;
    snprintf(path, sizeof path, "order/%s.NRF", libs);
    own = ntest_read_data(path, &own_len);
    if (own == NULL || ndl_load(l, libs, own, own_len, NDL_LOAD_LIBRARY) != 0)
    {
        printf("    %s: the library \"%s\": %s\n", domain, libs,
               own == NULL ? "the list names it and order/ does not hold it" : ndl_error(l));
        ok = 0;
    }
    free(own);
    return ok;
}

/* Loads the libraries a line of order/LIST names. Returns 1 if the link was skipped (NOT RUN),
 * else 0; *ok is cleared when a load fails. */
static int order_load_libraries(ndl_linker *l, const char *domain, const char *libs,
                                const order_libs *set, int *ok)
{
    if (*ok && (strstr(libs, "screen") != NULL || strstr(libs, "vtm") != NULL ||
                strstr(libs, "xmp") != NULL))
    {
        if (order_load_library_words(l, domain, libs, ok))
        {
            return 1;
        }
    }
    else if (*ok && strcmp(libs, "mon+planc") == 0)
    {
        /* The real link had the Monitor Call Package in front of PLANC-LIB (the job
         * of the harness root loads both): it holds its own copy of #DEMAND, so a
         * program that calls #DEMAND gets that one first (BUGS.md N20). */
        if (set->mon == NULL)
        {
            printf("NOT RUN  %s: NDLINK_MON_LIB does not name MON-CALL-LIB-A00.NRF\n", domain);
            ntest_not_run++;
            return 1;
        }
        if (ndl_load(l, "MON-CALL-LIB-A00", set->mon, set->mon_len, NDL_LOAD_LIBRARY) != 0 ||
            ndl_load(l, "PLANC-LIB", set->lib, set->lib_len, NDL_LOAD_LIBRARY) != 0)
        {
            *ok = 0;
        }
    }
    if (*ok && strcmp(libs, "planc") == 0 &&
        ndl_load(l, "PLANC-LIB", set->lib, set->lib_len, NDL_LOAD_LIBRARY) != 0)
    {
        *ok = 0;
    }
    if (*ok && strcmp(libs, "planc") != 0 && strcmp(libs, "none") != 0 &&
        strcmp(libs, "mon+planc") != 0 && strstr(libs, "screen") == NULL &&
        strstr(libs, "vtm") == NULL && strstr(libs, "xmp") == NULL)
    {
        *ok = order_load_own_library(l, domain, libs);
    }
    return 0;
}

/*
 * LINKS OF tests/ndlink/order MADE BY TODAY'S nd500x
 *
 * Rule: a domain named in tests/ndlink/order/NEWER-ND500X was written by ND Linker B01 under
 *   an nd500x that gives the linker segment 0 for its table and the domain file as segment
 *   1 (ndlink's default, as on SINTRAN III), and a LINKLOCK that is not 0. Such a link
 *   keeps ndlink's default segments, and its LINKLOCK (bytes 0 to 3) is left out of the
 *   comparison exactly as in sintran_links: the real one must not be 0, ours must be
 *   DOM_LINKLOCK. Every other line of LIST was made before nd500x 57f6143 (segments 2 and
 *   3, LINKLOCK 0) and is compared whole.
 * Evidence: the N19 links of 2026-12-11 (docs/ndlink/measurements.md section 16): the
 *   link information of N19A begins 08 20 20 14 where the older files of the folder have
 *   18 20 20 14, and byte 1 of the file was 01, 02 or 03 in runs of the same link.
 */
static int order_newer_nd500x(const char *domain)
{
    size_t len = 0;
    size_t pos = 0;
    int found = 0;
    uint8_t *list = ntest_read_data("order/NEWER-ND500X", &len);
    while (list != NULL && pos < len && !found)
    {
        char line[64];
        size_t n = 0;
        while (pos < len && list[pos] != '\n')
        {
            if (n + 1 < sizeof line && list[pos] != '\r')
            {
                line[n++] = (char)list[pos];
            }
            pos++;
        }
        pos++;
        line[n] = '\0';
        found = line[0] != '#' && strcmp(line, domain) == 0;
    }
    free(list);
    return found;
}

/* Closes the link, writes the domain file and compares it with the packed real one. Counts
 * a match in *same. */
static void order_close_and_compare(ndl_linker *l, const char *domain, int ok, unsigned *same)
{
    char path[1200];
    size_t len = 0;
    size_t packed_len = 0;
    ndl_domain d;
    uint8_t *packed;
    uint8_t *ours = NULL;

    if (ok && ndl_close(l, &d) != 0)
    {
        printf("    %s: %s\n", domain, ndl_error(l));
        ok = 0;
    }
    if (ok)
    {
        FILE *f = tmpfile();
        len = dom_file_size(&d);
        ours = (uint8_t *)malloc(len);
        if (f == NULL || ours == NULL || dom_write(f, &d) != 0 ||
            (rewind(f), fread(ours, 1, len, f)) != len)
        {
            ok = 0;
        }
        if (f != NULL)
        {
            fclose(f);
        }
    }
    snprintf(path, sizeof path, "order/%s.packed", domain);
    packed = ntest_read_data(path, &packed_len);
    if (ok && packed != NULL && order_newer_nd500x(domain))
    {
        /* LINKLOCK left out, see "LINKS OF tests/ndlink/order MADE BY TODAY'S nd500x" */
        /* The first stretch of the packed file (place at 12, length at 16, bytes from 20)
         * starts at the first byte that is not zero; the real LINKLOCK is the bytes of it
         * that lie below byte 4, zero below its start. */
        uint8_t real_lock[4] = {0, 0, 0, 0};
        uint32_t first_at = packed_len >= 24 ? packed_be32(packed + 12) : 4u;
        uint32_t first_len = packed_len >= 24 ? packed_be32(packed + 16) : 0u;
        uint32_t p;
        CHECK(packed_len >= 24 && memcmp(packed, PACKED_MAGIC, 8) == 0);
        for (p = first_at; p < 4u && p - first_at < first_len && 20u + (p - first_at) < packed_len;
             p++)
        {
            real_lock[p] = packed[20u + (p - first_at)];
        }
        CHECK(packed_be32(real_lock) != 0); /* the real LINKLOCK */
        CHECK_HEX(packed_be32(ours), DOM_LINKLOCK);
        if (len >= 4)
        {
            memcpy(ours, real_lock, 4); /* leave exactly these four out */
        }
    }
    if (ok && packed != NULL)
    {
        uint64_t diff = packed_differences(ours, len, packed, packed_len, 3);
        if (diff != 0)
        {
            printf("    %s: %" PRIu64 " bytes are not the real linker's\n", domain, diff);
        }
        else
        {
            (*same)++;
        }
    }
    else
    {
        printf("    %s: not linked, or no packed real domain\n", domain);
    }
    free(ours);
    free(packed);
}

/*
 * The links of tests/ndlink/order/LIST: one or more real objects loaded in the order of
 * the line, then the PLANC library or nothing, and the whole file compared with the one
 * ND Linker B01 wrote. Among them are domains closed with undefined names (the mark
 * "insufficiently loaded", the entries of the waiting places, the number of a reference
 * left in its place) and domains without a main start address - link.c, ndl_close.
 */
static void order_links(void)
{
    size_t list_len = 0;
    order_libs set;
    uint8_t *list = ntest_read_data("order/LIST", &list_len);
    size_t pos = 0;
    unsigned done = 0;
    unsigned same = 0;

    set.lib = read_library("NDLINK_PLANC_LIB", &set.lib_len);
    set.mon = read_library("NDLINK_MON_LIB", &set.mon_len);
    CHECK(list != NULL);
    CHECK(set.lib != NULL);
    while (list != NULL && set.lib != NULL && pos < list_len)
    {
        char line[256];
        char path[1200];
        char *word;
        char *domain;
        char *libs;
        size_t n = 0;
        ndl_linker *l;
        int ok = 1;

        while (pos < list_len && list[pos] != '\n')
        {
            if (n + 1 < sizeof line && list[pos] != '\r')
            {
                line[n++] = (char)list[pos];
            }
            pos++;
        }
        pos++;
        line[n] = '\0';
        if (line[0] == '#' || (domain = strtok(line, " ")) == NULL ||
            (libs = strtok(NULL, " ")) == NULL)
        {
            continue;
        }
        done++;
        l = ndl_create(NULL, NULL);
        CHECK(l != NULL);
        if (l == NULL)
        {
            break;
        }
        /* made under nd500x: segments 2 and 3, as in link_bytes above - but for the links
         * of NEWER-ND500X, made by today's nd500x: segments 0 and 1, ndlink's default */
        if (!order_newer_nd500x(domain))
        {
            CHECK(ndl_set_linker_segments(l, LIT_ND500X_TABLE_SEGMENT,
                                          NDL_ND500X_FILE_SEGMENT) == 0);
        }
        while (ok && (word = strtok(NULL, " ")) != NULL)
        {
            size_t nrf_len = 0;
            uint8_t *nrf;
            snprintf(path, sizeof path, "order/%s.NRF", word);
            nrf = ntest_read_data(path, &nrf_len);
            if (nrf == NULL)
            {
                snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, word);
                nrf = ntest_read_file(path, &nrf_len);
            }
            if (nrf == NULL || ndl_load(l, word, nrf, nrf_len, NDL_LOAD) != 0)
            {
                printf("    %s: object %s: %s\n", domain, word,
                       nrf == NULL ? "cannot be read" : ndl_error(l));
                ok = 0;
            }
            free(nrf);
        }
        if (order_load_libraries(l, domain, libs, &set, &ok))
        {
            done--;
            ndl_destroy(l);
            continue;
        }
        order_close_and_compare(l, domain, ok, &same);
        ndl_destroy(l);
    }
    printf("    %u of %u links of tests/ndlink/order: the whole domain file is the real "
           "one\n",
           same, done);
    CHECK(done >= 19u); /* the list only grows: tests/bytes/DOMAINS says how */
    CHECK(same == done);
    free(list);
    free(set.lib);
    free(set.mon);
}

/*
 * The links of tests/ndlink/sintran/LIST: domains ND Linker B01 wrote under SINTRAN III
 * (booted on the nd100x emulator with its ND-5000), where the monitor gives the linker
 * segment 0 for its table and has the domain file as segment 1 (under nd500x: 2 and 3).
 * Those two are ndlink's default (owner, 2026-10-14, PLAN.md Q5), so the linker is NOT
 * set here: this case holds the default, and must write the same file.
 *
 * THE LINKLOCK IS NOT COMPARED, AND ONLY THE LINKLOCK
 *
 * Rule: the bytes 0 to 3 of the file are left out of the comparison; every other byte and
 *   the length must be equal. The test also asks that the real file's LINKLOCK is not
 *   zero and ours is, so that this exception falls when either changes.
 * Why: "Magic number ... a random number" (LM 8589, 8958-8964). On the real SINTRAN the
 *   four links measured got 06360000H, 06350000H, 08040000H and 09C40000H - TRAP2 linked
 *   twice got two of them - so no linker can write "the" value; under nd500x B01 writes
 *   0 and so does ndlink (dom.h, DOM_LINKLOCK).
 * Evidence: tests/ndlink/sintran/LIST says how the three files were made.
 */
static void sintran_links(void)
{
    size_t list_len = 0;
    size_t lib_len = 0;
    size_t mon_len = 0;
    uint8_t *list = ntest_read_data("sintran/LIST", &list_len);
    uint8_t *lib = read_library("NDLINK_PLANC_LIB", &lib_len);
    uint8_t *mon = read_library("NDLINK_MON_LIB", &mon_len);
    size_t pos = 0;
    unsigned done = 0;
    unsigned same = 0;

    CHECK(list != NULL);
    CHECK(lib != NULL);
    while (list != NULL && lib != NULL && pos < list_len)
    {
        char line[128];
        char name[32];
        char libs[32];
        char path[1200];
        size_t n = 0;
        size_t nrf_len = 0;
        size_t packed_len = 0;
        size_t len = 0;
        size_t p;
        size_t at = 0;
        uint8_t *nrf;
        uint8_t *packed;
        uint8_t *ours = NULL;
        ndl_linker *l;
        ndl_domain d;
        int with_mon;
        int ok;

        while (pos < list_len && list[pos] != '\n')
        {
            if (n + 1 < sizeof line && list[pos] != '\r')
            {
                line[n++] = (char)list[pos];
            }
            pos++;
        }
        pos++;
        line[n] = '\0';
        if (line[0] == '#' || sscanf(line, "%31s %31s", name, libs) != 2)
        {
            continue;
        }
        with_mon = strcmp(libs, "mon+planc") == 0;
        if (!with_mon && strcmp(libs, "planc") != 0)
        {
            printf("    %s: the list names the libraries \"%s\"\n", name, libs);
            CHECK(0);
            continue;
        }
        if (with_mon && mon == NULL)
        {
            printf("NOT RUN  %s (real SINTRAN): NDLINK_MON_LIB does not name "
                   "MON-CALL-LIB-A00.NRF\n",
                   name);
            ntest_not_run++;
            continue;
        }
        done++;
        snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, name);
        nrf = ntest_read_file(path, &nrf_len);
        snprintf(path, sizeof path, "sintran/%s.packed", name);
        packed = ntest_read_data(path, &packed_len);
        l = ndl_create(NULL, NULL);
        ok = nrf != NULL && packed != NULL && l != NULL && packed_len >= 24 &&
             memcmp(packed, PACKED_MAGIC, 8) == 0 &&
             ndl_load(l, name, nrf, nrf_len, NDL_LOAD) == 0 &&
             (!with_mon || ndl_load(l, "MON-CALL-LIB", mon, mon_len, NDL_LOAD_LIBRARY) == 0) &&
             ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) == 0 && ndl_close(l, &d) == 0;
        if (ok)
        {
            FILE *f = tmpfile();
            len = dom_file_size(&d);
            ours = (uint8_t *)malloc(len);
            if (f == NULL || ours == NULL || dom_write(f, &d) != 0 ||
                (rewind(f), fread(ours, 1, len, f)) != len)
            {
                ok = 0;
            }
            if (f != NULL)
            {
                fclose(f);
            }
        }
        if (!ok)
        {
            printf("    %s: not linked, or no packed real domain: %s\n", name,
                   l != NULL ? ndl_error(l) : "no memory");
            CHECK(ok);
        }
        else
        {
            /* The real file begins with its LINKLOCK: the first stretch of the packed
             * file starts at byte 0 of the domain. Ours is 0. */
            uint32_t first_at = packed_be32(packed + 12);
            uint64_t diff;
            CHECK_HEX(first_at, 0);
            CHECK(packed_be32(packed + 20) != 0); /* the real LINKLOCK */
            CHECK_HEX(packed_be32(ours), DOM_LINKLOCK);
            for (p = 0; p < 4; p++) /* leave exactly these four out */
            {
                ours[at + p] = packed[20 + p];
            }
            diff = packed_differences(ours, len, packed, packed_len, 3);
            if (diff != 0)
            {
                printf("    %s: %" PRIu64 " bytes are not what the real linker wrote on real "
                       "SINTRAN\n",
                       name, diff);
            }
            else
            {
                same++;
            }
        }
        free(ours);
        free(nrf);
        free(packed);
        ndl_destroy(l);
    }
    printf("    %u of %u links of tests/ndlink/sintran: the whole domain file is the one "
           "made on real SINTRAN, but for the LINKLOCK\n",
           same, done);
    CHECK(done + (unsigned)ntest_not_run >= 3u);
    CHECK(same == done);
    free(list);
    free(lib);
    free(mon);
}

/*
 * The links of tests/ndlink/compress/LIST: each object linked with ndlink (segments 0 and 1,
 * the SINTRAN III default), then put through dom_compress, must give the file COMPRESS of
 * the real Linker service program made on lane 2 (NAMEC.DOM) - every byte and the length,
 * but the four bytes of the LINKLOCK, for the reason sintran_links gives. The test asks that
 * the real LINKLOCK is not zero and ours is, so that the exception falls when either changes.
 */
static void compress_links(void)
{
    static const struct
    {
        const char *name;
        int with_mon;
    } links[] = {{"TRAP2", 0}, {"BE29", 1}, {"PKR01", 0}};
    size_t lib_len = 0;
    size_t mon_len = 0;
    uint8_t *lib = read_library("NDLINK_PLANC_LIB", &lib_len);
    uint8_t *mon = read_library("NDLINK_MON_LIB", &mon_len);
    unsigned k;

    CHECK(lib != NULL);
    for (k = 0; lib != NULL && k < sizeof links / sizeof links[0]; k++)
    {
        char path[1200];
        size_t nrf_len = 0;
        size_t real_len = 0;
        size_t sparse_len = 0;
        size_t len = 0;
        uint8_t *nrf;
        uint8_t *real;
        uint8_t *sparse = NULL;
        uint8_t *ours = NULL;
        const char *why = NULL;
        ndl_linker *l;
        ndl_domain d;

        if (links[k].with_mon && mon == NULL)
        {
            printf("NOT RUN  %s (COMPRESS): NDLINK_MON_LIB does not name MON-CALL-LIB-A00.NRF\n",
                   links[k].name);
            ntest_not_run++;
            continue;
        }
        snprintf(path, sizeof path, "%s/%s.NRF", NDLINK_REAL_OBJECT_DIR, links[k].name);
        nrf = ntest_read_file(path, &nrf_len);
        snprintf(path, sizeof path, "compress/%sC.DOM", links[k].name);
        real = ntest_read_data(path, &real_len);
        l = ndl_create(NULL, NULL);
        CHECK(nrf != NULL && real != NULL && l != NULL);
        if (nrf != NULL && real != NULL && l != NULL &&
            ndl_load(l, links[k].name, nrf, nrf_len, NDL_LOAD) == 0 &&
            (!links[k].with_mon ||
             ndl_load(l, "MON-CALL-LIB", mon, mon_len, NDL_LOAD_LIBRARY) == 0) &&
            ndl_load(l, "PLANC-LIB", lib, lib_len, NDL_LOAD_LIBRARY) == 0 && ndl_close(l, &d) == 0)
        {
            CHECK(dom_image(&d, &sparse, &sparse_len) == 0);
            if (sparse != NULL)
            {
                CHECK(dom_compress(sparse, sparse_len, &ours, &len, &why) == 0);
            }
            if (why != NULL)
            {
                printf("    %s: %s\n", links[k].name, why);
            }
            if (ours != NULL)
            {
                CHECK_HEX(len, real_len);
                CHECK(be32_of(real) != 0);
                CHECK_HEX(be32_of(ours), 0);
                if (len == real_len)
                {
                    CHECK_HEX(differences(ours, real, 4, len), 0);
                }
            }
        }
        else
        {
            printf("    %s: link failed: %s\n", links[k].name, l != NULL ? ndl_error(l) : "");
            CHECK(0);
        }
        free(nrf);
        free(real);
        free(sparse);
        free(ours);
        ndl_destroy(l);
    }
    free(lib);
    free(mon);
}

const ntest_case oracle_cases[] = {
    {"the links of tests/ndlink/compress: ndlink + COMPRESS gives the real compressed file",
     compress_links},
    {"TRAP2: the whole file is the real domain", trap2_whole_file},
    {"LEX46: the whole file is the real domain", lex46_whole_file},
    {"TRAP2: link information", trap2_link_information},
    {"LEX46: link information", lex46_link_information},
    {"the probes of tests/ndlink/whole: whole files, PLANC-LIB", whole_files_planc},
    {"the probes of tests/ndlink/whole: whole files, MON-CALL-LIB and PLANC-LIB", whole_files_mon},
    {"the links of tests/ndlink/order: several objects, undefined names, no main program",
     order_links},
    {"the links of tests/ndlink/sintran: made on real SINTRAN, table segment 0, file "
     "segment 1",
     sintran_links},
    {NULL, NULL}};
