/*
 * main.c - the ndlink command.
 *
 *     ndlink [-v] [--language NAME] [--table-segment N] [--file-segment N]
 *            [--compress] [-m SOURCE.MAP] -o PROGRAM.DOM OBJECT ... [-l LIBRARY.NRF] ...
 *     ndlink [--language NAME] --emit-nrf -o OBJECT.NRF OBJECT.o ...
 *     ndlink --dump-nrf OBJECT.NRF   (what the file loads, one line per load: nrfdump.h)
 *     ndlink --prog -o NAME.PROG OBJECT.BRF ... [-l LIBRARY.BRF] ...   (ND-100: prog.h)
 *
 * The files are loaded in the order they are written, the way one would type them to the
 * ND Linker:
 *
 *     OBJECT.NRF        LOAD OBJECT                           (manual ND-860289-2, LOAD)
 *     OBJECT.o          an object from the nd500-as assembler, loaded like one module
 *     -l LIBRARY.NRF    SPECIAL-LOAD LIBRARY LIBRARY          (SPECIAL-LOAD)
 *
 * Which of the two kinds an object is, is seen from its first four bytes (aout.h), not
 * from its name.
 *
 * -m SOURCE.MAP: the source map of the domain for the debugger of nd500x - the line entries
 * and the names of every nd500-as object made with planc -g, at the addresses they were
 * loaded at (srcmap.h). An NRF object adds nothing to it.
 *
 * The order of the -l options matters, as the order of SPECIAL-LOAD lines does for the
 * real linker: a library is gone through when it is named, and a module is taken only if
 * one of its symbols is wanted at that moment. A program with MONITOR_CALL needs
 * MON-CALL-LIB-A00 (it defines #MON_P) BEFORE PLANC-LIB - the order of the job file the
 * real link was made with (docs/measurements/backend-2026-10-11.md 1.19).
 *
 * An nd500-as object does not say which language it was written in; an NRF module does,
 * and the domain header records it. ndlink is the linker of the PLANC compiler in this
 * repository, so such an object counts as PLANC unless --language says otherwise
 * (ASSEMBLY, FORTRAN, PLANC, COBOL, PASCAL, SIMULA, ADA, CORAL, C, BASIC - the names of
 * the manual's table of language codes).
 *
 * The real linker fetches the run-time library by itself when the domain is closed, from
 * a job file named after the language (LINKER-AUTO-PLNC:JOB for PLANC, whose one working
 * line is SPECIAL-LOAD (SYSTEM)PLANC-LIB LIBRARY). ndlink has no such job files: name the
 * library with -l.
 *
 * THE TWO SEGMENT NUMBERS
 *
 * The link information of a domain file holds addresses in the address space of the
 * linker that wrote it: the real linker has its symbol table in a scratch segment and the
 * domain file as another segment, and the monitor says which two segments those are.
 * SINTRAN III (booted on the nd100x emulator with its ND-5000) gives 0 and 1 (measured
 * 2026-10-12, tests/ndlink/sintran, and 2026-10-14 on the probes of tests/oracle), and
 * those are what ndlink writes (owner, 2026-10-14, PLAN.md Q5): the file the real linker
 * writes there, but for the first four bytes of the file, the LINKLOCK - a random number
 * under SINTRAN III (LM 8962; four links gave four numbers), 0 under nd500x and 0 here.
 * Under the nd500x emulator they are 2 and 3, in every real domain measured
 * (docs/ndlink/link-information-format.md, section 7). --table-segment and
 * --file-segment (0 to 31) give other numbers: "--table-segment 2 --file-segment 3"
 * writes the domain the real linker writes under nd500x.
 * Nothing else in the file depends on the session: no date, no time, no file name, no
 * user name.
 *
 * Exit status: 0 the domain was written and is complete; 2 the domain was written but
 * names are left undefined - it is marked "insufficiently loaded", as the real linker
 * marks it, and the list of undefined entries is printed (list_undefined below); 1 no
 * domain was written (the reason is printed).
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "aout.h"
#include "dom.h"
#include "emitnrf.h"
#include "link.h"
#include "linkinfo.h"
#include "nrf.h"
#include "nrfdump.h"
#include "prog.h"
#include "srcmap.h"

/* Read a whole file. Returns the bytes (to be freed) and sets *len, or NULL. */
static uint8_t *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf = NULL;
    size_t cap = 0;
    size_t n = 0;

    if (f == NULL)
    {
        return NULL;
    }
    for (;;)
    {
        size_t got;
        if (n == cap)
        {
            size_t want = cap ? cap * 2 : 65536;
            uint8_t *nb = (uint8_t *)realloc(buf, want);
            if (nb == NULL)
            {
                free(buf);
                fclose(f);
                return NULL;
            }
            buf = nb;
            cap = want;
        }
        got = fread(buf + n, 1, cap - n, f);
        n += got;
        if (got == 0)
        {
            break;
        }
    }
    if (ferror(f))
    {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *len = n;
    return buf;
}

