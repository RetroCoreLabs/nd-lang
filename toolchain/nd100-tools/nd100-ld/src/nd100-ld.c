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
static int load_shared_bank(const char *filename);
static int load_overlay(struct ld_overlay *ovl);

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
static int opt_thunk_base = 0;
static uint16_t thunk_base_addr = 0;

/* Library search paths */
#define MAX_LIBDIRS 32
static const char *libdirs[MAX_LIBDIRS];
static int nlibdirs = 0;

/* Forced undefined symbols */
#define MAX_UNDEF 64
static const char *forced_undef[MAX_UNDEF];
static int nforced_undef = 0;

/* Shared-bank imports.  Each bank is a previously-linked .out file
 * whose TEXT/DATA/BSS exports become ABS externs in this link, so
 * references to them resolve to absolute addresses without pulling
 * in the bank's bytes.  See --shared-bank in usage(). */
#define MAX_BANKS 4
static const char *bank_files[MAX_BANKS];
static int nbanks = 0;

/* xexec output mode -- when set, output file has magic 0431 with a
 * 16-word ovlhdr after the exec header, and overlay text blocks are
 * appended after BASE data.  Used to build an auto-overlay kernel
 * image (2.11BSD h/exec.h struct xexec). */
static int opt_xexec = 0;

/* Overlay imports.  Each --overlay N <file.out> entry records an
 * overlay's index and source; the linker:
 *   (a) buffers the overlay's text bytes for emission after BASE data
 *       in the xexec output file (symbols are NOT imported -- thunks
 *       generated separately by tools/gen_overlay_thunks.py handle
 *       name resolution). */
#define MAX_OVERLAYS 15
static struct ld_overlay overlay_banks[MAX_OVERLAYS];
static int noverlays = 0;

/* Current overlay group for --overlay-group N mode.  When set to
 * 1..LD_NOVL, subsequent positional .o files and -l libraries are
 * tagged as belonging to that overlay; the linker places their text
 * at OVBASE (the overlay window VA) and auto-generates thunks in
 * BASE text for every TEXT|EXT defined therein.
 *
 * Reset to 0 by --end-overlay (-Y in PDP-11 ld).  Each new
 * --overlay-group N closes the previous group and starts a new one. */
static int curov = 0;

/* OVBASE -- VA at which overlay text lives.  MUST match the kernel's
 * overlay window base (nd100/ovparam.inc OVBASE_VPN and machparam.h),
 * since the window maps exactly this VA range to overlay physical frames.
 * Default 0130000 (VPN 44); override per-link with --overlay-base <octal>
 * when the overlay window is relocated. */
#ifndef OVBASE_DEFAULT
#define OVBASE_DEFAULT 0130000   /* VPN 44 * 1024 */
#endif
static long g_ovbase = OVBASE_DEFAULT;
#define OVBASE g_ovbase

/* Thunk sizes in words.
 *
 * Overlay thunks (5 words, split I/D safe):
 *   word 0: LDA *3    -- load overlay VA from I-space literal
 *   word 1: SAT N     -- overlay number in T
 *   word 2: JMP I *2  -- jump to _ovhndlr
 *   word 3: overlay_va
 *   word 4: _ovhndlr address
 *
 * BASE thunks (2 words, simple redirect):
 *   word 0: JMP I *1  -- jump indirect through next word
 *   word 1: real_addr
 *
 * BASE functions are always resident -- no overlay dispatch.
 * The 2-word JMP preserves L so leaf functions called from
 * interrupt handlers (non-PCC frames) work correctly. */
#define THUNK_WORDS_OVL  5
#define THUNK_WORDS_BASE 2

