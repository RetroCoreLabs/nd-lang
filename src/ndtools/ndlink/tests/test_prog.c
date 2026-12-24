/*
 * test_prog.c - the ND-100 :PROG linker (prog.h).
 *
 *     ndlink_prog_tests          hand-made BRF units: the loading rules one by one
 *     ndlink_prog_tests --real   the tutorial programs: the real compiler's object
 *                                (tests/nd100-golden/NAME.BRF) linked with the real
 *                                PLANC-1BANK-F00 library, against the :PROG the real
 *                                BRF-LINKER C01 wrote (tests/nd100-golden/NAME.PROG)
 *
 * The second form needs NDLINK_PLANC1BANK_LIB, the path of (SYSTEM)PLANC-1BANK-F00:BRF
 * (26349 bytes, md5 c4ac723104dd31395c78312c51f819ca; it is on the nd100x pack image the
 * ND-100 oracle uses, docs/setup-new-machine.md). Not in this repository: without it the
 * program says NOT RUN and exits 77, which ctest shows as "Skipped".
 *
 * WHAT IS COMPARED: the length, and every byte from the header up to the last program word
 * (header word 3); every byte behind that, up to the end of the file's last page, must be
 * ZERO in ours. Why (docs/measurements/ndlink-prog-nd100-2026-12-24.md section 6, measured
 * on the real BRF-LINKER C01 2026-12-24): those bytes are what the PREVIOUS link of the same
 * linker session left in its memory at those addresses; the first link of a session has
 * zero there. HELLO linked twice in a fresh session gave two files with a zero tail; linked
 * after N100A its tail was N100A's words at the same offsets. The golden files were made
 * many to a session, so their tails hold other programs. ndlink makes one program per run,
 * which is the first link of a session: zero.
 *
 * Exit status: 0 all passed, 1 a case failed, 77 not run.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "brf.h"
#include "prog.h"

#define NOT_RUN 77

static int failed = 0;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        if (!(cond))                                                                               \
        {                                                                                          \
            printf("    %s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);                    \
            failed++;                                                                              \
        }                                                                                          \
    } while (0)

/* The word at address `a` of a :PROG file. */
static unsigned prog_word(const uint8_t *f, unsigned a)
{
    return ((unsigned)f[PROG_HEADER_SIZE + 2u * a] << 8) | f[PROG_HEADER_SIZE + 2u * a + 1u];
}

static unsigned head_word(const uint8_t *f, unsigned w)
{
    return ((unsigned)f[2u * w] << 8) | f[2u * w + 1u];
}

/* ---- hand-made units ------------------------------------------------------------------- */

static void one_word(brf_writer *w, int control, uint16_t v)
{
    brf_group(w, control, &v, 1);
}

/* A main unit: MAIN at its first word, then LNF 2 words, LR 1, REF SUB, LR 0 + AFR 4,5. */
static void make_main(brf_writer *w)
{
    static const uint16_t two[2] = {0111, 0222};
    uint16_t afr[2] = {4, 5};
    brf_begin_unit(w, 1);
    brf_group_symbol(w, BRF_MAIN, "MAIN");
    brf_load_words(w, two, 2); /* addresses 0, 1   */
    one_word(w, BRF_LR, 1);    /* 2: PB + 1 - 1 = 0 */
    brf_group_symbol(w, BRF_REF, "SUB"); /* 3 */
    one_word(w, BRF_LR, 0);              /* 4: PB - 1 = 177777, then + 4 = 3 */
    brf_group(w, BRF_AFR, afr, 2);       /* the word at PB + 5 - 1 = 4 */
    brf_end_unit(w);
}

/* A library unit that defines `name` and refers to `ref` (NULL: none). */
static void make_lib(brf_writer *w, const char *name, const char *ref)
{
    brf_begin_unit(w, 1);
    brf_group_symbol(w, BRF_LIBR, name);
    brf_group_symbol(w, BRF_ENTR, name);
    one_word(w, BRF_LR, 1); /* its own first address */
    if (ref != NULL)
    {
        brf_group_symbol(w, BRF_REF, ref);
    }
    brf_end_unit(w);
}

static int link_two(const brf_writer *obj, const brf_writer *lib, uint8_t **f, size_t *n, char *why,
                    size_t why_size)
{
    prog_input in[2];
    memset(in, 0, sizeof in);
    in[0].data = obj->data;
    in[0].len = obj->len;
    in[0].name = "OBJ";
    in[1].data = lib->data;
    in[1].len = lib->len;
    in[1].library = 1;
    in[1].name = "LIB";
    return prog_link(in, lib->len ? 2u : 1u, f, n, why, why_size);
}

/* LR counts the unit's first word as 1, AFR's address too; REF to a later library unit;
 * the header; the length. */
