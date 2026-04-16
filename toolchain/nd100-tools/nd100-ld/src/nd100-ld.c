/*
 * nd100-ld.c - ND-100 linker main program.
 *
 * Links a.out16 object files produced by the ND-100 assembler
 * into a final executable.  Implements a two-pass linking algorithm:
 *
 *   Pass 1: Read all object files, collect symbols, compute segment
 *           layout and assign base addresses.
 *
 *   Pass 2: Apply relocations using assigned addresses, write the
 *           output executable.
 *
 * The ND-100 is a 16-bit word-addressed CPU.  All addresses and
 * sizes are in 16-bit words unless noted otherwise.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "aout16.h"
#include "symbol.h"
#include "reloc.h"
#include "archive.h"
#include "util.h"

/* Forward declarations */
static void usage(void);
static int process_symbols(struct obj_file *obj, int obj_index);

/* map.c */
extern void map_generate(const char *mapfile,
                         struct obj_file **objs, int nobj,
                         uint16_t text_org, uint16_t text_size,
                         uint16_t data_org, uint16_t data_size,
                         uint16_t bss_org, uint16_t bss_size);
extern void map_generate_srcmap(const char *srcmapfile,
                                struct obj_file **objs, int nobj);

/* Configuration */
static const char *outfile = "a.out";
static const char *entry_sym = "start";
static uint16_t text_origin = 0;
static int user_set_data = 0;
static uint16_t data_origin_user = 0;
static int opt_strip = 0;
static int opt_strip_local = 0;
static int opt_relocatable = 0;
static int opt_split_id = 0;
static int opt_mapfile = 0;

/* Library search paths */
#define MAX_LIBDIRS 32
static const char *libdirs[MAX_LIBDIRS];
static int nlibdirs = 0;

/* Forced undefined symbols */
#define MAX_UNDEF 64
static const char *forced_undef[MAX_UNDEF];
static int nforced_undef = 0;

/* Input files and libraries (in order) */
#define MAX_INPUTS 256
struct input_entry {
    const char *path;
    int is_lib;     /* 1 = library (-l), 0 = object file */
};
static struct input_entry inputs[MAX_INPUTS];
static int ninputs = 0;

/* Object file array */
static struct obj_file **objs;
static int nobj;
static int maxobj;

static void
usage(void)
{
    fprintf(stderr,
        "Usage: %s [options] file1.o [file2.o ...] [-lname ...]\n"
        "\n"
        "Options:\n"
        "  -o outfile    Output file name (default: a.out)\n"
        "  -e symbol     Set entry point symbol (default: start)\n"
        "  -T addr       Set text segment base address (octal)\n"
        "  -D addr       Set data segment base address (octal)\n"
        "  -i            Split I/D (magic 0411, separate address spaces)\n"
        "  -r            Output relocatable (preserve relocations)\n"
        "  -s            Strip all symbols\n"
        "  -x            Discard local symbols\n"
        "  -m            Generate map file (.map)\n"
        "  -u symbol     Force undefined symbol (pull from library)\n"
        "  -lname        Link library lib<name>.a\n"
        "  -L dir        Add library search path\n"
        "  -v            Verbose output\n"
        "  -t            Trace symbol resolution\n",
        progname);
    exit(1);
}

/*
 * Resolve a -l library name to a file path.
 * Searches library directories for lib<name>.a.
 */
static const char *
find_library(const char *name)
{
    static char path[1024];
    int i;

    for (i = 0; i < nlibdirs; i++) {
        snprintf(path, sizeof(path), "%s/lib%s.a", libdirs[i], name);
        if (access(path, R_OK) == 0)
            return path;
    }

    /* Try current directory */
    snprintf(path, sizeof(path), "lib%s.a", name);
    if (access(path, R_OK) == 0)
        return path;

    return NULL;
}

/*
 * Parse command-line arguments.
 */