/* Input files and libraries (in order) */
#define MAX_INPUTS 256
struct input_entry {
    const char *path;
    int is_lib;     /* 1 = library (-l), 0 = object file */
    int overlay_no; /* 0 = BASE, 1..LD_NOVL = -Z overlay group */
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
        "  -t            Trace symbol resolution\n"
        "  --shared-bank <file.out>\n"
        "                Import symbols from a previously-linked a.out as\n"
        "                absolute externs.  Each TEXT/DATA/BSS|EXT symbol\n"
        "                in the bank is installed as ABS|EXT at its final\n"
        "                address, so references from input .o files resolve\n"
        "                without linking in the bank's bytes.  Used to share\n"
        "                text between multiple images via MMU page mapping.\n"
        "  --xexec       Emit xexec format (magic 0431) with 16-word ovlhdr\n"
        "                after the exec header.  Implied by --overlay-group.\n"
        "                See 2.11BSD h/exec.h struct xexec / ovlhdr.\n"
        "  --overlay <N> <file.out>\n"
        "                Register pre-linked overlay bank N (1..15).  The\n"
        "                overlay's text is buffered for inclusion in the\n"
        "                xexec output; symbols are NOT imported.  Use\n"
        "                tools/gen_overlay_thunks.py to generate thunks\n"
        "                externally when using this mode.\n"
        "  --overlay-group <N>\n"
        "                Begin overlay group N (1..15).  Subsequent positional\n"
        "                .o files and -l libraries until --end-overlay or the\n"
        "                next --overlay-group are tagged as belonging to this\n"
        "                overlay.  The linker places their text at OVBASE\n"
        "                (default 0130000 octal; see --overlay-base) and\n"
        "                auto-generates thunks in BASE\n"
        "                text for every TEXT|EXT symbol in the group.\n"
        "                PDP-11 ld equivalent: -Z.\n"
        "  --end-overlay\n"
        "                Close the current --overlay-group (return to BASE).\n"
        "                PDP-11 ld equivalent: -Y.\n"
        "  --thunk-base <addr>\n"
        "                Place overlay thunks at fixed VA (octal), independent\n"
        "                of BASE text size.  Prevents thunk addresses from\n"
        "                shifting when BASE text grows or shrinks.  The gap\n"
        "                between BASE text end and thunk start is zero-filled.\n"
        "                Must satisfy: text_origin+base_text <= addr and\n"
        "                addr + nthunks*5 <= OVBASE.\n"
        "  --overlay-base <addr>\n"
        "                VA (octal) where overlay text is placed and the\n"
        "                overlay window maps.  MUST match the kernel's\n"
        "                OVBASE_VPN (ovparam.inc / machparam.h).  Default\n"
        "                0130000 (VPN 44).\n"
        "  --big-endian  Write all output words in big-endian (ND-100 native)\n"
        "                byte order.  Default is little-endian (PDP-11 a.out).\n",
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
        if (argv[i][0] == '-' && argv[i][1] == '-') {
            if (strcmp(argv[i], "--shared-bank") == 0) {
                if (i + 1 >= argc)
                    fatal("--shared-bank requires a filename argument");
                if (nbanks >= MAX_BANKS)
                    fatal("too many --shared-bank options (max %d)",
                          MAX_BANKS);
                bank_files[nbanks++] = argv[++i];
                continue;
            }
            if (strcmp(argv[i], "--xexec") == 0) {
                opt_xexec = 1;
                continue;
            }
            if (strcmp(argv[i], "--overlay") == 0) {
                long idx;
                char *endp;
                if (i + 2 >= argc)
                    fatal("--overlay requires <N> <file.out> arguments");
                if (noverlays >= MAX_OVERLAYS)
                    fatal("too many --overlay options (max %d)",
                          MAX_OVERLAYS);
                idx = strtol(argv[++i], &endp, 10);
                if (*endp != '\0' || idx < 1 || idx > LD_NOVL)
                    fatal("--overlay index must be 1..%d (got %s)",
                          LD_NOVL, argv[i]);
                overlay_banks[noverlays].index = (uint16_t)idx;
                overlay_banks[noverlays].path = argv[++i];
                overlay_banks[noverlays].a_text = 0;
                overlay_banks[noverlays].a_text_disk = 0;
                overlay_banks[noverlays].text = NULL;
                overlay_banks[noverlays].va_base = OVBASE;
                overlay_banks[noverlays].cur_offset = 0;
                noverlays++;
                continue;
            }
            if (strcmp(argv[i], "--overlay-group") == 0) {
                /* Start of overlay group N.  Subsequent positional
                 * .o's and -l libraries until the next
                 * --overlay-group or --end-overlay are tagged as
                 * belonging to this group.
                 *
                 * PDP-11 ld equivalent: -Z flag before each group. */
                long idx;
                char *endp;
                if (i + 1 >= argc)
                    fatal("--overlay-group requires <N> argument");
                idx = strtol(argv[++i], &endp, 10);
                if (*endp != '\0' || idx < 1 || idx > LD_NOVL)
                    fatal("--overlay-group index must be 1..%d (got %s)",
                          LD_NOVL, argv[i]);
                curov = (int)idx;
                /* Ensure a ld_overlay entry exists for this group,
                 * even if --overlay-group is used without any explicit
                 * --overlay (so we always have somewhere to track
                 * cumulative text size). */
                {
                    int j, found = -1;
                    for (j = 0; j < noverlays; j++) {
                        if (overlay_banks[j].index == curov) {
                            found = j;
                            break;
                        }
                    }
                    if (found < 0) {
                        if (noverlays >= MAX_OVERLAYS)
                            fatal("too many overlay groups");
                        overlay_banks[noverlays].index = (uint16_t)curov;
                        overlay_banks[noverlays].path = NULL;
                        overlay_banks[noverlays].a_text = 0;
                        overlay_banks[noverlays].a_text_disk = 0;
                        overlay_banks[noverlays].text = NULL;
                        overlay_banks[noverlays].va_base = OVBASE;
                        overlay_banks[noverlays].cur_offset = 0;
                        noverlays++;
                    }
                }
                /* --overlay-group implies --xexec (output must carry
                 * ovlhdr so stage2 knows how to load). */
                opt_xexec = 1;
                continue;
            }
            if (strcmp(argv[i], "--thunk-base") == 0) {
                if (i + 1 >= argc)
                    fatal("--thunk-base requires an address argument");
                opt_thunk_base = 1;
                thunk_base_addr =
                    (uint16_t)strtoul(argv[++i], NULL, 8);
                continue;
            }
            if (strcmp(argv[i], "--overlay-base") == 0) {
                if (i + 1 >= argc)
                    fatal("--overlay-base requires an address argument");
                g_ovbase = strtoul(argv[++i], NULL, 8);
                continue;
            }
            if (strcmp(argv[i], "--big-endian") == 0) {
                big_endian_flag = 1;
                continue;
            }
            if (strcmp(argv[i], "--end-overlay") == 0) {
                /* Close current overlay group.  PDP-11 ld -Y. */
                curov = 0;
                continue;
            }
            fatal("unknown long option: %s", argv[i]);
        }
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
                inputs[ninputs].overlay_no = curov;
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
            inputs[ninputs].overlay_no = curov;
            ninputs++;
        }
    }

    if (ninputs == 0) {
        fprintf(stderr, "%s: no input files\n", progname);
        usage();
    }
}

