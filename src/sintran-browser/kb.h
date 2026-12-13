/*
 * kb.h - sintran-browser: data for the SINTRAN kernel browser page.
 *
 * Reads carved SINTRAN III images (NDInsight tools/sintran-segment-carver), the symbol
 * files (SINTRAN/NPL-SOURCE/SYMBOLS/<ver>) and the MON call YAMLs (Developer/MON/calls),
 * follows the code flow of every routine reached from the MON call tables, and writes one
 * JSON file per SINTRAN version. Design and JSON shape: docs/guide/tool-sintran-browser.md.
 *
 * All addresses are ND-100 word addresses (16 bits). Images are big-endian 16-bit words.
 */
#ifndef KB_H
#define KB_H

#include <stddef.h>
#include <stdint.h>

#include "cJSON.h"

/* ---------- images ---------- */

/* One block of ND-100 words at a load address. have == NULL: every word in range is
 * present (a whole carved .bin). have != NULL: a sparse image (a test fixture); only the
 * words with have[i] != 0 are present. */
typedef struct kb_image_s
{
    char name[64];  /* e.g. "026-S3IMPIT", shown in the output */
    uint32_t load;  /* word address of words[0] */
    uint32_t count; /* number of words */
    uint16_t *words;
    uint8_t *have;
    int id; /* 1..KB_MAX_IMAGES-1, set by the caller; routines are keyed by id + address */
    /* The image that holds the addresses below load in the same page table: the resident
     * common code (NDInsight SINTRAN/OS/35-MON-CALL-LEVEL-AND-PAGE-TABLE.md section 4).
     * NULL = none. */
    const struct kb_image_s *low;
} kb_image;

/* ids 1..7: the page-table images (kb_inputs_link); 8 and up: the system images and the
 * carved segments the RT programs run in (kb_system_seeds) */
#define KB_MAX_IMAGES 64

/* The image that holds addr in the page table whose main image is view: view itself from
 * its load address up, view->low below it. NULL if neither holds the word. */
const kb_image *kb_view_image(const kb_image *view, uint16_t addr);

/* Load a big-endian .bin at a load address. Returns 0 on success, -1 (message on stderr). */
int kb_image_load_bin(kb_image *img, const char *path, uint32_t load, const char *name);
/* Read the load address (field load_address.oct) of a carver .meta.json. -1 on failure. */
int kb_meta_load_address(const char *meta_path, uint32_t *load);
/* Load a sparse image from a text file: lines "<octal address> <octal word>", '#' comments. */
int kb_image_load_text(kb_image *img, const char *path, const char *name);
/* 1 and *w set if the word at addr is in the image, else 0. */
int kb_image_word(const kb_image *img, uint32_t addr, uint16_t *w);
void kb_image_free(kb_image *img);

/* ---------- symbols ---------- */

typedef struct
{
    uint16_t addr;
    char name[8];
    uint8_t file; /* index into kb_symtab.files */
} kb_sym;

#define KB_MAX_SYMFILES 16

typedef struct
{
    kb_sym *s;
    size_t n, cap;
    char files[KB_MAX_SYMFILES][48]; /* file stem, e.g. "SYMBOL-1-LIST" */
    int nfiles;
} kb_symtab;

/* Read every <dir>/<file>.SYMB.TXT ("NAME=oooooo" lines). Sorted by address afterwards. */
int kb_syms_load_dir(kb_symtab *t, const char *dir);
/* Add one symbol (tests). file is a file stem. */
void kb_syms_add(kb_symtab *t, const char *name, uint16_t addr, const char *file);
void kb_syms_sort(kb_symtab *t);
/* First index of a symbol with this address, and how many; 0 if none. */
size_t kb_syms_at(const kb_symtab *t, uint16_t addr, size_t *first);
/* Value of the first symbol with this name in this file stem (NULL = any file); -1 if none. */
long kb_syms_value(const kb_symtab *t, const char *name, const char *file);
void kb_syms_free(kb_symtab *t);

/* ---------- MON call YAML ---------- */

/* Read one Developer/MON/calls/<n>B_<name>.yaml: the top-level keys octal, name, short_names,
 * description, parameters. Returns a cJSON object {octal, name, short, description,
 * parameters, file} or NULL; *warn gets a text when a form was not read (static string). */
