/*
 * e2e_chat.c - the chat client and the chat server of the corpus, linked against the
 * real Norsk Data libraries, and the header of each domain compared with the header the
 * REAL ND Linker B01 wrote for the same program.
 *
 * Two checks for each of the two programs:
 *
 *   A. THE LINKER ALONE. ndlink is given the objects the REAL compiler made (PLANC-500 G;
 *      the NRF files in tests/bytes/golden and tests/ndlink/chat) and the real libraries.
 *      The WHOLE domain file must be the real linker's, byte for byte and to the same
 *      length: header, link information with the bytes the real linker leaves behind its
 *      list, program segment, data segment, trap area. The real file is
 *      tests/ndlink/chat/NAME.real-domain, the domain ND Linker B01 wrote, packed by
 *      tools/oracle/pack-domain.py (packed.h; 73 KB and 42 KB in place of 6 MB each).
 *      The header is compared a second time field by field, so that a difference there
 *      is named (and but for the fields named in tests/ndlink/chat/OPEN).
 *
 *   B. OUR WHOLE CHAIN.
 *        1. planc    every source of the program -> assembly text  (this repository)
 *        2. nd500-as  -L                          -> a.out objects  (pcc-nd500 tool chain)
 *        3. ndlink    the objects, then the libraries in the same order -> domain file
 *      A name that no object and no library defines stops the link: that is the check
 *      "no undefined name". Then the header is compared in the same way as in A, with
 *      two fields left to another test: the size of the program segment and the start
 *      address are sums over the LENGTH OF OUR CODE, and whether our code is the real
 *      compiler's code is what bytes_nd500 checks, module by module (tests/bytes/OPEN
 *      names CHAT and CHATSV with the cause). Here the two are printed with both values
 *      and not judged. Everything else - the size of the data segment and the address
 *      of the trap handler vector among it - must agree.
 *
 * The real headers are the files NAME.real-header in tests/ndlink/chat: the first 4096
 * bytes of the domains PLANC-500 G and ND Linker B01 made from the same sources and the
 * same libraries in the same order (docs/chat/status.md says how).
 *
 * The program is not run here: both programs make an XMSG call first, and that needs a
 * SINTRAN with XMSG (docs/chat/status.md says how far each gets and where).
 *
 * WHAT GOES INTO WHAT comes from the build files of the chat system (CHATCC:MODE and
 * CHATSV:MODE in the NDInsight repository, SINTRAN/XMSG/SINTRAN-CHAT), which are written
 * for the ND-100; the libraries are the ND-500 ones that hold the same routines:
 *
 *   client  CHAT, CHATARR, CHATLIB;  XMP-500-B02, INTERF, COBOL-85-LIB (it holds the VTM
 *           library), MON-CALL-LIB-A00, PLANC-LIB
 *   server  CHATSV, CHATLIB;         XMP-500-B02, MON-CALL-LIB-A00, PLANC-LIB
 *
 * HEADER FIELDS THAT DO NOT AGREE YET are named in tests/ndlink/chat/OPEN, one line per
 * program and field with the BUGS.md entry that is the cause. A byte that differs outside
 * the fields named there fails the test. A field named there that has come to agree fails
 * the test too, with the line to take out - the list may only ever say what is true.
 *
 * The sources and their include files are in this repository (tests/corpus). The
 * libraries are not; they come from environment variables:
 *
 *   NDLINK_PLANC_LIB    PLANC-LIB.NRF
 *   NDLINK_MON_LIB      MON-CALL-LIB-A00.NRF  (Monitor Call Package, ND-210913)
 *   NDLINK_XMP_LIB      XMP-500-B02.NRF       (XMSG for PLANC, ND-10609)
 *   NDLINK_SCREEN_LIB   INTERF.NRF            (PLANC-SCREEN-H for the ND-500) - client only
 *   NDLINK_VTM_LIB      COBOL-85-LIB.NRF      (holds the VTM library)         - client only
 *   ND500_AS            the assembler (nd500-as on the PATH if not set)
 *
 * A program whose libraries are not all given is reported NOT RUN, by name, with the
 * variable that is missing. Nothing was tested for it then and it never counts as passed.
 *
 * Exit status: 0 both programs passed both checks; 1 at least one failed; 77 (ctest:
 * "Skipped") none failed and at least one was not run.
 */