/*
 * Load a shared-bank a.out file and install its exported symbols
 * as ABS|EXT entries in the global symbol table.
 *
 * The bank is a previously-linked executable whose text/data live
 * at their final absolute addresses.  For each defined external
 * symbol (TEXT|EXT, DATA|EXT, BSS|EXT, ABS|EXT), we register it
 * here as an absolute address so references from the current link's
 * input .o files resolve correctly -- without linking the bank's
 * bytes into the output.
 *
 * At runtime, the loader is responsible for mapping the bank's
 * physical pages into the process's address space at the same VAs.
 * Typical use: two images (unix.out + monitor.out) share a common
 * text bank via MMU page mapping so PIL 2 and PIL 3 both execute
 * the same physical code.
 *
 * Returns 0 on success, -1 on error.
 */
static int
load_shared_bank(const char *filename)
{
    struct obj_file *bank;
    int i, imported = 0;

    bank = aout16_read(filename);
    if (!bank) {
        fprintf(stderr, "%s: --shared-bank: cannot read %s\n",
                progname, filename);
        return -1;
    }

    for (i = 0; i < bank->nsyms; i++) {
        uint16_t ntype = bank->syms[i].n_type & 0xFF;
        uint16_t nvalue = bank->syms[i].n_value;
        uint8_t base = ntype & N_TYPE_MASK;
        const char *name;

        /* Skip stabs debug entries (same heuristic as process_symbols):
         * stab types have the high bits above the regular range. */
        if (ntype & 0xE0 && (ntype & 0xE0) != N_EXT)
            continue;

        /* Only import externals; internal/local symbols aren't useful. */
        if (!(ntype & N_EXT))
            continue;

        /* Must be defined.  An UNDF|EXT in the bank is just an
         * external the bank itself didn't resolve -- skip it. */
        if (base == N_UNDF)
            continue;

        /* Known-good defined types. */
        if (base != N_TEXT && base != N_DATA &&
            base != N_BSS && base != N_ABS)
            continue;

        name = aout16_sym_name(bank, i);
        if (!name || !*name)
            continue;

        /* Skip linker-synthesized boundary symbols.  Each bank has
         * its own _etext/_edata/_end reflecting ITS segment ends --
         * those aren't meaningful to the consumer, and every bank
         * exports them, so two banks would multiply-define. */
        if (strcmp(name, "_etext") == 0 ||
            strcmp(name, "_edata") == 0 ||
            strcmp(name, "_end") == 0)
            continue;

        /* If this exact symbol is already in the table (e.g. imported
         * from an earlier --shared-bank at the SAME address), skip
         * silently.  A real conflict -- same name, different value --
         * still errors via sym_enter below. */
        {
            struct ld_symbol *existing = sym_lookup(name);
            if (existing && existing->defined &&
                existing->type == (N_ABS | N_EXT) &&
                existing->value == nvalue) {
                continue;
            }
        }

        /* Install as ABS|EXT at its absolute address.  obj_index -1
         * marks this as linker-synthesized (not from any input .o). */
        if (!sym_enter(name, N_ABS | N_EXT, nvalue, -1)) {
            fprintf(stderr,
                    "%s: --shared-bank: cannot import '%s' "
                    "(conflicting definition in current link?)\n",
                    progname, name);
            aout16_free(bank);
            return -1;
        }
        imported++;
    }

    if (verbose_flag)
        fprintf(stderr, "  shared bank %s: imported %d symbol(s)\n",
                filename, imported);

    aout16_free(bank);
    return 0;
}

/*
 * Load a --overlay bank.  Buffers the overlay's text bytes for
 * later emission into the xexec output; does NOT import symbols.
 *
 * An overlay bank is a pre-linked .out file whose text was placed at
 * the overlay VA (typically 050000).  Name resolution for overlay
 * functions is handled by the accompanying thunks file (produced by
 * tools/gen_overlay_thunks.py) which defines the user-visible name
 * and bakes the overlay VA in as a literal.  If --overlay also
 * imported the overlay's symbols as ABS|EXT, they would collide
 * with the thunk's TEXT|EXT definitions.
 *
 * If you want symbol imports (e.g. for direct calls bypassing the
 * overlay switch), use --shared-bank instead.
 *
 * Returns 0 on success, -1 on error.
 */
