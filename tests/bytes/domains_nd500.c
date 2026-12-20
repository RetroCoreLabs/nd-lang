/*
 * domains_nd500.c - is the DOMAIN FILE our whole chain makes the file the real chain makes?
 *
 *   ours   planc NAME.PLNC -> assembly text -> nd500-as -L -> a.out object(s)
 *          -> the loader of ndlink (src/ndtools/ndlink) with the real libraries -> the domain file
 *   real   the domain file ND Linker B01 wrote from the object(s) PLANC-500 G made of the
 *          same source(s), with the same libraries in the same order; kept packed
 *          (tools/oracle/pack-domain.py keeps every byte that is not zero, with its place)
 *
 * The two files are compared WHOLE: the length and every byte - header, link information
 * with the bytes the real linker leaves behind its list, program segment, data segment,
 * trap area. This is the comparison "the domain made here and the domain made by PLANC-500
 * on SINTRAN must match".
 *
 * bytes_nd500 (beside this file) compares the OBJECT of our compiler with the real object;
 * ndlink_oracle compares what ndlink makes of the REAL objects with the real domain. This
 * test closes the gap between the two: our object through our linker. It is where the
 * order of the orders in an nd500-as object shows (BUGS.md N18; src/ndtools/ndlink/link.c,
 * AOUT_SYNC_PREFIX and aout_reference_name).
 *
 * WHICH DOMAINS
 *
 *   every probe of tests/bytes/MATCH   one source, one object, the library the real link
 *       had (tests/ndlink/whole/LIST says which; PLANC-LIB if the probe is not there).
 *       The real domain is tests/ndlink/whole/NAME.packed, or tests/ndlink/order/NAME.packed.
 *       A probe of MATCH that has no real domain FAILS the test.
 *   every "link" line of tests/bytes/DOMAINS   several sources, each an object of its
 *       own, loaded in the order of the line, then the libraries of the line. The real
 *       domain is tests/ndlink/order/NAME.packed or tests/ndlink/chat/NAME.real-domain.
 *       A probe of MATCH that is the first source of a link line with its own name is
 *       taken by that line (the chat server is CHATSV and CHATLIB).
 *
 * THE OPEN LIST
 *
 *   An "open" line of tests/bytes/DOMAINS names a domain that is not the real file yet,
 *   with the BUGS.md entry that is the cause. The entry must exist in BUGS.md. An open
 *   domain that has come to match FAILS the test until its line is taken out, so the list
 *   can only say what is true. An open domain never counts as passed. There is no number
 *   of differing bytes that is allowed: a domain is the real file or it is open.
 *
 * NO REAL DOMAIN FILE MAY DROP OUT WITHOUT A WORD
 *
 *   A line of MATCH or DOMAINS that starts with "#" names nothing, so a case could be
 *   taken out of this test by commenting its line out. Therefore the test also goes the
 *   other way round: it reads the FOLDERS of the real domain files - tests/ndlink/whole
 *   and tests/ndlink/order (NAME.packed), tests/ndlink/chat (NAME.real-domain) - and every
 *   file there must be one of
 *     - a domain this run judged (a probe of MATCH or a live "link" line);
 *     - named by a live "refused" line of DOMAINS: planc does not compile its source
 *       yet (the test tries it, and the line fails when planc does);
 *     - a probe of tests/bytes/OPEN: its OBJECT is not the real one yet, with the cause
 *       there, so its domain cannot be the real file; bytes_nd500 holds it;
 *     - named by a live "notours" line of DOMAINS, which says why our chain cannot make
 *       it (an object written by hand).
 *   Any other real domain file FAILS the test, by name (covered.h).
 *
 * WHAT IT NEEDS
 *
 *   nd500-as (PATH or ND500_AS) and NDLINK_PLANC_LIB (PLANC-LIB.NRF): without them the
 *   test prints NOT RUN and ends with 77 ("Skipped" in ctest, never passed). A domain
 *   that needs a further library - NDLINK_MON_LIB, NDLINK_XMP_LIB, NDLINK_SCREEN_LIB,
 *   NDLINK_VTM_LIB - is reported NOT RUN by name when the variable is not set, and the
 *   test then ends with 77 unless something failed.
 *
 * DOMAINS_VIA_NRF (the second ctest, domains_nd500_via_nrf): the same comparison with one
 * more step - each object of ours is written as an NRF module (ndlink --emit-nrf,
 * src/ndtools/ndlink/emitnrf.c) and the loader reads THAT. The same open list holds.
 *
 * Exit status: 0 nothing failed and everything ran, 1 something failed, 77 not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dom.h"
#include "emitnrf.h"
#include "link.h"
#include "linkinfo.h"
#include "nrf.h"
#include "covered.h"
#include "packed.h"
#include "runcmd.h"
#include "nd500objs.h"

#define NOT_RUN 77

/* The day $DATE gives: as bytes_nd500.c, PROBE_DATE (BUGS.md B6) */
#define PROBE_DATE "SOURCE_DATE_EPOCH=1767355200"
#define MAX_PARTS  8

/* planc on DOMAINS_TESTS_DIR/<source>.PLNC: the text goes to <work>.s, the messages to
 * <work>.planc.log. Returns the exit status of planc (0 is a compile that went through). */
static int planc_compile(const char *source, const char *work)
{
    char src[1100];
    char out[1100];
    char log[1100];
    const char *argv[7];

    snprintf(src, sizeof src, "%s/%s.PLNC", DOMAINS_TESTS_DIR, source);
    snprintf(out, sizeof out, "%s.s", work);
    snprintf(log, sizeof log, "%s.planc.log", work);
    argv[0] = DOMAINS_PLANCC;
    argv[1] = "-I";
    argv[2] = DOMAINS_INCLUDE_DIR;
    argv[3] = src;
    argv[4] = "-o";
    argv[5] = out;
    argv[6] = NULL;
    return runcmd_to_log(argv, log, PROBE_DATE);
}

/* A whole file with a closing zero (to be freed), or NULL. */
static uint8_t *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    int64_t size;

    if (f == NULL)
    {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return NULL;
    }
    size = (int64_t)ftell(f);
    if (size < 0 || fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }
    buf = (uint8_t *)malloc((size_t)size + 1);
    if (buf == NULL || fread(buf, 1, (size_t)size, f) != (size_t)size)
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    buf[size] = 0;
    *len = (size_t)size;
    return buf;
}

static const char *base_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

/* ------------------------------------------------------------------------------------ */
/* The lists                                                                             */
/* ------------------------------------------------------------------------------------ */

static char *domains_text; /* tests/bytes/DOMAINS, or "" */
static char *bugs_text;    /* BUGS.md */
static char *whole_list;   /* tests/ndlink/whole/LIST */
static char *order_list;   /* tests/ndlink/order/LIST */

/* The line of DOMAINS that starts with `kind` and names `name`; NULL if there is none.
 * The line is copied into `line`. */
static const char *domains_line(const char *kind, const char *name, char *line, size_t cap)
{
    const char *p = domains_text;
    size_t kl = strlen(kind);
    size_t nl = strlen(name);
    while (*p)
    {
        const char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (n > kl + 1 + nl && strncmp(p, kind, kl) == 0 && p[kl] == ' ' &&
            strncmp(p + kl + 1, name, nl) == 0 && (p[kl + 1 + nl] == ' '))
        {
            if (n >= cap)
            {
                n = cap - 1;
            }
            memcpy(line, p, n);
            line[n] = 0;
            if (n && line[n - 1] == '\r')
            {
                line[n - 1] = 0;
            }
            return line;
        }
        if (!end)
        {
            break;
        }
        p = end + 1;
    }
    return NULL;
}

/*
 * Is the cause an open line gives written up? The line must cite "BUGS.md X<number>" and
 * BUGS.md must have a heading "### X<number> " for it. Returns 1, or 0 with the reason
 * printed.
 */