cJSON *kb_yaml_read_call(const char *path, const char **warn);
/* The object of one version in a running-interrupts JSON file, or NULL (message on stderr). */
cJSON *kb_running_load(const char *path, const char *ver);

/* ---------- flow analysis ---------- */

typedef enum
{
    KB_W_NONE = 0,
    KB_W_CODE = 1,
    KB_W_DATA = 2
} kb_wkind;

/* A routine: one entry address in one image (the same address is different code in
 * different images, so routines are keyed by image + address). */
typedef struct kb_routine
{
    uint16_t start;
    const kb_image *img;  /* image the start word is read from; NULL: not decoded */
    const kb_image *view; /* main image of its page table (see kb_view_image); NULL: page
                           * table not known, the flow stays inside img */
    int pt;               /* page table number, -1 = not known */
    const char *pt_source;
    const char *why_undecoded;
    /* results of the last analysis */
    uint16_t *code; /* addresses reached as code, sorted */
    size_t ncode;
    uint16_t *data; /* addresses marked data (literals, pointer words), sorted */
    size_t ndata;
    cJSON *notes;    /* array: not followed, outside image, stops */
    uint32_t *calls; /* JPL targets: routine indices, unique, sorted by address */
    size_t ncalls;
    uint32_t *jumps_to; /* far jumps / fall-ins to other routine entries: routine indices */
    size_t njumps;
    int ends_open;       /* number of paths that did not end in a return or known exit */
    int returns_skip;    /* has a return to L+1 (146542), itself or through jumps_to */
    int returns_unknown; /* some path ended without a known return */
    int capped;
    int done;
} kb_routine;

typedef struct
{
    kb_routine *r;
    size_t n, cap;
    uint32_t *index; /* KB_MAX_IMAGES * 65536: routine index + 1 by image id and start */
} kb_rset;

/* Add a routine entry if it is not there yet (key: img, start); returns its index. view
 * and pt: its page table (NULL, -1 when not known). */
size_t kb_rset_add(kb_rset *s, uint16_t start, const kb_image *img, const kb_image *view, int pt,
                   const char *pt_source, const char *why_undecoded);
/* Index of the routine at start in img (NULL = the undecoded ones), or (size_t)-1. */
size_t kb_rset_find(const kb_rset *s, const kb_image *img, uint16_t start);
/* Analyse every routine, adding every JPL target as a routine, until nothing changes. */
void kb_flow_run(kb_rset *s);
void kb_rset_free(kb_rset *s);

/* Classify one word for the flow (exported for the tests). */
typedef enum
{
    KB_I_PLAIN,       /* goes on to P+1 */
    KB_I_SKIP,        /* P+1 or P+2 */
    KB_I_CJUMP,       /* P+d or P+1 */
    KB_I_JMP,         /* to a target only */
    KB_I_JPL,         /* call; returns to P+1 */
    KB_I_RETURN,      /* EXIT (P:=L) */
    KB_I_RETURN_SKIP, /* P:=L+1 */
    KB_I_COMPUTED,    /* writes P from a register: not followed */
    KB_I_UNDEF        /* not an instruction nd100_disasm knows */
} kb_iclass;

kb_iclass kb_classify(uint16_t w);

/* Disassembly text of one word (nd100_disasm, ND-100 mode). */
void kb_disasm(uint16_t w, char *buf, int bufsz);

/* ---------- entries found from the system tables ---------- */

/* One RT program start, command routine or service command routine. img == NULL: not used as
 * an entry; why says why (a static text). */
typedef struct
{
    char kind;      /* 'R' RT start (record index), 'C' command (3COMT index), 'S' service command */
    unsigned index; /* record / entry index in its table */
    uint16_t addr;
    const kb_image *img;  /* image the start word is read from */
    const kb_image *view; /* main image of the page table it runs in */
    int pt;               /* page table number, -1 = not read from the bytes */
    int level;            /* program level it runs on, 0 = not known */
    const char *pt_source;
    const char *why;
    char what[96]; /* entry_of text */
} kb_xseed;

typedef struct kb_xseeds_s
{
    kb_xseed *s;
    size_t n, cap;
} kb_xseeds;

/* ---------- the version data ---------- */