/*
 * THE LIST OF UNDEFINED ENTRIES
 *
 * Rule: when the domain is closed with places that wait for a symbol, the two lines and
 *   the list ND Linker B01 prints are printed: "N undefined entries on current domain.",
 *   "Undefined entries: N", then every place as NAME, dots, "/pppp", dots, the offset in
 *   octal with B, the area letter and the segment - two to a line; first the references
 *   to program symbols, then, from a new line, those to data symbols, each group by name
 *   and then by address.
 * Why: the user of the real linker reads this list to see what is missing; the exit
 *   status 2 of ndlink says the same to a script (the real linker is an interactive
 *   program and gives no status: it prints "If you really want to close, try again." and
 *   writes the domain at the next CLOSE or EXIT).
 * Evidence: the console text of B01 for the object tests/ndlink/order/LK02.NRF loaded
 *   alone (docs/ndlink/measurements.md section 13):
 *       MDBL.............../pppp......225B P01  MDBL.............../pppp......275B P01
 *       MPUT.............../pppp.......55B P01  MPUT.............../pppp......310B P01
 *       MSUM.............../pppp......151B P01
 *       MARR.............../pppp......133B P01  MDAT.............../pppp.......65B P01
 *       MDAT.............../pppp......335B P01  MTWO.............../pppp......217B P01
 * Limit: read from two lists (LK02, LK03) with names of four and five letters, all places
 *   in the program area (a place in the data area: see below). What "pppp" stands for was
 *   not measured. A name of 18 letters or more: see list_undefined.
 */
/*
 * The order and the groups (2026-10-12): the list is not sorted here. It is the list the
 * linker made when it closed the domain, by the passes of the real linker's list routine
 * over its table (link.c, ndl_close "THE LIST OF UNDEFINED ENTRIES AT CLOSE"; linkinfo.c,
 * lit_list): FOUR groups, each from a new line - the entries with 01H, 03H, 05H, 07H at
 * 07B. A waiting place in the data area is printed with its offset in the data segment
 * and "D01". Evidence: the console text of B01 for tests/bytes/golden/CHATCTST.NRF, loaded
 * alone and closed, whose last three lines of the list are
 *       SCREENON.........../pppp.....2515B P01  WINTOTAL.........../pppp.....2144B P01
 *       INBUF............../pppp....11744B D01  INBUF............../pppp....12020B D01
 *       INBUF............../pppp....12074B D01
 * (two entries of kind 05H, then on a new line the three of kind 07H), and the text for
 * the hand-made S4 (docs/ndlink/link-information-format.md, section 8), where the kinds
 * 01H, 03H, 05H and 07H stand on four lines in that order.
 */