static int cause_is_written_up(const char *name, const char *line)
{
    const char *p = strstr(line, "BUGS.md ");
    char id[16];
    char heading[32];
    size_t n = 0;

    if (p == NULL)
    {
        printf("FAILED  %s: its open line cites no BUGS.md entry\n", name);
        return 0;
    }
    p += 8;
    while (n + 1 < sizeof id && ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')))
    {
        id[n++] = *p++;
    }
    id[n] = 0;
    snprintf(heading, sizeof heading, "### %s ", id);
    if (n < 2 || strstr(bugs_text, heading) == NULL)
    {
        printf("FAILED  %s: its open line cites BUGS.md %s, which has no entry there\n", name, id);
        return 0;
    }
    return 1;
}

/*
 * The libraries the real link of a single probe had: "planc", "mon+planc" or "none".
 *
 * Rule: the line of the probe in tests/ndlink/whole/LIST or in tests/ndlink/order/LIST
 *   says it (the word after the name); a probe in neither had PLANC-LIB.
 * Why the second list counts: a module WITHOUT a main program is closed by ND Linker B01
 *   without an auto job, so without the library (order/LIST: "CHATARR none CHATARR").
 *   Until 2026-10-12 only whole/LIST was read here, CHATARR was linked WITH the library,
 *   which gave modules for some of its 304 undefined names, and the domain was reported
 *   as differing "in the header sizes" - a fault of this test, not of the linker.
 */
static const char *libraries_of(const char *name)
{
    static char libs[32];
    const char *lists[2];
    size_t nl = strlen(name);
    int k;

    lists[0] = whole_list;
    lists[1] = order_list;
    for (k = 0; k < 2; k++)
    {
        const char *p = lists[k];
        while (p && *p)
        {
            if (strncmp(p, name, nl) == 0 && p[nl] == ' ' && sscanf(p + nl, "%31s", libs) == 1)
            {
                return libs;
            }
            p = strchr(p, '\n');
            if (p)
            {
                p++;
            }
        }
    }
    return "planc";
}

/* ------------------------------------------------------------------------------------ */
/* One domain                                                                            */
/* ------------------------------------------------------------------------------------ */

static const char *assembler;
static int via_nrf; /* DOMAINS_VIA_NRF is set: see load_source_object */

/* The two runs (with and without DOMAINS_VIA_NRF) may run at once under ctest -j: each has its
 * own work folder. */
static const char *work_suffix(void)
{
    return via_nrf ? "-nrf" : "";
}
static int passed;
static int failed;
static int open_count;
static int not_run;
static int refused_count;
static int written_count; /* of the open ones: held to their stated places */

/* The names of the domains this run judged, for the check that no real domain file
 * dropped out (the head of this file). */
#define MAX_JUDGED 2000
static char judged_names[MAX_JUDGED][64]; /* as long as a domain name (name[64]) */
static int njudged;

static void note_judged(const char *name)
{
    if (njudged < MAX_JUDGED)
    {
        snprintf(judged_names[njudged++], sizeof judged_names[0], "%s", name);
    }
}

static int was_judged(const char *name)
{
    int i;
    for (i = 0; i < njudged; i++)
    {
        if (strcmp(judged_names[i], name) == 0)
        {
            return 1;
        }
    }
    return 0;
}

/* The file a library word of a line names, from its environment variable. */
static const char *library_path(const char *word, const char **variable)
{
    *variable = strcmp(word, "planc") == 0    ? "NDLINK_PLANC_LIB"
                : strcmp(word, "mon") == 0    ? "NDLINK_MON_LIB"
                : strcmp(word, "xmp") == 0    ? "NDLINK_XMP_LIB"
                : strcmp(word, "screen") == 0 ? "NDLINK_SCREEN_LIB"
                : strcmp(word, "vtm") == 0    ? "NDLINK_VTM_LIB"
                                              : NULL;
    return *variable ? getenv(*variable) : NULL;
}

/* ------------------------------------------------------------------------------------ */
/* One link, kept: the domain file in memory and every address field in it               */
/* ------------------------------------------------------------------------------------ */

/* One address field the loader filled (link.h, ndl_watch_fields). */
typedef struct
{
    char area;       /* 'P' or 'D': the segment the field lies in                   */
    uint32_t offset; /* in that segment                                             */
    unsigned nbytes;
    int kind;         /* NDL_FIELD_PROGRAM, _DATA or _SYMBOL                         */
    char target;      /* what its value is an address in - 'P' or 'D' - or 'U' for a
                              name nobody defined; set when the link is finished          */
    uint8_t name[64]; /* NDL_FIELD_SYMBOL: the name                                  */
    unsigned name_len;
    size_t seq; /* the order of loading: of two at one place the later counts  */
} dfield;

typedef struct
{
    ndl_linker *l; /* to be destroyed by free_linked                              */
    uint8_t *file; /* the whole domain file                                       */
    size_t len;
    dfield *fields; /* after the link: sorted by area and offset, one per place    */
    size_t nfields;
    size_t capfields;
    int broken; /* no memory, or a name that does not fit dfield.name          */
} linked;

static void free_linked(linked *k)
{
    ndl_destroy(k->l);
    free(k->file);
    free(k->fields);
    memset(k, 0, sizeof *k);
}

static void keep_field(void *ctx, const ndl_field *f)
{
    linked *k = (linked *)ctx;
    dfield *d;

    if (k->nfields == k->capfields)
    {
        size_t want = k->capfields ? k->capfields * 2 : 1024;
        dfield *nf = (dfield *)realloc(k->fields, want * sizeof *nf);
        if (nf == NULL)
        {
            k->broken = 1;
            return;
        }
        k->fields = nf;
        k->capfields = want;
    }
    d = &k->fields[k->nfields];
    memset(d, 0, sizeof *d);
    d->area = f->area;
    d->offset = f->offset;
    d->nbytes = f->nbytes;
    d->kind = f->kind;
    d->seq = k->nfields;
    if (f->kind == NDL_FIELD_SYMBOL)
    {
        if (f->name_len > sizeof d->name)
        {
            k->broken = 1;
            return;
        }
        memcpy(d->name, f->name, f->name_len);
        d->name_len = f->name_len;
    }
    k->nfields++;
}

static int dfield_order(const void *pa, const void *pb)
{
    const dfield *a = (const dfield *)pa;
    const dfield *b = (const dfield *)pb;
    if (a->area != b->area)
    {
        return a->area == 'P' ? -1 : 1;
    }
    if (a->offset != b->offset)
    {
        return a->offset < b->offset ? -1 : 1;
    }
    if (a->seq != b->seq)
    {
        return a->seq < b->seq ? -1 : 1;
    }
    return 0;
}

/* Sort the fields, keep the one loaded last at each place, and say for each what its
 * value is an address in. */
static void finish_fields(linked *k)
{
    size_t i;
    size_t n = 0;

    if (k->nfields == 0)
    {
        return;
    }
    qsort(k->fields, k->nfields, sizeof *k->fields, dfield_order);
    for (i = 0; i < k->nfields; i++)
    {
        if (i + 1 < k->nfields && k->fields[i + 1].area == k->fields[i].area &&
            k->fields[i + 1].offset == k->fields[i].offset)
        {
            continue;
        }
        k->fields[n++] = k->fields[i];
    }
    k->nfields = n;
    for (i = 0; i < k->nfields; i++)
    {
        dfield *d = &k->fields[i];
        size_t s;
        if (d->kind == NDL_FIELD_PROGRAM)
        {
            d->target = 'P';
        }
        else if (d->kind == NDL_FIELD_DATA)
        {
            d->target = 'D';
        }
        else
        {
            const uint8_t *nm;
            unsigned nl;
            int defined;
            int is_data;
            uint32_t value;
            d->target = 'U';
            for (s = 0; ndl_symbol_at(k->l, s, &nm, &nl, &defined, &is_data, &value); s++)
            {
                if (defined && nl == d->name_len && (nl == 0 || memcmp(nm, d->name, nl) == 0))
                {
                    d->target = is_data ? 'D' : 'P';
                    break;
                }
            }
        }
    }
}

/* Loads one source's object into the linker: the real compiler's golden object, or one made
 * here (planc, nd500-as). Returns 0, or -1 after a message. */
static int load_source_object(const char *name, ndl_linker *l, const char *source,
                              int real_objects)
{
    /* our objects of the source, one per module (tests/common/nd500objs.h); static: too
     * many bytes for the stack */
    static char objs[ND500_MAX_OBJECTS][ND500_OBJECT_PATH];
    char work[1024];
    char obj[1100];
    char as_input[1100];
    char as_log[1100];
    char failed[ND500_OBJECT_PATH + 100];
    int as_rc;
    unsigned nobjs = 0;
    unsigned k;
    size_t obj_len = 0;
    uint8_t *bytes;

    if (real_objects)
    {
        snprintf(obj, sizeof obj, "%s/bytes/golden/%s.NRF", DOMAINS_TESTS_DIR, base_name(source));
        bytes = read_file(obj, &obj_len);
        if (bytes == NULL || ndl_load(l, source, bytes, obj_len, NDL_LOAD) != 0)
        {
            printf("FAILED  %s: the real object %s: %s\n", name, obj,
                   bytes == NULL ? "cannot be read" : ndl_error(l));
            free(bytes);
            return -1;
        }
        free(bytes);
        return 0;
    }
    snprintf(work, sizeof work, "%s%s/%s.%s", DOMAINS_WORK_DIR, work_suffix(), name,
             base_name(source));
    snprintf(obj, sizeof obj, "%s.o", work);
    remove(obj);
    if (planc_compile(source, work) != 0)
    {
        printf("FAILED  %s: planc did not compile %s (%s.planc.log)\n", name, source, work);
        return -1;
    }
    /* -L: see bytes_nd500.c, "nd500-as IS CALLED WITH -L" (BUGS.md C6). One text per
     * module, one object each, loaded in the order of the modules (nd500objs.h). */
    snprintf(as_input, sizeof as_input, "%s.s", work);
    snprintf(as_log, sizeof as_log, "%s.as.log", work);
    as_rc = nd500_assemble_all(assembler, as_input, as_log, objs, &nobjs, failed, sizeof failed);
    if (as_rc != 0)
    {
        /* Print the exit status and what nd500-as wrote: a failure seen once under load
         * and not again (BUGS.md P8) left no message, so its cause is not known. */
        size_t log_len = 0;
        uint8_t *log_text = as_rc == -1 ? NULL : read_file(as_log, &log_len);
        /* as_rc is what runcmd_to_log returns: the raw wait status on Linux (exit 3 is
         * 768), the exit code on Windows; -1: planc's texts are not there */
        printf("FAILED  %s: nd500-as failed on %s (status %d, %s)\n", name, failed, as_rc,
               log_text == NULL ? "no log" : "its messages follow");
        if (log_text != NULL)
        {
            printf("%.*s\n", log_len > 4000 ? 4000 : (int)log_len, (const char *)log_text);
            free(log_text);
        }
        return -1;
    }
    for (k = 0; k < nobjs; k++)
    {
        bytes = read_file(objs[k], &obj_len);
        if (bytes == NULL)
        {
            printf("FAILED  %s: cannot read %s\n", name, objs[k]);
            return -1;
        }
        if (via_nrf)
        {
            /* DOMAINS_VIA_NRF: the object goes through the converter
             * (src/ndtools/ndlink/emitnrf.c) and the loader reads the NRF module it made, as
             * the real linker would. The domain must be the real file all the same. */
            uint8_t *nrf = NULL;
            size_t nrf_len = 0;
            char why[256];
            if (ndl_emit_nrf(bytes, obj_len, source, NRF_LANG_PLANC, &nrf, &nrf_len, why,
                             sizeof why) != 0)
            {
                printf("FAILED  %s: the converter: %s\n", name, why);
                free(bytes);
                return -1;
            }
            if (ndl_load(l, source, nrf, nrf_len, NDL_LOAD) != 0)
            {
                printf("FAILED  %s: the converted object: %s\n", name, ndl_error(l));
                free(nrf);
                free(bytes);
                return -1;
            }
            free(nrf);
        }
        else if (ndl_load_aout(l, source, bytes, obj_len, NRF_LANG_PLANC) != 0)
        {
            printf("FAILED  %s: %s\n", name, ndl_error(l));
            free(bytes);
            return -1;
        }
        free(bytes);
    }
    return 0;
}

/* Loads the libraries of a "+" list into the linker. Returns 0, -1 after a message, or
 * NOT_RUN when a library file is not given. */
static int load_chain_libraries(const char *name, ndl_linker *l, const char *libs)
{
    char liblist[64];
    char *word;

    snprintf(liblist, sizeof liblist, "%s", libs);
    for (word = strtok(liblist, "+"); word != NULL; word = strtok(NULL, "+"))
    {
        const char *variable = NULL;
        const char *path;
        size_t lib_len = 0;
        uint8_t *lib;

        if (strcmp(word, "none") == 0)
        {
            continue;
        }
        path = library_path(word, &variable);
        if (variable == NULL)
        {
            printf("FAILED  %s: the list names the library \"%s\"\n", name, word);
            return -1;
        }
        if (path == NULL)
        {
            printf("NOT RUN %s: %s is not set\n", name, variable);
            return NOT_RUN;
        }
        lib = read_file(path, &lib_len);
        if (lib == NULL || ndl_load(l, word, lib, lib_len, NDL_LOAD_LIBRARY) != 0)
        {
            printf("FAILED  %s: library %s: %s\n", name, word,
                   lib == NULL ? "cannot be read" : ndl_error(l));
            free(lib);
            return -1;
        }
        free(lib);
    }
    return 0;
}

/*
 * Link one domain and keep it: the objects of the sources in their order, then the
 * libraries. With `real_objects` set the objects are the REAL compiler's
 * (tests/bytes/golden/NAME.NRF for every source), else they are made here: planc,
 * nd500-as. With `watch` set every address field is kept too.
 *
 * Returns 0 and fills `k` (to be given back with free_linked), -1 the chain did not get to
 * a domain (printed), NOT_RUN a library is missing.
 */
/*
 * LINKS OF tests/ndlink/order MADE BY TODAY'S nd500x
 *
 * Rule: the same rule as src/ndtools/ndlink/tests/test_oracle.c, "LINKS OF
 *   tests/ndlink/order MADE BY TODAY'S nd500x". A domain named in
 *   tests/ndlink/order/NEWER-ND500X was written by ND Linker B01 under an nd500x that gives
 *   the linker's table segment 0, the domain file segment 1 (ndlink's default, as on
 *   SINTRAN III) and a LINKLOCK that is not 0. Such a link keeps ndlink's default segments,
 *   so every ELINK of its link information must come out 082020xxH as the real one. Its
 *   LINKLOCK (bytes 0 to 3, "a random number", LM 8958-8964) is the only thing not
 *   compared: the real one must not be 0 and ours must be DOM_LINKLOCK, then the real four
 *   bytes are put over ours (newer_lock).
 * Evidence: BUGS.md B31 - the real chain run again on 2026-12-14 (nd500x a730a9a) gave
 *   08H in every ELINK and LINKLOCK 00010000H / 00020000H for LK01 and FW01, where the
 *   older LK01.packed has 18H and 0.
 */
static int newer_nd500x(const char *real_path)
{
    char path[1100];
    char want[64];
    const char *slash = strrchr(real_path, '/');
    const char *dot;
    size_t len = 0;
    size_t pos = 0;
    int found = 0;
    uint8_t *list;

    if (strstr(real_path, "/ndlink/order/") == NULL || slash == NULL)
    {
        return 0;
    }
    dot = strrchr(slash, '.');
    if (dot == NULL || (size_t)(dot - slash - 1) >= sizeof want)
    {
        return 0;
    }
    memcpy(want, slash + 1, (size_t)(dot - slash - 1));
    want[dot - slash - 1] = '\0';
    snprintf(path, sizeof path, "%s/ndlink/order/NEWER-ND500X", DOMAINS_TESTS_DIR);
    list = read_file(path, &len);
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
        found = line[0] != '#' && strcmp(line, want) == 0;
    }
    free(list);
    return found;
}