typedef struct
{
    const char *ver;   /* K05 / L07 / M06 */
    const char *carve; /* K-VSX-500 ... */
    uint16_t gotab;    /* MGOTA, 026-S3IMPIT */
    uint16_t mctab;    /* MCTAB, 044-S3IDPIT */
    uint16_t mfell;
    const char *mfell_note;
    uint16_t typet; /* TYPET: two class routines per class (RT, background) */
    uint16_t tmcta; /* TMCTA: class, one byte per call */
    uint16_t mppta; /* MPPTA: page table, one byte per call (MCTAB + 400) */
    /* Device interrupts (NDInsight SINTRAN/OS/36-DEVICE-INTERRUPTS-AND-BREAKPOINTS.md
     * sections 3 and 5). itb[k], itb_size[k]: ident table of level 10 + k (symbols ITB10..ITB13,
     * sizes from doc 36 section 3). hdlc_req: the 8-word HDLC request table in 026-S3IMPIT.
     * hdlc_out, hdlc_in: device blocks of HDLC 1 (symbols HDOF1, HDIF1; M06 from doc 36,
     * checked by B-3 = 165640 when read). */
    uint16_t itb[4];
    uint16_t itb_size[4];
    /* ite[k]: the list of (code, block) pairs of level 10 + k, ended by code 177777 (symbols
     * ITE10..ITE13; each level's code loads the address with an LDX, checked in the bytes
     * 2026-12-13, e.g. L07 level 10: LDX at 033610 reads 153770 from 033731) */
    uint16_t ite[4];
    uint16_t hdlc_req;
    uint16_t hdlc_out, hdlc_in;
} kb_version;

const kb_version *kb_version_find(const char *ver);

/* One carved segment, from its .meta.json (for the symbol list: which segments' address
 * range and symbol file match a symbol). */
typedef struct
{
    char name[64]; /* file name without .bin */
    char symbol_file[48];
    uint32_t load, words;
    int has_load;
} kb_seginfo;

/* Inputs for one version. */
typedef struct
{
    const kb_version *v;
    kb_seginfo *segs;
    size_t nsegs;
    kb_image mpit;     /* 026-S3IMPIT, page table 12 */
    kb_image rpit;     /* 025-S3IRPIT, page table 10 */
    kb_image fpit;     /* 006-S3FS, page table 4 */
    kb_image pit5;     /* 050-S3I5PIT, page table 5 */
    kb_image dpit;     /* 044-S3IDPIT: the call tables */
    kb_image resident; /* resident common code, base 0 */
    kb_image ipit;     /* 066-S3IIPIT, page table 15: level 11 on L07 and M06 (doc 36 section 2);
                        * words == NULL when not loaded (K05) */
    kb_symtab syms;
    cJSON *yamls; /* array of kb_yaml_read_call objects, may be NULL */
    /* driver addresses read on running systems (tests/sintran-browser/running-interrupts.json):
     * the object of this version {image, read, interrupts[{level, code, block, found_in,
     * continue_at}]}; NULL when not given */
    cJSON *running;
    /* routines found from the system tables (RT starts, command and service command routines;
     * kb_system_seeds in kb_system.c); NULL = none. Added as entries before the flow runs. */
    const struct kb_xseeds_s *xseeds;
} kb_inputs;

/* Main image of a page table (doc 35 section 4): 4 006-S3FS, 5 050-S3I5PIT, 10 025-S3IRPIT,
 * 12 026-S3IMPIT, 7 the resident common code. NULL for any other number. */
const kb_image *kb_pt_image(const kb_inputs *in, int pt);
/* Set ids and the low (common code) links of the images in in. */
void kb_inputs_link(kb_inputs *in);

/* Where a call goes: route, class, level and page table. */
typedef struct
{
    int have_handler;
    uint16_t handler;
    int level; /* 0 = not known */
    int pt;    /* -1 = not known */
    const char *pt_source;
    int have_class;
    unsigned cls;
    uint16_t rt, bg; /* TYPET[2 class], TYPET[2 class + 1] */
    int entry_own;   /* 1: the class routine is entered on level 2 instead (MON 333, 344 shape) */
} kb_callinfo;

/* Build the whole JSON document for one version. */
cJSON *kb_build(kb_inputs *in, kb_rset *rs);
/* The call route of one MON number (0..377): object with gotab, kind, ... and *ci filled. */
cJSON *kb_call_route(const kb_inputs *in, unsigned mon, kb_callinfo *ci);

#endif /* KB_H */
