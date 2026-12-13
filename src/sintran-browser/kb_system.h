/*
 * kb_system.h - sintran-browser: the small per-version "system" file (sintran-<v>-system.json):
 * real-time programs, logical devices, commands, error texts, field names, kernel variables,
 * service commands and segment names. Design and JSON shape: docs/guide/tool-sintran-browser.md,
 * section "The system file".
 *
 * Every table is read from the carved images; every address that has a symbol is taken from
 * the version's own symbol list. A fact that is not read from the bytes is null.
 */
#ifndef KB_SYSTEM_H
#define KB_SYSTEM_H

#include "kb.h"

/* ---------- segment names read from the pack (ndtool --segments output, saved) ---------- */

typedef struct
{
    unsigned num;  /* segment number */
    char name[16]; /* "" when ndtool printed "-" */
    uint16_t base; /* logical start address */
    unsigned pages;
    unsigned madr;
    char disk_page[16]; /* a number, or "memory" */
    char flags[16];
    int has_sgsta;  /* 1 when the listing is from ndtool -v (record words printed) */
    uint16_t sgsta; /* word 6 of the 8-word segment table record (symbol SGSTA = 6 in
                     * SYMBOL-1-LIST of K05, L07 and M06), as it stands on the pack */
} kb_diskseg;

typedef struct
{
    kb_diskseg *s;
    size_t n;
    char image[64]; /* "# image:" line */
    char read[32];  /* "# read:" line */
    char sha1[48];  /* "# sha1:" line */
} kb_disksegs;

/* Read a saved `ndtool --segments` listing (tests/sintran-browser/disk-segments-<v>.txt).
 * A segment number printed twice keeps its first line. 0 on success, -1 (message on stderr). */
int kb_disksegs_load(kb_disksegs *d, const char *path);
void kb_disksegs_free(kb_disksegs *d);
const kb_diskseg *kb_disksegs_find(const kb_disksegs *d, unsigned num);

/* [{number, carved_file, carved_name, carved_load, carved_pages, disk_name, disk_base,
 * disk_pages, disk_madr, disk_page, disk_flags, agree, note}] for every carved segment and every
 * disk segment. agree: the carved file's load address and page count equal the disk entry's base
 * and pages; disk_name is given only then. */
cJSON *kb_segment_names(const kb_seginfo *segs, size_t nsegs, const kb_disksegs *d);
/* Disk name of a carved file name ("076-S3XMK" -> "S3XMSGP"), or NULL when the start address
 * or length differ, the pack has no name, or the name has no number prefix. */
const char *kb_segment_disk_name(const cJSON *segnames, const char *carved);
/* Big file, second step: add "segments" (a copy of segnames) and, next to every routine's
 * "segment", "segment_disk_name" (null when not joined). */
void kb_segment_names_apply(cJSON *bigdoc, const cJSON *segnames);

/* ---------- text in an image: bytes high first, ends at ' (047) ---------- */

/* Read a text at a word address. Returns 1 and the text without the quote when the quote was
 * found within maxch characters and every word was in the image; else 0 (buf holds what was
 * read). Bytes outside 040..176 are written \ooo. */
int kb_text_at(const kb_image *img, uint16_t addr, char *buf, size_t bufsz, unsigned maxch);

/* ---------- the tables, one entry at a time (exported for the tests) ---------- */

/* RT table: first and end record addresses from the words at fptr and eptr. Returns the
 * record count (end - first) / 22, or -1 if a word is missing or the length is not a whole
 * number of records. */
long kb_rt_bounds(const kb_image *dpit, uint16_t fptr, uint16_t eptr, uint16_t *first,
                  uint16_t *end);
/* Logical device: input and output block of a device number (group = dev / 100, entry =
 * dev % 100). Returns 1 when the group's table has count 100 and both words are in the image,
 * 0 when the count is not 100 (*count set), -1 when a word is missing. */
int kb_device_blocks(const kb_image *dpit, const kb_image *res, uint16_t devtab, unsigned dev,
                     uint16_t *in, uint16_t *out, uint16_t *count);
/* One error text by table index; 1 when read (see kb_text_at). */
int kb_error_text(const kb_image *errp, uint16_t tab, unsigned index, char *buf, size_t bufsz);
/* One 4-word entry of a name table (commands, field names, kernel variables, service
 * commands): the words and the name text. 1 when all four words and the text are read. */