/* The LINKLOCK rule of newer_nd500x: checks the real LINKLOCK (bytes 0 to 3 of the packed
 * file, whose first stretch starts at the first byte that is not zero) is not 0 and ours
 * is DOM_LINKLOCK, then puts the real four bytes over ours. Returns 0, or -1 (printed). */
static int newer_lock(const char *name, uint8_t *ours, size_t ours_len, const uint8_t *packed,
                      size_t packed_len)
{
    uint8_t real_lock[4] = {0, 0, 0, 0};
    uint32_t first_at;
    uint32_t first_len;
    uint32_t p;

    if (packed_len < 24 || ours_len < 4)
    {
        printf("FAILED  %s: the packed real domain is too short for a LINKLOCK\n", name);
        return -1;
    }
    first_at = ((uint32_t)packed[12] << 24) | ((uint32_t)packed[13] << 16) |
               ((uint32_t)packed[14] << 8) | packed[15];
    first_len = ((uint32_t)packed[16] << 24) | ((uint32_t)packed[17] << 16) |
                ((uint32_t)packed[18] << 8) | packed[19];
    for (p = first_at; p < 4u && p - first_at < first_len && 20u + (p - first_at) < packed_len;
         p++)
    {
        real_lock[p] = packed[20u + (p - first_at)];
    }
    if ((real_lock[0] | real_lock[1] | real_lock[2] | real_lock[3]) == 0)
    {
        printf("FAILED  %s: named in NEWER-ND500X but its real LINKLOCK is 0\n", name);
        return -1;
    }
    if ((((uint32_t)ours[0] << 24) | ((uint32_t)ours[1] << 16) | ((uint32_t)ours[2] << 8) |
         ours[3]) != (uint32_t)DOM_LINKLOCK)
    {
        printf("FAILED  %s: our LINKLOCK is not DOM_LINKLOCK\n", name);
        return -1;
    }
    memcpy(ours, real_lock, 4);
    return 0;
}

static int link_chain(const char *name, const char *libs, char sources[][512], int nsources,
                      int real_objects, int watch, const char *real_path, linked *k)
{
    ndl_domain d;
    int i;
    int result = -1;
    FILE *f = NULL;
    ndl_linker *l;

    memset(k, 0, sizeof *k);
    l = k->l = ndl_create(NULL, NULL);
    if (l == NULL)
    {
        return -1;
    }
    /* The segments the real linker had for its table and for the domain file. The real
     * domains of tests/ndlink/whole were made again with nd500x 137005f (commit e86c3716,
     * docs/measurements/realnrf-segments-2026-12-01.md), which gives ND Linker B01
     * SINTRAN III's segments 0 and 1, ndlink's default (PLAN.md Q5); lane 2 gave the same
     * bytes. Those of tests/ndlink/order and tests/ndlink/chat were made under nd500x
     * before 57f6143: table segment 2, domain file segment 3. */
    if (strstr(real_path, "/ndlink/whole/") == NULL && !newer_nd500x(real_path) &&
        ndl_set_linker_segments(l, LIT_ND500X_TABLE_SEGMENT, NDL_ND500X_FILE_SEGMENT) != 0)
    {
        return -1;
    }
    if (watch)
    {
        ndl_watch_fields(l, keep_field, k);
    }
    for (i = 0; i < nsources; i++)
    {
        if (load_source_object(name, l, sources[i], real_objects) != 0)
        {
            goto done;
        }
    }
    result = load_chain_libraries(name, l, libs);
    if (result != 0)
    {
        goto done;
    }
    result = -1;
    if (ndl_close(l, &d) != 0)
    {
        printf("FAILED  %s: %s\n", name, ndl_error(l));
        goto done;
    }
    k->len = dom_file_size(&d);
    k->file = (uint8_t *)malloc(k->len);
    f = tmpfile();
    if (k->file == NULL || f == NULL || dom_write(f, &d) != 0 || fseek(f, 0, SEEK_SET) != 0 ||
        fread(k->file, 1, k->len, f) != k->len)
    {
        printf("FAILED  %s: the domain file could not be written and read back\n", name);
        goto done;
    }
    if (k->broken)
    {
        printf("FAILED  %s: the address fields of the link could not be kept (no memory, "
               "or a name of more than 64 letters)\n",
               name);
        goto done;
    }
    finish_fields(k);
    result = 0;

done:
    if (f != NULL)
    {
        fclose(f);
    }
    if (result != 0)
    {
        free_linked(k);
    }
    return result;
}