#ifndef _WIN32
/* strict C99 hides fork and setenv, which runcmd.h needs */
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "packed.h"
#include "runcmd.h"
#include "nd500objs.h"

#define NOT_RUN      77
#define HEADER_BYTES 4096

/* One library of a link: the environment variable that names its file. */
typedef struct
{
    const char *env;
    const char *what;
} library;

static const library LIB_XMP = {"NDLINK_XMP_LIB", "XMP-500-B02.NRF"};
static const library LIB_SCREEN = {"NDLINK_SCREEN_LIB", "INTERF.NRF"};
static const library LIB_VTM = {"NDLINK_VTM_LIB", "COBOL-85-LIB.NRF"};
static const library LIB_MON = {"NDLINK_MON_LIB", "MON-CALL-LIB-A00.NRF"};
static const library LIB_PLANC = {"NDLINK_PLANC_LIB", "PLANC-LIB.NRF"};

#define MAX_PARTS 6

typedef struct
{
    const char *name;                    /* the domain, and the name in the OPEN file  */
    const char *sources[MAX_PARTS];      /* in the order of the LOAD lines             */
    const library *libraries[MAX_PARTS]; /* in the order they were given to the linker */
} chat_program;

static const chat_program programs[] = {
    {"CHAT",
     {"CHAT", "CHATARR", "CHATLIB", NULL},
     {&LIB_XMP, &LIB_SCREEN, &LIB_VTM, &LIB_MON, &LIB_PLANC, NULL}},
    {"CHATSV", {"CHATSV", "CHATLIB", NULL}, {&LIB_XMP, &LIB_MON, &LIB_PLANC, NULL}},
    {NULL, {NULL}, {NULL}}};

/*
 * The header fields a difference may lie in. The places are those of the domains ND
 * Linker B01 writes (docs/ndlink/measurements.md section 3); every field is four bytes.
 *
 * follows_code: the field is a sum over the length of the compiled code, so with OUR
 * objects it is the real value only when our code has the real compiler's length. That
 * is checked by bytes_nd500, not here (see the top of this file).
 */
typedef struct
{
    const char *name;
    unsigned offset;
    int follows_code;
} header_field;

static const header_field fields[] = {{"link-information-size", 0x0D4, 0},
                                      {"start-address", 0x0D8, 1},
                                      {"trap-handler-address", 0x0E0, 0},
                                      {"program-size", 0x290, 1},
                                      {"data-size", 0x2AC, 0},
                                      {NULL, 0, 0}};

static const char *assembler;

static int readable(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        return 0;
    }
    fclose(f);
    return 1;
}

/* The first lines of a log file, so that the reason is in the test's own output. */
static void show_log(const char *path)
{
    FILE *f = fopen(path, "rb");
    char line[512];
    int lines = 0;

    if (f == NULL)
    {
        return;
    }
    while (lines < 8 && fgets(line, sizeof line, f) != NULL)
    {
        printf("      %s", line);
        if (strchr(line, '\n') == NULL)
        {
            printf("\n");
        }
        lines++;
    }
    fclose(f);
}

/* Read exactly HEADER_BYTES from the start of a file. 0 if that many were there. */
static int read_header(const char *path, unsigned char *header)
{
    FILE *f = fopen(path, "rb");
    size_t got;

    if (f == NULL)
    {
        return -1;
    }
    got = fread(header, 1, HEADER_BYTES, f);
    fclose(f);
    return got == HEADER_BYTES ? 0 : -1;
}