static void
parse_args(int argc, char *argv[])
{
    int i;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            switch (argv[i][1]) {
            case 'o':
                if (i + 1 >= argc) fatal("-o requires an argument");
                outfile = argv[++i];
                break;

            case 'e':
                if (i + 1 >= argc) fatal("-e requires an argument");
                entry_sym = argv[++i];
                break;

            case 'T':
                if (i + 1 >= argc) fatal("-T requires an argument");
                text_origin = (uint16_t)strtoul(argv[++i], NULL, 8);
                break;

            case 'D':
                if (i + 1 >= argc) fatal("-D requires an argument");
                user_set_data = 1;
                data_origin_user = (uint16_t)strtoul(argv[++i], NULL, 8);
                break;

            case 'i':
                opt_split_id = 1;
                break;

            case 'r':
                opt_relocatable = 1;
                break;

            case 's':
                opt_strip = 1;
                break;

            case 'x':
                opt_strip_local = 1;
                break;

            case 'm':
                opt_mapfile = 1;
                break;

            case 'u':
                if (i + 1 >= argc) fatal("-u requires an argument");
                if (nforced_undef >= MAX_UNDEF)
                    fatal("too many -u options");
                forced_undef[nforced_undef++] = argv[++i];
                break;

            case 'l':
                if (ninputs >= MAX_INPUTS) fatal("too many input files");
                if (argv[i][2] != '\0') {
                    inputs[ninputs].path = argv[i] + 2;
                } else {
                    if (i + 1 >= argc) fatal("-l requires an argument");
                    inputs[ninputs].path = argv[++i];
                }
                inputs[ninputs].is_lib = 1;
                ninputs++;
                break;

            case 'L':
                if (nlibdirs >= MAX_LIBDIRS) fatal("too many -L options");
                if (argv[i][2] != '\0') {
                    libdirs[nlibdirs++] = argv[i] + 2;
                } else {
                    if (i + 1 >= argc) fatal("-L requires an argument");
                    libdirs[nlibdirs++] = argv[++i];
                }
                break;

            case 'v':
                verbose_flag = 1;
                break;

            case 't':
                trace_flag = 1;
                break;

            default:
                fatal("unknown option: %s", argv[i]);
            }
        } else {
            /* Plain object file */
            if (ninputs >= MAX_INPUTS) fatal("too many input files");
            inputs[ninputs].path = argv[i];
            inputs[ninputs].is_lib = 0;
            ninputs++;
        }
    }

    if (ninputs == 0) {
        fprintf(stderr, "%s: no input files\n", progname);
        usage();
    }
}

/*
 * Process symbols from an object file during Pass 1.
 *
 * Adds defined global symbols to the global symbol table.
 * Records undefined externals for later resolution.
 *
 * Symbol values are adjusted by the file's assigned segment bases
 * before entering them into the global table.
 */