static void list_undefined(const ndl_linker *l, uint64_t count)
{
    size_t i;
    size_t column = 0;
    const uint8_t *name;
    unsigned len;
    unsigned kind;
    unsigned before = 0;
    char area;
    uint32_t offset;

    printf("%" PRIu64 " undefined entries on current domain.\nUndefined entries: %" PRIu64 "\n",
           count, count);
    for (i = 0; ndl_listed_at(l, i, &name, &len, &kind, &area, &offset); i++)
    {
        char number[16];
        unsigned k;
        unsigned dots;
        if (i > 0 && kind != before && column != 0)
        {
            putchar('\n');
            column = 0;
        }
        before = kind;
        /* A NAME OF 18 LETTERS OR MORE. Rule: the name field is 19 characters wide for a
         * name of up to 17 letters (name, then dots, two at least), and 59 wide for one of
         * 18 to 58 letters (name, then dots, one at least), which makes the entry as long
         * as a pair of ordinary entries: it stands alone on its line, the entry before it
         * is ended with a line break and the entry after it begins a new line. A name of
         * 59 letters or more is cut to its first 57 letters, then "+" and one dot.
         * Evidence: hand-made modules with a reference to a name of 16, 17, 18, 19, 20,
         * 24, 30, 40, 55, 58, 59, 60 and 70 letters and to SHORT (tests/ndlink/order
         * LONG*; docs/ndlink/measurements.md section 14). */
        int wide = len > 17;
        if (wide && column != 0)
        {
            putchar('\n');
            column = 0;
        }
        if (column != 0)
        {
            fputs("  ", stdout);
        }
        for (k = 0; k < len && k < (len > 58 ? 57u : len); k++)
        {
            putchar(name[k] >= 0x20 && name[k] < 0x7F ? name[k] : '?');
        }
        if (len > 58)
        {
            putchar('+');
            dots = 1;
        }
        else
        {
            dots = len <= 17 ? 19 - len : 59 - len;
            if (dots == 0)
            {
                dots = 1;
            }
        }
        for (; dots > 0; dots--)
        {
            putchar('.');
        }
        snprintf(number, sizeof number, "%" PRIo64, (uint64_t)offset);
        fputs("/pppp", stdout);
        for (dots = strlen(number) < 9 ? 9 - (unsigned)strlen(number) : 1; dots > 0; dots--)
        {
            putchar('.');
        }
        printf("%sB %c%02u", number, area, NDL_DEFAULT_SEGMENT);
        if (++column == 2 || wide)
        {
            putchar('\n');
            column = 0;
        }
    }
    if (column != 0)
    {
        putchar('\n');
    }
}

static void usage(void)
{
    fputs("usage: ndlink [-v] [--language NAME] [--table-segment N] [--file-segment N]\n"
          "              [--compress] [-m SOURCE.MAP] -o PROGRAM.DOM OBJECT ... [-l LIBRARY.NRF] ...\n"
          "       ndlink [--language NAME] --emit-nrf -o OBJECT.NRF OBJECT.o ...\n"
          "       ndlink --dump-nrf OBJECT.NRF\n"
          "  OBJECT         an NRF file (the ND Linker's LOAD) or an object from nd500-as\n"
          "  --language NAME the language nd500-as objects count as; PLANC if not given\n"
          "  -l LIBRARY.NRF  load only the modules that are needed (SPECIAL-LOAD LIBRARY)\n"
          "  -m SOURCE.MAP   also write the source map of the domain (planc -g objects)\n"
          "  --table-segment N, --file-segment N\n"
          "                  the segments of the real linker that show in the link\n"
          "                  information: its symbol table (0) and the domain file (1),\n"
          "                  as under SINTRAN III; nd500x gives 2 and 3\n"
          "  -o FILE         the domain file to write\n"
          "  --compress      write the domain as the Linker service program's COMPRESS\n"
          "                  leaves it: no holes, every area on a 2048-byte page. Without\n"
          "                  it the domain is the sparse file CLOSE writes, as ND Linker B01\n"
          "  -v              say for every module why it was loaded or left out\n"
          "  --emit-nrf      write one NRF file: a module per nd500-as object, in the\n"
          "                  order given (no domain)\n"
          "  --dump-nrf FILE print what the NRF file loads, one line per load\n",
          stderr);
}

/* The command line, as the first pass reads it. */
struct options
{
    const char *out_path;
    const char *map_path; /* -m: the source map, or NULL */
    int verbose;
    int nfiles;
    int emit_nrf;     /* --emit-nrf: write the NRF modules of nd500-as objects, one file */
    int compress;     /* --compress: write the layout COMPRESS makes (dom.h)       */
    unsigned language; /* for nd500-as objects, see the top */
    unsigned table_segment;
    unsigned file_segment;
};

/* First pass over the arguments: the options that are not files. Returns 0, or 1 (the exit
 * code) after the message. */