/*
 * Is "program field" a line of the OPEN file? Lines that start with # and empty lines
 * are comments. What stands after the two names on a line is the cause, for the reader.
 * Returns 1 yes, 0 no, -1 the file cannot be read.
 */
static int is_open(const char *program, const char *field)
{
    FILE *f = fopen(CHAT_GOLDEN_DIR "/OPEN", "rb");
    char line[512];
    char p[64];
    char fld[64];
    int found = 0;

    if (f == NULL)
    {
        return -1;
    }
    while (fgets(line, sizeof line, f) != NULL)
    {
        if (line[0] == '#')
        {
            continue;
        }
        if (sscanf(line, "%63s %63s", p, fld) != 2)
        {
            continue;
        }
        if (strcmp(p, program) == 0 && strcmp(fld, field) == 0)
        {
            found = 1;
        }
    }
    fclose(f);
    return found;
}

/* The field the byte at "offset" belongs to, or NULL. */
static const header_field *field_at(unsigned offset)
{
    int i;
    for (i = 0; fields[i].name != NULL; i++)
    {
        if (offset >= fields[i].offset && offset < fields[i].offset + 4)
        {
            return &fields[i];
        }
    }
    return NULL;
}

static uint32_t word_at(const unsigned char *header, unsigned offset)
{
    return ((uint32_t)header[offset] << 24) | ((uint32_t)header[offset + 1] << 16) |
           ((uint32_t)header[offset + 2] << 8) | (uint32_t)header[offset + 3];
}

/*
 * Compare a header ndlink wrote with the real one. "who" says which objects went in
 * ("real objects" or "our objects"). With our_code set, the fields that follow the
 * length of the code are printed and not judged. Returns the number of faults, each
 * printed.
 */
static int compare_headers(const char *program, const char *who, int our_code,
                           const unsigned char *ours, const unsigned char *real)
{
    int faults = 0;
    int i;
    unsigned offset;

    /* bytes outside every named field */
    for (offset = 0; offset < HEADER_BYTES; offset++)
    {
        if (ours[offset] != real[offset] && field_at(offset) == NULL)
        {
            printf("FAILED  %s, %s: header byte %XH is %02XH, the real linker wrote %02XH\n",
                   program, who, offset, ours[offset], real[offset]);
            if (++faults >= 8)
            {
                printf("        (more differences not shown)\n");
                return faults;
            }
        }
    }
    /* the named fields */
    for (i = 0; fields[i].name != NULL; i++)
    {
        uint32_t mine = word_at(ours, fields[i].offset);
        uint32_t theirs = word_at(real, fields[i].offset);
        int open;

        if (our_code && fields[i].follows_code)
        {
            printf("  code  %s, %s: %s is %08" PRIX32 "H, the real linker wrote %08" PRIX32
                   "H - %s "
                   "(judged by bytes_nd500, not here)\n",
                   program, who, fields[i].name, mine, theirs,
                   mine == theirs ? "the same" : "our code has another length");
            continue;
        }
        open = is_open(program, fields[i].name);
        if (open < 0)
        {
            printf("FAILED  %s: cannot read %s/OPEN\n", program, CHAT_GOLDEN_DIR);
            return faults + 1;
        }
        if (mine != theirs && !open)
        {
            printf("FAILED  %s, %s: %s is %08" PRIX32 "H, the real linker wrote %08" PRIX32 "H\n",
                   program, who, fields[i].name, mine, theirs);
            faults++;
        }
        else if (mine == theirs && open)
        {
            printf("FAILED  %s, %s: %s agrees with the real linker now (%08" PRIX32 "H). Take the "
                   "line \"%s %s\" out of tests/ndlink/chat/OPEN.\n",
                   program, who, fields[i].name, mine, program, fields[i].name);
            faults++;
        }
        else if (open)
        {
            printf("  open  %s, %s: %s is %08" PRIX32 "H, the real linker wrote %08" PRIX32 "H "
                   "(tests/ndlink/chat/OPEN)\n",
                   program, who, fields[i].name, mine, theirs);
        }
    }
    return faults;
}