static int
process_symbols(struct obj_file *obj, int obj_index)
{
    int i;
    int errors = 0;

    for (i = 0; i < obj->nsyms; i++) {
        uint16_t ntype = obj->syms[i].n_type & 0xFF;
        uint16_t nvalue = obj->syms[i].n_value;
        uint8_t base_type = ntype & N_TYPE_MASK;
        const char *name;

        /*
         * Skip stabs debug symbols FIRST.  The stab type value
         * (N_SO = 0x64, N_SOL = 0x84, N_SLINE = 0x44, N_FUN = 0x24,
         * etc.) has the high bits set above the regular symbol
         * range, but ITS low 5 bits collide with N_TEXT / N_DATA /
         * N_BSS / N_ABS.  The previous check compared `base_type'
         * (= ntype & N_TYPE_MASK), which discards exactly the bits
         * that distinguish stabs from real symbols, so stabs like
         * `.file "tty_subr.c"' (N_SO = 0x64) were entered into the
         * global symbol table with type=0x64 and then flowed into
         * segment-base adjustment as if they were N_BSS|N_EXT.
         * That injected bogus symbols into the final link and made
         * the integrity pass fire.  Compare the UNMASKED type
         * against the same boundary aout16_write_exec uses.
         */
        if (ntype > (N_ZREL | N_EXT))
            continue;

        /* Skip non-external symbols for the global table */
        if (!(ntype & N_EXT))
            continue;

        if (!obj->strtab || obj->syms[i].n_strx >= obj->strtab_size)
            continue;
        name = obj->strtab + obj->syms[i].n_strx;
        if (!name[0])
            continue;

        /* Adjust value by segment base for defined symbols.
         * Only adjust the local variable for sym_enter; do NOT
         * modify obj->syms[i].n_value because process_symbols
         * may be called more than once (Pass 1 temp + final). */
        if (base_type != N_UNDF) {
            switch (base_type) {
            case N_TEXT:
                nvalue += obj->text_base;
                break;
            case N_DATA:
                nvalue = nvalue - obj->hdr.a_text + obj->data_base;
                break;
            case N_BSS:
                nvalue = nvalue - obj->hdr.a_text - obj->hdr.a_data + obj->bss_base;
                break;
            case N_ABS:
                /* Absolute: no adjustment */
                break;
            }
        }

        if (!sym_enter(name, ntype, nvalue, obj_index)) {
            /* sym_enter returns NULL for multiply-defined symbols.
             * For archive members, this is not an error: the first
             * definition (from an earlier .o or archive member) takes
             * precedence.  This matches traditional Unix ld semantics
             * where archive members are only pulled in to satisfy
             * undefined references, and any duplicate symbols they
             * carry are silently ignored. */
            if (!obj->from_archive)
                errors++;
        }
    }

    return errors ? -1 : 0;
}

struct common_state {
    uint16_t bss_offset;  /* current end of BSS (word offset from BSS start) */
    uint16_t bss_base;    /* absolute start of BSS segment */
    int      allocated;   /* how many common symbols were placed */
    uint32_t total_words; /* total words of common storage placed */
};

static void
alloc_common_sym(struct ld_symbol *sym, void *arg)
{
    struct common_state *cs = arg;

    if (!sym->defined && sym->common_size > 0) {
        /* Allocate at end of BSS */
        sym->value = cs->bss_base + cs->bss_offset;
        sym->type = N_BSS | N_EXT;
        sym->defined = 1;
        cs->bss_offset += sym->common_size;
        cs->allocated++;
        cs->total_words += sym->common_size;

        if (verbose_flag)
            fprintf(stderr, "  common '%s': %u words at 0%o\n",
                    sym->name, sym->common_size, sym->value);
    }
}

/*
 * Post-allocation integrity check: every symbol should now be
 * either defined (N_ABS / N_TEXT / N_DATA / N_BSS, possibly +N_EXT)
 * or a truly undefined external.  If we find symbols that are still
 * undefined but carry common_size information, something went wrong
 * during allocation.
 *
 * Also counts symbols that look suspicious after merge: e.g. a
 * symbol whose final type is N_BSS but whose value falls OUTSIDE
 * the declared BSS region.  That pattern is the direct signature of
 * the failure mode seen on the ND-100 kernel boot (kernel text held
 * a function-pointer reference resolved to 0147140 -- a common
 * address beyond BSS end, because the corresponding real definition
 * never took precedence).
 */
struct integrity_state {
    uint16_t bss_lo;
    uint16_t bss_hi;
    uint16_t text_lo;
    uint16_t text_hi;
    uint16_t data_lo;
    uint16_t data_hi;
    int      out_of_range;
    int      still_common;
};