static void case_rules(void)
{
    brf_writer obj;
    brf_writer lib;
    uint8_t *f = NULL;
    size_t n = 0;
    char why[256];

    brf_writer_init(&obj);
    brf_writer_init(&lib);
    make_main(&obj);
    brf_eof(&obj);
    make_lib(&lib, "NOTW", NULL); /* not wanted: skipped, takes no address */
    make_lib(&lib, "SUB", NULL);  /* wanted: loaded at 5 */
    brf_eof(&lib);
    CHECK(!obj.failed && !lib.failed);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == 0);
    if (f != NULL)
    {
        CHECK(n == 2048);
        CHECK(head_word(f, 0) == 0);      /* start: the MAIN at address 0 */
        CHECK(head_word(f, 1) == 0);      /* restart: the same */
        CHECK(head_word(f, 2) == 0);      /* first */
        CHECK(head_word(f, 3) == 5);      /* last: SUB's one word at 5 */
        CHECK(head_word(f, 4) == 0xffff); /* no bank 2 */
        CHECK(prog_word(f, 0) == 0111 && prog_word(f, 1) == 0222);
        CHECK(prog_word(f, 2) == 0); /* LR 1 in a unit at 0 */
        CHECK(prog_word(f, 3) == 5); /* REF SUB, filled in when SUB was loaded */
        CHECK(prog_word(f, 4) == 3); /* LR 0 (177777) + AFR 4 */
        CHECK(prog_word(f, 5) == 5); /* LR 1 in the unit at 5 */
    }
    free(f);
    free(obj.data);
    free(lib.data);
}

/* A library unit referred to only by a library unit loaded before it, further on in the
 * file, is loaded too; one whose name is already defined is not. */
static void case_library_chain(void)
{
    brf_writer obj;
    brf_writer lib;
    uint8_t *f = NULL;
    size_t n = 0;
    char why[256];

    brf_writer_init(&obj);
    brf_writer_init(&lib);
    make_main(&obj);
    brf_begin_unit(&obj, 1); /* KEEP is defined by the object itself */
    brf_group_symbol(&obj, BRF_ENTR, "KEEP");
    one_word(&obj, BRF_LF, 0123);
    brf_group_symbol(&obj, BRF_REF, "KEEP");
    brf_end_unit(&obj);
    brf_eof(&obj);
    make_lib(&lib, "KEEP", NULL); /* defined already: skipped */
    make_lib(&lib, "SUB", "DEEP");
    make_lib(&lib, "DEEP", NULL);
    brf_eof(&lib);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == 0);
    if (f != NULL)
    {
        CHECK(head_word(f, 3) == 011);   /* KEEP at 5, 6; SUB at 7, 010; DEEP at 011 */
        CHECK(prog_word(f, 6) == 5);     /* REF KEEP, defined in front of it */
        CHECK(prog_word(f, 3) == 7);     /* REF SUB */
        CHECK(prog_word(f, 010) == 011); /* REF DEEP */
        CHECK(prog_word(f, 011) == 011); /* DEEP's LR 1 */
    }
    else
    {
        printf("    %s\n", why);
    }
    free(f);
    free(obj.data);
    free(lib.data);
}

/* What is not built is refused by name. */
static void case_refused(void)
{
    brf_writer obj;
    brf_writer lib;
    uint8_t *f = NULL;
    size_t n = 0;
    char why[256];

    /* a COMMON word (LC) in a loaded unit: F7a */
    brf_writer_init(&obj);
    brf_writer_init(&lib);
    make_main(&obj);
    brf_begin_unit(&obj, 1);
    brf_group_symbol(&obj, BRF_ENTR, "SUB");
    one_word(&obj, BRF_LC, 0);
    brf_end_unit(&obj);
    brf_eof(&obj);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == -1);
    CHECK(f == NULL);
    CHECK(strstr(why, "LC") != NULL && strstr(why, "F7a") != NULL);
    free(obj.data);

    /* a name left undefined: F7b */
    brf_writer_init(&obj);
    make_main(&obj);
    brf_eof(&obj);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == -1);
    CHECK(strstr(why, "SUB") != NULL && strstr(why, "F7b") != NULL);
    free(obj.data);

    /* a LIBR unit in a file that is not loaded in library mode: not measured, F7a */
    brf_writer_init(&obj);
    make_main(&obj);
    make_lib(&obj, "SUB", NULL);
    brf_eof(&obj);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == -1);
    CHECK(strstr(why, "LIBR") != NULL && strstr(why, "F7a") != NULL);
    free(obj.data);

    /* no MAIN: F7c */
    brf_writer_init(&obj);
    brf_begin_unit(&obj, 1);
    brf_group_symbol(&obj, BRF_ENTR, "SUB");
    one_word(&obj, BRF_LF, 0);
    brf_end_unit(&obj);
    brf_eof(&obj);
    CHECK(link_two(&obj, &lib, &f, &n, why, sizeof why) == -1);
    CHECK(strstr(why, "F7c") != NULL);
    free(obj.data);
    free(lib.data);
}