/* Read a whole file. Returns the bytes (to be freed) and sets *len, or NULL. */
static unsigned char *read_whole(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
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
    buf = (unsigned char *)malloc(size > 0 ? (size_t)size : 1);
    if (buf != NULL && fread(buf, 1, (size_t)size, f) != (size_t)size)
    {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    if (buf != NULL)
    {
        *len = (size_t)size;
    }
    return buf;
}

/* A list of program arguments: the strings one behind the other, each ended by its zero. */
typedef struct
{
    char text[4096];
    size_t used;
} arglist;

/* Add one argument to a list. 0 if it fitted. */
static int append(arglist *list, const char *arg)
{
    size_t n = strlen(arg) + 1;
    if (n > sizeof list->text - list->used)
    {
        return -1;
    }
    memcpy(list->text + list->used, arg, n);
    list->used += n;
    return 0;
}

/* Put a pointer to each argument of `list` into argv[*n ...]. */
static void list_to_argv(const arglist *list, const char **argv, int *n)
{
    size_t at = 0;
    while (at < list->used)
    {
        argv[(*n)++] = list->text + at;
        at += strlen(list->text + at) + 1;
    }
}

/* Link "objects" with "libs" into NAME.TAG.DOM, read its header, delete the domain.
 * With "real_domain" (the packed domain file of the real linker) the whole file is
 * compared with it first. 0 if the header was read and the whole file, where asked for,
 * is the real one; 1 if the header was read and the whole file is not the real one; -1
 * if there is no header to look at. */
static int link_and_read(const chat_program *prog, const char *tag, const arglist *objects,
                         const arglist *libs, unsigned char *header, const char *real_domain)
{
    char path[1024];
    char log[1100];
    const char *argv[64];
    int n = 0;
    int result = 0;

    snprintf(path, sizeof path, "%s/%s.%s.DOM", CHAT_WORK_DIR, prog->name, tag);
    snprintf(log, sizeof log, "%s/%s.%s.ndlink.log", CHAT_WORK_DIR, prog->name, tag);
    remove(path);
    /* ndlink stops when a name is left undefined and says how many references are open
     * and which name is the first. */
    /* The real domains were made by ND Linker B01 under nd500x: table segment 2, domain
     * file segment 3 (ndlink's default is SINTRAN III's 0 and 1, PLAN.md Q5). */
    argv[n++] = CHAT_NDLINK;
    argv[n++] = "--table-segment";
    argv[n++] = "2";
    argv[n++] = "--file-segment";
    argv[n++] = "3";
    argv[n++] = "-o";
    argv[n++] = path;
    list_to_argv(objects, argv, &n);
    list_to_argv(libs, argv, &n);
    argv[n] = NULL;
    if (runcmd_to_log(argv, log, NULL) != 0)
    {
        printf("FAILED  %s, %s objects: ndlink did not link it\n", prog->name, tag);
        show_log(log);
        return -1;
    }
    if (read_header(path, header) != 0)
    {
        printf("FAILED  %s, %s objects: the domain ndlink wrote is shorter than its header\n",
               prog->name, tag);
        return -1;
    }
    if (real_domain != NULL)
    {
        size_t len = 0;
        size_t packed_len = 0;
        unsigned char *file = read_whole(path, &len);
        unsigned char *packed = read_whole(real_domain, &packed_len);

        if (file == NULL || packed == NULL)
        {
            printf("FAILED  %s, %s objects: cannot read %s\n", prog->name, tag,
                   file == NULL ? "the domain ndlink wrote" : real_domain);
            result = 1;
        }
        else
        {
            uint64_t d = packed_differences(file, len, packed, packed_len, 8);
            if (d != 0)
            {
                printf("FAILED  %s, %s objects: %" PRIu64 " bytes of the domain file are not the "
                       "real linker's (%s)\n",
                       prog->name, tag, d,
                       d == UINT64_MAX ? "the packed real domain cannot be read"
                                       : "the first are printed above");
                result = 1;
            }
            else
            {
                printf("  whole %s, %s objects: all %" PRIu64 " bytes of the domain file are the "
                       "real linker's\n",
                       prog->name, tag, (uint64_t)len);
            }
        }
        free(file);
        free(packed);
    }
    /* the domain is 6 MB of mostly nothing; only its header is needed from here on */
    remove(path);
    return result;
}

enum
{
    PROGRAM_FAILED = 0,
    PROGRAM_PASSED = 1,
    PROGRAM_NOT_RUN = 2
};

/* Our objects of one source, one per module (tests/common/nd500objs.h). Static: too many
 * bytes for the stack. */
static char chat_objs[ND500_MAX_OBJECTS][ND500_OBJECT_PATH];

static int one_program(const chat_program *prog)
{
    arglist objects;
    arglist real_objects;
    arglist libs;
    char path[1024];
    char log[1100];
    char planc_out[1100];
    char as_out[1100];
    const char *planc_argv[9];
    unsigned nobjs = 0;
    unsigned k;
    unsigned char ours[HEADER_BYTES];
    unsigned char real[HEADER_BYTES];
    int i;
    int faults = 0;

    /* the libraries first: without them nothing of this program is tested */
    libs.used = 0;
    for (i = 0; prog->libraries[i] != NULL; i++)
    {
        const library *lib = prog->libraries[i];
        const char *file = getenv(lib->env);

        if (file == NULL || file[0] == '\0')
        {
            printf("NOT RUN %s: it needs %s and %s is not set. NOT TESTED.\n", prog->name,
                   lib->what, lib->env);
            return PROGRAM_NOT_RUN;
        }
        if (!readable(file))
        {
            printf("NOT RUN %s: the file %s names cannot be read. NOT TESTED.\n", prog->name,
                   lib->env);
            return PROGRAM_NOT_RUN;
        }
        if (append(&libs, "-l") != 0 || append(&libs, file) != 0)
        {
            printf("FAILED  %s: the library names are too long\n", prog->name);
            return PROGRAM_FAILED;
        }
    }

    snprintf(path, sizeof path, "%s/%s.real-header", CHAT_GOLDEN_DIR, prog->name);
    if (read_header(path, real) != 0)
    {
        printf("FAILED  %s: cannot read the real linker's header, %s\n", prog->name, path);
        return PROGRAM_FAILED;
    }

    /* A. the linker alone: the real compiler's objects. CHAT.NRF and CHATSV.NRF are the
     *    golden files of the byte test; the two smaller modules lie beside the headers. */
    real_objects.used = 0;
    for (i = 0; prog->sources[i] != NULL; i++)
    {
        snprintf(path, sizeof path, "%s/%s.NRF", CHAT_GOLDEN_DIR, prog->sources[i]);
        if (!readable(path))
        {
            snprintf(path, sizeof path, "%s/%s.NRF", CHAT_REAL_OBJECT_DIR, prog->sources[i]);
        }
        if (!readable(path))
        {
            printf("FAILED  %s: the real compiler's object %s.NRF is in neither "
                   "tests/ndlink/chat nor tests/bytes/golden\n",
                   prog->name, prog->sources[i]);
            return PROGRAM_FAILED;
        }
        if (append(&real_objects, path) != 0)
        {
            printf("FAILED  %s: the object names are too long\n", prog->name);
            return PROGRAM_FAILED;
        }
    }
    snprintf(path, sizeof path, "%s/%s.real-domain", CHAT_GOLDEN_DIR, prog->name);
    {
        int r = link_and_read(prog, "real", &real_objects, &libs, ours, path);
        if (r != 0)
        {
            faults++;
        }
        if (r >= 0) /* the header was read: name the fields that differ, if any */
        {
            faults += compare_headers(prog->name, "real objects", 0, ours, real);
        }
    }

    /* B. our whole chain: compile and assemble every source */
    objects.used = 0;
    for (i = 0; prog->sources[i] != NULL; i++)
    {
        const char *src = prog->sources[i];

        snprintf(log, sizeof log, "%s/%s.%s.planc.log", CHAT_WORK_DIR, prog->name, src);
        snprintf(path, sizeof path, "%s/%s.PLNC", CHAT_SOURCE_DIR, src);
        snprintf(planc_out, sizeof planc_out, "%s/%s.%s.s", CHAT_WORK_DIR, prog->name, src);
        planc_argv[0] = CHAT_PLANCC;
        planc_argv[1] = "-I";
        planc_argv[2] = CHAT_INCLUDE_DIR;
        planc_argv[3] = path;
        planc_argv[4] = "-o";
        planc_argv[5] = planc_out;
        planc_argv[6] = NULL;
        if (runcmd_to_log(planc_argv, log, NULL) != 0)
        {
            printf("FAILED  %s: planc did not compile %s.PLNC\n", prog->name, src);
            show_log(log);
            return PROGRAM_FAILED;
        }
        /* -L: without it nd500-as leaves every name that starts with a capital L out of
         * the object, an exported one too (BUGS.md C6). One text per module, one object
         * each, in the order of the modules (tests/common/nd500objs.h). */
        snprintf(log, sizeof log, "%s/%s.%s.as.log", CHAT_WORK_DIR, prog->name, src);
        if (nd500_assemble_all(assembler, planc_out, log, chat_objs, &nobjs, as_out,
                               sizeof as_out) != 0)
        {
            printf("FAILED  %s: nd500-as failed on the text planc wrote for %s.PLNC (%s)\n",
                   prog->name, src, as_out);
            show_log(log);
            return PROGRAM_FAILED;
        }
        for (k = 0; k < nobjs; k++)
        {
            if (append(&objects, chat_objs[k]) != 0)
            {
                printf("FAILED  %s: the object names are too long\n", prog->name);
                return PROGRAM_FAILED;
            }
        }
    }
    if (link_and_read(prog, "ours", &objects, &libs, ours, NULL) != 0)
    {
        faults++;
    }
    else
    {
        faults += compare_headers(prog->name, "our objects", 1, ours, real);
    }

    if (faults != 0)
    {
        return PROGRAM_FAILED;
    }
    printf("passed  %s: the real objects give the real linker's domain file, every byte; "
           "our sources compile, assemble and link with no undefined name, and that header "
           "agrees too (open fields and code length as printed above)\n",
           prog->name);
    return PROGRAM_PASSED;
}

int main(void)
{
    int i;
    int passed = 0;
    int failed = 0;
    int skipped = 0;

    assembler = getenv("ND500_AS");
    if (assembler == NULL || assembler[0] == '\0')
    {
        assembler = "nd500-as";
    }
    if (!have_program(assembler))
    {
        printf("NOT RUN: the nd500-as assembler was not found (on the PATH, or named by "
               "ND500_AS). Nothing was tested.\n");
        return NOT_RUN;
    }

    for (i = 0; programs[i].name != NULL; i++)
    {
        switch (one_program(&programs[i]))
        {
        case PROGRAM_PASSED:
            passed++;
            break;
        case PROGRAM_NOT_RUN:
            skipped++;
            break;
        default:
            failed++;
            break;
        }
    }
    printf("%d passed, %d failed, %d not run\n", passed, failed, skipped);
    if (failed != 0)
    {
        return 1;
    }
    if (skipped != 0)
    {
        printf("NOT RUN counts as not tested: the libraries are real Norsk Data files and "
               "are not in this repository. See the top of src/ndtools/ndlink/tests/e2e_chat.c "
               "for the variables.\n");
        return NOT_RUN;
    }
    return 0;
}