static int parse_options(int argc, char **argv, struct options *opt)
{
    int i;
    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-o") == 0)
        {
            if (++i >= argc)
            {
                usage();
                return 1;
            }
            opt->out_path = argv[i];
        }
        else if (strcmp(argv[i], "-m") == 0)
        {
            if (++i >= argc)
            {
                usage();
                return 1;
            }
            opt->map_path = argv[i];
        }
        else if (strcmp(argv[i], "--emit-nrf") == 0)
        {
            opt->emit_nrf = 1;
        }
        else if (strcmp(argv[i], "--compress") == 0)
        {
            opt->compress = 1;
        }
        else if (strcmp(argv[i], "-v") == 0)
        {
            opt->verbose = 1;
        }
        else if (strcmp(argv[i], "--language") == 0)
        {
            unsigned code;
            if (++i >= argc)
            {
                usage();
                return 1;
            }
            for (code = 0; code <= NRF_LANG_BASIC; code++)
            {
                if (strcmp(argv[i], nrf_language_name(code)) == 0)
                {
                    break;
                }
            }
            if (code > NRF_LANG_BASIC)
            {
                fprintf(stderr, "ndlink: unknown language %s\n", argv[i]);
                return 1;
            }
            opt->language = code;
        }
        else if (strcmp(argv[i], "--table-segment") == 0 || strcmp(argv[i], "--file-segment") == 0)
        {
            char *end = NULL;
            uint64_t n;
            int is_table = strcmp(argv[i], "--table-segment") == 0;
            if (++i >= argc)
            {
                usage();
                return 1;
            }
            n = strtoul(argv[i], &end, 10);
            if (end == argv[i] || *end != '\0' || n > 31)
            {
                fprintf(stderr, "ndlink: a segment number is 0 to 31, not %s\n", argv[i]);
                return 1;
            }
            if (is_table)
            {
                opt->table_segment = (unsigned)n;
            }
            else
            {
                opt->file_segment = (unsigned)n;
            }
        }
        else if (strcmp(argv[i], "-l") == 0)
        {
            if (++i >= argc)
            {
                usage();
                return 1;
            }
            opt->nfiles++;
        }
        else if (argv[i][0] == '-')
        {
            usage();
            return 1;
        }
        else
        {
            opt->nfiles++;
        }
    }
    if (opt->out_path == NULL || opt->nfiles == 0)
    {
        usage();
        return 1;
    }
    return 0;
}

/* Second pass: load the files in order. Returns 0, or 1 (the exit code) after the message. */
static int load_files(ndl_linker *l, int argc, char **argv, unsigned language, FILE *map)
{
    int i;
    for (i = 1; i < argc; i++)
    {
        enum ndl_load_type type = NDL_LOAD;
        const char *path;
        uint8_t *buf;
        size_t len = 0;
        int r;

        if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--language") == 0 ||
            strcmp(argv[i], "--table-segment") == 0 || strcmp(argv[i], "--file-segment") == 0 ||
            strcmp(argv[i], "-m") == 0)
        {
            i++;
            continue;
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--emit-nrf") == 0 ||
            strcmp(argv[i], "--compress") == 0)
        {
            continue;
        }
        if (strcmp(argv[i], "-l") == 0)
        {
            type = NDL_LOAD_LIBRARY;
            i++;
        }
        path = argv[i];
        buf = read_file(path, &len);
        if (buf == NULL)
        {
            fprintf(stderr, "ndlink: cannot read %s\n", path);
            return 1;
        }
        if (aout_is_object(buf, len))
        {
            if (type == NDL_LOAD_LIBRARY)
            {
                fprintf(stderr, "ndlink: %s is an nd500-as object, not an NRF library\n", path);
                free(buf);
                return 1;
            }
            /* -m: where ndl_load_aout puts the text and the data (link.c: the data
             * address moved up to NDL_DATA_ALIGNMENT, the program address as it is) */
            uint32_t text_base = ndl_program_address(l);
            uint32_t data_base = (ndl_data_address(l) + (NDL_DATA_ALIGNMENT - 1u)) &
                                 ~(uint32_t)(NDL_DATA_ALIGNMENT - 1u);
            r = ndl_load_aout(l, path, buf, len, language);
            if (r == 0 && map != NULL)
            {
                const char *why = "";
                if (ndl_srcmap_object(map, buf, len, text_base, data_base, &why) < 0)
                {
                    fprintf(stderr, "ndlink: %s: no source map: %s\n", path, why);
                    free(buf);
                    return 1;
                }
            }
        }
        else
        {
            r = ndl_load(l, path, buf, len, type);
        }
        free(buf);
        if (r != 0)
        {
            fprintf(stderr, "ndlink: %s\n", ndl_error(l));
            return 1;
        }
        /* The line the real linker prints after each load: the two load addresses in
         * octal, e.g. "Program:........676B P01   Data:..........2154B D01". */
        printf("Program: %" PRIo64 "B P%02u   Data: %" PRIo64 "B D%02u\n",
               (uint64_t)NDL_OFFSET_OF(ndl_program_address(l)),
               NDL_SEGMENT_OF(ndl_program_address(l)), (uint64_t)NDL_OFFSET_OF(ndl_data_address(l)),
               NDL_SEGMENT_OF(ndl_data_address(l)));
    }
    return 0;
}