/* ---- the real files -------------------------------------------------------------------- */

static uint8_t *read_file(const char *path, size_t *len)
{
    FILE *fp = fopen(path, "rb");
    uint8_t *buf;
    size_t cap = 1u << 20;
    if (fp == NULL)
    {
        return NULL;
    }
    buf = (uint8_t *)malloc(cap);
    if (buf == NULL)
    {
        fclose(fp);
        return NULL;
    }
    *len = fread(buf, 1, cap, fp);
    fclose(fp);
    return buf;
}

/* The tutorial programs that have a real :PROG in tests/nd100-golden (copies of
 * tests/tutorial programs in tests/oracle100), and HELLO. All one-bank, no library but
 * PLANC-1BANK-F00. */
static const char *const real_programs[] = {
    "HELLO", "T0302", "T1202", "T1203", "T1204", "T1207", "T1208", "T1209",
    "T1210", "T1213", "T1401", "T1402", "T1405", "T1406", "T1407",
};

static int compare_real(const char *dir, const uint8_t *lib, size_t lib_len)
{
    size_t i;
    int equal = 0;
    size_t count = sizeof real_programs / sizeof real_programs[0];
    for (i = 0; i < count; i++)
    {
        char path[1024];
        uint8_t *obj;
        uint8_t *want;
        size_t obj_len = 0;
        size_t want_len = 0;
        uint8_t *got = NULL;
        size_t got_len = 0;
        char why[1024];
        prog_input in[2];
        const char *name = real_programs[i];

        snprintf(path, sizeof path, "%s/%s.BRF", dir, name);
        obj = read_file(path, &obj_len);
        snprintf(path, sizeof path, "%s/%s.PROG", dir, name);
        want = read_file(path, &want_len);
        memset(in, 0, sizeof in);
        in[0].data = obj;
        in[0].len = obj_len;
        in[0].name = name;
        in[1].data = lib;
        in[1].len = lib_len;
        in[1].library = 1;
        in[1].name = "PLANC-1BANK-F00";
        if (obj == NULL || want == NULL || want_len < PROG_HEADER_SIZE)
        {
            printf("FAIL  %s: cannot read the golden files\n", name);
            failed++;
        }
        else if (prog_link(in, 2, &got, &got_len, why, sizeof why) != 0)
        {
            printf("FAIL  %s: %s\n", name, why);
            failed++;
        }
        else if (got_len != want_len)
        {
            printf("FAIL  %s: %zu bytes, the real file %zu\n", name, got_len, want_len);
            failed++;
        }
        else
        {
            /* every byte up to the last program word equal to the real file; every byte
             * behind it zero in ours (see the top of this file for why) */
            size_t upto = PROG_HEADER_SIZE + 2u * ((size_t)head_word(want, 3) + 1u);
            size_t k;
            int ok = upto <= want_len;
            for (k = 0; ok && k < upto; k++)
            {
                if (got[k] != want[k])
                {
                    printf("FAIL  %s: byte %zXH is %02X, the real file has %02X\n", name, k, got[k],
                           want[k]);
                    ok = 0;
                }
            }
            for (k = upto; ok && k < got_len; k++)
            {
                if (got[k] != 0)
                {
                    printf("FAIL  %s: byte %zXH behind the last word is %02X, not 0\n", name, k,
                           got[k]);
                    ok = 0;
                }
            }
            if (ok)
            {
                equal++;
            }
            else
            {
                failed++;
            }
        }
        free(obj);
        free(want);
        free(got);
    }
    printf("ndlink_prog: %d of %zu programs equal the real :PROG up to the last word, zero behind it\n",
           equal, count);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--real") == 0)
    {
        const char *lib_path = getenv("NDLINK_PLANC1BANK_LIB");
        uint8_t *lib;
        size_t lib_len = 0;
        if (lib_path == NULL || lib_path[0] == '\0')
        {
            printf("NOT RUN: set NDLINK_PLANC1BANK_LIB to the path of PLANC-1BANK-F00:BRF\n");
            return NOT_RUN;
        }
        lib = read_file(lib_path, &lib_len);
        if (lib == NULL)
        {
            printf("FAIL  cannot read %s\n", lib_path);
            return 1;
        }
        compare_real(PROG_GOLDEN_DIR, lib, lib_len);
        free(lib);
        return failed ? 1 : 0;
    }
    printf("case rules\n");
    case_rules();
    printf("case library_chain\n");
    case_library_chain();
    printf("case refused\n");
    case_refused();
    printf("ndlink_prog: %s (%d failed checks)\n", failed ? "FAILED" : "passed", failed);
    return failed ? 1 : 0;
}