/* The packed real domain at `real_path` (to be freed), or NULL after saying why. */
static uint8_t *read_real(const char *name, const char *real_path, size_t *real_len)
{
    uint8_t *real = read_file(real_path, real_len);
    if (real == NULL)
    {
        printf("FAILED  %s: no real domain file (%s)\n", name, real_path);
    }
    return real;
}

/*
 * Compile the sources, link the objects and the libraries, and compare the domain file
 * with the packed real one at `real_path`.
 *
 * Returns 0 the same file, 1 another file (the first differences are printed when `show`
 * is set), -1 the chain did not get to a domain (printed), NOT_RUN a library is missing.
 */
static int one_domain(const char *name, const char *libs, char sources[][512], int nsources,
                      const char *real_path, int show)
{
    linked k;
    uint8_t *real;
    size_t real_len = 0;
    uint64_t diff;
    int result = link_chain(name, libs, sources, nsources, 0, 0, real_path, &k);

    if (result != 0)
    {
        return result;
    }
    result = -1;
    real = read_real(name, real_path, &real_len);
    if (real != NULL && newer_nd500x(real_path) &&
        newer_lock(name, k.file, k.len, real, real_len) != 0)
    {
        free(real);
        real = NULL;
    }
    if (real != NULL)
    {
        diff = packed_differences(k.file, k.len, real, real_len, show ? 8 : 0);
        if (diff == UINT64_MAX)
        {
            printf("FAILED  %s: %s is not a packed domain\n", name, real_path);
        }
        else
        {
            if (diff != 0 && show)
            {
                printf("        %s: %" PRIu64 " bytes are not the real file's (link information "
                       "from %" PRIX64 "H, program from %" PRIX64 "H, data from %" PRIX64 "H)\n",
                       name, diff, (uint64_t)DOM_LINK_AT, (uint64_t)DOM_PROGRAM_AT,
                       (uint64_t)DOM_DATA_AT);
            }
            result = diff == 0 ? 0 : 1;
        }
    }
    free(real);
    free_linked(&k);
    return result;
}

/* ------------------------------------------------------------------------------------ */
/* A written difference holds at exact places - in the whole domain file                 */
/* ------------------------------------------------------------------------------------ */

/*
 * THE EXACT PLACES OF AN OPEN DOMAIN
 *
 * Rule: an "open" line of tests/bytes/DOMAINS may end with the places where the PROGRAM
 *   or DATA SEGMENT of our domain is allowed to differ from the real one, in the form the
 *   byte test uses for an object (bytes_nd500.c, "the exact places of a written
 *   difference"):
 *
 *       [places: P2152B -/E5CE00FF C8; P2130B 99/9D C8]
 *
 *   area (P program segment, D data segment) and offset IN THE REAL DOMAIN'S SEGMENT,
 *   octal with a closing B; the real bytes there / our bytes in their stead, hexadecimal,
 *   '-' for none; the BUGS.md entry. A line with such a list is held to it, over the
 *   WHOLE FILE:
 *
 *     the two segments   are laid over each other with the stated places taken out. Every
 *                        stated place must be there as stated. Every other byte must be
 *                        equal - but for an ADDRESS FIELD (the loader says where they
 *                        are, in both links): there both must have a field of the same
 *                        size, and ours must hold the address the real one holds COUNTED
 *                        THROUGH THE PLACES (a real program address t is our t plus the
 *                        bytes ours has more in front of t).
 *     the link           entry by entry: the same names, bits, sizes and links in the
 *     information        same order; the value of an entry counted through the places
 *                        (a program symbol through the program places, a data symbol and
 *                        a waiting place accordingly). The entries the real linker
 *                        leaves behind the list (linkinfo.c) are held the same way.
 *     the header         every byte equal, but four numbers that follow from the places:
 *                        the start address (D8H), the trap handler address (E0H) and the
 *                        sizes of the two segments (290H, 2ACH).
 *     the rest           (the debug area, the gaps) every byte equal; the lengths of the
 *                        two files as the data places give.
 *
 *   Anything else FAILS the test: one byte that is not stated, a stated place that is no
 *   longer there, an address that does not follow from the places.
 * Why: the domain of the chat client is open because its object has six instructions the
 *   real compiler's has not (BUGS.md C8, a written difference). From the first of them on
 *   every program address is another one, so tens of thousands of bytes of the two files
 *   differ - and behind an open line that only says so, any NEW difference would hide: a
 *   wrong entry of the link information, a wrong order, a wrong size. With the places
 *   stated, the line says exactly what may differ and the test holds the rest.
 * How the real side gets its address fields: the real objects (tests/bytes/golden) are
 *   linked here with the same loader, and that link must give the real domain file byte
 *   for byte before anything is compared - else the test fails and says so.
 * Limit: a place is stated in the coordinates of the domain (for the first object loaded
 *   that is the object's offset plus 4, the first load address). Inside a stated place the
 *   bytes are compared as they are; an address that points INTO the real bytes of a place
 *   (not at their start) cannot be counted through and fails. A field with a number added
 *   to a name's value is counted through as the address it gives. There is no count that
 *   is allowed.
 */
typedef struct
{
    char area;       /* 'P' or 'D' */
    uint32_t offset; /* in the real segment */
    uint8_t real[16];
    uint8_t ours[16];
    unsigned nreal;
    unsigned nours;
    char bugs[16];
} dplace;

#define MAX_DPLACES 64

static int dplace_hex(const char **pp, uint8_t *out, unsigned cap, unsigned *n)
{
    const char *p = *pp;
    *n = 0;
    if (*p == '-')
    {
        *pp = p + 1;
        return 1;
    }
    for (;;)
    {
        int c = (unsigned char)p[0];
        int e = (unsigned char)p[1];
        int hi = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        int lo = e >= '0' && e <= '9' ? e - '0' : e >= 'A' && e <= 'F' ? e - 'A' + 10 : -1;
        if (hi < 0)
        {
            break;
        }
        if (lo < 0 || *n >= cap)
        {
            return 0;
        }
        out[(*n)++] = (uint8_t)((hi * 16) + lo);
        p += 2;
    }
    *pp = p;
    return *n > 0;
}

/* Reads the list of places of an open line. Returns their number (0: the line has no
 * list), or -1 with the reason in `why`. */
static int parse_dplaces(const char *line, dplace *pl, int cap, char *why, size_t wcap)
{
    static const char mark[] = "[places:";
    const char *p = strstr(line, mark);
    int n = 0;

    if (p == NULL)
    {
        return 0;
    }
    p += sizeof mark - 1;
    for (;;)
    {
        dplace *x;
        char *end;
        unsigned k = 0;
        int j;

        while (*p == ' ')
        {
            p++;
        }
        if (*p == ']')
        {
            break;
        }
        if (n >= cap)
        {
            snprintf(why, wcap, "more places than the test has room for (%d)", cap);
            return -1;
        }
        x = &pl[n];
        memset(x, 0, sizeof *x);
        if (*p != 'P' && *p != 'D')
        {
            snprintf(why, wcap, "place %d does not start with P or D", n + 1);
            return -1;
        }
        x->area = *p++;
        x->offset = (uint32_t)strtoul(p, &end, 8);
        if (end == p || *end != 'B' || end[1] != ' ')
        {
            snprintf(why, wcap, "place %d: the offset must be octal with a closing B", n + 1);
            return -1;
        }
        p = end + 2;
        if (!dplace_hex(&p, x->real, sizeof x->real, &x->nreal) || *p != '/' ||
            (p++, !dplace_hex(&p, x->ours, sizeof x->ours, &x->nours)) || *p != ' ' ||
            (x->nreal == 0 && x->nours == 0))
        {
            snprintf(why, wcap,
                     "place %d (%c%" PRIo64 "B): the bytes must be REAL/OURS in "
                     "hexadecimal capitals, '-' for none",
                     n + 1, x->area, (uint64_t)x->offset);
            return -1;
        }
        p++;
        while (((*p >= 'A' && *p <= 'Z' && k == 0) || (*p >= '0' && *p <= '9' && k > 0)) &&
               k + 1 < sizeof x->bugs)
        {
            x->bugs[k++] = *p++;
        }
        if (k < 2 || (*p != ';' && *p != ']' && *p != ' '))
        {
            snprintf(why, wcap, "place %d (%c%" PRIo64 "B) names no BUGS.md entry", n + 1, x->area,
                     (uint64_t)x->offset);
            return -1;
        }
        /* the places of one area must come in rising order and not overlap */
        for (j = n - 1; j >= 0; j--)
        {
            if (pl[j].area == x->area)
            {
                break;
            }
        }
        if (j >= 0 && (pl[j].offset + pl[j].nreal > x->offset ||
                       (pl[j].offset == x->offset && pl[j].nreal == 0)))
        {
            snprintf(why, wcap, "place %d (%c%" PRIo64 "B) is not behind the place in front of it",
                     n + 1, x->area, (uint64_t)x->offset);
            return -1;
        }
        n++;
        while (*p == ' ')
        {
            p++;
        }
        if (*p == ';')
        {
            p++;
        }
        else if (*p != ']')
        {
            snprintf(why, wcap, "the list of places has no closing ]");
            return -1;
        }
    }
    if (n == 0)
    {
        snprintf(why, wcap, "the list of places is empty");
        return -1;
    }
    return n;
}