/* Write the closed domain to the file. Returns 0, or 1 (the exit code) after the message. */
static int write_domain(const char *out_path, const ndl_domain *d, int compress)
{
    FILE *out;
    uint8_t *packed = NULL;
    size_t packed_len = 0;
    if (compress)
    {
        /* As on SINTRAN: the domain CLOSE writes, then COMPRESS run on it (dom.h). */
        uint8_t *sparse = NULL;
        size_t sparse_len = 0;
        const char *why = "no memory";
        if (dom_image(d, &sparse, &sparse_len) != 0 ||
            dom_compress(sparse, sparse_len, &packed, &packed_len, &why) != 0)
        {
            fprintf(stderr, "ndlink: --compress: %s\n", why);
            free(sparse);
            return 1;
        }
        free(sparse);
    }
    out = fopen(out_path, "wb");
    if (out == NULL)
    {
        fprintf(stderr, "ndlink: cannot write %s\n", out_path);
        free(packed);
        return 1;
    }
    if (packed != NULL)
    {
        int bad = fwrite(packed, 1, packed_len, out) != packed_len;
        free(packed);
        if (bad || fclose(out) != 0)
        {
            fprintf(stderr, "ndlink: write to %s failed\n", out_path);
            remove(out_path);
            return 1;
        }
        return 0;
    }
    if (dom_write(out, d) != 0)
    {
        fprintf(stderr, "ndlink: write to %s failed\n", out_path);
        fclose(out);
        remove(out_path);
        return 1;
    }
    if (fclose(out) != 0)
    {
        fprintf(stderr, "ndlink: write to %s failed\n", out_path);
        remove(out_path);
        return 1;
    }
    return 0;
}

/*
 * --emit-nrf: the NRF modules of one or more nd500-as objects, one module each, written one
 * after the other into the -o file in the order given, so that the real ND Linker can LOAD
 * it (emitnrf.h). Returns the exit code.
 *
 * Rule: OBJECT ... are the objects of one source, one per module, in the order of the
 *   modules (src/planc/be-nd500/objpath.h); the file holds their modules back to back.
 * Why: PLANC-500 G writes ONE NRF file per source with its modules one after the other
 *   (BEG .. END, BEG .. END ...), with nothing between and nothing behind the last END;
 *   ndl_emit_nrf writes exactly one such module per object (the last group is END), so the
 *   modules of the objects side by side are that file. The real linker given that one file
 *   lays the modules out as from G's file (realnrf-check.sh); given one file per module it
 *   is a LOAD per file.
 */
static int emit_nrf_file(int argc, char **argv, const struct options *opt)
{
    uint8_t *all = NULL;
    size_t all_len = 0;
    unsigned nin = 0;
    char err[256];
    FILE *f;
    int i;

    for (i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--language") == 0 ||
            strcmp(argv[i], "--table-segment") == 0 || strcmp(argv[i], "--file-segment") == 0 ||
            strcmp(argv[i], "-m") == 0)
        {
            i++;
        }
        else if (strcmp(argv[i], "-l") == 0)
        {
            fputs("ndlink: --emit-nrf takes nd500-as objects only, no library\n", stderr);
            free(all);
            return 1;
        }
        else if (strcmp(argv[i], "-v") != 0 && strcmp(argv[i], "--emit-nrf") != 0 &&
                 strcmp(argv[i], "--compress") != 0)
        {
            const char *in = argv[i];
            uint8_t *buf;
            uint8_t *out = NULL;
            uint8_t *grown;
            size_t len = 0;
            size_t outlen = 0;

            buf = read_file(in, &len);
            if (buf == NULL)
            {
                fprintf(stderr, "ndlink: cannot read %s\n", in);
                free(all);
                return 1;
            }
            if (!aout_is_object(buf, len))
            {
                fprintf(stderr, "ndlink: %s is not an nd500-as object\n", in);
                free(buf);
                free(all);
                return 1;
            }
            if (ndl_emit_nrf(buf, len, in, opt->language, &out, &outlen, err, sizeof err) != 0)
            {
                fprintf(stderr, "ndlink: %s\n", err);
                free(buf);
                free(all);
                return 1;
            }
            free(buf);
            grown = (uint8_t *)realloc(all, all_len + outlen + 1);
            if (grown == NULL)
            {
                fputs("ndlink: out of memory\n", stderr);
                free(out);
                free(all);
                return 1;
            }
            all = grown;
            memcpy(all + all_len, out, outlen);
            all_len += outlen;
            free(out);
            nin++;
        }
    }
    if (nin == 0)
    {
        fputs("ndlink: --emit-nrf needs at least one nd500-as object\n", stderr);
        return 1;
    }
    f = fopen(opt->out_path, "wb");
    if (f == NULL || fwrite(all, 1, all_len, f) != all_len || fclose(f) != 0)
    {
        fprintf(stderr, "ndlink: write to %s failed\n", opt->out_path);
        free(all);
        return 1;
    }
    free(all);
    printf("ndlink: %s written, %" PRIu64 " bytes, %u module%s\n", opt->out_path,
           (uint64_t)all_len, nin, nin == 1 ? "" : "s");
    return 0;
}

