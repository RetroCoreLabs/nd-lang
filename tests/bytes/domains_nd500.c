/*
 * domains_nd500.c - is the DOMAIN FILE our whole chain makes the file the real chain makes?
 *
 *   ours   plancc NAME.PLNC -> assembly text -> nd500-as -L -> a.out object(s)
 *          -> the loader of ndlink (src/ndlink) with the real libraries -> the domain file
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
 * order of the orders in an nd500-as object shows (BUGS.md N18; src/ndlink/link.c,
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
 * WHAT IT NEEDS
 *
 *   nd500-as (PATH or ND500_AS) and NDLINK_PLANC_LIB (PLANC-LIB.NRF): without them the
 *   test prints NOT RUN and ends with 77 ("Skipped" in ctest, never passed). A domain
 *   that needs a further library - NDLINK_MON_LIB, NDLINK_XMP_LIB, NDLINK_SCREEN_LIB,
 *   NDLINK_VTM_LIB - is reported NOT RUN by name when the variable is not set, and the
 *   test then ends with 77 unless something failed.
 *
 * Exit status: 0 nothing failed and everything ran, 1 something failed, 77 not run.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dom.h"
#include "link.h"
#include "nrf.h"
#include "packed.h"

#define NOT_RUN 77
#define MAX_PARTS 8

static int run(const char *fmt, ...)
{
    char    cmd[4096];
    va_list ap;
    int     n;
    va_start(ap, fmt);
    n = vsnprintf(cmd, sizeof cmd, fmt, ap);
    va_end(ap);
    if (n < 0 || (size_t)n >= sizeof cmd)
        return -1;
    return system(cmd);
}

/* A whole file with a closing zero (to be freed), or NULL. */
static uint8_t *read_file(const char *path, size_t *len)
{
    FILE    *f = fopen(path, "rb");
    uint8_t *buf;
    long     size;

    if (f == NULL)
        return NULL;
    if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fclose(f);
        return NULL;
    }
    buf = (uint8_t *)malloc((size_t)size + 1);
    if (buf == NULL || fread(buf, 1, (size_t)size, f) != (size_t)size) {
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

static char *domains_text;     /* tests/bytes/DOMAINS, or "" */
static char *bugs_text;        /* BUGS.md */
static char *whole_list;       /* tests/ndlink/whole/LIST */

/* The line of DOMAINS that starts with `kind` and names `name`; NULL if there is none.
 * The line is copied into `line`. */
static const char *domains_line(const char *kind, const char *name, char *line, size_t cap)
{
    const char *p = domains_text;
    size_t      kl = strlen(kind), nl = strlen(name);
    while (*p) {
        const char *end = strchr(p, '\n');
        size_t      n = end ? (size_t)(end - p) : strlen(p);
        if (n > kl + 1 + nl && strncmp(p, kind, kl) == 0 && p[kl] == ' ' &&
            strncmp(p + kl + 1, name, nl) == 0 && (p[kl + 1 + nl] == ' ')) {
            if (n >= cap)
                n = cap - 1;
            memcpy(line, p, n);
            line[n] = 0;
            if (n && line[n - 1] == '\r')
                line[n - 1] = 0;
            return line;
        }
        if (!end)
            break;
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
    char        id[16], heading[32];
    size_t      n = 0;

    if (p == NULL) {
        printf("FAILED  %s: its open line cites no BUGS.md entry\n", name);
        return 0;
    }
    p += 8;
    while (n + 1 < sizeof id && ((*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9')))
        id[n++] = *p++;
    id[n] = 0;
    snprintf(heading, sizeof heading, "### %s ", id);
    if (n < 2 || strstr(bugs_text, heading) == NULL) {
        printf("FAILED  %s: its open line cites BUGS.md %s, which has no entry there\n",
               name, id);
        return 0;
    }
    return 1;
}

/* The libraries the real link of a single probe had: "planc" or "mon+planc". */
static const char *libraries_of(const char *name)
{
    static char libs[32];
    const char *p = whole_list;
    size_t      nl = strlen(name);
    while (p && *p) {
        if (strncmp(p, name, nl) == 0 && p[nl] == ' ' &&
            sscanf(p + nl, "%31s", libs) == 1)
            return libs;
        p = strchr(p, '\n');
        if (p)
            p++;
    }
    return "planc";
}

/* ------------------------------------------------------------------------------------ */
/* One domain                                                                            */
/* ------------------------------------------------------------------------------------ */

static const char *assembler;
static int passed, failed, open_count, not_run;

/* The file a library word of a line names, from its environment variable. */
static const char *library_path(const char *word, const char **variable)
{
    *variable = strcmp(word, "planc") == 0 ? "NDLINK_PLANC_LIB"
              : strcmp(word, "mon") == 0 ? "NDLINK_MON_LIB"
              : strcmp(word, "xmp") == 0 ? "NDLINK_XMP_LIB"
              : strcmp(word, "screen") == 0 ? "NDLINK_SCREEN_LIB"
              : strcmp(word, "vtm") == 0 ? "NDLINK_VTM_LIB" : NULL;
    return *variable ? getenv(*variable) : NULL;
}

/*
 * Compile the sources, link the objects and the libraries, and compare the domain file
 * with the packed real one at `real_path`.
 *
 * Returns 0 the same file, 1 another file (the first differences are printed when `show`
 * is set), -1 the chain did not get to a domain (printed), NOT_RUN a library is missing.
 */
static int one_domain(const char *name, const char *libs, char sources[][512],
                      int nsources, const char *real_path, int show)
{
    ndl_linker *l = ndl_create(NULL, NULL);
    ndl_domain  d;
    uint8_t    *ours = NULL, *real = NULL;
    size_t      len = 0, real_len = 0;
    char        liblist[64];
    char       *word;
    int         i, result = -1;
    FILE       *f = NULL;

    if (l == NULL)
        return -1;
    for (i = 0; i < nsources; i++) {
        char     work[1024], obj[1100];
        size_t   obj_len = 0;
        uint8_t *bytes;

        snprintf(work, sizeof work, "%s/%s.%s", DOMAINS_WORK_DIR, name,
                 base_name(sources[i]));
        snprintf(obj, sizeof obj, "%s.o", work);
        remove(obj);
        if (run("\"%s\" -I \"%s\" \"%s/%s.PLNC\" -o \"%s.s\" > \"%s.plancc.log\" 2>&1",
                DOMAINS_PLANCC, DOMAINS_INCLUDE_DIR, DOMAINS_TESTS_DIR, sources[i], work,
                work) != 0) {
            printf("FAILED  %s: plancc did not compile %s (%s.plancc.log)\n", name,
                   sources[i], work);
            goto done;
        }
        /* -L: see bytes_nd500.c, "nd500-as IS CALLED WITH -L" (BUGS.md C6). */
        if (run("\"%s\" -L -o \"%s\" \"%s.s\" > \"%s.as.log\" 2>&1", assembler, obj, work,
                work) != 0 || (bytes = read_file(obj, &obj_len)) == NULL) {
            printf("FAILED  %s: nd500-as failed on %s.s\n", name, work);
            goto done;
        }
        if (ndl_load_aout(l, sources[i], bytes, obj_len, NRF_LANG_PLANC) != 0) {
            printf("FAILED  %s: %s\n", name, ndl_error(l));
            free(bytes);
            goto done;
        }
        free(bytes);
    }
    snprintf(liblist, sizeof liblist, "%s", libs);
    for (word = strtok(liblist, "+"); word != NULL; word = strtok(NULL, "+")) {
        const char *variable = NULL;
        const char *path;
        size_t      lib_len = 0;
        uint8_t    *lib;

        if (strcmp(word, "none") == 0)
            continue;
        path = library_path(word, &variable);
        if (variable == NULL) {
            printf("FAILED  %s: the list names the library \"%s\"\n", name, word);
            goto done;
        }
        if (path == NULL) {
            printf("NOT RUN %s: %s is not set\n", name, variable);
            result = NOT_RUN;
            goto done;
        }
        lib = read_file(path, &lib_len);
        if (lib == NULL || ndl_load(l, word, lib, lib_len, NDL_LOAD_LIBRARY) != 0) {
            printf("FAILED  %s: library %s: %s\n", name, word,
                   lib == NULL ? "cannot be read" : ndl_error(l));
            free(lib);
            goto done;
        }
        free(lib);
    }
    if (ndl_close(l, &d) != 0) {
        printf("FAILED  %s: %s\n", name, ndl_error(l));
        goto done;
    }
    len  = dom_file_size(&d);
    ours = (uint8_t *)malloc(len);
    f    = tmpfile();
    if (ours == NULL || f == NULL || dom_write(f, &d) != 0 ||
        (rewind(f), fread(ours, 1, len, f)) != len) {
        printf("FAILED  %s: the domain file could not be written and read back\n", name);
        goto done;
    }
    real = read_file(real_path, &real_len);
    if (real == NULL) {
        printf("FAILED  %s: no real domain file (%s)\n", name, real_path);
        goto done;
    }
    {
        unsigned long diff = packed_differences(ours, len, real, real_len, show ? 8 : 0);
        if (diff == (unsigned long)-1) {
            printf("FAILED  %s: %s is not a packed domain\n", name, real_path);
            goto done;
        }
        if (diff != 0 && show)
            printf("        %s: %lu bytes are not the real file's (link information "
                   "from %lXH, program from %lXH, data from %lXH)\n", name, diff,
                   (unsigned long)DOM_LINK_AT, (unsigned long)DOM_PROGRAM_AT,
                   (unsigned long)DOM_DATA_AT);
        result = diff == 0 ? 0 : 1;
    }

done:
    if (f != NULL)
        fclose(f);
    free(ours);
    free(real);
    ndl_destroy(l);
    return result;
}

/* Judge one domain against the two lists. */
static void judge(const char *name, const char *libs, char sources[][512], int nsources,
                  const char *real_path)
{
    char        line[1024];
    const char *open_line = domains_line("open", name, line, sizeof line);
    int         r;

    if (open_line != NULL && !cause_is_written_up(name, open_line)) {
        failed++;
        return;
    }
    r = one_domain(name, libs, sources, nsources, real_path, open_line == NULL);
    if (r == NOT_RUN) {
        not_run++;
    } else if (open_line != NULL) {
        if (r == 0) {
            printf("FAILED  %s: the domain is the real file now - take its open line out "
                   "of tests/bytes/DOMAINS\n", name);
            failed++;
        } else {
            printf("open    %s:%s\n", name, strstr(open_line, "BUGS.md") - 1);
            open_count++;
        }
    } else if (r == 0) {
        passed++;
    } else {
        if (r == 1)
            printf("FAILED  %s: the domain file is not the real one\n", name);
        failed++;
    }
}

static int exists(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
        return 0;
    fclose(f);
    return 1;
}

int main(void)
{
    char   path[1200];
    size_t len = 0;
    char  *match, *p;

    setvbuf(stdout, NULL, _IOLBF, 0);
    assembler = getenv("ND500_AS");
    if (assembler == NULL || assembler[0] == 0)
        assembler = "nd500-as";
    if (run("\"%s\" --help > /dev/null 2>&1", assembler) != 0 &&
        run("command -v \"%s\" > /dev/null 2>&1", assembler) != 0) {
        printf("NOT RUN: the nd500-as assembler was not found (on the PATH, or named by "
               "ND500_AS)\n");
        return NOT_RUN;
    }
    if (getenv("NDLINK_PLANC_LIB") == NULL) {
        printf("NOT RUN: NDLINK_PLANC_LIB does not name PLANC-LIB.NRF\n");
        return NOT_RUN;
    }

    snprintf(path, sizeof path, "%s/bytes/MATCH", DOMAINS_TESTS_DIR);
    match = (char *)read_file(path, &len);
    snprintf(path, sizeof path, "%s/bytes/DOMAINS", DOMAINS_TESTS_DIR);
    domains_text = (char *)read_file(path, &len);
    bugs_text    = (char *)read_file(DOMAINS_BUGS_FILE, &len);
    snprintf(path, sizeof path, "%s/ndlink/whole/LIST", DOMAINS_TESTS_DIR);
    whole_list = (char *)read_file(path, &len);
    if (match == NULL || domains_text == NULL || bugs_text == NULL || whole_list == NULL) {
        printf("FAILED  cannot read tests/bytes/MATCH, tests/bytes/DOMAINS, BUGS.md or "
               "tests/ndlink/whole/LIST\n");
        free(match);
        free(domains_text);
        free(bugs_text);
        free(whole_list);
        return 1;
    }

    /* The probes of MATCH, one object each. */
    for (p = match; p != NULL && *p;) {
        char        sources[MAX_PARTS][512];
        char        line[1024], real[1200];
        const char *name;
        char       *next = strchr(p, '\n');
        size_t      n;

        /* cut the line out by hand: one_domain() uses strtok for the library words */
        if (next != NULL)
            *next++ = 0;
        n = strlen(p);
        while (n > 0 && (p[n - 1] == '\r' || p[n - 1] == ' '))
            p[--n] = 0;
        name = base_name(p);
        if (p[0] != '#' && p[0] != 0 &&
            domains_line("link", name, line, sizeof line) == NULL) {
            /* (a probe with a link line of its own name is taken by that line below) */
            snprintf(sources[0], sizeof sources[0], "oracle/%s", p);
            snprintf(real, sizeof real, "%s/ndlink/whole/%s.packed", DOMAINS_TESTS_DIR,
                     name);
            if (!exists(real))
                snprintf(real, sizeof real, "%s/ndlink/order/%s.packed",
                         DOMAINS_TESTS_DIR, name);
            judge(name, libraries_of(name), sources, 1, real);
        }
        p = next;
    }

    /* The link lines: "link NAME LIBRARIES SOURCE ...". */
    for (p = domains_text; *p;) {
        char  line[1024], name[64], libs[64], real[1200];
        char  sources[MAX_PARTS][512];
        char *end = strchr(p, '\n');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        int   nsources = 0, used = 0;
        char *q;

        if (n >= sizeof line)
            n = sizeof line - 1;
        memcpy(line, p, n);
        line[n] = 0;
        p = end ? end + 1 : p + strlen(p);
        if (strncmp(line, "link ", 5) != 0)
            continue;
        if (sscanf(line + 5, "%63s %63s%n", name, libs, &used) != 2) {
            printf("FAILED  a link line of tests/bytes/DOMAINS has no name and library\n");
            failed++;
            continue;
        }
        for (q = strtok(line + 5 + used, " \r"); q != NULL && nsources < MAX_PARTS;
             q = strtok(NULL, " \r"))
            snprintf(sources[nsources++], sizeof sources[0], "%s", q);
        snprintf(real, sizeof real, "%s/ndlink/order/%s.packed", DOMAINS_TESTS_DIR, name);
        if (!exists(real))
            snprintf(real, sizeof real, "%s/ndlink/chat/%s.real-domain", DOMAINS_TESTS_DIR,
                     name);
        if (nsources == 0) {
            printf("FAILED  %s: its link line names no source\n", name);
            failed++;
            continue;
        }
        judge(name, libs, sources, nsources, real);
    }

    printf("%d domains from our whole chain are the real file, %d open, %d failed, %d "
           "not run\n", passed, open_count, failed, not_run);
    free(match);
    free(domains_text);
    free(bugs_text);
    free(whole_list);
    if (failed != 0)
        return 1;
    return not_run != 0 ? NOT_RUN : 0;
}