/* Where the real offset `t` of `area` lies in ours, counted through the places. Returns 0
 * when t lies inside the real bytes of a place (not at their start). */
static int through_dplaces(const dplace *pl, int n, char area, uint32_t t, uint32_t *ours)
{
    int64_t delta = 0;
    int i;
    for (i = 0; i < n; i++)
    {
        const dplace *x = &pl[i];
        if (x->area != area)
        {
            continue;
        }
        if (x->nreal == 0 ? x->offset <= t : x->offset + x->nreal <= t)
        {
            delta += (int64_t)x->nours - (int64_t)x->nreal;
        }
        else if (x->offset < t)
        {
            return 0;
        }
    }
    *ours = (uint32_t)((int64_t)t + delta);
    return 1;
}

/* The same for a full address: one in the segment both parts of the domain have
 * (NDL_DEFAULT_SEGMENT) is counted through, any other number stays as it is. */
static int address_through(const dplace *pl, int n, char area, uint32_t real, uint32_t *ours)
{
    uint32_t off;
    if (NDL_SEGMENT_OF(real) != NDL_DEFAULT_SEGMENT)
    {
        *ours = real;
        return 1;
    }
    if (!through_dplaces(pl, n, area, NDL_OFFSET_OF(real), &off))
    {
        return 0;
    }
    *ours = ((uint32_t)NDL_DEFAULT_SEGMENT << NDL_OFFSET_BITS) | off;
    return 1;
}

static uint32_t dbe32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static int dbad;       /* differences found by the exact comparison of one domain */
static int dbad_quiet; /* 1 while the rule is tried on made-up bytes: count, do not print */