int kb_name_entry(const kb_image *img, uint16_t at, uint16_t w[4], char *name, size_t namesz);

/* ---------- the whole file ---------- */

/* Images the system file needs besides kb_inputs: segment 003 (commands, K05 field names and
 * kernel variables), 014 (error texts), 071 (L07/M06 field names, kernel variables, service
 * commands; words == NULL on K05). */
typedef struct
{
    kb_image s003, s014, s071;
} kb_sysimages;

/* ---------- the routines of the system tables (entries for the big file) ---------- */

/* RT word 16 (INIPR): bits 14-11 normal page table, bits 10-7 alternative page table, bits 1-0
 * ring (proven by the carving session against LIST-RT-DESCRIPTION on running systems). */
void kb_rt_inipr(uint16_t w, unsigned *pt, unsigned *apt, unsigned *ring);

/* The command dispatcher of 003 (SINCO, after the lookup), checked word by word: record read
 * (BSET ZRO SSPTM, AAX 1, LDF ,X 0, BSET ONE SSPTM, STF ,B -200), the MON test (LDA ,B -177,
 * AND <mask>, JAF), the call (LDA ,B -200, JAF 3, JPL I ,B -177) and the S3FS branch (SAT -1,
 * SKP IF DA EQL ST, JMP 6, LDX ,B -177). Returns 1 and *mask (the AND literal) when every word
 * is as expected, else 0. */
int kb_cmd_dispatch_check(const kb_image *s003, const char *ver, uint16_t *mask);
/* The service command call (BSET ZRO SSPTM, LDX ,X 2, BSET ONE SSPTM, JPL ,X 0) in the image
 * that holds the service command table. 1 when the words are as expected. */
int kb_svc_dispatch_check(const kb_image *img, const char *ver);

typedef enum
{
    KB_CMD_MON,     /* word 2 & mask == 0: word 2 is a MON number, run with EXR */
    KB_CMD_ROUTINE, /* word 1 == 0: JPL I ,B -177 in 003 */
    KB_CMD_FILSYS,  /* word 1 == 177777: through FILSYS to 006-S3FS */
    KB_CMD_UNUSED,  /* word 2 == 0: COMMAND NOT IMPLEMENTED */
    KB_CMD_NONE     /* anything else: the dispatcher runs nothing */
} kb_cmdkind;
/* What the dispatcher does with a 3COMT record (words 1 and 2), in the order of its code. */
kb_cmdkind kb_command_kind(uint16_t w1, uint16_t w2, uint16_t mask);

/* Returns the carved image of segment num (loaded on demand, id set), or NULL. */
typedef const kb_image *(*kb_segload_fn)(void *ctx, unsigned num);

/* Decide where every RT start, command routine and service command routine runs, from the
 * bytes, into out. segnames: kb_segment_names (an RT program's own segment is used only when
 * its carve agrees with the pack). load: the carved segments by number. */
void kb_system_seeds(const kb_inputs *in, const kb_sysimages *si, const cJSON *segnames,
                     kb_segload_fn load, void *ctx, kb_xseeds *out);
void kb_xseeds_free(kb_xseeds *x);
const kb_xseed *kb_xseeds_find(const kb_xseeds *x, char kind, unsigned index);

/* The system document. bigdoc: the big file of the same version (for the links to routines and
 * interrupts); segnames: kb_segment_names (copied in). */
cJSON *kb_system_build(const kb_inputs *in, const kb_sysimages *si, const cJSON *bigdoc,
                       const cJSON *segnames, const kb_disksegs *disk);
/* The routine links use in->xseeds (kb_system_seeds of the same run); NULL: no links. */

/* Walk a 4-word name table at `at` in img as the system file does; returns the entry count and
 * sets *end to the address that ended the walk. comab_end: the 3COMT rule (the first record
 * whose word 0 is 177777 ends it, as COMAB does); 0: the service command rule. */
size_t kb_name_table_walk(const kb_inputs *in, const kb_image *img, uint16_t at, int comab_end,
                          uint16_t *end);

#endif /* KB_SYSTEM_H */