static int
load_overlay(struct ld_overlay *ovl)
{
    struct obj_file *bank;

    bank = aout16_read(ovl->path);
    if (!bank) {
        fprintf(stderr, "%s: --overlay %d: cannot read %s\n",
                progname, ovl->index, ovl->path);
        return -1;
    }

    /* Validate: overlay must have text. */
    if (bank->hdr.a_text == 0) {
        fprintf(stderr,
                "%s: --overlay %d: %s has no text section\n",
                progname, ovl->index, ovl->path);
        aout16_free(bank);
        return -1;
    }

    /* Buffer the text bytes.  aout16_read has them in bank->text as
     * a uint16_t* array; we copy so aout16_free can release the
     * obj_file. */
    ovl->a_text = bank->hdr.a_text;
    ovl->a_text_disk = bank->hdr.a_text;
    if (ovl->text) {
        free(ovl->text);
        ovl->text = NULL;
    }
    ovl->text = xmalloc(ovl->a_text * sizeof(uint16_t));
    memcpy(ovl->text, bank->text, ovl->a_text * sizeof(uint16_t));

    if (verbose_flag)
        fprintf(stderr,
                "  overlay %d: %s -- %u text words buffered (symbols NOT imported)\n",
                ovl->index, ovl->path, (unsigned)ovl->a_text);

    aout16_free(bank);
    return 0;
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

        /* N_GSYM stabs (stab type 0x20) collide EXACTLY with N_EXT
         * (0x20) in this a.out variant, so a `.stabs "_x:G1",32,...'
         * debug entry reaches here looking like an undefined external
         * and gets reported as `undefined symbol '_x:G1''.  Real symbol
         * names never contain ':'; stab names do (name:letter...).
         * Skip them, matching the ':' disambiguation aout16.c already
         * uses for the N_FUN/N_BSS|N_EXT collision. */
        if (strchr(name, ':'))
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
        sym->common_allocated = 1;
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
    int read_errors = 0;
    int sym_errors = 0;
    int lib_errors = 0;

    /* Pass 1 overlay-aware text position tracking.
     * Base text accumulates in pass1_base_text (uint32_t to avoid
     * uint16_t wrap when total base+overlay text > 65535 words).
     * Overlay text is tracked per-group starting at OVBASE. */
    uint32_t pass1_base_text = 0;
    uint16_t pass1_ov_pos[LD_NOVL + 1];

    progname = argv[0];
    parse_args(argc, argv);
    sym_init();

    /* Initialize object file array */
    maxobj = 64;
    objs = xmalloc(maxobj * sizeof(struct obj_file *));
    nobj = 0;

    /* Load shared banks.  Their exported symbols become ABS|EXT
     * entries so references from input .o files resolve to the
     * bank's final absolute addresses.  Must happen before any
     * forced_undef / input processing so archive resolution sees
     * the imports. */
    for (i = 0; i < nbanks; i++) {
        if (load_shared_bank(bank_files[i]) < 0)
            fatal("--shared-bank failed for %s", bank_files[i]);
    }

    /* Load pre-linked overlay banks (from --overlay <file.out>).
     * Entries with path == NULL are --overlay-group placeholders
     * (their text comes from obj_files tagged with overlay_no); skip
     * those here -- the layout pass below handles them. */
    for (i = 0; i < noverlays; i++) {
        if (overlay_banks[i].path == NULL)
            continue;
        if (load_overlay(&overlay_banks[i]) < 0)
            fatal("--overlay failed for %s", overlay_banks[i].path);
    }

    /* Sanity: --overlay without --xexec is suspicious (overlay bytes
     * would be imported as symbols but not emitted into the image). */
    if (noverlays > 0 && !opt_xexec) {
        fprintf(stderr,
                "%s: warning: --overlay used without --xexec; "
                "overlay texts will NOT be embedded in output\n",
                progname);
    }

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

    {
        int n;
        for (n = 0; n <= LD_NOVL; n++)
            pass1_ov_pos[n] = OVBASE;
    }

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
                    if (ar_load_needed(libpath, &objs, &nobj, &maxobj) < 0) {
                        lib_errors++;
                        errors++;
                    }

                    for (j = prev_nobj; j < nobj; j++) {
                        /* Propagate overlay group from the -l input
                         * BEFORE computing text_base (overlay objects
                         * go at OVBASE, not after base text). */
                        objs[j]->overlay_no = inputs[i].overlay_no;

                        if (objs[j]->overlay_no == 0) {
                            objs[j]->text_base =
                                (uint16_t)(pass1_base_text + text_origin);
                            pass1_base_text += objs[j]->hdr.a_text;
                        } else {
                            objs[j]->text_base =
                                pass1_ov_pos[objs[j]->overlay_no];
                            pass1_ov_pos[objs[j]->overlay_no] +=
                                objs[j]->hdr.a_text;
                        }
                        objs[j]->data_base = 0;
                        objs[j]->bss_base = 0;

                        if (process_symbols(objs[j], j) < 0) {
                            sym_errors++;
                            errors++;
                        }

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
                fprintf(stderr, "%s: error reading %s\n",
                        progname, inputs[i].path);
                read_errors++;
                errors++;
                continue;
            }

            if (nobj >= maxobj) {
                maxobj *= 2;
                objs = xrealloc(objs, maxobj * sizeof(struct obj_file *));
            }
            objs[nobj] = obj;
            nobj++;

            /* Tag overlay membership from the command-line context.
             * 0 = BASE; 1..LD_NOVL = --overlay-group N. */
            obj->overlay_no = inputs[i].overlay_no;

            /* Process symbols now so that later -l library
             * searches can see this file's undefined references
             * and defined symbols.  Bases are temporary here;
             * they get recomputed after all files are loaded.
             *
             * Overlay objects get text_base at OVBASE (their
             * runtime VA), not cumulative after base text.
             * This prevents uint16_t overflow when total
             * base+overlay text exceeds 65535 words. */
            if (obj->overlay_no == 0) {
                obj->text_base =
                    (uint16_t)(pass1_base_text + text_origin);
                pass1_base_text += obj->hdr.a_text;
            } else {
                obj->text_base =
                    pass1_ov_pos[obj->overlay_no];
                pass1_ov_pos[obj->overlay_no] +=
                    obj->hdr.a_text;
            }
            obj->data_base = 0;
            obj->bss_base = 0;
            if (process_symbols(obj, nobj - 1) < 0) {
                sym_errors++;
                errors++;
            }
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
                    if (ar_load_needed(libpath, &objs, &nobj, &maxobj) < 0) {
                        lib_errors++;
                        errors++;
                    }

                    for (j = prev_nobj; j < nobj; j++) {
                        /* Propagate overlay group BEFORE text_base. */
                        objs[j]->overlay_no = inputs[i].overlay_no;

                        if (objs[j]->overlay_no == 0) {
                            objs[j]->text_base =
                                (uint16_t)(pass1_base_text + text_origin);
                            pass1_base_text += objs[j]->hdr.a_text;
                        } else {
                            objs[j]->text_base =
                                pass1_ov_pos[objs[j]->overlay_no];
                            pass1_ov_pos[objs[j]->overlay_no] +=
                                objs[j]->hdr.a_text;
                        }
                        objs[j]->data_base = 0;
                        objs[j]->bss_base = 0;

                        if (process_symbols(objs[j], j) < 0) {
                            sym_errors++;
                            errors++;
                        }

                        total_text += objs[j]->hdr.a_text;
                        total_data += objs[j]->hdr.a_data;
                        total_bss += objs[j]->hdr.a_bss;
                    }
                } while (nobj > prev_nobj);
            }
        } while (nobj > rescan_prev);
    }

    if (errors) {
        fprintf(stderr, "%s: %d error(s) in pass 1", progname, errors);
        if (read_errors)
            fprintf(stderr, ", %d file read error(s)", read_errors);
        if (sym_errors)
            fprintf(stderr, ", %d multiply-defined symbol(s)", sym_errors);
        if (lib_errors)
            fprintf(stderr, ", %d library error(s)", lib_errors);
        fprintf(stderr, "\n");
        fatal("cannot continue; see errors above");
    }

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
    /*
     * Segment size accounting.
     *
     * BASE text = sum of all .o's whose overlay_no == 0.
     * Overlay text (per group N) = sum of .o's with overlay_no == N.
     *
     * For --overlay-group mode the linker also reserves THUNK_WORDS
     * words per overlay TEXT|EXT symbol in BASE text (the auto-
     * generated stubs through which every overlay call is mediated,
     * matching PDP-11 ld -Z semantics).
     *
     * Data and BSS are segment-unified (shared between BASE and
     * overlays) because ND-100 PT 3 covers both kernel-image and
     * monitor-image kernel D-space.
     */
    uint32_t sum_text_base = 0;     /* sum of base .o's text sizes */
    uint32_t sum_data = 0;
    uint32_t sum_bss = 0;
    uint32_t ov_text_total[LD_NOVL + 1];
    int nthunks = 0;
    int nthunks_base = 0;   /* BASE TEXT|EXT: 2-word JMP redirect */
    int nthunks_ovl = 0;    /* overlay TEXT|EXT: 5-word dispatch */
    uint32_t thunk_total_words = 0;
    uint32_t thunk_region_start = 0;
    {
        uint32_t sum_text_all = 0;
        int n;

        for (n = 0; n <= LD_NOVL; n++)
            ov_text_total[n] = 0;

        for (i = 0; i < nobj; i++) {
            uint8_t ov = objs[i]->overlay_no;
            sum_text_all += objs[i]->hdr.a_text;
            sum_data     += objs[i]->hdr.a_data;
            sum_bss      += objs[i]->hdr.a_bss;

            if (ov == 0) {
                sum_text_base += objs[i]->hdr.a_text;
            } else if (ov <= LD_NOVL) {
                ov_text_total[ov] += objs[i]->hdr.a_text;
            }

            /* Count TEXT|EXT symbols for thunk generation.
             * BASE objects get 2-word JMP redirects.
             * Overlay objects get 5-word overlay dispatch stubs.
             * Must match the assignment loop filters. */
            {
                int j;
                for (j = 0; j < objs[i]->nsyms; j++) {
                    uint16_t nt = objs[i]->syms[j].n_type & 0xFF;
                    const char *sname;
                    if ((nt & 0xE0) && (nt & 0xE0) != N_EXT)
                        continue;  /* stabs */
                    if (!(nt & N_EXT))
                        continue;
                    if ((nt & N_TYPE_MASK) != N_TEXT)
                        continue;
                    sname = aout16_sym_name(objs[i], j);
                    if (!sname || !*sname)
                        continue;
                    if (ov == 0)
                        nthunks_base++;
                    else
                        nthunks_ovl++;
                }
            }
        }

        nthunks = nthunks_base + nthunks_ovl;
        thunk_total_words = (uint32_t)nthunks_base * THUNK_WORDS_BASE
                          + (uint32_t)nthunks_ovl * THUNK_WORDS_OVL;

        /* Reserve thunk space in BASE text.
         *
         * --thunk-base <addr>: place thunks at a fixed VA, independent
         * of BASE text size.  The gap between BASE text end and the
         * thunk region is zero-filled by the output writer.  This
         * prevents thunk VAs from shifting when BASE text grows/shrinks.
         *
         * Without --thunk-base: thunks are packed immediately after
         * BASE text (original behaviour). */
        uint32_t base_with_thunks;

        if (opt_thunk_base && nthunks > 0) {
            /* Validate: BASE text must not overflow into fixed thunks. */
            uint32_t base_end = text_origin + sum_text_base;
            if (base_end > thunk_base_addr) {
                fprintf(stderr,
                    "%s: BASE text ends at 0%o but --thunk-base is 0%o\n"
                    "%s: BASE text overflows the thunk region.\n"
                    "%s: move code out of BASE, or raise --thunk-base.\n",
                    progname, (unsigned)base_end,
                    (unsigned)thunk_base_addr,
                    progname, progname);
                fatal("BASE text overflows --thunk-base");
            }
            thunk_region_start = thunk_base_addr;
            base_with_thunks = (thunk_base_addr - text_origin)
                             + thunk_total_words;
        } else {
            thunk_region_start = text_origin + sum_text_base;
            base_with_thunks = sum_text_base + thunk_total_words;
        }

        /* --overlay-group requires base+thunks to fit in the
         * [text_origin, OVBASE) window so overlay text at OVBASE
         * doesn't collide with BASE.  */
        if (opt_xexec && nthunks > 0) {
            uint32_t thunk_end =
                thunk_region_start + thunk_total_words;
            if (thunk_end > OVBASE) {
                fprintf(stderr,
                    "%s: thunks at 0%o + %d thunks (%u words) = end 0%o\n"
                    "%s: would push past OVBASE (0%o).\n"
                    "%s: move code out of BASE into an overlay, or raise\n"
                    "%s: OVBASE at build time.\n",
                    progname, (unsigned)thunk_region_start,
                    nthunks, (unsigned)thunk_total_words,
                    (unsigned)thunk_end,
                    progname, (unsigned)OVBASE,
                    progname, progname);
                fatal("thunks overflow overlay window");
            }
        }

        /* Cap check against 16-bit segment limits.  For xexec mode
         * the effective 'text' we carry in the header is base+thunks
         * (overlays are stored separately per ov_siz[]).  Otherwise
         * it's the full sum. */
        uint32_t final_text = opt_xexec ? base_with_thunks : sum_text_all;
        if (final_text > 65535u || sum_data > 65535u || sum_bss > 65535u) {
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
                progname, progname, (unsigned)final_text,
                progname, (unsigned)sum_data,
                progname, (unsigned)sum_bss,
                progname, progname, progname, progname, progname);
            fatal("input too large for 16-bit a.out segments");
        }

        total_text = (uint16_t)final_text;
        total_data = (uint16_t)sum_data;
        total_bss  = (uint16_t)sum_bss;
    }

    /* For split I/D or xexec, pad text to click boundary (1024 words).
     * Pages are 1024 words.  If text is not click-aligned:
     *   - split I/D: D-space VPN 0 would not point to data[0].
     *   - xexec: overlay blobs follow text in the file, so
     *     ov_click = (text_start + a_text) >> 10 truncates and
     *     overlay_init reads from the wrong physical address.
     * Padding ensures both data and overlays start at clean
     * page boundaries. */
    if ((opt_split_id || opt_xexec) && (total_text & 1023)) {
        uint16_t padded = (total_text + 1023) & ~1023;
        if (verbose_flag)
            fprintf(stderr, "  click-align: padding text from %u to %u words\n",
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

    /*
     * Assign per-file base addresses.
     *
     * BASE .o's: packed starting at text_origin.
     * Overlay .o's: packed per-group starting at OVBASE; every
     * overlay group shares the same VA range because at runtime
     * they are banked into the same I-space window by the MMU.
     * Two overlays' functions occupy the same VAs; they're
     * distinguished by which physical frames PT3 maps in.
     *
     * For data/bss all .o's (base + overlays) contribute to the
     * shared kernel D-space.  This matches the PDP-11 model where
     * overlays share data segment with base.
     */
    {
        uint16_t text_pos = text_origin;
        uint16_t ov_pos[LD_NOVL + 1];
        uint16_t data_pos = data_org;
        uint16_t bss_pos = bss_org;
        int n;

        for (n = 0; n <= LD_NOVL; n++)
            ov_pos[n] = OVBASE;

        for (i = 0; i < nobj; i++) {
            uint8_t ov = objs[i]->overlay_no;
            if (ov == 0) {
                objs[i]->text_base = text_pos;
                text_pos += objs[i]->hdr.a_text;
            } else if (ov <= LD_NOVL) {
                objs[i]->text_base = ov_pos[ov];
                ov_pos[ov] += objs[i]->hdr.a_text;
            }
            objs[i]->data_base = data_pos;
            objs[i]->bss_base = bss_pos;

            data_pos += objs[i]->hdr.a_data;
            bss_pos  += objs[i]->hdr.a_bss;
        }

        /* Record per-overlay text totals into overlay_banks[] so
         * the writer emits them as ovlhdr.ov_siz[] in xexec. */
        for (n = 1; n <= LD_NOVL; n++) {
            if (ov_text_total[n] == 0)
                continue;
            /* Ensure an overlay_banks entry exists for this group. */
            int found = -1;
            int k;
            for (k = 0; k < noverlays; k++) {
                if (overlay_banks[k].index == n) {
                    found = k;
                    break;
                }
            }
            if (found < 0) {
                if (noverlays >= MAX_OVERLAYS)
                    fatal("internal: overlay table overflow");
                overlay_banks[noverlays].index = (uint16_t)n;
                overlay_banks[noverlays].path = NULL;
                overlay_banks[noverlays].a_text_disk = 0;
                overlay_banks[noverlays].text = NULL;
                overlay_banks[noverlays].va_base = OVBASE;
                overlay_banks[noverlays].cur_offset = 0;
                found = noverlays;
                noverlays++;
            }
            overlay_banks[found].a_text = (uint16_t)ov_text_total[n];
        }
    }

    /* Now process symbols with correct base addresses */
    sym_free();
    sym_init();

    /* Re-import shared-bank + overlay symbols into the cleared
     * symbol table so pass-2 resolution sees them as ABS|EXT. */
    for (i = 0; i < nbanks; i++) {
        if (load_shared_bank(bank_files[i]) < 0)
            fatal("--shared-bank reload failed for %s", bank_files[i]);
    }
    for (i = 0; i < noverlays; i++) {
        if (overlay_banks[i].path == NULL)
            continue;
        if (load_overlay(&overlay_banks[i]) < 0)
            fatal("--overlay reload failed for %s",
                  overlay_banks[i].path);
    }

    for (i = 0; i < nforced_undef; i++)
        sym_enter(forced_undef[i], N_UNDF | N_EXT, 0, -1);

    for (i = 0; i < nobj; i++) {
        if (process_symbols(objs[i], i) < 0)
            errors++;
    }

    /*
     * Auto-overlay symbol rewriting + thunk table construction.
     *
     * Two kinds of thunks:
     *
     *   BASE TEXT|EXT (overlay_no == 0):
     *     2-word JMP I redirect.  The symbol's value is rewritten
     *     to the thunk VA; sovalue holds the original BASE address.
     *     This provides stable addresses at --thunk-base for leaf
     *     functions called from interrupt handlers (no csav/cret).
     *
     *   Overlay TEXT|EXT (overlay_no > 0):
     *     5-word overlay dispatch stub.  The symbol's value becomes
     *     the thunk VA; sovalue holds the overlay VA.
     *
     * Walk ALL objects (BASE first, then overlays) and for each
     * TEXT|EXT symbol, assign a thunk at the current position.
     * BASE thunks advance by 2 words, overlay by 5.
     */
    struct ld_thunks thunks_info;
    memset(&thunks_info, 0, sizeof(thunks_info));

    if (opt_xexec && nthunks > 0) {
        uint16_t thunk_area_base = (uint16_t)thunk_region_start;
        int thunk_index = 0;
        uint32_t thunk_pos = 0;  /* cumulative word offset for VA */

        thunks_info.base_va = thunk_area_base;
        thunks_info.text_offset =
            (uint16_t)(thunk_area_base - text_origin);
        thunks_info.n = nthunks;
        thunks_info.total_words = thunk_total_words;
        thunks_info.overlay_no = xmalloc(nthunks * sizeof(uint8_t));
        thunks_info.sovalue    = xmalloc(nthunks * sizeof(uint16_t));
        thunks_info.thunk_va   = xmalloc(nthunks * sizeof(uint16_t));
        memset(thunks_info.overlay_no, 0, nthunks * sizeof(uint8_t));
        memset(thunks_info.sovalue, 0, nthunks * sizeof(uint16_t));
        memset(thunks_info.thunk_va, 0, nthunks * sizeof(uint16_t));

        /* Pass 1: BASE objects -- 2-word JMP redirects. */
        for (i = 0; i < nobj; i++) {
            uint8_t ov = objs[i]->overlay_no;
            int j;
            if (ov != 0)
                continue;
            for (j = 0; j < objs[i]->nsyms; j++) {
                uint16_t nt = objs[i]->syms[j].n_type & 0xFF;
                if ((nt & 0xE0) && (nt & 0xE0) != N_EXT)
                    continue;
                if (!(nt & N_EXT))
                    continue;
                if ((nt & N_TYPE_MASK) != N_TEXT)
                    continue;

                const char *name = aout16_sym_name(objs[i], j);
                if (!name || !*name)
                    continue;
                struct ld_symbol *sp = sym_lookup(name);
                if (!sp || !sp->defined)
                    continue;

                uint16_t tva = (uint16_t)(thunk_area_base + thunk_pos);

                /* Save original BASE address, redirect to thunk. */
                sp->sovalue    = sp->value;
                sp->value      = tva;
                /* overlay_no stays 0 for BASE thunks. */

                if (verbose_flag)
                    fprintf(stderr,
                            "  thunk[%d]: '%s' BASE sovalue=0%o -> thunk VA 0%o\n",
                            thunk_index, name,
                            (unsigned)sp->sovalue,
                            (unsigned)sp->value);

                thunks_info.overlay_no[thunk_index] = 0;
                thunks_info.sovalue[thunk_index]    = sp->sovalue;
                thunks_info.thunk_va[thunk_index]   = tva;

                thunk_index++;
                thunk_pos += THUNK_WORDS_BASE;
            }
        }

        /* Pass 2: Overlay objects -- 5-word dispatch stubs. */
        for (i = 0; i < nobj; i++) {
            uint8_t ov = objs[i]->overlay_no;
            int j;
            if (ov == 0)
                continue;
            for (j = 0; j < objs[i]->nsyms; j++) {
                uint16_t nt = objs[i]->syms[j].n_type & 0xFF;
                if ((nt & 0xE0) && (nt & 0xE0) != N_EXT)
                    continue;
                if (!(nt & N_EXT))
                    continue;
                if ((nt & N_TYPE_MASK) != N_TEXT)
                    continue;

                const char *name = aout16_sym_name(objs[i], j);
                if (!name || !*name)
                    continue;
                struct ld_symbol *sp = sym_lookup(name);
                if (!sp || !sp->defined)
                    continue;

                uint16_t tva = (uint16_t)(thunk_area_base + thunk_pos);

                /* Record overlay info. */
                sp->overlay_no = ov;
                sp->sovalue    = sp->value;
                sp->value      = tva;

                if (verbose_flag)
                    fprintf(stderr,
                            "  thunk[%d]: '%s' ov=%d sovalue=0%o -> thunk VA 0%o\n",
                            thunk_index, name, ov,
                            (unsigned)sp->sovalue,
                            (unsigned)sp->value);

                thunks_info.overlay_no[thunk_index] = ov;
                thunks_info.sovalue[thunk_index]    = sp->sovalue;
                thunks_info.thunk_va[thunk_index]   = tva;

                thunk_index++;
                thunk_pos += THUNK_WORDS_OVL;
            }
        }

        if (thunk_index != nthunks) {
            warning("counted %d TEXT|EXT symbols "
                    "but assigned only %d thunks",
                    nthunks, thunk_index);
            thunks_info.n = thunk_index;
            thunks_info.total_words = thunk_pos;
        }

        if (verbose_flag)
            fprintf(stderr,
                    "  auto-overlay: %d thunks (%d BASE + %d overlay) "
                    "at 0%o..0%o (%u words)\n",
                    thunk_index, nthunks_base, nthunks_ovl,
                    thunk_area_base,
                    (unsigned)(thunk_area_base + thunk_pos - 1),
                    (unsigned)thunk_pos);

        /* Resolve _ovhndlr now so writer can bake it into overlay thunks. */
        if (nthunks_ovl > 0) {
            struct ld_symbol *sp = sym_lookup("_ovhndlr");
            if (!sp || !sp->defined) {
                fatal("--overlay-group requires _ovhndlr to be defined "
                      "in BASE (provide nd100/mch_overlay.o or "
                      "equivalent)");
            }
            thunks_info.ovhndlr_addr = sp->value;
        }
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

    /*
     * Verify overlay sovalue-vs-blob alignment (always-on for xexec).
     *
     * For each overlay TEXT|EXT symbol, its sovalue (overlay VA) must
     * equal OVBASE + accumulated text offset of prior .o files in the
     * same group + the symbol's file-relative n_value.  If these
     * disagree, the thunk will jump to the wrong code.
     *
     * This check runs after relocation and before output.
     */
    if (opt_xexec && thunks_info.n > 0) {
        uint16_t verify_pos[LD_NOVL + 1];
        int n, mismatches = 0, collisions = 0;

        for (n = 0; n <= LD_NOVL; n++)
            verify_pos[n] = OVBASE;

        for (i = 0; i < nobj; i++) {
            uint8_t ov = objs[i]->overlay_no;
            int j;
            if (ov == 0 || ov > LD_NOVL)
                continue;

            for (j = 0; j < objs[i]->nsyms; j++) {
                uint16_t nt = objs[i]->syms[j].n_type & 0xFF;
                if ((nt & 0xE0) && (nt & 0xE0) != N_EXT)
                    continue;
                if (!(nt & N_EXT))
                    continue;
                if ((nt & N_TYPE_MASK) != N_TEXT)
                    continue;

                const char *name = aout16_sym_name(objs[i], j);
                if (!name || !*name)
                    continue;
                struct ld_symbol *sp = sym_lookup(name);
                if (!sp || !sp->defined || sp->overlay_no == 0)
                    continue;

                uint16_t expected_va =
                    verify_pos[ov] + objs[i]->syms[j].n_value;
                if (sp->sovalue != expected_va) {
                    fprintf(stderr,
                            "%s: SOVALUE MISMATCH: '%s' ov=%d "
                            "sovalue=0%o expected=0%o "
                            "(verify_pos=0%o n_value=0%o)\n",
                            progname, name, ov,
                            (unsigned)sp->sovalue,
                            (unsigned)expected_va,
                            (unsigned)verify_pos[ov],
                            (unsigned)objs[i]->syms[j].n_value);
                    mismatches++;
                }
            }
            verify_pos[ov] += objs[i]->hdr.a_text;
        }

        /*
         * Detect sovalue collisions across overlay groups.
         *
         * All overlays start at OVBASE, so functions at the same offset
         * in different groups share the same overlay VA.  This is
         * expected (the MMU switches physical pages), but it means
         * sym_lookup_by_sovalue must filter by overlay_no.  Log
         * collisions in verbose mode so users can see the overlap.
         */
        if (verbose_flag) {
            for (i = 0; i < nobj; i++) {
                uint8_t ov = objs[i]->overlay_no;
                int j;
                if (ov == 0 || ov > LD_NOVL)
                    continue;
                for (j = 0; j < objs[i]->nsyms; j++) {
                    uint16_t nt = objs[i]->syms[j].n_type & 0xFF;
                    if ((nt & 0xE0) && (nt & 0xE0) != N_EXT)
                        continue;
                    if (!(nt & N_EXT))
                        continue;
                    if ((nt & N_TYPE_MASK) != N_TEXT)
                        continue;
                    const char *name = aout16_sym_name(objs[i], j);
                    if (!name || !*name)
                        continue;
                    struct ld_symbol *sp = sym_lookup(name);
                    if (!sp || !sp->defined || sp->overlay_no == 0)
                        continue;
                    /* Simple collision check: scan all thunks for
                     * matching sovalue with different overlay. */
                    {
                        int t;
                        for (t = 0; t < thunks_info.n; t++) {
                            if (thunks_info.sovalue[t] == sp->sovalue &&
                                thunks_info.overlay_no[t] != ov) {
                                fprintf(stderr,
                                    "  sovalue collision: '%s' ov=%d "
                                    "and thunk[%d] ov=%d both at 0%o\n",
                                    name, ov, t,
                                    thunks_info.overlay_no[t],
                                    (unsigned)sp->sovalue);
                                collisions++;
                                break;
                            }
                        }
                    }
                }
            }
        }

        if (mismatches > 0)
            fatal("%d sovalue mismatch(es) -- thunks would jump "
                  "to wrong overlay code", mismatches);
        if (verbose_flag) {
            if (collisions > 0)
                fprintf(stderr,
                        "  %d sovalue collision(s) across overlay "
                        "groups (harmless -- resolved by overlay_no)\n",
                        collisions);
            fprintf(stderr, "  overlay sovalue verify: all OK\n");
        }
    }

    /* Write output */
    if (verbose_flag)
        fprintf(stderr, "\nWriting %s\n", outfile);

    if (opt_relocatable) {
        if (aout16_write_reloc(outfile, objs, nobj,
                               total_text, total_data, total_bss) < 0)
            fatal("error writing relocatable output");
    } else {
        {
            uint16_t out_magic;
            if (opt_xexec)
                out_magic = A_MAGIC_XEXEC;
            else if (opt_split_id)
                out_magic = A_MAGIC3;
            else
                out_magic = A_MAGIC1;
            if (aout16_write_exec(outfile, objs, nobj,
                                  total_text, total_data, total_bss,
                                  entry_addr, opt_strip,
                                  out_magic,
                                  ld_defsyms, nld_defsyms,
                                  overlay_banks, noverlays,
                                  (thunks_info.n > 0
                                   ? &thunks_info : NULL)) < 0)
                fatal("error writing output file");
        }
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