static void
integrity_check_sym(struct ld_symbol *sym, void *arg)
{
    struct integrity_state *is = arg;
    uint8_t base;

    if (!sym->defined) {
        if (sym->common_size > 0) {
            warning("symbol '%s' is still common (%u words) after "
                    "allocation pass -- linker bug",
                    sym->name, sym->common_size);
            is->still_common++;
        }
        return;
    }

    base = sym->type & N_TYPE_MASK;
    switch (base) {
    case N_TEXT:
        if (sym->value < is->text_lo || sym->value >= is->text_hi) {
            warning("symbol '%s' marked TEXT has value 0%o outside "
                    "TEXT range [0%o..0%o)",
                    sym->name, sym->value, is->text_lo, is->text_hi);
            is->out_of_range++;
        }
        break;
    case N_DATA:
        if (sym->value < is->data_lo || sym->value >= is->data_hi) {
            warning("symbol '%s' marked DATA has value 0%o outside "
                    "DATA range [0%o..0%o)",
                    sym->name, sym->value, is->data_lo, is->data_hi);
            is->out_of_range++;
        }
        break;
    case N_BSS:
        if (sym->value < is->bss_lo || sym->value >= is->bss_hi) {
            warning("symbol '%s' marked BSS has value 0%o outside "
                    "BSS range [0%o..0%o) -- this is the "
                    "common/definition-collision bug pattern",
                    sym->name, sym->value, is->bss_lo, is->bss_hi);
            is->out_of_range++;
        }
        break;
    default:
        break;  /* N_ABS and N_UNDF need no range check */
    }
}