static void unstated(const char *name, const char *fmt, ...)
{
    va_list ap;
    if (dbad++ >= 40 || dbad_quiet)
    {
        return;
    }
    printf("    %s: ", name);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

/* The field of `k` at `offset` of `area`, or NULL. *at is where the search goes on: the
 * fields are sorted and the offsets asked for only rise. */
static const dfield *dfield_at(const linked *k, char area, uint32_t offset, size_t *at)
{
    while (*at < k->nfields)
    {
        const dfield *f = &k->fields[*at];
        /* reached; or, looking in the program segment, already among the data fields */
        if (f->area == area ? f->offset >= offset : area == 'P')
        {
            break;
        }
        (*at)++;
    }
    if (*at < k->nfields && k->fields[*at].area == area && k->fields[*at].offset == offset)
    {
        return &k->fields[*at];
    }
    return NULL;
}

/* One segment through the places. `rb`, `ob` are the segments, `rl`, `ol` their sizes in
 * the two headers. Counts the places found as stated in *held. */
static void compare_segment(const char *name, const linked *real, const linked *ours, char area,
                            const uint8_t *rb, uint32_t rl, const uint8_t *ob, uint32_t ol,
                            const dplace *pl, int n, int *held)
{
    const char *what = area == 'P' ? "program" : "data";
    uint32_t ri = 0;
    uint32_t oi = 0;
    size_t fr = 0;
    size_t fo = 0;
    int k = 0;

    while (k < n && pl[k].area != area)
    {
        k++;
    }
    for (;;)
    {
        const dfield *rf;
        const dfield *of;

        if (k < n && pl[k].offset == ri)
        {
            const dplace *x = &pl[k];
            if (ri + x->nreal > rl || memcmp(rb + ri, x->real, x->nreal) != 0)
            {
                unstated(name,
                         "the place %c%" PRIo64 "B is stated with real bytes the real domain "
                         "does not have there",
                         area, (uint64_t)x->offset);
            }
            else if (oi + x->nours > ol || memcmp(ob + oi, x->ours, x->nours) != 0)
            {
                unstated(name,
                         "the place %c%" PRIo64 "B is stated with bytes of ours that ours "
                         "does not have there (our offset %" PRIo64 "B)",
                         area, (uint64_t)x->offset, (uint64_t)oi);
            }
            else
            {
                (*held)++;
            }
            ri += x->nreal;
            oi += x->nours;
            for (k++; k < n && pl[k].area != area; k++)
                ;
            continue;
        }
        if (ri >= rl || oi >= ol)
        {
            break;
        }
        if (k < n && pl[k].offset < ri)
        {
            unstated(name, "the place %c%" PRIo64 "B lies inside an address field", area,
                     (uint64_t)pl[k].offset);
            for (k++; k < n && pl[k].area != area; k++)
                ;
            continue;
        }
        rf = dfield_at(real, area, ri, &fr);
        of = dfield_at(ours, area, oi, &fo);
        if (rf != NULL || of != NULL)
        {
            uint32_t rv;
            uint32_t ov;
            uint32_t want = 0;
            unsigned nb = rf != NULL ? rf->nbytes : of->nbytes;
            if (rf == NULL || of == NULL || rf->nbytes != 4 || of->nbytes != 4 ||
                rf->target != of->target || ri + 4 > rl || oi + 4 > ol)
            {
                unstated(name,
                         "%s %" PRIo64 "B (ours %" PRIo64
                         "B): an address field on one side only, or "
                         "of another size, or to another kind of thing",
                         what, (uint64_t)ri, (uint64_t)oi);
            }
            else
            {
                rv = dbe32(rb + ri);
                ov = dbe32(ob + oi);
                if (rf->target == 'U')
                {
                    want = rv;
                }
                if ((rf->target != 'U' && !address_through(pl, n, rf->target, rv, &want)) ||
                    want != ov)
                {
                    unstated(name,
                             "%s %" PRIo64 "B (ours %" PRIo64 "B): the address %08" PRIX64
                             "H against our "
                             "%08" PRIX64 "H is not what the stated places give",
                             what, (uint64_t)ri, (uint64_t)oi, (uint64_t)rv, (uint64_t)ov);
                }
            }
            ri += nb;
            oi += nb;
            continue;
        }
        if (rb[ri] != ob[oi])
        {
            unstated(name, "%s %" PRIo64 "B %02X/%02X (ours at %" PRIo64 "B) is not a stated place",
                     what, (uint64_t)ri, rb[ri], ob[oi], (uint64_t)oi);
        }
        ri++;
        oi++;
    }
    for (; k < n; k++)
    {
        if (pl[k].area == area)
        {
            unstated(name,
                     "the place %c%" PRIo64 "B was not reached: it lies behind the end of "
                     "the %s segment",
                     area, (uint64_t)pl[k].offset, what);
        }
    }
    if (ri != rl || oi != ol)
    {
        unstated(name,
                 "the sizes of the %s segment do not follow from the stated places: "
                 "real %" PRIu64 " bytes, ours %" PRIu64,
                 what, (uint64_t)rl, (uint64_t)ol);
    }
}

/*
 * The link information through the places: the list, and behind it what the real linker
 * leaves there (linkinfo.c, lit_build: up to 274 bytes moved for the last entry). Both
 * are a row of entries - 4 bytes link, name length, three bytes of bits and language, the
 * value, the size, two bytes, the name (linkinfo.h) - and every byte must be equal but the
 * value, which is an address: of a place that waits (UDEF: in the data area when DREF is
 * set) or of the symbol (a data symbol when DSYM is set).
 */
static void compare_link_information(const char *name, const uint8_t *rf, const uint8_t *of,
                                     const dplace *pl, int n)
{
    const uint8_t *r = rf + DOM_LINK_AT;
    const uint8_t *o = of + DOM_LINK_AT;
    uint32_t size = dbe32(rf + DOM_OFF_LINK_SZ);
    uint32_t p = 0;
    uint32_t last = 0;
    uint32_t end;
    uint32_t i;

    if (dbe32(of + DOM_OFF_LINK_SZ) != size)
    {
        unstated(name,
                 "the size of the link information is %" PRIX64 "H, the real one %" PRIX64 "H",
                 (uint64_t)dbe32(of + DOM_OFF_LINK_SZ), (uint64_t)size);
        return;
    }
    if (size == 0)
    {
        return;
    }
    /* `end`: one past the last byte the real linker can have written - the 274 bytes
     * moved for the last entry of the list, found by going down the list first. */
    while (p + LIT_END_BYTES < size)
    { /* the four zero bytes that end the list */
        last = p;
        p += LIT_ENTRY_HEAD + r[p + LIT_OFF_SL];
    }
    end = last + LIT_MOVE_BYTES;
    p = 0;
    while (p < end)
    {
        uint32_t sl = r[p + LIT_OFF_SL];
        unsigned flags = r[p + LIT_OFF_FLAGS];
        char area;
        uint32_t want = 0;

        /* (At p = size - 4 the four zero bytes that end the list lie on top of the link
         * of the first entry behind it; from there on the entries are the ones left
         * behind, and they are held like those of the list.) */
        for (i = 0; i < LIT_ENTRY_HEAD + sl && p + i < end; i++)
        {
            if (i >= LIT_OFF_VAL && i < LIT_OFF_SIZ)
            {
                continue; /* the value: below */
            }
            if (r[p + i] != o[p + i])
            {
                unstated(name,
                         "link information %" PRIX64 "H: %02X, the real linker wrote %02X "
                         "(byte %" PRIu64 " of the entry at %" PRIX64 "H)",
                         (uint64_t)(p + i), o[p + i], r[p + i], (uint64_t)i, (uint64_t)p);
            }
        }
        if (p + LIT_OFF_SIZ <= end)
        {
            /* The VAL of an entry is an address, and which area it lies in depends on the
             * kind of entry (linkinfo.h, byte 07B): an UNDEFINED entry holds the place that
             * refers, in the data area if DREF is set; a DEFINED entry holds the symbol's
             * value, in the data area if DSYM is set. */
            area = (flags & LIT_FLAG_UDEF) ? ((flags & LIT_FLAG_DREF) ? 'D' : 'P')
                                           : ((flags & LIT_FLAG_DSYM) ? 'D' : 'P');
            if (!address_through(pl, n, area, dbe32(r + p + LIT_OFF_VAL), &want) ||
                want != dbe32(o + p + LIT_OFF_VAL))
            {
                unstated(name,
                         "link information %" PRIX64 "H: the value %08" PRIX64 "H against the real "
                         "%08" PRIX64 "H is not what the stated places give",
                         (uint64_t)(p + LIT_OFF_VAL), (uint64_t)dbe32(o + p + LIT_OFF_VAL),
                         (uint64_t)dbe32(r + p + LIT_OFF_VAL));
            }
        }
        else
        {
            /* the value is cut off by the end of what was moved: byte for byte */
            for (i = LIT_OFF_VAL; i < LIT_OFF_SIZ && p + i < end; i++)
            {
                if (r[p + i] != o[p + i])
                {
                    unstated(name,
                             "link information %" PRIX64 "H: %02X, the real linker wrote %02X",
                             (uint64_t)(p + i), o[p + i], r[p + i]);
                }
            }
        }
        p += LIT_ENTRY_HEAD + sl;
    }
    /* behind that the area is empty in both */
    for (i = end; i < DOM_PROGRAM_AT - DOM_LINK_AT; i++)
    {
        if (r[i] != o[i])
        {
            unstated(name, "link information %" PRIX64 "H: %02X, the real linker wrote %02X",
                     (uint64_t)i, o[i], r[i]);
            break;
        }
    }
}

/* The header: every byte, but the four numbers that follow from the places. */
static void compare_exact_header(const char *name, const linked *real, const linked *ours,
                                 const dplace *pl, int n)
{
    static const struct
    {
        uint32_t at;
        char area;
        int is_size;
    } moved[4] = {{DOM_OFF_STADDR, 'P', 0},
                  {DOM_OFF_THA, 'D', 0},
                  {DOM_OFF_SEGMENT_TABLE + (NDL_DEFAULT_SEGMENT * DOM_SEGMENT_ENTRY) + DOM_SEG_SZ,
                   'P', 1},
                  {DOM_OFF_SEGMENT_TABLE + (NDL_DEFAULT_SEGMENT * DOM_SEGMENT_ENTRY) +
                       DOM_SEGMENT_PART + DOM_SEG_SZ,
                   'D', 1}};
    uint32_t want;
    uint32_t i;
    int m;
    for (i = 0; i < DOM_HEADER_BYTES; i++)
    {
        for (m = 0; m < 4; m++)
        {
            if (i >= moved[m].at && i < moved[m].at + 4)
            {
                break;
            }
        }
        if (m == 4 && ours->file[i] != real->file[i])
        {
            unstated(name, "header byte %" PRIX64 "H is %02X, the real linker wrote %02X",
                     (uint64_t)i, ours->file[i], real->file[i]);
        }
    }
    for (m = 0; m < 4; m++)
    {
        uint32_t rv = dbe32(real->file + moved[m].at);
        uint32_t ov = dbe32(ours->file + moved[m].at);
        int ok = moved[m].is_size ? through_dplaces(pl, n, moved[m].area, rv, &want)
                                  : (rv == NDL_NO_START_ADDRESS
                                         ? (want = rv, 1)
                                         : address_through(pl, n, moved[m].area, rv, &want));
        if (!ok || want != ov)
        {
            unstated(name,
                     "header %" PRIX64 "H: %08" PRIX64 "H against the real %08" PRIX64
                     "H is not what the "
                     "stated places give",
                     (uint64_t)moved[m].at, (uint64_t)ov, (uint64_t)rv);
        }
    }
}

/* The program and data segments of both domains against the stated places. Counts the places
 * found in *held. */
static void compare_exact_segments(const char *name, const linked *real, const linked *ours,
                                   const dplace *pl, int n, int *held)
{
    uint32_t at = DOM_OFF_SEGMENT_TABLE + (NDL_DEFAULT_SEGMENT * DOM_SEGMENT_ENTRY);
    uint32_t rps = dbe32(real->file + at + DOM_SEG_SZ);
    uint32_t ops = dbe32(ours->file + at + DOM_SEG_SZ);
    uint32_t rds = dbe32(real->file + at + DOM_SEGMENT_PART + DOM_SEG_SZ);
    uint32_t ods = dbe32(ours->file + at + DOM_SEGMENT_PART + DOM_SEG_SZ);

    if (rps > DOM_DATA_AT - DOM_PROGRAM_AT || ops > DOM_DATA_AT - DOM_PROGRAM_AT ||
        DOM_DATA_AT + (size_t)rds != real->len || DOM_DATA_AT + (size_t)ods != ours->len)
    {
        unstated(name, "the sizes in a header do not fit the file");
    }
    else
    {
        uint32_t i;
        compare_segment(name, real, ours, 'P', real->file + DOM_PROGRAM_AT, rps,
                        ours->file + DOM_PROGRAM_AT, ops, pl, n, held);
        /* behind the program segment both files are empty up to the data segment */
        for (i = 0; i < DOM_DATA_AT - DOM_PROGRAM_AT; i++)
        {
            if ((i >= rps && real->file[DOM_PROGRAM_AT + i] != 0) ||
                (i >= ops && ours->file[DOM_PROGRAM_AT + i] != 0))
            {
                unstated(name, "a byte behind the program segment is not zero");
                break;
            }
        }
        compare_segment(name, real, ours, 'D', real->file + DOM_DATA_AT, rds,
                        ours->file + DOM_DATA_AT, ods, pl, n, held);
    }
}

/*
 * Compare our domain of an open line that states its places with the real one, exactly.
 * Returns 0 everything follows from the places (printed as "written"), 1 not (printed),
 * 2 the two files are the same file, -1 / NOT_RUN as one_domain.
 */
static int exact_domain(const char *name, const char *libs, char sources[][512], int nsources,
                        const char *real_path, const dplace *pl, int n)
{
    linked ours;
    linked real;
    uint8_t *packed;
    size_t packed_len = 0;
    int held = 0;
    int result;
    int r;

    r = link_chain(name, libs, sources, nsources, 0, 1, real_path, &ours);
    if (r != 0)
    {
        return r;
    }
    r = link_chain(name, libs, sources, nsources, 1, 1, real_path, &real);
    if (r != 0)
    {
        free_linked(&ours);
        return r;
    }
    /* The real side must BE the real file, or its address fields say nothing. */
    packed = read_real(name, real_path, &packed_len);
    if (packed != NULL && newer_nd500x(real_path) &&
        (newer_lock(name, real.file, real.len, packed, packed_len) != 0 ||
         newer_lock(name, ours.file, ours.len, packed, packed_len) != 0))
    {
        free(packed);
        packed = NULL;
    }
    if (packed == NULL || packed_differences(real.file, real.len, packed, packed_len, 3) != 0)
    {
        if (packed != NULL)
        {
            printf("FAILED  %s: the REAL objects (tests/bytes/golden) linked here do not "
                   "give the real domain file, so the places cannot be held\n",
                   name);
        }
        free(packed);
        free_linked(&ours);
        free_linked(&real);
        return -1;
    }
    free(packed);
    if (ours.len == real.len && memcmp(ours.file, real.file, real.len) == 0)
    {
        free_linked(&ours);
        free_linked(&real);
        return 2;
    }

    dbad = 0;
    compare_exact_header(name, &real, &ours, pl, n);
    /* The debug area and the gap in front of the link information: equal, byte for byte. */
    if (memcmp(ours.file + DOM_HEADER_BYTES, real.file + DOM_HEADER_BYTES,
               DOM_LINK_AT - DOM_HEADER_BYTES) != 0)
    {
        unstated(name, "a byte between the header and the link information differs");
    }
    compare_link_information(name, real.file, ours.file, pl, n);
    compare_exact_segments(name, &real, &ours, pl, n, &held);
    if (dbad == 0 && held != n)
    {
        unstated(name, "%d of the %d stated places were found", held, n);
    }
    if (dbad != 0)
    {
        printf("FAILED  %s: the domain differs from the real one in %d %s that the places "
               "of its open line do not give\n",
               name, dbad, dbad == 1 ? "thing" : "things");
        result = 1;
    }
    else
    {
        printf("written %s: the domain differs from the real file at the %d stated places "
               "and in the addresses that follow from them, and in nothing else\n",
               name, n);
        result = 0;
    }
    free_linked(&ours);
    free_linked(&real);
    return result;
}

/*
 * The rule above tried on made-up bytes, so that a change that makes the comparison accept
 * what it must refuse fails the test. Returns the number of trials that went wrong.
 *
 * The made-up domain: ours has four bytes more at 2B of the program segment (a place) and
 * 09H for 05H at 10B (a place); an address field behind the first place points at program
 * 12B, which is 16B in ours; the link information has one program symbol at 12B.
 */
static int exact_selftest(void)
{
    static const char list[] = "x [places: P2B -/EEEEEEEE C8; P10B 05/09 C8]";
    static const uint8_t rseg[12] = {0xAA, 0xBB, 0x08, 0,    0,    0x0A,
                                     0xC1, 0xC2, 0x05, 0xD1, 0xD2, 0xD3};
    static const uint8_t oseg[16] = {0xAA, 0xBB, 0xEE, 0xEE, 0xEE, 0xEE, 0x08, 0,
                                     0,    0x0E, 0xC1, 0xC2, 0x09, 0xD1, 0xD2, 0xD3};
    static const uint8_t entry[20] = {0x18, 0x20, 0x20, 0x14, 2, 0x02, 2, 0x00, 0x08, 0,
                                      0,    0x0A, 0,    0,    0, 0,    0, 0,    'A',  'B'};
    dplace pl[8];
    char why[100];
    dfield rfield;
    dfield ofield;
    linked real;
    linked ours;
    uint8_t seg[16];
    uint8_t *rfile;
    uint8_t *ofile;
    int n;
    int held;
    int wrong = 0;

    n = parse_dplaces(list, pl, 8, why, sizeof why);
    if (n != 2 || pl[0].nours != 4 || pl[1].real[0] != 0x05 ||
        parse_dplaces("[places: P10B 05/09 C8; P2B -/EE C8]", pl + 4, 4, why, sizeof why) != -1 ||
        parse_dplaces("[places: P2B 05/09]", pl + 4, 4, why, sizeof why) != -1 ||
        parse_dplaces("no list", pl + 4, 4, why, sizeof why) != 0)
    {
        return 1;
    }
    memset(&real, 0, sizeof real);
    memset(&ours, 0, sizeof ours);
    memset(&rfield, 0, sizeof rfield);
    rfield.area = 'P';
    rfield.offset = 2;
    rfield.nbytes = 4;
    rfield.kind = NDL_FIELD_PROGRAM;
    rfield.target = 'P';
    ofield = rfield;
    ofield.offset = 6;
    real.fields = &rfield;
    ours.fields = &ofield;
    real.nfields = ours.nfields = 1;

#define TRIAL(expect_good, change)                                                                 \
    do                                                                                             \
    {                                                                                              \
        memcpy(seg, oseg, sizeof seg);                                                             \
        change;                                                                                    \
        dbad = 0;                                                                                  \
        held = 0;                                                                                  \
        compare_segment(NULL, &real, &ours, 'P', rseg, sizeof rseg, seg, sizeof seg, pl, n,        \
                        &held);                                                                    \
        if ((dbad == 0 && held == n) != (expect_good))                                             \
            wrong++;                                                                               \
    } while (0)

    dbad_quiet = 1;
    TRIAL(1, (void)0);
    TRIAL(0, seg[9] = 0x0A);  /* the address not counted through the place */
    TRIAL(0, seg[10] = 0xC0); /* a byte that is no stated place            */
    TRIAL(0, seg[12] = 0x05); /* a stated place that is not there          */
    TRIAL(0, seg[2] = 0xEF);  /* a stated place with other bytes           */
    ours.nfields = 0;
    TRIAL(0, (void)0); /* an address field on one side only         */
    ours.nfields = 1;
#undef TRIAL

    rfile = (uint8_t *)calloc(1, DOM_PROGRAM_AT);
    ofile = (uint8_t *)calloc(1, DOM_PROGRAM_AT);
    if (rfile == NULL || ofile == NULL)
    {
        free(rfile);
        free(ofile);
        dbad_quiet = 0;
        return wrong + 1;
    }
    rfile[DOM_OFF_LINK_SZ + 3] = ofile[DOM_OFF_LINK_SZ + 3] = 24;
    memcpy(rfile + DOM_LINK_AT, entry, sizeof entry);
    memcpy(ofile + DOM_LINK_AT, entry, sizeof entry);
    /* behind the list: a copy of an entry, as the real linker leaves one - its link lies
     * under the four zero bytes that end the list (at 20), the rest from 24 on */
    memcpy(rfile + DOM_LINK_AT + 24, entry + 4, sizeof entry - 4);
    memcpy(ofile + DOM_LINK_AT + 24, entry + 4, sizeof entry - 4);

#define TRIAL(expect_good, at, value)                                                              \
    do                                                                                             \
    {                                                                                              \
        uint8_t keep = ofile[DOM_LINK_AT + (at)];                                                  \
        ofile[DOM_LINK_AT + (at)] = (value);                                                       \
        dbad = 0;                                                                                  \
        compare_link_information(NULL, rfile, ofile, pl, n);                                       \
        if ((dbad == 0) != (expect_good))                                                          \
            wrong++;                                                                               \
        ofile[DOM_LINK_AT + (at)] = keep;                                                          \
    } while (0)

    ofile[DOM_LINK_AT + 11] = 0x0E; /* the value, counted through the place */
    ofile[DOM_LINK_AT + 31] = 0x0E; /* and in the copy behind the list       */
    TRIAL(1, 0, entry[0]);
    TRIAL(0, 11, 0x0A);  /* the value as the real file has it     */
    TRIAL(0, 7, 0x04);   /* another bit                           */
    TRIAL(0, 19, 'C');   /* another name                          */
    TRIAL(0, 31, 0x0A);  /* the value of the entry left behind    */
    TRIAL(0, 200, 0x01); /* a byte behind the list                */
    TRIAL(0, 400, 0x01); /* a byte behind what the linker moved   */
#undef TRIAL
    dbad_quiet = 0;
    free(rfile);
    free(ofile);
    return wrong;
}

/* Judge one domain against the two lists. */
static void judge(const char *name, const char *libs, char sources[][512], int nsources,
                  const char *real_path)
{
    char line[4096];
    const char *open_line = domains_line("open", name, line, sizeof line);
    dplace places[MAX_DPLACES];
    int nplaces = 0;
    int r;

    note_judged(name);
    if (open_line != NULL && !cause_is_written_up(name, open_line))
    {
        failed++;
        return;
    }
    /* An open line that states its places is held to them, over the whole file. */
    if (open_line != NULL)
    {
        char why[200];
        int i;
        nplaces = parse_dplaces(open_line, places, MAX_DPLACES, why, sizeof why);
        if (nplaces < 0)
        {
            printf("FAILED  %s: the places of its open line: %s\n", name, why);
            failed++;
            return;
        }
        for (i = 0; i < nplaces; i++)
        {
            char heading[32];
            snprintf(heading, sizeof heading, "### %s ", places[i].bugs);
            if (strstr(bugs_text, heading) == NULL)
            {
                printf("FAILED  %s: the place %c%" PRIo64 "B cites BUGS.md %s, which has no entry "
                       "there\n",
                       name, places[i].area, (uint64_t)places[i].offset, places[i].bugs);
                failed++;
                return;
            }
        }
    }
    if (nplaces > 0)
    {
        r = exact_domain(name, libs, sources, nsources, real_path, places, nplaces);
        if (r == NOT_RUN)
        {
            not_run++;
        }
        else if (r == 0)
        {
            open_count++;
            written_count++;
        }
        else
        {
            if (r == 2)
            {
                printf("FAILED  %s: the domain is the real file now - take its open line "
                       "out of tests/bytes/DOMAINS\n",
                       name);
            }
            failed++;
        }
        return;
    }
    r = one_domain(name, libs, sources, nsources, real_path, open_line == NULL);
    if (r == NOT_RUN)
    {
        not_run++;
    }
    else if (open_line != NULL)
    {
        if (r == 0)
        {
            printf("FAILED  %s: the domain is the real file now - take its open line out "
                   "of tests/bytes/DOMAINS\n",
                   name);
            failed++;
        }
        else
        {
            printf("open    %s:%s\n", name, strstr(open_line, "BUGS.md") - 1);
            open_count++;
        }
    }
    else if (r == 0)
    {
        passed++;
    }
    else
    {
        if (r == 1)
        {
            printf("FAILED  %s: the domain file is not the real one\n", name);
        }
        failed++;
    }
}

static int exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        return 0;
    }
    fclose(f);
    return 1;
}