int main(int argc, char **argv)
{
    struct options opt;
    ndl_linker *l;
    ndl_domain d;
    FILE *map = NULL; /* -m */

    /* ndlink --prog: the ND-100 program file from BRF objects (prog.h) */
    if (argc > 1 && strcmp(argv[1], "--prog") == 0)
    {
        return prog_command(argc - 1, argv + 1);
    }

    opt.out_path = NULL;
    opt.map_path = NULL;
    opt.verbose = 0;
    opt.nfiles = 0;
    opt.emit_nrf = 0;
    opt.compress = 0;
    opt.language = NRF_LANG_PLANC;
    opt.table_segment = LIT_DEFAULT_TABLE_SEGMENT;
    opt.file_segment = NDL_DEFAULT_FILE_SEGMENT;
    if (argc == 3 && strcmp(argv[1], "--dump-nrf") == 0)
    {
        size_t len = 0;
        uint8_t *buf = read_file(argv[2], &len);
        int r;
        if (buf == NULL)
        {
            fprintf(stderr, "ndlink: cannot read %s\n", argv[2]);
            return 1;
        }
        r = ndl_dump_nrf(buf, len, stdout);
        free(buf);
        return r == 0 ? 0 : 1;
    }
    if (parse_options(argc, argv, &opt) != 0)
    {
        return 1;
    }

    if (opt.emit_nrf)
    {
        return emit_nrf_file(argc, argv, &opt);
    }

    l = ndl_create(stdout, opt.verbose ? stdout : NULL);
    if (l == NULL)
    {
        fputs("ndlink: out of memory\n", stderr);
        return 1;
    }
    if (ndl_set_linker_segments(l, opt.table_segment, opt.file_segment) != 0)
    {
        fprintf(stderr, "ndlink: %s\n", ndl_error(l));
        ndl_destroy(l);
        return 1;
    }

    if (opt.map_path != NULL)
    {
        map = fopen(opt.map_path, "w");
        if (map == NULL)
        {
            fprintf(stderr, "ndlink: cannot write %s\n", opt.map_path);
            ndl_destroy(l);
            return 1;
        }
        fprintf(map, "; source map of %s, written by ndlink -m (src/ndtools/ndlink/srcmap.h)\n",
                opt.out_path);
    }
    if (load_files(l, argc, argv, opt.language, map) != 0)
    {
        if (map != NULL)
        {
            fclose(map);
            remove(opt.map_path);
        }
        ndl_destroy(l);
        return 1;
    }
    if (map != NULL && fclose(map) != 0)
    {
        fprintf(stderr, "ndlink: write to %s failed\n", opt.map_path);
        remove(opt.map_path);
        ndl_destroy(l);
        return 1;
    }

    if (ndl_close(l, &d) != 0)
    {
        fprintf(stderr, "ndlink: %s\n", ndl_error(l));
        ndl_destroy(l);
        return 1;
    }

    if (write_domain(opt.out_path, &d, opt.compress) != 0)
    {
        ndl_destroy(l);
        return 1;
    }
    if (d.undefined != 0)
    {
        list_undefined(l, d.undefined);
        printf("ndlink: %s written, insufficiently loaded: %" PRIu64 " undefined entries, link "
               "information %" PRIX64 "H bytes\n",
               opt.out_path, (uint64_t)d.undefined, (uint64_t)d.link_info_size);
        ndl_destroy(l);
        return 2;
    }
    printf("ndlink: %s written, link information %" PRIX64 "H bytes\n", opt.out_path,
           (uint64_t)d.link_info_size);
    ndl_destroy(l);
    return 0;
}