int
main(int argc, char *argv[])
{
    int i;
    uint16_t total_text = 0;
    uint16_t total_data = 0;
    uint16_t total_bss = 0;
    uint16_t data_org, bss_org;
    uint16_t entry_addr;
    struct ld_symbol *entry_sp;
    struct common_state cs;
    struct ld_defsym ld_defsyms[3];
    int nld_defsyms = 0;
    int errors = 0;

    progname = argv[0];
    parse_args(argc, argv);
    sym_init();

    /* Initialize object file array */
    maxobj = 64;
    objs = xmalloc(maxobj * sizeof(struct obj_file *));
    nobj = 0;

    /* Add forced undefined symbols */
    for (i = 0; i < nforced_undef; i++)
        sym_enter(forced_undef[i], N_UNDF | N_EXT, 0, -1);

    /*
     * ============================================================
     * PASS 1: Read all input files, collect symbols, compute layout
     * ============================================================
     */
    if (verbose_flag)
        fprintf(stderr, "Pass 1: reading input files\n");

    for (i = 0; i < ninputs; i++) {
        if (inputs[i].is_lib) {
            /* Library: search for file and load needed members */
            const char *libpath = find_library(inputs[i].path);
            if (!libpath) {
                fatal("cannot find library -l%s", inputs[i].path);
            }

            if (verbose_flag)
                fprintf(stderr, "  library: %s\n", libpath);

            /*
             * Library processing loop:
             *   1. Scan archive for members that define needed symbols
             *   2. Enter newly loaded members' symbols into the table
             *   3. Repeat until no new members are loaded (handles
             *      mutual dependencies between library members)
             */
            {
                int prev_nobj, j;
                do {
                    prev_nobj = nobj;
                    if (ar_load_needed(libpath, &objs, &nobj, &maxobj) < 0)
                        errors++;

                    for (j = prev_nobj; j < nobj; j++) {
                        objs[j]->text_base = total_text + text_origin;
                        objs[j]->data_base = 0;
                        objs[j]->bss_base = 0;

                        if (process_symbols(objs[j], j) < 0)
                            errors++;

                        total_text += objs[j]->hdr.a_text;
                        total_data += objs[j]->hdr.a_data;
                        total_bss += objs[j]->hdr.a_bss;
                    }
                } while (nobj > prev_nobj);
            }
        } else {
            /* Regular object file */
            struct obj_file *obj = aout16_read(inputs[i].path);
            if (!obj) {
                errors++;
                continue;
            }

            if (nobj >= maxobj) {
                maxobj *= 2;
                objs = xrealloc(objs, maxobj * sizeof(struct obj_file *));
            }
            objs[nobj] = obj;
            nobj++;

            /* Process symbols now so that later -l library
             * searches can see this file's undefined references
             * and defined symbols.  Bases are temporary here;
             * they get recomputed after all files are loaded. */
            obj->text_base = total_text + text_origin;
            obj->data_base = 0;
            obj->bss_base = 0;
            if (process_symbols(obj, nobj - 1) < 0)
                errors++;
            total_text += obj->hdr.a_text;
            total_data += obj->hdr.a_data;
            total_bss += obj->hdr.a_bss;
        }
    }

    /*
     * Re-scan all libraries to resolve symbols introduced by later
     * inputs.  Standard Unix ld behavior: keep scanning until no
     * new members are pulled from any archive in a full pass.
     *
     * This handles the case where a .o file or library member
     * processed AFTER a library introduces new undefined symbols
     * that an earlier library could satisfy.
     */
    {
        int rescan_prev;
        do {
            rescan_prev = nobj;
            for (i = 0; i < ninputs; i++) {
                const char *libpath;
                int prev_nobj, j;

                if (!inputs[i].is_lib)
                    continue;

                libpath = find_library(inputs[i].path);
                if (!libpath)
                    continue;

                do {
                    prev_nobj = nobj;
                    if (ar_load_needed(libpath, &objs, &nobj, &maxobj) < 0)
                        errors++;

                    for (j = prev_nobj; j < nobj; j++) {
                        objs[j]->text_base = total_text + text_origin;
                        objs[j]->data_base = 0;
                        objs[j]->bss_base = 0;

                        if (process_symbols(objs[j], j) < 0)
                            errors++;

                        total_text += objs[j]->hdr.a_text;
                        total_data += objs[j]->hdr.a_data;
                        total_bss += objs[j]->hdr.a_bss;
                    }
                } while (nobj > prev_nobj);
            }
        } while (nobj > rescan_prev);
    }

    if (errors)
        fatal("errors reading input files, cannot continue");

    /*
     * Compute segment layout and assign per-file base addresses.
     *
     * Memory layout:
     *   text_origin ... text_origin + total_text - 1   : TEXT
     *   data_origin ... data_origin + total_data - 1   : DATA
     *   bss_origin  ... bss_origin  + total_bss  - 1   : BSS
     */

    /* First pass: just accumulate sizes from non-library objects
     * (library objects were already counted above) */
    /*
     * Accumulate input-segment sizes in uint32_t so we can *detect*
     * overflow of the 16-bit segment limit.  The running segment
     * bases (text_pos / data_pos / bss_pos) and obj->*_base fields
     * are uint16_t by design -- ND-100 has a 16-bit virtual
     * address space per segment -- but a silent wraparound here
     * produces an a.out that links cleanly and crashes immediately
     * on the first out-of-segment symbol reference.
     */
    {
        uint32_t sum_text = 0, sum_data = 0, sum_bss = 0;
        for (i = 0; i < nobj; i++) {
            sum_text += objs[i]->hdr.a_text;
            sum_data += objs[i]->hdr.a_data;
            sum_bss  += objs[i]->hdr.a_bss;
        }
        if (sum_text > 65535u || sum_data > 65535u || sum_bss > 65535u) {
            fprintf(stderr,
                "%s: input sizes exceed 16-bit segment limit:\n"
                "%s:   text = %u words (max 65535)\n"
                "%s:   data = %u words (max 65535)\n"
                "%s:   bss  = %u words (max 65535)\n"
                "%s: the output a.out would silently wrap segment\n"
                "%s: bases and symbol addresses; refusing to link.\n"
                "%s: reduce the combined size of the input objects\n"
                "%s: (split into multiple modules, retire dead code,\n"
                "%s: or compile with -Os) and re-link.\n",
                progname, progname, sum_text,
                progname, sum_data,
                progname, sum_bss,
                progname, progname, progname, progname, progname);
            fatal("input too large for 16-bit a.out segments");
        }
        total_text = (uint16_t)sum_text;
        total_data = (uint16_t)sum_data;
        total_bss  = (uint16_t)sum_bss;
    }

    /* For split I/D, pad text to click boundary (1024 words).
     * The kernel maps text and data to separate page tables.
     * Pages are 1024 words. If text is not click-aligned, the
     * data segment would start mid-click and D-space VPN 0
     * would not point to data[0]. Padding ensures data starts
     * at a clean page boundary in the a.out file. */
    if (opt_split_id && (total_text & 1023)) {
        uint16_t padded = (total_text + 1023) & ~1023;
        if (verbose_flag)
            fprintf(stderr, "  split I/D: padding text from %u to %u words (click-align)\n",
                    total_text, padded);
        total_text = padded;
    }

    /* In relocatable mode, force origins to 0 so that per-file
     * bases are just accumulated offsets within merged segments. */
    if (opt_relocatable) {
        text_origin = 0;
        user_set_data = 0;
    }

    if (user_set_data)
        data_org = data_origin_user;
    else if (opt_split_id)
        data_org = 0;   /* split I/D: data has its own address space */
    else
        data_org = text_origin + total_text;

    bss_org = data_org + total_data;

    /* Assign per-file base addresses */
    {
        uint16_t text_pos = text_origin;
        uint16_t data_pos = data_org;
        uint16_t bss_pos = bss_org;

        for (i = 0; i < nobj; i++) {
            objs[i]->text_base = text_pos;
            objs[i]->data_base = data_pos;
            objs[i]->bss_base = bss_pos;

            text_pos += objs[i]->hdr.a_text;
            data_pos += objs[i]->hdr.a_data;
            bss_pos += objs[i]->hdr.a_bss;
        }
    }

    /* Now process symbols with correct base addresses */
    sym_free();
    sym_init();

    for (i = 0; i < nforced_undef; i++)
        sym_enter(forced_undef[i], N_UNDF | N_EXT, 0, -1);

    for (i = 0; i < nobj; i++) {
        if (process_symbols(objs[i], i) < 0)
            errors++;
    }

    /* Allocate common symbols at end of BSS */
    cs.bss_offset = total_bss;
    cs.bss_base = bss_org;
    cs.allocated = 0;
    cs.total_words = 0;
    sym_foreach(alloc_common_sym, &cs);
    total_bss = cs.bss_offset;

    if (verbose_flag && cs.allocated > 0)
        fprintf(stderr,
                "  allocated %d common symbol(s), %u words total\n",
                cs.allocated, cs.total_words);

    /*
     * Run a post-allocation integrity check.  This catches the
     * class of bug where a common symbol's placement (in BSS, by
     * the merge loop above) ends up at an address that is NOT
     * actually allocated for storage -- either because another
     * object redefined the same name with an incompatible size, or
     * because the linker promoted a `common' past where the final
     * BSS ends.  When that happens, relocations pointing at the
     * bogus address get baked into text and the resulting a.out
     * looks valid but runs off the rails on first call through the
     * affected pointer.
     */
    if (!opt_relocatable) {
        struct integrity_state is;
        is.text_lo = text_origin;
        is.text_hi = text_origin + total_text;
        is.data_lo = data_org;
        is.data_hi = data_org + total_data;
        is.bss_lo  = bss_org;
        is.bss_hi  = bss_org + total_bss;
        is.out_of_range = 0;
        is.still_common = 0;
        sym_foreach(integrity_check_sym, &is);
        if (is.out_of_range > 0 || is.still_common > 0) {
            fprintf(stderr,
                    "%s: symbol integrity check: "
                    "%d out-of-range, %d still-common.\n",
                    progname, is.out_of_range, is.still_common);
            fprintf(stderr,
                    "%s: the output a.out will link but will "
                    "likely crash -- check for conflicting "
                    "extern vs. definition of the named symbols.\n",
                    progname);
        }
    }

    /*
     * Define linker boundary symbols for final executables.
     * User-defined symbols take precedence (not overridden).
     */
    if (!opt_relocatable) {
        static const char *ld_names[] = { "_etext", "_edata", "_end" };
        uint16_t ld_vals[3];
        struct ld_symbol *sp;
        int k;

        ld_vals[0] = text_origin + total_text;
        ld_vals[1] = data_org + total_data;
        ld_vals[2] = bss_org + total_bss;

        for (k = 0; k < 3; k++) {
            sp = sym_lookup(ld_names[k]);
            if (!sp || !sp->defined) {
                sym_enter(ld_names[k], N_ABS | N_EXT,
                          ld_vals[k], -1);
                ld_defsyms[nld_defsyms].name = ld_names[k];
                ld_defsyms[nld_defsyms].type = N_ABS | N_EXT;
                ld_defsyms[nld_defsyms].value = ld_vals[k];
                nld_defsyms++;
            }
        }
    }

    /* Check for unresolved symbols */
    if (!opt_relocatable) {
        int unresolved = sym_check_unresolved();
        if (unresolved > 0)
            fatal("%d unresolved symbol(s)", unresolved);
    }

    /* Resolve entry point */
    entry_sp = sym_lookup(entry_sym);
    if (entry_sp && entry_sp->defined) {
        entry_addr = entry_sp->value;
    } else {
        if (!opt_relocatable)
            warning("entry symbol '%s' undefined, using 0", entry_sym);
        entry_addr = text_origin;
    }

    if (verbose_flag) {
        fprintf(stderr, "\nSegment layout%s:\n",
                opt_split_id ? " (split I/D)" : "");
        fprintf(stderr, "  text: %06o - %06o (%u words)\n",
                text_origin, text_origin + total_text - 1, total_text);
        fprintf(stderr, "  data: %06o - %06o (%u words)%s\n",
                data_org, data_org + total_data - 1, total_data,
                opt_split_id ? " [D-space]" : "");
        fprintf(stderr, "  bss:  %06o - %06o (%u words)%s\n",
                bss_org, bss_org + total_bss - 1, total_bss,
                opt_split_id ? " [D-space]" : "");
        fprintf(stderr, "  entry: %06o (%s)\n", entry_addr, entry_sym);
    }

    /*
     * ============================================================
     * PASS 2: Apply relocations and write output
     * ============================================================
     */
    if (verbose_flag)
        fprintf(stderr, "\nPass 2: relocating\n");

    if (!opt_relocatable) {
        for (i = 0; i < nobj; i++) {
            if (verbose_flag)
                fprintf(stderr, "  relocating %s\n", objs[i]->filename);
            if (reloc_apply(objs[i]) < 0)
                errors++;
        }
    }

    if (errors)
        fatal("relocation errors");

    /* Write output */
    if (verbose_flag)
        fprintf(stderr, "\nWriting %s\n", outfile);

    if (opt_relocatable) {
        if (aout16_write_reloc(outfile, objs, nobj,
                               total_text, total_data, total_bss) < 0)
            fatal("error writing relocatable output");
    } else {
        if (aout16_write_exec(outfile, objs, nobj,
                              total_text, total_data, total_bss,
                              entry_addr, opt_strip,
                              opt_split_id ? A_MAGIC3 : A_MAGIC1,
                              ld_defsyms, nld_defsyms) < 0)
            fatal("error writing output file");
    }

    /* Generate map file if requested */
    if (opt_mapfile) {
        char mapname[1024];
        char srcmapname[1024];
        const char *dot;

        /* Replace .out extension with .map, or append .map */
        dot = strrchr(outfile, '.');
        if (dot) {
            size_t baselen = dot - outfile;
            snprintf(mapname, sizeof(mapname), "%.*s.map",
                     (int)baselen, outfile);
            snprintf(srcmapname, sizeof(srcmapname), "%.*s.srcmap",
                     (int)baselen, outfile);
        } else {
            snprintf(mapname, sizeof(mapname), "%s.map", outfile);
            snprintf(srcmapname, sizeof(srcmapname), "%s.srcmap",
                     outfile);
        }

        map_generate(mapname, objs, nobj,
                     text_origin, total_text,
                     data_org, total_data,
                     bss_org, total_bss);

        map_generate_srcmap(srcmapname, objs, nobj);
    }

    /* Clean up */
    for (i = 0; i < nobj; i++)
        aout16_free(objs[i]);
    free(objs);
    sym_free();

    return 0;
}