/* For the check that no real domain file dropped out: one file of a folder. */
struct coverage
{
    const char *folder; /* "ndlink/whole", for the message */
    const char *suffix;
    const char *open_text; /* tests/bytes/OPEN */
    size_t open_len;
};

static void real_domain_is_covered(void *ctx, const char *name)
{
    const struct coverage *c = (const struct coverage *)ctx;
    if (was_judged(name) || covered_live_line(c->open_text, c->open_len, NULL, 0, name) ||
        covered_live_line(domains_text, strlen(domains_text), "notours", 1, name))
    {
        return;
    }
    printf("FAILED  %s: tests/%s/%s%s is a real domain file and nothing covers it - it is "
           "no probe of tests/bytes/MATCH, no live \"link\", \"refused\" or \"notours\" "
           "line of tests/bytes/DOMAINS names it and it is no probe of tests/bytes/OPEN (a "
           "line that starts with # does not count)\n",
           name, c->folder, name, c->suffix);
    failed++;
}

/* The probes of MATCH, one object each. The text is cut up in place. */
static void judge_match_probes(char *match)
{
    char *p;
    for (p = match; p != NULL && *p;)
    {
        char sources[MAX_PARTS][512];
        char line[1024];
        char real[1200];
        const char *name;
        char *next = strchr(p, '\n');
        size_t n;

        /* cut the line out by hand: one_domain() uses strtok for the library words */
        if (next != NULL)
        {
            *next++ = 0;
        }
        n = strlen(p);
        while (n > 0 && (p[n - 1] == '\r' || p[n - 1] == ' '))
        {
            p[--n] = 0;
        }
        name = base_name(p);
        if (p[0] != '#' && p[0] != 0 && domains_line("link", name, line, sizeof line) == NULL)
        {
            /* (a probe with a link line of its own name is taken by that line below) */
            snprintf(sources[0], sizeof sources[0], "oracle/%s", p);
            snprintf(real, sizeof real, "%s/ndlink/whole/%s.packed", DOMAINS_TESTS_DIR, name);
            if (!exists(real))
            {
                snprintf(real, sizeof real, "%s/ndlink/order/%s.packed", DOMAINS_TESTS_DIR, name);
            }
            judge(name, libraries_of(name), sources, 1, real);
        }
        p = next;
    }
}

/* The link lines: "link NAME LIBRARIES SOURCE ...". */
static void judge_link_lines(void)
{
    char *p;
    for (p = domains_text; *p;)
    {
        char line[1024];
        char name[64];
        char libs[64];
        char real[1200];
        char sources[MAX_PARTS][512];
        char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        int nsources = 0;
        int used = 0;
        char *q;

        if (n >= sizeof line)
        {
            n = sizeof line - 1;
        }
        memcpy(line, p, n);
        line[n] = 0;
        p = end ? end + 1 : p + strlen(p);
        if (strncmp(line, "link ", 5) != 0)
        {
            continue;
        }
        if (sscanf(line + 5, "%63s %63s%n", name, libs, &used) != 2)
        {
            printf("FAILED  a link line of tests/bytes/DOMAINS has no name and library\n");
            failed++;
            continue;
        }
        for (q = strtok(line + 5 + used, " \r"); q != NULL && nsources < MAX_PARTS;
             q = strtok(NULL, " \r"))
        {
            snprintf(sources[nsources++], sizeof sources[0], "%s", q);
        }
        snprintf(real, sizeof real, "%s/ndlink/order/%s.packed", DOMAINS_TESTS_DIR, name);
        if (!exists(real))
        {
            snprintf(real, sizeof real, "%s/ndlink/chat/%s.real-domain", DOMAINS_TESTS_DIR, name);
        }
        if (nsources == 0)
        {
            printf("FAILED  %s: its link line names no source\n", name);
            failed++;
            continue;
        }
        judge(name, libs, sources, nsources, real);
    }
}

/*
 * The "refused" lines: "refused NAME SOURCE BUGS.md Xn: why" - planc does not compile
 * the source yet, so there is no object of ours and no domain. The line is held to
 * what it says: the BUGS.md entry must exist, and planc must really refuse the
 * source; when it compiles, the line fails the test until the probe is put into
 * tests/bytes/MATCH or tests/bytes/OPEN.
 */
static void judge_refused_lines(void)
{
    char *p;
    for (p = domains_text; *p;)
    {
        char line[1024];
        char name[64];
        char source[512];
        char work[1024];
        char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);

        if (n >= sizeof line)
        {
            n = sizeof line - 1;
        }
        memcpy(line, p, n);
        line[n] = 0;
        p = end ? end + 1 : p + strlen(p);
        if (strncmp(line, "refused ", 8) != 0)
        {
            continue;
        }
        if (sscanf(line + 8, "%63s %511s", name, source) != 2)
        {
            printf("FAILED  a refused line of tests/bytes/DOMAINS has no name and source\n");
            failed++;
            continue;
        }
        note_judged(name);
        if (!cause_is_written_up(name, line))
        {
            failed++;
            continue;
        }
        snprintf(work, sizeof work, "%s%s/%s.refused", DOMAINS_WORK_DIR, work_suffix(), name);
        if (planc_compile(source, work) == 0)
        {
            printf("FAILED  %s: planc compiles %s now - take its refused line out of "
                   "tests/bytes/DOMAINS and put the probe into tests/bytes/MATCH or "
                   "tests/bytes/OPEN\n",
                   name, source);
            failed++;
        }
        else
        {
            printf("refused %s:%s\n", name, strstr(line, "BUGS.md") - 1);
            refused_count++;
        }
    }
}

/* No real domain file may drop out without a word (the head of this file). */
static void check_real_domain_coverage(void)
{
    static const struct
    {
        const char *folder;
        const char *suffix;
    } folders[] = {{"ndlink/whole", ".packed"},
                   {"ndlink/order", ".packed"},
                   {"ndlink/chat", ".real-domain"}};
    char path[1200];
    struct coverage c;
    size_t k;

    snprintf(path, sizeof path, "%s/bytes/OPEN", DOMAINS_TESTS_DIR);
    c.open_text = (char *)read_file(path, &c.open_len);
    if (c.open_text == NULL)
    {
        printf("FAILED  cannot read tests/bytes/OPEN\n");
        failed++;
    }
    for (k = 0; c.open_text != NULL && k < sizeof folders / sizeof folders[0]; k++)
    {
        c.folder = folders[k].folder;
        c.suffix = folders[k].suffix;
        snprintf(path, sizeof path, "%s/%s", DOMAINS_TESTS_DIR, folders[k].folder);
        if (covered_each_file(path, folders[k].suffix, real_domain_is_covered, &c) <= 0)
        {
            printf("FAILED  the folder tests/%s cannot be read or holds no real domain "
                   "file\n",
                   folders[k].folder);
            failed++;
        }
    }
    free((void *)c.open_text);
}

int main(void)
{
    char path[1200];
    size_t len = 0;
    char *match;

    setvbuf(stdout, NULL, _IOLBF, 0);
    via_nrf = getenv("DOMAINS_VIA_NRF") != NULL;
    assembler = getenv("ND500_AS");
    if (assembler == NULL || assembler[0] == 0)
    {
        assembler = "nd500-as";
    }
    if (!have_program(assembler))
    {
        printf("NOT RUN: the nd500-as assembler was not found (on the PATH, or named by "
               "ND500_AS)\n");
        return NOT_RUN;
    }
    if (getenv("NDLINK_PLANC_LIB") == NULL)
    {
        printf("NOT RUN: NDLINK_PLANC_LIB does not name PLANC-LIB.NRF\n");
        return NOT_RUN;
    }

    snprintf(path, sizeof path, "%s/bytes/MATCH", DOMAINS_TESTS_DIR);
    match = (char *)read_file(path, &len);
    snprintf(path, sizeof path, "%s/bytes/DOMAINS", DOMAINS_TESTS_DIR);
    domains_text = (char *)read_file(path, &len);
    bugs_text = (char *)read_file(DOMAINS_BUGS_FILE, &len);
    snprintf(path, sizeof path, "%s/ndlink/whole/LIST", DOMAINS_TESTS_DIR);
    whole_list = (char *)read_file(path, &len);
    snprintf(path, sizeof path, "%s/ndlink/order/LIST", DOMAINS_TESTS_DIR);
    order_list = (char *)read_file(path, &len);
    if (match == NULL || domains_text == NULL || bugs_text == NULL || whole_list == NULL ||
        order_list == NULL)
    {
        printf("FAILED  cannot read tests/bytes/MATCH, tests/bytes/DOMAINS, BUGS.md, "
               "tests/ndlink/whole/LIST or tests/ndlink/order/LIST\n");
        free(match);
        free(domains_text);
        free(bugs_text);
        free(whole_list);
        free(order_list);
        return 1;
    }

    /* The exact comparison of an open domain must refuse what it must refuse. */
    {
        int wrong = exact_selftest();
        if (wrong != 0)
        {
            printf("FAILED  the comparison through stated places accepts what it must "
                   "refuse, or refuses what it must accept (%d trials on made-up bytes)\n",
                   wrong);
            failed++;
        }
    }

    judge_match_probes(match);
    judge_link_lines();
    judge_refused_lines();
    check_real_domain_coverage();

    printf("%d domains from our whole chain are the real file, %d open (%d of them held "
           "to their stated places), %d refused by planc, %d failed, %d not run\n",
           passed, open_count, written_count, refused_count, failed, not_run);
    free(match);
    free(domains_text);
    free(bugs_text);
    free(whole_list);
    free(order_list);
    if (failed != 0)
    {
        return 1;
    }
    return not_run != 0 ? NOT_RUN : 0;
}
